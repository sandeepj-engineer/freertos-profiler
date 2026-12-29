/**
 * @file    stm32f407xx_usart_driver.c
 * @brief   USART/UART driver implementation for the STM32F407xx.
 *
 * MISRA C:2012 deviation D-001 (Rule 11.4): peripheral pointers are compared
 * with the fixed-address instances of stm32f407xx.h.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "stm32f407xx_usart_driver.h"
#include "stm32f407xx_rcc_driver.h"
#include "stm32f407xx_periph_clk.h"
#include "drv_timeout.h"
#include "cm4_core.h"

/* Overridable for host-side unit tests. */
#ifndef USART_IS_INSTANCE
#define USART_IS_INSTANCE(p)   (((p) == USART1) || ((p) == USART2) || ((p) == USART3) || \
                                ((p) == UART4)  || ((p) == UART5)  || ((p) == USART6))
#endif
#ifndef USART_ON_APB2
#define USART_ON_APB2(p)       (((p) == USART1) || ((p) == USART6))
#endif
#ifndef USART_IS_UART45
#define USART_IS_UART45(p)     (((p) == UART4) || ((p) == UART5))
#endif

#define USART_RX_ERR_FLAGS     (USART_FLAG_PE | USART_FLAG_FE | USART_FLAG_NF | USART_FLAG_ORE)
#define USART_W0C_FLAGS        (USART_FLAG_TC | USART_FLAG_CTS | USART_FLAG_LBD)
#define USART_SR_DEFINED_BITS  (0x3FFU)
#define USART_MODE_MAX         (USART_MODE_TXRX)

/* ------------------------------------------------------------------------- */
/* Private helpers                                                           */
/* ------------------------------------------------------------------------- */

static bool USART_IsHandleValid(const USART_Handle_t *h)
{
    return (h != NULL) && (h->pUSARTx != NULL) && USART_IS_INSTANCE(h->pUSARTx);
}

static bool USART_NoParity(const USART_Handle_t *h)
{
    return h->USART_Config.USART_ParityControl == USART_PARITY_DISABLE;
}

/** Bytes of the user buffer used by one frame: 9 data bits need two bytes. */
static uint32_t USART_FrameBytes(const USART_Handle_t *h)
{
    return ((h->USART_Config.USART_WordLength == USART_WORDLEN_9BITS) && USART_NoParity(h)) ? 2U : 1U;
}

/** Data bits carried by one received frame (the parity bit takes one position). */
static uint32_t USART_DataMask(const USART_Handle_t *h)
{
    uint32_t mask;

    if (h->USART_Config.USART_WordLength == USART_WORDLEN_9BITS)
    {
        mask = USART_NoParity(h) ? 0x1FFU : 0xFFU;
    }
    else
    {
        mask = USART_NoParity(h) ? 0xFFU : 0x7FU;
    }

    return mask;
}

static bool USART_IsLenValid(const USART_Handle_t *h, uint32_t len)
{
    /* Len counts bytes; two-byte frames need an even length (the original
     * blocking API counted frames, the interrupt API bytes: inconsistent). */
    return (len > 0U) && ((USART_FrameBytes(h) == 1U) || ((len % 2U) == 0U));
}

/** Little-endian frame load: no misaligned or aliasing-violating uint16_t* access. */
static uint32_t USART_LoadFrame(const uint8_t *pData, uint32_t bytes)
{
    uint32_t value = pData[0];

    if (bytes == 2U)
    {
        value |= (uint32_t)pData[1] << 8U;
        value &= 0x1FFU;
    }

    return value;
}

static void USART_StoreFrame(uint8_t *pData, uint32_t bytes, uint32_t value)
{
    pData[0] = (uint8_t)(value & 0xFFU);

    if (bytes == 2U)
    {
        pData[1] = (uint8_t)((value >> 8U) & 0x01U);
    }
}

