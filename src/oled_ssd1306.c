#include "oled_ssd1306.h"
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_gpio.h"
#include "stm32g4xx_ll_spi.h"
#include <string.h>
#include <stdio.h>

/*
 * SSD1306 128x32 OLED Pinout (SPI3):
 *   PA15 -> OLED_CS
 *   PC9  -> OLED_DC
 *   PA10 -> OLED_RST
 *   PC10 -> SPI3_SCK  (AF6)
 *   PC12 -> SPI3_MOSI (AF6)
 */
#define OLED_WIDTH          128U
#define OLED_PAGES          4U
#define OLED_GDDRAM_PAGES   8U

/*
 * ============================================================================
 * OLED_PANEL_MODE - SSD1306 Panel Geometry & COM Pinout Mapping Selector
 * ============================================================================
 * Although the logical framebuffer is always 128x32 (4 pages x 8px height),
 * physical SSD1306/SSD1309/SH1106 modules wire glass COM lines differently.
 * Choosing the wrong MUX ratio (0xA8) or COM config (0xDA) causes only half
 * of the panel to scan, interlaced blank lines, or missing lower pages.
 *
 * Available modes (override here or via C compiler flag -DOLED_PANEL_MODE=N):
 *
 *   0 = OLED_PANEL_128X64_2X (Default)
 *       - Hardware: 0.96" / 1.3" 128x64 OLED (64 physical COM rows, Alt-COM).
 *       - Registers: 0xA8=0x3F (64 MUX), 0xDA=0x12 (Alternative COM, No L/R remap).
 *       - Flush Behavior: Vertically doubles each 1-bit pixel across 2 rows
 *         (logical Pages 0..3 -> physical GDDRAM Pages 0..7) so the 128x32
 *         bootloader UI fills the full 128x64 screen without a blank lower half.
 *
 *   1 = OLED_PANEL_128X32_SPLIT_COM
 *       - Hardware: 0.91" 128x32 glass wired as split COM banks
 *         (top 16 rows on COM0..15, bottom 16 rows on COM32..47).
 *       - Registers: 0xA8=0x3F (64 MUX), 0xDA=0x02 (Sequential COM, No L/R remap).
 *       - Flush Behavior: Maps logical Pages 0..1 -> GDDRAM Pages 0..1 and
 *         logical Pages 2..3 -> GDDRAM Pages 4..5 (skips unused COM16..31).
 *         Use this if Mode 0 renders oversized/clipped or Mode 2 leaves bottom
 *         16 pixels dark on a 0.91" 128x32 screen.
 *
 *   2 = OLED_PANEL_128X32_STD
 *       - Hardware: Standard 0.91" 128x32 OLED with contiguous COM0..31.
 *       - Registers: 0xA8=0x1F (32 MUX), 0xDA=0x02 (Sequential COM).
 *       - Flush Behavior: Direct 1:1 write of logical Pages 0..3 -> GDDRAM 0..3.
 *
 *   3 = OLED_PANEL_128X32_ALT_COM
 *       - Hardware: 128x32 OLED wired with odd/even Alternative COM pins
 *         (if Mode 2 shows every other horizontal scanline missing/interlaced).
 *       - Registers: 0xA8=0x1F (32 MUX), 0xDA=0x12 (Alternative COM).
 *       - Flush Behavior: Direct 1:1 write of logical Pages 0..3 -> GDDRAM 0..3.
 * ============================================================================
 */
#define OLED_PANEL_128X64_2X        0U
#define OLED_PANEL_128X32_SPLIT_COM 1U
#define OLED_PANEL_128X32_STD       2U
#define OLED_PANEL_128X32_ALT_COM   3U

#ifndef OLED_PANEL_MODE
#define OLED_PANEL_MODE     OLED_PANEL_128X64_2X
#endif

/* Set OLED_ROTATE_180 to 1U if your FPC orientation requires 180-deg flip */
#ifndef OLED_ROTATE_180
#define OLED_ROTATE_180     0U
#endif

