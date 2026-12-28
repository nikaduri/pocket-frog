/*
 * The app's view of the RV-3028, with everything checked before it is trusted.
 *
 * This is the part that must not break: a bug here plays the birthday on the wrong day,
 * or never. It only talks to the chip through RtcPort, so the tests can run it against a
 * simulated RV-3028 (test/host/fake_rtc.c). The simulation has to follow the real alarm
 * rules: no month compare, AF/TF flags, PORF after power loss, and the countdown timer.
 *
 * How wake-ups are planned:
 *   - normally the date alarm is set for the next event (cal_next_event)
 *   - New Year starts at 23:59:54 on Dec 31 (CFG_NEWYEAR_LEAD_S). The alarm
 *     wakes us silently at 23:59:00 and the countdown does the rest.
 *   - if we go to sleep less than CFG_EVENT_NEAR_S before an event, the 1 Hz
 *     countdown wakes us just after the start instead, because the alarm
 *     could miss its minute. The date alarm is set for the event after that.
 *   - with an empty battery there's also a CFG_EMPTY_POLL_S countdown to check
 *     for USB, which can't wake the MCU by itself
 *   - if the clock can't be trusted no alarm is set at all, better no party
 *     than one on the wrong day
 *
 * Every event start has to reach the app exactly once, either as
 *   - clock_wake_cause() == CLOCK_WAKE_EVENT after an RTC wake, or
 *   - clock_event_began() if we were awake when it started (00:00, or 23:59:54
 *     before New Year)
 *
 * Trusted means the RTC answers, PORF is clear, all fields are valid and the year is in
 * CFG_MIN_VALID_YEAR..CFG_MAX_VALID_YEAR. An age below CFG_MIN_AGE can only happen
 * before Dec 20 2026. That's still a real date, so the clock stays trusted and
 * clock_age() just returns false.
 */
#ifndef APP_CLOCK_H
#define APP_CLOCK_H

#include <stdint.h>
#include <stdbool.h>
#include "datetime.h"
#include "calendar.h"

// RV-3028 status flags, same bits as register 0Eh
#define RTC_FLAG_PORF  0x01U   // power-on reset, the time is gone
#define RTC_FLAG_EVF   0x02U
#define RTC_FLAG_AF    0x04U   // alarm fired
#define RTC_FLAG_TF    0x08U   // countdown fired
#define RTC_FLAG_UF    0x10U
#define RTC_FLAG_BSF   0x20U   // has run from the backup cell at some point

// What we need from the RTC chip. Everything returns 0 if ok, <0 on a bus error. The
// real one is in app/hw/hw_rtc.c and needs VDD_SW on for I2C.
typedef struct
{
  void *ctx;
  int (*get_time)(void *ctx, DateTime *t);
  int (*set_time)(void *ctx, const DateTime *t);       // also restarts the 1 Hz prescaler
  int (*get_flags)(void *ctx, uint8_t *flags);
  int (*clear_flags)(void *ctx, uint8_t flags);
  int (*set_alarm)(void *ctx, const AlarmPlan *plan);  // date+hour+min, INT enabled
  int (*disable_alarm)(void *ctx);
  int (*start_countdown)(void *ctx, uint16_t seconds); // 1 Hz, one shot, INT enabled
  int (*stop_countdown)(void *ctx);
  // Waits for the next 1 Hz tick (1.1 s at worst), adds `seconds` to the time it read
  // there and writes it straight back. That way restarting the prescaler only costs the
  // few ms the write takes.
  int (*step_on_tick)(void *ctx, int32_t seconds);
} RtcPort;

typedef enum
{
  CLOCK_OK = 0,
  CLOCK_ERR_BUS,          // RTC doesn't answer
  CLOCK_ERR_POWER_LOST,   // PORF set, the time means nothing until it's set again
  CLOCK_ERR_INVALID,      // some field is out of range
  CLOCK_ERR_NOT_SANE,     // year outside CFG_MIN_VALID_YEAR..CFG_MAX_VALID_YEAR
} ClockStatus;

typedef enum
{
  CLOCK_WAKE_NONE = 0,    // wasn't the RTC
  CLOCK_WAKE_EVENT,       // a real birthday or New Year
  CLOCK_WAKE_FALSE_ALARM, // monthly alarm in the wrong month, go back to sleep
  CLOCK_WAKE_POLL,        // the empty battery countdown
} ClockWake;