static Drv_Status_t USART_StatusFromFlags(uint32_t sr)
{
    Drv_Status_t status = DRV_OK;

    if ((sr & USART_FLAG_ORE) != 0U)
    {
        status = DRV_ERR_OVERRUN;
    }
    else if ((sr & (USART_FLAG_PE | USART_FLAG_FE | USART_FLAG_NF)) != 0U)
    {
        status = DRV_ERR_FRAME;
    }
    else
    {
        /* no error */
    }

    return status;
}

/** Wait (up to USART_RX_TIMEOUT_MS) for RXNE or a receive error. Error flags are cleared (SR read, then DR read). */
static Drv_Status_t USART_WaitRx(USART_RegDef_t *p)
{
    Drv_Timeout_t timeout;
    uint32_t      sr     = p->SR;
    Drv_Status_t  status = DRV_ERR_TIMEOUT;

    Drv_TimeoutStart(&timeout, USART_RX_TIMEOUT_MS);

    while (((sr & (USART_FLAG_RXNE | USART_RX_ERR_FLAGS)) == 0U) && !Drv_TimeoutExpired(&timeout))
    {
        sr = p->SR;
    }

    if ((sr & (USART_FLAG_RXNE | USART_RX_ERR_FLAGS)) == 0U)
    {
        sr = p->SR;      /* the task may have been preempted past the deadline */
    }

    if ((sr & USART_RX_ERR_FLAGS) != 0U)
    {
        const uint32_t discard = p->DR;       /* completes the clear sequence */

        (void)discard;
        status = USART_StatusFromFlags(sr);
    }
    else if ((sr & USART_FLAG_RXNE) != 0U)
    {
        status = DRV_OK;
    }
    else
    {
        /* timeout */
    }

    return status;
}

/** Atomic "if READY then BUSY" on one direction state. */
static bool USART_TryClaim(volatile uint8_t *pState, uint8_t busyValue)
{
    bool           claimed = false;
    const uint32_t key     = CM4_EnterCritical();

    if (*pState == USART_READY)
    {
        *pState = busyValue;
        claimed = true;
    }
    CM4_ExitCritical(key);

    return claimed;
}

/* ------------------------------------------------------------------------- */
/* Clock, enable, baud rate, init                                            */
/* ------------------------------------------------------------------------- */

Drv_Status_t USART_PeripheralClockControl(USART_RegDef_t *pUSARTx, uint8_t EnorDi)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pUSARTx != NULL) && USART_IS_INSTANCE(pUSARTx))
    {
        status = PERIPH_CLK_Control(pUSARTx, EnorDi);
    }

    return status;
}

Drv_Status_t USART_PeripheralControl(USART_RegDef_t *pUSARTx, uint8_t EnorDi)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (pUSARTx != NULL)
    {
        if (EnorDi == ENABLE)
        {
            CM4_SetBits(&pUSARTx->CR1, DRV_BIT(USART_CR1_UE));
            status = DRV_OK;
        }
        else if (EnorDi == DISABLE)
        {
            CM4_ClearBits(&pUSARTx->CR1, DRV_BIT(USART_CR1_UE));
            status = DRV_OK;
        }
        else
        {
            /* DRV_ERR_PARAM */
        }
    }

    return status;
}

Drv_Status_t USART_SetBaudRate(USART_RegDef_t *pUSARTx, uint32_t BaudRate)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pUSARTx != NULL) && (BaudRate > 0U))
    {
        const uint32_t pclk = USART_ON_APB2(pUSARTx) ? RCC_GetPCLK2Value() : RCC_GetPCLK1Value();

        if (pclk > 0U)
        {
            const bool over8 = ((pUSARTx->CR1 & DRV_BIT(USART_CR1_OVER8)) != 0U);
            uint32_t   mantissa;
            uint32_t   fraction;

            /* USARTDIV in 1/16 (or 1/8) steps with round-to-nearest. A single integer
             * division carries a rounded-up fraction into the mantissa automatically. */
            if (over8)
            {
                const uint32_t div = ((2U * pclk) + (BaudRate / 2U)) / BaudRate;

                mantissa = div >> 3U;
                fraction = div & 0x7U;                 /* DIV_Fraction[3] must stay 0 */
            }
            else
            {
                const uint32_t div = (pclk + (BaudRate / 2U)) / BaudRate;

                mantissa = div >> 4U;
                fraction = div & 0xFU;
            }

            if ((mantissa >= 1U) && (mantissa <= 0xFFFU))
            {
                pUSARTx->BRR = (mantissa << USART_BRR_DIV_MANTISSA) | (fraction << USART_BRR_DIV_FRACTION);
                status = DRV_OK;
            }
        }
    }

    return status;
}