/* Column offset (0U for SSD1306, 2U for SH1106-compatible modules) */
#ifndef OLED_COL_OFFSET
#define OLED_COL_OFFSET     0U
#endif

/*
 * ============================================================================
 * SSD1306 / SSD1309 Hardware Command & Parameter Definitions (#define)
 * ============================================================================
 */
/* 1. Fundamental Commands */
#define SSD1306_CMD_DISPLAY_OFF             0xAEU   /* Enter sleep mode (Display OFF) */
#define SSD1306_CMD_DISPLAY_ON              0xAFU   /* Normal operation (Display ON) */
#define SSD1306_CMD_SET_CONTRAST            0x81U   /* Follow with 1-byte contrast (0x00..0xFF) */
#define SSD1306_CMD_DISPLAY_ALL_ON_RESUME   0xA4U   /* Output follows GDDRAM content */
#define SSD1306_CMD_DISPLAY_ALL_ON          0xA5U   /* Entire display forced ON (ignore RAM) */
#define SSD1306_CMD_NORMAL_DISPLAY          0xA6U   /* 1 in RAM = pixel ON */
#define SSD1306_CMD_INVERT_DISPLAY          0xA7U   /* 0 in RAM = pixel ON */

/* 2. Addressing Setting Commands */
#define SSD1306_CMD_SET_LOW_COLUMN          0x00U   /* Lower nibble of column start addr (Page mode) */
#define SSD1306_CMD_SET_HIGH_COLUMN         0x10U   /* Upper nibble of column start addr (Page mode) */
#define SSD1306_CMD_SET_MEMORY_MODE         0x20U   /* Follow with addressing mode byte */
#define SSD1306_ADDR_MODE_HORIZONTAL        0x00U   /* Horizontal addressing mode */
#define SSD1306_ADDR_MODE_VERTICAL          0x01U   /* Vertical addressing mode */
#define SSD1306_ADDR_MODE_PAGE              0x02U   /* Page addressing mode (for 0xB0|page) */
#define SSD1306_CMD_SET_PAGE_START          0xB0U   /* Page start address (0xB0..0xB7) */

/* 3. Hardware Configuration (Panel Resolution & Layout) Commands */
#define SSD1306_CMD_SET_START_LINE          0x40U   /* Display start line 0..63 (0x40..0x7F) */
#define SSD1306_CMD_SEG_REMAP_NORMAL        0xA0U   /* Col 0 mapped to SEG0 */
#define SSD1306_CMD_SEG_REMAP_INV           0xA1U   /* Col 127 mapped to SEG0 (horizontal mirror) */
#define SSD1306_CMD_SET_MULTIPLEX_RATIO     0xA8U   /* Follow with MUX ratio - 1 */
#define SSD1306_MUX_RATIO_32                0x1FU   /* 32 MUX (COM0..COM31) */
#define SSD1306_MUX_RATIO_64                0x3FU   /* 64 MUX (COM0..COM63) */
#define SSD1306_CMD_COM_SCAN_INC            0xC0U   /* Normal COM scan direction (COM0 -> COM[N-1]) */
#define SSD1306_CMD_COM_SCAN_DEC            0xC8U   /* Remapped COM scan direction (vertical flip) */
#define SSD1306_CMD_SET_DISPLAY_OFFSET      0xD3U   /* Follow with vertical shift (0x00..0x3F) */
#define SSD1306_CMD_SET_COM_PINS            0xDAU   /* Follow with COM pin hardware config */
#define SSD1306_COM_PINS_SEQUENTIAL         0x02U   /* Sequential COM, disable L/R remap */
#define SSD1306_COM_PINS_ALTERNATIVE        0x12U   /* Alternative COM, disable L/R remap */

