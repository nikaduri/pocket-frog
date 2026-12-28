/*
 * Dates and times, no hardware.
 *
 * Everything is Georgian local time (UTC+4, no DST), same as what's in the RV-3028.
 * Works from 2000-01-01 00:00:00 to 2099-12-31 23:59:59, which is all the RTC can hold.
 * Bad input never crashes anything, you just get false or 0 back.
 */
#ifndef APP_DATETIME_H
#define APP_DATETIME_H

#include <stdint.h>
#include <stdbool.h>

typedef struct
{
  uint16_t year;    // 2000..2099
  uint8_t  month;   // 1..12
  uint8_t  day;     // 1..days in month
  uint8_t  hour;    // 0..23
  uint8_t  minute;  // 0..59
  uint8_t  second;  // 0..59
} DateTime;

bool     dt_is_leap(uint16_t year);
uint8_t  dt_days_in_month(uint16_t year, uint8_t month);   // 0 if the month is bad
bool     dt_is_valid(const DateTime *t);                   // every field in range

// 0 = Sunday .. 6 = Saturday, 0 for bad input
uint8_t  dt_weekday(const DateTime *t);

// seconds since 2000-01-01 00:00:00 local, false if t isn't valid
bool     dt_to_seconds(const DateTime *t, uint32_t *out);
// the other way round, false past 2099-12-31 23:59:59
bool     dt_from_seconds(uint32_t s, DateTime *out);

// <0, 0, >0 like strcmp, both have to be valid
int      dt_compare(const DateTime *a, const DateTime *b);

// Adds seconds, can be negative. If that would leave the valid range it returns false
// and leaves t alone.
bool     dt_add_seconds(DateTime *t, int32_t delta);

// BCD for the RV-3028 registers
uint8_t  dt_bcd_to_bin(uint8_t bcd);
uint8_t  dt_bin_to_bcd(uint8_t bin);   // 0..99, anything above gives 0
bool     dt_bcd_is_valid(uint8_t bcd); // both digits are 0..9

#endif // APP_DATETIME_H
