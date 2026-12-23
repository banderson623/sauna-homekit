# Wiring: ESP32-S3 on the spare panel cable

The ESP32 connects to the panel bus through the SparkFun level converter and gets its power from the ceiling
box's 5 V (spare cable, pin 2). **This is a breadboard test build, and it works on the real sauna.**

As built, the two strobes (STB a and STB b) are swapped compared with the drawings. The firmware works either way round.

![Schematic](schematic.png)

![Breadboard layout](breadboard.png)

Both drawings come from [draw.py](draw.py), which also checks that the breadboard holes make the
schematic's connections. Change the wiring there and rerun it:

```bash
python3 draw.py && for f in schematic breadboard; do rsvg-convert -z 2 $f.svg -o $f.png; done
```

## Parts

| Part | Notes |
| --- | --- |
| ESP32-S3 N8R8 dev board | **solder its header pins**; pushed-through pins don't make contact |
| SparkFun BOB-12009 level converter | needs its header pins soldered on |
| Full-size breadboard (63 rows) + jumpers | |
| 6-pin male header for the gray plug | Looks like **JST XH**. Measure pin 1 to pin 6, center to center: 12.5 mm = XH, 10 mm = PH. For XH, a strip of ordinary 0.1" header pins is close enough for a test; for permanent use, get a keyed XH header |
| SSD1306 display, 4-pin I2C, 128x64 | mirrors the sauna's panel; optional |
| R1–R4, 330 Ω | limit the current if two chips ever drive a line at once |
| F1, 0.5 A resettable fuse (PTC) | protects the ceiling box if something shorts on the breadboard |
| C1, 470 µF electrolytic, 10 V or more | covers short Wi-Fi current bursts |
| 22 Ω resistor, 2 W or more | only for the 5 V load test |

## Before connecting: three meter checks

Pin 1 is GND and pin 2 is 5 V, but **which end is pin 1 isn't written down**. Backwards puts 5 V on the
wrong pins, so find it first and mark the plug with tape.

1. **Find pin 1.** Unplugged: the pin that beeps to the panel board's ground (the − stripe side of its 220 µF
   capacitors) is pin 1. Powered: pin 2 reads a steady 4.75–5.25 V against pin 1.
2. **Check the ground.** Powered, meter on **AC volts**, from pin 1 to a grounded metal point (an outlet's
   ground screw). Then on DC volts. Both should be about 0. A few volts or more means the supply isn't
   tied to ground: don't connect the Mac by USB while the cable is plugged in.
3. **Load-test the 5 V.** The ceiling box was only sized for the panel, and we don't know its limit.
   Unplugged, put the 22 Ω resistor between pins 1 and 2, then power up for a minute (it draws about
   230 mA and gets hot). Pass: at least 4.75 V, and the real panel looks and works normally.

The ESP32 averages roughly 100 mA with Wi-Fi on, and its radio peaks at 355 mA. Espressif asks for a supply
that can deliver 500 mA ([module datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf)).
If the load test fails, leave J1 out for good and power the ESP32 from its own 5 V USB adapter. Everything else stays the same.

## Hole by hole

Rails: **both red rails are 5 V, both black rails are GND.** 3.3 V is only on W11 and D2, never on a rail.

| Wire | From | To | Carries |
| --- | --- | --- | --- |
| header | f3–f8 | | sauna pins 1–6, pin 1 in row 3 |
| F1 | g4 | g2 | 5 V, fused |
| W1 | j3 | top GND | GND |
| W2 | j2 | top 5 V | 5 V after the fuse |
| W3 | top GND | bottom GND | joins the GND rails |
| W4 | top 5 V | bottom 5 V | joins the 5 V rails |
| converter | g18–g23 (HV1…HV4) | e18–e23 (LV1…LV4) | straddles the center |
| W5 | j5 | j23 (HV4) | STB a |
| W6 | j6 | j22 (HV3) | STB b |
| W7 | j7 | j19 (HV2) | CLK |
| W8 | j8 | j18 (HV1) | DIO |
| W9 | j20 (HV) | top 5 V | 5 V |
| W10 | j21 (GND) | top GND | GND |
| W11 | a20 (LV) | a42 (3V3) | 3.3 V |
| W12 | a21 (GND) | bottom GND | GND |
| R1 | d18 (LV1) | e28 | DIO |
| R2 | c19 (LV2) | d29 | CLK |
| R3 | b22 (LV3) | c30 | STB b |
| R4 | a23 (LV4) | b31 | STB a |
| ESP32 | b42 (3V3) to b63 (G) | | antenna toward row 40, USB off the end |
| W13 | a28 | a48 (GPIO 7) | DIO |
| W14 | a29 | a47 (GPIO 6) | CLK |
| W15 | a30 | a46 (GPIO 5) | STB b |
| W16 | a31 | a45 (GPIO 4) | STB a |
| W17 | a63 (G) | bottom GND | GND |
| C1 | bottom 5 V (+) | bottom GND (stripe) | |
| **J1** | bottom 5 V | a62 (5V) | ESP32 power, **removable** |

