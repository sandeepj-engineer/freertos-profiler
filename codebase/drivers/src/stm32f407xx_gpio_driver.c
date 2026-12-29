/**
 * @file    stm32f407xx_gpio_driver.c
 * @brief   GPIO driver implementation for the STM32F407xx.
 *
 * MISRA C:2012 deviation D-001 (Rule 11.4, advisory): the port pointer is
 * converted to an integer to derive the port index.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "stm32f407xx_gpio_driver.h"
#include "stm32f407xx_exti_driver.h"
#include "stm32f407xx_periph_clk.h"
#include "stm32f407xx_memmap.h"
#include "cm4_core.h"

#define GPIO_PORT_COUNT        (9U)        /* GPIOA .. GPIOI                 */
#define GPIO_PORT_STRIDE       (0x0400U)
#define GPIO_BSRR_RESET_SHIFT  (16U)
#define GPIO_AF_MAX            (15U)

/* Overridable for host-side unit tests (ports replaced by RAM structs). */
#ifndef GPIO_PORT_ADDR
#define GPIO_PORT_ADDR(i)      ((uintptr_t)(GPIOA_BASEADDR + ((uint32_t)(i) * GPIO_PORT_STRIDE)))
#endif

/* ------------------------------------------------------------------------- */
/* Private helpers                                                           */
/* ------------------------------------------------------------------------- */

/** Decode GPIOx pointer -> port index 0..8 (A..I). Also the EXTI port code. */
static Drv_Status_t GPIO_GetPortIndex(const GPIO_RegDef_t *pGPIOx, uint8_t *pIndex)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((pGPIOx != NULL) && (pIndex != NULL))
    {
        const uintptr_t addr = (uintptr_t)pGPIOx;
        uint8_t         i;

        for (i = 0U; i < GPIO_PORT_COUNT; i++)
        {
            if (addr == GPIO_PORT_ADDR(i))
            {
                *pIndex = i;
                status  = DRV_OK;
            }
        }
    }

    return status;
}

static bool GPIO_IsConfigValid(const GPIO_PinConfig_t *pCfg)
{
    return (pCfg->GPIO_PinNumber       <  GPIO_PIN_COUNT)  &&
           (pCfg->GPIO_PinMode         <= GPIO_MODE_IT_RFT) &&
           (pCfg->GPIO_PinSpeed        <= GPIO_SPEED_HIGH)  &&
           (pCfg->GPIO_PinPuPdControl  <= GPIO_PIN_PD)      &&
           (pCfg->GPIO_PinOPType       <= GPIO_OP_TYPE_OD)  &&
           (pCfg->GPIO_PinAltFunMode   <= GPIO_AF_MAX);
}

/** Interrupt modes map one-to-one onto the EXTI trigger mask. */
static uint8_t GPIO_TriggerOf(uint8_t mode)
{
    uint8_t trigger = EXTI_TRIGGER_BOTH;

    if (mode == GPIO_MODE_IT_FT)
    {
        trigger = EXTI_TRIGGER_FALLING;
    }
    else if (mode == GPIO_MODE_IT_RT)
    {
        trigger = EXTI_TRIGGER_RISING;
    }
    else
    {
        /* GPIO_MODE_IT_RFT */
    }

    return trigger;
}

/* ------------------------------------------------------------------------- */
/* Clock / Init / DeInit                                                     */
/* ------------------------------------------------------------------------- */

Drv_Status_t GPIO_PeripheralClockControl(const GPIO_RegDef_t *pGPIOx, uint8_t EnorDi)
{
    uint8_t      port   = 0U;
    Drv_Status_t status = GPIO_GetPortIndex(pGPIOx, &port);

    if (status == DRV_OK)
    {
        status = PERIPH_CLK_Control(pGPIOx, EnorDi);
    }

    return status;
}

Drv_Status_t GPIO_Init(const GPIO_Handle_t *pGPIOHandle)
{
    Drv_Status_t status = DRV_ERR_PARAM;
    uint8_t      port   = 0U;

    if ((pGPIOHandle != NULL) &&
        GPIO_IsConfigValid(&pGPIOHandle->GPIO_PinConfig) &&
        (GPIO_GetPortIndex(pGPIOHandle->pGPIOx, &port) == DRV_OK))
    {
        GPIO_RegDef_t          *pPort = pGPIOHandle->pGPIOx;
        const GPIO_PinConfig_t *pCfg  = &pGPIOHandle->GPIO_PinConfig;
        const uint32_t          pin   = pCfg->GPIO_PinNumber;
        const uint32_t          mode  = pCfg->GPIO_PinMode;

        status = PERIPH_CLK_Control(pPort, ENABLE);

        /* An EXTI line serves ONE port. Learn about a conflict before any register changes. */
        if ((status == DRV_OK) && (mode > GPIO_MODE_ANALOG))
        {
            status = EXTI_CheckRoute(pCfg->GPIO_PinNumber, port);
        }

        if (status == DRV_OK)
        {
            const uint32_t key = CM4_EnterCritical();   /* port registers are shared by 16 pins */

            /* 1. Everything except the mode first, so the pin never switches to
             *    its final mode with a half-configured electrical setup. */
            Drv_WriteField(&pPort->OTYPER,  pin,        1U, pCfg->GPIO_PinOPType);
            Drv_WriteField(&pPort->OSPEEDR, pin * 2U,   2U, pCfg->GPIO_PinSpeed);
            Drv_WriteField(&pPort->PUPDR,   pin * 2U,   2U, pCfg->GPIO_PinPuPdControl);

            if (mode == GPIO_MODE_ALTFN)
            {
                Drv_WriteField(&pPort->AFR[pin >> 3U], (pin & 7U) * 4U, 4U, pCfg->GPIO_PinAltFunMode);
            }

            /* 2. Mode last. Interrupt modes are input pins + EXTI routing. */
            if (mode <= GPIO_MODE_ANALOG)
            {
                Drv_WriteField(&pPort->MODER, pin * 2U, 2U, mode);
            }
            else
            {
                Drv_WriteField(&pPort->MODER, pin * 2U, 2U, GPIO_MODE_IN);
                status = EXTI_LineConfig(pCfg->GPIO_PinNumber, port, GPIO_TriggerOf(pCfg->GPIO_PinMode));
            }

            CM4_ExitCritical(key);
        }
    }

    return status;
}

