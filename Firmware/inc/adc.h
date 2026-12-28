/*
 * ADC1, single conversions started by software. 12-bit with 160.5 cycles of sampling
 * because the VBAT divider has a high impedance.
 */
#ifndef ADC_H
#define ADC_H

#include <stdint.h>

#define ADC_CH_VREFINT 12U

void     adc_init(void);       // regulator on, calibrate, enable
void     adc_deinit(void);     // disable and regulator off, saves power
uint16_t adc_read(uint32_t channel, uint32_t samples);   // average of the raw values, 0 on error
uint32_t adc_vdda_mv(void);    // VDDA worked out from VREFINT and its factory calibration
uint32_t adc_raw_to_mv(uint32_t raw, uint32_t vdda_mv);

#endif // ADC_H
