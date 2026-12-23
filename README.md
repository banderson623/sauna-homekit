# sauna-homekit

Control our infrared sauna (likely a **Hongyuan HY-Y350**, 3-person corner model) from Apple Home,
with an **ESP32-S3** running **[HomeSpan](https://github.com/HomeSpan/HomeSpan)**. No bridge, no cloud.
A HomePod or Apple TV gives remote access.

**It works.** From the Home app: turn the heat on and off, see the temperature, and switch the interior light (with
colors) and exterior light. A small display mirrors the sauna's own panel.

The sauna's controller has a port for a second control panel that was never used. The ESP32 listens to the panel's bus
there and "presses" buttons by answering as that second panel. The factory electronics still run the heaters,
thermostat, timer and safety cutoffs, and the original panel keeps working with or without the ESP32.

```
      Apple Home / Siri / Watch
                │  Wi-Fi (encrypted HAP)
                ▼
 ┌──────────────────────────────┐      ┌─────────────────┐
 │ ESP32-S3 + HomeSpan firmware ├──────┤ SSD1306 display │
 └──────────────┬───────────────┘ I2C  └─────────────────┘
                │ 3.3 V
        level converter
                │ 5 V, spare panel cable
                ▼
      Main control box (roof) ─────── original panel (TM1628)
    thermostat · timer · safety
                │
      HT1  HT2  HT3  HT4  heaters (never touched)
```

> [!WARNING]
> This can turn on a high-power heater from anywhere, and nothing checks that the cabin is clear. Read
> [docs/safety.md](docs/safety.md) before building it.

## Status

| | |
| --- | --- |
| Reading the panel, lights, heat, waking from off | working on the real sauna |
| Target set to 157°F when heat starts | works, but not yet confirmed in the log |
| 2-hour sessions | tested in simulation only |
| Running from the sauna's own 5 V | powers up; supply not measured under load |
| Permanent build (soldered board, box, away from the heat) | to do |

## Start here

1. [docs/safety.md](docs/safety.md): the ground rules
2. [docs/wiring/](docs/wiring/README.md): parts, schematic, breadboard layout and power-up steps
3. [firmware/homekit/](firmware/homekit/README.md): build, flash, pair, and how it behaves

## Layout

| Path | What |
| --- | --- |
| [docs/background.md](docs/background.md) | Which sauna this is, and the early research |
| [docs/control-panel.md](docs/control-panel.md) | Control panel photos, the TM1628 chip, and how button presses are emulated |
| [docs/validate-spare-panel-port.md](docs/validate-spare-panel-port.md) | How we confirmed the spare cable is a second panel port |
| [docs/wiring/](docs/wiring/README.md) | Schematic, breadboard layout, parts and power-up steps |
| [docs/hardware.md](docs/hardware.md) | What we use and why |
| [docs/protocol.md](docs/protocol.md) | The panel bus, decoded: display, buttons and timing |
| [docs/safety.md](docs/safety.md) | Ground rules for touching the sauna |
| [docs/log.md](docs/log.md) | Dated lab notebook |
| [docs/reference/](docs/reference/) | Text copy of the original ChatGPT research conversation |
| [discovery/captures/](discovery/captures/) | Raw logic analyzer captures, one file per experiment |
| [discovery/analysis/](discovery/analysis/) | Python scripts for decoding captures |
| [firmware/homekit/](firmware/homekit/) | PlatformIO project for the HomeKit accessory |

## Tooling (Mac)

- [PlatformIO](https://platformio.org/) for firmware (`brew install platformio`)
- [KingstVIS](https://www.qdkingst.com/en/download) for the Kingst LA1010 logic analyzer
  (or [PulseView](https://sigrok.org/wiki/PulseView), if sigrok's Kingst driver supports the LA1010)
- [HomeSpan](https://github.com/HomeSpan/HomeSpan) for HomeKit, pulled in by PlatformIO

## License

[MIT](LICENSE), except [docs/reference/](docs/reference/), which holds third-party material
that isn't ours to license. This project involves a high-power heating appliance; it comes with no warranty,
and you use it at your own risk. Read [docs/safety.md](docs/safety.md) first.
