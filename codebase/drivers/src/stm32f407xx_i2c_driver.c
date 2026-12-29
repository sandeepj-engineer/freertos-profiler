/**
 * @file    stm32f407xx_i2c_driver.c
 * @brief   I2C driver implementation for the STM32F407xx.
 *
 * MISRA C:2012 deviation D-001 (Rule 11.4): peripheral pointers are compared
 * with the fixed-address instances of stm32f407xx.h.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "stm32f407xx_i2c_driver.h"
#include "stm32f407xx_rcc_driver.h"
#include "stm32f407xx_periph_clk.h"
#include "drv_timeout.h"
#include "cm4_core.h"

/* Overridable for host-side unit tests. */
#ifndef I2C_IS_INSTANCE
#define I2C_IS_INSTANCE(p)   (((p) == I2C1) || ((p) == I2C2) || ((p) == I2C3))
#endif

#define I2C_ADDR_MAX           (0x7FU)
#define I2C_RW_WRITE           (0U)
#define I2C_RW_READ            (1U)
#define I2C_FREQ_MASK          (0x3FU)
#define I2C_FREQ_MIN_MHZ       (2U)
#define I2C_FREQ_MAX_MHZ       (50U)
#define I2C_FM_FREQ_MIN_MHZ    (4U)
#define I2C_CCR_MASK           (0xFFFU)
#define I2C_CCR_MIN_SM         (4U)
#define I2C_CCR_MIN_FM         (1U)
#define I2C_SPEED_MAX_HZ       (400000U)
#define I2C_OAR1_BIT14         (14U)     /* "must be kept at 1 by software" */
#define I2C_TRISE_MASK         (0x3FU)
#define I2C_FM_TRISE_NS        (300U)
#define I2C_ERR_FLAGS          (I2C_FLAG_BERR | I2C_FLAG_ARLO | I2C_FLAG_AF)
#define I2C_ALL_IT_BITS        (DRV_BIT(I2C_CR2_ITBUFEN) | DRV_BIT(I2C_CR2_ITEVTEN) | DRV_BIT(I2C_CR2_ITERREN))

/* ------------------------------------------------------------------------- */
/* Private helpers                                                           */
/* ------------------------------------------------------------------------- */

typedef struct
{
    uint32_t flag;
    uint8_t  event;
} I2C_ErrMap_t;

static const I2C_ErrMap_t s_errMap[] =
{
    { I2C_FLAG_BERR,    I2C_ERROR_BERR    },
    { I2C_FLAG_ARLO,    I2C_ERROR_ARLO    },
    { I2C_FLAG_AF,      I2C_ERROR_AF      },
    { I2C_FLAG_OVR,     I2C_ERROR_OVR     },
    { I2C_FLAG_TIMEOUT, I2C_ERROR_TIMEOUT }
};

#define I2C_ERRMAP_COUNT   (sizeof(s_errMap) / sizeof(s_errMap[0]))

static bool I2C_IsHandleValid(const I2C_Handle_t *h)
{
    return (h != NULL) && (h->pI2Cx != NULL) && I2C_IS_INSTANCE(h->pI2Cx);
}

static bool I2C_IsSrValid(uint8_t sr)
{
    return (sr == I2C_ENABLE_SR) || (sr == I2C_DISABLE_SR);
}

static bool I2C_IsConfigValid(const I2C_Config_t *c)
{
    return (c->I2C_SCLspeed > 0U) && (c->I2C_SCLspeed <= I2C_SPEED_MAX_HZ) &&
           (c->I2C_DeviceAdress <= I2C_ADDR_MAX) &&
           ((c->I2C_ACKControl == I2C_ACK_ENABLE) || (c->I2C_ACKControl == I2C_ACK_DISABLE)) &&
           ((c->I2C_FMDutyCycle == I2C_FM_DUTY_2) || (c->I2C_FMDutyCycle == I2C_FM_DUTY_16_9));
}

static void I2C_GenerateStartCondition(I2C_RegDef_t *pI2Cx)
{
    CM4_SetBits(&pI2Cx->CR1, DRV_BIT(I2C_CR1_START));
}

/** ADDR is cleared by reading SR1 and then SR2. Returns SR2 (MSL, BUSY, TRA). */
static uint32_t I2C_ClearAddrFlag(const I2C_RegDef_t *pI2Cx)
{
    const uint32_t sr1 = pI2Cx->SR1;
    const uint32_t sr2 = pI2Cx->SR2;

    (void)sr1;
    return sr2;
}

static void I2C_ApplyAck(const I2C_Handle_t *h)
{
    I2C_ManageAcking(h->pI2Cx, h->I2C_Config.I2C_ACKControl);
}

