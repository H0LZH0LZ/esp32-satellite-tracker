// WLAN: verbindet sich mit dem stärksten gespeicherten Netz (bis zu 8, aus
// esp32-DigitalRain-Matrix). Klappt keins, öffnet das Board das Setup-WLAN. Nur aus der Web-Task aufrufen.
#pragma once
#include <Arduino.h>

namespace net {
constexpr int MAX_NETS = 8;

void begin();
void loop(uint32_t now);

bool   online();                 // im Heimnetz
bool   apOn();                   // Setup-WLAN läuft
String apPass();                 // leer = offen
bool   setApPass(const String& pw);
void   openAp(uint32_t now);     // Setup-WLAN für 5 Minuten zusätzlich öffnen

bool   anySaved();               // sind Netze gespeichert? Auch vor begin() und aus jeder Task
int    count();
String ssid(int i);
bool   validNet(const String& ssid, const String& pw);
bool   add(const String& ssid, const String& pw);   // false = Liste voll
bool   remove(const String& ssid);
void   reconnect();

struct Found { String ssid; int rssi; bool open; };
void         startScan();
bool         scanning();
int          foundCount();
const Found& found(int i);
}
