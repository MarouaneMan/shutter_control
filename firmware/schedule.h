#pragma once

#include <Arduino.h>

#include <vector>

// Timed button presses, such as "office up at 08:30 on weekdays".
// Saved in flash, so they survive power cuts and firmware uploads.
namespace schedule {

struct Entry {
  String room;
  String button;
  uint16_t minute;  // minutes after midnight, local time
  uint8_t days;     // bit 0 = Sunday ... bit 6 = Saturday
};

void begin();

// Fires entries that are due. Call often.
void loop();

const std::vector<Entry> &entries();

// Replaces the whole schedule with text in the format of text(), one entry
// per line: "ROOM BUTTON HH:MM DAYS", and saves it in flash. Returns nullptr
// once saved, or why it was refused; a refused schedule changes nothing.
const char *replace(const String &text);

String text();

}  // namespace schedule
