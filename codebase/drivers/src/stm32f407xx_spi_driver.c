/**
 * @file    stm32f407xx_spi_driver.c
 * @brief   SPI driver implementation for the STM32F407xx.
 *
 * MISRA C:2012 deviation D-001 (Rule 11.4): peripheral pointers are compared
 * with the fixed-address instances of stm32f407xx.h.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "stm32f407xx_spi_driver.h"
#include "stm32f407xx_periph_clk.h"
#include "drv_timeout.h"
#include "cm4_core.h"

/* Overridable for host-side unit tests. */
#ifndef SPI_IS_INSTANCE
#define SPI_IS_INSTANCE(p)   (((p) == SPI1) || ((p) == SPI2) || ((p) == SPI3))
#endif

#define SPI_BR_MAX           (7U)

/* ------------------------------------------------------------------------- */
/* Private helpers                                                           */
/* ------------------------------------------------------------------------- */

static bool SPI_IsHandleValid(const SPI_Handle_t *h)
{
    return (h != NULL) && (h->pSPIx != NULL) && SPI_IS_INSTANCE(h->pSPIx);
}

static bool SPI_Is16Bit(const SPI_RegDef_t *p)
{
    /* The original tested "CR1 & SPI_CR1_DFF": a bit POSITION (11) used as a mask. */
    return (p->CR1 & DRV_BIT(SPI_CR1_DFF)) != 0U;
}

static uint32_t SPI_FrameBytes(const SPI_RegDef_t *p)
{
    return SPI_Is16Bit(p) ? 2U : 1U;
}

static bool SPI_IsMaster(const SPI_RegDef_t *p)
{
    return (p->CR1 & DRV_BIT(SPI_CR1_MSTR)) != 0U;
}

static bool SPI_IsFullDuplex(const SPI_RegDef_t *p)
{
    return (p->CR1 & (DRV_BIT(SPI_CR1_BIDIMODE) | DRV_BIT(SPI_CR1_RXONLY))) == 0U;
}

static bool SPI_IsTransmitting(const SPI_RegDef_t *p)
{
    const uint32_t cr1 = p->CR1;

    return ((cr1 & (DRV_BIT(SPI_CR1_BIDIMODE) | DRV_BIT(SPI_CR1_RXONLY))) == 0U) ||
           (((cr1 & DRV_BIT(SPI_CR1_BIDIMODE)) != 0U) && ((cr1 & DRV_BIT(SPI_CR1_BIDIOE)) != 0U));
}

static bool SPI_IsLenValid(const SPI_RegDef_t *p, uint32_t len)
{
    /* 16-bit frames consume two bytes: an odd length would underflow the counter. */
    return (len > 0U) && ((SPI_FrameBytes(p) == 1U) || ((len % 2U) == 0U));
}

/** Little-endian frame load: no misaligned or aliasing-violating uint16_t* access. */
static uint32_t SPI_LoadFrame(const uint8_t *pData, uint32_t bytes)
{
    uint32_t value = pData[0];

    if (bytes == 2U)
    {
        value |= (uint32_t)pData[1] << 8U;
    }

    return value;
}

static void SPI_StoreFrame(uint8_t *pData, uint32_t bytes, uint32_t value)
{
    pData[0] = (uint8_t)(value & 0xFFU);

    if (bytes == 2U)
    {
        pData[1] = (uint8_t)((value >> 8U) & 0xFFU);
    }
}

static uint32_t SPI_DummyFrame(uint32_t bytes)
{
    return (bytes == 2U) ? (SPI_DUMMY_FRAME & 0xFFFFU) : (SPI_DUMMY_FRAME & 0xFFU);
}

/** Atomic "if READY then BUSY" on one direction state. */
static bool SPI_TryClaim(volatile uint8_t *pState, uint8_t busyValue)
{
    bool           claimed = false;
    const uint32_t key     = CM4_EnterCritical();

    if (*pState == SPI_READY)
    {
        *pState = busyValue;
        claimed = true;
    }
    CM4_ExitCritical(key);

    return claimed;
}

