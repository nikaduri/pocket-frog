/**
 * @file    game.c
 * @brief   See game.h.
 *
 * The world uses the runner's own units: x in px of a 600 px wide view,
 * the frog's top y in px of a 150 px high one (ground 93), speeds in px per
 * 1/60 s step. Screen x = world x / 4; heights above ground / 3.
 */
#include "game.h"
#include "rng.h"
#include "config.h"
#include <string.h>

/* ------------------------------------------------------------ art */
/* w, h, then rows MSB first (1 = lit), padded to whole bytes. */
static const uint8_t k_run1[] = { 16, 15,
  0x00, 0x38, 0x00, 0x7C, 0x00, 0x5E, 0x00, 0xFE, 0x03, 0xFF, 0x0F, 0xC0, 0x1F, 0xFF, 0x37, 0xFE, 0x6F, 0xFC, 0x6F, 0xF8, 0x37, 0xF0, 0x1F, 0xF0, 0x1A, 0x60, 0x32, 0x20, 0x60, 0x30 };
static const uint8_t k_run2[] = { 16, 15,
  0x00, 0x38, 0x00, 0x7C, 0x00, 0x5E, 0x00, 0xFE, 0x03, 0xFF, 0x0F, 0xC0, 0x1F, 0xFF, 0x37, 0xFE, 0x6F, 0xFC, 0x6F, 0xF8, 0x37, 0xF0, 0x1F, 0xF0, 0x0E, 0x40, 0x0A, 0x60, 0x19, 0x30 };
static const uint8_t k_jump[] = { 16, 15,
  0x00, 0x38, 0x00, 0x7C, 0x00, 0x5E, 0x00, 0xFE, 0x03, 0xFF, 0x0F, 0xC0, 0x1F, 0xFF, 0x37, 0xFE, 0x6F, 0xFC, 0x6F, 0xF8, 0x37, 0xF0, 0x1F, 0xF0, 0x30, 0x60, 0x60, 0x30, 0xC0, 0x10 };
static const uint8_t k_dead[] = { 16, 15,
  0x00, 0x38, 0x00, 0x7C, 0x00, 0x2E, 0x00, 0xDE, 0x00, 0xAE, 0x0F, 0xC0, 0x1F, 0xFF, 0x37, 0xFE, 0x6F, 0xFC, 0x6F, 0xF8, 0x37, 0xF0, 0x1F, 0xF0, 0x1A, 0x60, 0x32, 0x20, 0x60, 0x30 };
static const uint8_t k_duck1[] = { 20, 8,
  0x00, 0x01, 0xC0, 0x00, 0x02, 0xE0, 0x03, 0xFF, 0xF0, 0x1F, 0xE0, 0x00, 0x37, 0xFF, 0xF0, 0x6F, 0xFF, 0xE0, 0x37, 0xFC, 0x00, 0x33, 0x18, 0x00 };
static const uint8_t k_duck2[] = { 20, 8,
  0x00, 0x01, 0xC0, 0x00, 0x02, 0xE0, 0x03, 0xFF, 0xF0, 0x1F, 0xE0, 0x00, 0x37, 0xFF, 0xF0, 0x6F, 0xFF, 0xE0, 0x37, 0xFC, 0x00, 0x19, 0x30, 0x00 };
static const uint8_t k_shroom[] = { 5, 11,
  0x70, 0xD8, 0xF8, 0xB8, 0xF8, 0x50, 0x50, 0x50, 0x50, 0x50, 0xF8 };
static const uint8_t k_cattail[] = { 6, 16,
  0xC0, 0xCC, 0xCC, 0xCC, 0xCC, 0x4C, 0x44, 0x44, 0x44, 0x48, 0xA8, 0xA8, 0x30, 0x20, 0x20, 0x20 };
static const uint8_t k_fly1[] = { 16, 6,
  0x39, 0xC0, 0x46, 0x20, 0x3D, 0xC0, 0x00, 0x18, 0xFF, 0xFD, 0x00, 0x18 };
static const uint8_t k_fly2[] = { 16, 6,
  0x00, 0x18, 0xFF, 0xFD, 0x00, 0x18, 0x3D, 0xC0, 0x46, 0x20, 0x39, 0xC0 };
static const uint8_t k_cloud[] = { 12, 4,
  0x0F, 0x00, 0x30, 0xC0, 0x40, 0x30, 0xFF, 0xF0 };
