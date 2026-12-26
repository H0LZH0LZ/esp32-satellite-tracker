// Prüft Bahndaten im CSV-Format, Satellitenliste, Auto-Modus und die Regeln für den Abruf.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <map>
#include <string>
#include <vector>
#include "../sat_tracker/fleet.h"
#include "../sat_tracker/planner.h"
#include "../sat_tracker/presets.h"

static int failed = 0;
#define CHECK(c, ...) do { if (!(c)) { failed++; printf("FEHLER %s:%d  ", __FILE__, __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static const double RISE = 1798263456;    // sichtbarer Überflug der ISS über Berlin am 26.12.2026

static std::string csv(const char* row) { return std::string(GP_HEADER) + row; }

static void format() {
  Elements e;
  CHECK(parseGp(csv(PRESETS[0].data).c_str(), e), "ISS nicht gelesen");
  CHECK(e.id == 25544 && !strcmp(e.name, "ISS (ZARYA)") && fabs(e.epoch - 1798217503.133184) < 1e-4, "Epoche %.6f", e.epoch);

  // CSV und TLE derselben Bahn müssen dieselbe Position ergeben (bis auf die Rundung im TLE)
  Satellite a, b;
  CHECK(a.load(e) && b.load("1 25544U 98067A   26359.70258256  .00006352  00000+0  11918-3 0  9998",
                            "2 25544  51.6324  72.1812 0006647 167.1757 192.9402 15.49996160601443"), "laden");
  Site s;
  s.lat = 52.52, s.lon = 13.405;
  for (int h = 0; h < 72; h += 5) {
    Look x, y;
    a.look(e.epoch + h * 3600, s, x);
    b.look(e.epoch + h * 3600, s, y);
    CHECK(fabsf(x.range - y.range) < 0.05f && fabsf(x.el - y.el) < 0.001f, "nach %d h: %g km", h, x.range - y.range);
  }

  // Sechs- und neunstellige Nummern, Zeilenenden mit CR, Name in Anführungszeichen
  std::string row = PRESETS[0].data;
  row.replace(row.find("25544"), 5, "799500123");
  row.replace(0, 11, "\"A, B\"");
  std::string text = csv(row.c_str());
  text.replace(text.find('\n'), 1, "\r\n");
  CHECK(parseGp((text + "\r\n").c_str(), e) && e.id == 799500123 && !strcmp(e.name, "A, B"), "neunstellig: %u %s", e.id, e.name);
  CHECK(a.load(e), "neunstellig laden");

  // Unsinn wird abgelehnt und verändert nichts
  const Elements before = e;
  for (const char* bad : {"", "No GP data found", "<html>\n<body>", GP_HEADER, "GP data has not updated since your last\nsuccessful download"})
    CHECK(!parseGp(bad, e), "angenommen: %s", bad);
  CHECK(!parseGp(nullptr, e), "nullptr");
  for (auto r : {std::pair<const char*, const char*>{"15.49996160", "155.4999"}, {".0006647", "1.5"}, {"51.6324", "abc"}, {"2026-12-25T", "2026-13-25T"},
                 {"51.6324", "nan"}, {"51.6324", ""}}) {
    std::string t = PRESETS[0].data;
    t.replace(t.find(r.first), strlen(r.first), r.second);
    CHECK(!parseGp(csv(t.c_str()).c_str(), e), "angenommen: %s", r.second);
  }
  const std::string full = csv(PRESETS[0].data);
  for (size_t n = 0; n < full.size() - 2; n++) CHECK(n + 2 > full.size() || !parseGp(full.substr(0, n).c_str(), e), "abgeschnitten bei %zu angenommen", n);
  CHECK(before.id == 799500123, "veraendert");
}

static void finishSearch(Fleet& f, double t) {
  int n = 0;
  while (n < Fleet::MAX || (f.searching() && n < 100000)) { f.work(t, 60); n++; }
  CHECK(n < 100000, "Suche endet nicht");
}

