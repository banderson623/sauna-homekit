#pragma once
#include <Arduino.h>
#include "PanelDecoder.h"

// Everything HomeKit shows about the sauna. It's simulated until the panel's bus is heard; from then
// until a restart it follows the real panel (docs/safety.md #7), and commands from the Home app become
// button presses (SaunaControl.h).
struct SaunaModel {
  bool live = false;         // following the real panel, not simulated
  bool awake = true;         // POWER LED. Fully off, the panel is dark and only ON/OFF does anything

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
  int interiorColor = 0;     // index into INTERIOR
  bool exteriorLight = false;

  // Still to do on the real sauna. -1 = nothing
  int heatWant = -1;         // asked for from the Home app
  bool wakeWant = false;     // turn the sauna on without heat
  int timerGoal = -1;
  bool targetWant = false;   // set the panel's target to TARGET_F

  void start();
  void stop();
  void topUpTimer();  // call each time timerMin changes
  void simulate();    // call every loop()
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

// What the interior light's button steps through, in order, as seen on the real sauna 12/22/26
struct LightColor {
  const char *name;
  int hue;
  int saturation;
};
const LightColor INTERIOR[] = {{"white", 0, 0},     {"red", 0, 100},     {"green", 120, 100},  {"blue", 240, 100},
                               {"orange", 30, 100}, {"yellow", 60, 100}, {"purple", 280, 100}, {"color cycle", 320, 30}};
const int INTERIOR_COUNT = 8;
const int INTERIOR_CYCLE = 7;  // can't be picked in HomeKit. Its tile color is only a stand-in

// The one closest to a color picked in the Home app
inline int nearestInterior(float hue, float saturation) {
  if (saturation < 40) {
    return 0;  // the Home app's warm and cool whites are pale colors
  }
  int best = 1;
  float bestAway = 360;
  for (int i = 1; i < INTERIOR_CYCLE; i++) {
    float away = fabs(hue - INTERIOR[i].hue);
    away = min(away, 360 - away);
    if (away < bestAway) {
      best = i;
      bestAway = away;
    }
  }
  return best;
}

extern SaunaModel sauna;
