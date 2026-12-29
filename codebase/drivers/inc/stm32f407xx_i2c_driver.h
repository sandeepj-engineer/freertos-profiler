/**
 * @file    stm32f407xx_i2c_driver.h
 * @brief   I2C driver for the STM32F407xx (master and slave, polling and interrupt).
 *
 * Layer: DRIVER MODULE (uses common, cortex_m4, device and platform only).
 *
 * Usage notes
 *  - Configure SCL/SDA with GPIO_Init(): GPIO_MODE_ALTFN, alternate function 4,
 *    open-drain, pull-up (external pull-ups recommended). See REVIEW.md.
 *  - Call I2C_Init(), then I2C_Enable(). I2C_Enable() sets PE and applies the
 *    configured ACK state (ACK cannot be set while PE = 0).
 *  - Blocking calls are bounded by DRV_POLL_TIMEOUT and return a Drv_Status_t.
 *  - Interrupt mode: route the I2Cx_EV and I2Cx_ER vectors to
 *    I2C_EV_IRQHandling() / I2C_ER_IRQHandling(), and enable both IRQ lines
 *    with I2C_IRQInterruptConfig() at a high priority (the receive sequence of
 *    the RM is time-critical).
 */

#ifndef STM32F407XX_I2C_DRIVER_H_
#define STM32F407XX_I2C_DRIVER_H_

#include <stdint.h>
#include "regs/i2c_regs.h"
#include "stm32f407xx_irq.h"
#include "drv_common.h"
#include "stm32f407xx_nvic_driver.h"
#include "Std_Types.h"

/** @brief I2C configuration. */
typedef struct
{
    uint32_t I2C_SCLspeed;      /**< SCL in Hz: 1..100000 standard mode, 100001..400000 fast mode */
    uint8_t  I2C_DeviceAdress;  /**< Own 7-bit address (slave mode). Name kept for source compatibility. */
    uint8_t  I2C_ACKControl;    /**< I2C_ACK_ENABLE / I2C_ACK_DISABLE */
    uint8_t  I2C_FMDutyCycle;   /**< I2C_FM_DUTY_2 / I2C_FM_DUTY_16_9 (fast mode only) */
} I2C_Config_t;

/** @brief I2C handle. State and length fields are volatile: they change in the ISR. */
typedef struct
{
    I2C_RegDef_t      *pI2Cx;
    I2C_Config_t       I2C_Config;
    const uint8_t     *pTxBuffer;
    uint8_t           *pRxBuffer;
    volatile uint32_t  TxLen;       /**< bytes still to send    */
    volatile uint32_t  RxLen;       /**< bytes still to receive */
    volatile uint8_t   TxRxState;   /**< I2C_READY / I2C_BUSY_IN_RX / I2C_BUSY_IN_TX */
    uint8_t            DevAddr;     /**< 7-bit slave address of the current master transfer */
    uint32_t           RxSize;      /**< total bytes of the current reception */
    uint8_t            Sr;          /**< I2C_ENABLE_SR: keep the bus (no STOP) after the transfer */
} I2C_Handle_t;

/** @name Application states */
/**@{*/
#define I2C_READY           (0U)
#define I2C_BUSY_IN_RX      (1U)
#define I2C_BUSY_IN_TX      (2U)
/**@}*/

/** @name SCL speed */
/**@{*/
#define I2C_SC_SPEED_SM     (100000U)
#define I2C_SC_SPEED_FM2K   (200000U)
#define I2C_SC_SPEED_FM4K   (400000U)
/**@}*/

/** @name ACK control */
/**@{*/
#define I2C_ACK_ENABLE      (1U)
#define I2C_ACK_DISABLE     (0U)
/**@}*/

/** @name Fast-mode duty cycle */
/**@{*/
#define I2C_FM_DUTY_2       (0U)    /**< Tlow / Thigh = 2    */
#define I2C_FM_DUTY_16_9    (1U)    /**< Tlow / Thigh = 16/9 */
/**@}*/

