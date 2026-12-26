// Ansichten für das Display: Himmelsradar, nächster Überflug, Weltkarte und Liste, 320x170 Pixel in RGB565.
// Kennt weder WLAN noch Arduino, läuft unverändert auf dem Board, im PC-Test und im Browser.
#pragma once
#include "gfx.h"
#include "fleet.h"
#include "settings.h"
#include "texts.h"
#include "tracker.h"

enum Screen : uint8_t { SCREEN_RADAR, SCREEN_PASS, SCREEN_MAP, SCREEN_LIST, SCREEN_COUNT };

struct Palette { uint16_t bg, panel, disc, grid, rim, text, dim, green, yellow, blue, red, seaDay, landDay, seaNight, landNight; };

struct NetInfo {                          // für die WLAN-Info auf dem Display
  bool online = false, ap = false;
  char ssid[33] = "", ip[16] = "", host[48] = "", apName[33] = "", apPass[64] = "";
};

class View {
public:
  static constexpr int W = 320, H = 170;

  Screen screen = SCREEN_RADAR;
  Lang   lang = DE;
  uint8_t theme = THEME_DARK;
  bool   red = false;                     // Rotlicht für draußen
  bool   miles = false;
  int    warnSeconds = 300;               // so lange vor einem sichtbaren Überflug blinken, 0 = nie
  static constexpr int OLD_DAYS = 7, STALE_DAYS = 21;   // Bahndaten: ab hier warnen, ab hier unbrauchbar
  int    (*utcOffset)(double t) = nullptr;   // Sekunden Ortszeit minus UTC zum Zeitpunkt t

  // ms: fortlaufende Zeit für die Animation, unabhängig von der Uhrzeit
  void render(const Snapshot& s, const Overview& o, uint32_t ms, uint16_t* px);
  void renderInfo(const Snapshot& s, const NetInfo& n, uint16_t* px);
  bool warning(const Snapshot& s) const;  // sichtbarer Überflug steht kurz bevor
  double countdown(const Snapshot& s) const;   // Sekunden bis zum nächsten Ereignis, nur bei state == Found
  static int ageDays(const Snapshot& s);       // Alter der Bahndaten in ganzen Tagen

private:
  void radar(Canvas& c, const Snapshot& s, uint32_t ms);
  void pick(const Snapshot& s);           // Farbschema wählen
  uint16_t ageColor(const Snapshot& s) const;
  void details(Canvas& c, const Snapshot& s, uint32_t ms);
  void pass(Canvas& c, const Snapshot& s, uint32_t ms);
  void map(Canvas& c, const Snapshot& s, const Overview& o, uint32_t ms);
  void land(const Snapshot& s, uint16_t* px);    // Kartenhintergrund mit Tag und Nacht
  void list(Canvas& c, const Snapshot& s, const Overview& o);
  const char* none(const Snapshot& s) const;       // warum kein Überflug dasteht
  const Palette* pal = nullptr;
  const char* tr(Text t) const { return TEXTS[t][lang]; }
  double local(double t) const { return t + (utcOffset ? utcOffset(t) : 0); }
  void clock(char* out, double t, bool seconds) const;
  void compass(char* out, float az) const;
};
