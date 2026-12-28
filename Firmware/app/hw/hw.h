/*
 * Everything the app needs from the board. Nothing in app/hw/ is built for the PC tests,
 * and the rest of the app only touches hardware through this header.
 *
 *   hw_board.c    boot, rails, buttons, battery ADC, Shutdown
 *   hw_rtc.c      RtcPort and the settime mailbox
 *   hw_nv.c       NvPort, saves things in the RV-3028
 *   hw_tone.c     TonePort on TIM2_CH4
 *   hw_display.c  DisplayPort on the SSD1306
 *   app_main.c    the main loop
 */
#ifndef APP_HW_H
#define APP_HW_H

#include <stdint.h>
#include <stdbool.h>
#include "../clock.h"
#include "../settime.h"
#include "../settings.h"
#include "../music.h"
#include "../gfx.h"
#include "../battery.h"

typedef enum
{
  HW_WAKE_COLD = 0,   // power-on, reset pin or debugger
  HW_WAKE_BTN1,       // WKUP1 (PA0)
  HW_WAKE_RTC,        // WKUP4 (PA2), alarm or countdown, the Clock knows which
} HwWake;

// hw_board.c
HwWake       hw_boot(void);                 // clock, GPIO, wake reason. Has to be called first.
void         hw_rails_on(void);             // VDD_SW on, so the OLED, buzzer and I2C work
bool         hw_btn1_down(void);
bool         hw_btn2_down(void);
uint16_t     hw_vbat_mv(void);              // load switch on, ADC, off again
ChargerState hw_charger(void);
uint32_t     hw_millis(void);
void         hw_sleep_until(uint32_t ms);   // wait in Sleep mode, SysTick keeps running
uint32_t     hw_entropy(void);              // ADC noise and such, for rng seeds
// Waits up to max_ms (in Sleep mode) for BTN1 to be let go, so the next press is a clean
// edge. True if it's up.
bool         hw_wait_btn1_release(uint32_t max_ms);
/* Rails off, wake-up pins on, Shutdown. Set the RTC and save the settings first. If BTN1
 * is still held it would wake us right away, so pass btn1_wake = false to leave it out.
 * Then only RTC INT (WKUP4) can wake us, and that gets reported as HW_WAKE_RTC. Never
 * returns. */
void         hw_shutdown(bool btn1_wake) __attribute__((noreturn));

// hw_rtc.c
const RtcPort  *hw_rtc_port(void);
SetTimeMailbox *hw_settime_mailbox(void);

// hw_nv.c
const NvPort   *hw_nv_port(void);

// hw_tone.c
const TonePort *hw_tone_port(void);
void hw_tone_volume(Volume v);   // buzzer PWM duty, CFG_VOL_SHIFT_*

// hw_display.c
const DisplayPort *hw_display_port(void);

#endif // APP_HW_H
