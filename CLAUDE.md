# sauna-homekit

Connect a Hongyuan HY-Y350 infrared sauna to Apple Home with an ESP32-S3 + HomeSpan. Read
[README.md](README.md) and [docs/background.md](docs/background.md) first.

- Follow [docs/safety.md](docs/safety.md). Never suggest bypassing the factory controller,
  switching heater power, or transmitting on CTRL before the protocol is understood.
- Record what we learn: protocol findings in `docs/protocol.md`, dated entries in `docs/log.md`
  (newest first), captures in `discovery/captures/`.
- Firmware is PlatformIO + C++ (`firmware/homekit`). Analysis scripts are Python.
- Commit work as we go; the user wants everything kept in git.
