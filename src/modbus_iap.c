#include "modbus_iap.h"
#include "crc32_hw.h"
#include "flash_dualbank.h"
#include "aes128_ctr.h"
#include "oled_ssd1306.h"
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_gpio.h"
#include "stm32g4xx_ll_usart.h"
#include "stm32g4xx_ll_dma.h"
#include "stm32g4xx_ll_spi.h"
#include "stm32g4xx_ll_iwdg.h"
#include <string.h>

#define MB_RX_BUF_SIZE          280U
#define MB_TX_BUF_SIZE          280U
#define MB_MAX_PACKET_BYTES     240U
#define MB_BITMAP_WORDS         64U     /* Supports up to 2048 packets (~491KB max) */

/* Provisioned AES-128-CTR Firmware Decryption Key & Base Nonce (replace in HSM build) */
static const uint8_t s_fw_aes_key[16] = {
    0x47U, 0x34U, 0x37U, 0x34U, 0x54U, 0x4DU, 0x43U, 0x34U,
    0x36U, 0x37U, 0x31U, 0x53U, 0x45U, 0x52U, 0x56U, 0x4FU
};
static const uint8_t s_fw_aes_iv[16] = {
    0x42U, 0x4FU, 0x4FU, 0x54U, 0x49U, 0x41U, 0x50U, 0x32U,
    0x36U, 0x30U, 0x30U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U
};

typedef struct {
    uint8_t  rx_buf[MB_RX_BUF_SIZE];
    uint8_t  tx_buf[MB_TX_BUF_SIZE];
    uint32_t baud_bps;
    uint32_t reset_cause;
    SlotId_t active_slot;
    SlotId_t target_slot;
    const AppFirmwareMeta_t *active_meta;

    IapStage_t stage;
    bool     host_active;
    bool     allow_downgrade;
    bool     plaintext_mode;
    uint32_t expected_fw_size;
    uint32_t expected_fw_crc32;
    uint16_t packet_stride_bytes;
    uint16_t bitmap_window_start;
    uint32_t received_packets;
    uint32_t total_packets;
    uint32_t pkt_bitmap[MB_BITMAP_WORDS];
    Aes128CtrCtx_t aes_ctx;
} ModbusIapCtx_t;

static ModbusIapCtx_t s_mb;
static const uint32_t s_baud_candidates[] = {115200UL, 57600UL, 38400UL, 19200UL, 9600UL};
static uint8_t s_baud_idx = 0U;

static uint16_t modbus_crc16(const uint8_t *buf, size_t len)
{
    uint16_t crc = 0xFFFFU;
    for (size_t i = 0U; i < len; i++) {
        crc ^= (uint16_t)buf[i];
        for (uint8_t bit = 0U; bit < 8U; bit++) {
            if ((crc & 0x0001U) != 0U) {
                crc = (uint16_t)((crc >> 1U) ^ 0xA001U);
            } else {
                crc >>= 1U;
            }
        }
    }
    return crc;
}

static void rs485_arm_rx_dma(void)
{
    LL_DMA_DisableChannel(DMA1, LL_DMA_CHANNEL_4);
    LL_DMA_ClearFlag_TC4(DMA1);
    LL_DMA_ClearFlag_TE4(DMA1);
    LL_DMA_SetMemoryAddress(DMA1, LL_DMA_CHANNEL_4, (uint32_t)(uintptr_t)s_mb.rx_buf);
    LL_DMA_SetDataLength(DMA1, LL_DMA_CHANNEL_4, MB_RX_BUF_SIZE);
    LL_DMA_EnableChannel(DMA1, LL_DMA_CHANNEL_4);
}

static void rs485_configure_baud(uint32_t baud_bps)
{
    if (baud_bps > RS485_BAUD_MAX) {
        baud_bps = RS485_BAUD_MAX;
    }
    if (baud_bps < RS485_BAUD_MIN) {
        baud_bps = RS485_BAUD_MIN;
    }
    s_mb.baud_bps = baud_bps;

    LL_USART_Disable(USART1);
    LL_USART_SetBaudRate(USART1, SystemCoreClock, LL_USART_PRESCALER_DIV1, LL_USART_OVERSAMPLING_16, baud_bps);
    LL_USART_SetRxTimeout(USART1, 35U); /* 3.5 char idle time (35 bit times) */
    LL_USART_EnableRxTimeout(USART1);
    LL_USART_Enable(USART1);

    rs485_arm_rx_dma();
}

