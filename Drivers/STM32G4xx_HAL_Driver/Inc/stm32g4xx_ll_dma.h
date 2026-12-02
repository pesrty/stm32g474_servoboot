#ifndef __STM32G4xx_LL_DMA_H
#define __STM32G4xx_LL_DMA_H

#include "stm32g4xx.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LL_DMA_CHANNEL_4                    4UL
#define LL_DMAMUX_REQ_USART1_RX             24UL

#define LL_DMA_DIRECTION_PERIPH_TO_MEMORY   0x00000000UL
#define LL_DMA_PRIORITY_HIGH                (2UL << 12U)
#define LL_DMA_MODE_NORMAL                  0x00000000UL
#define LL_DMA_PERIPH_NOINCREMENT           0x00000000UL
#define LL_DMA_MEMORY_INCREMENT             (1UL << 7U)
#define LL_DMA_PDATAALIGN_BYTE              0x00000000UL
#define LL_DMA_MDATAALIGN_BYTE              0x00000000UL

#define DMA_CCR_EN                          (1UL << 0U)
#define DMA_CCR_DIR                         (1UL << 4U)
#define DMA_CCR_CIRC                        (1UL << 5U)
#define DMA_CCR_PINC                        (1UL << 6U)
#define DMA_CCR_MINC                        (1UL << 7U)
#define DMA_CCR_PSIZE_Msk                   (3UL << 8U)
#define DMA_CCR_MSIZE_Msk                   (3UL << 10U)
#define DMA_CCR_PL_Msk                      (3UL << 12U)

__STATIC_INLINE DMA_Channel_TypeDef *ll_dma_ch(DMA_TypeDef *DMAx, uint32_t Channel)
{
    (void)DMAx;
    return (DMA_Channel_TypeDef *)(DMA1_BASE + 0x0008UL + ((Channel - 1UL) * 0x0014UL));
}

__STATIC_INLINE void LL_DMA_DisableChannel(DMA_TypeDef *DMAx, uint32_t Channel)
{
    ll_dma_ch(DMAx, Channel)->CCR &= ~DMA_CCR_EN;
}

__STATIC_INLINE void LL_DMA_EnableChannel(DMA_TypeDef *DMAx, uint32_t Channel)
{
    ll_dma_ch(DMAx, Channel)->CCR |= DMA_CCR_EN;
}

__STATIC_INLINE void LL_DMA_ClearFlag_TC4(DMA_TypeDef *DMAx)
{
    DMAx->IFCR = (1UL << 13U);
}

__STATIC_INLINE void LL_DMA_ClearFlag_TE4(DMA_TypeDef *DMAx)
{
    DMAx->IFCR = (1UL << 15U);
}

__STATIC_INLINE void LL_DMA_SetPeriphRequest(DMA_TypeDef *DMAx, uint32_t Channel, uint32_t PeriphRequest)
{
    (void)DMAx;
    DMAMUX_Channel_TypeDef *mux = (DMAMUX_Channel_TypeDef *)(DMAMUX1_BASE + ((Channel - 1UL) * 4UL));
    mux->CCR = (mux->CCR & ~0x7FUL) | (PeriphRequest & 0x7FUL);
}

__STATIC_INLINE void LL_DMA_SetDataTransferDirection(DMA_TypeDef *DMAx, uint32_t Channel, uint32_t Direction)
{
    DMA_Channel_TypeDef *ch = ll_dma_ch(DMAx, Channel);
    ch->CCR = (ch->CCR & ~DMA_CCR_DIR) | Direction;
}

__STATIC_INLINE void LL_DMA_SetChannelPriorityLevel(DMA_TypeDef *DMAx, uint32_t Channel, uint32_t Priority)
{
    DMA_Channel_TypeDef *ch = ll_dma_ch(DMAx, Channel);
    ch->CCR = (ch->CCR & ~DMA_CCR_PL_Msk) | Priority;
}

__STATIC_INLINE void LL_DMA_SetMode(DMA_TypeDef *DMAx, uint32_t Channel, uint32_t Mode)
{
    DMA_Channel_TypeDef *ch = ll_dma_ch(DMAx, Channel);
    ch->CCR = (ch->CCR & ~DMA_CCR_CIRC) | Mode;
}

__STATIC_INLINE void LL_DMA_SetPeriphIncMode(DMA_TypeDef *DMAx, uint32_t Channel, uint32_t PeriphIncMode)
{
    DMA_Channel_TypeDef *ch = ll_dma_ch(DMAx, Channel);
    ch->CCR = (ch->CCR & ~DMA_CCR_PINC) | PeriphIncMode;
}

__STATIC_INLINE void LL_DMA_SetMemoryIncMode(DMA_TypeDef *DMAx, uint32_t Channel, uint32_t MemoryIncMode)
{
    DMA_Channel_TypeDef *ch = ll_dma_ch(DMAx, Channel);
    ch->CCR = (ch->CCR & ~DMA_CCR_MINC) | MemoryIncMode;
}

__STATIC_INLINE void LL_DMA_SetPeriphSize(DMA_TypeDef *DMAx, uint32_t Channel, uint32_t PeriphSize)
{
    DMA_Channel_TypeDef *ch = ll_dma_ch(DMAx, Channel);
    ch->CCR = (ch->CCR & ~DMA_CCR_PSIZE_Msk) | PeriphSize;
}

__STATIC_INLINE void LL_DMA_SetMemorySize(DMA_TypeDef *DMAx, uint32_t Channel, uint32_t MemorySize)
{
    DMA_Channel_TypeDef *ch = ll_dma_ch(DMAx, Channel);
    ch->CCR = (ch->CCR & ~DMA_CCR_MSIZE_Msk) | MemorySize;
}

__STATIC_INLINE void LL_DMA_SetPeriphAddress(DMA_TypeDef *DMAx, uint32_t Channel, uint32_t PeriphAddress)
{
    ll_dma_ch(DMAx, Channel)->CPAR = PeriphAddress;
}

__STATIC_INLINE void LL_DMA_SetMemoryAddress(DMA_TypeDef *DMAx, uint32_t Channel, uint32_t MemoryAddress)
{
    ll_dma_ch(DMAx, Channel)->CMAR = MemoryAddress;
}

__STATIC_INLINE void LL_DMA_SetDataLength(DMA_TypeDef *DMAx, uint32_t Channel, uint32_t NbData)
{
    ll_dma_ch(DMAx, Channel)->CNDTR = NbData & 0xFFFFUL;
}

__STATIC_INLINE uint32_t LL_DMA_GetDataLength(DMA_TypeDef *DMAx, uint32_t Channel)
{
    return ll_dma_ch(DMAx, Channel)->CNDTR & 0xFFFFUL;
}

#ifdef __cplusplus
}
#endif

#endif /* __STM32G4xx_LL_DMA_H */
