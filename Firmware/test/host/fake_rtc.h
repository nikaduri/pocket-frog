/*
 * A simulated RV-3028 behind an RtcPort, for the Clock tests. Does what the application
 * manual says about everything that matters for waking up:
 *
 *   - Time counts in whole seconds and a phase decides when the next tick
 *     comes. Writing the time resets the phase, like the chip resets its
 *     prescaler on a write to the seconds.
 *   - The date alarm compares date, hour and minute, NOT the month. AF gets
 *     set on the tick into a matching minute (second 00), so an alarm set
 *     during its own minute waits for the next match.
 *   - The 1 Hz one-shot countdown has a short first period, N fires after
 *     (N-1, N] s. Normally it ticks together with the seconds, but the
 *     manual doesn't promise that, so timer_tick_offset_ms can move it.
 *     timer_first_long uses the manual's own numbers instead.
 *   - INT is low while (AF and AIE) or (TF and TIE). On the real chip the
 *     countdown only pulses INT for 7.8 ms and TF stays set. That's up to the
 *     board layer and app_wake_resolve(), not the Clock.
 *   - Losing power resets the time to 2000-01-01, sets PORF and clears the
 *     alarm and timer.
 *   - Bus errors (the next N calls, or all of them) and a delay per call, so
 *     the tests can race the clock against the firmware.
 *
 * The calendar maths is separate from datetime.c on purpose, so a bug there can't hide
 * in the simulation.
 */
#ifndef FAKE_RTC_H
#define FAKE_RTC_H

#include <stdint.h>
#include <stdbool.h>
#include "clock.h"

typedef struct
{
  RtcPort  port;

  uint32_t secs;          // seconds since 2000-01-01 00:00:00
  uint16_t phase_ms;      // how far into the current second, 0..999
  uint64_t elapsed_ms;    // how much real time went by in the simulation

  bool     raw_on;        // get_time returns `raw` (garbage registers)
  DateTime raw;

  uint8_t  flags;         // RTC_FLAG_*
  bool     alarm_on;      // alarm fields on (AE bits 0)
  bool     aie;
  AlarmPlan alarm;
  bool     timer_on;
  bool     tie;
  uint32_t timer_ms_left; // until the countdown fires, in real time
  bool     timer_first_long;     // timing from the manual (4.8.3): the first period is n s .. n s +
                                 // 15.625 ms, here n s plus timer_tick_offset_ms % 16
  uint16_t timer_tick_offset_ms; // where in a second the 1 Hz timer ticks, 0 = together with the
                                 // seconds (default)

  int      fail_next;     // this many calls will fail
  bool     dead;          // every call fails
  uint16_t ms_per_call;   // how long each call takes

  // counters for the tests
  uint32_t n_calls, n_set_time, n_set_alarm, n_disable_alarm, n_start_cd, n_stop_cd, n_step;
  uint32_t n_af, n_tf;    // how often AF / TF got set
} FakeRtc;

void fake_rtc_init(FakeRtc *f, const DateTime *start);
uint32_t fake_rtc_secs_of(const DateTime *t);         // naive, doesn't use datetime.c
void fake_rtc_date_of(uint32_t secs, DateTime *out);  // naive, doesn't use datetime.c
void fake_rtc_now(const FakeRtc *f, DateTime *out);
void fake_rtc_set_now(FakeRtc *f, const DateTime *t, uint16_t phase_ms);

void fake_rtc_advance_ms(FakeRtc *f, uint64_t ms);
bool fake_rtc_int_low(const FakeRtc *f);
// Sleeps (skipping ahead) until INT goes low or max_ms is over. True if INT went low,
// right away if it already was.
bool fake_rtc_sleep_until_int(FakeRtc *f, uint64_t max_ms);
void fake_rtc_power_loss(FakeRtc *f);

#endif // FAKE_RTC_H
