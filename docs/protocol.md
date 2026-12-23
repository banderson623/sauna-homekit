# CTRL protocol (living spec)

Status: **bus decoded (12/21/26), key map and segment map open.** The control panel is a `TM1628` LED driver / key
scanner (see [control-panel.md](control-panel.md)), so CTRL is almost certainly the TM1628's 3-wire
serial bus, with the roof control box as master.

## Physical layer

6-pin connector on the panel PCB, 6-wire ribbon to the roof control box.

| Pin | Wire color | TM1628 pin (by continuity) | Voltage (idle) | Function |
| --- | --- | --- | --- | --- |
| 1 | | | | |
| 2 | | | | |
| 3 | | | | |
| 4 | | | | |
| 5 | | | | |
| 6 | | | | |

Expected: VDD (5 V), GND, STB, CLK, DIO, and one unknown.

**Spare gray connector (12/21/26, capture 4):** 6 pins, numbered 1–6, all wires the same color. Every pin is
live, including DIO.

| Pin | Signal | Capture 4 channel | Notes |
| --- | --- | --- | --- |
| 1 | GND | GND clip | |
| 2 | 5 V | CH11 | steady high, meter check still to do |
| 3 | STB a | CH12 | the **empty** slot: nobody answers key reads (`FF`) |
| 4 | STB b | CH13 | the **real panel**'s strobe |
| 5 | CLK | CH14 | |
| 6 | DIO | CH15 | shared with the real panel |

The spare cable carries **both** strobes, so the ESP32 can use it alone: listen to CLK and DIO, and answer
key reads on STB a (pin 3). The real panel's own connector is probably wired the same way, but that's unchecked.
Which end of the connector is pin 1 isn't recorded yet.

- Connector: 6-pin, JST-style, pitch _TBD_ (2.5 mm XH or 2.0 mm PH)
- Ground shared with mains? (measure before connecting anything):

## Bus layout (12/19/26)

**Two STB lines**, shared CLK (and presumably shared DIO). Display writes go to both STBs at once.
Key reads (6 bytes: `0x42` + 5) alternate: STB a, then STB b, every ~20.6 ms.
The display is rewritten to both every ~103 ms, whether or not anything changed.
Details: [2026-12-19_spare-connector-2.md](../discovery/captures/2026-12-19_spare-connector-2.md).

## Signal type

**TM1628 3-wire serial** (confirmed by the chip, waiting on a capture):
- STB low frames each command. CLK is clocked by the master. Data is on DIO, LSB first, sampled on the CLK rising edge.
- Looks like SPI mode 3, LSB first, with STB as chip select.
- Command bytes: `00xxxxxx` display mode, `0x40`/`0x44` write display, `0x42` read keys,
  `0xC0`+addr set address, `0x80`–`0x8F` display control.
- Display RAM: 14 bytes of raw segment bits. Key read: 5 bytes back from the panel on DIO.

Ruled out by the photos: UART, RS-485, TM1637 (2-wire).

## Prior art

