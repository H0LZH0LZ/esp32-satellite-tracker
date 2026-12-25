// Feste Vorgaben.
#pragma once
#include <stdint.h>

#define FIRMWARE_VERSION "0.2.0"

static constexpr uint32_t FRAME_MS = 40;                 // 25 Bilder/s
static constexpr const char* TIMEZONE = "CET-1CEST,M3.5.0,M10.5.0/3";   // Mitteleuropa mit Sommerzeit

// Tasten, Zeiten in ms
static constexpr uint32_t BTN_DEBOUNCE_MS  = 30;
static constexpr uint32_t BTN_LONG_MS      = 700;
static constexpr uint32_t BTN_VERY_LONG_MS = 2000;
static constexpr uint32_t BTN_DOUBLE_MS    = 0;          // kein Doppelklick, kurzer Druck wirkt sofort
