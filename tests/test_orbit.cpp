// Prüft die Bahnrechnung gegen Vallados SGP4-Prüfdaten und gegen Skyfield (tests/data/).
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../sat_tracker/orbit.h"
#include "../sat_tracker/sgp4/sgp4io.h"
#undef pi

static int failed = 0;
#define CHECK(c, ...) do { if (!(c)) { failed++; printf("FEHLER %s:%d  ", __FILE__, __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static FILE* open(const char* f) {
  FILE* p = fopen(f, "r");
  if (!p) { printf("fehlt: %s\n", f); exit(1); }
  return p;
}
static double angle(double a, double b) { return fabs(remainder(a - b, 360)); }

static void vallado() {
  FILE* t = open("tests/data/SGP4-VER.TLE");
  FILE* r = open("tests/data/tcppver.out");
  static char l1[64][160], l2[64][160];
  char line[400];
  int sats = 0, cur = -1, points = 0;
  while (fgets(line, sizeof line, t)) {
    if (line[0] == '1') snprintf(l1[sats], 160, "%.69s", line);
    if (line[0] == '2') snprintf(l2[sats++], 160, "%.69s", line);
  }
  elsetrec rec;
  double worst = 0;
  while (fgets(line, sizeof line, r)) {
    if (strstr(line, "xx")) {
      cur++;
      char a[160], b[160];
      memcpy(a, l1[cur], 160);
      memcpy(b, l2[cur], 160);
      twoline2rv(a, b, 'i', wgs72, rec);
      continue;
    }
    double m, q[3], p[3], v[3];
    if (sscanf(line, "%lf %lf %lf %lf", &m, q, q + 1, q + 2) != 4) continue;
    sgp4(wgs72, rec, m, p, v);
    const double d = sqrt(pow(p[0] - q[0], 2) + pow(p[1] - q[1], 2) + pow(p[2] - q[2], 2));
    CHECK(d < 1e-6, "Satellit %d, Minute %g: %g km daneben", cur, m, d);
    worst = std::max(worst, d);
    points++;
  }
  CHECK(points == 667 && cur + 1 == sats, "%d Punkte, %d von %d Satelliten", points, cur + 1, sats);
  printf("Vallado:  %d Satelliten, %d Punkte, groesste Abweichung %.1e km\n", sats, points, worst);
  fclose(t);
  fclose(r);
}

