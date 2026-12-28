/*
 * What the main loop decides, split out as pure functions so I can test it on the PC.
 * hw/app_main.c just wires these to the hardware.
 */
#ifndef APP_APPCORE_H
#define APP_APPCORE_H

#include <stdint.h>
#include <stdbool.h>
#include "clock.h"
#include "battery.h"
#include "ui.h"

// keep the same order as HwWake in hw/hw.h
typedef enum
{
  APP_WAKE_COLD = 0,   // power-on, reset pin or debugger
  APP_WAKE_BTN1,
  APP_WAKE_RTC,
} AppWake;

/* Work out what really woke us. The board layer reads the MCU wake-up flags, and if
 * Shutdown wiped them it goes by the pins: INT low means RTC, otherwise it assumes BTN1.
 * The countdown only pulses INT for 7.8 ms, so a countdown wake can look like BTN1.
 * btn1_down is the pin right now, rtc_fired comes from clock_rtc_fired(). */
AppWake app_wake_resolve(AppWake board_guess, bool btn1_down, bool rtc_fired);

// RTC wakes that never need the screen: the monthly false alarm, a USB poll with no USB,
// or an event with a dead battery.
bool    app_wake_is_silent(ClockWake cw, BattState bs);

// which screen to open with after a wake
UiStart app_choose_start(AppWake wake, ClockWake cw, BattState bs, bool clock_trusted, EventKind today);

// Rough battery current while awake, used by batt_update_loaded(). Adds up the MCU, the
// OLED (depends on contrast and how many pixels are lit) and the buzzer. The numbers are
// CFG_LOAD_* in config.h and should be measured on the real board.
uint16_t app_load_ma(uint8_t contrast, uint16_t lit_pixels, bool buzzer_on);
uint16_t app_count_lit(const uint8_t *fb, uint16_t bytes);

// is a button held for held_ms still someone using it?
bool    app_hold_is_activity(uint32_t held_ms);

#endif // APP_APPCORE_H
