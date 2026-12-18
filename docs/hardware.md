# Hardware

## Ordered / to order (~$50–70)

| Item | Why | Est. |
| --- | --- | --- |
| ESP32-S3 N8R8 dev board ×2 (8 MB flash, 8 MB PSRAM, USB-C) | One for the sauna, one to fake a controller on the bench | $15–25 |
| **Kingst LA1010** USB logic analyzer (ordered 12/17/26) | 16 channels, 100 MHz, inputs rated ±50V, adjustable threshold. Uses Kingst's KingstVIS app (Mac supported) | $69 |
| Breadboard + jumper wire kit | Bench prototyping | $10–15 |
| USB-C data cables | Flashing from the Mac | $8–12 |

## Listening to 5V signals (receive-only)

The CTRL lines are probably 5V and the ESP32 is 3.3V. For sniffing we only need 5V → 3.3V,
in one direction, with nothing able to drive back onto the sauna's bus.

| Item | Why | Est. |
| --- | --- | --- |
| **4-channel digital isolator breakout, all channels one direction** (ADuM1400 or ISO7740 family) | Preferred. Side A runs off the sauna's 5V, side B off the ESP32's 3.3V, so it shifts the level *and* keeps the sauna's ground off the ESP32/Mac. One-way by design. | $8–15 |
| 74LVC125 or 74LVC245 buffer (DIP or breakout), powered at 3.3V | Cheaper and simpler if we confirm CTRL is safely low-voltage. Its inputs accept 5V, it barely loads the line, and it only drives toward the ESP32. Not isolated. | $1–5 |
| Multimeter | Measure CTRL voltages and ground before connecting anything | if you don't have one |

Avoid the common "bi-directional logic level converter" boards (BSS138 MOSFET + 10k resistors):
they add pull-up resistors to the sauna's lines and can drive back onto them if an ESP32 pin is misconfigured.

The LA1010's inputs are rated ±50V, so it can watch 5V lines directly with no level shifter. It isn't
isolated from the Mac, though, so the ground rules in [safety.md](safety.md) still apply. Leave its
two PWM output pins unconnected: they transmit.

## Don't buy yet

Wait until we know the CTRL connector and its electrical characteristics:

- Male/female connectors for a pass-through harness
- Bidirectional voltage level converters (see above for what to use instead)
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
