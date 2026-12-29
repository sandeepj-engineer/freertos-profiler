/**
 * @file    stm32f407xx_irq.h
 * @brief   STM32F407xx interrupt request numbers (RM0090 vector table).
 *
 * Layer: DEVICE. Add the IRQ numbers of a new peripheral here.
 */

#ifndef STM32F407XX_IRQ_H_
#define STM32F407XX_IRQ_H_

/** @name EXTI */
/**@{*/
#define IRQ_NO_EXTI0      (6U)
#define IRQ_NO_EXTI1      (7U)
#define IRQ_NO_EXTI2      (8U)
#define IRQ_NO_EXTI3      (9U)
#define IRQ_NO_EXTI4      (10U)
#define IRQ_NO_EXTI9_5    (23U)
#define IRQ_NO_EXTI15_10  (40U)
/**@}*/

/** @name Basic timers */
/**@{*/
#define IRQ_NO_TIM6_DAC   (54U)
#define IRQ_NO_TIM7       (55U)
/**@}*/

/** @name SPI */
/**@{*/
#define IRQ_NO_SPI1  (35U)
#define IRQ_NO_SPI2  (36U)
#define IRQ_NO_SPI3  (51U)
/**@}*/

/** @name I2C */
/**@{*/
#define IRQ_NO_I2C1_EV  (31U)
#define IRQ_NO_I2C1_ER  (32U)
#define IRQ_NO_I2C2_EV  (33U)
#define IRQ_NO_I2C2_ER  (34U)
#define IRQ_NO_I2C3_EV  (72U)
#define IRQ_NO_I2C3_ER  (73U)
/**@}*/

/** @name USART/UART */
/**@{*/
#define IRQ_NO_USART1  (37U)
#define IRQ_NO_USART2  (38U)
#define IRQ_NO_USART3  (39U)
#define IRQ_NO_UART4   (52U)
#define IRQ_NO_UART5   (53U)
#define IRQ_NO_USART6  (71U)
/**@}*/

/** @name NVIC priority levels (4 implemented bits, 0 = highest) */
/**@{*/
#define NVIC_IRQ_PRI0   (0U)
#define NVIC_IRQ_PRI1   (1U)
#define NVIC_IRQ_PRI2   (2U)
#define NVIC_IRQ_PRI3   (3U)
#define NVIC_IRQ_PRI4   (4U)
#define NVIC_IRQ_PRI5   (5U)
#define NVIC_IRQ_PRI6   (6U)
#define NVIC_IRQ_PRI7   (7U)
#define NVIC_IRQ_PRI8   (8U)
#define NVIC_IRQ_PRI9   (9U)
#define NVIC_IRQ_PRI10  (10U)
#define NVIC_IRQ_PRI11  (11U)
#define NVIC_IRQ_PRI12  (12U)
#define NVIC_IRQ_PRI13  (13U)
#define NVIC_IRQ_PRI14  (14U)
#define NVIC_IRQ_PRI15  (15U)
/**@}*/

#endif /* STM32F407XX_IRQ_H_ */