/* 4. Timing & Driving Scheme Commands */
#define SSD1306_CMD_SET_DISPLAY_CLOCK       0xD5U   /* Follow with divide ratio / osc freq */
#define SSD1306_CMD_SET_PRECHARGE           0xD9U   /* Follow with phase 1 & 2 pre-charge period */
#define SSD1306_CMD_SET_VCOMH_DESELECT      0xDBU   /* Follow with VCOMH deselect level */
#define SSD1306_CMD_CHARGE_PUMP             0x8DU   /* Follow with charge pump enable/disable */
#define SSD1306_CHARGE_PUMP_DISABLE         0x10U
#define SSD1306_CHARGE_PUMP_ENABLE          0x14U

/* 5. Default Parameter Values & Address Builders */
#define SSD1306_DISP_CLK_DEFAULT            0x80U   /* Divide ratio = 1, nominal osc freq */
#define SSD1306_DISP_OFFSET_ZERO            0x00U   /* No vertical shift */
#define SSD1306_CONTRAST_DEFAULT            0x8FU   /* Mid-high OLED brightness */
#define SSD1306_PRECHARGE_INTERNAL          0xF1U   /* Phase1=1 DCLK, Phase2=15 DCLK (internal VCC) */
#define SSD1306_VCOMH_DEFAULT               0x40U   /* VCOMH deselect regulator level */

#define SSD1306_CMD_PAGE_ADDR(page)         ((uint8_t)(SSD1306_CMD_SET_PAGE_START | ((page) & 0x07U)))
#define SSD1306_CMD_COL_LOW(col)            ((uint8_t)(SSD1306_CMD_SET_LOW_COLUMN | ((col) & 0x0FU)))
#define SSD1306_CMD_COL_HIGH(col)           ((uint8_t)(SSD1306_CMD_SET_HIGH_COLUMN | (((col) >> 4U) & 0x0FU)))

/* Derive SSD1306 Multiplex Ratio (0xA8) & COM Pins Config (0xDA) from mode */
#if (OLED_PANEL_MODE == OLED_PANEL_128X64_2X)
#define OLED_MUX_RATIO      SSD1306_MUX_RATIO_64        /* Scan 64 rows (COM0..63) for 2x stretch */
#define OLED_COM_PINS_CFG   SSD1306_COM_PINS_ALTERNATIVE /* Alternative COM pin configuration */
#elif (OLED_PANEL_MODE == OLED_PANEL_128X32_SPLIT_COM)
#define OLED_MUX_RATIO      SSD1306_MUX_RATIO_64        /* Scan 64 COM lines so COM32..47 light up */
#define OLED_COM_PINS_CFG   SSD1306_COM_PINS_SEQUENTIAL  /* Sequential COM pin configuration */
#elif (OLED_PANEL_MODE == OLED_PANEL_128X32_ALT_COM)
#define OLED_MUX_RATIO      SSD1306_MUX_RATIO_32        /* Scan 32 rows (COM0..31) */
#define OLED_COM_PINS_CFG   SSD1306_COM_PINS_ALTERNATIVE /* Alternative COM pin configuration */
#else
#define OLED_MUX_RATIO      SSD1306_MUX_RATIO_32        /* Scan 32 rows (COM0..31) */
#define OLED_COM_PINS_CFG   SSD1306_COM_PINS_SEQUENTIAL  /* Sequential COM pin configuration */
#endif

static uint8_t s_framebuffer[OLED_WIDTH * OLED_PAGES];

