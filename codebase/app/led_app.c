#include <stdbool.h>
#include "led_app.h"
#include "app_cfg.h"
#include "board.h"

#define LEDS_ALL_ON (0x0FU)
#define LEDS_ALL_OFF (0x00U)
#define KNIGHT_LAST_POS (3U)
#define RANDOM_SEED (0x12345678U)

typedef enum {
    LED_MODE_KNIGHT_RIDER,
    LED_MODE_COUNTER,
    LED_MODE_BREATHE,
    LED_MODE_CHAOS,
    LED_MODE_COUNT
} LedMode_t;

static LedMode_t s_mode;
static uint32_t s_stepStartMs;
static uint32_t s_stepLengthMs;
static uint8_t s_knightPos;
static bool s_knightRising;
static uint8_t s_counter;
static uint32_t s_breatheStep;
static bool s_breatheLit;
static uint32_t s_random;

/* Each pattern function drives one step and returns how long to hold it. */

static uint32_t LedApp_KnightRider(void)
{
    Board_SetLeds((uint8_t)(1U << s_knightPos));

    if (s_knightPos == KNIGHT_LAST_POS) {
        s_knightRising = false;
    } else if (s_knightPos == 0U) {
        s_knightRising = true;
    }
    s_knightPos = s_knightRising ? (uint8_t)(s_knightPos + 1U) : (uint8_t)(s_knightPos - 1U);

    return APP_CFG_KNIGHT_STEP_MS;
}

static uint32_t LedApp_Counter(void)
{
    Board_SetLeds(s_counter);
    s_counter = (uint8_t)((s_counter + 1U) & LEDS_ALL_ON);

    return APP_CFG_COUNTER_STEP_MS;
}

/* Software PWM whose on-time grows from zero towards a full period. */
static uint32_t LedApp_Breathe(void)
{
    const uint32_t onMs
        = (APP_CFG_BREATHE_PERIOD_MS * s_breatheStep) / APP_CFG_BREATHE_STEPS;
    uint32_t holdMs;

    if (!s_breatheLit && (onMs > 0U)) {
        Board_SetLeds(LEDS_ALL_ON);
        s_breatheLit = true;
        holdMs = onMs;
    } else {
        Board_SetLeds(LEDS_ALL_OFF);
        s_breatheLit = false;
        s_breatheStep = (s_breatheStep + 1U) % APP_CFG_BREATHE_STEPS;
        holdMs = APP_CFG_BREATHE_PERIOD_MS - onMs;
    }

    return holdMs;
}

/* xorshift32 pseudo-random generator */
static uint32_t LedApp_Chaos(void)
{
    s_random ^= s_random << 13;
    s_random ^= s_random >> 17;
    s_random ^= s_random << 5;
    Board_SetLeds((uint8_t)(s_random & LEDS_ALL_ON));

    return APP_CFG_CHAOS_STEP_MS;
}

static void LedApp_Restart(LedMode_t mode, uint32_t nowMs)
{
    s_mode = mode;
    s_counter = 0U;
    s_breatheStep = 0U;
    s_breatheLit = false;
    s_stepStartMs = nowMs;
    s_stepLengthMs = 0U; /* first step is due immediately */
}

void LedApp_Init(uint32_t nowMs)
{
    s_knightPos = 0U;
    s_knightRising = true;
    s_random = RANDOM_SEED;
    LedApp_Restart(LED_MODE_KNIGHT_RIDER, nowMs);
}

void LedApp_NextMode(uint32_t nowMs)
{
    LedApp_Restart((LedMode_t)(((uint32_t)s_mode + 1U) % (uint32_t)LED_MODE_COUNT), nowMs);
}

void LedApp_MainFunction(uint32_t nowMs)
{
    if ((nowMs - s_stepStartMs) >= s_stepLengthMs) {
        s_stepStartMs = nowMs;

        switch (s_mode) {
        case LED_MODE_KNIGHT_RIDER:
            s_stepLengthMs = LedApp_KnightRider();
            break;
        case LED_MODE_COUNTER:
            s_stepLengthMs = LedApp_Counter();
            break;
        case LED_MODE_BREATHE:
            s_stepLengthMs = LedApp_Breathe();
            break;
        case LED_MODE_CHAOS:
            s_stepLengthMs = LedApp_Chaos();
            break;
        default:
            LedApp_Restart(LED_MODE_KNIGHT_RIDER, nowMs);
            break;
        }
    }
}
