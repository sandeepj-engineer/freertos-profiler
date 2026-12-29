/**
 * @file    regs/rcc_regs.h
 * @brief   RCC register layout, instance and bit positions.
 *
 * Layer: DEVICE (controller registers only, no logic).
 */

#ifndef RCC_REGS_H_
#define RCC_REGS_H_

#include <stdint.h>
#include <stddef.h>
#include "stm32f407xx_memmap.h"
#include "drv_compiler.h"
#include "Std_Types.h"

#ifndef REG_IO
#define REG_IO volatile              /**< Qualifier for memory-mapped registers */
#endif

/** @brief RCC registers (STM32F407 layout, RM0090 section 6.3). */
typedef struct
{
    REG_IO uint32_t CR;          /**< 0x00 */
    REG_IO uint32_t PLLCFGR;     /**< 0x04 */
    REG_IO uint32_t CFGR;        /**< 0x08 */
    REG_IO uint32_t CIR;         /**< 0x0C */
    REG_IO uint32_t AHB1RSTR;    /**< 0x10 */
    REG_IO uint32_t AHB2RSTR;    /**< 0x14 */
    REG_IO uint32_t AHB3RSTR;    /**< 0x18 */
    uint32_t        RESERVED0;   /**< 0x1C */
    REG_IO uint32_t APB1RSTR;    /**< 0x20 */
    REG_IO uint32_t APB2RSTR;    /**< 0x24 */
    uint32_t        RESERVED1[2];/**< 0x28 - 0x2C */
    REG_IO uint32_t AHB1ENR;     /**< 0x30 */
    REG_IO uint32_t AHB2ENR;     /**< 0x34 */
    REG_IO uint32_t AHB3ENR;     /**< 0x38 */
    uint32_t        RESERVED2;   /**< 0x3C */
    REG_IO uint32_t APB1ENR;     /**< 0x40 */
    REG_IO uint32_t APB2ENR;     /**< 0x44 */
    uint32_t        RESERVED3[2];/**< 0x48 - 0x4C */
    REG_IO uint32_t AHB1LPENR;   /**< 0x50 */
    REG_IO uint32_t AHB2LPENR;   /**< 0x54 */
    REG_IO uint32_t AHB3LPENR;   /**< 0x58 */
    uint32_t        RESERVED4;   /**< 0x5C */
    REG_IO uint32_t APB1LPENR;   /**< 0x60 */
    REG_IO uint32_t APB2LPENR;   /**< 0x64 */
    uint32_t        RESERVED5[2];/**< 0x68 - 0x6C */
    REG_IO uint32_t BDCR;        /**< 0x70 */
    REG_IO uint32_t CSR;         /**< 0x74 */
    uint32_t        RESERVED6[2];/**< 0x78 - 0x7C */
    REG_IO uint32_t SSCGR;       /**< 0x80 */
    REG_IO uint32_t PLLI2SCFGR;  /**< 0x84 */
} RCC_RegDef_t;

DRV_STATIC_ASSERT(offsetof(RCC_RegDef_t, AHB1RSTR)   == 0x10U, "RCC layout");
DRV_STATIC_ASSERT(offsetof(RCC_RegDef_t, APB1RSTR)   == 0x20U, "RCC layout");
DRV_STATIC_ASSERT(offsetof(RCC_RegDef_t, AHB1ENR)    == 0x30U, "RCC layout");
DRV_STATIC_ASSERT(offsetof(RCC_RegDef_t, APB1ENR)    == 0x40U, "RCC layout");
DRV_STATIC_ASSERT(offsetof(RCC_RegDef_t, APB2ENR)    == 0x44U, "RCC layout");
DRV_STATIC_ASSERT(offsetof(RCC_RegDef_t, AHB1LPENR)  == 0x50U, "RCC layout");
DRV_STATIC_ASSERT(offsetof(RCC_RegDef_t, APB1LPENR)  == 0x60U, "RCC layout");
DRV_STATIC_ASSERT(offsetof(RCC_RegDef_t, BDCR)       == 0x70U, "RCC layout");
DRV_STATIC_ASSERT(offsetof(RCC_RegDef_t, SSCGR)      == 0x80U, "RCC layout");
DRV_STATIC_ASSERT(offsetof(RCC_RegDef_t, PLLI2SCFGR) == 0x84U, "RCC layout");