/* Compact 5x7 ASCII font subset (space 0x20 .. 0x5F) for zero-bloat bootloader */
static const uint8_t s_font5x7[][5] = {
    {0x00,0x00,0x00,0x00,0x00}, /* ' ' */
    {0x00,0x00,0x5F,0x00,0x00}, /* '!' */
    {0x00,0x07,0x00,0x07,0x00}, /* '"' */
    {0x14,0x7F,0x14,0x7F,0x14}, /* '#' */
    {0x24,0x2A,0x7F,0x2A,0x12}, /* '$' */
    {0x23,0x13,0x08,0x64,0x62}, /* '%' */
    {0x36,0x49,0x55,0x22,0x50}, /* '&' */
    {0x00,0x05,0x03,0x00,0x00}, /* ''' */
    {0x00,0x1C,0x22,0x41,0x00}, /* '(' */
    {0x00,0x41,0x22,0x1C,0x00}, /* ')' */
    {0x14,0x08,0x3E,0x08,0x14}, /* '*' */
    {0x08,0x08,0x3E,0x08,0x08}, /* '+' */
    {0x00,0x50,0x30,0x00,0x00}, /* ',' */
    {0x08,0x08,0x08,0x08,0x08}, /* '-' */
    {0x00,0x60,0x60,0x00,0x00}, /* '.' */
    {0x20,0x10,0x08,0x04,0x02}, /* '/' */
    {0x3E,0x51,0x49,0x45,0x3E}, /* '0' */
    {0x00,0x42,0x7F,0x40,0x00}, /* '1' */
    {0x42,0x61,0x51,0x49,0x46}, /* '2' */
    {0x21,0x41,0x45,0x4B,0x31}, /* '3' */
    {0x18,0x14,0x12,0x7F,0x10}, /* '4' */
    {0x27,0x45,0x45,0x45,0x39}, /* '5' */
    {0x3C,0x4A,0x49,0x49,0x30}, /* '6' */
    {0x01,0x71,0x09,0x05,0x03}, /* '7' */
    {0x36,0x49,0x49,0x49,0x36}, /* '8' */
    {0x06,0x49,0x49,0x29,0x1E}, /* '9' */
    {0x00,0x36,0x36,0x00,0x00}, /* ':' */
    {0x00,0x56,0x36,0x00,0x00}, /* ';' */
    {0x08,0x14,0x22,0x41,0x00}, /* '<' */
    {0x14,0x14,0x14,0x14,0x14}, /* '=' */
    {0x00,0x41,0x22,0x14,0x08}, /* '>' */
    {0x02,0x01,0x51,0x09,0x06}, /* '?' */
    {0x32,0x49,0x79,0x41,0x3E}, /* '@' */
    {0x7E,0x11,0x11,0x11,0x7E}, /* 'A' */
    {0x7F,0x49,0x49,0x49,0x36}, /* 'B' */
    {0x3E,0x41,0x41,0x41,0x22}, /* 'C' */
    {0x7F,0x41,0x41,0x22,0x1C}, /* 'D' */
    {0x7F,0x49,0x49,0x49,0x41}, /* 'E' */
    {0x7F,0x09,0x09,0x09,0x01}, /* 'F' */
    {0x3E,0x41,0x49,0x49,0x7A}, /* 'G' */
    {0x7F,0x08,0x08,0x08,0x7F}, /* 'H' */
    {0x00,0x41,0x7F,0x41,0x00}, /* 'I' */
    {0x20,0x40,0x41,0x3F,0x01}, /* 'J' */
    {0x7F,0x08,0x14,0x22,0x41}, /* 'K' */
    {0x7F,0x40,0x40,0x40,0x40}, /* 'L' */
    {0x7F,0x02,0x0C,0x02,0x7F}, /* 'M' */
    {0x7F,0x04,0x08,0x10,0x7F}, /* 'N' */
    {0x3E,0x41,0x41,0x41,0x3E}, /* 'O' */
    {0x7F,0x09,0x09,0x09,0x06}, /* 'P' */
    {0x3E,0x41,0x51,0x21,0x5E}, /* 'Q' */
    {0x7F,0x09,0x19,0x29,0x46}, /* 'R' */
    {0x46,0x49,0x49,0x49,0x31}, /* 'S' */
    {0x01,0x01,0x7F,0x01,0x01}, /* 'T' */
    {0x3F,0x40,0x40,0x40,0x3F}, /* 'U' */
    {0x1F,0x20,0x40,0x20,0x1F}, /* 'V' */
    {0x3F,0x40,0x38,0x40,0x3F}, /* 'W' */
    {0x63,0x14,0x08,0x14,0x63}, /* 'X' */
    {0x07,0x08,0x70,0x08,0x07}, /* 'Y' */
    {0x61,0x51,0x49,0x45,0x43}  /* 'Z' */
};

