/**
 * @file    song_data.c
 * @brief   See music.h (catalogue) and song_format.h (the byte format).
 *
 * Melodies are written at their usual pitch with N(pitch, length); each song
 * sets LO (its lowest written note) and SHIFT (semitones up to sound at
 * 1..4.5 kHz, near the buzzer's 4 kHz resonance). A note outside LO..LO+29
 * does not fit the byte and the compiler warns ("overflow in conversion").
 *
 * Lengths: _16 sixteenth, _8 eighth, _8d dotted eighth, _4 quarter,
 * _4d dotted quarter, _2 half, _2d dotted half, _1 whole. TIE(len) holds the
 * previous note longer. R(len) is a rest.
 *
 * To hear them on the PC: MUSIC_WAV=1 make test FILTER=music, then play
 * build/test/song_NN.wav.
 */
#include "music.h"
#include "song_format.h"
#include <stddef.h>

enum
{
  C2 = 36, Cs2 = 37, D2 = 38, Ds2 = 39, E2 = 40, F2 = 41, Fs2 = 42, G2 = 43, Gs2 = 44, A2 = 45, As2 = 46, B2 = 47,
  C3 = 48, Cs3 = 49, D3 = 50, Ds3 = 51, E3 = 52, F3 = 53, Fs3 = 54, G3 = 55, Gs3 = 56, A3 = 57, As3 = 58, B3 = 59,
  C4 = 60, Cs4 = 61, D4 = 62, Ds4 = 63, E4 = 64, F4 = 65, Fs4 = 66, G4 = 67, Gs4 = 68, A4 = 69, As4 = 70, B4 = 71,
  C5 = 72, Cs5 = 73, D5 = 74, Ds5 = 75, E5 = 76, F5 = 77, Fs5 = 78, G5 = 79, Gs5 = 80, A5 = 81, As5 = 82, B5 = 83,
  C6 = 84, Cs6 = 85, D6 = 86, Ds6 = 87, E6 = 88, F6 = 89, Fs6 = 90, G6 = 91, Gs6 = 92, A6 = 93, As6 = 94, B6 = 95,
};

enum { _16 = 0, _8 = 1, _8d = 2, _4 = 3, _4d = 4, _2 = 5, _2d = 6, _1 = 7 };

#define CODE_(p)   ((p) - LO + 1)
#define N(p, d)    ((CODE_(p) >= 1) && (CODE_(p) <= 30) ? ((CODE_(p) << 3) | (d)) : 0x1FFFF)
#define R(d)       (d)
#define TIE(d)     ((31 << 3) | (d))
/* ===================================================== 1. Lonely Day
 * System of a Down, 2005. Melody from the piano/vocal score Nika sent
 * (MuseScore, A minor, 3/4, bars 31-102); bars 1-30 were not in it, so the
 * intro is the guitar arpeggio (two octaves up) and verse 1 is built from
 * the verse 2 phrases with verse 1's words. Played in G# minor, the key of
 * the record (score + 23 semitones). One 3/4 bar = 12 sixteenths. */
#undef LO
#undef SHIFT
#define LO    E4
#define SHIFT 23

/* intro arpeggio: Am(add11), Bm7b5/F, C(add9), E7 */
#define LD_R1 N(A4,_8), N(E5,_8), N(A5,_8), N(C6,_8), N(A5,_8), N(D5,_8)
#define LD_R2 N(F4,_8), N(D5,_8), N(A5,_8), N(B5,_8), N(A5,_8), N(D5,_8)
#define LD_R3 N(C5,_8), N(E5,_8), N(G5,_8), N(C6,_8), N(G5,_8), N(D5,_8)
#define LD_R4 N(E4,_8), N(E5,_8), N(Gs5,_8), N(B5,_8), N(Gs5,_8), N(D5,_8)
#define LD_RIFF LD_R1, LD_R2, LD_R3, LD_R4

/* "Such a | lonely day" (bars 41-42) */
#define LD_SUCH    R(_2), N(C5,_8), N(A4,_8), N(C5,_8), N(A4,_8), N(B4,_2)
/* "and it's | mine" (43-44) */
#define LD_MINE    R(_2), N(A4,_8), N(A4,_8), N(E4,_2d)
/* "shouldn't ex- | ist" (35-36), also "should be banned" */
#define LD_EXIST   R(_2), N(A4,_16), N(A4,_16), N(A4,_8), N(A4,_8d), N(Gs4,_2), R(_16)
/* "It's a | day that I'll never | miss | ..." (37-40), also "I can't stand" */
#define LD_NEVER   R(_2), N(A4,_16), N(A4,_8d),                                   \
                   N(D5,_4), N(C5,_8), N(D5,_4), N(C5,_16), N(B4,_16),            \
                   N(C5,_16), N(B4,_16), N(A4,_2), N(C5,_8),                      \
                   N(B4,_16), N(A4,_16), N(Gs4,_2), R(_8)
/* "The most | loneliest day in my" (45-46) */
#define LD_MOST    R(_2), N(A4,_16), N(A4,_8d),                                   \
                   N(A4,_8), N(B4,_8), N(C5,_8), N(D5,_8), N(C5,_8), N(B4,_8)
/* "life" (47-48, and 31-32) */
#define LD_LIFE_C  N(C5,_2), N(D5,_8), N(C5,_8), N(B4,_2d)
#define LD_LIFE_B  N(B4,_2), N(D5,_8), N(C5,_8), N(B4,_2d)
/* chorus "And if you | go, | I want to | go with you" (49-52) */
#define LD_IFYOU   R(_4), R(_8), N(C5,_8), N(C5,_8), N(C5,_8), N(B4,_2d),         \
                   R(_4), R(_8), N(B4,_8), N(B4,_8), N(B4,_8)

static const uint8_t k_lonely_day[] =
{
  LD_RIFF, LD_RIFF,
  /* verse 1 */
  LD_SUCH, LD_MINE, LD_MOST, LD_LIFE_C,          /* such a lonely day, and it's mine, the most loneliest day of my life */
  LD_SUCH, LD_EXIST, LD_NEVER,                   /* such a lonely day, should be banned, it's a day that I can't stand */
  LD_MOST, LD_LIFE_C, LD_MOST, LD_LIFE_B,        /* the most loneliest day of my life (x2) */
  /* verse 2 (bars 33-48) */
  N(A4,_2), N(C5,_8), N(A4,_8), N(C5,_8), N(A4,_8), N(B4,_2),
  LD_EXIST, LD_NEVER,                            /* shouldn't exist, it's a day that I'll never miss */
  LD_SUCH, LD_MINE, LD_MOST, LD_LIFE_C,          /* such a lonely day, and it's mine, the most loneliest day in my life */
  /* chorus (49-61) */
  LD_IFYOU, N(C5,_8), N(B4,_8), N(A4,_2),        /* and if you go, I want to go with you */
  LD_IFYOU, N(C5,_8), N(D5,_8), N(C5,_2),        /* and if you die, I want to die with you */
  R(_4), R(_8), N(C5,_4d), TIE(_4d), N(C5,_4d),  /* take your */
  N(B4,_4d), N(B4,_4d), N(D5,_4d), N(D5,_4d),    /* hand and walk a- */
  N(C5,_2d),                                     /* way */
  /* (62-64) */
  N(C5,_8), N(B4,_8), N(A4,_8), N(Gs4,_4), N(A4,_8),
  N(Gs4,_2), R(_8), N(C5,_8),
  N(B4,_4), N(Gs4,_8), N(D5,_4d),
  /* solo (65-76) */
  N(C5,_16), N(B4,_16), N(C5,_16), N(D5,_8d), N(C5,_16), N(B4,_16), N(C5,_16), N(E5,_8d),
  N(C5,_16), N(B4,_16), N(C5,_16), N(F5,_8d), N(C5,_16), N(B4,_16), N(C5,_16), N(G5,_8d),
  N(A5,_8), N(G5,_8), N(F5,_8), N(E5,_8), N(F5,_8), N(E5,_8),
  N(F5,_8), N(E5,_8), N(D5,_8), N(D5,_8), N(E5,_8), N(E5,_8),
  N(E5,_4), N(B5,_16), N(B5,_16), N(B5,_16), N(B5,_16), N(B5,_16), N(B5,_16), N(B5,_16), N(B5,_16),
  N(A5,_16), N(A5,_16), N(B5,_16), N(G5,_16), N(G5,_16), N(A5,_16),
  N(F5,_16), N(F5,_16), N(G5,_16), N(E5,_16), N(E5,_16), N(F5,_16),
  N(G5,_16), N(F5,_16), N(E5,_16), N(D5,_16), N(C5,_16), N(B4,_16),
  N(C5,_16), N(D5,_16), N(E5,_16), N(E5,_16), N(D5,_16), N(C5,_16),
#define LD_RUN N(C5,_16), N(D5,_16), N(E5,_16), N(F5,_16), N(E5,_16), N(D5,_16)
  LD_RUN, LD_RUN, LD_RUN, LD_RUN, LD_RUN, LD_RUN, LD_RUN, LD_RUN, LD_RUN, LD_RUN,
  /* the most loneliest day of my life, up an octave (77-80) */
  N(A5,_2), N(A5,_16), N(A5,_8d),
  N(A5,_8), N(B5,_8), N(C6,_8), N(D6,_8), N(C6,_8), N(B5,_8),
  N(C6,_2), N(D6,_8), N(C6,_8), N(B5,_2d),
  /* (81-84) */
  LD_MOST, LD_LIFE_B,
  /* (85-92) */
  R(_2), N(A5,_16), N(A5,_8d),
  N(A5,_8), N(A5,_8), N(A5,_8), N(A5,_8), N(B5,_8), N(C6,_8),
  N(B5,_16), N(A5,_16), N(G5,_2), N(E5,_8),
  N(A5,_8), N(G5,_2), N(D5,_8),
  N(C5,_4d), N(A4,_4d), N(B4,_4d), N(G4,_4d), N(A4,_4d), N(E4,_4d), N(E4,_2d),
  /* last verse (93-100): such a lonely day, and it's mine, it's a day that I'm glad I survived */
  LD_SUCH, LD_MINE,
  R(_2), N(A4,_16), N(A4,_8d),
  N(D5,_4), N(C5,_16), N(C5,_16), N(D5,_4), N(C5,_16), N(B4,_16),
  N(C5,_16), N(B4,_16), N(A4,_2), N(C5,_8),
  N(B4,_16), N(A4,_16), N(Gs4,_2), TIE(_8), R(_2d),
};
#undef LD_RUN

/* ===================================================== 2. Happy Birthday
 * 3/4, in C, two octaves up. */
