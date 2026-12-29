/**
 * @file    drv_common.h
 * @brief   Return codes and the optional assert hook used by every driver.
 *
 * Layer: COMMON (depends on nothing). Every other layer may include this file.
 */

#ifndef DRV_COMMON_H_
#define DRV_COMMON_H_

#include <stdint.h>
#include "drv_compiler.h"

/** @brief Common return codes of all driver APIs. New codes are only ever appended. */
typedef enum
{
    DRV_OK = 0,        /**< Operation completed successfully.                    */
    DRV_ERR_PARAM,     /**< NULL pointer or out-of-range / invalid argument.     */
    DRV_ERR_BUSY,      /**< Peripheral, bus or resource is already in use.       */
    DRV_ERR_TIMEOUT,   /**< A hardware flag did not change within the timeout.   */
    DRV_ERR_NACK,      /**< Slave did not acknowledge (I2C).                     */
    DRV_ERR_BUS,       /**< Bus error / arbitration lost / mode fault.           */
    DRV_ERR_OVERRUN,   /**< Receiver overrun, data was lost.                     */
    DRV_ERR_FRAME      /**< Framing, noise or parity error on a received frame.  */
} Drv_Status_t;

/**
 * @brief Optional run-time assert. Enabled with -DDRV_USE_ASSERT.
 *
 * The "hot path" calls (pin read/write/toggle) return no status for speed. With
 * the hook enabled an invalid argument stops in Drv_AssertFailed() (weak, loops
 * forever by default) instead of being silently ignored. Intended for debug builds.
 */
#ifdef DRV_USE_ASSERT
void Drv_AssertFailed(const char *file, uint32_t line);
#define DRV_ASSERT(cond)   ((cond) ? (void)0 : Drv_AssertFailed(__FILE__, (uint32_t)__LINE__))
#else
#define DRV_ASSERT(cond)   ((void)0)
#endif


/**
 * @brief Read-modify-write of a bit field with a SINGLE register write.
 *
 * The field never passes through an intermediate (cleared) state, which would
 * glitch an output or briefly select the wrong mode.
 *
 * @param pReg   register
 * @param pos    bit position of the field
 * @param width  field width in bits (1..31)
 * @param value  new field value (extra bits are masked off)
 */
static inline void Drv_WriteField(volatile uint32_t *pReg, uint32_t pos, uint32_t width, uint32_t value)
{
    const uint32_t mask = (DRV_BIT(width) - 1U) << pos;

    *pReg = (*pReg & ~mask) | ((value << pos) & mask);
}

#endif /* DRV_COMMON_H_ */
