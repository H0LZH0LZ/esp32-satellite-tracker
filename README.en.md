# ESP32 Satellite Tracker

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

Satellite tracker for the **LILYGO T-Display-S3**: it shows where the ISS is in the sky right now
and when the next pass is due. The device calculates the orbit itself.

![ISS pass in time lapse](docs/img/ueberflug.gif)

> **Status:** preview. Sky radar and countdown run on labelled ISS **sample data** from 25 December 2026.
> Wi-Fi, current orbit data and more satellites will follow. The firmware builds but has not been tested on the board yet.
> The plan is in the [project brief](STARTAUFTRAG.md) (German).

| Sky radar | Next pass |
|---|---|
| ![Sky radar](docs/img/radar-en.png) | ![Countdown](docs/img/ueberflug-en.png) |

- **Sky radar:** north is up and east is right, as on a map. The rim is the horizon, the centre is the point above you.
- **Track colours:** yellow is visible to the naked eye, green is sunlit but the sky is too bright or the satellite too low, blue is in Earth's shadow.
- **Visible** means the satellite is sunlit and at least 10° high while the sun is at least 6° below the horizon.
- The countdown blinks for five minutes before a visible pass.

## Buttons (provisional)

| Button | short press |
|---|---|
| KEY | next view |
| BOOT | jump to the next pass while sample data is in use |

## Build and test

```
pip install platformio==6.2.0 ziglang==0.17.1 pillow
pio run -t upload               # firmware to the board
bash tests/run.sh               # check orbit maths and views
python3 tools/build_demo.py     # browser demo: build/demo/index.html
node tests/test_demo.js         # check the demo in Chromium (Playwright)
python3 tools/make_preview.py   # images on this page
```

## Accuracy

| Compared with | largest deviation |
|---|---|
| Vallado's test data, 33 satellites, 667 points | 0.1 mm |
| Skyfield, direction and elevation in the sky | 0.014° |
| Skyfield, 154 passes: rise and set | 1.3 s |
| Skyfield, visible time window | 0.5 s |

This is the calculation error. Ageing orbit data adds to it, for the ISS several seconds after only a few days.

## Origins and licences

Own code: [MIT](LICENSE).

| What | Source | Licence |
|---|---|---|
| SGP4 core | [Sgp4-Library](https://github.com/Hopperpop/Sgp4-Library) by Hopperpop after David Vallado, [with two fixes](sat_tracker/sgp4/HERKUNFT.md) (German) | MIT |
| Buttons, display configuration | [esp32-DigitalRain-Matrix](https://github.com/H0LZH0LZ/esp32-DigitalRain-Matrix), [esp32-mini-cpu](https://github.com/H0LZH0LZ/esp32-mini-cpu) | MIT |
| Display driver | [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | MIT / BSD |
| Orbit data | [CelesTrak](https://celestrak.org) | – |
| Font | [B612](https://github.com/polarsys/b612) | [SIL OFL 1.1](sat_tracker/LICENSE.B612) |
| Test data | Vallado's SGP4 test cases from [python-sgp4](https://github.com/brandon-rhodes/python-sgp4), reference values from [Skyfield](https://rhodesmill.org/skyfield/) | MIT |
| Appearance | [esp32-air-traffic-monitor](https://github.com/H0LZH0LZ/esp32-air-traffic-monitor), as a model only, no code used | – |
| Idea for the views | [Satellite Tracker](https://github.com/HB9IIU/ESP32_S3_INTEGRATED_DISPLAY_SAT_TRACKER) by HB9IIU, no code or images used | – |