static void I2C_DisableInterrupts(I2C_RegDef_t *pI2Cx)
{
    CM4_ClearBits(&pI2Cx->CR2, I2C_ALL_IT_BITS);
}

static void I2C_ClearErrorFlags(I2C_RegDef_t *pI2Cx)
{
    /* rc_w0 bits: writing 0 clears them, the other bits are unaffected. */
    pI2Cx->SR1 &= ~(I2C_FLAG_BERR | I2C_FLAG_ARLO | I2C_FLAG_AF | I2C_FLAG_OVR | I2C_FLAG_TIMEOUT);
}

static void I2C_ResetSession(I2C_Handle_t *h)
{
    CM4_ClearBits(&h->pI2Cx->CR1, DRV_BIT(I2C_CR1_POS));
    I2C_ApplyAck(h);
    h->pTxBuffer = NULL;
    h->pRxBuffer = NULL;
    h->TxLen     = 0U;
    h->RxLen     = 0U;
    h->RxSize    = 0U;
    h->TxRxState = I2C_READY;
}

/** Abort a master transfer: optionally release the bus, then reset the session. */
static void I2C_AbortTransfer(I2C_Handle_t *h, bool sendStop)
{
    if (sendStop)
    {
        I2C_GenerateStopCondition(h->pI2Cx);
    }
    I2C_DisableInterrupts(h->pI2Cx);
    I2C_ResetSession(h);
}

/** Poll an SR1 flag for up to DRV_FLAG_TIMEOUT_MS; fail fast on NACK / bus error instead of hanging. */
static Drv_Status_t I2C_WaitFlag(const I2C_RegDef_t *pI2Cx, uint32_t flagMask)
{
    Drv_Timeout_t timeout;
    uint32_t      sr1    = pI2Cx->SR1;
    Drv_Status_t  status = DRV_ERR_TIMEOUT;

    Drv_TimeoutStart(&timeout, DRV_FLAG_TIMEOUT_MS);

    while (((sr1 & flagMask) == 0U) && ((sr1 & I2C_ERR_FLAGS) == 0U) && !Drv_TimeoutExpired(&timeout))
    {
        sr1 = pI2Cx->SR1;
    }

    if ((sr1 & (flagMask | I2C_ERR_FLAGS)) == 0U)
    {
        sr1 = pI2Cx->SR1;      /* the task may have been preempted past the deadline */
    }

    if ((sr1 & flagMask) != 0U)
    {
        status = DRV_OK;
    }
    else if ((sr1 & I2C_FLAG_AF) != 0U)
    {
        status = DRV_ERR_NACK;
    }
    else if ((sr1 & (I2C_FLAG_BERR | I2C_FLAG_ARLO)) != 0U)
    {
        status = DRV_ERR_BUS;
    }
    else
    {
        /* timeout */
    }

    return status;
}

/** Atomic "if READY then BUSY": two contexts cannot both start a transfer on one handle. */
static bool I2C_TryClaim(I2C_Handle_t *h, uint8_t newState)
{
    bool           claimed = false;
    const uint32_t key     = CM4_EnterCritical();

    if (h->TxRxState == I2C_READY)
    {
        h->TxRxState = newState;
        claimed      = true;
    }
    CM4_ExitCritical(key);

    return claimed;
}

/** Bus is "busy" for us when somebody else owns it (BUSY set while we are not master). */
static bool I2C_IsBusBusyForUs(const I2C_RegDef_t *pI2Cx)
{
    const uint32_t sr2 = pI2Cx->SR2;

    return ((sr2 & DRV_BIT(I2C_SR2_BUSY)) != 0U) && ((sr2 & DRV_BIT(I2C_SR2_MSL)) == 0U);
}

static void I2C_SendAddress(I2C_RegDef_t *pI2Cx, uint8_t slaveAddr, uint32_t rw)
{
    pI2Cx->DR = ((uint32_t)slaveAddr << 1U) | rw;
}

/** START, wait SB, send address, wait ADDR. ADDR is NOT cleared here. */
static Drv_Status_t I2C_StartAndAddress(I2C_RegDef_t *pI2Cx, uint8_t slaveAddr, uint32_t rw)
{
    Drv_Status_t status = DRV_ERR_BUSY;

    if (!I2C_IsBusBusyForUs(pI2Cx))
    {
        I2C_GenerateStartCondition(pI2Cx);
        status = I2C_WaitFlag(pI2Cx, I2C_FLAG_SB);

        if (status == DRV_OK)
        {
            I2C_SendAddress(pI2Cx, slaveAddr, rw);       /* also clears SB */
            status = I2C_WaitFlag(pI2Cx, I2C_FLAG_ADDR);
        }
    }

    return status;
}

