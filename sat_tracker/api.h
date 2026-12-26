// Der Teil der Schnittstelle, den Firmware und Demo gemeinsam haben: Satellitenliste als JSON, Befehle, Live-Bild.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "fleet.h"
#include "planner.h"

namespace api {
// {"now":…,"auto":0,"cur":Platz,"max":12,"sats":[{"id","name","bright","data":0 keine|1 Beispiel|2 geladen,"epoch","err",
//   "ok","az","el","state":2 gefunden|3 keiner,"rise","top","set","max","sight","from","to"},…]}
size_t fleetJson(const Fleet& fleet, const Planner* planner, double now, char* out, size_t size);

// cmd: add, remove, select (Katalognummer), bright (Nummer, value 0/1), auto (value 0/1). Antwort ist ein Kürzel für die Seite.
const char* command(Fleet& fleet, const char* cmd, const char* value, const char* on);

// Bild als Folge von (Anzahl 1–255, Farbe RGB565 mit niedrigem Byte zuerst). size muss 3 Bytes je Pixel fassen.
size_t packFrame(const uint16_t* px, int count, uint8_t* out);
}
