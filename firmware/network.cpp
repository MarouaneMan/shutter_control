#include "network.h"

#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>

namespace network {
namespace {

constexpr char kSettings[] = "wifi";  // flash settings namespace
constexpr uint32_t kJoinTimeoutMs = 20000;
constexpr uint32_t kRetryMs = 20000;  // try the saved network again while it's not connected

String savedName;
volatile bool addressChanged = false;  // set by the Wi-Fi task, handled in loop()
volatile uint8_t lastFailure = 0;      // Wi-Fi disconnect reason code, 0 = none yet
uint32_t lastAttemptMs = 0;

void announce() {
  MDNS.end();
  if (MDNS.begin(kHostname)) {
    MDNS.addService("http", "tcp", 80);
  }
}

void load(String &name, String &password) {
  Preferences settings;
  settings.begin(kSettings, false);
  name = settings.getString("name", "");
  password = settings.getString("password", "");
  settings.end();
}

void save(const String &name, const String &password) {
  Preferences settings;
  settings.begin(kSettings, false);
  settings.putString("name", name);
  settings.putString("password", password);
  settings.end();
}

bool waitForConnection() {
  const uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < kJoinTimeoutMs) {
    delay(100);
  }
  return WiFi.status() == WL_CONNECTED;
}

}  // namespace

void begin() {
  WiFi.persistent(false);  // the credentials are kept in our own settings
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(kHostname);
  // No Wi-Fi power saving: in power-save mode the hub answers only when it
  // wakes for a beacon, adding up to ~250 ms to each request. It runs on USB
  // power, so staying awake costs little.
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t) { addressChanged = true; }, ARDUINO_EVENT_WIFI_STA_GOT_IP);
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) { lastFailure = info.wifi_sta_disconnected.reason; },
               ARDUINO_EVENT_WIFI_STA_DISCONNECTED);

  String password;
  load(savedName, password);
  if (savedName.length() > 0) {
    WiFi.begin(savedName.c_str(), password.c_str());
    lastAttemptMs = millis();
  }
}

void loop() {
  if (addressChanged) {
    addressChanged = false;
    announce();
  }
  // The automatic reconnect gives up after some failures, for example when the
  // router is still booting after a power cut, so keep trying.
  if (savedName.length() > 0 && WiFi.status() != WL_CONNECTED && millis() - lastAttemptMs > kRetryMs) {
    String password;
    load(savedName, password);
    WiFi.disconnect();
    WiFi.begin(savedName.c_str(), password.c_str());
    lastAttemptMs = millis();
  }
}

String join(const String &name, const String &password) {
  WiFi.disconnect();
  WiFi.begin(name.c_str(), password.c_str());
  lastAttemptMs = millis();
  if (waitForConnection()) {
    save(name, password);
    savedName = name;
    return "WIFI connected to " + name + ", http://" + kHostname + ".local (" + WiFi.localIP().toString() + ")";
  }

  // Go back to the network that worked before.
  WiFi.disconnect();
  String oldPassword;
  load(savedName, oldPassword);
  if (savedName.length() > 0) {
    WiFi.begin(savedName.c_str(), oldPassword.c_str());
    lastAttemptMs = millis();
  }
  return "ERROR could not join \"" + name + "\": wrong password, or the network is out of reach. Nothing was saved";
}

String describe() {
  if (savedName.length() == 0) {
    return "Wi-Fi not set up";
  }
  if (WiFi.status() != WL_CONNECTED) {
    String text = "Wi-Fi connecting to " + savedName;
    if (lastFailure != 0) {
      text += " (last failure: reason " + String(lastFailure) + ")";
    }
    return text;
  }
  return "Wi-Fi " + savedName + ", http://" + kHostname + ".local (" + WiFi.localIP().toString() + ")";
}

}  // namespace network
