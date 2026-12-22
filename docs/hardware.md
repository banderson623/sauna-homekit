# Hardware

How it all connects: [wiring/README.md](wiring/README.md) (schematic, breadboard layout, power-up steps).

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
| **4-channel digital isolator breakout, all channels one direction** (ADuM1400 or ISO7740 family). Three channels cover the TM1628's STB, CLK and DIO | Preferred. Side A runs off the sauna's 5V, side B off the ESP32's 3.3V, so it shifts the level *and* keeps the sauna's ground off the ESP32/Mac. One-way by design. | $8–15 |
| 74LVC125 or 74LVC245 buffer (DIP or breakout), powered at 3.3V | Cheaper and simpler if we confirm CTRL is safely low-voltage. Its inputs accept 5V, it barely loads the line, and it only drives toward the ESP32. Not isolated. | $1–5 |
| Multimeter | Measure CTRL voltages and ground before connecting anything | if you don't have one |

**We have a SparkFun Logic Level Converter, Bi-Directional** (BOB-12009, 4 channels, BSS138 + 10k pull-ups,
bought 12/18/26). It's fine for bench work. For CTRL it's a fallback, not the plan:
- It adds a 10k pull-up to 5V on every line it touches. That's probably harmless on lines that
  already idle high, but check with the LA1010 that the signals look the same with it attached.
- It passes signals both ways. If the ESP32 drives a pin low, the sauna's line goes low too.
  When it's on CTRL, firmware must only set those pins to `INPUT`.
- It doesn't isolate grounds.

For the permanent install, use the one-way isolator above.

The LA1010's inputs are rated ±50V, so it can watch 5V lines directly with no level shifter. It isn't
isolated from the Mac, though, so the ground rules in [safety.md](safety.md) still apply. Leave its
two PWM output pins unconnected: they transmit.

## Don't buy yet

Wait until we know the CTRL connector and its electrical characteristics:

- 6-pin male header (plus a few spare) that mates with the **gray spare cable's** connector, once the pitch
  is measured (JST XH 2.5 mm or PH 2.0 mm), and a bit of perfboard. Only needed if the spare is live on the bus.
- Bidirectional voltage level converters (see above for what to use instead)
- Isolated signal receivers
- RS-485 modules
- Relays

## Possible later additions

- TM1638 "LED&KEY" board (~$5–8): bench target for key emulation. Same command set as the TM1628;
  the second ESP32-S3 plays the roof controller. Worth getting now.
- For an inline DIO proxy (only if the spare port can't be used): a normally closed analog switch or relay
  as the fail-safe bypass. Pick once we know the clock rate.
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
