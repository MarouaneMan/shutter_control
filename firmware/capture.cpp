#include "capture.h"

#include <Arduino.h>

#include "edge_stream.h"
#include "radio.h"

namespace capture {
namespace {

shutter::EdgeStream edges;
bool running = false;

void IRAM_ATTR onEdge() {
  edges.record(radio::kReceivePin);
}

void writeSerial(const uint8_t *data, size_t count) {
  Serial.write(data, count);
}

}  // namespace

void start() {
  if (!radio::ready()) {
    Serial.println("ERROR Radio not ready");
    return;
  }
  Serial.println("BEGIN");
  edges.reset();
  attachInterrupt(radio::kReceivePin, onEdge, CHANGE);
  running = true;
}

void stop() {
  detachInterrupt(radio::kReceivePin);
  edges.finish(writeSerial);
  running = false;
}

void drain() {
  if (running) {
    edges.drain(writeSerial);
  }
}

bool active() {
  return running;
}

}  // namespace capture
