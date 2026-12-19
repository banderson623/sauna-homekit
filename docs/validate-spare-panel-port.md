# Validating the spare cable as a second panel port

**Second-panel emulation** (see [control-panel.md](control-panel.md#key-emulation-on-the-bus)): the ESP32 acts as a
second TM1628 on the spare gray cable and answers the roof controller's key reads there, never touching
the real panel's traffic. It only works if all of these are true:

| # | Question | Why it matters |
| --- | --- | --- |
| Q1 | Is the spare cable connected to the roof controller at all? | Otherwise it carries nothing |
| Q2 | Which spare pins are the same wires as the panel's (5V, GND, CLK, DIO)? | Tells us what's shared |
| Q3 | Does the spare have its **own STB** (a pin not shared with the panel)? | Without its own STB, anything we send collides with the real panel |
| Q4 | Does the roof controller actually toggle that STB? | A port that's never addressed is dead |
| Q5 | Does it send **key reads (`0x42`)** on that STB, and act on the answer? | This is what second-panel emulation depends on |

```
        Roof control box (master)
         │         │        │
        CLK       DIO     STB1 ───────────── panel (TM1628)
         │         │
         ├─────────┼──── shared? ─────────── spare gray cable
         │         │      STB2? ───────────┘  (ESP32 pretends to be a TM1628 here)
```

## Status (12/19/26)

From the [second capture](../discovery/captures/2026-12-19_spare-connector-2.md): Q1 **yes**, Q3 **yes** (two STBs),
Q4 **yes**, Q5 **key reads happen** on both STBs. Whether the controller acts on presses from the empty
position is still to prove (test 5 or test 6).

## A free clue: the sauna works today with the spare unplugged

If CLK and DIO are shared and the controller read keys on a separate STB2, then today nothing would answer
those reads. DIO would just sit at its pull-up and read as `0xFF`, which on a TM1628 means *every key pressed*.
The sauna clearly doesn't behave that way, so one of these is true:
- the controller doesn't read keys on the spare port (won't work), or
- it reads them but throws away `0xFF` as "no panel connected" (could still work, maybe only after it detects a panel), or
- the spare has its own DIO line, not a shared one (fine for second-panel emulation), or
- the spare isn't really connected (won't work).

The tests below tell these apart.

## Tests, cheapest and safest first

### 1. Look (sauna unplugged)

- Follow the gray cable to its other end. Photograph where it ends: the connector on the roof control box,
  any labels near it ("CTRL2", "PANEL", "OUT", "EXT"...), and the box's own label.
- Look at the wiring diagram in the HY-series manual (page 9) for an outside or second control panel.
- **Don't open the control box**, since it holds mains wiring ([safety.md](safety.md) rule 8). Only the
  outside and its connectors.

Answers Q1. **Need:** flashlight, phone, ladder.

### 2. Continuity (sauna unplugged, panel plugged in)