static const uint8_t k_sun[] = { 9, 9,
  0x22, 0x00, 0x1C, 0x00, 0x7F, 0x00, 0x3E, 0x00, 0xBE, 0x80, 0x3E, 0x00, 0x7F, 0x00, 0x1C, 0x00, 0x22, 0x00 };
static const uint8_t k_restart[] = { 11, 8,
  0x3E, 0x40, 0x41, 0xC0, 0x80, 0xC0, 0x81, 0xC0, 0x80, 0x00, 0x80, 0x20, 0x40, 0x40, 0x3F, 0x80 };

/* ------------------------------------------------------------ rules */
#define STEP_MS3      50U               /* one 1/60 s step, in ms * 3 */
#define GROUND_W      93                /* frog top on the ground, world px */
#define MAX_JUMP_W    30                /* world y where a jump is cut to DROP */
#define MIN_JUMP_W    (GROUND_W - 30)   /* a release before this height is ignored */
#define GRAVITY_Q8    154               /* 0.6 */
#define DROP_V_Q8     (-5 * 256)
#define JUMP_V0_Q8    (-10 * 256)
#define SPEED0_Q16    (6UL << 16)
#define SPEED_MAX_Q16 (13UL << 16)
#define ACCEL_Q16     66UL              /* 0.001 a step */

#define SCR_W         128
#define FEET_Y        61                /* lowest pixel row of anything on the ground */
#define GROUND_Y      62
#define BAND_Y        16                /* the blue part starts here */
#define FROG_X        10

enum { OBS_SHROOM = 0, OBS_CATTAIL, OBS_FLY, OBS_TYPES };

/* the runner's obstacle table: width (world px), min gap, speed above
 * which groups appear, min speed */
static const uint8_t k_obs_w[OBS_TYPES]       = { 17U, 25U, 46U };
static const uint8_t k_obs_gap[OBS_TYPES]     = { 120U, 120U, 150U };
static const uint8_t k_obs_multi[OBS_TYPES]   = { 4U, 7U, 255U };
static const uint8_t k_obs_min10[OBS_TYPES]   = { 0U, 0U, 85U };   /* min speed * 10 */
static const uint8_t k_fly_lift[3]            = { 0U, 8U, 17U };   /* 0, 25, 50 world px / 3 */

static int32_t speed_scr_q8(uint32_t speed_q16) { return (int32_t)(speed_q16 >> 10); }   /* x / 4 */

static const uint8_t *obs_sprite(const GameObstacle *o, uint32_t run_ms)
{
  if (o->type == OBS_SHROOM)  { return k_shroom; }
  if (o->type == OBS_CATTAIL) { return k_cattail; }
  return (((run_ms * 6U) / 1000U) & 1U) ? k_fly2 : k_fly1;
}

static int16_t obs_pitch(const GameObstacle *o) { return (int16_t)((o->type == OBS_FLY) ? 16 : 6); }
static int16_t obs_width(const GameObstacle *o)  { return (int16_t)(obs_pitch(o) * o->size); }

/* ------------------------------------------------------------ sprites */
static bool spr_px(const uint8_t *s, int16_t x, int16_t y)
{
  uint8_t w = s[0], h = s[1];
  if ((x < 0) || (y < 0) || (x >= (int16_t)w) || (y >= (int16_t)h)) { return false; }
  return (s[2U + (uint16_t)y * (uint16_t)((w + 7U) >> 3) + ((uint16_t)x >> 3)] & (0x80U >> ((uint16_t)x & 7U))) != 0U;
}

static void spr_draw(Canvas *c, const uint8_t *s, int16_t x, int16_t y, GfxColor col)
{
  for (int16_t j = 0; j < (int16_t)s[1]; j++)
  {
    for (int16_t i = 0; i < (int16_t)s[0]; i++)
    {
      if (spr_px(s, i, j)) { gfx_pixel(c, (int16_t)(x + i), (int16_t)(y + j), col); }
    }
  }
}

/* any lit pixel of a (at ax, ay) on a lit pixel of b */
static bool spr_hit(const uint8_t *a, int16_t ax, int16_t ay, const uint8_t *b, int16_t bx, int16_t by)
{
  int16_t x0 = (ax > bx) ? ax : bx, y0 = (ay > by) ? ay : by;
  int16_t x1 = (int16_t)(((ax + a[0]) < (bx + b[0])) ? (ax + a[0]) : (bx + b[0]));
  int16_t y1 = (int16_t)(((ay + a[1]) < (by + b[1])) ? (ay + a[1]) : (by + b[1]));
  for (int16_t y = y0; y < y1; y++)
  {
    for (int16_t x = x0; x < x1; x++)
    {
      if (spr_px(a, (int16_t)(x - ax), (int16_t)(y - ay)) && spr_px(b, (int16_t)(x - bx), (int16_t)(y - by))) { return true; }
    }
  }
  return false;
}

