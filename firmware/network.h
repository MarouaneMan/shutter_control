#pragma once

#include <Arduino.h>

// Home Wi-Fi. The network name and password are saved in the ESP32's flash
// (settings area, kept across firmware uploads) by "shutterctl wifi".
namespace network {

// The ESP32 answers as http://hub.local on the home network.
constexpr char kHostname[] = "hub";

// Joins the saved network, if any. Reconnects by itself after that.
void begin();

// Keeps hub.local announced after reconnecting.
void loop();

// Tries to join a network for up to 20 seconds and saves it only if that
// works. Returns the reply line for the USB tool.
String join(const String &name, const String &password);

// One line for status, such as "Wi-Fi MyHome, http://hub.local (192.168.1.20)".
String describe();

}  // namespace network
