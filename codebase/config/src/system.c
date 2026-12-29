#include "system.h"
#include "board.h"
#include "button.h"
#include "led_app.h"

Drv_Status_t System_Init(void)
{
    const Drv_Status_t status = Board_Init();

    if (status == DRV_OK) {
        Button_Init();
        LedApp_Init(Board_GetTickMs());
    }

    return status;
}

void System_MainFunction(void)
{
    const uint32_t nowMs = Board_GetTickMs();

    if (Button_MainFunction(nowMs)) {
        LedApp_NextMode(nowMs);
    }

    LedApp_MainFunction(nowMs);
}
