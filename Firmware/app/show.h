/*
 * The birthday and New Year shows. While one runs it owns the frog and the music player.
 *
 * There's no text, only pictures and the numbers that change every year (the age, the
 * new year).
 *
 * Birthday (~45 s): a candle in the dark, the frog brings the cake, Happy Birthday with
 * clapping and balloons, the age counts up with sparkles and confetti, the candle gets
 * blown out and the frog hugs the number.
 *
 * Golden birthday (20 on the 20th), 14 s longer: the age moves up into the yellow part,
 * a crown floats down onto the frog with a fanfare, then golden rays, a rain of coins
 * and gold fireworks.
 *
 * New Year (~60-90 s): 3-2-1 on the real last seconds (only live), fireworks (rockets,
 * rings, stars, hearts), the year bursts out of one of them, a random Christmas song
 * with the frog in a party hat waving a sparkler, and one last big burst.
 */
#ifndef APP_SHOW_H
#define APP_SHOW_H

#include <stdint.h>
#include <stdbool.h>
#include "calendar.h"
#include "frog.h"
#include "music.h"
#include "gfx.h"

typedef struct
{
  EventKind    kind;
  uint16_t     number;      // the age, or the new year for New Year
  SongId       song;
  bool         running;
  uint32_t     start_ms;
  Frog        *frog;
  MusicPlayer *music;
  uint32_t     rng;
  uint8_t      priv[96];    // particles and scene state, only show.c touches it
} Show;

/* number is the age for EVENT_BIRTHDAY and the year for EVENT_NEW_YEAR. xmas_pick comes
 * from song_xmas_pick() and countdown_ms is the time left to midnight, both only for New
 * Year. The 3-2-1 runs on the last three seconds. 0 means a replay, which goes straight
 * to the fireworks. */
void show_start(Show *s, EventKind kind, uint16_t number, uint8_t xmas_pick, uint32_t countdown_ms,
                Frog *frog, MusicPlayer *music, uint32_t seed, uint32_t now_ms);
void show_update(Show *s, uint32_t now_ms);
void show_draw(const Show *s, Canvas *c, uint32_t now_ms);
bool show_running(const Show *s);
// is this the golden birthday (turning 20)? Then the show ends with the golden scene and
// the crown.
bool show_is_golden(const Show *s);
// Live New Year: the clock just ticked and midnight is ms_to_midnight away, so move the
// end of the countdown there. Does nothing after midnight.
void show_sync_midnight(Show *s, uint32_t ms_to_midnight, uint32_t now_ms);
void show_skip(Show *s);   // BTN1 long: stops the music, the frog goes back to idle and keeps its hat
// total length of the running show (the song scene is as long as the song)
uint32_t show_length_ms(const Show *s);

#endif // APP_SHOW_H
