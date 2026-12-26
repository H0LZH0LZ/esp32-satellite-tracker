# Satellite Tracker

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

Satellite tracker for the **LILYGO T-Display-S3**: it shows where the ISS and other satellites
are in the sky right now and when the next pass is due. The device calculates the orbit itself.

![ISS pass in time lapse](docs/img/ueberflug-en.gif)

**[Project page with browser installation](https://h0lzh0lz.github.io/esp32-satellite-tracker/?lang=en)** · **[Demo](https://h0lzh0lz.github.io/esp32-satellite-tracker/demo/?lang=en)**

> **Status:** preview, the firmware has not been tested on the board yet. Until the device has loaded its own orbit data
> it uses labelled **sample data** from late December 2026. The plan is in the [project brief](STARTAUFTRAG.md) (German).

## Features

| Sky radar | Next pass |
|---|---|
| ![Sky radar](docs/img/radar-en.png) | ![Countdown](docs/img/ueberflug-en.png) |
| **World map** | **List** |
| ![World map](docs/img/weltkarte-en.png) | ![List](docs/img/liste-en.png) |

- **Sky radar:** north is up and east is right, as on a map. The rim is the horizon, the centre is the point above you.
- **World map:** position and ground track of the satellite, day and night, the sun (yellow) and your location (red).
  Inside the yellow circle it is above the horizon.
- **List:** the next seven passes of all selected satellites with start, highest elevation and direction, star = visible.
- **Track colours:** yellow is visible to the naked eye, green is sunlit but the sky is too bright or the satellite too low, blue is in Earth's shadow.
- **Visible** means the satellite is sunlit and at least 10° high while the sun is at least 6° below the horizon.
- **Auto mode:** always shows the satellite that is passing over now or comes next.
- The countdown blinks for five minutes before a visible pass.

## Installation

1. Install the firmware from the [project page](https://h0lzh0lz.github.io/esp32-satellite-tracker/?lang=en#install) (Chrome or Edge on a PC). On first start the device opens the Wi-Fi **Satelliten-Tracker** and shows it on the display.
2. Join it with your phone. The settings page usually opens by itself, otherwise go to `http://192.168.4.1`.
3. Pick and save your own network under **Wi-Fi**. Up to 8 networks are possible, the device picks the strongest.
4. Back in your home network open `http://satellite-tracker.local` and set the **location**. Until then it is Berlin.

## Operation

| Button | short press | long press |
|---|---|---|
| KEY | next view | auto mode on and off, 2 seconds: red light |
| BOOT | next satellite | Wi-Fi info, opens the setup Wi-Fi for 5 minutes |

### Web page of the device

- Live picture of the display with the buttons BOOT and KEY
- Select, add and remove satellites, with next pass and age of the orbit data
- Location by place search ([Open-Meteo](https://open-meteo.com), asked by the browser) or coordinates, time zone
- Minimum elevation, visible passes only, warning time
- Dark, light or automatic colours, red light for outdoors, brightness, km or miles, rotated picture
- Wi-Fi, status, log, reset

The page has no password: anyone in your home network can change the settings. It never shows Wi-Fi passwords.

## Satellites

| Satellite | Number | naked eye | |
|---|---|---|---|
| ISS | 25544 | yes | space station |
| Tiangong | 48274 | yes | Chinese space station |
| Hubble | 20580 | yes | never rises above the horizon north of about 51° latitude |
| Meteor M2-4 | 59051 | no | weather images on 137 MHz |
| SO-50 | 27607 | no | amateur radio, FM |
| RS-44 | 44909 | no | amateur radio, linear transponder |

Up to twelve are possible. Add more by catalogue number on the web page of the device.

## Orbit data

It comes as CSV from [CelesTrak](https://celestrak.org), at most twice a day per satellite, and is kept in flash.
After errors the device waits longer and longer, even across restarts, so that CelesTrak does not block the address.
The display shows the age of the data: yellow from 7 days, red from 21 days.

## Accuracy

| Compared with | largest deviation |
|---|---|
| Vallado's test data, 33 satellites, 667 points | 0.1 mm |
| Skyfield, direction and elevation in the sky | 0.014° |
| Skyfield, 154 passes: rise and set | 1.3 s |
| Skyfield, visible time window | 0.5 s |

This is the calculation error. Ageing orbit data adds to it, for the ISS several seconds after only a few days.

## Building it yourself

```
pip install -r requirements.txt
pio run -t upload               # firmware to the board
bash tests/run.sh               # check orbit maths and views
python3 tools/build_pages.py    # after changes in web/: device page and demo (build/demo/index.html)
node tests/test_demo.js         # check the demo in Chromium (Playwright)
python3 tools/build_site.py     # project page with installer: site/
node tests/test_site.js         # check project page and firmware files
python3 tools/make_preview.py   # images on this page
```

GitHub Actions tests and builds everything on each push to `main` and publishes the project page.

## Origin and licenses

Own code: [MIT](LICENSE).

| What | Source | Licence |
|---|---|---|
| SGP4 core | [Sgp4-Library](https://github.com/Hopperpop/Sgp4-Library) by Hopperpop after David Vallado, [with two fixes](sat_tracker/sgp4/HERKUNFT.md) (German) | MIT |
| Wi-Fi, structure and design of the web pages, buttons, display configuration | [esp32-DigitalRain-Matrix](https://github.com/H0LZH0LZ/esp32-DigitalRain-Matrix), [esp32-mini-cpu](https://github.com/H0LZH0LZ/esp32-mini-cpu) | MIT |
| Display driver | [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | MIT / BSD |
| Orbit data | [CelesTrak](https://celestrak.org) | – |
| Land outlines of the world map | [Natural Earth](https://www.naturalearthdata.com) | public domain |
| Place search | [Open-Meteo](https://open-meteo.com), data from [GeoNames](https://www.geonames.org) | CC BY 4.0 |
| Web page font | [Raleway](https://github.com/impallari/Raleway) | [SIL OFL 1.1](web/font-OFL.txt) |
| Display font | [B612](https://github.com/polarsys/b612) | [SIL OFL 1.1](sat_tracker/LICENSE.B612) |
| Browser installation | [ESP Web Tools](https://github.com/esphome/esp-web-tools) with German texts added | [Apache 2.0](web/ewt/LICENSE) |
| Test data | Vallado's SGP4 test cases from [python-sgp4](https://github.com/brandon-rhodes/python-sgp4), reference values from [Skyfield](https://rhodesmill.org/skyfield/) | MIT |
| Appearance | [esp32-air-traffic-monitor](https://github.com/H0LZH0LZ/esp32-air-traffic-monitor), as a model only, no code used | – |
| Idea for the views | [Satellite Tracker](https://github.com/HB9IIU/ESP32_S3_INTEGRATED_DISPLAY_SAT_TRACKER) by HB9IIU, no code or images used | – |
