/*
 * Debouncing and gestures for the two buttons. The caller reads the pins every frame and
 * passes in the levels and the time.
 *
 *   BTN1 short  -> BTN_NEXT      (released before CFG_LONG_PRESS_MS)
 *   BTN1 long   -> BTN_BACK      (fires at CFG_LONG_PRESS_MS, not on release)
 *   BTN2 short  -> BTN_OK
 *   BTN2 long   -> BTN_HOME      (same, fires while still held)
 *   both held   -> BTN_SECRET    (after CFG_SECRET_HOLD_MS, and nothing else
 *                                 fires for those presses)
 *
 * The BTN1 press that woke the device is ignored until it's released.
 *
 * A level counts once it has been stable for CFG_DEBOUNCE_MS (two frames at 30 fps).
 * Press times are counted from the first raw edge, so a long press really is 0.8 s and
 * not 0.8 s plus debounce. BTN1 long only fires while BTN2 is up. Once both are down
 * together, only SECRET can fire until both are released.
 */
#ifndef APP_BUTTONS_H
#define APP_BUTTONS_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
  BTN_NONE = 0,
  BTN_NEXT,
  BTN_BACK,
  BTN_OK,
  BTN_SECRET,
  BTN_HOME,         // BTN2 long: menu goes home, home says goodnight and shuts down
} ButtonEvent;

// one debounced button, only used inside buttons.c
typedef struct
{
  bool     stable;      // debounced, true = pressed
  bool     changing;    // raw level has differed from `stable` since change_ms
  uint32_t change_ms;   // first sample where it changed
  uint32_t down_ms;     // start of the current press (raw edge)
} ButtonDebounce;

typedef struct
{
  struct
  {
    ButtonDebounce b1, b2;
    bool        b1_ignore;      // the press that woke us, until it's released
    bool        b1_long_fired;  // BACK already sent for this press
    bool        b2_long_fired;  // HOME already sent for this press
    bool        combo;          // both were down, so no NEXT/BACK/OK until both are up
    bool        secret_fired;
    uint32_t    both_ms;        // since when both have been down
    ButtonEvent pending;        // second event from the same frame, goes out on the next call
  } priv;
} Buttons;

// btn1_held_at_wake: BTN1 is still down from waking us, so skip that press
void        buttons_init(Buttons *b, bool btn1_held_at_wake, uint32_t now_ms);

// raw levels, true = pressed. Gives back one event at most.
ButtonEvent buttons_update(Buttons *b, bool btn1_down, bool btn2_down, uint32_t now_ms);

// true while any button is down, so the idle timer doesn't run out
bool        buttons_any_down(const Buttons *b);
// Debounced level of BTN1 (which = 1) or BTN2 (2). The wake press reads as up until it's
// released. The game needs this since it works with held keys.
bool        buttons_is_down(const Buttons *b, uint8_t which);
// How long the oldest held button has been down, 0 if none. Counts the wake press too.
// After CFG_BTN_STUCK_MS the app stops treating it as activity, so a button squashed in
// a bag can't keep the frog awake.
uint32_t    buttons_held_ms(const Buttons *b, uint32_t now_ms);

#endif // APP_BUTTONS_H
