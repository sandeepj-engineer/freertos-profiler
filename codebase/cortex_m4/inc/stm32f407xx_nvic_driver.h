/**
 * @file    stm32f407xx_nvic_driver.h
 * @brief   Cortex-M4 NVIC driver (processor-level interrupt controller).
 *
 * Layer: CORTEX_M4. Every peripheral driver reaches the NVIC only through
 * these functions; nothing else touches the NVIC registers.
 */

#ifndef STM32F407XX_NVIC_DRIVER_H_
#define STM32F407XX_NVIC_DRIVER_H_

#include <stdint.h>
#include "drv_common.h"

#define NVIC_NUM_IRQS    (82U)   /**< STM32F407: IRQ0 (WWDG) .. IRQ81 (FPU) */
#define NVIC_PRIO_BITS   (4U)    /**< Implemented priority bits             */
#define NVIC_PRIO_MAX    ((1U << NVIC_PRIO_BITS) - 1U)

/** @brief Enable an interrupt line. DRV_ERR_PARAM if irqNumber >= NVIC_NUM_IRQS. */
Drv_Status_t CM4_NVIC_EnableIRQ(uint8_t irqNumber);

/** @brief Disable an interrupt line. DRV_ERR_PARAM if irqNumber >= NVIC_NUM_IRQS. */
Drv_Status_t CM4_NVIC_DisableIRQ(uint8_t irqNumber);

/** @brief Enable (ENABLE) or disable (DISABLE) a line: the single entry point the peripheral wrappers use. */
Drv_Status_t CM4_NVIC_Control(uint8_t irqNumber, uint8_t EnorDi);

/** @brief Clear the pending state of an interrupt line (use after clearing the source). */
Drv_Status_t CM4_NVIC_ClearPendingIRQ(uint8_t irqNumber);

/**
 * @brief Set the priority 0..NVIC_PRIO_MAX (0 = highest). The group / sub-priority
 *        split is chosen with CM4_NVIC_SetPriorityGrouping().
 */
Drv_Status_t CM4_NVIC_SetPriority(uint8_t irqNumber, uint8_t priority);

/** @brief Set AIRCR.PRIGROUP (0..7). Call once at start-up, before enabling interrupts. */
Drv_Status_t CM4_NVIC_SetPriorityGrouping(uint8_t group);

#endif /* STM32F407XX_NVIC_DRIVER_H_ */
