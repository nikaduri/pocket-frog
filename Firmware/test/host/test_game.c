/**
 * @file    test_game.c
 * @brief   Frog Run: the runner's rules (jump arc, speed, gaps, score,
 *          flash, flip, restart), an autopilot frog that must be able to
 *          clear everything, and PBM dumps (build/test/game_*.pbm).
 */
#include "test.h"
#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t s_fb[GFX_BUF_SIZE];

/* one 30 fps frame with these button levels */
static uint32_t frame(Game *g, uint32_t now, bool jump, bool duck)
{
  now += ((now / 33U) % 3U == 0U) ? 34U : 33U;
  game_input(g, jump, duck, now);
  game_update(g, now);
  return now;
}

static uint32_t run_for(Game *g, uint32_t now, uint32_t ms, bool jump, bool duck)
{
  uint32_t end = now + ms;
  while ((int32_t)(now - end) < 0) { now = frame(g, now, jump, duck); }
  return now;
}

static uint32_t run_to_crash(Game *g, uint32_t now)
{
  uint32_t end = now + 120000U;
  while ((game_state(g) == GAME_PLAY) && ((int32_t)(now - end) < 0)) { now = frame(g, now, false, false); }
  return now;
}

/* the frog is up this many screen px (0 on the ground) */
static int16_t lift(const Game *g) { return (int16_t)(61 - game_frog_bottom(g)); }

TEST(game_ready_then_the_first_jump_starts_the_run)
{
  Game g;
  uint32_t now = 1000U;
  game_init(&g, 0U, 7U);
  game_reset(&g, now);
  CHECK_EQ_INT(GAME_READY, game_state(&g));
  now = run_for(&g, now, 2000U, false, false);
  CHECK_EQ_INT(GAME_READY, game_state(&g));
  CHECK_EQ_INT(0, game_score(&g));
  now = frame(&g, now, true, false);
  CHECK_EQ_INT(GAME_PLAY, game_state(&g));
  CHECK(game_frog_in_air(&g));
  CHECK_EQ_INT(GAME_SFX_JUMP, game_take_sfx(&g));
  CHECK_EQ_INT(GAME_SFX_NONE, game_take_sfx(&g));
}

TEST(game_jump_arc_held_tapped_and_dropped)
{
  Game g;
  uint32_t now = 0U, t_air = 0U;
  int16_t apex = 0;

  /* held: about 84 world px up (28 on screen), about 0.55 s in the air */
  game_init(&g, 0U, 1U);
  now = frame(&g, now, true, false);
  while (game_frog_in_air(&g) && (t_air < 2000U))
  {
    now = frame(&g, now, true, false);
    t_air += 33U;
    if (lift(&g) > apex) { apex = lift(&g); }
  }
  CHECK(apex >= 26 && apex <= 30);
  CHECK(t_air >= 480U && t_air <= 620U);

  /* a short press after the minimum height is cut: lower */
  {
    int16_t apex2 = 0;
    game_init(&g, 0U, 1U);
    now = frame(&g, now, true, false);   /* starts the run (no step yet) */
    now = frame(&g, now, true, false);
    now = frame(&g, now, true, false);   /* 4 steps: just past the 30 px minimum */
    while (game_frog_in_air(&g)) { now = frame(&g, now, false, false); if (lift(&g) > apex2) { apex2 = lift(&g); } }
    CHECK(apex2 < apex - 4);
    CHECK(apex2 >= 10);
  }

  /* ducking in the air drops fast */
  {
    uint32_t t2 = 0U;
    game_init(&g, 0U, 1U);
    now = frame(&g, now, true, false);
    now = run_for(&g, now, 150U, true, false);
    while (game_frog_in_air(&g)) { now = frame(&g, now, false, true); t2 += 33U; }
    CHECK(t2 < 250U);
  }
}

