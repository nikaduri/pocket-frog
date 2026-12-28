/*
 * Decides when to sleep, dim the screen, or shut down for good.
 *
 *   - Idle means no button activity. The timeout is CFG_IDLE_SLEEP_MS, or
 *     CFG_IDLE_SLEEP_LOW_MS on a low battery.
 *   - Nothing times out while busy (song, show, clock fix). The idle time
 *     starts from zero afterwards, so a show isn't followed by an instant
 *     goodnight.
 *   - On USB it never sleeps. After CFG_CHARGE_SCREEN_MS idle it asks for the
 *     dim charging screen.
 *   - Empty and no USB: shut down right away, busy or not. The UI plays the
 *     "please charge" animation first.
 *
 * pp_update() returns each action other than PP_STAY just once per idle stretch.
 * pp_activity() starts a new stretch, and so does plugging or unplugging USB: someone is
 * holding the frog then, and after an unplug on the charging screen there still has to
 * be a goodnight. If the UI couldn't do what was asked, pp_refused() makes it come
 * again.
 */
#ifndef APP_POWER_POLICY_H
#define APP_POWER_POLICY_H

#include <stdint.h>
#include <stdbool.h>
#include "battery.h"

typedef enum
{
  PP_STAY = 0,
  PP_CHARGE_SCREEN,   // go to the dim charging screen
  PP_GOODNIGHT,       // yawn, then Shutdown (a press cancels it)
  PP_EMPTY_SHUTDOWN,  // battery empty: "please charge", then Shutdown
} PowerAction;

typedef struct
{
  uint32_t last_activity_ms;
  bool     charge_screen_sent;
  bool     goodnight_sent;
  bool     empty_sent;
  bool     usb_known;          // usb below is a real value we've seen
  bool     usb;
} PowerPolicy;

void        pp_init(PowerPolicy *p, uint32_t now_ms);
void        pp_activity(PowerPolicy *p, uint32_t now_ms);   // any press
uint32_t    pp_timeout_ms(BattState s);
PowerAction pp_update(PowerPolicy *p, uint32_t now_ms, BattState s, bool busy);
void        pp_refused(PowerPolicy *p, PowerAction a);       // the UI didn't do it

#endif // APP_POWER_POLICY_H