static void oled_delay_cycles(volatile uint32_t cycles)
{
    while (cycles > 0UL) {
        cycles--;
    }
}

static void spi3_write_byte(uint8_t byte)
{
    while (!LL_SPI_IsActiveFlag_TXE(SPI3)) {
        /* wait */
    }
    LL_SPI_TransmitData8(SPI3, byte);
    while (LL_SPI_IsActiveFlag_BSY(SPI3)) {
        /* wait */
    }
}

static void oled_write_cmd(uint8_t cmd)
{
    LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_9);  /* DC = 0 (Command) */
    LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_15); /* CS = 0 */
    spi3_write_byte(cmd);
    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_15);   /* CS = 1 */
}

static void oled_write_data(const uint8_t *buf, size_t len)
{
    LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_9);    /* DC = 1 (Data) */
    LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_15); /* CS = 0 */
    for (size_t i = 0U; i < len; i++) {
        spi3_write_byte(buf[i]);
    }
    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_15);   /* CS = 1 */
}

static void oled_draw_str(uint8_t page, uint8_t col, const char *str)
{
    if ((page >= OLED_PAGES) || (str == NULL)) {
        return;
    }

    uint8_t x = col;
    while ((*str != '\0') && ((uint16_t)x + 6U <= OLED_WIDTH)) {
        char ch = *str++;
        if ((ch >= 'a') && (ch <= 'z')) {
            ch = (char)(ch - ('a' - 'A'));
        }
        const uint8_t idx = ((ch >= ' ') && (ch <= 'Z')) ? (uint8_t)(ch - ' ') : (uint8_t)0U;
        for (uint8_t c = 0U; c < 5U; c++) {
            s_framebuffer[(size_t)page * OLED_WIDTH + x + c] = s_font5x7[idx][c];
        }
        s_framebuffer[(size_t)page * OLED_WIDTH + x + 5U] = 0x00U;
        x = (uint8_t)(x + 6U);
    }
}

