# HomeKit firmware

PlatformIO project for the ESP32-S3. Right now it's a **simulated** sauna: a switch and a temperature
sensor whose reading drifts toward ~136°F when the switch is on. It lets us pair with Apple Home and
test everything on the desk before touching the sauna.

## Flash

```bash
cd firmware/homekit
pio run -t upload
pio device monitor
```

## Join Wi-Fi and pair

1. In the serial monitor, type `W` and enter the Wi-Fi name and password (HomeSpan's CLI).
2. In the Home app: Add Accessory → More options → "Sauna".
3. Use HomeSpan's default setup code **466-37-726**. Change it with the `S` CLI command before
   this goes on the real sauna.

Type `?` in the serial monitor for the rest of HomeSpan's commands.
See the [HomeSpan docs](https://github.com/HomeSpan/HomeSpan/tree/master/docs).

## Planned layout

Keep HomeKit separate from the sauna protocol so the simulation can be swapped for the real thing:

```
src/
├── main.cpp            setup + HomeSpan accessory
├── homekit.cpp         HomeKit services
├── sauna_protocol.cpp  CTRL encode/decode (after discovery)
├── sauna_state.cpp     current temp, target, timer, heating
├── safety.cpp          arming, power-on-off, feedback checks
└── config.h
```
