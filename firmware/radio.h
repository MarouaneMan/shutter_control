#pragma once

// CC1101 on 434.15 MHz, in OOK direct mode. The radio listens by default and
// only leaves receive mode for the length of one transmission.

#include <Arduino.h>  // esp32-hal-rmt.h needs its integer types first
#include <esp32-hal-rmt.h>

namespace radio {

// The CC1101 GDO2 pin, which carries the demodulated signal while listening.
constexpr int kReceivePin = 26;

// Configures the CC1101 and starts listening. Reports errors over Serial.
bool begin();

// False if begin() or the last return to receive mode failed.
bool ready();

// Plays a recorded waveform once, then goes back to listening.
bool transmit(const rmt_data_t *symbols, size_t count);

}  // namespace radio
