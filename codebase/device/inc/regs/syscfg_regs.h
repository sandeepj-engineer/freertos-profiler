/**
 * @file    regs/syscfg_regs.h
 * @brief   SYSCFG register layout and instance.
 *
 * Layer: DEVICE (controller registers only, no logic).
 */

#ifndef SYSCFG_REGS_H_
#define SYSCFG_REGS_H_

#include <stdint.h>
#include <stddef.h>
#include "stm32f407xx_memmap.h"
#include "drv_compiler.h"
#include "Std_Types.h"

#ifndef REG_IO
#define REG_IO volatile              /**< Qualifier for memory-mapped registers */
#endif

/** @brief SYSCFG registers. */
typedef struct
{
    REG_IO uint32_t MEMRMP;      /**< 0x00 memory remap            */
    REG_IO uint32_t PMC;         /**< 0x04 peripheral mode         */
    REG_IO uint32_t EXTICR[4];   /**< 0x08 - 0x14 EXTI port select */
    uint32_t        RESERVED1[2];/**< 0x18 - 0x1C                  */
    REG_IO uint32_t CMPCR;       /**< 0x20 compensation cell       */
} SYSCFG_RegDef_t;

DRV_STATIC_ASSERT(offsetof(SYSCFG_RegDef_t, CMPCR) == 0x20U, "SYSCFG layout");

#define SYSCFG       ((SYSCFG_RegDef_t *)SYSCFG_BASEADDR)

#endif /* SYSCFG_REGS_H_ */