#undef LO
#undef SHIFT
#define LO    G4
#define SHIFT 24
static const uint8_t k_happy_birthday[] =
{
  N(G4,_8d), N(G4,_16), N(A4,_4), N(G4,_4), N(C5,_4), N(B4,_2), R(_4),
  N(G4,_8d), N(G4,_16), N(A4,_4), N(G4,_4), N(D5,_4), N(C5,_2), R(_4),
  N(G4,_8d), N(G4,_16), N(G5,_4), N(E5,_4), N(C5,_4), N(B4,_4), N(A4,_2), R(_4),
  N(F5,_8d), N(F5,_16), N(E5,_4), N(C5,_4), N(D5,_4), N(C5,_2d),
};

/* ===================================================== 3. Jingle Bells
 * Verse and chorus, in C, two octaves up. */
#undef LO
#undef SHIFT
#define LO    G4
#define SHIFT 24
#define JB_JINGLE N(E5,_8), N(E5,_8), N(E5,_4), N(E5,_8), N(E5,_8), N(E5,_4), \
                  N(E5,_8), N(G5,_8), N(C5,_8d), N(D5,_16), N(E5,_2),          \
                  N(F5,_8), N(F5,_8), N(F5,_8d), N(F5,_16), N(F5,_8), N(E5,_8), N(E5,_8), N(E5,_16), N(E5,_16)
static const uint8_t k_jingle_bells[] =
{
  /* dashing through the snow */
  N(G4,_8), N(E5,_8), N(D5,_8), N(C5,_8), N(G4,_4d), N(G4,_16), N(G4,_16),
  N(G4,_8), N(E5,_8), N(D5,_8), N(C5,_8), N(A4,_2),
  N(A4,_8), N(F5,_8), N(E5,_8), N(D5,_8), N(B4,_2),
  N(G5,_8), N(G5,_8), N(F5,_8), N(D5,_8), N(E5,_2),
  N(G4,_8), N(E5,_8), N(D5,_8), N(C5,_8), N(G4,_2),
  N(G4,_8), N(E5,_8), N(D5,_8), N(C5,_8), N(A4,_4d), N(A4,_8),
  N(A4,_8), N(F5,_8), N(E5,_8), N(D5,_8), N(G5,_8), N(G5,_8), N(G5,_8), N(G5,_8),
  N(A5,_8), N(G5,_8), N(F5,_8), N(D5,_8), N(C5,_2),
  /* jingle bells */
  JB_JINGLE, N(E5,_8), N(D5,_8), N(D5,_8), N(E5,_8), N(D5,_4), N(G5,_4),
  JB_JINGLE, N(G5,_8), N(G5,_8), N(F5,_8), N(D5,_8), N(C5,_2d),
};

/* ===================================================== 4. We Wish You a Merry Christmas
 * 3/4, written in G, played in C (up 2 octaves and a fourth). */
#undef LO
#undef SHIFT
#define LO    D4
#define SHIFT 29
#define WW_WISH N(D4,_4),                                                    \
  N(G4,_4), N(G4,_8), N(A4,_8), N(G4,_8), N(Fs4,_8), N(E4,_4), N(E4,_4), N(E4,_4), \
  N(A4,_4), N(A4,_8), N(B4,_8), N(A4,_8), N(G4,_8), N(Fs4,_4), N(D4,_4), N(D4,_4), \
  N(B4,_4), N(B4,_8), N(C5,_8), N(B4,_8), N(A4,_8), N(G4,_4), N(E4,_4), N(D4,_8), N(D4,_8), \
  N(E4,_4), N(A4,_4), N(Fs4,_4), N(G4,_2)
static const uint8_t k_we_wish_you[] =
{
  WW_WISH, R(_4),
  /* good tidings we bring */
  N(D4,_4), N(G4,_4), N(G4,_4), N(G4,_4), N(Fs4,_2), N(Fs4,_4),
  N(G4,_4), N(Fs4,_4), N(E4,_4), N(D4,_2), N(A4,_4),
  N(B4,_4), N(A4,_4), N(G4,_4), N(D5,_4), N(D4,_4), N(D4,_8), N(D4,_8),
  N(E4,_4), N(A4,_4), N(Fs4,_4), N(G4,_2), R(_4),
  WW_WISH, TIE(_4),
};

/* ===================================================== 5. Last Christmas
 * Wham!, chorus, in D major like the record (D Bm Em A): F# and C#, not
 * F and C. Two octaves up. */
#undef LO
#undef SHIFT
#define LO    A4
#define SHIFT 24
#define LC_CHORUS                                                                \
  N(E5,_4d), N(E5,_8), N(D5,_4), R(_8), N(A4,_8),                                 \
  N(E5,_8), N(E5,_8), N(Fs5,_8), N(D5,_8), TIE(_4), R(_8), N(B4,_8),              \
  N(B4,_8), N(E5,_8), N(E5,_8), N(Fs5,_8), N(D5,_4), R(_8), N(Cs5,_8),              \
  N(D5,_8), N(Cs5,_8), N(B4,_8), N(Cs5,_8), N(A4,_4d), R(_8),                       \
  N(E5,_4d), N(E5,_8), N(D5,_4), R(_8), N(A4,_8),                                 \
  N(E5,_8), N(E5,_8), N(Fs5,_8), N(D5,_8), TIE(_4), R(_8), N(B4,_8),              \
  N(Cs5,_8), N(D5,_8), N(Cs5,_8), N(B4,_8), N(Cs5,_8), N(B4,_8), N(A4,_8), N(B4,_8), \
  N(A4,_2d), R(_4)
static const uint8_t k_last_christmas[] = { LC_CHORUS, LC_CHORUS };

/* ===================================================== 6. Carol of the Bells
 * 3/4, G minor, two octaves up. */
#undef LO
#undef SHIFT
#define LO    G4
#define SHIFT 24
#define CB_BELL  N(As4,_4), N(A4,_8), N(As4,_8), N(G4,_4)
#define CB_HARK  N(D5,_4), N(C5,_8), N(D5,_8), N(As4,_4)
#define CB_HIGH  N(G5,_4), N(F5,_8), N(G5,_8), N(D5,_4)
static const uint8_t k_carol_of_the_bells[] =
{
  CB_BELL, CB_BELL, CB_BELL, CB_BELL,
  CB_HARK, CB_HARK, CB_HARK, CB_HARK,
  CB_HIGH, CB_HIGH, CB_HIGH, CB_HIGH,
  /* merry merry merry merry Christmas */
  N(G5,_8), N(G5,_8), N(G5,_8), N(F5,_8), N(Ds5,_8), N(D5,_8),
  N(C5,_8), N(C5,_8), N(C5,_8), N(As4,_8), N(A4,_8), N(G4,_8),
  N(G5,_8), N(G5,_8), N(G5,_8), N(F5,_8), N(Ds5,_8), N(D5,_8),
  N(C5,_8), N(C5,_8), N(C5,_8), N(As4,_8), N(A4,_8), N(G4,_8),
  /* ding dong, ding dong */
  N(D5,_4), N(A4,_4), N(D5,_4), N(D5,_4), N(A4,_4), N(D5,_4),
  CB_BELL, CB_BELL, CB_BELL, CB_BELL,
  N(G4,_2d),
};

/* ===================================================== 9. Deck the Halls
 * Written in C, played in F (up an octave and a fourth). */
#undef LO
#undef SHIFT
#define LO    B4
#define SHIFT 17
#define DH_LINE N(G5,_4d), N(F5,_8), N(E5,_4), N(D5,_4), N(C5,_4), N(D5,_4), N(E5,_4), N(C5,_4)
#define DH_FALA N(D5,_8), N(E5,_8), N(F5,_8), N(D5,_8), N(E5,_4d), N(D5,_8), N(C5,_4), N(B4,_4), N(C5,_2)
static const uint8_t k_deck_the_halls[] =
{
  DH_LINE, DH_FALA,
  DH_LINE, DH_FALA,
  N(D5,_4d), N(E5,_8), N(F5,_4), N(D5,_4), N(E5,_4d), N(F5,_8), N(G5,_4), N(D5,_4),
  N(E5,_8), N(Fs5,_8), N(G5,_4), N(A5,_8), N(B5,_8), N(C6,_4), N(B5,_4), N(A5,_4), N(G5,_2),
  DH_LINE,
  N(A5,_8), N(A5,_8), N(A5,_8), N(A5,_8), N(G5,_4d), N(F5,_8), N(E5,_4), N(D5,_4), N(C5,_2),
};

/* ===================================================== 11. Santa Claus Is Coming to Town
 * Written in C, three octaves up. */
#undef LO
#undef SHIFT
#define LO    B3
#define SHIFT 36
#define SC_VERSE                                                                 \
  N(G4,_8), N(E4,_8), N(F4,_8), N(G4,_4), N(G4,_4), R(_8),        /* you better watch out */ \
  N(G4,_8), N(A4,_8), N(B4,_8), N(C5,_4), N(C5,_4), R(_8),        /* you better not cry */   \
  N(E4,_8), N(F4,_8), N(G4,_8), N(G4,_4), N(G4,_4), R(_8),        /* you better not pout */  \
  N(A4,_8), N(G4,_8), N(F4,_8), N(F4,_4), N(F4,_4), R(_8),        /* I'm telling you why */  \
  N(E4,_4), N(G4,_4), N(C4,_4), N(E4,_4), N(D4,_4), N(F4,_4), N(B3,_4), N(C4,_2), R(_4) /* Santa Claus is coming to town */
static const uint8_t k_santa_claus[] = { SC_VERSE, SC_VERSE };

/* ===================================================== 12. The Best of Both Worlds
 * Hannah Montana, 2006. Vocal line of the piano/vocal/guitar score Nika
 * sent (MuseScore), notes read out of the PDF. 4/4, quarter = 124. Played:
 * intro 1-4, verse 1 (5-16), chorus (17-23), second ending and bridge
 * (29-50), last chorus up a step (51-56, 59-63); verse 2 and the repeats are
 * left out. The shouted "Best! Best!" (39-44) are short A notes. Written
 * pitch three octaves up. */