/** Common error exit of the blocking calls. */
static void I2C_Recover(I2C_Handle_t *h, Drv_Status_t status)
{
    if (status != DRV_ERR_BUSY)
    {
        /* After arbitration loss we are no longer master: no STOP to send. */
        const bool arbLost = ((h->pI2Cx->SR1 & I2C_FLAG_ARLO) != 0U);

        I2C_ClearErrorFlags(h->pI2Cx);
        I2C_AbortTransfer(h, !arbLost);
    }
    else
    {
        I2C_ResetSession(h);
    }
}

/** Receive sequences of RM0090 (master receiver, N = 1, 2 and > 2). ADDR is still pending. */
static Drv_Status_t I2C_ReceiveSequence(I2C_RegDef_t *p, uint8_t *pData, uint32_t len, bool stop)
{
    Drv_Status_t status    = DRV_OK;
    uint32_t     remaining = len;
    uint8_t     *pDst      = pData;

    if (len == 1U)
    {
        CM4_ClearBits(&p->CR1, DRV_BIT(I2C_CR1_ACK));              /* NACK the only byte      */
        const uint32_t key = CM4_EnterCritical();
        (void)I2C_ClearAddrFlag(p);
        if (stop)
        {
            I2C_GenerateStopCondition(p);
        }
        CM4_ExitCritical(key);
        status = I2C_WaitFlag(p, I2C_FLAG_RxNE);
        if (status == DRV_OK)
        {
            *pDst = (uint8_t)p->DR;
        }
    }
    else if (len == 2U)
    {
        CM4_ClearBits(&p->CR1, DRV_BIT(I2C_CR1_ACK));
        CM4_SetBits(&p->CR1, DRV_BIT(I2C_CR1_POS));              /* NACK applies to byte 2  */
        (void)I2C_ClearAddrFlag(p);
        status = I2C_WaitFlag(p, I2C_FLAG_BTF);       /* byte1 in DR, byte2 in shift register */
        if (status == DRV_OK)
        {
            if (stop)
            {
                I2C_GenerateStopCondition(p);
            }
            *pDst = (uint8_t)p->DR;
            pDst++;
            status = I2C_WaitFlag(p, I2C_FLAG_RxNE);
        }
        if (status == DRV_OK)
        {
            *pDst = (uint8_t)p->DR;
        }
    }
    else
    {
        (void)I2C_ClearAddrFlag(p);

        while ((status == DRV_OK) && (remaining > 3U))
        {
            status = I2C_WaitFlag(p, I2C_FLAG_RxNE);
            if (status == DRV_OK)
            {
                *pDst = (uint8_t)p->DR;
                pDst++;
                remaining--;
            }
        }

        if (status == DRV_OK)                         /* 3 bytes left: N-2, N-1, N */
        {
            status = I2C_WaitFlag(p, I2C_FLAG_BTF);   /* N-2 in DR, N-1 in shift register */
        }
        if (status == DRV_OK)
        {
            CM4_ClearBits(&p->CR1, DRV_BIT(I2C_CR1_ACK));          /* NACK byte N             */
            *pDst = (uint8_t)p->DR;                   /* N-2                     */
            pDst++;
            status = I2C_WaitFlag(p, I2C_FLAG_BTF);   /* N-1 in DR, N in shift register   */
        }
        if (status == DRV_OK)
        {
            if (stop)
            {
                I2C_GenerateStopCondition(p);
            }
            *pDst = (uint8_t)p->DR;                   /* N-1                     */
            pDst++;
            status = I2C_WaitFlag(p, I2C_FLAG_RxNE);
        }
        if (status == DRV_OK)
        {
            *pDst = (uint8_t)p->DR;                   /* N                       */
        }
    }

    return status;
}

/* ------------------------------------------------------------------------- */
/* Clock, init, deinit, enable                                               */
/* ------------------------------------------------------------------------- */

Drv_Status_t I2C_PeripheralClockControl(I2C_RegDef_t *pI2Cx, uint8_t EnorDi)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pI2Cx != NULL) && I2C_IS_INSTANCE(pI2Cx))
    {
        status = PERIPH_CLK_Control(pI2Cx, EnorDi);
    }

    return status;
}

