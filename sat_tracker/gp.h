// Bahndaten ("GP") im CSV-Format von CelesTrak. Ohne Arduino.
// CSV statt TLE, weil neue Satelliten seit Juli 2026 sechsstellige Nummern haben, die in kein TLE passen.
#pragma once
#include <stdint.h>

struct Elements {
  uint32_t id = 0;                        // Katalognummer, bis neun Stellen
  char   name[25] = "";
  double epoch = 0;                       // Unix-Zeit
  double meanMotion = 0;                  // Umläufe je Tag
  double ecc = 0, incl = 0, raan = 0, argp = 0, ma = 0;   // Winkel in Grad
  double bstar = 0;
};

// Liest Kopfzeile und erste Datenzeile. false bei Fehlertexten, fehlenden Spalten oder unsinnigen Werten.
bool parseGp(const char* csv, Elements& out);
