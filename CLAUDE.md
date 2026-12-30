# CLAUDE.md – esp32-satellite-tracker

Satelliten-Tracker für das LILYGO T-Display-S3: Himmelsradar und Countdown bis zum nächsten Überflug.

Der Auftrag mit Ansichten, Datenquelle und Reihenfolge steht in [`STARTAUFTRAG.md`](STARTAUFTRAG.md).
Vor der Arbeit lesen und diesen Stand nach jedem Schritt aktualisieren.

## Stand (2026-12-26): Schritt 1 bis 7 fertig, wartet auf den Test am Board

- **Fertig:** Bahnrechnung (gegen Vallado und Skyfield geprüft), Himmelsradar, Überflug-Countdown, Weltkarte, Liste, sechs Satelliten mit Auto-Modus,
  Bahndaten laden und speichern, WLAN-Einrichtung, Webseite des Geräts mit allen Einstellungen, Demo aus derselben Seite,
  Projektseite mit Installation im Browser, GitHub Actions.
- **Ungeprüft:** Firmware baut, ist aber **noch nicht am Board getestet**. Das betrifft vor allem WLAN, Webserver, Live-Bild,
  Abruf von CelesTrak, Speicherbedarf und Bildrate. Getestet sind am PC der Code ohne Arduino und die Seite in Chromium.
- **Veröffentlichung:** Jeder Push auf `main` baut und veröffentlicht https://h0lzh0lz.github.io/esp32-satellite-tracker/
  (erster Lauf am 26.12.2026 erfolgreich).
- **Nach dem Test am Board:** Hinweis „noch nicht getestet“ in `web/site.html` und beiden READMEs entfernen, Version auf 1.0.0.
- **Offen:** Ergebnis des Tests am Board (Bildrate, Rechenzeit, Speicher, WLAN, Abruf).
- Der Nutzer möchte, dass alle Schritte selbstständig ausgeführt werden, auch die Übernahme nach `main` nach bestandenen Tests.

| Datei | Inhalt |
|---|---|
| `sat_tracker/gp.*` | Bahndaten im CSV-Format lesen |
| `sat_tracker/orbit.*` | Position, Sonnenstand, `PassFinder` (Suche in kleinen Schritten, mit Sichtbarkeitsfenster) |
| `sat_tracker/tracker.*`, `fleet.*` | ein Satellit / alle Satelliten mit Auswahl und Auto-Modus; Ergebnis als `Snapshot` für die Anzeige |
| `Overview` in `fleet.h` | Bodenspur und Überflugliste für Weltkarte und Liste, erst gerechnet, wenn die Hauptsuche fertig ist |
| `sat_tracker/worldmap.h` | Landflächen, erzeugt von `tools/make_map.py` |
| `sat_tracker/presets.h` | Vorauswahl mit Beispieldaten |
| `sat_tracker/planner.*` | wann geladen wird, hält die Regeln von CelesTrak ein |
| `sat_tracker/view.*`, `gfx.*`, `texts.h` | Ansichten, Zeichnen, Texte DE/EN |
| `sat_tracker/settings.*`, `api.*` | Einstellungen, Schnittstelle der Webseite; Firmware und Demo benutzen denselben Code |
| `sat_tracker/fetch.*`, `store.*`, `net.*`, `web.*`, `log.*` | nur Firmware: Abruf, Flash, WLAN, Webserver, Protokoll |
| `web/index.html` | Webseite des Geräts; daraus erzeugt `tools/build_pages.py` `sat_tracker/webpage.h` (mit einchecken) und die Demo |
| `sat_tracker/sgp4/` | fremder Rechenkern mit zwei Korrekturen, siehe `HERKUNFT.md` dort |
| `emu/`, `web/demo.js`, `web/demo.html` | simuliertes Gerät für die Demo `build/demo/index.html` |
| `web/site.html`, `web/manifest.json`, `web/ewt/` | Projektseite und Installer; `tools/build_site.py` stellt alles in `site/` zusammen |
| `.github/workflows/build.yml` | prüft, baut und veröffentlicht |
| `tests/run.sh`, `tests/test_demo.js`, `tests/test_site.js` | Prüfungen am PC und in Chromium |

Erkenntnisse:
- **CelesTrak:** neue Daten höchstens alle 2 Stunden, tatsächlich 2- bis 3-mal am Tag. Zweite Abfrage derselben Daten gibt 403.
  403 und 404 nie wiederholen; ab 50 Fehlern in 2 Stunden wird die Adresse gesperrt. Nur eine Nummer je Abfrage (`CATNR`).
