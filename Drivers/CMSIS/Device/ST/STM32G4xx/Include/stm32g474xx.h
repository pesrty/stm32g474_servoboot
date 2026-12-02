#ifndef __STM32G474xx_H
#define __STM32G474xx_H

#include "core_cm4.h"
#include "system_stm32g4xx.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * STM32G474VET3 Peripheral Register Definitions (RM0440)
 * ============================================================================ */
#define FLASH_BASE          0x08000000UL
#define UID_BASE            0x1FFF7590UL
#define PERIPH_BASE         0x40000000UL

#define APB1PERIPH_BASE     PERIPH_BASE
#define APB2PERIPH_BASE     (PERIPH_BASE + 0x00010000UL)
#define AHB1PERIPH_BASE     (PERIPH_BASE + 0x00020000UL)
#define AHB2PERIPH_BASE     (PERIPH_BASE + 0x08000000UL)

/* AHB1 Peripherals */
#define DMA1_BASE           (AHB1PERIPH_BASE + 0x0000UL)
#define DMAMUX1_BASE        (AHB1PERIPH_BASE + 0x0800UL)
#define RCC_BASE            (AHB1PERIPH_BASE + 0x1000UL)
#define FLASH_R_BASE        (AHB1PERIPH_BASE + 0x2000UL)
#define CRC_BASE            (AHB1PERIPH_BASE + 0x3000UL)

/* AHB2 Peripherals */
#define GPIOA_BASE          (AHB2PERIPH_BASE + 0x0000UL)
#define GPIOB_BASE          (AHB2PERIPH_BASE + 0x0400UL)
#define GPIOC_BASE          (AHB2PERIPH_BASE + 0x0800UL)
#define GPIOD_BASE          (AHB2PERIPH_BASE + 0x0C00UL)
#define GPIOE_BASE          (AHB2PERIPH_BASE + 0x1000UL)

/* APB1 Peripherals */
#define SPI2_BASE           (APB1PERIPH_BASE + 0x3800UL)
#define SPI3_BASE           (APB1PERIPH_BASE + 0x3C00UL)
#define IWDG_BASE           (APB1PERIPH_BASE + 0x3000UL)
#define PWR_BASE            (APB1PERIPH_BASE + 0x7000UL)

/* APB2 Peripherals */
#define USART1_BASE         (APB2PERIPH_BASE + 0x3800UL)

typedef struct {
    __IO uint32_t ACR;
    __IO uint32_t PDKEYR;
    __IO uint32_t KEYR;
    __IO uint32_t OPTKEYR;
    __IO uint32_t SR;
    __IO uint32_t CR;
    __IO uint32_t ECCR;
         uint32_t RESERVED1;
    __IO uint32_t OPTR;
    __IO uint32_t PCROP1SR;
    __IO uint32_t PCROP1ER;
    __IO uint32_t WRP1AR;
    __IO uint32_t WRP1BR;
} FLASH_TypeDef;

typedef struct {
    __IO uint32_t CR;
    __IO uint32_t ICSCR;
    __IO uint32_t CFGR;
    __IO uint32_t PLLCFGR;
         uint32_t RESERVED0[2];
    __IO uint32_t CIER;
    __IO uint32_t CIFR;
    __IO uint32_t CICR;
         uint32_t RESERVED1;
    __IO uint32_t AHB1RSTR;
    __IO uint32_t AHB2RSTR;
    __IO uint32_t AHB3RSTR;
         uint32_t RESERVED2;
    __IO uint32_t APB1RSTR1;
    __IO uint32_t APB1RSTR2;
    __IO uint32_t APB2RSTR;
         uint32_t RESERVED3;
    __IO uint32_t AHB1ENR;
    __IO uint32_t AHB2ENR;
    __IO uint32_t AHB3ENR;
         uint32_t RESERVED4;
    __IO uint32_t APB1ENR1;
    __IO uint32_t APB1ENR2;
    __IO uint32_t APB2ENR;
         uint32_t RESERVED5[8];
    __IO uint32_t BDCR;
    __IO uint32_t CSR;
} RCC_TypeDef;

typedef struct {
    __IO uint32_t DR;
    __IO uint32_t IDR;
    __IO uint32_t CR;
         uint32_t RESERVED0;
    __IO uint32_t INIT;
    __IO uint32_t POL;
} CRC_TypeDef;

typedef struct {
    __IO uint32_t MODER;
    __IO uint32_t OTYPER;
    __IO uint32_t OSPEEDR;
    __IO uint32_t PUPDR;
    __IO uint32_t IDR;
    __IO uint32_t ODR;
    __IO uint32_t BSRR;
    __IO uint32_t LCKR;
    __IO uint32_t AFR[2];
    __IO uint32_t BRR;
} GPIO_TypeDef;

typedef struct {
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t CR3;
    __IO uint32_t BRR;
    __IO uint32_t GTPR;
    __IO uint32_t RTOR;
    __IO uint32_t RQR;
    __IO uint32_t ISR;
    __IO uint32_t ICR;
    __IO uint32_t RDR;
    __IO uint32_t TDR;
    __IO uint32_t PRESC;
} USART_TypeDef;

