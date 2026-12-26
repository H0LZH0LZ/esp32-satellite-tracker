// Satellitenliste, Bahndaten und Stand des Abrufplaners im Flash (NVS).
#pragma once
#include "fleet.h"
#include "planner.h"
#include "settings.h"

namespace store {
bool load(Fleet& fleet, Planner& planner);     // false: noch nichts gespeichert, fleet bleibt unverändert
void save(const Fleet::Entry* entries, int count);
void save(const Planner& planner);
void load(Settings& s);
void save(const Settings& s);
}
