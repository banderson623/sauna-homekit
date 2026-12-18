# CTRL protocol (living spec)

Status: **unknown**. Everything below is a template to fill in as we learn.

## Physical layer

| Pin | Wire color | Voltage (idle) | Notes |
| --- | --- | --- | --- |
| 1 | | | |

- Connector type:
- Ground shared with mains? (measure before connecting anything):

## Signal type

Candidates, in order of likelihood: UART (TTL), RS-485 (UART over differential pair), I²C, proprietary pulse protocol, plain keypad matrix.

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
`YYYY-MM-DD_<experiment>.sr` (PulseView) or `.csv`.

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