typedef struct {
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t SR;
    __IO uint32_t DR;
    __IO uint32_t CRCPR;
    __IO uint32_t RXCRCR;
    __IO uint32_t TXCRCR;
    __IO uint32_t I2SCFGR;
    __IO uint32_t I2SPR;
} SPI_TypeDef;

typedef struct {
    __IO uint32_t KR;
    __IO uint32_t PR;
    __IO uint32_t RLR;
    __IO uint32_t SR;
    __IO uint32_t WINR;
} IWDG_TypeDef;

typedef struct {
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t CR3;
    __IO uint32_t CR4;
    __IO uint32_t SR1;
    __IO uint32_t SR2;
    __IO uint32_t SCR;
         uint32_t RESERVED;
    __IO uint32_t PUCRA;
    __IO uint32_t PDCRA;
    __IO uint32_t PUCRB;
    __IO uint32_t PDCRB;
    __IO uint32_t PUCRC;
    __IO uint32_t PDCRC;
    __IO uint32_t PUCRD;
    __IO uint32_t PDCRD;
    __IO uint32_t PUCRE;
    __IO uint32_t PDCRE;
         uint32_t RESERVED2[14];
    __IO uint32_t CR5;
} PWR_TypeDef;

typedef struct {
    __IO uint32_t ISR;
    __IO uint32_t IFCR;
} DMA_TypeDef;

typedef struct {
    __IO uint32_t CCR;
    __IO uint32_t CNDTR;
    __IO uint32_t CPAR;
    __IO uint32_t CMAR;
} DMA_Channel_TypeDef;

typedef struct {
    __IO uint32_t CCR;
} DMAMUX_Channel_TypeDef;

#define FLASH               ((FLASH_TypeDef *)FLASH_R_BASE)
#define RCC                 ((RCC_TypeDef *)RCC_BASE)
#define CRC                 ((CRC_TypeDef *)CRC_BASE)
#define GPIOA               ((GPIO_TypeDef *)GPIOA_BASE)
#define GPIOB               ((GPIO_TypeDef *)GPIOB_BASE)
#define GPIOC               ((GPIOC_BASE_CAST))
#define GPIOC_BASE_CAST     ((GPIO_TypeDef *)GPIOC_BASE)
#define GPIOD               ((GPIO_TypeDef *)GPIOD_BASE)
#define GPIOE               ((GPIO_TypeDef *)GPIOE_BASE)
#define SPI2                ((SPI_TypeDef *)SPI2_BASE)
#define SPI3                ((SPI_TypeDef *)SPI3_BASE)
#define IWDG                ((IWDG_TypeDef *)IWDG_BASE)
#define PWR                 ((PWR_TypeDef *)PWR_BASE)
#define USART1              ((USART_TypeDef *)USART1_BASE)
#define DMA1                ((DMA_TypeDef *)DMA1_BASE)
#define DMA1_Channel4       ((DMA_Channel_TypeDef *)(DMA1_BASE + 0x0044UL))
#define DMAMUX1_Channel3    ((DMAMUX_Channel_TypeDef *)(DMAMUX1_BASE + 0x000CUL))

/* FLASH Bit Masks */
#define FLASH_ACR_LATENCY_Pos       0U
#define FLASH_ACR_LATENCY_Msk       (0xFUL << FLASH_ACR_LATENCY_Pos)
#define FLASH_SR_OPERR              (1UL << 1U)
#define FLASH_SR_PROGERR            (1UL << 3U)
#define FLASH_SR_WRPERR             (1UL << 4U)
#define FLASH_SR_PGAERR             (1UL << 5U)
#define FLASH_SR_SIZERR             (1UL << 6U)
#define FLASH_SR_PGSERR             (1UL << 7U)
#define FLASH_SR_MISERR             (1UL << 8U)
#define FLASH_SR_FASTERR            (1UL << 9U)
#define FLASH_SR_BSY                (1UL << 16U)

#define FLASH_CR_PG                 (1UL << 0U)
#define FLASH_CR_PER                (1UL << 1U)
#define FLASH_CR_MER1               (1UL << 2U)
#define FLASH_CR_PNB_Pos            3U
#define FLASH_CR_PNB_Msk            (0x7FUL << FLASH_CR_PNB_Pos)
#define FLASH_CR_BKER               (1UL << 11U)
#define FLASH_CR_MER2               (1UL << 15U)
#define FLASH_CR_STRT               (1UL << 16U)
#define FLASH_CR_LOCK               (1UL << 31U)

#define FLASH_WRP1AR_WRP1A_STRT_Pos 0U
#define FLASH_WRP1AR_WRP1A_STRT_Msk (0x7FUL << FLASH_WRP1AR_WRP1A_STRT_Pos)
#define FLASH_WRP1AR_WRP1A_END_Pos  16U
#define FLASH_WRP1AR_WRP1A_END_Msk  (0x7FUL << FLASH_WRP1AR_WRP1A_END_Pos)

#define GPIO_BSRR_BS2               (1UL << 2U)
#define GPIO_BSRR_BR7               (1UL << (7U + 16U))

#ifdef __cplusplus
}
#endif

#endif /* __STM32G474xx_H */
