// Beispieldaten, bis das Gerät frische Bahndaten laden kann. Auf dem Display als BEISPIEL gekennzeichnet.
// Echte Bahndaten der ISS vom 20.01.2014 (Beispiel aus der Dokumentation von Skyfield).
// Nur für Zeitpunkte wenige Tage um dieses Datum brauchbar.
#pragma once

static constexpr const char* SAMPLE_NAME  = "ISS";
static constexpr const char* SAMPLE_LINE1 = "1 25544U 98067A   14020.93268519  .00009878  00000-0  18200-3 0  5082";
static constexpr const char* SAMPLE_LINE2 = "2 25544  51.6498 109.4756 0003572  55.9686 274.8005 15.49815350868473";
static constexpr double SAMPLE_START = 1390369815 - 60;   // 22.01.2014 06:49 MEZ, eine Minute vor einem sichtbaren Überflug über Berlin
