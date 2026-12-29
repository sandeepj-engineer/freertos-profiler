/**
 * @file    stm32f407xx_usart_driver.h
 * @brief   USART/UART driver for the STM32F407xx (polling and interrupt).
 *
 * Layer: DRIVER MODULE (uses common, cortex_m4, device and platform only).
 *
 * Usage notes
 *  - Configure TX/RX (and CTS/RTS) with GPIO_Init(): GPIO_MODE_ALTFN, AF7 for
 *    USART1-3, AF8 for UART4/5/USART6. See REVIEW.md for the pin table.
 *  - Call USART_Init() (leaves UE = 0), then USART_PeripheralControl(ENABLE).
 *  - Len is always a number of BYTES of the buffer. In 9-bit mode without
 *    parity every frame uses two bytes (little-endian) and Len must be even.
 *  - Interrupt transmit completes (USART_EVENT_TX_CMPLT) when the last frame
 *    has fully left the shift register (TC), not when it was loaded.
 *  - A receive error (parity, framing, noise, overrun) aborts the running
 *    interrupt reception and is reported through the callback.
 */

#ifndef STM32F407XX_USART_DRIVER_H_
#define STM32F407XX_USART_DRIVER_H_

#include <stdint.h>
#include "regs/usart_regs.h"
#include "stm32f407xx_irq.h"
#include "drv_common.h"
#include "stm32f407xx_nvic_driver.h"
#include "Std_Types.h"

/** @brief Time-out of one flag wait while transmitting (milliseconds). Override with -D. */
#ifndef USART_TX_TIMEOUT_MS
#define USART_TX_TIMEOUT_MS   (100U)
#endif
/** @brief Time-out while waiting for each received frame (milliseconds). Override with -D. */
#ifndef USART_RX_TIMEOUT_MS
#define USART_RX_TIMEOUT_MS   (1000U)
#endif

/** @brief USART configuration. */
typedef struct
{
    uint8_t  USART_Mode;            /**< USART_MODE_ONLY_TX / _ONLY_RX / _TXRX     */
    uint32_t USART_Baud;            /**< Baud rate in bit/s. Was uint8_t: the baud macros were truncated to 0..255. */
    uint8_t  USART_NoOfStopBits;    /**< USART_STOPBITS_*                          */
    uint8_t  USART_WordLength;      /**< USART_WORDLEN_8BITS / _9BITS              */
    uint8_t  USART_ParityControl;   /**< USART_PARITY_*                            */
    uint8_t  USART_HWFlowControl;   /**< USART_HW_FLOW_CTRL_* (not on UART4/UART5) */
} USART_Config_t;

/** @brief USART handle. State and length fields are volatile: they change in the ISR. */
typedef struct
{
    USART_RegDef_t    *pUSARTx;
    USART_Config_t     USART_Config;
    const uint8_t     *pTxBuffer;
    uint8_t           *pRxBuffer;
    volatile uint32_t  TxLen;           /**< bytes still to send    */
    volatile uint32_t  RxLen;           /**< bytes still to receive */
    volatile uint8_t   TxBusyState;     /**< USART_READY / USART_BUSY_IN_TX */
    volatile uint8_t   RxBusyState;     /**< USART_READY / USART_BUSY_IN_RX */
} USART_Handle_t;

/** @name Mode */
/**@{*/
#define USART_MODE_ONLY_TX          (0U)
#define USART_MODE_ONLY_RX          (1U)
#define USART_MODE_TXRX             (2U)
/**@}*/

/** @name Standard baud rates (full 32-bit values) */
/**@{*/
#define USART_STD_BAUD_1200         (1200U)
#define USART_STD_BAUD_2400         (2400U)
#define USART_STD_BAUD_9600         (9600U)
#define USART_STD_BAUD_19200        (19200U)
#define USART_STD_BAUD_38400        (38400U)
#define USART_STD_BAUD_57600        (57600U)
#define USART_STD_BAUD_115200       (115200U)
#define USART_STD_BAUD_230400       (230400U)
#define USART_STD_BAUD_460800       (460800U)
#define USART_STD_BAUD_921600       (921600U)
#define USART_STD_BAUD_2M           (2000000U)
#define USART_STD_BAUD_3M           (3000000U)
/**@}*/

