# Home Assistant Integration Guide

DigiFrame HA integrates deeply with Home Assistant (HA) via MQTT Discovery and REST API. This guide covers all 19 auto-discovered entities, rich `notify` alerts, corner `indicator` dots, clock-friendly rotating `page` cards, full-screen `widget` screens, local `sensors`, color-coded calendars, adaptive brightness, and live 64×64 image/capture APIs.

## 1. Calendar Automation
DigiFrame can display upcoming calendar events on the bottom of the clock face. To avoid memory issues, Home Assistant fetches the calendar and pushes only the necessary text to the frame.

### `configuration.yaml`
Add this to your `configuration.yaml` file to tell HA how to send the data:
```yaml
rest_command:
  update_digiframe_calendar:
    url: "http://digiframe.local/api/calendar" # Replace with the frame's IP if DNS fails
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
          }
          {% if not loop.last %},{% endif %}
        {% endfor %}
      ]
```
*(The `"c"` field is optional and lets you color-code events per calendar source — e.g. `#ff80b0` for Birthdays, `#55ccff` for Family, `#ffd000` for Work. Up to 20 calendar events are stored.)*

### Automations
Create a new automation in HA, edit in **YAML mode**, and paste this snippet. You can list as many calendar entities as you want under `entity_id`.

```yaml
alias: "Update DigiFrame Calendar"
description: "Pushes upcoming calendar events to DigiFrame every hour"
trigger:
  - platform: time_pattern
    hours: "/1"   # Runs every hour
action:
  - service: calendar.get_events
    target:
      entity_id:
        - calendar.personal     # <-- CHANGE THIS
        - calendar.work         # <-- CHANGE THIS
        - calendar.family       # <-- ADD MORE IF NEEDED
    data:
      duration:
        days: 3   # Fetch events for the next 3 days
    response_variable: agenda
  - service: rest_command.update_digiframe_calendar
    data:
      # This template merges the events from all queried calendars into one list
      events: >
        {% set ns = namespace(all_events=[]) %}
        {% for cal in agenda.values() %}
          {% set ns.all_events = ns.all_events + cal.events %}
        {% endfor %}
        {{ ns.all_events | tojson }}
```

## 2. Night Mode Control
DigiFrame has a built-in schedule for Night Mode (configurable in its web dashboard).
However, you can completely override the schedule using Home Assistant!

If you enabled MQTT in the DigiFrame web dashboard, the frame will automatically announce a **"Night Mode"** `select` entity to HA via MQTT Discovery.

You can use this entity in your dashboards or automations to force Night Mode on or off based on your room's occupancy or smart light status.

**Example Automation:** Turn on Night Mode when the bedroom lights turn off:
```yaml
alias: "DigiFrame: Sync Night Mode with Lights"
trigger:
  - platform: state
    entity_id: light.bedroom_lights
    to: "off"
action:
  - service: select.select_option
    target:
      entity_id: select.digiframe_night_mode
    data:
      option: "On"
```

## 3. Play GIFs via MQTT
DigiFrame also exposes a **"Play GIF"** `select` entity to Home Assistant via MQTT Discovery.

You can use this to trigger animations from your Home Assistant dashboards or automations by selecting the filename of the GIF (e.g. `cake.gif`). The GIF must already be uploaded to the frame's memory via the web dashboard. The options in this dropdown are automatically updated whenever you add or delete a GIF! Selecting `Off` will stop the GIF and return to the clock.

**Example Automation:** Play a GIF when someone arrives home:
```yaml
alias: "DigiFrame: Play Welcome GIF"
trigger:
  - platform: state
    entity_id: person.john
    to: "home"
action:
  - service: select.select_option
    target:
      entity_id: select.digiframe_play_gif
    data:
      option: "welcome.gif"
```

## 4. Overlay Text on a GIF
The cleanest way to show a GIF together with custom text is an atomic `notify` payload (`digiframe/<id>/notify`). DigiFrame composites the text cleanly over the animation, enforces a solid black backing behind text, and automatically returns to the clock when `duration` expires — no `delay` or `button.press` cleanup needed:

**Example Automation:** Welcome Home Overlay (Handles multiple people)
```yaml
alias: "DigiFrame: Welcome Home (GIF + Text)"
triggers:
  - entity_id:
      - person.john
      - person.jane
    to: "home"
    trigger: state
actions:
  - action: mqtt.publish
    data:
      topic: "digiframe/digiframe_xxxx/notify"
      payload: >
        {{ {
          "gif": "welcome.gif",
          "text": "Hallo!\n" ~ (expand('person.john', 'person.jane')
            | selectattr('state', 'eq', 'home')
            | map(attribute='name') | join(' & ')),
          "color": "#ffdd88",
          "duration": 90,
          "priority": 1,
          "tag": "welcome"
        } | tojson }}
mode: restart
```

*(Manual fallback: triggering `select.digiframe_play_gif` together with `text.digiframe_message` also overlays text on a GIF, and publishing an empty payload to `digiframe/<your-clock-id>/stop/set` or pressing `button.digiframe_back_to_clock` returns manually to the clock.)*

---

