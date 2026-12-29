/**
 * @file    stm32f407xx_gpio_driver.h
 * @brief   GPIO driver API for the STM32F407xx.
 *
 * Layer: DRIVER MODULE. Depends only on lower layers: common, cortex_m4 (NVIC),
 * device (GPIO registers) and platform (peripheral clocks, EXTI).
 *
 * Notes
 *  - Init/DeInit/clock/IRQ-configuration calls return Drv_Status_t.
 *  - Hot-path calls (read/write/toggle) ignore invalid arguments and return 0,
 *    so they never touch hardware with a bad pin number. Build with
 *    -DDRV_USE_ASSERT to stop on such a call during development.
 *  - Initialisation is not re-entrant: do not call GPIO_Init() on the same
 *    port/EXTI line from an ISR and the main context concurrently.
 */

#ifndef STM32F407XX_GPIO_DRIVER_H_
#define STM32F407XX_GPIO_DRIVER_H_

#include <stdint.h>
#include "regs/gpio_regs.h"
#include "stm32f407xx_irq.h"
#include "drv_common.h"
#include "stm32f407xx_nvic_driver.h"
#include "Std_Types.h"

#define GPIO_PIN_COUNT  (16U)

/** @brief Pin configuration. Fields are 8-bit: the values are tiny. */
typedef struct
{
    uint8_t GPIO_PinNumber;       /**< GPIO_PIN_NO_x                        */
    uint8_t GPIO_PinMode;         /**< GPIO_MODE_x                          */
    uint8_t GPIO_PinSpeed;        /**< GPIO_SPEED_x                         */
    uint8_t GPIO_PinPuPdControl;  /**< GPIO_NO_PUPD / GPIO_PIN_PU / _PD     */
    uint8_t GPIO_PinOPType;       /**< GPIO_OP_TYPE_PP / GPIO_OP_TYPE_OD    */
    uint8_t GPIO_PinAltFunMode;   /**< Alternate function 0..15 (ALTFN only)*/
} GPIO_PinConfig_t;

/** @brief GPIO handle: port + pin configuration. */
typedef struct
{
    GPIO_RegDef_t   *pGPIOx;
    GPIO_PinConfig_t GPIO_PinConfig;
} GPIO_Handle_t;

/** @name GPIO pin numbers */
/**@{*/
#define GPIO_PIN_NO_0    (0U)
#define GPIO_PIN_NO_1    (1U)
#define GPIO_PIN_NO_2    (2U)
#define GPIO_PIN_NO_3    (3U)
#define GPIO_PIN_NO_4    (4U)
#define GPIO_PIN_NO_5    (5U)
#define GPIO_PIN_NO_6    (6U)
#define GPIO_PIN_NO_7    (7U)
#define GPIO_PIN_NO_8    (8U)
#define GPIO_PIN_NO_9    (9U)
#define GPIO_PIN_NO_10   (10U)
#define GPIO_PIN_NO_11   (11U)
#define GPIO_PIN_NO_12   (12U)
#define GPIO_PIN_NO_13   (13U)
#define GPIO_PIN_NO_14   (14U)
#define GPIO_PIN_NO_15   (15U)
/**@}*/

/** @name GPIO modes (values 0..3 map 1:1 to MODER) */
/**@{*/
#define GPIO_MODE_IN     (0U)
#define GPIO_MODE_OUT    (1U)
#define GPIO_MODE_ALTFN  (2U)
#define GPIO_MODE_ANALOG (3U)
#define GPIO_MODE_IT_FT  (4U)   /**< Interrupt, falling edge        */
#define GPIO_MODE_IT_RT  (5U)   /**< Interrupt, rising edge         */
#define GPIO_MODE_IT_RFT (6U)   /**< Interrupt, rising + falling    */
/**@}*/

/** @name GPIO output speeds */
/**@{*/
#define GPIO_SPEED_LOW    (0U)
#define GPIO_SPEED_MEDIUM (1U)
#define GPIO_SPEED_FAST   (2U)
#define GPIO_SPEED_HIGH   (3U)
/**@}*/

