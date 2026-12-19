# 12/19/26: spare connector, second try (common ground found)

File: [2026-12-19_spare-connector-2.kvdat](2026-12-19_spare-connector-2.kvdat)
(LA1010, 5.0V CMOS / 2.5 V threshold, 10 MHz, 500 ms, channels 0–3 used).

## Ground: confirmed good

Compared with the [first capture](2026-12-19_spare-connector-idle.md):

| | First capture | This capture |
| --- | --- | --- |
| One-sample (100 ns) glitches | 232–1,492 per channel | **0** |
| Idle level | low | **high** (as a TM1628 bus should be) |
| Clock edges per frame | random | exactly **16 / 96 / 240** (8 / 48 / 120 clocks = 1 / 6 / 15 bytes) |

Clean, exact bit counts only happen with a real shared ground. The first capture's problem was the ground.

## Channels (inferred from the signals, please confirm against the wiring)

| Channel | Looks like | Why |
| --- | --- | --- |
| CH0 | **CLK** | Idles high, toggles only while an STB is low, always exactly 8 clocks per byte |
| CH1 | **STB (a)** | Idles high, goes low around each frame |
| CH2 | **STB (b)** | Same, but sometimes at different times from CH1 |
| CH3 | **5 V** (probably) | Flat high for the whole capture. Not DIO, which would toggle during writes |
| (not captured) | **DIO** probably | The 6th pin. GND was on the clip |

## The traffic

**Every ~20.6 ms, the controller reads keys from both STBs, one after the other:**

```
STB a low ~1.4 ms: 48 clocks = 6 bytes  → 0x42 (read keys) + 5 key bytes
  ~0.1 ms later
STB b low ~1.5 ms: 48 clocks = 6 bytes  → 0x42 (read keys) + 5 key bytes
```

**When the display changes, it writes to both STBs at the same time** (STB b falls ~2.3 µs after STB a):

```
STB a+b low  ~200 µs:   8 clocks =  1 byte   → display mode command
STB a+b low  ~140 µs:   8 clocks =  1 byte   → data command (0x40)
STB a+b low ~2.7 ms:  120 clocks = 15 bytes  → 0xC0 address + 14 bytes of display memory
STB a+b low  ~200 µs:   8 clocks =  1 byte   → display control (0x8x)
```

Byte meanings are assumed from the TM1628 datasheet. We can't confirm them without DIO.

Seen at ~14.9 ms and ~118 ms in this capture (twice in 500 ms).

**Clock speed:** ~5.8 µs per clock during display writes (~170 kHz), ~10 µs during key reads with
30–70 µs pauses between bytes. That's slow enough for an ESP32 to follow, and even to answer, with
interrupts, no special hardware needed. (To confirm when we build it.)

## What this means

**The controller drives two separate STB lines, writes the same display to both, and reads keys from each.**
It's built for two panels (probably inside + outside the cabin), and one panel position is empty today.
That's exactly what second-panel emulation needs: an ESP32 on the empty STB can answer the key reads
there without touching the real panel's traffic.

Against [validate-spare-panel-port.md](../../docs/validate-spare-panel-port.md):
- Q1 connected: **yes**
- Q3 own STB: **yes**, two STBs on this cable
- Q4 controller toggles it: **yes**
- Q5 key reads on it: **yes, `0x42`-sized reads every 20.6 ms**. Whether it *acts* on presses from the empty
  position is still to prove (the real-panel swap test, or the emulator).

Open:
- Which STB belongs to the real panel, and which is the empty position? Check by continuity from the panel's
  TM1628 STB pin, or capture with the panel unplugged and see which key reads change.
- What does the controller read back today from the empty position? Needs DIO in the capture.
  (If DIO idles high there, it reads `0xFF` = "all keys", and must be ignoring that.)

## Next capture

Same setup, plus **DIO** on CH4 (the spare pin not yet clipped). Then press a few buttons on the real panel
while capturing, so we can see which STB's key bytes change.
