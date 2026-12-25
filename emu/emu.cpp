// Browser-Demo: bindet Bahnrechnung und Zeichencode der Firmware unverändert an JavaScript an.
// Gebaut von tools/build_demo.py.
#include "../sat_tracker/fleet.h"
#include "../sat_tracker/presets.h"
#include "../sat_tracker/view.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))
extern "C" __attribute__((import_module("env"), import_name("utcOffset"))) int jsUtcOffset(double t);

static Fleet    fleet;
static View     view;
static uint16_t frame[View::W * View::H];
static uint32_t rgba[View::W * View::H];

EXPORT(begin) void begin_() {
  view.utcOffset = [](double t) { return jsUtcOffset(t); };
  fleet.loadPresets();
}
EXPORT(site) void site_(double lat, double lon, double alt) {
  Site s;
  s.lat = lat, s.lon = lon, s.alt = alt;
  fleet.setSite(s);
}
EXPORT(filter) void filter_(double minEl, int onlyVisible) {
  PassFilter f;
  f.minEl = float(minEl), f.onlyVisible = onlyVisible;
  fleet.setFilter(f);
}
EXPORT(lang) void lang_(int l) { view.lang = Lang(l); }
EXPORT(screen) void screen_() { view.screen = Screen((view.screen + 1) % SCREEN_COUNT); }
EXPORT(count) int count_() { return fleet.count(); }
EXPORT(name) const char* name_(int i) { return fleet.entry(i).name; }
EXPORT(select) void select_(int i) { fleet.select(i); }
EXPORT(next) void next_() { fleet.next(); }
EXPORT(automatic) void automatic_(int on) { fleet.setAutomatic(on); }
EXPORT(current) int current_() { return fleet.automatic() ? -1 : fleet.current(); }
EXPORT(start) double start_() { return SAMPLE_START; }
EXPORT(work) void work_(double now, int budget) { fleet.work(now, budget); }
EXPORT(nextStart) double nextStart_(double t, int visible) { return fleet.nextStart(t, visible); }

EXPORT(frame) const uint32_t* frame_(double ms) {
  view.render(fleet.view(), uint32_t(ms), frame);
  for (int i = 0; i < View::W * View::H; i++) {
    const uint32_t r = frame[i] >> 11, g = frame[i] >> 5 & 63, b = frame[i] & 31;
    rgba[i] = 0xFF000000u | (b << 3 | b >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2);
  }
  return rgba;
}
