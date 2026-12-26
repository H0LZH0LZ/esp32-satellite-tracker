#include "planner.h"

Planner::Entry& Planner::slot(const Fleet& fleet, uint32_t id) {
  Entry* free = &state.sats[0];
  for (Entry& e : state.sats) {
    if (e.id == id) return e;
    if (fleet.find(e.id) < 0) free = &e;  // gehört zu keinem gewählten Satelliten mehr
  }
  *free = Entry();
  free->id = id;
  return *free;
}

uint32_t Planner::due(const Fleet& fleet, double now) {
  // Uhr wurde zurückgestellt: Wartezeiten nie länger als nötig
  if (state.pause > now + 86400) state.pause = now + 86400;
  if (now < state.pause) return 0;
  for (int i = 0; i < fleet.count(); i++) {
    Entry& e = slot(fleet, fleet.entry(i).id);
    if (e.next > now + 7 * 86400) e.next = now + 86400;
    // Entfernt und wieder hinzugefügt: Daten fehlen, also so bald wie erlaubt neu laden
    const bool missing = !fleet.entry(i).data.id || fleet.entry(i).sample;
    if (missing && e.lastOk && e.last == Fetch::Ok && now >= e.lastOk + AGAIN) return e.id;
    if (now >= e.next) return e.id;
  }
  return 0;
}

Fetch Planner::last(uint32_t id) const {
  for (const Entry& e : state.sats) if (e.id == id) return e.last;
  return Fetch::Ok;
}

void Planner::done(uint32_t id, Fetch result, double now) {
  Entry* e = nullptr;
  for (Entry& x : state.sats) if (x.id == id) e = &x;
  if (!e) return;
  e->last = result;
  state.pause = now + SPACING;
  if (result == Fetch::Ok) {
    state.errors = 0;
    e->next = now + EVERY;
    e->lastOk = now;
  } else if (result == Fetch::NotFound) {
    e->next = now + 7 * 86400;            // wird nicht besser, wenn man fragt
  } else if (result == Fetch::Blocked) {
    state.errors++;
    e->next = now + EVERY;
    state.pause = now + 6 * 3600;
  } else {                                // 1, 5, 30 Minuten, dann alle 2 Stunden; bei HTTP-Fehlern gleich 2 Stunden
    static const double WAIT[] = {60, 300, 1800, 7200};
    const uint32_t n = result == Fetch::NoLink && state.errors < 3 ? state.errors : 3;
    state.errors++;
    state.pause = now + WAIT[n];
    if (result == Fetch::Failed) e->next = now + EVERY;   // die anderen kommen trotzdem dran
  }
}