#undef LO
#undef SHIFT
#define LO    A3
#define SHIFT 36
#define BB_HEY  R(_4), N(A4,_8), R(_8), R(_4), N(A4,_8), R(_8)      /* (Best! Best!) */
#define BB_BOTH R(_8), N(A4,_8), N(A4,_8), N(A4,_8), N(A4,_8), N(A4,_8), N(A4,_4)
static const uint8_t k_best_of_both[] =
{
  /* intro (piano) */
  N(D4,_8), N(E4,_8), N(D4,_8), N(C4,_8), N(D4,_8), N(C4,_8), R(_4),
  N(D4,_8), N(E4,_8), N(D4,_8), N(C4,_8), N(D4,_8), N(C4,_8), R(_4),
  N(D4,_8), N(E4,_8), N(D4,_8), N(C4,_8), N(D4,_8), N(C4,_8), N(A3,_8), N(C4,_8),
  TIE(_2), R(_8), N(C4,_8), N(C4,_8), N(C4,_8),                          /* you get the */
  /* verse */
  N(G4,_8), N(C4,_8), N(C4,_4), N(C4,_4), R(_4),                          /* limo out front */
  R(_2), R(_4), N(C4,_8), N(C4,_8),                                       /* hottest */
  N(C4,_4), N(D4,_8), N(E4,_8), N(D4,_8), N(C4,_8), N(B3,_8), N(B3,_8),   /* styles, every shoe, every col- */
  TIE(_8), N(C4,_4d), R(_8), N(C4,_8), N(C4,_8), N(C4,_8),                /* -or. Yeah, when you're */
  N(G4,_8), N(C4,_8), N(C4,_8), N(A3,_8), N(C4,_8), N(C4,_8), N(A3,_8), N(C4,_8), /* famous, it can be kind of fun */
  TIE(_4), R(_4), R(_8), N(C4,_8), N(C4,_8), N(C4,_8),                    /* it's really */
  N(C4,_8), N(C4,_8), N(E4,_8), N(E4,_8), N(D4,_8), N(C4,_8), N(B3,_8), N(B3,_8), /* you, but no one ever discov- */
  TIE(_8), N(C4,_4d), R(_2),                                              /* -ers */
  R(_8), N(C4,_8), N(D4,_8), N(C4,_8), N(D4,_8), N(C4,_8), N(D4,_8), N(C4,_8), /* in some ways you're just like */
  N(D4,_8), N(C4,_4), N(C4,_4d), R(_4),                                   /* all your friends */
  R(_8), N(C4,_8), N(D4,_4), N(D4,_8), N(D4,_8), N(C4,_8), N(E4,_8),      /* but on stage you're a star */
  TIE(_2), R(_8), N(D4,_8), N(D4,_8), N(D4,_8),                           /* you get the */
  /* chorus, D major */
  N(A4,_2d), N(G4,_8), N(Fs4,_8),                                         /* best of both */
  TIE(_8), N(E4,_4d), R(_4), N(E4,_8), N(E4,_8),                          /* worlds. Chill it */
  N(Fs4,_8), N(Fs4,_8), N(Fs4,_8), N(G4,_8), TIE(_4), N(D4,_8), N(B3,_8),  /* out, take it slow, then you */
  N(D4,_8), N(D4,_8), N(Fs4,_8), N(E4,_8), R(_8), N(D4,_8), N(D4,_8), N(D4,_8), /* rock out the show. You get the */
  N(A4,_2d), N(G4,_8), N(Fs4,_8),                                         /* best of both */
  TIE(_8), N(E4,_4d), R(_2),                                              /* worlds */
  N(B3,_8), N(D4,_8), N(D4,_8), N(D4,_8), N(E4,_8), N(Fs4,_8), N(A3,_8), N(A3,_8), /* mix it all together and you */
  /* second ending */
  N(B3,_8), N(D4,_8), N(D4,_8), N(D4,_8), N(Fs4,_8), N(B3,_8), N(D4,_4),  /* know that it's the best of both */
  R(_8), N(B3,_8), N(D4,_8), N(D4,_8), N(E4,_8), N(B3,_8), N(D4,_4),      /* you know, the best of both */
  N(Fs4,_4), N(E4,_4), R(_2),                                             /* worlds */
  R(_8), N(D4,_8), N(D4,_8), N(E4,_8), N(E4,_8), N(D4,_8), N(D4,_4),      /* pictures and autographs */
  R(_2), R(_8), N(D4,_8), N(D4,_8), N(E4,_8),                             /* you get your */
  N(Fs4,_8), N(E4,_8), N(E4,_8), N(D4,_8), N(E4,_8), N(B3,_8), N(D4,_4),  /* face in all the magazines */
  R(_1),
  R(_8), N(D4,_8), N(E4,_4), N(E4,_8), N(D4,_8), N(D4,_4),                /* the best part is that */
  R(_8), N(E4,_8), N(E4,_8), N(D4,_8), N(E4,_8), N(D4,_8), N(E4,_8), N(D4,_8), /* you get to be whoever */
  N(Fs4,_8), N(A4,_8), N(Fs4,_8), N(B4,_8), TIE(_8), N(A4,_4), N(B4,_8),  /* you wanna be */
  BB_HEY, BB_BOTH, BB_HEY, BB_BOTH, BB_HEY, BB_BOTH,                      /* (Best! Best!) yeah, the best of both */
  /* bridge */
  R(_8), N(D4,_8), N(D4,_8), N(C4,_8), N(D4,_4), N(D4,_8), N(C4,_8),      /* who would have thought that a */
  N(D4,_8), N(C4,_4), N(C4,_8), TIE(_4), R(_8), N(D4,_8),                 /* girl like me would */
  N(D4,_8), N(C4,_8), N(D4,_8), N(C4,_8), N(D4,_8), N(D4,_4), N(E4,_8),   /* double as a superstar */
  TIE(_2), N(Gs4,_2),
  N(Fs4,_4), N(G4,_8), N(Gs4,_8), N(A4,_8), N(B4,_4d),                    /* whoa! */
  R(_8), N(E4,_8), N(E4,_8), N(E4,_8),                                    /* (2/4) you get the */
  /* last chorus, E major */
  N(B4,_2d), N(A4,_8), N(Gs4,_8),                                         /* best of both */
  TIE(_8), N(Fs4,_4d), R(_4), N(Fs4,_8), N(Fs4,_8),                       /* worlds. Chill it */
  N(Gs4,_8), N(Gs4,_8), N(Gs4,_8), N(A4,_8), TIE(_4), N(E4,_8), N(Cs4,_8), /* out, take it slow, then you */
  N(E4,_8), N(E4,_8), N(Gs4,_8), N(Fs4,_8), R(_8), N(E4,_8), N(E4,_8), N(E4,_8), /* rock out the show. You get the */
  N(B4,_2d), N(A4,_8), N(Gs4,_8),                                         /* best of both */
  TIE(_8), N(Fs4,_4d), R(_2),                                             /* worlds */
  N(Cs4,_8), N(E4,_8), N(E4,_8), N(E4,_8), N(Fs4,_8d), N(Gs4,_16), N(Gs4,_4), /* mix it all together */
  R(_8), N(Gs4,_8), N(Fs4,_8), N(E4,_8), TIE(_4), R(_8), N(E4,_8),        /* oh yeah, it's */
  N(B4,_4), N(E4,_4), N(E4,_8), N(B3,_8), N(B3,_8), N(B3,_8),             /* so much better, 'cause you */
  N(Cs4,_8), N(E4,_8), N(E4,_8), N(Cs4,_8), N(Gs4,_8), N(Cs4,_8), N(E4,_4), /* know you've got the best of both */
  N(E4,_4), R(_4), R(_2),                                                 /* worlds */
};
#undef BB_HEY
#undef BB_BOTH

/* ===================================================== 3. No Surprises
 * Radiohead, 1997. Melody (the top line of the right hand) from the piano
 * score Nika sent (MuseScore, F major, 4/4, Andante moderato, 67 bars),
 * intro arpeggio included. Ties are written as one longer note. Played a
 * semitone down so the top D6 stays under 4.5 kHz (C# + 23). */
#undef LO
#undef SHIFT
#define LO    G4
#define SHIFT 23

#define NS_ARP_A  N(A5,_8), N(C5,_8), N(F5,_8), N(C5,_8), N(A5,_8), N(C5,_8), N(F5,_8), N(C5,_8)
#define NS_ARP_B  N(A5,_8), N(C5,_8), N(F5,_8), N(C5,_8), N(As4,_8), N(Cs5,_8), N(F5,_8), N(G5,_8)
#define NS_HEART  N(A5,_2), N(C5,_4d), N(C5,_8)                        /* a heart that's */
#define NS_FULL   N(A5,_8), N(A5,_4), N(G5,_4), N(F5,_4d)              /* full up like a */
#define NS_LAND   N(A5,_2), N(As4,_2)                                  /* landfill */
#define NS_PRETTY N(As5,_8), N(A5,_4), N(G5,_4), N(F5,_4d)
#define NS_HOUSE  N(E5,_4), N(E5,_8), N(F5,_4), N(G5,_4d)
#define NS_BUILD  N(A5,_8), N(A5,_4), N(As5,_4)
#define NS_CRUN   N(As4,_8), N(Cs5,_8), N(F5,_8), N(G5,_8), N(C6,_8), N(As5,_8), N(A5,_8), N(C5,_8)
#define NS_SILENT R(_4), R(_8), N(A5,_8), N(As5,_8), N(A5,_8), N(G5,_8)

