#include "button.h"
#include "app_cfg.h"
#include "board.h"

static bool s_lastSample;
static bool s_pressed;
static uint32_t s_changedAtMs;

void Button_Init(void)
{
    s_lastSample = false;
    s_pressed = false;
    s_changedAtMs = 0U;
}

bool Button_MainFunction(uint32_t nowMs)
{
    const bool sample = Board_IsButtonPressed();
    bool newPress = false;

    if (sample != s_lastSample) {
        s_lastSample = sample;
        s_changedAtMs = nowMs;
    } else if ((sample != s_pressed) && ((nowMs - s_changedAtMs) >= APP_CFG_DEBOUNCE_MS)) {
        s_pressed = sample;
        newPress = sample;
    }

    return newPress;
}
