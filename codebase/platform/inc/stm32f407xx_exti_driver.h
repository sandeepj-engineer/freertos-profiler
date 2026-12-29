/**
 * @file    stm32f407xx_exti_driver.h
 * @brief   EXTI (external interrupt / event controller) driver.
 *
 * Layer: PLATFORM. EXTI lines 0..15 connect to pin n of ONE port chosen in
 * SYSCFG_EXTICR. The GPIO driver uses this module; a future "wake-up", "RTC
 * alarm" or "software interrupt" module uses the same one. EXTI owns the SYSCFG
 * routing, so no other module writes EXTICR.
 */

#ifndef STM32F407XX_EXTI_DRIVER_H_
#define STM32F407XX_EXTI_DRIVER_H_

#include <stdbool.h>
#include <stdint.h>
#include "drv_common.h"

#define EXTI_LINE_COUNT      (16U)

/** @name Trigger selection (bit mask) */
/**@{*/
#define EXTI_TRIGGER_FALLING (1U)
#define EXTI_TRIGGER_RISING  (2U)
#define EXTI_TRIGGER_BOTH    (3U)
/**@}*/

/**
 * @brief  Route pin <line> of port <portCode> (0 = A ... 8 = I) to EXTI line <line>,
 *         select the edge(s), clear a stale pending flag and unmask the line.
 * @return DRV_ERR_BUSY if the line is already in use by a DIFFERENT port (the
 *         hardware has one routing slot per line: configuring it again would
 *         silently steal the interrupt from the first pin).
 */
Drv_Status_t EXTI_LineConfig(uint8_t line, uint8_t portCode, uint8_t trigger);

/**
 * @brief  Non-destructive check: DRV_OK if the line is free or already routed to
 *         <portCode>, DRV_ERR_BUSY if another port owns it. Changes nothing.
 */
Drv_Status_t EXTI_CheckRoute(uint8_t line, uint8_t portCode);

/** @brief Mask the line and clear its triggers, but only if it is routed to <portCode>. */
Drv_Status_t EXTI_LineDeConfig(uint8_t line, uint8_t portCode);

/** @brief True if the line has a pending request. */
bool EXTI_IsPending(uint8_t line);

/** @brief Clear the pending flag of a line (write-1-to-clear: only this bit is written). */
void EXTI_ClearPending(uint8_t line);

/** @brief NVIC interrupt number serving a line (lines 5..9 and 10..15 share one). */
Drv_Status_t EXTI_GetIRQNumber(uint8_t line, uint8_t *pIrq);

#endif /* STM32F407XX_EXTI_DRIVER_H_ */
