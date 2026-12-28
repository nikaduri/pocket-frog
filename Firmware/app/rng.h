/*
 * Tiny random number generator (xorshift32) for everything that needs one. Seeded at
 * wake-up from the RTC time and ADC noise.
 */
#ifndef APP_RNG_H
#define APP_RNG_H

#include <stdint.h>

static inline uint32_t rng_next(uint32_t *state)
{
  uint32_t x = (*state != 0U) ? *state : 0x9E3779B9UL;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  *state = x;
  return x;
}

// 0..n-1, n has to be > 0
static inline uint32_t rng_below(uint32_t *state, uint32_t n)
{
  return (n == 0U) ? 0U : (rng_next(state) % n);
}

#endif // APP_RNG_H