Beep each of the 6 spare pins against each of the 6 panel-connector pins (or straight against the TM1628's pins).
Also check each spare pin for a resistor to 5V or GND (a reading in the kΩ range instead of a beep) and note it.

| Result | Meaning |
| --- | --- |
| No spare pin connects to anything | Spare is loose at the other end, or not wired through: won't work |
| All 6 match 1:1 | It's a parallel copy of the panel cable with the **same STB**: won't work (use the inline DIO proxy) |
| 5V, GND, CLK, DIO match, one pin matches nothing | That pin is very likely **STB2**: looks good, go on |
| 5V and GND match, CLK/DIO don't | Separate bus for the spare port: also fine |

Answers Q1–Q3. **Need:** multimeter, thin probe pins or Dupont male jumpers to reach into the gray connector's
sockets without spreading them, and IC test hooks (1.27 mm SOP) or back-probe pins for the panel side.
Write the mapping into [protocol.md](protocol.md).

### 3. Voltages (sauna powered, idle)

Measure every spare pin against GND with the multimeter. Expect ~5 V on one pin. A pin that reads a steady
in-between value (1–4 V) is probably toggling fast, so the multimeter shows the average. Compare the candidate
STB2 with the panel's STB.

Hints at Q4. **Need:** multimeter. The loose connector may be live: cover it when not probing, one pin at a time.

### 4. Logic capture (sauna powered)

Clip the LA1010 onto:
- panel side: STB1, CLK, DIO
- spare side: every pin that isn't 5V or GND (at least the candidate STB2)
- one GND

Threshold ~2.5 V, sample at 16 MHz or more. Record: idle 30 s, power on via ON/OFF, a few button presses,
power off. Then check:

| What the capture shows | Meaning |
| --- | --- |
| STB2 never moves | Port not addressed (or only after it detects a panel). Try test 5. |
| STB2 frames carry only display writes (`0x40`, `0xC0`+data, `0x8x`) | Display mirror for an outside panel, no keys: no good for control, but still useful for monitoring |
| STB2 frames include `0x42` key reads | **Q5 likely yes.** Note the reply the controller gets today (probably `0xFF` bytes) |
| STB1 and STB2 are always low together | Same chip-select: won't work |

Answers Q4 and most of Q5. **Need:** LA1010 + KingstVIS, a 6-pin male header with the right pitch on perfboard
to plug into the gray connector, test hooks for the panel side, and our TM1628 decoder script
(`discovery/analysis/`, not written yet).

### 5. Swap the real panel onto the spare (sauna unplugged for the swap)

The most direct test, using no custom hardware: unplug the real panel from its cable and plug it into the spare instead.

**Only if test 2 showed the spare's 5V and GND sit in the same connector positions as the panel's.**
Otherwise you could feed power into the wrong pins of the panel.

Power up and try every button.

| Result | Meaning |
| --- | --- |
| Display and buttons all work | The spare is a full panel port: **confirmed** |
| Display works, buttons do nothing | Display-only port: no good for control |
| Nothing works | Not a panel port, or the controller only checks for panels at a particular moment. Try powering on with the panel already plugged into the spare |

Plug the panel back into its own cable afterwards. Answers Q4 and Q5 for real-panel behavior.
**Need:** nothing new. **Optional:** run test 4 during this to record what a working panel on the spare port looks like.

### 6. Active test with the ESP32 (only after bench proof)

This transmits on CTRL, so per [safety.md](safety.md) rule 4 it comes after the protocol is understood
and the emulator works on the bench against a fake controller.

1. Bench: second ESP32-S3 as a fake controller + TM1638 LED&KEY board; emulator ESP32 on the "spare" STB.
2. On the sauna: emulator answers key reads on STB2 with **"no keys pressed"** only. Check nothing changes.
3. Then inject one **harmless** key: the interior light toggle. Confirm the light toggles and the display behaves.
4. Only then temperature ▲/▼ with the heater off, and ON/OFF last, with someone at the sauna.

Answers Q5 definitively. **Need:** ESP32-S3, emulator firmware, the [key map](protocol.md#key-map), and a way for the ESP32 to drive DIO
open-drain at 5 V (e.g. a small N-MOSFET or open-drain buffer pulling DIO low, never pushing it high) plus a receive
path (isolator or 74LVC buffer). The bypass switch the inline proxy needs isn't needed here because we never cut the panel's wires.

### 7. Ask the manufacturer (any time)

Email Royal Saunas (Manager@royalsaunas.com.cn): does the HY-series controller support a second or outside
control panel, and on which connector? A yes plus a pinout would shortcut tests 2–5.

## Shopping / prep list

| Item | For test | Have it? |
| --- | --- | --- |
| Multimeter with continuity beep | 2, 3 | ? |
| Calipers or a fine ruler (connector pitch) | 2, 4 | ? |
| 6-pin male header matching the gray connector (JST XH 2.5 mm or PH 2.0 mm) + perfboard | 2, 4, 6 | order after measuring pitch |
| Dupont jumpers / thin probe pins | 2, 3 | ? |
| IC test hooks for SOP (1.27 mm) or back-probe pins | 2, 4 | ? |
| Kingst LA1010 + KingstVIS | 4 | yes (ordered 12/17/26) |
| TM1628 capture decoder (Python) | 4 | to write |
| TM1638 LED&KEY board | 6 (bench) | to order |
| Second ESP32-S3 (fake controller) | 6 (bench) | ordering |
| N-MOSFET (e.g. 2N7000/BSS138) or open-drain buffer + receive buffer/isolator | 6 | later |

## Decision

```
Test 2 ─ all 6 pins shared? ── yes ──► won't work → inline DIO proxy
   │ no
   ▼
Test 5 ─ real panel fully works on spare? ── yes ──► confirmed → test 6
   │ no / unsure
   ▼
Test 4 ─ 0x42 reads on STB2? ── yes ──► likely → test 6
                               └─ no ──► won't work → inline DIO proxy
```
