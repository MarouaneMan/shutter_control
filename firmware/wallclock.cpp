#include "wallclock.h"

namespace wallclock {

void begin() {
  configTzTime(kTimeZone, "pool.ntp.org", "time.cloudflare.com");
}

bool now(tm &local) {
  // The clock starts in 1970; anything before 2025 means it isn't set yet.
  return getLocalTime(&local, 0) && local.tm_year + 1900 >= 2025;
}

String format(const char *pattern) {
  tm local;
  if (!now(local)) {
    return "";
  }
  char text[40];
  strftime(text, sizeof(text), pattern, &local);
  return text;
}

}  // namespace wallclock
