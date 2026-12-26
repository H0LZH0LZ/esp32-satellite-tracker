// Entscheidet, wann welche Bahndaten geladen werden. Ohne Arduino, damit sich die Regeln testen lassen.
//
// Regeln von CelesTrak (celestrak.org, gelesen am 25.12.2026): neue Daten höchstens alle 2 Stunden, tatsächlich
// 2- bis 3-mal am Tag; nach 403 oder 404 nicht wiederholen; ab 50 Fehlern in 2 Stunden wird die Adresse gesperrt.
#pragma once
#include <stdint.h>
#include "fleet.h"

enum class Fetch : uint8_t {
  Ok,
  NoLink,                                 // keine Verbindung zustande gekommen
  Blocked,                                // HTTP 403: zu oft gefragt
  NotFound,                               // HTTP 404 oder "No GP data found": Nummer gibt es nicht
  Failed,                                 // jede andere Antwort, auch unlesbare Daten
};

class Planner {
public:
  static constexpr double EVERY = 12 * 3600;      // je Satellit höchstens zweimal am Tag
  static constexpr double AGAIN = 2 * 3600 + 600;   // vorher antwortet CelesTrak bei denselben Daten mit 403
  static constexpr double SPACING = 10;           // Abstand zwischen zwei Abfragen

  struct Entry {
    uint32_t id = 0;
    Fetch    last = Fetch::Ok;            // Ergebnis der letzten Abfrage
    double   next = 0, lastOk = 0;
  };
  struct State {                          // wird gespeichert, damit ein Neustart die Pausen nicht umgeht
    uint32_t version = 2;
    double   pause = 0;                   // vorher gar nichts abfragen
    uint32_t errors = 0;                  // Fehler in Folge
    Entry    sats[Fleet::MAX];
  } state;

  // Nummer des Satelliten, der jetzt geladen werden soll, 0 = keiner. now muss die echte Zeit sein.
  uint32_t due(const Fleet& fleet, double now);
  void done(uint32_t id, Fetch result, double now);
  Fetch last(uint32_t id) const;          // für die Webseite

private:
  Entry& slot(const Fleet& fleet, uint32_t id);
};
