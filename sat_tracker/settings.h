// Einstellungen: Grenzen, Standardwerte, Speichern als Text und Ausgabe als JSON. Ohne Arduino.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "texts.h"

enum Theme : uint8_t { THEME_DARK, THEME_LIGHT, THEME_AUTO, THEME_COUNT };   // Auto: tags hell, nachts dunkel

struct Settings {
  uint8_t lang = DE;
  double  lat = 52.52, lon = 13.405;      // Berlin, bis jemand den Standort einstellt
  int     alt = 40;
  char    place[48] = "Berlin";
  char    zone[40] = "Europe/Berlin";     // Name, nur für die Webseite
  char    tz[48] = "CET-1CEST,M3.5.0,M10.5.0/3";   // dieselbe Zeitzone als POSIX-Regel, damit rechnet das Gerät
  int     minEl = 10;                     // Mindesthöhe des Höchststands in Grad
  bool    onlyVisible = false;
  int     warn = 5;                       // Vorwarnung in Minuten, 0 = aus
  bool    miles = false;
  uint8_t theme = THEME_DARK;
  bool    red = false;                    // Rotlicht für draußen, hat Vorrang vor theme
  int     backlight = 80;                 // Prozent
  bool    flip = false;                   // Bild um 180 Grad gedreht
  bool    automatic = false;              // Auto-Modus
  uint32_t sat = 0;                       // gewählter Satellit, 0 = erster

  // false: unbekannter Schlüssel oder ungültiger Wert, dann bleibt alles, wie es war
  bool   set(const char* key, const char* value);
  // Eine Zeile je Einstellung. So bleiben sie auch dann erhalten, wenn ein Update neue mitbringt.
  size_t save(char* out, size_t size) const;
  void   load(const char* text);
  size_t json(char* out, size_t size) const;
  bool   operator==(const Settings& o) const;
};

// Text als JSON-Zeichenkette mit Anführungszeichen anhängen; liefert die neue Länge
size_t jsonString(char* out, size_t size, size_t n, const char* s);