/** Atomic claim of the receive direction. A full-duplex master also owns the transmitter (dummy frames). */
static bool SPI_TryClaimRx(SPI_Handle_t *h, bool driveClk)
{
    bool           claimed = false;
    const uint32_t key     = CM4_EnterCritical();

    if ((h->RxState == SPI_READY) && (!driveClk || (h->TxState == SPI_READY)))
    {
        h->RxState = SPI_BUSY_IN_RX;
        claimed    = true;
    }
    CM4_ExitCritical(key);

    return claimed;
}

static Drv_Status_t SPI_WaitFlagSet(const SPI_RegDef_t *p, uint32_t mask)
{
    return Drv_WaitBitsSet(&p->SR, mask, DRV_FLAG_TIMEOUT_MS);
}

static Drv_Status_t SPI_CheckOverrun(SPI_RegDef_t *p)
{
    Drv_Status_t status = DRV_OK;

    if ((p->SR & SPI_OVR_FLAG) != 0U)
    {
        SPI_ClearOVRFlag(p);
        status = DRV_ERR_OVERRUN;
    }

    return status;
}

/* ------------------------------------------------------------------------- */
/* Clock, enable, init                                                       */
/* ------------------------------------------------------------------------- */

Drv_Status_t SPI_PeripheralClockControl(SPI_RegDef_t *pSPIx, uint8_t EnorDi)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pSPIx != NULL) && SPI_IS_INSTANCE(pSPIx))
    {
        status = PERIPH_CLK_Control(pSPIx, EnorDi);
    }

    return status;
}

Drv_Status_t SPI_PeripheralControl(SPI_RegDef_t *pSPIx, uint8_t EnorDi)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (pSPIx != NULL)
    {
        if (EnorDi == ENABLE)
        {
            CM4_SetBits(&pSPIx->CR1, DRV_BIT(SPI_CR1_SPE));
            status = DRV_OK;
        }
        else if (EnorDi == DISABLE)
        {
            if (SPI_IsTransmitting(pSPIx))
            {
                (void)SPI_WaitIdle(pSPIx);     /* RM: wait TXE = 1 and BSY = 0 before clearing SPE */
            }
            CM4_ClearBits(&pSPIx->CR1, DRV_BIT(SPI_CR1_SPE));
            status = DRV_OK;
        }
        else
        {
            /* DRV_ERR_PARAM */
        }
    }

    return status;
}

static bool SPI_IsConfigValid(const SPI_Config_t *c)
{
    return (c->SPI_DeviceMode <= SPI_DEVICE_MODE_MASTER) &&
           (c->SPI_BusConfig >= SPI_BUS_CONFIG_FULL_DUPLEX) &&
           (c->SPI_BusConfig <= SPI_BUS_CONFIG_SIMPLEX_RX_ONLY) &&
           (c->SPI_SclkSpeed <= SPI_BR_MAX) &&
           (c->SPI_DFF  <= SPI_DFF_16BITS) &&
           (c->SPI_CPOL <= SPI_CPOL_HIGH) &&
           (c->SPI_CPHA <= SPI_CPHA_HIGH) &&
           (c->SPI_SSM  <= SPI_SSM_EN);
}

