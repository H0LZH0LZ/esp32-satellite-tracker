# Satellite Tracker

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

Satellite tracker for the **LILYGO T-Display-S3**: it shows where the ISS and other satellites
are in the sky right now and when the next pass is due. The device calculates the orbit itself.

![ISS pass in time lapse](docs/readme/ueberflug-en.gif)

**[Project page with browser installation](https://h0lzh0lz.github.io/esp32-satellite-tracker/?lang=en)** · **[Demo](https://h0lzh0lz.github.io/esp32-satellite-tracker/demo/?lang=en)**

> **Status:** preview, the firmware has not been tested on the board yet. Until the device has loaded its own orbit data
> it uses labelled **sample data** from late December 2026. The plan is in the [project brief](STARTAUFTRAG.md) (German).

## Features

| Sky radar | Next pass |
|---|---|
| ![Sky radar](docs/readme/radar-en.png) | ![Countdown](docs/readme/ueberflug-en.png) |
| **World map** | **List** |
| ![World map](docs/readme/weltkarte-en.png) | ![List](docs/readme/liste-en.png) |

- **Sky radar:** north is up and east is right, as on a map. The rim is the horizon, the centre is the point above you.
- **World map:** position and ground track of the satellite, day and night, the sun (yellow) and your location (red).
  Inside the yellow circle it is above the horizon.
- **List:** the next seven passes of all selected satellites with start, highest elevation and direction, star = visible.
- **Track colours:** yellow is visible to the naked eye, green is sunlit but the sky is too bright or the satellite too low, blue is in Earth's shadow.
- **Visible** means the satellite is sunlit and at least 10° high while the sun is at least 6° below the horizon.
- **Auto mode:** always shows the satellite that is passing over now or comes next.
- The countdown blinks for five minutes before a visible pass.

## Installation

**Quick start:** two pages for printing, [English](docs/Quick-start.pdf) and [German](docs/Schnellstart.pdf)

- **In the browser (easiest):** open the [project page](https://h0lzh0lz.github.io/esp32-satellite-tracker/?lang=en#install) in Chrome or Edge on a PC, connect the board, “Install firmware”. When updating, leave the erase box unticked to keep your settings.
- **Arduino IDE:** unpack [SatelliteTracker.zip](https://h0lzh0lz.github.io/esp32-satellite-tracker/arduino/SatelliteTracker.zip), open `SatelliteTracker/SatelliteTracker.ino`. Install “esp32 by Espressif” in the Boards Manager (checked with 3.3.12) and *LovyanGFX* 1.3.1 in the Library Manager. Board *LilyGo T-Display-S3*, *USB CDC On Boot*: *Enabled*, upload.
- **PlatformIO:** clone the repository, then `pio run -t upload`.

Board not detected? Hold `BOOT`, press `RST`, release `BOOT` and try again.

### Set up

1. On first start the device opens the Wi-Fi **Satelliten-Tracker** and shows it on the display.
2. Join it with your phone. The settings page usually opens by itself, otherwise go to `http://192.168.4.1`.
3. Pick and save your own network under **Wi-Fi**. Up to 8 networks are possible, the device picks the strongest.
4. Back in your home network open `http://satellite-tracker.local` and set the **location**. Until then it is Berlin.

## Operation

| Button | short press | long press |
|---|---|---|
| KEY | next view | auto mode on and off, 2 seconds: red light |
| BOOT | next satellite | Wi-Fi info, opens the setup Wi-Fi for 5 minutes |

### Settings in the browser

In your home network at `http://satellite-tracker.local`, in the setup Wi-Fi at `http://192.168.4.1`. Without a board you can try everything in the [demo](https://h0lzh0lz.github.io/esp32-satellite-tracker/demo/?lang=en). Several boards on the same network number themselves: the first is called `satellite-tracker-1.local`, the second `satellite-tracker-2.local`. The first one also answers to `satellite-tracker.local`.

| Setting | Meaning | Default |
|---|---|---|
| Satellites | up to twelve, each on or off, more by catalogue number (NORAD) | six, see [Satellites](#satellites) |
| Auto mode | always shows the satellite passing over or coming next | off |
| Location | place search or latitude, longitude and elevation in metres | Berlin |
| Time zone | daylight saving time changes by itself | Europe/Berlin |
| Minimum elevation above the horizon | 0 to 80°; lower passes are skipped | 10° |
| Visible passes only | shows only what the naked eye can see | off |
| Blink beforehand | 0 to 30 minutes before a visible pass | 5 minutes |
| Colours | dark, light or automatic (light while the sun is up) | dark |
| Red light for outdoors | protects eyes that have adapted to the dark | off |
| Brightness | 5 to 100 % | 80 % |
| Units | kilometres or miles | kilometres |
| Rotate the picture by 180° | for the USB socket on the other side | off |

Settings take effect at once and are saved. The Wi-Fi is kept even when you reset.

**Wi-Fi:** up to 8 networks can be saved, the board picks the strongest. The ESP32 only supports 2.4 GHz. You can set a password for the setup Wi-Fi (8 to 63 characters). Forgotten? Long-press `BOOT`, the display shows it.

**Security:** the page has no password of its own: anyone on the same Wi-Fi can change the settings. It never shows saved Wi-Fi passwords.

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

## Hardware

You only need the [LILYGO T-Display-S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) and a USB-C data cable, no wiring. The AMOLED, Pro and Long versions are **not suitable**, they have different displays. The touch version should work, but the touch screen is not used.

| | |
|---|---|
| Chip | ESP32-S3R8, 16 MB flash, 8 MB PSRAM |
| Display | 1.9″ LCD, ST7789, 320 × 170 pixels, 8-bit parallel bus |
| Data D0 to D7 | GPIO 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | GPIO 8 / 9 / 7 / 6 / 5 |
| Backlight / display power | GPIO 38 / 15 |
| Buttons BOOT / KEY | GPIO 0 / 14 |

## How it works

The device calculates the orbits itself using the **SGP4** model. Only time and orbit data come from the internet.

### When is a pass visible?

When the satellite is bright enough, in sunlight and at least 10° high while the sun is at least 6° below your horizon.

### One code for everything

Orbit maths and drawing code know nothing about Wi-Fi or Arduino. The same code runs on the board, in the tests on a PC and as WebAssembly in the demo. On the board one core calculates and the other draws, so the display never stalls.

## Troubleshooting

| Problem | Remedy |
|---|---|
| No port shows up during installation | Use a data cable, not a charging cable. Hold `BOOT`, press `RST` briefly, release `BOOT` and try again. |
| Display stays dark after installation | Unplug the board and plug it back in. If that does not help, check the brightness on the web page. |
| The display says “SAMPLE” | No fresh orbit data has been loaded yet. The device needs Wi-Fi with internet access for that. The log on the web page shows the reason. |
| `satellite-tracker.local` does not work | Not every network supports such names. Hold `BOOT` and the display shows the IP address. |
| Wi-Fi lost, for example after changing the router | The setup Wi-Fi opens by itself after a short while, otherwise hold `BOOT`. |
| Wrong times or passes | Check location and time zone, then the age of the orbit data. |
| “No pass within 3 days” | Lower the minimum elevation or turn off “Visible passes only”. Hubble can never be seen in the north. |
| Your home network is not in the list | The ESP32 only supports 2.4 GHz. Check on the router whether this band is switched on. |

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

### Structure

| Path | Content |
|---|---|
| `sat_tracker/` | firmware: `orbit` and `sgp4/` orbit maths, `planner` passes, `view`, `gfx`, `worldmap.h` display, `gp` and `fetch` orbit data, `fleet` satellite list, `net` Wi-Fi, `web` and `api` interface, `store` storage, `board.h` pins |
| `web/` | device page, demo, project page, ESP Web Tools |
| `emu/` | calculation and display as WebAssembly for the demo |
| `tests/`, `tools/` | comparison with Vallado and Skyfield, building pages, map, fonts and pictures |

### Version

The first digit shows the status: `0` not yet tested on the board, `1` tested, `2` tested and based on someone else’s project. The middle one counts larger changes, the last one smaller ones. It counts by itself: every commit that changes code or web pages raises it by one, pure text and documentation changes do not. For a larger change, set the base version `FIRMWARE_VERSION` in `sat_tracker/config.h` by hand, for example to `1.3.0`. `python3 tools/version.py` shows the current number. On the device it is listed under “Status” on the settings page and in the Wi-Fi info on the display (hold `BOOT`).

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
