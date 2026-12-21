# 12/21/26: top row of buttons, one at a time

File: [2026-12-21_capture-5-top-row.kvdat](2026-12-21_capture-5-top-row.kvdat)
(LA1010, 2.5 V threshold, **1 MHz**, 11.7 s, same clips as [capture 4](2026-12-21_capture-4.md):
CH12 STB a, CH13 STB b, CH14 CLK, CH15 DIO on the spare connector).

Pressed in order: F/C, Temp ▲, Temp ▼, Time ▲, Time ▼. Every frame decoded with the expected bit count, even at
1 MHz (CLK highs are 2–3 µs, so use 2 MHz or more next time for margin).

Key reads on STB b (the real panel) as they changed. STB a always read `FF` (empty slot):

| Time | Reply | Button |
| --- | --- | --- |
| 2.199 s | `00 00 00 08 00` | F/C |
| 3.519 s | `00 00 00 00 01` | Temp ▲ |
| 4.860 s | `00 01 00 00 00` | Temp ▼ |
| 6.243 s | `08 00 00 00 00` | Time ▲ |
| 8.080 s | `01 00 00 00 00` | Time ▼ |

Each press lasted ~150–230 ms (7–11 key reads).

Display RAM (addresses 0, 4, 6, 8, 10; the rest stayed `00`) as it changed:

| Time | Bytes | Reading (see [protocol.md](../../docs/protocol.md#packet-structure)) |
| --- | --- | --- |
| 0.039 s | `50 · 6F 5D · 7D 3F` | °F, temp 62, timer 90 |
| 2.515 s | `30 · 12 52 · 7D 3F` | °C, temp 17 (panel confirmed: 17 °C) |
| 3.857 s | `30 · 52 7E ⇄ blank · 7D 3F` | blinking 70: setting temperature (panel confirmed) |
| 5.095 s | `30 · 6F 77 ⇄ blank · 7D 3F` | blinking 69 |
| 6.436 s | `30 · 12 52 · 3F 3F ⇄ blank` | blinking timer 00 (wrapped from 90?) |
| 8.294 s | `30 · 12 52 · 7D 3F ⇄ blank` | blinking timer 90 (panel confirmed: 90) |

Display blinks at ~0.4–0.5 s on, ~0.4–0.5 s off while a value is being set.

Open: what the panel actually showed for temperature and timer (to confirm the segment map), and the
remaining buttons (ON/OFF, SET, Light, Light C).
