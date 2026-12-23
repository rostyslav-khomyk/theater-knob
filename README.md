# Living Room Dial (`theater-knob`)

Standalone ESPHome firmware for the **Waveshare ESP32-S3-Knob-Touch-LCD-1.8** to control the living room home theater, Sonos, lighting, ceiling fan, and climate via Home Assistant.

The ESPHome build targets the primary **ESP32-S3** only. The optional [`standby/`](standby/) app is a separate native ESP-IDF project for the secondary **ESP32-U4WDH** co-processor (CH340 USB orientation) that mutes the DAC and parks I2S pins in permanent deep sleep.

![Home & Modes](docs/preview.png)

## Repository Layout

```text
.
├── theater.yaml          # Main ESPHome configuration (ESP32-S3, ESP-IDF)
├── secrets.example.yaml  # Template for local secrets.yaml (gitignored)
├── Makefile              # Local art generation, C++ tests, ESPHome compile & OTA
├── src/
│   ├── adapter.h         # ESPHome/ESP-IDF glue (power, sleep, display, HA service calls)
│   ├── dial.h            # UI state machine, input handling, volume gesture smoothing
│   ├── face.h            # 360x360 RGB565 software renderer
│   ├── strings_ui.h      # Localized UI strings (6 languages)
│   └── atlas.h           # Generated icon/font/scene raster atlas (gitignored)
├── art/
│   ├── build.mjs         # Generates src/atlas.h from Phosphor icons & Manrope font
│   ├── check.cpp         # Host-side ASan/UBSan unit tests & screen framebuffer dump
│   └── preview.mjs       # Renders docs/*.png sheets from art/check output
├── standby/              # Native ESP-IDF 6.1.1 app for secondary ESP32-U4WDH
└── docs/                 # Rendered UI preview sheets (preview, playback, settings)
```

## Hardware & Pinout (ESP32-S3)

| Peripheral | Pins / Bus | Notes |
| --- | --- | --- |
| Display (ST77916 360×360) | QSPI `CLK=13`, `DATA=[15,16,17,18]`, `CS=14`, `RST=21` | `mipi_spi` @ 40 MHz |
| Backlight | `GPIO47` | Held low during deep sleep |
| Touch (CST816) | I2C `SDA=11`, `SCL=12`, `INT=9`, `RST=10` | `GPIO9` is an `ext1` wake source |
| Rotary Detents | `GPIO8` (CW), `GPIO7` (CCW) | Independent momentary contacts, `ext1` wake sources |
| Supply Monitor | `GPIO1` (ADC, `2.0x` divider) | Monitors system supply via R62/R63 |
| Audio Switch Isolation | `GPIO39`, `GPIO40`, `GPIO41` | Held low on boot/sleep; paired with `standby/` on ESP32-U4WDH |

## Controls

- **Settings:** Tap the top status island or swipe up on Home for Settings (`Language`, `Clock face`, `Volume step`, and `Timers`). `Timers` contains `Show clock`, `Screen off`, and `Deep sleep`. Tap a row to commit, or the top arrow to go back; rotation only highlights a row. Preferences are local; allow a few seconds before unplugging.
- **Sonos Volume:** Turn on Home, Sound, or the clock for Sonos volume. `Volume step` defaults to `1.5%` per click (alternating 1 and 2; ten clicks make 15 points), or choose `1%` / `2%`. Increases stop at `65%`. During sustained turns, the dial sends intermediate targets (`180 ms` interval), filters delayed reports while turning, and expires unconfirmed targets after `4 s` without retries.
- **Clock & Wake:** Swipe down on Home to open the clock or Now Playing immediately; tap the time to return. The first touch or detent with the display off wakes the screen.
- **Now Playing:** Prioritizes Apple TV. When the TV, screen mode, and projector are off and Apple TV is paused, idle, in standby, or off, a playing or paused Sonos source takes over (except TV audio). Supports transport actions, shuffle, and repeat (`off` → `all` → `one`).
- **Activities / Modes:** Tap Activities or Modes, rotate or swipe through four routes, then tap Start. Tap the active Apple TV artwork for play/pause; the red power button opens a shutdown confirmation.
- **Living Room (`Left sofa` / swipe right):** Browse ceiling fan, fan light, wall lights, Hue lights, two kitchen switches, and dolls showcase. The last three toggle on tap; only the IR fan speed requires Apply. Wall lights and Hue open on the whole group and support per-light brightness dimming (TV power or a pending theater operation locks Hue only).
- **Sound (`Right equalizer` / swipe left):** Sonos Night Sound, Speech Enhancement, Mute, and Epson `Cinema`/`Dynamic` toggle.

<details>
<summary>Rendered Playback & Settings Sheets</summary>