static Drv_Status_t I2C_ProgramTiming(const I2C_Handle_t *h)
{
    Drv_Status_t       status  = DRV_ERR_PARAM;
    I2C_RegDef_t      *p       = h->pI2Cx;
    const uint32_t     pclk1   = RCC_GetPCLK1Value();
    const uint32_t     freqMHz = pclk1 / 1000000U;
    const uint32_t     speed   = h->I2C_Config.I2C_SCLspeed;
    const uint32_t     duty    = h->I2C_Config.I2C_FMDutyCycle;
    const bool         fast    = (speed > I2C_SC_SPEED_SM);

    if ((freqMHz >= I2C_FREQ_MIN_MHZ) && (freqMHz <= I2C_FREQ_MAX_MHZ) &&
        ((!fast) || (freqMHz >= I2C_FM_FREQ_MIN_MHZ)))
    {
        uint32_t divisor;
        uint32_t ccr;
        uint32_t trise;
        uint32_t ccrReg;

        if (!fast)
        {
            divisor = 2U * speed;                      /* Thigh = Tlow                 */
        }
        else if (duty == I2C_FM_DUTY_2)
        {
            divisor = 3U * speed;                      /* Tlow = 2 * Thigh             */
        }
        else
        {
            divisor = 25U * speed;                     /* Tlow/Thigh = 16/9            */
        }

        ccr = (pclk1 + divisor - 1U) / divisor;        /* round up: SCL never exceeds the request */

        if ((ccr >= (fast ? I2C_CCR_MIN_FM : I2C_CCR_MIN_SM)) && (ccr <= I2C_CCR_MASK))
        {
            /* freqMHz * 300 cannot overflow: the original PCLK1 * 300 did (>14.3 MHz). */
            trise  = fast ? (((freqMHz * I2C_FM_TRISE_NS) / 1000U) + 1U) : (freqMHz + 1U);
            ccrReg = ccr;
            if (fast)
            {
                ccrReg |= DRV_BIT(I2C_CCR_FS) | (duty << I2C_CCR_DUTY);
            }

            p->CR1   = 0U;                              /* PE = 0: required to write CCR/TRISE */
            p->CR2   = freqMHz & I2C_FREQ_MASK;
            p->OAR1  = ((uint32_t)h->I2C_Config.I2C_DeviceAdress << 1U) | DRV_BIT(I2C_OAR1_BIT14);
            p->CCR   = ccrReg;
            p->TRISE = trise & I2C_TRISE_MASK;
            status   = DRV_OK;
        }
    }

    return status;
}

Drv_Status_t I2C_Init(I2C_Handle_t *pI2CHandle)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (I2C_IsHandleValid(pI2CHandle) && I2C_IsConfigValid(&pI2CHandle->I2C_Config))
    {
        status = PERIPH_CLK_Control(pI2CHandle->pI2Cx, ENABLE);

        if (status == DRV_OK)
        {
            status = I2C_ProgramTiming(pI2CHandle);
        }
        if (status == DRV_OK)
        {
            /* The original left these uninitialised unless the application zeroed the handle. */
            pI2CHandle->TxRxState = I2C_READY;
            pI2CHandle->pTxBuffer = NULL;
            pI2CHandle->pRxBuffer = NULL;
            pI2CHandle->TxLen     = 0U;
            pI2CHandle->RxLen     = 0U;
            pI2CHandle->RxSize    = 0U;
            pI2CHandle->DevAddr   = 0U;
            pI2CHandle->Sr        = I2C_DISABLE_SR;
        }
    }

    return status;
}

Drv_Status_t I2C_DeInit(I2C_RegDef_t *pI2Cx)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pI2Cx != NULL) && I2C_IS_INSTANCE(pI2Cx))
    {
        status = PERIPH_CLK_Reset(pI2Cx);
    }

    return status;
}

Drv_Status_t I2C_Enable(I2C_Handle_t *pI2CHandle)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (I2C_IsHandleValid(pI2CHandle))
    {
        CM4_SetBits(&pI2CHandle->pI2Cx->CR1, DRV_BIT(I2C_CR1_PE));
        I2C_ApplyAck(pI2CHandle);      /* ACK is cleared by hardware while PE = 0 */
        status = DRV_OK;
    }

    return status;
}

/* ------------------------------------------------------------------------- */
/* Blocking master                                                           */
/* ------------------------------------------------------------------------- */

Drv_Status_t I2C_MasterSendData(I2C_Handle_t *pI2CHandle, const uint8_t *pTxBuffer,
                                uint32_t Len, uint8_t SlaveAddr, uint8_t Sr)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (I2C_IsHandleValid(pI2CHandle) && (pTxBuffer != NULL) && (Len > 0U) &&
        (SlaveAddr <= I2C_ADDR_MAX) && I2C_IsSrValid(Sr))
    {
        if (!I2C_TryClaim(pI2CHandle, I2C_BUSY_IN_TX))
        {
            status = DRV_ERR_BUSY;
        }
        else
        {
            I2C_RegDef_t  *p         = pI2CHandle->pI2Cx;
            const uint8_t *pData     = pTxBuffer;
            uint32_t       remaining = Len;

            status = I2C_StartAndAddress(p, SlaveAddr, I2C_RW_WRITE);

            if (status == DRV_OK)
            {
                (void)I2C_ClearAddrFlag(p);           /* releases SCL stretching */

                while ((status == DRV_OK) && (remaining > 0U))
                {
                    status = I2C_WaitFlag(p, I2C_FLAG_TxE);
                    if (status == DRV_OK)
                    {
                        p->DR = *pData;
                        pData++;
                        remaining--;
                    }
                }
            }
            if (status == DRV_OK)
            {
                status = I2C_WaitFlag(p, I2C_FLAG_TxE);
            }
            if (status == DRV_OK)
            {
                status = I2C_WaitFlag(p, I2C_FLAG_BTF);   /* DR and shift register empty */
            }

            if (status == DRV_OK)
            {
                if (Sr == I2C_DISABLE_SR)
                {
                    I2C_GenerateStopCondition(p);
                }
                pI2CHandle->TxRxState = I2C_READY;
            }
            else
            {
                I2C_Recover(pI2CHandle, status);
            }
        }
    }

    return status;
}

