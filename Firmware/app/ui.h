/*
 * All the screens and moving between them.
 *
 * The app gives it button events and a UiEnv every frame, and gets back requests in
 * UiOutput and a drawing in the Canvas. It never touches the hardware or anyone else's
 * state directly, so all of it can be tested on the PC (the tests can dump frames as PBM
 * images to check the layout).
 *
 * Screens: home (frog and battery), the menu (Party again on event days, Music, Frog
 * Run, Brightness, Sound, About, Home), music list, now playing, brightness, sound,
 * about, the game, low battery, please charge, empty battery, charging (dim), clock
 * error, hidden clock fix, gift lock, goodnight.
 */
#ifndef APP_UI_H
#define APP_UI_H

#include <stdint.h>
#include <stdbool.h>
#include "buttons.h"
#include "battery.h"
#include "calendar.h"
#include "datetime.h"
#include "settings.h"
#include "frog.h"
#include "music.h"
#include "show.h"
#include "game.h"
#include "gfx.h"

// how we woke up, decides the first screen
typedef enum
{
  UI_START_HOME = 0,      // normal BTN1 wake
  UI_START_SHOW,          // midnight alarm, or BTN1 on an event day
  UI_START_LOW_NOTICE,    // BTN1 under 20 %: the notice, then home
  UI_START_EMPTY_ICON,    // BTN1 at 0 %: empty battery for 1 s, then off
  UI_START_PLEASE_CHARGE, // just hit 0 %: the frog lies down, then off
  UI_START_CHARGING,      // the USB poll at 0 % found USB
  UI_START_CLOCK_ERROR,   // clock can't be trusted
} UiStart;

// screens, ui_screen() tells which one is up
typedef enum
{
  UI_SCR_HOME = 0,
  UI_SCR_MENU,
  UI_SCR_MUSIC,          // music list
  UI_SCR_PLAYING,        // now playing
  UI_SCR_BRIGHTNESS,
  UI_SCR_LOW_NOTICE,
  UI_SCR_EMPTY_ICON,
  UI_SCR_PLEASE_CHARGE,
  UI_SCR_CHARGING,
  UI_SCR_CLOCK_ERROR,
  UI_SCR_CLOCK_FIX,
  UI_SCR_GOODNIGHT,
  UI_SCR_SHOW,
  UI_SCR_SOUND,          // volume and clicks
  UI_SCR_ABOUT,          // whose frog it is, firmware, device
  UI_SCR_GAME,           // Frog Run
  UI_SCR_LOCKED,         // gift lock, "Not yet! See you at midnight"
  UI_SCR_COUNT,
} UiScreen;

// menu cards
typedef enum
{
  UI_MENU_PARTY = 0,     // first, event days only
  UI_MENU_MUSIC,
  UI_MENU_BRIGHTNESS,
  UI_MENU_HOME,
  UI_MENU_SOUND,         // shown after Brightness
  UI_MENU_ABOUT,         // after Sound, before Home
  UI_MENU_GAME,          // after Music, only if Ui.game is set
} UiMenuItem;

// what the app tells us every frame, read-only
typedef struct
{
  uint8_t    battery_percent;
  BattState  battery_state;
  EventKind  today;              // EVENT_NONE if the clock isn't trusted
  uint16_t   show_number;        // age or year for today's event
  EventKind  live_event;         // an event that started < CFG_EVENT_WAKE_GRACE_S ago (clock_event_now)
  uint16_t   live_number;        // its age or year
  uint32_t   live_countdown_ms;  //   ms to midnight before New Year, otherwise 0
  bool       clock_trusted;
  bool       locked;             // clock_trusted && cal_locked(&now)
  DateTime   now;                // only for the hidden clock fix screen
  Brightness brightness;
  bool       brightness_locked;  // on BATT_LOW
  uint8_t    last_xmas_song;     // from Settings, for song_xmas_pick
  Volume     volume;             // Settings.volume
  bool       click_sound;        // Settings.click_sound, button clicks and the giggle
  bool       btn1_down;          // debounced levels, the game needs them raw
  bool       btn2_down;
} UiEnv;

// what we want from the app, it clears this after each frame
typedef struct
{
  bool       set_brightness;     // preview or save
  Brightness brightness;
  bool       save_settings;
  int16_t    clock_adjust_min;   // hidden clock fix, +/- minutes
  bool       sleep_now;          // goodnight or please charge is over
  bool       dim;                // charging screen wants low contrast
  bool       busy;               // song, show or clock fix is on, no idle timeout
  bool       set_contrast;       // for fades and the dim charging screen, send
  uint8_t    contrast;           //   this contrast (wins over set_brightness)
  bool       xmas_song_set;      // the New Year show picked a song, save it to
  uint8_t    xmas_song;          // Settings.last_xmas_song
  FrogSfx    sfx;                // the frog wants a sound (the giggle)
  bool       sound_set;          // something changed on the Sound screen, apply and save
  Volume     volume;             //   both are filled in, even the one that didn't change
  bool       click_sound;
  bool       save_game_best;     // new Frog Run high score, save it
  uint32_t   game_best;
} UiOutput;

typedef struct
{
  Frog        *frog;
  MusicPlayer *music;
  Show        *show;
  Game        *game;             // Frog Run, NULL means no Game card. Set after ui_init.
  uint32_t     rng;
  uint32_t     priv[24];         // screen state, only ui.c touches it
} Ui;

void ui_init(Ui *u, Frog *frog, MusicPlayer *music, Show *show,
             UiStart start, const UiEnv *env, uint32_t seed, uint32_t now_ms);
void ui_button(Ui *u, ButtonEvent ev, const UiEnv *env, uint32_t now_ms);
// Passes on what the power policy decided (PP_CHARGE_SCREEN, PP_GOODNIGHT, ...). Returns
// false if we're busy and can't, then call pp_refused().
bool ui_power_action(Ui *u, uint8_t power_action, uint32_t now_ms);
/* An event started while we were awake (clock_event_began), so start the live show from
 * whatever screen is up. Stops a song and cancels a goodnight, but does nothing on the
 * empty battery screens. env->live_* has to be filled in already. With env->live_event
 * set the show is live (New Year gets its 3-2-1), without it it's a replay of today's. */
void ui_event_began(Ui *u, const UiEnv *env, uint32_t now_ms);
// live New Year: the RTC just ticked and midnight is ms away
void ui_show_sync_midnight(Ui *u, uint32_t ms_to_midnight, uint32_t now_ms);
void ui_update(Ui *u, const UiEnv *env, UiOutput *out, uint32_t now_ms);
void ui_draw(const Ui *u, const UiEnv *env, Canvas *c, uint32_t now_ms);

// for the tests and the log
UiScreen   ui_screen(const Ui *u);
UiMenuItem ui_menu_selected(const Ui *u);
uint8_t    ui_list_selected(const Ui *u);       // row in the music list, the last one is Back
Brightness ui_brightness_selected(const Ui *u);
// false on screens where a press is a move in the game and shouldn't click
bool       ui_button_clicks(const Ui *u);

#endif // APP_UI_H
