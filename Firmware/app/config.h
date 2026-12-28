/*
 * All the numbers worth tuning are in here, for the whole frog app. No hardware headers,
 * this gets compiled into the PC tests too.
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

// Your own values can go in app/config_local.h, which git ignores. make app picks it up,
// the tests always use the example values below.
#ifdef CFG_USE_LOCAL
#include "config_local.h"
#endif

// people and dates
#ifndef CFG_BIRTH_YEAR
#define CFG_BIRTH_YEAR          2008U
#endif
#ifndef CFG_BIRTHDAY_MONTH
#define CFG_BIRTHDAY_MONTH      12U
#endif
#ifndef CFG_BIRTHDAY_DAY
#define CFG_BIRTHDAY_DAY        20U
#endif
// Golden birthday: turning the same age as the day of the month, so 20 on Dec 20, 2028.
// That show gets an extra golden scene.
#define CFG_GOLDEN_AGE          CFG_BIRTHDAY_DAY
#ifndef CFG_OWNER_NAME
#define CFG_OWNER_NAME          "Frog fan"   // for the About page
#endif
#define CFG_MAKER_NAME          "Nika"
#define CFG_NEWYEAR_MONTH       1U
#define CFG_NEWYEAR_DAY         1U
// Christmas tree next to the frog on the home screen, Dec 25 to Jan 16 every year, both
// days included. Needs a trusted clock.
#define CFG_XMAS_FROM_DAY       25U     // December
#define CFG_XMAS_TO_DAY         16U     // January
// The gift part. From this hour on the day before the first birthday with the frog, all
// you get is "Not yet! See you at midnight" until the birthday starts at 00:00. Only
// happens in CFG_LOCK_YEAR.
#define CFG_LOCK_YEAR           2026U
#define CFG_LOCK_HOUR           13U     // Dec 19, 13:00

// The RTC runs on Georgian time (UTC+4, no daylight saving since 2005). If the year is
// below this or the age is below CFG_MIN_AGE, the clock is wrong: we show the clock
// error screen and never play a show.
#define CFG_MIN_VALID_YEAR      2026U
#define CFG_MAX_VALID_YEAR      2099U   // the RV-3028 year register is 00..99
#define CFG_MIN_AGE             (CFG_MIN_VALID_YEAR - CFG_BIRTH_YEAR)
#define CFG_UTC_OFFSET_MIN      240     // only the settime tool uses this

/* Drift trim. The RV-3028 on this board ran 248 ppm slow because its crystal got too hot
 * while soldering. The EEPROM offset is already at the maximum, +243 ppm, and this is
 * what's left in parts per billion (measured 2026-12-18 against NTP: -8.4 ppm, about 0.7
 * s a day). clock_trim() adds the whole seconds back on a wake, counting from the last
 * settime or clock fix. 0 turns it off.
 *
 * To retune: settime, wait a week or two, measure the error e in seconds after d days,
 * then PPB += e / (d * 86400) * 1e9. */
#define CFG_RTC_SLOW_PPB        8400U
// if more than this is owed the reference must be bad, so start over
#define CFG_RTC_TRIM_MAX_S      3600U

// an RTC alarm wake only counts as the event this many seconds after its start (booting
// takes well under one)
#define CFG_EVENT_WAKE_GRACE_S  120U
// If we go to sleep this close to an event, the 1 Hz countdown wakes us instead of the
// date alarm. Otherwise setting the alarm could race its own minute.
#define CFG_EVENT_NEAR_S        10U
// New Year starts this long before midnight. The device wakes on Dec 31 at 23:59:(60 -
// lead) so the 3-2-1 runs on the real last three seconds and the fireworks start at
// 00:00:00. Birthdays just start at 00:00.
#define CFG_NEWYEAR_LEAD_S      6U

// timing
#define CFG_FRAME_MS            33U     // ~30 fps
#define CFG_IDLE_SLEEP_MS       30000U  // no press for this long -> goodnight -> Shutdown
#define CFG_IDLE_SLEEP_LOW_MS   10000U  // same but under CFG_BATT_LOW_PCT

// Buzzer loudness for each Settings.volume: PWM high time = period >> shift, so 1 is 50
// % (what it used to be fixed at). A magnetic buzzer gets quieter with a shorter pulse.
#define CFG_VOL_SHIFT_LOW       5U      // about 3 %
#define CFG_VOL_SHIFT_MEDIUM    3U      // 12.5 %, default
#define CFG_VOL_SHIFT_HIGH      1U      // 50 %

// UART log on CON5 (PA10, 115200 8N1) while awake. Prints boot, buttons, screens, power
// decisions and the RTC time once a second. For production use make app LOG=0 or set
// this to 0.
#ifndef CFG_UART_LOG
#define CFG_UART_LOG            1
#endif
#define CFG_CHARGE_SCREEN_MS    30000U  // idle on USB -> dim charging screen
#define CFG_EMPTY_POLL_S        60U     // at 0 % the RTC wakes us this often to look for USB