static const uint8_t *frog_sprite(const Game *g)
{
  if (g->state == GAME_OVER) { return k_dead; }
  if (g->ducking)            { return (((g->run_ms * 8U) / 1000U) & 1U) ? k_duck2 : k_duck1; }
  if (g->jumping || (g->state == GAME_READY)) { return k_jump; }
  return (((g->run_ms * 12U) / 1000U) & 1U) ? k_run2 : k_run1;
}

int16_t game_frog_bottom(const Game *g)
{
  int32_t up = ((int32_t)GROUND_W * 256 - g->y_q8 + 384) / 768;   /* world px / 3, rounded */
  return (int16_t)(FEET_Y - up);
}

bool game_frog_in_air(const Game *g) { return g->jumping; }

/* ------------------------------------------------------------ the run */
void game_init(Game *g, uint32_t best, uint32_t seed)
{
  memset(g, 0, sizeof(*g));
  g->rng = seed;
  g->best = (best > GAME_SCORE_MAX) ? 0U : best;
  g->hist[0] = g->hist[1] = 0xFFU;
  game_reset(g, 0U);
}

static void place_clouds(Game *g)
{
  for (uint8_t i = 0U; i < GAME_MAX_CLOUDS; i++)
  {
    g->cloud_x_q8[i] = (int32_t)(10U + i * 45U + rng_below(&g->rng, 20U)) << 8;
    g->cloud_y[i] = (uint8_t)(19U + rng_below(&g->rng, 12U));
  }
}

void game_reset(Game *g, uint32_t now_ms)
{
  uint32_t best = g->best, rng = g->rng;
  memset(g, 0, sizeof(*g));
  g->best = best;
  g->rng = rng;
  g->state = GAME_READY;
  g->last_ms = now_ms;
  g->y_q8 = GROUND_W * 256;
  g->speed_q16 = SPEED0_Q16;
  g->hist[0] = g->hist[1] = 0xFFU;
  g->next_ping = 100U;
  g->next_flip = 700U;
  place_clouds(g);
}

static void start_jump(Game *g)
{
  g->jumping = true;
  g->reached_min = false;
  g->speed_drop = false;
  g->vy_q8 = JUMP_V0_Q8 - (int32_t)((g->speed_q16 / 10U) >> 8);
  g->sfx = GAME_SFX_JUMP;
}

static void end_jump(Game *g)
{
  if (g->reached_min && (g->vy_q8 < DROP_V_Q8)) { g->vy_q8 = DROP_V_Q8; }
}

static void start_run(Game *g, uint32_t now_ms)
{
  game_reset(g, now_ms);
  g->state = GAME_PLAY;
  start_jump(g);
}

static void spawn(Game *g)
{
  GameObstacle *o;
  uint8_t t;
  uint32_t speed10 = (g->speed_q16 * 10U) >> 16;
  uint32_t width, min_gap, max_gap, gap;

  if (g->n_obs >= GAME_MAX_OBS) { return; }
  for (;;)
  {
    t = (uint8_t)rng_below(&g->rng, OBS_TYPES);
    if ((g->hist[0] == t) && (g->hist[1] == t)) { continue; }   /* no three in a row */
    if (speed10 < k_obs_min10[t]) { continue; }
    break;
  }
  o = &g->obs[g->n_obs++];
  memset(o, 0, sizeof(*o));
  o->type = t;
  o->size = (uint8_t)(1U + rng_below(&g->rng, 3U));
  if ((o->size > 1U) && (((uint32_t)k_obs_multi[t] << 16) > g->speed_q16)) { o->size = 1U; }
  o->x_q8 = SCR_W << 8;
  o->bottom = FEET_Y;
  if (t == OBS_FLY)
  {
    o->bottom = (uint8_t)(FEET_Y - k_fly_lift[rng_below(&g->rng, 3U)]);
    o->speed_adj = (int16_t)((rng_next(&g->rng) & 1U) ? 205 : -205);   /* +-0.8 */
  }
  /* gap = random(min, 1.5 min), min = width * speed + 0.6 * minGap */
  width = (uint32_t)k_obs_w[t] * o->size;
  min_gap = ((width * g->speed_q16 + 32768U) >> 16) + ((uint32_t)k_obs_gap[t] * 6U + 5U) / 10U;
  max_gap = (min_gap * 3U + 1U) / 2U;
  gap = min_gap + rng_below(&g->rng, max_gap - min_gap + 1U);
  o->gap_q8 = (int32_t)(gap * 64U);   /* / 4, in 1/256 px */
  g->hist[1] = g->hist[0];
  g->hist[0] = t;
}

