# ESP32 Satellite Tracker

🇩🇪 **Deutsch** · 🇬🇧 [English](README.en.md)

Satelliten-Tracker für das **LILYGO T-Display-S3**: Er zeigt, wo die ISS und andere Satelliten
gerade am Himmel stehen und wann der nächste Überflug kommt. Die Bahn berechnet das Gerät selbst.

**[Projektseite mit Installation im Browser](https://h0lzh0lz.github.io/esp32-satellite-tracker/?lang=de)** · **[Demo ohne Board](https://h0lzh0lz.github.io/esp32-satellite-tracker/demo/?lang=de)**

![Überflug der ISS im Zeitraffer](docs/img/ueberflug.gif)

> **Stand:** Vorschau, die Firmware ist noch nicht am Board getestet. Bis das Gerät eigene Bahndaten geladen hat,
> rechnet es mit gekennzeichneten **Beispieldaten** von Ende Dezember 2026.
> Der Plan steht im [Startauftrag](STARTAUFTRAG.md).

| Himmelsradar | Nächster Überflug |
|---|---|
| ![Himmelsradar](docs/img/radar.png) | ![Countdown](docs/img/ueberflug.png) |
| **Weltkarte** | **Liste** |
| ![Weltkarte](docs/img/weltkarte.png) | ![Liste](docs/img/liste.png) |

- **Himmelsradar:** Norden oben, Osten rechts wie auf einer Landkarte. Der Rand ist der Horizont, die Mitte der Punkt über dir.
- **Weltkarte:** Ort und Bodenspur des Satelliten, Tag und Nacht, Sonne (gelb) und dein Standort (rot).
  Innerhalb des gelben Kreises steht er über dem Horizont.
- **Liste:** die nächsten sieben Überflüge aller gewählten Satelliten mit Beginn, größter Höhe und Richtung, Stern = sichtbar.
- **Farben der Bahn:** Gelb ist mit bloßem Auge sichtbar, Grün von der Sonne beschienen, aber bei zu hellem Himmel oder zu tief, Blau im Erdschatten.
- **Sichtbar** heißt: Der Satellit ist beschienen, steht mindestens 10° hoch und die Sonne mindestens 6° unter dem Horizont.
- **Auto-Modus:** zeigt immer den Satelliten, der als Nächstes kommt oder gerade überfliegt.
- Fünf Minuten vor einem sichtbaren Überflug blinkt der Countdown.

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

## Einrichtung

1. Firmware über die [Projektseite](https://h0lzh0lz.github.io/esp32-satellite-tracker/?lang=de#install) aufspielen (Chrome oder Edge am PC). Beim ersten Start öffnet das Gerät das WLAN **Satelliten-Tracker** und zeigt es auf dem Display an.
2. Mit dem Handy verbinden. Die Einstellungsseite öffnet sich meist von selbst, sonst `http://192.168.4.1` aufrufen.
3. Unter **WLAN** das eigene Netz auswählen und speichern. Bis zu 8 Netze sind möglich, das Gerät nimmt das stärkste.
4. Zurück im Heimnetz `http://satellite-tracker.local` öffnen und den **Standort** einstellen. Bis dahin gilt Berlin.

## Webseite des Geräts

- Live-Bild des Displays mit den Tasten BOOT und KEY
- Satelliten wählen, hinzufügen und entfernen, mit nächstem Überflug und Alter der Bahndaten
- Standort über Ortssuche ([Open-Meteo](https://open-meteo.com), fragt der Browser) oder Koordinaten, Zeitzone
- Mindesthöhe, nur sichtbare Überflüge, Vorwarnzeit
- Farben dunkel, hell oder automatisch, Rotlicht für draußen, Helligkeit, km oder Meilen, Bild drehen
- WLAN, Status, Protokoll, Zurücksetzen

Die Seite hat kein Passwort: Jeder im Heimnetz kann die Einstellungen ändern. WLAN-Passwörter zeigt sie nie an.

## Tasten

| Taste | kurz | lang |
|---|---|---|
| KEY | nächste Ansicht | Auto-Modus ein und aus, 2 Sekunden: Rotlicht |
| BOOT | nächster Satellit | WLAN-Info, öffnet das Setup-WLAN für 5 Minuten |

## Bauen und prüfen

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

## Genauigkeit

| Vergleich | größte Abweichung |
|---|---|
| Prüfdaten von Vallado, 33 Satelliten, 667 Punkte | 0,1 mm |
| Skyfield, Richtung und Höhe am Himmel | 0,014° |
| Skyfield, 154 Überflüge: Auf- und Untergang | 1,3 s |
| Skyfield, sichtbares Zeitfenster | 0,5 s |

Das ist der Rechenfehler. Dazu kommt die Alterung der Bahndaten, bei der ISS schon nach wenigen Tagen mehrere Sekunden.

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