/** @name Parity, word length, stop bits, flow control */
/**@{*/
#define USART_PARITY_EN_ODD         (2U)
#define USART_PARITY_EN_EVEN        (1U)
#define USART_PARITY_DISABLE        (0U)
#define USART_WORDLEN_8BITS         (0U)
#define USART_WORDLEN_9BITS         (1U)
#define USART_STOPBITS_1            (0U)
#define USART_STOPBITS_0_5          (1U)    /**< not available on UART4/UART5 */
#define USART_STOPBITS_2            (2U)
#define USART_STOPBITS_1_5          (3U)    /**< not available on UART4/UART5 */
#define USART_HW_FLOW_CTRL_NONE     (0U)
#define USART_HW_FLOW_CTRL_CTS      (1U)
#define USART_HW_FLOW_CTRL_RTS      (2U)
#define USART_HW_FLOW_CTRL_CTS_RTS  (3U)
/**@}*/

/** @name Status flags (masks of USART_SR). 32-bit: CTS/LBD are bits 9/8 and do not fit in uint8_t. */
/**@{*/
#define USART_FLAG_PE               ((uint32_t)1U << USART_SR_PE)
#define USART_FLAG_FE               ((uint32_t)1U << USART_SR_FE)
#define USART_FLAG_NF               ((uint32_t)1U << USART_SR_NF)
#define USART_FLAG_NE               USART_FLAG_NF     /**< legacy name (the original referenced a non-existent USART_SR_NE) */
#define USART_FLAG_ORE              ((uint32_t)1U << USART_SR_ORE)
#define USART_FLAG_IDLE             ((uint32_t)1U << USART_SR_IDLE)
#define USART_FLAG_RXNE             ((uint32_t)1U << USART_SR_RXNE)
#define USART_FLAG_TC               ((uint32_t)1U << USART_SR_TC)
#define USART_FLAG_TXE              ((uint32_t)1U << USART_SR_TXE)
#define USART_FLAG_LBD              ((uint32_t)1U << USART_SR_LBD)
#define USART_FLAG_CTS              ((uint32_t)1U << USART_SR_CTS)
/**@}*/

/** @name Optional interrupt sources for USART_ITConfig() */
/**@{*/
#define USART_IT_IDLE               (1U)
#define USART_IT_PE                 (2U)
#define USART_IT_CTS                (4U)
/**@}*/

/** @name Application states */
/**@{*/
#define USART_READY                 (0U)
#define USART_BUSY_IN_RX            (1U)
#define USART_BUSY_IN_TX            (2U)
/**@}*/

/** @name Application events passed to USART_ApplicationEventCallback() */
/**@{*/
#define USART_EVENT_TX_CMPLT        (0U)
#define USART_EVENT_RX_CMPLT        (1U)
#define USART_EVENT_IDLE            (2U)
#define USART_EVENT_CTS             (3U)
#define USART_EVENT_PE              (4U)
#define USART_ERR_FE                (5U)
#define USART_ERR_NE                (6U)
#define USART_ERR_ORE               (7U)
/**@}*/

Drv_Status_t USART_PeripheralClockControl(USART_RegDef_t *pUSARTx, uint8_t EnorDi);
/** @brief Set or clear UE. DRV_ERR_PARAM for a NULL port or bad EnorDi. */
Drv_Status_t USART_PeripheralControl(USART_RegDef_t *pUSARTx, uint8_t EnorDi);