static bool USART_IsConfigValid(const USART_Handle_t *h)
{
    const USART_Config_t *c = &h->USART_Config;
    bool                  ok;

    ok = (c->USART_Mode <= USART_MODE_MAX) && (c->USART_Baud > 0U) &&
         (c->USART_NoOfStopBits <= USART_STOPBITS_1_5) &&
         (c->USART_WordLength   <= USART_WORDLEN_9BITS) &&
         (c->USART_ParityControl <= USART_PARITY_EN_ODD) &&
         (c->USART_HWFlowControl <= USART_HW_FLOW_CTRL_CTS_RTS);

    if (ok && USART_IS_UART45(h->pUSARTx))
    {
        /* UART4/UART5 have no CTS/RTS and no 0.5 / 1.5 stop bits. */
        ok = (c->USART_HWFlowControl == USART_HW_FLOW_CTRL_NONE) &&
             (c->USART_NoOfStopBits != USART_STOPBITS_0_5) &&
             (c->USART_NoOfStopBits != USART_STOPBITS_1_5);
    }

    return ok;
}

Drv_Status_t USART_Init(USART_Handle_t *pUSARTHandle)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (USART_IsHandleValid(pUSARTHandle) && USART_IsConfigValid(pUSARTHandle))
    {
        status = PERIPH_CLK_Control(pUSARTHandle->pUSARTx, ENABLE);

        if (status == DRV_OK)
        {
            USART_RegDef_t       *p   = pUSARTHandle->pUSARTx;
            const USART_Config_t *c   = &pUSARTHandle->USART_Config;
            uint32_t              cr1 = 0U;
            uint32_t              cr3 = 0U;

            if ((c->USART_Mode == USART_MODE_ONLY_RX) || (c->USART_Mode == USART_MODE_TXRX))
            {
                cr1 |= DRV_BIT(USART_CR1_RE);
            }
            if ((c->USART_Mode == USART_MODE_ONLY_TX) || (c->USART_Mode == USART_MODE_TXRX))
            {
                cr1 |= DRV_BIT(USART_CR1_TE);
            }

            cr1 |= (uint32_t)c->USART_WordLength << USART_CR1_M;

            if (c->USART_ParityControl != USART_PARITY_DISABLE)
            {
                cr1 |= DRV_BIT(USART_CR1_PCE);
                if (c->USART_ParityControl == USART_PARITY_EN_ODD)
                {
                    cr1 |= DRV_BIT(USART_CR1_PS);
                }
            }

            if ((c->USART_HWFlowControl == USART_HW_FLOW_CTRL_CTS) ||
                (c->USART_HWFlowControl == USART_HW_FLOW_CTRL_CTS_RTS))
            {
                cr3 |= DRV_BIT(USART_CR3_CTSE);
            }
            if ((c->USART_HWFlowControl == USART_HW_FLOW_CTRL_RTS) ||
                (c->USART_HWFlowControl == USART_HW_FLOW_CTRL_CTS_RTS))
            {
                cr3 |= DRV_BIT(USART_CR3_RTSE);
            }

            p->CR1 = cr1;                                           /* UE = 0, OVER8 = 0 */
            p->CR2 = (uint32_t)c->USART_NoOfStopBits << USART_CR2_STOP;
            p->CR3 = cr3;

            status = USART_SetBaudRate(p, c->USART_Baud);

            if (status == DRV_OK)
            {
                /* The original left the states uninitialised unless the application zeroed the handle. */
                pUSARTHandle->TxBusyState = USART_READY;
                pUSARTHandle->RxBusyState = USART_READY;
                pUSARTHandle->pTxBuffer   = NULL;
                pUSARTHandle->pRxBuffer   = NULL;
                pUSARTHandle->TxLen       = 0U;
                pUSARTHandle->RxLen       = 0U;
            }
        }
    }

    return status;
}