## 5. Auto-Discovered Home Assistant Entities

Once MQTT is enabled, DigiFrame registers the following entities under one device (including a direct **Visit** link to `http://<device-ip>/`):

| Entity | Type | Purpose |
|---|---|---|
| `light.digiframe_display` | Light | Display power (`ON`/`OFF`) + brightness (`1–255`) |
| `number.digiframe_brightness` | Number | Legacy brightness slider (`1–255`) |
| `select.digiframe_night_mode` | Select | `Auto`, `On`, `Off` |
| `text.digiframe_message` | Text | Scroll text (also updates banner during Celebrate mode) |
| `select.digiframe_play_gif` | Select | Play any uploaded `.gif` or `Off` to stop |
| `select.digiframe_theme_preset` | Select | `Custom`, `Pastel`, `Cyberpunk`, `Warm`, `Ocean`, `Forest`, `Alarm`, `Christmas` |
| `select.digiframe_scene_event` | Select | Trigger `Random`, `Fox`, `Cat`, `Bunny`, `Penguin`, `Frog`, `Ghost`, `Duck`, `Robot`, `Buddy`, `Chase`, `Duo`, `Bike`, `F1`, `Rocket`, `Hero`, `DragonBall`, `Wizard` |
| `select.digiframe_countdown` | Select | Holiday & custom countdown mode: `Auto`, `Christmas`, `New Year`, `Custom`, `Off` |
| `switch.digiframe_random_cameos` | Switch | Toggle random character GIF cameos |
| `button.digiframe_celebrate` | Button | Start celebration mode |
| `button.digiframe_back_to_clock` | Button | Clear alerts/widgets and return to clock |
| `button.digiframe_reboot` | Button (Config) | Reboot the ESP32-S3 |
| `binary_sensor.digiframe_night_mode_active` | Binary Sensor | Whether Night Mode is currently active |
| `sensor.digiframe_mode` | Sensor | `clock`, `message`, `gif`, `celebrate`, `widget`, `image`, `test`, `setup` |
| `sensor.digiframe_temperature` | Sensor | Current outdoor temperature (Open-Meteo or pushed HA sensor) |
| `sensor.digiframe_wifi_signal` | Sensor (Diag) | WiFi RSSI (dBm) |
| `sensor.digiframe_free_heap` | Sensor (Diag) | Free internal heap (kB) |
| `sensor.digiframe_uptime` | Sensor (Diag) | Uptime (s) |
| `sensor.digiframe_reset_reason` | Sensor (Diag) | Last ESP32 reset reason |

---

## 6. Rich JSON Notifications (`notify`)

Publish JSON to `digiframe/<id>/notify` (or `POST http://digiframe.local/api/notify`) for colored, prioritized, auto-expiring alerts — no `delay` + `back_to_clock` required in Home Assistant:

```yaml
action: mqtt.publish
data:
  topic: "digiframe/digiframe_xxxx/notify"
  payload: >
    {{ {
      "text": "🔔 KLINGEL!",
      "color": "#ff3b30",
      "border": "#ff0000",
      "blink": true,
      "duration": 20,
      "priority": 2,
      "wake": true,
      "tag": "doorbell"
    } | tojson }}
```

Supported fields:
- `text`: message text (`\n` for line breaks; supports Smart-Home UTF-8 emojis like `🚌 🔔 🥩 🐱 💧 🧹 🖨️ 🐦 🔋 🔒 🔓 🎬 🚫 ✅`)
- `color`, `bg`, `border`: `#RRGGBB` hex colors
- `blink`: `true` flashes the border
- `gif`: optional GIF filename (e.g. `"this-is-fine.gif"`)
- `duration`: seconds until auto-return (default `60`; set `0` or `"pin": true` to keep until cleared)
- `priority`: `0` (low), `1` (normal), `2` (high — interrupts lower-priority alerts and restores them afterwards)
- `wake`: `true` temporarily wakes Display Power / Night Mode for urgent alarms
- `brightness`: optional `1–255` override while active
- `celebrate`: `"custom"` or `"birthday"` to run Celebrate mode with custom `text` and `duration`
- `tag` + `"clear": true`: dismisses a specific alert when the condition clears

---

## 7. Status Indicator Dots (`indicator`)

Show up to **4 corner status dots (2×2 px)** on the clock face without blocking the time:
- Topics: `digiframe/<id>/indicator/1` .. `/indicator/4` (or `/indicator` with `"slot": 1..4`, or `POST /api/indicator`)

```yaml
action: mqtt.publish
data:
  topic: "digiframe/digiframe_xxxx/indicator/1"
  payload: '{"color":"#ff3b30","blink":true,"night":true}'
```
Send `{"off":true}` (or `{"clear":true}`) to turn the dot off.

---

## 8. Live Progress-Bar Widget (`widget`)

Publish to `digiframe/<id>/widget` (or `POST /api/widget`) to display a dedicated full-screen progress-bar screen (e.g. 3D printer, meat probe, vacuum, or bus countdown):

