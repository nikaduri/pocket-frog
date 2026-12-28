/*
 * Board GPIO setup, power rails, battery and charger readings, buttons, wake-up source,
 * and getting into Standby and Shutdown.
 *
 * Where the power goes (Sheet1/Sheet2):
 *   USB-C J1 -> VBUS_5V -> MCP73831 charger U7 -> VBAT (Li-ion on CON4,
 *   protected by BQ29700 U6 + FDC6305N)
 *   VBAT -> TPS7A0230 LDO U5 -> +3 V (MCU, RV-3028), always on
 *   +3 V -> TPS22860 U4 (ON = PA4) -> VDD_SW: OLED, I2C pull-ups R4/R5, buzzer
 *   VBAT -> TPS22860 U3 (ON = PA5) -> R2/R3 100k/100k -> PA6 (ADC1_IN10)
 *   VBUS_5V -> R18/R19 100k/100k -> PA9 (about 2.5 V with USB plugged in)
 *   U7 STAT -> R17 100k -> PB0, R16 100k to GND. LD1 is on while charging.
 *   Both load switches have 1M pull-downs (R6, R7), so they're off in Standby.
 */
#ifndef POWER_H
#define POWER_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
  CHG_NO_USB = 0,     // no VBUS
  CHG_CHARGING,       // VBUS there, STAT low (LD1 on)
  CHG_DONE,           // VBUS there, STAT high
  CHG_INCONSISTENT,   // STAT high without VBUS, check R16..R19 and U7
} chg_state_t;

typedef enum
{
  WAKE_POWER_ON = 0,  // cold boot, reset pin or some other reset
  WAKE_STANDBY_BTN1,  // Standby, woken by WKUP1 (PA0, BTN1)
  WAKE_STANDBY_RTC,   // Standby, woken by WKUP4 (PA2, RTC INT)
  WAKE_STANDBY_OTHER, // Standby, but no wake-up flag set
  WAKE_SHUTDOWN_BTN1, // Shutdown, WUF1 survived
  WAKE_SHUTDOWN_RTC,  // Shutdown, WUF4 survived
  WAKE_SHUTDOWN,      // Shutdown, no idea why, look at PA0 / PA2
} wake_t;

void        board_gpio_init(void);       // puts every board pin in its run-mode state

wake_t      power_wake_reason(uint32_t *rcc_csr);  // call this first, it clears the flags
const char *power_wake_str(wake_t w);

void        power_vdd_sw(bool on);       // PA4, also re-inits I2C1 after switching on
bool        power_vdd_sw_is_on(void);
uint32_t    power_vbat_mv(void);         // PA5 on, read PA6 x2, PA5 off

bool        power_usb_present(void);
bool        power_chg_stat_high(void);
chg_state_t power_chg_state(void);
const char *power_chg_str(chg_state_t s);

bool        btn1_pressed(void);          // PA0, active low
bool        btn2_pressed(void);          // PA15, active low
bool        rtc_int_active(void);        // PA2, active low

// Standby, wakes on BTN1 (WKUP1 low) or RTC INT (WKUP4 low). PWR_PUCRA keeps the PA0/PA2
// pull-ups on. Turn VDD_SW off and set the RTC first. Waking up is a reset, so this
// never returns.
void        power_enter_standby(void) __attribute__((noreturn));

/* Shutdown, the lowest mode (LPMS = 1xx): no BOR, no SRAM, about 16 nA for the MCU. Same
 * wake-up pins and pull-ups as Standby. Waking up is a reset that clears PWR_SR1, so we
 * leave a marker in TAMP_BKP0R, which survives, and power_wake_reason() can tell it was
 * Shutdown. Never returns. */
void        power_enter_shutdown(void) __attribute__((noreturn));
// Same, but with btn1_wake = false only RTC INT can wake us, for when BTN1 is still held
// and would wake us right away. power_wake_reason() then reports WAKE_SHUTDOWN_RTC.
void        power_enter_shutdown_ex(bool btn1_wake) __attribute__((noreturn));

#endif // POWER_H
