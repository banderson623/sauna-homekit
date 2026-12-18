# Hardware

## Ordered / to order (~$50–70)

| Item | Why | Est. |
| --- | --- | --- |
| ESP32-S3 N8R8 dev board ×2 (8 MB flash, 8 MB PSRAM, USB-C) | One for the sauna, one to fake a controller on the bench | $15–25 |
| HiLetgo 8-channel USB logic analyzer | Independent check on capture firmware; works with PulseView | $12–18 |
| Breadboard + jumper wire kit | Bench prototyping | $10–15 |
| USB-C data cables | Flashing from the Mac | $8–12 |

## Don't buy yet

Wait until we know the CTRL connector and its electrical characteristics:

- Male/female connectors for a pass-through harness
- Voltage level converters
- Isolated signal receivers
- RS-485 modules
- Relays

## Possible later additions

- Magnetic door sensor (~$5): extra door status, **not** a substitute for a real interlock
- Temperature sensor rated for sauna heat (~$8), if the controller won't report temperature

## Electrical notes

- ESP32 GPIO is 3.3 V and must not be wired straight to an unknown interface.
- The USB logic analyzer is **not isolated** from the MacBook. Don't clip it onto the sauna until
  we've measured the CTRL voltages and ground reference.

## Things to look for on the control panel PCB

| Component | What it tells us |
| --- | --- |
| Microcontroller | Architecture and serial peripherals |
| RS-485 transceiver (e.g. MAX485, SP3485) | Differential serial |
| Voltage regulator | Logic voltage |
| Connector silkscreen | TX / RX / GND / VCC labels |
| Crystal | Clock frequency (hints at baud rate) |
| PCB part number | Maybe a datasheet |
| Programming header | Debug access |
