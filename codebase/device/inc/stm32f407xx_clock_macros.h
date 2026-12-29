/**
 * @file    stm32f407xx_clock_macros.h
 * @brief   LEGACY per-peripheral clock enable / disable / reset macros.
 *
 * Layer: DEVICE. DEPRECATED: the drivers use PERIPH_CLK_Control() and
 * PERIPH_CLK_Reset() (platform layer), which add the clock-enable read-back and
 * the critical section these macros lack. The macros remain only so existing
 * application code keeps compiling. They are plain read-modify-write on RCC:
 * do not call them from an ISR while another context may enable a clock.
 */

#ifndef STM32F407XX_CLOCK_MACROS_H_
#define STM32F407XX_CLOCK_MACROS_H_

#include "regs/rcc_regs.h"

/** @name Clock enable (legacy) */
/**@{*/
#define GPIOA_PCLK_EN()  do { RCC->AHB1ENR |= DRV_BIT(0U); } while (0)
#define GPIOB_PCLK_EN()  do { RCC->AHB1ENR |= DRV_BIT(1U); } while (0)
#define GPIOC_PCLK_EN()  do { RCC->AHB1ENR |= DRV_BIT(2U); } while (0)
#define GPIOD_PCLK_EN()  do { RCC->AHB1ENR |= DRV_BIT(3U); } while (0)
#define GPIOE_PCLK_EN()  do { RCC->AHB1ENR |= DRV_BIT(4U); } while (0)
#define GPIOF_PCLK_EN()  do { RCC->AHB1ENR |= DRV_BIT(5U); } while (0)
#define GPIOG_PCLK_EN()  do { RCC->AHB1ENR |= DRV_BIT(6U); } while (0)
#define GPIOH_PCLK_EN()  do { RCC->AHB1ENR |= DRV_BIT(7U); } while (0)
#define GPIOI_PCLK_EN()  do { RCC->AHB1ENR |= DRV_BIT(8U); } while (0)
#define I2C1_PCLK_EN()   do { RCC->APB1ENR |= DRV_BIT(21U); } while (0)
#define I2C2_PCLK_EN()   do { RCC->APB1ENR |= DRV_BIT(22U); } while (0)
#define I2C3_PCLK_EN()   do { RCC->APB1ENR |= DRV_BIT(23U); } while (0)
#define SPI1_PCLK_EN()   do { RCC->APB2ENR |= DRV_BIT(12U); } while (0)
#define SPI2_PCLK_EN()   do { RCC->APB1ENR |= DRV_BIT(14U); } while (0)
#define SPI3_PCLK_EN()   do { RCC->APB1ENR |= DRV_BIT(15U); } while (0)
#define USART1_PCLK_EN() do { RCC->APB2ENR |= DRV_BIT(4U); } while (0)
#define USART2_PCLK_EN() do { RCC->APB1ENR |= DRV_BIT(17U); } while (0)
#define USART3_PCLK_EN() do { RCC->APB1ENR |= DRV_BIT(18U); } while (0)
#define UART4_PCLK_EN()  do { RCC->APB1ENR |= DRV_BIT(19U); } while (0)
#define UART5_PCLK_EN()  do { RCC->APB1ENR |= DRV_BIT(20U); } while (0)
#define USART6_PCLK_EN() do { RCC->APB2ENR |= DRV_BIT(5U); } while (0)
#define SYSCFG_PCLK_EN() do { RCC->APB2ENR |= DRV_BIT(14U); } while (0)
/**@}*/

/** @name Clock disable (legacy) */
/**@{*/
#define GPIOA_PCLK_DI()  do { RCC->AHB1ENR &= ~DRV_BIT(0U); } while (0)
#define GPIOB_PCLK_DI()  do { RCC->AHB1ENR &= ~DRV_BIT(1U); } while (0)
#define GPIOC_PCLK_DI()  do { RCC->AHB1ENR &= ~DRV_BIT(2U); } while (0)
#define GPIOD_PCLK_DI()  do { RCC->AHB1ENR &= ~DRV_BIT(3U); } while (0)
#define GPIOE_PCLK_DI()  do { RCC->AHB1ENR &= ~DRV_BIT(4U); } while (0)
#define GPIOF_PCLK_DI()  do { RCC->AHB1ENR &= ~DRV_BIT(5U); } while (0)
#define GPIOG_PCLK_DI()  do { RCC->AHB1ENR &= ~DRV_BIT(6U); } while (0)
#define GPIOH_PCLK_DI()  do { RCC->AHB1ENR &= ~DRV_BIT(7U); } while (0)
#define GPIOI_PCLK_DI()  do { RCC->AHB1ENR &= ~DRV_BIT(8U); } while (0)
#define I2C1_PCLK_DI()   do { RCC->APB1ENR &= ~DRV_BIT(21U); } while (0)
#define I2C2_PCLK_DI()   do { RCC->APB1ENR &= ~DRV_BIT(22U); } while (0)
#define I2C3_PCLK_DI()   do { RCC->APB1ENR &= ~DRV_BIT(23U); } while (0)
#define SPI1_PCLK_DI()   do { RCC->APB2ENR &= ~DRV_BIT(12U); } while (0)
#define SPI2_PCLK_DI()   do { RCC->APB1ENR &= ~DRV_BIT(14U); } while (0)
#define SPI3_PCLK_DI()   do { RCC->APB1ENR &= ~DRV_BIT(15U); } while (0)
#define USART1_PCLK_DI() do { RCC->APB2ENR &= ~DRV_BIT(4U); } while (0)
#define USART2_PCLK_DI() do { RCC->APB1ENR &= ~DRV_BIT(17U); } while (0)
#define USART3_PCLK_DI() do { RCC->APB1ENR &= ~DRV_BIT(18U); } while (0)
#define UART4_PCLK_DI()  do { RCC->APB1ENR &= ~DRV_BIT(19U); } while (0)
#define UART5_PCLK_DI()  do { RCC->APB1ENR &= ~DRV_BIT(20U); } while (0)
#define USART6_PCLK_DI() do { RCC->APB2ENR &= ~DRV_BIT(5U); } while (0)
#define SYSCFG_PCLK_DI() do { RCC->APB2ENR &= ~DRV_BIT(14U); } while (0)
/**@}*/