Drv_Status_t SPI_Init(SPI_Handle_t *pSPIHandle)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (SPI_IsHandleValid(pSPIHandle) && SPI_IsConfigValid(&pSPIHandle->SPI_Config))
    {
        status = PERIPH_CLK_Control(pSPIHandle->pSPIx, ENABLE);

        if (status == DRV_OK)
        {
            const SPI_Config_t *c   = &pSPIHandle->SPI_Config;
            uint32_t            cr1 = 0U;

            cr1 |= (uint32_t)c->SPI_DeviceMode << SPI_CR1_MSTR;

            if (c->SPI_BusConfig == SPI_BUS_CONFIG_HALF_DUPLEX)
            {
                /* BIDIOE = 1: the bidirectional line starts in transmit direction. */
                cr1 |= DRV_BIT(SPI_CR1_BIDIMODE) | DRV_BIT(SPI_CR1_BIDIOE);
            }
            else if (c->SPI_BusConfig == SPI_BUS_CONFIG_SIMPLEX_RX_ONLY)
            {
                cr1 |= DRV_BIT(SPI_CR1_RXONLY);
            }
            else
            {
                /* full duplex: BIDIMODE = 0, RXONLY = 0 */
            }

            cr1 |= (uint32_t)c->SPI_SclkSpeed << SPI_CR1_BR;
            cr1 |= (uint32_t)c->SPI_DFF       << SPI_CR1_DFF;
            cr1 |= (uint32_t)c->SPI_CPOL      << SPI_CR1_CPOL;
            cr1 |= (uint32_t)c->SPI_CPHA      << SPI_CR1_CPHA;
            cr1 |= (uint32_t)c->SPI_SSM       << SPI_CR1_SSM;

            if ((c->SPI_SSM == SPI_SSM_EN) && (c->SPI_DeviceMode == SPI_DEVICE_MODE_MASTER))
            {
                cr1 |= DRV_BIT(SPI_CR1_SSI);       /* keep internal NSS high: no mode fault */
            }

            pSPIHandle->pSPIx->CR1 = cr1;          /* SPE = 0 */
            pSPIHandle->pSPIx->CR2 = 0U;

            /* The original left these uninitialised unless the application zeroed the handle. */
            pSPIHandle->TxState   = SPI_READY;
            pSPIHandle->RxState   = SPI_READY;
            pSPIHandle->pTxBuffer = NULL;
            pSPIHandle->pRxBuffer = NULL;
            pSPIHandle->TxLen     = 0U;
            pSPIHandle->RxLen     = 0U;
        }
    }

    return status;
}

Drv_Status_t SPI_DeInit(SPI_RegDef_t *pSPIx)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pSPIx != NULL) && SPI_IS_INSTANCE(pSPIx))
    {
        status = PERIPH_CLK_Reset(pSPIx);
    }

    return status;
}

uint8_t SPI_GetFlagStatus(const SPI_RegDef_t *pSPIx, uint32_t FlagName)
{
    uint8_t flag = (uint8_t)FLAG_RESET;

    if ((pSPIx != NULL) && ((pSPIx->SR & FlagName) != 0U))
    {
        flag = (uint8_t)FLAG_SET;
    }

    return flag;
}

Drv_Status_t SPI_WaitIdle(const SPI_RegDef_t *pSPIx)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (pSPIx != NULL)
    {
        status = Drv_WaitBitsSet(&pSPIx->SR, SPI_TXE_FLAG, DRV_FLAG_TIMEOUT_MS);
        if (status == DRV_OK)
        {
            status = Drv_WaitBitsClear(&pSPIx->SR, SPI_BUSY_FLAG, DRV_FLAG_TIMEOUT_MS);
        }
    }

    return status;
}

Drv_Status_t SPI_HalfDuplexDirection(SPI_RegDef_t *pSPIx, uint8_t Direction)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pSPIx != NULL) && ((pSPIx->CR1 & DRV_BIT(SPI_CR1_BIDIMODE)) != 0U))
    {
        if (Direction == SPI_HD_DIR_TX)
        {
            CM4_SetBits(&pSPIx->CR1, DRV_BIT(SPI_CR1_BIDIOE));
            status = DRV_OK;
        }
        else if (Direction == SPI_HD_DIR_RX)
        {
            CM4_ClearBits(&pSPIx->CR1, DRV_BIT(SPI_CR1_BIDIOE));
            status = DRV_OK;
        }
        else
        {
            /* DRV_ERR_PARAM */
        }
    }

    return status;
}

/* ------------------------------------------------------------------------- */
/* Blocking transfers                                                        */
/* ------------------------------------------------------------------------- */

Drv_Status_t SPI_SendData(SPI_RegDef_t *pSPIx, const uint8_t *pTxBuffer, uint32_t Len)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pSPIx != NULL) && SPI_IS_INSTANCE(pSPIx) && (pTxBuffer != NULL) && SPI_IsLenValid(pSPIx, Len))
    {
        const uint32_t step  = SPI_FrameBytes(pSPIx);
        uint32_t       index = 0U;

        status = DRV_OK;

        while ((status == DRV_OK) && (index < Len))
        {
            status = SPI_WaitFlagSet(pSPIx, SPI_TXE_FLAG);
            if (status == DRV_OK)
            {
                pSPIx->DR = SPI_LoadFrame(&pTxBuffer[index], step);
                index += step;
            }
        }

        if (status == DRV_OK)
        {
            status = SPI_WaitIdle(pSPIx);          /* last frame fully shifted out */
        }
        if ((status == DRV_OK) && SPI_IsFullDuplex(pSPIx))
        {
            SPI_ClearOVRFlag(pSPIx);               /* drop the echoed data, clear OVR */
        }
    }

    return status;
}