Drv_Status_t USART_DeInit(USART_RegDef_t *pUSARTx)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pUSARTx != NULL) && USART_IS_INSTANCE(pUSARTx))
    {
        status = PERIPH_CLK_Reset(pUSARTx);
    }

    return status;
}

/* ------------------------------------------------------------------------- */
/* Blocking transfers                                                        */
/* ------------------------------------------------------------------------- */

Drv_Status_t USART_SendData(USART_Handle_t *pUSARTHandle, const uint8_t *pTxBuffer, uint32_t Len)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (USART_IsHandleValid(pUSARTHandle) && (pTxBuffer != NULL) && USART_IsLenValid(pUSARTHandle, Len))
    {
        if (!USART_TryClaim(&pUSARTHandle->TxBusyState, USART_BUSY_IN_TX))
        {
            status = DRV_ERR_BUSY;
        }
        else
        {
            USART_RegDef_t *p     = pUSARTHandle->pUSARTx;
            const uint32_t  step  = USART_FrameBytes(pUSARTHandle);
            uint32_t        index = 0U;

            status = DRV_OK;

            while ((status == DRV_OK) && (index < Len))
            {
                status = Drv_WaitBitsSet(&p->SR, USART_FLAG_TXE, USART_TX_TIMEOUT_MS);
                if (status == DRV_OK)
                {
                    p->DR = USART_LoadFrame(&pTxBuffer[index], step);
                    index += step;
                }
            }
            if (status == DRV_OK)
            {
                status = Drv_WaitBitsSet(&p->SR, USART_FLAG_TC, USART_TX_TIMEOUT_MS);
            }

            pUSARTHandle->TxBusyState = USART_READY;
        }
    }

    return status;
}

Drv_Status_t USART_ReceiveData(USART_Handle_t *pUSARTHandle, uint8_t *pRxBuffer, uint32_t Len)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (USART_IsHandleValid(pUSARTHandle) && (pRxBuffer != NULL) && USART_IsLenValid(pUSARTHandle, Len))
    {
        if (!USART_TryClaim(&pUSARTHandle->RxBusyState, USART_BUSY_IN_RX))
        {
            status = DRV_ERR_BUSY;
        }
        else
        {
            USART_RegDef_t *p     = pUSARTHandle->pUSARTx;
            const uint32_t  step  = USART_FrameBytes(pUSARTHandle);
            const uint32_t  mask  = USART_DataMask(pUSARTHandle);
            uint32_t        index = 0U;

            status = DRV_OK;

            while ((status == DRV_OK) && (index < Len))
            {
                status = USART_WaitRx(p);
                if (status == DRV_OK)
                {
                    USART_StoreFrame(&pRxBuffer[index], step, p->DR & mask);
                    index += step;
                }
            }

            pUSARTHandle->RxBusyState = USART_READY;
        }
    }

    return status;
}

/* ------------------------------------------------------------------------- */
/* Interrupt-driven transfers                                                */
/* ------------------------------------------------------------------------- */

