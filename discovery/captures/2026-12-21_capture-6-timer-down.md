# 12/21/26: Time ▼ three times (90 → 89 → 88 → 87)

File: [2026-12-21_capture-6-timer-down.kvdat](2026-12-21_capture-6-timer-down.kvdat)
(LA1010, 1 MHz, same clips as [capture 4](2026-12-21_capture-4.md)). Panel in °C, showing 17.
Every frame decoded with the expected bit count.

| Time | Key reply (STB b) | Timer bytes (RAM 8, 10) | Panel showed |
| --- | --- | --- | --- |
| 0.089 s | | `7D 3F` | 90 |
| 3.837 s | `01 00 00 00 00` (Time ▼) | `7F 7D`, blinking | 89 |
| 5.117 s | `01 00 00 00 00` (Time ▼) | `7F 7F`, blinking | 88 |
| 6.623 s | `01 00 00 00 00` (Time ▼) | `7F 1C`, blinking | 87 |

Timer digit bytes so far: `3F` = 0, `1C` = 7, `7F` = 8, `7D` = 9. Both timer positions use the same wiring.
