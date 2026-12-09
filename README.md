<p align="center">
  <img src="docs/public/assets/logo.svg" alt="Hygeia" width="120" />
</p>

<h1 align="center">Hygeia</h1>

<p align="center">
  <a href="https://github.com/giovi321/hygeia/actions/workflows/ci.yml"><img src="https://github.com/giovi321/hygeia/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <a href="https://github.com/giovi321/hygeia/actions/workflows/docs.yml"><img src="https://github.com/giovi321/hygeia/actions/workflows/docs.yml/badge.svg" alt="Docs"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-CC%20BY--NC--SA%204.0-lightgrey.svg" alt="License: CC BY-NC-SA 4.0"></a>
  <img src="https://img.shields.io/badge/ESP--IDF-v6.0.2-red" alt="ESP-IDF v6.0.2">
</p>

<p align="center">
  <a href="https://giovi321.github.io/hygeia/"><img src="https://img.shields.io/badge/Read_the_docs-8E4449?style=for-the-badge&logo=readthedocs&logoColor=white" alt="Read the documentation"></a>
</p>

> **Not a medical device.** Hygeia is a personal reminder tool. Do not rely on it as the only safeguard for medication that must not be missed.

Hygeia is ESP32-S3 firmware for the Waveshare ESP32-S3-Touch-AMOLED-2.16 that reminds you about medicine doses and logs them. Logging a dose is one tap on a tile. At scheduled times the screen shows a full-screen card and plays a chime. It works with no network, no account and no cloud. Wi-Fi and a web UI served by the device are optional.

