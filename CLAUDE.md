# sauna-homekit

Connect a Hongyuan HY-Y350 infrared sauna to Apple Home with an ESP32-S3 + HomeSpan. Read
[README.md](README.md) and [firmware/homekit/README.md](firmware/homekit/README.md) first.

- Follow [docs/safety.md](docs/safety.md). Never suggest bypassing the factory controller or
  switching heater power. The firmware controls a real heater: button presses go only to the empty panel slot,
  and a heat request is never saved for later.
- Record what we learn: protocol findings in `docs/protocol.md`, dated entries in `docs/log.md`
  (newest first), captures in `discovery/captures/`.
- Firmware is PlatformIO + C++ (`firmware/homekit`). Analysis scripts are Python.
  Run `firmware/homekit/test/run.sh` before flashing.
- Commit work as we go; the user wants everything kept in git.
