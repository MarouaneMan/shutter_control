PORT ?= /dev/ttyUSB0

ARDUINO_CLI_VERSION := 1.6.0
ARDUINO_CLI_SHA256 := 321ee249f44c78053234fec0f36101092bc6021bf24939e15e0cc2449c5ed250
ARDUINO_CLI ?= tools/arduino-cli

# Minimal SPIFFS layout: 1.9 MB for the program, same settings area as the default.
BOARD := esp32:esp32:esp32:PartitionScheme=min_spiffs
ESP32_CORE := esp32:esp32@4.0.0
ESP32_INDEX := https://espressif.github.io/arduino-esp32/package_esp32_index.json
RADIOLIB_DIR := deps/radiolib
FIRMWARE_BUILD := .build/firmware

.DEFAULT_GOAL := build
.PHONY: build upload setup tool

# Firmware for the ESP32, including every waveform in firmware/waveforms/.
build: $(ARDUINO_CLI) $(RADIOLIB_DIR)/library.properties
	$(ARDUINO_CLI) compile --fqbn $(BOARD) --library "$(abspath $(RADIOLIB_DIR))" --build-path "$(abspath $(FIRMWARE_BUILD))" firmware

upload: build
	$(ARDUINO_CLI) upload --port "$(PORT)" --fqbn $(BOARD) --input-dir "$(abspath $(FIRMWARE_BUILD))" firmware

# The USB tool, bin/shutterctl.
tool:
	go -C shutterctl build -o ../bin/shutterctl .

# One-time install of the ESP32 board support (stored in ~/.arduino15).
setup: $(ARDUINO_CLI)
	$(ARDUINO_CLI) core update-index --additional-urls "$(ESP32_INDEX)"
	$(ARDUINO_CLI) core install $(ESP32_CORE) --additional-urls "$(ESP32_INDEX)"

# The official arduino-cli release, checked against its published SHA-256.
tools/arduino-cli:
	mkdir -p tools
	curl -fsSL -o tools/arduino-cli.tar.gz https://downloads.arduino.cc/arduino-cli/arduino-cli_$(ARDUINO_CLI_VERSION)_Linux_64bit.tar.gz
	echo "$(ARDUINO_CLI_SHA256)  tools/arduino-cli.tar.gz" | sha256sum -c
	tar -xzf tools/arduino-cli.tar.gz -C tools arduino-cli
	rm tools/arduino-cli.tar.gz