static void list() {
  static Fleet f;
  f.loadPresets();
  CHECK(f.count() == PRESET_COUNT, "%d Satelliten", f.count());
  Site berlin;
  berlin.lat = 52.52, berlin.lon = 13.405, berlin.alt = 40;
  f.setSite(berlin);
  finishSearch(f, RISE - 60);
  for (int i = 0; i < f.count(); i++) {
    const Snapshot& s = f.snapshot(i);
    printf("          %-12s ", s.name);
    if (s.state == PassFinder::Found) printf("in %5.0f min, max. %2.0f Grad, Sicht %d\n", (s.pass.rise - RISE + 60) / 60, s.pass.maxEl, int(s.pass.sight));
    else puts("kein Ueberflug");
    // Lichtschwache dürfen nie als sichtbar gelten
    CHECK(s.bright || s.pass.sight != Sight::Visible, "%s sichtbar", s.name);
  }
  CHECK(f.snapshot(f.find(20580)).state == PassFinder::None, "Hubble ueber Berlin");

  // Liste: dieselben Überflüge wie bei einer unabhängigen Suche, nach Beginn sortiert, auch während die Zeit läuft
  static Overview o;
  const auto finish = [&](double t) {
    int n = 0;
    while (n < 2 * Fleet::MAX || ((f.searching() || f.planning()) && n < 200000)) { f.work(t, 60); n++; }
    CHECK(n < 200000, "Liste wird nicht fertig");
    f.overview(o);
  };
  for (double t : {RISE - 60, RISE + 300, RISE + 1200, RISE + 5 * 3600, RISE + 30 * 3600, RISE + 100}) {
    finish(t);
    CHECK(o.complete && o.count == Overview::ROWS, "%d Zeilen", o.count);
    std::vector<std::pair<double, std::string>> want;
    for (int i = 0; i < f.count(); i++) {
      Satellite s;
      s.load(f.entry(i).data);
      PassFinder p;
      double from = t;
      for (int k = 0; k < Overview::ROWS; k++) {
        p.start(s, berlin, from, 10);
        while (p.step(500) == PassFinder::Running) {}
        if (p.state() != PassFinder::Found) break;
        want.push_back({p.pass().rise, f.entry(i).name});
        from = p.pass().set + 1;
      }
    }
    std::sort(want.begin(), want.end());
    for (int i = 0; i < o.count; i++)   // je Satellit stehen höchstens AHEAD Überflüge bereit, das reicht für sieben Zeilen fast immer
      CHECK(fabs(o.rows[i].pass.rise - want[i].first) < 1 && want[i].second == o.rows[i].name, "t%+.0f Zeile %d: %s %.0f statt %s %.0f",
            t - RISE, i, o.rows[i].name, o.rows[i].pass.rise - RISE, want[i].second.c_str(), want[i].first - RISE);
    // Bodenspur: passt zur direkt gerechneten Position und umfasst die Gegenwart
    const Track& k = o.track;
    CHECK(k.count == Track::POINTS && k.start < t && k.start + k.step * (Track::POINTS - 1) > t + 80 * 60, "Bodenspur");
    Satellite s;
    s.load(f.entry(f.current()).data);
    for (int i = 0; i < k.count; i += 7) {
      Look l;
      s.look(k.start + k.step * i, berlin, l);
      CHECK(fabsf(l.lat - k.lat[i] / 100.0f) < 0.02f && fabs(remainder(l.lon - k.lon[i] / 100.0, 360)) < 0.02, "Bodenspur Punkt %d", i);
    }
  }
  {
    float lat, lon;
    sunPoint(RISE, lat, lon);
    Site under;
    under.lat = lat, under.lon = lon;
    CHECK(sunElevation(RISE, under) > 89.7f && lat < -23.2f && lat > -23.5f, "Sonne im Zenit %.2f %.2f", lat, lon);
  }
  f.select(f.find(27607));                // anderer Satellit: neue Spur
  finish(RISE);
  Look so50;
  Satellite sat50;
  sat50.load(f.entry(f.current()).data);
  sat50.look(o.track.start, berlin, so50);
  CHECK(fabsf(so50.lat - o.track.lat[0] / 100.0f) < 0.02f, "Spur nach Wechsel");
  f.select(0);

  // Hubble im Süden sichtbar
  Site rome;
  rome.lat = 28, rome.lon = -16;          // Teneriffa
  f.setSite(rome);
  finishSearch(f, RISE);
  CHECK(f.snapshot(f.find(20580)).state == PassFinder::Found, "Hubble ueber Teneriffa");
  f.setSite(berlin);

  // Auto-Modus: zeigt über Stunden immer den laufenden oder nächsten Überflug
  f.setAutomatic(true);
  int changes = 0, last = -1;
  for (double t = RISE - 60; t < RISE + 6 * 3600; t += 60) {
    finishSearch(f, t);
    const Snapshot s = f.view();
    CHECK(s.automatic && s.state == PassFinder::Found && s.pass.set >= t, "Auto-Modus bei %.0f", t - RISE);
    for (int i = 0; i < f.count(); i++)
      CHECK(f.snapshot(i).state != PassFinder::Found || f.snapshot(i).pass.rise >= s.pass.rise - 0.5, "%s kommt vor %s", f.snapshot(i).name, s.name);
    changes += last >= 0 && last != f.current();
    last = f.current();
  }
  CHECK(changes >= 3, "nur %d Wechsel", changes);
  f.next();
  CHECK(!f.automatic(), "Auswahl beendet den Auto-Modus");

  // Nur sichtbare: ISS bekommt nur sichtbare, Lichtschwache gar keine
  PassFilter only;
  only.onlyVisible = true;
  f.setFilter(only);
  finishSearch(f, RISE + 3600);
  CHECK(f.snapshot(0).state == PassFinder::Found && f.snapshot(0).pass.sight == Sight::Visible, "nur sichtbare");
  CHECK(f.snapshot(f.find(27607)).state == PassFinder::None, "SO-50 nie sichtbar");
  finish(RISE + 3600);
  for (int i = 0; i < o.count; i++) CHECK(o.rows[i].pass.sight == Sight::Visible, "Liste zeigt Unsichtbares");
  const double next = f.snapshot(0).pass.visFrom;
  f.select(0);
  f.setFilter(PassFilter());
  CHECK(fabs(f.nextStart(RISE + 3600, true) - next) < 1, "nextStart");

  // Hinzufügen und entfernen
  CHECK(!f.add(25544, "doppelt", true) && !f.add(0, "", false), "doppelt aufgenommen");
  CHECK(f.add(100271, "", false) && f.view().count == PRESET_COUNT + 1, "neu");
  f.select(f.count() - 1);
  CHECK(!strcmp(f.view().name, "100271") && !f.view().ok, "ohne Daten: %s", f.view().name);
  finishSearch(f, RISE);
  Elements e = f.entry(0).data;
  e.id = 100271;
  strcpy(e.name, "NEU");
  CHECK(f.setData(e, false) && !strcmp(f.view().name, "NEU"), "Daten");
  e.id = 5;
  CHECK(!f.setData(e, false), "unbekannte Nummer");
  CHECK(f.remove(100271) && !f.remove(100271) && f.current() < f.count(), "entfernen");
  while (f.count() < Fleet::MAX) CHECK(f.add(200000 + f.count(), "x", false), "fuellen");
  CHECK(!f.add(300000, "x", false), "Liste voll");
  while (f.count()) f.remove(f.entry(0).id);
  f.work(RISE, 10);
  CHECK(!f.view().ok && f.view().count == 0, "leer");
}

