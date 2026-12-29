/**
 * @file    stm32f407xx.h
 * @brief   Umbrella header of the STM32F407xx DEVICE layer.
 *
 * Layer: DEVICE. Including this file gives every register layout, base address,
 * IRQ number and bit position. A driver module should include only the
 * regs/<peripheral>_regs.h it needs, which keeps modules independent.
 *
 * Adding a peripheral:
 *   1. base address            -> stm32f407xx_memmap.h
 *   2. register structure      -> regs/<name>_regs.h   (copy an existing one)
 *   3. IRQ numbers             -> stm32f407xx_irq.h
 *   4. include it below.
 */

#ifndef STM32F407XX_H_
#define STM32F407XX_H_

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "Std_Types.h"
#include "stm32f407xx_memmap.h"
#include "stm32f407xx_irq.h"

#include "regs/gpio_regs.h"
#include "regs/rcc_regs.h"
#include "regs/exti_regs.h"
#include "regs/syscfg_regs.h"
#include "regs/flash_regs.h"
#include "regs/spi_regs.h"
#include "regs/i2c_regs.h"
#include "regs/usart_regs.h"
#include "regs/tim_basic_regs.h"

#include "stm32f407xx_clock_macros.h"   /* legacy, deprecated */

#endif /* STM32F407XX_H_ */
