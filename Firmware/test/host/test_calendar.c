// Calendar, every day of 2026..2099 checked against a simple version.
#include "test.h"
#include "calendar.h"
#include "config.h"

static DateTime mk(int y, int mo, int d, int h, int mi, int s)
{
  DateTime t;
  t.year = (uint16_t)y; t.month = (uint8_t)mo; t.day = (uint8_t)d;
  t.hour = (uint8_t)h; t.minute = (uint8_t)mi; t.second = (uint8_t)s;
  return t;
}

static bool same(const DateTime *a, const DateTime *b) { return dt_compare(a, b) == 0; }

static int oracle_mdays(int y, int m)
{
  static const int k[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  int leap = ((y % 4 == 0) && (y % 100 != 0)) || (y % 400 == 0);
  return (m == 2 && leap) ? 29 : k[m - 1];
}

static EventKind oracle_event(int m, int d)
{
  if ((m == 12) && (d == 20)) { return EVENT_BIRTHDAY; }
  if ((m == 1) && (d == 1))   { return EVENT_NEW_YEAR; }
  return EVENT_NONE;
}

static int oracle_age(int y, int m, int d)
{
  return y - 2008 - (((m < 12) || (d < 20)) ? 1 : 0);
}

TEST(calendar_config_is_the_agreed_one)
{
  CHECK_EQ_INT(2008, CFG_BIRTH_YEAR);
  CHECK_EQ_INT(12, CFG_BIRTHDAY_MONTH);
  CHECK_EQ_INT(20, CFG_BIRTHDAY_DAY);
  CHECK_EQ_INT(1, CFG_NEWYEAR_MONTH);
  CHECK_EQ_INT(1, CFG_NEWYEAR_DAY);
  CHECK_EQ_INT(2026, CFG_MIN_VALID_YEAR);
  CHECK_EQ_INT(2099, CFG_MAX_VALID_YEAR);
  CHECK(CFG_EVENT_WAKE_GRACE_S >= 10U);
  CHECK(CFG_EVENT_WAKE_GRACE_S < 3600U);
}

TEST(calendar_gift_lock_window)
{
  CHECK(!cal_locked(&(DateTime){ 2026, 12, 19, 12, 59, 59 }));
  CHECK(cal_locked(&(DateTime){ 2026, 12, 19, 13, 0, 0 }));
  CHECK(cal_locked(&(DateTime){ 2026, 12, 19, 23, 59, 59 }));
  CHECK(!cal_locked(&(DateTime){ 2026, 12, 20, 0, 0, 0 }));
  CHECK(!cal_locked(&(DateTime){ 2026, 12, 18, 18, 0, 0 }));
  CHECK(!cal_locked(&(DateTime){ 2027, 12, 19, 18, 0, 0 }));   // only once
  CHECK(!cal_locked(&(DateTime){ 2026, 11, 23, 18, 0, 0 }));
  CHECK(!cal_locked(&(DateTime){ 2026, 12, 19, 24, 0, 0 }));   // not sane
}

TEST(calendar_sanity)
{
  DateTime t = mk(2026, 1, 1, 0, 0, 0);
  CHECK(cal_time_is_sane(&t));
  t = mk(2025, 12, 31, 23, 59, 59); CHECK(!cal_time_is_sane(&t));
  t = mk(2000, 1, 1, 0, 0, 0);      CHECK(!cal_time_is_sane(&t));   // what the RV-3028 resets to
  t = mk(2099, 12, 31, 23, 59, 59); CHECK(cal_time_is_sane(&t));
  t = mk(2100, 1, 1, 0, 0, 0);      CHECK(!cal_time_is_sane(&t));
  t = mk(2026, 2, 29, 0, 0, 0);     CHECK(!cal_time_is_sane(&t));
  t = mk(2026, 12, 12, 0, 0, 0);    CHECK(cal_time_is_sane(&t));    // too early for an age, but it's a real date
  CHECK(!cal_time_is_sane(NULL));
}

TEST(calendar_every_day_event_age_and_next)
{
  for (int y = 2026; y <= 2099; y++)
  {
    for (int m = 1; m <= 12; m++)
    {
      for (int d = 1; d <= oracle_mdays(y, m); d++)
      {
        static const int hms[][3] = { { 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, { 12, 0, 0 }, { 23, 59, 59 } };
        for (unsigned k = 0; k < sizeof(hms) / sizeof(hms[0]); k++)
        {
          DateTime now = mk(y, m, d, hms[k][0], hms[k][1], hms[k][2]), start, want;
          EventKind kind = (EventKind)99;
          uint8_t age = 200U;
          int oa = oracle_age(y, m, d);
          bool ok;

          CHECK_EQ_INT(oracle_event(m, d), cal_event_today(&now));

          ok = cal_age(&now, &age);
          CHECK_EQ_INT(oa >= 18, ok);
          CHECK_EQ_INT(ok ? oa : 200, age);

          // next start after now: the birthday at 00:00, New Year on Dec 31 at 23:59:54
          // (Jan 1 has to be in range)
          if ((m < 12) || (d < 20))                       { want = mk(y, 12, 20, 0, 0, 0); }
          else if ((d < 31) || (hms[k][0] < 23))          { want = mk(y, 12, 31, 23, 59, 60 - (int)CFG_NEWYEAR_LEAD_S); }
          else                                            { want = mk(y + 1, 12, 20, 0, 0, 0); }
          ok = cal_next_event(&now, &start, &kind);
          if ((want.year > 2099) || ((want.month == 12) && (want.day == 31) && (y == 2099)))
          {
            CHECK(!ok);
          }
          else
          {
            CHECK(ok);
            CHECK(same(&start, &want));
            CHECK_EQ_INT((want.day == 20) ? EVENT_BIRTHDAY : EVENT_NEW_YEAR, kind);
            CHECK(dt_compare(&start, &now) > 0);
          }
        }
      }
    }
  }
}

TEST(calendar_event_starting_now_is_not_next)
{
  DateTime now = mk(2026, 12, 20, 0, 0, 0), s, want = mk(2026, 12, 31, 23, 59, 54);
  EventKind k;
  CHECK_EQ_INT(6, CFG_NEWYEAR_LEAD_S);
  CHECK(cal_next_event(&now, &s, &k));
  CHECK(same(&s, &want)); CHECK_EQ_INT(EVENT_NEW_YEAR, k);

  now = mk(2026, 12, 19, 23, 59, 59); want = mk(2026, 12, 20, 0, 0, 0);
  CHECK(cal_next_event(&now, &s, &k));
  CHECK(same(&s, &want)); CHECK_EQ_INT(EVENT_BIRTHDAY, k);

  now = mk(2027, 1, 1, 0, 0, 0); want = mk(2027, 12, 20, 0, 0, 0);
  CHECK(cal_next_event(&now, &s, &k));
  CHECK(same(&s, &want)); CHECK_EQ_INT(EVENT_BIRTHDAY, k);

  now = mk(2026, 12, 31, 23, 59, 53); want = mk(2026, 12, 31, 23, 59, 54);
  CHECK(cal_next_event(&now, &s, &k));
  CHECK(same(&s, &want)); CHECK_EQ_INT(EVENT_NEW_YEAR, k);

  now = mk(2026, 12, 31, 23, 59, 54); want = mk(2027, 12, 20, 0, 0, 0);   // New Year is already on
  CHECK(cal_next_event(&now, &s, &k));
  CHECK(same(&s, &want)); CHECK_EQ_INT(EVENT_BIRTHDAY, k);
}

TEST(calendar_end_of_range_and_bad_input)
{
  DateTime now = mk(2099, 12, 19, 23, 59, 59), s, want = mk(2099, 12, 20, 0, 0, 0);
  EventKind k = EVENT_NONE;
  uint8_t age = 7U;
  CHECK(cal_next_event(&now, &s, &k)); CHECK(same(&s, &want));
  now = mk(2099, 12, 20, 0, 0, 0);
  CHECK(!cal_next_event(&now, &s, &k));      // the RTC can't do Jan 1 2100

  now = mk(2025, 12, 19, 0, 0, 0);
  CHECK(!cal_next_event(&now, &s, &k));
  CHECK_EQ_INT(EVENT_NONE, cal_event_today(&now));
  now = mk(2025, 12, 20, 0, 0, 0);
  CHECK_EQ_INT(EVENT_NONE, cal_event_today(&now));   // not sane, so never an event
  CHECK(!cal_age(&now, &age)); CHECK_EQ_INT(7, age);
  now = mk(2000, 1, 1, 0, 0, 0);
  CHECK_EQ_INT(EVENT_NONE, cal_event_today(&now));
  CHECK(!cal_alarm_wake_is_real(&now, 60U, &k));
  now = mk(2026, 13, 1, 0, 0, 0);
  CHECK(!cal_next_event(&now, &s, &k));
  CHECK_EQ_INT(EVENT_NONE, cal_event_today(NULL));
  CHECK(!cal_age(NULL, &age));
}

TEST(calendar_age_boundaries)
{
  DateTime t; uint8_t a = 0U;
  t = mk(2026, 12, 19, 23, 59, 59); CHECK(!cal_age(&t, &a));      // 17 is below the minimum
  t = mk(2026, 12, 20, 0, 0, 0);    CHECK(cal_age(&t, &a)); CHECK_EQ_INT(18, a);
  t = mk(2027, 12, 19, 23, 59, 59); CHECK(cal_age(&t, &a)); CHECK_EQ_INT(18, a);
  t = mk(2027, 12, 20, 0, 0, 0);    CHECK(cal_age(&t, &a)); CHECK_EQ_INT(19, a);
  t = mk(2099, 12, 20, 0, 0, 0);    CHECK(cal_age(&t, &a)); CHECK_EQ_INT(91, a);
}

TEST(calendar_alarm_plan)
{
  DateTime s = mk(2026, 12, 20, 0, 0, 0);
  AlarmPlan p = cal_alarm_plan(&s);
  CHECK_EQ_INT(20, p.date); CHECK_EQ_INT(0, p.hour); CHECK_EQ_INT(0, p.minute);
  s = mk(2026, 12, 31, 23, 59, 54);                 // the alarm minute before New Year
  p = cal_alarm_plan(&s);
  CHECK_EQ_INT(31, p.date); CHECK_EQ_INT(23, p.hour); CHECK_EQ_INT(59, p.minute);
  s = mk(2030, 7, 9, 13, 45, 0);
  p = cal_alarm_plan(&s);
  CHECK_EQ_INT(9, p.date); CHECK_EQ_INT(13, p.hour); CHECK_EQ_INT(45, p.minute);
}

TEST(calendar_alarm_wake_real_vs_monthly_false_alarm)
{
  const uint16_t g = 60U;
  for (int y = 2026; y <= 2099; y++)
  {
    for (int m = 1; m <= 12; m++)
    {
      // the date alarm goes off on these days every month
      static const int dates[] = { 1, 20 };
      for (unsigned i = 0; i < 2U; i++)
      {
        int d = dates[i];
        EventKind want = oracle_event(m, d), k = (EventKind)99;
        // start of the event: midnight, or CFG_NEWYEAR_LEAD_S earlier for New Year
        int32_t lead = (want == EVENT_NEW_YEAR) ? (int32_t)CFG_NEWYEAR_LEAD_S : 0;
        DateTime t = mk(y, m, d, 0, 0, 0);
        bool sane_start = true;
        REQUIRE(dt_add_seconds(&t, -lead));
        sane_start = cal_time_is_sane(&t);
        CHECK_EQ_INT((want != EVENT_NONE) && sane_start, cal_alarm_wake_is_real(&t, g, &k));
        if ((want != EVENT_NONE) && sane_start) { CHECK_EQ_INT(want, k); }
        REQUIRE(dt_add_seconds(&t, (int32_t)g - 1));             // last second that still counts
        CHECK_EQ_INT((want != EVENT_NONE) && sane_start, cal_alarm_wake_is_real(&t, g, &k));
        REQUIRE(dt_add_seconds(&t, 1));                          // and now it's over
        CHECK(!cal_alarm_wake_is_real(&t, g, &k));
        t = mk(y, m, d, 12, 0, 0);
        CHECK(!cal_alarm_wake_is_real(&t, g, &k));
      }
      {
        // a second before midnight only New Year counts
        int d = oracle_mdays(y, m);
        EventKind k;
        DateTime t = mk(y, m, d, 23, 59, 59);
        bool ny = (m == 12) && (y < 2099);
        CHECK_EQ_INT(ny, cal_alarm_wake_is_real(&t, 3600U, &k));
        if (ny) { CHECK_EQ_INT(EVENT_NEW_YEAR, k); }
        t = mk(y, m, d, 23, 59, 59 - (int)CFG_NEWYEAR_LEAD_S);   // a second before it starts
        CHECK(!cal_alarm_wake_is_real(&t, 3600U, &k));
      }
    }
  }
  {
    EventKind k;
    DateTime t = mk(2026, 12, 20, 0, 0, 0);
    CHECK(!cal_alarm_wake_is_real(&t, 0U, &k));           // no grace, nothing is real
    t = mk(2026, 12, 20, 18, 0, 0);
    CHECK(cal_alarm_wake_is_real(&t, 65535U, &k));        // a really long grace (18 h of 65535 s)
    CHECK_EQ_INT(EVENT_BIRTHDAY, k);
  }
}