Tagged releases are published on GitHub. MQTT, Home Assistant discovery and webhooks are built. The documentation is at [giovi321.github.io/hygeia](https://giovi321.github.io/hygeia/); the sources of the pages are in [`docs/src/content/docs`](docs/src/content/docs).

<p align="center">
  <img src="docs/public/assets/mockups/01-home.png" alt="Design mockup of the Home screen" width="280" />
  <img src="docs/public/assets/mockups/06-dose-due.png" alt="Design mockup of the due card" width="280" />
</p>

The images are design mockups, not photos of the board.

<p align="center">
  <img src="docs/public/screenshots/webui-dashboard.png" alt="The web UI dashboard in a desktop browser, with one tile per medicine" width="640" />
</p>

## Why a separate device

I built Hygeia because a phone app made it too easy to put a dose off. An app lets you mark a dose as taken or snooze it from anywhere, even when you are nowhere near the medicines, and that is how doses get missed. Hygeia stays next to the medicines all the time. The reminder shows up where the pills are, so you see it when you are standing in front of them and log the dose there.

The board is small and cheap. It runs on its own battery and sleeps when the screen is off, so you can move it around the house without a cable.

It also works for people who do not use a smartphone, older people in particular. Daily use comes down to tapping a tile to log a dose and answering the reminder card when it appears. A carer can do the setup (medicines, times, doses) from a browser through the web UI, which the device serves itself over Wi-Fi. Basic setup also works on the device screen.

Technical users can go further and connect it to MQTT or webhooks to build automations, for example with Home Assistant. See [MQTT](docs/src/content/docs/integrations/mqtt.md), [Home Assistant](docs/src/content/docs/integrations/home-assistant.md) and [Webhooks](docs/src/content/docs/integrations/webhooks.md). The same device should suit both kinds of user, from someone who only taps tiles to someone wiring it into a home automation setup.

## What works today

- Tiles with a code and a colour per medicine, tap to log, 5 second undo
- Full-screen due card with chime, slide to log, swipe to snooze, skip
- Today overview, 7-day and 30-day history, medicine detail with notes and earlier logging
- Add, edit and archive medicines on the device, with an on-screen keyboard that has a Shift key; the dose is optional
- Quick settings and settings: sound, do not disturb, brightness slider, volume, time zone, date and time, and a battery line that shows only the estimate
- Battery percentage with a charging bolt in the top bar, low (15%) and critical (5%) warnings, and a countdown to power off at critical
- PWR key: short press turns the screen on or off, long press opens a power-off confirmation. The device powers on only with the PWR key
- On battery the screen dims after 30 seconds and turns off after 2 minutes, with the CPU in light sleep; touch, the RTC alarm and the PWR key wake it
- Idle clock with burn-in drift
- Clock from the onboard RTC, medicines and log stored on the device flash
- Wi-Fi client and access point modes, switched in quick settings, in Settings, Wi-Fi or in the web UI. QR codes join the access point and open the web UI, and the device answers at `hygeia.local` on a network
- Web UI served by the device: dashboard, medicines, history, log, schedule, settings, Wi-Fi, backup with CSV and JSON export and import, firmware update with automatic rollback, and power off. A browser pairs once with a 6-digit code shown on the screen, and the web UI sets the clock and time zone from the browser
- Wi-Fi turns off after 10 minutes without use on battery, unless Keep Wi-Fi on battery is on
- A REST API that the web UI uses, and nothing else, so everything it does can be done with `curl`

## What does not exist yet

MQTT, Home Assistant discovery and webhooks are set up in the web UI only, not on the device screen. Log entries are edited and deleted in the web UI only, not on the device. A fresh device holds three example medicines that you can edit or archive. See the [Roadmap](docs/src/content/docs/roadmap.md).

## Quick start

Connect the board over USB-C and open the [web flasher](https://giovi321.github.io/hygeia/getting-started/install/) in Chrome or Edge. It installs the latest release from the browser and keeps settings, medicines and the log unless you choose to erase the device.

Without a Web Serial browser, download `hygeia-full.hex` from the [latest release](https://github.com/giovi321/hygeia/releases/latest) and flash it with esptool 5 or later:

```bash
python -m esptool --chip esp32s3 write-flash 0x0 hygeia-full.hex
```

To build from source you need ESP-IDF v6.0.2:

```powershell
& $env:USERPROFILE\esp-idf-v6.0.2\export.ps1
idf.py build
idf.py -p <port> flash
```

On first boot the device shows the "Set the time" screen until you set the date, time and zone. Details are in [Build and flash](docs/src/content/docs/getting-started/flashing.md) and [First boot](docs/src/content/docs/getting-started/first-boot.md).

To reach the web UI, pull down quick settings and tap the Access point tile, join the network shown by the QR code, open the address shown next, and pair the browser with the code the device shows. See [Wi-Fi setup](docs/src/content/docs/getting-started/wifi.md) and [Web UI](docs/src/content/docs/user-guide/web-ui.md). The first install of this firmware has to be done over USB, because the bootloader has rollback enabled. The web UI serves plain HTTP on the local network by design, protected by pairing, the `X-Hygeia` header and a host allow-list, so use it on a network you trust. The firmware update download from GitHub uses HTTPS. See the [security notes](docs/src/content/docs/reference/security.md).

Release build, without the serial debug console:

```bash
idf.py -B build-rel -D SDKCONFIG=build-rel/sdkconfig -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.release" build
```

## Hardware

| Part | Detail |
|---|---|
| Board | Waveshare ESP32-S3-Touch-AMOLED-2.16 |
| MCU | ESP32-S3R8, 8 MB octal PSRAM, 16 MB flash |
| Display | 2.16 inch 480x480 AMOLED (CO5300, QSPI) with capacitive touch |
| PMU, RTC, audio | AXP2101, PCF85063, ES8311 |

## Tech stack

| Component | Technology |
|---|---|
| Firmware | C on ESP-IDF v6.0.2 |
| UI | LVGL 9.6.0 with esp_lvgl_port, hand-written screens |
| Board support | Waveshare registry component 2.0.1 |
| Network | Wi-Fi client and access point, mDNS, HTTP server with a REST API and a WebSocket for live updates, web UI in `web/` |
| Storage | LittleFS for medicines and log, NVS for settings |
| Host tests | plain C with Unity and cJSON, run with `make -C host_tests test` |
| Docs | Astro Starlight in `docs/` |

## Development

```bash
make -C host_tests test
cd docs && npm ci && npm run build
```

The design spec is `design/spec.md` and the board measurements are in `design/hardware-notes.md`. `python tools/webmock.py` serves the web UI against sample data, with no board.

## License

Released under [CC BY-NC-SA 4.0](LICENSE). The project is source-available for non-commercial use and is not open source. Third-party components and their licenses are listed on the [License](docs/src/content/docs/license.md) page.
