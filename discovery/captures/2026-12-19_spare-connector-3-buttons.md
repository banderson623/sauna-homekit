# 12/19/26: spare connector, pressing buttons

> **Correction (12/21/26):** [capture 4](2026-12-21_capture-4.md) shows the spare's DIO is live. The "dead DIO" below was a bad clip or the wrong pin, not a dead wire.

File: [2026-12-19_spare-connector-3-buttons.kvdat](2026-12-19_spare-connector-3-buttons.kvdat)
(LA1010, 2.5 V threshold, **2 MHz**, **25 s**, channels 0–3 used, same wiring as
[capture 2](2026-12-19_spare-connector-2.md)).

- **Ground still good:** zero one-sample glitches, lines idle high, CH3 flat high.
- Same pattern as capture 2: CH0 clock, CH1 and CH2 as two STBs, key reads on each ~every 20 ms.
- **All six spare wires were connected** (GND clip + CH0–CH4), so DIO *was* captured but never toggles.
  Best reading:

  | Channel | Behavior | Likely |
  | --- | --- | --- |
  | GND clip | | GND |
  | CH0 | 8 pulses per byte | CLK |
  | CH1 | low around messages | STB (one panel position) |
  | CH2 | low around messages | STB (other position) |
  | CH3 | high for all 25 s | 5 V |
  | CH4 | low for all 25 s | **DIO, dead**: reads like an unconnected input |

  The controller writes the display every ~103 ms, so a live DIO would toggle constantly. The spare cable's
  DIO conductor apparently isn't connected to anything at the roof end (or is broken).
  To confirm with a multimeter: CH3's wire should read a steady ~5.0 V; with the sauna unplugged, CH4's wire
  should **not** beep to the panel's TM1628 DIO pin.

  **What it means:** the controller still drives STB for an empty second position and reads keys there, so it
  must read those keys on some DIO, most likely the same DIO as the real panel. Second-panel emulation can still
  work: take CLK and the empty position's STB from the spare, and DIO from the real panel's cable or connector.

## Looking for the presses without DIO

Buttons were pressed during this recording, but CLK and STB alone don't show them:
- **Key reads run like clockwork**: 1,209 on each STB, every ~20.6 ms (20.4–21.8 ms), whether a button is down or not.
  The controller always clocks the same 6 bytes; a press only changes the *values* on DIO.
- **The display is rewritten about every 103 ms**, also regardless of presses. It's a steady refresh, not
  "write when something changes", so the timing of display writes doesn't reveal presses either.
- **One anomaly:** at **~18.45 s** the controller paused for ~60 ms (an 82 ms gap between key reads, 165 ms between display
  refreshes). It may have been doing something after a press (saving a setting, switching a relay). Worth checking
  against DIO on the next capture.

Next: keep CH0–CH2 on the spare, and clip CH4 onto the **real panel's DIO** (back-probe its connector, or an IC hook
on the TM1628's DIO pin). That shows the display data, the key bytes, and what DIO does during the empty position's
key reads. Note roughly when each button is pressed (e.g. count out loud and write it down)
so we can match presses to key bytes. 2 MHz is enough for this bus (shortest pulse ~2 µs), and it allows longer recordings.