void OLED_Init(void)
{
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA | LL_AHB2_GRP1_PERIPH_GPIOC);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_SPI3);

    /* PA15 (CS), PA10 (RST) */
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_15, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_10, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_15 | LL_GPIO_PIN_10, LL_GPIO_SPEED_FREQ_HIGH);
    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_15 | LL_GPIO_PIN_10);

    /* PC9 (DC) */
    LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_9, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinSpeed(GPIOC, LL_GPIO_PIN_9, LL_GPIO_SPEED_FREQ_HIGH);

    /* PC10 (SPI3_SCK AF6), PC12 (SPI3_MOSI AF6) */
    LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_10, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_12, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_8_15(GPIOC, LL_GPIO_PIN_10, LL_GPIO_AF_6);
    LL_GPIO_SetAFPin_8_15(GPIOC, LL_GPIO_PIN_12, LL_GPIO_AF_6);
    LL_GPIO_SetPinSpeed(GPIOC, LL_GPIO_PIN_10 | LL_GPIO_PIN_12, LL_GPIO_SPEED_FREQ_VERY_HIGH);

    LL_SPI_Disable(SPI3);
    LL_SPI_SetMode(SPI3, LL_SPI_MODE_MASTER);
    LL_SPI_SetTransferDirection(SPI3, LL_SPI_HALF_DUPLEX_TX);
    LL_SPI_SetDataWidth(SPI3, LL_SPI_DATAWIDTH_8BIT);
    LL_SPI_SetClockPolarity(SPI3, LL_SPI_POLARITY_LOW);
    LL_SPI_SetClockPhase(SPI3, LL_SPI_PHASE_1EDGE);
    LL_SPI_SetNSSMode(SPI3, LL_SPI_NSS_SOFT);
    LL_SPI_SetBaudRatePrescaler(SPI3, LL_SPI_BAUDRATEPRESCALER_DIV32);
    LL_SPI_SetTransferBitOrder(SPI3, LL_SPI_MSB_FIRST);
    LL_SPI_Enable(SPI3);

    /* Hardware reset pulse on PA10 */
    LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_10);
    oled_delay_cycles(40000UL);
    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_10);
    oled_delay_cycles(40000UL);

    /* SSD1306 init sequence (Page Addressing Mode + Upright Orientation) */
    static const uint8_t init_cmds[] = {
        SSD1306_CMD_DISPLAY_OFF,
        SSD1306_CMD_SET_DISPLAY_CLOCK,      SSD1306_DISP_CLK_DEFAULT,
        SSD1306_CMD_SET_MULTIPLEX_RATIO,    OLED_MUX_RATIO,
        SSD1306_CMD_SET_DISPLAY_OFFSET,     SSD1306_DISP_OFFSET_ZERO,
        SSD1306_CMD_SET_START_LINE,
        SSD1306_CMD_CHARGE_PUMP,            SSD1306_CHARGE_PUMP_ENABLE,
        SSD1306_CMD_SET_MEMORY_MODE,        SSD1306_ADDR_MODE_PAGE,
#if (OLED_ROTATE_180 != 0U)
        SSD1306_CMD_SEG_REMAP_INV,          SSD1306_CMD_COM_SCAN_DEC,
#else
        SSD1306_CMD_SEG_REMAP_NORMAL,       SSD1306_CMD_COM_SCAN_INC,
#endif
        SSD1306_CMD_SET_COM_PINS,           OLED_COM_PINS_CFG,
        SSD1306_CMD_SET_CONTRAST,           SSD1306_CONTRAST_DEFAULT,
        SSD1306_CMD_SET_PRECHARGE,          SSD1306_PRECHARGE_INTERNAL,
        SSD1306_CMD_SET_VCOMH_DESELECT,     SSD1306_VCOMH_DEFAULT,
        SSD1306_CMD_DISPLAY_ALL_ON_RESUME,
        SSD1306_CMD_NORMAL_DISPLAY,
        SSD1306_CMD_DISPLAY_ON
    };
    for (size_t i = 0U; i < sizeof(init_cmds); i++) {
        oled_write_cmd(init_cmds[i]);
    }

    OLED_Clear();
    /* Clear all 8 GDDRAM pages (0..7) in case IC powers on with random RAM */
    for (uint8_t page = 0U; page < OLED_GDDRAM_PAGES; page++) {
        oled_write_cmd(SSD1306_CMD_PAGE_ADDR(page));
        oled_write_cmd(SSD1306_CMD_COL_LOW(OLED_COL_OFFSET));
        oled_write_cmd(SSD1306_CMD_COL_HIGH(OLED_COL_OFFSET));
        oled_write_data(&s_framebuffer[0], OLED_WIDTH);
    }
}

/* 24x32 px (4 pages x 24 cols) Servo Stator/Rotor Emblem for SSD1306 Boot Splash */
static const uint8_t s_servo_logo_24x32[4][24] = {
    {
        0x00,0xE0,0xF8,0x1C,0x0E,0x06,0x83,0xC3,0xE3,0xE3,0xE3,0xE3,
        0xE3,0xE3,0xE3,0xE3,0xC3,0x83,0x06,0x0E,0x1C,0xF8,0xE0,0x00
    },
    {
        0xFE,0xFF,0x07,0x00,0x78,0xFE,0xFF,0x87,0x03,0x39,0x7D,0x7D,
        0x7D,0x7D,0x39,0x03,0x87,0xFF,0xFE,0x78,0x00,0x07,0xFF,0xFE
    },
    {
        0x7F,0xFF,0xE0,0x00,0x1E,0x7F,0xFF,0xE1,0xC0,0x9C,0xBE,0xBE,
        0xBE,0xBE,0x9C,0xC0,0xE1,0xFF,0x7F,0x1E,0x00,0xE0,0xFF,0x7F
    },
    {
        0x00,0x07,0x1F,0x38,0x70,0x60,0xC1,0xC3,0xC7,0xC7,0xC7,0xC7,
        0xC7,0xC7,0xC7,0xC7,0xC3,0xC1,0x60,0x70,0x38,0x1F,0x07,0x00
    }
};

