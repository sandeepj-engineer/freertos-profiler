/** @file  LED pattern application. */
#ifndef LED_APP_H_
#define LED_APP_H_

#include <stdint.h>

void LedApp_Init(uint32_t nowMs);

/** @brief Switch to the next pattern, wrapping after the last one. */
void LedApp_NextMode(uint32_t nowMs);

/** @brief Advance the active pattern when its next step is due. */
void LedApp_MainFunction(uint32_t nowMs);

#endif /* LED_APP_H_ */
