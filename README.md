# Satelliten-Tracker

🇩🇪 **Deutsch** · 🇬🇧 [English](README.en.md)

Satelliten-Tracker für das **LILYGO T-Display-S3**: Er zeigt, wo die ISS und andere Satelliten
gerade am Himmel stehen und wann der nächste Überflug kommt. Die Bahn berechnet das Gerät selbst.

![Überflug der ISS im Zeitraffer](docs/readme/ueberflug.gif)

**[Projektseite mit Installation im Browser](https://h0lzh0lz.github.io/esp32-satellite-tracker/?lang=de)** · **[Demo](https://h0lzh0lz.github.io/esp32-satellite-tracker/demo/?lang=de)**

> **Stand:** Vorschau, die Firmware ist noch nicht am Board getestet. Bis das Gerät eigene Bahndaten geladen hat,
> rechnet es mit gekennzeichneten **Beispieldaten** von Ende Dezember 2026. Der Plan steht im [Startauftrag](STARTAUFTRAG.md).

## Funktionen

| Himmelsradar | Nächster Überflug |
|---|---|
| ![Himmelsradar](docs/readme/radar.png) | ![Countdown](docs/readme/ueberflug.png) |
| **Weltkarte** | **Liste** |
| ![Weltkarte](docs/readme/weltkarte.png) | ![Liste](docs/readme/liste.png) |

- **Himmelsradar:** Norden oben, Osten rechts wie auf einer Landkarte. Der Rand ist der Horizont, die Mitte der Punkt über dir.
- **Weltkarte:** Ort und Bodenspur des Satelliten, Tag und Nacht, Sonne (gelb) und dein Standort (rot).
  Innerhalb des gelben Kreises steht er über dem Horizont.
- **Liste:** die nächsten sieben Überflüge aller gewählten Satelliten mit Beginn, größter Höhe und Richtung, Stern = sichtbar.
- **Farben der Bahn:** Gelb ist mit bloßem Auge sichtbar, Grün von der Sonne beschienen, aber bei zu hellem Himmel oder zu tief, Blau im Erdschatten.
- **Sichtbar** heißt: Der Satellit ist beschienen, steht mindestens 10° hoch und die Sonne mindestens 6° unter dem Horizont.
- **Auto-Modus:** zeigt immer den Satelliten, der als Nächstes kommt oder gerade überfliegt.
- Fünf Minuten vor einem sichtbaren Überflug blinkt der Countdown.

## Installation

**Schnellstart:** zwei Seiten zum Ausdrucken, [Deutsch](docs/Schnellstart.pdf) und [Englisch](docs/Quick-start.pdf)

- **Im Browser (am einfachsten):** [Projektseite](https://h0lzh0lz.github.io/esp32-satellite-tracker/?lang=de#install) in Chrome oder Edge am PC öffnen, Board anschließen, „Firmware installieren“. Bei einem Update das Löschen nicht ankreuzen, dann bleiben die Einstellungen erhalten.
- **Arduino IDE:** [SatelliteTracker.zip](https://h0lzh0lz.github.io/esp32-satellite-tracker/arduino/SatelliteTracker.zip) entpacken, `SatelliteTracker/SatelliteTracker.ino` öffnen. Im Boardverwalter „esp32 by Espressif“ installieren (geprüft mit 3.3.12), im Bibliotheksverwalter *LovyanGFX* 1.3.1. Board *LilyGo T-Display-S3*, *USB CDC On Boot*: *Enabled*, hochladen.
- **PlatformIO:** Repository klonen, dann `pio run -t upload`.

Board nicht erkannt? `BOOT` halten, `RST` drücken, `BOOT` loslassen und neu versuchen.

### Einrichten

1. Beim ersten Start öffnet das Gerät das WLAN **Satelliten-Tracker** und zeigt es auf dem Display an.
2. Mit dem Handy verbinden. Die Einstellungsseite öffnet sich meist von selbst, sonst `http://192.168.4.1` aufrufen.
3. Unter **WLAN** das eigene Netz auswählen und speichern. Bis zu 8 Netze sind möglich, das Gerät nimmt das stärkste.
4. Zurück im Heimnetz `http://satellite-tracker.local` öffnen und den **Standort** einstellen. Bis dahin gilt Berlin.

## Bedienung

| Taste | kurz | lang |
|---|---|---|
| KEY | nächste Ansicht | Auto-Modus ein und aus, 2 Sekunden: Rotlicht |
| BOOT | nächster Satellit | WLAN-Info, öffnet das Setup-WLAN für 5 Minuten |

### Einstellungen im Browser

Im Heimnetz unter `http://satellite-tracker.local`, im Setup-WLAN unter `http://192.168.4.1`. Ohne Board kannst du alles in der [Demo](https://h0lzh0lz.github.io/esp32-satellite-tracker/demo/?lang=de) ausprobieren. Mehrere Boards im selben Netz nummerieren sich selbst: Das erste heißt `satellite-tracker-1.local`, das zweite `satellite-tracker-2.local`. Auf `satellite-tracker.local` hört das erste.

| Einstellung | Bedeutung | Standard |
|---|---|---|
| Satelliten | bis zu zwölf, einzeln an oder aus, weitere über die Katalognummer (NORAD) | sechs, siehe [Satelliten](#satelliten) |
| Auto-Modus | zeigt immer den Satelliten, der überfliegt oder als Nächstes kommt | aus |
| Standort | Ortssuche oder Breite, Länge und Höhe in Metern | Berlin |
| Zeitzone | Sommerzeit stellt sich von selbst um | Europe/Berlin |
| Mindesthöhe über dem Horizont | 0 bis 80°; flachere Überflüge werden ausgelassen | 10° |
| Nur sichtbare Überflüge | zeigt nur, was man mit bloßem Auge sehen kann | aus |
| Vorher blinken | 0 bis 30 Minuten vor einem sichtbaren Überflug | 5 Minuten |
| Farben | dunkel, hell oder automatisch (hell, solange die Sonne scheint) | dunkel |
| Rotlicht für draußen | schont die an die Dunkelheit gewöhnten Augen | aus |
| Helligkeit | 5 bis 100 % | 80 % |
| Einheiten | Kilometer oder Meilen | Kilometer |
| Bild um 180° drehen | für die USB-Buchse auf der anderen Seite | aus |

Einstellungen wirken sofort und werden gespeichert. Das WLAN bleibt auch beim Zurücksetzen erhalten.

**WLAN:** Bis zu 8 Netze lassen sich speichern, das Board nimmt das stärkste. Der ESP32 kann nur 2,4 GHz. Für das Setup-WLAN kannst du ein Passwort festlegen (8 bis 63 Zeichen). Vergessen? `BOOT` lang drücken, das Display zeigt es an.

**Sicherheit:** Die Seite hat kein eigenes Passwort: Wer im selben WLAN ist, kann die Einstellungen ändern. Gespeicherte WLAN-Passwörter zeigt sie nie an.

## Satelliten

| Satellit | Nummer | mit bloßem Auge | |
|---|---|---|---|
| ISS | 25544 | ja | Raumstation |
| Tiangong | 48274 | ja | chinesische Raumstation |
| Hubble | 20580 | ja | steigt nördlich von etwa 51° Breite nie über den Horizont |
| Meteor M2-4 | 59051 | nein | Wetterbilder auf 137 MHz |
| SO-50 | 27607 | nein | Amateurfunk, FM |
| RS-44 | 44909 | nein | Amateurfunk, Lineartransponder |

Bis zu zwölf sind möglich. Weitere lassen sich auf der Webseite des Geräts über ihre Katalognummer hinzufügen.

## Bahndaten

Sie kommen als CSV von [CelesTrak](https://celestrak.org), je Satellit höchstens zweimal am Tag, und bleiben im Flash.
Bei Fehlern wartet das Gerät immer länger, auch über einen Neustart hinweg, damit CelesTrak die Adresse nicht sperrt.
Das Alter der Daten steht auf dem Display: ab 7 Tagen gelb, ab 21 Tagen rot.

## Genauigkeit

| Vergleich | größte Abweichung |
|---|---|
| Prüfdaten von Vallado, 33 Satelliten, 667 Punkte | 0,1 mm |
| Skyfield, Richtung und Höhe am Himmel | 0,014° |
| Skyfield, 154 Überflüge: Auf- und Untergang | 1,3 s |
| Skyfield, sichtbares Zeitfenster | 0,5 s |

Das ist der Rechenfehler. Dazu kommt die Alterung der Bahndaten, bei der ISS schon nach wenigen Tagen mehrere Sekunden.

## Hardware

Gebraucht wird nur das [LILYGO T-Display-S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) und ein USB-C-Datenkabel, zu verdrahten ist nichts. **Nicht geeignet** sind die Versionen AMOLED, Pro und Long, sie haben andere Displays. Die Touch-Version sollte gehen, der Touchscreen wird aber nicht benutzt.

| | |
|---|---|
| Chip | ESP32-S3R8, 16 MB Flash, 8 MB PSRAM |
| Display | 1,9″-LCD, ST7789, 320 × 170 Pixel, 8-Bit-Parallelbus |
| Daten D0 bis D7 | GPIO 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | GPIO 8 / 9 / 7 / 6 / 5 |
| Hintergrundlicht / Display-Strom | GPIO 38 / 15 |
| Tasten BOOT / KEY | GPIO 0 / 14 |

## Technik

Das Gerät berechnet die Bahnen selbst mit dem Modell **SGP4**. Aus dem Internet kommen nur Uhrzeit und Bahndaten.

### Wann ist ein Überflug sichtbar?

Wenn der Satellit hell genug ist, von der Sonne beschienen wird und mindestens 10° hoch steht, während die Sonne für dich mindestens 6° unter dem Horizont ist.

### Ein Code für alles

Bahnrechnung und Zeichencode kennen kein WLAN und kein Arduino. Derselbe Code läuft auf dem Board, in den Tests am PC und als WebAssembly in der Demo. Auf dem Board rechnet ein Kern, der andere zeichnet, damit die Anzeige nie stockt.

## Fehlersuche

| Problem | Abhilfe |
|---|---|
| Bei der Installation erscheint kein Anschluss | Datenkabel statt Ladekabel verwenden. `BOOT` gedrückt halten, `RST` kurz drücken, `BOOT` loslassen und erneut versuchen. |
| Display bleibt nach der Installation dunkel | Board ab- und wieder anstecken. Hilft das nicht, die Helligkeit auf der Webseite prüfen. |
| Auf dem Display steht „BEISPIEL“ | Es sind noch keine frischen Bahndaten geladen. Dafür braucht das Gerät WLAN mit Internet. Den Grund zeigt das Protokoll auf der Webseite. |
| `satellite-tracker.local` geht nicht | Nicht jedes Netz unterstützt solche Namen. `BOOT` lang drücken, dann zeigt das Display die IP-Adresse. |
| Kein WLAN mehr, etwa nach einem neuen Router | Nach kurzer Zeit öffnet sich das Setup-WLAN von selbst, sonst `BOOT` lang drücken. |
| Falsche Zeiten oder Überflüge | Standort und Zeitzone prüfen, danach das Alter der Bahndaten. |
| „Kein Überflug in 3 Tagen“ | Mindesthöhe verringern oder „Nur sichtbare Überflüge“ ausschalten. Hubble ist im Norden nie zu sehen. |
| Das Heimnetz erscheint nicht in der Liste | Der ESP32 kann nur 2,4 GHz. Am Router prüfen, ob dieses Band eingeschaltet ist. |

## Selbst bauen

```
pip install -r requirements.txt
pio run -t upload               # Firmware auf das Board
bash tests/run.sh               # Bahnrechnung und Ansichten prüfen
python3 tools/build_pages.py    # nach Änderungen in web/: Seite des Geräts und Demo (build/demo/index.html)
node tests/test_demo.js         # Demo in Chromium prüfen (Playwright)
python3 tools/build_site.py     # Projektseite samt Installer: site/
node tests/test_site.js         # Projektseite und Firmware-Dateien prüfen
python3 tools/make_preview.py   # Bilder dieser Seite
```

GitHub Actions prüft und baut alles bei jedem Push auf `main` und veröffentlicht die Projektseite.

### Aufbau

| Pfad | Inhalt |
|---|---|
| `sat_tracker/` | Firmware: `orbit` und `sgp4/` Bahnrechnung, `planner` Überflüge, `view`, `gfx`, `worldmap.h` Anzeige, `gp` und `fetch` Bahndaten, `fleet` Satellitenliste, `net` WLAN, `web` und `api` Schnittstelle, `store` Speicher, `board.h` Pins |
| `web/` | Seite des Geräts, Demo, Projektseite, ESP Web Tools |
| `emu/` | Rechnung und Anzeige als WebAssembly für die Demo |
| `tests/`, `tools/` | Vergleich mit Vallado und Skyfield, Bau der Seiten, Karte, Schriften und Bilder |

### Version

Die erste Stelle zeigt den Stand: `0` noch nicht am Board getestet, `1` getestet, `2` getestet und auf einem fremden Projekt aufgebaut. Die mittlere zählt größere Änderungen, die letzte kleinere. Diese zählt von selbst: Jeder Commit mit einer Änderung an Code oder Webseite erhöht sie um eins, reine Text- und Doku-Änderungen nicht. Für eine größere Änderung setzt man die Grundversion `FIRMWARE_VERSION` in `sat_tracker/config.h` von Hand, zum Beispiel auf `1.3.0`. `python3 tools/version.py` zeigt die aktuelle Nummer. Auf dem Gerät steht sie unter „Status“ auf der Einstellungsseite und in der WLAN-Info auf dem Display (`BOOT` lang).

## Herkunft und Lizenzen

Eigener Code: [MIT](LICENSE).

| Was | Quelle | Lizenz |
|---|---|---|
| SGP4-Rechenkern | [Sgp4-Library](https://github.com/Hopperpop/Sgp4-Library) von Hopperpop nach David Vallado, [mit zwei Korrekturen](sat_tracker/sgp4/HERKUNFT.md) | MIT |
| WLAN, Aufbau und Gestaltung der Webseiten, Tasten, Display-Konfiguration | [esp32-DigitalRain-Matrix](https://github.com/H0LZH0LZ/esp32-DigitalRain-Matrix), [esp32-mini-cpu](https://github.com/H0LZH0LZ/esp32-mini-cpu) | MIT |
| Displaytreiber | [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | MIT / BSD |
| Bahndaten | [CelesTrak](https://celestrak.org) | – |
| Landumrisse der Weltkarte | [Natural Earth](https://www.naturalearthdata.com) | gemeinfrei |
| Ortssuche | [Open-Meteo](https://open-meteo.com), Daten von [GeoNames](https://www.geonames.org) | CC BY 4.0 |
| Schrift der Webseite | [Raleway](https://github.com/impallari/Raleway) | [SIL OFL 1.1](web/font-OFL.txt) |
| Schrift des Displays | [B612](https://github.com/polarsys/b612) | [SIL OFL 1.1](sat_tracker/LICENSE.B612) |
| Installation im Browser | [ESP Web Tools](https://github.com/esphome/esp-web-tools) mit deutschen Texten | [Apache 2.0](web/ewt/LICENSE) |
| Prüfdaten | SGP4-Testfälle von Vallado aus [python-sgp4](https://github.com/brandon-rhodes/python-sgp4), Vergleichswerte aus [Skyfield](https://rhodesmill.org/skyfield/) | MIT |
| Aussehen | [esp32-air-traffic-monitor](https://github.com/H0LZH0LZ/esp32-air-traffic-monitor), nur als Vorbild, kein Code übernommen | – |
| Idee der Ansichten | [Satellite Tracker](https://github.com/HB9IIU/ESP32_S3_INTEGRATED_DISPLAY_SAT_TRACKER) von HB9IIU, kein Code und keine Bilder übernommen | – |
