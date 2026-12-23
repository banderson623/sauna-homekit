# Hardware

The parts list for the build, and how it connects, is in [wiring/README.md](wiring/README.md#parts). This page is about
the choices.

## Bench tools

| Item | Why |
| --- | --- |
| **Kingst LA1010** USB logic analyzer | 16 channels, 100 MHz, inputs rated ±50 V, so it can watch 5 V lines directly. Uses Kingst's KingstVIS app (Mac supported). Leave its two PWM output pins unconnected: they transmit |
| Multimeter | Measure voltages and ground before connecting anything |
| Soldering iron | The ESP32, level converter and display come with loose header pins. Pushed-through pins don't make contact, which cost us a day |

The LA1010 is **not isolated** from the Mac, so the ground rules in [safety.md](safety.md) apply.

## Level converter

The panel's bus is 5 V and the ESP32's pins can only take 3.3 V. We use a **SparkFun BOB-12009** (4 channels, BSS138 + 10k
pull-ups on both sides).

- It works both ways, which pressing buttons needs: when the ESP32 pulls its side low, the sauna's side goes low.
- Its pull-ups are weak, so signals rise slowly. That's why the firmware samples the bus in software instead of using the
  ESP32's SPI hardware.
- It doesn't isolate grounds. With USB plugged in, the Mac shares the sauna's ground.

We looked at one-way digital isolators (ADuM1400, ISO7740) for listening only. They'd isolate the ground, but can't press buttons
without a separate return path.

## For a permanent build

- Soldered perfboard and a closed box, mounted away from the cabin's heat. The ESP32 module is rated to 65°C (149°F)
  and the sauna reaches 70°C (158°F).
- A keyed 6-pin JST XH header for the gray cable (check the pitch: [wiring](wiring/README.md#parts)).
- Either a load-tested 5 V from the ceiling box, or a USB charger with J1 left out.
