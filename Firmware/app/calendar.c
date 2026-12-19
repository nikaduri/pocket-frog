/**
 * @file    calendar.c
 * @brief   See calendar.h.
 */
#include "calendar.h"
#include "config.h"

typedef struct { uint8_t month, day; EventKind kind; } EventDay;

static const EventDay k_events[] = {
  { CFG_NEWYEAR_MONTH,  CFG_NEWYEAR_DAY,  EVENT_NEW_YEAR },
  { CFG_BIRTHDAY_MONTH, CFG_BIRTHDAY_DAY, EVENT_BIRTHDAY },
};
#define N_EVENTS (sizeof(k_events) / sizeof(k_events[0]))

bool cal_time_is_sane(const DateTime *now)
{
  return dt_is_valid(now) && (now->year >= CFG_MIN_VALID_YEAR) && (now->year <= CFG_MAX_VALID_YEAR);
}

EventKind cal_event_today(const DateTime *now)
{
  if (!cal_time_is_sane(now)) { return EVENT_NONE; }
  for (unsigned i = 0U; i < N_EVENTS; i++)
  {
    if ((now->month == k_events[i].month) && (now->day == k_events[i].day)) { return k_events[i].kind; }
  }
  return EVENT_NONE;
}

bool cal_age(const DateTime *now, uint8_t *age)
{
  int a;
  bool before_birthday;
  if ((age == 0) || !cal_time_is_sane(now)) { return false; }
  before_birthday = (now->month < CFG_BIRTHDAY_MONTH) ||
                    ((now->month == CFG_BIRTHDAY_MONTH) && (now->day < CFG_BIRTHDAY_DAY));
  a = (int)now->year - (int)CFG_BIRTH_YEAR - (before_birthday ? 1 : 0);
  if ((a < (int)CFG_MIN_AGE) || (a > 255)) { return false; }
  *age = (uint8_t)a;
  return true;
}

/* Start of event i in year y: its midnight, minus the lead for New Year
 * (so New Year y starts on Dec 31 of y - 1). False when the event's day or
 * its start is outside the RTC range. */
static bool event_start(unsigned i, uint16_t y, DateTime *start)
{
  DateTime m = { y, k_events[i].month, k_events[i].day, 0U, 0U, 0U };
  if (!cal_time_is_sane(&m)) { return false; }
  if ((k_events[i].kind == EVENT_NEW_YEAR) && !dt_add_seconds(&m, -(int32_t)CFG_NEWYEAR_LEAD_S)) { return false; }
  if (!cal_time_is_sane(&m)) { return false; }
  *start = m;
  return true;
}

bool cal_next_event(const DateTime *now, DateTime *start, EventKind *kind)
{
  bool found = false;
  DateTime best = { 0U, 0U, 0U, 0U, 0U, 0U };
  EventKind best_kind = EVENT_NONE;

  if ((start == 0) || !cal_time_is_sane(now)) { return false; }

  /* Every event start in this year and the next; keep the earliest one
   * strictly after now. A start past the RTC range is invalid and skipped. */
  for (uint16_t y = now->year; y <= (uint16_t)(now->year + 1U); y++)
  {
    for (unsigned i = 0U; i < N_EVENTS; i++)
    {
      DateTime s;
      if (!event_start(i, y, &s))          { continue; }
      if (dt_compare(&s, now) <= 0)        { continue; }
      if (found && (dt_compare(&s, &best) >= 0)) { continue; }
      best = s; best_kind = k_events[i].kind; found = true;
    }
  }
  if (!found) { return false; }
  *start = best;
  if (kind != 0) { *kind = best_kind; }
  return true;
}

AlarmPlan cal_alarm_plan(const DateTime *event_start)
{
  AlarmPlan p;
  p.date   = event_start->day;
  p.hour   = event_start->hour;
  p.minute = event_start->minute;
  return p;
}

bool cal_alarm_wake_is_real(const DateTime *now, uint16_t grace_s, EventKind *kind)
{
  uint32_t s_now;
  if (!cal_time_is_sane(now) || !dt_to_seconds(now, &s_now)) { return false; }
  for (uint16_t y = now->year; y <= (uint16_t)(now->year + 1U); y++)
  {
    for (unsigned i = 0U; i < N_EVENTS; i++)
    {
      DateTime s;
      uint32_t s_start;
      if (!event_start(i, y, &s) || !dt_to_seconds(&s, &s_start)) { continue; }
      if ((s_now >= s_start) && ((s_now - s_start) < grace_s))
      {
        if (kind != 0) { *kind = k_events[i].kind; }
        return true;
      }
    }
  }
  return false;
}

bool cal_locked(const DateTime *now)
{
  return cal_time_is_sane(now) && (now->year == CFG_LOCK_YEAR) && (now->month == CFG_BIRTHDAY_MONTH) &&
         (now->day == (uint8_t)(CFG_BIRTHDAY_DAY - 1U)) && (now->hour >= CFG_LOCK_HOUR);
}
