// Prüft Tracker und Ansichten: Ablauf eines Überflugs, Zeitsprünge, Texte passen, kein Schreiben neben das Bild.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <memory>
#include "../sat_tracker/font.h"
#include "../sat_tracker/fleet.h"
#include "../sat_tracker/view.h"

static int failed = 0;
#define CHECK(c, ...) do { if (!(c)) { failed++; printf("FEHLER %s:%d  ", __FILE__, __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static const double RISE = 1798263456;    // sichtbarer Überflug über Berlin am 26.12.2026
static View view;
static Fleet fleet;
// Genau so groß wie das Bild: Der Adress-Sanitizer meldet jeden Schreibzugriff daneben
static std::unique_ptr<uint16_t[]> px(new uint16_t[View::W * View::H]);

static Snapshot at(double t) {
  int n = 0;
  while (n < Fleet::MAX || ((fleet.searching() || fleet.planning()) && n < 50000)) { fleet.work(t, 50); n++; }
  CHECK(n < 50000, "Suche endet nicht");
  return fleet.view();
}
static void draw(const Snapshot& s, unsigned ms = 0) {
  Overview o;
  fleet.overview(o);
  for (int sc = 0; sc < SCREEN_COUNT; sc++)
    for (int l = 0; l < 2; l++) {
      view.screen = Screen(sc);
      view.lang = Lang(l);
      view.render(s, o, ms, px.get());
    }
}

int main() {
  Site berlin;
  berlin.lat = 52.52, berlin.lon = 13.405, berlin.alt = 40;
  draw(fleet.view());                     // ganz ohne Satelliten
  fleet.loadPresets();
  fleet.setSite(berlin);
  view.utcOffset = [](double) { return 3600; };

  // Vor, während und nach dem Überflug
  Snapshot s = at(RISE - 1500);
  CHECK(s.state == PassFinder::Found && fabs(s.pass.rise - RISE) < 2, "Beginn %.0f", s.pass.rise - RISE);
  CHECK(s.pass.sight == Sight::Visible && !view.warning(s) && fabs(view.countdown(s) - 1500) < 2, "Countdown");
  draw(s);
  s = at(s.pass.visFrom - 100);
  CHECK(view.warning(s) && fabs(view.countdown(s) - 100) < 1, "Vorwarnung");
  draw(s, 0);
  draw(s, 700);
  s = at(RISE + 330);
  CHECK(s.look.el > 30 && s.look.sunlit && !view.warning(s) && fabs(s.pass.rise - RISE) < 2, "laeuft");
  draw(s, 1500);
  s = at(s.pass.set + 5);
  CHECK(s.pass.rise > RISE + 3600, "danach folgt der naechste");
  CHECK(at(RISE - 90000).pass.rise < RISE - 80000, "Uhr zurueckgestellt");

  // Ein ganzer Tag in Schritten, alle Zustände zeichnen
  for (double t = RISE - 86400; t < RISE; t += 397) draw(at(t), unsigned(t) % 100000);

  // Kein Überflug: vom Südpol aus steigt die ISS nie über den Horizont
  Site pole;
  pole.lat = -90;
  fleet.setSite(pole);
  CHECK(at(RISE).state == PassFinder::None, "Suedpol");
  draw(fleet.view());

  // Alter der Bahndaten, lange Namen, jeder Satellit
  fleet.setSite(berlin);
  for (int i = 0; i < fleet.count(); i++) { fleet.select(i); draw(at(RISE)); }
  s = at(RISE);
  s.sample = false;
  s.epoch = s.now - 86400 * 2.5;
  CHECK(View::ageDays(s) == 2, "Alter");
  strcpy(s.name, "WWWWWWWWWWWWWWWWWWWWWWWW");
  s.epoch = s.now - 86400 * 400;
  s.automatic = true;
  draw(s);
  s.epoch = s.now + 5000;
  CHECK(View::ageDays(s) == 0, "Daten aus der Zukunft");

  // WLAN-Info: alle Zustände, auch mit sehr langen Namen; alle Farbschemata
  NetInfo n;
  for (int i = 0; i < 4; i++) {
    n.online = i & 1, n.ap = i & 2;
    memset(n.ssid, 'W', 32), memset(n.apPass, 'W', 63), strcpy(n.host, "satellite-tracker.local"), strcpy(n.ip, "192.168.178.142"), strcpy(n.apName, "Satelliten-Tracker");
    view.renderInfo(s, n, px.get());
  }
  for (int t = 0; t < THEME_COUNT; t++) { view.theme = uint8_t(t); draw(at(RISE + 300)); }
  view.red = true;
  draw(at(RISE + 300));
  view.renderInfo(s, n, px.get());
  bool onlyRed = true;                    // Rotlicht darf kein grünes oder blaues Licht enthalten
  for (int i = 0; i < View::W * View::H; i++) onlyRed &= !(px[i] & 0x07FF);
  CHECK(onlyRed, "Rotlicht ist nicht rein rot");
  view.red = false;
  view.miles = true;
  draw(at(RISE));

  // Texte müssen auf den Bildschirm passen
  for (int l = 0; l < 2; l++) {
    for (Text t : {T_BELOW, T_TOO_BRIGHT, T_IN_SHADOW, T_TOO_LOW, T_FAINT, T_SEARCHING, T_NO_PASS, T_NONE_VISIBLE, T_NO_DATA})
      CHECK(Canvas::width(FONT_SMALL, TEXTS[t][l]) <= 136, "zu lang: %s", TEXTS[t][l]);
    CHECK(Canvas::width(FONT_SMALL, TEXTS[T_VISIBLE][l]) <= 117, "zu lang: %s", TEXTS[T_VISIBLE][l]);
    for (Text t : {T_NEXT_PASS, T_SETS_IN, T_VISIBLE_IN})
      CHECK(Canvas::width(FONT_LABEL, TEXTS[t][l]) <= 136, "zu lang: %s", TEXTS[t][l]);
    CHECK(Canvas::width(FONT_LABEL, TEXTS[T_DISTANCE][l]) <= 69, "zu lang: %s", TEXTS[T_DISTANCE][l]);
    CHECK(Canvas::width(FONT_LABEL, TEXTS[T_SAMPLE][l]) <= 42, "zu lang: %s", TEXTS[T_SAMPLE][l]);
    for (Text t : {T_NOT_BRIGHT, T_NOT_SHADOW, T_NOT_LOW, T_NOT_FAINT})
      CHECK(Canvas::width(FONT_SMALL, TEXTS[t][l]) <= 200, "zu lang: %s", TEXTS[t][l]);
  }
  for (int l = 0; l < 2; l++)
    for (Text t : {T_HINT_SETUP, T_HINT_BACK}) CHECK(Canvas::width(FONT_SMALL, TEXTS[t][l]) <= 300, "zu lang: %s", TEXTS[t][l]);
  CHECK(Canvas::width(FONT_VALUE, "12.345") <= 69, "Entfernung");
  CHECK(Canvas::width(FONT_BIG, "23:59:59") <= 300, "Countdown");
  for (int l = 0; l < 2; l++) CHECK(Canvas::width(FONT_LABEL, TEXTS[T_PASSES][l]) + Canvas::width(FONT_LABEL, TEXTS[T_SAMPLE][l]) < 200, "Kopfzeile der Liste");
  puts(failed ? "FEHLGESCHLAGEN" : "Tracker und Ansichten in Ordnung");
  return failed != 0;
}