static void crash(Game *g)
{
  g->state = GAME_OVER;
  g->over_ms = g->last_ms;
  g->jumping = false;
  g->ducking = false;
  g->sfx = GAME_SFX_HIT;
  if (g->score > g->best) { g->best = g->score; g->new_best = true; }
}

static bool collides(const Game *g)
{
  const uint8_t *f = frog_sprite(g);
  int16_t fy = (int16_t)(game_frog_bottom(g) - f[1] + 1);
  for (uint8_t i = 0U; i < g->n_obs; i++)
  {
    const GameObstacle *o = &g->obs[i];
    const uint8_t *s = obs_sprite(o, g->run_ms);
    int16_t ox = (int16_t)(o->x_q8 >> 8);
    int16_t oy = (int16_t)(o->bottom - s[1] + 1);
    if ((ox > FROG_X + (int16_t)f[0]) || (ox + obs_width(o) < FROG_X)) { continue; }
    for (uint8_t k = 0U; k < o->size; k++)
    {
      if (spr_hit(f, FROG_X, fy, s, (int16_t)(ox + k * obs_pitch(o)), oy)) { return true; }
    }
  }
  return false;
}

static void step(Game *g)
{
  int32_t dx = speed_scr_q8(g->speed_q16);

  /* the frog */
  if (g->jumping)
  {
    g->y_q8 += g->speed_drop ? (g->vy_q8 * 3) : g->vy_q8;
    g->vy_q8 += GRAVITY_Q8;
    if ((g->y_q8 < MIN_JUMP_W * 256) || g->speed_drop) { g->reached_min = true; }
    if ((g->y_q8 < MAX_JUMP_W * 256) || g->speed_drop) { end_jump(g); }
    if (g->y_q8 > GROUND_W * 256)
    {
      g->y_q8 = GROUND_W * 256;
      g->vy_q8 = 0;
      g->jumping = false;
      g->speed_drop = false;
      g->ducking = g->duck_down;
    }
  }

  /* obstacles, after the clear time */
  for (uint8_t i = 0U; i < g->n_obs; i++)
  {
    GameObstacle *o = &g->obs[i];
    o->x_q8 -= (o->type == OBS_FLY) ? speed_scr_q8((uint32_t)((int32_t)g->speed_q16 + o->speed_adj * 256)) : dx;
  }
  while ((g->n_obs > 0U) && ((g->obs[0].x_q8 >> 8) + obs_width(&g->obs[0]) < 0))
  {
    memmove(&g->obs[0], &g->obs[1], sizeof(g->obs[0]) * (GAME_MAX_OBS - 1U));
    g->n_obs--;
  }
  if (g->run_ms > GAME_CLEAR_MS)
  {
    if (g->n_obs == 0U) { spawn(g); }
    else
    {
      GameObstacle *last = &g->obs[g->n_obs - 1U];
      if (!last->followed && (last->x_q8 + ((int32_t)obs_width(last) << 8) + last->gap_q8 < (SCR_W << 8)))
      {
        last->followed = true;
        spawn(g);
      }
    }
  }

  /* the scenery */
  g->ground_q8 += dx;
  for (uint8_t i = 0U; i < GAME_MAX_CLOUDS; i++)
  {
    g->cloud_x_q8[i] -= dx / 12;
    if (g->cloud_x_q8[i] < (-14 * 256))
    {
      int32_t right = 0;
      for (uint8_t k = 0U; k < GAME_MAX_CLOUDS; k++) { if (g->cloud_x_q8[k] > right) { right = g->cloud_x_q8[k]; } }
      g->cloud_x_q8[i] = ((right >> 8) < SCR_W) ? (SCR_W << 8) : right;
      g->cloud_x_q8[i] += (int32_t)(20U + rng_below(&g->rng, 60U)) << 8;
      g->cloud_y[i] = (uint8_t)(19U + rng_below(&g->rng, 12U));
    }
  }

  if ((g->run_ms > GAME_CLEAR_MS) && collides(g)) { crash(g); return; }

  /* distance, speed, score */
  g->dist_q8 += g->speed_q16 >> 8;
  if (g->speed_q16 < SPEED_MAX_Q16) { g->speed_q16 += ACCEL_Q16; }
  g->score = ((g->dist_q8 >> 8) + 20U) / 40U;
  if (g->score > GAME_SCORE_MAX) { g->score = GAME_SCORE_MAX; }
  if (g->score >= g->next_ping)
  {
    g->flash_score = g->next_ping;
    g->flash_ms = g->run_ms | 1U;
    g->next_ping += 100U;
    if (g->sfx == GAME_SFX_NONE) { g->sfx = GAME_SFX_SCORE; }
  }
  if (g->score >= g->next_flip)
  {
    g->flip_ms = g->run_ms | 1U;
    g->next_flip += 700U;
  }
  if ((g->flip_ms != 0U) && ((g->run_ms - g->flip_ms) >= GAME_FLIP_MS)) { g->flip_ms = 0U; }
}

