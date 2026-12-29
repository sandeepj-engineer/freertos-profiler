/** @file  Debounced push button. */
#ifndef BUTTON_H_
#define BUTTON_H_

#include <stdbool.h>
#include <stdint.h>

void Button_Init(void);

/** @brief Sample the button. Returns true once for each debounced press. */
bool Button_MainFunction(uint32_t nowMs);

#endif /* BUTTON_H_ */