static const uint8_t k_no_surprises[] =
{
  NS_ARP_A, NS_ARP_B, NS_ARP_A,                                           /* 1-3 intro */
  N(A5,_8), N(C5,_8), N(F5,_8), N(C5,_8), N(As4,_8), N(Cs5,_8), N(F5,_8), N(G5,_4), /* 4 (fermata) */
  /* verse 1 */
  NS_HEART, NS_FULL, NS_LAND, NS_FULL,                                    /* 5-8 */
  N(As5,_2), N(D5,_2),                                                    /* 9 */
  N(E5,_4), N(E5,_8), N(F5,_4), N(G5,_4d),                                /* 10 */
  NS_ARP_A, NS_ARP_B,                                                     /* 11-12 */
  /* verse 2 */
  NS_HEART,                                                               /* 13 */
  N(A5,_4), N(A5,_8), N(G5,_4), N(F5,_4d),                                /* 14 */
  NS_LAND, NS_FULL,                                                       /* 15-16 */
  N(As5,_2), N(D5,_2),                                                    /* 17 */
  N(E5,_4), N(E5,_8), N(F5,_4), N(G5,_4), N(A5,_16), N(G5,_16),           /* 18 */
  NS_ARP_A, NS_ARP_B,                                                     /* 19-20 */
  NS_HEART,                                                               /* 21 */
  N(A5,_4), N(A5,_8), N(G5,_4), N(F5,_4d),                                /* 22 */
  NS_LAND, NS_FULL,                                                       /* 23-24 */
  /* chorus */
  NS_PRETTY,                                                              /* 25 */
  N(E5,_4d), N(F5,_4), N(F5,_4), N(G5,_8),                                /* 26 */
  NS_PRETTY,                                                              /* 27 */
  N(E5,_8), N(E5,_4), N(F5,_4), N(G5,_4d),                                /* 28 */
  NS_PRETTY, NS_HOUSE,                                                    /* 29-30 */
  N(A5,_1), N(F5,_1), N(A5,_1), N(F5,_1),                                 /* 31-34 */
  /* bridge */
  N(A5,_2), N(A5,_4d), N(A5,_8),                                          /* 35 */
  NS_BUILD, N(C6,_4d),                                                    /* 36 */
  N(A5,_2), N(A5,_2),                                                     /* 37 */
  NS_BUILD, N(A5,_4d),                                                    /* 38 */
  /* chorus */
  NS_PRETTY,                                                              /* 39 */
  N(E5,_4), N(E5,_8), N(F5,_4), N(G5,_4), N(As5,_8),                      /* 40 */
  NS_PRETTY,                                                              /* 41 */
  N(E5,_8), N(E5,_4), N(F5,_4), N(G5,_4d),                                /* 42 */
  NS_PRETTY, NS_HOUSE,                                                    /* 43-44 */
  NS_ARP_A, NS_ARP_B,                                                     /* 45-46 */
  /* interlude */
  N(E5,_4), N(E5,_4), N(F5,_16), N(E5,_16), N(C5,_8), N(G4,_8), N(C5,_8), /* 47 */
  NS_CRUN,                                                                /* 48 */
  N(E5,_4), N(E5,_8), N(G4,_8), N(F5,_16), N(E5,_16), N(C5,_8), N(G4,_8), N(C5,_8), /* 49 */
  NS_CRUN,                                                                /* 50 */
  N(D5,_4d), N(D5,_8), N(As4,_8), N(A4,_8), N(As4,_8), N(C5,_8),          /* 51 */
  N(D5,_4), N(Ds5,_4), N(F5,_4), N(G5,_4),                                /* 52 */
  /* bridge again */
  N(A5,_2), N(A5,_2),                                                     /* 53 */
  NS_BUILD, N(A5,_4), N(A5,_8),                                           /* 54 */
  N(A5,_2), N(A5,_2),                                                     /* 55 */
  NS_BUILD, N(A5,_4d),                                                    /* 56 */
  /* last chorus */
  NS_PRETTY,                                                              /* 57 */
  N(E5,_4), N(E5,_8), N(D6,_4), N(C6,_4), N(As5,_8),                      /* 58 */
  NS_PRETTY,                                                              /* 59 */
  N(E5,_4), N(E5,_8), N(D6,_4), N(C6,_4d),                                /* 60 */
  NS_PRETTY, NS_HOUSE,                                                    /* 61-62 */
  /* outro */
  N(A5,_2), N(F5,_2),                                                     /* 63 */
  NS_SILENT, N(As5,_8),                                                   /* 64 */
  N(A5,_2), N(F5,_2),                                                     /* 65 */
  NS_SILENT, N(As5,_4),                                                   /* 66 (fermata) */
  N(A5,_1),                                                               /* 67 */
};
#undef NS_ARP_A
#undef NS_ARP_B
#undef NS_HEART
#undef NS_FULL
#undef NS_LAND
#undef NS_PRETTY
#undef NS_HOUSE
#undef NS_BUILD
#undef NS_CRUN
#undef NS_SILENT

/* ===================================================== 3b. I Wanna Be Yours
 * Arctic Monkeys, 2013. Vocal line from the piano/vocal score Nika sent
 * (MuseScore, E-flat major / C minor, 4/4, 46 bars). The two-bar intro (played
 * twice) is the piano's Cm | Fm Gm as an arpeggio; the end is the last chord
 * (E-flat) going up. The score has 32nd notes, so this song counts in 32nds:
 * the IW_ lengths below are the score's note values. Quarter = 67 (the
 * record; the score says 60). Three octaves up. */
#undef LO
#undef SHIFT
#define LO    F3
#define SHIFT 36

#define IW_32  _16
#define IW_16  _8
#define IW_16D _8d
#define IW_8   _4
#define IW_8D  _4d
#define IW_4   _2
#define IW_4D  _2d
#define IW_2   _1

#define IW_ARP     N(C4,IW_8), N(Ds4,IW_8), N(G4,IW_8), N(C5,IW_8), N(G4,IW_8), N(Ds4,IW_8), N(C4,IW_8), N(G3,IW_8), \
                   N(F3,IW_8), N(Gs3,IW_8), N(C4,IW_8), N(F4,IW_8), N(G3,IW_8), N(As3,IW_8), N(D4,IW_8), N(G4,IW_8)
/* "I wanna be your vacuum cleaner" (3) */
#define IW_VACUUM  R(IW_16), N(C4,IW_16), N(G4,IW_16), N(F4,IW_16), N(F4,IW_16),                             \
                   N(F4,IW_8), N(F4,IW_8), N(F4,IW_8), N(F4,IW_8), N(Ds4,IW_8), R(IW_16)
/* "breathing in your dust" (4) */
#define IW_DUST    R(IW_8), N(G4,IW_8), N(F4,IW_16), N(F4,IW_16), N(F4,IW_16), N(Ds4,IW_4), TIE(IW_16)
/* "Secrets I have held in my heart" (11) */
#define IW_SECRETS N(C4,IW_8), N(As4,IW_8), N(F4,IW_8), N(F4,IW_8), N(F4,IW_16), N(G4,IW_16), N(F4,IW_8)
/* "... I wanna be yours" (10) */
#define IW_YOURS   N(F4,IW_16), N(G4,IW_16), N(F4,IW_8), N(Ds4,IW_8), N(C4,IW_8)
/* "wanna be yours" pickup into the next bar (14) */
#define IW_WANNA   N(Ds4,IW_16), N(F4,IW_16), N(G4,IW_8), N(Ds4,IW_16), N(F4,IW_8), N(G4,IW_32), N(Gs4,IW_32)
#define IW_BE      N(G4,IW_16), N(F4,IW_16), N(Ds4,IW_4), R(IW_8)
/* (20, 22) */
#define IW_DOWN    R(IW_16), N(C4,IW_16), N(Ds4,IW_8), N(D4,IW_16), N(D4,IW_16), N(D4,IW_16), N(C4,IW_8D),       \
                   R(IW_8), R(IW_8), N(C4,IW_8)

static const uint8_t k_i_wanna_be_yours[] =
{
  IW_ARP, IW_ARP,                                                         /* 1-2, twice */
  /* verse 1 */
  IW_VACUUM, IW_DUST, R(IW_4),                                            /* 3-4 */
  IW_VACUUM, IW_DUST, R(IW_4),                                            /* 5-6 */
  R(IW_8), N(Ds4,IW_16), N(Ds4,IW_16), N(Ds4,IW_16), N(F4,IW_16), N(G4,IW_16), N(Gs4,IW_16),
  N(G4,IW_16), N(F4,IW_16), N(Ds4,IW_8), R(IW_4),                         /* 7 */
  R(IW_8), N(Ds4,IW_16), N(Ds4,IW_16), N(Ds4,IW_16), N(F4,IW_16), N(G4,IW_16), N(Gs4,IW_16),
  N(G4,IW_4D), R(IW_8),                                                   /* 8 */
  R(IW_16), N(D4,IW_16), N(G4,IW_8), N(F4,IW_8), N(F4,IW_16), N(Ds4,IW_8), N(C4,IW_8D),
  R(IW_16), N(As3,IW_16), N(C4,IW_8),                                     /* 9 */
  IW_YOURS, R(IW_4), R(IW_4),                                             /* 10 */
  /* chorus 1 */
  IW_SECRETS, N(Ds4,IW_4),                                                /* 11 */
  IW_SECRETS, N(Ds4,IW_4),                                                /* 12 */
  IW_SECRETS, N(Ds4,IW_8), N(C4,IW_8),                                    /* 13 */
  IW_YOURS, IW_WANNA,                                                     /* 14 */
  IW_BE, IW_WANNA,                                                        /* 15 */
  IW_BE, IW_WANNA,                                                        /* 16 */
  IW_BE, IW_WANNA,                                                        /* 17 */
  N(G4,IW_2), R(IW_4), R(IW_4),                                           /* 18 */
  /* verse 2 */
  R(IW_16), N(G4,IW_16), N(F4,IW_16), N(F4,IW_16), N(F4,IW_16),
  N(F4,IW_8), N(F4,IW_8), N(F4,IW_8), N(F4,IW_8), N(Ds4,IW_8), R(IW_16),  /* 19 */
  IW_DOWN,                                                                /* 20 */
  N(G4,IW_8), N(F4,IW_16), N(Ds4,IW_16), N(F4,IW_16), N(F4,IW_16), N(F4,IW_16),
  N(F4,IW_8), N(F4,IW_8D), R(IW_4),                                       /* 21 */
  IW_DOWN,                                                                /* 22 */
  IW_VACUUM,                                                              /* 23 */
  R(IW_8), N(G4,IW_16), N(G4,IW_16), N(G4,IW_16), N(G4,IW_16), N(As4,IW_16), N(G4,IW_16),
  N(G4,IW_8), N(F4,IW_8), R(IW_4),                                        /* 24 */
  N(F4,IW_8), N(G4,IW_8), N(F4,IW_16), N(F4,IW_16), N(F4,IW_16), N(F4,IW_16), N(F4,IW_16),
  N(F4,IW_16), N(F4,IW_16), N(Ds4,IW_8), N(C4,IW_16), N(C4,IW_8),         /* 25 */
  N(F4,IW_16), N(G4,IW_16), N(F4,IW_8), N(Ds4,IW_16), N(F4,IW_8D), R(IW_4), R(IW_4), /* 26 */
  /* chorus 2 */
  IW_SECRETS, N(Ds4,IW_4),                                                /* 27 */
  IW_SECRETS, N(Ds4,IW_4),                                                /* 28 */
  IW_SECRETS, N(Ds4,IW_8), N(C4,IW_8),                                    /* 29 */
  IW_YOURS, IW_WANNA,                                                     /* 30 */
  IW_YOURS, IW_WANNA,                                                     /* 31 */
  IW_YOURS, IW_WANNA,                                                     /* 32 */
  IW_YOURS, IW_WANNA,                                                     /* 33 */
  IW_YOURS, N(As4,IW_16), N(G4,IW_16), N(G4,IW_8), N(F4,IW_16), N(Ds4,IW_8), N(F4,IW_32), N(G4,IW_32), /* 34 */
  IW_BE, N(As4,IW_16), N(G4,IW_16), N(G4,IW_8), N(F4,IW_16), N(Ds4,IW_8), N(F4,IW_32), N(G4,IW_32),    /* 35 */
  IW_BE, IW_WANNA,                                                        /* 36 */
  IW_YOURS, IW_WANNA,                                                     /* 37 */
  IW_YOURS, IW_WANNA,                                                     /* 38 */
  /* last verse */
  IW_VACUUM, IW_DUST, R(IW_4),                                            /* 39-40 */
  IW_VACUUM, IW_DUST, R(IW_16), N(As3,IW_16), N(C4,IW_8),                 /* 41-42 */
  IW_YOURS, R(IW_4), R(IW_16), N(As3,IW_16), N(C4,IW_8),                  /* 43 */
  N(F4,IW_16), N(G4,IW_16), N(F4,IW_8), R(IW_16), N(Ds4,IW_16), N(F4,IW_8),
  R(IW_4), R(IW_16), N(As3,IW_16), N(C4,IW_8),                            /* 44 */
  IW_YOURS, R(IW_4), R(IW_4),                                             /* 45 */
  N(Ds4,IW_8), N(G4,IW_8), N(As4,IW_4), TIE(IW_2),                        /* 46 (fermata) */
};
#undef IW_32
#undef IW_16
#undef IW_16D
#undef IW_8
#undef IW_8D
#undef IW_4
#undef IW_4D
#undef IW_2
#undef IW_ARP
#undef IW_VACUUM
#undef IW_DUST
#undef IW_SECRETS
#undef IW_YOURS
#undef IW_WANNA
#undef IW_BE
#undef IW_DOWN