Drv_Status_t USART_SendDataIT(USART_Handle_t *pUSARTHandle, const uint8_t *pTxBuffer, uint32_t Len)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (USART_IsHandleValid(pUSARTHandle) && (pTxBuffer != NULL) && USART_IsLenValid(pUSARTHandle, Len))
    {
        if (!USART_TryClaim(&pUSARTHandle->TxBusyState, USART_BUSY_IN_TX))   /* claim BEFORE touching the handle */
        {
            status = DRV_ERR_BUSY;
        }
        else
        {
            pUSARTHandle->pTxBuffer   = pTxBuffer;
            pUSARTHandle->TxLen       = Len;

            /* Only TXEIE now. TCIE is enabled when the last frame is loaded: TC is
             * already 1 while idle and would fire immediately (and, as in the
             * original, never be cleared). */
            CM4_SetBits(&pUSARTHandle->pUSARTx->CR1, DRV_BIT(USART_CR1_TXEIE));
            status = DRV_OK;
        }
    }

    return status;
}

Drv_Status_t USART_ReceiveDataIT(USART_Handle_t *pUSARTHandle, uint8_t *pRxBuffer, uint32_t Len)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (USART_IsHandleValid(pUSARTHandle) && (pRxBuffer != NULL) && USART_IsLenValid(pUSARTHandle, Len))
    {
        if (!USART_TryClaim(&pUSARTHandle->RxBusyState, USART_BUSY_IN_RX))
        {
            status = DRV_ERR_BUSY;
        }
        else
        {
            pUSARTHandle->pRxBuffer   = pRxBuffer;
            pUSARTHandle->RxLen       = Len;

            USART_ClearEventErrFlag(pUSARTHandle->pUSARTx);              /* drop stale data / errors */

            /* |= : the original assigned CR1, which cleared UE, TE, RE, parity and word length. */
            CM4_SetBits(&pUSARTHandle->pUSARTx->CR1, DRV_BIT(USART_CR1_RXNEIE));
            status = DRV_OK;
        }
    }

    return status;
}

static void USART_TxeHandle(USART_Handle_t *h)
{
    USART_RegDef_t *p = h->pUSARTx;

    if ((h->TxBusyState == USART_BUSY_IN_TX) && (h->TxLen > 0U))
    {
        const uint32_t step = USART_FrameBytes(h);
        uint32_t       i;

        p->DR = USART_LoadFrame(h->pTxBuffer, step);
        for (i = 0U; i < step; i++)
        {
            h->pTxBuffer++;
        }
        h->TxLen -= step;

        if (h->TxLen == 0U)
        {
            CM4_ClearBits(&p->CR1, DRV_BIT(USART_CR1_TXEIE));
            CM4_SetBits(&p->CR1, DRV_BIT(USART_CR1_TCIE));     /* complete when the frame has left the shifter */
        }
    }
    else
    {
        CM4_ClearBits(&p->CR1, DRV_BIT(USART_CR1_TXEIE));        /* spurious: nothing to send */
    }
}

static void USART_TcHandle(USART_Handle_t *h)
{
    USART_RegDef_t *p = h->pUSARTx;

    CM4_ClearBits(&p->CR1, DRV_BIT(USART_CR1_TCIE));
    USART_ClearFlag(p, USART_FLAG_TC);

    if ((h->TxBusyState == USART_BUSY_IN_TX) && (h->TxLen == 0U))
    {
        h->pTxBuffer   = NULL;
        h->TxBusyState = USART_READY;
        USART_ApplicationEventCallback(h, USART_EVENT_TX_CMPLT);
    }
}

static void USART_RxneHandle(USART_Handle_t *h)
{
    USART_RegDef_t *p = h->pUSARTx;

    if ((h->RxBusyState == USART_BUSY_IN_RX) && (h->RxLen > 0U))
    {
        const uint32_t step = USART_FrameBytes(h);
        uint32_t       i;

        USART_StoreFrame(h->pRxBuffer, step, p->DR & USART_DataMask(h));
        for (i = 0U; i < step; i++)
        {
            h->pRxBuffer++;
        }
        h->RxLen -= step;

        if (h->RxLen == 0U)
        {
            USART_CloseReception(h);
            USART_ApplicationEventCallback(h, USART_EVENT_RX_CMPLT);
        }
    }
    else
    {
        const uint32_t discard = p->DR;               /* nobody is waiting for this frame */

        (void)discard;
    }
}