static void rs485_tx_frame(const uint8_t *frame, size_t len)
{
    if ((frame == NULL) || (len == 0U) || (len > (MB_TX_BUF_SIZE - 2U))) {
        return;
    }

    memcpy(s_mb.tx_buf, frame, len);
    const uint16_t crc = modbus_crc16(s_mb.tx_buf, len);
    s_mb.tx_buf[len]      = (uint8_t)(crc & 0xFFU);
    s_mb.tx_buf[len + 1U] = (uint8_t)((crc >> 8U) & 0xFFU);

    /* PE0 hardware USART1_DE automatically drives RS485 transceiver TX enable */
    for (size_t i = 0U; i < (len + 2U); i++) {
        while (!LL_USART_IsActiveFlag_TXE_TXFNF(USART1)) {
            /* wait */
        }
        LL_USART_TransmitData8(USART1, s_mb.tx_buf[i]);
    }
    while (!LL_USART_IsActiveFlag_TC(USART1)) {
        /* wait for last stop bit before DE de-asserts */
    }
}

static void modbus_send_exception(uint8_t func_code, uint8_t ex_code)
{
    uint8_t resp[3];
    resp[0] = MODBUS_SLAVE_ADDR;
    resp[1] = (uint8_t)(func_code | 0x80U);
    resp[2] = ex_code;
    rs485_tx_frame(resp, 3U);
}

static void bitmap_reset_missing(uint32_t fw_size, uint16_t stride)
{
    memset(s_mb.pkt_bitmap, 0, sizeof(s_mb.pkt_bitmap));
    s_mb.received_packets = 0U;

    if ((fw_size == 0UL) || (stride == 0U)) {
        s_mb.total_packets = 0U;
        return;
    }

    const uint32_t total = (fw_size + stride - 1U) / stride;
    s_mb.total_packets = total;

    for (uint32_t idx = 0U; (idx < total) && (idx < (MB_BITMAP_WORDS * 32U)); idx++) {
        s_mb.pkt_bitmap[idx >> 5U] |= (1U << (idx & 31U)); /* 1 = missing */
    }
}

static void bitmap_mark_received(uint16_t pkt_idx)
{
    if ((uint32_t)pkt_idx >= (MB_BITMAP_WORDS * 32U)) {
        return;
    }
    const uint32_t mask = (1UL << (pkt_idx & 31U));
    if ((s_mb.pkt_bitmap[pkt_idx >> 5U] & mask) != 0UL) {
        s_mb.pkt_bitmap[pkt_idx >> 5U] &= ~mask;
        s_mb.received_packets++;
    }
}

static bool spi2_eeprom_factory_reset(void)
{
    /* Enable SPI2 clock for external parameter EEPROM factory reset wipe */
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_SPI2);
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);

    /* PB12 (CS), PB13 (SPI2_SCK AF5), PB14 (SPI2_MISO AF5), PB15 (SPI2_MOSI AF5) */
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_12, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_12);
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_13, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_14, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_15, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_8_15(GPIOB, LL_GPIO_PIN_13, LL_GPIO_AF_5);
    LL_GPIO_SetAFPin_8_15(GPIOB, LL_GPIO_PIN_14, LL_GPIO_AF_5);
    LL_GPIO_SetAFPin_8_15(GPIOB, LL_GPIO_PIN_15, LL_GPIO_AF_5);

    LL_SPI_Disable(SPI2);
    LL_SPI_SetMode(SPI2, LL_SPI_MODE_MASTER);
    LL_SPI_SetDataWidth(SPI2, LL_SPI_DATAWIDTH_8BIT);
    LL_SPI_SetNSSMode(SPI2, LL_SPI_NSS_SOFT);
    LL_SPI_SetBaudRatePrescaler(SPI2, LL_SPI_BAUDRATEPRESCALER_DIV32);
    LL_SPI_Enable(SPI2);

    LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_12);
    while (!LL_SPI_IsActiveFlag_TXE(SPI2)) { }
    LL_SPI_TransmitData8(SPI2, 0x06U); /* WREN */
    while (LL_SPI_IsActiveFlag_BSY(SPI2)) { }
    LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_12);

    /* Write invalid magic 0xFFFFFFFF at EEPROM addr 0x0000 to trigger App default restore */
    LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_12);
    static const uint8_t erase_hdr[7] = {0x02U, 0x00U, 0x00U, 0xFFU, 0xFFU, 0xFFU, 0xFFU};
    for (size_t i = 0U; i < sizeof(erase_hdr); i++) {
        while (!LL_SPI_IsActiveFlag_TXE(SPI2)) { }
        LL_SPI_TransmitData8(SPI2, erase_hdr[i]);
        while (LL_SPI_IsActiveFlag_BSY(SPI2)) { }
    }
    LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_12);
    LL_SPI_Disable(SPI2);
    return true;
}

