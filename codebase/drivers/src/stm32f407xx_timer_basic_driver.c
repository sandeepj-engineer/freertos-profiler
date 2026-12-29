/**
 * @file    stm32f407xx_timer_basic_driver.c
 * @brief   TIM6 / TIM7 basic timer driver implementation.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "stm32f407xx_timer_basic_driver.h"
#include "cm4_core.h"
#include "stm32f407xx_rcc_driver.h"
#include "stm32f407xx_periph_clk.h"
#include "drv_timeout.h"

/* Overridable for host-side unit tests. */
#ifndef TIMB_IS_INSTANCE
#define TIMB_IS_INSTANCE(p)   (((p) == TIM6) || ((p) == TIM7))
#endif

#define TIMB_PSC_MAX   (65536U)

static bool TIMB_IsHandleValid(const TIMB_Handle_t *h)
{
    return (h != NULL) && (h->pTIMx != NULL) && TIMB_IS_INSTANCE(h->pTIMx);
}

/** TIMxCLK of the APB1 timers: PCLK1, or twice PCLK1 when the APB1 prescaler is not 1. */
static uint32_t TIMB_KernelClock(void)
{
    const uint32_t pclk1 = RCC_GetPCLK1Value();
    const uint32_t hclk  = RCC_GetHCLKFreq();

    return (pclk1 == hclk) ? pclk1 : (pclk1 * 2U);
}

Drv_Status_t TIMB_Init(TIMB_Handle_t *pHandle)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (TIMB_IsHandleValid(pHandle) && (pHandle->Config.TickHz > 0U) &&
        (pHandle->Config.Period >= 1U) && (pHandle->Config.Period <= TIMB_PERIOD_MAX))
    {
        const uint32_t kernel = TIMB_KernelClock();
        const uint32_t div    = (kernel != 0U) ? (kernel / pHandle->Config.TickHz) : 0U;

        if ((div >= 1U) && (div <= TIMB_PSC_MAX) && ((div * pHandle->Config.TickHz) == kernel))
        {
            status = PERIPH_CLK_Control(pHandle->pTIMx, ENABLE);

            if (status == DRV_OK)
            {
                TIMB_RegDef_t *p = pHandle->pTIMx;

                p->CR1  = 0U;                                   /* stopped, no preload, no one-pulse */
                p->DIER = 0U;
                p->PSC  = div - 1U;
                p->ARR  = pHandle->Config.Period - 1U;
                p->EGR  = DRV_BIT(TIMB_EGR_UG);                 /* load PSC / ARR now */
                p->SR   = 0U;                                   /* UG sets UIF: drop it */
                pHandle->Running = 0U;
            }
        }
    }

    return status;
}

Drv_Status_t TIMB_DeInit(TIMB_RegDef_t *pTIMx)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pTIMx != NULL) && TIMB_IS_INSTANCE(pTIMx))
    {
        status = PERIPH_CLK_Reset(pTIMx);
    }

    return status;
}

Drv_Status_t TIMB_Start(TIMB_Handle_t *pHandle)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (TIMB_IsHandleValid(pHandle))
    {
        pHandle->pTIMx->SR   = 0U;
        CM4_SetBits(&pHandle->pTIMx->CR1, DRV_BIT(TIMB_CR1_CEN));
        pHandle->Running     = 1U;
        status = DRV_OK;
    }

    return status;
}

Drv_Status_t TIMB_StartIT(TIMB_Handle_t *pHandle)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (TIMB_IsHandleValid(pHandle))
    {
        pHandle->pTIMx->SR    = 0U;                              /* no stale flag: no immediate interrupt */
        CM4_SetBits(&pHandle->pTIMx->DIER, DRV_BIT(TIMB_DIER_UIE));
        status = TIMB_Start(pHandle);
    }

    return status;
}

Drv_Status_t TIMB_Stop(TIMB_Handle_t *pHandle)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (TIMB_IsHandleValid(pHandle))
    {
        CM4_ClearBits(&pHandle->pTIMx->CR1, DRV_BIT(TIMB_CR1_CEN));
        CM4_ClearBits(&pHandle->pTIMx->DIER, DRV_BIT(TIMB_DIER_UIE));
        pHandle->Running      = 0U;
        status = DRV_OK;
    }

    return status;
}

Drv_Status_t TIMB_WaitUpdate(TIMB_Handle_t *pHandle, uint32_t timeoutMs)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (TIMB_IsHandleValid(pHandle))
    {
        status = Drv_WaitBitsSet(&pHandle->pTIMx->SR, DRV_BIT(TIMB_SR_UIF), timeoutMs);

        if (status == DRV_OK)
        {
            pHandle->pTIMx->SR = ~DRV_BIT(TIMB_SR_UIF);          /* rc_w0: write 0 to UIF, 1 elsewhere */
        }
    }

    return status;
}

void TIMB_IRQHandling(TIMB_Handle_t *pHandle)
{
    if (TIMB_IsHandleValid(pHandle))
    {
        const uint32_t sr   = pHandle->pTIMx->SR;
        const uint32_t dier = pHandle->pTIMx->DIER;

        if (((sr & DRV_BIT(TIMB_SR_UIF)) != 0U) && ((dier & DRV_BIT(TIMB_DIER_UIE)) != 0U))
        {
            pHandle->pTIMx->SR = ~DRV_BIT(TIMB_SR_UIF);          /* clear first: the callback may take long */
            TIMB_ApplicationEventCallback(pHandle, TIMB_EVENT_UPDATE);
        }
    }
}

DRV_WEAK void TIMB_ApplicationEventCallback(TIMB_Handle_t *pHandle, uint8_t AppEv)
{
    (void)pHandle;
    (void)AppEv;
}
