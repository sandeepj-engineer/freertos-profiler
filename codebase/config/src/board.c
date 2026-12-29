#include "board.h"
#include "board_cfg.h"
#include "cm4_cyclecounter.h"
#include "stm32f407xx_gpio_driver.h"
#include "stm32f407xx_rcc_driver.h"

#define MS_PER_SECOND (1000U)

static uint32_t s_cyclesPerMs;
static uint32_t s_lastCycles;
static uint32_t s_tickMs;

static Drv_Status_t Board_PinInit(GPIO_RegDef_t *port, uint8_t pin, uint8_t mode)
{
    const GPIO_Handle_t handle = {
        .pGPIOx = port,
        .GPIO_PinConfig = {
            .GPIO_PinNumber = pin,
            .GPIO_PinMode = mode,
            .GPIO_PinSpeed = GPIO_SPEED_LOW,
            .GPIO_PinPuPdControl = GPIO_NO_PUPD,
            .GPIO_PinOPType = GPIO_OP_TYPE_PP,
        },
    };

    return GPIO_Init(&handle);
}

Drv_Status_t Board_Init(void)
{
    Drv_Status_t status = Board_PinInit(BOARD_CFG_BUTTON_PORT, BOARD_CFG_BUTTON_PIN, GPIO_MODE_IN);

    for (uint8_t led = 0U; (led < BOARD_CFG_LED_COUNT) && (status == DRV_OK); led++) {
        status = Board_PinInit(BOARD_CFG_LED_PORT, (uint8_t)(BOARD_CFG_LED_FIRST_PIN + led),
                               GPIO_MODE_OUT);
    }

    if (status == DRV_OK) {
        if (CM4_CycleCounterInit()) {
            s_cyclesPerMs = RCC_GetHCLKFreq() / MS_PER_SECOND;
            s_lastCycles = CM4_CycleCounterGet();
            s_tickMs = 0U;
        } else {
            status = DRV_ERR_TIMEOUT; /* no time base available */
        }
    }

    return status;
}

uint32_t Board_GetTickMs(void)
{
    const uint32_t elapsedMs = (CM4_CycleCounterGet() - s_lastCycles) / s_cyclesPerMs;

    s_lastCycles += elapsedMs * s_cyclesPerMs; /* keep the remainder: no drift */
    s_tickMs += elapsedMs;

    return s_tickMs;
}

void Board_SetLeds(uint8_t pattern)
{
    for (uint8_t led = 0U; led < BOARD_CFG_LED_COUNT; led++) {
        GPIO_WriteToOutputPin(BOARD_CFG_LED_PORT, (uint8_t)(BOARD_CFG_LED_FIRST_PIN + led),
                              (uint8_t)((pattern >> led) & 1U));
    }
}

bool Board_IsButtonPressed(void)
{
    return GPIO_ReadFromInputPin(BOARD_CFG_BUTTON_PORT, BOARD_CFG_BUTTON_PIN) != 0U;
}
