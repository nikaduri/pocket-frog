/*
 * How the estimate works
 * ----------------------
 * There's one internal level in 1/1000 % (priv.level_m) and we show it rounded. Every
 * reading first gets turned into an open-circuit voltage (OCV):
 *
 *   on battery:  OCV = Vbat + I_load * R_int
 *   charging:    OCV = Vbat - (I_charge - I_load) * R_int
 *
 * and that goes through a LiPo curve table to get a percentage.
 *
 * 1. Rested reading at wake-up, OLED and buzzer still off. The best one we get.
 *    - Cold boot with nothing saved: just take it.
 *    - On battery the level only follows it down, and never sits more than
 *      CFG_BATT_HYST_DPCT above it. So noise can't make it creep up, and a
 *      few noisy wakes can't push it below the real value. If the reading
 *      is CFG_BATT_REJUMP_DPCT or more above the level, the cell was charged
 *      while we were off (USB can't wake the MCU), so jump to it.
 *    - Charging: only up, stops at 99 %.
 *    - At CFG_BATT_EMPTY_MV or below it's empty (level 0). It stays empty
 *      when the cell recovers a bit, until there's USB or a real recharge.
 * 2. Readings while awake, about once a second and under load.
 *    - Out of range means the ADC failed, ignore it. A sample far from the
 *      filter is a glitch, but three in a row are a real step.
 *    - A 1/8 exponential filter smooths the OCV.
 *    - On battery it only goes down again, but not below a floor: the rested
 *      reading minus CFG_BATT_AWAKE_DPCT minus 3x what the load can have used
 *      since. This way a wrong load estimate can't ruin the good reading.
 *      Empty needs the filtered OCV at the cut-off for three seconds in a row.
 *    - Charging: only up, and at most 2x as fast as the charge current could
 *      really fill the cell, so the % doesn't jump when you plug it in. Stops
 *      at 99 %, 100 % is only for when the charger says it's done.
 * 3. When the charger state changes the filter starts over, so that voltage
 *    step isn't taken for a glitch. The level stays, so the shown % doesn't
 *    jump.
 */
#include "battery.h"
#include "config.h"
#include <string.h>

#define M_PER_PCT        1000U
#define LEVEL_MAX        (100U * M_PER_PCT)
#define CHARGE_CAP       (99U * M_PER_PCT)

#define MV_MIN_PLAUSIBLE 2500U    // anything lower is a broken ADC or divider, ignore it
#define MV_MAX_PLAUSIBLE 4600U
#define GLITCH_MV        150      // this far from the filter looks wrong
#define GLITCH_STREAK    3U       // ...unless it happens this many times
#define EMPTY_STREAK     3U
#define FILTER_SHIFT     3        // filter weight, 1/8 per reading
#define MAX_DT_MS        60000U   // longer gaps between readings count as this
#define CHARGE_SLACK     2U       // charging can go up at 2x what the current allows
#define DRAIN_SLACK      3U       // the floor while awake drops at 3x what the load uses

#define F_KNOWN          0x01U    // level is a real value
#define F_FILTER         0x02U    // filt_mv4 has a value
#define F_TIME           0x04U    // last_ms is valid
#define F_FLOOR          0x08U    // floor_m is valid (had a rested reading this wake)

// LiPo open-circuit curve (about 0.1 C, 25 C), scaled so it starts at our 0 % and ends
// at our 100 %
static const struct { uint16_t mv; uint8_t pct; } k_ocv[] =
{
  { CFG_BATT_EMPTY_MV, 0U },
  { 3500U,   2U },
  { 3600U,   5U },
  { 3650U,   8U },
  { 3700U,  14U },
  { 3730U,  22U },
  { 3760U,  32U },
  { 3790U,  42U },
  { 3820U,  52U },
  { 3860U,  61U },
  { 3900U,  69U },
  { 3950U,  76U },
  { 4000U,  82U },
  { 4050U,  88U },
  { 4100U,  94U },
  { CFG_BATT_FULL_MV, 100U },
};
#define OCV_N (sizeof(k_ocv) / sizeof(k_ocv[0]))

// helpers

static uint32_t min_u32(uint32_t a, uint32_t b) { return (a < b) ? a : b; }

static uint32_t ocv_to_m(uint32_t mv)
{
  if (mv <= k_ocv[0].mv)         { return 0U; }
  if (mv >= k_ocv[OCV_N - 1U].mv) { return LEVEL_MAX; }
  for (uint32_t i = 1U; i < OCV_N; i++)
  {
    if (mv < k_ocv[i].mv)
    {
      uint32_t mv0 = k_ocv[i - 1U].mv, mv1 = k_ocv[i].mv;
      uint32_t p0 = k_ocv[i - 1U].pct * M_PER_PCT, p1 = k_ocv[i].pct * M_PER_PCT;
      return p0 + ((p1 - p0) * (mv - mv0)) / (mv1 - mv0);
    }
  }
  return LEVEL_MAX;
}

