/*
 * SSD1306 128x64 OLED (Oled1, top board) on 4-wire SPI1.
 *
 * It's TX only, so there's no way to detect the panel, you have to look at it. MOSI=PA7,
 * SCK=PB3, D/C#=PB4, CS#=PB5, through CON2 on both boards. BS0..BS2 are tied to GND for
 * 4-wire SPI. RES# comes from an RC (R2/C3/D1) at power-up, not from the MCU. VDD/VBAT
 * come from VDD_SW (PA4), so it has to be on and stable before Init. Uses the internal
 * charge pump (C6/C7 on C1P/C1N, C2P/C2N).
 *
 * This assumes a 128x64 panel. The same 30-pin footprint is also used for 128x32, change
 * SSD1306_HEIGHT if you have one of those.
 */
#ifndef SSD1306_H
#define SSD1306_H

#include <stdint.h>
#include <stdbool.h>

#define SSD1306_WIDTH   128U
#define SSD1306_HEIGHT  64U
#define SSD1306_COLS    (SSD1306_WIDTH / 6U)   // 21 text columns
#define SSD1306_ROWS    (SSD1306_HEIGHT / 8U)  // 8 text rows

void SSD1306_Init(void);
// sends a whole 1 KB frame (page layout) from your own buffer
void SSD1306_Flush(const uint8_t *buf);
// sends the driver's own buffer, the one the bring-up helpers below draw into
void SSD1306_Update(void);
void SSD1306_DisplayOn(bool on);
void SSD1306_SetContrast(uint8_t c);
void SSD1306_Invert(bool inv);

void SSD1306_Clear(void);
void SSD1306_Fill(uint8_t pattern);
void SSD1306_Checkerboard(uint8_t cell);
void SSD1306_DrawPixel(uint8_t x, uint8_t y, bool on);
void SSD1306_DrawRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
// text at a character cell (col 0..20, row 0..7), returns the next column
uint8_t SSD1306_Print(uint8_t col, uint8_t row, const char *s);
void SSD1306_PrintRowf(uint8_t row, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
// text at double size, position in pixels
void SSD1306_PrintBig(uint8_t x, uint8_t y, const char *s);

#endif // SSD1306_H