static uint16_t read_ro_register(uint16_t reg_addr)
{
    const uint32_t *uid = (const uint32_t *)(uintptr_t)UID_BASE;
    const uint32_t app_ver  = (s_mb.active_meta != NULL) ? s_mb.active_meta->fw_version : 0UL;
    const uint32_t build_ts = (s_mb.active_meta != NULL) ? s_mb.active_meta->build_timestamp : 0UL;

    switch (reg_addr) {
        case MB_REG_MODE_FLAG:
            return BOOT_MODE_MAGIC; /* 0xB007 */
        case MB_REG_BOOT_VER:
            return BOOT_VERSION_CODE; /* 0x2600 */
        case MB_REG_MAX_CAP_H:
            return (uint16_t)(SLOT_A_SIZE >> 16U);
        case MB_REG_MAX_CAP_L:
            return (uint16_t)(SLOT_A_SIZE & 0xFFFFUL);
        case MB_REG_APP_VER_H:
            return (uint16_t)(app_ver >> 16U);
        case MB_REG_APP_VER_L:
            return (uint16_t)(app_ver & 0xFFFFUL);
        case MB_REG_UID_BASE + 0U:
            return (uint16_t)(uid[0] >> 16U);
        case MB_REG_UID_BASE + 1U:
            return (uint16_t)(uid[0] & 0xFFFFUL);
        case MB_REG_UID_BASE + 2U:
            return (uint16_t)(uid[1] >> 16U);
        case MB_REG_UID_BASE + 3U:
            return (uint16_t)(uid[1] & 0xFFFFUL);
        case MB_REG_UID_BASE + 4U:
            return (uint16_t)(uid[2] >> 16U);
        case MB_REG_UID_BASE + 5U:
            return (uint16_t)(uid[2] & 0xFFFFUL);
        case MB_REG_BUILD_TS_H:
            return (uint16_t)(build_ts >> 16U);
        case MB_REG_BUILD_TS_L:
            return (uint16_t)(build_ts & 0xFFFFUL);
        case MB_REG_RESET_CAUSE:
            return (uint16_t)((s_mb.reset_cause >> 16U) & 0xFFFFUL);
        case MB_REG_IAP_STATUS:
            return (uint16_t)(((uint16_t)s_mb.stage << 8U) | ((uint16_t)s_mb.active_slot & 0x00FFU));
        default:
            break;
    }

    if ((reg_addr >= MB_REG_BITMAP_BASE) && (reg_addr <= (MB_REG_BITMAP_BASE + 7U))) {
        const uint16_t reg_offset = (uint16_t)(reg_addr - MB_REG_BITMAP_BASE);
        const uint16_t bit_start  = (uint16_t)(s_mb.bitmap_window_start + (reg_offset * 16U));
        const uint16_t word_idx   = (uint16_t)(bit_start >> 5U);
        const uint16_t bit_shift  = (uint16_t)(bit_start & 31U);
        if (word_idx < MB_BITMAP_WORDS) {
            return (uint16_t)((s_mb.pkt_bitmap[word_idx] >> bit_shift) & 0xFFFFUL);
        }
        return 0U;
    }

    return 0U;
}

