/**
 * @file    stm32f407xx_rcc_driver.c
 * @brief   RCC clock configuration and frequency queries.
 */

#include <stdbool.h>
#include <stdint.h>
#include "stm32f407xx_rcc_driver.h"
#include "regs/rcc_regs.h"
#include "regs/flash_regs.h"

/* Field masks (after shifting down to bit 0). */
#define RCC_CFGR_SW_MASK       (0x3U)
#define RCC_CFGR_SWS_MASK      (0x3U)
#define RCC_CFGR_HPRE_MASK     (0xFU)
#define RCC_CFGR_PPRE_MASK     (0x7U)
#define RCC_PLLCFGR_PLLM_MASK  (0x3FU)
#define RCC_PLLCFGR_PLLN_MASK  (0x1FFU)
#define RCC_PLLCFGR_PLLP_MASK  (0x3U)
#define RCC_PLLCFGR_PLLQ_MASK  (0xFU)

/* SW / SWS encodings. */
#define RCC_SWS_HSI            (0U)
#define RCC_SWS_HSE            (1U)
#define RCC_SWS_PLL            (2U)

/* Limits (RM0090, STM32F407 at 2.7 .. 3.6 V, voltage scale 1). */
#define RCC_PLLM_MIN           (2U)
#define RCC_PLLM_MAX           (63U)
#define RCC_PLLN_MIN           (50U)
#define RCC_PLLN_MAX           (432U)
#define RCC_PLLQ_MIN           (2U)
#define RCC_PLLQ_MAX           (15U)
#define RCC_VCO_IN_MIN_HZ      (1000000U)
#define RCC_VCO_IN_MAX_HZ      (2000000U)
#define RCC_VCO_OUT_MIN_HZ     (192000000U)
#define RCC_VCO_OUT_MAX_HZ     (432000000U)
#define RCC_SYSCLK_MAX_HZ      (168000000U)
#define RCC_PCLK1_MAX_HZ       (42000000U)
#define RCC_PCLK2_MAX_HZ       (84000000U)
#define RCC_FLASH_WS_STEP_HZ   (30000000U)   /* one wait state per 30 MHz at 2.7 .. 3.6 V */

#ifndef RCC_WAIT_LOOPS
#define RCC_WAIT_LOOPS         (200000U)     /* bounded polling while the clock itself is changing */
#endif

/* Host-side unit tests define this to simulate the hardware reacting to register
 * writes (oscillator/PLL ready flags, SWS following SW). Empty on the target. */
#ifndef RCC_HW_SYNC
#define RCC_HW_SYNC()          ((void)0)
#endif

/* Prescaler tables: const, file-local, live in flash. Dividers are 16-bit:
 * 256 and 512 do not fit in uint8_t. */
static const uint16_t s_ahbPrescaler[8] = {2U, 4U, 8U, 16U, 64U, 128U, 256U, 512U};
static const uint8_t  s_apbPrescaler[4] = {2U, 4U, 8U, 16U};

/** AHB divider from HPRE[3:0]: 0xxx -> 1, 1000..1111 -> 2..512. */
static uint32_t RCC_AhbDivFromEnc(uint32_t enc)
{
    return (enc >= 8U) ? s_ahbPrescaler[enc - 8U] : 1U;
}

/** APB divider from PPREx[2:0]: 0xx -> 1, 100..111 -> 2..16. */
static uint32_t RCC_ApbDivFromEnc(uint32_t enc)
{
    return (enc >= 4U) ? s_apbPrescaler[enc - 4U] : 1U;
}

static uint32_t RCC_GetAhbDivider(void)
{
    return RCC_AhbDivFromEnc((RCC->CFGR >> RCC_CFGR_HPRE) & RCC_CFGR_HPRE_MASK);
}

static uint32_t RCC_GetApbDivider(uint32_t bitPos)
{
    return RCC_ApbDivFromEnc((RCC->CFGR >> bitPos) & RCC_CFGR_PPRE_MASK);
}

/* ------------------------------------------------------------------------- */
/* Frequency queries                                                         */
/* ------------------------------------------------------------------------- */

