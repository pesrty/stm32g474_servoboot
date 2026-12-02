#include "flash_dualbank.h"
#include "crc32_hw.h"
#include "stm32g4xx.h"
#include "stm32g4xx_ll_iwdg.h"
#include "stm32g4xx_ll_usart.h"
#include "stm32g4xx_ll_dma.h"
#include "stm32g4xx_ll_spi.h"
#include <limits.h>

#define FLASH_KEY1_VAL      0x45670123UL
#define FLASH_KEY2_VAL      0xCDEF89ABUL
#define FLASH_BSY_TIMEOUT   0x00400000UL

static void flash_unlock(void)
{
    if ((FLASH->CR & FLASH_CR_LOCK) != 0UL) {
        FLASH->KEYR = FLASH_KEY1_VAL;
        FLASH->KEYR = FLASH_KEY2_VAL;
    }
}

static void flash_lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
}

static void flash_clear_operation_mode(void)
{
    FLASH->CR &= ~(FLASH_CR_PG | FLASH_CR_PER);
}

static bool flash_wait_not_busy(void)
{
    uint32_t timeout = FLASH_BSY_TIMEOUT;
    while (((FLASH->SR & FLASH_SR_BSY) != 0UL) && (timeout > 0UL)) {
        LL_IWDG_ReloadCounter(IWDG);
        timeout--;
    }
    if (timeout == 0UL) {
        return false;
    }

    const uint32_t err_mask = FLASH_SR_OPERR | FLASH_SR_PROGERR | FLASH_SR_WRPERR |
                              FLASH_SR_PGAERR | FLASH_SR_SIZERR | FLASH_SR_PGSERR |
                              FLASH_SR_MISERR | FLASH_SR_FASTERR;
    if ((FLASH->SR & err_mask) != 0UL) {
        FLASH->SR = err_mask;
        return false;
    }
    return true;
}

void Flash_InitDualBankCheck(void)
{
    /* Clear stale operation errors. DBANK/WRP provisioning is a factory check. */
    FLASH->SR = FLASH_SR_OPERR | FLASH_SR_PROGERR | FLASH_SR_WRPERR |
                FLASH_SR_PGAERR | FLASH_SR_SIZERR | FLASH_SR_PGSERR;
}

bool Flash_IsBootloaderWRPProtected(void)
{
    const uint32_t wrp1a = FLASH->WRP1AR;
    const uint32_t start = (wrp1a & FLASH_WRP1AR_WRP1A_STRT_Msk) >> FLASH_WRP1AR_WRP1A_STRT_Pos;
    const uint32_t end   = (wrp1a & FLASH_WRP1AR_WRP1A_END_Msk)  >> FLASH_WRP1AR_WRP1A_END_Pos;
    return (start == 0U) && (end >= 15U);
}

uint32_t Flash_GetSlotBaseAddress(SlotId_t slot)
{
    if (slot == SLOT_ID_A) {
        return SLOT_A_BASE;
    }
    if (slot == SLOT_ID_B) {
        return SLOT_B_BASE;
    }
    return 0UL;
}

SlotId_t Flash_GetInactiveSlot(SlotId_t active_slot)
{
    if (active_slot == SLOT_ID_A) {
        return SLOT_ID_B;
    }
    return SLOT_ID_A;
}

SlotId_t Flash_SelectBestBootSlot(const AppFirmwareMeta_t **out_meta)
{
    const AppFirmwareMeta_t *meta_a = NULL;
    const AppFirmwareMeta_t *meta_b = NULL;
    const bool valid_a = CRC32_VerifySlotDualLayer(SLOT_A_BASE, SLOT_ID_A, &meta_a);
    const bool valid_b = CRC32_VerifySlotDualLayer(SLOT_B_BASE, SLOT_ID_B, &meta_b);

    if (valid_a && valid_b) {
        if (meta_b->fw_version > meta_a->fw_version) {
            if (out_meta != NULL) {
                *out_meta = meta_b;
            }
            return SLOT_ID_B;
        }
        if (out_meta != NULL) {
            *out_meta = meta_a;
        }
        return SLOT_ID_A;
    }
    if (valid_a) {
        if (out_meta != NULL) {
            *out_meta = meta_a;
        }
        return SLOT_ID_A;
    }
    if (valid_b) {
        if (out_meta != NULL) {
            *out_meta = meta_b;
        }
        return SLOT_ID_B;
    }
    if (out_meta != NULL) {
        *out_meta = NULL;
    }
    return SLOT_ID_NONE;
}

