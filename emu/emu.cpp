// Browser-Demo: bindet Bahnrechnung und Zeichencode der Firmware unverändert an JavaScript an.
// Gebaut von tools/build_demo.py.
#include "../sat_tracker/sample.h"
#include "../sat_tracker/view.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))
extern "C" __attribute__((import_module("env"), import_name("utcOffset"))) int jsUtcOffset(double t);

static Tracker  tracker;
static View     view;
static uint16_t frame[View::W * View::H];
static uint32_t rgba[View::W * View::H];

EXPORT(begin) int begin_() {
  view.utcOffset = [](double t) { return jsUtcOffset(t); };
  return tracker.load(SAMPLE_NAME, SAMPLE_LINE1, SAMPLE_LINE2, true);
}
EXPORT(site) void site_(double lat, double lon, double alt) {
  Site s;
  s.lat = lat, s.lon = lon, s.alt = alt;
  tracker.setSite(s);
}
EXPORT(lang) void lang_(int l) { view.lang = Lang(l); }
EXPORT(screen) void screen_(int s) { view.screen = Screen(s % SCREEN_COUNT); }
EXPORT(start) double start_() { return SAMPLE_START; }
EXPORT(epoch) double epoch_() { return tracker.snapshot().epoch; }
EXPORT(work) void work_(double now, int budget) { tracker.work(now, budget); }

// Für die Knöpfe neben dem Display: 0 Zustand der Suche (PassFinder::State), sonst Angaben zum Überflug
EXPORT(info) double info_(int what) {
  const Snapshot& s = tracker.snapshot();
  switch (what) {
    case 0:  return s.state;
    case 1:  return s.pass.rise;
    case 2:  return s.pass.set;
    case 3:  return s.pass.sight == Sight::Visible;
    case 4:  return s.pass.visFrom;
    default: return 0;
  }
}

EXPORT(frame) const uint32_t* frame_(double ms) {
  view.render(tracker.snapshot(), uint32_t(ms), frame);
  for (int i = 0; i < View::W * View::H; i++) {
    const uint32_t r = frame[i] >> 11, g = frame[i] >> 5 & 63, b = frame[i] & 31;
    rgba[i] = 0xFF000000u | (b << 3 | b >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2);
  }
  return rgba;
}