TEST(game_clear_start_speed_ramp_and_score)
{
  Game g;
  uint32_t now = 0U;
  game_init(&g, 0U, 3U);
  now = frame(&g, now, true, false);
  now = run_for(&g, now, 2900U, false, false);
  CHECK_EQ_INT(0, g.n_obs);                       /* 3 clear seconds */
  now = run_for(&g, now, 400U, false, false);
  CHECK(g.n_obs > 0U);

  /* the rules without obstacles in the way: 60 s at 60 steps */
  game_init(&g, 0U, 3U);
  now = frame(&g, now, true, false);
  g.run_ms = 0U;
  for (int i = 0; i < 3600; i++) { g.n_obs = 0U; g.run_ms = 0U; game_update(&g, now += 17U); }
  /* speed 6 + 0.001 a step */
  CHECK((g.speed_q16 >> 8) >= (uint32_t)(9.5 * 256) && (g.speed_q16 >> 8) <= (uint32_t)(10.1 * 256));
  /* distance = sum of speeds, score = distance * 0.025 */
  CHECK(game_score(&g) >= 700U && game_score(&g) <= 780U);
}

TEST(game_gaps_follow_the_runner)
{
  Game g;
  game_init(&g, 0U, 11U);
  for (int k = 0; k < 400; k++)
  {
    uint32_t speed;
    game_reset(&g, 0U);
    g.state = GAME_PLAY;
    g.speed_q16 = (uint32_t)(6 + (k % 8)) << 16;
    speed = g.speed_q16;
    g.n_obs = 0U;
    g.run_ms = 5000U;
    /* spawn one through a step and look at it */
    g.acc = 0U; g.last_ms = 0U;
    game_update(&g, 17U);
    CHECK_EQ_INT(1, g.n_obs);
    {
      const GameObstacle *o = &g.obs[0];
      static const uint32_t w[3] = { 17U, 25U, 46U }, mg[3] = { 120U, 120U, 150U };
      uint32_t width = w[o->type] * o->size;
      uint32_t min_gap = ((width * speed + 32768U) >> 16) + (mg[o->type] * 6U + 5U) / 10U;
      uint32_t gap = (uint32_t)o->gap_q8 / 64U;
      CHECK(gap >= min_gap && gap <= (min_gap * 3U + 1U) / 2U);
      if (o->type == 2U) { CHECK(speed >= (uint32_t)(8.5 * 65536)); CHECK_EQ_INT(1, o->size); }
      if ((o->type == 1U) && (speed < (7UL << 16))) { CHECK_EQ_INT(1, o->size); }
    }
  }
}

/* An autopilot. On the ground it looks ahead by playing a copy of the game:
 * it jumps on the last frame from which a held jump still clears what is
 * coming, and ducks under mid-height flyers. If it cannot get far, some
 * obstacle could not be cleared. */
static bool clears(const Game *g0, uint32_t now, int wait)
{
  Game g = *g0;
  int frames = 0;
  bool up = false;
  /* frames until the nearest obstacle ahead is behind the frog */
  for (uint8_t i = 0U; i < g.n_obs; i++)
  {
    int32_t ox = g.obs[i].x_q8 >> 8, w = (g.obs[i].type == 2U) ? 16 : 6 * g.obs[i].size;
    int32_t px_per_frame = (int32_t)(g.speed_q16 >> 17);   /* 2 steps of speed / 4 */
    if (ox + w < 8) { continue; }
    frames = (int)((ox + w - 8) / px_per_frame) + 2;
    break;
  }
  if (frames == 0) { return false; }   /* nothing to jump over yet */
  for (int f = 0; f < frames + wait; f++)
  {
    bool jump = (f >= wait) && (!up || game_frog_in_air(&g));
    now = frame(&g, now, jump, false);
    if (game_frog_in_air(&g)) { up = true; }
    if (game_state(&g) != GAME_PLAY) { return false; }
  }
  return true;
}

