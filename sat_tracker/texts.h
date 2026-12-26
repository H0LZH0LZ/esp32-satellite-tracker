// Alle Texte auf dem Display, deutsch und englisch.
#pragma once
#include <stdint.h>

enum Lang : uint8_t { DE, EN };

enum Text : uint8_t {
  T_COMPASS, T_ALTITUDE, T_DIRECTION, T_DISTANCE, T_SPEED,
  T_BELOW, T_VISIBLE, T_TOO_BRIGHT, T_IN_SHADOW, T_TOO_LOW,
  T_NEXT_PASS, T_PASS_NOW, T_SETS_IN, T_VISIBLE_IN, T_SEARCHING, T_NO_PASS, T_NONE_VISIBLE, T_NO_DATA,
  T_START, T_PEAK, T_END, T_DURATION, T_SAMPLE,
  T_SEEN, T_NOT_BRIGHT, T_NOT_SHADOW, T_NOT_LOW, T_NOT_FAINT, T_FAINT, T_AGE, T_AUTO, T_DAYS, T_DAY_UNIT,
  T_TITLE, T_HOME_NET, T_SETUP_NET, T_OPEN, T_OR, T_PASSWORD, T_NONE, T_CONNECTING, T_HINT_SETUP, T_HINT_BACK,
  TEXT_COUNT
};

static const char* const TEXTS[TEXT_COUNT][2] = {
  {"N;O;S;W;NO;SO;SW;NW", "N;E;S;W;NE;SE;SW;NW"},
  {"HÖHE", "ELEVATION"},
  {"RICHTUNG", "DIRECTION"},
  {"ENTFERNUNG", "DISTANCE"},
  {"TEMPO", "SPEED"},
  {"unter dem Horizont", "below the horizon"},
  {"jetzt sichtbar", "visible now"},
  {"Himmel zu hell", "sky too bright"},
  {"im Erdschatten", "in Earth's shadow"},
  {"zu tief am Horizont", "too low"},
  {"NÄCHSTER ÜBERFLUG", "NEXT PASS"},
  {"ÜBERFLUG LÄUFT NOCH", "PASS IN PROGRESS"},
  {"UNTERGANG IN", "SETS IN"},
  {"SICHTBAR IN", "VISIBLE IN"},
  {"Suche Überflug …", "Searching …"},
  {"Kein Überflug in 3 Tagen", "No pass within 3 days"},
  {"10 Tage nichts sichtbar", "None visible in 10 days"},
  {"Keine Bahndaten", "No orbit data"},
  {"BEGINN", "START"},
  {"HÖCHSTSTAND", "PEAK"},
  {"ENDE", "END"},
  {"Dauer", "Duration"},
  {"BEISPIEL", "SAMPLE"},
  {"Sichtbar", "Visible"},
  {"Nicht sichtbar: Himmel zu hell", "Not visible: sky too bright"},
  {"Nicht sichtbar: im Erdschatten", "Not visible: in Earth's shadow"},
  {"Nicht sichtbar: zu tief", "Not visible: too low"},
  {"Zu schwach fürs bloße Auge", "Too faint for the naked eye"},
  {"zu lichtschwach", "too faint to see"},
  {"Daten", "Data"},
  {"AUTO", "AUTO"},
  {"So;Mo;Di;Mi;Do;Fr;Sa", "Sun;Mon;Tue;Wed;Thu;Fri;Sat"},
  {"T", "d"},
  {"Satelliten-Tracker", "Satellite tracker"},
  {"Heimnetz", "Home network"},
  {"Setup-WLAN", "Setup Wi-Fi"},
  {"Im Browser", "In browser"},
  {"oder", "or"},
  {"Passwort", "Password"},
  {"keins", "none"},
  {"Verbinde …", "Connecting …"},
  {"Mit dem Handy verbinden, dann die Adresse öffnen.", "Join with your phone, then open the address."},
  {"BOOT drücken: zurück", "Press BOOT: back"},
};