void OLED_Clear(void)
{
    memset(s_framebuffer, 0, sizeof(s_framebuffer));
}

void OLED_DrawBootSplash(uint32_t reset_cause)
{
    char line[20];
    OLED_Clear();

    for (uint8_t page = 0U; page < OLED_PAGES; page++) {
        memcpy(&s_framebuffer[(size_t)page * OLED_WIDTH], s_servo_logo_24x32[page], 24U);
    }

    oled_draw_str(0U, 28U, "G474 SERVOBOOT");
    oled_draw_str(1U, 28U, "TMC4671+TMC6200");
    oled_draw_str(2U, 28U, "PE2:BRK PB7:STO");
    (void)snprintf(line, sizeof(line), "V2.6 RST:%04X", (unsigned int)((reset_cause >> 16U) & 0xFFFFUL));
    oled_draw_str(3U, 28U, line);

    OLED_Flush();
}

void OLED_DrawBootStatus(SlotId_t active_slot, IapStage_t stage, uint8_t progress_pct, uint32_t baud_bps)
{
    char line[24];
    OLED_Clear();

    oled_draw_str(0U, 0U, "G474 SERVOBOOT V2.6");

    const char slot_ch = (active_slot == SLOT_ID_A) ? 'A' : ((active_slot == SLOT_ID_B) ? 'B' : '-');
    (void)snprintf(line, sizeof(line), "SLOT:%c  STAGE:%02X", slot_ch, (unsigned int)stage);
    oled_draw_str(1U, 0U, line);

    (void)snprintf(line, sizeof(line), "RS485:%lu BPS", (unsigned long)baud_bps);
    oled_draw_str(2U, 0U, line);

    /* Progress bar on page 3 (bottom 8px row) */
    const uint8_t clamped = (progress_pct > 100U) ? 100U : progress_pct;
    const uint8_t fill_w  = (uint8_t)(((uint16_t)clamped * 124U) / 100U);
    s_framebuffer[3U * OLED_WIDTH + 0U] = 0x7EU;
    s_framebuffer[3U * OLED_WIDTH + 127U] = 0x7EU;
    for (uint8_t x = 1U; x < 127U; x++) {
        uint8_t val = 0x42U;
        if ((x >= 2U) && (x < (uint8_t)(2U + fill_w))) {
            val |= 0x3CU;
        }
        s_framebuffer[3U * OLED_WIDTH + x] = val;
    }

    OLED_Flush();
}

void OLED_SetAllPixelsOn(uint8_t enable)
{
    oled_write_cmd((enable != 0U) ? SSD1306_CMD_DISPLAY_ALL_ON : SSD1306_CMD_DISPLAY_ALL_ON_RESUME);
}

