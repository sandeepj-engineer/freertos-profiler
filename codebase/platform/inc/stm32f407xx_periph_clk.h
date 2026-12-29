/**
 * @file    stm32f407xx_periph_clk.h
 * @brief   Clock gating and reset of every peripheral behind AHB1 / APB1 / APB2.
 *
 * Layer: PLATFORM. The ONE place that touches RCC_xxxENR / RCC_xxxRSTR. A driver
 * never writes those registers itself; to support a new peripheral add one row
 * to the table in the .c file.
 */

#ifndef STM32F407XX_PERIPH_CLK_H_
#define STM32F407XX_PERIPH_CLK_H_

#include <stdint.h>
#include "drv_common.h"

/**
 * @brief  Enable or disable the bus clock of a peripheral.
 * @param  pPeriph  Peripheral base pointer (GPIOA, I2C1, SPI2, USART3, SYSCFG, ...).
 * @param  EnorDi   ENABLE or DISABLE.
 * @return DRV_ERR_PARAM if the pointer is not in the table or EnorDi is invalid.
 *         Enabling reads the register back (clock-enable errata). The
 *         read-modify-write is protected against interrupts.
 */
Drv_Status_t PERIPH_CLK_Control(const void *pPeriph, uint8_t EnorDi);

/** @brief  Pulse the peripheral's reset bit (RCC_xxxRSTR). */
Drv_Status_t PERIPH_CLK_Reset(const void *pPeriph);

#endif /* STM32F407XX_PERIPH_CLK_H_ */
