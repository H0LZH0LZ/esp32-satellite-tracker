// Bilder aus dem echten Zeichencode, für tools/make_preview.py.
// Eingabe je Zeile: Zeit Animation(ms) Ansicht Sprache Satellit(-1 = Auto-Modus); Ausgabe: Bilder als RGB565 hintereinander.
#include <cstdio>
#include "../sat_tracker/fleet.h"
#include "../sat_tracker/view.h"

int main() {
  static uint16_t px[View::W * View::H];
  static Fleet fleet;
  static View view;
  Site berlin;
  berlin.lat = 52.52, berlin.lon = 13.405, berlin.alt = 40;
  fleet.loadPresets();
  fleet.setSite(berlin);
  view.utcOffset = [](double) { return 3600; };      // im Dezember gilt Winterzeit
  double t;
  unsigned ms;
  int screen, lang, sat;
  while (scanf("%lf %u %d %d %d", &t, &ms, &screen, &lang, &sat) == 5) {
    if (sat < 0) fleet.setAutomatic(true); else fleet.select(sat);
    for (int i = 0; i < Fleet::MAX || fleet.searching() || fleet.planning(); i++) fleet.work(t, 100000);   // jeder kommt mindestens einmal dran
    view.screen = Screen(screen);
    view.lang = Lang(lang);
    static Overview o;
    fleet.overview(o);
    view.render(fleet.view(), o, ms, px);
    fwrite(px, 2, View::W * View::H, stdout);
  }
}