void game_input(Game *g, bool jump_down, bool duck_down, uint32_t now_ms)
{
  bool jump_edge = jump_down && !g->jump_prev, jump_up = !jump_down && g->jump_prev;
  bool duck_edge = duck_down && !g->duck_prev, duck_up = !duck_down && g->duck_prev;

  switch (g->state)
  {
    case GAME_READY:
      if (jump_edge) { start_run(g, now_ms); }
      break;
    case GAME_OVER:
      if (jump_edge && ((uint32_t)(now_ms - g->over_ms) >= GAME_RESTART_MS)) { start_run(g, now_ms); }
      break;
    default:
      if (jump_edge && !g->jumping && !g->ducking) { start_jump(g); }
      if (jump_up && g->jumping) { end_jump(g); }
      if (duck_edge)
      {
        if (g->jumping) { g->speed_drop = true; g->vy_q8 = 256; }
        else            { g->ducking = true; }
      }
      if (duck_up) { g->speed_drop = false; g->ducking = false; }
      break;
  }
  g->jump_prev = jump_down;
  g->duck_prev = duck_down;
  g->jump_down = jump_down;
  g->duck_down = duck_down;
}

void game_update(Game *g, uint32_t now_ms)
{
  uint32_t dt = now_ms - g->last_ms;
  if (g->state != GAME_PLAY) { g->last_ms = now_ms; return; }
  if (dt > 100U) { dt = 100U; }   /* a stall (flash write) is not a teleport */
  g->last_ms = now_ms;
  g->run_ms += dt;
  g->acc = (uint16_t)(g->acc + dt * 3U);
  while ((g->acc >= STEP_MS3) && (g->state == GAME_PLAY))
  {
    g->acc = (uint16_t)(g->acc - STEP_MS3);
    step(g);
  }
}

GameState game_state(const Game *g) { return g->state; }
uint32_t  game_score(const Game *g) { return g->score; }
uint32_t  game_best(const Game *g)  { return g->best; }

GameSfx game_take_sfx(Game *g)
{
  GameSfx s = (GameSfx)g->sfx;
  g->sfx = GAME_SFX_NONE;
  return s;
}

bool game_take_new_best(Game *g)
{
  bool b = g->new_best;
  g->new_best = false;
  return b;
}

/* ------------------------------------------------------------ drawing */
static void put5(char *p, uint32_t v)
{
  for (int8_t i = 4; i >= 0; i--) { p[i] = (char)('0' + (v % 10U)); v /= 10U; }
  p[5] = '\0';
}

static void draw_scores(const Game *g, Canvas *c)
{
  char buf[16];
  int16_t x = SCR_W;
  bool show = true;
  uint32_t v = g->score;

  if (g->state == GAME_READY)
  {
    (void)gfx_text(c, 0, 2, &FONT_MEDIUM, "Frog Run", GFX_WHITE);
  }
  else
  {
    if ((g->state == GAME_PLAY) && (g->flash_ms != 0U) && ((g->run_ms - g->flash_ms) < 1500U))
    {
      v = g->flash_score;
      show = (((g->run_ms - g->flash_ms) / 250U) & 1U) == 0U;   /* 3 blinks */
    }
    put5(buf, v);
    x = (int16_t)(SCR_W - gfx_text_width(&FONT_SMALL, buf));
    if (show) { (void)gfx_text(c, x, 5, &FONT_SMALL, buf, GFX_WHITE); }
  }
  if (g->best > 0U)
  {
    buf[0] = 'H'; buf[1] = 'I'; buf[2] = ' ';
    put5(&buf[3], g->best);
    x = (int16_t)(x - 8 - gfx_text_width(&FONT_SMALL, buf));
    (void)gfx_text(c, x, 5, &FONT_SMALL, buf, GFX_WHITE);
  }
}

