# The frog 🐸

A palm-sized gadget with a pixel frog living on a two-colour OLED. It sleeps
almost all the time and draws almost nothing from its battery, so a single
charge lasts well over a year. Press the button and the frog pops up to say
hello: you can boop it, play it songs on the buzzer, race it through an
endless runner, or just watch it idle. On a date you choose each year, it wakes
up at midnight by itself and throws a little party on screen. At New Year it
counts down the last seconds and puts on fireworks, and over the holidays a
Christmas tree stands next to the frog.

It runs on an STM32U031 in real Shutdown mode with a 180 mAh LiPo and an
RV-3028 real-time clock. The firmware is register-level C with no HAL, backed
by about 290 host unit tests. The two boards stack inside a two-part
3D-printed case with a press-fit lid and no screws or glue.

![The frog in its case](docs/device.png)

| | |
|---|---|
| ![Back: the two buttons](docs/device_back.png) | ![Lid off](docs/device_open.png) |
| ![The two boards with the LiPo between them](docs/device_boards.png) | ![Exploded: lid, top board, LiPo, bottom board, case](docs/device_exploded.png) |

*Renders of the 3D model in [`3D_Model/`](3D_Model/), with a real home-screen frame on the OLED.*

![Home, menu, sound settings and now playing](docs/screens.png)
![The frog: boop, singing, goodnight, charging](docs/frog.png)
![Shows: candle, cake, New Year fireworks and the year](docs/shows.png)

*(Frames from the host tests, coloured like the real yellow/blue panel.)*

---

## Contents

