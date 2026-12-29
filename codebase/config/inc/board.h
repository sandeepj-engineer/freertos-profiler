/** @file  Board services used by the application. */
#ifndef BOARD_H_
#define BOARD_H_

#include <stdbool.h>
#include <stdint.h>
#include "drv_common.h"

/** @brief Configure the LEDs, the button and the time base. */
Drv_Status_t Board_Init(void);

/** @brief Milliseconds since Board_Init(). Call at least once per counter wrap (25 s at 168 MHz). */
uint32_t Board_GetTickMs(void);

/** @brief Show a pattern on the LEDs: bit 0 is the first LED. */
void Board_SetLeds(uint8_t pattern);

/** @brief Raw (not debounced) button state. */
bool Board_IsButtonPressed(void);

#endif /* BOARD_H_ */