/** @name Peripheral reset (legacy) */
/**@{*/
#define GPIOA_REG_RESET()  do { RCC->AHB1RSTR |= DRV_BIT(0U); RCC->AHB1RSTR &= ~DRV_BIT(0U); } while (0)
#define GPIOB_REG_RESET()  do { RCC->AHB1RSTR |= DRV_BIT(1U); RCC->AHB1RSTR &= ~DRV_BIT(1U); } while (0)
#define GPIOC_REG_RESET()  do { RCC->AHB1RSTR |= DRV_BIT(2U); RCC->AHB1RSTR &= ~DRV_BIT(2U); } while (0)
#define GPIOD_REG_RESET()  do { RCC->AHB1RSTR |= DRV_BIT(3U); RCC->AHB1RSTR &= ~DRV_BIT(3U); } while (0)
#define GPIOE_REG_RESET()  do { RCC->AHB1RSTR |= DRV_BIT(4U); RCC->AHB1RSTR &= ~DRV_BIT(4U); } while (0)
#define GPIOF_REG_RESET()  do { RCC->AHB1RSTR |= DRV_BIT(5U); RCC->AHB1RSTR &= ~DRV_BIT(5U); } while (0)
#define GPIOG_REG_RESET()  do { RCC->AHB1RSTR |= DRV_BIT(6U); RCC->AHB1RSTR &= ~DRV_BIT(6U); } while (0)
#define GPIOH_REG_RESET()  do { RCC->AHB1RSTR |= DRV_BIT(7U); RCC->AHB1RSTR &= ~DRV_BIT(7U); } while (0)
#define GPIOI_REG_RESET()  do { RCC->AHB1RSTR |= DRV_BIT(8U); RCC->AHB1RSTR &= ~DRV_BIT(8U); } while (0)
#define I2C1_REG_RESET()   do { RCC->APB1RSTR |= DRV_BIT(21U); RCC->APB1RSTR &= ~DRV_BIT(21U); } while (0)
#define I2C2_REG_RESET()   do { RCC->APB1RSTR |= DRV_BIT(22U); RCC->APB1RSTR &= ~DRV_BIT(22U); } while (0)
#define I2C3_REG_RESET()   do { RCC->APB1RSTR |= DRV_BIT(23U); RCC->APB1RSTR &= ~DRV_BIT(23U); } while (0)
#define SPI1_REG_RESET()   do { RCC->APB2RSTR |= DRV_BIT(12U); RCC->APB2RSTR &= ~DRV_BIT(12U); } while (0)
#define SPI2_REG_RESET()   do { RCC->APB1RSTR |= DRV_BIT(14U); RCC->APB1RSTR &= ~DRV_BIT(14U); } while (0)
#define SPI3_REG_RESET()   do { RCC->APB1RSTR |= DRV_BIT(15U); RCC->APB1RSTR &= ~DRV_BIT(15U); } while (0)
#define USART1_REG_RESET() do { RCC->APB2RSTR |= DRV_BIT(4U); RCC->APB2RSTR &= ~DRV_BIT(4U); } while (0)
#define USART2_REG_RESET() do { RCC->APB1RSTR |= DRV_BIT(17U); RCC->APB1RSTR &= ~DRV_BIT(17U); } while (0)
#define USART3_REG_RESET() do { RCC->APB1RSTR |= DRV_BIT(18U); RCC->APB1RSTR &= ~DRV_BIT(18U); } while (0)
#define UART4_REG_RESET()  do { RCC->APB1RSTR |= DRV_BIT(19U); RCC->APB1RSTR &= ~DRV_BIT(19U); } while (0)
#define UART5_REG_RESET()  do { RCC->APB1RSTR |= DRV_BIT(20U); RCC->APB1RSTR &= ~DRV_BIT(20U); } while (0)
#define USART6_REG_RESET() do { RCC->APB2RSTR |= DRV_BIT(5U); RCC->APB2RSTR &= ~DRV_BIT(5U); } while (0)
/**@}*/

#endif /* STM32F407XX_CLOCK_MACROS_H_ */
