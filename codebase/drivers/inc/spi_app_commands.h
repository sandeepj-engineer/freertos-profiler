/**
 * @file    spi_app_commands.h
 * @brief   Application-level protocol constants of the SPI + Arduino exercise.
 *
 * These macros used to live inside the SPI driver header. They describe an
 * application protocol, not the peripheral, so they were moved out of the
 * driver. Include this file from the application code that needs them.
 */

#ifndef SPI_APP_COMMANDS_H_
#define SPI_APP_COMMANDS_H_

#define CMD_LED_CTRL      (0x50U)   /**< command: control an LED      */
#define CMD_SENSOR_READ   (0x51U)   /**< command: read a sensor       */
#define CMD_LED_READ      (0x52U)   /**< command: read the LED state  */
#define CMD_PRINT         (0x53U)   /**< command: print data          */
#define CMD_ID_READ       (0x54U)   /**< command: read an ID          */

#define LED_ON            (1U)
#define LED_OFF           (0U)
#define LED_PIN           (9U)      /**< Arduino LED pin number       */

#define ANALOG_PIN0       (0U)
#define ANALOG_PIN1       (1U)
#define ANALOG_PIN2       (2U)
#define ANALOG_PIN3       (3U)
#define ANALOG_PIN4       (4U)

#endif /* SPI_APP_COMMANDS_H_ */
