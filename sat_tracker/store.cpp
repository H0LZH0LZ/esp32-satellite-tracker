#include "store.h"
#include <Preferences.h>

// Ein Eintrag je Satellit ("s0", "s1" ...). Ändert sich der Aufbau von Fleet::Entry, passt die Größe nicht mehr
// oder VERSION ist zu erhöhen; dann gilt wieder die Vorauswahl.
static constexpr uint8_t VERSION = 1;
static constexpr const char* SPACE = "sat-data";

bool store::load(Fleet& fleet, Planner& planner) {
  Preferences p;
  if (!p.begin(SPACE, true)) return false;
  const int n = p.getUChar("n", 255);
  const bool ok = p.getUChar("v", 0) == VERSION && n <= Fleet::MAX;
  if (ok) {
    fleet.clear();
    for (int i = 0; i < n; i++) {
      Fleet::Entry e;
      const String key = "s" + String(i);
      if (p.getBytesLength(key.c_str()) != sizeof e || p.getBytes(key.c_str(), &e, sizeof e) != sizeof e) continue;
      e.name[sizeof e.name - 1] = e.data.name[sizeof e.data.name - 1] = 0;
      fleet.add(e.id, e.name, e.bright);
      if (e.data.id) fleet.setData(e.data, e.sample);
    }
    Planner::State s;
    if (p.getBytesLength("plan") == sizeof s && p.getBytes("plan", &s, sizeof s) == sizeof s && s.version == planner.state.version)
      planner.state = s;
  }
  p.end();
  return ok;
}

void store::save(const Fleet::Entry* entries, int count) {
  Preferences p;
  if (!p.begin(SPACE)) return;
  p.putUChar("v", VERSION);
  p.putUChar("n", uint8_t(count));
  for (int i = 0; i < count; i++) {
    // Nur Geändertes schreiben, das schont den Flash
    Fleet::Entry old;
    const String key = "s" + String(i);
    if (p.getBytesLength(key.c_str()) == sizeof old && p.getBytes(key.c_str(), &old, sizeof old) == sizeof old &&
        !memcmp(&old, &entries[i], sizeof old)) continue;
    p.putBytes(key.c_str(), &entries[i], sizeof entries[i]);
  }
  p.end();
}

void store::save(const Planner& planner) {
  Preferences p;
  if (!p.begin(SPACE)) return;
  p.putBytes("plan", &planner.state, sizeof planner.state);
  p.end();
}

void store::load(Settings& s) {
  Preferences p;
  if (!p.begin(SPACE, true)) return;
  s.load(p.getString("settings", "").c_str());
  p.end();
}

void store::save(const Settings& s) {
  char text[512];
  s.save(text, sizeof text);
  Preferences p;
  if (!p.begin(SPACE)) return;
  if (p.getString("settings", "") != text) p.putString("settings", text);
  p.end();
}
