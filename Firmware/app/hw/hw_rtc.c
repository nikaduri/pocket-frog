/**
 * @file    hw_rtc.c
 * @brief   RtcPort on the RV-3028 (src/rv3028.c), and the settime mailbox.
 *          Every port function must be called with VDD_SW on (the I2C
 *          pull-ups hang on it; hw_rails_on() also re-inits I2C1).
 *
 * Owner: RTC and calendar workstream.
 */
#include "hw.h"
#include "rv3028.h"
#include "sys.h"

#define TICK_WAIT_MS 1100U   /* step_on_tick: longest wait for the next second */

#define RTC_BAD_FIELD 0xFFU   /* makes dt_is_valid() fail for garbage BCD */

/* A field read from the chip: masked, and checked to be real BCD. */
static uint8_t field(uint8_t raw, uint8_t mask)
{
  uint8_t v = (uint8_t)(raw & mask);
  return dt_bcd_is_valid(v) ? dt_bcd_to_bin(v) : RTC_BAD_FIELD;
}

static int get_time(void *ctx, DateTime *t)
{
  uint8_t r[7];
  int st;
  (void)ctx;
  /* One burst read: the RV-3028 latches the time registers for it. */
  st = RV3028_Read(RV3028_REG_SECONDS, r, sizeof(r));
  if (st != 0) { return st; }
  t->second = field(r[0], 0x7FU);
  t->minute = field(r[1], 0x7FU);
  t->hour   = field(r[2], 0x3FU);
  t->day    = field(r[4], 0x3FU);
  t->month  = field(r[5], 0x1FU);
  t->year   = dt_bcd_is_valid(r[6]) ? (uint16_t)(2000U + dt_bcd_to_bin(r[6])) : 0U;
  return 0;
}

/* Seconds to Year in one burst (the chip blocks its counters for it). */
static int write_time(const DateTime *t)
{
  uint8_t r[7];
  r[0] = dt_bin_to_bcd(t->second);
  r[1] = dt_bin_to_bcd(t->minute);
  r[2] = dt_bin_to_bcd(t->hour);
  r[3] = dt_weekday(t);
  r[4] = dt_bin_to_bcd(t->day);
  r[5] = dt_bin_to_bcd(t->month);
  r[6] = dt_bin_to_bcd((uint8_t)(t->year - 2000U));
  return RV3028_Write(RV3028_REG_SECONDS, r, sizeof(r));
}

static int set_time(void *ctx, const DateTime *t)
{
  bool ee_written;
  int st;
  (void)ctx;
  if (!dt_is_valid(t)) { return -4; }
  /* 24 h mode first (one register, no EEPROM), so the hours are read right. */
  st = RV3028_UpdateBits(RV3028_REG_CTRL2, RV3028_CTRL2_12_24, 0x00U);
  if (st != 0) { return st; }
  /* Writing the Seconds register also resets the 1 Hz prescaler. The time
   * goes in first: the EEPROM update below can take ~100 ms (first run
   * only), which must not make the clock late. */
  st = write_time(t);
  if (st != 0) { return st; }
  /* Coin cell switch-over and CLKOUT off (EEPROM only if it differs). */
  return RV3028_ConfigureBackup(&ee_written);
}

/* Drift trim: poll the time (one burst read is under 1 ms at 100 kHz)
 * until the seconds change, then write the stepped time right away. The
 * write restarts the prescaler, so the new second starts the ~2 ms the
 * read and write take late, instead of up to a whole second. */
static int step_on_tick(void *ctx, int32_t seconds)
{
  DateTime t0, t;
  uint32_t start = millis();
  int st = get_time(ctx, &t0);
  if (st != 0) { return st; }
  do
  {
    st = get_time(ctx, &t);
    if (st != 0) { return st; }
    if ((millis() - start) > TICK_WAIT_MS) { return -2; }
  } while (t.second == t0.second);
  if (!dt_is_valid(&t) || !dt_add_seconds(&t, seconds)) { return -4; }
  return write_time(&t);
}

static int get_flags(void *ctx, uint8_t *f)
{
  uint8_t s;
  int st;
  (void)ctx;
  st = RV3028_ReadReg(RV3028_REG_STATUS, &s);
  if (st != 0) { return st; }
  *f = (uint8_t)(s & 0x3FU);       /* RTC_FLAG_* use the chip's bit positions */
  return 0;
}

static int clear_flags(void *ctx, uint8_t f)
{
  (void)ctx;
  /* Flags clear on a written 0 and ignore a written 1, so one plain write
   * clears exactly these and cannot lose a flag that sets meanwhile (a
   * read-modify-write could). EEbusy and CLKF: written 1 / read-only. */
  return RV3028_WriteReg(RV3028_REG_STATUS, (uint8_t)~(f & 0x3FU));
}

static int set_alarm(void *ctx, const AlarmPlan *p)
{
  (void)ctx;
  if ((p->date < 1U) || (p->date > 31U) || (p->hour > 23U) || (p->minute > 59U)) { return -4; }
  return RV3028_SetDateAlarm(p->date, p->hour, p->minute);   /* AIE off, AF cleared, armed, AIE on */
}

static int disable_alarm(void *ctx)            { (void)ctx; return RV3028_DisableAlarm(); }
static int start_countdown(void *ctx, uint16_t s) { (void)ctx; return RV3028_StartCountdown(s); }
static int stop_countdown(void *ctx)           { (void)ctx; return RV3028_StopCountdown(); }

static const RtcPort s_port = { 0, get_time, set_time, get_flags, clear_flags,
                                set_alarm, disable_alarm, start_countdown, stop_countdown,
                                step_on_tick };

/* The settime mailbox, written over SWD by tools/settime.py. It lives in
 * .noinit, which the linker script puts first in RAM (0x20000000), so the
 * startup code never clears it; the tool reads its address from the .map
 * file (symbol g_settime_mailbox). Garbage after power-up is harmless:
 * settime_take() only accepts a request with the magic and a good check. */
__attribute__((section(".noinit"), used)) SetTimeMailbox g_settime_mailbox;

const RtcPort  *hw_rtc_port(void)         { return &s_port; }
SetTimeMailbox *hw_settime_mailbox(void)  { return &g_settime_mailbox; }
