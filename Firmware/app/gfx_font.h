/*
 * The Font struct, shared by gfx.c and the generated gfx_font.c. Everything else should
 * just use the FONT_* objects from gfx.h.
 *
 * Glyphs are stored by column, (height + 7) / 8 bytes each, with bit 0 as the top row of
 * its 8 rows (same order as the SSD1306). Width 0 means there's no such glyph and gfx
 * draws '?' instead.
 */
#ifndef APP_GFX_FONT_H
#define APP_GFX_FONT_H

#include "gfx.h"

struct Font
{
  uint8_t         height;    // rows per glyph
  uint8_t         first;     // first character code
  uint8_t         last;      // last character code
  uint8_t         spacing;   // blank columns after each glyph
  const uint8_t  *widths;    // columns per glyph, last - first + 1 of them
  const uint16_t *offsets;   // where each glyph starts in data
  const uint8_t  *data;
};

#endif // APP_GFX_FONT_H
