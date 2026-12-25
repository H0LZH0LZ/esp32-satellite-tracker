// Bilder aus dem echten Zeichencode, für tools/make_preview.py.
// Eingabe je Zeile: Zeit Animation(ms) Ansicht Sprache; Ausgabe: Bilder als RGB565 hintereinander.
// Mit "passes" als Argument stattdessen die nächsten Überflüge mit Zeiten und Sichtbarkeit.
#include <cstdio>
#include <cstring>
#include "../sat_tracker/sample.h"
#include "../sat_tracker/view.h"

int main(int argc, char** argv) {
  static uint16_t px[View::W * View::H];
  static Tracker tracker;
  static View view;
  Site berlin;
  berlin.lat = 52.52, berlin.lon = 13.405, berlin.alt = 40;
  tracker.load(SAMPLE_NAME, SAMPLE_LINE1, SAMPLE_LINE2, true);
  tracker.setSite(berlin);
  view.utcOffset = [](double) { return 3600; };      // im Dezember gilt Winterzeit
  if (argc > 1 && !strcmp(argv[1], "passes")) {
    Satellite s;
    s.load(SAMPLE_LINE1, SAMPLE_LINE2);
    PassFinder f;
    double t = s.epoch();
    for (int i = 0; i < 20; i++) {
      f.start(s, berlin, t, 10);
      while (f.step(1000) == PassFinder::Running) {}
      if (f.state() != PassFinder::Found) break;
      const Pass& p = f.pass();
      printf("%.0f %.0f %.0f %.1f %d %.0f %.0f\n", p.rise, p.top, p.set, p.maxEl, int(p.sight), p.visFrom, p.visTo);
      t = p.set + 1;
    }
    return 0;
  }
  double t;
  unsigned ms;
  int screen, lang;
  while (scanf("%lf %u %d %d", &t, &ms, &screen, &lang) == 4) {
    do tracker.work(t, 100000); while (tracker.snapshot().state == PassFinder::Running);
    view.screen = Screen(screen);
    view.lang = Lang(lang);
    view.render(tracker.snapshot(), ms, px);
    fwrite(px, 2, View::W * View::H, stdout);
  }
}
