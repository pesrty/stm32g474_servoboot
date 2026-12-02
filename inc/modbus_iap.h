#ifndef MODBUS_IAP_H
#define MODBUS_IAP_H

#include <stdint.h>
#include <stdbool.h>
#include "boot_config.h"

#ifdef __cplusplus
extern "C" {
#endif

void ModbusIAP_Init(uint32_t reset_cause, SlotId_t active_slot, const AppFirmwareMeta_t *active_meta);
void ModbusIAP_Poll(void);
bool ModbusIAP_HasHostActivity(void);
IapStage_t ModbusIAP_GetStage(void);
uint8_t ModbusIAP_GetProgressPct(void);
uint32_t ModbusIAP_GetCurrentBaud(void);

#ifdef __cplusplus
}
#endif

#endif /* MODBUS_IAP_H */