static uint32_t hash32(uint32_t v)
{
  v ^= v >> 15; v *= 0x2C1B3C6DUL; v ^= v >> 12; v *= 0x297A2D39UL; v ^= v >> 15;
  return v;
}

static void draw_ground(const Game *g, Canvas *c)
{
  int32_t off = g->ground_q8 >> 8;
  gfx_hline(c, 0, GROUND_Y, SCR_W, GFX_WHITE);
  for (int16_t x = 0; x < SCR_W; x++)
  {
    uint32_t h = hash32((uint32_t)(off + x));
    if ((h % 23U) == 0U) { gfx_pixel(c, x, GROUND_Y - 1, GFX_WHITE); gfx_pixel(c, (int16_t)(x + 1), GROUND_Y - 1, GFX_WHITE); }
    if ((h % 5U) == 1U)  { gfx_pixel(c, x, GROUND_Y + 1 + (int16_t)((h >> 8) & 1U), GFX_WHITE); }
  }
}

static void spaced(Canvas *c, int16_t y, const char *s)
{
  int16_t n = (int16_t)strlen(s), x = (int16_t)(64 - (n * 8 - 2) / 2);
  char ch[2] = { 0, 0 };
  for (int16_t i = 0; i < n; i++)
  {
    ch[0] = s[i];
    (void)gfx_text(c, (int16_t)(x + i * 8), y, &FONT_SMALL, ch, GFX_WHITE);
  }
}

void game_draw(const Game *g, Canvas *c, uint32_t now_ms)
{
  const uint8_t *f = frog_sprite(g);
  (void)now_ms;

  draw_scores(g, c);

  for (uint8_t i = 0U; (i < GAME_MAX_CLOUDS) && (g->state != GAME_READY); i++)
  {
    spr_draw(c, k_cloud, (int16_t)(g->cloud_x_q8[i] >> 8), g->cloud_y[i], GFX_WHITE);
  }
  if (g->flip_ms != 0U) { spr_draw(c, k_sun, 112, 19, GFX_WHITE); }
  draw_ground(g, c);
  for (uint8_t i = 0U; i < g->n_obs; i++)
  {
    const GameObstacle *o = &g->obs[i];
    const uint8_t *s = obs_sprite(o, g->run_ms);
    for (uint8_t k = 0U; k < o->size; k++)
    {
      spr_draw(c, s, (int16_t)((o->x_q8 >> 8) + k * obs_pitch(o)), (int16_t)(o->bottom - s[1] + 1), GFX_WHITE);
    }
  }
  spr_draw(c, f, FROG_X, (int16_t)(game_frog_bottom(g) - f[1] + 1), GFX_WHITE);

  if (g->state == GAME_READY)
  {
    /* each move next to its button */
    const char *l = CFG_BTN1_IS_LEFT ? "duck" : "jump", *r = CFG_BTN1_IS_LEFT ? "jump" : "duck";
    gfx_fill_circle(c, 1, 33, 1, GFX_WHITE);
    (void)gfx_text(c, 5, 30, &FONT_SMALL, l, GFX_WHITE);
    gfx_fill_circle(c, 126, 33, 1, GFX_WHITE);
    (void)gfx_text(c, (int16_t)(122 - gfx_text_width(&FONT_SMALL, r)), 30, &FONT_SMALL, r, GFX_WHITE);
    (void)gfx_text_center(c, 64, 20, &FONT_SMALL, "jump to start", GFX_WHITE);
  }
  else if (g->state == GAME_OVER)
  {
    gfx_fill_rect(c, 24, 22, 80, 23, GFX_BLACK);
    spaced(c, 24, "GAME OVER");
    spr_draw(c, k_restart, 59, 35, GFX_WHITE);
  }
  if (g->flip_ms != 0U) { gfx_fill_rect(c, 0, BAND_Y, SCR_W, (int16_t)(64 - BAND_Y), GFX_INVERT); }
}

void game_draw_icon(Canvas *c, int16_t cx, int16_t cy, GfxColor col)
{
  spr_draw(c, k_jump, (int16_t)(cx - 8), (int16_t)(cy - 8), col);
  gfx_hline(c, (int16_t)(cx - 10), (int16_t)(cy + 9), 20, col);
}