static void skyfield() {
  FILE* f = open("tests/data/referenz.txt");
  char line[300], a[200], b[200];
  Satellite sat;
  Site site;
  PassFinder finder;
  double wEl = 0, wAz = 0, wKm = 0, wSub = 0, wSun = 0, wTime = 0, wTop = 0, wVis = 0, next = 0;
  int looks = 0, passes = 0, visible = 0, litDiff = 0;
  while (fgets(line, sizeof line, f)) {
    if (line[0] == 'T') {
      CHECK(fgets(a, 200, f) && fgets(b, 200, f) && sat.load(a, b), "Bahndaten nicht angenommen");
    } else if (line[0] == 'S') {
      sscanf(line + 1, "%lf %lf %lf", &site.lat, &site.lon, &site.alt);
      next = 0;
    } else if (line[0] == 'L') {
      double t, az, el, km, lat, lon, alt, sun;
      int lit;
      sscanf(line + 1, "%lf %lf %lf %lf %lf %lf %lf %lf %d", &t, &az, &el, &km, &lat, &lon, &alt, &sun, &lit);
      Look l;
      CHECK(sat.look(t, site, l), "keine Position");
      if (!next) next = t;
      wEl  = std::max(wEl, fabs(l.el - el));
      wAz  = std::max(wAz, angle(l.az, az) * cos(el * M_PI / 180));
      wKm  = std::max(wKm, fabs(l.range - km));
      wSub = std::max({wSub, fabs(l.lat - lat), angle(l.lon, lon) * cos(lat * M_PI / 180), fabs(l.alt - alt) / 111});
      wSun = std::max(wSun, fabs(sunElevation(t, site) - sun));
      litDiff += l.sunlit != (lit != 0);
      looks++;
    } else if (line[0] == 'P') {
      double rise, top, set, el, az[3], v0, v1;
      sscanf(line + 1, "%lf %lf %lf %lf %lf %lf %lf %lf %lf", &rise, &top, &set, &el, az, az + 1, az + 2, &v0, &v1);
      // Der Reihe nach suchen: jeder Überflug muss gefunden werden, keiner zu viel
      Pass p;
      do {
        finder.start(sat, site, next, 0);
        int guard = 0;
        while (finder.step(20) == PassFinder::Running && guard++ < 10000) {}
        CHECK(finder.state() == PassFinder::Found, "Ueberflug %.0f nicht gefunden", rise);
        if (finder.state() != PassFinder::Found) break;
        p = finder.pass();
        next = p.set + 1;
      } while (p.set < rise);             // Skyfield listet keinen, der beim Start schon läuft
      wTime = std::max({wTime, fabs(p.rise - rise), fabs(p.set - set)});
      wTop  = std::max(wTop, fabs(p.top - top));
      CHECK(fabs(p.maxEl - el) < 0.05, "Hoechststand %.2f statt %.2f", p.maxEl, el);
      // Streift der Satellit den Horizont nur, macht schon eine Sekunde viel aus
      const double tol = el < 1 ? 0.5 : 0.1, dAz = std::max(angle(p.riseAz, az[0]), angle(p.setAz, az[2]));
      CHECK(dAz < tol, "Richtung am Horizont %.2f Grad daneben, Hoechststand %.2f", dAz, el);
      // Fenster kürzer als ein Abschnitt des Weges (etwa 13 s) darf die Suche übersehen
      if (v1 - v0 > 15) {
        CHECK(p.sight == Sight::Visible, "%.0f sollte sichtbar sein", rise);
        wVis = std::max({wVis, fabs(p.visFrom - v0), fabs(p.visTo - v1)});
        visible++;
      } else if (v1 == 0) {
        CHECK(p.sight != Sight::Visible, "%.0f sollte nicht sichtbar sein", rise);
      }
      passes++;

      // Mitten im Überflug gestartet muss derselbe herauskommen
      finder.start(sat, site, (p.top + p.set) / 2, 0);
      while (finder.step(20) == PassFinder::Running) {}
      CHECK(finder.state() == PassFinder::Found && fabs(finder.pass().rise - p.rise) < 0.5, "laufender Ueberflug");
    }
  }
  fclose(f);
  CHECK(wEl < 0.05 && wAz < 0.05 && wKm < 1, "Position");
  CHECK(wSub < 0.02 && wSun < 0.05 && litDiff == 0, "Bodenpunkt, Sonne, Licht (%d)", litDiff);
  CHECK(wTime < 2 && wTop < 2 && wVis < 3, "Zeiten");
  CHECK(looks > 200 && passes > 100 && visible > 10, "zu wenige Faelle");
  printf("Skyfield: %d Positionen: Hoehe %.4f Grad, Richtung %.4f Grad, Entfernung %.3f km, Sonne %.3f Grad\n", looks, wEl, wAz, wKm, wSun);
  printf("          %d Ueberfluege: Auf/Untergang %.2f s, Hoechststand %.2f s; %d sichtbar, Fenster %.2f s\n", passes, wTime, wTop, visible, wVis);
}

static void robust() {
  const char* a = "1 25544U 98067A   14020.93268519  .00009878  00000-0  18200-3 0  5082";
  const char* b = "2 25544  51.6498 109.4756 0003572  55.9686 274.8005 15.49815350868473";
  Satellite s;
  Look l;
  CHECK(!s.look(0, Site(), l), "ohne Bahndaten");
  CHECK(!s.load("", "") && !s.load(a, a) && !s.load(nullptr, b), "Unsinn angenommen");
  char bad[80];
  strcpy(bad, b);
  bad[20] = '7';
  CHECK(!s.load(a, bad), "falsche Pruefsumme angenommen");
  CHECK(s.load(a, b) && s.id() == 25544 && fabs(s.epoch() - 1390256584.0) < 1, "Epoche %.1f", s.epoch());

  // Vom Nordpol aus steigt die ISS nie über den Horizont: Die Suche muss enden
  PassFinder f;
  Site pole;
  pole.lat = 90;
  f.start(s, pole, s.epoch(), 0);
  int steps = 0;
  while (f.step(50) == PassFinder::Running && steps++ < 100000) {}
  CHECK(f.state() == PassFinder::None, "Nordpol");

  // Rechenzeit: Wie viele Positionen kostet ein Tag Vorschau?
  const auto t0 = std::chrono::steady_clock::now();
  double sum = 0;
  for (int i = 0; i < 100000; i++) { double e; s.elevation(s.epoch() + i, Site(), e); sum += e; }
  const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 100000;
  printf("Tempo:    %.2f us je Position am PC (%d)\n", us, sum > 0);
}

int main() {
  vallado();
  skyfield();
  robust();
  puts(failed ? "FEHLGESCHLAGEN" : "Bahnrechnung in Ordnung");
  return failed != 0;
}
