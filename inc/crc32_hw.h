#ifndef CRC32_HW_H
#define CRC32_HW_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "boot_config.h"

#ifdef __cplusplus
extern "C" {
#endif

void CRC32_HW_Init(void);
uint32_t CRC32_HW_CalcMPEG2(const uint8_t *data, size_t len);
bool CRC32_VerifyHeader(const AppFirmwareMeta_t *meta);
bool CRC32_VerifySlotDualLayer(uint32_t slot_base, SlotId_t expected_slot, const AppFirmwareMeta_t **out_meta);

#ifdef __cplusplus
}
#endif

#endif /* CRC32_HW_H */
