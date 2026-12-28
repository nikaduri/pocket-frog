#include "settings.h"
#include <string.h>

uint8_t settings_crc8(const uint8_t *buf, uint8_t len)
{
  uint8_t crc = 0xFFU;
  for (uint8_t i = 0U; i < len; i++)
  {
    crc ^= buf[i];
    for (uint8_t k = 0U; k < 8U; k++)
    {
      crc = (uint8_t)(((crc & 0x80U) != 0U) ? (((unsigned)crc << 1) ^ 0x07U) : ((unsigned)crc << 1));
    }
  }
  return crc;
}

static void encode_ee(const Settings *s, uint8_t ee[SETTINGS_EE_SIZE])
{
  uint8_t b = (uint8_t)s->brightness;
  if (b >= (uint8_t)BRIGHT_COUNT) { b = (uint8_t)BRIGHT_MEDIUM; }
  ee[0] = SETTINGS_VERSION;
  ee[1] = b;
  uint8_t v = (uint8_t)s->volume;
  if (v >= (uint8_t)VOL_COUNT) { v = (uint8_t)VOL_MEDIUM; }
  v = (uint8_t)((v + (uint8_t)VOL_COUNT - (uint8_t)VOL_MEDIUM) % (uint8_t)VOL_COUNT);  // medium = 0
  ee[2] = (uint8_t)((s->click_sound ? SETTINGS_FLAG_CLICK : 0U) | (uint8_t)(v << SETTINGS_VOL_SHIFT));
  ee[3] = settings_crc8(ee, 3U);
}

static bool decode_ee(Settings *s, const uint8_t ee[SETTINGS_EE_SIZE])
{
  if ((ee[0] != SETTINGS_VERSION) || (settings_crc8(ee, 3U) != ee[3])) { return false; }
  if (ee[1] >= (uint8_t)BRIGHT_COUNT)                                   { return false; }
  if ((ee[2] & (uint8_t)~(SETTINGS_FLAG_CLICK | SETTINGS_VOL_MASK)) != 0U) { return false; }
  if (((ee[2] & SETTINGS_VOL_MASK) >> SETTINGS_VOL_SHIFT) >= (uint8_t)VOL_COUNT) { return false; }
  s->brightness  = (Brightness)ee[1];
  s->click_sound = (ee[2] & SETTINGS_FLAG_CLICK) != 0U;
  s->volume      = (Volume)((((ee[2] & SETTINGS_VOL_MASK) >> SETTINGS_VOL_SHIFT) + (uint8_t)VOL_MEDIUM) % (uint8_t)VOL_COUNT);
  return true;
}

static void encode_best(uint32_t v, uint8_t b[SETTINGS_BEST_SIZE])
{
  b[0] = (uint8_t)v;
  b[1] = (uint8_t)(v >> 8);
  b[2] = (uint8_t)(v >> 16);
  b[3] = settings_crc8(b, 3U);
}

static void encode_trim(uint32_t v, uint8_t b[SETTINGS_TRIM_SIZE])
{
  b[0] = (uint8_t)v;
  b[1] = (uint8_t)(v >> 8);
  b[2] = (uint8_t)(v >> 16);
  b[3] = (uint8_t)(v >> 24);
  b[4] = settings_crc8(b, 4U);
}

// Writes the bytes that are different from our copy, or all of them if we don't know
// what the chip has. Returns 0 or the first error.
static int write_block(const NvPort *nv, uint8_t addr, const uint8_t *val, uint8_t *shadow,
                       uint8_t len, uint8_t *known, uint8_t bit)
{
  if ((*known & bit) == 0U)
  {
    int st = nv->eeprom_write(nv->ctx, addr, val, len);
    if (st == 0) { memcpy(shadow, val, len); *known |= bit; }
    return st;
  }
  for (uint8_t i = 0U; i < len; i++)
  {
    int st;
    if (val[i] == shadow[i]) { continue; }
    st = nv->eeprom_write(nv->ctx, (uint8_t)(addr + i), &val[i], 1U);
    if (st != 0) { *known &= (uint8_t)~bit; return st; }   // no idea what the chip has now, rewrite it all
                                                           // next time
    shadow[i] = val[i];
  }
  return 0;
}

void settings_defaults(Settings *s)
{
  memset(s, 0, sizeof(*s));
  s->brightness = BRIGHT_MEDIUM;
  s->click_sound = true;
  s->volume = VOL_MEDIUM;
  s->battery_saved = 0xFFU;
  s->last_xmas_song = 0xFFU;
}

