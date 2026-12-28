/*
 * DisplayPort on top of the SSD1306 driver. The Canvas buffer already has the SSD1306
 * page layout, so it's sent as is and we only need one 1 KB frame buffer.
 */
#include "hw.h"
#include "ssd1306.h"

static void power(void *ctx, bool on)
{
  (void)ctx;
  if (on) { SSD1306_Init(); } else { SSD1306_DisplayOn(false); }
}

static void flush(void *ctx, const uint8_t *buf) { (void)ctx; SSD1306_Flush(buf); }

static void contrast(void *ctx, uint8_t level) { (void)ctx; SSD1306_SetContrast(level); }

static const DisplayPort s_port = { 0, power, flush, contrast };

const DisplayPort *hw_display_port(void) { return &s_port; }
