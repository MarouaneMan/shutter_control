#pragma once

#include <Arduino.h>  // esp32-hal-rmt.h needs its integer types first
#include <esp32-hal-rmt.h>
#include <iterator>

// A recorded button, replayed by "shutterctl replay ROOM BUTTON".
// The list of them, kWaveforms, is generated in waveforms/waveforms.h.
struct Waveform {
  const char *room;
  const char *button;
  const rmt_data_t *symbols;  // in flash
  size_t count;
};