/** @name GPIO pull-up / pull-down */
/**@{*/
#define GPIO_NO_PUPD     (0U)
#define GPIO_PIN_PU      (1U)
#define GPIO_PIN_PD      (2U)
/**@}*/

/** @name GPIO output type */
/**@{*/
#define GPIO_OP_TYPE_PP  (0U)
#define GPIO_OP_TYPE_OD  (1U)
/**@}*/

/** @brief Enable or disable the AHB1 clock of a GPIO port (via the platform clock table). */
Drv_Status_t GPIO_PeripheralClockControl(const GPIO_RegDef_t *pGPIOx, uint8_t EnorDi);

/**
 * @brief  Configure one pin. Enables the port clock internally.
 * @return DRV_ERR_PARAM if the handle, port or any configuration field is
 *         invalid; DRV_ERR_BUSY if an interrupt mode needs an EXTI line that
 *         another port already uses. No pin register is touched in either case.
 */
Drv_Status_t GPIO_Init(const GPIO_Handle_t *pGPIOHandle);

/**
 * @brief  Return ONE pin to its reset state (input, no pull, low speed, AF0) and
 *         release its EXTI line. Other pins of the port are untouched.
 * @note   PA13/PA14/PA15/PB3/PB4 reset to debug alternate functions in hardware;
 *         this function sets them to plain input like any other pin.
 */
Drv_Status_t GPIO_PinDeInit(const GPIO_Handle_t *pGPIOHandle);

/**
 * @brief  Reset a WHOLE port through RCC_AHB1RSTR. Affects every pin of the port,
 *         including pins other modules configured: prefer GPIO_PinDeInit().
 * @note   EXTI/NVIC configuration of that port's pins is NOT undone.
 */
Drv_Status_t GPIO_DeInit(GPIO_RegDef_t *pGPIOx);

/** @brief  Read one input pin. Returns 0 or 1 (0 on invalid arguments). */
uint8_t  GPIO_ReadFromInputPin(const GPIO_RegDef_t *pGPIOx, uint8_t PinNumber);

/** @brief  Read the whole input data register of a port. */
uint16_t GPIO_ReadFromInputPort(const GPIO_RegDef_t *pGPIOx);

/** @brief  Atomically set (GPIO_PIN_SET) or clear (anything else) one pin via BSRR. */
void GPIO_WriteToOutputPin(GPIO_RegDef_t *pGPIOx, uint8_t PinNumber, uint8_t value);

/** @brief  Write the whole output data register of a port. */
void GPIO_WriteToOutputPort(GPIO_RegDef_t *pGPIOx, uint16_t value);

/** @brief  Toggle one output pin through BSRR (other pins are not touched). */
void GPIO_ToggleOutputPin(GPIO_RegDef_t *pGPIOx, uint8_t PinNumber);

/** @brief  NVIC interrupt number that serves a pin's EXTI line (so the application need not know it). */
Drv_Status_t GPIO_GetIRQNumber(uint8_t PinNumber, uint8_t *pIRQNumber);

/** @brief  Enable/disable an IRQ in the NVIC. Inline wrapper kept for API compatibility. */
static inline Drv_Status_t GPIO_IRQInterruptConfig(uint8_t IRQNumber, uint8_t EnorDi)
{
    return CM4_NVIC_Control(IRQNumber, EnorDi);
}

/** @brief  Set an IRQ priority 0..15 (0 = highest). Inline wrapper kept for API compatibility. */
static inline Drv_Status_t GPIO_IRQPriorityConfig(uint8_t IRQNumber, uint8_t IRQPriority)
{
    return CM4_NVIC_SetPriority(IRQNumber, IRQPriority);
}

/**
 * @brief  Clear the EXTI pending flag of a pin. Call from the EXTI ISR.
 * @note   EXTI9_5 and EXTI15_10 are shared handlers: call this once per pin
 *         that may have fired.
 */
void GPIO_IRQHandling(uint8_t PinNumber);

#endif /* STM32F407XX_GPIO_DRIVER_H_ */
