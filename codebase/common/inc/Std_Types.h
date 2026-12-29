/*
 * Std_Types.h
 *
 *  Created on: Oct 26, 2025
 *      Author: Sandeep J (revised)
 */

#ifndef INC_STD_TYPES_H_
#define INC_STD_TYPES_H_

/**
 * @name Generic macros
 * Unsigned so they can be compared with uint8_t/uint32_t arguments without
 * signed/unsigned mixing (MISRA C:2012 10.4).
 *
 * NOTE: SET and RESET are very common identifiers. They clash with the ST HAL
 * (enum constants of the same name) if HAL/CMSIS headers are ever included.
 * Prefer FLAG_SET/FLAG_RESET and GPIO_PIN_SET/GPIO_PIN_RESET in new code.
 */
/**@{*/
#define ENABLE          (1U)        /**< Enable macro               */
#define DISABLE         (0U)        /**< Disable macro              */
#define SET             ENABLE      /**< Set macro                  */
#define RESET           DISABLE     /**< Reset macro                */
#define GPIO_PIN_SET    SET         /**< GPIO pin set macro         */
#define GPIO_PIN_RESET  RESET       /**< GPIO pin reset macro       */
#define FLAG_SET        SET         /**< Flag set macro             */
#define FLAG_RESET      RESET       /**< Flag reset macro           */
/**@}*/

/** @brief Qualifier for memory-mapped 32-bit registers. */
#define REG_IO          volatile

/** @brief Weak-symbol attribute (GCC/Clang). */
#define WEAK_FUNC       __attribute__((weak))

/*
 * Legacy aliases. Identifiers starting with a double underscore are reserved
 * (MISRA C:2012 Rule 21.2). They are kept so existing SPI/I2C/USART code still
 * builds; define STD_TYPES_NO_LEGACY_ALIASES in MISRA builds to remove them.
 */
#ifndef STD_TYPES_NO_LEGACY_ALIASES
#define __vo            REG_IO
#ifndef __weak
#define __weak          WEAK_FUNC
#endif
#endif

#endif /* INC_STD_TYPES_H_ */
