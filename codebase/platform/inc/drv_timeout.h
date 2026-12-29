/**
 * @file    drv_timeout.h
 * @brief   Real-time time-outs for every blocking driver call.
 *
 * Layer: PLATFORM. Time base: the DWT cycle counter converted with the current
 * HCLK, so a "50 ms" time-out is 50 ms at 16 MHz and at 168 MHz alike (the
 * earlier version counted loop iterations, i.e. a different time per clock).
 * If the cycle counter is unavailable the module falls back to a calibrated
 * loop count (DRV_LOOPS_PER_MS), which is approximate but never infinite.
 */

#ifndef DRV_TIMEOUT_H_
#define DRV_TIMEOUT_H_

#include <stdbool.h>
#include <stdint.h>
#include "drv_common.h"

/** @brief Default time-out of one flag wait of I2C / SPI blocking calls. */
#ifndef DRV_FLAG_TIMEOUT_MS
#define DRV_FLAG_TIMEOUT_MS   (50U)
#endif

/** @brief Fallback speed (loop iterations per millisecond) when no cycle counter exists. */
#ifndef DRV_LOOPS_PER_MS
#define DRV_LOOPS_PER_MS      (4000U)
#endif

typedef struct
{
    uint32_t start;      /**< cycle counter at start (cycle mode)            */
    uint32_t budget;     /**< cycles (cycle mode) or loop iterations (loop mode) */
    bool     useCycles;
} Drv_Timeout_t;

/** @brief Start a time-out of @p timeoutMs milliseconds (0 expires immediately). */
void Drv_TimeoutStart(Drv_Timeout_t *pTimeout, uint32_t timeoutMs);

/** @brief True once the time-out has elapsed. */
bool Drv_TimeoutExpired(Drv_Timeout_t *pTimeout);

/** @brief Poll until all bits of @p mask are set in *pReg. DRV_ERR_TIMEOUT otherwise. */
Drv_Status_t Drv_WaitBitsSet(const volatile uint32_t *pReg, uint32_t mask, uint32_t timeoutMs);

/** @brief Poll until all bits of @p mask are clear in *pReg. DRV_ERR_TIMEOUT otherwise. */
Drv_Status_t Drv_WaitBitsClear(const volatile uint32_t *pReg, uint32_t mask, uint32_t timeoutMs);

#endif /* DRV_TIMEOUT_H_ */
