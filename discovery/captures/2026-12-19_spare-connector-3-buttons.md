# 12/19/26: spare connector, pressing buttons

File: [2026-12-19_spare-connector-3-buttons.kvdat](2026-12-19_spare-connector-3-buttons.kvdat)
(LA1010, 2.5 V threshold, **2 MHz**, **25 s**, channels 0–3 used, same wiring as
[capture 2](2026-12-19_spare-connector-2.md)).

- **Ground still good:** zero one-sample glitches, lines idle high, CH3 flat high.
- Same pattern as capture 2: CH0 clock, CH1 and CH2 as two STBs, key reads on each ~every 20 ms.
- **DIO wasn't captured** (CH4–CH15 flat low), so the button presses can't be decoded yet:
  we can see *when* the controller talks, not *what* it says.

## Looking for the presses without DIO

Buttons were pressed during this recording, but CLK and STB alone don't show them:
- **Key reads run like clockwork**: 1,209 on each STB, every ~20.6 ms (20.4–21.8 ms), whether a button is down or not.
  The controller always clocks the same 6 bytes; a press only changes the *values* on DIO.
- **The display is rewritten about every 103 ms**, also regardless of presses. It's a steady refresh, not
  "write when something changes", so the timing of display writes doesn't reveal presses either.
- **One anomaly:** at **~18.45 s** the controller paused for ~60 ms (an 82 ms gap between key reads, 165 ms between display
  refreshes). It may have been doing something after a press (saving a setting, switching a relay). Worth checking
  against DIO on the next capture.

Next: recapture with DIO on CH4. Note roughly when each button is pressed (e.g. count out loud and write it down)
so we can match presses to key bytes. 2 MHz is enough for this bus (shortest pulse ~2 µs), and it allows longer recordings.
