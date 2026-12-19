# 12/19/26: spare connector, pressing buttons

File: [2026-12-19_spare-connector-3-buttons.kvdat](2026-12-19_spare-connector-3-buttons.kvdat)
(LA1010, 2.5 V threshold, **2 MHz**, **25 s**, channels 0–3 used, same wiring as
[capture 2](2026-12-19_spare-connector-2.md)).

- **Ground still good:** zero one-sample glitches, lines idle high, CH3 flat high.
- Same pattern as capture 2: CH0 clock, CH1 and CH2 as two STBs, key reads on each ~every 20 ms.
- **DIO wasn't captured** (CH4–CH15 flat low), so the button presses can't be decoded yet:
  we can see *when* the controller talks, not *what* it says.

Next: recapture with DIO on CH4. 2 MHz is enough for this bus (shortest pulse ~2 µs), and it allows longer recordings.