/* ===================================================== 3c. A Place for My Head
 * Linkin Park, 2000. From the guitar score Nika sent (MuseScore, E minor,
 * 4/4, quarter = 135, 56 bars, repeats written out): the riff note for note;
 * the chorus, bridge and breakdown power chords as their roots; the held
 * pre-chorus chords as eighth-note arpeggios. Played a minor third under
 * three octaves up (C# minor), so the low E3 and the top E5 both fit in
 * 1..4.5 kHz. */
#undef LO
#undef SHIFT
#define LO    E3
#define SHIFT 33

#define PH_RIFF1   N(E4,_4), N(E4,_8), N(B4,_16), N(B4,_16), N(B4,_8), N(C5,_8), N(B4,_8), N(A4,_8)
#define PH_RIFF2   N(G4,_4), N(G4,_8), N(F4,_16), N(F4,_16), N(F4,_8), N(F4,_8), N(F4,_8), N(G4,_8)
#define PH_RIFF2B  R(_8), N(G4,_8), R(_8), N(F4,_16), N(F4,_16), N(F4,_8), N(F4,_8), N(F4,_8), N(G4,_8)
#define PH_VERSE   PH_RIFF1, PH_RIFF2B
/* E5 B5 B5 C5 B5 A5 | G5 G5 F5 F5 F5 F5 G5 */
#define PH_CHORUS  N(E3,_4), N(E3,_8), N(B3,_8), N(B3,_8), N(C4,_8), N(B3,_8), N(A3,_8),   \
                   N(G3,_4), N(G3,_8), N(F3,_8), N(F3,_8), N(F3,_8), N(F3,_8), N(G3,_8)
#define PH_ARP(a, b, c)  N(a,_8), N(b,_8), N(c,_8), N(b,_8)
#define PH_HOLD(a, b, c) PH_ARP(a, b, c), PH_ARP(a, b, c), PH_ARP(a, b, c), PH_ARP(a, b, c)
#define PH_BREAK   N(E3,_8), N(E3,_8), R(_2), N(E3,_8), N(E3,_8), R(_1)
#define PH_HIT1    N(E3,_8), N(E3,_8), R(_8), N(E3,_16), N(E3,_16), N(E3,_8), N(E3,_8), R(_4)
#define PH_HIT2    N(E3,_8), N(E3,_8), R(_8), N(E3,_16), N(E3,_16), N(E3,_8), N(F3,_8), N(G4,_4)

static const uint8_t k_place_for_my_head[] =
{
  PH_RIFF1, PH_RIFF2, PH_RIFF1, PH_RIFF2,                                 /* 1-4 */
  PH_RIFF1, PH_RIFF2, PH_RIFF1, PH_RIFF2,                                 /* 1-4 again */
  PH_VERSE, PH_VERSE, PH_VERSE, PH_VERSE, PH_VERSE,                       /* 5-14 verse */
  PH_CHORUS, PH_CHORUS, PH_CHORUS, PH_CHORUS,                             /* 15-18 chorus, twice */
  PH_VERSE, PH_VERSE, PH_VERSE, PH_VERSE,                                 /* 19-26 */
  PH_HOLD(E4, B4, E5), PH_HOLD(D4, A4, D5), PH_HOLD(E3, B3, E4),          /* 27-32 pre-chorus */
  PH_HOLD(A3, D4, A4), PH_HOLD(E4, B4, E5), PH_HOLD(D4, A4, D5),          /* 33-38 */
  PH_CHORUS, PH_CHORUS, PH_CHORUS, PH_CHORUS,                             /* 39-42 chorus, twice */
  PH_BREAK, PH_BREAK, PH_BREAK, PH_BREAK,                                 /* 43-46 breakdown, twice */
  PH_CHORUS, PH_CHORUS, PH_CHORUS, PH_CHORUS,                             /* 47-50 bridge, twice */
  PH_HIT1, PH_HIT2, PH_HIT1, PH_HIT2,                                     /* 51-54 last chorus */
  PH_HIT1, PH_HIT2, PH_HIT1, PH_HIT2,                                     /* 51-54 again */
  N(E3,_8), N(E3,_8), R(_4), R(_2),                                       /* 55 */
};
#undef PH_RIFF1
#undef PH_RIFF2
#undef PH_RIFF2B
#undef PH_VERSE
#undef PH_CHORUS
#undef PH_ARP
#undef PH_HOLD
#undef PH_BREAK
#undef PH_HIT1
#undef PH_HIT2

/* ===================================================== 4. 21 Guns
 * Green Day, 2009. Vocal line from the piano/vocal/guitar score Nika sent
 * (F major, 4/4, moderately slow, quarter = 84, 80 bars): intro, both
 * verses and choruses (the repeat written out), bridge, the piano interlude
 * an octave up, the quiet verse and the last choruses. Two octaves up. */
#undef LO
#undef SHIFT
#define LO    D4
#define SHIFT 24

#define GN_INTRO  N(F4,_2), N(D4,_2), N(A4,_2), N(E4,_2), N(F4,_2), N(D4,_2), N(A4,_2), N(E4,_2)
#define GN_DO     R(_4), N(F4,_8), N(F4,_8), N(D5,_4), N(D5,_8), N(C5,_8)        /* Do you know what's worth */
#define GN_FIGHT1 N(C5,_8), N(As4,_8), N(A4,_8), N(G4,_4d), R(_4)                 /* fighting for */
#define GN_WHEN   R(_4), N(F4,_8), N(F4,_8), N(D5,_4), N(D5,_4)                   /* when it's not worth */
#define GN_DYING  N(A4,_8), N(As4,_8), N(C5,_8), N(G4,_4d), R(_4)                 /* dying for? */
#define GN_AWAY   N(C5,_8), N(As4,_8), N(A4,_8), N(G4,_4), R(_8), N(A4,_16), N(G4,_8), N(G4,_16) /* breath away, and you feel */
#define GN_SUFF   TIE(_8), N(F4,_8), N(F4,_8), N(D4,_8), N(F4,_8), N(D4,_8), N(A4,_8), N(A4,_8)   /* yourself suffocating? */
#define GN_ONE    N(F4,_4), R(_4), N(A4,_8), N(As4,_8), N(C5,_8), N(F5,_8)        /* One, twenty-one guns */
#define GN_LAY    TIE(_4), R(_4), N(C5,_8), N(A4,_8), N(F4,_8), N(C5,_8)          /* lay down your arms */
#define GN_GIVE   N(D5,_4), R(_4), N(C5,_8), N(As4,_8), N(A4,_8), N(G4,_8)        /* give up the */
#define GN_FIGHT  N(A4,_8), N(G4,_4d), R(_2)                                      /* fight */
#define GN_YOU    N(A4,_8), N(G4,_4d), R(_4), N(A4,_16), N(G4,_8), N(G4,_16),     /* sky, you and */ \
                  TIE(_8), N(F4,_4d), TIE(_4), R(_4)                              /* I */
#define GN_TRY    R(_4), N(D5,_8), N(E5,_8), N(F5,_4), N(D5,_8), N(C5,_8)         /* Did you try to */
#define GN_PNO_A  N(F5,_8), N(D5,_8), N(F5,_8), N(D5,_8), N(E5,_4), N(F5,_8), N(D5,_8)
#define GN_PNO_B  TIE(_8), N(As4,_8), N(D5,_8), N(As4,_8), N(C5,_8), N(A4,_8), N(F4,_4)
#define GN_PNO_C  N(E5,_4), N(E5,_4), N(E5,_8), N(F5,_8), N(G5,_4)
#define GN_VERSE  GN_DO, GN_FIGHT1, GN_WHEN, GN_DYING, GN_WHEN, GN_AWAY, GN_SUFF, \
                  TIE(_8), N(G4,_4d), R(_2),                                      /* 12: -ing? */ \
                  R(_4), N(F4,_8), N(F4,_8), N(C5,_8), N(D5,_8), N(D5,_8), N(C5,_8), /* Does the pain weigh */ \
                  GN_FIGHT1,                                                      /* out the pride? */ \
                  R(_4), N(F4,_8), N(F4,_8), N(D5,_4), N(D5,_8), N(D5,_8),        /* And you look for a */ \
                  GN_DYING,                                                       /* place to hide? */ \
                  R(_4), N(F4,_8), N(F4,_8), N(F5,_4), N(D5,_8), N(C5,_8),        /* Did someone break your */ \
                  GN_AWAY,                                                        /* heart inside? You're in */ \
                  TIE(_8), N(F4,_4d), R(_2),                                      /* ruins */ \
                  R(_1)
#define GN_CHORUS GN_ONE, GN_LAY, GN_GIVE, GN_FIGHT, GN_ONE, GN_LAY, GN_GIVE, GN_YOU