> **Full-Screen vs. Clock Carousel:** `widget` stays on screen continuously until cleared with `{"clear": true}` (or until an optional `duration` in seconds expires). For long-running tasks (prints, BBQ probes, vacuuming) where you want the **default clock to remain visible every 15 s**, use **Rotating Mini-Pages (`page`, Section 9)** instead.

```yaml
action: mqtt.publish
data:
  topic: "digiframe/digiframe_xxxx/widget"
  payload: >
    {{ {
      "title": "X1C Print",
      "icon": "🖨️",
      "value": states('sensor.printer_progress') | float(0),
      "max": 100,
      "unit": "%",
      "sub": "Remaining: " ~ states('sensor.printer_remaining'),
      "color": "#66d9ff",
      "bar_color": "#33dd66"
    } | tojson }}
```
Clear with `{"clear": true}`.

---

## 9. Local HA Sensors & Rotating Mini-Pages (`sensors` & `page`)

- **Local Weather / Indoor Temp** (`digiframe/<id>/sensors` or `POST /api/sensors`):
  `{"outdoor_temp": 4.5, "indoor_temp": 22.8, "weather_code": 61, "ttl": 1800}`
  When `indoor_temp` is fresh, the clock footer alternates every 5 s between outdoor weather and indoor temperature (with a house icon).
- **Rotating Mini-Pages (`digiframe/<id>/page` or `POST /api/page`):**
  Hold up to **6 concurrent mini-pages** that alternate with the default clock without hiding it permanently. During daytime, the **default clock shows for 15 s**, then each active page is displayed for its `duration` (`3–60` s, default `8` s) before returning to the clock. Automatically paused during Night Mode.
  - **Supported fields:** `id` (slot key), `title`, `icon`, `text`, `sub`, `value`, `max` (draws a progress bar whenever `max > 0`), `color`, `bar_color`, `duration` (`3–60` s), `ttl` (seconds until auto-expiration, default `600`, `0` = persistent), `clear` (`true` removes `id`, or `"id": "*"` clears all pages).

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
Refresh active pages every few minutes while a job runs (so `ttl` stays fresh), and publish `{"id": "printer", "clear": true}` when the job finishes or goes idle.

---

## 10. Adaptive Brightness, Presence Power & Live 64×64 Images / Capture

- **Presence Power & Flash-Safe Adaptive Brightness:** Turn `light.digiframe_display` off when nobody is home, and publish `1–255` to `digiframe/<id>/brightness_temp/set` (or `POST /api/brightness_temp`) from a lux sensor without wearing LittleFS flash:
```yaml
# Turn display off when everyone is away
action: light.turn_off
target:
  entity_id: light.digiframe_display

# Scale daytime brightness safely when display is on and Night Mode is off
action: mqtt.publish
data:
  topic: "digiframe/digiframe_xxxx/brightness_temp/set"
  payload: "{{ ([35, (states('sensor.hallway_lux') | float(20) * 1.8 + 30) | int, 140] | sort)[1] }}"
```
- **Live 64×64 RGB565 Image:**
  - `POST /api/raw?duration=30&caption=Cover&wake=1` with `8192` bytes raw RGB565 (multipart or binary body)
  - `POST /api/image` with JSON `{"rgb565_b64": "<base64 of 8192 bytes>", "duration": 30, "caption": "Front Door"}`
- **Live Frame Capture (`GET /api/frame` & `GET /api/frame.png`):**
  - `GET /api/frame` returns the raw `64×64` RGB565 frame (`8192` bytes) from PSRAM for the Web UI's **Live Matrix Preview & Capture** (`Save PNG` / `Record WebM`).
  - `GET /api/frame.png` renders a `256×256` LED-dot PNG directly in PSRAM (`?led=0` for solid pixels; `/api/frame.bmp` is also available) — ideal for adding DigiFrame as a **Generic Camera** (`Still Image URL: http://digiframe.local/api/frame.png`) in Home Assistant so the live display appears securely over HTTPS & in the HA mobile app.
- **Web UI Backup & Restore (`GET /api/config/backup`, `POST /api/config/restore`):** Download and restore `/config.json` from the **System** tab, alongside **City Search** (`Display` tab) and **Check Update** against GitHub releases (`System` tab).

---

## 11. Compact Clock-Overlay Countdown Timer (`timer`)

Publish to `digiframe/<id>/timer` (or `POST /api/timer`) to render a compact countdown (`MM:SS` or `H:MM:SS`) + thin progress bar **only inside the middle clock band (`y=20..44`)** — the `HH:MM` clock above and Date/Temp/Plant footer below stay visible at all times, and a `wake` finish alert flashes when it reaches `00:00`:

```yaml
action: mqtt.publish
data:
  topic: "digiframe/digiframe_xxxx/timer"
  payload: >
    {{ {
      "end": as_timestamp(states('sensor.echo_kitchen_next_timer'), 0) | int,
      "label": "Kitchen",
      "notify": true,
      "night": true
    } | tojson }}
```
Supports `"end"` (Unix timestamp) or `"seconds"` (relative duration), optional `"total"`, `"label"`, `"color"`, `"notify"` (`true`), `"night"` (`true`), and `{"clear": true}` to cancel early.
