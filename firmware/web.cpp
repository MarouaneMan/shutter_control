#include "web.h"

#include <WebServer.h>

#include "network.h"
#include "replay.h"
#include "schedule.h"
#include "wallclock.h"
#include "web_icon.h"
#include "web_page.h"

namespace web {
namespace {

WebServer server(80);

String quote(const String &text) {
  String out = "\"";
  for (char c : text) {
    if (c == '"' || c == '\\') {
      out += '\\';
    }
    if (static_cast<uint8_t>(c) >= 0x20) {
      out += c;
    }
  }
  return out + "\"";
}

String quote(const char *text) {
  return text == nullptr ? "null" : quote(String(text));
}

String stateJson() {
  String json = "{\"time\":" + quote(wallclock::format("%a %H:%M"));
  json += ",\"network\":" + quote(network::describe());

  json += ",\"buttons\":[";
  for (size_t i = 0; i < replay::count(); i++) {
    const Waveform &waveform = replay::at(i);
    json += String(i ? "," : "") + "[" + quote(waveform.room) + "," + quote(waveform.button) + "]";
  }

  json += "],\"schedule\":[";
  bool first = true;
  for (const schedule::Entry &entry : schedule::entries()) {
    json += String(first ? "" : ",") + "{\"room\":" + quote(entry.room) + ",\"button\":" + quote(entry.button) +
            ",\"minute\":" + entry.minute + ",\"days\":" + entry.days + "}";
    first = false;
  }

  json += "],\"history\":[";
  first = true;
  for (const replay::Event &event : replay::history()) {
    json += String(first ? "" : ",") + "{\"when\":" + quote(event.when) + ",\"room\":" + quote(event.room) +
            ",\"button\":" + quote(event.button) + ",\"source\":" + quote(event.source) +
            ",\"error\":" + quote(event.error) + "}";
    first = false;
  }
  return json + "]}";
}

void sendJson(int code, const String &json) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", json);
}

void sendError(int code, const char *error) {
  sendJson(code, "{\"error\":" + quote(error) + "}");
}

void handlePage() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html; charset=utf-8", kPage);
}

void handleIcon() {
  server.sendHeader("Cache-Control", "max-age=86400");
  server.send_P(200, "image/png", reinterpret_cast<PGM_P>(kIconPng), sizeof(kIconPng));
}

void handleReplay() {
  if (const char *error = replay::play(server.arg("room"), server.arg("button"), "web")) {
    sendError(409, error);
    return;
  }
  sendJson(200, stateJson());
}

void handleSchedule() {
  if (const char *error = schedule::replace(server.arg("plain"))) {
    sendError(400, error);
    return;
  }
  sendJson(200, stateJson());
}

}  // namespace

void begin() {
  server.on("/", HTTP_GET, handlePage);
  server.on("/icon.png", HTTP_GET, handleIcon);
  server.on("/api/state", HTTP_GET, [] { sendJson(200, stateJson()); });
  server.on("/api/replay", HTTP_POST, handleReplay);
  server.on("/api/schedule", HTTP_POST, handleSchedule);
  server.onNotFound([] { sendError(404, "not found"); });
  server.begin();
}

void loop() {
  server.handleClient();
}

}  // namespace web
