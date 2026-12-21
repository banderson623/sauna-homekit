#pragma once
#include <Arduino.h>

// Everything HomeKit shows about the sauna. For now simulate() makes it all up. Later the
// values come from the TM1628 bus (docs/safety.md #7: trust feedback, not commands) and
// start() only works after someone arms the sauna at the sauna (#5).
struct SaunaModel {
  float currentC = 21;
  bool heating = false;  // boots off every time, no auto-restart after a power cut (#6)
  bool interiorLight = false;
  int interiorColor = 0;  // index into INTERIOR_HUES, the order the panel button steps through
  bool exteriorLight = false;
  uint32_t remainingS = 0;  // turns the heat off when it runs out
  bool armed = true;     // simulated; the real one needs a local arming step

  void start();
  void stop();
  void simulate();  // call every loop()
};

// The sauna always heats to its maximum, 153°F (the panel's limit, to confirm)
const float TARGET_C = (153 - 32) / 1.8;

// "Sauna Ready" turns on once it's this warm with the heat on
const float READY_C = (130 - 32) / 1.8;

// A session runs until it's turned off, but never longer than this
const uint32_t SESSION_S = 2 * 60 * 60;

// Hues (degrees) of the interior light's colors in button order. A guess until we note the real ones.
const int INTERIOR_HUES[] = {0, 30, 60, 120, 180, 240, 300};
const int INTERIOR_COLORS = sizeof(INTERIOR_HUES) / sizeof(INTERIOR_HUES[0]);

extern SaunaModel sauna;
