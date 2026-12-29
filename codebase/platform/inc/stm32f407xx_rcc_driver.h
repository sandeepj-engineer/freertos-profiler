/**
 * @file    stm32f407xx_rcc_driver.h
 * @brief   RCC driver: configure the system clock tree and query its frequencies.
 *
 * Layer: PLATFORM (controller-wide services). Every peripheral driver that needs
 * a bus frequency (I2C, SPI, USART, timers ...) asks this module.
 *
 * Typical start-up:   RCC_ClockConfig168MHz();   then peripheral drivers.
 */

#ifndef STM32F407XX_RCC_DRIVER_H_
#define STM32F407XX_RCC_DRIVER_H_

#include <stdint.h>
#include "drv_common.h"

/* Oscillator frequencies. HSE is board specific: override from the build
 * system (-DHSE_VALUE=25000000U) or from a board header included first. */
#ifndef HSI_VALUE
#define HSI_VALUE  (16000000U)   /**< Internal RC oscillator, 16 MHz */
#endif
#ifndef HSE_VALUE
#define HSE_VALUE  (8000000U)    /**< External oscillator (Discovery/Nucleo-style 8 MHz) */
#endif

/** @name PLL source */
/**@{*/
#define RCC_PLLSRC_HSI     (0U)
#define RCC_PLLSRC_HSE     (1U)
/**@}*/

/** @name AHB prescaler (value = RCC_CFGR.HPRE encoding) */
/**@{*/
#define RCC_AHB_DIV_1      (0x0U)
#define RCC_AHB_DIV_2      (0x8U)
#define RCC_AHB_DIV_4      (0x9U)
#define RCC_AHB_DIV_8      (0xAU)
#define RCC_AHB_DIV_16     (0xBU)
#define RCC_AHB_DIV_64     (0xCU)
#define RCC_AHB_DIV_128    (0xDU)
#define RCC_AHB_DIV_256    (0xEU)
#define RCC_AHB_DIV_512    (0xFU)
/**@}*/

/** @name APB prescaler (value = RCC_CFGR.PPREx encoding) */
/**@{*/
#define RCC_APB_DIV_1      (0x0U)
#define RCC_APB_DIV_2      (0x4U)
#define RCC_APB_DIV_4      (0x5U)
#define RCC_APB_DIV_8      (0x6U)
#define RCC_APB_DIV_16     (0x7U)
/**@}*/

/** @brief System clock configuration: main PLL and bus prescalers. */
typedef struct
{
    uint8_t  PllSource;   /**< RCC_PLLSRC_HSI / RCC_PLLSRC_HSE                     */
    uint8_t  PllM;        /**< 2..63    input divider  (VCO input must be 1..2 MHz) */
    uint16_t PllN;        /**< 50..432  VCO multiplier (VCO output 192..432 MHz)    */
    uint8_t  PllP;        /**< 2, 4, 6 or 8: SYSCLK divider                         */
    uint8_t  PllQ;        /**< 2..15: 48 MHz domain divider (USB, SDIO, RNG)        */
    uint8_t  AhbDiv;      /**< RCC_AHB_DIV_x                                        */
    uint8_t  Apb1Div;     /**< RCC_APB_DIV_x   (PCLK1 must stay <= 42 MHz)          */
    uint8_t  Apb2Div;     /**< RCC_APB_DIV_x   (PCLK2 must stay <= 84 MHz)          */
} RCC_ClockConfig_t;

/**
 * @brief  Run the system clock from the main PLL.
 *
 * Sequence (RM0090): switch to HSI -> stop PLL -> start HSE if needed -> program
 * PLL -> set flash wait states and caches -> set prescalers -> start PLL ->
 * switch SYSCLK. Everything is validated first; on error nothing is changed or
 * the device is left running from HSI (the safe state).
 * Flash wait states assume VDD = 2.7 .. 3.6 V.
 *
 * @return DRV_ERR_PARAM for an invalid configuration (limits above, 168 MHz
 *         SYSCLK/HCLK), DRV_ERR_TIMEOUT if an oscillator / PLL / switch never became ready.
 */
Drv_Status_t RCC_ClockConfig(const RCC_ClockConfig_t *pConfig);

/** @brief 168 MHz from the HSE: AHB /1, APB1 /4 (42 MHz), APB2 /2 (84 MHz). HSE_VALUE must be a whole number of MHz. */
Drv_Status_t RCC_ClockConfig168MHz(void);

/*
 * Frequency queries. All return Hz, or 0 if the register contents describe an
 * invalid clock tree (e.g. SWS = 3, PLLM < 2). Check for 0 before dividing.
 */
uint32_t RCC_GetPLLOutputClock(void);   /**< main PLL "P" output (the SYSCLK path) */
uint32_t RCC_GetSysClockFreq(void);     /**< SYSCLK selected by RCC_CFGR.SWS       */
uint32_t RCC_GetHCLKFreq(void);         /**< AHB clock                             */
uint32_t RCC_GetPCLK1Value(void);       /**< APB1 peripheral clock                 */
uint32_t RCC_GetPCLK2Value(void);       /**< APB2 peripheral clock                 */

#endif /* STM32F407XX_RCC_DRIVER_H_ */
