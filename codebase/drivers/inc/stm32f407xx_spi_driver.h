/**
 * @file    stm32f407xx_spi_driver.h
 * @brief   SPI driver for the STM32F407xx (master/slave, polling and interrupt).
 *
 * Layer: DRIVER MODULE (uses common, cortex_m4, device and platform only).
 *
 * Usage notes
 *  - Configure SCK/MISO/MOSI (and NSS) with GPIO_Init(): GPIO_MODE_ALTFN,
 *    alternate function 5, speed fast/high. See REVIEW.md for the pin table.
 *  - Call SPI_Init() (leaves SPE = 0), optionally SPI_SSOEConfig(), then
 *    SPI_PeripheralControl(ENABLE).
 *  - 16-bit frames are stored little-endian in the buffers (low byte first)
 *    and Len must be even. Len is always counted in bytes.
 *  - Completion of an interrupt transmit means "last frame loaded into DR".
 *    Wait for BSY = 0 (SPI_WaitIdle) before disabling SPE or toggling chip select.
 */

#ifndef STM32F407XX_SPI_DRIVER_H_
#define STM32F407XX_SPI_DRIVER_H_

#include <stdint.h>
#include "regs/spi_regs.h"
#include "stm32f407xx_irq.h"
#include "drv_common.h"
#include "stm32f407xx_nvic_driver.h"
#include "Std_Types.h"

/** @brief SPI configuration. */
typedef struct
{
    uint8_t SPI_DeviceMode;   /**< SPI_DEVICE_MODE_MASTER / _SLAVE        */
    uint8_t SPI_BusConfig;    /**< SPI_BUS_CONFIG_*                       */
    uint8_t SPI_SclkSpeed;    /**< SPI_SCLK_SPEED_DIVx (master)           */
    uint8_t SPI_DFF;          /**< SPI_DFF_8BITS / SPI_DFF_16BITS         */
    uint8_t SPI_CPOL;         /**< SPI_CPOL_LOW / SPI_CPOL_HIGH           */
    uint8_t SPI_CPHA;         /**< SPI_CPHA_LOW / SPI_CPHA_HIGH           */
    uint8_t SPI_SSM;          /**< SPI_SSM_EN (software NSS) / SPI_SSM_DI */
} SPI_Config_t;

/** @brief SPI handle. State and length fields are volatile: they change in the ISR. */
typedef struct
{
    SPI_RegDef_t      *pSPIx;
    SPI_Config_t       SPI_Config;
    const uint8_t     *pTxBuffer;
    uint8_t           *pRxBuffer;
    volatile uint32_t  TxLen;       /**< bytes still to send    */
    volatile uint32_t  RxLen;       /**< bytes still to receive */
    volatile uint8_t   TxState;     /**< SPI_READY / SPI_BUSY_IN_TX */
    volatile uint8_t   RxState;     /**< SPI_READY / SPI_BUSY_IN_RX */
} SPI_Handle_t;

/** @name Device mode */
/**@{*/
#define SPI_DEVICE_MODE_MASTER      (1U)
#define SPI_DEVICE_MODE_SLAVE       (0U)
/**@}*/

/** @name Bus configuration */
/**@{*/
#define SPI_BUS_CONFIG_FULL_DUPLEX       (1U)
#define SPI_BUS_CONFIG_HALF_DUPLEX       (2U)   /**< bidirectional, initial direction = transmit */
#define SPI_BUS_CONFIG_SIMPLEX_RX_ONLY   (3U)   /**< simplex TX-only = full duplex, MISO unused  */
/**@}*/

/** @name Half-duplex direction (SPI_HalfDuplexDirection) */
/**@{*/
#define SPI_HD_DIR_TX               (1U)
#define SPI_HD_DIR_RX               (0U)
/**@}*/