void OLED_DrawSelfTestPattern(void)
{
    char mode_line[20];
    OLED_Clear();

    /* Corner markers verify upright orientation (TL/TR top, BL/BR bottom) */
    oled_draw_str(0U, 3U, "TL");
    oled_draw_str(0U, 37U, "OLED TEST");
    oled_draw_str(0U, 113U, "TR");

    (void)snprintf(mode_line, sizeof(mode_line), "MODE:%u 128X32", (unsigned int)OLED_PANEL_MODE);
    oled_draw_str(1U, 19U, mode_line);

    /* Alternating 0x55/0xAA stripe on Page 2 exposes Seq vs Alt COM defects */
    oled_draw_str(2U, 3U, "P2");
    for (uint8_t x = 20U; x < 108U; x++) {
        s_framebuffer[(2U * OLED_WIDTH) + x] = ((x & 1U) == 0U) ? 0x55U : 0xAAU;
    }
    oled_draw_str(2U, 113U, "OK");

    oled_draw_str(3U, 3U, "BL");
    oled_draw_str(3U, 28U, "BOTTOM CHECK");
    oled_draw_str(3U, 113U, "BR");

    /* Left & right 1px vertical bounds across all 4 logical pages */
    for (uint8_t page = 0U; page < OLED_PAGES; page++) {
        s_framebuffer[((size_t)page * OLED_WIDTH) + 0U] = 0xFFU;
        s_framebuffer[((size_t)page * OLED_WIDTH) + (OLED_WIDTH - 1U)] = 0xFFU;
    }

    /* Bottom 1px edge across entire width (font leaves bit 7 clear) */
    for (uint8_t x = 0U; x < OLED_WIDTH; x++) {
        s_framebuffer[(3U * OLED_WIDTH) + x] |= 0x80U;
    }

    /* Top 1px edge segments framing TL / OLED TEST / TR cleanly */
    for (uint8_t x = 1U; x < (OLED_WIDTH - 1U); x++) {
        if (((x <= 1U) || ((x >= 16U) && (x <= 35U)) || ((x >= 92U) && (x <= 111U)) || (x >= 126U))) {
            s_framebuffer[x] |= 0x01U;
        }
    }

    OLED_Flush();
}

#if (OLED_PANEL_MODE == OLED_PANEL_128X64_2X)
static uint8_t stretch_nibble(uint8_t nib)
{
    uint8_t out = 0U;
    for (uint8_t b = 0U; b < 4U; b++) {
        if ((nib & (uint8_t)(1U << b)) != 0U) {
            out |= (uint8_t)(3U << (b * 2U));
        }
    }
    return out;
}
#endif

static void oled_flush_page_row(uint8_t gddram_page, const uint8_t *row_data)
{
    oled_write_cmd(SSD1306_CMD_PAGE_ADDR(gddram_page));
    oled_write_cmd(SSD1306_CMD_COL_LOW(OLED_COL_OFFSET));
    oled_write_cmd(SSD1306_CMD_COL_HIGH(OLED_COL_OFFSET));
    oled_write_data(row_data, OLED_WIDTH);
}

void OLED_Flush(void)
{
#if (OLED_PANEL_MODE == OLED_PANEL_128X64_2X)
    uint8_t scaled_lo[OLED_WIDTH];
    uint8_t scaled_hi[OLED_WIDTH];
    for (uint8_t page = 0U; page < OLED_PAGES; page++) {
        const uint8_t *src = &s_framebuffer[(size_t)page * OLED_WIDTH];
        for (uint8_t x = 0U; x < OLED_WIDTH; x++) {
            scaled_lo[x] = stretch_nibble((uint8_t)(src[x] & 0x0FU));
            scaled_hi[x] = stretch_nibble((uint8_t)((src[x] >> 4U) & 0x0FU));
        }
        oled_flush_page_row((uint8_t)(page * 2U), scaled_lo);
        oled_flush_page_row((uint8_t)(page * 2U + 1U), scaled_hi);
    }
#elif (OLED_PANEL_MODE == OLED_PANEL_128X32_SPLIT_COM)
    /* COM0..15 = GDDRAM Pages 0..1, COM32..47 = GDDRAM Pages 4..5 */
    oled_flush_page_row(0U, &s_framebuffer[0U * OLED_WIDTH]);
    oled_flush_page_row(1U, &s_framebuffer[1U * OLED_WIDTH]);
    oled_flush_page_row(4U, &s_framebuffer[2U * OLED_WIDTH]);
    oled_flush_page_row(5U, &s_framebuffer[3U * OLED_WIDTH]);
#else
    for (uint8_t page = 0U; page < OLED_PAGES; page++) {
        oled_flush_page_row(page, &s_framebuffer[(size_t)page * OLED_WIDTH]);
    }
#endif
}