static uint32_t m_to_pct(uint32_t m) { return (m + (M_PER_PCT / 2U)) / M_PER_PCT; }

static bool plausible(uint16_t mv) { return (mv >= MV_MIN_PLAUSIBLE) && (mv <= MV_MAX_PLAUSIBLE); }

// terminal voltage to open-circuit voltage
static uint32_t to_ocv(uint16_t mv, uint16_t load_ma, ChargerState chg)
{
  int32_t into_cell_ma = -(int32_t)load_ma;
  if (chg == CHARGER_CHARGING) { into_cell_ma += (int32_t)CFG_BATT_CHARGE_MA; }
  int32_t ocv = (int32_t)mv - (into_cell_ma * (int32_t)CFG_BATT_RINT_MOHM) / 1000;
  return (ocv < 0) ? 0U : (uint32_t)ocv;
}

// how much charge (1/1000 %) `ma` moves in dt_ms, times slack
static uint32_t coulombs_m(uint32_t ma, uint32_t dt_ms, uint32_t slack)
{
  // % = mA * h / mAh * 100, so m% = mA * ms * 100000 / (mAh * 3600000). With ma <= 1000,
  // dt <= MAX_DT_MS and slack <= 3 it fits in 32 bits, so no slow 64-bit divide on the
  // M0+.
  uint32_t num = min_u32(ma, 1000U) * min_u32(dt_ms, MAX_DT_MS) * slack;
  return num / (CFG_BATT_CAPACITY_MAH * 36U);
}

static void refresh(BatteryGauge *g)
{
  const uint32_t level = g->priv.level_m;

  if (!(g->priv.flags & F_KNOWN))
  {
    g->percent = 50U;          // until there's a real reading
    g->state = (g->charger == CHARGER_DONE) ? BATT_FULL
             : (g->charger == CHARGER_CHARGING) ? BATT_CHARGING : BATT_NORMAL;
    return;
  }
  switch (g->charger)
  {
    case CHARGER_DONE:
      g->percent = 100U;
      g->state = BATT_FULL;
      break;
    case CHARGER_CHARGING:
      g->percent = (uint8_t)min_u32(m_to_pct(level), 99U);
      g->state = BATT_CHARGING;
      break;
    default:
      if (level == 0U)
      {
        g->percent = 0U;
        g->state = BATT_EMPTY;
      }
      else
      {
        uint32_t p = m_to_pct(level);
        g->percent = (uint8_t)((p == 0U) ? 1U : p);   // never show 0 % while running
        g->state = (g->percent < CFG_BATT_LOW_PCT) ? BATT_LOW : BATT_NORMAL;
      }
      break;
  }
}

// new charger state or a new wake, forget the filter
static void restart(BatteryGauge *g, ChargerState chg)
{
  g->charger = chg;
  g->priv.flags &= (uint8_t)~(F_FILTER | F_TIME | F_FLOOR);
  g->priv.counts = 0U;
}

static void seed(BatteryGauge *g, uint32_t ocv)
{
  g->priv.filt_mv4 = (uint16_t)(min_u32(ocv, 0x3FFFU) * 4U);
  g->priv.flags |= F_FILTER;
}

// on battery it only goes down: level <= max(floor, est + hysteresis)
static void ratchet_down(BatteryGauge *g, uint32_t est)
{
  uint32_t cand = est + (CFG_BATT_HYST_DPCT * (M_PER_PCT / 10U));
  if ((g->priv.flags & F_FLOOR) && (cand < g->priv.floor_m)) { cand = g->priv.floor_m; }
  if (cand < g->priv.level_m) { g->priv.level_m = cand; }
}

// public

void batt_init(BatteryGauge *g, uint8_t saved)
{
  memset(g, 0, sizeof(*g));
  g->charger = CHARGER_NONE;
  if (saved <= 100U)
  {
    g->priv.level_m = (uint32_t)saved * M_PER_PCT;
    g->priv.flags = F_KNOWN;
  }
  refresh(g);
}

