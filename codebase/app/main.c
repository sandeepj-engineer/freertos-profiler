#include "system.h"

int main(void)
{
    if (System_Init() != DRV_OK) {
        while (1) {
            /* Start-up failed: stay here for the debugger. */
        }
    }

    while (1) {
        System_MainFunction();
    }
}
