// Beispieldaten, bis das Gerät frische Bahndaten laden kann. Auf dem Display als BEISPIEL gekennzeichnet.
// Echte Bahndaten der ISS vom 25.12.2026 (CelesTrak).
// Nur für Zeitpunkte wenige Tage um dieses Datum brauchbar.
#pragma once

static constexpr const char* SAMPLE_NAME  = "ISS";
static constexpr const char* SAMPLE_LINE1 = "1 25544U 98067A   26359.70258256  .00006352  00000+0  11918-3 0  9998";
static constexpr const char* SAMPLE_LINE2 = "2 25544  51.6324  72.1812 0006647 167.1757 192.9402 15.49996160601443";
static constexpr double SAMPLE_START = 1798263456 - 60;   // 26.12.2026 06:36 MEZ, eine Minute vor einem sichtbaren Überflug über Berlin