![Playback](docs/playback.png)
![Settings](docs/settings.png)

</details>

## Power & Deep Sleep

`Show clock` (`10 s`, `30 s`, `1 min`, `Off`) and `Screen off` (`30 s`, `1 min`, `2 min`, `5 min`) start from the last input. `Deep sleep` sets connected-sleep duration on battery (`1`, `2`, `5` [default], or `10` minutes). Active routing, pending commands, and OTA updates defer sleep.

| Supply | Screen off | Connected sleep after blanking | Deep sleep after connected sleep |
| --- | --- | --- | --- |
| USB or unknown | As set | Display asleep; normal network connection | Never |
| 3 or 4 bars | As set | 15 s | As set |
| 2 bars | At most 30 s; clock after at most 10 s | 5 s | At most 2 min |
| 1 bar | 15 s, skip clock | Immediately | 45 s |
| 0 bars | 8 s, skip clock | Immediately | Immediately |

Deep sleep cannot start in the first minute after boot. Connected sleep uses Wi-Fi modem power saving and automatic CPU light sleep while retaining the HA subscription. On a deep wake, an RTC snapshot shows the last route and volume (`Connecting`), suppressing wake gestures for `320 ms` and accumulating up to `±8` percentage points of volume turns during the first `10 s` to apply once to a fresh Sonos report.

## Home Assistant Integration

The ESPHome API must have **Allow the device to perform Home Assistant actions** (`homeassistant_services: true`) enabled.

### Diagnostic Entities Exposed
- `sensor.theater_knob_sonos_ready`: Milliseconds from boot to an API subscription and valid Sonos volume.
- `sensor.theater_knob_power_stage`: `Awake`, `Display off`, `Connected sleep`, or `Entering deep sleep`.
- `sensor.theater_knob_last_wake`: Reset cause or wake source (`Touch` / `Clockwise` / `Counterclockwise`) and elapsed sleep duration.
- `sensor.theater_knob_battery_voltage` / `sensor.theater_knob_supply_voltage`: Supply ADC readings (`GPIO1`).

### Subscribed Entities & Actions
- **Theater / AV:** `media_player.home_theater_modes`, `input_select.hdmi_matrix_route_state`, `switch.philips_tv_power`, `switch.projector_mode`, `switch.ps5_power`, `sensor.feintech_vms02201_tv_source`, `sensor.feintech_vms02201_projector_source`, `media_player.living_room_apple_tv`, `media_player.epson4k` (`color_mode`, `epson_projector_link.select_color_mode`), `script.home_theater_set_matrix_route`, `script.home_theater_set_presentation`, `script.home_theater_shutdown`.
- **Sonos:** `media_player.sonos` (`volume_level`, `is_volume_muted`, `media_*`, `source`, `supported_features`, `shuffle`, `repeat`), `switch.sonos_sonos_night_sound`, `switch.sonos_sonos_speech_enhancement`.
- **Living Room:** `fan.living_room_ceiling_fan`, `script.living_room_fan_set_percentage`, `light.living_room_ceiling_light_2`, `script.living_room_fan_light_*`, `switch.kitchen_light`, `switch.kitchen_ceiling_light`, `switch.dolls_showcase`, `light.wall_light_{left,right}_{up,down}`, `light.hue_color_floor_1{,_2}`, `light.hue_color_candle_1{,_2}`, `climate.living_room`.

## Setup, Build & Test

1. **Create secrets:**
   ```sh
   cp secrets.example.yaml secrets.yaml
   # Fill in api_key, ota_password, and setup_password
   ```
2. **Install art dependencies & generate `src/atlas.h`:**
   ```sh
   npm ci --prefix art
   make art
   ```
3. **Run C++ unit tests & render preview sheets:**
   ```sh
   make test
   make preview
   ```
4. **Compile & OTA-flash ESPHome firmware (pinned to `2026.12.2` via `uvx`):**
   ```sh
   make compile
   make ota
   ```
   *(Keep `secrets.yaml`, `.esphome/`, and `backups/` private.)*

## Secondary Processor (`standby/`)

Build with ESP-IDF 6.1.1:
```sh
make standby
```
Before flashing, verify the device model, MAC, a full 4 MiB backup, and the partition table. Write **only** `knob_standby.bin` at `0x10000` (never a merged S3 image).

## Credits

- [Waveshare ESP32-S3-Knob-Touch-LCD-1.8](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8)
- [TrailCurrentTiercel](https://github.com/trailcurrentoss/TrailCurrentTiercel) for knob interactions and hardware notes
- [Phosphor Icons](https://github.com/phosphor-icons/core) (MIT) and [Manrope](https://github.com/sharanda/manrope) (SIL OFL)
