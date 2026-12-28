/*
 * Music player and the list of songs.
 *
 * The player never blocks. mp_update() runs every frame (more often is fine) and changes
 * the tone when it's time, so the frog and the shows keep moving while a song plays.
 * Songs are one note at a time and all of them should fit in 6 KB of flash, see
 * song_data.c. The buzzer is loudest around 4 kHz, so melodies are moved up to about
 * 1..4 kHz.
 *
 * Besides the ones in the Music menu there's Happy Birthday and a set of Christmas songs
 * for New Year: Jingle Bells, We Wish You a Merry Christmas, Last Christmas, Carol of
 * the Bells, All I Want for Christmas Is You, Feliz Navidad, Deck the Halls, Let It
 * Snow, Santa Claus Is Coming to Town. If flash runs out, drop them from the end.
 */
#ifndef APP_MUSIC_H
#define APP_MUSIC_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
  SONG_LONELY_DAY = 0,
  SONG_HAPPY_BIRTHDAY,
  SONG_JINGLE_BELLS,
  SONG_WE_WISH_YOU,
  SONG_LAST_CHRISTMAS,
  SONG_CAROL_OF_THE_BELLS,
  SONG_ALL_I_WANT,
  SONG_FELIZ_NAVIDAD,
  SONG_DECK_THE_HALLS,
  SONG_LET_IT_SNOW,
  SONG_SANTA_CLAUS,
  SONG_BEST_OF_BOTH,       // Hannah Montana, in the menu
  SONG_NO_SURPRISES,       // Radiohead, in the menu after Lonely Day
  SONG_21_GUNS,            // Green Day, in the menu after No Surprises
  SONG_SELFLESS,           // The Strokes, in the menu after Best of Both Worlds
  SONG_ODE_TO_THE_METS,    // The Strokes, last in the menu
  SONG_I_WANNA_BE_YOURS,   // Arctic Monkeys, in the menu after No Surprises
  SONG_PLACE_FOR_MY_HEAD,  // Linkin Park, in the menu after I Wanna Be Yours
  SONG_FANFARE,            // for the golden birthday crown, not in the menu
  SONG_COUNT,
} SongId;

// song list (song_data.c)
const char *song_title(SongId id);          // as shown in the Music list
uint32_t    song_length_ms(SongId id);       // 0 if the song has no data
uint8_t     song_menu_count(void);          // how many songs are in the Music menu
SongId      song_menu_at(uint8_t index);    // index 0 = Lonely Day
uint8_t     song_xmas_count(void);
SongId      song_xmas_at(uint8_t index);
// random Christmas song, never the same as `last` if there's more than one
uint8_t     song_xmas_pick(uint8_t last, uint32_t random);

// Output to the buzzer. The real one is app/hw/hw_tone.c, TIM2_CH4 PWM on PA3, and needs
// VDD_SW on.
typedef struct
{
  void *ctx;
  void (*tone)(void *ctx, uint16_t freq_hz);   // start, or change the pitch
  void (*silence)(void *ctx);
  // Short burst timed by the hardware, for the UI click. Can be NULL. Then the player
  // uses tone() and stops it on the first mp_update() after it's due (see
  // mp_next_event_ms).
  void (*click)(void *ctx, uint16_t freq_hz, uint16_t ms);
} TonePort;

typedef struct
{
  const TonePort *out;
  SongId   song;
  bool     playing;
  uint32_t start_ms;
  const void *priv_song;   // only music.c uses this
  uint32_t priv[6];        // position in the song and the click, only music.c uses this
} MusicPlayer;

void     mp_init(MusicPlayer *p, const TonePort *out);
void     mp_play(MusicPlayer *p, SongId id, uint32_t now_ms);
void     mp_stop(MusicPlayer *p);
void     mp_update(MusicPlayer *p, uint32_t now_ms);   // every frame
bool     mp_is_playing(const MusicPlayer *p);
uint32_t mp_elapsed_ms(const MusicPlayer *p, uint32_t now_ms);

// beat info so the frog can dance to it
uint16_t mp_beat_ms(const MusicPlayer *p);              // 0 if stopped
bool     mp_note_started(const MusicPlayer *p);         // a note started in the last update

// short UI click, about 2 ms, skipped while a song is playing
void     mp_click(MusicPlayer *p, uint32_t now_ms);

// The frog's giggle when you boop it, a few high chirps in about 0.3 s. It plays like a
// tiny song, so mp_is_playing() is true during it. Doesn't interrupt a real song.
// Giggling again restarts it.
void     mp_giggle(MusicPlayer *p, uint32_t now_ms);

// Frog Run sounds (GameSfx): 1 jump, 2 score ping, 3 crash. Doesn't interrupt a real
// song.
void     mp_game_sfx(MusicPlayer *p, uint8_t which, uint32_t now_ms);

// When mp_update() has to run next to stay in time: the next note change, the end of a
// click, or limit_ms if nothing comes before it. The main loop sleeps until this or the
// end of the frame, so notes aren't off by a whole frame.
uint32_t mp_next_event_ms(const MusicPlayer *p, uint32_t limit_ms);


#endif // APP_MUSIC_H
