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
SOURCES = src/main.cpp src/drop_lab.cpp src/phosphor.cpp src/controller_test.cpp src/relay.cpp
HEADERS = $(wildcard src/*.h src/*.inc)
OUTPUT = $(BUILD_DIR)/$(TARGET)

# Prefer a project-local Windows toolchain when present.
ifeq ($(OS),Windows_NT)
ifneq ($(wildcard .tools/avr/bin/avr-g++.exe),)
AVR_BIN = .tools/avr/bin/
endif
endif
CXX = $(AVR_BIN)avr-g++
OBJCOPY = $(AVR_BIN)avr-objcopy
OBJDUMP = $(AVR_BIN)avr-objdump
CXXFLAGS = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -g
LDFLAGS = -Wl,-Map=$(OUTPUT).map,--cref


.PHONY: all clean probe upload
all: $(OUTPUT).hex $(OUTPUT).lss

$(OUTPUT).elf: $(SOURCES) $(HEADERS) Makefile | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(SOURCES) $(LDFLAGS) -o $@

$(OUTPUT).hex: $(OUTPUT).elf
	$(OBJCOPY) -O ihex $< $@

$(OUTPUT).lss: $(OUTPUT).elf
	"$(OBJDUMP)" -S -d $< > $@

$(BUILD_DIR):
ifeq ($(OS),Windows_NT)
	mkdir "$(BUILD_DIR)"
else
	mkdir -p $(BUILD_DIR)
endif

AVR_FLAGS = -c $(PROGRAMMER) -p $(MCU) -P $(PORT) -b $(BAUD)
probe:
	$(AVRDUDE) $(AVR_FLAGS) -n

upload: $(OUTPUT).hex
	$(AVRDUDE) $(AVR_FLAGS) -U flash:w:$<:i

# Leave unrelated files such as local previews intact.
ARTIFACTS = $(addprefix $(OUTPUT).,elf hex lss map)
clean:
ifeq ($(OS),Windows_NT)
	del /q $(subst /,\,$(ARTIFACTS))
else
	rm -f $(ARTIFACTS)
endif
