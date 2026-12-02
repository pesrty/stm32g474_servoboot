#ifndef __STM32G4xx_LL_SYSTEM_H
#define __STM32G4xx_LL_SYSTEM_H

#include "stm32g4xx.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LL_FLASH_LATENCY_4  4UL

__STATIC_INLINE void LL_FLASH_SetLatency(uint32_t Latency)
{
    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY_Msk) | (Latency & FLASH_ACR_LATENCY_Msk);
}

__STATIC_INLINE uint32_t LL_FLASH_GetLatency(void)
{
    return FLASH->ACR & FLASH_ACR_LATENCY_Msk;
}

#ifdef __cplusplus
}
#endif

#endif /* __STM32G4xx_LL_SYSTEM_H */
