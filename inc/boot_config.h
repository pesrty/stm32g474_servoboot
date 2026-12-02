#ifndef BOOT_CONFIG_H
#define BOOT_CONFIG_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * 1. MCU & Dual-Bank Flash Memory Map (STM32G474VET3: 512KB Dual-Bank, 128KB SRAM)
 * ============================================================================ */
#define BOOT_FLASH_BASE             0x08000000UL
#define BOOT_FLASH_SIZE             0x00008000UL    /* 32 KB: Bank 1, Page 0..15 (WRP) */
#define BOOT_PAGE_START             0U
#define BOOT_PAGE_COUNT             16U

#define SLOT_A_BASE                 0x08008000UL
#define SLOT_A_END                  0x0803FFFFUL
#define SLOT_A_SIZE                 0x00038000UL    /* 224 KB: Bank 1, Page 16..127 */
#define SLOT_A_PAGE_START           16U
#define SLOT_A_PAGE_COUNT           112U

#define SLOT_B_BASE                 0x08040000UL
#define SLOT_B_END                  0x0807FFFFUL
#define SLOT_B_SIZE                 0x00038000UL    /* 224 KB: Bank 2, Page 128..255 */
#define SLOT_B_PAGE_START           0U              /* Relative to Bank 2 */
#define SLOT_B_PAGE_COUNT           112U

#define FLASH_PAGE_SIZE_BYTES       2048UL
#define APP_SRAM_START              0x20000000UL
#define APP_SRAM_END                0x20020000UL    /* 128 KB SRAM */

/* ============================================================================
 * 2. Embedded 32-Byte Firmware Header (Fixed at Slot Offset 0x200..0x21F)
 * ============================================================================ */
#define APP_META_OFFSET             0x00000200UL
#define APP_PAYLOAD_OFFSET          0x00000220UL
#define APP_META_MAGIC              0x46574F4BUL    /* "FWOK" */
#define APP_HW_BOARD_ID             0x4741U         /* G474-TMC4671 */
#define BOOT_VERSION_CODE           0x2600U         /* v2.6.00 */
#define BOOT_MODE_MAGIC             0xB007U
#define APP_MODE_MAGIC              0x0001U

typedef struct __attribute__((packed)) {
    uint32_t magic;           /* 0x200: 0x46574F4B ("FWOK") */
    uint32_t fw_version;      /* 0x204: Firmware version (e.g. 0x00020600 = v2.6.0) */
    uint32_t fw_size;         /* 0x208: Total bytes including header (8-byte aligned) */
    uint32_t fw_crc32;        /* 0x20C: HW MPEG-2 CRC32 over [0x220 .. fw_size) */
    uint32_t build_timestamp; /* 0x210: Unix Epoch build timestamp */
    uint16_t target_slot;     /* 0x214: 1=Slot A, 2=Slot B, 0=Universal */
    uint16_t hw_board_id;     /* 0x216: 0x4741 (G474-TMC4671) */
    uint32_t reserved;        /* 0x218: 0xFFFFFFFF */
    uint32_t header_crc32;    /* 0x21C: HW MPEG-2 CRC32 over first 28 bytes (0x200..0x21B) */
} AppFirmwareMeta_t;

_Static_assert(sizeof(AppFirmwareMeta_t) == 32U, "AppFirmwareMeta_t must be exactly 32 bytes");

typedef enum {
    SLOT_ID_NONE = 0U,
    SLOT_ID_A    = 1U,
    SLOT_ID_B    = 2U
} SlotId_t;

/* ============================================================================
 * 3. Hardware Pinout & Communication Constants
 * ============================================================================ */
#define RS485_BAUD_MIN              9600UL
#define RS485_BAUD_DEFAULT          115200UL
#define RS485_BAUD_MAX              115200UL        /* Strictly capped at 115200 bps */
#define MODBUS_SLAVE_ADDR           0x01U

/* Safety Lockout & Watchdog */
#define IWDG_TIMEOUT_MS             500UL
#define BOOT_STAY_WINDOW_MS         120UL

/* ============================================================================
 * 4. Modbus RTU IAP Register Map (0x4000 ~ 0x4027)
 * ============================================================================ */
#define MB_REG_CTRL_CMD             0x4000U
#define MB_REG_FW_SIZE_H            0x4001U
#define MB_REG_FW_SIZE_L            0x4002U
#define MB_REG_FW_CRC_H             0x4003U
#define MB_REG_FW_CRC_L             0x4004U
#define MB_REG_DATA_PKT             0x4005U
#define MB_REG_BITMAP_WINDOW        0x4007U

/* Read-only status registers (0x03) */
#define MB_REG_MODE_FLAG            0x4010U         /* 0xB007 Boot / 0x0001 App */
#define MB_REG_BOOT_VER             0x4011U         /* 0x2600 */
#define MB_REG_MAX_CAP_H            0x4012U
#define MB_REG_MAX_CAP_L            0x4013U
#define MB_REG_APP_VER_H            0x4014U
#define MB_REG_APP_VER_L            0x4015U
#define MB_REG_UID_BASE             0x4016U         /* 0x4016..0x401B (6 regs = 96-bit UID) */
#define MB_REG_BUILD_TS_H           0x401CU
#define MB_REG_BUILD_TS_L           0x401DU
#define MB_REG_RESET_CAUSE          0x401EU         /* RCC->CSR snapshot */
#define MB_REG_IAP_STATUS           0x401FU         /* [15:8]=IAP stage, [7:0]=Active slot */
#define MB_REG_BITMAP_BASE          0x4020U         /* 0x4020..0x4027 (128-bit bitmap) */

/* Control commands (0x4000) */
#define IAP_CMD_UNLOCK_1            0x55AAU
#define IAP_CMD_UNLOCK_2            0xAA55U
#define IAP_CMD_ALLOW_DOWNGRADE     0x000AU
#define IAP_CMD_PLAINTEXT_TEST      0x000DU
#define IAP_CMD_ERASE_TARGET        0x0002U
#define IAP_CMD_VERIFY_COMMIT       0x0003U
#define IAP_CMD_SOFT_RESET          0x0004U
#define IAP_CMD_ROLLBACK_SLOT       0x0005U
#define IAP_CMD_EEPROM_FACTORY_RST  0x0009U

typedef enum {
    IAP_STAGE_IDLE          = 0x00U,
    IAP_STAGE_UNLOCK_STEP1  = 0x01U,
    IAP_STAGE_UNLOCKED      = 0x02U,
    IAP_STAGE_ERASED        = 0x03U,
    IAP_STAGE_RECEIVING     = 0x04U,
    IAP_STAGE_VERIFIED_OK   = 0x05U,
    IAP_STAGE_ERR_CRC       = 0xE1U,
    IAP_STAGE_ERR_VERSION   = 0xE2U,
    IAP_STAGE_ERR_FLASH     = 0xE3U,
    IAP_STAGE_ERR_BOARD_ID  = 0xE4U
} IapStage_t;

#ifdef __cplusplus
}
#endif

#endif /* BOOT_CONFIG_H */
