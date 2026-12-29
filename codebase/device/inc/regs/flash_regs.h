/**
 * @file    regs/flash_regs.h
 * @brief   FLASH interface register layout and instance.
 *
 * Layer: DEVICE (controller registers only, no logic).
 */

#ifndef FLASH_REGS_H_
#define FLASH_REGS_H_

#include <stdint.h>
#include <stddef.h>
#include "stm32f407xx_memmap.h"
#include "drv_compiler.h"
#include "Std_Types.h"

#ifndef REG_IO
#define REG_IO volatile              /**< Qualifier for memory-mapped registers */
#endif

/** @brief FLASH interface registers (not the flash memory itself). */
typedef struct
{
    REG_IO uint32_t ACR;         /**< 0x00 access control (latency, caches) */
    REG_IO uint32_t KEYR;        /**< 0x04 */
    REG_IO uint32_t OPTKEYR;     /**< 0x08 */
    REG_IO uint32_t SR;          /**< 0x0C */
    REG_IO uint32_t CR;          /**< 0x10 */
    REG_IO uint32_t OPTCR;       /**< 0x14 */
} FLASH_RegDef_t;

DRV_STATIC_ASSERT(offsetof(FLASH_RegDef_t, OPTCR) == 0x14U, "FLASH layout");

#define FLASH_IF     ((FLASH_RegDef_t *)FIR_BASEADDR)

/** @name FLASH_ACR bit positions */
/**@{*/
#define FLASH_ACR_LATENCY    (0U)    /**< 3-bit wait-state field */
#define FLASH_ACR_PRFTEN     (8U)
#define FLASH_ACR_ICEN       (9U)
#define FLASH_ACR_DCEN       (10U)
#define FLASH_ACR_ICRST      (11U)
#define FLASH_ACR_DCRST      (12U)
/**@}*/

#endif /* FLASH_REGS_H_ */
