/*
 * Fake NvPort for the tests: 43 bytes of user EEPROM and 2 of user RAM. Counts writes
 * and can fail on purpose.
 */
#ifndef FAKE_NV_H
#define FAKE_NV_H

#include "settings.h"

typedef struct
{
  uint8_t ee[43];
  uint8_t ram[2];
  int     ee_writes;     // bytes written to the EEPROM
  int     ram_writes;
  bool    fail_ee;       // every EEPROM access fails
  bool    fail_ram;
  NvPort  port;
} FakeNv;

// like a new RV-3028, all zeros
void fake_nv_init(FakeNv *f);

#endif // FAKE_NV_H