static bool handle_ctrl_command(uint16_t cmd)
{
    switch (cmd) {
        case IAP_CMD_UNLOCK_1:
            s_mb.stage = IAP_STAGE_UNLOCK_STEP1;
            return true;

        case IAP_CMD_UNLOCK_2:
            if (s_mb.stage == IAP_STAGE_UNLOCK_STEP1) {
                s_mb.stage = IAP_STAGE_UNLOCKED;
                return true;
            }
            return false;

        case IAP_CMD_ALLOW_DOWNGRADE:
            if (s_mb.stage >= IAP_STAGE_UNLOCKED) {
                s_mb.allow_downgrade = true;
                return true;
            }
            return false;

        case IAP_CMD_PLAINTEXT_TEST:
            if (s_mb.stage >= IAP_STAGE_UNLOCKED) {
                s_mb.plaintext_mode = true;
                return true;
            }
            return false;

        case IAP_CMD_ERASE_TARGET:
            if ((s_mb.stage >= IAP_STAGE_UNLOCKED) &&
                (s_mb.expected_fw_size >= (APP_PAYLOAD_OFFSET + 64UL)) &&
                (s_mb.expected_fw_size <= SLOT_A_SIZE)) {
                s_mb.target_slot = Flash_GetInactiveSlot(s_mb.active_slot);
                if (!Flash_EraseSlotPages(s_mb.target_slot, s_mb.expected_fw_size)) {
                    s_mb.stage = IAP_STAGE_ERR_FLASH;
                    return false;
                }
                bitmap_reset_missing(s_mb.expected_fw_size,
                                     (s_mb.packet_stride_bytes > 0U) ? s_mb.packet_stride_bytes : 128U);
                s_mb.stage = IAP_STAGE_ERASED;
                return true;
            }
            return false;

        case IAP_CMD_VERIFY_COMMIT: {
            const uint32_t target_base = Flash_GetSlotBaseAddress(s_mb.target_slot);
            const AppFirmwareMeta_t *new_meta = NULL;
            if (!CRC32_VerifySlotDualLayer(target_base, s_mb.target_slot, &new_meta)) {
                s_mb.stage = IAP_STAGE_ERR_CRC;
                return false;
            }
            if ((s_mb.expected_fw_crc32 != 0UL) && (new_meta->fw_crc32 != s_mb.expected_fw_crc32)) {
                s_mb.stage = IAP_STAGE_ERR_CRC;
                return false;
            }
            if ((!s_mb.allow_downgrade) && (s_mb.active_meta != NULL) &&
                (new_meta->fw_version < s_mb.active_meta->fw_version)) {
                s_mb.stage = IAP_STAGE_ERR_VERSION;
                return false;
            }
            s_mb.active_slot = s_mb.target_slot;
            s_mb.active_meta = new_meta;
            s_mb.stage = IAP_STAGE_VERIFIED_OK;
            return true;
        }

        case IAP_CMD_SOFT_RESET:
            OLED_DrawBootStatus(s_mb.active_slot, s_mb.stage, 100U, s_mb.baud_bps);
            NVIC_SystemReset();
            return true;

        case IAP_CMD_ROLLBACK_SLOT: {
            const SlotId_t prev_slot = Flash_GetInactiveSlot(s_mb.active_slot);
            const uint32_t prev_base = Flash_GetSlotBaseAddress(prev_slot);
            const AppFirmwareMeta_t *prev_meta = NULL;
            if (!CRC32_VerifySlotDualLayer(prev_base, prev_slot, &prev_meta)) {
                s_mb.stage = IAP_STAGE_ERR_CRC;
                return false;
            }
            Boot_JumpToSlot(prev_base);
            return true;
        }

        case IAP_CMD_EEPROM_FACTORY_RST:
            return spi2_eeprom_factory_reset();

        default:
            return false;
    }
}