- Seit 11.07.2026 bekommen neue Objekte sechsstellige Nummern, die es nicht als TLE gibt. Darum `FORMAT=CSV`.
- `celestrak.org` ist in der Umgebung „Default“ freigegeben, Verbindungen brechen dort aber oft ab. Aussteller des Zertifikats ist Sectigo.
- Aufgaben: `loop()` zeichnet auf Kern 1; auf Kern 0 laufen `bahn` (rechnet), `laden` (CelesTrak) und `web` (WLAN, Webserver).
  Gerechnet wird unter `fleetLock`, das kann dauern. Die Anzeige liest nur Kopien unter `stateLock` und wartet nie darauf.
- Bildspeicher liegt im PSRAM, sonst fehlt interner Speicher für WLAN und TLS.
- Zeitzonen: Die C-Bibliothek des ESP32 kennt Namen wie `<+03>` nicht, `build_pages.py` ersetzt sie.
- Ortssuche macht der Browser (Open-Meteo), nicht das Gerät.
- NOAA-15, -18 und -19 sind seit 2025 abgeschaltet. Meteor M2-4, SO-50 und RS-44 waren im Dezember 2026 laut Websuche aktiv.
- `bright` in `presets.h`: nur ISS, Tiangong und Hubble sieht man mit bloßem Auge, die anderen gelten nie als sichtbar.
- **Schrift auf dem Display ist Raleway** (Wunsch des Nutzers vom 30.12.2026, einheitlich über alle Projekte), erzeugt von `tools/make_font.py`:
  Versalziffern (`lnum`), alle Ziffern gleich breit, Gradzeichen in 11 px von Hand gezeichnet.
- SGP4 immer mit WGS72 und Modus `i` rechnen, sonst passen die Prüfdaten nicht.
- `double` läuft auf dem S3 in Software;
  die echte Rechenzeit steht nach dem Start im Protokoll und ist noch nicht gemessen.
- Hubble (Bahnneigung 28,5°) steigt nördlich von etwa 51° Breite nie über den Horizont, weiter südlich in Deutschland nur wenige Grad. Der Fall „kein Überflug“ ist also normal.
- „Beginn“ und „Ende“ gelten für den Horizont (0°), die Mindesthöhe für den Höchststand.

## Gemeinsamer Standard (gilt für alle meine ESP-Projekte)

### Hardware: LILYGO T-Display-S3
- ESP32-S3R8, 16 MB Flash, 8 MB PSRAM, 1,9"-LCD ST7789 mit 320×170 Pixeln am 8-Bit-Parallelbus. **Nicht** die AMOLED-, Pro- oder Long-Version.
- Pins:

| Funktion | GPIO |
|---|---|
| Daten D0 bis D7 | 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | 8 / 9 / 7 / 6 / 5 |
| Hintergrundlicht | 38 |
| Display-Strom | 15, muss vor dem Start des Displays HIGH sein |
| Tasten | BOOT = 0, KEY = 14 |
| Akku-Messung | 4 |
| Touch (nur Touch-Version) | SDA 18, SCL 17, INT 16, RST 21 |

- Panel: Breite 170, Offset 35, Farben invertiert, Bustakt 20 MHz. Touch höchstens als Zugabe, alles muss mit den zwei Tasten gehen.

### Meine vorhandenen Projekte als Vorbild
Alle sind öffentlich. Bitte zuerst ansehen und bewährten Code aus den MIT-Projekten übernehmen, statt ihn neu zu erfinden:

| Repository | Was dort abzuschauen ist |
|---|---|
| `H0LZH0LZ/esp32-DigitalRain-Matrix` (MIT) | Schlankster Aufbau: Zeichencode ohne Hardware-Abhängigkeit, derselbe Code als WebAssembly (`emu/`, `tools/build_web.sh`), WLAN mit bis zu 8 Netzen (`FormulaRain/net.*`), Weboberfläche (`web/`, `FormulaRain/web.*`), Demo mit nachgebildeter Schnittstelle (`web/mock-api.js`), LovyanGFX-Konfiguration (`FormulaRain/board.h`, `lgfx_config.h`). Noch nicht am Board getestet. |
| `H0LZH0LZ/esp32-mini-cpu` (MIT) | GitHub Actions für Bau und Veröffentlichung (`.github/workflows/web-flasher.yml`), ESP Web Tools auf Deutsch (`tools/ewt-de/`, `web/ewt/`), Projektseite, Regeln in `CLAUDE.md` |
| `H0LZH0LZ/esp32-textdisplay` | Uhrzeit, Segmentschrift, Demo |
| `H0LZH0LZ/esp32-air-traffic-monitor` (**CC BY-NC-SA 4.0**) | Läuft auf dem Board. Vorbild für Aussehen, Bedienung, Weboberfläche und Projektseite, Protokoll, HTTPS mit Zertifikatsprüfung. **Nur ansehen, keinen Code kopieren:** Er baut auf FlightScnr auf und steht unter dessen Lizenz, die sich nicht mit MIT verträgt. |

