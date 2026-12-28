/*
 * Battery gauge: turns millivolts into a percentage and keeps track of charging, low and
 * empty. No hardware in here, the caller passes in the voltage and charger state.
 *
 * How it should behave:
 *   - at rest, 100 % is CFG_BATT_FULL_MV and 0 % is CFG_BATT_EMPTY_MV, with a
 *     proper LiPo curve in between (it's far from linear)
 *   - the reading I trust most is the rested one at wake-up, before the OLED
 *     and buzzer are on. Readings while awake get corrected for the sag.
 *   - on battery the shown percent only goes down, so it doesn't jitter
 *   - while charging it only goes up and stops at 99 %. 100 % is only shown
 *     when the charger says it's done.
 *   - the percent survives Shutdown through batt_saved() / batt_init()
 */
#ifndef APP_BATTERY_H
#define APP_BATTERY_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
  CHARGER_NONE = 0,   // no USB
  CHARGER_CHARGING,   // USB in, MCP73831 STAT low
  CHARGER_DONE,       // USB in, STAT high
} ChargerState;

typedef enum
{
  BATT_NORMAL = 0,    // >= CFG_BATT_LOW_PCT
  BATT_LOW,           // under CFG_BATT_LOW_PCT: sleeps after 10 s, brightness stuck on low
  BATT_EMPTY,         // 0 %: shut down and poll for USB
  BATT_CHARGING,      // on USB and charging
  BATT_FULL,          // on USB, charger is done
} BattState;

#define BATT_SAVED_UNKNOWN 0xFFU

typedef struct
{
  uint8_t      percent;     // what we show, 0..100
  BattState    state;
  ChargerState charger;
  uint16_t     last_mv;
  // internal to battery.c, levels are in 1/1000 %
  struct
  {
    uint32_t level_m;     // actual gauge level, drops on battery and rises when charging
    uint32_t floor_m;     // while awake, loaded readings can't push the level below this
    uint32_t last_ms;     // when the last loaded reading was
    uint16_t filt_mv4;    // filtered open-circuit voltage, mV x 4
    uint8_t  flags;
    uint8_t  counts;      // low nibble: empty streak, high nibble: glitch streak
  } priv;
} BatteryGauge;

// saved is whatever batt_saved() gave before the last Shutdown, or BATT_SAVED_UNKNOWN
// after a cold boot
void      batt_init(BatteryGauge *g, uint8_t saved);

// rested reading at wake-up, call it while the OLED and buzzer are still off
void      batt_update_rested(BatteryGauge *g, uint16_t vbat_mv, ChargerState chg);

// Reading while awake, about once a second. load_ma is the estimated current right now
// (OLED brightness, buzzer).
void      batt_update_loaded(BatteryGauge *g, uint16_t vbat_mv, uint16_t load_ma,
                             ChargerState chg, uint32_t now_ms);

uint8_t   batt_percent(const BatteryGauge *g);
BattState batt_state(const BatteryGauge *g);
bool      batt_usb(const BatteryGauge *g);     // CHARGING or FULL
uint8_t   batt_saved(const BatteryGauge *g);   // save this before Shutdown

// just the OCV curve, rested mV to 0..100 (only public for the tests)
uint8_t   batt_ocv_to_percent(uint16_t mv);

#endif // APP_BATTERY_H
