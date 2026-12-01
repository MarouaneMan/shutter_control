#pragma once

#include <Arduino.h>

#include <deque>

#include "waveform.h"

// The recorded buttons in this firmware, and a log of what was sent.
namespace replay {

size_t count();
const Waveform &at(size_t index);
const Waveform *find(const String &room, const String &button);

// Sends a button once. Returns nullptr when sent, otherwise why it wasn't.
// source ("usb", "web", "schedule") is kept in the history.
const char *play(const String &room, const String &button, const char *source);

struct Event {
  String when;  // local time, empty if the clock isn't set yet
  String room;
  String button;
  const char *source;
  const char *error;  // nullptr when sent
};

// Most recent first.
const std::deque<Event> &history();

}  // namespace replay
