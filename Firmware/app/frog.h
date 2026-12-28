/*
 * The frog: poses and animations.
 *
 * It's drawn from parts (body, eyes, mouth, accessories) so expressions can be mixed
 * without storing an image for every frame. On the home screen it breathes, blinks,
 * looks around, catches a fly, hops, dances a little, and never does the same move twice
 * in a row. Now and then it yawns or gets a heart bubble. It has to be very cute.
 *
 * All the frog and show art has to fit in 20 KB of flash (use GFX_BMP_RLE). The tests
 * check timing and state and can dump frames as PBM images.
 */
#ifndef APP_FROG_H
#define APP_FROG_H

#include <stdint.h>
#include <stdbool.h>
#include "gfx.h"

typedef enum
{
  FROG_ACT_IDLE = 0,   // random idle stuff, loops forever
  FROG_ACT_WAKE,       // pops up from the bottom, blinks, waves (0.6 s)
  FROG_ACT_BOOP,       // BTN2 on home: squish, giggle, small heart
  FROG_ACT_GOODNIGHT,  // yawns, eyes close, "z z Z" (2 s)
  FROG_ACT_STARTLED,   // someone pressed a button during the goodnight
  FROG_ACT_DANCE,      // bobs to the beat (Now playing, shows)
  FROG_ACT_BOW,        // end of a song
  FROG_ACT_SAD,        // clock error screen
  FROG_ACT_SLEEPING,   // dim charging screen, loops
  FROG_ACT_TIRED,      // low battery or please charge
  // poses for the shows (show.c), these loop unless noted
  FROG_ACT_WALK,       // waddles with its hands up, carrying the cake on its head
  FROG_ACT_CLAP,       // sways and claps to the beat
  FROG_ACT_BLOW,       // one-shot: deep breath, then blows (1.6 s)
  FROG_ACT_HUG,        // arms wide open around something behind it, happy and blushing
  FROG_ACT_EARS,       // hands over its ears, eyes squeezed shut
  FROG_ACT_SPARKLER,   // waves a sparkler to the beat
  FROG_ACT_WAVE,       // waves goodbye
  FROG_ACT_LOOKUP,     // stares up in awe (fireworks, the age counting up)
  FROG_ACT_COUNT
} FrogAction;

// outfits, can be combined
#define FROG_HAT        0x01U   // party hat for event days and shows
#define FROG_HEADPHONES 0x02U   // Now playing
#define FROG_CROWN      0x04U   // golden birthday, replaces the hat

// sounds the frog wants, like the giggle on a boop. The app plays them.
typedef enum { FROG_SFX_NONE = 0, FROG_SFX_GIGGLE } FrogSfx;

typedef struct
{
  FrogAction action;
  uint8_t    outfit;
  int16_t    x, y;          // top left of the frog's 128x55 area
  uint32_t   action_start_ms;
  uint32_t   rng;
  uint32_t   priv[8];       // animation state, only frog.c touches it
} Frog;

void    frog_init(Frog *f, uint32_t seed);
void    frog_set_outfit(Frog *f, uint8_t outfit);
void    frog_play(Frog *f, FrogAction a, uint32_t now_ms);
// True once a one-shot action is over (WAKE, BOOP, GOODNIGHT, STARTLED, BOW, BLOW), even
// if the frog has already gone back to idling after WAKE/BOOP/STARTLED/BOW. Always false
// for looping ones.
bool    frog_action_done(const Frog *f, uint32_t now_ms);
// beat from the music player (mp_beat_ms), for FROG_ACT_DANCE
void    frog_set_beat(Frog *f, uint16_t beat_ms, bool note_started);
void    frog_update(Frog *f, uint32_t now_ms);
FrogSfx frog_take_sfx(Frog *f);
// draws at the frog's x/y, scale 1 is full screen and scale 2 is half size
void    frog_draw(const Frog *f, Canvas *c, uint32_t now_ms, uint8_t scale);

// Any size, num/den of the full one, with the feet centred on (cx, base_y). The shows
// use it to put a smaller frog next to the cake or the year.
void    frog_draw_at(const Frog *f, Canvas *c, uint32_t now_ms,
                     int16_t cx, int16_t base_y, uint8_t num, uint8_t den);
// length of a one-shot action, 0 for looping ones
uint32_t frog_action_ms(FrogAction a);

#endif // APP_FROG_H
