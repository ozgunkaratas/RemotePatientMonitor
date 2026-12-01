# rpm Mega firmware — bare-metal avr-gcc build
#   make                    build build/rpm_mega.hex
#   make flash PORT=/dev/mega
#   make size | make clean

MCU     ?= atmega2560
F_CPU   ?= 16000000UL
PORT    ?= /dev/mega
TARGET  := rpm_mega
BUILD   := build

CC      := avr-gcc
OBJCOPY := avr-objcopy
SIZE    := avr-size

SRCS    := $(wildcard src/*.c)
OBJS    := $(patsubst src/%.c,$(BUILD)/%.o,$(SRCS))

CFLAGS  := -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -std=c11 \
           -Wall -Wextra -Werror -Wshadow -Wstrict-prototypes \
           -ffunction-sections -fdata-sections -MMD -MP
LDFLAGS := -mmcu=$(MCU) -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map

.PHONY: all flash size clean

all: $(BUILD)/$(TARGET).hex size

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

$(BUILD):
	mkdir -p $@

size: $(BUILD)/$(TARGET).elf
	$(SIZE) $<

# The Mega's bootloader speaks the "wiring" protocol at 115200 baud.
# -D skips the chip erase the bootloader cannot do anyway.
flash: $(BUILD)/$(TARGET).hex
	avrdude -p $(MCU) -c wiring -P $(PORT) -b 115200 -D -U flash:w:$<:i

clean:
	rm -rf $(BUILD)

-include $(OBJS:.o=.d)