Das neue Projekt bleibt trotzdem **eigenständig**: Übernommener Code wird hineinkopiert, es gibt keine Abhängigkeit von einem anderen Repository.

### Firmware
- PlatformIO mit Arduino, feste Versionen. Bewährt sind `espressif32@6.9.0` mit Board `lilygo-t-display-s3` und LovyanGFX 1.3.1.
- Zeichencode vom Rest trennen: Er schreibt in einen RGB565-Bildspeicher (320×170) und kennt weder WLAN noch Arduino. So laufen Board, PC-Tests und Browser-Demo mit demselben Code.
- Netzwerk und Zeichnen dürfen sich nicht blockieren, die Animation muss auch während einer Abfrage flüssig bleiben.
- Schriften mit Umlauten und geglätteten Kanten, nur mit freier Lizenz (z. B. SIL OFL).
- Einstellungen dauerhaft speichern (NVS). Keine Zugangsdaten im Quelltext.
- HTTPS-Zertifikate prüfen, nicht mit `setInsecure()` umgehen.

### Weboberfläche am Gerät
- Ohne bekanntes WLAN öffnet das Gerät ein Setup-WLAN mit Einrichtungsseite unter `http://192.168.4.1`. Bis zu 8 Netze speichern, das stärkste nehmen, Suche nach Netzen in Reichweite, optionales Passwort fürs Setup-WLAN.
- Im Heimnetz erreichbar unter einem Namen mit `.local`.
- Live-Bild des Displays, Status, Einstellungen (wirken sofort und werden gespeichert), Protokoll, Zurücksetzen.
- Zugangsdaten werden nie wieder angezeigt. Für Handys optimiert, Tippflächen mindestens 44 px.

### Projektseite (GitHub Pages)
- Adresse `https://h0lzh0lz.github.io/<repository>/`, gleicher Aufbau und gleiches Aussehen wie meine anderen Projektseiten (Code aus `esp32-mini-cpu`): Kopfleiste, Seitenmenü mit Sprache und Darstellung, aufklappbare Abschnitte, Kacheln, hell/dunkel/automatisch, Schrift Raleway.
- Abschnitte: Projekt, Links & Dokumente, Überblick, Hardware, Installation, Bedienung, Technik, Fehlersuche, Herkunft und Lizenzen.
- **Links & Dokumente** in fester Reihenfolge: Demo, GitHub, Schnellstart (PDF), „Installieren“ (Im Browser, Arduino IDE, PlatformIO), „Vorbilder und Quellen“. Die Demo steht nur dort als Kachel, kein eigener Knopf.
- **Schnellstart:** zweiseitige PDFs `docs/Schnellstart.pdf` und `docs/Quick-start.pdf`, Quelle `docs/schnellstart/`, Schrift Raleway. Ändern sich Bedienung oder Einstellungen: Texte dort anpassen und `node tools/make_schnellstart.js` laufen lassen.
- **Querformat ist Standard** (Wunsch des Nutzers): Grundeinstellung, Demo, Bilder und Anleitungen zeigen das Display quer, USB-Buchse rechts, KEY oben, BOOT unten.
- **Board in Demo und README:** Die Demo bekommt es über `web/board.css` (nur dort, nicht in der Firmware). README-Bilder liegen mit Board in `docs/readme/`: Bild in `docs/img/` ändern, dann `python3 tools/make_board_images.py`.
- **Menü der Einstellungsseite in allen Projekten gleich** (Wunsch des Nutzers, nur die Oszi-Uhr darf abweichen): Sprache, Darstellung, dann „Abschnitte“ mit dem Eigenen des Projekts, danach WLAN, Status, Protokoll, Zurücksetzen, zuletzt „Hilfe“ mit dem Link zur Projektseite.
- **WLAN in allen Projekten gleich:** bis zu 8 Netze, das stärkste zuerst; ist keins erreichbar, öffnet sich das Setup-WLAN von selbst (Passwort einstellbar, das Display zeigt es). Kein Neustart nach Änderungen.
- **Mehrere Boards im selben Netz nummerieren sich** (Wunsch des Nutzers). `names.h/.cpp` ist in allen Projekten dieselbe Datei: `<Name>-1.local`, `-2.local` …, auf `<Name>.local` hört das erste. Änderungen daran in alle Projekte übernehmen; der Test liegt in `esp32-DigitalRain-Matrix/tests/names/`.
- **Board zeichnen:** T-Display-S3 wie auf den Produktfotos: Platine schwarz, blau ist nur der Streifen am Display. Die Zeichnung steckt als SVG in `docs/schnellstart/*.html` und als CSS-Hintergrund der Anzeige auf der Projektseite, von dort kopieren.
- **Tasten am gezeichneten Board** (Wunsch des Nutzers): Auf Projektseite und Demo bedient man BOOT und KEY direkt am gemalten Board, darunter stehen nur zwei Textzeilen und keine Knöpfe. Das macht `tasten.js`, in allen Projekten dieselbe Datei; Änderungen in alle übernehmen. Auf dem Gerät selbst bleiben die Knöpfe, dort ist kein Board gezeichnet.
- **Schnellstart ohne Installationswege:** Schritt 1 verweist nur auf die Links der Projektseite.
- **Links**, die von der Seite wegführen, öffnen einen neuen Tab, Sprünge innerhalb der Seite nicht.
- **Drei Lademöglichkeiten** immer anbieten, in README und Projektseite: im Browser, Arduino IDE, PlatformIO.
- Das ZIP für die Arduino IDE baut `tools/make_arduino.py`. Der Code muss mit Arduino-Core 3.3.x **und** mit dem Core von PlatformIO laufen; GitHub Actions prüft beides.
- **Installation im Browser** mit ESP Web Tools. Bootloader, Partitionen, boot_app0 und Firmware getrennt schreiben (0x0, 0x8000, 0xE000, 0x10000), damit gespeicherte Einstellungen bei einem Update erhalten bleiben.

