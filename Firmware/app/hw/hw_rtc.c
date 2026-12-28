/*
 * RtcPort on top of src/rv3028.c, and the settime mailbox. VDD_SW has to be on for all
 * of it because of the I2C pull-ups (hw_rails_on() also re-inits I2C1).
 */
#include "hw.h"
#include "rv3028.h"
#include "sys.h"

#define TICK_WAIT_MS 1100U   // longest step_on_tick waits for the next second

#define RTC_BAD_FIELD 0xFFU   // garbage BCD becomes this, so dt_is_valid() fails

// one field from the chip, masked and checked to be real BCD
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
  // one burst, the RV-3028 latches the time for it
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

// seconds to year in one burst, the chip holds its counters meanwhile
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
  // 24 h mode first (one register, no EEPROM) so the hours come out right
  st = RV3028_UpdateBits(RV3028_REG_CTRL2, RV3028_CTRL2_12_24, 0x00U);
  if (st != 0) { return st; }
  // Writing the seconds also resets the 1 Hz prescaler. Write the time first, because
  // the EEPROM update below can take ~100 ms (only the first time) and would make the
  // clock late.
  st = write_time(t);
  if (st != 0) { return st; }
  // coin cell switchover and CLKOUT off, only touches the EEPROM if it differs
  return RV3028_ConfigureBackup(&ee_written);
}

// Drift trim: read the time over and over (under 1 ms each at 100 kHz) until the second
// changes, then write the new time right away. The write restarts the prescaler, so this
// way we're only off by the ~2 ms it takes and not up to a whole second.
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
  *f = (uint8_t)(s & 0x3FU);       // RTC_FLAG_* are the same bits as on the chip
  return 0;
}

static int clear_flags(void *ctx, uint8_t f)
{
  (void)ctx;
  // Writing 0 clears a flag and writing 1 does nothing, so one write clears just these.
  // Read-modify-write could lose a flag that gets set in between. EEbusy and CLKF:
  // written as 1 / read-only.
  return RV3028_WriteReg(RV3028_REG_STATUS, (uint8_t)~(f & 0x3FU));
}

static int set_alarm(void *ctx, const AlarmPlan *p)
{
  (void)ctx;
  if ((p->date < 1U) || (p->date > 31U) || (p->hour > 23U) || (p->minute > 59U)) { return -4; }
  return RV3028_SetDateAlarm(p->date, p->hour, p->minute);   // AIE off, clear AF, set the alarm, AIE on
}

static int disable_alarm(void *ctx)            { (void)ctx; return RV3028_DisableAlarm(); }
static int start_countdown(void *ctx, uint16_t s) { (void)ctx; return RV3028_StartCountdown(s); }
static int stop_countdown(void *ctx)           { (void)ctx; return RV3028_StopCountdown(); }

static const RtcPort s_port = { 0, get_time, set_time, get_flags, clear_flags,
                                set_alarm, disable_alarm, start_countdown, stop_countdown,
                                step_on_tick };

/* The settime mailbox, tools/settime.py writes it over SWD. It's in .noinit, which the
 * linker script puts first in RAM (0x20000000), so the startup code doesn't clear it.
 * The tool finds it in the .map file as g_settime_mailbox. After power-up it's full of
 * garbage, but settime_take() only takes a request with the right magic and check. */
__attribute__((section(".noinit"), used)) SetTimeMailbox g_settime_mailbox;

const RtcPort  *hw_rtc_port(void)         { return &s_port; }
SetTimeMailbox *hw_settime_mailbox(void)  { return &g_settime_mailbox; }
