#pragma once

// The page at http://hub.local and the JSON API it uses:
//
//   GET  /                 the page (web_page.h)
//   GET  /api/state        buttons, schedule, recent activity, clock, Wi-Fi
//   POST /api/replay       form fields room and button: send it once
//   POST /api/schedule     the whole schedule as text (see schedule.h)
namespace web {

void begin();

// Answers waiting requests. Call often.
void loop();

}  // namespace web
