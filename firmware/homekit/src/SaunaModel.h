#pragma once
#include <Arduino.h>

// Everything HomeKit shows about the sauna. For now simulate() makes it all up. Later the
// values come from the TM1628 bus (docs/safety.md #7: trust feedback, not commands) and
// start() only works after someone arms the sauna at the sauna (#5).
struct SaunaModel {
  float currentC = 21;
  float targetC = 60;
  bool heating = false;  // boots off every time, no auto-restart after a power cut (#6)
  bool interiorLight = false;
  int interiorColor = 0;  // index into INTERIOR_HUES, the order the panel button steps through
  bool exteriorLight = false;
  uint32_t durationS = 30 * 60;
  uint32_t remainingS = 0;
  bool armed = true;     // simulated; the real one needs a local arming step

  void start();
  void stop();
  void simulate();  // call every loop()
};

// Hues (degrees) of the interior light's colors in button order. A guess until we note the real ones.
const int INTERIOR_HUES[] = {0, 30, 60, 120, 180, 240, 300};
const int INTERIOR_COLORS = sizeof(INTERIOR_HUES) / sizeof(INTERIOR_HUES[0]);

extern SaunaModel sauna;