/** @name Serial clock divider (SPI_CR1.BR) */
/**@{*/
#define SPI_SCLK_SPEED_DIV2         (0U)
#define SPI_SCLK_SPEED_DIV4         (1U)
#define SPI_SCLK_SPEED_DIV8         (2U)
#define SPI_SCLK_SPEED_DIV16        (3U)
#define SPI_SCLK_SPEED_DIV32        (4U)
#define SPI_SCLK_SPEED_DIV64        (5U)
#define SPI_SCLK_SPEED_DIV128       (6U)
#define SPI_SCLK_SPEED_DIV256       (7U)
/**@}*/

/** @name Data frame format, polarity, phase, NSS management */
/**@{*/
#define SPI_DFF_8BITS               (0U)
#define SPI_DFF_16BITS              (1U)
#define SPI_CPOL_HIGH               (1U)
#define SPI_CPOL_LOW                (0U)
#define SPI_CPHA_HIGH               (1U)    /**< data sampled on the second edge */
#define SPI_CPHA_LOW                (0U)    /**< data sampled on the first edge  */
#define SPI_SSM_EN                  (1U)
#define SPI_SSM_DI                  (0U)
/**@}*/

/** @name Status flags (masks of SPI_SR). 32-bit: FRE is bit 8 and does not fit in uint8_t. */
/**@{*/
#define SPI_RXNE_FLAG               ((uint32_t)1U << SPI_SR_RXNE)
#define SPI_TXE_FLAG                ((uint32_t)1U << SPI_SR_TXE)
#define SPI_CHSIDE_FLAG             ((uint32_t)1U << SPI_SR_CHSIDE)
#define SPI_UDR_FLAG                ((uint32_t)1U << SPI_SR_UDR)
#define SPI_CRCERR_FLAG             ((uint32_t)1U << SPI_SR_CRCERR)
#define SPI_MODF_FLAG               ((uint32_t)1U << SPI_SR_MODF)
#define SPI_OVR_FLAG                ((uint32_t)1U << SPI_SR_OVR)
#define SPI_BUSY_FLAG               ((uint32_t)1U << SPI_SR_BSY)
#define SPI_FRE_FLAG                ((uint32_t)1U << SPI_SR_FRE)
/**@}*/

/** @name Application states */
/**@{*/
#define SPI_READY                   (0U)
#define SPI_BUSY_IN_RX              (1U)
#define SPI_BUSY_IN_TX              (2U)
/**@}*/

/** @name Application events passed to SPI_ApplicationEventCallback() */
/**@{*/
#define SPI_EVENT_TX_CMPLT          (1U)
#define SPI_EVENT_RX_CMPLT          (2U)
#define SPI_EVENT_OVR_ERR           (3U)
#define SPI_EVENT_CRC_ERR           (4U)
#define SPI_EVENT_MODF_ERR          (5U)    /**< master mode fault: re-run SPI_Init() and enable */
/**@}*/

/** @brief Dummy frame clocked out when a master only wants to receive (override with -D). */
#ifndef SPI_DUMMY_FRAME
#define SPI_DUMMY_FRAME             (0xFFFFU)
#endif

Drv_Status_t SPI_PeripheralClockControl(SPI_RegDef_t *pSPIx, uint8_t EnorDi);

/**
 * @brief Set SPE. Clearing SPE first waits (bounded) for TXE = 1 and BSY = 0 when transmitting.
 * @return DRV_ERR_PARAM for a NULL port or bad EnorDi.
 */
Drv_Status_t SPI_PeripheralControl(SPI_RegDef_t *pSPIx, uint8_t EnorDi);

/**
 * @brief  Configure CR1 (SPE stays 0), clear CR2 and reset the handle state.
 *         With SSM enabled in master mode SSI is set automatically (otherwise
 *         the peripheral raises a mode fault and drops out of master mode).
 */
Drv_Status_t SPI_Init(SPI_Handle_t *pSPIHandle);
Drv_Status_t SPI_DeInit(SPI_RegDef_t *pSPIx);