### Demo-Seite
- Unter `/demo/`: die echte Einstellungsseite des Geräts mit simuliertem Display und den Tasten BOOT und KEY, ohne Board nutzbar.
- Das Display läuft als WebAssembly aus dem unveränderten Zeichencode der Firmware (Zig: `pip install ziglang`, Ziel `wasm32-wasi`).

### Zwei Sprachen
- Deutsch und Englisch für Projektseite, Demo, Weboberfläche, Display-Texte und README (`README.md` und `README.en.md`, gegenseitig verlinkt).
- Umschaltbar im Menü, `?lang=de` und `?lang=en` in der Adresse erzwingen die Sprache. Jede inhaltliche Änderung in beiden Sprachen.
- Code-Kommentare und Commit-Texte auf Deutsch.

### Automatischer Bau und Tests
- GitHub Actions baut bei jedem Push auf `main` Firmware, Demo und Projektseite und veröffentlicht sie.
- Tests am PC ohne Hardware. Vorschaubilder und ein GIF für die README aus dem echten Zeichencode erzeugen.
- Die Webseiten in Chromium prüfen: Handy und Desktop, hell und dunkel, beide Sprachen, keine JavaScript-Fehler.

### Zusammenarbeit
- Antworte auf Deutsch und eher knapp.
- Kleine Schritte: nach jedem lauffähigen Stand committen und mir ein Bild oder die Demo zeigen.
- Ich teste selbst am Board. Schreibe **nie** „am Gerät getestet“, bevor ich es bestätigt habe.
- Dieser Standard kommt in die `CLAUDE.md` des Repositorys, damit er auch in späteren Sitzungen gilt.
- Lizenz MIT, sofern übernommener Code nichts anderes verlangt. Abschnitt „Herkunft und Lizenzen“ mit allen Vorbildern, Bibliotheken, Schriften und Datenquellen.
- Kleine Entscheidungen triffst du selbst und nennst sie kurz. Frage nur, wenn es ohne mich nicht weitergeht.


## Version (gilt für alle ESP-Projekte)
- **Vorne:** `0` = noch nie am Board getestet. Nach dem Test `1` = eigenes Projekt oder `2` = baut auf einem fremden Projekt auf. Umstellen nur, wenn der Nutzer den Test bestätigt hat, die beiden anderen Stellen bleiben dabei. Die Zahl fällt nie zurück, auch wenn später Ungetestetes dazukommt. **Dieses Projekt: `0`, nach dem Test `1`** (eigenes Projekt).
- **Mitte:** größere Änderung, also etwas Neues, das man bemerkt (neuer Stil, neue Ansicht, neue Einstellung). Dafür in der Grundversion `FIRMWARE_VERSION` in `sat_tracker/config.h` die mittlere Stelle um eins erhöhen und die letzte auf `0` setzen. Mehrere Neuerungen, die zusammen hochgeladen werden, zählen einmal.
- **Hinten:** kleinere Änderung (Fehler, Aussehen, Texte). `tools/version.py` zählt sie mit jedem Commit an Code oder Webseite selbst hoch. **Nicht von Hand erhöhen.**
- Im Zweifel ist es eine kleinere Änderung.
- **Nummer sichtbar** (Wunsch des Nutzers): Jede Firmware zeigt ihre Nummer an, auf der Webseite des Geräts unter „Status“ und auf dem Display in der WLAN-Info oder beim Einschalten. Immer `FIRMWARE_VERSION` benutzen, nie eine Zahl von Hand eintragen.
- Commits des automatischen Baus enthalten „neu gebaut“ und zählen nicht. Diese Worte sonst in keiner Commit-Nachricht verwenden.