// Eine Woche in Sekunden-Schritten: hält der Planer die Regeln ein?
static void planning() {
  static Fleet f;
  f.loadPresets();
  const auto week = [&](const char* what, auto answer, bool reboot, int maxRequests, int maxPerSat) {
    Planner p;
    f.loadPresets();
    std::map<uint32_t, int> per;
    std::map<uint32_t, double> lastOk;
    int requests = 0, errors2h = 0;
    double windowStart = 0;
    for (double t = RISE; t < RISE + 7 * 86400; t += 1) {
      if (reboot && fmod(t, 600) < 1) { const Planner::State s = p.state; p = Planner(); p.state = s; }   // Neustart mit gespeichertem Stand
      const uint32_t id = p.due(f, t);
      if (!id) continue;
      const Fetch r = answer(id, t);
      p.done(id, r, t);
      requests++;
      per[id]++;
      if (r == Fetch::Ok) {
        CHECK(!lastOk[id] || t - lastOk[id] >= 2 * 3600, "%s: %u nach %.0f s erneut", what, id, t - lastOk[id]);
        lastOk[id] = t;
        if (f.entry(f.find(id)).sample) f.setData(Elements(f.entry(f.find(id)).data), false);
      } else if (r != Fetch::NoLink) {
        if (t - windowStart > 7200) { windowStart = t; errors2h = 0; }
        CHECK(++errors2h < 10, "%s: zu viele Fehler", what);
      }
    }
    int most = 0;
    for (auto& x : per) most = std::max(most, x.second);
    CHECK(requests <= maxRequests && most <= maxPerSat, "%s: %d Abfragen, %d je Satellit", what, requests, most);
    printf("          %-22s %3d Abfragen je Woche\n", what, requests);
    return requests;
  };
  const int n = f.count();
  CHECK(week("alles in Ordnung", [](uint32_t, double) { return Fetch::Ok; }, false, 14 * n, 14) >= 13 * n, "zu selten");
  week("Neustart alle 10 min", [](uint32_t, double) { return Fetch::Ok; }, true, 14 * n, 14);
  week("gesperrt (403)", [](uint32_t, double) { return Fetch::Blocked; }, true, 28, 14);
  week("immer 404", [](uint32_t, double) { return Fetch::NotFound; }, true, n, 1);
  week("Serverfehler", [](uint32_t, double) { return Fetch::Failed; }, true, 84, 14);
  week("kein Netz", [](uint32_t, double) { return Fetch::NoLink; }, true, 90, 90);
  // Ein kaputter Satellit darf die anderen nicht aufhalten
  int good = 0;
  week("einer kaputt", [&](uint32_t id, double) { if (id == 25544) return Fetch::Failed; good++; return Fetch::Ok; }, false, 14 * n, 14);
  CHECK(good >= 12 * (n - 1), "andere kommen zu kurz: %d", good);
  // Nach kurzem Ausfall schnell wieder da
  Planner p;
  uint32_t id = p.due(f, RISE);
  p.done(id, Fetch::NoLink, RISE);
  CHECK(p.due(f, RISE + 61) == id, "nach einer Minute erneut");
  // Entfernt und wieder hinzugefügt: Die Daten fehlen, trotzdem frühestens nach gut 2 Stunden erneut fragen
  {
    static Fleet g;
    g.add(25544, "ISS", true);
    Planner q;
    CHECK(q.due(g, RISE) == 25544, "erste Abfrage");
    q.done(25544, Fetch::Ok, RISE);
    CHECK(!q.due(g, RISE + 7200) && q.due(g, RISE + Planner::AGAIN) == 25544, "fehlende Daten");
  }
  // Uhr sprang zurück
  p.state.pause = RISE + 1e9;
  p.due(f, RISE);
  CHECK(p.due(f, RISE + 86401) != 0, "haengt nach Uhrsprung");
}

int main() {
  format();
  puts("Liste:    Berlin, 26.12.2026 06:36");
  list();
  puts("Abruf:");
  planning();
  puts(failed ? "FEHLGESCHLAGEN" : "Bahndaten, Liste und Abruf in Ordnung");
  return failed != 0;
}
