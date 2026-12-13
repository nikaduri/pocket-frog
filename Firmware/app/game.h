/**
 * @file    game.h
 * @brief   Frog Run: an endless runner that plays like the browser's
 *          offline runner game, with the frog and its own pond world.
 *
 * Owner: frog and shows workstream. Pure logic (host-testable).
 *
 * The rules are the runner's own, simulated at 60 steps a second in its
 * 600 x 150 world: start speed 6, +0.001 a step up to 13, gravity 0.6, a
 * jump of -10 - speed/10 that a short press cuts at -5, a fast drop when
 * ducking in the air, obstacle gaps of width*speed + 0.6*minGap (times up
 * to 1.5), groups of up to three once fast enough, flyers from speed 8.5,
 * three clear seconds at the start, score = distance * 0.025, a flash and a
 * ping every 100, a 12 s colour flip every 700, restart 0.75 s after a
 * crash. The world is drawn at 128 x 48, x / 4 and heights / 3: the
 * screen shows 0.85 of the PC's view ahead, and the frog, the obstacles
 * and the jumps keep about their proportions.
 *
 * Art is original: a frog that runs, jumps and ducks, toadstools, cattails
 * and dragonflies. Controls are raw button levels (game_input every frame):
 * BTN2 jumps (hold for higher), BTN1 ducks (and drops fast in the air).
 */
#ifndef APP_GAME_H
#define APP_GAME_H

#include <stdint.h>
#include <stdbool.h>
#include "gfx.h"

#define GAME_MAX_OBS     4U
#define GAME_MAX_CLOUDS  3U
#define GAME_SCORE_MAX   99999UL

typedef enum
{
  GAME_READY = 0,     /* waiting: the first jump starts the run */
  GAME_PLAY,
  GAME_OVER,          /* crashed: a jump restarts after GAME_RESTART_MS */
} GameState;

typedef enum
{
  GAME_SFX_NONE = 0,
  GAME_SFX_JUMP,
  GAME_SFX_SCORE,     /* every 100 */
  GAME_SFX_HIT,
} GameSfx;

typedef struct
{
  int32_t  x_q8;      /* screen x, 1/256 px */
  int32_t  gap_q8;    /* screen px to the next one */
  int16_t  speed_adj; /* flyers: +-0.8 in 1/256 speed units */
  uint8_t  type;      /* GAME_OBS_* (game.c) */
  uint8_t  size;      /* 1..3 side by side */
  uint8_t  bottom;    /* screen row of its lowest pixel */
  bool     followed;  /* the next one was spawned */
} GameObstacle;

typedef struct
{
  GameState    state;
  uint32_t     rng;
  uint32_t     best;          /* high score (the app saves it) */
  uint32_t     score;
  uint32_t     last_ms;       /* last game_update */
  uint32_t     run_ms;        /* game time since the run started */
  uint32_t     over_ms;       /* game_update time of the crash */
  uint32_t     speed_q16;     /* world px per step */
  uint32_t     dist_q8;       /* world px run */
  int32_t      y_q8;          /* frog top in the world (ground 93) */
  int32_t      vy_q8;         /* world px per step, up is negative */
  int32_t      ground_q8;     /* ground scroll, screen px */
  uint16_t     acc;           /* step accumulator, ms * 3 */
  bool         jumping, ducking, speed_drop, reached_min;
  bool         jump_prev;     /* last game_input levels */
  bool         duck_prev;
  bool         jump_down;
  bool         duck_down;
  bool         new_best;      /* game_take_new_best() */
  uint8_t      sfx;           /* GameSfx, game_take_sfx() */
  uint8_t      n_obs;
  uint8_t      hist[2];       /* last two obstacle types */
  GameObstacle obs[GAME_MAX_OBS];
  int32_t      cloud_x_q8[GAME_MAX_CLOUDS];
  uint8_t      cloud_y[GAME_MAX_CLOUDS];
  uint32_t     flash_ms;      /* run_ms when the score flash began, 0 = none */
  uint32_t     flash_score;
  uint32_t     flip_ms;       /* run_ms when the colour flip began, 0 = none */
  uint32_t     next_ping;     /* next score that pings (100, 200, ...) */
  uint32_t     next_flip;     /* next score that flips (700, 1400, ...) */
} Game;

void      game_init(Game *g, uint32_t best, uint32_t seed);
/* Back to READY (entering the game screen). */
void      game_reset(Game *g, uint32_t now_ms);
/* Raw button levels, every frame before game_update. */
void      game_input(Game *g, bool jump_down, bool duck_down, uint32_t now_ms);
void      game_update(Game *g, uint32_t now_ms);
void      game_draw(const Game *g, Canvas *c, uint32_t now_ms);
/* The menu card's picture: the frog mid-jump, centred on (cx, cy). */
void      game_draw_icon(Canvas *c, int16_t cx, int16_t cy, GfxColor col);

GameState game_state(const Game *g);
uint32_t  game_score(const Game *g);
uint32_t  game_best(const Game *g);
GameSfx   game_take_sfx(Game *g);
/* True once after a run that beat the high score (save game_best()). */
bool      game_take_new_best(Game *g);

/* Tests: where the frog and the obstacles are on screen. */
int16_t   game_frog_bottom(const Game *g);
bool      game_frog_in_air(const Game *g);

#define GAME_RESTART_MS  750U
#define GAME_CLEAR_MS    3000U
#define GAME_FLIP_MS     12000U

#endif /* APP_GAME_H */
