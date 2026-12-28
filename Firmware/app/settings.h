/*
 * Everything that has to survive Shutdown, stored in the RV-3028.
 *
 * The MCU loses its RAM in Shutdown, but the RTC always has power (and a coin cell), so
 * it all goes there:
 *   - EEPROM (user area 00h..2Ah, wears out): brightness and other settings
 *     that rarely change. Only written when something is different.
 *   - User RAM (1Fh..20h, 2 bytes, doesn't wear out, lost only if the RTC
 *     loses power): battery percent and the last Christmas song.
 * The EEPROM block has a version byte and a CRC-8. If they don't match we use the
 * defaults and rewrite it.
 */
#ifndef APP_SETTINGS_H
#define APP_SETTINGS_H

#include <stdint.h>
#include <stdbool.h>

/* EEPROM layout, from SETTINGS_EE_ADDR:
 *   +0 version (SETTINGS_VERSION)
 *   +1 brightness
 *   +2 flags: bit 0 is click (interaction sounds), bits 1..2 the volume
 *      (0 = medium, 1 = high, 2 = low, 3 is invalid). Medium is 0 so that
 *      blocks saved before there was a volume still read as medium.
 *   +3 CRC-8 (poly 0x07, init 0xFF) over +0..+2
 * The user RAM bytes are stored inverted. The RV-3028 zeroes them when it loses power,
 * and that then reads as 0xFF = unknown. */
#define SETTINGS_EE_ADDR      0x00U
#define SETTINGS_EE_SIZE      4U
#define SETTINGS_VERSION      0x01U
#define SETTINGS_FLAG_CLICK   0x01U
#define SETTINGS_VOL_SHIFT    1U
#define SETTINGS_VOL_MASK     0x06U
#define SETTINGS_KNOWN_EE     0x01U
#define SETTINGS_KNOWN_RAM0   0x02U
#define SETTINGS_KNOWN_RAM1   0x04U
#define SETTINGS_KNOWN_BEST   0x08U
// Frog Run high score, in its own block so it's only written on a new best:
//   +0..+2 score, little endian   +3 CRC-8 over +0..+2
#define SETTINGS_BEST_ADDR    0x04U
#define SETTINGS_BEST_SIZE    4U
#define SETTINGS_KNOWN_TRIM   0x10U
// Drift trim reference (clock_trim), also its own block. Written on a settime, a clock
// fix and every trim, so about every 1.4 days:
//   +0..+3 seconds since 2000, little endian   +4 CRC-8 over +0..+3
#define SETTINGS_TRIM_ADDR    0x08U
#define SETTINGS_TRIM_SIZE    5U

typedef enum
{
  BRIGHT_LOW = 0,
  BRIGHT_MEDIUM,
  BRIGHT_HIGH,
  BRIGHT_COUNT,
} Brightness;

typedef enum
{
  VOL_LOW = 0,
  VOL_MEDIUM,
  VOL_HIGH,
  VOL_COUNT,
} Volume;

typedef struct
{
  Brightness brightness;      // EEPROM
  bool       click_sound;     // EEPROM, button clicks and the boop giggle
  Volume     volume;          // EEPROM, loudness of everything
  uint8_t    battery_saved;   // user RAM 0, from batt_saved(), 0xFF = unknown
  uint8_t    last_xmas_song;  // user RAM 1, so New Year doesn't repeat a song
  uint32_t   game_best;       // EEPROM, Frog Run high score, 0 = none yet
  uint32_t   trim_anchor;     // EEPROM, clock_trim reference, 0 = unknown
  struct
  {
    uint8_t ee[SETTINGS_EE_SIZE];  // what we last read from or wrote to the EEPROM
    uint8_t best[SETTINGS_BEST_SIZE];
    uint8_t trim[SETTINGS_TRIM_SIZE];
    uint8_t ram[2];                // same for the user RAM
    uint8_t known;                 // SETTINGS_KNOWN_* bits: our copy matches the chip
  } priv;                          // only for settings.c
} Settings;

// Access to the RTC's memory, 0 = ok, <0 = bus error. The real one is app/hw/hw_nv.c.
typedef struct
{
  void *ctx;
  int (*eeprom_read)(void *ctx, uint8_t addr, uint8_t *buf, uint8_t len);
  int (*eeprom_write)(void *ctx, uint8_t addr, const uint8_t *buf, uint8_t len);
  int (*ram_read)(void *ctx, uint8_t index, uint8_t *val);    // index 0..1
  int (*ram_write)(void *ctx, uint8_t index, uint8_t val);
} NvPort;

void settings_defaults(Settings *s);
// Loads everything, using defaults for whatever is invalid. Returns false if something
// was, in case the caller wants to log it.
bool settings_load(Settings *s, const NvPort *nv);
// Writes only what changed since the last load or save, down to single EEPROM bytes
// (each takes about 16 ms and wears the cell). Returns 0 or the first error, but still
// tries the rest.
int  settings_save(Settings *s, const NvPort *nv);

uint8_t settings_crc8(const uint8_t *buf, uint8_t len);

#endif // APP_SETTINGS_H
