// Bring-up tests for the board. main() calls this once the clock and GPIOs are set up.
#ifndef BRINGUP_H
#define BRINGUP_H

// how long the RTC waits before waking the board from Standby, in seconds
#ifndef BRINGUP_STANDBY_WAKE_S
#define BRINGUP_STANDBY_WAKE_S 15U
#endif

// timeout for each "press a button" prompt
// how long to stay up after a Standby wake before sleeping until BTN1
#ifndef BRINGUP_AWAKE_MS
#define BRINGUP_AWAKE_MS 10000U
#endif

#ifndef BRINGUP_PROMPT_TIMEOUT_MS
#define BRINGUP_PROMPT_TIMEOUT_MS 20000U
#endif

void bringup_run(void) __attribute__((noreturn));

#endif // BRINGUP_H
