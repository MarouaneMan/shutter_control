#pragma once

// The page served at http://hub.local. Plain HTML, CSS and JavaScript, no
// downloads, so it works without internet. It talks to the API in web.cpp.
static const char kPage[] PROGMEM = R"page(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="Shutters" id="app-title">
<meta name="apple-mobile-web-app-status-bar-style" content="default">
<meta name="theme-color" content="#f2f2f7" media="(prefers-color-scheme: light)">
<meta name="theme-color" content="#000000" media="(prefers-color-scheme: dark)">
<link rel="apple-touch-icon" href="/icon.png?v=2">
<title>Shutters</title>
<style>
:root {
  color-scheme: light dark;
  --bg: #f2f2f7; --card: #ffffff; --text: #1c1c1e; --muted: #6e6e73; --line: #e5e5ea;
  --button: #eeeef3; --button-press: #dcdce3; --accent: #0a7cff; --accent-text: #ffffff;
  --good: #1f9d55; --bad: #d92d20; --chip: #f2f2f7;
}
@media (prefers-color-scheme: dark) {
  :root {
    --bg: #000000; --card: #1c1c1e; --text: #f5f5f7; --muted: #98989f; --line: #2c2c2e;
    --button: #2c2c2e; --button-press: #3a3a3c; --accent: #3d9bff; --accent-text: #ffffff;
    --good: #3ecf7a; --bad: #ff6b5e; --chip: #2c2c2e;
  }
}
* { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
html { -webkit-text-size-adjust: 100%; }
body {
  margin: 0; background: var(--bg); color: var(--text);
  font: 17px/1.35 -apple-system, BlinkMacSystemFont, "SF Pro Text", "Segoe UI", Roboto, sans-serif;
  padding: max(16px, env(safe-area-inset-top)) max(16px, env(safe-area-inset-right))
           max(24px, env(safe-area-inset-bottom)) max(16px, env(safe-area-inset-left));
}
main { max-width: 560px; margin: 0 auto; }
header { margin: 8px 4px 20px; }
h1 { font-size: 34px; line-height: 1.1; margin: 0; letter-spacing: -0.5px; }
.status { color: var(--muted); font-size: 15px; margin-top: 4px; }
.status.offline { color: var(--bad); }
h2 {
  font-size: 13px; font-weight: 600; text-transform: uppercase; letter-spacing: 0.4px;
  color: var(--muted); margin: 28px 16px 8px;
}
.card { background: var(--card); border-radius: 14px; overflow: hidden; }
.card + .card { margin-top: 12px; }
.room { padding: 14px 16px 16px; }
.room-name { font-weight: 600; margin-bottom: 10px; }
.controls { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; }
.controls.extra { margin-top: 8px; }
button {
  font: inherit; color: inherit; border: 0; border-radius: 10px; background: var(--button);
  min-height: 48px; padding: 0 10px; cursor: pointer; touch-action: manipulation;
}
button:active { background: var(--button-press); }
button:disabled { opacity: 0.55; }
button:focus-visible { outline: 3px solid var(--accent); outline-offset: 2px; }
.press { display: flex; flex-direction: column; align-items: center; justify-content: center; gap: 2px;
  min-height: 64px; font-size: 15px; font-weight: 500; }
.press svg { width: 22px; height: 22px; }
.press.sent { color: var(--good); }
.press.failed { color: var(--bad); }
.all { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; padding: 12px; margin-bottom: 12px; }
.primary { background: var(--accent); color: var(--accent-text); font-weight: 600; }
.primary:active { background: var(--accent); filter: brightness(0.9); }
.row {
  display: flex; align-items: center; gap: 12px; padding: 12px 16px; min-height: 56px;
  border-top: 1px solid var(--line);
}
.row:first-child { border-top: 0; }
.time { font-size: 24px; font-weight: 600; font-variant-numeric: tabular-nums; min-width: 72px; }
.what { flex: 1; min-width: 0; }
.what small { display: block; color: var(--muted); font-size: 14px; }
.remove { min-height: 40px; min-width: 40px; padding: 0; color: var(--bad); background: transparent; font-size: 22px; }
.add { width: 100%; border-radius: 0; background: transparent; color: var(--accent); text-align: left;
  padding: 0 16px; border-top: 1px solid var(--line); min-height: 50px; }
.schedule-title { padding: 14px 16px 4px; font-weight: 600; }
.editor { padding: 12px 16px 16px; border-top: 1px solid var(--line); display: grid; gap: 12px; }
.editor input[type=time] {
  font: inherit; font-size: 24px; font-weight: 600; color: var(--text); background: var(--button);
  border: 0; border-radius: 10px; padding: 8px 12px; min-height: 48px; width: 100%;
}
.segments, .days { display: grid; gap: 6px; }
.segments { grid-template-columns: repeat(auto-fit, minmax(80px, 1fr)); }
.days { grid-template-columns: repeat(7, 1fr); }
.days button, .segments button { min-height: 44px; font-size: 15px; }
.days button { padding: 0; }
[aria-pressed=true] { background: var(--accent); color: var(--accent-text); font-weight: 600; }
.editor-actions { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
.empty { color: var(--muted); padding: 4px 16px 12px; font-size: 15px; }
.event { font-size: 15px; }
.event .when { color: var(--muted); font-variant-numeric: tabular-nums; min-width: 92px; }
.event .error { color: var(--bad); }
#toast {
  position: fixed; left: 50%; bottom: max(24px, env(safe-area-inset-bottom)); transform: translate(-50%, 20px);
  background: var(--text); color: var(--bg); padding: 12px 18px; border-radius: 12px; font-size: 15px;
  max-width: calc(100% - 32px); opacity: 0; transition: opacity .2s, transform .2s; pointer-events: none;
}
#toast.show { opacity: 1; transform: translate(-50%, 0); }
@media (prefers-reduced-motion: reduce) { #toast { transition: none; } }
.sheet-backdrop {
  position: fixed; inset: 0; z-index: 10; display: flex; align-items: flex-end; justify-content: center;
  background: rgba(0, 0, 0, 0.45);
  padding: 16px max(16px, env(safe-area-inset-right)) max(16px, env(safe-area-inset-bottom)) max(16px, env(safe-area-inset-left));
}
.sheet-backdrop[hidden] { display: none; }
.sheet {
  background: var(--card); border-radius: 18px; width: 100%; max-width: 440px; padding: 20px;
  box-shadow: 0 10px 40px rgba(0, 0, 0, 0.3);
}
.sheet h3 { font-size: 20px; line-height: 1.25; margin: 0 0 6px; }
.sheet p { color: var(--muted); font-size: 15px; margin: 0 0 14px; }
.sheet ol { margin: 0 0 18px; padding-left: 22px; display: grid; gap: 10px; }
.sheet svg { width: 20px; height: 20px; vertical-align: -4px; color: var(--accent); }
.sheet button { width: 100%; }
</style>
</head>
<body>
<main>
  <header>
    <h1 data-text="appName">Shutters</h1>
    <div class="status" id="status" data-text="connecting">Connecting…</div>
  </header>

  <h2 data-text="windows">Windows</h2>
  <div class="card all" id="all" hidden>
    <button class="primary" data-all="up" data-text="openAll">Open all</button>
    <button data-all="down" data-text="closeAll">Close all</button>
  </div>
  <div id="rooms"></div>

  <h2 data-text="schedule">Schedule</h2>
  <div id="schedule"></div>

  <h2 data-text="recent">Recent</h2>
  <div class="card" id="history"></div>
</main>
<div id="toast" role="status" aria-live="polite"></div>
<div class="sheet-backdrop" id="install" hidden>
  <div class="sheet" role="dialog" aria-modal="true" aria-labelledby="install-title">
    <h3 id="install-title"></h3>
    <p id="install-why"></p>
    <ol id="install-steps"></ol>
    <button class="primary" id="install-close"></button>
  </div>
</div>

<script>
"use strict";
// Everything the page says, in English and French. The page follows the
// phone's language: French when it is set to French, English otherwise.
const TEXT = {
  en: {
    appName: "Shutters",
    connecting: "Connecting…",
    windows: "Windows",
    openAll: "Open all",
    closeAll: "Close all",
    schedule: "Schedule",
    recent: "Recent",
    buttons: { up: "Open", down: "Close", stop: "Stop" },
    // Display names for the hub's room names. A room missing here shows its
    // hub name with spaces: "guest-room" -> "Guest room".
    rooms: {
      "living-room": "Living room", "dining-room": "Dining room", kitchen: "Kitchen",
      bedroom: "Bedroom", office: "Office", "storage-room": "Storage room",
    },
    days: ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"],
    dayLetters: ["S", "M", "T", "W", "T", "F", "S"],
    everyDay: "Every day",
    weekdays: "Mon–Fri",
    weekend: "Sat, Sun",
    sending: "Sending…",
    allOpened: "All shutters opened",
    allClosed: "All shutters closed",
    notSaved: "Schedule not saved: ",
    time: "Time",
    action: "Action",
    daysLabel: "Days",
    pickTime: "Pick a time",
    pickDay: "Pick at least one day",
    save: "Save",
    cancel: "Cancel",
    remove: (button, time) => `Remove ${button} at ${time}`,
    noTimes: "No times yet",
    addTime: "Add a time",
    sources: { schedule: "Schedule", web: "This page", usb: "USB" },
    nothingSent: "Nothing sent yet",
    hubTime: (time) => `Hub time ${time}`,
    clockNotSet: "Hub clock not set yet, schedule paused",
    cantReach: "Can't reach the hub",
  },
  fr: {
    appName: "Volets",
    connecting: "Connexion…",
    windows: "Fenêtres",
    openAll: "Tout ouvrir",
    closeAll: "Tout fermer",
    schedule: "Horaires",
    recent: "Historique",
    buttons: { up: "Ouvrir", down: "Fermer", stop: "Stop" },
    rooms: {
      "living-room": "Salon", "dining-room": "Salle à manger", kitchen: "Cuisine",
      bedroom: "Chambre", office: "Bureau", "storage-room": "Débarras",
    },
    days: ["Dim", "Lun", "Mar", "Mer", "Jeu", "Ven", "Sam"],
    dayLetters: ["D", "L", "M", "M", "J", "V", "S"],
    everyDay: "Tous les jours",
    weekdays: "Lun–Ven",
    weekend: "Sam, Dim",
    sending: "Envoi…",
    allOpened: "Tous les volets sont ouverts",
    allClosed: "Tous les volets sont fermés",
    notSaved: "Horaire non enregistré : ",
    time: "Heure",
    action: "Action",
    daysLabel: "Jours",
    pickTime: "Choisissez une heure",
    pickDay: "Choisissez au moins un jour",
    save: "Enregistrer",
    cancel: "Annuler",
    remove: (button, time) => `Supprimer ${button} à ${time}`,
    noTimes: "Aucun horaire",
    addTime: "Ajouter un horaire",
    sources: { schedule: "Horaire", web: "Cette page", usb: "USB" },
    nothingSent: "Aucune commande pour l'instant",
    hubTime: (time) => `Heure du hub : ${time}`,
    clockNotSet: "Horloge du hub pas encore réglée, horaires en pause",
    cantReach: "Hub injoignable",
  },
};
const LANG = (navigator.language || "").toLowerCase().startsWith("fr") ? "fr" : "en";
const T = TEXT[LANG];
const HUB_DAYS = TEXT.en.days;  // the hub writes times as "Tue 11:50"
const WEEK = [1, 2, 3, 4, 5, 6, 0];  // Monday first
const WEEKDAYS = 0b0111110, WEEKEND = 0b1000001, EVERY_DAY = 0b1111111;
const ORDER = ["up", "stop", "down"];
// Rooms are listed in this order; rooms not in it come after, by name.
const ROOM_ORDER = ["living-room", "dining-room", "kitchen", "bedroom", "office", "storage-room"];
const ICONS = {
  up: '<path d="M12 5l-7 8h4.5v6h5v-6H19z" fill="currentColor"/>',
  down: '<path d="M12 19l7-8h-4.5V5h-5v6H5z" fill="currentColor"/>',
  stop: '<rect x="6" y="6" width="12" height="12" rx="2.5" fill="currentColor"/>',
};

let state = null;
let editing = null;  // room whose "add a time" form is open
let busy = false;    // a button is being sent; the radio does one at a time

const $ = (id) => document.getElementById(id);
const label = (button) => T.buttons[button] || button.charAt(0).toUpperCase() + button.slice(1);
const title = (room) => T.rooms[room] || room.charAt(0).toUpperCase() + room.slice(1).replaceAll("-", " ");
// "Tue 11:50" from the hub -> "Mar 11:50" in French.
const hubWhen = (text) => text.replace(/^[A-Z][a-z]{2}\b/, (day) => T.days[HUB_DAYS.indexOf(day)] || day);
const clock = (minute) => String(Math.floor(minute / 60)).padStart(2, "0") + ":" + String(minute % 60).padStart(2, "0");

function el(tag, props = {}, ...children) {
  const node = document.createElement(tag);
  for (const [key, value] of Object.entries(props)) {
    if (key === "class") node.className = value;
    else if (key.startsWith("on")) node.addEventListener(key.slice(2), value);
    else if (key in node) node[key] = value;
    else node.setAttribute(key, value);
  }
  node.append(...children.filter((child) => child !== null && child !== undefined));
  return node;
}

function icon(button) {
  if (!ICONS[button]) return null;
  const span = el("span");
  span.innerHTML = '<svg viewBox="0 0 24 24" aria-hidden="true">' + ICONS[button] + "</svg>";
  return span.firstChild;
}

function daysText(days) {
  if (days === EVERY_DAY) return T.everyDay;
  if (days === WEEKDAYS) return T.weekdays;
  if (days === WEEKEND) return T.weekend;
  return WEEK.filter((day) => days & (1 << day)).map((day) => T.days[day]).join(", ");
}

function toast(message) {
  const node = $("toast");
  node.textContent = message;
  node.classList.add("show");
  clearTimeout(toast.timer);
  toast.timer = setTimeout(() => node.classList.remove("show"), 3500);
}

function rooms() {
  const byRoom = new Map();
  for (const [room, button] of state.buttons) {
    if (!byRoom.has(room)) byRoom.set(room, []);
    byRoom.get(room).push(button);
  }
  for (const buttons of byRoom.values()) {
    buttons.sort((a, b) => (ORDER.indexOf(a) + 1 || 99) - (ORDER.indexOf(b) + 1 || 99) || a.localeCompare(b));
  }
  const rank = (room) => ROOM_ORDER.indexOf(room) + 1 || 99;
  return new Map([...byRoom].sort(([a], [b]) => rank(a) - rank(b) || a.localeCompare(b)));
}

async function api(path, body, contentType) {
  const response = await fetch(path, body === undefined ? {} : {
    method: "POST", body, headers: { "Content-Type": contentType },
  });
  const data = await response.json().catch(() => ({ error: "the hub sent an unexpected reply" }));
  if (!response.ok) throw new Error(data.error || "request failed");
  return data;
}

async function press(room, button, node) {
  if (busy) return false;
  busy = true;
  document.querySelectorAll("[data-press], [data-all]").forEach((b) => (b.disabled = true));
  let ok = false;
  try {
    show(await api("/api/replay", new URLSearchParams({ room, button }), "application/x-www-form-urlencoded"));
    ok = true;
  } catch (error) {
    toast(`${title(room)} · ${label(button)}: ${error.message}`);
  }
  busy = false;
  document.querySelectorAll("[data-press], [data-all]").forEach((b) => (b.disabled = false));
  const target = node && document.querySelector(`[data-press="${room} ${button}"]`);
  if (target) {
    target.classList.add(ok ? "sent" : "failed");
    setTimeout(() => target.classList.remove("sent", "failed"), 1500);
  }
  return ok;
}

async function pressAll(button, node) {
  node.textContent = T.sending;
  let failed = 0;
  for (const [room, buttons] of rooms()) {
    if (buttons.includes(button) && !(await press(room, button))) failed++;
  }
  node.textContent = button === "up" ? T.openAll : T.closeAll;
  if (!failed) toast(button === "up" ? T.allOpened : T.allClosed);
}

async function saveSchedule(entries) {
  const text = entries
    .map((e) => `${e.room} ${e.button} ${clock(e.minute)} ${e.days}`)
    .join("\n");
  try {
    show(await api("/api/schedule", text, "text/plain"));
    return true;
  } catch (error) {
    toast(T.notSaved + error.message);
    return false;
  }
}

function renderRooms(byRoom) {
  const list = [];
  for (const [room, buttons] of byRoom) {
    const main = buttons.filter((b) => ORDER.includes(b));
    const extra = buttons.filter((b) => !ORDER.includes(b));
    const makeButton = (button) => el("button", {
      class: "press", "data-press": `${room} ${button}`, disabled: busy,
      "aria-label": `${label(button)} ${title(room)}`,
      onclick: (event) => press(room, button, event.currentTarget),
    }, icon(button), el("span", {}, label(button)));
    list.push(el("section", { class: "card room" },
      el("div", { class: "room-name" }, title(room)),
      el("div", { class: "controls" }, ...main.map(makeButton)),
      extra.length ? el("div", { class: "controls extra" }, ...extra.map(makeButton)) : null));
  }
  $("rooms").replaceChildren(...list);
  $("all").hidden = byRoom.size < 2;
}

function renderEditor(room, buttons) {
  const draft = { minute: 8 * 60 + 30, button: buttons.includes("up") ? "up" : buttons[0], days: WEEKDAYS };
  const time = el("input", { type: "time", value: clock(draft.minute), required: true, "aria-label": T.time });
  const segments = el("div", { class: "segments", role: "group", "aria-label": T.action });
  const days = el("div", { class: "days", role: "group", "aria-label": T.daysLabel });
  const drawSegments = () => segments.replaceChildren(...buttons.map((button) => el("button", {
    type: "button", "aria-pressed": String(draft.button === button),
    onclick: () => { draft.button = button; drawSegments(); },
  }, label(button))));
  const drawDays = () => days.replaceChildren(...WEEK.map((day) => el("button", {
    type: "button", "aria-pressed": String(Boolean(draft.days & (1 << day))), "aria-label": T.days[day],
    onclick: () => { draft.days ^= 1 << day; drawDays(); },
  }, T.dayLetters[day])));
  drawSegments();
  drawDays();
  const save = el("button", { class: "primary", type: "button", onclick: async () => {
    const [hour, minute] = time.value.split(":").map(Number);
    if (Number.isNaN(hour) || Number.isNaN(minute)) return toast(T.pickTime);
    if (!draft.days) return toast(T.pickDay);
    save.disabled = true;
    const entries = state.schedule.concat({ room, button: draft.button, minute: hour * 60 + minute, days: draft.days });
    if (await saveSchedule(entries)) { editing = null; render(true); }
    save.disabled = false;
  } }, T.save);
  const cancel = el("button", { type: "button", onclick: () => { editing = null; render(true); } }, T.cancel);
  return el("div", { class: "editor" }, time, segments, days, el("div", { class: "editor-actions" }, cancel, save));
}

function renderSchedule(byRoom) {
  const cards = [];
  for (const [room, buttons] of byRoom) {
    const entries = state.schedule
      .map((entry, index) => ({ ...entry, index }))
      .filter((entry) => entry.room === room)
      .sort((a, b) => a.minute - b.minute);
    const rows = entries.map((entry) => el("div", { class: "row" },
      el("div", { class: "time" }, clock(entry.minute)),
      el("div", { class: "what" }, label(entry.button), el("small", {}, daysText(entry.days))),
      el("button", {
        class: "remove", "aria-label": T.remove(label(entry.button), clock(entry.minute)),
        onclick: async () => {
          if (await saveSchedule(state.schedule.filter((_, i) => i !== entry.index))) render(true);
        },
      }, "−")));
    cards.push(el("section", { class: "card" },
      el("div", { class: "schedule-title" }, title(room)),
      rows.length ? el("div", {}, ...rows) : el("div", { class: "empty" }, T.noTimes),
      editing === room
        ? renderEditor(room, buttons)
        : el("button", { class: "add", onclick: () => { editing = room; render(true); } }, T.addTime)));
  }
  $("schedule").replaceChildren(...cards);
}

function renderHistory() {
  const rows = state.history.map((event) => el("div", { class: "row event" },
    el("span", { class: "when" }, event.when ? hubWhen(event.when) : "—"),
    el("span", { class: "what" },
      `${title(event.room)} · ${label(event.button)}`,
      el("small", { class: event.error ? "error" : "" },
        (T.sources[event.source] || T.sources.usb) + (event.error ? " · " + event.error : "")))));
  $("history").replaceChildren(...(rows.length ? rows : [el("div", { class: "empty", style: "padding-top:12px" }, T.nothingSent)]));
}

// The schedule is redrawn by the background refresh only when no form is
// open, so a half-filled "Add a time" isn't wiped. force redraws it anyway.
function render(force = false) {
  if (!state) return;
  const byRoom = rooms();
  renderRooms(byRoom);
  if (force || editing === null) renderSchedule(byRoom);
  renderHistory();
}

function show(next) {
  state = next;
  const status = $("status");
  status.classList.remove("offline");
  status.textContent = state.time ? T.hubTime(hubWhen(state.time)) : T.clockNotSet;
  render();
}

async function refresh() {
  try {
    show(await api("/api/state"));
  } catch {
    $("status").textContent = T.cantReach;
    $("status").classList.add("offline");
  }
}

// "Add to Home Screen" popup, shown on a phone when the page was opened in
// the browser instead of from its Home Screen icon. Closing it hides it for a
// day on that phone.
const SHARE_ICON = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3l-4 4h3v8h2V7h3z' +
  'M6 10h3v2H7v8h10v-8h-2v-2h3a1 1 0 0 1 1 1v10a1 1 0 0 1-1 1H6a1 1 0 0 1-1-1V11a1 1 0 0 1 1-1z" fill="currentColor"/></svg>';
const INSTALL_TEXT = {
  en: {
    title: "Add this page to your Home Screen",
    why: "It will then open like an app, full screen, with one tap.",
    openInSafari: "Open this page in <b>Safari</b>: type <b>hub.local</b> in its address bar.",
    ios: [
      `Tap the Share button ${SHARE_ICON} in Safari. If you don't see it, tap <b>···</b> first.`,
      "Scroll down and tap <b>Add to Home Screen</b>.",
      "Tap <b>Add</b>.",
    ],
    android: [
      "Tap the menu <b>⋮</b> at the top right.",
      "Tap <b>Add to Home screen</b> (or <b>Install app</b>).",
      "Tap <b>Add</b>.",
    ],
    close: "Close",
  },
  fr: {
    title: "Ajoutez cette page à l'écran d'accueil",
    why: "Elle s'ouvrira ensuite comme une app, en plein écran, d'un seul geste.",
    openInSafari: "Ouvrez cette page dans <b>Safari</b> : tapez <b>hub.local</b> dans la barre d'adresse.",
    ios: [
      `Touchez le bouton Partager ${SHARE_ICON} dans Safari. S'il n'apparaît pas, touchez d'abord <b>···</b>.`,
      "Faites défiler et touchez <b>Sur l'écran d'accueil</b>.",
      "Touchez <b>Ajouter</b>.",
    ],
    android: [
      "Touchez le menu <b>⋮</b> en haut à droite.",
      "Touchez <b>Ajouter à l'écran d'accueil</b> (ou <b>Installer l'application</b>).",
      "Touchez <b>Ajouter</b>.",
    ],
    close: "Fermer",
  },
};
const INSTALL_HIDDEN_KEY = "installHiddenUntil";

function showInstallHelp() {
  const standalone = navigator.standalone === true || matchMedia("(display-mode: standalone)").matches;
  const ios = /iPhone|iPad|iPod/.test(navigator.userAgent) ||
    (navigator.platform === "MacIntel" && navigator.maxTouchPoints > 1);
  const android = /Android/.test(navigator.userAgent);
  if (standalone || !(ios || android)) return;
  try {
    if (Date.now() < Number(localStorage.getItem(INSTALL_HIDDEN_KEY))) return;
  } catch {}

  const text = INSTALL_TEXT[LANG];
  const sheet = $("install");
  $("install-title").textContent = text.title;
  $("install-why").textContent = text.why;
  // Other iPhone browsers (Chrome, Firefox, Edge, or the browser built into
  // apps like WhatsApp) name themselves in the user agent or leave out "Safari".
  const safari = /Safari\//.test(navigator.userAgent) && !/CriOS|FxiOS|EdgiOS|OPiOS|GSA\//.test(navigator.userAgent);
  const steps = ios ? (safari ? text.ios : [text.openInSafari, ...text.ios]) : text.android;
  $("install-steps").innerHTML = steps.map((step) => `<li>${step}</li>`).join("");
  const closeButton = $("install-close");
  closeButton.textContent = text.close;

  const close = () => {
    sheet.hidden = true;
    document.removeEventListener("keydown", onKey);
    try { localStorage.setItem(INSTALL_HIDDEN_KEY, String(Date.now() + 24 * 60 * 60 * 1000)); } catch {}
  };
  const onKey = (event) => { if (event.key === "Escape") close(); };
  closeButton.addEventListener("click", close);
  sheet.addEventListener("click", (event) => { if (event.target === sheet) close(); });
  document.addEventListener("keydown", onKey);
  sheet.hidden = false;
}

// The fixed text in the HTML, and the name under the Home Screen icon.
document.documentElement.lang = LANG;
document.title = T.appName;
$("app-title").content = T.appName;
document.querySelectorAll("[data-text]").forEach((node) => (node.textContent = T[node.dataset.text]));

showInstallHelp();
document.querySelectorAll("[data-all]").forEach((node) =>
  node.addEventListener("click", () => pressAll(node.dataset.all, node)));
document.addEventListener("visibilitychange", () => { if (!document.hidden) refresh(); });
setInterval(() => { if (!document.hidden && !busy) refresh(); }, 20000);
refresh();
</script>
</body>
</html>
)page";
