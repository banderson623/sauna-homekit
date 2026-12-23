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

**Pin functions:** measured on the spare cable: GND, 5 V, two STBs, CLK and DIO ([protocol.md](protocol.md#physical-layer)).

**Other details:**
- PCB dated `2010-7-16`, so this panel design is older than the 2021 HY-series manual.
- Two 220 µF / 16 V capacitors, so the panel supply is well under 16 V (most likely 5 V; the TM1628 is a 5 V part).
- Small parts near the connector (C3–C5, R11/R12 marked `200`/`201`) look like RC filtering on the signal lines.
- A 3-pin header with a jumper sits next to the connector, marked ①②③. Purpose unknown; leave it where it is.
- A second 6-wire **gray** ribbon with a loose 6-pin connector hangs next to the panel. It's a **spare that was never
  connected**. It's where the ESP32 plugs in; see [Tapping the spare cable](#tapping-the-spare-cable).

### Front panel

| Display / LED | Buttons |
| --- | --- |
| 3-digit 7-segment temperature | F/C, temp ▲, temp ▼ |
| 2-digit 7-segment time (min) | time ▲, time ▼ |
| F and C indicator LEDs | ON/OFF, SET |
| POWER, PROGRAM, HEATING LEDs | interior light (steps through colors), exterior light |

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

- **Monitoring is read-only.** Every display refresh carries what's on the screen:
  temperature, minutes left, and the POWER and HEATING LEDs. That's the actual heating state, which is
  exactly the feedback [safety.md](safety.md) asks for. We only need to listen on STB, CLK and DIO.
- **It looks like SPI** (mode 3, LSB first, STB as chip select), but the ESP32's SPI hardware miscounted the real bus, so the
  firmware samples it in software.
- **Control: emulate the TM1628's key-scan reply on the bus.** When the roof
  controller reads keys (`0x42`), the ESP32 supplies the bytes a real button press would produce. The roof controller
  sees an ordinary press and keeps all its own logic and limits. The [safety.md](safety.md) rules still apply. Details in the next section.

## Key emulation on the bus

### The catch: we can't just add bits on the shared line

During a key read the TM1628 drives DIO **open-drain**: it pulls the line low for a `0` and lets the
pull-up raise it for a `1`, and a pressed key reads as `1`. With no key pressed, the panel holds DIO low for
every bit. A second device on the same wire can pull more bits low (hide presses), but it can't
raise a bit the TM1628 is holding low. So **adding** a press needs one of these:

**Second-panel emulation: pretend to be a second panel on the spare port. This is what we built.**
TM16xx controllers often share CLK and DIO across chips and give each chip its own STB. The spare cable may
be a second keypad port. If its STB is separate from the panel's, the roof controller talks to the spare
port on its own turn. The ESP32 can then act as a whole second TM1628 there, answering key reads with no
conflict and never touching the real panel's traffic. That only helps if the roof controller actually
reads keys on that port. How to check: [validate-spare-panel-port.md](validate-spare-panel-port.md).

**Inline DIO proxy: put the ESP32 in the middle of the data wire.** Not needed here, but it works on any wiring, if yours
has no spare port.
Cut DIO between the roof controller and the panel and route it through the ESP32 side:
- Display writes: pass straight through, master → panel.
- Key reads: read the real panel's key bytes, OR in the injected press, and send the result to the master.
- **Fail-safe bypass:** a normally closed analog switch or relay connects DIO straight through
  whenever the ESP32 isn't actively holding the proxy on (unpowered, crashed, or watchdog expired).
  Without this, a crash in the middle of a read could look like random button presses, including ON/OFF.

### Timing

The controller clocks key reads at ~10 µs per bit, with 30–70 µs between bytes. The ESP32 puts each bit on DIO as CLK
falls, from an interrupt that runs for the whole frame. See [`SaunaBus.h`](../firmware/homekit/src/SaunaBus.h).

## Tapping the spare cable

The gray spare is wired to the roof control box and carries everything: power, both strobes, CLK and DIO
([pinout](protocol.md#physical-layer)). Nothing gets cut, and the panel's own connection stays untouched.

- **The loose connector is live** when the sauna has power. Keep its end covered.
- It takes a 6-pin male header with the same pitch as the gray cable's housing.
- The area behind the panel heats up with the cabin, so the permanent ESP32 should sit outside the heat, ideally on the roof.