static void USART_ReportRxError(USART_Handle_t *h, uint32_t errBits)
{
    if (h->RxBusyState == USART_BUSY_IN_RX)
    {
        USART_CloseReception(h);                      /* the frame is lost: abort deterministically */
    }
    if ((errBits & USART_FLAG_PE) != 0U)
    {
        USART_ApplicationEventCallback(h, USART_EVENT_PE);
    }
    if ((errBits & USART_FLAG_FE) != 0U)
    {
        USART_ApplicationEventCallback(h, USART_ERR_FE);
    }
    if ((errBits & USART_FLAG_NF) != 0U)
    {
        USART_ApplicationEventCallback(h, USART_ERR_NE);
    }
    if ((errBits & USART_FLAG_ORE) != 0U)
    {
        USART_ApplicationEventCallback(h, USART_ERR_ORE);
    }
}

void USART_IRQHandling(USART_Handle_t *pUSARTHandle)
{
    if (USART_IsHandleValid(pUSARTHandle))
    {
        USART_RegDef_t *p      = pUSARTHandle->pUSARTx;
        const uint32_t  sr     = p->SR;     /* one snapshot: stale TC after a DR write is ignored   */
        const uint32_t  cr1    = p->CR1;    /* the enable bits are snapshotted for the same reason  */
        const uint32_t  cr3    = p->CR3;
        bool            drRead = false;

        /* Receive path: data and frame errors. The error flags clear by "SR read, then DR read". */
        if (((sr & (USART_FLAG_RXNE | USART_FLAG_ORE)) != 0U) && ((cr1 & DRV_BIT(USART_CR1_RXNEIE)) != 0U))
        {
            const uint32_t errBits = sr & USART_RX_ERR_FLAGS;

            if (errBits != 0U)
            {
                const uint32_t discard = p->DR;

                (void)discard;
                USART_ReportRxError(pUSARTHandle, errBits);
            }
            else
            {
                USART_RxneHandle(pUSARTHandle);
            }
            drRead = true;
        }
        else if (((sr & USART_FLAG_PE) != 0U) && ((cr1 & DRV_BIT(USART_CR1_PEIE)) != 0U))
        {
            const uint32_t discard = p->DR;

            (void)discard;
            USART_ReportRxError(pUSARTHandle, USART_FLAG_PE);
            drRead = true;
        }
        else
        {
            /* no receive event */
        }

        if (((sr & USART_FLAG_TXE) != 0U) && ((cr1 & DRV_BIT(USART_CR1_TXEIE)) != 0U))
        {
            USART_TxeHandle(pUSARTHandle);
        }
        if (((sr & USART_FLAG_TC) != 0U) && ((cr1 & DRV_BIT(USART_CR1_TCIE)) != 0U))
        {
            USART_TcHandle(pUSARTHandle);
        }
        if (((sr & USART_FLAG_IDLE) != 0U) && ((cr1 & DRV_BIT(USART_CR1_IDLEIE)) != 0U))
        {
            if (!drRead)
            {
                const uint32_t discard = p->DR;       /* completes SR-then-DR, clears IDLE */

                (void)discard;
            }
            USART_ApplicationEventCallback(pUSARTHandle, USART_EVENT_IDLE);
        }
        /* The original tested CTSE here, so a CTS flag raised a callback even with CTSIE off. */
        if (((sr & USART_FLAG_CTS) != 0U) && ((cr3 & DRV_BIT(USART_CR3_CTSIE)) != 0U))
        {
            USART_ClearFlag(p, USART_FLAG_CTS);
            USART_ApplicationEventCallback(pUSARTHandle, USART_EVENT_CTS);
        }
    }
}

/* ------------------------------------------------------------------------- */
/* Flags and small control APIs                                              */
/* ------------------------------------------------------------------------- */

