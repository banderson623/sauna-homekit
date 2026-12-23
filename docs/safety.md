# Safety ground rules

A sauna is a heater in a wooden box. These rules come before any feature.

1. **The original controller stays in charge.** Thermostat, timer, high-limit cutoff and any
   interlocks stay in the factory electronics. We never bypass them.
2. **No smart plugs, no switching heater power.** HT1–HT4 and the mains box are off limits.
3. **Local control always works.** If the ESP32 crashes, loses Wi-Fi or loses power, the keypad
   behaves exactly as it does today.
4. **Only answer for the empty panel slot.** Button presses never touch the real panel's replies, and the ESP32
   lets go of the bus at once if the real panel is addressed or the clock stops. Test new presses in simulation first
   (`firmware/homekit/test/run.sh`), then with someone at the panel. Anything ever placed *inline* on the bus must fall back
   to a straight pass-through when the ESP32 is unpowered or crashed.
5. **Remote start needs local arming.** Before any remote start we want a physical "armed" step at
   the sauna (someone checked inside) that a door opening cancels, like commercial remote-start controllers.
   A DIY door sensor or a software timer alone isn't enough.
   **Waived 12/22/26:** the owner chose to turn heat on straight from the Home app with no arming step. What's left: a 2-hour limit,
   no auto-restart (#6), and the factory temperature and timer limits (#1). Nothing checks that the cabin is clear, so never
   leave anything on or against the heaters.
6. **Heat never starts by itself.** Nothing is pressed at boot or after a power cut, and a start that can't be sent is
   dropped, not saved for later.
7. **Trust feedback, not commands.** HomeKit shows "heating" only when the controller says it's heating.
8. **Unplug before opening anything.** Never open the mains power enclosure.
9. **Measure before connecting.** Check voltages and ground reference with a meter before any
   probe, logic analyzer or ESP32 touches CTRL. The logic analyzer isn't isolated from the Mac.
