// Webseite des Geräts (webpage.h) und ihre Schnittstelle. Läuft samt WLAN in einer eigenen Task.
//
//   GET  /api/config        Einstellungen, Schlüssel wie in settings.cpp
//   POST /api/config        geänderte Felder, z. B. minel=20&only=1; Antwort wie GET, "bad" nennt abgelehnte
//   GET  /api/sats          Satelliten mit nächstem Überflug, siehe api.h
//   POST /api/sats          cmd: add, remove, select, bright, auto; id; on
//   GET  /api/frame         Live-Bild 320x170, gepackt wie in api.h beschrieben
//   POST /api/key           k: boot, bootlong, key, keylong, red – wirkt wie die Taste am Gerät
//   GET  /api/log           since: Nummer; Protokoll seitdem
//   GET  /api/status        WLAN, Uhrzeit, Speicher
//   POST /api/time          t: Uhrzeit des Browsers in ms, falls das Board keine aus dem Internet hat
//   POST /api/reset         what: settings (Einstellungen) oder sats (Satellitenliste); WLAN bleibt gespeichert
//   GET  /api/scan          Netzsuche starten, mit ?poll Ergebnis abholen
//   POST /api/wifi          ssid, pw: Netz speichern und verbinden
//   POST /api/wifi/delete   ssid
//   POST /api/appass        pw: Passwort des Setup-WLANs, leer = offen
//
// Passwörter gibt keine dieser Adressen wieder heraus.
#pragma once
#include <Arduino.h>
#include "settings.h"

namespace web {
// Verbindung zum Hauptprogramm. Alle Funktionen werden aus der Web-Task aufgerufen.
struct Host {
  Settings (*settings)();
  void     (*change)(const Settings& s);
  void     (*satsJson)(char* out, size_t size);
  const char* (*command)(const char* cmd, const char* id, const char* on);
  void     (*resetSats)();
  void     (*key)(uint8_t k);             // Platz in KEYS
  size_t   (*frame)(const uint8_t*& data);  // 0 = gerade kein Bild
  float    (*fps)();
};
static const char* const KEYS[] = {"boot", "bootlong", "key", "keylong", "red"};
enum Key : uint8_t { KEY_BOOT, KEY_BOOT_LONG, KEY_KEY, KEY_KEY_LONG, KEY_RED, KEY_COUNT };

void begin(const Host& host);
void loop();
}
