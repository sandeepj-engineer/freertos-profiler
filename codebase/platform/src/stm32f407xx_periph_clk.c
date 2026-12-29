/**
 * @file    stm32f407xx_periph_clk.c
 * @brief   Table-driven peripheral clock / reset control.
 *
 * On the STM32F4 the enable bit in RCC_xxxENR and the reset bit in RCC_xxxRSTR of a
 * peripheral have the same position, so the reset-register bit macros describe both.
 *
 * MISRA C:2012 deviation D-001 (Rule 11.4): pointer-to-integer conversion to
 * look the peripheral up by its base address.
 */

#include <stddef.h>
#include <stdint.h>
#include "stm32f407xx_periph_clk.h"
#include "stm32f407xx_memmap.h"
#include "regs/rcc_regs.h"
#include "cm4_core.h"

/* Overridable for host-side unit tests (a RAM struct stands in for a real block). */
#ifndef PERIPH_CLK_ADDR_OF
#define PERIPH_CLK_ADDR_OF(p) ((uintptr_t)(p))
#endif

#define PERIPH_AHB1 (1U)
#define PERIPH_APB1 (2U)
#define PERIPH_APB2 (3U)

typedef struct
{
    uint32_t base; /**< peripheral base address              */
    uint8_t bus; /**< PERIPH_AHB1 / PERIPH_APB1 / PERIPH_APB2 */
    uint8_t bit; /**< bit position in ENR and RSTR         */
} PeriphClkEntry_t;

/* To support a new peripheral: add one row. */
static const PeriphClkEntry_t s_clkMap[] = { { GPIOA_BASEADDR, PERIPH_AHB1, RCC_AHB1RSTR_GPIOA },
                                             { GPIOB_BASEADDR, PERIPH_AHB1, RCC_AHB1RSTR_GPIOB },
                                             { GPIOC_BASEADDR, PERIPH_AHB1, RCC_AHB1RSTR_GPIOC },
                                             { GPIOD_BASEADDR, PERIPH_AHB1, RCC_AHB1RSTR_GPIOD },
                                             { GPIOE_BASEADDR, PERIPH_AHB1, RCC_AHB1RSTR_GPIOE },
                                             { GPIOF_BASEADDR, PERIPH_AHB1, RCC_AHB1RSTR_GPIOF },
                                             { GPIOG_BASEADDR, PERIPH_AHB1, RCC_AHB1RSTR_GPIOG },
                                             { GPIOH_BASEADDR, PERIPH_AHB1, RCC_AHB1RSTR_GPIOH },
                                             { GPIOI_BASEADDR, PERIPH_AHB1, RCC_AHB1RSTR_GPIOI },
                                             { DMA1_BASEADDR, PERIPH_AHB1, RCC_AHB1RSTR_DMA1 },
                                             { DMA2_BASEADDR, PERIPH_AHB1, RCC_AHB1RSTR_DMA2 },
                                             { TIM6_BASEADDR, PERIPH_APB1, RCC_APB1RSTR_TIM6 },
                                             { TIM7_BASEADDR, PERIPH_APB1, RCC_APB1RSTR_TIM7 },
                                             { I2C1_BASEADDR, PERIPH_APB1, RCC_APB1RSTR_I2C1 },
                                             { I2C2_BASEADDR, PERIPH_APB1, RCC_APB1RSTR_I2C2 },
                                             { I2C3_BASEADDR, PERIPH_APB1, RCC_APB1RSTR_I2C3 },
                                             { SPI2_BASEADDR, PERIPH_APB1, RCC_APB1RSTR_SPI2 },
                                             { SPI3_BASEADDR, PERIPH_APB1, RCC_APB1RSTR_SPI3 },
                                             { USART2_BASEADDR, PERIPH_APB1, RCC_APB1RSTR_USART2 },
                                             { USART3_BASEADDR, PERIPH_APB1, RCC_APB1RSTR_USART3 },
                                             { UART4_BASEADDR, PERIPH_APB1, RCC_APB1RSTR_UART4 },
                                             { UART5_BASEADDR, PERIPH_APB1, RCC_APB1RSTR_UART5 },
                                             { SPI1_BASEADDR, PERIPH_APB2, RCC_APB2RSTR_SPI1 },
                                             { USART1_BASEADDR, PERIPH_APB2, RCC_APB2RSTR_USART1 },
                                             { USART6_BASEADDR, PERIPH_APB2, RCC_APB2RSTR_USART6 },
                                             { SYSCFG_BASEADDR, PERIPH_APB2,
                                               RCC_APB2RSTR_SYSCFG } };

#define PERIPH_MAP_COUNT (sizeof(s_clkMap) / sizeof(s_clkMap[0]))

static const PeriphClkEntry_t *PERIPH_CLK_Find(const void *pPeriph)
{
    const PeriphClkEntry_t *pFound = NULL;

    if (pPeriph != NULL) {
        const uintptr_t addr = PERIPH_CLK_ADDR_OF(pPeriph);
        size_t i;

        for (i = 0U; i < PERIPH_MAP_COUNT; i++) {
            if (s_clkMap[i].base == addr) {
                pFound = &s_clkMap[i];
            }
        }
    }

    return pFound;
}

static volatile uint32_t *PERIPH_CLK_Enr(uint8_t bus)
{
    volatile uint32_t *pReg = &RCC->APB2ENR;

    if (bus == PERIPH_AHB1) {
        pReg = &RCC->AHB1ENR;
    } else if (bus == PERIPH_APB1) {
        pReg = &RCC->APB1ENR;
    } else {
        /* APB2 */
    }

    return pReg;
}

static volatile uint32_t *PERIPH_CLK_Rstr(uint8_t bus)
{
    volatile uint32_t *pReg = &RCC->APB2RSTR;

    if (bus == PERIPH_AHB1) {
        pReg = &RCC->AHB1RSTR;
    } else if (bus == PERIPH_APB1) {
        pReg = &RCC->APB1RSTR;
    } else {
        /* APB2 */
    }

    return pReg;
}

Drv_Status_t PERIPH_CLK_Control(const void *pPeriph, uint8_t EnorDi)
{
    const PeriphClkEntry_t *pEntry = PERIPH_CLK_Find(pPeriph);
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pEntry != NULL) && ((EnorDi == ENABLE) || (EnorDi == DISABLE))) {
        volatile uint32_t *pEnr = PERIPH_CLK_Enr(pEntry->bus);
        const uint32_t bit = DRV_BIT(pEntry->bit);
        const uint32_t key = CM4_EnterCritical(); /* RMW on a register shared by all peripherals */

        if (EnorDi == ENABLE) {
            uint32_t readBack;

            *pEnr |= bit;
            readBack = *pEnr; /* clock-enable errata: read back before the first access */
            (void)readBack;
        } else {
            *pEnr &= ~bit;
        }

        CM4_ExitCritical(key);
        status = DRV_OK;
    }

    return status;
}

Drv_Status_t PERIPH_CLK_Reset(const void *pPeriph)
{
    const PeriphClkEntry_t *pEntry = PERIPH_CLK_Find(pPeriph);
    Drv_Status_t status = DRV_ERR_PARAM;

    if (pEntry != NULL) {
        volatile uint32_t *pRstr = PERIPH_CLK_Rstr(pEntry->bus);
        const uint32_t bit = DRV_BIT(pEntry->bit);
        const uint32_t key = CM4_EnterCritical();

        *pRstr |= bit;
        *pRstr &= ~bit;

        CM4_ExitCritical(key);
        status = DRV_OK;
    }

    return status;
}