Drv_Status_t I2C_MasterReceiveData(I2C_Handle_t *pI2CHandle, uint8_t *pRxBuffer,
                                   uint32_t Len, uint8_t SlaveAddr, uint8_t Sr)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (I2C_IsHandleValid(pI2CHandle) && (pRxBuffer != NULL) && (Len > 0U) &&
        (SlaveAddr <= I2C_ADDR_MAX) && I2C_IsSrValid(Sr))
    {
        if (!I2C_TryClaim(pI2CHandle, I2C_BUSY_IN_RX))
        {
            status = DRV_ERR_BUSY;
        }
        else
        {
            I2C_RegDef_t *p = pI2CHandle->pI2Cx;

            CM4_ClearBits(&p->CR1, DRV_BIT(I2C_CR1_POS));
            CM4_SetBits(&p->CR1, DRV_BIT(I2C_CR1_ACK));          /* ACK must be 1 before the transfer starts */

            status = I2C_StartAndAddress(p, SlaveAddr, I2C_RW_READ);

            if (status == DRV_OK)
            {
                status = I2C_ReceiveSequence(p, pRxBuffer, Len, (Sr == I2C_DISABLE_SR));
            }

            if (status == DRV_OK)
            {
                I2C_ResetSession(pI2CHandle);        /* clears POS, restores ACK, state READY */
            }
            else
            {
                I2C_Recover(pI2CHandle, status);
            }
        }
    }

    return status;
}

/* ------------------------------------------------------------------------- */
/* Slave data helpers                                                        */
/* ------------------------------------------------------------------------- */

void I2C_SlaveSendData(I2C_RegDef_t *pI2Cx, uint8_t data)
{
    if (pI2Cx != NULL)
    {
        pI2Cx->DR = data;
    }
}

uint8_t I2C_SlaveReceiveData(I2C_RegDef_t *pI2Cx)
{
    uint8_t value = 0U;

    if (pI2Cx != NULL)
    {
        value = (uint8_t)pI2Cx->DR;
    }

    return value;
}

/* ------------------------------------------------------------------------- */
/* Interrupt-driven master                                                   */
/* ------------------------------------------------------------------------- */

/** Bus check + START. The handle was already claimed (state set) by the caller. */
static Drv_Status_t I2C_BeginIT(I2C_Handle_t *h, uint8_t slaveAddr, uint8_t sr)
{
    Drv_Status_t status = DRV_ERR_BUSY;

    if (!I2C_IsBusBusyForUs(h->pI2Cx))          /* otherwise another master owns the bus */
    {
        h->DevAddr = slaveAddr;
        h->Sr      = sr;

        CM4_ClearBits(&h->pI2Cx->CR1, DRV_BIT(I2C_CR1_POS));
        CM4_SetBits(&h->pI2Cx->CR1, DRV_BIT(I2C_CR1_ACK));

        I2C_GenerateStartCondition(h->pI2Cx);   /* SB interrupt sends the address */
        CM4_SetBits(&h->pI2Cx->CR2, I2C_ALL_IT_BITS);
        status = DRV_OK;
    }

    return status;
}

Drv_Status_t I2C_MasterSendDataIT(I2C_Handle_t *pI2CHandle, const uint8_t *pTxBuffer,
                                  uint32_t Len, uint8_t SlaveAddr, uint8_t Sr)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (I2C_IsHandleValid(pI2CHandle) && (pTxBuffer != NULL) && (Len > 0U) &&
        (SlaveAddr <= I2C_ADDR_MAX) && I2C_IsSrValid(Sr))
    {
        if (!I2C_TryClaim(pI2CHandle, I2C_BUSY_IN_TX))   /* claim BEFORE touching the handle */
        {
            status = DRV_ERR_BUSY;
        }
        else
        {
            pI2CHandle->pTxBuffer = pTxBuffer;
            pI2CHandle->TxLen     = Len;
            status = I2C_BeginIT(pI2CHandle, SlaveAddr, Sr);
            if (status != DRV_OK)
            {
                I2C_ResetSession(pI2CHandle);            /* release the claim */
            }
        }
    }

    return status;
}

