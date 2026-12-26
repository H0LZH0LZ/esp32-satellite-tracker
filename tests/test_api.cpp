// Prüft Einstellungen und Schnittstelle. Das JSON prüft danach Python (siehe run.sh), hier nur Grenzen und Verhalten.
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <string>
#include "../sat_tracker/api.h"
#include "../sat_tracker/presets.h"
#include "../sat_tracker/settings.h"

static int failed = 0;
#define CHECK(c, ...) do { if (!(c)) { failed++; printf("FEHLER %s:%d  ", __FILE__, __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static void settings() {
  Settings s, t;
  struct { const char *k, *v; bool ok; } cases[] = {
    {"lat", "-33.87", true}, {"lat", "91", false}, {"lat", "", false}, {"lat", "nan", false}, {"lat", "1e999", false}, {"lat", "12x", false},
    {"lon", "151.21", true}, {"lon", "-180.1", false}, {"alt", "8848", true}, {"alt", "99999", false},
    {"place", "Zürich \"West\" \\ =", true}, {"place", "a\nlat=5", false}, {"place", "123456789012345678901234567890123456789012345678", false},
    {"tz", "AEST-10AEDT,M10.1.0,M4.1.0/3", true}, {"tz", "XXX-5:30", true}, {"tz", "", false}, {"tz", "5; rm", false}, {"zone", "Australia/Sydney", true},
    {"minel", "25", true}, {"minel", "-1", false}, {"only", "1", true}, {"only", "2", false}, {"warn", "0", true}, {"warn", "31", false},
    {"miles", "1", true}, {"theme", "2", true}, {"theme", "3", false}, {"red", "1", true}, {"light", "4", false}, {"light", "55", true},
    {"flip", "1", true}, {"auto", "1", true}, {"sat", "799500123", true}, {"sat", "-1", false}, {"lang", "en", true}, {"lang", "fr", false}, {"nix", "1", false},
  };
  for (auto& c : cases) {
    const Settings before = s;
    CHECK(s.set(c.k, c.v) == c.ok, "%s=%s", c.k, c.v);
    CHECK(c.ok || s == before, "%s=%s veraendert etwas", c.k, c.v);
  }
  char text[512];
  CHECK(s.save(text, sizeof text) < sizeof text - 1, "Puffer zu klein");
  t.load(text);
  CHECK(t == s && !strcmp(t.place, "Zürich \"West\" \\ =") && t.sat == 799500123, "Speichern und Laden");
  Settings u;
  u.load("neu=5\nlat=777\nlon=7\n\n=\nkaputt\nwarn=9");   // fremde und defekte Zeilen
  CHECK(u.lon == 7 && u.lat == 52.52 && u.warn == 9, "defekte Zeilen");
  // Längste Werte passen in den Puffer der Firmware
  s.set("place", "\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"");
  char j[640];
  CHECK(s.json(j, sizeof j) < sizeof j - 1 && j[strlen(j) - 1] == '}', "JSON zu lang");
  printf("JSON %s\n", j);
  char tiny[10];
  s.json(tiny, sizeof tiny);              // darf nur nicht überlaufen
  s.save(tiny, sizeof tiny);
}

static void satellites() {
  static Fleet f;
  static Planner p;
  f.loadPresets();
  CHECK(!strcmp(api::command(f, "add", "25544", ""), "exists"), "doppelt");
  for (const char* bad : {"", "abc", "12a", "0", "-5", "1000000000", " 5"}) CHECK(!strcmp(api::command(f, "add", bad, ""), "badid"), "angenommen: %s", bad);
  CHECK(!strcmp(api::command(f, "select", "27607", ""), "ok") && f.current() == 4, "select");
  CHECK(!strcmp(api::command(f, "bright", "27607", "1"), "ok") && f.entry(4).bright, "bright");
  CHECK(!strcmp(api::command(f, "remove", "27607", ""), "ok") && f.find(27607) < 0, "remove");
  CHECK(!strcmp(api::command(f, "remove", "27607", ""), "notfound"), "remove 2");
  CHECK(!strcmp(api::command(f, "add", "27607", ""), "ok") && !strcmp(f.entry(f.find(27607)).name, "SO-50"), "Vorauswahl behaelt den Namen");
  CHECK(!strcmp(api::command(f, "auto", "", "1"), "ok") && f.automatic(), "auto");
  while (f.count() < Fleet::MAX) CHECK(!strcmp(api::command(f, "add", std::to_string(900000000 + f.count()).c_str(), "1"), "ok"), "add");
  CHECK(!strcmp(api::command(f, "add", "5", ""), "fullsat"), "voll");
  for (int i = 0; i < 3000 && (i < 50 || f.searching()); i++) f.work(SAMPLE_START, 200);

  // Volle Liste mit unbequemen Namen passt in den Puffer der Firmware
  Elements e = f.entry(0).data;
  e.id = 900000007;
  strcpy(e.name, "\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"");
  f.setData(e, false);
  static char out[7168];
  const size_t n = api::fleetJson(f, &p, SAMPLE_START, out, sizeof out);
  CHECK(n == strlen(out) && n < 5000 && strstr(out, "900000011"), "Laenge %zu", n);
  printf("JSON %s\n", out);

  // Zurücksetzen: geladene Daten der Vorauswahl bleiben
  e = f.entry(0).data;
  e.epoch += 3600;
  f.setData(e, false);
  f.restorePresets();
  CHECK(f.count() == PRESET_COUNT && !f.entry(0).sample && f.entry(0).data.epoch == e.epoch && f.entry(1).sample, "restorePresets");
  while (f.count() > 1) api::command(f, "remove", std::to_string(f.entry(0).id).c_str(), "");
  CHECK(!strcmp(api::command(f, "remove", std::to_string(f.entry(0).id).c_str(), ""), "lastsat"), "letzter");
}

static void frame() {
  constexpr int N = 320 * 170;
  std::unique_ptr<uint16_t[]> a(new uint16_t[N]), b(new uint16_t[N]);
  std::unique_ptr<uint8_t[]> p(new uint8_t[N * 3]);
  for (int kind = 0; kind < 3; kind++) {
    for (int i = 0; i < N; i++) a[i] = kind == 0 ? 0x1234 : kind == 1 ? uint16_t(i * 7919) : uint16_t(i / 300);   // glatt, schlimmster Fall, gemischt
    const size_t n = api::packFrame(a.get(), N, p.get());
    CHECK(n <= size_t(N) * 3 && n % 3 == 0, "Laenge");
    int o = 0;
    for (size_t i = 0; i < n; i += 3) for (int k = 0; k < p[i]; k++) b[o++] = uint16_t(p[i + 1] | p[i + 2] << 8);
    CHECK(o == N && !memcmp(a.get(), b.get(), N * 2), "Bild %d", kind);
  }
}

int main() {
  settings();
  satellites();
  frame();
  puts(failed ? "FEHLGESCHLAGEN" : "Einstellungen und Schnittstelle in Ordnung");
  return failed != 0;
}
