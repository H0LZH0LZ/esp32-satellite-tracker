// Protokoll: die letzten Meldungen für die Webseite, dazu alles auf die serielle Konsole. Aus jeder Task aufrufbar.
#pragma once
#include <Arduino.h>

namespace logbuf {
void begin();
void english(bool on);                    // Sprache neuer Meldungen
void add(const char* de, const char* en, ...) __attribute__((format(printf, 1, 3), format(printf, 2, 3)));
String json(uint32_t since);              // {"seq":Nummer der letzten,"l":[[Unix-Zeit oder -Laufzeit,"Text"],…]}, älteste zuerst
}
#define LOG(...) logbuf::add(__VA_ARGS__)