Drv_Status_t I2C_MasterReceiveDataIT(I2C_Handle_t *pI2CHandle, uint8_t *pRxBuffer,
                                     uint32_t Len, uint8_t SlaveAddr, uint8_t Sr)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (I2C_IsHandleValid(pI2CHandle) && (pRxBuffer != NULL) && (Len > 0U) &&
        (SlaveAddr <= I2C_ADDR_MAX) && I2C_IsSrValid(Sr))
    {
        if (!I2C_TryClaim(pI2CHandle, I2C_BUSY_IN_RX))
        {
            status = DRV_ERR_BUSY;
        }
        else
        {
            pI2CHandle->pRxBuffer = pRxBuffer;
            pI2CHandle->RxLen     = Len;
            pI2CHandle->RxSize    = Len;
            status = I2C_BeginIT(pI2CHandle, SlaveAddr, Sr);
            if (status != DRV_OK)
            {
                I2C_ResetSession(pI2CHandle);
            }
        }
    }

    return status;
}

void I2C_CloseSendData(I2C_Handle_t *pI2CHandle)
{
    if (I2C_IsHandleValid(pI2CHandle))
    {
        I2C_DisableInterrupts(pI2CHandle->pI2Cx);
        I2C_ResetSession(pI2CHandle);
    }
}

void I2C_CloseReceiveData(I2C_Handle_t *pI2CHandle)
{
    if (I2C_IsHandleValid(pI2CHandle))
    {
        I2C_DisableInterrupts(pI2CHandle->pI2Cx);
        I2C_ResetSession(pI2CHandle);       /* clears POS and restores ACK */
    }
}

/* ------------------------------------------------------------------------- */
/* Event interrupt                                                           */
/* ------------------------------------------------------------------------- */

static void I2C_IsrAddr(I2C_Handle_t *h, uint32_t *pSr2)
{
    I2C_RegDef_t *p = h->pI2Cx;

    /* Master receiver: ACK/POS must be programmed BEFORE ADDR is cleared. The
     * mode is taken from the handle state: reading SR2 here would clear ADDR early. */
    if (h->TxRxState == I2C_BUSY_IN_RX)
    {
        if (h->RxSize == 1U)
        {
            CM4_ClearBits(&p->CR1, DRV_BIT(I2C_CR1_ACK));
            const uint32_t key = CM4_EnterCritical();
            *pSr2 = I2C_ClearAddrFlag(p);
            if (h->Sr == I2C_DISABLE_SR)
            {
                I2C_GenerateStopCondition(p);
            }
            CM4_ExitCritical(key);
        }
        else if (h->RxSize == 2U)
        {
            CM4_ClearBits(&p->CR1, DRV_BIT(I2C_CR1_ACK));
            CM4_SetBits(&p->CR1, DRV_BIT(I2C_CR1_POS));
            CM4_ClearBits(&p->CR2, DRV_BIT(I2C_CR2_ITBUFEN));   /* only BTF is needed for 2 bytes */
            *pSr2 = I2C_ClearAddrFlag(p);
        }
        else
        {
            *pSr2 = I2C_ClearAddrFlag(p);
        }
    }
    else
    {
        *pSr2 = I2C_ClearAddrFlag(p);               /* master transmitter or slave */
    }
}

static void I2C_IsrBtf(I2C_Handle_t *h)
{
    I2C_RegDef_t *p = h->pI2Cx;

    if (h->TxRxState == I2C_BUSY_IN_TX)
    {
        if (((p->SR1 & I2C_FLAG_TxE) != 0U) && (h->TxLen == 0U))
        {
            if (h->Sr == I2C_DISABLE_SR)
            {
                I2C_GenerateStopCondition(p);
            }
            I2C_CloseSendData(h);
            I2C_ApplicationEventCallback(h, I2C_EV_TX_CMPLT);
        }
    }
    else if (h->TxRxState == I2C_BUSY_IN_RX)
    {
        if (h->RxLen == 3U)                          /* N-2 in DR, N-1 in shift register */
        {
            CM4_ClearBits(&p->CR1, DRV_BIT(I2C_CR1_ACK));
            *h->pRxBuffer = (uint8_t)p->DR;
            h->pRxBuffer++;
            h->RxLen = 2U;
        }
        else if (h->RxLen == 2U)                     /* last two bytes available         */
        {
            if (h->Sr == I2C_DISABLE_SR)
            {
                I2C_GenerateStopCondition(p);
            }
            *h->pRxBuffer = (uint8_t)p->DR;
            h->pRxBuffer++;
            *h->pRxBuffer = (uint8_t)p->DR;
            h->RxLen = 0U;
            I2C_CloseReceiveData(h);
            I2C_ApplicationEventCallback(h, I2C_EV_RX_CMPLT);
        }
        else
        {
            /* nothing to do */
        }
    }
    else
    {
        /* slave: data is moved from the TXE/RXNE branches */
    }
}

