/**
 * @file    cm4_cyclecounter.h
 * @brief   DWT cycle counter: a free-running core-clock counter used as the
 *          time base of all driver time-outs. No interrupt needed.
 *
 * Layer: CORTEX_M4.
 */

#ifndef CM4_CYCLECOUNTER_H_
#define CM4_CYCLECOUNTER_H_

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief  Enable the cycle counter (first call) and report whether it counts.
 * @return false when the DWT is missing or locked (e.g. some debug set-ups);
 *         callers then fall back to a loop-count time-out.
 */
bool CM4_CycleCounterInit(void);

/** @brief Current 32-bit cycle count (wraps; always subtract with unsigned arithmetic). */
uint32_t CM4_CycleCounterGet(void);

#endif /* CM4_CYCLECOUNTER_H_ */