static const uint8_t k_21_guns[] =
{
  GN_INTRO,                                                               /* 1-4 */
  GN_VERSE, GN_CHORUS, R(_1),                                             /* 5-30 */
  GN_VERSE, GN_CHORUS, R(_1),                                             /* 5-29, 31 */
  /* bridge */
  GN_TRY, GN_FIGHT1,                                                      /* 32-33 live on your own */
  R(_4), N(D5,_8), N(E5,_8), N(F5,_4), N(D5,_8), N(D5,_8),                /* 34 when you burned down the */
  N(C5,_4), N(C5,_8), N(C5,_8), N(Cs5,_4), R(_4),                         /* 35 house and home? */
  GN_TRY,                                                                 /* 36 Did you stand too */
  N(C5,_8), N(C5,_8), N(C5,_8), N(C5,_8), N(Cs5,_8), R(_8), N(C5,_16), N(C5,_8), N(D5,_16), /* 37 close to the fire? Like a */
  TIE(_8), N(D5,_8), N(D5,_8), N(C5,_8), N(D5,_4), N(F5,_8), N(F5,_8),    /* 38 liar looking for forgive- */
  TIE(_8), N(E5,_4), R(_8), N(D5,_4), N(E5,_8), N(F5,_8),                 /* 39 -ness from a stone */
  TIE(_2d), R(_4),                                                        /* 40 */
  /* piano interlude, an octave up */
  GN_PNO_A, GN_PNO_B, GN_PNO_C,                                           /* 41-43 */
  N(F4,_8), N(C5,_8), N(A5,_8), N(F5,_8), N(G5,_4), N(A5,_8), N(F5,_8),   /* 44 */
  TIE(_8), N(D5,_8), N(F5,_8), N(D5,_8), N(E5,_4), N(F5,_8), N(D5,_8),    /* 45 */
  GN_PNO_B, GN_PNO_C,                                                     /* 46-47 */
  N(As4,_8), N(D5,_8), N(F5,_8), N(As4,_8), N(C5,_8), N(A4,_8), N(F4,_4), /* 48 */
  N(E5,_4), N(Cs5,_4), N(E5,_4), N(Cs5,_4),                               /* 49 (A major) */
  GN_INTRO,                                                               /* 50-53 */
  /* quiet verse */
  GN_DO, GN_FIGHT1,                                                       /* 54-55 When it's time to live and let die */
  GN_DO, GN_DYING,                                                        /* 56-57 and you can't get another try */
  R(_4), N(D5,_8), N(E5,_8), N(F5,_4), N(D5,_8), N(D5,_8),                /* 58 something inside this */
  GN_AWAY,                                                                /* 59 heart has died, you're in */
  TIE(_8), N(F4,_4d), R(_2),                                              /* 60 ruins */
  R(_1),                                                                  /* 61 */
  /* last choruses */
  GN_ONE, GN_LAY, GN_GIVE, GN_FIGHT, GN_ONE, GN_LAY, GN_GIVE, GN_FIGHT,   /* 62-69 */
  GN_ONE, GN_LAY, GN_GIVE, GN_FIGHT, GN_ONE,                              /* 70-74 */
  N(G5,_8), N(F5,_8), R(_4), N(C5,_8), N(A4,_8), N(F4,_8), N(C5,_8),      /* 75 throw up your arms */
  GN_GIVE, GN_YOU,                                                        /* 76-78 into the sky, you and I */
};
#undef GN_INTRO
#undef GN_DO
#undef GN_FIGHT1
#undef GN_WHEN
#undef GN_DYING
#undef GN_AWAY
#undef GN_SUFF
#undef GN_ONE
#undef GN_LAY
#undef GN_GIVE
#undef GN_FIGHT
#undef GN_YOU
#undef GN_TRY
#undef GN_PNO_A
#undef GN_PNO_B
#undef GN_PNO_C
#undef GN_VERSE
#undef GN_CHORUS

/* ===================================================== 5. Selfless
 * The Strokes, 2020. From the piano arrangement Nika sent (Anthony Ty, E
 * major, 4/4, 109 bars): the arpeggio intro, the verse melody (left hand in
 * verse 1) an octave up, and the top line of the choruses. Grace notes are
 * left out and the last five-bar hold is two bars. About 122 bpm, the
 * record's tempo. Played in C# (E + 21) so the top E6 stays under 4.5 kHz. */
#undef LO
#undef SHIFT
#define LO    E4
#define SHIFT 21

#define SF_ARP    N(A4,_8), N(Cs5,_8), N(Fs5,_8), N(A4,_8), N(Cs5,_8), N(Fs5,_8), N(A4,_8), N(Cs5,_8), \
                  N(A4,_8), N(Ds5,_8), N(Fs5,_8), N(A4,_8), N(Ds5,_8), N(Fs5,_8), N(A4,_8), N(Ds5,_8), \
                  N(B4,_8), N(E5,_8), N(Gs5,_8), N(B4,_8), N(E5,_8), N(Gs5,_8), N(B4,_8), N(E5,_8),    \
                  N(B4,_8), N(Ds5,_8), N(Gs5,_8), N(B4,_8), N(Ds5,_8), N(Gs5,_8), N(B4,_8), N(Ds5,_8)
/* verse phrase: "... | E E F# G# G# | (hold) F# | . E D# C#" (bars 10-12) */
#define SF_RISE   TIE(_8), N(E5,_4), N(Fs5,_4), N(Gs5,_4), N(Gs5,_8),           \
                  TIE(_2d), TIE(_8), N(Fs5,_8),                                 \
                  TIE(_4d), R(_8), N(E5,_8), N(Ds5,_4), N(Cs5,_8)
#define SF_CH_A   N(Cs5,_4d), N(Ds5,_4d), N(E5,_4), N(Ds5,_2d), R(_8), N(B4,_8)
#define SF_CH_B   N(E5,_4d), N(Fs5,_4d), N(Gs5,_4), N(Fs5,_4d), N(Gs5,_16), N(Fs5,_16), N(E5,_4d), R(_8)
#define SF_CHORUS SF_CH_A, SF_CH_B, SF_CH_A, SF_CH_B
#define SF_HIGH   N(Cs5,_4d), N(A5,_4d), N(Gs5,_4),                             \
                  N(Ds5,_2d), R(_8), N(E6,_8),                                  \
                  N(E6,_8), N(B5,_4), N(B5,_4), N(Gs5,_4), N(Cs6,_8),           \
                  TIE(_8), N(B5,_2), R(_8), R(_4)
#define SF_RUN_A  N(Fs5,_8), N(Fs5,_8), N(E5,_8), N(Ds5,_8), N(E5,_8), N(Fs5,_8), N(E5,_8), N(Ds5,_8)
#define SF_RUN_B  N(E5,_8), N(E5,_8), N(Ds5,_8), N(Cs5,_8), N(Ds5,_8), N(E5,_8), N(Ds5,_8), N(Cs5,_8)
#define SF_SING   TIE(_4d), N(Fs5,_8), N(Gs5,_8), N(A5,_4)
#define SF_WAIT   TIE(_4d), R(_8), N(Gs5,_8), N(A5,_4), N(B5,_8)
#define SF_DOWN   TIE(_8), N(A5,_4), N(Gs5,_4), N(Fs5,_4), N(A5,_8)

static const uint8_t k_selfless[] =
{
  SF_ARP, SF_ARP,                                                         /* 1-8 */
  /* verse 1 */
  R(_2), N(E5,_4), N(E5,_8), N(E5,_8),                                    /* 9 */
  SF_RISE,                                                                /* 10-12 */
  TIE(_8), R(_8), R(_4), N(E5,_4), N(E5,_8), N(Ds5,_8),                   /* 13 */
  TIE(_8), N(Cs5,_4), N(Ds5,_4), N(E5,_4), N(E5,_8),                      /* 14 */
  TIE(_16), N(Cs5,_16), N(B4,_2), R(_8), R(_4),                           /* 15 */
  R(_1),                                                                  /* 16 */
  SF_CHORUS, SF_HIGH,                                                     /* 17-28 */
  /* bridge */
  N(Gs5,_4d), N(Fs5,_4d), N(Gs5,_8), N(Ds5,_8),                           /* 29 */
  TIE(_2), R(_2),                                                         /* 30 */
  SF_RUN_A, SF_RUN_B, N(Fs5,_1),                                          /* 31-33 */
  N(Ds5,_2d), R(_8), N(E5,_8),                                            /* 34 */
  TIE(_8), N(Ds5,_8), N(Cs5,_2), R(_4),                                   /* 35 */
  N(E5,_4), N(Cs5,_4), N(E5,_4), N(Cs5,_8), N(A5,_8),                     /* 36 */
  TIE(_4d), N(A4,_8), N(B5,_4d), N(A5,_8),                                /* 37 */
  N(Ds5,_1),                                                              /* 38 */
  SF_RUN_A, SF_RUN_B, N(Fs5,_1), N(Ds5,_1), N(Cs5,_1), TIE(_1),           /* 39-44 */
  SF_ARP, SF_ARP,                                                         /* 45-52 */
  /* verse 2 */
  N(Ds5,_4), R(_4), N(E5,_4), N(E5,_8), N(E5,_8),                         /* 53 */
  SF_RISE,                                                                /* 54-56 */
  TIE(_8), R(_8), R(_4), N(E5,_4), N(E5,_8), N(E5,_8),                    /* 57 */
  SF_RISE,                                                                /* 58-60 */
  TIE(_8), R(_8), R(_4), N(E5,_4), N(E5,_8), N(Ds5,_8),                   /* 61 */
  TIE(_8), N(Ds5,_4), N(Ds5,_4), N(E5,_4), N(E5,_8),                      /* 62 */
  N(Cs5,_8), N(B4,_2), R(_4), N(Gs4,_8),                                  /* 63 */
  N(Fs4,_4d), N(E4,_4), R(_8), R(_4),                                     /* 64 */
  SF_CHORUS, SF_HIGH,                                                     /* 65-76 */
  SF_CH_A,                                                                /* 77-78 */
  /* outro */
  N(B5,_8), N(A5,_8), N(Gs5,_8), N(Fs5,_8), N(Gs5,_8), N(Fs5,_8), N(E5,_8), N(Ds5,_8), /* 79 */
  N(E5,_8), N(E5,_8), N(Cs5,_2d),                                         /* 80 */
  N(Cs5,_4), N(B4,_4), N(B4,_4), N(Gs4,_8), N(Cs5,_8),                    /* 81 */
  TIE(_8), N(B4,_4), N(B4,_8), N(Gs4,_4d), N(Gs4,_8),                     /* 82 */
  N(Cs5,_4), N(B4,_4), N(B4,_4), N(Gs4,_8), N(Gs4,_8),                    /* 83 */
  TIE(_8), N(Gs4,_4), N(Cs5,_2), R(_8),                                   /* 84 */
  N(Cs6,_4), N(B5,_4), N(B5,_4), N(Gs5,_8), N(Cs6,_8),                    /* 85 */
  TIE(_8), N(B5,_4), N(B5,_8), N(Gs5,_4d), N(Gs4,_8),                     /* 86 */
  N(Cs6,_4), N(B5,_4), N(B5,_4), N(Gs5,_8), N(A5,_8),                     /* 87 */
  TIE(_8), N(Gs5,_4), N(Cs5,_4), N(Gs5,_16), N(A5,_16), N(Fs5,_4),        /* 88 */
  TIE(_4d), R(_8), N(Gs5,_8), N(A5,_4), N(A5,_8),                         /* 89 */
  SF_WAIT, SF_DOWN,                                                       /* 90-91 */
  SF_SING, N(Fs5,_8), SF_SING, N(A5,_8),                                  /* 92-93 */
  SF_WAIT, SF_DOWN,                                                       /* 94-95 */
  TIE(_4d), R(_8), R(_2),                                                 /* 96 */
  N(E5,_2), N(E5,_8), N(Ds5,_8), N(E5,_8), N(Ds5,_8),                     /* 97 */
  TIE(_2d), R(_8), N(E6,_8),                                              /* 98 */
  TIE(_2), N(E6,_8), N(Ds6,_8), N(E6,_8), N(Ds6,_8),                      /* 99 */
  N(Cs6,_2), N(A4,_8), R(_8), R(_4),                                      /* 100 */
  N(Cs5,_4d), N(Cs5,_4d), N(Cs5,_4),                                      /* 101 */
  N(B4,_4d), N(B4,_4d), N(B4,_4), N(B4,_4d), N(B4,_4d), N(B4,_4),         /* 102-103 */
  N(Cs5,_1), TIE(_1),                                                     /* 104-105 */
};
#undef SF_ARP
#undef SF_RISE
#undef SF_CH_A
#undef SF_CH_B
#undef SF_CHORUS
#undef SF_HIGH
#undef SF_RUN_A
#undef SF_RUN_B
#undef SF_SING
#undef SF_WAIT
#undef SF_DOWN

