#ifndef __STM32G4xx_LL_CRC_H
#define __STM32G4xx_LL_CRC_H

#include "stm32g4xx.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LL_CRC_DEFAULT_CRC32_POLY       0x04C11DB7UL
#define LL_CRC_DEFAULT_CRC_INITVALUE    0xFFFFFFFFUL

#define LL_CRC_POLYLENGTH_32B           0x00000000UL
#define LL_CRC_INDATA_REVERSE_NONE      0x00000000UL
#define LL_CRC_OUTDATA_REVERSE_NONE     0x00000000UL

#define CRC_CR_RESET                    (1UL << 0U)
#define CRC_CR_POLYSIZE_Msk             (3UL << 3U)
#define CRC_CR_REV_IN_Msk               (3UL << 5U)
#define CRC_CR_REV_OUT_Msk              (1UL << 7U)

__STATIC_INLINE void LL_CRC_SetPolynomialSize(CRC_TypeDef *CRCx, uint32_t PolySize)
{
    CRCx->CR = (CRCx->CR & ~CRC_CR_POLYSIZE_Msk) | PolySize;
}

__STATIC_INLINE void LL_CRC_SetPolynomialCoef(CRC_TypeDef *CRCx, uint32_t PolynomCoef)
{
    CRCx->POL = PolynomCoef;
}

__STATIC_INLINE void LL_CRC_SetInitialData(CRC_TypeDef *CRCx, uint32_t InitCrc)
{
    CRCx->INIT = InitCrc;
}

__STATIC_INLINE void LL_CRC_SetInputDataReverseMode(CRC_TypeDef *CRCx, uint32_t ReverseMode)
{
    CRCx->CR = (CRCx->CR & ~CRC_CR_REV_IN_Msk) | ReverseMode;
}

__STATIC_INLINE void LL_CRC_SetOutputDataReverseMode(CRC_TypeDef *CRCx, uint32_t ReverseMode)
{
    CRCx->CR = (CRCx->CR & ~CRC_CR_REV_OUT_Msk) | ReverseMode;
}

__STATIC_INLINE void LL_CRC_ResetCRCCalculationUnit(CRC_TypeDef *CRCx)
{
    CRCx->CR |= CRC_CR_RESET;
}

__STATIC_INLINE void LL_CRC_FeedData32(CRC_TypeDef *CRCx, uint32_t InData)
{
    CRCx->DR = InData;
}

__STATIC_INLINE void LL_CRC_FeedData8(CRC_TypeDef *CRCx, uint8_t InData)
{
    *(volatile uint8_t *)&CRCx->DR = InData;
}

__STATIC_INLINE uint32_t LL_CRC_ReadData32(const CRC_TypeDef *CRCx)
{
    return CRCx->DR;
}

#ifdef __cplusplus
}
#endif

#endif /* __STM32G4xx_LL_CRC_H */