void batt_update_rested(BatteryGauge *g, uint16_t vbat_mv, ChargerState chg)
{
  g->last_mv = vbat_mv;
  restart(g, chg);
  if (plausible(vbat_mv))
  {
    const uint32_t ocv = to_ocv(vbat_mv, 0U, chg);
    const uint32_t est = ocv_to_m(ocv);
    const bool known = (g->priv.flags & F_KNOWN) != 0U;

    seed(g, ocv);
    switch (chg)
    {
      case CHARGER_DONE:
        g->priv.level_m = LEVEL_MAX;
        break;
      case CHARGER_CHARGING:
      {
        uint32_t t = min_u32(est, CHARGE_CAP);
        if (!known || (t > g->priv.level_m)) { g->priv.level_m = t; }
        break;
      }
      default:
        if (ocv <= CFG_BATT_EMPTY_MV)
        {
          g->priv.level_m = 0U;
        }
        else if (!known || (est >= g->priv.level_m + CFG_BATT_REJUMP_DPCT * (M_PER_PCT / 10U)))
        {
          g->priv.level_m = est;          // cold boot, or it was charged while off
        }
        else
        {
          ratchet_down(g, est);
        }
        {
          uint32_t margin = CFG_BATT_AWAKE_DPCT * (M_PER_PCT / 10U);
          g->priv.floor_m = (est > margin) ? (est - margin) : 0U;
          g->priv.flags |= F_FLOOR;
        }
        break;
    }
    g->priv.flags |= F_KNOWN;
  }
  refresh(g);
}

void batt_update_loaded(BatteryGauge *g, uint16_t vbat_mv, uint16_t load_ma,
                        ChargerState chg, uint32_t now_ms)
{
  g->last_mv = vbat_mv;
  if (chg != g->charger) { restart(g, chg); }
  if (!plausible(vbat_mv)) { refresh(g); return; }

  uint32_t ocv = to_ocv(vbat_mv, load_ma, chg);

  if (!(g->priv.flags & F_KNOWN))
  {
    // no rested reading this time, start from this one
    g->priv.level_m = (chg == CHARGER_DONE) ? LEVEL_MAX
                    : (chg == CHARGER_CHARGING) ? min_u32(ocv_to_m(ocv), CHARGE_CAP)
                    : ocv_to_m(ocv);
    g->priv.flags |= F_KNOWN;
  }

  // filter, and throw out glitches
  if (!(g->priv.flags & F_FILTER))
  {
    seed(g, ocv);
  }
  else
  {
    int32_t filt = (int32_t)g->priv.filt_mv4;
    int32_t diff = (int32_t)ocv * 4 - filt;
    if ((diff > GLITCH_MV * 4) || (diff < -GLITCH_MV * 4))
    {
      uint8_t glitches = (uint8_t)((g->priv.counts >> 4) + 1U);
      if (glitches < GLITCH_STREAK)
      {
        g->priv.counts = (uint8_t)((g->priv.counts & 0x0FU) | (glitches << 4));
        refresh(g);
        return;
      }
      seed(g, ocv);                  // a real step
    }
    else
    {
      g->priv.filt_mv4 = (uint16_t)(filt + diff / (1 << FILTER_SHIFT));
    }
    g->priv.counts &= 0x0FU;
  }

  // time since the previous reading
  uint32_t dt = 0U;
  if (g->priv.flags & F_TIME) { dt = min_u32(now_ms - g->priv.last_ms, MAX_DT_MS); }
  g->priv.last_ms = now_ms;
  g->priv.flags |= F_TIME;

  const uint32_t fmv = g->priv.filt_mv4 / 4U;
  const uint32_t est = ocv_to_m(fmv);

  switch (chg)
  {
    case CHARGER_DONE:
      g->priv.level_m = LEVEL_MAX;
      break;
    case CHARGER_CHARGING:
    {
      uint32_t target = min_u32(est, CHARGE_CAP);
      if (target > g->priv.level_m)
      {
        uint32_t step = coulombs_m(CFG_BATT_CHARGE_MA, dt, CHARGE_SLACK);
        g->priv.level_m = min_u32(target, g->priv.level_m + step);
      }
      break;
    }
    default:
    {
      if (g->priv.flags & F_FLOOR)
      {
        uint32_t drained = coulombs_m(load_ma, dt, DRAIN_SLACK);
        g->priv.floor_m = (g->priv.floor_m > drained) ? (g->priv.floor_m - drained) : 0U;
      }
      uint8_t streak = (uint8_t)(g->priv.counts & 0x0FU);
      streak = (fmv <= CFG_BATT_EMPTY_MV) ? (uint8_t)min_u32(streak + 1U, 15U) : 0U;
      g->priv.counts = (uint8_t)((g->priv.counts & 0xF0U) | streak);
      if (streak >= EMPTY_STREAK) { g->priv.level_m = 0U; }
      else if (g->priv.level_m != 0U) { ratchet_down(g, est); }
      break;
    }
  }
  refresh(g);
}

uint8_t   batt_percent(const BatteryGauge *g) { return g->percent; }
BattState batt_state(const BatteryGauge *g)   { return g->state; }
bool      batt_usb(const BatteryGauge *g)     { return g->charger != CHARGER_NONE; }

uint8_t batt_saved(const BatteryGauge *g)
{
  return (g->priv.flags & F_KNOWN) ? g->percent : (uint8_t)BATT_SAVED_UNKNOWN;
}

uint8_t batt_ocv_to_percent(uint16_t mv) { return (uint8_t)m_to_pct(ocv_to_m(mv)); }
