![DigiFrame HA Banner](images/digiframe-ha-banner.png)

# DigiFrame HA ⏰🏠

A **64×64 HUB75 LED matrix smart display & Home Assistant status panel** running on an ESP32-S3. It turns an inexpensive P2.5 LED matrix into a living smart-home display with a modern 4-tab Web UI, real-time browser matrix capture, 19 auto-discovered Home Assistant entities, prioritized rich alerts, corner status dots, live progress-bar widgets, rotating mini-pages, holiday & custom countdowns, local indoor/outdoor sensors, color-coded calendars, and 64×64 raw image streaming.

[![License: PolyForm Noncommercial](https://img.shields.io/badge/license-PolyForm%20Noncommercial%201.0.0-blue)](LICENSE.md)
[![Firmware](https://img.shields.io/badge/firmware-v2.0.4-ff5078)](firmware/DigiFrame/config.h)
[![Platform](https://img.shields.io/badge/ESP32--S3-HUB75%2064x64-00b4d8)](#hardware--wiring)
[![Home Assistant](https://img.shields.io/badge/Home%20Assistant-MQTT%20Discovery-41bdf5?logo=homeassistant&logoColor=white)](HomeAssistant.md)
[![Upstream](https://img.shields.io/badge/upstream-manoharc07%2FDigiFrame-6e5494?logo=github)](https://github.com/manoharc07/DigiFrame)

> **Fork & Evolution Notice:** **DigiFrame HA** started as a fork of **[DigiFrame by @manoharc07](https://github.com/manoharc07/DigiFrame)** and has grown far beyond the original clock into a dedicated Home Assistant matrix platform. All core hardware scaffolding, HUB75 DMA setup, ambient clock sprites, and the WiFi QR setup portal trace back to **Manohar C ([@manoharc07](https://github.com/manoharc07))** — see [Credits & Upstream](#credits--upstream).

---

## Showcase & Live 64×64 Matrix Capture

<p align="center">
  <img width="860" alt="DigiFrame HA redesigned web dashboard with live 64x64 matrix preview" src="images/ha-webui.png" />
  <br><em>DigiFrame HA v2.0 — Modern 4-tab web dashboard with real-time 64×64 matrix preview, rich alert composer, quick controls, and live telemetry.</em>
</p>

| Clock + Corner Indicators | Rich Doorbell Alert (`notify`) | Live Progress Widget (`widget`) | GIF + Text Overlay (`notify`) |
|:---:|:---:|:---:|:---:|
| <img src="images/ha-demo-clock.png" width="180" alt="Clock face with corner status indicators"> | <img src="images/ha-demo-notify.png" width="180" alt="Rich doorbell alert with red border and emoji"> | <img src="images/ha-demo-widget.png" width="180" alt="3D printer progress bar widget"> | <img src="images/ha-demo-gif-overlay.png" width="180" alt="GIF playback with Welcome Home text overlay"> |
| NTP clock, weather icon & corner status dots | Priority alert with border, bell emoji & auto-TTL | Live progress bar for 3D printer, probes & transit | Animated GIF with crisp text overlay |

### Built-In Live Matrix Preview, PNG Screenshots & WebM Clips
No more photographing LED matrices with camera glare: the dashboard (`http://digiframe.local`) mirrors the live **64×64 HUB75 framebuffer** (`GET /api/frame`, held in PSRAM with **0 bytes** of extra internal DRAM) and also exposes a native **`256×256` LED-dot PNG endpoint (`GET /api/frame.png`)** so Home Assistant's **Generic Camera** can display the live matrix safely over HTTPS & in the mobile Companion App:
- **▶ Live / ↻ Snap** — real-time browser mirror with toggleable **LED-dot look** or crisp square pixel grid
- **📸 PNG** — one-click `512×512` PNG screenshot of whatever is currently on the panel
- **🎬 Rec** — record live WebM video clips straight from the dashboard canvas
- **📱 Home Assistant Live View (`GET /api/frame.png`)** — native `256×256` LED-dot PNG camera feed proxied cleanly into HA dashboards & mobile apps

---

## Web Dashboard Visual Tour (All 4 Tabs)

The entire on-device UI runs from ESP32 PROGMEM with zero external CDN dependencies:

| Media Library & Special Days | Display, Themes & Night Schedules | Network, MQTT, OTA & Live Logs |
|:---:|:---:|:---:|
| <img src="images/ha-webui-media.png" width="280" alt="Media tab showing 22 animated GIF thumbnails, upload, cameo interval, and special days"> | <img src="images/ha-webui-display.png" width="280" alt="Display tab showing 8 theme presets, 7 color pickers, dual night mode schedules, panel tuning, and DST timezone"> | <img src="images/ha-webui-system.png" width="280" alt="System tab showing WiFi, MQTT broker config, OTA firmware upload, reboot, and live logs"> |
| **Media Tab** — Animated GIF thumbnail grid, `c_*.gif` character cameo pool, upload & special-day celebrations | **Display Tab** — 8 instant theme presets, 7 custom color pickers, dual weekday Night Mode schedules, rotation, color order/depth & POSIX DST | **System Tab** — WiFi & HA MQTT setup, WiFi OTA `.bin` updates, remote reboot & live serial-mirrored logs |

---

## What's New vs. Upstream (`manoharc07/DigiFrame`)

| Capability | Upstream `DigiFrame` | **DigiFrame HA (v2.0.4)** |
|---|---|---|
| **Web Dashboard** | Single basic form page | **Modern 4-tab responsive UI** (`Live`, `Media`, `Display`, `System`) + animated GIF grid + telemetry bar |
| **Live Screen Capture** | — (photo only) | **PSRAM shadow framebuffer** + `GET /api/frame` + **Live LED preview, `512×512` PNG & WebM export** |
| **Home Assistant Entities** | 8 basic MQTT entities | **19 MQTT Discovery entities** incl. `light` (power+bri), `theme`, `scene`, `countdown`, `cameos`, `reboot`, `night_active`, diagnostics & `Visit` link |
| **Notifications** | Plain scrolling text (fixed peach color, manual stop) | **6-slot Priority Queue** (`0–2`), auto-TTL, custom colors/bg/border, blinking frame, `wake` override, `tag` clear & GIF overlay |
| **Status Indicator Dots** | — | **4 corner 2×2 px dots** (`indicator/1..4`) with solid/blink & optional Night Mode visibility |
| **Timers, Widgets & Pages** | — | **Compact Clock-Overlay Timer (`timer`)**, **Live Progress Widget** (`widget`) & **rotating carousel pages** (`page`) |
| **Live 64×64 Image Push** | — | **`POST /api/raw` & `/api/image`** (8192-byte RGB565 + caption + TTL + wake) |
| **Calendar Overlay** | — | **Up to 20 multi-day, timed & per-event color-coded HA calendar events** (`POST /api/calendar`) with clean backing strip, accent bar & `<30 min` highlight |
| **Local HA Weather / Temp** | Open-Meteo only | **City Search (Geocoding)** + **HA sensor override (`sensors`)** & **alternating outdoor/indoor footer** |
| **UTF-8 & Pixel-Art Emojis** | ASCII only | **Aligned 3×5 tiny & CP437 umlauts (`Ä Ö Ü ä ö ü ß °`) + crisp tiny `e` + 24 built-in 8×8 emojis** (incl. 14 smart-home icons) + multiline pagination |
| **Themes & Localization** | Fixed colors, EN only, 12h, fixed TZ offset | **8 Theme Presets**, 7 color pickers, **EN/DE**, 12/24h, **automatic POSIX DST timezones** |
| **Night Mode & Display Off** | Fixed single schedule (min brightness 1) | **2 independent weekday schedules**, HA override + **full panel blanking** (`light.digiframe_display`) |
| **Hardware Panel Tuning** | Compile-time rotation/color tweaks | **Runtime rotation (`0/90/180/270°`), 6 RGB orders & `3–8` bit color depth** + **JSON Config Backup/Restore** + **GitHub Update Check** |
| **PSRAM & Reliability** | Internal SRAM only, single-slot queue, Telegram bot | **Telegram removed**, **`AnimatedGIF`, `gifCanvas` & 80-line logs in PSRAM (~33 KB internal DRAM freed)**, **12-slot ring buffer**, debounced flash saves + `brightness_temp` |

---

## What You Can Build with Home Assistant

Because every feature works via **MQTT** or **HTTP**, DigiFrame HA adapts to your entire smart home:

- **🔔 Urgent Doorbell & Critical Alarms (`notify`)** — Flash a bright red border (`blink: true`), show `🔔 DOORBELL!`, and wake the panel even when Display Power is off or Night Mode is active (`wake: true`) — automatically returning to the clock after 20 s.
- **🖨️ 3D Printer, BBQ Probe & Vacuum Progress (`page` & `widget`)** — Rotate active jobs briefly with the clock as **carousel mini-pages (`page`)** so the default clock stays visible every 15 s, or pin a full-screen progress bar (`widget`) for a dedicated live view.
- **🔒 Persistent Corner Status Dots (`indicator/1..4`)** — Keep a tiny 2×2 px dot lit in the corner (even at night) if the front door is unlocked, the robot vacuum needs water, a server backup failed, or Plex is streaming.
- **🌡️ Local Weather Station (`sensors`)** — Feed Netatmo/local outdoor & indoor temperatures so the footer alternates every 5 s between outdoor weather and your real room temperature.
- **🐦 Dynamic Mini-Pages (`page`)** — Temporarily rotate extra status or info cards (with optional progress bars, e.g., ongoing prints, BirdNET detections, or package deliveries) into the clock cycle without permanently covering the clock.
- **⏱️ Compact Clock-Overlay Timer (`timer`)** — Mirror Alexa / kitchen countdown timers directly in the middle band of the clock face (`y=20..44`) while keeping the time, date, temperature, and plant visible, flashing a `wake` alert when done.
- **📅 Color-Coded Family Calendar** — Sync work, family, birthdays, and bin/meal reminders from multiple HA calendars, each in its own color.
- **💡 Presence Power & Lux-Adaptive Brightness** — Turn the matrix completely off when everyone leaves (`light.digiframe_display`) and smoothly track hallway lux sensors via `brightness_temp` without wearing flash memory.
- **🖼️ Live 64×64 Cover Art & Snapshots** — Push 3D-printer cover images, Plex/music thumbnails, or camera crops straight to the panel via `/api/raw` or `/api/image`.

---

## Ready-to-Use Home Assistant Configs

Enable MQTT in the DigiFrame web dashboard (or [`config.h`](firmware/DigiFrame/config.h)), and DigiFrame HA auto-discovers **18 entities** under one device (including a **Visit** link to `http://<device-ip>/`). You can also look up weather coordinates via **City Search** (`Display` tab), back up/restore `digiframe-config.json`, or check GitHub for firmware updates (`System` tab). Below are ready-to-paste examples — see **[HomeAssistant.md](HomeAssistant.md)** for the full API reference.

<p align="center">
  <img width="820" alt="DigiFrame HA device page in Home Assistant showing MQTT controls and Visit link" src="images/ha-device.png" />
  <br><em>Auto-discovered DigiFrame device in Home Assistant (MQTT Discovery + Visit link).</em>
</p>

### 1. Urgent Rich Alert (`notify`) — Blinking Border, Wake & Auto-TTL
No `delay` or `back_to_clock` needed; `priority: 2` interrupts lower-priority alerts and restores them automatically when done:
```yaml
action: mqtt.publish
data:
  topic: "digiframe/digiframe_xxxx/notify"
  payload: >
    {{ {
      "text": "🔔 DOORBELL!\nFront Door",
      "color": "#ff3b30",
      "border": "#ff0000",
      "blink": true,
      "duration": 20,
      "priority": 2,
      "wake": true,
      "tag": "doorbell"
    } | tojson }}
```

### 2. Persistent Corner Status Dot (`indicator/1..4`)
Keep a subtle 2×2 px corner dot lit even in Night Mode until a door is locked or a maintenance task is resolved:
```yaml
action: mqtt.publish
data:
  topic: "digiframe/digiframe_xxxx/indicator/1"
  payload: '{"color":"#ff3b30","blink":true,"night":true}'
```
Clear when resolved: `{"off":true}`.

### 3. Rotating Progress Card (`page`) — Clock Stays Visible (15 s Clock / 6 s Card)
Recommended for ongoing jobs (3D prints, cooking probes, vacuuming): the default clock stays on screen for **15 s**, then each active card rotates in for `duration` seconds (`3–60` s) with its own progress bar — skipped automatically in Night Mode:
```yaml
action: mqtt.publish
data:
  topic: "digiframe/digiframe_xxxx/page"
  payload: >
    {{ {
      "id": "printer",
      "title": "3D Print",
      "icon": "🖨️",
      "text": (states('sensor.printer_progress') | int(0)) ~ "%",
      "value": states('sensor.printer_progress') | float(0),
      "max": 100,
      "sub": states('sensor.printer_remaining') ~ "m left",
      "color": "#66d9ff",
      "bar_color": "#33dd66",
      "duration": 6,
      "ttl": 300
    } | tojson }}
```
Clear when done with `{"id": "printer", "clear": true}` (`"id": "*"` clears all pages). For a continuous full-screen progress screen instead of rotating with the clock, publish to `digiframe/digiframe_xxxx/widget`.

### 4. Local Outdoor & Indoor Sensors (`sensors`)
Feed local weather station data (e.g. Netatmo) into DigiFrame — when `indoor_temp` is set, the clock footer alternates every 5 s between outdoor weather and indoor temperature:
```yaml
action: mqtt.publish
data:
  topic: "digiframe/digiframe_xxxx/sensors"
  payload: >
    {{ {
      "outdoor_temp": states('sensor.outdoor_temperature') | float(0),
      "indoor_temp": states('sensor.indoor_temperature') | float(0),
      "ttl": 1800
    } | tojson }}
```

### 5. Color-Coded Multi-Calendar Sync (`configuration.yaml`)
```yaml
rest_command:
  update_digiframe_calendar:
    url: "http://digiframe.local/api/calendar"
    method: POST
    headers:
      content-type: "application/json"
    payload: >
      [
        {% for event in events %}
          {
            "d": "{{ as_timestamp(event.start) | timestamp_custom('%Y-%m-%d') }}",
            "e": "{{ as_timestamp(event.end) | timestamp_custom('%Y-%m-%d') }}",
            "t": "{{ as_timestamp(event.start) | timestamp_custom('%H:%M') }}",
            "m": "{{ event.summary }}",
            "c": "{{ event.color | default('#ffffff') }}"
          }{% if not loop.last %},{% endif %}
        {% endfor %}
      ]
```

### 6. Presence Display Power & Flash-Safe Lux Brightness
```yaml
# Turn panel completely off when nobody is home (via auto-discovered light entity)
action: light.turn_off
target:
  entity_id: light.digiframe_display

# Adjust brightness dynamically from a lux sensor without wearing LittleFS flash
action: mqtt.publish
data:
  topic: "digiframe/digiframe_xxxx/brightness_temp/set"
  payload: "{{ ([10, (states('sensor.hallway_lux') | float(20) * 1.5) | int, 220] | sort)[1] }}"
```

### Auto-Discovered Entities Summary

| Category | Entities |
|---|---|
| **Display & Themes** | `light.digiframe_display`, `number.digiframe_brightness`, `select.digiframe_night_mode`, `select.digiframe_theme_preset`, `switch.digiframe_random_cameos` |
| **Playback & Actions** | `text.digiframe_message`, `select.digiframe_play_gif`, `select.digiframe_scene_event`, `select.digiframe_countdown`, `button.digiframe_celebrate`, `button.digiframe_back_to_clock`, `button.digiframe_reboot` |
| **State & Diagnostics** | `sensor.digiframe_mode`, `sensor.digiframe_temperature`, `binary_sensor.digiframe_night_mode_active`, `sensor.digiframe_wifi_signal`, `sensor.digiframe_free_heap`, `sensor.digiframe_uptime`, `sensor.digiframe_reset_reason` |

---

## Hardware & Wiring

- **MCU:** ESP32-S3 dev board (tested on **N16R8**: 16 MB Flash, 8 MB OPI PSRAM)
- **Display:** 64×64 HUB75 RGB LED matrix, 2.5 mm pitch (e.g. **Waveshare P2.5 64×64**)
- **Power:** Dedicated **5 V power supply** for the panel (≈ 2–4 A depending on brightness), plus 16-pin HUB75 ribbon cable and jumper wires
- **Optional Enclosure:** 3D-printable two-part frame in [`stl/glass-frame/`](stl/glass-frame) + 3.5 mm thin glass diffuser front (`frame-box-v1.stl`, `frame-lid-v1.stl`)

Drive the panel via the 16-pin **HUB75E** **input** header (the arrow points *away* from IN; often labeled `J1` / `IN`). Default GPIO assignments live in [`firmware/DigiFrame/config.h`](firmware/DigiFrame/config.h):

| HUB75 Signal | Meaning | ESP32-S3 GPIO |
|--------------|---------|:-------------:|
| R1 / G1 / B1 | Top half RGB | 4 / 5 / 6 |
| R2 / G2 / B2 | Bottom half RGB | 7 / 15 / 16 |
| A / B / C / D | Row address A–D | 18 / 8 / 9 / 10 |
| E | Row address E (**required** for 64×64 1/32 scan) | 42 |
| CLK / LAT / OE | Clock / Latch / Output Enable | 41 / 40 / 2 |
| GND | Common ground | GND (shared) |

```text
      ┌──────────┐
 R1 → │ 1     2  │ ← G1
 B1 → │ 3     4  │ ← GND
 R2 → │ 5     6  │ ← G2
 B2 → │ 7     8  │ ← E      (E on 1/32-scan 64×64 panels; GND on 1/16 panels)
  A → │ 9    10  │ ← B
  C → │11    12  │ ← D
 CLK→ │13    14  │ ← LAT
 OE → │15    16  │ ← GND
      └──────────┘
```

**Power & grounding:** Power the panel from its dedicated 5 V PSU (never from the ESP32 5 V pin), power the ESP32-S3 over USB or regulated 5 V, and tie PSU GND, panel GND, and ESP32 GND together. Keep jumpers short (< ~15 cm) or use a HUB75 adapter board.

**Color tuning:** Color order (`RGB`..`BGR`), display rotation (`0/90/180/270°`), and color depth (`4/5/6/8`-bit) are all configurable at runtime from the web dashboard without recompiling.

---

## Build, Flash & First Boot

Full flashing instructions (Serial, app-only, factory reset, and OTA) are in **[FLASHING.md](FLASHING.md)**.

```powershell
# 1. Install Arduino libraries
.\install_deps.ps1

# 2. Compile firmware
.\arduino-cli.exe compile --fqbn esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=custom,CDCOnBoot=cdc --build-path build_cache --output-dir build firmware/DigiFrame
```

Board settings in Arduino IDE: **ESP32S3 Dev Module**, Flash Size **16MB**, PSRAM **OPI PSRAM**, Partition Scheme **Custom** (uses [`partitions.csv`](firmware/DigiFrame/partitions.csv) — dual 4 MB OTA slots + ~7.9 MB `ffat`).

On first boot without WiFi, the frame starts a setup hotspot (`DigiFrame` / `digiframe123`) and displays a **WiFi QR code**. Scan to join, configure WiFi at `http://192.168.4.1`, and afterwards manage GIFs, MQTT, live capture, and OTA updates (`build/DigiFrame.ino.bin`) at **`http://digiframe.local`**.

---

## Architecture & Security

- **Dual-Core FreeRTOS:** **Core 1** (`loop()`) owns the HUB75 DMA panel, PSRAM shadow framebuffers, GIF decoder, LittleFS writes, `WebServer` (port 80), and `wifiManagerTick()`. **Core 0** runs `weatherTask` and `mqttTask` and marshals every action safely to Core 1 through a mutex-guarded 12-slot ring buffer (`postAction()` → [`control.h`](firmware/DigiFrame/control.h)). See **[CLAUDE.md](CLAUDE.md)** for full architectural invariants.
- **LAN-Only & Credentials:** [`config.h`](firmware/DigiFrame/config.h) holds compile-time defaults; runtime config lives in `/config.json`. The dashboard and REST API are unauthenticated LAN-only — never port-forward the device to the internet.

---

## Credits & Upstream

**DigiFrame HA** is built on the original **[DigiFrame](https://github.com/manoharc07/DigiFrame)** by **Manohar C ([@manoharc07](https://github.com/manoharc07))**.

Original hardware & glass-frame media from upstream: [clock photo](images/clock-poster-photo.png) · [glass frame](images/clock-with-frame.jpeg) · [clock face demo](images/clock-view.gif) · [live video](images/clock-live-video.gif).

If you appreciate the original foundation, please consider supporting the upstream author:

[![Upstream Repo](https://img.shields.io/badge/Upstream-manoharc07%2FDigiFrame-6e5494?logo=github)](https://github.com/manoharc07/DigiFrame)
[![Sponsor Upstream](https://img.shields.io/badge/Sponsor%20%40manoharc07-GitHub-EA4AAA?logo=githubsponsors&logoColor=white)](https://github.com/sponsors/manoharc07)

---

## License

**Source-available, noncommercial** — free for personal, hobby/DIY, educational, and research use under the **[PolyForm Noncommercial License 1.0.0](LICENSE.md)**.

> Required Notice: Copyright © 2026 Manohar C (https://github.com/manoharc07)

**Commercial use** (selling the device or firmware, or bundling it into a paid product or service) **requires a separate license** — contact [@manoharc07](https://github.com/manoharc07) to arrange terms.