/** @name SR1 flags (masks) */
/**@{*/
#define I2C_FLAG_SB         ((uint32_t)1U << I2C_SR1_SB)
#define I2C_FLAG_ADDR       ((uint32_t)1U << I2C_SR1_ADDR)
#define I2C_FLAG_BTF        ((uint32_t)1U << I2C_SR1_BTF)
#define I2C_FLAG_ADD10      ((uint32_t)1U << I2C_SR1_ADD10)
#define I2C_FLAG_STOPF      ((uint32_t)1U << I2C_SR1_STOPF)
#define I2C_FLAG_RxNE       ((uint32_t)1U << I2C_SR1_RxNE)
#define I2C_FLAG_TxE        ((uint32_t)1U << I2C_SR1_TxE)
#define I2C_FLAG_BERR       ((uint32_t)1U << I2C_SR1_BERR)
#define I2C_FLAG_ARLO       ((uint32_t)1U << I2C_SR1_ARLO)
#define I2C_FLAG_AF         ((uint32_t)1U << I2C_SR1_AF)
#define I2C_FLAG_OVR        ((uint32_t)1U << I2C_SR1_OVR)
#define I2C_FLAG_PECERR     ((uint32_t)1U << I2C_SR1_PECERR)
#define I2C_FLAG_TIMEOUT    ((uint32_t)1U << I2C_SR1_TIMEOUT)
#define I2C_FLAG_SMBALERT   ((uint32_t)1U << I2C_SR1_SMBALERT)
/**@}*/

/**
 * @name Repeated start
 * I2C_ENABLE_SR  : no STOP at the end of the transfer; the next transfer starts with a repeated START.
 * I2C_DISABLE_SR : generate STOP at the end of the transfer.
 */
/**@{*/
#define I2C_ENABLE_SR       SET
#define I2C_DISABLE_SR      RESET
/**@}*/

/** @name Application events passed to I2C_ApplicationEventCallback() */
/**@{*/
#define I2C_EV_TX_CMPLT     (0U)
#define I2C_EV_RX_CMPLT     (1U)
#define I2C_EV_STOP         (2U)
#define I2C_ERROR_BERR      (3U)
#define I2C_ERROR_ARLO      (4U)
#define I2C_ERROR_AF        (5U)
#define I2C_ERROR_OVR       (6U)
#define I2C_ERROR_TIMEOUT   (7U)
#define I2C_EV_DATA_REQ     (8U)    /**< slave transmitter: write the next byte with I2C_SlaveSendData() */
#define I2C_EV_DATA_RCV     (9U)    /**< slave receiver: read the byte with I2C_SlaveReceiveData()       */
/**@}*/

/** @brief Enable or disable the I2C bus clock. */
Drv_Status_t I2C_PeripheralClockControl(I2C_RegDef_t *pI2Cx, uint8_t EnorDi);
/** @brief Legacy name of I2C_PeripheralClockControl(). */
#define I2C_PeriClockControl    I2C_PeripheralClockControl

/**
 * @brief  Configure timing (CR2.FREQ, CCR, TRISE) and own address. Leaves PE = 0.
 * @return DRV_ERR_PARAM for an invalid configuration or if PCLK1 is outside the
 *         range the requested mode supports (nothing is written in that case).
 */
Drv_Status_t I2C_Init(I2C_Handle_t *pI2CHandle);

/** @brief Reset the peripheral through RCC. */
Drv_Status_t I2C_DeInit(I2C_RegDef_t *pI2Cx);

/** @brief Set PE and apply the configured ACK state. Call after I2C_Init(). */
Drv_Status_t I2C_Enable(I2C_Handle_t *pI2CHandle);

/**
 * @brief  Blocking master transmit.
 * @return DRV_OK, DRV_ERR_BUSY, DRV_ERR_NACK (slave absent or refused),
 *         DRV_ERR_BUS, DRV_ERR_TIMEOUT or DRV_ERR_PARAM. On any error the bus is
 *         released (STOP) and the handle returns to I2C_READY.
 */
Drv_Status_t I2C_MasterSendData(I2C_Handle_t *pI2CHandle, const uint8_t *pTxBuffer,
                                uint32_t Len, uint8_t SlaveAddr, uint8_t Sr);

