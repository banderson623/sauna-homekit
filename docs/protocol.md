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

_TBD._ For each frame: the command byte, the display RAM contents, and the key-scan reply.
Build a table mapping RAM bits to segments (a–g, dp) for each digit and to the F, C, POWER, PROGRAM and HEATING LEDs.

## Key map

Which bit of the 5-byte key reply each button sets (from the "hold each button" experiment).

| Button | Byte | Bit |
| --- | --- | --- |
| ON/OFF | | |
| SET | | |
| Temp ▲ | | |
| Temp ▼ | | |
| Time ▲ | | |
| Time ▼ | | |
| F/C | | |
| Light | | |
| Light C | | |

## Messages

| Direction | Bytes | Meaning | Confidence |
| --- | --- | --- | --- |
| roof → both | `03` | display mode 7 grids × 10 segs | high |
| roof → both | `40` | write display, auto-increment | high |
| roof → both | `C0` + 14 bytes | display RAM from address 0 (only even addresses used so far) | high |
| roof → both | `8A` | display on, brightness 2 | high |
| roof ↔ STB b | `42` → `00 00 00 00 00` | key read, real panel, no key | high |
| roof ↔ STB a | `42` → `FF FF FF FF FF` | key read, empty position: nobody answers, DIO pulled up | high |
