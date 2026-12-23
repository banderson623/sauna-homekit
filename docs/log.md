# Lab notebook

Newest first. Note what was tried, what was seen, and links to captures or photos.

## 12/23/26

- **Running on the sauna's own 5 V** (J1 in, USB out). The display comes up, but the board wasn't on Wi-Fi when checked from the
  Mac shortly after. Cause not known yet; a weak 5 V supply is one possibility. The 5 V that never reached the ESP32 on the first
  try gets there now that its header pins are soldered. Still to check: the 5 V rail under load (4.75 V or more),
  the target settling on 157°F, and a full 2-hour session.
- Repo cleanup: docs brought up to date with what's built, leftover code removed. No change in what the firmware does.

## 12/22/26

- **Fully off looks different on the bus:** the frames keep coming, but display RAM is all `00`, POWER LED included. So the
  firmware can tell off from awake. Heat on, or either light on, now wakes the sauna first if it's off (no heat for the lights).
  **Confirmed on the real sauna:** a light from fully off woke it with no heat, and Heat from fully off woke it and lit HEATING.
- Light states are saved in the ESP32's flash and restored after an update or crash. After losing power they're assumed off.
- The control tests caught a start being held while there was no signal and sent when it came back. Fixed: it's dropped.
- Interior light colors, in button order: **white, red, green, blue, orange, yellow, purple, color cycle**, then white again. The Home
  app's color picker now steps to the closest one, and landed on the right color in every try in the log. It always comes back on
  in white after being off.
- Removed the Timer and Sauna Ready tiles from HomeKit; neither was wanted. The timer is still topped up for 2-hour sessions.
  Both were last in the list, so no re-pair.
- Starting heat from HomeKit now sets the target to **157°F**. Timer and target use held buttons for big changes and quick taps for
  small ones, instead of one press a second. Tested against pretend control boxes with different hold speeds; how the real one
  behaves (does holding speed it up, does the target wrap at 158) is still to see.
  - On the real sauna: 45 to 90 min in 7.1 s, 90 to 56 in 9.0 s, 56 to 45 in 2.8 s, all landing on the right number. The owner saw
    the target reach 157. The log never recorded it finishing: heat was turned off again first both times, which cancels it.