static void process_modbus_frame(const uint8_t *frame, size_t len)
{
    if (len < 8U) {
        return;
    }

    if (frame[0] != MODBUS_SLAVE_ADDR) {
        return;
    }

    const uint16_t rx_crc   = (uint16_t)frame[len - 2U] | ((uint16_t)frame[len - 1U] << 8U);
    const uint16_t calc_crc = modbus_crc16(frame, len - 2U);
    if (rx_crc != calc_crc) {
        /* Try next auto-baud candidate if we haven't locked onto host yet */
        if (!s_mb.host_active) {
            s_baud_idx = (uint8_t)((s_baud_idx + 1U) % (sizeof(s_baud_candidates) / sizeof(s_baud_candidates[0])));
            rs485_configure_baud(s_baud_candidates[s_baud_idx]);
        }
        return;
    }

    s_mb.host_active = true;
    const uint8_t func = frame[1];

    if (func == 0x03U) {
        const uint16_t start_reg = ((uint16_t)frame[2] << 8U) | frame[3];
        const uint16_t qty       = ((uint16_t)frame[4] << 8U) | frame[5];
        if ((qty == 0U) || (qty > 32U) || (start_reg < MB_REG_MODE_FLAG) ||
            ((uint32_t)start_reg + qty - 1UL > (MB_REG_BITMAP_BASE + 7U))) {
            modbus_send_exception(func, 0x02U);
            return;
        }

        uint8_t resp[3U + 64U];
        resp[0] = MODBUS_SLAVE_ADDR;
        resp[1] = 0x03U;
        resp[2] = (uint8_t)(qty * 2U);
        for (uint16_t i = 0U; i < qty; i++) {
            const uint16_t val = read_ro_register((uint16_t)(start_reg + i));
            resp[3U + (i * 2U)] = (uint8_t)(val >> 8U);
            resp[4U + (i * 2U)] = (uint8_t)(val & 0xFFU);
        }
        rs485_tx_frame(resp, (size_t)(3U + qty * 2U));
    } else if (func == 0x06U) {
        const uint16_t reg_addr = ((uint16_t)frame[2] << 8U) | frame[3];
        const uint16_t reg_val  = ((uint16_t)frame[4] << 8U) | frame[5];
        bool ok = true;

        switch (reg_addr) {
            case MB_REG_CTRL_CMD:
                ok = handle_ctrl_command(reg_val);
                break;
            case MB_REG_FW_SIZE_H:
                s_mb.expected_fw_size = (s_mb.expected_fw_size & 0x0000FFFFUL) | ((uint32_t)reg_val << 16U);
                break;
            case MB_REG_FW_SIZE_L:
                s_mb.expected_fw_size = (s_mb.expected_fw_size & 0xFFFF0000UL) | (uint32_t)reg_val;
                break;
            case MB_REG_FW_CRC_H:
                s_mb.expected_fw_crc32 = (s_mb.expected_fw_crc32 & 0x0000FFFFUL) | ((uint32_t)reg_val << 16U);
                break;
            case MB_REG_FW_CRC_L:
                s_mb.expected_fw_crc32 = (s_mb.expected_fw_crc32 & 0xFFFF0000UL) | (uint32_t)reg_val;
                break;
            case MB_REG_BITMAP_WINDOW:
                s_mb.bitmap_window_start = reg_val;
                break;
            default:
                ok = false;
                break;
        }

        if (!ok) {
            modbus_send_exception(func, 0x04U);
        } else {
            rs485_tx_frame(frame, 6U);
        }
        OLED_DrawBootStatus(s_mb.active_slot, s_mb.stage, ModbusIAP_GetProgressPct(), s_mb.baud_bps);
    } else if (func == 0x10U) {
        const uint16_t start_reg  = ((uint16_t)frame[2] << 8U) | frame[3];
        const uint16_t reg_qty    = ((uint16_t)frame[4] << 8U) | frame[5];
        const uint8_t  byte_count = frame[6];

        if ((start_reg != MB_REG_DATA_PKT) || (reg_qty < 2U) ||
            (byte_count != (uint8_t)(reg_qty * 2U)) ||
            ((size_t)byte_count + 9U != len)) {
            modbus_send_exception(func, 0x03U);
            return;
        }

        const uint16_t payload_bytes = (uint16_t)(byte_count - 2U);
        if (((payload_bytes != 128U) && (payload_bytes != 240U)) ||
            ((s_mb.stage != IAP_STAGE_ERASED) && (s_mb.stage != IAP_STAGE_RECEIVING))) {
            modbus_send_exception(func, 0x04U);
            return;
        }

        if (s_mb.packet_stride_bytes == 0U) {
            s_mb.packet_stride_bytes = payload_bytes;
            bitmap_reset_missing(s_mb.expected_fw_size, payload_bytes);
        }

        const uint16_t pkt_idx = ((uint16_t)frame[7] << 8U) | frame[8];
        const uint32_t stream_off = (uint32_t)pkt_idx * (uint32_t)s_mb.packet_stride_bytes;
        if ((stream_off + payload_bytes) > SLOT_A_SIZE) {
            modbus_send_exception(func, 0x02U);
            return;
        }

        uint8_t plain_buf[MB_MAX_PACKET_BYTES];
        if (s_mb.plaintext_mode) {
            memcpy(plain_buf, &frame[9], payload_bytes);
        } else {
            AES128_CTR_CryptOffset(&s_mb.aes_ctx, stream_off, &frame[9], plain_buf, payload_bytes);
        }

        const uint32_t dst_addr = Flash_GetSlotBaseAddress(s_mb.target_slot) + stream_off;
        if (!Flash_ProgramDoubleWords(dst_addr, plain_buf, payload_bytes)) {
            s_mb.stage = IAP_STAGE_ERR_FLASH;
            modbus_send_exception(func, 0x04U);
            return;
        }

        bitmap_mark_received(pkt_idx);
        s_mb.stage = IAP_STAGE_RECEIVING;

        uint8_t resp[6];
        memcpy(resp, frame, 6U);
        rs485_tx_frame(resp, 6U);
        OLED_DrawBootStatus(s_mb.target_slot, s_mb.stage, ModbusIAP_GetProgressPct(), s_mb.baud_bps);
    } else {
        modbus_send_exception(func, 0x01U);
    }
}

