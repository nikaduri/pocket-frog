# Firmware for the birthday device (STM32U031K8U6), no HAL.
# Needs arm-none-eabi-gcc in PATH, the one from STM32CubeIDE works too.
#
#   make            build build/bringup.elf/.hex/.bin and print the size
#   make flash      program with STM32_Programmer_CLI over SWD (CON1)
#   make bottom     build/bottom/bringup_bottom.hex: bottom board only (no OLED/buttons)
#   make sleep      build/sleep/bringup_sleep.hex: full build, goes to Standby after the tests
#   make standby    build/standby/bringup_standby.hex: no tests, straight to Standby (storage)
#   make minimal    build/minimal/bringup_minimal.hex: only test/minimal.c, to see if the board is alive
#   make app        build/app/frog.hex: the real firmware (app/ + drivers)
#   make flash-app  program build/app/frog.hex
#   make settime    set the RTC to NTP time (Georgia, UTC+4) over SWD: tools/settime.py
#   make test       build and run the tests on the PC (needs a normal gcc)
#                   make test FILTER=datetime runs only the tests with that in the name
#   make clean

TARGET  ?= bringup
BUILD   ?= build
PREFIX  ?= arm-none-eabi-
CC      := $(PREFIX)gcc
OBJCOPY := $(PREFIX)objcopy
SIZE    := $(PREFIX)size

SRCS ?= $(wildcard src/*.c)
ASMS := startup/startup_stm32u031xx.s
LDSCRIPT := linker/STM32U031K8Ux_FLASH.ld

CPU    := -mcpu=cortex-m0plus -mthumb
DEFS   := -DSTM32U031xx $(EXTRA_DEFS)
INCS   := -Iinc -IDrivers/CMSIS/Include -IDrivers/CMSIS/Device/ST/STM32U0xx/Include
CFLAGS := $(CPU) $(DEFS) $(INCS) -Os -g3 -std=c11 -Wall -Wextra -Wno-unused-parameter \
          -ffunction-sections -fdata-sections -fno-common -MMD -MP
LDFLAGS := $(CPU) -T$(LDSCRIPT) --specs=nano.specs \
           -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map -Wl,--print-memory-usage

OBJS := $(SRCS:%.c=$(BUILD)/%.o) $(ASMS:%.s=$(BUILD)/%.o)

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET).bin
	$(SIZE) $<

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(CPU) -c $< -o $@

# version.c has the git revision and build date in it, so rebuild it every time
FW_REV := $(shell git describe --always --dirty --abbrev=7 2>/dev/null || echo unknown)
$(BUILD)/app/version.o: CFLAGS += -DFW_GIT_REV='"$(FW_REV)"'
$(BUILD)/app/version.o: FORCE
FORCE:
.PHONY: FORCE

$(BUILD)/$(TARGET).elf: $(OBJS) $(LDSCRIPT)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

flash: $(BUILD)/$(TARGET).hex
	STM32_Programmer_CLI -c port=SWD mode=UR -w $< -v -rst

bottom:
	$(MAKE) TARGET=bringup_bottom BUILD=build/bottom EXTRA_DEFS=-DBRINGUP_BOTTOM_ONLY=1

sleep:
	$(MAKE) TARGET=bringup_sleep BUILD=build/sleep EXTRA_DEFS=-DBRINGUP_AUTO_STANDBY=1

standby:
	$(MAKE) TARGET=bringup_standby BUILD=build/standby EXTRA_DEFS=-DBRINGUP_STANDBY_ONLY=1

minimal:
	$(MAKE) TARGET=bringup_minimal BUILD=build/minimal SRCS=test/minimal.c

# ---------------------------------------------------------------- application
APP_SRCS := $(filter-out src/main.c src/bringup.c,$(wildcard src/*.c)) \
            $(wildcard app/*.c) $(wildcard app/hw/*.c)

# The UART log is on by default, use make app LOG=0 for production. That has its own
# build folder so the objects don't get mixed up.
# If app/config_local.h exists it overrides the names and dates in app/config.h.
# SONGS=all puts every song in the Music menu, to try them on the board.
LOG ?= 1
SONGS ?=
APP_BUILD := $(if $(filter 0,$(LOG)),build/app_nolog,build/app)$(if $(filter all,$(SONGS)),_allsongs,)
APP_DEFS := -DCFG_UART_LOG=$(LOG) $(if $(wildcard app/config_local.h),-DCFG_USE_LOCAL=1,) $(if $(filter all,$(SONGS)),-DCFG_MENU_ALL_SONGS=1,)

app:
	$(MAKE) TARGET=frog BUILD=$(APP_BUILD) SRCS="$(APP_SRCS)" EXTRA_DEFS="$(APP_DEFS)"

flash-app: app
	STM32_Programmer_CLI -c port=SWD mode=UR -w $(APP_BUILD)/frog.hex -v -rst

PYTHON ?= python
settime:
	$(PYTHON) tools/settime.py --map $(APP_BUILD)/frog.map

# ---------------------------------------------------------------- host tests
# Only app/*.c, nothing from app/hw/ or src/. Tests go in test/host/test_<module>.c
# and the fake hardware in test/host/fake_*.c.
HOST_CC     ?= gcc
HOST_CFLAGS := -std=c11 -O1 -g -Wall -Wextra -Wno-unused-parameter -Iapp -Itest/host
TEST_SRCS   := $(wildcard app/*.c) $(wildcard test/host/*.c)

test:
	@mkdir -p build/test
	$(HOST_CC) $(HOST_CFLAGS) $(TEST_SRCS) -o build/test/run_tests -lm
	./build/test/run_tests $(FILTER)

clean:
	rm -rf build

-include $(OBJS:.o=.d)

.PHONY: all flash clean bottom sleep standby minimal app flash-app settime test
