#ifndef FLASH_DUALBANK_H
#define FLASH_DUALBANK_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "boot_config.h"

#ifdef __cplusplus
extern "C" {
#endif

void Flash_InitDualBankCheck(void);
bool Flash_IsBootloaderWRPProtected(void);
uint32_t Flash_GetSlotBaseAddress(SlotId_t slot);
SlotId_t Flash_SelectBestBootSlot(const AppFirmwareMeta_t **out_meta);
SlotId_t Flash_GetInactiveSlot(SlotId_t active_slot);

bool Flash_EraseSlotPages(SlotId_t slot, uint32_t byte_length);
bool Flash_ProgramDoubleWords(uint32_t dst_addr, const uint8_t *src, size_t len);
void Boot_JumpToSlot(uint32_t slot_base) __attribute__((noreturn));

#ifdef __cplusplus
}
#endif

#endif /* FLASH_DUALBANK_H */
