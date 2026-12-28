# Notifheure XL

<p align="center">
  <img src="docs/notifheure-vue-horloge.jpeg" alt="Notifheure XL: LED matrix clock" width="600">
</p>

[🇫🇷 Français](README.md) · 🇬🇧 English

[![Current version](https://img.shields.io/badge/dynamic/regex?url=https%3A%2F%2Fraw.githubusercontent.com%2Fbyfeel%2FNotifheureXL%2Fmaster%2Fsrc%2FNotifheureXL.ino&search=%23define%20_VERSION%20%22(%5B%5E%22%5D%2B)%22&replace=%241&label=current%20version&color=blue)](https://github.com/byfeel/NotifheureXL/tree/master)
[![Stable release](https://img.shields.io/github/v/release/byfeel/NotifheureXL?label=stable%20release&color=brightgreen)](https://github.com/byfeel/NotifheureXL/releases/latest)

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/D7U82CPNEE)

Notifheure XL is a clock and notification display built on MAX7219 LED matrices, driven by an ESP8266 or an ESP32. It shows the time and displays messages sent by your home automation system over HTTP or MQTT, with Home Assistant auto-discovery.

> The detailed guides are in French. The web interface is available in English, French, German and Spanish.
>
> More information on the blog: [byfeel.info](https://byfeel.info)

## Features

- Clock with automatic daylight saving time (NTP), timer and alarm
- Notifications over HTTP or MQTT: several display zones, animations, history
- Home Assistant: automatic discovery, availability, button triggers
- Web interface: light and dark themes, works on phones, no Internet access needed, optional password
- Updates over WiFi (OTA)
- Optional accessories:
  - LED, relay or Neopixel ring for visual notifications
  - buzzer or DFPlayer MP3 player for sound
  - DHT11 / DHT22 or DS18B20 temperature sensor
  - light sensor for automatic brightness
  - two buttons with single, double and triple click actions

## Supported boards

| Family | Supported | Not supported |
|---|---|---|
| **ESP8266** (4 MB flash) | Wemos / Lolin D1 mini, NodeMCU v2 / v3 | D1 mini Lite, ESP-01 |
| **ESP32** (classic, WROOM-32) | DevKit 30 or 38 pins, ESP32 D1 mini | C3, S2, S3, C6 |

With an ESP32 **WROVER** module, GPIO 16 and 17 are used by the PSRAM, so sound is not available.

## Documentation (in French)

| Guide | Contents |
|---|---|
| [docs/MISE_A_JOUR.md](docs/MISE_A_JOUR.md) | Installing over USB, updating over WiFi, password, supported boards |
| [docs/CABLAGE.md](docs/CABLAGE.md) | Wiring diagrams for every accessory, for ESP8266 and ESP32 |
| [docs/API.md](docs/API.md) | Controlling the Notifheure over HTTP, MQTT and Home Assistant |
| [web/langues/LISEZMOI.md](web/langues/LISEZMOI.md) | Adding a language to the web interface |

The wiring diagrams in [docs/schemas/](docs/schemas/) are easy to follow without reading French: board on the left, accessory on the right, pin names on each wire.

## Quick start

1. Download the files for your board from the [latest release](https://github.com/byfeel/NotifheureXL/releases/latest).
2. Flash them over USB, for example with the [online esptool](https://espressif.github.io/esptool-js/). The commands are in [docs/MISE_A_JOUR.md](docs/MISE_A_JOUR.md#installation-par-usb).
3. Connect to the **`AP-NotifXL`** WiFi network with a phone, then choose your WiFi network.
4. Open the Notifheure's address in a browser. The **Hardware** page opens for the first setup: name, time zone, number of matrices, module type and accessories.

## Latest release: 2.2.1

- Network watchdog: every hour the Notifheure checks internet access and the clock (NTP). On failure it reconnects WiFi and resyncs the clock, and restarts after 3 failures in a row. After a power cut, the clock resyncs once the router is back instead of staying at 00:00
- Humidity correction widened to -10 / +10 %
- Interface 3.3.1

## Previous release: 2.2.0

- Home Assistant: alarm and timer entities, and an automatic `notify` entity (`notify.notifheure_<name>`) for your scripts
- Simultaneous messages are queued and no longer overwrite the one being displayed
- Interface 3.3.0: timer page and a warning banner while no password is set
- Security: resets and restart by POST only, never by MQTT. Forgotten password: reset from the USB terminal at boot
- Change: the MQTT configuration topic was removed; network and MQTT settings are made in `/Config` or over USB

## Release 2.1.1

- 12-hour clock option: hour without leading zero, a dot at the top left for PM, no shift between 9 and 10 (normal and XL display)
- English (UK) or English (US) in the language menu
- ESP8266 WiFi: immediate restart when the radio picks up nothing after a reboot; the AP-NotifXL portal opens only after 10 failed boots in a row
- Fix: an option changed just before a restart was not saved

Version 2.1.0 brought the web interface in four languages, button and memory diagnostics, the relay active low and fixes for ESP32 buttons and updates.

The full history of changes is in the [French README](README.md).