Drv_Status_t SPI_ReceiveData(SPI_RegDef_t *pSPIx, uint8_t *pRxBuffer, uint32_t Len)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pSPIx != NULL) && SPI_IS_INSTANCE(pSPIx) && (pRxBuffer != NULL) && SPI_IsLenValid(pSPIx, Len))
    {
        const uint32_t step      = SPI_FrameBytes(pSPIx);
        const bool     driveClk  = SPI_IsMaster(pSPIx) && SPI_IsFullDuplex(pSPIx);
        uint32_t       index     = 0U;

        status = DRV_OK;

        while ((status == DRV_OK) && (index < Len))
        {
            if (driveClk)
            {
                /* A full-duplex master only receives while it transmits: send a dummy frame. */
                status = SPI_WaitFlagSet(pSPIx, SPI_TXE_FLAG);
                if (status == DRV_OK)
                {
                    pSPIx->DR = SPI_DummyFrame(step);
                }
            }
            if (status == DRV_OK)
            {
                status = SPI_WaitFlagSet(pSPIx, SPI_RXNE_FLAG);
            }
            if (status == DRV_OK)
            {
                SPI_StoreFrame(&pRxBuffer[index], step, pSPIx->DR);
                index += step;
                status = SPI_CheckOverrun(pSPIx);
            }
        }
    }

    return status;
}

Drv_Status_t SPI_TransmitReceive(SPI_RegDef_t *pSPIx, const uint8_t *pTxBuffer,
                                 uint8_t *pRxBuffer, uint32_t Len)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pSPIx != NULL) && SPI_IS_INSTANCE(pSPIx) && (pTxBuffer != NULL) && (pRxBuffer != NULL) &&
        SPI_IsLenValid(pSPIx, Len) && SPI_IsFullDuplex(pSPIx))
    {
        const uint32_t step  = SPI_FrameBytes(pSPIx);
        uint32_t       index = 0U;

        status = DRV_OK;

        while ((status == DRV_OK) && (index < Len))
        {
            status = SPI_WaitFlagSet(pSPIx, SPI_TXE_FLAG);
            if (status == DRV_OK)
            {
                pSPIx->DR = SPI_LoadFrame(&pTxBuffer[index], step);
                status = SPI_WaitFlagSet(pSPIx, SPI_RXNE_FLAG);
            }
            if (status == DRV_OK)
            {
                SPI_StoreFrame(&pRxBuffer[index], step, pSPIx->DR);
                index += step;
                status = SPI_CheckOverrun(pSPIx);
            }
        }
        if (status == DRV_OK)
        {
            status = SPI_WaitIdle(pSPIx);
        }
    }

    return status;
}

/* ------------------------------------------------------------------------- */
/* Interrupt-driven transfers                                                */
/* ------------------------------------------------------------------------- */

Drv_Status_t SPI_SendDataIT(SPI_Handle_t *pSPIHandle, const uint8_t *pTxBuffer, uint32_t Len)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (SPI_IsHandleValid(pSPIHandle) && (pTxBuffer != NULL) && SPI_IsLenValid(pSPIHandle->pSPIx, Len))
    {
        if (!SPI_TryClaim(&pSPIHandle->TxState, SPI_BUSY_IN_TX))      /* claim BEFORE touching the handle */
        {
            status = DRV_ERR_BUSY;
        }
        else
        {
            pSPIHandle->pTxBuffer = pTxBuffer;
            pSPIHandle->TxLen     = Len;

            /* |= : the original assigned CR2, wiping SSOE and the RX interrupt enable.
             * ERRIE enables the OVR / MODF interrupts, which were never switched on. */
            CM4_SetBits(&pSPIHandle->pSPIx->CR2, DRV_BIT(SPI_CR2_TXEIE) | DRV_BIT(SPI_CR2_ERRIE));
            status = DRV_OK;
        }
    }

    return status;
}