- **Go by the labels printed on the boards, not just the drawing.** ESP32 clones vary. The left header should
  read 3V3, 3V3, RST, 4, 5, 6, 7 … 5V, G. The other side of the ESP32 lands in column i or j, depending on
  the board's width; only the display's two data wires connect there.
- Some breadboards split the rails in the middle. If yours does (a gap in the red and black lines), bridge each one.

## Status display

A 4-pin SSD1306 (I2C). It runs on 3.3 V from the ESP32 and has nothing to do with the sauna's bus.
The firmware's [status screen](../../firmware/homekit/README.md#status-screen) uses it.

| Wire | From | To | Carries |
| --- | --- | --- | --- |
| display | j28–j31 | | SDA, SCL, VCC, GND |
| D1 | i31 (GND) | top GND, row 36 | GND |
| D2 | h30 (VCC) | a43 (second 3V3 pin) | 3.3 V, **not** the 5 V rail |
| D3 | g29 (SCL) | j46 (GPIO 2) | I2C clock |
| D4 | f28 (SDA) | j45 (GPIO 1) | I2C data |

- **Match the names printed on the display, not the positions.** Some modules swap GND and VCC, and
  reversed power can kill the display. If yours is in a different order, move D1–D4 to match.
- It sits upside down so its body hangs over the unused end of the top rails. Firmware rotates the picture
  180°. Four longer jumpers to the same holes also work if you'd rather mount it elsewhere.
- The serial log names a loose wire: `Screen: not found, check SCL`.
- If it has 6 or 7 pins (CS, DC, RES), it's the SPI version and this wiring doesn't apply.
- Why 3.3 V: most modules pull SDA and SCL up to VCC, and the ESP32's pins can't take 5 V.

## Power rule

**Never have J1 and USB connected at the same time.** Espressif calls the 5V pin and USB
[mutually exclusive](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)
supplies. Together, the Mac and the ceiling box can push current into each other.

| Mode | USB | J1 | Use |
| --- | --- | --- | --- |
| Flashing or serial log | in | **out** | 5 V from the sauna still feeds the converter's HV side, which it needs |
| Standalone | out | in | powered by the ceiling box |
| USB charger | in | **out** | if the ceiling box's 5 V can't carry the ESP32 |

## First power-up

1. Build it with the gray cable **unplugged**. With the meter, check there's no beep between 5 V and GND, or 3V3 and GND.
2. J1 out, USB in: a42 reads 3.3 V.
3. USB out. Sauna unplugged from the wall: plug in the gray cable, pin 1 at row 3.
4. Sauna power on, J1 still out: the top red rail reads about 5 V, and the real panel works normally.
5. Sauna unplugged again: put J1 in. Power on: the ESP32 boots, the rail stays at or above 4.75 V, and the panel still works.
6. If the panel ever acts differently, unplug the gray cable. That puts the sauna back exactly as it was.

## Limits

- **DIO is the only wire the ESP32 ever drives,** and only while it's pressing a button, as open drain: it can pull the line low
  but never push it high. The other three are always inputs.
- **Heat.** This ESP32 module is rated to 65°C (149°F), and the sauna reaches 70°C (158°F). Keep it on the
  roof or outside, not in the cabin or in the cavity behind the panel.
- **The converter isn't isolated.** That's fine when the ESP32 runs from the sauna's 5 V or a phone charger. With USB plugged in,
  the Mac shares the sauna's ground, hence check 2.
- A breadboard is for testing. Move to soldered perfboard and a closed box for anything permanent.
