# sauna-homekit

Connect our infrared sauna (likely a **Hongyuan HY-Y350**, 3-person corner model) to Apple Home
with an **ESP32-S3** running **[HomeSpan](https://github.com/HomeSpan/HomeSpan)**. No bridge, no cloud.
A HomePod or Apple TV gives remote access.

The sauna's own controller stays in charge of heating, the thermostat, the timer and safety.
The ESP32 is a second, optional controller: if it crashes, loses Wi-Fi or is unplugged, the
original keypad keeps working as before.

```
        Apple Home / Siri / Watch
                  │  Wi-Fi (encrypted HAP)
                  ▼
   ┌──────────────────────────────┐
   │ ESP32-S3 + HomeSpan firmware │
   └──────────────┬───────────────┘
                  │  isolated interface (TBD)
Original keypad ──┤ CTRL harness
                  ▼
        Main control box (roof)
      thermostat · timer · safety
                  │
        HT1  HT2  HT3  HT4  heaters (never touched)
```

## Phases

1. **Discovery**: the panel is a TM1628 display/keypad driver, so CTRL is its 3-wire bus.
   Next: pinout, voltages, and passive captures of keypad ↔ control box traffic.
2. **Monitoring**: show temperature, heating state and time left in HomeKit (read-only).
3. **Control**: add start/stop by emulating the TM1628's key-scan reply on the bus, so the roof
   controller sees a normal button press. Needs local arming. See [docs/safety.md](docs/safety.md).

## Layout

| Path | What |
| --- | --- |
| [docs/background.md](docs/background.md) | What we know so far and how we got here |
| [docs/control-panel.md](docs/control-panel.md) | Control panel photos, the TM1628 chip, and next steps |
| [docs/validate-spare-panel-port.md](docs/validate-spare-panel-port.md) | Tests to confirm the spare cable can act as a second panel port |
| [docs/hardware.md](docs/hardware.md) | Parts list and what not to buy yet |
| [docs/protocol.md](docs/protocol.md) | Living spec for the CTRL interface |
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
