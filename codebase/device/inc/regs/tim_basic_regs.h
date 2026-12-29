/**
 * @file    tim_basic_regs.h
 * @brief   Basic timers TIM6 / TIM7: register layout, instances, bit positions.
 *
 * Layer: DEVICE (controller registers only, no logic).
 */

#ifndef TIM_BASIC_REGS_H_
#define TIM_BASIC_REGS_H_

#include <stddef.h>
#include <stdint.h>
#include "stm32f407xx_memmap.h"
#include "drv_compiler.h"
#include "Std_Types.h"

#ifndef REG_IO
#define REG_IO volatile
#endif

/** @brief Basic timer registers (RM0090 chapter 21). */
typedef struct
{
    REG_IO uint32_t CR1;         /**< 0x00 control 1                    */
    REG_IO uint32_t CR2;         /**< 0x04 control 2                    */
    uint32_t        RESERVED0;   /**< 0x08                              */
    REG_IO uint32_t DIER;        /**< 0x0C DMA / interrupt enable       */
    REG_IO uint32_t SR;          /**< 0x10 status                       */
    REG_IO uint32_t EGR;         /**< 0x14 event generation             */
    uint32_t        RESERVED1[3];/**< 0x18 - 0x20                       */
    REG_IO uint32_t CNT;         /**< 0x24 counter                      */
    REG_IO uint32_t PSC;         /**< 0x28 prescaler                    */
    REG_IO uint32_t ARR;         /**< 0x2C auto-reload                  */
} TIMB_RegDef_t;

DRV_STATIC_ASSERT(offsetof(TIMB_RegDef_t, DIER) == 0x0CU, "TIM6/7 layout");
DRV_STATIC_ASSERT(offsetof(TIMB_RegDef_t, CNT)  == 0x24U, "TIM6/7 layout");
DRV_STATIC_ASSERT(offsetof(TIMB_RegDef_t, ARR)  == 0x2CU, "TIM6/7 layout");

#define TIM6   ((TIMB_RegDef_t *)TIM6_BASEADDR)
#define TIM7   ((TIMB_RegDef_t *)TIM7_BASEADDR)

/** @name TIMx_CR1 / DIER / SR / EGR bit positions */
/**@{*/
#define TIMB_CR1_CEN    (0U)    /**< counter enable            */
#define TIMB_CR1_UDIS   (1U)
#define TIMB_CR1_URS    (2U)
#define TIMB_CR1_OPM    (3U)    /**< one-pulse mode            */
#define TIMB_CR1_ARPE   (7U)    /**< auto-reload preload       */
#define TIMB_DIER_UIE   (0U)    /**< update interrupt enable   */
#define TIMB_SR_UIF     (0U)    /**< update interrupt flag (rc_w0) */
#define TIMB_EGR_UG     (0U)    /**< update generation         */
/**@}*/

#endif /* TIM_BASIC_REGS_H_ */