#define RCC          ((RCC_RegDef_t *)RCC_BASEADDR)

/** @name RCC_CR */
/**@{*/
#define RCC_CR_HSION      (0U)
#define RCC_CR_HSIRDY     (1U)
#define RCC_CR_HSITRIM    (3U)
#define RCC_CR_HSICAL     (8U)
#define RCC_CR_HSEON      (16U)
#define RCC_CR_HSERDY     (17U)
#define RCC_CR_HSEBYP     (18U)
#define RCC_CR_CSSON      (19U)
#define RCC_CR_PLLON      (24U)
#define RCC_CR_PLLRDY     (25U)
#define RCC_CR_PLLI2SON   (26U)
#define RCC_CR_PLLI2SRDY  (27U)
/**@}*/

/** @name RCC_PLLCFGR */
/**@{*/
#define RCC_PLLCFGR_PLLM    (0U)
#define RCC_PLLCFGR_PLLN    (6U)
#define RCC_PLLCFGR_PLLP    (16U)
#define RCC_PLLCFGR_PLLSRC  (22U)
#define RCC_PLLCFGR_PLLQ    (24U)
/**@}*/

/** @name RCC_CFGR */
/**@{*/
#define RCC_CFGR_SW       (0U)
#define RCC_CFGR_SWS      (2U)
#define RCC_CFGR_HPRE     (4U)
#define RCC_CFGR_PPRE1    (10U)
#define RCC_CFGR_PPRE2    (13U)
#define RCC_CFGR_RTCPRE   (16U)
#define RCC_CFGR_MCO1     (21U)
#define RCC_CFGR_I2SSRC   (23U)
#define RCC_CFGR_MCO1PRE  (24U)
#define RCC_CFGR_MCO2PRE  (27U)
#define RCC_CFGR_MCO2     (30U)
/**@}*/

/** @name RCC_CIR */
/**@{*/
#define RCC_CIR_LSIRDYF      (0U)
#define RCC_CIR_LSERDYF      (1U)
#define RCC_CIR_HSIRDYF      (2U)
#define RCC_CIR_HSERDYF      (3U)
#define RCC_CIR_PLLRDYF      (4U)
#define RCC_CIR_PLLI2SRDYF   (5U)
#define RCC_CIR_CSSF         (7U)
#define RCC_CIR_LSIRDYIE     (8U)
#define RCC_CIR_LSERDYIE     (9U)
#define RCC_CIR_HSIRDYIE     (10U)
#define RCC_CIR_HSERDYIE     (11U)
#define RCC_CIR_PLLRDYIE     (12U)
#define RCC_CIR_PLLI2SRDYIE  (13U)
#define RCC_CIR_LSIRDYC      (16U)
#define RCC_CIR_LSERDYC      (17U)
#define RCC_CIR_HSIRDYC      (18U)
#define RCC_CIR_HSERDYC      (19U)
#define RCC_CIR_PLLRDYC      (20U)
#define RCC_CIR_PLLI2SRDYC   (21U)
/**@}*/

/** @name RCC_AHB1RSTR */
/**@{*/
#define RCC_AHB1RSTR_GPIOA   (0U)
#define RCC_AHB1RSTR_GPIOB   (1U)
#define RCC_AHB1RSTR_GPIOC   (2U)
#define RCC_AHB1RSTR_GPIOD   (3U)
#define RCC_AHB1RSTR_GPIOE   (4U)
#define RCC_AHB1RSTR_GPIOF   (5U)
#define RCC_AHB1RSTR_GPIOG   (6U)
#define RCC_AHB1RSTR_GPIOH   (7U)
#define RCC_AHB1RSTR_GPIOI   (8U)
#define RCC_AHB1RSTR_CRC     (12U)
#define RCC_AHB1RSTR_DMA1    (21U)
#define RCC_AHB1RSTR_DMA2    (22U)
#define RCC_AHB1RSTR_ETHMAC  (25U)
#define RCC_AHB1RSTR_OTGHS   (29U)
/**@}*/

/** @name RCC_AHB2RSTR */
/**@{*/
#define RCC_AHB2RSTR_DCMI   (0U)
#define RCC_AHB2RSTR_CRYP   (4U)
#define RCC_AHB2RSTR_HASH   (5U)
#define RCC_AHB2RSTR_RNG    (6U)
#define RCC_AHB2RSTR_OTGFS  (7U)
/**@}*/

