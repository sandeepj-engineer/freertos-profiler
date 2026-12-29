/**
 * @file    cm4_core.h
 * @brief   Cortex-M4 core primitives: critical sections.
 *
 * Layer: CORTEX_M4. Used by every driver that must make a check-and-set of a
 * state variable atomic against interrupts.
 *
 * MISRA C:2012 deviation D-005 (Dir 4.3): inline assembler, confined to this file.
 * On a non-ARM host (unit tests) the functions are no-ops.
 */

#ifndef CM4_CORE_H_
#define CM4_CORE_H_

#include <stdint.h>

/**
 * @brief  Disable interrupts and return the previous PRIMASK.
 * @return Value to hand back to CM4_ExitCritical(). Nesting-safe.
 */
static inline uint32_t CM4_EnterCritical(void)
{
    uint32_t primask = 0U;

#if defined(__GNUC__) && defined(__arm__)
    __asm volatile ("mrs %0, primask\n\tcpsid i" : "=r" (primask) : : "memory");
#endif

    return primask;
}

/** @brief Restore the interrupt state saved by CM4_EnterCritical(). */
static inline void CM4_ExitCritical(uint32_t primask)
{
#if defined(__GNUC__) && defined(__arm__)
    if (primask == 0U)
    {
        __asm volatile ("cpsie i" : : : "memory");
    }
#else
    (void)primask;
#endif
}

/** @brief Interrupt-safe "*pReg |= bits". */
static inline void CM4_SetBits(volatile uint32_t *pReg, uint32_t bits)
{
    const uint32_t key = CM4_EnterCritical();
    *pReg |= bits;
    CM4_ExitCritical(key);
}

/** @brief Interrupt-safe "*pReg &= ~bits". */
static inline void CM4_ClearBits(volatile uint32_t *pReg, uint32_t bits)
{
    const uint32_t key = CM4_EnterCritical();
    *pReg &= ~bits;
    CM4_ExitCritical(key);
}

#endif /* CM4_CORE_H_ */
