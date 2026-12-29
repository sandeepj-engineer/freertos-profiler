/**
 * @file    core_cm4_regs.h
 * @brief   ARM Cortex-M4 core peripheral registers: NVIC, SCB, DWT, DEMCR.
 *
 * Layer: CORTEX_M4 (processor level, identical on every Cortex-M4 device).
 * The register blocks live here, not inside the NVIC driver, so any future
 * core-level module (SysTick, MPU, FPU control) reuses them.
 *
 * MISRA C:2012 deviation D-001 (Rule 11.4): fixed-address casts. Every instance
 * macro can be overridden (#ifndef) so host-side unit tests can substitute RAM.
 */

#ifndef CORE_CM4_REGS_H_
#define CORE_CM4_REGS_H_

#include <stddef.h>
#include <stdint.h>
#include "drv_compiler.h"

#ifndef REG_IO
#define REG_IO volatile
#endif

/** @brief NVIC registers (ARMv7-M layout, relative to 0xE000E100). */
typedef struct
{
    REG_IO uint32_t ISER[8];
    uint32_t        RESERVED0[24];
    REG_IO uint32_t ICER[8];
    uint32_t        RESERVED1[24];
    REG_IO uint32_t ISPR[8];
    uint32_t        RESERVED2[24];
    REG_IO uint32_t ICPR[8];
    uint32_t        RESERVED3[24];
    REG_IO uint32_t IABR[8];
    uint32_t        RESERVED4[56];
    REG_IO uint8_t  IP[240];       /**< byte-accessible priority registers */
} CM4_NVIC_RegDef_t;

DRV_STATIC_ASSERT(offsetof(CM4_NVIC_RegDef_t, ICER) == 0x080U, "NVIC ICER offset");
DRV_STATIC_ASSERT(offsetof(CM4_NVIC_RegDef_t, ICPR) == 0x180U, "NVIC ICPR offset");
DRV_STATIC_ASSERT(offsetof(CM4_NVIC_RegDef_t, IP)   == 0x300U, "NVIC IP offset");

/** @brief System Control Block (first registers only). */
typedef struct
{
    REG_IO uint32_t CPUID;         /**< 0x00 */
    REG_IO uint32_t ICSR;          /**< 0x04 */
    REG_IO uint32_t VTOR;          /**< 0x08 */
    REG_IO uint32_t AIRCR;         /**< 0x0C application interrupt and reset control */
} CM4_SCB_RegDef_t;

/** @brief Data Watchpoint and Trace unit (cycle counter). */
typedef struct
{
    REG_IO uint32_t CTRL;          /**< 0x00 */
    REG_IO uint32_t CYCCNT;        /**< 0x04 free-running core-clock cycle counter */
} CM4_DWT_RegDef_t;

#ifndef CM4_NVIC
#define CM4_NVIC          ((CM4_NVIC_RegDef_t *)0xE000E100U)
#endif
#ifndef CM4_SCB
#define CM4_SCB           ((CM4_SCB_RegDef_t *)0xE000ED00U)
#endif
#ifndef CM4_DWT
#define CM4_DWT           ((CM4_DWT_RegDef_t *)0xE0001000U)
#endif
#ifndef CM4_DEMCR
#define CM4_DEMCR         (*(REG_IO uint32_t *)0xE000EDFCU)   /**< CoreDebug DEMCR */
#endif

#define CM4_DEMCR_TRCENA        (24U)
#define CM4_DWT_CTRL_CYCCNTENA  (0U)
#define CM4_AIRCR_VECTKEY       (0x5FAU)
#define CM4_AIRCR_PRIGROUP_POS  (8U)

#endif /* CORE_CM4_REGS_H_ */
