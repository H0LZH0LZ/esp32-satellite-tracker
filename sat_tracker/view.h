// Ansichten für das Display: Himmelsradar und nächster Überflug, 320x170 Pixel in RGB565.
// Kennt weder WLAN noch Arduino, läuft unverändert auf dem Board, im PC-Test und im Browser.
#pragma once
#include "gfx.h"
#include "texts.h"
#include "tracker.h"

enum Screen : uint8_t { SCREEN_RADAR, SCREEN_PASS, SCREEN_COUNT };

class View {
public:
  static constexpr int W = 320, H = 170;

  Screen screen = SCREEN_RADAR;
  Lang   lang = DE;
  int    warnSeconds = 300;               // so lange vor einem sichtbaren Überflug blinken, 0 = nie
  int    (*utcOffset)(double t) = nullptr;   // Sekunden Ortszeit minus UTC zum Zeitpunkt t

  // ms: fortlaufende Zeit für die Animation, unabhängig von der Uhrzeit
  void render(const Snapshot& s, uint32_t ms, uint16_t* px);
  bool warning(const Snapshot& s) const;  // sichtbarer Überflug steht kurz bevor
  double countdown(const Snapshot& s) const;   // Sekunden bis zum nächsten Ereignis, nur bei state == Found

private:
  void radar(Canvas& c, const Snapshot& s, uint32_t ms);
  void details(Canvas& c, const Snapshot& s, uint32_t ms);
  void pass(Canvas& c, const Snapshot& s, uint32_t ms);
  const char* tr(Text t) const { return TEXTS[t][lang]; }
  double local(double t) const { return t + (utcOffset ? utcOffset(t) : 0); }
  void clock(char* out, double t, bool seconds) const;
  void compass(char* out, float az) const;
};