static bool mid_flyer_near(const Game *g)
{
  for (uint8_t i = 0U; i < g->n_obs; i++)
  {
    const GameObstacle *o = &g->obs[i];
    int32_t ox = o->x_q8 >> 8;
    if ((o->type == 2U) && (o->bottom > 44U) && (o->bottom <= 53U) && (ox < 10 + 16 + 30) && (ox + 16 > 6)) { return true; }
  }
  return false;
}

static bool danger_ahead(const Game *g, uint32_t now)
{
  Game c = *g;
  for (int f = 0; f < 30; f++)
  {
    now = frame(&c, now, false, mid_flyer_near(&c));
    if (game_state(&c) != GAME_PLAY) { return true; }
  }
  return false;
}

static uint32_t autopilot(uint32_t seed, uint32_t max_ms)
{
  Game g;
  uint32_t now = 0U, end;
  bool pressed = true;
  game_init(&g, 0U, seed);
  now = frame(&g, now, true, false);
  end = now + max_ms;
  while ((game_state(&g) == GAME_PLAY) && ((int32_t)(now - end) < 0))
  {
    bool jump = false, duck = mid_flyer_near(&g);
    if (game_frog_in_air(&g)) { jump = true; duck = false; }               /* hold for a full jump */
    else if (!pressed && !duck && danger_ahead(&g, now))
    {
      jump = clears(&g, now, 0);
    }
    if (!game_frog_in_air(&g) && pressed) { jump = false; }               /* let go after landing */
    pressed = jump;
    now = frame(&g, now, jump, duck);
  }
  if (getenv("GAME_DEBUG") != NULL && game_state(&g) == GAME_OVER)
  {
    printf("  crash: speed %.2f frog bottom %d air %d duck %d\n", g.speed_q16 / 65536.0, game_frog_bottom(&g), g.jumping, g.ducking);
    for (uint8_t i = 0U; i < g.n_obs; i++)
      printf("    obs type %u size %u x %d bottom %u\n", g.obs[i].type, g.obs[i].size, (int)(g.obs[i].x_q8 >> 8), g.obs[i].bottom);
  }
  return game_score(&g);
}

TEST(game_autopilot_gets_far_every_time)
{
  static const uint32_t seeds[] = { 1U, 2U, 3U, 42U, 77U, 1234U, 99991U, 31337U };
  for (unsigned i = 0; i < sizeof(seeds) / sizeof(seeds[0]); i++)
  {
    uint32_t score = autopilot(seeds[i], 240000U);   /* 4 minutes, past top speed */
    if (score < 2500U) { printf("  seed %u: crashed at %u\n", (unsigned)seeds[i], (unsigned)score); }
    CHECK(score >= 2500U);
  }
}

TEST(game_crash_best_restart_flash_and_flip)
{
  Game g;
  uint32_t now = 0U;
  game_init(&g, 120U, 5U);
  CHECK_EQ_INT(120, game_best(&g));
  now = frame(&g, now, true, false);
  /* run into things without jumping */
  now = run_to_crash(&g, now);
  CHECK_EQ_INT(GAME_OVER, game_state(&g));
  CHECK(game_score(&g) < 120U);
  CHECK_EQ_INT(GAME_SFX_HIT, game_take_sfx(&g));
  CHECK(!game_take_new_best(&g));
  CHECK_EQ_INT(120, game_best(&g));

  /* restart only after 0.75 s */
  now = frame(&g, now, true, false);
  CHECK_EQ_INT(GAME_OVER, game_state(&g));
  now = run_for(&g, now, 800U, false, false);
  now = frame(&g, now, true, false);
  CHECK_EQ_INT(GAME_PLAY, game_state(&g));
  CHECK_EQ_INT(0, game_score(&g));

  /* a better run: new best once */
  game_init(&g, 3U, 5U);
  now = frame(&g, now, true, false);
  now = run_to_crash(&g, now);
  CHECK_EQ_INT(GAME_OVER, game_state(&g));
  CHECK(game_score(&g) > 3U);
  CHECK(game_take_new_best(&g));
  CHECK(!game_take_new_best(&g));
  CHECK_EQ_INT(game_score(&g), game_best(&g));

  /* every 100 a ping and 3 blinks; every 700 a 12 s flip */
  game_init(&g, 0U, 5U);
  now = frame(&g, now, true, false);
  (void)game_take_sfx(&g);
  while (game_score(&g) < 100U) { g.n_obs = 0U; now = frame(&g, now, false, false); }
  CHECK(g.flash_ms != 0U);
  CHECK_EQ_INT(100, g.flash_score);
  CHECK_EQ_INT(GAME_SFX_SCORE, game_take_sfx(&g));
  while (game_score(&g) < 700U) { g.n_obs = 0U; now = frame(&g, now, false, false); }
  CHECK(g.flip_ms != 0U);
  {
    uint32_t t = 0U;
    while (g.flip_ms != 0U) { g.n_obs = 0U; now = frame(&g, now, false, false); t += 33U; }
    CHECK(t >= 11500U && t <= 12500U);
  }
}

