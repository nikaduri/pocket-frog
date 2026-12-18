/**
 * @file    clock.h
 * @brief   Clock "class": the trusted view of the RV-3028 for the app.
 *
 * Owner: RTC and calendar workstream. THE MOST CRITICAL MODULE: a bug here
 * plays the birthday on the wrong day or never. It talks to the chip only
 * through RtcPort, so the host tests drive it with a simulated RV-3028
 * (test/host/fake_rtc.c, which must model the real alarm rules: no month
 * compare, AF/TF flags, PORF after power loss, the countdown timer).
 *
 * Wake-up plan kept by this module:
 *   - normal: the date alarm is armed for the next event (cal_next_event).
 *   - New Year starts at 23:59:54 on Dec 31 (CFG_NEWYEAR_LEAD_S): the alarm
 *     wakes us silently at 23:59:00 and the countdown takes it from there.
 *   - going to sleep less than CFG_EVENT_NEAR_S before an event start: the
 *     1 Hz countdown wakes us just after the start instead (it cannot race
 *     the alarm minute), and the date alarm is armed for the event after.
 *   - battery empty: additionally a 1 Hz countdown of CFG_EMPTY_POLL_S so
 *     the device can notice USB (USB cannot wake the MCU itself).
 *   - clock not trusted: no alarm at all (never celebrate on a wrong day).
 *
 * Every event start must reach the app exactly once, by one of:
 *   - clock_wake_cause() == CLOCK_WAKE_EVENT after an RTC wake, or
 *   - clock_event_began() while awake, when a refresh crosses an event
 *     start (00:00, or 23:59:54 before New Year; the device was awake).
 *
 * "Trusted" means: the RTC answers, PORF is clear, every field is valid and
 * the year is CFG_MIN_VALID_YEAR..CFG_MAX_VALID_YEAR. An age below
 * CFG_MIN_AGE only happens before Dec 20 2026, which is a real date, so it
 * does not make the clock untrusted; clock_age() returns false then.
 */
#ifndef APP_CLOCK_H
#define APP_CLOCK_H

#include <stdint.h>
#include <stdbool.h>
#include "datetime.h"
#include "calendar.h"

/* RV-3028 status flags as the port reports them (register 0Eh bits). */
#define RTC_FLAG_PORF  0x01U   /* power-on reset: time lost */
#define RTC_FLAG_EVF   0x02U
#define RTC_FLAG_AF    0x04U   /* alarm fired */
#define RTC_FLAG_TF    0x08U   /* countdown fired */
#define RTC_FLAG_UF    0x10U
#define RTC_FLAG_BSF   0x20U   /* switched to the backup cell at some point */

/* Interface to the RTC chip. Every call returns 0 on success, <0 on a bus
 * error. Target implementation: app/hw/hw_rtc.c (needs VDD_SW on for I2C). */
typedef struct
{
  void *ctx;
  int (*get_time)(void *ctx, DateTime *t);
  int (*set_time)(void *ctx, const DateTime *t);       /* also restarts the 1 Hz prescaler */
  int (*get_flags)(void *ctx, uint8_t *flags);
  int (*clear_flags)(void *ctx, uint8_t flags);
  int (*set_alarm)(void *ctx, const AlarmPlan *plan);  /* date+hour+min, INT enabled */
  int (*disable_alarm)(void *ctx);
  int (*start_countdown)(void *ctx, uint16_t seconds); /* 1 Hz, one shot, INT enabled */
  int (*stop_countdown)(void *ctx);
  /* Waits for the next 1 Hz tick (about 1.1 s at most), then adds `seconds`
   * to the time read at that tick and writes it back at once, so the
   * prescaler restart costs only the few ms the write takes. */
  int (*step_on_tick)(void *ctx, int32_t seconds);
} RtcPort;

typedef enum
{
  CLOCK_OK = 0,
  CLOCK_ERR_BUS,          /* RTC does not answer */
  CLOCK_ERR_POWER_LOST,   /* PORF set: time is meaningless until set again */
  CLOCK_ERR_INVALID,      /* a field out of range */
  CLOCK_ERR_NOT_SANE,     /* year outside CFG_MIN_VALID_YEAR..CFG_MAX_VALID_YEAR */
} ClockStatus;

