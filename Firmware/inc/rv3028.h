/*
 * Small driver for the RV-3028-C7 RTC (U2) on I2C1.
 *
 * SCL=PB6, SDA=PB7, INT=PA2 (open drain, active low, no pull-up on the board so we use
 * the MCU's). VDD is +3 V, always on. VBACKUP is the 1.5 V coin cell (BT1, top board).
 * Returns 0 if ok, <0 on an I2C error.
 *
 * The I2C pull-ups R4/R5 go to VDD_SW, so PA4 has to be on for any of this to work!
 */
#ifndef RV3028_H
#define RV3028_H

#include <stdint.h>
#include <stdbool.h>

#define RV3028_I2C_ADDR      0x52U          // 7-bit

// registers
#define RV3028_REG_SECONDS   0x00U
#define RV3028_REG_MINUTES   0x01U
#define RV3028_REG_HOURS     0x02U
#define RV3028_REG_WEEKDAY   0x03U
#define RV3028_REG_DATE      0x04U
#define RV3028_REG_MONTH     0x05U
#define RV3028_REG_YEAR      0x06U
#define RV3028_REG_ALM_MIN   0x07U
#define RV3028_REG_ALM_HOUR  0x08U
#define RV3028_REG_ALM_WDAY  0x09U
#define RV3028_REG_TIMER0    0x0AU
#define RV3028_REG_TIMER1    0x0BU
#define RV3028_REG_STATUS    0x0EU
#define RV3028_REG_CTRL1     0x0FU
#define RV3028_REG_CTRL2     0x10U
#define RV3028_REG_EEADDR    0x25U
#define RV3028_REG_EEDATA    0x26U
#define RV3028_REG_EECMD     0x27U
#define RV3028_REG_ID        0x28U
#define RV3028_REG_EE_CLKOUT 0x35U
#define RV3028_REG_EE_BACKUP 0x37U

// status (0Eh)
#define RV3028_STATUS_EEBUSY 0x80U
#define RV3028_STATUS_CLKF   0x40U
#define RV3028_STATUS_BSF    0x20U
#define RV3028_STATUS_UF     0x10U
#define RV3028_STATUS_TF     0x08U
#define RV3028_STATUS_AF     0x04U
#define RV3028_STATUS_EVF    0x02U
#define RV3028_STATUS_PORF   0x01U

// control 1 (0Fh)
#define RV3028_CTRL1_TRPT    0x80U
#define RV3028_CTRL1_WADA    0x20U
#define RV3028_CTRL1_USEL    0x10U
#define RV3028_CTRL1_EERD    0x08U
#define RV3028_CTRL1_TE      0x04U
#define RV3028_CTRL1_TD_MASK 0x03U
#define RV3028_CTRL1_TD_1HZ  0x02U

// control 2 (10h)
#define RV3028_CTRL2_TIE     0x10U
#define RV3028_CTRL2_AIE     0x08U
#define RV3028_CTRL2_12_24   0x02U

// EEPROM clkout (35h)
#define RV3028_CLK_CLKOE     0x80U
#define RV3028_CLK_FD_MASK   0x07U
#define RV3028_CLK_FD_OFF    0x07U   // FD = 111: CLKOUT stays low
// EEPROM backup (37h)
#define RV3028_BKP_BSIE      0x40U
#define RV3028_BKP_TCE       0x20U
#define RV3028_BKP_FEDE      0x10U
#define RV3028_BKP_BSM_MASK  0x0CU
#define RV3028_BKP_BSM_DSM   0x04U   // direct switching, uses VBACKUP when VDD < VBACKUP

typedef struct
{
  uint8_t  sec;     // 0..59
  uint8_t  min;     // 0..59
  uint8_t  hour;    // 0..23
  uint8_t  weekday; // 0..6
  uint8_t  date;    // 1..31
  uint8_t  month;   // 1..12
  uint16_t year;    // 2000..2099
} RV3028_Time;

int               RV3028_Read(uint8_t reg, uint8_t *buf, uint16_t len);
int               RV3028_Write(uint8_t reg, const uint8_t *buf, uint16_t len);
int               RV3028_ReadReg(uint8_t reg, uint8_t *val);
int               RV3028_WriteReg(uint8_t reg, uint8_t val);
int               RV3028_UpdateBits(uint8_t reg, uint8_t mask, uint8_t val);

bool              RV3028_IsPresent(void);
int               RV3028_GetTime(RV3028_Time *t);
int               RV3028_SetTime(const RV3028_Time *t);
int               RV3028_ClearStatus(uint8_t flags);

// Sets 24 h mode, sets up the backup switchover for the 1.5 V cell (DSM, trickle charge
// off) and turns off CLKOUT, which we don't use and costs ~1 uA. Only writes the EEPROM
// if a value is different, and sets *eeprom_written if it did.
int               RV3028_ConfigureBackup(bool *eeprom_written);

// one-shot countdown at 1 Hz, INT goes low after `seconds`
int               RV3028_StartCountdown(uint16_t seconds);
int               RV3028_StopCountdown(void);

// Fires when date, hour and minute match. The RV-3028 alarm has no month, so for a
// yearly event we wake up once a month and check the month ourselves.
int               RV3028_SetDateAlarm(uint8_t date, uint8_t hour, uint8_t min);
int               RV3028_DisableAlarm(void);

// turns __DATE__ / __TIME__ into t, to have some time on the first power-up
void RV3028_TimeFromBuild(RV3028_Time *t);

#endif // RV3028_H