/** @name RCC_AHB3RSTR */
/**@{*/
#define RCC_AHB3RSTR_FSMC  (0U)
/**@}*/

/** @name RCC_APB1RSTR */
/**@{*/
#define RCC_APB1RSTR_TIM2    (0U)
#define RCC_APB1RSTR_TIM3    (1U)
#define RCC_APB1RSTR_TIM4    (2U)
#define RCC_APB1RSTR_TIM5    (3U)
#define RCC_APB1RSTR_TIM6    (4U)
#define RCC_APB1RSTR_TIM7    (5U)
#define RCC_APB1RSTR_TIM12   (6U)
#define RCC_APB1RSTR_TIM13   (7U)
#define RCC_APB1RSTR_TIM14   (8U)
#define RCC_APB1RSTR_WWDG    (11U)
#define RCC_APB1RSTR_SPI2    (14U)
#define RCC_APB1RSTR_SPI3    (15U)
#define RCC_APB1RSTR_USART2  (17U)
#define RCC_APB1RSTR_USART3  (18U)
#define RCC_APB1RSTR_UART4   (19U)
#define RCC_APB1RSTR_UART5   (20U)
#define RCC_APB1RSTR_I2C1    (21U)
#define RCC_APB1RSTR_I2C2    (22U)
#define RCC_APB1RSTR_I2C3    (23U)
#define RCC_APB1RSTR_CAN1    (25U)
#define RCC_APB1RSTR_CAN2    (26U)
#define RCC_APB1RSTR_PWR     (28U)
#define RCC_APB1RSTR_DAC     (29U)
/**@}*/

/** @name RCC_APB2RSTR */
/**@{*/
#define RCC_APB2RSTR_TIM1    (0U)
#define RCC_APB2RSTR_TIM8    (1U)
#define RCC_APB2RSTR_USART1  (4U)
#define RCC_APB2RSTR_USART6  (5U)
#define RCC_APB2RSTR_ADC     (8U)
#define RCC_APB2RSTR_SDIO    (11U)
#define RCC_APB2RSTR_SPI1    (12U)
#define RCC_APB2RSTR_SYSCFG  (14U)
#define RCC_APB2RSTR_TIM9    (16U)
#define RCC_APB2RSTR_TIM10   (17U)
#define RCC_APB2RSTR_TIM11   (18U)
/**@}*/

/** @name RCC_AHB1LPENR */
/**@{*/
#define RCC_AHB1LPENR_GPIOALPEN      (0U)
#define RCC_AHB1LPENR_GPIOBLPEN      (1U)
#define RCC_AHB1LPENR_GPIOCLPEN      (2U)
#define RCC_AHB1LPENR_GPIODLPEN      (3U)
#define RCC_AHB1LPENR_GPIOELPEN      (4U)
#define RCC_AHB1LPENR_GPIOFLPEN      (5U)
#define RCC_AHB1LPENR_GPIOGLPEN      (6U)
#define RCC_AHB1LPENR_GPIOHLPEN      (7U)
#define RCC_AHB1LPENR_GPIOILPEN      (8U)
#define RCC_AHB1LPENR_CRCLPEN        (12U)
#define RCC_AHB1LPENR_DMA1LPEN       (21U)
#define RCC_AHB1LPENR_DMA2LPEN       (22U)
#define RCC_AHB1LPENR_ETHMACLPEN     (25U)
#define RCC_AHB1LPENR_ETHMACTXLPEN   (26U)
#define RCC_AHB1LPENR_ETHMACRXLPEN   (27U)
#define RCC_AHB1LPENR_ETHMACPTPLPEN  (28U)
#define RCC_AHB1LPENR_OTGHSLPEN      (29U)
#define RCC_AHB1LPENR_OTGHSULPILPEN  (30U)
/**@}*/

/** @name RCC_AHB2LPENR */
/**@{*/
#define RCC_AHB2LPENR_DCMILPEN   (0U)
#define RCC_AHB2LPENR_CRYPLPEN   (4U)
#define RCC_AHB2LPENR_HASHLPEN   (5U)
#define RCC_AHB2LPENR_RNGLPEN    (6U)
#define RCC_AHB2LPENR_OTGFSLPEN  (7U)
/**@}*/

