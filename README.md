# rutetavle

E-ink departure board showing real-time bus departures from **Løvollvegen, Kristiansand**.

ESP32 + Waveshare 7.5" tri-color (black/white/red) e-paper display, fetching live data from the [Entur API](https://developer.entur.org/).

## Hardware

| Part | Model |
|------|-------|
| Controller | [Waveshare e-Paper ESP32 Driver Board](https://www.waveshare.com/e-paper-esp32-driver-board.htm) |
| Display | Waveshare 7.5" 800x480 B/W/R e-ink raw panel |
| Power | USB (or 4xAA battery holder for portable use) |

## Quick Start

### Prerequisites

- [VS Code](https://code.visualstudio.com/) + [PlatformIO extension](https://platformio.org/install/ide?install=vscode)
- USB cable to the ESP32 driver board

### 1. Configure WiFi

Edit `include/config.h`:

```c
#define WIFI_SSID     "your-wifi-name"
#define WIFI_PASSWORD "your-wifi-password"
```

### 2. Test the display

```bash
# Upload display test (no WiFi needed)
pio run -e test_display -t upload

# Watch serial output
pio run -e test_display -t monitor
```

You should see a test pattern with black text, red badges, and layout elements.

### 3. Test WiFi + API

```bash
pio run -e test_wifi_api -t upload && pio run -e test_wifi_api -t monitor
```

This connects to WiFi, syncs time via NTP, and fetches live departures from Entur.

### 4. Flash the main firmware

```bash
pio run -e main -t upload
```

The board will: connect WiFi → fetch departures → render display → deep sleep → repeat.

## Architecture

```
Boot → WiFi → NTP sync → Entur GraphQL API → Render e-ink → Deep sleep → repeat
```

**Smart sleep** adjusts update frequency based on when the next departure is:

| Condition | Update interval |
|-----------|----------------|
| Realtime + next departure < 15 min | 30 seconds |
| Realtime + 15-60 min | 5 minutes |
| Realtime + > 60 min | Sleep until 15 min before |
| Delay detected | 2 minutes |
| No departures | 30 minutes |

## Display Layout

Two-column departure board, inspired by real transit displays:

```
┌──────────────────────────────────────────────────────────┐
│ LØVOLLVEGEN                                       14:23  │
├────────────────────────────┬─────────────────────────────┤
│ SENTRUM / HØLLEN           │ NODELANDSHEIA               │
├──────┬───────┬────┬────────┼──────┬───────┬────┬─────────┤
│ TID  │ OM    │ NR │ DEST   │ TID  │ OM    │ NR │ DEST    │
├──────┼───────┼────┼────────┼──────┼───────┼────┼─────────┤
│14:55 │ 32 m  │ 45 │ Kristd │15:03 │ 40 m  │ 45 │ Nodel.. │
│14:58 │ 35 m  │ 48 │ Høllen │15:25 │       │ 48 │ Hortemo │
└──────┴───────┴────┴────────┴──────┴───────┴────┴─────────┘
```

## Project Structure

```
rutetavle/
├── platformio.ini              # Build config (3 environments)
├── include/
│   └── config.h                # WiFi, pins, API settings
├── src/
│   ├── main.cpp                # Main firmware (boot → sleep loop)
│   ├── api.h / api.cpp         # Entur GraphQL client
│   ├── display.h / display.cpp # E-ink rendering
│   └── sleep.h / sleep.cpp     # Smart sleep calculation
└── examples/
    ├── test_display/           # Hardware verification (display only)
    └── test_wifi_api/          # WiFi + API verification
```

## Data Source

[Entur JourneyPlanner v3](https://developer.entur.org/pages-journeyplanner-journeyplanner) (GraphQL)

- Stop: `NSR:StopPlace:23874` (Løvollvegen)
- Quay A: `NSR:Quay:41462` (Kristiansand / Høllen)
- Quay B: `NSR:Quay:105240` (Nodelandsheia / Hortemo)

## License

MIT
