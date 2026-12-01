#include "replay.h"

#include "capture.h"
#include "radio.h"
#include "wallclock.h"

// Only this file includes the generated list: it defines the waveform arrays,
// and a second include would put a second copy of them in flash.
#include "waveforms/waveforms.h"

namespace replay {
namespace {

constexpr size_t kHistoryLength = 10;
std::deque<Event> events;

const char *send(const String &room, const String &button) {
  const Waveform *waveform = find(room, button);
  if (waveform == nullptr) {
    return "no such button in this firmware";
  }
  if (capture::active()) {
    return "busy recording a remote";
  }
  if (!radio::ready()) {
    return "radio not ready";
  }
  if (!radio::transmit(waveform->symbols, waveform->count)) {
    return "transmit failed";
  }
  return nullptr;
}

}  // namespace

size_t count() {
  return sizeof(kWaveforms) / sizeof(kWaveforms[0]);
}

const Waveform &at(size_t index) {
  return kWaveforms[index];
}

const Waveform *find(const String &room, const String &button) {
  for (const Waveform &waveform : kWaveforms) {
    if (room == waveform.room && button == waveform.button) {
      return &waveform;
    }
  }
  return nullptr;
}

const char *play(const String &room, const String &button, const char *source) {
  const char *error = send(room, button);
  events.push_front({wallclock::format("%a %H:%M"), room, button, source, error});
  if (events.size() > kHistoryLength) {
    events.pop_back();
  }
  return error;
}

const std::deque<Event> &history() {
  return events;
}

}  // namespace replay