static void I2C_MasterTxe(I2C_Handle_t *h)
{
    if (h->TxLen > 0U)
    {
        h->pI2Cx->DR = *h->pTxBuffer;
        h->pTxBuffer++;
        h->TxLen--;
    }
    if (h->TxLen == 0U)
    {
        CM4_ClearBits(&h->pI2Cx->CR2, DRV_BIT(I2C_CR2_ITBUFEN));  /* stop TXE interrupts, BTF closes the transfer */
    }
}

static void I2C_MasterRxne(I2C_Handle_t *h)
{
    if (h->RxLen == 1U)                              /* single byte transfer */
    {
        *h->pRxBuffer = (uint8_t)h->pI2Cx->DR;
        h->RxLen = 0U;
        I2C_CloseReceiveData(h);
        I2C_ApplicationEventCallback(h, I2C_EV_RX_CMPLT);
    }
    else if (h->RxLen > 3U)
    {
        *h->pRxBuffer = (uint8_t)h->pI2Cx->DR;
        h->pRxBuffer++;
        h->RxLen--;
        if (h->RxLen == 3U)
        {
            CM4_ClearBits(&h->pI2Cx->CR2, DRV_BIT(I2C_CR2_ITBUFEN));   /* last three bytes: BTF sequence */
        }
    }
    else
    {
        CM4_ClearBits(&h->pI2Cx->CR2, DRV_BIT(I2C_CR2_ITBUFEN));
    }
}

void I2C_EV_IRQHandling(I2C_Handle_t *pI2CHandle)
{
    if (I2C_IsHandleValid(pI2CHandle))
    {
        I2C_RegDef_t  *p          = pI2CHandle->pI2Cx;
        const bool     evtEn      = ((p->CR2 & DRV_BIT(I2C_CR2_ITEVTEN)) != 0U);
        const bool     bufEn      = ((p->CR2 & DRV_BIT(I2C_CR2_ITBUFEN)) != 0U);
        /* Master or slave is decided ONCE, on entry. A master transfer can close (state ->
         * READY) in the BTF branch of this very call; reading the state again afterwards made
         * the left-over TXE flag look like a slave event and raised a spurious DATA_REQ. */
        const uint8_t  entryState = pI2CHandle->TxRxState;
        uint32_t       sr1        = p->SR1;
        uint32_t       sr2        = 0U;
        bool           sr2Ok      = false;

        if (evtEn)
        {
            if ((sr1 & I2C_FLAG_SB) != 0U)                       /* master: address phase */
            {
                if (entryState == I2C_BUSY_IN_TX)
                {
                    I2C_SendAddress(p, pI2CHandle->DevAddr, I2C_RW_WRITE);
                }
                else if (entryState == I2C_BUSY_IN_RX)
                {
                    I2C_SendAddress(p, pI2CHandle->DevAddr, I2C_RW_READ);
                }
                else
                {
                    /* SB never set in slave mode */
                }
            }
            if ((sr1 & I2C_FLAG_ADDR) != 0U)
            {
                I2C_IsrAddr(pI2CHandle, &sr2);
                sr2Ok = true;
            }
            if ((sr1 & I2C_FLAG_BTF) != 0U)
            {
                I2C_IsrBtf(pI2CHandle);
            }
            if ((sr1 & I2C_FLAG_STOPF) != 0U)                    /* slave only */
            {
                const uint32_t cr1 = p->CR1;

                p->CR1 = cr1;                                    /* SR1 read + CR1 write clears STOPF */
                I2C_ApplicationEventCallback(pI2CHandle, I2C_EV_STOP);
            }
        }

        if (evtEn && bufEn)
        {
            sr1 = p->SR1;                                        /* flags may have changed above */

            if ((sr1 & I2C_FLAG_ADDR) == 0U)                     /* never read SR2 with ADDR pending */
            {
                if ((sr1 & I2C_FLAG_TxE) != 0U)
                {
                    if (entryState == I2C_BUSY_IN_TX)
                    {
                        if (pI2CHandle->TxRxState == I2C_BUSY_IN_TX)   /* not closed by BTF just now */
                        {
                            I2C_MasterTxe(pI2CHandle);
                        }
                    }
                    else if (entryState == I2C_READY)
                    {
                        sr2   = sr2Ok ? sr2 : p->SR2;
                        sr2Ok = true;
                        if ((sr2 & DRV_BIT(I2C_SR2_TRA)) != 0U)  /* slave transmitter */
                        {
                            I2C_ApplicationEventCallback(pI2CHandle, I2C_EV_DATA_REQ);
                        }
                    }
                    else
                    {
                        /* master receiver: TXE is irrelevant */
                    }
                }

                if ((p->SR1 & I2C_FLAG_RxNE) != 0U)
                {
                    if (entryState == I2C_BUSY_IN_RX)
                    {
                        if (pI2CHandle->TxRxState == I2C_BUSY_IN_RX)
                        {
                            I2C_MasterRxne(pI2CHandle);
                        }
                    }
                    else if (entryState == I2C_READY)
                    {
                        sr2 = sr2Ok ? sr2 : p->SR2;
                        if ((sr2 & DRV_BIT(I2C_SR2_TRA)) == 0U)  /* slave receiver */
                        {
                            I2C_ApplicationEventCallback(pI2CHandle, I2C_EV_DATA_RCV);
                        }
                    }
                    else
                    {
                        /* master transmitter: RXNE is irrelevant */
                    }
                }
            }
        }
    }
}

