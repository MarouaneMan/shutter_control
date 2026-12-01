#pragma once

// Records the radio's demodulated signal and streams it over USB serial
// (format in edge_stream.h). Nothing else may write to Serial while active.
namespace capture {

// Replies "BEGIN" and starts recording, or replies with an ERROR line.
void start();

// Stops recording and sends the end marker.
void stop();

// Sends samples that arrived since the last call.
void drain();

bool active();

}  // namespace capture
