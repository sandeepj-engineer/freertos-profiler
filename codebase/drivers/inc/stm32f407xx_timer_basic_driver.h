/**
 * @file    stm32f407xx_timer_basic_driver.h
 * @brief   Basic timer (TIM6 / TIM7) driver: periodic update events, polled or by interrupt.
 *
 * Layer: DRIVER MODULE. This module is the worked example of "adding a module on top of
 * the existing files" (docs/ADDING_A_MODULE.md): it uses only the common, cortex_m4,
 * device and platform layers and changed no other driver.
 *
 * The counter runs at TickHz and raises an update event every Period ticks, so
 * TickHz = 1000, Period = 1 gives a 1 ms event and TickHz = 1000000, Period = 500 a 500 us event.
 */

#ifndef STM32F407XX_TIMER_BASIC_DRIVER_H_
#define STM32F407XX_TIMER_BASIC_DRIVER_H_

#include <stdint.h>
#include "regs/tim_basic_regs.h"
#include "stm32f407xx_irq.h"
#include "drv_common.h"
#include "stm32f407xx_nvic_driver.h"
#include "Std_Types.h"

#define TIMB_PERIOD_MAX   (65536U)

/** @brief Timer configuration. */
typedef struct
{
    uint32_t TickHz;      /**< counter clock in Hz (timer kernel clock must be an exact multiple) */
    uint32_t Period;      /**< ticks between update events: 1 .. TIMB_PERIOD_MAX                 */
} TIMB_Config_t;

/** @brief Timer handle. */
typedef struct
{
    TIMB_RegDef_t     *pTIMx;     /**< TIM6 or TIM7 */
    TIMB_Config_t      Config;
    volatile uint8_t   Running;   /**< 1 while started */
} TIMB_Handle_t;

#define TIMB_EVENT_UPDATE  (0U)

/**
 * @brief  Program prescaler and period from TickHz / Period. The counter stays stopped.
 * @return DRV_ERR_PARAM if the instance is wrong, a value is out of range, or the timer
 *         clock is not an exact multiple of TickHz (the resulting period would be wrong).
 */
Drv_Status_t TIMB_Init(TIMB_Handle_t *pHandle);
Drv_Status_t TIMB_DeInit(TIMB_RegDef_t *pTIMx);

/** @brief Start counting (polling use: see TIMB_WaitUpdate). */
Drv_Status_t TIMB_Start(TIMB_Handle_t *pHandle);
/** @brief Start counting and raise the TIMx interrupt on every update event. */
Drv_Status_t TIMB_StartIT(TIMB_Handle_t *pHandle);
/** @brief Stop counting and disable the update interrupt. */
Drv_Status_t TIMB_Stop(TIMB_Handle_t *pHandle);

/** @brief Block until the next update event, or DRV_ERR_TIMEOUT after @p timeoutMs. */
Drv_Status_t TIMB_WaitUpdate(TIMB_Handle_t *pHandle, uint32_t timeoutMs);

/** @brief Call from the TIM6_DAC / TIM7 interrupt vector. Clears the flag and calls the callback. */
void TIMB_IRQHandling(TIMB_Handle_t *pHandle);

/** @brief Inline wrappers over the NVIC driver. */
static inline Drv_Status_t TIMB_IRQInterruptConfig(uint8_t IRQNumber, uint8_t EnorDi)
{
    return CM4_NVIC_Control(IRQNumber, EnorDi);
}
static inline Drv_Status_t TIMB_IRQPriorityConfig(uint8_t IRQNumber, uint8_t IRQPriority)
{
    return CM4_NVIC_SetPriority(IRQNumber, IRQPriority);
}

/** @brief Weak application callback (TIMB_EVENT_UPDATE). Override it in the application. */
void TIMB_ApplicationEventCallback(TIMB_Handle_t *pHandle, uint8_t AppEv);

#endif /* STM32F407XX_TIMER_BASIC_DRIVER_H_ */
