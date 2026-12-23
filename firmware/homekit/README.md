# HomeKit firmware

PlatformIO project for the ESP32-S3 (N8R8). It follows the sauna's panel bus
and controls heat and lights by pressing the panel's buttons electronically.
Until it hears the bus, HomeKit shows a **simulated** sauna, so everything can be tried on the desk.

| | Bus never heard since boot | Following the panel | Signal lost |
| --- | --- | --- | --- |
| Display | "No panel signal", SIMULATED | what the panel shows | "No panel signal" |
| HomeKit | simulated sauna, controls work | the real sauna, controls press its buttons | off, last temperature |

## Accessory model

One accessory named **Sauna**: see the temperature, turn the IR heating panels on and off (Heat), and run
the two lights. Starting heat from the Home app sets the target to 157°F (the panel's maximum is 158°F), so there's no
target to set.

| Home app tile | HomeKit service | Notes |
| --- | --- | --- |
| Temperature | `TemperatureSensor` | Current temperature only. A Thermostat would offer a target, and we don't want one. |
| Heat | `HeaterCooler` | The panel's "IR panels on" button. Heat mode only, no target. A `Switch` would land under "Other"; this puts it under Climate. Shows Heating while the panel's HEATING LED is lit and Idle while it cycles off at the target. A session lasts until Heat is turned off, 2 hours at most. |
| Interior Light | `LightBulb` with hue | The panel button steps through colors and a long press turns it off. Any color picked goes to the closest one the light has (`INTERIOR` in `SaunaModel.h`). The board's RGB LED (GPIO 38; 48 on some boards) shows the same color. |
| Exterior Light | `LightBulb` | On/off. |

**No timer tile.** A session runs until Heat is turned off or the panel's own timer reaches 00. The
panel's timer only goes to 90 minutes, so for a session started from HomeKit the firmware sets it back
to 90 when it gets to 60 (30 minutes in), which makes **2 hours** in all (`workSession()` in
[`SaunaControl.h`](src/SaunaControl.h)). It never tops up past 2 hours, and it leaves sessions started at the panel alone. HomeKit has
no timer service; we tried a `Valve` (filed under "Water" with a faucet icon) and a `Fan` whose speed was minutes, and
neither felt right.

**Simulation.** Once a second, while a session is on, the simulated heaters cycle to hold 157°F and the
temperature follows (time constant 5 min); otherwise it drifts back toward 70°F. The timer gets topped up once
and ends the session after 2 hours. Heat always boots **off**, with no restart after power loss
([safety.md](../../docs/safety.md) #6).

## Listening to the panel

[`SaunaBus.h`](src/SaunaBus.h) reads the bus ([protocol](../../docs/protocol.md), [wiring](../../docs/wiring/README.md)).
GPIO 4–7 are plain inputs, except DIO during a button press (below). An interrupt fires when a strobe goes low, then samples the frame in
software. The ESP32's SPI slave hardware looked like the obvious choice, but on the real bus it counted
extra clock ticks. It listens to both strobes, so it works with them wired either way round.
Reading blocks core 1 for up to 3 ms per frame, which is why the display runs on core 0.
[`PanelDecoder.h`](src/PanelDecoder.h) turns frames into state, and `SaunaModel::follow()` hands it to HomeKit:

| Field | Source |
| --- | --- |
| `currentC` | temperature digits, once they've held still for 1.5 s. While someone sets the target the panel blinks the *target* on the same digits, so those are ignored |
| `heatersOn` | HEATING LED |
| `timerMin` | timer digits, held still for 1.5 s |
| `sessionOn` | starts when HEATING lights, ends on an ON/OFF press or timer 00. HEATING alone isn't enough: it goes out whenever the sauna sits at its target |
| lights | not on the display, so counted from presses of the two light buttons |

Where it can be wrong:

- Lights are counted, never seen. If one gets out of step, its tile reads backward (see [below](#controlling-the-sauna)).
- While the sauna is fully off the panel shows no temperature, so HomeKit keeps the last one.
- A long press on the interior light button counts as off after 1 second, which is a guess.
- If the ESP32 starts mid-session while HEATING happens to be out, Heat reads off until the heaters cycle back on.
- 100°F and up: the hundreds digit has never been seen. Anything lit there is taken as a 1.

## Controlling the sauna

The controller polls a second, empty panel slot. To press a button, `pressButton()` in [`SaunaBus.h`](src/SaunaBus.h) answers those
key reads as if a panel were there, then goes silent again. The real panel keeps working the whole time.
[`SaunaControl.h`](src/SaunaControl.h) decides what to press and checks the panel's display afterward.

| Home app | What it does |
| --- | --- |
| Heat or a light on, while the sauna is fully off | One ON/OFF press to wake it, sent only while the panel is completely dark. No heat unless Heat was asked for |
| Heat on | One ON/OFF press, then waits for HEATING to light. No second try. Then sets the target to **157°F** (`TARGET_F`) |
| Heat off | One ON/OFF press. Presses again if HEATING is still lit |
| Timer top-up (automatic) | Holds Time ▲ or ▼ for a change of 12 minutes or more and lets go early ([`ButtonHold.h`](src/ButtonHold.h)), then taps, then checks the display and corrects |
| Lights | One press; the interior light goes off with a 1.5 s hold |
| Interior Light color | Short presses until it reaches the closest color the light has, passing the ones between: white, red, green, blue, orange, yellow, purple, then a color cycle that can't be picked from HomeKit |

- **Heat can be turned on from anywhere, with no arming step** ([safety.md](../../docs/safety.md) #5). Nothing checks that the
  cabin is clear.
- A session started from the Home app runs 2 hours at most: the timer is set back to 90 at 60, once. One started at the panel is left
  alone, and the Home app can't add time to it.
- Nothing is pressed at startup, and a press that can't go out (no signal) is dropped, not saved for later.
- It checks that one slot is empty and the other has a panel in it, so the wiring order doesn't matter.
- DIO is open drain and an output only during a press. It lets go at once if the real panel is addressed or the clock stops.
- While the target is being set, the panel shows it on the temperature digits, so HomeKit's temperature holds still for 6.5 s after
  any Temp press.
- SET and F/C are never pressed. `PANEL_CONTROL` in `SaunaBus.h` turns all control off.
- **Light tiles show that a press was sent, not that the light changed**, because lights aren't on the display.
  They're saved in flash for updates and crashes ([`LightMemory.h`](src/LightMemory.h)), and assumed off after a power loss. Holding the interior button at the panel until it's off gets on/off back in step.

## Test

```bash
firmware/homekit/test/run.sh
```

Runs on the computer, no board needed. It replays the real captures through the decoder and compares with
`test/expected.txt`, then runs the heat, timer and target logic against a pretend control box
([`control.cpp`](test/control/control.cpp)). Run it before flashing.

## Status screen

An SSD1306 display on I2C (SDA GPIO 1, SCL GPIO 2, [wiring](../../docs/wiring/README.md#status-display)) shows
what the sauna's panel shows, blinking included:

```
[POWER] [HEATING]  PROGRAM      highlighted = lit
 1 5 8 °F           2 3         temperature, timer
WiFi OK       LIGHT  COLOR      the lights aren't on the real panel (see above)
```

- In SET mode the digits are the delayed start's hours and minutes, as on the panel.
- The display is optional. The firmware looks for it at 0x3C and 0x3D once a second and runs the same without it.
- Ours is 128x64 at 0x3C. A 128x32 module needs a different `SCREEN_HEIGHT` and layout in [`SaunaScreen.h`](src/SaunaScreen.h).

Drawn with [Adafruit SSD1306](https://github.com/adafruit/Adafruit_SSD1306) and
[Adafruit GFX](https://learn.adafruit.com/adafruit-gfx-graphics-library).

## Build and flash

**Take jumper J1 out before plugging in USB** ([power rule](../../docs/wiring/README.md#power-rule)).

```bash
brew install platformio
cd firmware/homekit
pio run
pio device list
```

The board shows up twice: the CH343 **UART** port (`USB Single Serial`, VID 1A86) and the native
**USB** port (`USB JTAG/serial debug unit`, VID 303A). Serial output goes to the UART port. Pass the
port name from `pio device list`:

```bash
pio run -t upload --upload-port /dev/cu.usbmodem5C940979911
pio device monitor -p /dev/cu.usbmodem5C940979911
```

## Join Wi-Fi and pair

1. In the serial monitor, type `W` and enter the Wi-Fi name and password (HomeSpan's CLI). It reboots
   and joins the network. The password is stored on the board, never in git.
2. In the Home app: **+ → Add Accessory → More options…**, pick **Sauna**, accept "Uncertified
   Accessory" and enter HomeSpan's default setup code **466-37-726**.
3. Choose the room. The device can't choose its own; the Home app always asks.
4. The services arrive grouped as one tile. Long-press → settings → **Show as Separate Tiles**
   to give each one its own tile.

**Changing the services.** HomeSpan numbers characteristics in the order they're created, and the
Home app caches those numbers. Adding a service in the middle (or removing or reordering one)
shifts them, and the whole accessory shows "No Response" even though the board is fine. Add new
services at the end, or unpair and pair again.

**Pairing again.** After removing the accessory in the Home app, type `H` in the serial monitor. It
deletes the board's pairings and makes a new accessory ID (Wi-Fi is kept). `U` alone clears the
pairings, but the Home app still recognizes the old ID and won't offer it under Add Accessory.
(`A` starts HomeSpan's setup access point; it doesn't reset anything.)

**Change the setup code** with the `S` CLI command, because the default one is public, and keep yours out of git. Type `?` in the monitor for the rest of HomeSpan's commands, or `E` to erase all settings and
start over. See the [HomeSpan docs](https://github.com/HomeSpan/HomeSpan/tree/master/docs).
