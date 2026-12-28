/*
 * LS1, a magnetic buzzer rated for 4 kHz. Q1 switches it from PA3 (TIM2_CH4 PWM). It's
 * powered from VDD_SW, so that has to be on. R1 (1M) keeps Q1 off while the MCU sleeps.
 */
#ifndef BUZZER_H
#define BUZZER_H

#include <stdint.h>

#define BUZZER_RESONANT_HZ 4000UL

void buzzer_init(void);
void buzzer_on(uint32_t freq_hz);
void buzzer_off(void);
// Loudness: PWM high time = period >> shift. 1 is 50 % and the loudest, every step
// halves it. Used from the next tone on.
void buzzer_set_duty_shift(uint8_t shift);
// Beeps for `ms` (rounded to whole PWM periods) without blocking, the TIM2 interrupt
// stops it. buzzer_on/off cancel it.
void buzzer_burst(uint32_t freq_hz, uint32_t ms);
void buzzer_beep(uint32_t freq_hz, uint32_t ms);
void buzzer_sweep(uint32_t from_hz, uint32_t to_hz, uint32_t step_hz, uint32_t step_ms);

#endif // BUZZER_H
