# Safety ground rules

A sauna is a heater in a wooden box. These rules come before any feature.

1. **The original controller stays in charge.** Thermostat, timer, high-limit cutoff and any
   interlocks stay in the factory electronics. We never bypass them.
2. **No smart plugs, no switching heater power.** HT1–HT4 and the mains box are off limits.
3. **Local control always works.** If the ESP32 crashes, loses Wi-Fi or loses power, the keypad
   behaves exactly as it does today.
4. **Read-only first.** Phases 1 and 2 only listen. Nothing transmits on CTRL until the protocol is
   understood and key emulation has been proven on the bench (see [control-panel.md](control-panel.md)).
   Anything placed inline on CTRL must fall back to a straight pass-through when the ESP32 is unpowered,
   crashed or its watchdog expires.
5. **Remote start needs local arming.** Before any remote start we want a physical "armed" step at
   the sauna (someone checked inside) that a door opening cancels, like commercial remote-start controllers.
   A DIY door sensor or a software timer alone isn't enough.
   **Waived 12/22/26:** the owner chose to turn heat on straight from the Home app with no arming step. What's left: a 2-hour limit,
   no auto-restart (#6), and the factory temperature and timer limits (#1). Nothing checks that the cabin is clear, so never
   leave anything on or against the heaters.
6. **No auto-restart after a power cut.** On boot the accessory reports off and stays off.
7. **Trust feedback, not commands.** HomeKit shows "heating" only when the controller says it's heating.
8. **Unplug before opening anything.** Never open the mains power enclosure.
9. **Measure before connecting.** Check voltages and ground reference with a meter before any
   probe, logic analyzer or ESP32 touches CTRL. The logic analyzer isn't isolated from the Mac.
