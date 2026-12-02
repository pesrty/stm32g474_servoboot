#ifndef __STM32G4xx_LL_UTILS_H
#define __STM32G4xx_LL_UTILS_H

#include "stm32g4xx.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SysTick_CTRL_COUNTFLAG_Msk  (1UL << 16U)

__STATIC_INLINE void LL_Init1msTick(uint32_t HCLKFrequency)
{
    SysTick->LOAD = (uint32_t)((HCLKFrequency / 1000UL) - 1UL);
    SysTick->VAL  = 0UL;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
}

__STATIC_INLINE void LL_mDelay(uint32_t Delay)
{
    __IO uint32_t tmp = SysTick->CTRL;
    uint32_t remain = Delay;
    (void)tmp;

    if (remain < 0xFFFFFFFFUL) {
        remain++;
    }

    while (remain != 0UL) {
        if ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) != 0UL) {
            remain--;
        }
    }
}

#ifdef __cplusplus
}
#endif

#endif /* __STM32G4xx_LL_UTILS_H */
