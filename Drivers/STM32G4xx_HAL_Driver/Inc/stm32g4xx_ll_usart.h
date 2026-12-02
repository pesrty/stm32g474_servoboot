#ifndef __STM32G4xx_LL_USART_H
#define __STM32G4xx_LL_USART_H

#include "stm32g4xx.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LL_USART_DIRECTION_TX_RX        ((1UL << 2U) | (1UL << 3U))
#define LL_USART_DATAWIDTH_8B           0x00000000UL
#define LL_USART_PARITY_NONE            0x00000000UL
#define LL_USART_STOPBITS_1             0x00000000UL
#define LL_USART_HWCONTROL_NONE         0x00000000UL
#define LL_USART_OVERSAMPLING_16        0x00000000UL
#define LL_USART_PRESCALER_DIV1         0x00000000UL
#define LL_USART_DE_POLARITY_HIGH       0x00000000UL
#define LL_USART_DMA_REG_DATA_RECEIVE   0x00000000UL

#define USART_CR1_UE                    (1UL << 0U)
#define USART_CR1_RE                    (1UL << 2U)
#define USART_CR1_TE                    (1UL << 3U)
#define USART_CR1_RTOIE                 (1UL << 26U)
#define USART_CR2_RTOEN                 (1UL << 23U)
#define USART_CR3_DMAR                  (1UL << 6U)
#define USART_CR3_DEM                   (1UL << 14U)
#define USART_CR3_DEP                   (1UL << 15U)
#define USART_ISR_ORE                   (1UL << 3U)
#define USART_ISR_TC                    (1UL << 6U)
#define USART_ISR_TXE                   (1UL << 7U)
#define USART_ISR_RTOF                  (1UL << 11U)
#define USART_ICR_ORECF                 (1UL << 3U)
#define USART_ICR_RTOCF                 (1UL << 11U)

__STATIC_INLINE void LL_USART_Enable(USART_TypeDef *USARTx)
{
    USARTx->CR1 |= USART_CR1_UE;
}

__STATIC_INLINE void LL_USART_Disable(USART_TypeDef *USARTx)
{
    USARTx->CR1 &= ~USART_CR1_UE;
}

__STATIC_INLINE void LL_USART_SetTransferDirection(USART_TypeDef *USARTx, uint32_t TransferDirection)
{
    USARTx->CR1 = (USARTx->CR1 & ~(USART_CR1_TE | USART_CR1_RE)) | TransferDirection;
}

__STATIC_INLINE void LL_USART_ConfigCharacter(USART_TypeDef *USARTx, uint32_t DataWidth, uint32_t Parity, uint32_t StopBits)
{
    (void)DataWidth;
    (void)Parity;
    (void)StopBits;
    USARTx->CR1 &= ~((1UL << 28U) | (1UL << 12U) | (1UL << 10U) | (1UL << 9U));
    USARTx->CR2 &= ~(3UL << 12U);
}

__STATIC_INLINE void LL_USART_SetHWFlowCtrl(USART_TypeDef *USARTx, uint32_t HardwareFlowControl)
{
    (void)HardwareFlowControl;
    USARTx->CR3 &= ~((1UL << 8U) | (1UL << 9U));
}

__STATIC_INLINE void LL_USART_EnableDEMode(USART_TypeDef *USARTx)
{
    USARTx->CR3 |= USART_CR3_DEM;
}

__STATIC_INLINE void LL_USART_SetDESignalPolarity(USART_TypeDef *USARTx, uint32_t Polarity)
{
    USARTx->CR3 = (USARTx->CR3 & ~USART_CR3_DEP) | Polarity;
}

__STATIC_INLINE void LL_USART_SetDEAssertionTime(USART_TypeDef *USARTx, uint32_t AssertionTime)
{
    USARTx->CR1 = (USARTx->CR1 & ~(0x1FUL << 21U)) | ((AssertionTime & 0x1FUL) << 21U);
}

__STATIC_INLINE void LL_USART_SetDEDeassertionTime(USART_TypeDef *USARTx, uint32_t DeassertionTime)
{
    USARTx->CR1 = (USARTx->CR1 & ~(0x1FUL << 16U)) | ((DeassertionTime & 0x1FUL) << 16U);
}

__STATIC_INLINE void LL_USART_EnableDMAReq_RX(USART_TypeDef *USARTx)
{
    USARTx->CR3 |= USART_CR3_DMAR;
}

__STATIC_INLINE void LL_USART_SetBaudRate(USART_TypeDef *USARTx, uint32_t PeriphClk, uint32_t PrescalerValue, uint32_t OverSampling, uint32_t BaudRate)
{
    (void)PrescalerValue;
    (void)OverSampling;
    USARTx->PRESC = 0UL;
    if (BaudRate > 0UL) {
        USARTx->BRR = (PeriphClk + (BaudRate / 2UL)) / BaudRate;
    }
}

__STATIC_INLINE void LL_USART_SetRxTimeout(USART_TypeDef *USARTx, uint32_t Timeout)
{
    USARTx->RTOR = (USARTx->RTOR & ~0x00FFFFFFUL) | (Timeout & 0x00FFFFFFUL);
}

__STATIC_INLINE void LL_USART_EnableRxTimeout(USART_TypeDef *USARTx)
{
    USARTx->CR2 |= USART_CR2_RTOEN;
}

__STATIC_INLINE uint32_t LL_USART_DMA_GetRegAddr(const USART_TypeDef *USARTx, uint32_t Direction)
{
    (void)Direction;
    return (uint32_t)(uintptr_t)&USARTx->RDR;
}

__STATIC_INLINE uint32_t LL_USART_IsActiveFlag_TXE_TXFNF(const USART_TypeDef *USARTx)
{
    return ((USARTx->ISR & USART_ISR_TXE) != 0UL) ? 1UL : 0UL;
}

__STATIC_INLINE uint32_t LL_USART_IsActiveFlag_TC(const USART_TypeDef *USARTx)
{
    return ((USARTx->ISR & USART_ISR_TC) != 0UL) ? 1UL : 0UL;
}

__STATIC_INLINE uint32_t LL_USART_IsActiveFlag_ORE(const USART_TypeDef *USARTx)
{
    return ((USARTx->ISR & USART_ISR_ORE) != 0UL) ? 1UL : 0UL;
}

__STATIC_INLINE uint32_t LL_USART_IsActiveFlag_RTO(const USART_TypeDef *USARTx)
{
    return ((USARTx->ISR & USART_ISR_RTOF) != 0UL) ? 1UL : 0UL;
}

__STATIC_INLINE void LL_USART_ClearFlag_ORE(USART_TypeDef *USARTx)
{
    USARTx->ICR = USART_ICR_ORECF;
}

__STATIC_INLINE void LL_USART_ClearFlag_RTO(USART_TypeDef *USARTx)
{
    USARTx->ICR = USART_ICR_RTOCF;
}

__STATIC_INLINE void LL_USART_TransmitData8(USART_TypeDef *USARTx, uint8_t Value)
{
    USARTx->TDR = Value;
}

#ifdef __cplusplus
}
#endif

#endif /* __STM32G4xx_LL_USART_H */
