/**
 * @file    drv_assert.c
 * @brief   Default (weak) assert handler. Override it to log or reset.
 */

#include <stdint.h>
#include "drv_common.h"

#ifdef DRV_USE_ASSERT
DRV_WEAK void Drv_AssertFailed(const char *file, uint32_t line)
{
    (void)file;
    (void)line;

    for (;;)
    {
        /* stop here: attach the debugger and look at the call stack */
    }
}
#endif
