#include "crc32_hw.h"
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_crc.h"

/*
 * Configures STM32G4 Hardware CRC Peripheral for standard MPEG-2 CRC32:
 *   Polynomial:    0x04C11DB7 (32-bit default)
 *   Initial Value: 0xFFFFFFFF
 *   Input Reverse: None
 *   Output Reverse: Disabled
 *   Final XOR:     0x00000000
 */
void CRC32_HW_Init(void)
{
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_CRC);

    LL_CRC_SetPolynomialSize(CRC, LL_CRC_POLYLENGTH_32B);
    LL_CRC_SetPolynomialCoef(CRC, LL_CRC_DEFAULT_CRC32_POLY);
    LL_CRC_SetInitialData(CRC, LL_CRC_DEFAULT_CRC_INITVALUE);
    LL_CRC_SetInputDataReverseMode(CRC, LL_CRC_INDATA_REVERSE_NONE);
    LL_CRC_SetOutputDataReverseMode(CRC, LL_CRC_OUTDATA_REVERSE_NONE);
    LL_CRC_ResetCRCCalculationUnit(CRC);
}

uint32_t CRC32_HW_CalcMPEG2(const uint8_t *data, size_t len)
{
    if ((data == NULL) || (len == 0U)) {
        return 0U;
    }

    LL_CRC_ResetCRCCalculationUnit(CRC);

    size_t idx = 0U;

    /* Feed aligned or unaligned 32-bit big-endian words via LL_CRC_FeedData32
     * to match standard STM32 hardware MPEG-2 CRC32 stream order. */
    while ((idx + 4U) <= len) {
        const uint32_t word = ((uint32_t)data[idx] << 24U)
                            | ((uint32_t)data[idx + 1U] << 16U)
                            | ((uint32_t)data[idx + 2U] << 8U)
                            | ((uint32_t)data[idx + 3U]);
        LL_CRC_FeedData32(CRC, word);
        idx += 4U;
    }

    while (idx < len) {
        LL_CRC_FeedData8(CRC, data[idx]);
        idx++;
    }

    return LL_CRC_ReadData32(CRC);
}

bool CRC32_VerifyHeader(const AppFirmwareMeta_t *meta)
{
    if (meta == NULL) {
        return false;
    }

    if (meta->magic != APP_META_MAGIC) {
        return false;
    }

    if (meta->hw_board_id != APP_HW_BOARD_ID) {
        return false;
    }

    if ((meta->fw_size < (APP_PAYLOAD_OFFSET + 64UL)) || (meta->fw_size > SLOT_A_SIZE)) {
        return false;
    }

    if ((meta->fw_size & 0x07UL) != 0UL) {
        return false;
    }

    /* Layer 1: Verify first 28 bytes (0x200..0x21B) against header_crc32 at 0x21C */
    const uint32_t calc_hdr_crc = CRC32_HW_CalcMPEG2(
        (const uint8_t *)meta,
        offsetof(AppFirmwareMeta_t, header_crc32)
    );

    return (calc_hdr_crc == meta->header_crc32);
}

bool CRC32_VerifySlotDualLayer(uint32_t slot_base, SlotId_t expected_slot, const AppFirmwareMeta_t **out_meta)
{
    const AppFirmwareMeta_t *meta = (const AppFirmwareMeta_t *)(uintptr_t)(slot_base + APP_META_OFFSET);

    if (!CRC32_VerifyHeader(meta)) {
        return false;
    }

    if ((meta->target_slot != 0U) && (meta->target_slot != (uint16_t)expected_slot)) {
        return false;
    }

    /* Validate initial vector table MSP & Reset_Handler point into valid SRAM / Flash slot */
    const uint32_t msp_addr   = *(const uint32_t *)(uintptr_t)slot_base;
    const uint32_t reset_addr = *(const uint32_t *)(uintptr_t)(slot_base + 4UL);

    if ((msp_addr < APP_SRAM_START) || (msp_addr > APP_SRAM_END)) {
        return false;
    }

    if ((reset_addr < (slot_base + APP_PAYLOAD_OFFSET)) ||
        (reset_addr >= (slot_base + SLOT_A_SIZE)) ||
        ((reset_addr & 0x01UL) == 0UL)) {
        return false;
    }

    /* Layer 2: Verify firmware payload [0x220 .. fw_size) */
    const uint8_t *payload = (const uint8_t *)(uintptr_t)(slot_base + APP_PAYLOAD_OFFSET);
    const size_t payload_len = (size_t)(meta->fw_size - APP_PAYLOAD_OFFSET);
    const uint32_t calc_fw_crc = CRC32_HW_CalcMPEG2(payload, payload_len);

    if (calc_fw_crc != meta->fw_crc32) {
        return false;
    }

    if (out_meta != NULL) {
        *out_meta = meta;
    }
    return true;
}
