#include "schedule.h"

#include <Preferences.h>

#include "replay.h"
#include "wallclock.h"

namespace schedule {
namespace {

constexpr char kSettings[] = "schedule";  // flash settings namespace
constexpr size_t kMaxEntries = 60;
constexpr uint8_t kEveryDay = 0x7f;

std::vector<Entry> current;
int lastMinute = -1;  // minute of the year last checked

// Parses one "ROOM BUTTON HH:MM DAYS" line.
bool parseLine(const String &line, Entry &entry) {
  char room[33], button[33];
  int hour, minute, days;
  char extra;
  if (sscanf(line.c_str(), "%32s %32s %d:%d %d %c", room, button, &hour, &minute, &days, &extra) != 5) {
    return false;
  }
  if (hour < 0 || hour > 23 || minute < 0 || minute > 59 || days < 1 || days > kEveryDay) {
    return false;
  }
  entry = {room, button, static_cast<uint16_t>(hour * 60 + minute), static_cast<uint8_t>(days)};
  return true;
}

const char *parse(const String &text, std::vector<Entry> &result) {
  int start = 0;
  while (start < static_cast<int>(text.length())) {
    int end = text.indexOf('\n', start);
    if (end < 0) {
      end = text.length();
    }
    String line = text.substring(start, end);
    line.trim();
    start = end + 1;
    if (line.length() == 0) {
      continue;
    }
    Entry entry;
    if (!parseLine(line, entry)) {
      return "a schedule line is malformed";
    }
    if (replay::find(entry.room, entry.button) == nullptr) {
      return "the schedule names a button this firmware doesn't have";
    }
    if (result.size() == kMaxEntries) {
      return "too many scheduled times";
    }
    result.push_back(entry);
  }
  return nullptr;
}

}  // namespace

void begin() {
  Preferences settings;
  settings.begin(kSettings, false);
  const String saved = settings.getString("entries", "");
  settings.end();

  std::vector<Entry> loaded;
  // A saved entry can stop parsing after a room is removed from the firmware;
  // start empty rather than fail.
  if (parse(saved, loaded) == nullptr) {
    current = loaded;
  }
}

void loop() {
  tm local;
  if (!wallclock::now(local)) {
    return;
  }
  const int minuteOfDay = local.tm_hour * 60 + local.tm_min;
  const int minuteOfYear = local.tm_yday * 24 * 60 + minuteOfDay;
  if (minuteOfYear == lastMinute) {
    return;
  }
  lastMinute = minuteOfYear;

  for (const Entry &entry : current) {
    if (entry.minute == minuteOfDay && (entry.days & (1 << local.tm_wday))) {
      replay::play(entry.room, entry.button, "schedule");
    }
  }
}

const std::vector<Entry> &entries() {
  return current;
}

const char *replace(const String &text) {
  std::vector<Entry> parsed;
  if (const char *error = parse(text, parsed)) {
    return error;
  }
  current = parsed;
  Preferences settings;
  settings.begin(kSettings, false);
  settings.putString("entries", schedule::text());
  settings.end();
  return nullptr;
}

String text() {
  String out;
  char line[96];
  for (const Entry &entry : current) {
    snprintf(line, sizeof(line), "%s %s %02d:%02d %d\n", entry.room.c_str(), entry.button.c_str(),
             entry.minute / 60, entry.minute % 60, entry.days);
    out += line;
  }
  return out;
}

}  // namespace schedule
