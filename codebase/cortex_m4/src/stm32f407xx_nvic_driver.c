/**
 * @file    stm32f407xx_nvic_driver.c
 * @brief   Cortex-M4 NVIC driver implementation.
 */

#include <stdint.h>
#include "stm32f407xx_nvic_driver.h"
#include "core_cm4_regs.h"
#include "Std_Types.h"

#define NVIC_IP_SHIFT (8U - NVIC_PRIO_BITS)
#define NVIC_GROUP_MAX (7U)
#define NVIC_AIRCR_KEEP                                                                            \
    (0x0000F8FFU) /* bits that survive the PRIGROUP update (ENDIANNESS, reserved ...) */

static uint32_t NVIC_RegIndex(uint8_t irqNumber)
{
    return (uint32_t)irqNumber >> 5U;
}

static uint32_t NVIC_BitMask(uint8_t irqNumber)
{
    return DRV_BIT((uint32_t)irqNumber & 0x1FU);
}

Drv_Status_t CM4_NVIC_EnableIRQ(uint8_t irqNumber)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (irqNumber < NVIC_NUM_IRQS) {
        /* ISER is write-1-to-set: a plain write cannot disturb other lines. */
        CM4_NVIC->ISER[NVIC_RegIndex(irqNumber)] = NVIC_BitMask(irqNumber);
        status = DRV_OK;
    }

    return status;
}

Drv_Status_t CM4_NVIC_DisableIRQ(uint8_t irqNumber)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (irqNumber < NVIC_NUM_IRQS) {
        CM4_NVIC->ICER[NVIC_RegIndex(irqNumber)] = NVIC_BitMask(irqNumber); /* write-1-to-clear */
        status = DRV_OK;
    }

    return status;
}

Drv_Status_t CM4_NVIC_Control(uint8_t irqNumber, uint8_t EnorDi)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (EnorDi == ENABLE) {
        status = CM4_NVIC_EnableIRQ(irqNumber);
    } else if (EnorDi == DISABLE) {
        status = CM4_NVIC_DisableIRQ(irqNumber);
    } else {
        /* DRV_ERR_PARAM */
    }

    return status;
}

Drv_Status_t CM4_NVIC_ClearPendingIRQ(uint8_t irqNumber)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (irqNumber < NVIC_NUM_IRQS) {
        CM4_NVIC->ICPR[NVIC_RegIndex(irqNumber)] = NVIC_BitMask(irqNumber); /* write-1-to-clear */
        status = DRV_OK;
    }

    return status;
}

Drv_Status_t CM4_NVIC_SetPriority(uint8_t irqNumber, uint8_t priority)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if ((irqNumber < NVIC_NUM_IRQS) && (priority <= NVIC_PRIO_MAX)) {
        /* Single byte write: atomic, and no stale bits to clear. The priority
         * lives in the upper NVIC_PRIO_BITS of the 8-bit field. */
        CM4_NVIC->IP[irqNumber] = (uint8_t)((uint32_t)priority << NVIC_IP_SHIFT);
        status = DRV_OK;
    }

    return status;
}

Drv_Status_t CM4_NVIC_SetPriorityGrouping(uint8_t group)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (group <= NVIC_GROUP_MAX) {
        const uint32_t aircr = CM4_SCB->AIRCR & NVIC_AIRCR_KEEP;

        CM4_SCB->AIRCR = ((uint32_t)CM4_AIRCR_VECTKEY << 16U) | aircr
            | ((uint32_t)group << CM4_AIRCR_PRIGROUP_POS);
        status = DRV_OK;
    }

    return status;
}
