/**
 * @file    drv_timeout.c
 * @brief   Time-out service on top of the DWT cycle counter and the RCC clock query.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "drv_timeout.h"
#include "cm4_cyclecounter.h"
#include "stm32f407xx_rcc_driver.h"

#define DRV_MS_PER_S   (1000U)

void Drv_TimeoutStart(Drv_Timeout_t *pTimeout, uint32_t timeoutMs)
{
    if (pTimeout != NULL)
    {
        const uint32_t hclk = RCC_GetHCLKFreq();

        if (CM4_CycleCounterInit() && (hclk >= DRV_MS_PER_S))
        {
            const uint64_t cycles = (uint64_t)timeoutMs * (uint64_t)(hclk / DRV_MS_PER_S);

            pTimeout->useCycles = true;
            pTimeout->budget    = (cycles > (uint64_t)UINT32_MAX) ? UINT32_MAX : (uint32_t)cycles;
            pTimeout->start     = CM4_CycleCounterGet();
        }
        else
        {
            const uint64_t loops = (uint64_t)timeoutMs * (uint64_t)DRV_LOOPS_PER_MS;

            pTimeout->useCycles = false;
            pTimeout->budget    = (loops > (uint64_t)UINT32_MAX) ? UINT32_MAX : (uint32_t)loops;
            pTimeout->start     = 0U;
        }
    }
}

bool Drv_TimeoutExpired(Drv_Timeout_t *pTimeout)
{
    bool expired = true;

    if (pTimeout != NULL)
    {
        if (pTimeout->useCycles)
        {
            /* unsigned subtraction is correct across counter wrap-around */
            expired = ((CM4_CycleCounterGet() - pTimeout->start) >= pTimeout->budget);
        }
        else if (pTimeout->budget > 0U)
        {
            pTimeout->budget--;
            expired = false;
        }
        else
        {
            /* loop budget used up */
        }
    }

    return expired;
}

Drv_Status_t Drv_WaitBitsSet(const volatile uint32_t *pReg, uint32_t mask, uint32_t timeoutMs)
{
    Drv_Timeout_t timeout;
    uint32_t      value = *pReg;

    Drv_TimeoutStart(&timeout, timeoutMs);

    while (((value & mask) != mask) && !Drv_TimeoutExpired(&timeout))
    {
        value = *pReg;
    }

    if ((value & mask) != mask)
    {
        value = *pReg;      /* the task may have been preempted past the deadline */
    }

    return ((value & mask) == mask) ? DRV_OK : DRV_ERR_TIMEOUT;
}

Drv_Status_t Drv_WaitBitsClear(const volatile uint32_t *pReg, uint32_t mask, uint32_t timeoutMs)
{
    Drv_Timeout_t timeout;
    uint32_t      value = *pReg;

    Drv_TimeoutStart(&timeout, timeoutMs);

    while (((value & mask) != 0U) && !Drv_TimeoutExpired(&timeout))
    {
        value = *pReg;
    }

    if ((value & mask) != 0U)
    {
        value = *pReg;      /* the task may have been preempted past the deadline */
    }

    return ((value & mask) == 0U) ? DRV_OK : DRV_ERR_TIMEOUT;
}
