#include "boot_config.h"
#include "crc32_hw.h"
#include "flash_dualbank.h"
#include "modbus_iap.h"
#include "oled_ssd1306.h"
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_gpio.h"
#include "stm32g4xx_ll_rcc.h"
#include "stm32g4xx_ll_system.h"
#include "stm32g4xx_ll_utils.h"
#include "stm32g4xx_ll_iwdg.h"
#include "stm32g4xx_ll_pwr.h"

/*
 * Immediate Power-On Safety Lockout:
 *   PE2 = 1 -> Electromagnetic Brake Engaged (Locked)
 *   PB7 = 0 -> STO_OUT Safe Torque Off Active (Gate Drivers Disabled)
 */
static void safety_lockout_init(void)
{
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB | LL_AHB2_GRP1_PERIPH_GPIOE);

    /* PE2 = 1 (Brake engage) */
    LL_GPIO_SetOutputPin(GPIOE, LL_GPIO_PIN_2);
    LL_GPIO_SetPinMode(GPIOE, LL_GPIO_PIN_2, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(GPIOE, LL_GPIO_PIN_2, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(GPIOE, LL_GPIO_PIN_2, LL_GPIO_SPEED_FREQ_LOW);

    /* PB7 = 0 (STO_OUT Safe Torque Off) */
    LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_7);
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_7, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(GPIOB, LL_GPIO_PIN_7, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(GPIOB, LL_GPIO_PIN_7, LL_GPIO_SPEED_FREQ_LOW);
}

/*
 * Independent Watchdog: 500ms Timeout
 *   LSI = ~32 kHz, Prescaler = /32 -> 1 kHz tick, Reload = 499 -> 500 ms
 */
static void iwdg_init_500ms(void)
{
    LL_IWDG_Enable(IWDG);
    LL_IWDG_EnableWriteAccess(IWDG);
    LL_IWDG_SetPrescaler(IWDG, LL_IWDG_PRESCALER_32);
    LL_IWDG_SetReloadCounter(IWDG, 499U);
    while (!LL_IWDG_IsReady(IWDG)) {
        /* wait for registers update */
    }
    LL_IWDG_ReloadCounter(IWDG);
}

static void system_clock_170mhz_init(void)
{
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

    LL_FLASH_SetLatency(LL_FLASH_LATENCY_4);
    while (LL_FLASH_GetLatency() != LL_FLASH_LATENCY_4) {
        /* wait */
    }

    LL_PWR_EnableRange1BoostMode();
    LL_RCC_HSI_Enable();
    while (!LL_RCC_HSI_IsReady()) {
        /* wait */
    }

    /* HSI (16 MHz) / 4 * 85 / 2 = 170 MHz */
    LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSI, LL_RCC_PLLM_DIV_4, 85U, LL_RCC_PLLR_DIV_2);
    LL_RCC_PLL_EnableDomain_SYS();
    LL_RCC_PLL_Enable();
    while (!LL_RCC_PLL_IsReady()) {
        /* wait */
    }

    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
    LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL) {
        /* wait */
    }

    SystemCoreClock = 170000000UL;
    LL_Init1msTick(170000000UL);
}

int main(void)
{
    /* 1. Critical Hardware Safety Interlocks FIRST */
    safety_lockout_init();
    iwdg_init_500ms();

    /* 2. Capture Reset Cause before clearing flags */
    const uint32_t reset_cause = RCC->CSR;
    LL_RCC_ClearResetFlags();

    /* 3. System Clock & Core Peripherals */
    system_clock_170mhz_init();
    CRC32_HW_Init();
    Flash_InitDualBankCheck();
    OLED_Init();
#if (OLED_DISPLAY_SELF_TEST != 0U)
    OLED_SetAllPixelsOn(1U);
    for (uint32_t ms = 0U; ms < 300U; ms++) {
        LL_IWDG_ReloadCounter(IWDG);
        LL_mDelay(1UL);
    }
    OLED_SetAllPixelsOn(0U);
    OLED_DrawSelfTestPattern();
#else
    OLED_DrawBootSplash(reset_cause);
    for (uint32_t ms = 0U; ms < 250U; ms++) {
        LL_IWDG_ReloadCounter(IWDG);
        LL_mDelay(1UL);
    }
#endif

    /* 4. Dual-Bank Slot A / Slot B Dual-Layer CRC32 Trust Chain Evaluation */
    const AppFirmwareMeta_t *active_meta = NULL;
    const SlotId_t best_slot = Flash_SelectBestBootSlot(&active_meta);

    ModbusIAP_Init(reset_cause, best_slot, active_meta);

#if (OLED_DISPLAY_SELF_TEST != 0U)
    /* Hold OLED calibration pattern on screen while servicing IWDG & Modbus IAP */
    while (1) {
        ModbusIAP_Poll();
    }
#else
    OLED_DrawBootStatus(best_slot, IAP_STAGE_IDLE, 0U, ModbusIAP_GetCurrentBaud());

    /* 5. Wait 120ms Stay-In-Boot Window for Modbus RTU Host Handshake */
    for (uint32_t ms = 0U; ms < BOOT_STAY_WINDOW_MS; ms++) {
        ModbusIAP_Poll();
        if (ModbusIAP_HasHostActivity()) {
            break;
        }
        LL_mDelay(1UL);
    }

    /* 6. Zero-Copy Jump if valid Slot found & no IAP session active */
    if ((!ModbusIAP_HasHostActivity()) && (best_slot != SLOT_ID_NONE)) {
        const uint32_t jump_addr = Flash_GetSlotBaseAddress(best_slot);
        Boot_JumpToSlot(jump_addr);
    }

    /* 7. Stay in Bootloader IAP Loop */
    while (1) {
        ModbusIAP_Poll();
    }
#endif
}
