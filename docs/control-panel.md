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
- A second 6-wire **gray** ribbon with a loose 6-pin connector hangs next to the panel. It's a **spare that was never
  connected**. It's our planned tap point; see [Tapping the spare cable](#tapping-the-spare-cable).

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
- **Control (phase 3): emulate the TM1628's key-scan reply on the bus** (decided 12/18/26). When the roof
  controller reads keys (`0x42`), the ESP32 supplies the bytes a real button press would produce. The roof controller
  sees an ordinary press and keeps all its own logic and limits. The [safety.md](safety.md) rules still apply,
  including local arming before remote start. Details in the next section.

## Key emulation on the bus

### The catch: we can't just add bits on the shared line

During a key read the TM1628 drives DIO **open-drain**: it pulls the line low for a `0` and lets the
pull-up raise it for a `1`, and a pressed key reads as `1`. With no key pressed, the panel holds DIO low for
every bit. A second device on the same wire can pull more bits low (hide presses), but it can't
raise a bit the TM1628 is holding low. So **adding** a press needs one of these:

**Second-panel emulation: pretend to be a second panel on the spare port (best, if the hardware allows it).**
TM16xx controllers often share CLK and DIO across chips and give each chip its own STB. The spare cable may
be a second keypad port. If its STB is separate from the panel's, the roof controller talks to the spare
port on its own turn. The ESP32 can then act as a whole second TM1628 there, answering key reads with no
conflict and never touching the real panel's traffic. That only helps if the roof controller actually
reads keys on that port. How to check: [validate-spare-panel-port.md](validate-spare-panel-port.md).

**Inline DIO proxy: put the ESP32 in the middle of the data wire (works on any wiring).**
Cut DIO between the roof controller and the panel and route it through the ESP32 side:
- Display writes: pass straight through, master → panel.
- Key reads: read the real panel's key bytes, OR in the injected press, and send the result to the master.
- **Fail-safe bypass:** a normally closed analog switch or relay connects DIO straight through
  whenever the ESP32 isn't actively holding the proxy on (unpowered, crashed, or watchdog expired).
  Without this, a crash in the middle of a read could look like random button presses, including ON/OFF.

### Timing

The ESP32 has to put each key bit on DIO between CLK edges. Whether a software interrupt can keep up depends
on the clock rate the roof controller uses (TM1628 allows up to ~1 MHz; many controllers bit-bang much slower).
If it's fast, use a hardware peripheral (SPI slave in mode 3, LSB first, or the S3's RMT/dedicated GPIO).
The capture gives us the clock rate and the gap between `0x42` and the first key bit.

### Bench first

Build and test against a fake roof controller before touching the sauna: the second ESP32-S3 plays the master
and drives a cheap TM1638 "LED&KEY" board (same command set as the TM1628; its key read is 4 bytes instead of 5)
or a bare TM1628. Prove that injected presses register, and that the bypass hands control back to the real panel when the ESP32 is unplugged.

### Which bits mean which button

The experiment "hold each button for 2 s" in [protocol.md](protocol.md) maps each button to a bit in
the 5 key bytes. That map is all the ESP32 needs to "press" a button.

(Fallback if bus emulation turns out impractical: a PhotoMOS relay or optocoupler in parallel with each
membrane button. Not the plan.)

## Tapping the spare cable

Plan: plug our listener (LA1010 first, ESP32 later) into the gray spare instead of splicing into
the panel's cable. Nothing gets cut, and the panel's own connection stays untouched.

This only works if the spare is **connected to the bus at its other end**. Things to check:
- **Where does the other end go?** If it plugs into the roof control box (for example a second panel port for
  an outside keypad), it probably carries the same STB/CLK/DIO in parallel. If both ends are loose,
  it's just a spare run of wire: still handy for getting signals from the panel to the roof, but it carries nothing by itself.
- **Continuity, sauna unplugged and panel plugged in:** beep each pin of the gray connector against the panel's
  connector pins (or the TM1628 pins). A 1:1 match means it's wired in parallel. Write the mapping in
  [protocol.md](protocol.md); the order may differ from the panel cable's.
- **Voltage, sauna powered:** measure each gray pin against the pin that beeped to GND. Expect ~5 V on one pin.
  **The loose connector may be live,** so keep its end covered and don't let probes short adjacent pins.

To plug into it we need a **6-pin male header that mates with the gray cable's housing** (same pitch),
soldered to a scrap of perfboard with test pins for the LA1010 clips. We don't need a Y-harness.

Placement: the area behind the panel heats up with the cabin. Short captures are fine with the sauna
off or just warming up, but the permanent ESP32 should sit outside the heat, ideally on the roof.
If the spare runs up there, tap it at the roof end instead.

## Next steps

With the sauna **unplugged**:
1. Measure the connector pitch (2.5 mm vs 2.0 mm) so we can order a matching male/female pair for a pass-through tap.
2. With a multimeter on continuity, match each connector pin to the TM1628's VDD, GND, STB, CLK
   and DIO pins (use the pinout in the TM1628 datasheet). Note which pin doesn't match.
3. If it's easy without damage, peel enough glue to read the pin labels. Not required.
4. ~~Button type~~ Membrane. Not needed for bus-level key emulation; don't peel it.
5. Find where the gray spare's other end goes, and continuity-test its pins against the panel connector (see above).

With the sauna **powered**, panel plugged in:
6. Measure each pin to GND with the multimeter (expect ~5 V on VDD; signals idle near 5 V or 0 V).
7. First LA1010 capture: GND + STB, CLK, DIO (+ the unknown pin), threshold ~2.5 V, sample at 16 MHz or more.
   Start with "idle, 30 s", then the experiments in [protocol.md](protocol.md).
   If the spare cable is live, also capture its pins: a separate STB on the spare port means second-panel emulation in
   [Key emulation](#key-emulation-on-the-bus) is possible.
