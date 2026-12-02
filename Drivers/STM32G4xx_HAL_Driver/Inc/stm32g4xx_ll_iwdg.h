#ifndef __STM32G4xx_LL_IWDG_H
#define __STM32G4xx_LL_IWDG_H

#include "stm32g4xx.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LL_IWDG_KEY_RELOAD              0x0000AAAAUL
#define LL_IWDG_KEY_ENABLE              0x0000CCCCUL
#define LL_IWDG_KEY_WR_ACCESS_ENABLE    0x00005555UL

#define LL_IWDG_PRESCALER_32            0x00000003UL

#define IWDG_SR_PVU                     (1UL << 0U)
#define IWDG_SR_RVU                     (1UL << 1U)
#define IWDG_SR_WVU                     (1UL << 2U)

__STATIC_INLINE void LL_IWDG_Enable(IWDG_TypeDef *IWDGx)
{
    IWDGx->KR = LL_IWDG_KEY_ENABLE;
}

__STATIC_INLINE void LL_IWDG_ReloadCounter(IWDG_TypeDef *IWDGx)
{
    IWDGx->KR = LL_IWDG_KEY_RELOAD;
}

__STATIC_INLINE void LL_IWDG_EnableWriteAccess(IWDG_TypeDef *IWDGx)
{
    IWDGx->KR = LL_IWDG_KEY_WR_ACCESS_ENABLE;
}

__STATIC_INLINE void LL_IWDG_SetPrescaler(IWDG_TypeDef *IWDGx, uint32_t Prescaler)
{
    IWDGx->PR = Prescaler;
}

__STATIC_INLINE void LL_IWDG_SetReloadCounter(IWDG_TypeDef *IWDGx, uint32_t Counter)
{
    IWDGx->RLR = Counter & 0x0FFFUL;
}

__STATIC_INLINE uint32_t LL_IWDG_IsReady(const IWDG_TypeDef *IWDGx)
{
    return ((IWDGx->SR & (IWDG_SR_PVU | IWDG_SR_RVU | IWDG_SR_WVU)) == 0UL) ? 1UL : 0UL;
}

#ifdef __cplusplus
}
#endif

#endif /* __STM32G4xx_LL_IWDG_H */
