# ESP32 Satellite Tracker

🇩🇪 **Deutsch** · 🇬🇧 [English](README.en.md)

Satelliten-Tracker für das **LILYGO T-Display-S3**: Er zeigt, wo die ISS und andere Satelliten
gerade am Himmel stehen und wann der nächste Überflug kommt. Die Bahn berechnet das Gerät selbst.

![Überflug der ISS im Zeitraffer](docs/img/ueberflug.gif)

> **Stand:** Vorschau. Himmelsradar und Countdown laufen mit gekennzeichneten **Beispieldaten** von Ende Dezember 2026.
> Das Laden frischer Bahndaten ist eingebaut, braucht aber noch die WLAN-Einrichtung, die als Nächstes folgt.
> Die Firmware baut, ist aber noch nicht am Board getestet.
> Der Plan steht im [Startauftrag](STARTAUFTRAG.md).

| Himmelsradar | Nächster Überflug |
|---|---|
| ![Himmelsradar](docs/img/radar.png) | ![Countdown](docs/img/ueberflug.png) |

- **Himmelsradar:** Norden oben, Osten rechts wie auf einer Landkarte. Der Rand ist der Horizont, die Mitte der Punkt über dir.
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

Bis zu zwölf sind möglich. Weitere lassen sich später im Browser über ihre Katalognummer hinzufügen.

## Bahndaten

Sie kommen als CSV von [CelesTrak](https://celestrak.org), je Satellit höchstens zweimal am Tag, und bleiben im Flash.
Bei Fehlern wartet das Gerät immer länger, auch über einen Neustart hinweg, damit CelesTrak die Adresse nicht sperrt.
Das Alter der Daten steht auf dem Display: ab 7 Tagen gelb, ab 21 Tagen rot.

## Tasten

| Taste | kurz | lang |
|---|---|---|
| KEY | nächste Ansicht | Auto-Modus ein und aus |
| BOOT | nächster Satellit | – |

## Bauen und prüfen

```
pip install platformio==6.2.0 ziglang==0.17.1 pillow
pio run -t upload               # Firmware auf das Board
bash tests/run.sh               # Bahnrechnung und Ansichten prüfen
python3 tools/build_demo.py     # Browser-Demo: build/demo/index.html
node tests/test_demo.js         # Demo in Chromium prüfen (Playwright)
python3 tools/make_preview.py   # Bilder dieser Seite
```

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
| Tasten, Display-Konfiguration | [esp32-DigitalRain-Matrix](https://github.com/H0LZH0LZ/esp32-DigitalRain-Matrix), [esp32-mini-cpu](https://github.com/H0LZH0LZ/esp32-mini-cpu) | MIT |
| Displaytreiber | [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | MIT / BSD |
| Bahndaten | [CelesTrak](https://celestrak.org) | – |
| Schrift | [B612](https://github.com/polarsys/b612) | [SIL OFL 1.1](sat_tracker/LICENSE.B612) |
| Prüfdaten | SGP4-Testfälle von Vallado aus [python-sgp4](https://github.com/brandon-rhodes/python-sgp4), Vergleichswerte aus [Skyfield](https://rhodesmill.org/skyfield/) | MIT |
| Aussehen | [esp32-air-traffic-monitor](https://github.com/H0LZH0LZ/esp32-air-traffic-monitor), nur als Vorbild, kein Code übernommen | – |
| Idee der Ansichten | [Satellite Tracker](https://github.com/HB9IIU/ESP32_S3_INTEGRATED_DISPLAY_SAT_TRACKER) von HB9IIU, kein Code und keine Bilder übernommen | – |