- [What it does](#what-it-does)
- [Controls](#controls)
- [Hardware](#hardware)
- [Enclosure](#enclosure)
- [Power and battery life](#power-and-battery-life)
- [Firmware](#firmware)
- [Building and testing](#building-and-testing)
- [Flashing](#flashing)
- [Setting the clock](#setting-the-clock)
- [UART log](#uart-log)
- [Notes for the next board spin](#notes-for-the-next-board-spin)
- [Repository layout](#repository-layout)

---

## What it does

| | |
|---|---|
| **Sleeps** | Between wakes the MCU is in Shutdown (about 16 nA). Only BTN1 and the RTC can wake it. |
| **Yearly show** | At 00:00 on the date set in `config.h` the RV-3028 alarm wakes the board for a ~45 s show: a candle in the dark, the frog carries in a cake, a party song plays while it claps, the new age counts up with sparkles and confetti, the candle is blown out, and the frog hugs the number. There is no text, only pictures and the number. |
| **Golden year** | In the year the age matches the day of the month, the show runs 14 s longer: the number rises into the yellow band, the party hat comes off and a crown floats down onto the frog to a short fanfare, then golden light streams out, gold coins rain and gold fireworks burst. The frog wears the crown on the home screen all that day. |
| **New Year show** | Wakes at 23:59:54 on December 31st and counts 3, 2, 1 on the last three real seconds (synced to the RTC), then at 00:00:00 fireworks (rockets, rings, stars, hearts), the new year bursts out of a rocket, then a random Christmas song with the frog in a party hat waving a sparkler. A replay on January 1st (BTN1 or Party) skips the countdown and opens on the fireworks. |
| **Replay** | A BTN1 wake on the day of an event replays the whole show, and on that day Menu > Party plays it again. |
| **Holidays** | From December 25 to January 16 a decorated Christmas tree stands beside the frog on the home screen. The New Year show ends with a random Christmas song (Jingle Bells, Last Christmas, Carol of the Bells, Feliz Navidad and more). |
| **Gift lock** | Optional, for handing the frog over before its first show: from a set hour the day before, only a "Not yet!" screen shows until the show starts at midnight. It runs once, in the year set by `CFG_LOCK_YEAR`. |
| **Home** | The frog idles with random moves: blinking, hello, singing, sneezing, napping and more. BTN2 boops it, and each boop picks one of eight reactions (hearts, giggle, wink, dizzy, shy...) with a giggle sound. |
| **Music** | Lonely Day, No Surprises, I Wanna Be Yours, A Place for My Head, 21 Guns, Best of Both Worlds, Selfless and Ode to the Mets on the buzzer, with a now-playing screen, progress bar and a dancing frog in headphones that bows at the end. |
| **Frog Run** | Menu > Frog Run: an endless runner that plays like the browser's offline runner game, with original art. The frog runs, jumps over toadstools and cattails and ducks under dragonflies. It has the same jump arc (hold for higher, duck in the air to drop fast), speed-up, obstacle spacing and score (a ping and three blinks every 100, the screen flips colours for 12 s every 700). After a crash, jump again to restart. The high score is kept in the RTC EEPROM, so it survives shutdowns. |
| **Sound** | Volume Low / Medium / High, and a switch that mutes the button clicks and the boop giggle. Saved. |
| **About** | Three pages: the owner and maker names (from `config.h`), the firmware version, git revision and build date, and the battery, clock state and board. |
| **Brightness** | Low / Medium / High with a live preview. Saved. It is locked to Low on a low battery. |
| **Battery** | A gauge in the status bar. On USB, an animated charging screen dims after 30 s. Below the low threshold the frog warns you once and sleeps after 10 s. At 0 % it shows "please charge" and shuts down. |
| **Sleep** | After 30 s without a press the frog yawns, the screen fades and the board shuts down. Holding BTN2 on the home screen does the same right away. |
| **Clock safety** | If the RTC time is implausible (lost power, wrong year) a sad frog shows instead of a show at the wrong moment. A hidden screen nudges the clock by minutes. |

## Controls

Both buttons sit on the back edge of the top board and are pressed through the flexing tabs in the case wall. Holding the frog with the screen upright (buttons at the top, USB-C at the bottom), BTN1 is on the left and BTN2 on the right.

| Press | Where | Does |
|---|---|---|
| BTN1 | asleep | wakes the frog |
| BTN1 short | home | opens the menu |
| BTN1 short | menu / lists | next item |
| BTN1 long (0.8 s) | menu / lists / show | back, or skips the show |
| BTN2 short | home | boops the frog |
| BTN2 short | menu / lists | open / choose / change |
| BTN2 short | now playing | stop |
| **BTN2 long (0.8 s)** | menu, lists, settings, a song | straight back home |
| **BTN2 long (0.8 s)** | home | goodnight and shut down |
| any press | goodnight yawn | cancels it (startled frog) |
| BTN2 down | Frog Run | jump (hold for higher); also starts and restarts a run |
| BTN1 held | Frog Run | duck (in the air: drop fast) |
| BTN1 short | Frog Run, not running | back to the menu |
| both held 10 s | anywhere | hidden clock-fix screen (BTN1 = +1 min, BTN2 = −1 min) |

BTN2 and USB plug-in cannot wake the chip: see the [hardware notes](#notes-for-the-next-board-spin).

## Hardware

Two stacked boards, designed in Altium (`PCB_Bottom/`, `PCB_Top/`). The full 3D assembly is in `3D_Model/`.

**Bottom board (PCB2):** MCU, power, charging, buzzer.
**Top board (PCB1):** OLED, RTC with coin cell, the two buttons.

| | Front | Back |
|---|---|---|
| **Bottom board** | ![Bottom board, component side: MCU, power, USB-C](images/PCB_Pics/bottom_1.png) | ![Bottom board, underside](images/PCB_Pics/bottom_2.png) |
| **Top board** | ![Top board, OLED side](images/PCB_Pics/top_1.png) | ![Top board, underside: coin cell holder and buttons](images/PCB_Pics/top_2.png) |

*3D views exported from Altium.*

| Ref | Part | What it does |
|---|---|---|
| U1 | **STM32U031K8U6** (Cortex-M0+, 64 KB flash, 12 KB RAM, UFQFPN32) | everything |
| U5 | TPS7A0230 | 3.0 V LDO, always on (+3) |
| U4 | TPS22860 | load switch +3 → VDD_SW (OLED, I²C pull-ups, buzzer) |
| U3 | TPS22860 | switches VBAT onto the 100k/100k divider for the ADC |
| U7 | MCP73831, R_PROG 10k | Li-ion charger, 100 mA, LED LD1 |
| J1 | USB-C (power only, CC 5.1k) | charging |
| U6 + J2 | BQ29700 + FDC6305N | cell protection |
| — | 180 mAh Li-ion | the battery |
| U2 | **RV-3028-C7** | RTC, I²C 0x52. Keeps the time, holds the alarm, wakes the MCU, stores settings in its EEPROM |
| BT1 | 1.5 V coin cell | RTC backup (direct switching mode, trickle charger off) |
| Oled1 | SSD1306 128×64, 4-wire SPI | two-colour panel: rows 0–15 yellow, 16–63 blue |
| LS1 + Q1 | 4 kHz magnetic buzzer, DMG1012T | sound, TIM2_CH4 PWM |
| B1, B2 | buttons | BTN1, BTN2 |

### Pin map

| Pin | Net | Use |
|---|---|---|
| PA0 | BTN1 | button to GND, internal pull-up, **WKUP1** |
| PA2 | RTC INT | RV-3028 INT (open drain), internal pull-up, **WKUP4** |
| PA3 | BUZZER | TIM2_CH4 PWM → Q1 gate (R1 1M pull-down) |
| PA4 | VDD_SW EN | U4 on (R6 1M pull-down) |
| PA5 | VBAT MEAS EN | U3 on (R7 1M pull-down) |
| PA6 | VBAT/2 | ADC1_IN10 |
| PA7 | SPI1 MOSI | OLED D1 |
| PA9 | 5V_DETECT | VBUS/2, USB present |
| PA10 | UART_LOG | USART1 TX (TX/RX swap), CON5 pin 1 |
| PA13 / PA14 | SWDIO / SWCLK | CON1 |
| PA15 | BTN2 | button to GND, internal pull-up (**not** a wake pin) |
| PB0 | CHG STAT | MCP73831 STAT through R17/R16 |
| PB3 | SPI1 SCK | OLED D0 |
| PB4 | OLED D/C | |
| PB5 | OLED CS | |
| PB6 / PB7 | I²C1 SCL / SDA | RV-3028, 4.7k pull-ups to VDD_SW |
| free | | PA1 (WKUP3!), PA8, PA11, PA12, PB1, PC14, PC15 |

**CON1 (SWD, 2 mm):** 1 GND, 2 SWDIO, 3 SWCLK, 4 NRST.
**CON5 (log):** 1 UART TX, 2 GND. 115200 8N1, 3.0 V logic.

The MCU has no crystal and runs from HSI16. The RV-3028 keeps the time.

## Enclosure

Two printed parts, both in [`3D_Model/`](3D_Model/):

| File | What |
|---|---|
| `Case_Bottom.stl` | the box: 33.6 × 29.6 × 18.6 mm, 1.6 mm walls, 1.5 mm floor |
| `Case_Top.stl` | the lid: a 1.5 mm plate with the OLED window and a U-shaped skirt underneath |
| `Frog_Assembly.step` | everything together, coloured and named: case, both 0.8 mm boards with their parts and silkscreen, headers, OLED, LiPo (opens in Inventor, Fusion, FreeCAD) |
| `Frog_Assembly.glb` | the same assembly for a quick look (double-click on Windows opens 3D Viewer) |

How it goes together, from the floor up:

1. **Bottom board** lies on the floor, sitting about 0.5 mm up on its solder
   joints. Its USB-C port lines up with the rounded cutout in the front wall.
2. Two **2.0 mm 1×5 female sockets** on the bottom board take the **male
   headers** of the top board. The male pins are pushed through flush with the
   top board's surface so the OLED can lie flat over them. Top-board surface to
   bottom-board underside is about 13.8 mm.
3. The **LiPo pouch** sits between the boards. Its tabs come out on the left,
   with the wires soldered there and the end wrapped in tape so the tabs can't
   touch the header pins.
4. The **OLED** glass lies on foam tape on the top board, with its ribbon
   folded down to the pads. Its top ends up about 0.9 mm under the lid.
5. The **lid** presses in: the U-skirt slides into a 0.65 mm step in the side
   and front walls and wedges between the top board's edge and the wall, so it
   holds without screws or glue. Lead-in chamfers start it straight.

The two buttons sit on the back edge of the top board. They are pressed
through **flexing tabs** cut into the back wall: 8 mm cantilevers, 0.7 mm
thick, hinged towards the middle so they bend along the print layers, with a
small nub inside that rests on the button and a bump outside for your finger.
Three vertical slots in the right wall let the buzzer out.

Print both parts in PLA or PETG at 0.2 mm layers: the box floor-down and the
lid top-down, no supports. Print the top 5 mm of the box first if you change
the lid fit: a printer's tolerance matters most there.

## Power and battery life

| State | Draw |
|---|---|
| Awake, screen on | a few mA up to about 25 mA, depending on brightness and how much of the screen is lit, plus the buzzer (estimates from the load model, not yet measured) |
| Asleep, +3 V domain (MCU + RTC + LDO) | about **0.1 µA** |
| Asleep, whole board at the cell | about **4.4 µA**, almost all of it the BQ29700 protection IC |

4.4 µA is about 39 mAh a year, less than the cell's own self-discharge, so a
charged frog easily lasts a year asleep. The gauge combines the
resting voltage (read before the screen turns on) with a load model and
coulomb counting. Its percentage only falls on battery and only rises on USB,
and it shows 100 % only when the charger says done.

What the firmware does to keep sleep current down:

- Real Shutdown, not Standby. RAM is lost, so settings live in the RTC.
- VDD_SW off: OLED, buzzer and I²C pull-ups are unpowered.
- The RV-3028's factory 32 kHz CLKOUT (about 1 µA) is switched off by the first `make settime`.
- A BTN1 stuck down at sleep time is left out of the wake pins, so it can't keep its pull-up drawing 75 µA. The RTC checks again in a minute.
- A button held down for more than 20 s (squashed in a bag) stops counting as activity.

How to measure it, and what a wrong reading means: [`Firmware/app/hw/LOW_POWER.md`](Firmware/app/hw/LOW_POWER.md).

## Firmware

Everything lives in [`Firmware/`](Firmware/). It is plain C11 with the CMSIS
headers, a startup file, a linker script and a Makefile. There is no HAL and no
CubeMX. The app build fills about 62 KB of the 64 KB flash.

```
Firmware/
├── src/, inc/     drivers: clock, GPIO/power, I²C, SPI, ADC, buzzer, UART log, RV-3028, SSD1306
├── app/           the application, pure logic, host-tested
│   └── hw/        the only target-specific part: ports onto the drivers, main loop
├── test/host/     unit tests, fakes (simulated RV-3028, display, NV, tone)
├── tools/         settime.py, image and font converters, preview sheets
├── art/           frog and show artwork as text, converted to RLE C arrays
└── src/bringup.c  the bring-up test firmware (make)
```

### How it is built

The app follows a few simple rules:

- **Pure logic in `app/*.c`.** Modules are "classes": a struct plus functions,
  with no globals and no hardware. The hardware comes in through small port
  structs (`RtcPort`, `NvPort`, `DisplayPort`, `TonePort`), so each module also
  runs on the PC against a fake.
- **Time is passed in.** Every module takes `now_ms`, so the tests can run a
  year of simulated clock in milliseconds.
- **`app/hw/` is thin.** It wires ports to drivers and runs the 30 fps loop.
  Its decisions (what woke us, whether to stay silent, which screen first) live
  in `appcore.c`, where they are tested.

| Module | Job |
|---|---|
| `clock` | RV-3028 time, trust checks, yearly show / New Year detection, drift trim, alarm and countdown arming, wake cause |
| `calendar`, `datetime` | dates, weekdays, age, event windows, the holiday tree and gift-lock windows |
| `settime` | the SWD mailbox that `make settime` writes into |
| `battery` | percentage, low/empty/charging states, load-corrected voltage |
| `power_policy` | when to dim, say goodnight, or shut down |
| `buttons` | debounce, short/long presses, the 10 s secret, the wake press |
| `ui` | screens, menu, lists, settings, drawing |
| `frog` | the frog: parts-based drawing, idle moves, boop reactions, outfits |
| `show`, `art` | the yearly and New Year shows, RLE artwork |
| `music`, `song_data` | note sequencer on the buzzer, songs, clicks, giggle, game sounds |
| `game` | Frog Run: the runner's rules at 60 steps a second, art, scores |
| `gfx`, `gfx_font` | 1-bit canvas, shapes, bitmaps, fonts |
| `settings` | brightness, volume, clicks, battery %, the Frog Run high score, saved in the RV-3028 EEPROM with a CRC |
| `appcore` | wake resolution, silent wakes, first screen, load estimate |

### One wake-up

```
reset (from Shutdown) → what woke us? (BTN1 / RTC alarm / RTC countdown / cold)
  → rails on, load settings, read and check the clock
  → RTC wake that needs no screen (wrong-month alarm, USB poll)? → back to sleep
  → resting battery reading → first screen (show, home, low battery, charging, clock error)
  → 30 fps loop: buttons, clock and battery once a second, power policy, UI, music
  → goodnight: save settings, screen off, arm the next alarm, Shutdown
```

The RV-3028 alarm matches day, hour and minute but not the month. The device
therefore wakes once a month on the event's day, sees the wrong month and goes
straight back to sleep in a few milliseconds. More detail is in
[`Firmware/app/README.md`](Firmware/app/README.md).

## Building and testing

You need:

- `arm-none-eabi-gcc` and `make`, for example from the STM32CubeIDE plugins folder or the Arm GNU toolchain
- any host `gcc`, for the tests (MinGW works)
- Python 3, for `make settime` (no extra packages)
- STM32CubeProgrammer **v2.15 or newer** (older versions don't know the U0)

```sh
cd Firmware
make test               # all host unit tests
make test FILTER=clock  # only tests whose name contains "clock"
make app                # build/app/frog.hex (with the UART log)
make app LOG=0          # build/app_nolog/frog.hex (production, no log)
make                    # the bring-up test firmware, build/bringup.hex
```

The tests also dump every screen, frog pose and show scene as PBM images in
`Firmware/build/test/`. `FROG_ANIM=1` / `SHOW_ANIM=1 make test` write animation
strips, and `MUSIC_WAV=1 make test FILTER=music` renders the songs to WAV files
so you can listen without the board.

## Flashing

The frog spends most of its life in Shutdown, where SWD is dead. It stays
awake for 30 s after a BTN1 press, so:

1. Wire the ST-Link to CON1 (GND, SWDIO, SWCLK; NRST optional).
2. **Press BTN1**, then within 30 s run:

   ```powershell
   & "C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe" -c port=SWD freq=480 -w "Firmware\build\app\frog.hex" -v -rst
   ```

   or `make flash-app` (it connects under reset, which a genuine ST-Link can do).
3. **Take the ST-Link wires off the board afterwards.** A clone ST-Link that
   is unplugged from the PC but still wired to CON1 holds NRST low, and the
   board looks dead.

If it says *"Unable to get core ID"*, the chip is asleep. Press BTN1 and try
again, or hold BTN1 while retrying in a loop.

## Setting the clock

There is no UART RX on the board, so the time goes in over SWD:

```sh
cd Firmware
make settime
```

`tools/settime.py` gets the time from NTP and converts it to Georgian local
time (UTC+4, no daylight saving). It wakes the board with a reset over SWD and
writes the time into a small mailbox in RAM, timed to land on a whole second.
The firmware picks the time up, writes it to the RV-3028 and clears the
mailbox, and the script reads that back to confirm. The first run also sets
up the coin-cell backup and turns CLKOUT off. Use `--no-reset` if the frog is
already awake.

To watch a show without waiting a year, run
`python tools/settime.py --demo birthday` (or `--demo newyear`). It sets the
clock to 8 s before that midnight, and the frog starts the show by itself
exactly as it will on the night. Run `make settime` afterwards to put the
real time back.

## UART log

With the default build the frog talks while it is awake. Connect a 3.3 V
USB-UART adapter's **RX** to CON5 pin 1 and GND to pin 2, then open the port
at **115200 8N1**:

```
[boot] hw wake BTN1, BTN1 down
[rtc] 2026-12-12 17:46:03
[boot] brightness 1, volume medium, clicks on
[boot] wake BTN1, rtc cause none
[batt] rested 87% normal
[ui] start on home
[btn] OK(BTN2)
[17:46:04] batt 87% normal, home, idle 0s
[17:46:05] batt 87% normal, home, idle 1s
...
[power] goodnight
[ui] goodnight
[sleep] battery 87% saved, Shutdown
```

It logs the boot and wake cause, settings, the RTC time and battery every
second (with the screen and idle time), each button, screen change, power
decision and setting change, and the sleep. For the final firmware build
with `make app LOG=0` (or set `CFG_UART_LOG` to 0 in `app/config.h`). Every
`APP_LOG()` call then compiles to nothing.

## Notes for the next board spin

Things learned during bring-up that only a hardware change can fix:

- **USB and BTN2 can't wake the chip.** Only PA0 (BTN1), PA1 and PA2 (RTC)
  are wake-up pins on this package. BTN2 is on PA15 and USB detect on PA9.
  Route 5V_DETECT (or BTN2) to the free **PA1 = WKUP3**, so plugging in a
  charger wakes the frog to show the charging screen. A bodge wire to PA1
  works on the current board.
- **BQ29700 draws 4 µA**, about 97 % of the sleep current. A lower-quiescent
  protection IC would bring the whole board close to 0.1 µA.
- **OLED charge-pump caps are too small.** C6, C7 and C1 are 0.1 µF. The
  SSD1306 reference uses about 1 µF for the flying caps and 2.2–4.7 µF on VCC.
  Small caps can make the panel dim or flaky.
- **OLED VBAT gets 3.0 V**, while the panel spec asks for 3.3 V.
- **Charger STAT** reads about 2.1 V when done, right at the 3.0 V MCU's
  input-high threshold. A different divider, or reading it with the ADC
  (PB0 = ADC1_IN17), would be safer.
- **The coin cell's net sits next to the OLED supply.** On the board-to-board
  connector (top CON1, bottom CON3), pin 1 is RTC_1.5V (BT1 +) and pin 2 is
  VDD_SW. Fitting the cell with the boards mated made the OLED go dark, which
  points to the cell's + reaching VDD_SW. Refitting it with the top board off
  cured it. Put a GND pin between the two, or move RTC_1.5V away from VDD_SW,
  and add about 1 kΩ in series with VBACKUP. The RV-3028 draws only nA from
  it, and the resistor limits any short. Until then, fit BT1 with the top
  board unplugged and the LiPo disconnected.
- CON1/CON2/CON3 are labelled "CON_1x6_2mm" but use 5-pin footprints. The
  netlist matches.

## Repository layout

| Path | What |
|---|---|
| `Firmware/` | bring-up and application firmware, tests, tools ([bring-up README](Firmware/README.md), [app README](Firmware/app/README.md)) |
| `PCB_Bottom/` | Altium project of the bottom board: MCU, power, charger, buzzer |
| `PCB_Top/` | Altium project of the top board: OLED, RTC, buttons |
| `3D_Model/` | printable case STLs and the full assembly (STEP and GLB) |
| `docs/` | images for this README: renders of the device and screen frames |
| `images/PCB_Pics/` | Altium 3D views of both boards, front and back |
| `images/frog_previews/` | early previews of the frog's poses and animations, and Frog Run screens |

---

*Made with love.* 🐸