bool settings_load(Settings *s, const NvPort *nv)
{
  bool ok = true;
  uint8_t ee[SETTINGS_EE_SIZE];

  settings_defaults(s);

  if ((nv->eeprom_read(nv->ctx, SETTINGS_EE_ADDR, ee, SETTINGS_EE_SIZE) == 0) && decode_ee(s, ee))
  {
    memcpy(s->priv.ee, ee, sizeof(ee));
    s->priv.known |= SETTINGS_KNOWN_EE;
  }
  else { ok = false; }

  {
    uint8_t b[SETTINGS_BEST_SIZE];
    if (nv->eeprom_read(nv->ctx, SETTINGS_BEST_ADDR, b, SETTINGS_BEST_SIZE) == 0)
    {
      // a block that was never written fails the CRC, that just means no best yet
      if (settings_crc8(b, 3U) == b[3])
      {
        s->game_best = (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16);
        memcpy(s->priv.best, b, sizeof(b));
        s->priv.known |= SETTINGS_KNOWN_BEST;
      }
    }
    else { ok = false; }
  }

  {
    uint8_t b[SETTINGS_TRIM_SIZE];
    if (nv->eeprom_read(nv->ctx, SETTINGS_TRIM_ADDR, b, SETTINGS_TRIM_SIZE) == 0)
    {
      // never written: the CRC fails and the reference is unknown, that's fine
      if (settings_crc8(b, 4U) == b[4])
      {
        s->trim_anchor = (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
        memcpy(s->priv.trim, b, sizeof(b));
        s->priv.known |= SETTINGS_KNOWN_TRIM;
      }
    }
    else { ok = false; }
  }

  for (uint8_t i = 0U; i < 2U; i++)
  {
    uint8_t raw;
    if (nv->ram_read(nv->ctx, i, &raw) != 0) { ok = false; continue; }
    s->priv.ram[i] = raw;
    s->priv.known |= (uint8_t)(SETTINGS_KNOWN_RAM0 << i);
    if (i == 0U) { s->battery_saved  = (uint8_t)~raw; }
    else         { s->last_xmas_song = (uint8_t)~raw; }
  }
  return ok;
}

int settings_save(Settings *s, const NvPort *nv)
{
  int err = 0;
  uint8_t ee[SETTINGS_EE_SIZE];
  uint8_t ram[2];

  encode_ee(s, ee);
  err = write_block(nv, SETTINGS_EE_ADDR, ee, s->priv.ee, SETTINGS_EE_SIZE, &s->priv.known, SETTINGS_KNOWN_EE);
  if ((s->game_best != 0U) || ((s->priv.known & SETTINGS_KNOWN_BEST) != 0U))
  {
    uint8_t b[SETTINGS_BEST_SIZE];
    int st;
    encode_best(s->game_best, b);
    st = write_block(nv, SETTINGS_BEST_ADDR, b, s->priv.best, SETTINGS_BEST_SIZE, &s->priv.known, SETTINGS_KNOWN_BEST);
    if (err == 0) { err = st; }
  }

  if ((s->trim_anchor != 0U) || ((s->priv.known & SETTINGS_KNOWN_TRIM) != 0U))
  {
    uint8_t b[SETTINGS_TRIM_SIZE];
    int st;
    encode_trim(s->trim_anchor, b);
    st = write_block(nv, SETTINGS_TRIM_ADDR, b, s->priv.trim, SETTINGS_TRIM_SIZE, &s->priv.known, SETTINGS_KNOWN_TRIM);
    if (err == 0) { err = st; }
  }

  ram[0] = (uint8_t)~s->battery_saved;
  ram[1] = (uint8_t)~s->last_xmas_song;
  for (uint8_t i = 0U; i < 2U; i++)
  {
    uint8_t bit = (uint8_t)(SETTINGS_KNOWN_RAM0 << i);
    int st;
    if (((s->priv.known & bit) != 0U) && (s->priv.ram[i] == ram[i])) { continue; }
    st = nv->ram_write(nv->ctx, i, ram[i]);
    if (st == 0) { s->priv.ram[i] = ram[i]; s->priv.known |= bit; }
    else         { s->priv.known &= (uint8_t)~bit; if (err == 0) { err = st; } }
  }
  return err;
}