/** @name RCC_AHB3LPENR */
/**@{*/
#define RCC_AHB3LPENR_FSMCLPEN  (0U)
/**@}*/

/** @name RCC_APB1LPENR */
/**@{*/
#define RCC_APB1LPENR_TIM2LPEN    (0U)
#define RCC_APB1LPENR_TIM3LPEN    (1U)
#define RCC_APB1LPENR_TIM4LPEN    (2U)
#define RCC_APB1LPENR_TIM5LPEN    (3U)
#define RCC_APB1LPENR_TIM6LPEN    (4U)
#define RCC_APB1LPENR_TIM7LPEN    (5U)
#define RCC_APB1LPENR_TIM12LPEN   (6U)
#define RCC_APB1LPENR_TIM13LPEN   (7U)
#define RCC_APB1LPENR_TIM14LPEN   (8U)
#define RCC_APB1LPENR_WWDGLPEN    (11U)
#define RCC_APB1LPENR_SPI2LPEN    (14U)
#define RCC_APB1LPENR_SPI3LPEN    (15U)
#define RCC_APB1LPENR_USART2LPEN  (17U)
#define RCC_APB1LPENR_USART3LPEN  (18U)
#define RCC_APB1LPENR_UART4LPEN   (19U)
#define RCC_APB1LPENR_UART5LPEN   (20U)
#define RCC_APB1LPENR_I2C1LPEN    (21U)
#define RCC_APB1LPENR_I2C2LPEN    (22U)
#define RCC_APB1LPENR_I2C3LPEN    (23U)
#define RCC_APB1LPENR_CAN1LPEN    (25U)
#define RCC_APB1LPENR_CAN2LPEN    (26U)
#define RCC_APB1LPENR_PWRLPEN     (28U)
#define RCC_APB1LPENR_DACLPEN     (29U)
/**@}*/

/** @name RCC_APB2LPENR */
/**@{*/
#define RCC_APB2LPENR_TIM1LPEN    (0U)
#define RCC_APB2LPENR_TIM8LPEN    (1U)
#define RCC_APB2LPENR_USART1LPEN  (4U)
#define RCC_APB2LPENR_USART6LPEN  (5U)
#define RCC_APB2LPENR_ADCLPEN     (8U)
#define RCC_APB2LPENR_SDIOLPEN    (11U)
#define RCC_APB2LPENR_SPI1LPEN    (12U)
#define RCC_APB2LPENR_SYSCFGLPEN  (14U)
#define RCC_APB2LPENR_TIM9LPEN    (16U)
#define RCC_APB2LPENR_TIM10LPEN   (17U)
#define RCC_APB2LPENR_TIM11LPEN   (18U)
/**@}*/

/** @name RCC_BDCR */
/**@{*/
#define RCC_BDCR_LSEON   (0U)
#define RCC_BDCR_LSERDY  (1U)
#define RCC_BDCR_LSEBYP  (2U)
#define RCC_BDCR_RTCSEL  (8U)
#define RCC_BDCR_RTCEN   (15U)
#define RCC_BDCR_BDRST   (16U)
/**@}*/

/** @name RCC_CSR */
/**@{*/
#define RCC_CSR_LSION     (0U)
#define RCC_CSR_LSIRDY    (1U)
#define RCC_CSR_RMVF      (24U)
#define RCC_CSR_BORRSTF   (25U)
#define RCC_CSR_PINRSTF   (26U)
#define RCC_CSR_PORRSTF   (27U)
#define RCC_CSR_SFTRSTF   (28U)
#define RCC_CSR_IWDGRSTF  (29U)
#define RCC_CSR_WWDGRSTF  (30U)
#define RCC_CSR_LPWRRSTF  (31U)
/**@}*/

/** @name RCC_SSCGR (SPREADSEL is bit 30) */
/**@{*/
#define RCC_SSCGR_MODPER     (0U)
#define RCC_SSCGR_INCSTEP    (13U)
#define RCC_SSCGR_SPREADSEL  (30U)
#define RCC_SSCGR_SSCGEN     (31U)
/**@}*/

/** @name RCC_PLLI2SCFGR */
/**@{*/
#define RCC_PLLI2SCFGR_PLLI2SN  (6U)
#define RCC_PLLI2SCFGR_PLLI2SR  (28U)
/**@}*/

#endif /* RCC_REGS_H_ */
