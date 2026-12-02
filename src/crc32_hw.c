#include "crc32_hw.h"
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_crc.h"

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
    if ((meta == NULL) || (meta->magic != APP_META_MAGIC) ||
        (meta->hw_board_id != APP_HW_BOARD_ID) ||
        (meta->fw_size < (APP_PAYLOAD_OFFSET + 64UL)) || (meta->fw_size > SLOT_A_SIZE) ||
        ((meta->fw_size & 0x07UL) != 0UL)) {
        return false;
    }
    const uint32_t calc_hdr_crc = CRC32_HW_CalcMPEG2(
        (const uint8_t *)meta, offsetof(AppFirmwareMeta_t, header_crc32));
    return calc_hdr_crc == meta->header_crc32;
}

bool CRC32_VerifySlotDualLayer(uint32_t slot_base, SlotId_t expected_slot, const AppFirmwareMeta_t **out_meta)
{
    if (((slot_base != SLOT_A_BASE) && (slot_base != SLOT_B_BASE)) ||
        ((expected_slot != SLOT_ID_A) && (expected_slot != SLOT_ID_B)) ||
        (Flash_GetSlotBaseAddress(expected_slot) != slot_base)) {
        return false;
    }

    const AppFirmwareMeta_t *meta = (const AppFirmwareMeta_t *)(uintptr_t)(slot_base + APP_META_OFFSET);
    if (!CRC32_VerifyHeader(meta)) {
        return false;
    }
    if ((meta->target_slot != 0U) && (meta->target_slot != (uint16_t)expected_slot)) {
        return false;
    }

    const uint32_t msp_addr = *(const uint32_t *)(uintptr_t)slot_base;
    const uint32_t reset_addr = *(const uint32_t *)(uintptr_t)(slot_base + 4UL);
    const uint32_t reset_code = reset_addr & ~1UL;
    const uint32_t image_end = slot_base + meta->fw_size;
    if ((msp_addr < APP_SRAM_START) || (msp_addr > APP_SRAM_END) || ((msp_addr & 0x07UL) != 0UL) ||
        ((reset_addr & 1UL) == 0UL) ||
        (reset_code < (slot_base + APP_PAYLOAD_OFFSET)) || (reset_code >= image_end)) {
        return false;
    }

    const uint8_t *payload = (const uint8_t *)(uintptr_t)(slot_base + APP_PAYLOAD_OFFSET);
    const size_t payload_len = (size_t)(meta->fw_size - APP_PAYLOAD_OFFSET);
    if (CRC32_HW_CalcMPEG2(payload, payload_len) != meta->fw_crc32) {
        return false;
    }
    if (out_meta != NULL) {
        *out_meta = meta;
    }
    return true;
}
