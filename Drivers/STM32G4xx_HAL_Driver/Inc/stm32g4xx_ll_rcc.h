#ifndef __STM32G4xx_LL_RCC_H
#define __STM32G4xx_LL_RCC_H

#include "stm32g4xx.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LL_RCC_PLLSOURCE_HSI        (2UL << 0U)
#define LL_RCC_PLLM_DIV_4           (3UL << 4U)
#define LL_RCC_PLLR_DIV_2           (0UL << 25U)

#define LL_RCC_SYSCLK_DIV_1         (0UL << 4U)
#define LL_RCC_APB1_DIV_1           (0UL << 8U)
#define LL_RCC_APB2_DIV_1           (0UL << 11U)

#define LL_RCC_SYS_CLKSOURCE_PLL        (3UL << 0U)
#define LL_RCC_SYS_CLKSOURCE_STATUS_PLL (3UL << 2U)

#define RCC_CR_HSION                (1UL << 8U)
#define RCC_CR_HSIRDY               (1UL << 10U)
#define RCC_CR_PLLON                (1UL << 24U)
#define RCC_CR_PLLRDY               (1UL << 25U)
#define RCC_PLLCFGR_PLLREN          (1UL << 24U)
#define RCC_CSR_RMVF                (1UL << 23U)

__STATIC_INLINE void LL_RCC_HSI_Enable(void)
{
    RCC->CR |= RCC_CR_HSION;
}

__STATIC_INLINE uint32_t LL_RCC_HSI_IsReady(void)
{
    return ((RCC->CR & RCC_CR_HSIRDY) != 0UL) ? 1UL : 0UL;
}

__STATIC_INLINE void LL_RCC_PLL_ConfigDomain_SYS(uint32_t Source, uint32_t PLLM, uint32_t PLLN, uint32_t PLLR)
{
    RCC->PLLCFGR = Source | PLLM | ((PLLN & 0x7FUL) << 8U) | PLLR;
}

__STATIC_INLINE void LL_RCC_PLL_EnableDomain_SYS(void)
{
    RCC->PLLCFGR |= RCC_PLLCFGR_PLLREN;
}

__STATIC_INLINE void LL_RCC_PLL_Enable(void)
{
    RCC->CR |= RCC_CR_PLLON;
}

__STATIC_INLINE uint32_t LL_RCC_PLL_IsReady(void)
{
    return ((RCC->CR & RCC_CR_PLLRDY) != 0UL) ? 1UL : 0UL;
}

__STATIC_INLINE void LL_RCC_SetAHBPrescaler(uint32_t Prescaler)
{
    RCC->CFGR = (RCC->CFGR & ~(0xFUL << 4U)) | Prescaler;
}

__STATIC_INLINE void LL_RCC_SetAPB1Prescaler(uint32_t Prescaler)
{
    RCC->CFGR = (RCC->CFGR & ~(7UL << 8U)) | Prescaler;
}

__STATIC_INLINE void LL_RCC_SetAPB2Prescaler(uint32_t Prescaler)
{
    RCC->CFGR = (RCC->CFGR & ~(7UL << 11U)) | Prescaler;
}

__STATIC_INLINE void LL_RCC_SetSysClkSource(uint32_t Source)
{
    RCC->CFGR = (RCC->CFGR & ~3UL) | Source;
}

__STATIC_INLINE uint32_t LL_RCC_GetSysClkSource(void)
{
    return RCC->CFGR & (3UL << 2U);
}

__STATIC_INLINE void LL_RCC_ClearResetFlags(void)
{
    RCC->CSR |= RCC_CSR_RMVF;
}

#ifdef __cplusplus
}
#endif

#endif /* __STM32G4xx_LL_RCC_H */