uint32_t RCC_GetPLLOutputClock(void)
{
    const uint32_t pllcfgr = RCC->PLLCFGR;
    const uint32_t pllm    = (pllcfgr >> RCC_PLLCFGR_PLLM) & RCC_PLLCFGR_PLLM_MASK;
    const uint32_t plln    = (pllcfgr >> RCC_PLLCFGR_PLLN) & RCC_PLLCFGR_PLLN_MASK;
    /* PLLP[1:0] encodes 2, 4, 6, 8 */
    const uint32_t pllp    = (((pllcfgr >> RCC_PLLCFGR_PLLP) & RCC_PLLCFGR_PLLP_MASK) + 1U) * 2U;
    const uint32_t input   = (((pllcfgr >> RCC_PLLCFGR_PLLSRC) & 1U) != 0U) ? HSE_VALUE : HSI_VALUE;
    uint32_t       freq    = 0U;

    if ((pllm >= RCC_PLLM_MIN) && (plln >= 2U) && (plln <= RCC_PLLN_MAX))
    {
        /* PLLM and PLLN hold the division/multiplication factor directly (no "+1").
         * 64-bit intermediate: 16 MHz * 432 overflows 32 bits. */
        const uint64_t vco = ((uint64_t)input * (uint64_t)plln) / (uint64_t)pllm;

        freq = (uint32_t)(vco / (uint64_t)pllp);
    }

    return freq;
}

uint32_t RCC_GetSysClockFreq(void)
{
    const uint32_t sws  = (RCC->CFGR >> RCC_CFGR_SWS) & RCC_CFGR_SWS_MASK;
    uint32_t       freq = 0U;                     /* 0 = invalid (SWS = 3) */

    switch (sws)
    {
        case RCC_SWS_HSI:
            freq = HSI_VALUE;
            break;
        case RCC_SWS_HSE:
            freq = HSE_VALUE;
            break;
        case RCC_SWS_PLL:
            freq = RCC_GetPLLOutputClock();
            break;
        default:
            break;
    }

    return freq;
}

uint32_t RCC_GetHCLKFreq(void)
{
    return RCC_GetSysClockFreq() / RCC_GetAhbDivider();
}

uint32_t RCC_GetPCLK1Value(void)
{
    return RCC_GetHCLKFreq() / RCC_GetApbDivider(RCC_CFGR_PPRE1);
}

uint32_t RCC_GetPCLK2Value(void)
{
    return RCC_GetHCLKFreq() / RCC_GetApbDivider(RCC_CFGR_PPRE2);
}

/* ------------------------------------------------------------------------- */
/* Clock configuration                                                       */
/* ------------------------------------------------------------------------- */

static bool RCC_IsAhbEncValid(uint32_t enc)
{
    return (enc == RCC_AHB_DIV_1) || ((enc >= RCC_AHB_DIV_2) && (enc <= RCC_AHB_DIV_512));
}

static bool RCC_IsApbEncValid(uint32_t enc)
{
    return (enc == RCC_APB_DIV_1) || ((enc >= RCC_APB_DIV_2) && (enc <= RCC_APB_DIV_16));
}

/** Validate against every limit of the device. On success *pHclk receives the resulting HCLK. */
static bool RCC_IsConfigValid(const RCC_ClockConfig_t *c, uint32_t *pHclk)
{
    bool ok = false;

    if (((c->PllSource == RCC_PLLSRC_HSI) || (c->PllSource == RCC_PLLSRC_HSE)) &&
        (c->PllM >= RCC_PLLM_MIN) && (c->PllM <= RCC_PLLM_MAX) &&
        (c->PllN >= RCC_PLLN_MIN) && (c->PllN <= RCC_PLLN_MAX) &&
        ((c->PllP == 2U) || (c->PllP == 4U) || (c->PllP == 6U) || (c->PllP == 8U)) &&
        (c->PllQ >= RCC_PLLQ_MIN) && (c->PllQ <= RCC_PLLQ_MAX) &&
        RCC_IsAhbEncValid(c->AhbDiv) && RCC_IsApbEncValid(c->Apb1Div) && RCC_IsApbEncValid(c->Apb2Div))
    {
        const uint32_t src = (c->PllSource == RCC_PLLSRC_HSE) ? HSE_VALUE : HSI_VALUE;

        if ((src >= ((uint32_t)c->PllM * RCC_VCO_IN_MIN_HZ)) && (src <= ((uint32_t)c->PllM * RCC_VCO_IN_MAX_HZ)))
        {
            const uint64_t vco = ((uint64_t)src * (uint64_t)c->PllN) / (uint64_t)c->PllM;

            if ((vco >= RCC_VCO_OUT_MIN_HZ) && (vco <= RCC_VCO_OUT_MAX_HZ))
            {
                const uint32_t sysclk = (uint32_t)(vco / (uint64_t)c->PllP);
                const uint32_t hclk   = sysclk / RCC_AhbDivFromEnc(c->AhbDiv);

                if ((sysclk <= RCC_SYSCLK_MAX_HZ) &&
                    ((hclk / RCC_ApbDivFromEnc(c->Apb1Div)) <= RCC_PCLK1_MAX_HZ) &&
                    ((hclk / RCC_ApbDivFromEnc(c->Apb2Div)) <= RCC_PCLK2_MAX_HZ))
                {
                    *pHclk = hclk;
                    ok = true;
                }
            }
        }
    }

    return ok;
}

