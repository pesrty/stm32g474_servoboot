#ifndef __STM32G4xx_LL_GPIO_H
#define __STM32G4xx_LL_GPIO_H

#include "stm32g4xx.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LL_GPIO_PIN_0       (1UL << 0U)
#define LL_GPIO_PIN_2       (1UL << 2U)
#define LL_GPIO_PIN_4       (1UL << 4U)
#define LL_GPIO_PIN_5       (1UL << 5U)
#define LL_GPIO_PIN_7       (1UL << 7U)
#define LL_GPIO_PIN_9       (1UL << 9U)
#define LL_GPIO_PIN_10      (1UL << 10U)
#define LL_GPIO_PIN_12      (1UL << 12U)
#define LL_GPIO_PIN_13      (1UL << 13U)
#define LL_GPIO_PIN_14      (1UL << 14U)
#define LL_GPIO_PIN_15      (1UL << 15U)

#define LL_GPIO_MODE_INPUT          0x00000000UL
#define LL_GPIO_MODE_OUTPUT         0x00000001UL
#define LL_GPIO_MODE_ALTERNATE      0x00000002UL
#define LL_GPIO_MODE_ANALOG         0x00000003UL

#define LL_GPIO_OUTPUT_PUSHPULL     0x00000000UL
#define LL_GPIO_OUTPUT_OPENDRAIN    0x00000001UL

#define LL_GPIO_SPEED_FREQ_LOW      0x00000000UL
#define LL_GPIO_SPEED_FREQ_MEDIUM   0x00000001UL
#define LL_GPIO_SPEED_FREQ_HIGH     0x00000002UL
#define LL_GPIO_SPEED_FREQ_VERY_HIGH 0x00000003UL

#define LL_GPIO_PULL_NO             0x00000000UL
#define LL_GPIO_PULL_UP             0x00000001UL
#define LL_GPIO_PULL_DOWN           0x00000002UL

#define LL_GPIO_AF_5                5UL
#define LL_GPIO_AF_6                6UL
#define LL_GPIO_AF_7                7UL

__STATIC_INLINE void LL_GPIO_SetPinMode(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Mode)
{
    for (uint32_t pos = 0U; pos < 16U; pos++) {
        if ((Pin & (1UL << pos)) != 0UL) {
            GPIOx->MODER = (GPIOx->MODER & ~(3UL << (pos * 2U))) | (Mode << (pos * 2U));
        }
    }
}

__STATIC_INLINE void LL_GPIO_SetPinOutputType(GPIO_TypeDef *GPIOx, uint32_t PinMask, uint32_t OutputType)
{
    if (OutputType == LL_GPIO_OUTPUT_OPENDRAIN) {
        GPIOx->OTYPER |= PinMask;
    } else {
        GPIOx->OTYPER &= ~PinMask;
    }
}

__STATIC_INLINE void LL_GPIO_SetPinSpeed(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Speed)
{
    for (uint32_t pos = 0U; pos < 16U; pos++) {
        if ((Pin & (1UL << pos)) != 0UL) {
            GPIOx->OSPEEDR = (GPIOx->OSPEEDR & ~(3UL << (pos * 2U))) | (Speed << (pos * 2U));
        }
    }
}

__STATIC_INLINE void LL_GPIO_SetPinPull(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Pull)
{
    for (uint32_t pos = 0U; pos < 16U; pos++) {
        if ((Pin & (1UL << pos)) != 0UL) {
            GPIOx->PUPDR = (GPIOx->PUPDR & ~(3UL << (pos * 2U))) | (Pull << (pos * 2U));
        }
    }
}

__STATIC_INLINE void LL_GPIO_SetAFPin_0_7(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Alternate)
{
    for (uint32_t pos = 0U; pos < 8U; pos++) {
        if ((Pin & (1UL << pos)) != 0UL) {
            GPIOx->AFR[0] = (GPIOx->AFR[0] & ~(0xFUL << (pos * 4U))) | (Alternate << (pos * 4U));
        }
    }
}

__STATIC_INLINE void LL_GPIO_SetAFPin_8_15(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Alternate)
{
    for (uint32_t pos = 8U; pos < 16U; pos++) {
        if ((Pin & (1UL << pos)) != 0UL) {
            GPIOx->AFR[1] = (GPIOx->AFR[1] & ~(0xFUL << ((pos - 8U) * 4U))) | (Alternate << ((pos - 8U) * 4U));
        }
    }
}

__STATIC_INLINE void LL_GPIO_SetOutputPin(GPIO_TypeDef *GPIOx, uint32_t PinMask)
{
    GPIOx->BSRR = PinMask;
}

__STATIC_INLINE void LL_GPIO_ResetOutputPin(GPIO_TypeDef *GPIOx, uint32_t PinMask)
{
    GPIOx->BRR = PinMask;
}

#ifdef __cplusplus
}
#endif

#endif /* __STM32G4xx_LL_GPIO_H */
