# 12/21/26: ON/OFF, SET, Light, Light C (twice each)

File: [2026-12-21_capture-7-other-buttons.kvdat](2026-12-21_capture-7-other-buttons.kvdat)
(LA1010, 1 MHz, same clips as [capture 4](2026-12-21_capture-4.md)). Panel in °C, 17, timer 87.
All frames decoded with the expected bit count, except one cut off at the very start of the recording.

| Time | Key reply (STB b) | Button | Display RAM 0 · 4 6 · 8 10 |
| --- | --- | --- | --- |
| 0.101 s | | | `30 · 12 52 · 7F 1C` (17, 87) |
| 4.551 s | `00 00 00 01 00` | ON/OFF | `34` from 5.261 s: bit 2 on |
| 6.037 s | `00 00 00 01 00` | ON/OFF | back to `30` at 6.293 s |
| 7.523 s | `00 00 08 00 00` | SET | `38 · 5D 57 · 3F 75`, blinking with blank |
| 8.493 s | `00 00 08 00 00` | SET | back to `30 · 12 52 · 7F 1C` |
| 9.587 s | `00 00 01 00 00` | Light | no change |
| 11.589 s | `00 00 01 00 00` | Light | no change |
| 12.332 s | `00 08 00 00 00` | Light C | no change |
| 13.343 s | `00 08 00 00 00` | Light C | no change |

- ON/OFF turned the sauna on for about a second (pressed locally), and RAM 0 bit 2 followed it. The panel's **HEATING** LED is what lit (confirmed).
- SET mode: the **PROGRAM** LED lights (RAM 0 bit 3), and the panel flashes **23** on the temperature digits and
  **05** on the timer (confirmed; matches `5D 57` and `3F 75`). Guess: hours and minutes, either a clock
  (time since power-on? it wasn't 11:05 PM) or a stored delayed-start time. Test: press SET, note the time,
  press again ~10 min later. If the minutes moved, it's a running clock.
- STB a read `FF` throughout.