static Drv_Status_t RCC_WaitBitsSet(const volatile uint32_t *pReg, uint32_t mask)
{
    uint32_t loops = RCC_WAIT_LOOPS;

    RCC_HW_SYNC();
    while (((*pReg & mask) != mask) && (loops > 0U))
    {
        loops--;
        RCC_HW_SYNC();
    }

    return ((*pReg & mask) == mask) ? DRV_OK : DRV_ERR_TIMEOUT;
}

static Drv_Status_t RCC_WaitBitsClear(const volatile uint32_t *pReg, uint32_t mask)
{
    uint32_t loops = RCC_WAIT_LOOPS;

    RCC_HW_SYNC();
    while (((*pReg & mask) != 0U) && (loops > 0U))
    {
        loops--;
        RCC_HW_SYNC();
    }

    return ((*pReg & mask) == 0U) ? DRV_OK : DRV_ERR_TIMEOUT;
}

/** Select SYSCLK source and wait until the hardware reports it in SWS. */
static Drv_Status_t RCC_SwitchSysclk(uint32_t source)
{
    uint32_t loops = RCC_WAIT_LOOPS;

    Drv_WriteField(&RCC->CFGR, RCC_CFGR_SW, 2U, source);

    RCC_HW_SYNC();
    while ((((RCC->CFGR >> RCC_CFGR_SWS) & RCC_CFGR_SWS_MASK) != source) && (loops > 0U))
    {
        loops--;
        RCC_HW_SYNC();
    }

    return ((((RCC->CFGR >> RCC_CFGR_SWS) & RCC_CFGR_SWS_MASK)) == source) ? DRV_OK : DRV_ERR_TIMEOUT;
}

static Drv_Status_t RCC_ProgramFlash(uint32_t hclk)
{
    const uint32_t waitStates = (hclk - 1U) / RCC_FLASH_WS_STEP_HZ;     /* 0 .. 5 for 1 .. 168 MHz */
    uint32_t       acr        = FLASH_IF->ACR;

    acr &= ~(0x7U << FLASH_ACR_LATENCY);
    acr |= (waitStates << FLASH_ACR_LATENCY) | DRV_BIT(FLASH_ACR_PRFTEN) | DRV_BIT(FLASH_ACR_ICEN) | DRV_BIT(FLASH_ACR_DCEN);
    FLASH_IF->ACR = acr;

    /* The new latency must be visible before the clock gets faster. */
    return (((FLASH_IF->ACR >> FLASH_ACR_LATENCY) & 0x7U) == waitStates) ? DRV_OK : DRV_ERR_TIMEOUT;
}

