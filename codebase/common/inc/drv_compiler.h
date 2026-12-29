/**
 * @file    drv_compiler.h
 * @brief   Compiler-level helpers shared by every layer. No hardware knowledge.
 */

#ifndef DRV_COMPILER_H_
#define DRV_COMPILER_H_

#include <stdint.h>

/** @brief Single-bit mask. Parameter parenthesised, result unsigned 32-bit. */
#define DRV_BIT(n)   ((uint32_t)1U << (n))

/** @brief Weak-symbol attribute (GCC / Clang / ARM compiler 6). */
#ifndef DRV_WEAK
#define DRV_WEAK     __attribute__((weak))
#endif

/** @brief Compile-time assertion that also works before C11. */
#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
#define DRV_STATIC_ASSERT(cond, msg)   _Static_assert((cond), msg)
#else
#define DRV_SA_JOIN2(a, b)             a##b
#define DRV_SA_JOIN(a, b)              DRV_SA_JOIN2(a, b)
#ifdef __COUNTER__
#define DRV_SA_UNIQUE                  __COUNTER__      /* unique across every header of a translation unit */
#else
#define DRV_SA_UNIQUE                  __LINE__
#endif
#define DRV_STATIC_ASSERT(cond, msg)   typedef char DRV_SA_JOIN(drv_static_assert_, DRV_SA_UNIQUE)[(cond) ? 1 : -1]
#endif

#endif /* DRV_COMPILER_H_ */
