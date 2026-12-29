/**
 * @file    regs/gpio_regs.h
 * @brief   GPIO register layout and instances.
 *
 * Layer: DEVICE (controller registers only, no logic).
 */

#ifndef GPIO_REGS_H_
#define GPIO_REGS_H_

#include <stdint.h>
#include <stddef.h>
#include "stm32f407xx_memmap.h"
#include "drv_compiler.h"
#include "Std_Types.h"

#ifndef REG_IO
#define REG_IO volatile              /**< Qualifier for memory-mapped registers */
#endif

/** @brief GPIO registers (RM0090 section 8.4). */
typedef struct
{
    REG_IO uint32_t MODER;      /**< 0x00 port mode                    */
    REG_IO uint32_t OTYPER;     /**< 0x04 output type                  */
    REG_IO uint32_t OSPEEDR;    /**< 0x08 output speed                 */
    REG_IO uint32_t PUPDR;      /**< 0x0C pull-up / pull-down          */
    REG_IO uint32_t IDR;        /**< 0x10 input data                   */
    REG_IO uint32_t ODR;        /**< 0x14 output data                  */
    REG_IO uint32_t BSRR;       /**< 0x18 bit set/reset                */
    REG_IO uint32_t LCKR;       /**< 0x1C configuration lock           */
    REG_IO uint32_t AFR[2];     /**< 0x20 alternate function low/high  */
} GPIO_RegDef_t;

DRV_STATIC_ASSERT(offsetof(GPIO_RegDef_t, AFR) == 0x20U, "GPIO layout");

/* Fixed-address instances (MISRA deviation D-001, Rule 11.4). */
#define GPIOA ((GPIO_RegDef_t *)GPIOA_BASEADDR)
#define GPIOB ((GPIO_RegDef_t *)GPIOB_BASEADDR)
#define GPIOC ((GPIO_RegDef_t *)GPIOC_BASEADDR)
#define GPIOD ((GPIO_RegDef_t *)GPIOD_BASEADDR)
#define GPIOE ((GPIO_RegDef_t *)GPIOE_BASEADDR)
#define GPIOF ((GPIO_RegDef_t *)GPIOF_BASEADDR)
#define GPIOG ((GPIO_RegDef_t *)GPIOG_BASEADDR)
#define GPIOH ((GPIO_RegDef_t *)GPIOH_BASEADDR)
#define GPIOI ((GPIO_RegDef_t *)GPIOI_BASEADDR)

#endif /* GPIO_REGS_H_ */
