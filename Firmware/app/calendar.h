/*
 * Which days are special, how old the owner is, and when to wake up next.
 *
 * Events start at 00:00:00 local time and last the whole day:
 *   EVENT_BIRTHDAY  Dec 20   (CFG_BIRTHDAY_MONTH / CFG_BIRTHDAY_DAY)
 *   EVENT_NEW_YEAR  Jan 1    (CFG_NEWYEAR_MONTH / CFG_NEWYEAR_DAY)
 *
 * The RV-3028 alarm has no month field, so an alarm for the 20th at 00:00 goes off every
 * month. cal_alarm_wake_is_real() sorts out the real ones.
 */
#ifndef APP_CALENDAR_H
#define APP_CALENDAR_H

#include <stdint.h>
#include <stdbool.h>
#include "datetime.h"

typedef enum
{
  EVENT_NONE = 0,
  EVENT_BIRTHDAY,
  EVENT_NEW_YEAR,
} EventKind;

// what goes into the RV-3028 alarm registers for the next event
typedef struct
{
  uint8_t date;     // 1..31
  uint8_t hour;     // 0..23
  uint8_t minute;   // 0..59
} AlarmPlan;

// valid, and the year is in CFG_MIN_VALID_YEAR..CFG_MAX_VALID_YEAR
bool      cal_time_is_sane(const DateTime *now);

// the event on this day, or EVENT_NONE (also if the time makes no sense)
EventKind cal_event_today(const DateTime *now);

// The owner's age at `now`, counting from Dec 20 00:00. Returns false and doesn't touch *age
// if the time isn't sane or the age is below CFG_MIN_AGE. The caller should treat
// that as a broken clock.
bool      cal_age(const DateTime *now, uint8_t *age);

/* Finds the next event start after `now`. If one starts exactly at `now` it doesn't
 * count, that one is already happening. Birthdays start at 00:00:00. New Year starts on
 * Dec 31 at 23:59:(60 - CFG_NEWYEAR_LEAD_S) so that the live 3-2-1 ends right at
 * midnight, but cal_event_today still says Jan 1 for it. Returns false if the time isn't
 * sane or the next event is past CFG_MAX_VALID_YEAR. */
bool      cal_next_event(const DateTime *now, DateTime *start, EventKind *kind);

// alarm registers for a start time from cal_next_event
AlarmPlan cal_alarm_plan(const DateTime *event_start);

// True only in the first grace_s seconds after an event start, since booting takes a
// moment. False for the monthly alarms in the wrong month, and also for the 23:59:00
// alarm before New Year (the countdown takes over from there).
bool      cal_alarm_wake_is_real(const DateTime *now, uint16_t grace_s, EventKind *kind);

// The gift lock, Dec 19 of CFG_LOCK_YEAR from CFG_LOCK_HOUR:00 until the birthday starts
// at midnight. False if the time isn't sane.
bool      cal_locked(const DateTime *now);

#endif // APP_CALENDAR_H