Drv_Status_t SPI_ReceiveDataIT(SPI_Handle_t *pSPIHandle, uint8_t *pRxBuffer, uint32_t Len)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (SPI_IsHandleValid(pSPIHandle) && (pRxBuffer != NULL) && SPI_IsLenValid(pSPIHandle->pSPIx, Len))
    {
        SPI_RegDef_t  *p        = pSPIHandle->pSPIx;
        const bool     driveClk = SPI_IsMaster(p) && SPI_IsFullDuplex(p);

        if (!SPI_TryClaimRx(pSPIHandle, driveClk))
        {
            status = DRV_ERR_BUSY;
        }
        else
        {
            pSPIHandle->pRxBuffer = pRxBuffer;
            pSPIHandle->RxLen     = Len;

            CM4_SetBits(&p->CR2, DRV_BIT(SPI_CR2_RXNEIE) | DRV_BIT(SPI_CR2_ERRIE));

            if (driveClk && ((p->SR & SPI_TXE_FLAG) != 0U))
            {
                p->DR = SPI_DummyFrame(SPI_FrameBytes(p));   /* kick the first frame */
            }
            status = DRV_OK;
        }
    }

    return status;
}

static void SPI_TxeHandle(SPI_Handle_t *h)
{
    SPI_RegDef_t  *p    = h->pSPIx;
    const uint32_t step = SPI_FrameBytes(p);
    uint32_t       i;

    /* Full-duplex TX-only transfer: drain the echoed frame so RX never overruns. */
    if ((h->RxState != SPI_BUSY_IN_RX) && SPI_IsFullDuplex(p) && ((p->SR & SPI_RXNE_FLAG) != 0U))
    {
        const uint32_t discard = p->DR;

        (void)discard;
    }

    p->DR = SPI_LoadFrame(h->pTxBuffer, step);
    for (i = 0U; i < step; i++)
    {
        h->pTxBuffer++;
    }
    h->TxLen -= step;

    if (h->TxLen == 0U)
    {
        SPI_CloseTransmission(h);
        SPI_ApplicationEventCallback(h, SPI_EVENT_TX_CMPLT);
    }
}

static void SPI_RxneHandle(SPI_Handle_t *h)
{
    SPI_RegDef_t  *p    = h->pSPIx;
    const uint32_t step = SPI_FrameBytes(p);
    uint32_t       i;

    SPI_StoreFrame(h->pRxBuffer, step, p->DR);
    for (i = 0U; i < step; i++)
    {
        h->pRxBuffer++;
    }
    h->RxLen -= step;

    if (h->RxLen == 0U)
    {
        SPI_CloseReception(h);
        SPI_ApplicationEventCallback(h, SPI_EVENT_RX_CMPLT);
    }
    else if (SPI_IsMaster(p) && SPI_IsFullDuplex(p) && ((p->SR & SPI_TXE_FLAG) != 0U))
    {
        p->DR = SPI_DummyFrame(step);                 /* clock the next frame */
    }
    else
    {
        /* slave or RX-only: the master/hardware provides the clock */
    }
}

static void SPI_OvrHandle(SPI_Handle_t *h)
{
    SPI_ClearOVRFlag(h->pSPIx);

    /* In a TX-only transfer OVR only says "echoed data was not read": harmless. */
    if (h->RxState == SPI_BUSY_IN_RX)
    {
        SPI_CloseReception(h);
        SPI_ApplicationEventCallback(h, SPI_EVENT_OVR_ERR);
    }
}

static void SPI_ModfHandle(SPI_Handle_t *h)
{
    SPI_RegDef_t  *p   = h->pSPIx;
    const uint32_t sr  = p->SR;       /* clear sequence: read SR ...  */
    const uint32_t cr1 = p->CR1;

    (void)sr;
    p->CR1 = cr1;                     /* ... then write CR1           */

    SPI_CloseTransmission(h);
    SPI_CloseReception(h);
    SPI_ApplicationEventCallback(h, SPI_EVENT_MODF_ERR);
}

