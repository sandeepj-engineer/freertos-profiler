/**
 * @file    regs/exti_regs.h
 * @brief   EXTI register layout and instance.
 *
 * Layer: DEVICE (controller registers only, no logic).
 */

#ifndef EXTI_REGS_H_
#define EXTI_REGS_H_

#include <stdint.h>
#include <stddef.h>
#include "stm32f407xx_memmap.h"
#include "drv_compiler.h"
#include "Std_Types.h"

#ifndef REG_IO
#define REG_IO volatile              /**< Qualifier for memory-mapped registers */
#endif

/** @brief EXTI registers. */
typedef struct
{
    REG_IO uint32_t IMR;         /**< 0x00 interrupt mask        */
    REG_IO uint32_t EMR;         /**< 0x04 event mask            */
    REG_IO uint32_t RTSR;        /**< 0x08 rising trigger        */
    REG_IO uint32_t FTSR;        /**< 0x0C falling trigger       */
    REG_IO uint32_t SWIER;       /**< 0x10 software interrupt    */
    REG_IO uint32_t PR;          /**< 0x14 pending (rc_w1)       */
} EXTI_RegDef_t;

DRV_STATIC_ASSERT(offsetof(EXTI_RegDef_t, PR) == 0x14U, "EXTI layout");

#define EXTI         ((EXTI_RegDef_t *)EXTI_BASEADDR)

#endif /* EXTI_REGS_H_ */
