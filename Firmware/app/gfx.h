/*
 * Drawing into the 128x64 1-bit frame buffer. No hardware here, DisplayPort sends the
 * buffer to the SSD1306.
 *
 * The buffer has the same layout as the SSD1306 pages: byte x + (y/8)*128, bit y%8.
 * Coordinates are signed and everything clips, so things can slide in from off-screen.
 * Fonts should stay under 3 KB of flash.
 */
#ifndef APP_GFX_H
#define APP_GFX_H

#include <stdint.h>
#include <stdbool.h>
#include "config.h"

#define GFX_W        CFG_SCREEN_W
#define GFX_H        CFG_SCREEN_H
#define GFX_BUF_SIZE (GFX_W * GFX_H / 8)

typedef enum
{
  GFX_BLACK = 0,
  GFX_WHITE,
  GFX_INVERT,
} GfxColor;

typedef struct
{
  uint8_t *buf;        // GFX_BUF_SIZE bytes
} Canvas;

/* 1-bit image, row by row, MSB first, each row padded to whole bytes. The mask is
 * optional and has the same layout: 1 draws the pixel, 0 is transparent. Set GFX_BMP_RLE
 * in flags if data and mask are compressed.
 *
 * RLE takes that byte stream, ((w + 7) / 8) * h bytes, and cuts it into packets starting
 * with a header byte n:
 *   n & 0x80:  one byte follows, repeat it (n & 0x7F) + 1 times (1..128)
 *   else:      n + 1 plain bytes follow (1..128)
 * data and mask are packed separately. The encoder is tools/gfx_rle.py. */
#define GFX_BMP_RLE 0x01U
typedef struct
{
  uint8_t        w, h;
  uint8_t        flags;
  const uint8_t *data;
  const uint8_t *mask;
} Bitmap;

typedef struct Font Font;     // defined in gfx_font.c
extern const Font FONT_SMALL;     // 5x7, for the status bar and hints
extern const Font FONT_MEDIUM;    // rounded, about 8x12, for menu titles
extern const Font FONT_DIGITS;    // about 16x24, digits only: age, year, percent

void    gfx_init(Canvas *c, uint8_t *buf);
void    gfx_clear(Canvas *c);
void    gfx_pixel(Canvas *c, int16_t x, int16_t y, GfxColor col);
bool    gfx_get(const Canvas *c, int16_t x, int16_t y);
void    gfx_hline(Canvas *c, int16_t x, int16_t y, int16_t w, GfxColor col);
void    gfx_vline(Canvas *c, int16_t x, int16_t y, int16_t h, GfxColor col);
void    gfx_line(Canvas *c, int16_t x0, int16_t y0, int16_t x1, int16_t y1, GfxColor col);
void    gfx_rect(Canvas *c, int16_t x, int16_t y, int16_t w, int16_t h, GfxColor col);
void    gfx_fill_rect(Canvas *c, int16_t x, int16_t y, int16_t w, int16_t h, GfxColor col);
void    gfx_round_rect(Canvas *c, int16_t x, int16_t y, int16_t w, int16_t h, uint8_t r, GfxColor col);
void    gfx_fill_round_rect(Canvas *c, int16_t x, int16_t y, int16_t w, int16_t h, uint8_t r, GfxColor col);
void    gfx_circle(Canvas *c, int16_t cx, int16_t cy, uint8_t r, GfxColor col);
void    gfx_fill_circle(Canvas *c, int16_t cx, int16_t cy, uint8_t r, GfxColor col);
// Draws the set pixels in `col`. With a mask, clear pixels inside the mask get the
// opposite colour. flip_x mirrors it (frog looking left or right).
void    gfx_bitmap(Canvas *c, int16_t x, int16_t y, const Bitmap *b, GfxColor col, bool flip_x);
// returns the advance width in px
int16_t gfx_text(Canvas *c, int16_t x, int16_t y, const Font *f, const char *s, GfxColor col);
int16_t gfx_text_width(const Font *f, const char *s);
uint8_t gfx_font_height(const Font *f);

// what we need from the panel, the real one is app/hw/hw_display.c
typedef struct
{
  void *ctx;
  void (*power)(void *ctx, bool on);              // VDD_SW has to be on already
  void (*flush)(void *ctx, const uint8_t *buf);   // whole frame
  void (*contrast)(void *ctx, uint8_t level);     // 0..255, for fades
} DisplayPort;

// panel contrast for a brightness setting, 0 = Low .. 2 = High
uint8_t gfx_contrast_for(uint8_t brightness);

// extras

// text centred on cx, returns the left x it ended up at
int16_t gfx_text_center(Canvas *c, int16_t cx, int16_t y, const Font *f, const char *s, GfxColor col);
// Fades rows y0..y0+h-1 with a Bayer pattern: 16 keeps every pixel, 0 clears them all.
// Looks smooth enough for a 1-bit panel.
void    gfx_fade(Canvas *c, int16_t y0, int16_t h, uint8_t level);
// smoothstep of t in 0..dur, gives 0..256 (256 once t >= dur)
uint16_t gfx_ease(uint32_t t, uint32_t dur);
// Unpacks one RLE stream into out, returns the bytes written (never more than out_len).
// For the tests and tools.
uint16_t gfx_rle_decode(const uint8_t *rle, uint8_t *out, uint16_t out_len);

#endif // APP_GFX_H