Drv_Status_t RCC_ClockConfig(const RCC_ClockConfig_t *pConfig)
{
    Drv_Status_t status = DRV_ERR_PARAM;
    uint32_t     hclk   = 0U;

    if ((pConfig != NULL) && RCC_IsConfigValid(pConfig, &hclk))
    {
        /* 1. Run from the internal oscillator while the PLL is reconfigured. */
        RCC->CR |= DRV_BIT(RCC_CR_HSION);
        status = RCC_WaitBitsSet(&RCC->CR, DRV_BIT(RCC_CR_HSIRDY));
        if (status == DRV_OK)
        {
            status = RCC_SwitchSysclk(RCC_SWS_HSI);
        }

        /* 2. Stop the PLL (it cannot be edited while on). */
        if (status == DRV_OK)
        {
            RCC->CR &= ~DRV_BIT(RCC_CR_PLLON);
            status = RCC_WaitBitsClear(&RCC->CR, DRV_BIT(RCC_CR_PLLRDY));
        }

        /* 3. Start the external oscillator if it feeds the PLL. */
        if ((status == DRV_OK) && (pConfig->PllSource == RCC_PLLSRC_HSE))
        {
            RCC->CR |= DRV_BIT(RCC_CR_HSEON);
            status = RCC_WaitBitsSet(&RCC->CR, DRV_BIT(RCC_CR_HSERDY));
        }

        /* 4. PLL factors, flash wait states (before the clock rises), prescalers. */
        if (status == DRV_OK)
        {
            uint32_t pll = RCC->PLLCFGR;

            pll &= ~((RCC_PLLCFGR_PLLM_MASK << RCC_PLLCFGR_PLLM) | (RCC_PLLCFGR_PLLN_MASK << RCC_PLLCFGR_PLLN) |
                     (RCC_PLLCFGR_PLLP_MASK << RCC_PLLCFGR_PLLP) | DRV_BIT(RCC_PLLCFGR_PLLSRC) |
                     (RCC_PLLCFGR_PLLQ_MASK << RCC_PLLCFGR_PLLQ));
            pll |= ((uint32_t)pConfig->PllM << RCC_PLLCFGR_PLLM) |
                   ((uint32_t)pConfig->PllN << RCC_PLLCFGR_PLLN) |
                   ((((uint32_t)pConfig->PllP / 2U) - 1U) << RCC_PLLCFGR_PLLP) |
                   ((uint32_t)pConfig->PllSource << RCC_PLLCFGR_PLLSRC) |
                   ((uint32_t)pConfig->PllQ << RCC_PLLCFGR_PLLQ);
            RCC->PLLCFGR = pll;

            status = RCC_ProgramFlash(hclk);
        }
        if (status == DRV_OK)
        {
            Drv_WriteField(&RCC->CFGR, RCC_CFGR_HPRE,  4U, pConfig->AhbDiv);
            Drv_WriteField(&RCC->CFGR, RCC_CFGR_PPRE1, 3U, pConfig->Apb1Div);
            Drv_WriteField(&RCC->CFGR, RCC_CFGR_PPRE2, 3U, pConfig->Apb2Div);

            /* 5. Start the PLL and switch to it. */
            RCC->CR |= DRV_BIT(RCC_CR_PLLON);
            status = RCC_WaitBitsSet(&RCC->CR, DRV_BIT(RCC_CR_PLLRDY));
        }
        if (status == DRV_OK)
        {
            status = RCC_SwitchSysclk(RCC_SWS_PLL);
        }

        if (status != DRV_OK)
        {
            (void)RCC_SwitchSysclk(RCC_SWS_HSI);       /* leave the device in the safe state */
            RCC->CR &= ~DRV_BIT(RCC_CR_PLLON);
        }
    }

    return status;
}

Drv_Status_t RCC_ClockConfig168MHz(void)
{
    Drv_Status_t status = DRV_ERR_PARAM;

    if (((HSE_VALUE % 1000000U) == 0U) && ((HSE_VALUE / 1000000U) >= RCC_PLLM_MIN))
    {
        RCC_ClockConfig_t cfg;

        cfg.PllSource = RCC_PLLSRC_HSE;
        cfg.PllM      = (uint8_t)(HSE_VALUE / 1000000U);   /* VCO input 1 MHz            */
        cfg.PllN      = 336U;                              /* VCO 336 MHz                */
        cfg.PllP      = 2U;                                /* SYSCLK 168 MHz             */
        cfg.PllQ      = 7U;                                /* 48 MHz for USB / SDIO / RNG */
        cfg.AhbDiv    = RCC_AHB_DIV_1;
        cfg.Apb1Div   = RCC_APB_DIV_4;                     /* 42 MHz */
        cfg.Apb2Div   = RCC_APB_DIV_2;                     /* 84 MHz */
        status = RCC_ClockConfig(&cfg);
    }

    return status;
}