/**
 * @brief  Blocking master receive. Uses the receive sequences of RM0090 for
 *         1, 2 and more than 2 bytes (NACK on the last byte, STOP timing).
 */
Drv_Status_t I2C_MasterReceiveData(I2C_Handle_t *pI2CHandle, uint8_t *pRxBuffer,
                                   uint32_t Len, uint8_t SlaveAddr, uint8_t Sr);

/** @brief Slave transmitter: load one byte (call from I2C_EV_DATA_REQ). */
void    I2C_SlaveSendData(I2C_RegDef_t *pI2Cx, uint8_t data);
/** @brief Slave receiver: read one byte (call from I2C_EV_DATA_RCV). */
uint8_t I2C_SlaveReceiveData(I2C_RegDef_t *pI2Cx);

/**
 * @brief  Start an interrupt-driven master transmit.
 * @return DRV_OK if started, DRV_ERR_BUSY if a transfer is in progress,
 *         DRV_ERR_PARAM for bad arguments. Completion: I2C_EV_TX_CMPLT.
 */
Drv_Status_t I2C_MasterSendDataIT(I2C_Handle_t *pI2CHandle, const uint8_t *pTxBuffer,
                                  uint32_t Len, uint8_t SlaveAddr, uint8_t Sr);

/** @brief Start an interrupt-driven master receive. Completion: I2C_EV_RX_CMPLT. */
Drv_Status_t I2C_MasterReceiveDataIT(I2C_Handle_t *pI2CHandle, uint8_t *pRxBuffer,
                                     uint32_t Len, uint8_t SlaveAddr, uint8_t Sr);

/** @brief Finish a transmission: disable I2C interrupts, state -> I2C_READY. */
void I2C_CloseSendData(I2C_Handle_t *pI2CHandle);
/** @brief Finish a reception: disable interrupts, restore ACK/POS, state -> I2C_READY. */
void I2C_CloseReceiveData(I2C_Handle_t *pI2CHandle);

/** @brief Enable/disable an IRQ line. Inline wrapper over the NVIC driver (no duplicated code). */
static inline Drv_Status_t I2C_IRQInterruptConfig(uint8_t IRQNumber, uint8_t EnorDi)
{
    return CM4_NVIC_Control(IRQNumber, EnorDi);
}

/** @brief Set an IRQ priority 0..15. Inline wrapper over the NVIC driver. */
static inline Drv_Status_t I2C_IRQPriorityConfig(uint8_t IRQNumber, uint8_t IRQPriority)
{
    return CM4_NVIC_SetPriority(IRQNumber, IRQPriority);
}

/** @brief Call from the I2Cx_EV interrupt vector. */
void I2C_EV_IRQHandling(I2C_Handle_t *pI2CHandle);
/** @brief Call from the I2Cx_ER interrupt vector. Aborts an active master transfer. */
void I2C_ER_IRQHandling(I2C_Handle_t *pI2CHandle);

/** @brief Set or clear PE. Prefer I2C_Enable() to enable. DRV_ERR_PARAM for a NULL port or bad EnorDi. */
Drv_Status_t I2C_PeripheralControl(I2C_RegDef_t *pI2Cx, uint8_t EnorDi);
/** @brief Returns FLAG_SET or FLAG_RESET for an SR1 flag mask. */
uint8_t I2C_GetFlagStatus(const I2C_RegDef_t *pI2Cx, uint32_t FlagName);
/** @brief Set or clear the ACK bit. */
void    I2C_ManageAcking(I2C_RegDef_t *pI2Cx, uint8_t EnorDi);
/** @brief Request a STOP condition. */
void    I2C_GenerateStopCondition(I2C_RegDef_t *pI2Cx);
/** @brief Slave mode: enable/disable error, event and buffer interrupts together. */
void    I2C_SlaveEnableDisableCallbackEvents(I2C_RegDef_t *pI2Cx, uint8_t EnorDi);

/** @brief Weak application callback. Override it in the application. */
void I2C_ApplicationEventCallback(I2C_Handle_t *pI2CHandle, uint8_t AppEv);

#endif /* STM32F407XX_I2C_DRIVER_H_ */
