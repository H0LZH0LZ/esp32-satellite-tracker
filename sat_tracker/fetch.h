// Lädt die Bahndaten eines Satelliten von CelesTrak, verschlüsselt und mit geprüftem Zertifikat.
#pragma once
#include "gp.h"
#include "planner.h"

// Blockiert bis zu etwa 20 s, darum nur aus der eigenen Task aufrufen. status: HTTP-Status oder Fehlernummer.
Fetch fetchGp(uint32_t id, Elements& out, int& status);
