// Feste Vorgaben.
#pragma once
#include <stdint.h>

#define FIRMWARE_VERSION "0.4.0"
// Grundversion, die letzte Stelle zählt der Bau selbst hoch: tools/version.py
#ifdef BUILD_VERSION
#define VERSION_TEXT_(x) #x
#define VERSION_TEXT(x) VERSION_TEXT_(x)
#undef FIRMWARE_VERSION
#define FIRMWARE_VERSION VERSION_TEXT(BUILD_VERSION)
#endif

static constexpr const char* AP_NAME  = "Satelliten-Tracker";   // Setup-WLAN
static constexpr const char* HOSTNAME = "satellite-tracker";    // http://satellite-tracker.local
static constexpr uint32_t INFO_MS = 30000;               // WLAN-Info auf dem Display

static constexpr uint32_t FRAME_MS = 40;                 // 25 Bilder/s

// Tasten, Zeiten in ms
static constexpr uint32_t BTN_DEBOUNCE_MS  = 30;
static constexpr uint32_t BTN_LONG_MS      = 700;
static constexpr uint32_t BTN_VERY_LONG_MS = 2000;
static constexpr uint32_t BTN_DOUBLE_MS    = 0;          // kein Doppelklick, kurzer Druck wirkt sofort