typedef struct
{
  const RtcPort *rtc;
  DateTime       now;     // last valid read, check status before trusting it
  ClockStatus    status;
  // private
  DateTime       prev;    // last trusted read, for clock_event_began
  bool           have_prev;
  EventKind      began;   // event that began and hasn't been reported yet
} Clock;

void        clock_init(Clock *c, const RtcPort *rtc);

// Reads the time and flags and checks them. Call once per wake, then about once a second
// while awake.
ClockStatus clock_refresh(Clock *c);
ClockStatus clock_status(const Clock *c);
bool        clock_is_trusted(const Clock *c);           // status == CLOCK_OK
const DateTime *clock_now(const Clock *c);

/* Why the RTC woke us. Reads and clears AF/TF, call it after clock_refresh. EVENT needs
 * a trusted clock and an event start less than CFG_EVENT_WAKE_GRACE_S ago. Otherwise a
 * countdown gives POLL, and the monthly alarm, an untrusted clock or no flag at all give
 * FALSE_ALARM. NONE means the RTC didn't answer. */
ClockWake   clock_wake_cause(Clock *c, EventKind *event);

// True if the alarm or countdown has fired (AF or TF), without clearing them. False if
// the RTC doesn't answer. Used to tell an RTC wake from a BTN1 wake when the MCU lost
// its wake-up flags in Shutdown and the 7.8 ms INT pulse is already over.
bool        clock_rtc_fired(Clock *c);

// True once after a clock_refresh() while awake went past an event start. Reading it
// clears it.
bool        clock_event_began(Clock *c, EventKind *kind);

// today's event, EVENT_NONE if the clock isn't trusted
EventKind   clock_today_event(const Clock *c);
// An event started less than CFG_EVENT_WAKE_GRACE_S ago, so this is the live moment and
// not a replay later in the day. Trusted clock only.
bool        clock_event_now(const Clock *c, EventKind *kind);
// On Dec 31, ms from the last second we read to midnight. It's an upper bound since the
// real time can be up to 1 s further. 0 on other days or without a trusted clock.
uint32_t    clock_ms_to_new_year(const Clock *c);
bool        clock_age(const Clock *c, uint8_t *age);

// Sets the time (it has to be valid and sane), clears PORF and AF, sets the date alarm
// again. If the input is bad it returns the error and changes nothing.
ClockStatus clock_set(Clock *c, const DateTime *t);
/* Corrects the drift (CFG_RTC_SLOW_PPB). *anchor_s is the RTC time, in seconds since
 * 2000, when the clock was last right: a settime, a clock fix, or the last trim minus
 * the fraction still owed. 0 means unknown.
 *
 * Call after clock_refresh. Once a whole second or more is owed, it's added right at a
 * tick and *anchor_s moves forward. If the anchor is unknown or makes no sense (in the
 * future, or way too much owed) it starts over from now. Does nothing on an untrusted
 * clock. Returns the seconds added, 0, or <0 on a bus error. The caller has to save
 * *anchor_s when it changes. */
int         clock_trim(Clock *c, uint32_t *anchor_s);

// For the hidden clock fix screen, moves by whole minutes and keeps the seconds. The
// write restarts the RTC's sub-second divider, so each press can lose a bit under a
// second.
ClockStatus clock_adjust_minutes(Clock *c, int16_t minutes);

/* Call right before Shutdown, it reads the clock once more first. Clears AF/TF so INT is
 * released, sets the alarm for the next event (or turns it off if the clock isn't
 * trusted), and starts the USB poll countdown if battery_empty, or stops it if not.
 *
 * If an event began after the app last checked clock_event_began(), i.e. midnight passed
 * on the way to sleep, it also starts a 1 s countdown. The event then comes right back
 * as an RTC wake with CLOCK_WAKE_EVENT. Returns 0, or <0 if an RTC call failed.
 *
 * The chip's first countdown period is n s .. n s + 15.6 ms (manual 4.8.3), so a
 * countdown never fires before its second. */
int         clock_arm_for_sleep(Clock *c, bool battery_empty);

#endif // APP_CLOCK_H
