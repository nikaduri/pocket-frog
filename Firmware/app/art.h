/*
 * Low-level drawing for the frog and the shows.
 *
 * Everything is made of simple shapes (ellipses, rings, capsules) plus a few small RLE
 * pictures, drawn straight into the Canvas buffer (byte x + (y/8)*128, bit y%8, same as
 * gfx.h). There are separate "inks" here because shading on a 1-bit screen (blush,
 * belly, smoke) needs dither patterns. All of it clips.
 */
#ifndef APP_ART_H
#define APP_ART_H

#include <stdint.h>
#include <stdbool.h>
#include "gfx.h"

typedef enum
{
  INK_BLACK = 0,   // clear pixels
  INK_WHITE,       // set pixels
  INK_INVERT,      // flip pixels
  INK_DARK50,      // clear every other pixel, looks grey on white
  INK_LIGHT50,     // set every other pixel, looks grey on black
  INK_LIGHT25,     // set 1 in 4, faint glow on black
  INK_DARK25,      // clear 1 in 4, soft shade on white
} Ink;

// Limit drawing to a clip box (inclusive), and keep out of a second box, until
// art_clip_reset().
void art_set_clip(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
void art_set_keepout(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
void art_clip_reset(void);
void art_px(Canvas *c, int16_t x, int16_t y, Ink ink);
void art_hspan(Canvas *c, int16_t x0, int16_t x1, int16_t y, Ink ink);
void art_fill_rect(Canvas *c, int16_t x, int16_t y, int16_t w, int16_t h, Ink ink);
// half-width of the ellipse at row dy from the centre, -1 if outside
int16_t art_ellipse_hw(int16_t rx, int16_t ry, int16_t dy);
void art_fill_ellipse(Canvas *c, int16_t cx, int16_t cy, int16_t rx, int16_t ry, Ink ink);
// outline of thickness t, on the inside of the edge
void art_ring_ellipse(Canvas *c, int16_t cx, int16_t cy, int16_t rx, int16_t ry, int16_t t, Ink ink);
void art_line(Canvas *c, int16_t x0, int16_t y0, int16_t x1, int16_t y1, Ink ink);
// line with round ends, radius r (r = 0 gives a 1 px line)
void art_capsule(Canvas *c, int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t r, Ink ink);
// 1 px quadratic curve from p0 to p2, pulled towards p1
void art_curve(Canvas *c, int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, Ink ink);
// little shapes for the effects, size 1..4
void art_heart(Canvas *c, int16_t cx, int16_t cy, int16_t size, Ink ink);
void art_star(Canvas *c, int16_t cx, int16_t cy, int16_t size, Ink ink);
// Crown with three points, three jewels and a black outline. (cx, base_y) is the bottom
// centre of the band, num/den scales it (25 x 16 at full size).
void art_crown(Canvas *c, int16_t cx, int16_t base_y, uint8_t num, uint8_t den);

// Big rounded digits for the age and the year. Each one is a 5x7 grid of `cell` px blobs
// with a black outline, otherwise you can't read them over the fireworks. Returns the
// width.
int16_t art_digits(Canvas *c, int16_t cx, int16_t cy, uint16_t value, int16_t cell, Ink ink);
int16_t art_digits_width(uint16_t value, int16_t cell);

// RLE pictures made by tools/img2c.py, format is in art.c
typedef struct
{
  uint8_t        w, h;
  const uint8_t *rle;     // 2 colours + transparent
} ArtPic;
void art_pic(Canvas *c, int16_t x, int16_t y, const ArtPic *p, bool flip_x);

// easing, 0..256 where 256 is 1.0
int32_t art_ease_out(int32_t t);        // slows down at the end
int32_t art_ease_in_out(int32_t t);
int32_t art_ease_back(int32_t t);       // overshoots a bit, then settles
// sine, phase 0..255, result -127..127
int16_t art_sin(uint8_t phase);
// hash for effects that are drawn from the time alone, same input gives the same picture
uint32_t art_hash(uint32_t x);

#endif // APP_ART_H