Drv_Status_t GPIO_PinDeInit(const GPIO_Handle_t *pGPIOHandle)
{
    Drv_Status_t status = DRV_ERR_PARAM;
    uint8_t      port   = 0U;

    if ((pGPIOHandle != NULL) && (pGPIOHandle->GPIO_PinConfig.GPIO_PinNumber < GPIO_PIN_COUNT) &&
        (GPIO_GetPortIndex(pGPIOHandle->pGPIOx, &port) == DRV_OK))
    {
        GPIO_RegDef_t *pPort = pGPIOHandle->pGPIOx;
        const uint32_t pin   = pGPIOHandle->GPIO_PinConfig.GPIO_PinNumber;

        /* Release the EXTI line first, but only if THIS port owns it. */
        (void)EXTI_LineDeConfig(pGPIOHandle->GPIO_PinConfig.GPIO_PinNumber, port);

        const uint32_t key = CM4_EnterCritical();
        Drv_WriteField(&pPort->MODER,   pin * 2U,            2U, GPIO_MODE_IN);
        Drv_WriteField(&pPort->OTYPER,  pin,                 1U, GPIO_OP_TYPE_PP);
        Drv_WriteField(&pPort->OSPEEDR, pin * 2U,            2U, GPIO_SPEED_LOW);
        Drv_WriteField(&pPort->PUPDR,   pin * 2U,            2U, GPIO_NO_PUPD);
        Drv_WriteField(&pPort->AFR[pin >> 3U], (pin & 7U) * 4U, 4U, 0U);
        CM4_ExitCritical(key);
        status = DRV_OK;
    }

    return status;
}

Drv_Status_t GPIO_DeInit(GPIO_RegDef_t *pGPIOx)
{
    uint8_t      port   = 0U;
    Drv_Status_t status = GPIO_GetPortIndex(pGPIOx, &port);

    if (status == DRV_OK)
    {
        status = PERIPH_CLK_Reset(pGPIOx);
    }

    return status;
}

/* ------------------------------------------------------------------------- */
/* Data read / write                                                         */
/* ------------------------------------------------------------------------- */

uint8_t GPIO_ReadFromInputPin(const GPIO_RegDef_t *pGPIOx, uint8_t PinNumber)
{
    uint8_t value = 0U;

    DRV_ASSERT((pGPIOx != NULL) && (PinNumber < GPIO_PIN_COUNT));

    if ((pGPIOx != NULL) && (PinNumber < GPIO_PIN_COUNT))
    {
        value = (uint8_t)((pGPIOx->IDR >> PinNumber) & 1U);
    }

    return value;
}

uint16_t GPIO_ReadFromInputPort(const GPIO_RegDef_t *pGPIOx)
{
    uint16_t value = 0U;

    DRV_ASSERT(pGPIOx != NULL);

    if (pGPIOx != NULL)
    {
        value = (uint16_t)(pGPIOx->IDR & 0xFFFFU);
    }

    return value;
}

void GPIO_WriteToOutputPin(GPIO_RegDef_t *pGPIOx, uint8_t PinNumber, uint8_t value)
{
    DRV_ASSERT((pGPIOx != NULL) && (PinNumber < GPIO_PIN_COUNT));

    if ((pGPIOx != NULL) && (PinNumber < GPIO_PIN_COUNT))
    {
        /* BSRR: lower half sets, upper half resets. One write, atomic with
         * respect to ISRs and other pins (no ODR read-modify-write). */
        if (value == GPIO_PIN_SET)
        {
            pGPIOx->BSRR = DRV_BIT(PinNumber);
        }
        else
        {
            pGPIOx->BSRR = DRV_BIT((uint32_t)PinNumber + GPIO_BSRR_RESET_SHIFT);
        }
    }
}

void GPIO_WriteToOutputPort(GPIO_RegDef_t *pGPIOx, uint16_t value)
{
    DRV_ASSERT(pGPIOx != NULL);

    if (pGPIOx != NULL)
    {
        pGPIOx->ODR = value;
    }
}

void GPIO_ToggleOutputPin(GPIO_RegDef_t *pGPIOx, uint8_t PinNumber)
{
    DRV_ASSERT((pGPIOx != NULL) && (PinNumber < GPIO_PIN_COUNT));

    if ((pGPIOx != NULL) && (PinNumber < GPIO_PIN_COUNT))
    {
        const uint32_t mask = DRV_BIT(PinNumber);
        const uint32_t odr  = pGPIOx->ODR;

        /* Pins currently high are reset (upper half), pins low are set. */
        pGPIOx->BSRR = ((odr & mask) << GPIO_BSRR_RESET_SHIFT) | (~odr & mask);
    }
}

/* ------------------------------------------------------------------------- */
/* Interrupts                                                                */
/* ------------------------------------------------------------------------- */

Drv_Status_t GPIO_GetIRQNumber(uint8_t PinNumber, uint8_t *pIRQNumber)
{
    return EXTI_GetIRQNumber(PinNumber, pIRQNumber);
}

void GPIO_IRQHandling(uint8_t PinNumber)
{
    if (EXTI_IsPending(PinNumber))
    {
        EXTI_ClearPending(PinNumber);
    }
}
