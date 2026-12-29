/**
 * @file    cm4_cyclecounter.c
 * @brief   DWT cycle counter implementation.
 */

#include <stdbool.h>
#include <stdint.h>
#include "cm4_cyclecounter.h"
#include "core_cm4_regs.h"

static bool s_checked = false;
static bool s_running = false;

bool CM4_CycleCounterInit(void)
{
    if (!s_checked)
    {
        uint32_t first;
        uint32_t second;
        uint32_t spin;

        CM4_DEMCR          |= DRV_BIT(CM4_DEMCR_TRCENA);          /* power the trace unit */
        CM4_DWT->CTRL      |= DRV_BIT(CM4_DWT_CTRL_CYCCNTENA);

        first  = CM4_DWT->CYCCNT;
        for (spin = 0U; spin < 16U; spin++)
        {
            second = CM4_DWT->CYCCNT;
            (void)second;
        }
        second = CM4_DWT->CYCCNT;

        s_running = (second != first);
        s_checked = true;
    }

    return s_running;
}

uint32_t CM4_CycleCounterGet(void)
{
    return CM4_DWT->CYCCNT;
}
