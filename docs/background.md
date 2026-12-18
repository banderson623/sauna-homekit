# Background

Summary of the research conversation in [reference/homekit-sauna-control-chatgpt.txt](reference/homekit-sauna-control-chatgpt.txt)
(text extracted from the original ChatGPT share; the PDF with images isn't kept in the repo).

## The sauna

- 3-person corner infrared sauna. Closest retail match: Celebration Horizon (60 × 60 in, 75 in tall,
  two full-height windows, Bluetooth audio, carbon heaters).
- The nine-button keypad (POWER, PROGRAM, HEATING indicators) matches the **Hongyuan HY-series**
  manual from 2021, so our working ID is the **Hongyuan HY-Y350**. Page 9 of that manual covers the controller.
- We're more sure about the controller family than the exact model. Several brands use this keypad.
- Hongyuan's North American rep is Jingliving Royal Saunas (Manager@royalsaunas.com.cn).
  We could ask them for the CTRL pinout, the protocol, and whether they sell a Wi-Fi or remote-start controller.

## Existing architecture (from the manual)

```
Digital control panel (temp · timer · power)
              │ CTRL
      Main control box (roof)
   ┌──────┬───┴──┬──────┐
  HT1    HT2    HT3    HT4   → heaters
```

What we know:
- The keypad and the heating controller are separate boxes joined by a dedicated control harness (CTRL).
- The controller keeps temperature and session settings in memory and handles the thermostat and session length.

What we don't know yet:
- CTRL connector pinout
- Signal voltages
- Communication protocol
- Whether the controller accepts external remote-start commands

## Integration options

1. **Parallel control (preferred).** The ESP32 talks to the controller next to the keypad, as a second controller.
   The keypad keeps working without Wi-Fi.
2. **Inline proxy.** ESP32 sits between keypad and controller. Gives more control but makes the ESP32
   a single point of failure, so it needs a hardware bypass. Only use it read-only at first.

## Sync rules

The original controller is the source of truth.

| Action | Expected behavior |
| --- | --- |
| Turn on from HomeKit | Controller accepts or rejects the start |
| Turn off locally | HomeKit updates to off |
| Change temperature locally | HomeKit shows the new setting |
| Session timer runs out | HomeKit updates to off |
| Wi-Fi drops | Local controls keep working |
| ESP32 loses power | Local controls keep working |

## Two firmware projects

- **sauna-discovery**: passive capture and analysis of CTRL traffic. Recommendation: start with the USB
  logic analyzer + PulseView before writing custom capture firmware (ESP32 RMT can do it later).
- **sauna-homekit**: the accessory. Can be paired and tested on the desk with simulated data before
  the protocol is known. Lives in [../firmware/homekit](../firmware/homekit).

## Open questions / next photos to take

- [x] Back of the control panel PCB: chip is a **TM1628**, see [control-panel.md](control-panel.md)
- [ ] CTRL pinout (continuity to TM1628 pins) and connector pitch
- [ ] Control box label on the roof (part number, hardware revision)
- [ ] What's the loose gray 6-wire ribbon next to the panel?
- [ ] Email Royal Saunas for the pinout and protocol (less important now)
