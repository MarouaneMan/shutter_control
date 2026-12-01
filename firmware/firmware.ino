// Hub firmware: replays recorded shutter remotes from a web page on the home
// Wi-Fi (http://hub.local), runs their schedule, and takes commands over USB
// serial from shutterctl/:
//
//   ?                      status -> "READY RadioLib, <Wi-Fi status>"
//   c                      capture -> "BEGIN", then binary samples (see edge_stream.h)
//   x                      end the capture -> end marker and dropped-sample count
//   l                      list -> "WAVEFORM ROOM BUTTON" lines, then "END"
//   p ROOM BUTTON\n        replay once -> "DONE ROOM BUTTON"
//   w NAME\tPASSWORD\n     join and save a Wi-Fi network -> "WIFI connected ..."
//
// Failures are reported as lines starting with "ERROR ".

#include <Arduino.h>

#include "capture.h"
#include "network.h"
#include "radio.h"
#include "replay.h"
#include "schedule.h"
#include "wallclock.h"
#include "web.h"

// 921600 rather than 2000000: at the higher speed, bytes got lost on the
// USB link, more often with Wi-Fi on. Recordings use about a tenth of this.
constexpr uint32_t kSerialBaud = 921600;
constexpr uint32_t kLineTimeoutMs = 200;  // time allowed for the rest of a "p" or "w" command

void printStatus() {
  Serial.printf("%s, %s\n", radio::ready() ? "READY RadioLib" : "ERROR RadioLib initialization",
                network::describe().c_str());
}

void listWaveforms() {
  for (size_t i = 0; i < replay::count(); i++) {
    Serial.printf("WAVEFORM %s %s\n", replay::at(i).room, replay::at(i).button);
  }
  Serial.println("END");
}

// Reads "ROOM BUTTON" and plays it.
void replayFromSerial() {
  String line = Serial.readStringUntil('\n');
  line.trim();
  const int space = line.indexOf(' ');
  const String room = line.substring(0, space < 0 ? line.length() : space);
  const String button = space < 0 ? "" : line.substring(space + 1);
  if (replay::find(room, button) == nullptr) {
    Serial.printf("ERROR no waveform named \"%s\" in this firmware\n", line.c_str());
  } else if (const char *error = replay::play(room, button, "usb")) {
    Serial.printf("ERROR %s: %s\n", line.c_str(), error);
  } else {
    Serial.printf("DONE %s\n", line.c_str());
  }
}

// Reads "NAME<tab>PASSWORD" and joins that network.
void joinFromSerial() {
  String line = Serial.readStringUntil('\n');
  const int tab = line.indexOf('\t');
  if (tab <= 0) {
    Serial.println("ERROR expected a network name and password");
    return;
  }
  Serial.println(network::join(line.substring(0, tab), line.substring(tab + 1)));
}

void handleCommand(char command) {
  // While capturing, only "x" is accepted, so the sample stream stays binary.
  if (capture::active()) {
    if (command == 'x') {
      capture::stop();
    }
    return;
  }
  switch (command) {
    case '?':
      printStatus();
      break;
    case 'c':
      capture::start();
      break;
    case 'l':
      listWaveforms();
      break;
    case 'p':
      replayFromSerial();
      break;
    case 'w':
      joinFromSerial();
      break;
    default:
      break;  // unknown bytes, including a stray "x", are ignored
  }
}

void setup() {
  Serial.begin(kSerialBaud);
  Serial.setTimeout(kLineTimeoutMs);
  radio::begin();
  network::begin();
  wallclock::begin();
  schedule::begin();
  web::begin();
}

void loop() {
  if (Serial.available()) {
    handleCommand(Serial.read());
  }
  capture::drain();
  network::loop();
  web::loop();
  schedule::loop();
  delay(1);
}
