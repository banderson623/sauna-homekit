# Control panel

Photos taken 12/18/26 with the panel pulled out of the ceiling.

| Front | Back of PCB |
| --- | --- |
| ![front](photos/control-panel-front.jpg) | ![back](photos/control-panel-pcb-back.jpg) |
| ![in ceiling](photos/control-panel-in-ceiling.jpg) | ![back, angled](photos/control-panel-pcb-back-angle.jpg) |

## What the photos show

**Display driver: `TM1628` (IC1, SOP-28, Titan Micro).** This confirms the TM16xx guess in
[protocol.md](protocol.md). The panel is a "dumb" display and keypad: no microcontroller on it,
just the TM1628. The control box on the roof does all the thinking and drives the panel over a
3-wire serial bus (STB, CLK, DIO).

**Connector: 6 pins**, white, marked "6", probably a JST-style 2.5 mm (XH) or 2.0 mm (PH) header;
measure the pitch to be sure. The pin labels on the silkscreen next to it are mostly under white glue.
A 6-wire ribbon (white with blue stripes) runs up toward the roof control box.

**Likely pin functions:** 5V, GND, STB, CLK, DIO, plus one unknown (maybe a second supply,
buzzer, or something else). Not confirmed: see next steps.

**Other details:**
- PCB dated `2010-7-16`, so this panel design is older than the 2021 HY-series manual.
- Two 220 µF / 16 V capacitors, so the panel supply is well under 16 V (most likely 5 V; the TM1628 is a 5 V part).
- Small parts near the connector (C3–C5, R11/R12 marked `200`/`201`) look like RC filtering on the signal lines.
- A 3-pin header with a jumper sits next to the connector, marked ①②③. Purpose unknown; leave it where it is.
- A second 6-wire **gray** ribbon with a loose 6-pin connector on its end hangs next to the panel. **What is it?** (spare cable,
  an unused port on the control box, or something else?) If it's a spare, it could be our tap point.

### Front panel

| Display / LED | Buttons |
| --- | --- |
| 3-digit 7-segment temperature | F/C, temp ▲, temp ▼ |
| 2-digit 7-segment time (min) | time ▲, time ▼ |
| F and C indicator LEDs | ON/OFF, SET |
| POWER, PROGRAM, HEATING LEDs | light "C" (probably chromotherapy), interior light |

9 buttons and 5 digits + 5 LEDs. All within what a TM1628 can handle (up to 20 keys, 7 grids × 10 segments).

## How a TM1628 bus works

From the TM1628 datasheet (check details against the real capture):

- The roof controller is the **master**. It pulls STB low to start a command, clocks bytes on CLK,
  and the data goes over DIO, **least significant bit first**.
- Command types (top 2 bits of the first byte after STB goes low):
  - `00xxxxxx` display mode (how many digits/segments)
  - `01xxxxxx` data command: `0x40` write display with auto-increment, `0x44` fixed address, `0x42` **read keys**
  - `11xxxxxx` address: `0xC0` + address, followed by display bytes
  - `10xxxxxx` display control: on/off and brightness (`0x88`–`0x8F` = on)
- The display memory is 14 bytes of raw segment bits, not numbers. We map bits to digits by experiment.
- For `0x42` the TM1628 answers with 5 bytes of key-scan data on DIO; the master clocks them out.
  The datasheet describes DIO as open-drain while the chip sends, so the line needs a pull-up.

## What this means for us

- **Monitoring (phase 2) is very doable and read-only.** Every display refresh carries what's on the screen:
  temperature, minutes left, and the POWER and HEATING LEDs. That's the actual heating state, which is
  exactly the feedback [safety.md](safety.md) asks for. We only need to listen on STB, CLK and DIO.
- **The ESP32 can decode it in hardware later.** The bus looks like SPI mode 3, LSB-first, with STB as chip select.
- **Control (phase 3): "press" the panel's own buttons instead of talking on the bus.** Sending fake key
  data on DIO would fight the real TM1628. A cleaner option is an optocoupler wired across each button
  we need (probably ON/OFF and the ▲/▼ keys), in parallel with the real button. The roof controller sees a normal press
  and keeps all its own logic and limits. Whether this works depends on what kind of buttons sit behind the glass.
  The [safety.md](safety.md) rules still apply, including local arming before remote start.

## Next steps

With the sauna **unplugged**:
1. Measure the connector pitch (2.5 mm vs 2.0 mm) so we can order a matching male/female pair for a pass-through tap.
2. With a multimeter on continuity, match each connector pin to the TM1628's VDD, GND, STB, CLK
   and DIO pins (use the pinout in the TM1628 datasheet). Note which pin doesn't match.
3. If it's easy without damage, peel enough glue to read the pin labels. Not required.
4. Look at a button from the back. Is it a tactile switch, a membrane, or a touch pad? (Decides the phase 3 approach.)
5. Figure out what the loose gray ribbon is.

With the sauna **powered**, panel plugged in:
6. Measure each pin to GND with the multimeter (expect ~5 V on VDD; signals idle near 5 V or 0 V).
7. First LA1010 capture: GND + STB, CLK, DIO (+ the unknown pin), threshold ~2.5 V, sample at 16 MHz or more.
   Start with "idle, 30 s", then the experiments in [protocol.md](protocol.md).
