/*
 * Setting the clock over SWD, since the board has no UART input.
 *
 * `make settime` runs tools/settime.py. It gets the time from an NTP server, converts it
 * to Georgian time (UTC+4) and, right on a second, writes a SetTimeMailbox into the RAM
 * of the running MCU using STM32_Programmer_CLI in hot-plug mode. The firmware checks
 * the mailbox every frame while awake and passes it to clock_set(). It lives in .noinit,
 * and the tool finds the address in the .map file.
 */
#ifndef APP_SETTIME_H
#define APP_SETTIME_H

#include <stdint.h>
#include <stdbool.h>
#include "datetime.h"

#define SETTIME_MAGIC 0x54494D45UL   // "TIME"

typedef struct
{
  uint32_t magic;      // SETTIME_MAGIC while there's a request waiting
  uint16_t year;
  uint8_t  month, day, hour, minute, second;
  uint8_t  pad;
  uint32_t check;      // settime_check() of the fields above
} SetTimeMailbox;

uint32_t settime_check(const SetTimeMailbox *m);

// If there's a valid, sane request in the mailbox, copies it to *t, clears the mailbox
// (magic = 0) and returns true. Otherwise false, and a corrupt mailbox gets cleared too.
bool     settime_take(SetTimeMailbox *m, DateTime *t);

#endif // APP_SETTIME_H