- **Heat and timer control from HomeKit** through the empty panel slot. Logic tested against a pretend control box
  (`firmware/homekit/test/control`), which caught a bug where on-then-off left the heat running. **Heat on and off confirmed on the real sauna.**
  The owner waived the arming step ([safety.md](safety.md) #5). No bench test of the electrical side beyond the live light presses.
- **First control from HomeKit: the exterior light.** The ESP32 answers key reads in the empty panel slot, and the
  controller acts on it. Every press in the log was answered in full, with none aborted.
  - This skipped the bench test in [safety.md](safety.md) #4: the owner chose to try it live, lights only, while standing at the
    panel. The bench test is still to do before anything beyond lights.
  - Fixed after the first try: taps within a second of the last were ignored, and one press wasn't counted.
- **The ESP32 reads the real sauna.** 57°F and 89 min live, display mirroring, HomeKit following, listening through the
  spare connector with the ESP32 on USB. What it took:
  - The SPI slave hardware miscounted the live bus (120-bit frames arrived as ~200 bits), most likely because CLK rises
    slowly through the level converter. The bus is now sampled in software; 633 of 635 frames in one test were whole.
  - The display's I2C timed out because it shared a core with the bus reader. It now runs on the other core.
  - As built, sauna pins 3 and 4 are swapped against the diagram: the real panel is on GPIO 4, the empty slot on GPIO 5.
    Harmless for listening (the firmware listens to both), but it matters before anything is transmitted.
- **Light and Light C were the wrong way round** in our key map: byte 3 bit 0 is the interior light, byte 2 bit 3 the exterior.
- **Likely cause of the wiring trouble: the ESP32's header pins were never soldered**, only pushed through. A pin checker saw nothing
  on any breadboard connection (display, converter, bus) while USB and Wi-Fi worked fine. It would also explain the missing 5 V at
  the sauna and the display dropping out. Next: solder the headers, then retest.
  **Soldered the same day:** the converter's pull-ups now show on GPIO 4–7 and the display answers on GPIO 1/2. A shorts test
  (weak internal pulls only, 32 pins) found no two pins tied together. GPIO 38 reads held low, by the board or a stray
  joint; to check with a meter.
- First try at the sauna: no signal. 5 V reached the breadboard but not the ESP32 (break not found yet), and R1–R4
  weren't fitted, so the bus wasn't connected either. The sauna and the ESP32 are both fine.
- Display moved to **SDA GPIO 1, SCL GPIO 2**, because the breadboard contacts at GPIO 17/18 were bad. A wire tester saw SCL,
  VCC and GND all drop out at different times, which points at the display's own pins too. The firmware now names
  the loose wire in the log.
- The display showed noise with only "SIMULATED" readable: it was connecting and dropping every second or two (loose
  wire), so pictures arrived in part. The firmware now sets it up and redraws every 5 s, at 200 kHz instead of
  400 kHz. The wire itself still needs fixing.
- **Listen-only panel firmware.** The ESP32 reads STB b with its SPI slave hardware, the display mirrors the panel, and
  HomeKit follows the real sauna once the bus is heard ([firmware README](../firmware/homekit/README.md#listening-to-the-panel)).
  Tested by replaying captures 4–7 on the computer, and capture 7 on the ESP32 itself (played on spare pins at bus speed):
  same result on both. **Not tried on the sauna yet.**
- The SPI driver left the output side of STB b and DIO connected to the SPI hardware. The firmware now cuts it, so
  GPIO 4–7 can't drive the bus.
- Every timer digit can be decoded without knowing the last segments ([protocol.md](protocol.md#packet-structure)).
- Status screen firmware for the SSD1306: temperature, Off/Heating/Idle, timer minutes, Wi-Fi, and a "SIMULATED"
  label. Flashed: boots, stays paired, joins Wi-Fi. The display wasn't
  detected at first (3.3 V was fine, neither data line was pulled high), then answered at **0x3C** on SDA 18 / SCL 17
  while the wiring was being checked, so probably a loose contact. Found on 4 of 4 restarts since.
  The picture looks right on the display, so 128x64 and the 180° rotation are correct.
- Added an SSD1306 status display to the [wiring](wiring/README.md#status-display): I2C on GPIO 17 (SCL) and 18 (SDA),
  3.3 V from the ESP32. Breadboard build started.

## 12/21/26

- **Breadboard wiring drawn** ([wiring](wiring/README.md)): spare cable → BOB-12009 → GPIO 4–7 (STB a, STB b, CLK,
  DIO), listen-only, powered from the ceiling box's 5 V through a fuse and a removable jumper. Not built yet. First:
  mark pin 1, check the ground, and load-test the 5 V, since we don't know what the ceiling box can supply.
- **First key map** from pressing the top row one at a time
  ([notes](../discovery/captures/2026-12-21_capture-5-top-row.md)): Time ▼ byte 1 bit 0, Time ▲ byte 1 bit 3,
  Temp ▼ byte 2 bit 0, F/C byte 4 bit 3, Temp ▲ byte 5 bit 0. Display RAM: address 0 holds the °F/°C LEDs,
  4/6 the temperature (non-standard segment wiring, 62°F ↔ 17°C), 8/10 the timer.
- Panel confirmed: 17°C, target blinks 70, timer shows 90. Temperature segment map settled; timer digits use
  yet another wiring (bit 6 = g, bit 1 = e so far).
- Time ▼ ×3 (90 → 87, [notes](../discovery/captures/2026-12-21_capture-6-timer-down.md)): timer bytes `3F` 0,
  `1C` 7, `7F` 8, `7D` 9. Each press steps the timer by 1 minute.
- **Key map complete** ([notes](../discovery/captures/2026-12-21_capture-7-other-buttons.md)): all nine buttons are K1 on
  SEG1–SEG9. ON/OFF lights RAM 0 bit 2, SET lights bit 3 and shows `23` / `05`(?). The light buttons don't change
  the display, so light state isn't visible on the bus.
- Indicator byte (RAM 0) confirmed on the panel: bit 6 °F, bit 5 °C, bit 4 POWER, bit 3 PROGRAM, bit 2 HEATING.
- Found the owner's manual (Canadian Spa, HY-Y202/204/360/380/350). SET is a **delayed start** (00:00–23:59), target
  67–158°F, timer 0–90 min, Light C = interior colors, Light = exterior. HEATING turns off at the target, so it
  isn't a "session on" flag. See [protocol.md](protocol.md#panel-behavior-from-the-manual).
- First firmware on the ESP32-S3 (simulated only, nothing wired to the sauna). One "Sauna" accessory:
  Thermostat (Off/Heat, target 104–149°F), LightBulb, and a Valve as the session timer, since HomeKit has
  no timer service ([firmware README](../firmware/homekit/README.md)). Builds, flashes, boots with heat off.
- pioarduino's "stable" platform moved to Arduino core 4.0 (ESP-IDF 6), which drops the mbedtls headers
  HomeSpan 2.1.8 needs. Pinned the platform to core 3.3.13 (release `55.03.313`).
- The board enumerates twice on the Mac: CH343 UART (`USB Single Serial`, where the serial log appears) and
  native USB (`USB JTAG/serial debug unit`).
- Home app feedback: a `Valve` timer is filed under "Water" with a faucet icon, so the timer is now a `Fan`
  whose speed is minutes. The panel works as set temp, set timer, then a separate "IR heating panels on"
  button, so that's now its own `Switch` and the thermostat is fixed at Heat. Interior light steps through
  colors on its button (long press = off), so it's a hue light that snaps to the panel's colors.
- Adding a service in the middle shifted HomeSpan's characteristic numbers, and every tile went to
  "No Response". Removing it in the Home app left the board still paired (`sf=0` in its Bonjour record),
  so it wouldn't show up to add again. `U` cleared the pairing but the Home app still didn't offer it;
  `H` (new accessory ID) did, and it paired and works. New services go at the end.
- Dropped the timer tile: the IR Heaters switch now stays on until it's turned off, with a 2-hour cap.
- Replaced the Thermostat with a TemperatureSensor: current temperature only, and the sauna always heats to
  its max, believed to be 153°F (to confirm on the panel). Needs a re-pair (`H`) since the service list changed.
- The board's RGB LED shows the interior light's color. GPIO 48 did nothing on this board; trying GPIO 38.
- The IR Heaters `Switch` landed under "Other" in the Home app. Now a Heat-only `HeaterCooler` named "Heat",
  which goes under Climate. Another re-pair.
- Added "Sauna Ready", an occupancy sensor that turns on at 130°F with the heat on, for a Home app notification.
  HomeKit can't show a forecast time. Added at the end of the service list, so no re-pair.
- Reshaped `SaunaModel` around the decoded bus ([protocol.md](protocol.md)): panel fields (`currentC`, `heatersOn`,
  `timerMin`, `delayedStart`) vs. ones we can only track ourselves (`sessionOn`, lights). From the manual: target
  max is 158°F, not 153°F, and the panel timer caps a session at 90 min, so the 2-hour session can't happen.
  The Heat tile now shows Idle while the heaters cycle off at the target. Still simulation only.
- Back to 2-hour sessions: for a session started from HomeKit, the firmware sets the panel's timer back to 90
  when it reaches 60 (30 min in), never past 2 hours in all. On the real sauna that's Time ▲ presses, only
  while armed. Sessions started at the panel keep the factory 90-minute limit.
- **First capture with DIO, fully decoded** ([notes](../discovery/captures/2026-12-21_capture-4.md)). Wrote
  `discovery/analysis/tm1628.py`. Frames: `03`, `40`, `C0` + 14 bytes, `8A`, and `42` key reads. STB b is the
  real panel (key reply `00`×5). On STB a nobody answers (`FF`×5), which is the slot for second-panel emulation.
- Capture 4 was taken on the **spare connector** (GND pin 1, DIO pin 6), so **the spare's DIO works**. Capture 3's
  dead DIO was a bad clip. The ESP32 can get everything it needs from the spare cable.
- Spare connector pinout: 1 GND, 2 5 V, 3 STB a (empty slot), 4 STB b (real panel), 5 CLK, 6 DIO.

## 12/19/26

- Read [BlockThor/TM1628](https://github.com/BlockThor/TM1628), an Arduino driver that plays the master. It
  matches our frame sizes (`0x42` + 5 bytes, 14 bytes of RAM). Useful for the bench rig, not for panel
  emulation. Notes and caveats are in [protocol.md](protocol.md#prior-art).
- Second capture with a common ground: clean ([notes](../discovery/captures/2026-12-19_spare-connector-2.md)).
  **The controller drives two STB lines**: it writes the same display to both and reads keys from each
  every ~20.6 ms. It's built for two panels, and one position is empty, which is what second-panel emulation needs.
  CLK ~170 kHz on writes, slower on key reads. Next: capture DIO too, and find which STB is the real panel.
- First LA1010 capture, on the spare connector with the sauna plugged in
  ([notes](../discovery/captures/2026-12-19_spare-connector-idle.md)). Wrote `discovery/analysis/kvdat.py`
  to read KingstVIS files. Activity every ~20.6 ms in ~3 ms bursts with two phases (looks like display write
  then key read), but the lines idle low and are full of sub-µs glitches: probably no common ground, or the
  spare isn't driven and we're seeing crosstalk. Next: find GND, measure DC voltages, recapture with the pin map written down.

## 12/18/26

- Decided: control by emulating the TM1628's key reply on the bus, not relays across the buttons.
  The panel's open-drain DIO means we can't add a press on the shared line, so it's either a second-panel
  port on the spare cable (if it has its own STB) or an inline DIO proxy with a fail-safe bypass.
- The panel buttons are membrane switches. Phase 3 plan: a PhotoMOS relay or optocoupler in parallel with each
  button we need. Next: find where the membrane connects to the PCB.
- The gray 6-wire ribbon next to the panel is a spare that was never connected. Plan: tap the bus there
  instead of splicing the panel cable. First check where its other end goes and whether its pins match the panel's.
- Pulled the control panel and photographed both sides ([control-panel.md](control-panel.md)).
  The chip is a **TM1628**, so CTRL is its 3-wire bus (STB/CLK/DIO) from the roof controller. 6-pin connector,
  PCB dated 2010-7-16. Path forward: identify pins by continuity, then capture with the LA1010.
- Another AI chat suggested the keypad is a TM16xx-style LED driver (7-segment displays + key scan).
  Recorded as the leading hypothesis in [protocol.md](protocol.md). Next: count the CTRL pins and
  read the chip markings on the keypad PCB.
- Started the repo from the ChatGPT research conversation (see [background.md](background.md)).
- Working ID: Hongyuan HY-Y350. Controller has a CTRL harness between keypad and roof control box.
- Next: CTRL connector photo, roof box label, keypad PCB photos. Install PlatformIO and pair the
  simulated accessory once the ESP32-S3 arrives.
