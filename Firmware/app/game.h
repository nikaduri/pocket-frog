/*
 * Frog Run, an endless runner like the one in the browser when you're offline, but with
 * the frog around its pond.
 *
 * The rules are copied from that game and run at 60 steps a second in its 600 x 150
 * world:
 *   - speed starts at 6 and grows 0.001 a step up to 13, gravity is 0.6
 *   - a jump is -10 - speed/10, a short press cuts it at -5
 *   - ducking in the air drops fast
 *   - gaps are width*speed + 0.6*minGap (times up to 1.5)
 *   - obstacles come in groups of up to three once it's fast enough, flyers
 *     from speed 8.5, nothing for the first three seconds
 *   - score = distance * 0.025, flash and ping every 100, colours flip for
 *     12 s every 700, restart 0.75 s after a crash
 * It's drawn at 128 x 48, with x / 4 and heights / 3. You see 0.85 of what you'd see
 * ahead on a PC, and the frog, obstacles and jumps keep roughly the same proportions.
 *
 * The art is original: a frog that runs, jumps and ducks, toadstools, cattails and
 * dragonflies. It reads raw button levels through game_input every frame. BTN2 jumps
 * (hold to go higher), BTN1 ducks (and drops fast in the air).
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
  GAME_READY = 0,     // waiting, the first jump starts the run
  GAME_PLAY,
  GAME_OVER,          // crashed, a jump restarts it after GAME_RESTART_MS
} GameState;

typedef enum
{
  GAME_SFX_NONE = 0,
  GAME_SFX_JUMP,
  GAME_SFX_SCORE,     // every 100
  GAME_SFX_HIT,
} GameSfx;

typedef struct
{
  int32_t  x_q8;      // screen x, 1/256 px
  int32_t  gap_q8;    // screen px until the next one
  int16_t  speed_adj; // flyers only, +-0.8 in 1/256 speed units
  uint8_t  type;      // GAME_OBS_* (game.c)
  uint8_t  size;      // 1..3 side by side
  uint8_t  bottom;    // screen row of its lowest pixel
  bool     followed;  // the next one has spawned
} GameObstacle;

typedef struct
{
  GameState    state;
  uint32_t     rng;
  uint32_t     best;          // high score, the app saves it
  uint32_t     score;
  uint32_t     last_ms;       // last game_update
  uint32_t     run_ms;        // game time since the run started
  uint32_t     over_ms;       // when it crashed (game_update time)
  uint32_t     speed_q16;     // world px per step
  uint32_t     dist_q8;       // world px run
  int32_t      y_q8;          // top of the frog in the world, ground is 93
  int32_t      vy_q8;         // world px per step, negative is up
  int32_t      ground_q8;     // how far the ground scrolled, screen px
  uint16_t     acc;           // leftover step time, ms * 3
  bool         jumping, ducking, speed_drop, reached_min;
  bool         jump_prev;     // levels from the last game_input
  bool         duck_prev;
  bool         jump_down;
  bool         duck_down;
  bool         new_best;      // game_take_new_best()
  uint8_t      sfx;           // a GameSfx, for game_take_sfx()
  uint8_t      n_obs;
  uint8_t      hist[2];       // last two obstacle types
  GameObstacle obs[GAME_MAX_OBS];
  int32_t      cloud_x_q8[GAME_MAX_CLOUDS];
  uint8_t      cloud_y[GAME_MAX_CLOUDS];
  uint32_t     flash_ms;      // run_ms when the score started flashing, 0 = not flashing
  uint32_t     flash_score;
  uint32_t     flip_ms;       // run_ms when the colours flipped, 0 = not flipped
  uint32_t     next_ping;     // score of the next ping (100, 200, ...)
  uint32_t     next_flip;     // score of the next flip (700, 1400, ...)
} Game;

void      game_init(Game *g, uint32_t best, uint32_t seed);
// back to READY, when the game screen opens
void      game_reset(Game *g, uint32_t now_ms);
// raw button levels, every frame before game_update
void      game_input(Game *g, bool jump_down, bool duck_down, uint32_t now_ms);
void      game_update(Game *g, uint32_t now_ms);
void      game_draw(const Game *g, Canvas *c, uint32_t now_ms);
// picture for the menu card, the frog mid-jump centred on (cx, cy)
void      game_draw_icon(Canvas *c, int16_t cx, int16_t cy, GfxColor col);

GameState game_state(const Game *g);
uint32_t  game_score(const Game *g);
uint32_t  game_best(const Game *g);
GameSfx   game_take_sfx(Game *g);
// true once after beating the high score, then save game_best()
bool      game_take_new_best(Game *g);

// for the tests: where the frog and obstacles are on screen
int16_t   game_frog_bottom(const Game *g);
bool      game_frog_in_air(const Game *g);

#define GAME_RESTART_MS  750U
#define GAME_CLEAR_MS    3000U
#define GAME_FLIP_MS     12000U

#endif // APP_GAME_H