typedef enum
{
  CLOCK_WAKE_NONE = 0,    /* the RTC did not wake us */
  CLOCK_WAKE_EVENT,       /* a real birthday / New Year midnight */
  CLOCK_WAKE_FALSE_ALARM, /* monthly alarm on the wrong month: go back to sleep */
  CLOCK_WAKE_POLL,        /* the empty-battery countdown */
} ClockWake;

typedef struct
{
  const RtcPort *rtc;
  DateTime       now;     /* last valid read (may be untrusted: see status) */
  ClockStatus    status;
  /* private */
  DateTime       prev;    /* last trusted read, for clock_event_began */
  bool           have_prev;
  EventKind      began;   /* pending clock_event_began report */
} Clock;

void        clock_init(Clock *c, const RtcPort *rtc);

/* Reads time + flags and validates them. Call once per wake and then about
 * once a second while awake. */
ClockStatus clock_refresh(Clock *c);
ClockStatus clock_status(const Clock *c);
bool        clock_is_trusted(const Clock *c);           /* status == CLOCK_OK */
const DateTime *clock_now(const Clock *c);

/* Why the RTC woke us (reads and clears AF/TF). Call after clock_refresh.
 * EVENT only when trusted and within CFG_EVENT_WAKE_GRACE_S of an event
 * start; POLL for the countdown otherwise; FALSE_ALARM for the monthly
 * alarm, an untrusted clock, or no flag at all; NONE when the RTC does not
 * answer. */
ClockWake   clock_wake_cause(Clock *c, EventKind *event);

/* True when the alarm or the countdown has fired (AF or TF set), without
 * clearing anything; false also when the RTC does not answer. The app uses
 * it to tell an RTC wake from a BTN1 wake when the MCU's wake-up flags did
 * not survive Shutdown and the countdown's 7.8 ms INT pulse is already over. */
bool        clock_rtc_fired(Clock *c);

/* True once when a clock_refresh() while awake crossed an event start (the
 * previous trusted read was before it). Reports it and clears it. */
bool        clock_event_began(Clock *c, EventKind *kind);

/* Today's event, EVENT_NONE when not trusted. */
EventKind   clock_today_event(const Clock *c);
/* An event start was less than CFG_EVENT_WAKE_GRACE_S ago (trusted only):
 * the live moment, as opposed to a replay later that day. */
bool        clock_event_now(const Clock *c, EventKind *kind);
/* On Dec 31 (trusted): ms from the last read second to midnight (an upper
 * bound: the true time is up to 1 s later than the read). 0 otherwise. */
uint32_t    clock_ms_to_new_year(const Clock *c);
bool        clock_age(const Clock *c, uint8_t *age);

/* Sets the time (validated, must be sane), clears PORF and AF, re-arms the
 * date alarm. Rejected input returns its error and changes nothing. */
ClockStatus clock_set(Clock *c, const DateTime *t);
/* Drift trim (CFG_RTC_SLOW_PPB). *anchor_s is the RTC time, in seconds
 * since 2000, when the clock was last right (settime, clock fix, or the
 * last trim with the fraction still owed carried in it); 0 = unknown.
 * Call after clock_refresh. When a whole second or more is owed it adds
 * them at a tick and moves *anchor_s on; an unknown or bad anchor (in the
 * future, or far too much owed) restarts from now. Untrusted clock: does
 * nothing. Returns the seconds added, 0, or <0 on a bus error. The caller
 * saves *anchor_s when it changed. */
int         clock_trim(Clock *c, uint32_t *anchor_s);

/* Hidden clock fix screen: +/- whole minutes, keeps seconds (the write
 * restarts the RTC's sub-second divider, so a press can lose < 1 s). */
ClockStatus clock_adjust_minutes(Clock *c, int16_t minutes);

/* Call right before Shutdown (it reads the clock again first). Clears AF/TF
 * so INT is released, arms the next-event alarm when trusted (or disables
 * it when not), and the poll countdown when `battery_empty` (or stops it).
 * If an event began since the app last called clock_event_began() (midnight
 * passed on the way to sleep), it also starts a 1 s countdown, so the event
 * comes back at once as an RTC wake with CLOCK_WAKE_EVENT.
 * Returns 0, or <0 when an RTC call failed.
 * (The countdown's first period is n s .. n s + 15.6 ms on the chip, manual
 * 4.8.3, so every countdown here fires at or after the second it was set for.) */
int         clock_arm_for_sleep(Clock *c, bool battery_empty);

#endif /* APP_CLOCK_H */