void ModbusIAP_Init(uint32_t reset_cause, SlotId_t active_slot, const AppFirmwareMeta_t *active_meta)
{
    memset(&s_mb, 0, sizeof(s_mb));
    s_mb.reset_cause = reset_cause;
    s_mb.active_slot = active_slot;
    s_mb.target_slot = Flash_GetInactiveSlot(active_slot);
    s_mb.active_meta = active_meta;
    s_mb.stage       = IAP_STAGE_IDLE;

    AES128_CTR_Init(&s_mb.aes_ctx, s_fw_aes_key, s_fw_aes_iv);

    /* Enable peripheral clocks: GPIOC, GPIOE, USART1, DMA1, DMAMUX1 */
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOC | LL_AHB2_GRP1_PERIPH_GPIOE);
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_USART1);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_DMA1 | LL_AHB1_GRP1_PERIPH_DMAMUX1);

    /* PC4 -> USART1_TX (AF7), PC5 -> USART1_RX (AF7) */
    LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_4, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_5, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_0_7(GPIOC, LL_GPIO_PIN_4, LL_GPIO_AF_7);
    LL_GPIO_SetAFPin_0_7(GPIOC, LL_GPIO_PIN_5, LL_GPIO_AF_7);
    LL_GPIO_SetPinSpeed(GPIOC, LL_GPIO_PIN_4 | LL_GPIO_PIN_5, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_5, LL_GPIO_PULL_UP);

    /* PE0 -> Native Hardware USART1_DE (AF7) */
    LL_GPIO_SetPinMode(GPIOE, LL_GPIO_PIN_0, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_0_7(GPIOE, LL_GPIO_PIN_0, LL_GPIO_AF_7);
    LL_GPIO_SetPinSpeed(GPIOE, LL_GPIO_PIN_0, LL_GPIO_SPEED_FREQ_VERY_HIGH);

    /* Configure DMA1_Channel4 for USART1_RX */
    LL_DMA_DisableChannel(DMA1, LL_DMA_CHANNEL_4);
    LL_DMA_SetPeriphRequest(DMA1, LL_DMA_CHANNEL_4, LL_DMAMUX_REQ_USART1_RX);
    LL_DMA_SetDataTransferDirection(DMA1, LL_DMA_CHANNEL_4, LL_DMA_DIRECTION_PERIPH_TO_MEMORY);
    LL_DMA_SetChannelPriorityLevel(DMA1, LL_DMA_CHANNEL_4, LL_DMA_PRIORITY_HIGH);
    LL_DMA_SetMode(DMA1, LL_DMA_CHANNEL_4, LL_DMA_MODE_NORMAL);
    LL_DMA_SetPeriphIncMode(DMA1, LL_DMA_CHANNEL_4, LL_DMA_PERIPH_NOINCREMENT);
    LL_DMA_SetMemoryIncMode(DMA1, LL_DMA_CHANNEL_4, LL_DMA_MEMORY_INCREMENT);
    LL_DMA_SetPeriphSize(DMA1, LL_DMA_CHANNEL_4, LL_DMA_PDATAALIGN_BYTE);
    LL_DMA_SetMemorySize(DMA1, LL_DMA_CHANNEL_4, LL_DMA_MDATAALIGN_BYTE);
    LL_DMA_SetPeriphAddress(DMA1, LL_DMA_CHANNEL_4, LL_USART_DMA_GetRegAddr(USART1, LL_USART_DMA_REG_DATA_RECEIVE));

    /* Configure USART1 8N1 + Hardware Driver Enable (DE) + DMA RX + Hardware RTO */
    LL_USART_Disable(USART1);
    LL_USART_SetTransferDirection(USART1, LL_USART_DIRECTION_TX_RX);
    LL_USART_ConfigCharacter(USART1, LL_USART_DATAWIDTH_8B, LL_USART_PARITY_NONE, LL_USART_STOPBITS_1);
    LL_USART_SetHWFlowCtrl(USART1, LL_USART_HWCONTROL_NONE);
    LL_USART_EnableDEMode(USART1);
    LL_USART_SetDESignalPolarity(USART1, LL_USART_DE_POLARITY_HIGH);
    LL_USART_SetDEAssertionTime(USART1, 2U);
    LL_USART_SetDEDeassertionTime(USART1, 2U);
    LL_USART_EnableDMAReq_RX(USART1);

    rs485_configure_baud(RS485_BAUD_DEFAULT);
}

