# CTRL protocol (living spec)

Status: **unknown**. Everything below is a template to fill in as we learn.

## Physical layer

| Pin | Wire color | Voltage (idle) | Notes |
| --- | --- | --- | --- |
| 1 | | | |

- Connector type:
- Ground shared with mains? (measure before connecting anything):

## Signal type

Candidates, in order of likelihood:

1. **TM16xx LED driver bus (leading hypothesis, 12/18/26).** The keypad has several 7-segment
   displays and nine buttons, which is what chips like the TM1628, TM1637 and TM1638 do: drive
   segments and scan keys. If so, the keypad is "dumb", the roof board is the master, and the wires are:
   - 4 wires: 5V, GND, CLK, DIO (TM1637, 2-wire, I²C-like but not real I²C)
   - 5 wires: 5V, GND, CLK, DIO, STB (TM1628 / TM1638, 3-wire)
   - The roof board sends raw segment bitmaps (not numbers) and polls a key-scan byte.
2. UART (TTL) to a small MCU on the panel. A 4-wire harness (5V, GND, TX, RX) also fits this.
3. RS-485 (UART over a differential pair), more likely if the harness is long.
4. Proprietary pulse protocol.

How to tell them apart: a CLK line with regular bursts of clock pulses means TM16xx;
no clock line, with idle-high data that has fixed-width bits, means UART.
The chip markings on the back of the keypad PCB would settle it right away.

What TM16xx would mean for us:
- **Monitoring is easier.** Decode the segment bitmaps the roof board sends to get temperature and time shown on the display.
- **Control is harder.** Pressing a button means answering the roof board's key-scan reads on
  the shared DIO line, so we'd be transmitting on CTRL. That stays in phase 3 (see [safety.md](safety.md)).
- **5V logic.** The ESP32 needs level shifting to listen.

## Baud rate

| Bit duration | Baud |
| --- | --- |
| 416.7 µs | 2,400 |
| 208.3 µs | 4,800 |
| 104.2 µs | 9,600 |
| 52.1 µs | 19,200 |
| 26.0 µs | 38,400 |
| 8.7 µs | 115,200 |

Measured: _TBD_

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
- [ ] Temperature rising during a session
- [ ] Local shutdown
- [ ] Normal session expiry

## Packet structure

_TBD._ Look for: headers, message types, lengths, temperature / timer fields, status flags,
checksums, request/response pairs.

## Messages

| Direction | Bytes | Meaning | Confidence |
| --- | --- | --- | --- |
