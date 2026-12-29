/** @file  Board wiring (STM32F407G-DISC1). Change pins here only. */
#ifndef BOARD_CFG_H_
#define BOARD_CFG_H_

#define BOARD_CFG_BUTTON_PORT (GPIOA)
#define BOARD_CFG_BUTTON_PIN (GPIO_PIN_NO_0) /**< User button, active high */

#define BOARD_CFG_LED_PORT (GPIOD)
#define BOARD_CFG_LED_FIRST_PIN (GPIO_PIN_NO_12) /**< LEDs on consecutive pins */
#define BOARD_CFG_LED_COUNT (4U)

#endif /* BOARD_CFG_H_ */
