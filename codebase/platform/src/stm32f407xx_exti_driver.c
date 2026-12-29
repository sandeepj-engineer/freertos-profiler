/**
 * @file    stm32f407xx_exti_driver.c
 * @brief   EXTI driver implementation.
 */

#include <stdbool.h>
#include <stdint.h>
#include "stm32f407xx_exti_driver.h"
#include "stm32f407xx_periph_clk.h"
#include "regs/exti_regs.h"
#include "regs/syscfg_regs.h"
#include "stm32f407xx_irq.h"
#include "cm4_core.h"
#include "Std_Types.h"

#define EXTI_PORT_CODE_MAX   (8U)
#define EXTI_CR_FIELD_WIDTH  (4U)

static uint32_t EXTI_RoutedPort(uint8_t line)
{
    const uint32_t shift = ((uint32_t)line & 3U) * EXTI_CR_FIELD_WIDTH;

    return (SYSCFG->EXTICR[(uint32_t)line >> 2U] >> shift) & 0xFU;
}

Drv_Status_t EXTI_LineConfig(uint8_t line, uint8_t portCode, uint8_t trigger)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((line < EXTI_LINE_COUNT) && (portCode <= EXTI_PORT_CODE_MAX) &&
        (trigger >= EXTI_TRIGGER_FALLING) && (trigger <= EXTI_TRIGGER_BOTH))
    {
        status = PERIPH_CLK_Control(SYSCFG, ENABLE);       /* SYSCFG must be clocked to reach EXTICR */

        if (status == DRV_OK)
        {
            const uint32_t lineMask = DRV_BIT(line);
            const uint32_t key      = CM4_EnterCritical();   /* check and claim as one step */
            const bool     inUse    = ((EXTI->IMR & lineMask) != 0U);

            if (inUse && (EXTI_RoutedPort(line) != portCode))
            {
                status = DRV_ERR_BUSY;       /* another port already owns this line */
            }
            else
            {
                Drv_WriteField(&SYSCFG->EXTICR[(uint32_t)line >> 2U],
                               ((uint32_t)line & 3U) * EXTI_CR_FIELD_WIDTH, EXTI_CR_FIELD_WIDTH, portCode);

                EXTI->IMR &= ~lineMask;                    /* masked while it is reconfigured */

                if ((trigger & EXTI_TRIGGER_FALLING) != 0U)
                {
                    EXTI->FTSR |= lineMask;
                }
                else
                {
                    EXTI->FTSR &= ~lineMask;
                }
                if ((trigger & EXTI_TRIGGER_RISING) != 0U)
                {
                    EXTI->RTSR |= lineMask;
                }
                else
                {
                    EXTI->RTSR &= ~lineMask;
                }

                EXTI->PR   = lineMask;                     /* write-1-to-clear: drop a stale request */
                EXTI->IMR |= lineMask;                     /* unmask last                            */

            }
            CM4_ExitCritical(key);
        }
    }

    return status;
}

Drv_Status_t EXTI_CheckRoute(uint8_t line, uint8_t portCode)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((line < EXTI_LINE_COUNT) && (portCode <= EXTI_PORT_CODE_MAX))
    {
        status = PERIPH_CLK_Control(SYSCFG, ENABLE);

        if (status == DRV_OK)
        {
            const bool inUse = ((EXTI->IMR & DRV_BIT(line)) != 0U);

            if (inUse && (EXTI_RoutedPort(line) != portCode))
            {
                status = DRV_ERR_BUSY;
            }
        }
    }

    return status;
}

Drv_Status_t EXTI_LineDeConfig(uint8_t line, uint8_t portCode)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((line < EXTI_LINE_COUNT) && (portCode <= EXTI_PORT_CODE_MAX))
    {
        status = PERIPH_CLK_Control(SYSCFG, ENABLE);

        if ((status == DRV_OK) && (EXTI_RoutedPort(line) == portCode))
        {
            const uint32_t lineMask = DRV_BIT(line);
            const uint32_t key      = CM4_EnterCritical();

            EXTI->IMR  &= ~lineMask;
            EXTI->RTSR &= ~lineMask;
            EXTI->FTSR &= ~lineMask;
            EXTI->PR    = lineMask;
            CM4_ExitCritical(key);
        }
        else if (status == DRV_OK)
        {
            status = DRV_ERR_PARAM;          /* line is routed to another port: not ours to disable */
        }
        else
        {
            /* clock error propagated */
        }
    }

    return status;
}

bool EXTI_IsPending(uint8_t line)
{
    return (line < EXTI_LINE_COUNT) && ((EXTI->PR & DRV_BIT(line)) != 0U);
}

void EXTI_ClearPending(uint8_t line)
{
    if (line < EXTI_LINE_COUNT)
    {
        /* PR is rc_w1. Write ONLY this bit: "PR |= mask" would write back every pending
         * bit and silently discard other lines' requests. */
        EXTI->PR = DRV_BIT(line);
    }
}

Drv_Status_t EXTI_GetIRQNumber(uint8_t line, uint8_t *pIrq)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pIrq != NULL) && (line < EXTI_LINE_COUNT))
    {
        if (line <= 4U)
        {
            *pIrq = (uint8_t)(IRQ_NO_EXTI0 + line);
        }
        else if (line <= 9U)
        {
            *pIrq = (uint8_t)IRQ_NO_EXTI9_5;
        }
        else
        {
            *pIrq = (uint8_t)IRQ_NO_EXTI15_10;
        }
        status = DRV_OK;
    }

    return status;
}
