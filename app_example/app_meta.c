#include "boot_config.h"
#include "stm32g4xx.h"

/*
 * 1. Place this struct in your STM32CubeIDE Servo Application (Core/Src/app_meta.c).
 * 2. Link with STM32G474VETx_SLOT_A.ld (0x0800 8000) or STM32G474VETx_SLOT_B.ld (0x0804 0000).
 * 3. Configure STM32CubeIDE Post-build step with tools/cubeide_postbuild_sign.py.
 */
__attribute__((section(".app_meta"), used))
const AppFirmwareMeta_t g_app_firmware_meta = {
    .magic           = APP_META_MAGIC,       /* 0x46574F4B ("FWOK") */
    .fw_version      = 0x00020600UL,         /* v2.6.0 */
    .fw_size         = 0xFFFFFFFFUL,         /* Patched post-build (8-byte aligned) */
    .fw_crc32        = 0xFFFFFFFFUL,         /* Patched post-build: HW MPEG-2 CRC32 [0x220..fw_size) */
    .build_timestamp = 0x00000000UL,         /* Patched post-build: Unix Epoch */
    .target_slot     = 0U,                   /* 0 = Universal, 1 = Slot A, 2 = Slot B */
    .hw_board_id     = APP_HW_BOARD_ID,      /* 0x4741 (G474-TMC4671) */
    .reserved        = 0xFFFFFFFFUL,
    .header_crc32    = 0xFFFFFFFFUL          /* Patched post-build: HW MPEG-2 CRC32 [0x200..0x21B] */
};

/*
 * Call at the very beginning of App main() if USER_VECT_TAB_ADDRESS is not enabled
 * in CubeMX-generated system_stm32g4xx.c.
 */
void App_VerifyVectorBase(uint32_t slot_base)
{
    SCB->VTOR = slot_base;
    __DSB();
    __ISB();
    __enable_irq();
}

/*
 * Safe Servo Shutdown & Software Reset into Bootloader (for Modbus IAP entry from App).
 */
void App_RequestBootloaderReset(void)
{
    __disable_irq();
    /* Engage Brake (PE2=1) & Assert STO_OUT (PB7=0) before resetting into Bootloader */
    GPIOE->BSRR = GPIO_BSRR_BS2;
    GPIOB->BSRR = GPIO_BSRR_BR7;
    __DSB();
    NVIC_SystemReset();
}
