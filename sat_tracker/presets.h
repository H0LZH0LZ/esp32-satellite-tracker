// Vorauswahl. Die Bahndaten sind echte Daten von CelesTrak und gelten nur, bis das Gerät frische geladen hat.
// Auf dem Display sind sie als BEISPIEL gekennzeichnet.
#pragma once
#include <stdint.h>

struct Preset {
  uint32_t    id;
  const char* name;                       // kurzer Name für das Display
  bool        bright;                     // mit bloßem Auge zu sehen, wenn er in der Sonne steht
  const char* data;                       // Datenzeile zur Kopfzeile GP_HEADER
};

static constexpr const char* GP_HEADER =
  "OBJECT_NAME,OBJECT_ID,EPOCH,MEAN_MOTION,ECCENTRICITY,INCLINATION,RA_OF_ASC_NODE,ARG_OF_PERICENTER,MEAN_ANOMALY,"
  "EPHEMERIS_TYPE,CLASSIFICATION_TYPE,NORAD_CAT_ID,ELEMENT_SET_NO,REV_AT_EPOCH,BSTAR,MEAN_MOTION_DOT,MEAN_MOTION_DDOT\n";

static const Preset PRESETS[] = {
  {25544, "ISS", true,
   "ISS (ZARYA),1998-067A,2026-12-25T16:51:43.133184,15.49996160,.0006647,51.6324,72.1812,167.1757,192.9402,0,U,25544,999,60144,.11918E-3,.6352E-4,0"},
  {48274, "Tiangong", true,
   "CSS (TIANHE),2021-035A,2026-12-25T03:41:36.029472,15.59440846,.00055518,41.4684,241.4549,129.7220,230.4108,0,U,48274,999,32299,.16256648E-3,.12928E-3,0"},
  {20580, "Hubble", true,
   "HST,1990-037B,2026-12-25T15:08:28.828608,15.32689290,.0002354,28.4712,210.1832,109.3769,250.7082,0,U,20580,999,81795,.87985E-4,.3093E-4,0"},
  {59051, "Meteor M2-4", false,           // Wetterbilder auf 137 MHz (LRPT)
   "METEOR-M2 4,2024-039A,2026-12-23T04:35:17.387808,14.22446726,.00069363,98.7301,314.3654,352.2989,7.8081,0,U,59051,999,14613,.5305294E-5,-.32E-6,0"},
  {27607, "SO-50", false,                 // Amateurfunk, FM-Umsetzer
   "SAUDISAT 1C (SO-50),2002-058C,2026-12-24T03:45:36.245664,14.83411264,.0064480,64.5522,261.0680,227.0481,132.5208,0,U,27607,999,29263,.45218E-4,.228E-5,0"},
  {44909, "RS-44", false,                 // Amateurfunk, Lineartransponder
   "RS-44 & BREEZE-KM R/B,2019-096E,2026-12-25T14:59:11.539104,12.79751103,.0218315,82.5199,212.4915,56.9023,305.2829,0,U,44909,999,32683,.52906E-4,.26E-6,0"},
};
static constexpr int PRESET_COUNT = sizeof(PRESETS) / sizeof(PRESETS[0]);
static constexpr double SAMPLE_START = 1798263456 - 60;   // 26.12.2026 06:36 MEZ, eine Minute vor einem sichtbaren Überflug der ISS über Berlin