[BlockThor/TM1628](https://github.com/BlockThor/TM1628) (read 12/19/26): a small Arduino driver from 2012 for
TM1628 DVD front panels. It plays the **master** (our roof box's role), so it's a reference for the bench rig,
not for emulating the panel.

- **Agrees with our captures:** key read is `0x42` then 5 bytes (our 48-clock frames), and display RAM is
  14 bytes. It writes one byte at a time (`0x44` + `0xC0|addr` + byte). Our roof box sends
  8 + 8 + 120 + 8 clocks instead, which looks like display mode, `0x40` (auto-increment), `0xC0` + 14 bytes,
  then display control (`0x8x`). Confirm when DIO is decoded.
- **Wiring is board-specific:** on its DVD board, each even RAM address holds one *segment* (a–g) and the bit
  picks the *digit*. That's the reverse of the datasheet's usual layout. Our panel could be wired either way,
  so map it from captures (the F/C toggle helps).
- **Don't copy its key decoding:** `getButtons()` ORs the 5 reply bytes into one byte, shifted by 0–4 bits, so
  different keys can land on the same bit. Keep all 5 bytes.
- **No timing delays:** it bit-bangs at full speed. That's fine on a 16 MHz AVR, but an ESP32 would clock
  faster than the TM1628 allows. Our roof box runs ~5.8–10 µs per clock.
- **License:** the driver has no license, and its font header is GPLv3. Read it, but don't copy code into this
  MIT repo.

## Clock rate

Measured: _TBD_. The TM1628 allows up to about 1 MHz, so sample the LA1010 at 10 MHz or more.

From the second (clean) capture on 12/19/26: ~5.8 µs per clock during display writes (~170 kHz), ~10 µs during
key reads with 30–70 µs pauses between bytes.

Earlier, from the first (noisy) capture: the controller refreshes about every
**20.6 ms**, each refresh lasting **~3 ms** in two phases of ~1.4 ms and ~1.5 ms. Pulses inside a burst are a few µs wide,
so the clock looks like ~100–200 kHz, not 1 MHz. Confirm on a clean capture.

## Experiments

One capture per experiment, change one thing at a time. Save to `discovery/captures/` as
`YYYY-MM-DD_<experiment>.kvdat` (KingstVIS) plus a `.csv` export for the Python scripts.

- [ ] Idle controller, 30 s
- [ ] Normal power-on
- [ ] Temperature +1°F
- [ ] Temperature −1°F
- [ ] Timer +1 min
- [ ] Timer −1 min
- [ ] Interior light toggle
- [ ] Color light ("C") toggle
- [ ] F/C toggle (same temperature, different digits: helps map segments)
- [ ] Hold each button for 2 s (which key-scan bit belongs to which button)
- [ ] Temperature rising during a session
- [ ] Local shutdown
- [ ] Normal session expiry

## Packet structure

Each display refresh: `03`, `40`, `C0` + 14 bytes of RAM, `8A`. Only even addresses have been non-zero so far.

| RAM address | Holds | Evidence |
| --- | --- | --- |
| 0 | indicator LEDs: bit 6 = °F, bit 5 = °C, bit 4 = **POWER** LED (lit whenever the sauna is awake; fully off, all of RAM is `00`, seen 12/22/26), bit 3 = **PROGRAM** LED (lit in SET mode, confirmed), bit 2 = **HEATING** LED (lit by ON/OFF, confirmed on the panel; per the manual it goes off while the sauna sits at its target, so it means "heaters on now", not "session running") | `50` in °F, `30` after F/C, `34` after ON, `38` in SET |
| 2 | always `00` so far (temperature hundreds digit, blank below 100?) | |
| 4, 6 | temperature tens and ones | see map below |
| 8, 10 | timer tens and ones | `7D 3F` = 90 (panel confirmed) |

**Temperature digits use a non-standard segment wiring.** The bit → segment map that makes every value seen
a digit, and agrees with °F ↔ °C, is bit 0 = g, 1 = c, 2 = d, 3 = e, 4 = b, 5 = f, 6 = a. With it:
`6F 5D` = 62 (°F), `12 52` = 17 (°C, matches 62°F; **confirmed on the panel 12/21/26**), `52 7E` = 70, `6F 77` = 69, and capture 4's `6F 7E` = 60.
**Confirmed 12/21/26:** the panel blinks 70 when Temp ▲ is pressed, which rules out the one other map that fit
(bits 0 and 3 swapped, which would have read 79).
**Timer digits** are wired differently again (both positions the same). Confirmed on the panel 12/21/26:
`3F` = 0, `1C` = 7, `7F` = 8, `7D` = 9 ([capture 6](../discovery/captures/2026-12-21_capture-6-timer-down.md)).
So bit 6 = g, bit 1 = e, bit 3 = b (from `75` = 5 in SET mode, confirmed on the panel), bits 2 and 4 = a and c in some order, and bits 0 and 5 = d and f in some order. Seeing
1–6 on the timer (a real session counting down will do it) settles the rest. Firmware can decode with a
lookup table of seen bytes until then. After Time ▲ from 90 the timer showed `3F 3F` (00), so it wraps.

**The open segments don't stop us reading it (12/22/26).** Under all four possible wirings every digit has its own
byte with no clashes: 1 = `0C`/`18`, 2 = `4F`/`5B`/`6E`/`7A`, 3 = `5D`/`7C`, 4 = `4D`/`59`/`6C`/`78`, 6 = `77`
(assuming 6 has its top bar, like the temperature digits). The firmware accepts them all.

## Key map

Which bit of the 5-byte key reply each button sets. Bytes are numbered 1–5 after the `42`. The real panel
answers on STB b; a pressed key reads 1. From [capture 5](../discovery/captures/2026-12-21_capture-5-top-row.md).
TM1628 key bits: byte *n* bit 0/1 = K1/K2 on SEG(2n−1), bit 3/4 = K1/K2 on SEG(2n).

| Button | Byte | Bit | Reply | Matrix |
| --- | --- | --- | --- | --- |
| Time ▼ | 1 | 0 | `01 00 00 00 00` | K1 · SEG1 |
| Time ▲ | 1 | 3 | `08 00 00 00 00` | K1 · SEG2 |
| Temp ▼ | 2 | 0 | `00 01 00 00 00` | K1 · SEG3 |
| Exterior light (listed as Light C until 12/22/26) | 2 | 3 | `00 08 00 00 00` | K1 · SEG4 |
| Interior color light (listed as Light until 12/22/26) | 3 | 0 | `00 00 01 00 00` | K1 · SEG5 |
| SET (delayed start) | 3 | 3 | `00 00 08 00 00` | K1 · SEG6 |
| ON/OFF | 4 | 0 | `00 00 00 01 00` | K1 · SEG7 |
| F/C | 4 | 3 | `00 00 00 08 00` | K1 · SEG8 |
| Temp ▲ | 5 | 0 | `00 00 00 00 01` | K1 · SEG9 |

All nine buttons sit on K1, one per SEG line, SEG1–SEG9 in order. K2 is unused.
Captures: [5](../discovery/captures/2026-12-21_capture-5-top-row.md) (top row),
[7](../discovery/captures/2026-12-21_capture-7-other-buttons.md) (ON/OFF, SET, Light, Light C).

**A listener also sees key presses**, because the panel's replies are on the same DIO. The firmware follows the
lights and ON/OFF that way.

**Neither light button changes the display**, so the panel bus can't tell us whether a light is on. HomeKit
light state would have to be tracked from our own presses, or read from a separate sensor.

**The controller acts on key replies in the empty slot (confirmed 12/22/26).** The ESP32 answered the empty slot's reads with
the exterior light's key for 8 reads and the real light changed. Second-panel emulation works.

## Panel behavior (from the manual)

From the Canadian Spa owner's manual for HY-Y202/204/360/380/350 (2016), pages 14–15
([PDF](https://secure.img1-fg.wfcdn.com/docresources/35619/45/450286.pdf), not kept in this repo):

- **ON/OFF:** the first press powers the panel up (lights and Bluetooth work, heaters off). The next press starts
  heating, and another press turns the sauna off.
- **SET is a delayed start, not a clock.** It lights PROGRAM. Temp ▲/▼ set hours and Time ▲/▼ set minutes,
  00:00–23:59. The panel's `23` / `05` is a stored delay of 23 h 05 min. The sauna starts heating once it
  elapses. This is a factory auto-start path to keep in mind for the safety rules.
- **Target temperature:** 67–158°F / 25–70°C, so the 70°C we saw is the maximum.
- **Timer:** 0–90 minutes (which explains 90 → 00 on Time ▲). It counts down from the start, before the sauna
  reaches its target. Holding an arrow speeds it up. Values are saved after 5 s without input.
- **Light C** cycles the interior LED colors: white, red, green, blue, orange, yellow, purple, color cycle (seen 12/22/26). **Light** switches the exterior light on and off.

## Messages

| Direction | Bytes | Meaning | Confidence |
| --- | --- | --- | --- |
| roof → both | `03` | display mode 7 grids × 10 segs | high |
| roof → both | `40` | write display, auto-increment | high |
| roof → both | `C0` + 14 bytes | display RAM from address 0 (only even addresses used so far) | high |
| roof → both | `8A` | display on, brightness 2 | high |
| roof ↔ STB b | `42` → `00 00 00 00 00` | key read, real panel, no key | high |
| roof ↔ STB a | `42` → `FF FF FF FF FF` | key read, empty position: nobody answers, DIO pulled up | high |