/** @brief Returns FLAG_SET or FLAG_RESET for an SR flag mask. */
uint8_t SPI_GetFlagStatus(const SPI_RegDef_t *pSPIx, uint32_t FlagName);

/** @brief Wait (bounded) until TXE = 1 and BSY = 0: the last frame has left the shift register. */
Drv_Status_t SPI_WaitIdle(const SPI_RegDef_t *pSPIx);

/** @brief Switch the direction of a half-duplex bus. Call with SPE = 0. */
Drv_Status_t SPI_HalfDuplexDirection(SPI_RegDef_t *pSPIx, uint8_t Direction);

/**
 * @brief  Blocking transmit. Returns after the last frame has been shifted out
 *         (BSY = 0). In full-duplex mode the received data is discarded and
 *         OVR is cleared.
 */
Drv_Status_t SPI_SendData(SPI_RegDef_t *pSPIx, const uint8_t *pTxBuffer, uint32_t Len);

/**
 * @brief  Blocking receive. A master in full-duplex mode clocks out dummy
 *         frames itself (the original driver waited forever there).
 * @note   RX-only and half-duplex-RX masters clock continuously while SPE = 1;
 *         for those modes disable SPE promptly after the call, or use
 *         SPI_TransmitReceive().
 */
Drv_Status_t SPI_ReceiveData(SPI_RegDef_t *pSPIx, uint8_t *pRxBuffer, uint32_t Len);

/** @brief Blocking full-duplex exchange of @p Len bytes. */
Drv_Status_t SPI_TransmitReceive(SPI_RegDef_t *pSPIx, const uint8_t *pTxBuffer,
                                 uint8_t *pRxBuffer, uint32_t Len);

/** @brief Start an interrupt transmit. DRV_ERR_BUSY if one is already running. */
Drv_Status_t SPI_SendDataIT(SPI_Handle_t *pSPIHandle, const uint8_t *pTxBuffer, uint32_t Len);

/**
 * @brief Start an interrupt receive. A full-duplex master drives the clock with
 *        dummy frames, so it returns DRV_ERR_BUSY while a transmit is running.
 */
Drv_Status_t SPI_ReceiveDataIT(SPI_Handle_t *pSPIHandle, uint8_t *pRxBuffer, uint32_t Len);

/** @brief Enable/disable an IRQ line. Inline wrapper over the NVIC driver (no duplicated code). */
static inline Drv_Status_t SPI_IRQInterruptConfig(uint8_t IRQNumber, uint8_t EnorDi)
{
    return CM4_NVIC_Control(IRQNumber, EnorDi);
}

/** @brief Set an IRQ priority 0..15. Inline wrapper over the NVIC driver. */
static inline Drv_Status_t SPI_IRQPriorityConfig(uint8_t IRQNumber, uint8_t IRQPriority)
{
    return CM4_NVIC_SetPriority(IRQNumber, IRQPriority);
}
/** @brief Legacy (misspelled) names of the two functions above. */
#define SPI_IRQinterruptConfig      SPI_IRQInterruptConfig
#define SPI_IRQperiorityConfig      SPI_IRQPriorityConfig

/** @brief Call from the SPIx interrupt vector. */
void SPI_IRQHandling(SPI_Handle_t *pSPIHandle);

void SPI_SSIConfig(SPI_RegDef_t *pSPIx, uint8_t EnorDi);
void SPI_SSOEConfig(SPI_RegDef_t *pSPIx, uint8_t EnorDi);

/** @brief Clear OVR (read DR, then read SR). Discards one pending received frame. */
void SPI_ClearOVRFlag(SPI_RegDef_t *pSPIx);
void SPI_CloseTransmission(SPI_Handle_t *pSPIHandle);
void SPI_CloseReception(SPI_Handle_t *pSPIHandle);

/** @brief Weak application callback. Override it in the application. */
void SPI_ApplicationEventCallback(SPI_Handle_t *pSPIHandle, uint8_t AppEv);

#endif /* STM32F407XX_SPI_DRIVER_H_ */