uint8_t USART_GetFlagStatus(const USART_RegDef_t *pUSARTx, uint32_t FlagName)
{
    uint8_t flag = (uint8_t)FLAG_RESET;

    if ((pUSARTx != NULL) && ((pUSARTx->SR & FlagName) != 0U))
    {
        flag = (uint8_t)FLAG_SET;
    }

    return flag;
}

void USART_ClearFlag(USART_RegDef_t *pUSARTx, uint32_t FlagName)
{
    const uint32_t mask = FlagName & USART_W0C_FLAGS;

    if ((pUSARTx != NULL) && (mask != 0U))
    {
        /* Write 0 to the wanted flag and 1 to every other defined bit. For rc_w0 and
         * read-only bits a 1 has no effect, so a flag set meanwhile cannot be lost
         * (the original "SR &= ~bit" read-modify-write could clear it). */
        pUSARTx->SR = (~mask) & USART_SR_DEFINED_BITS;
    }
}

void USART_ClearEventErrFlag(USART_RegDef_t *pUSARTx)
{
    if (pUSARTx != NULL)
    {
        const uint32_t status = pUSARTx->SR;      /* order matters: SR first ... */
        const uint32_t data   = pUSARTx->DR;      /* ... then DR (the original did DR, then SR) */

        (void)status;
        (void)data;
    }
}

Drv_Status_t USART_ITConfig(USART_RegDef_t *pUSARTx, uint8_t ItMask, uint8_t EnorDi)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pUSARTx != NULL) && (ItMask != 0U) &&
        (ItMask <= (USART_IT_IDLE | USART_IT_PE | USART_IT_CTS)) &&
        ((EnorDi == ENABLE) || (EnorDi == DISABLE)))
    {
        uint32_t cr1Bits = 0U;
        uint32_t cr3Bits = 0U;

        if ((ItMask & USART_IT_IDLE) != 0U)
        {
            cr1Bits |= DRV_BIT(USART_CR1_IDLEIE);
        }
        if ((ItMask & USART_IT_PE) != 0U)
        {
            cr1Bits |= DRV_BIT(USART_CR1_PEIE);
        }
        if ((ItMask & USART_IT_CTS) != 0U)
        {
            cr3Bits |= DRV_BIT(USART_CR3_CTSIE);
        }

        if (EnorDi == ENABLE)
        {
            CM4_SetBits(&pUSARTx->CR1, cr1Bits);
            CM4_SetBits(&pUSARTx->CR3, cr3Bits);
        }
        else
        {
            CM4_ClearBits(&pUSARTx->CR1, cr1Bits);
            CM4_ClearBits(&pUSARTx->CR3, cr3Bits);
        }
        status = DRV_OK;
    }

    return status;
}

void USART_CloseTransmission(USART_Handle_t *pUSARTHandle)
{
    if (USART_IsHandleValid(pUSARTHandle))
    {
        CM4_ClearBits(&pUSARTHandle->pUSARTx->CR1, DRV_BIT(USART_CR1_TXEIE) | DRV_BIT(USART_CR1_TCIE));
        pUSARTHandle->pTxBuffer   = NULL;
        pUSARTHandle->TxLen       = 0U;
        pUSARTHandle->TxBusyState = USART_READY;
    }
}

void USART_CloseReception(USART_Handle_t *pUSARTHandle)
{
    if (USART_IsHandleValid(pUSARTHandle))
    {
        CM4_ClearBits(&pUSARTHandle->pUSARTx->CR1, DRV_BIT(USART_CR1_RXNEIE));
        pUSARTHandle->pRxBuffer   = NULL;
        pUSARTHandle->RxLen       = 0U;
        pUSARTHandle->RxBusyState = USART_READY;
    }
}

DRV_WEAK void USART_ApplicationEventCallback(USART_Handle_t *pUSARTHandle, uint8_t AppEv)
{
    (void)pUSARTHandle;
    (void)AppEv;
}
