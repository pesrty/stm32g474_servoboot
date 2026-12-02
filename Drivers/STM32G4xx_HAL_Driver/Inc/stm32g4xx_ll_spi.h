#ifndef __STM32G4xx_LL_SPI_H
#define __STM32G4xx_LL_SPI_H

#include "stm32g4xx.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LL_SPI_MODE_MASTER              ((1UL << 2U) | (1UL << 8U))
#define LL_SPI_HALF_DUPLEX_TX           ((1UL << 15U) | (1UL << 14U))
#define LL_SPI_DATAWIDTH_8BIT           (7UL << 8U)
#define LL_SPI_POLARITY_LOW             0x00000000UL
#define LL_SPI_PHASE_1EDGE              0x00000000UL
#define LL_SPI_NSS_SOFT                 (1UL << 9U)
#define LL_SPI_BAUDRATEPRESCALER_DIV32  (4UL << 3U)
#define LL_SPI_MSB_FIRST                0x00000000UL

#define SPI_CR1_SPE                     (1UL << 6U)
#define SPI_CR1_LSBFIRST                (1UL << 7U)
#define SPI_CR1_CPHA                    (1UL << 0U)
#define SPI_CR1_CPOL                    (1UL << 1U)
#define SPI_CR1_MSTR                    (1UL << 2U)
#define SPI_CR1_BR_Msk                  (7UL << 3U)
#define SPI_CR1_SSM                     (1UL << 9U)
#define SPI_CR1_SSI                     (1UL << 8U)
#define SPI_CR1_BIDIMODE                (1UL << 15U)
#define SPI_CR1_BIDIOE                  (1UL << 14U)
#define SPI_CR2_DS_Msk                  (0xFUL << 8U)
#define SPI_CR2_FRXTH                   (1UL << 12U)
#define SPI_SR_TXE                      (1UL << 1U)
#define SPI_SR_BSY                      (1UL << 7U)

__STATIC_INLINE void LL_SPI_Enable(SPI_TypeDef *SPIx)
{
    SPIx->CR1 |= SPI_CR1_SPE;
}

__STATIC_INLINE void LL_SPI_Disable(SPI_TypeDef *SPIx)
{
    SPIx->CR1 &= ~SPI_CR1_SPE;
}

__STATIC_INLINE void LL_SPI_SetMode(SPI_TypeDef *SPIx, uint32_t Mode)
{
    SPIx->CR1 = (SPIx->CR1 & ~(SPI_CR1_MSTR | SPI_CR1_SSI)) | Mode;
}

__STATIC_INLINE void LL_SPI_SetTransferDirection(SPI_TypeDef *SPIx, uint32_t TransferDirection)
{
    SPIx->CR1 = (SPIx->CR1 & ~(SPI_CR1_BIDIMODE | SPI_CR1_BIDIOE)) | TransferDirection;
}

__STATIC_INLINE void LL_SPI_SetDataWidth(SPI_TypeDef *SPIx, uint32_t DataWidth)
{
    SPIx->CR2 = (SPIx->CR2 & ~SPI_CR2_DS_Msk) | DataWidth | SPI_CR2_FRXTH;
}

__STATIC_INLINE void LL_SPI_SetClockPolarity(SPI_TypeDef *SPIx, uint32_t ClockPolarity)
{
    SPIx->CR1 = (SPIx->CR1 & ~SPI_CR1_CPOL) | ClockPolarity;
}

__STATIC_INLINE void LL_SPI_SetClockPhase(SPI_TypeDef *SPIx, uint32_t ClockPhase)
{
    SPIx->CR1 = (SPIx->CR1 & ~SPI_CR1_CPHA) | ClockPhase;
}

__STATIC_INLINE void LL_SPI_SetNSSMode(SPI_TypeDef *SPIx, uint32_t NSS)
{
    SPIx->CR1 = (SPIx->CR1 & ~SPI_CR1_SSM) | NSS | SPI_CR1_SSI;
}

__STATIC_INLINE void LL_SPI_SetBaudRatePrescaler(SPI_TypeDef *SPIx, uint32_t BaudRate)
{
    SPIx->CR1 = (SPIx->CR1 & ~SPI_CR1_BR_Msk) | BaudRate;
}

__STATIC_INLINE void LL_SPI_SetTransferBitOrder(SPI_TypeDef *SPIx, uint32_t BitOrder)
{
    SPIx->CR1 = (SPIx->CR1 & ~SPI_CR1_LSBFIRST) | BitOrder;
}

__STATIC_INLINE uint32_t LL_SPI_IsActiveFlag_TXE(const SPI_TypeDef *SPIx)
{
    return ((SPIx->SR & SPI_SR_TXE) != 0UL) ? 1UL : 0UL;
}

__STATIC_INLINE uint32_t LL_SPI_IsActiveFlag_BSY(const SPI_TypeDef *SPIx)
{
    return ((SPIx->SR & SPI_SR_BSY) != 0UL) ? 1UL : 0UL;
}

__STATIC_INLINE void LL_SPI_TransmitData8(SPI_TypeDef *SPIx, uint8_t TxData)
{
    *(volatile uint8_t *)&SPIx->DR = TxData;
}

#ifdef __cplusplus
}
#endif

#endif /* __STM32G4xx_LL_SPI_H */
