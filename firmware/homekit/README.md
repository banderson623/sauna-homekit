# HomeKit firmware

PlatformIO project for the ESP32-S3 (N8R8). Right now it's a **simulated** sauna: nothing is wired
to the sauna and nothing transmits on the bus. It lets us pair with Apple Home and try the controls
on the desk before the TM1628 protocol is understood.

## Accessory model

One accessory named **Sauna** with three services:

| Home app control | HomeKit service | Notes |
| --- | --- | --- |
| Current temperature, target temperature, heat on/off | `Thermostat` ("Heater") | Modes limited to Off and Heat. Target range set to 40–65°C (104–149°F). |
| Light | `LightBulb` ("Light") | On/off only. |
| Timer | `Valve` ("Timer") | Duration setting plus a live countdown. |

**Why a Valve for the timer.** HomeKit has no timer service. A `Valve` is the only built-in service
the Home app draws with a duration picker (`SetDuration`) and a countdown (`RemainingDuration`), so
you see "N min remaining" without a custom characteristic. A switch or fan with a custom characteristic
would need a third-party app (Eve, Controller) to show the time, and the Home app would ignore it.

The timer and the heater are one session: turning either on starts heat for the set duration, turning
either off stops both, and when the countdown reaches zero the heat goes off. The downside is that the
tile looks like a water valve.

**Simulation.** Once a second the temperature moves toward the target while heating and toward 70°F
when off (time constant 5 min). Heat always boots **off**, with no restart after power loss
([safety.md](../../docs/safety.md) #6).

**What comes later.** [`SaunaModel`](src/SaunaModel.h) is the one place the state lives.
The services in [`SaunaServices.h`](src/SaunaServices.h) only copy it to and from HomeKit. When the
bus is decoded, `simulate()` gets replaced by readings from the panel, and `start()` sends a key press
only when `armed` is set by a local arming step at the sauna (safety.md #5).

## Build and flash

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
4. The three services arrive grouped as one tile. Long-press → settings → **Show as Separate Tiles**
   to get Heater, Light and Timer as their own tiles.

Change the setup code with the `S` CLI command before this goes on the real sauna, and keep it out of
git. Type `?` in the monitor for the rest of HomeSpan's commands, or `E` to erase all settings and
start over. See the [HomeSpan docs](https://github.com/HomeSpan/HomeSpan/tree/master/docs).
