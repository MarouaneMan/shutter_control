#pragma once

// Records the radio's demodulated signal and streams it over USB serial
// (format in edge_stream.h). Nothing else may write to Serial while active.

#include <stdint.h>

namespace capture {

// A capture ends by itself after this long, so the hub can't stay busy if the
// USB tool is killed or unplugged without sending "x". Longer than the
// longest capture shutterctl asks for (maxCaptureSeconds in capture.go).
constexpr uint32_t kMaxCaptureMs = 620000;

// Replies "BEGIN" and starts recording, or replies with an ERROR line.
void start();

// Stops recording and sends the end marker.
void stop();

// Sends samples that arrived since the last call, and stops the capture
// once kMaxCaptureMs have passed.
void drain();

bool active();

}  // namespace capture
