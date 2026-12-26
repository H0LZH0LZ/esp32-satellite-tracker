// Browser-Demo: bindet Bahnrechnung, Zeichencode, Einstellungen und Schnittstelle der Firmware unverändert
// an JavaScript an. Gebaut von tools/build_pages.py, benutzt in web/demo.js.
#include <stdio.h>
#include <string.h>
#include "../sat_tracker/api.h"
#include "../sat_tracker/fleet.h"
#include "../sat_tracker/presets.h"
#include "../sat_tracker/settings.h"
#include "../sat_tracker/view.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))
extern "C" __attribute__((import_module("env"), import_name("utcOffset"))) int jsUtcOffset(double t);

static Fleet    fleet;
static View     view;
static Settings settings;
static NetInfo  net;
static bool     info = false;
static uint16_t frame[View::W * View::H];
static uint32_t rgba[View::W * View::H];
static char     in[3][256], out[8192];    // Texte hin und zurück, UTF-8 mit Nullbyte

static void apply() {
  static Settings used;
  static bool first = true;
  if (first || used.lat != settings.lat || used.lon != settings.lon || used.alt != settings.alt) {
    Site s;
    s.lat = settings.lat, s.lon = settings.lon, s.alt = settings.alt;
    fleet.setSite(s);
  }
  if (first || used.minEl != settings.minEl || used.onlyVisible != settings.onlyVisible) {
    PassFilter f;
    f.minEl = float(settings.minEl), f.onlyVisible = settings.onlyVisible;
    fleet.setFilter(f);
  }
  view.lang = Lang(settings.lang);
  view.theme = settings.theme;
  view.red = settings.red;
  view.miles = settings.miles;
  view.warnSeconds = settings.warn * 60;
  used = settings;
  first = false;
}

EXPORT(input) char* input_(int i) { return in[i]; }
EXPORT(begin) void begin_() {
  view.utcOffset = [](double t) { return jsUtcOffset(t); };
  fleet.loadPresets();
  net.online = true;
  strcpy(net.ssid, "FRITZ!Box Demo");
  strcpy(net.ip, "192.168.178.42");
  strcpy(net.host, "satellite-tracker.local");
  strcpy(net.apName, "Satelliten-Tracker");
  apply();
}
EXPORT(set) int set_() { const bool ok = settings.set(in[0], in[1]); apply(); return ok; }
EXPORT(config) const char* config_() { settings.json(out, sizeof out); return out; }
EXPORT(sats) const char* sats_(double now) { api::fleetJson(fleet, nullptr, now, out, sizeof out); return out; }
EXPORT(command) const char* command_() { return api::command(fleet, in[0], in[1], in[2]); }
EXPORT(reset) void reset_(int what) {
  if (what) { fleet.restorePresets(); return; }
  const uint8_t lang = settings.lang;
  settings = Settings();
  settings.lang = lang;
  apply();
}
EXPORT(key) void key_(int k) {            // Reihenfolge wie KEYS in web.h
  if (k == 0) { if (info) info = false; else fleet.next(); }
  if (k == 1) { info = true; net.ap = true; }
  if (k == 2) { if (info) info = false; else view.screen = Screen((view.screen + 1) % SCREEN_COUNT); }
  if (k == 3) fleet.setAutomatic(!fleet.automatic());
  if (k == 4) { settings.red = !settings.red; apply(); }
}
EXPORT(start) double start_() { return SAMPLE_START; }
EXPORT(work) void work_(double now, int budget) { fleet.work(now, budget); }
EXPORT(nextStart) double nextStart_(double t, int visible) { return fleet.nextStart(t, visible); }

EXPORT(frame) const uint32_t* frame_(double ms) {
  if (info) view.renderInfo(fleet.view(), net, frame);
  else {
    static Overview o;
    fleet.overview(o);
    view.render(fleet.view(), o, uint32_t(ms), frame);
  }
  for (int i = 0; i < View::W * View::H; i++) {
    const uint32_t r = frame[i] >> 11, g = frame[i] >> 5 & 63, b = frame[i] & 31;
    rgba[i] = 0xFF000000u | (b << 3 | b >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2);
  }
  return rgba;
}
// Dasselbe Bild so, wie es das Gerät verschickt
static uint8_t packed[View::W * View::H * 3];
EXPORT(pack) const uint8_t* pack_() { return packed; }
EXPORT(packSize) int packSize_() { return int(api::packFrame(frame, View::W * View::H, packed)); }
