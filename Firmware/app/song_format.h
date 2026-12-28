/*
 * Song format, only for music.c and song_data.c. Everything else uses music.h.
 *
 * One byte per event, pitch in bits 7..3 and duration in bits 2..0.
 *
 *   pitch 0        rest
 *   pitch 1..30    note, MIDI number = SongDef.base_midi + pitch - 1
 *   pitch 31       tie, makes the previous note longer without a new attack
 *
 *   duration 0..7  1, 2, 3, 4, 6, 8, 12, 16 sixteenth notes
 *
 * One note at a time, played once. Each note stops slightly early to leave a gap, unless
 * there's a tie after it.
 */
#ifndef APP_SONG_FORMAT_H
#define APP_SONG_FORMAT_H

#include <stdint.h>
#include "music.h"

#define SONG_PITCH_REST   0U
#define SONG_PITCH_TIE    31U
#define SONG_PITCH_MAX    30U

typedef struct
{
  const char    *title;
  const uint8_t *notes;
  uint16_t       count;          // length of notes[] in bytes
  uint16_t       sixteenth_ms;   // tempo
  uint8_t        base_midi;      // MIDI note for pitch 1
  uint8_t        beat_16ths;     // 4 for x/4 time, 6 for 6/8, 8 if the song counts in 32nds (then
                                 // sixteenth_ms is the length of a 32nd)
} SongDef;

// NULL if the song has no data (left out to save flash)
const SongDef *song_def(SongId id);

static inline uint8_t song_ev_pitch(uint8_t ev) { return (uint8_t)(ev >> 3); }
static inline uint8_t song_ev_dur16(uint8_t ev)
{
  static const uint8_t k[8] = { 1U, 2U, 3U, 4U, 6U, 8U, 12U, 16U };
  return k[ev & 7U];
}

// plays a song from its data, mp_play looks up the id and calls this
void mp_play_def(MusicPlayer *p, const SongDef *def, uint32_t now_ms);

// frequency of a MIDI note in Hz, rounded (A4 = 69 = 440 Hz)
uint16_t song_midi_hz(uint8_t midi);

#endif // APP_SONG_FORMAT_H