/* ===================================================== 6. Ode to the Mets
 * The Strokes, 2020. From the piano arrangement Nika sent (Bryson
 * Jeppesen, E major, quarter = 92, 125 bars): the intro arpeggio, the
 * left-hand riff an octave up, then the top line. The 12/8 bars' quarter
 * triplets are played as dotted eighth, dotted eighth, eighth. Played in
 * G (E + 27) so the low A3 stays over 1 kHz. */
#undef LO
#undef SHIFT
#define LO    A3
#define SHIFT 27

#define OM_ARP    N(E4,_8), N(A4,_8), N(E4,_8), N(A4,_8), N(E4,_8), N(A4,_8), N(E4,_8), N(A4,_8),     \
                  N(Ds4,_8), N(A4,_8), N(Ds4,_8), N(A4,_8), N(Ds4,_8), N(A4,_8), N(Ds4,_8), N(A4,_8), \
                  N(Ds4,_8), N(Gs4,_8), N(Ds4,_8), N(Gs4,_8), N(Ds4,_8), N(Gs4,_8), N(Ds4,_8), N(Gs4,_8)
#define OM_ARP_C  N(Cs4,_8), N(Gs4,_8), N(Cs4,_8), N(Gs4,_8)
#define OM_PICK   N(E4,_8), N(Fs4,_8), N(Gs4,_8), N(A4,_8)
/* the riff, each bar a held note tied over from the last eighth */
#define OM_R1     TIE(_2), N(A4,_8), N(Gs4,_8), N(Fs4,_8), N(Ds4,_8)
#define OM_R2     TIE(_2), N(Ds4,_8), N(E4,_8), N(Fs4,_8), N(Gs4,_8)
#define OM_R3     TIE(_2), N(Gs4,_8), N(Fs4,_8), N(E4,_8), N(Cs4,_8)
#define OM_R4     TIE(_2), OM_PICK
#define OM_RIFF   OM_R1, OM_R2, OM_R3, OM_R4
#define OM_DS     TIE(_2), N(Ds4,_8), N(Ds4,_8), N(Ds4,_8), N(Ds4,_8)
#define OM_SAY    TIE(_8), N(Ds4,_4d), N(Ds4,_8), N(Fs4,_8), N(Ds4,_8), N(E4,_8)
#define OM_DOWN   TIE(_8), N(Ds4,_16), N(Cs4,_4), TIE(_16)
#define OM_UP     TIE(_16), N(Ds4,_16), N(Cs4,_4d), OM_PICK
#define OM_G27    TIE(_8), N(Gs4,_4d), N(Gs4,_8), N(Fs4,_8), N(E4,_8), N(Cs4,_8)
#define OM_LOUD   TIE(_4), N(E5,_8), N(Cs5,_8), N(E5,_8), N(Cs5,_8), N(E5,_4)
#define OM_HOLD   N(Fs4,_2d), N(Gs4,_8), N(Ds4,_8),                             \
                  TIE(_2d), N(Ds4,_8), N(Fs4,_8), TIE(_2d), N(Ds4,_8), N(E4,_8), \
                  TIE(_2d), N(Ds4,_8), N(Fs4,_8), TIE(_2d), N(Gs4,_8), N(Ds4,_8), \
                  TIE(_2d), N(Ds4,_8), N(Fs4,_8), TIE(_2d), N(Ds4,_8), N(E4,_8)
#define OM_WALK   N(Cs4,_4), N(Ds4,_8), N(E4,_4), N(Ds4,_4), N(Cs4,_8)
#define OM_WALK5  N(Cs5,_4), N(Ds5,_8), N(E5,_4), N(Ds5,_4), N(Cs5,_8)
#define OM_TRIP   N(Gs4,_8d), N(Fs4,_8d), N(Gs4,_8), N(A4,_8d), N(Gs4,_8d), N(Fs4,_8), N(E4,_2), \
                  N(Ds4,_2), N(Cs4,_2), N(Ds4,_2)
#define OM_TRIP5  N(Gs5,_8d), N(Fs5,_8d), N(Gs5,_8), N(A5,_8d), N(Gs5,_8d), N(Fs5,_8), N(E5,_2), \
                  N(Ds5,_2), N(Cs5,_2), N(Ds5,_2)

static const uint8_t k_ode_to_the_mets[] =
{
  OM_ARP, OM_ARP_C, OM_ARP_C,                                             /* 1-4 */
  OM_ARP, OM_ARP_C, OM_PICK,                                              /* 5-8 */
  OM_RIFF,                                                                /* 9-12 */
  OM_R1, OM_R2, OM_R3,                                                    /* 13-15 */
  TIE(_2), N(Cs4,_8), N(Cs4,_8), N(Cs4,_8), N(Cs4,_8),                    /* 16 */
  /* verse */
  TIE(_2), N(Cs4,_8), N(Cs4,_8), N(Cs4,_8), N(Ds4,_8),                    /* 17 */
  OM_DS, OM_SAY,                                                          /* 18-19 */
  OM_DOWN, N(E4,_8), N(E4,_8), N(E4,_8), N(E4,_8),                        /* 20 */
  TIE(_2), N(E4,_8), N(E4,_8), N(E4,_8), N(Ds4,_8),                       /* 21 */
  OM_DS, OM_SAY,                                                          /* 22-23 */
  OM_DOWN, OM_PICK,                                                       /* 24 */
  OM_R1, OM_R2, OM_G27,                                                   /* 25-27 */
  TIE(_2), N(Cs4,_8), N(Ds4,_8), N(E4,_8), N(A3,_8),                      /* 28 */
  TIE(_8), N(A3,_4d), N(A3,_8), N(B3,_8), N(E4,_8), N(Ds4,_8),            /* 29 */
  OM_DS, OM_SAY, OM_UP,                                                   /* 30-32 */
  OM_R1, OM_R2, OM_R3, OM_R4,                                             /* 33-36 */
  TIE(_1),                                                                /* 37 Drums please, Fab */
  R(_2), R(_8), N(Gs4,_8), N(Fs4,_16), N(Gs4,_16), N(Gs4,_8),             /* 38 */
  TIE(_16), N(Fs4,_16), N(Gs4,_4d), N(Gs4,_4), N(Fs4,_16), N(E4,_16), N(Ds4,_8), /* 39 */
  N(E4,_16), N(Ds4,_16), N(Cs4,_4d), N(Cs4,_8), N(Ds4,_8), N(E4,_8), N(A3,_8), /* 40 */
  TIE(_2), N(A3,_8), N(B3,_8), N(E4,_8), N(Ds4,_8),                       /* 41 */
  TIE(_4d), N(Ds4,_16), N(Cs4,_16), N(Ds4,_8), N(Ds4,_8), N(Ds4,_8), N(Ds4,_8), /* 42 */
  OM_SAY, OM_UP,                                                          /* 43-44 */
  OM_R1, OM_R2, OM_R3,                                                    /* 45-47 */
  /* chorus */
  OM_LOUD,                                                                /* 48 */
  N(E5,_4), N(E5,_4), N(E5,_8), N(E5,_4), N(Ds5,_8),                      /* 49 */
  TIE(_4), N(Fs5,_4), N(Fs5,_4), N(Fs5,_4),                               /* 50 */
  N(Fs5,_4), N(Gs5,_4), N(Gs5,_4), N(Gs5,_4),                             /* 51 */
  N(Gs5,_4d), N(Gs5,_8), N(Gs5,_8), N(Gs5,_8), N(Gs5,_8), N(Gs5,_8),      /* 52 */
  TIE(_4d), N(Fs5,_8), N(Gs5,_16), N(Fs5,_8d), N(Gs5,_8), N(Gs5,_8),      /* 53 */
  TIE(_4d), N(Ds5,_8), N(Gs5,_8), N(Gs5,_16), N(Fs5,_16), N(Gs5,_16), N(Fs5,_16), N(Gs5,_8), /* 54 */
  TIE(_2), N(Gs5,_8), N(Fs5,_16), N(E5,_16), N(Ds5,_8), N(E5,_16), N(Ds5,_16), /* 55 */
  N(Cs5,_1),                                                              /* 56 */
  OM_HOLD,                                                                /* 57-63 */
  TIE(_2), OM_PICK,                                                       /* 64 */
  OM_R1, OM_R2, OM_R3, OM_R4,                                             /* 65-68 */
  OM_R1, OM_R2, OM_R3,                                                    /* 69-71 */
  /* verse 2 */
  TIE(_2), N(Cs4,_8), N(Cs4,_8), N(Cs4,_8), N(Cs4,_8),                    /* 72 */
  TIE(_2), N(Cs4,_8), N(Cs4,_8), N(Cs4,_8), N(Ds4,_8),                    /* 73 */
  TIE(_2), N(Gs4,_8), N(Fs4,_8), N(Gs4,_8), N(Gs4,_16), N(Fs4,_16),       /* 74 */
  N(Gs4,_2), N(Gs4,_8), N(Fs4,_16), N(E4,_16), N(Ds4,_8), N(E4,_16), N(Ds4,_16), /* 75 */
  N(Cs4,_2), N(B4,_8), N(B4,_8), N(B4,_8), N(Cs5,_8),                     /* 76 */
  TIE(_2), N(Cs5,_8), N(Cs5,_8), N(Cs5,_8), N(Ds5,_8),                    /* 77 */
  TIE(_2), N(Ds5,_8), N(Ds5,_8), N(Ds5,_8), N(Ds5,_8),                    /* 78 */
  TIE(_8), N(Ds5,_4d), N(Ds5,_8), N(Fs5,_8), N(Ds5,_8), N(E5,_8),         /* 79 */
  TIE(_16), N(Ds5,_16), N(Cs5,_4d), OM_PICK,                              /* 80 */
  OM_R1, OM_R2, OM_G27,                                                   /* 81-83 */
  /* chorus 2 */
  OM_LOUD,                                                                /* 84 */
  N(E5,_4), N(E5,_8), N(E5,_8), N(E5,_8), N(E5,_8), N(Ds5,_8), N(Ds5,_8), /* 85 */
  TIE(_4), N(Fs5,_8), N(Ds5,_8), N(Fs5,_4), N(Fs5,_8), N(Ds5,_8),         /* 86 */
  N(Fs5,_4), N(Gs5,_4), N(Gs5,_4), N(Gs5,_4),                             /* 87 */
  N(Gs5,_1),                                                              /* 88 */
  OM_HOLD,                                                                /* 89-95 */
  TIE(_1),                                                                /* 96 */
  /* outro */
  N(E4,_2), N(Ds4,_2), OM_WALK, N(E4,_2), N(Ds4,_2), OM_WALK,             /* 97-100 */
  N(Gs4,_2), N(Fs4,_2),                                                   /* 101 */
  OM_TRIP,                                                                /* 102-103 (12/8) */
  N(E5,_2), N(Ds5,_2), OM_WALK5, N(E5,_2), N(Ds5,_2),                     /* 104-106 */
  N(Cs5,_4), N(Ds5,_8), N(E5,_4), N(Ds5,_8), N(Cs5,_8), N(Cs5,_8),        /* 107 */
  N(Gs5,_2), N(Fs5,_2),                                                   /* 108 */
  N(Fs5,_8d), N(Gs5,_8d), N(A5,_8), TIE(_8d), N(Gs5,_8d), N(Fs5,_8), N(E5,_2), /* 109 (12/8) */
  N(Ds5,_2), N(Cs5,_2), N(Ds5,_2),                                        /* 110 (12/8) */
  N(E5,_2), N(Ds5,_2), OM_WALK5, N(E5,_2), N(Ds5,_2), OM_WALK5,           /* 111-114 */
  N(Gs5,_2), N(Fs5,_2),                                                   /* 115 */
  OM_TRIP5,                                                               /* 116-117 (12/8) */
  N(E5,_2), N(Ds4,_2), OM_WALK, N(E4,_2), N(Ds4,_2), OM_WALK,             /* 118-121 */
  N(Gs4,_2), N(Fs4,_2),                                                   /* 122 */
  OM_TRIP,                                                                /* 123-124 (12/8) */
  N(E4,_1), TIE(_2),                                                      /* 125 (12/8) */
};
#undef OM_ARP
#undef OM_ARP_C
#undef OM_PICK
#undef OM_R1
#undef OM_R2
#undef OM_R3
#undef OM_R4
#undef OM_RIFF
#undef OM_DS
#undef OM_SAY
#undef OM_DOWN
#undef OM_UP
#undef OM_G27
#undef OM_LOUD
#undef OM_HOLD
#undef OM_WALK
#undef OM_WALK5
#undef OM_TRIP
#undef OM_TRIP5

