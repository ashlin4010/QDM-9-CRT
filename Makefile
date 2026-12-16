# MCU and programmer
MCU = atmega328p
PROGRAMMER = arduino
F_CPU = 16000000UL
AVRDUDE = avrdude
ifeq ($(OS),Windows_NT)
PORT ?= COM6
ifneq ($(wildcard .tools/avrdude/bin/avrdude.exe),)
AVRDUDE = .tools/avrdude/bin/avrdude.exe -C .tools/avrdude/etc/avrdude.conf
endif
else
PORT ?= /dev/ttyUSB0
endif
BAUD = 57600

# Files
TARGET = main
BUILD_DIR = build
CPP_FILES = main.cpp

# Compiler and flags
# Prefer a project-local Windows toolchain when present.
ifeq ($(OS),Windows_NT)
ifneq ($(wildcard .tools/avr/bin/avr-g++.exe),)
AVR_BIN = .tools/avr/bin/
endif
endif
CC = $(AVR_BIN)avr-g++
OBJCOPY = $(AVR_BIN)avr-objcopy
OBJDUMP = $(AVR_BIN)avr-objdump
CFLAGS = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -g
LDFLAGS = -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref


# Rules
all: $(BUILD_DIR) $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).lss

# Generate the ELF file
$(BUILD_DIR)/$(TARGET).elf: $(CPP_FILES) Font.h NopDelay.h
	$(CC) $(CFLAGS) $(CPP_FILES) $(LDFLAGS) -o $(BUILD_DIR)/$(TARGET).elf

# Convert ELF to HEX
$(BUILD_DIR)/$(TARGET).hex: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O ihex $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex

# Generate assembly listing for review (automatically after build)
$(BUILD_DIR)/$(TARGET).lss: $(BUILD_DIR)/$(TARGET).elf
	"$(OBJDUMP)" -S -d $(BUILD_DIR)/$(TARGET).elf > $(BUILD_DIR)/$(TARGET).lss

# Ensure the build directory exists
$(BUILD_DIR):
ifeq ($(OS),Windows_NT)
	mkdir $(BUILD_DIR)
else
	mkdir -p $(BUILD_DIR)
endif

# Upload to the microcontroller
.PHONY: probe upload
AVR_FLAGS = -c $(PROGRAMMER) -p $(MCU) -P $(PORT) -b $(BAUD)
probe:
	$(AVRDUDE) $(AVR_FLAGS) -n

upload: $(BUILD_DIR) $(BUILD_DIR)/$(TARGET).hex
	$(AVRDUDE) $(AVR_FLAGS) -U flash:w:$(BUILD_DIR)/$(TARGET).hex:i

# Clean the build
clean:
	rm -rf $(BUILD_DIR)
	rm -f $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).lss $(BUILD_DIR)/$(TARGET).map