void ModbusIAP_Poll(void)
{
    LL_IWDG_ReloadCounter(IWDG);

    if (LL_USART_IsActiveFlag_ORE(USART1)) {
        LL_USART_ClearFlag_ORE(USART1);
    }

    /* Hardware RTO triggers when RS485 bus goes idle for 3.5 character times */
    if (LL_USART_IsActiveFlag_RTO(USART1)) {
        LL_USART_ClearFlag_RTO(USART1);
        LL_DMA_DisableChannel(DMA1, LL_DMA_CHANNEL_4);

        const uint32_t remaining = LL_DMA_GetDataLength(DMA1, LL_DMA_CHANNEL_4);
        const size_t rx_len = (remaining <= MB_RX_BUF_SIZE) ? (size_t)(MB_RX_BUF_SIZE - remaining) : 0U;

        if (rx_len > 0U) {
            process_modbus_frame(s_mb.rx_buf, rx_len);
        }
        rs485_arm_rx_dma();
    }
}

bool ModbusIAP_HasHostActivity(void)
{
    return s_mb.host_active;
}

IapStage_t ModbusIAP_GetStage(void)
{
    return s_mb.stage;
}

uint8_t ModbusIAP_GetProgressPct(void)
{
    if (s_mb.total_packets == 0U) {
        return (s_mb.stage == IAP_STAGE_VERIFIED_OK) ? (uint8_t)100U : (uint8_t)0U;
    }
    const uint32_t pct = (s_mb.received_packets * 100U) / s_mb.total_packets;
    return (pct > 100U) ? (uint8_t)100U : (uint8_t)pct;
}

uint32_t ModbusIAP_GetCurrentBaud(void)
{
    return s_mb.baud_bps;
}