static void dump(const Game *g, uint32_t now, const char *name)
{
  Canvas c;
  char path[64];
  gfx_init(&c, s_fb);
  gfx_clear(&c);
  game_draw(g, &c, now);
  snprintf(path, sizeof(path), "build/test/game_%s.pbm", name);
  test_dump_pbm(path, s_fb);
}

static void put_obs(Game *g, uint8_t i, uint8_t type, uint8_t size, int16_t x, uint8_t bottom)
{
  memset(&g->obs[i], 0, sizeof(g->obs[i]));
  g->obs[i].type = type;
  g->obs[i].size = size;
  g->obs[i].x_q8 = (int32_t)x << 8;
  g->obs[i].bottom = bottom;
  g->obs[i].followed = true;
  if (g->n_obs <= i) { g->n_obs = (uint8_t)(i + 1U); }
}

TEST(game_dump_screens)
{
  Game g;
  uint32_t now = 0U;
  game_init(&g, 1234U, 2U);
  game_reset(&g, now);
  dump(&g, now, "1_ready");

  /* running at 00347 towards toadstools and cattails */
  now = frame(&g, now, true, false);
  while (game_frog_in_air(&g)) { now = frame(&g, now, false, false); }
  g.n_obs = 0U;
  put_obs(&g, 0, 0, 3, 48, 61);
  put_obs(&g, 1, 1, 2, 104, 61);
  g.score = 347U; g.run_ms = 20000U;
  dump(&g, now, "2_run");

  /* over the toadstools */
  g.jumping = true; g.y_q8 = 30 * 256;
  put_obs(&g, 0, 0, 3, 12, 61);
  dump(&g, now, "3_jump");

  /* a dragonfly at duck height, and ducking under it */
  g.jumping = false; g.y_q8 = 93 * 256;
  g.n_obs = 0U;
  put_obs(&g, 0, 2, 1, 40, 53);
  put_obs(&g, 1, 2, 1, 110, 44);
  dump(&g, now, "4_flyer");
  g.ducking = true;
  put_obs(&g, 0, 2, 1, 14, 53);
  dump(&g, now, "5_duck");

  /* crashed into a cattail */
  g.ducking = false;
  g.n_obs = 0U;
  put_obs(&g, 0, 1, 1, 24, 61);
  g.state = GAME_OVER;
  dump(&g, now, "6_over");

  /* the colour flip after 700 */
  game_init(&g, 1234U, 9U);
  now = frame(&g, now, true, false);
  while (game_score(&g) < 705U) { g.n_obs = 0U; now = frame(&g, now, false, false); }
  put_obs(&g, 0, 0, 2, 70, 61);
  dump(&g, now, "7_flip");
  {
    Canvas c;
    gfx_init(&c, s_fb);
    gfx_clear(&c);
    game_draw_icon(&c, 64, 36, GFX_WHITE);
    test_dump_pbm("build/test/game_8_icon.pbm", s_fb);
  }
}
