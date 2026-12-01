#pragma once

#include <Arduino.h>
#include <time.h>

// Local time, set from the internet once Wi-Fi is up.
namespace wallclock {

// Central European Time, with summer time from the last Sunday of March
// to the last Sunday of October.
constexpr char kTimeZone[] = "CET-1CEST,M3.5.0,M10.5.0/3";

// Starts time sync. Call after Wi-Fi is set up.
void begin();

// False until the time has been received.
bool now(tm &local);

// strftime() of the current time, or "" if it isn't known yet.
String format(const char *pattern);

}  // namespace wallclock
