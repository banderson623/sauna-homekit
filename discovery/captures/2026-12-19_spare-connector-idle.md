# 12/19/26: spare connector, sauna plugged in

File: [2026-12-19_spare-connector-idle.kvdat](2026-12-19_spare-connector-idle.kvdat)
(KingstVIS 3.6.6, LA1010, 5.0V CMOS / 2.5 V threshold, 10 MHz, 500 ms, channels 0–3 used).

Read it with `python3 discovery/analysis/kvdat.py <file>` (add `START_US END_US` for a waveform).

**Not recorded:** which spare pin went to which channel, where the LA1010's GND clip was, whether the panel
was plugged in, and whether the sauna was on. Fill these in:

| LA1010 channel | Spare pin / wire | Notes |
| --- | --- | --- |
| CH0 | | |
| CH1 | | |
| CH2 | | |
| CH3 | | |
| GND | | |

## What's in it

```
ch0: idle low, 7214 edges, high  3%, pulses ~2 µs high / ~3.8 µs low inside bursts
ch1: idle low, 7806 edges, high  4%, mostly 0.1–1 µs pulses, 1190 one-sample glitches
ch2: idle high→low, 5977 edges, high 3%, mostly 0.1–1 µs pulses, 762 one-sample glitches
ch3: idle high→low, 9653 edges, high 12%, mostly 0.1–1 µs pulses, 1492 one-sample glitches
```

One burst (µs 19,890–23,000, ~26 µs per column):

```
ch0  _***__*_*__***__***_**‾*__*‾*__***__***_***__****__**___***_‾*‾_‾_***__*_*_****_****__***_‾**_*_***__**__***__***________
ch1  _____________________________________________________*__***_****_****_****‾_***‾**_*_****‾_*_*__**__****‾***‾‾***________
ch2  ****_****‾‾***__***‾_***__***‾‾***‾*****_*_*‾_***‾‾*______________________________________________________________*______
ch3  *******‾*‾‾***__***‾****__***‾‾***‾****‾***‾‾****‾‾*____***‾***‾********‾*‾****‾***_*‾***‾_**‾**********‾***‾‾***________
```

### Solid observations

- **Activity repeats about every 20.6 ms** (≈ 48 times a second), in **bursts of ~3 ms**, with long quiet gaps between.
- Each burst has **two phases**: ch2 is busy for the first ~1.4 ms, ch1 for the next ~1.5 ms, never both at once.
  ch0 and ch3 are busy throughout. That fits a TM1628 refresh: write the display, then read the keys.
- So *something* on the spare cable sees the bus traffic.

### But it doesn't look like a cleanly driven TM1628 bus

- A TM1628's STB and CLK **idle high**. Here everything idles **low**.
- Thousands of **100–500 ns glitches**, and edges on different channels often land within ±0.3 µs of each other
  (15–30% of edges). That's what capacitive crosstalk or a missing ground looks like, not a driven 5 V line.

Two likely explanations:
1. **LA1010 GND wasn't connected to the sauna's ground** (or was on the wrong pin), so every input floated.
2. **The spare's wires aren't driven at the roof end**, and we're seeing crosstalk from the panel cable running next to it.
   If so, the spare isn't a second panel port and second-panel emulation is out.

## Next capture

1. With the multimeter, find the spare pin that reads 0 V against the panel's GND (or beeps to it, sauna unplugged).
   Put the LA1010's GND clip there.
2. Measure each spare pin's DC voltage against that GND first ([validate-spare-panel-port.md](../../docs/validate-spare-panel-port.md) test 3).
   A driven, idle TM1628 line sits near 5 V; a floating one wanders or reads near 0.
3. Capture all spare pins again **and**, if possible, the panel's own STB/CLK/DIO on CH4–CH6 as a known-good reference.
4. Write down the channel ↔ pin table above before capturing.
