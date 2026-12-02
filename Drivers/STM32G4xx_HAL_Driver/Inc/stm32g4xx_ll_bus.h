#ifndef __STM32G4xx_LL_BUS_H
#define __STM32G4xx_LL_BUS_H

#include "stm32g4xx.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LL_AHB1_GRP1_PERIPH_DMA1        (1UL << 0U)
#define LL_AHB1_GRP1_PERIPH_DMAMUX1     (1UL << 2U)
#define LL_AHB1_GRP1_PERIPH_CRC         (1UL << 12U)

#define LL_AHB2_GRP1_PERIPH_GPIOA       (1UL << 0U)
#define LL_AHB2_GRP1_PERIPH_GPIOB       (1UL << 1U)
#define LL_AHB2_GRP1_PERIPH_GPIOC       (1UL << 2U)
#define LL_AHB2_GRP1_PERIPH_GPIOD       (1UL << 3U)
#define LL_AHB2_GRP1_PERIPH_GPIOE       (1UL << 4U)

#define LL_APB1_GRP1_PERIPH_SPI2        (1UL << 14U)
#define LL_APB1_GRP1_PERIPH_SPI3        (1UL << 15U)
#define LL_APB1_GRP1_PERIPH_PWR         (1UL << 28U)

#define LL_APB2_GRP1_PERIPH_USART1      (1UL << 14U)

__STATIC_INLINE void LL_AHB1_GRP1_EnableClock(uint32_t Periphs)
{
    __IO uint32_t tmpreg;
    RCC->AHB1ENR |= Periphs;
    tmpreg = RCC->AHB1ENR & Periphs;
    (void)tmpreg;
}

__STATIC_INLINE void LL_AHB2_GRP1_EnableClock(uint32_t Periphs)
{
    __IO uint32_t tmpreg;
    RCC->AHB2ENR |= Periphs;
    tmpreg = RCC->AHB2ENR & Periphs;
    (void)tmpreg;
}

__STATIC_INLINE void LL_APB1_GRP1_EnableClock(uint32_t Periphs)
{
    __IO uint32_t tmpreg;
    RCC->APB1ENR1 |= Periphs;
    tmpreg = RCC->APB1ENR1 & Periphs;
    (void)tmpreg;
}

__STATIC_INLINE void LL_APB2_GRP1_EnableClock(uint32_t Periphs)
{
    __IO uint32_t tmpreg;
    RCC->APB2ENR |= Periphs;
    tmpreg = RCC->APB2ENR & Periphs;
    (void)tmpreg;
}

#ifdef __cplusplus
}
#endif

#endif /* __STM32G4xx_LL_BUS_H */
