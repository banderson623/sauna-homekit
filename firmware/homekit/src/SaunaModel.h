#pragma once
#include <Arduino.h>
#include "PanelDecoder.h"

// Everything HomeKit shows about the sauna. It's simulated until the panel's bus is heard; from then
// until a restart it follows the real panel (docs/safety.md #7), and commands from the Home app become
// button presses (SaunaControl.h).
struct SaunaModel {
  bool live = false;         // following the real panel, not simulated

  // Read from the panel's display RAM (docs/safety.md #7: trust feedback, not commands)
  float currentC = 21;       // RAM 4/6 digits, in the unit RAM 0 bits 5/6 say
  bool heatersOn = false;    // HEATING LED, RAM 0 bit 2: heaters on right now, cycles off at target
  int timerMin = 0;          // RAM 8/10 digits: minutes left in the session
  bool delayedStart = false; // PROGRAM LED, RAM 0 bit 3: the panel's own SET auto-start is pending

  // Not on the display. Live: worked out from button presses. Simulated: what we last asked for
  bool sessionOn = false;    // ON/OFF pressed to heating. Boots off, no auto-restart (#6)
  bool startedHere = false;  // started from HomeKit, so we may top up the panel's timer
  int elapsedMin = 0;        // minutes since start()
  bool interiorLight = false;
  int interiorColor = 0;     // index into INTERIOR_HUES, the order the panel button steps through
  bool exteriorLight = false;

  // Asked for from the Home app and not done yet. -1 = nothing
  int heatWant = -1;
  int timerGoal = -1;
  bool targetWant = false;  // set the panel's target to TARGET_F

  void start();
  void stop();
  void setTimer(int minutes);
  void topUpTimer();  // call each time timerMin changes
  void simulate();  // call every loop()
  void follow(const PanelDecoder &panel);  // call every loop()
};

// From the owner's manual: target 67–158°F (25–70°C), timer 0–90 min, counting from the start.
// Starting heat from HomeKit sets the target to TARGET_F. A session started from HomeKit gets its timer set back
// to 90 when it reaches 60, as long as the whole session stays within 2 hours.
const int TARGET_F = 157;
const int TARGET_F_IN_C = 69;  // if the panel is showing °C
const float TARGET_C = (TARGET_F - 32) / 1.8;
const int PANEL_TIMER_MIN = 90;
const int TOP_UP_AT_MIN = 60;
const int MAX_SESSION_MIN = 120;

// "Sauna Ready" turns on once it's this warm during a session
const float READY_C = (130 - 32) / 1.8;

// Hues (degrees) of the interior light's colors in button order. A guess until we note the real ones.
const int INTERIOR_HUES[] = {0, 30, 60, 120, 180, 240, 300};
const int INTERIOR_COLORS = sizeof(INTERIOR_HUES) / sizeof(INTERIOR_HUES[0]);

extern SaunaModel sauna;
