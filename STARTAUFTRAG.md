# Startauftrag: Satelliten-Tracker (`esp32-satellite-tracker`)

Baue mit mir einen Satelliten-Tracker für das **LILYGO T-Display-S3**: Er zeigt, wo ISS und andere Satelliten gerade stehen und wann der nächste Überflug kommt. Es ist ein neues, eigenständiges Projekt und für mich **optional**, also zuerst eine kleine, runde Version.

**Repository:** `H0LZH0LZ/esp32-satellite-tracker` (öffentlich)

## Schon entschieden
- Eigene Neuumsetzung, kein Fork.
- Radar, WLAN-Einrichtung und Weboberfläche orientieren sich im Aussehen an meinem Air Traffic Monitor. Wegen seiner Lizenz (CC BY-NC-SA) wird der Code neu geschrieben, WLAN und Weboberfläche kommen aus dem Formelregen (`esp32-DigitalRain-Matrix`, MIT).
- Die Bahnen berechnet das Gerät selbst. Online braucht es nur die Bahndaten und die Uhrzeit.

## Ansichten

| Ansicht | Inhalt |
|---|---|
| **Himmelsradar** (Hauptansicht) | links runde Himmelskarte: Norden oben, Horizont am Rand, Zenit in der Mitte, Satellit mit Spur und kommender Bahn. Rechts Name, Höhe über dem Horizont, Richtung, Entfernung, Geschwindigkeit. |
| **Nächster Überflug** | Countdown, Beginn, Höchststand und Ende mit Himmelsrichtung, Dauer, Hinweis auf Sichtbarkeit |
| **Weltkarte** | Position, Bodenspur, Tag-Nacht-Grenze, eigener Standort |
| **Liste** | die nächsten Überflüge aller gewählten Satelliten |

**Sichtbar** ist ein Überflug, wenn der Satellit von der Sonne beschienen wird, es am Standort dunkel genug ist und er hoch genug steigt. Solche Überflüge hervorheben, auf Wunsch blinkt die Anzeige kurz vorher.

## Berechnung
- [Sgp4-Library](https://github.com/Hopperpop/Sgp4-Library) von Hopperpop (MIT): Position, Überflugvorhersage und Sichtbarkeit, laut README auf ESP8266 und ESP32 getestet. Beispiele `Sgp4Tracker` und `Sgp4Predictor` liegen bei.
- Bitte prüfen, ob sie auf dem ESP32-S3 und als WebAssembly für die Demo baut.
- Die Vorhersage darf die Anzeige nicht anhalten: im Hintergrund oder in kleinen Schritten rechnen.
- Ergebnisse am PC mit bekannten Werten vergleichen, zum Beispiel mit den SGP4-Prüfdaten von Vallado oder einer zweiten Bibliothek.

## Datenquelle
- **CelesTrak:** `https://celestrak.org/NORAD/elements/gp.php?CATNR=25544&FORMAT=TLE`. Nach meinem Stand ohne Schlüssel, aber mit strengen Regeln gegen häufige Abfragen. Bitte aktuelle Regeln prüfen.
- Bahndaten im Flash speichern und höchstens ein- bis zweimal am Tag laden. Ihr Alter anzeigen und warnen, wenn sie zu alt sind.
- Prüfen, ob die gewünschten Satelliten noch im TLE-Format angeboten werden. Neue Katalognummern mit mehr als fünf Stellen passen dort nicht hinein.
- **Netzwerk der Umgebung:** `celestrak.org` war in meiner bisherigen Umgebung nicht freigegeben. Beantrage die Freigabe, sobald du sie brauchst. Bis dahin mit gekennzeichneten Beispieldaten arbeiten.

**Vorauswahl:** ISS (25544), chinesische Raumstation (48274), Hubble (20580). Dazu Wettersatelliten und Amateurfunksatelliten, deren aktuellen Betrieb du bitte prüfst. Weitere lassen sich über die Katalognummer hinzufügen.

## Bedienung (Vorschlag)

| Taste | kurz | lang |
|---|---|---|
| BOOT | nächster Satellit | WLAN-Info anzeigen, Setup-WLAN öffnen |
| KEY | nächste Ansicht | Auto-Modus: zeigt immer den nächsten Überflug |

## Einstellungen im Browser
- Standort (Ortssuche oder Koordinaten) und Höhe
- Satelliten wählen und über die Nummer hinzufügen
- Mindesthöhe für Überflüge, nur sichtbare anzeigen, Vorwarnzeit
- Zeitzone, km oder Meilen, hell/dunkel, Rotlicht-Modus für draußen, Helligkeit
- Name im Netz: `satellite-tracker.local`

## Vorbild
[ESP32-S3 Satellite Tracker](https://github.com/HB9IIU/ESP32_S3_INTEGRATED_DISPLAY_SAT_TRACKER) von HB9IIU, gebaut für 800×480 mit Touch (Waveshare 5" und 7"). Ansichten und Funktionsumfang sind eine gute Anregung. **Keine Lizenz gefunden, deshalb keinen Code und keine Bilder übernehmen.**

## Demo
Himmelsradar mit echten Berechnungen im Browser aus mitgelieferten Bahndaten (Datum dazuschreiben), Standort wählbar, dazu ein Zeitraffer und ein Knopf „Zum nächsten Überflug springen“.

## Reihenfolge
1. Vorhandene Projekte ansehen, Grundgerüst und `CLAUDE.md` anlegen.
2. SGP4-Bibliothek am PC prüfen: Genauigkeit, Rechenzeit, WebAssembly.
3. Himmelsradar und Countdown für die ISS mit Beispieldaten. Mir zeigen.
4. Bahndaten laden und speichern, mehrere Satelliten, Sichtbarkeit.
5. Firmware mit WLAN und Weboberfläche.
6. Projektseite, Demo, READMEs, automatischer Bau. Danach teste ich am Board.
7. Weltkarte und Liste, falls mir die erste Version gefällt.

**Fertig ist Version 1**, wenn Himmelsradar und Überflug-Countdown für die Vorauswahl laufen, die Berechnung gegen Vergleichswerte geprüft ist, sich die Firmware über die Projektseite installieren lässt und alles in beiden Sprachen vorliegt.

**Beginne jetzt mit Schritt 1 bis 3.**

---
