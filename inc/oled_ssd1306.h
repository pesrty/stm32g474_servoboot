#ifndef OLED_SSD1306_H
#define OLED_SSD1306_H

#include <stdint.h>
#include "boot_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * OLED Diagnostic Self-Test Switch:
 *   0U = Normal Bootloader splash & status display (Production default)
 *   1U = Power-on OLED verification mode:
 *        1) Forces all pixels ON (0xA5) for 300ms to check power/pump/rows
 *        2) Draws 128x32 perimeter frame, TL/TR/BL/BR corner orientation tags,
 *           active OLED_PANEL_MODE index, and checkerboard pattern across
 *           Pages 0..3, holding on screen (without jumping to App)
 */
#ifndef OLED_DISPLAY_SELF_TEST
#define OLED_DISPLAY_SELF_TEST  0U
#endif

void OLED_Init(void);
void OLED_Clear(void);
void OLED_SetAllPixelsOn(uint8_t enable);
void OLED_DrawSelfTestPattern(void);
void OLED_DrawBootSplash(uint32_t reset_cause);
void OLED_DrawBootStatus(SlotId_t active_slot, IapStage_t stage, uint8_t progress_pct, uint32_t baud_bps);
void OLED_Flush(void);

#ifdef __cplusplus
}
#endif

#endif /* OLED_SSD1306_H */