/* ------------------------------------------------------------------------- */
/* Error interrupt                                                           */
/* ------------------------------------------------------------------------- */

void I2C_ER_IRQHandling(I2C_Handle_t *pI2CHandle)
{
    if (I2C_IsHandleValid(pI2CHandle))
    {
        I2C_RegDef_t *p = pI2CHandle->pI2Cx;

        if ((p->CR2 & DRV_BIT(I2C_CR2_ITERREN)) != 0U)
        {
            size_t i;

            for (i = 0U; i < I2C_ERRMAP_COUNT; i++)
            {
                if ((p->SR1 & s_errMap[i].flag) != 0U)
                {
                    p->SR1 &= ~s_errMap[i].flag;

                    /* A failed master transfer must not leave the driver stuck in BUSY. */
                    if (pI2CHandle->TxRxState != I2C_READY)
                    {
                        I2C_AbortTransfer(pI2CHandle, (s_errMap[i].flag != I2C_FLAG_ARLO));
                    }
                    I2C_ApplicationEventCallback(pI2CHandle, s_errMap[i].event);
                }
            }
        }
    }
}

/* ------------------------------------------------------------------------- */
/* Small control APIs                                                        */
/* ------------------------------------------------------------------------- */

Drv_Status_t I2C_PeripheralControl(I2C_RegDef_t *pI2Cx, uint8_t EnorDi)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (pI2Cx != NULL)
    {
        if (EnorDi == ENABLE)
        {
            CM4_SetBits(&pI2Cx->CR1, DRV_BIT(I2C_CR1_PE));
            status = DRV_OK;
        }
        else if (EnorDi == DISABLE)
        {
            CM4_ClearBits(&pI2Cx->CR1, DRV_BIT(I2C_CR1_PE));
            status = DRV_OK;
        }
        else
        {
            /* DRV_ERR_PARAM */
        }
    }

    return status;
}

uint8_t I2C_GetFlagStatus(const I2C_RegDef_t *pI2Cx, uint32_t FlagName)
{
    uint8_t flag = (uint8_t)FLAG_RESET;

    if ((pI2Cx != NULL) && ((pI2Cx->SR1 & FlagName) != 0U))
    {
        flag = (uint8_t)FLAG_SET;
    }

    return flag;
}

void I2C_ManageAcking(I2C_RegDef_t *pI2Cx, uint8_t EnorDi)
{
    if (pI2Cx != NULL)
    {
        if (EnorDi == I2C_ACK_ENABLE)
        {
            CM4_SetBits(&pI2Cx->CR1, DRV_BIT(I2C_CR1_ACK));
        }
        else
        {
            CM4_ClearBits(&pI2Cx->CR1, DRV_BIT(I2C_CR1_ACK));
        }
    }
}

void I2C_GenerateStopCondition(I2C_RegDef_t *pI2Cx)
{
    if (pI2Cx != NULL)
    {
        CM4_SetBits(&pI2Cx->CR1, DRV_BIT(I2C_CR1_STOP));
    }
}

void I2C_SlaveEnableDisableCallbackEvents(I2C_RegDef_t *pI2Cx, uint8_t EnorDi)
{
    if (pI2Cx != NULL)
    {
        if (EnorDi == ENABLE)
        {
            CM4_SetBits(&pI2Cx->CR2, I2C_ALL_IT_BITS);
        }
        else if (EnorDi == DISABLE)
        {
            CM4_ClearBits(&pI2Cx->CR2, I2C_ALL_IT_BITS);
        }
        else
        {
            /* ignored */
        }
    }
}

DRV_WEAK void I2C_ApplicationEventCallback(I2C_Handle_t *pI2CHandle, uint8_t AppEv)
{
    (void)pI2CHandle;
    (void)AppEv;
}