void SPI_IRQHandling(SPI_Handle_t *pSPIHandle)
{
    if (SPI_IsHandleValid(pSPIHandle))
    {
        SPI_RegDef_t *p = pSPIHandle->pSPIx;

        if (((p->SR & SPI_TXE_FLAG) != 0U) && ((p->CR2 & DRV_BIT(SPI_CR2_TXEIE)) != 0U))
        {
            SPI_TxeHandle(pSPIHandle);
        }
        if (((p->SR & SPI_RXNE_FLAG) != 0U) && ((p->CR2 & DRV_BIT(SPI_CR2_RXNEIE)) != 0U))
        {
            SPI_RxneHandle(pSPIHandle);
        }
        if (((p->SR & SPI_OVR_FLAG) != 0U) && ((p->CR2 & DRV_BIT(SPI_CR2_ERRIE)) != 0U))
        {
            SPI_OvrHandle(pSPIHandle);
        }
        if (((p->SR & SPI_MODF_FLAG) != 0U) && ((p->CR2 & DRV_BIT(SPI_CR2_ERRIE)) != 0U))
        {
            SPI_ModfHandle(pSPIHandle);
        }
    }
}

/* ------------------------------------------------------------------------- */
/* Small control APIs                                                        */
/* ------------------------------------------------------------------------- */

void SPI_SSIConfig(SPI_RegDef_t *pSPIx, uint8_t EnorDi)
{
    if (pSPIx != NULL)
    {
        if (EnorDi == ENABLE)
        {
            CM4_SetBits(&pSPIx->CR1, DRV_BIT(SPI_CR1_SSI));
        }
        else if (EnorDi == DISABLE)
        {
            CM4_ClearBits(&pSPIx->CR1, DRV_BIT(SPI_CR1_SSI));
        }
        else
        {
            /* ignored */
        }
    }
}

void SPI_SSOEConfig(SPI_RegDef_t *pSPIx, uint8_t EnorDi)
{
    if (pSPIx != NULL)
    {
        if (EnorDi == ENABLE)
        {
            CM4_SetBits(&pSPIx->CR2, DRV_BIT(SPI_CR2_SSOE));
        }
        else if (EnorDi == DISABLE)
        {
            CM4_ClearBits(&pSPIx->CR2, DRV_BIT(SPI_CR2_SSOE));
        }
        else
        {
            /* ignored */
        }
    }
}

void SPI_ClearOVRFlag(SPI_RegDef_t *pSPIx)
{
    if (pSPIx != NULL)
    {
        const uint32_t data   = pSPIx->DR;     /* OVR clear sequence: read DR, then read SR */
        const uint32_t status = pSPIx->SR;

        (void)data;
        (void)status;
    }
}

void SPI_CloseTransmission(SPI_Handle_t *pSPIHandle)
{
    if (SPI_IsHandleValid(pSPIHandle))
    {
        uint32_t mask = DRV_BIT(SPI_CR2_TXEIE);

        if (pSPIHandle->RxState != SPI_BUSY_IN_RX)
        {
            mask |= DRV_BIT(SPI_CR2_ERRIE);    /* nobody else needs the error interrupt */
        }
        CM4_ClearBits(&pSPIHandle->pSPIx->CR2, mask);
        pSPIHandle->pTxBuffer = NULL;
        pSPIHandle->TxLen     = 0U;
        pSPIHandle->TxState   = SPI_READY;
    }
}

void SPI_CloseReception(SPI_Handle_t *pSPIHandle)
{
    if (SPI_IsHandleValid(pSPIHandle))
    {
        uint32_t mask = DRV_BIT(SPI_CR2_RXNEIE);

        if (pSPIHandle->TxState != SPI_BUSY_IN_TX)
        {
            mask |= DRV_BIT(SPI_CR2_ERRIE);
        }
        CM4_ClearBits(&pSPIHandle->pSPIx->CR2, mask);
        pSPIHandle->pRxBuffer = NULL;
        pSPIHandle->RxLen     = 0U;
        pSPIHandle->RxState   = SPI_READY;
    }
}

DRV_WEAK void SPI_ApplicationEventCallback(SPI_Handle_t *pSPIHandle, uint8_t AppEv)
{
    (void)pSPIHandle;
    (void)AppEv;
}