bool Flash_EraseSlotPages(SlotId_t slot, uint32_t byte_length)
{
    if (((slot != SLOT_ID_A) && (slot != SLOT_ID_B)) ||
        (byte_length == 0UL) || (byte_length > SLOT_A_SIZE)) {
        return false;
    }

    const uint32_t pages_needed = (byte_length + FLASH_PAGE_SIZE_BYTES - 1UL) / FLASH_PAGE_SIZE_BYTES;
    const uint32_t page_start = (slot == SLOT_ID_A) ? SLOT_A_PAGE_START : SLOT_B_PAGE_START;
    const bool use_bank2 = (slot == SLOT_ID_B);
    if ((pages_needed == 0UL) || (pages_needed > SLOT_A_PAGE_COUNT)) {
        return false;
    }

    flash_unlock();
    if (!flash_wait_not_busy()) {
        flash_lock();
        return false;
    }

    for (uint32_t i = 0U; i < pages_needed; i++) {
        uint32_t cr = FLASH->CR;
        cr &= ~(FLASH_CR_PNB_Msk | FLASH_CR_BKER | FLASH_CR_PG | FLASH_CR_MER1 | FLASH_CR_MER2);
        cr |= FLASH_CR_PER;
        cr |= ((page_start + i) << FLASH_CR_PNB_Pos) & FLASH_CR_PNB_Msk;
        if (use_bank2) {
            cr |= FLASH_CR_BKER;
        }
        FLASH->CR = cr;
        FLASH->CR |= FLASH_CR_STRT;

        if (!flash_wait_not_busy()) {
            flash_clear_operation_mode();
            flash_lock();
            return false;
        }
        LL_IWDG_ReloadCounter(IWDG);
    }

    flash_clear_operation_mode();
    flash_lock();
    return true;
}

bool Flash_ProgramDoubleWords(uint32_t dst_addr, const uint8_t *src, size_t len)
{
    if ((src == NULL) || (len == 0U) || ((dst_addr & 0x07UL) != 0UL) ||
        ((len & 0x07U) != 0U) || (len > UINT32_MAX) ||
        (dst_addr > (UINT32_MAX - (uint32_t)len))) {
        return false;
    }

    const uint32_t end_addr = dst_addr + (uint32_t)len;
    const bool in_slot_a = (dst_addr >= SLOT_A_BASE) && (end_addr <= (SLOT_A_END + 1UL));
    const bool in_slot_b = (dst_addr >= SLOT_B_BASE) && (end_addr <= (SLOT_B_END + 1UL));
    if (!in_slot_a && !in_slot_b) {
        return false;
    }

    flash_unlock();
    if (!flash_wait_not_busy()) {
        flash_lock();
        return false;
    }

    FLASH->CR |= FLASH_CR_PG;
    for (size_t offset = 0U; offset < len; offset += 8U) {
        const uint32_t lo = ((uint32_t)src[offset + 0U])
                          | ((uint32_t)src[offset + 1U] << 8U)
                          | ((uint32_t)src[offset + 2U] << 16U)
                          | ((uint32_t)src[offset + 3U] << 24U);
        const uint32_t hi = ((uint32_t)src[offset + 4U])
                          | ((uint32_t)src[offset + 5U] << 8U)
                          | ((uint32_t)src[offset + 6U] << 16U)
                          | ((uint32_t)src[offset + 7U] << 24U);
        volatile uint32_t *flash_ptr = (volatile uint32_t *)(uintptr_t)(dst_addr + (uint32_t)offset);
        flash_ptr[0] = lo;
        flash_ptr[1] = hi;
        __DSB();

        if (!flash_wait_not_busy() || (flash_ptr[0] != lo) || (flash_ptr[1] != hi)) {
            flash_clear_operation_mode();
            flash_lock();
            return false;
        }
    }

    flash_clear_operation_mode();
    flash_lock();
    return true;
}

typedef void (*pFunction)(void);

void Boot_JumpToSlot(uint32_t slot_base)
{
    if ((slot_base != SLOT_A_BASE) && (slot_base != SLOT_B_BASE)) {
        NVIC_SystemReset();
        for (;;) { __NOP(); }
    }

    const uint32_t app_msp = *(const uint32_t *)(uintptr_t)slot_base;
    const uint32_t app_reset = *(const uint32_t *)(uintptr_t)(slot_base + 4UL);
    const uint32_t reset_code = app_reset & ~1UL;
    const uint32_t slot_end = slot_base + SLOT_A_SIZE;
    if ((app_msp < APP_SRAM_START) || (app_msp > APP_SRAM_END) || ((app_msp & 0x07UL) != 0UL) ||
        ((app_reset & 1UL) == 0UL) || (reset_code < (slot_base + APP_PAYLOAD_OFFSET)) ||
        (reset_code >= slot_end)) {
        NVIC_SystemReset();
        for (;;) { __NOP(); }
    }
    const pFunction jump_fn = (pFunction)(uintptr_t)app_reset;

    LL_IWDG_ReloadCounter(IWDG);
    __disable_irq();
    SysTick->CTRL = 0UL;
    SysTick->LOAD = 0UL;
    SysTick->VAL = 0UL;
    for (uint32_t i = 0U; i < 8U; i++) {
        NVIC->ICER[i] = 0xFFFFFFFFUL;
        NVIC->ICPR[i] = 0xFFFFFFFFUL;
    }

    LL_DMA_DisableChannel(DMA1, LL_DMA_CHANNEL_4);
    LL_USART_Disable(USART1);
    LL_SPI_Disable(SPI3);
    SCB->VTOR = slot_base;
    __DSB();
    __ISB();
    __set_MSP(app_msp);
    __set_CONTROL(0UL);
    __ISB();
    __enable_irq();
    jump_fn();

    NVIC_SystemReset();
    for (;;) { __NOP(); }
}
