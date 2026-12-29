/**
 * @file    stm32f407xx_memmap.h
 * @brief   STM32F407xx memory and peripheral base addresses.
 *
 * Layer: DEVICE. To add a peripheral: add its base address here, then create
 * regs/<name>_regs.h with its register structure.
 */

#ifndef STM32F407XX_MEMMAP_H_
#define STM32F407XX_MEMMAP_H_

#define FLASH_BASEADDR          (0x08000000U)
#define ROM_BASEADDR            (0x1FFF0000U)   /**< System memory */
#define SRAM1_BASEADDR          (0x20000000U)
#define SRAM2_BASEADDR          (0x2001C000U)
#define SRAM                    SRAM1_BASEADDR

#define PERIPH_BASEADDR         (0x40000000U)
#define APB1PERIPH_BASEADDR     PERIPH_BASEADDR
#define APB2PERIPH_BASEADDR     (0x40010000U)
#define AHB1PERIPH_BASEADDR     (0x40020000U)
#define AHB2PERIPH_BASEADDR     (0x50000000U)

/* ----- AHB1 peripherals ----- */
#define GPIOA_BASEADDR          (AHB1PERIPH_BASEADDR + 0x0000U)
#define GPIOB_BASEADDR          (AHB1PERIPH_BASEADDR + 0x0400U)
#define GPIOC_BASEADDR          (AHB1PERIPH_BASEADDR + 0x0800U)
#define GPIOD_BASEADDR          (AHB1PERIPH_BASEADDR + 0x0C00U)
#define GPIOE_BASEADDR          (AHB1PERIPH_BASEADDR + 0x1000U)
#define GPIOF_BASEADDR          (AHB1PERIPH_BASEADDR + 0x1400U)
#define GPIOG_BASEADDR          (AHB1PERIPH_BASEADDR + 0x1800U)
#define GPIOH_BASEADDR          (AHB1PERIPH_BASEADDR + 0x1C00U)
#define GPIOI_BASEADDR          (AHB1PERIPH_BASEADDR + 0x2000U)
#define CRC_BASEADDR            (AHB1PERIPH_BASEADDR + 0x3000U)
#define RCC_BASEADDR            (AHB1PERIPH_BASEADDR + 0x3800U)
#define FIR_BASEADDR            (AHB1PERIPH_BASEADDR + 0x3C00U)   /**< Flash interface registers */
#define DMA1_BASEADDR           (AHB1PERIPH_BASEADDR + 0x6000U)
#define DMA2_BASEADDR           (AHB1PERIPH_BASEADDR + 0x6400U)

/* ----- APB1 peripherals ----- */
#define TIM6_BASEADDR           (APB1PERIPH_BASEADDR + 0x1000U)
#define TIM7_BASEADDR           (APB1PERIPH_BASEADDR + 0x1400U)
#define SPI2_BASEADDR           (APB1PERIPH_BASEADDR + 0x3800U)
#define SPI3_BASEADDR           (APB1PERIPH_BASEADDR + 0x3C00U)
#define USART2_BASEADDR         (APB1PERIPH_BASEADDR + 0x4400U)
#define USART3_BASEADDR         (APB1PERIPH_BASEADDR + 0x4800U)
#define UART4_BASEADDR          (APB1PERIPH_BASEADDR + 0x4C00U)
#define UART5_BASEADDR          (APB1PERIPH_BASEADDR + 0x5000U)
#define I2C1_BASEADDR           (APB1PERIPH_BASEADDR + 0x5400U)
#define I2C2_BASEADDR           (APB1PERIPH_BASEADDR + 0x5800U)
#define I2C3_BASEADDR           (APB1PERIPH_BASEADDR + 0x5C00U)

/* ----- APB2 peripherals ----- */
#define USART1_BASEADDR         (APB2PERIPH_BASEADDR + 0x1000U)
#define USART6_BASEADDR         (APB2PERIPH_BASEADDR + 0x1400U)
#define SPI1_BASEADDR           (APB2PERIPH_BASEADDR + 0x3000U)
#define SYSCFG_BASEADDR         (APB2PERIPH_BASEADDR + 0x3800U)
#define EXTI_BASEADDR           (APB2PERIPH_BASEADDR + 0x3C00U)

#endif /* STM32F407XX_MEMMAP_H_ */
