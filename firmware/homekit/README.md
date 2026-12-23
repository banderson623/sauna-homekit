# HomeKit firmware

PlatformIO project for the ESP32-S3 (N8R8). Right now it's a **simulated** sauna: nothing is wired
to the sauna and nothing transmits on the bus. It lets us pair with Apple Home and try the controls
on the desk before the TM1628 protocol is understood.

## Accessory model

One accessory named **Sauna**: see the temperature, turn the IR heating panels on and off (Heat), and run
the two lights. The sauna always heats to its maximum, 158°F (70°C, from the owner's manual), so there's no
target to set.

| Home app tile | HomeKit service | Notes |
| --- | --- | --- |
| Temperature | `TemperatureSensor` | Current temperature only. A Thermostat would offer a target, and we don't want one. |
| Heat | `HeaterCooler` | The panel's "IR panels on" button. Heat mode only, no target. A `Switch` would land under "Other"; this puts it under Climate. Shows Heating while the panel's HEATING LED is lit and Idle while it cycles off at the target. A session lasts until Heat is turned off, 2 hours at most. |
| Interior Light | `LightBulb` with hue | The panel button steps through colors and a long press turns it off. Any color picked snaps to the nearest panel color. The palette in `SaunaModel.h` is a guess. The board's RGB LED (GPIO 38; 48 on some boards) shows the same color. |
| Exterior Light | `LightBulb` | On/off. |
| Sauna Ready | `OccupancySensor` | Turns on once Heat is on and it's past 130°F. Turn on its notifications in the tile's settings to get a "Sauna Ready" alert. |

**No timer tile.** A session runs until Heat is turned off or the panel's own timer reaches 00. The
panel's timer only goes to 90 minutes, so for a session started from HomeKit the firmware sets it back
to 90 when it gets to 60 (30 minutes in), which makes **2 hours** in all (`topUpTimer()` in
`SaunaModel.cpp`). It never tops up past 2 hours, and it leaves sessions started at the panel alone. HomeKit has no timer service; we tried a `Valve` (filed
under "Water" with a faucet icon) and a `Fan` whose speed was minutes, and neither felt right.

**Simulation.** Once a second, while a session is on, the simulated heaters cycle to hold 158°F and the
temperature follows (time constant 5 min); otherwise it drifts back toward 70°F. The timer gets topped up once
and ends the session after 2 hours. Heat always boots **off**, with no restart after power loss
([safety.md](../../docs/safety.md) #6).

**What comes later.** [`SaunaModel`](src/SaunaModel.h) is the one place the state lives, split by
where it will come from ([protocol.md](../../docs/protocol.md)):

| Field | Source once the bus is wired |
| --- | --- |
| `currentC` | Display RAM 4/6 (temperature digits), unit from RAM 0 bit 6 (°F) / bit 5 (°C) |
| `heatersOn` | HEATING LED, RAM 0 bit 2 |
| `timerMin` | Display RAM 8/10 (timer digits, lookup table) |
| `delayedStart` | PROGRAM LED, RAM 0 bit 3: the panel's own SET auto-start is pending |
| `sessionOn`, lights, `interiorColor` | Not on the display. Tracked from our own key presses |

`simulate()` gets replaced by a reader of the display frames, and `start()` sends a key press only when
`armed` is set by a local arming step at the sauna (safety.md #5). The panel's buttons only step:
ON/OFF goes panel on → heating → off, and Light C steps through colors, so pressing them from here means
tracking where the panel is. Because the light buttons leave no trace on the display, someone pressing
them at the sauna will put the Home app out of step.

## Status screen

An SSD1306 display on I2C (SDA GPIO 18, SCL GPIO 17, [wiring](../../docs/wiring/README.md#status-display)) shows
what `SaunaModel` holds. The layout, with the picture rotated 180° because the display is mounted upside down:

```
SIMULATED     WiFi OK
158°F
Heating           90m
```

- The state is Off, Heating, or Idle (the heaters are cycled off at the target).
- The minutes are the panel's timer, so they go from 60 back to 90 when a HomeKit session is topped up.
- "SIMULATED" stays until `SIMULATED` in `SaunaModel.h` is set to false.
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
3. Choose the room (**Garage**). The device can't choose its own room; the Home app always asks.
4. The services arrive grouped as one tile. Long-press → settings → **Show as Separate Tiles**
   to give each one its own tile.

**Changing the services.** HomeSpan numbers characteristics in the order they're created, and the
Home app caches those numbers. Adding a service in the middle (or removing or reordering one)
shifts them, and the whole accessory shows "No Response" even though the board is fine. Add new
services at the end, or unpair and pair again.

**Forecasting.** HomeKit has no tile that shows a time, so instead of "ready in N min" we send the
Ready notification. Once real readings come from the bus, a forecast could be projected from the
rate of rise if a place to show it turns up.

**Pairing again.** After removing the accessory in the Home app, type `H` in the serial monitor. It
deletes the board's pairings and makes a new accessory ID (Wi-Fi is kept). `U` alone clears the
pairings, but the Home app still recognizes the old ID and won't offer it under Add Accessory.
(`A` starts HomeSpan's setup access point; it doesn't reset anything.)

Change the setup code with the `S` CLI command before this goes on the real sauna, and keep it out of
git. Type `?` in the monitor for the rest of HomeSpan's commands, or `E` to erase all settings and
start over. See the [HomeSpan docs](https://github.com/HomeSpan/HomeSpan/tree/master/docs).