/* ===================================================== catalogue */
#undef LO
#undef SHIFT

/* ===================================================== Golden fanfare
 * A short original fanfare for the golden birthday's crowning (written in
 * C, sounds in F, 1-4.2 kHz). */
#undef LO
#undef SHIFT
#define LO    G4
#define SHIFT 17
static const uint8_t k_fanfare[] =
{
  N(G4,_16), N(C5,_16), N(E5,_16), N(G5,_8d), N(E5,_16), N(G5,_2), R(_8),
  N(A4,_16), N(D5,_16), N(F5,_16), N(A5,_8d), N(F5,_16), N(A5,_2), R(_8),
  N(G5,_16), N(G5,_16), N(G5,_16), N(C6,_4), N(B5,_16), N(C6,_16), N(D6,_16), N(E6,_4),
  N(D6,_16), N(E6,_16), N(F6,_16), N(G6,_2d),
};

#define SONG_AT(title, arr, lo, shift, ms, beat) \
  { title, arr, (uint16_t)sizeof(arr), ms, (uint8_t)((lo) + (shift)), beat }

static const SongDef k_songs[SONG_COUNT] =
{
  [SONG_LONELY_DAY]         = SONG_AT("Lonely Day",          k_lonely_day,         E4,  23, 132U, 6U),
  [SONG_HAPPY_BIRTHDAY]     = SONG_AT("Happy Birthday",      k_happy_birthday,     G4,  24, 150U, 4U),
  [SONG_JINGLE_BELLS]       = SONG_AT("Jingle Bells",        k_jingle_bells,       G4,  24, 115U, 4U),
  [SONG_WE_WISH_YOU]        = SONG_AT("We Wish You",         k_we_wish_you,        D4,  29, 107U, 4U),
  [SONG_LAST_CHRISTMAS]     = SONG_AT("Last Christmas",      k_last_christmas,     A4,  24, 139U, 4U),
  [SONG_CAROL_OF_THE_BELLS] = SONG_AT("Carol of the Bells",  k_carol_of_the_bells, G4,  24, 90U,  4U),
  [SONG_DECK_THE_HALLS]     = SONG_AT("Deck the Halls",      k_deck_the_halls,     B4,  17, 125U, 4U),
  [SONG_SANTA_CLAUS]        = SONG_AT("Santa Claus",         k_santa_claus,        B3,  36, 110U, 4U),
  [SONG_BEST_OF_BOTH]       = SONG_AT("Best of Both Worlds", k_best_of_both,       A3,  36, 121U, 4U),
  [SONG_NO_SURPRISES]       = SONG_AT("No Surprises",        k_no_surprises,       G4,  23, 197U, 4U),
  [SONG_I_WANNA_BE_YOURS]   = SONG_AT("I Wanna Be Yours",    k_i_wanna_be_yours,   F3,  36, 112U, 8U),
  [SONG_PLACE_FOR_MY_HEAD]  = SONG_AT("A Place for My Head", k_place_for_my_head,  E3,  33, 111U, 4U),
  [SONG_21_GUNS]            = SONG_AT("21 Guns",             k_21_guns,            D4,  24, 179U, 4U),
  [SONG_SELFLESS]           = SONG_AT("Selfless",            k_selfless,           E4,  21, 123U, 4U),
  [SONG_ODE_TO_THE_METS]    = SONG_AT("Ode to the Mets",     k_ode_to_the_mets,    A3,  27, 163U, 4U),
  [SONG_FANFARE]            = SONG_AT("Golden Fanfare",      k_fanfare,            G4,  17, 95U,  4U),
};

/* Titles for every id, also the ones left out (no data: song_def NULL). */
static const char *const k_titles[SONG_COUNT] =
{
  "Lonely Day", "Happy Birthday", "Jingle Bells", "We Wish You", "Last Christmas",
  "Carol of the Bells", "All I Want", "Feliz Navidad", "Deck the Halls", "Let It Snow",
  "Santa Claus", "Best of Both Worlds", "No Surprises", "21 Guns", "Selfless",
  "Ode to the Mets", "I Wanna Be Yours", "A Place for My Head", "Golden Fanfare",
};

/* New Year rotation, in the priority order. */
static const uint8_t k_xmas[] =
{
  SONG_JINGLE_BELLS, SONG_WE_WISH_YOU, SONG_LAST_CHRISTMAS, SONG_CAROL_OF_THE_BELLS,
  SONG_DECK_THE_HALLS, SONG_SANTA_CLAUS,
};

#if CFG_MENU_ALL_SONGS
/* Listening build (make app SONGS=all): every song in the Music menu. */
static const uint8_t k_menu[] =
{
  SONG_LONELY_DAY, SONG_NO_SURPRISES, SONG_I_WANNA_BE_YOURS, SONG_PLACE_FOR_MY_HEAD, SONG_21_GUNS, SONG_BEST_OF_BOTH, SONG_SELFLESS,
  SONG_ODE_TO_THE_METS, SONG_HAPPY_BIRTHDAY,
  SONG_JINGLE_BELLS, SONG_WE_WISH_YOU, SONG_LAST_CHRISTMAS, SONG_CAROL_OF_THE_BELLS,
  SONG_DECK_THE_HALLS, SONG_SANTA_CLAUS,
};
#else
static const uint8_t k_menu[] =
{
  SONG_LONELY_DAY, SONG_NO_SURPRISES, SONG_I_WANNA_BE_YOURS, SONG_PLACE_FOR_MY_HEAD, SONG_21_GUNS, SONG_BEST_OF_BOTH, SONG_SELFLESS,
  SONG_ODE_TO_THE_METS,
};
#endif

const SongDef *song_def(SongId id)
{
  if ((unsigned)id >= (unsigned)SONG_COUNT) { return NULL; }
  return (k_songs[id].notes != NULL) ? &k_songs[id] : NULL;
}

const char *song_title(SongId id)
{
  return ((unsigned)id < (unsigned)SONG_COUNT) ? k_titles[id] : "";
}

uint32_t song_length_ms(SongId id)
{
  const SongDef *d = song_def(id);
  uint32_t n16 = 0U;
  if (d == NULL) { return 0U; }
  for (uint16_t i = 0U; i < d->count; i++) { n16 += song_ev_dur16(d->notes[i]); }
  return n16 * d->sixteenth_ms;
}

uint8_t song_menu_count(void)       { return (uint8_t)sizeof(k_menu); }
SongId  song_menu_at(uint8_t i)     { return (i < sizeof(k_menu)) ? (SongId)k_menu[i] : SONG_LONELY_DAY; }
uint8_t song_xmas_count(void)       { return (uint8_t)sizeof(k_xmas); }
SongId  song_xmas_at(uint8_t i)     { return (i < sizeof(k_xmas)) ? (SongId)k_xmas[i] : SONG_JINGLE_BELLS; }

uint8_t song_xmas_pick(uint8_t last, uint32_t random)
{
  uint8_t n = song_xmas_count();
  if (n <= 1U)    { return 0U; }
  if (last >= n)  { return (uint8_t)(random % n); }
  uint8_t k = (uint8_t)(random % (uint32_t)(n - 1U));   /* one of the others */
  return (k >= last) ? (uint8_t)(k + 1U) : k;
}
