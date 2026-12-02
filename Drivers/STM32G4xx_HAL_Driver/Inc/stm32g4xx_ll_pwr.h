#ifndef __STM32G4xx_LL_PWR_H
#define __STM32G4xx_LL_PWR_H

#include "stm32g4xx.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PWR_CR5_R1MODE  (1UL << 8U)

__STATIC_INLINE void LL_PWR_EnableRange1BoostMode(void)
{
    PWR->CR5 &= ~PWR_CR5_R1MODE;
}

#ifdef __cplusplus
}
#endif

#endif /* __STM32G4xx_LL_PWR_H */