/**
 * @brief  Program USART_BRR with correct rounding (the original could wrap the
 *         fraction to 0 without carrying into the mantissa).
 * @note   OVER8 is taken from CR1 (0 = oversampling by 16, the default).
 * @return DRV_ERR_PARAM for a zero baud rate, an invalid PCLK or a rate the
 *         peripheral clock cannot produce.
 */
Drv_Status_t USART_SetBaudRate(USART_RegDef_t *pUSARTx, uint32_t BaudRate);

/** @brief Validate the configuration and program CR1/CR2/CR3/BRR (UE stays 0). */
Drv_Status_t USART_Init(USART_Handle_t *pUSARTHandle);
Drv_Status_t USART_DeInit(USART_RegDef_t *pUSARTx);

/**
 * @brief  Blocking transmit; returns when the last frame has left the shift
 *         register (TC). DRV_ERR_TIMEOUT if flow control or a missing clock stalls it.
 */
Drv_Status_t USART_SendData(USART_Handle_t *pUSARTHandle, const uint8_t *pTxBuffer, uint32_t Len);

/** @brief Blocking receive. Returns DRV_ERR_FRAME / DRV_ERR_OVERRUN if a frame arrived with an error. */
Drv_Status_t USART_ReceiveData(USART_Handle_t *pUSARTHandle, uint8_t *pRxBuffer, uint32_t Len);

/** @brief Start an interrupt transmit. DRV_ERR_BUSY if one is already running. */
Drv_Status_t USART_SendDataIT(USART_Handle_t *pUSARTHandle, const uint8_t *pTxBuffer, uint32_t Len);
/** @brief Start an interrupt receive. */
Drv_Status_t USART_ReceiveDataIT(USART_Handle_t *pUSARTHandle, uint8_t *pRxBuffer, uint32_t Len);

/** @brief Returns FLAG_SET or FLAG_RESET for an SR flag mask (USART_FLAG_*). */
uint8_t USART_GetFlagStatus(const USART_RegDef_t *pUSARTx, uint32_t FlagName);

/**
 * @brief Clear a write-0-to-clear flag: TC, CTS or LBD.
 * @note  CHANGED: takes a USART_FLAG_* mask, like USART_GetFlagStatus(). The
 *        original took a bit position. PE/FE/NF/ORE/IDLE are cleared by
 *        USART_ClearEventErrFlag().
 */
void USART_ClearFlag(USART_RegDef_t *pUSARTx, uint32_t FlagName);

/** @brief Clear PE/FE/NF/ORE/IDLE: read SR, then read DR (order matters; a pending RX byte is lost). */
void USART_ClearEventErrFlag(USART_RegDef_t *pUSARTx);

/** @brief Enable/disable the optional IDLE / PE / CTS interrupts (USART_IT_* mask). */
Drv_Status_t USART_ITConfig(USART_RegDef_t *pUSARTx, uint8_t ItMask, uint8_t EnorDi);

void USART_CloseTransmission(USART_Handle_t *pUSARTHandle);
void USART_CloseReception(USART_Handle_t *pUSARTHandle);

/** @brief Enable/disable an IRQ line. Inline wrapper over the NVIC driver (no duplicated code). */
static inline Drv_Status_t USART_IRQInterruptConfig(uint8_t IRQNumber, uint8_t EnorDi)
{
    return CM4_NVIC_Control(IRQNumber, EnorDi);
}

/** @brief Set an IRQ priority 0..15. Inline wrapper over the NVIC driver. */
static inline Drv_Status_t USART_IRQPriorityConfig(uint8_t IRQNumber, uint8_t IRQPriority)
{
    return CM4_NVIC_SetPriority(IRQNumber, IRQPriority);
}

/** @brief Call from the USARTx / UARTx interrupt vector. */
void USART_IRQHandling(USART_Handle_t *pUSARTHandle);

/** @brief Weak application callback. Override it in the application. */
void USART_ApplicationEventCallback(USART_Handle_t *pUSARTHandle, uint8_t AppEv);

#endif /* STM32F407XX_USART_DRIVER_H_ */