// buttons
#define CFG_DEBOUNCE_MS         30U
#define CFG_LONG_PRESS_MS       800U    // BTN1 long = Back, also skips a show
#define CFG_SECRET_HOLD_MS      10000U  // hold both for the hidden clock fix screen
// The buttons are on top of the case, left and right. Set this to 0 if BTN1 ends up on
// the right, the hints on screen follow it.
#define CFG_BTN1_IS_LEFT        1
/* If a button is held this long it's being squashed in a bag, so it stops counting as
 * activity and the device can sleep. If BTN1 is still down CFG_BTN1_RELEASE_WAIT_MS into
 * going to sleep, it's left out of the wake-up pins and the RTC wakes us
 * CFG_EMPTY_POLL_S later to check again. */
#define CFG_BTN_STUCK_MS        20000U
#define CFG_BTN1_RELEASE_WAIT_MS 2000U

// battery
#define CFG_BATT_FULL_MV        4150U   // 100 % at rest
#define CFG_BATT_EMPTY_MV       3300U   // 0 % at rest, shut down for good
#define CFG_BATT_LOW_PCT        20U     // "low battery" starts below this
// gauge model for battery.c, should be measured on the real board
#define CFG_BATT_RINT_MOHM      300U    // cell + protection FETs + wiring
#define CFG_BATT_CAPACITY_MAH   180U    // LiPo on CON4
#define CFG_BATT_CHARGE_MA      100U    // MCP73831: 1000 V / 10k R_PROG, constant current phase
/* Current while awake, for the sag correction (appcore.c). These are rough numbers from
 * the datasheets, measure and tune:
 *   MCU at 16 MHz, sleeping between frames, plus LDO and RTC     ~1.2 mA
 *   SSD1306 charge pump and driver, on but nothing lit           ~0.6 mA
 *   every pixel lit at contrast 0xFF                              ~25 mA
 *   buzzer playing (magnetic, 50 % PWM from VDD_SW, with rests)   ~25 mA */
#define CFG_LOAD_MCU_UA         1200U
#define CFG_LOAD_OLED_BASE_UA   600U
#define CFG_LOAD_OLED_FULL_MA   25U
#define CFG_LOAD_BUZZER_MA      25U
// gauge behaviour, in tenths of a percent
#define CFG_BATT_HYST_DPCT      20U     // shown % can lag the estimate by up to 2 %
#define CFG_BATT_REJUMP_DPCT    80U     // 8 % above the shown value at wake means it was charged while
                                        // off
#define CFG_BATT_AWAKE_DPCT     20U     // awake readings can go 2 % under the rested one (plus what was
                                        // used)

// display
#define CFG_SCREEN_W            128
#define CFG_SCREEN_H            64
#define CFG_STATUSBAR_H         9
// The panel has two colours: rows 0..CFG_YELLOW_ROWS-1 are yellow and the rest blue,
// with a thin dark gap. The status bar and titles go in the yellow part. Don't draw
// anything across the split.
#define CFG_YELLOW_ROWS         16

// ui timing
#define CFG_UI_SLIDE_MS         150U    // menu cards sliding, list highlight
#define CFG_UI_TRANSITION_MS    150U    // fade between screens
#define CFG_UI_LOCK_SHAKE_MS    360U    // gift lock, a press shakes the text
#define CFG_UI_WAKE_FADE_MS     300U    // fade in at wake-up
#define CFG_UI_SLEEP_FADE_MS    500U    // fade to black before Shutdown
#define CFG_UI_GOODNIGHT_MS     2000U   // yawn and "z z Z" before the fade
#define CFG_UI_LOW_NOTICE_MS    1500U   // low battery card at wake
#define CFG_UI_EMPTY_ICON_MS    1000U   // empty battery icon at 0 %
#define CFG_UI_PLEASE_CHARGE_MS 2000U   // "Please charge me" before the fade
#define CFG_UI_BOW_MS           1500U   // frog bows after a song
#define CFG_UI_BURNIN_MS        60000U  // how often the charging screen moves, against burn-in
#define CFG_UI_DIM_CONTRAST     0x01U   // contrast of the charging screen
#define CFG_UI_FIX_IDLE_MS      120000U // the hidden clock fix closes after 2 min without a press

// frog and shows
#define CFG_FROG_WAKE_MS          600U    // pops up, blinks, waves
#define CFG_FROG_BOOP_MS          1000U   // squish, then some random reaction
#define CFG_FROG_GOODNIGHT_MS     2000U   // yawn, eyes close, z z Z
#define CFG_FROG_STARTLED_MS      800U
#define CFG_FROG_BOW_MS           1500U   // same as CFG_UI_BOW_MS
#define CFG_FROG_BLOW_MS          1600U   // blowing out the candle
#define CFG_FROG_DEFAULT_BEAT_MS  500U    // for dancing when there's no music
// the frog never draws over the battery in the status bar (screen px)
#define CFG_FROG_KEEPOUT_X0       97
#define CFG_FROG_KEEPOUT_Y1       12

#endif // APP_CONFIG_H
