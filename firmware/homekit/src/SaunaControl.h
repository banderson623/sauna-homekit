#pragma once
#include "SaunaBus.h"
#include "SaunaModel.h"

// Turns what the Home app asked for into button presses, one at a time, checking the panel's display after each.
// Used only when following the real sauna.

const uint32_t LED_WAIT_MS = 2500;  // HEATING lit 0.7 s after ON/OFF, and went out 0.3 s after

// ON/OFF is one button that steps, so a wrong guess about the state would do the opposite. Hence:
// starting gets a single press, and stopping presses again if HEATING is lit afterward.
void workHeat(const PanelDecoder &panel, uint32_t &startedMs) {
  static int working = -1;
  static int tries = 0;
  static uint32_t pressMs = -LED_WAIT_MS;
  if (sauna.heatWant != working) {
    working = sauna.heatWant;
    tries = 0;
  }
  if (working < 0) {
    return;
  }
  if (pressing()) {
    pressMs = millis();
    return;
  }
  bool lit = panel.led(LED_HEATING);
  if (working == 1 && lit) {
    sauna.startedHere = true;
    startedMs = millis();
    sauna.elapsedMin = 0;
    sauna.heatWant = -1;
    Serial.println("Sauna: heat is on");
    return;
  }
  // Even for a new request: right after a press, HEATING doesn't show yet what it did
  if (millis() - pressMs < LED_WAIT_MS) {
    return;
  }
  if (working == 0 && !lit && !panel.sessionOn) {
    sauna.heatWant = -1;
    Serial.println("Sauna: heat is off");
  } else if (tries >= (working ? 1 : 4)) {
    sauna.heatWant = -1;
    Serial.println(working ? "Sauna: HEATING didn't light, giving up" : "Sauna: HEATING IS STILL ON, turn it off at the panel");
  } else if (pressButton(KEY_ON_OFF, 8)) {
    tries++;
    pressMs = millis();
  } else if (!panel.seen) {
    sauna.heatWant = -1;
  }
}

// Steps the timer a minute at a time until the display shows the goal
void workTimer(const PanelDecoder &panel) {
  static int working = -1;
  static int steps = 0;
  static uint32_t pressMs = 0;
  if (sauna.timerGoal != working) {
    working = sauna.timerGoal;
    steps = 0;
    pressMs = millis() - 1000;
  }
  if (working < 0 || sauna.heatWant >= 0) {
    return;
  }
  if (pressing()) {
    pressMs = millis();
    return;
  }
  if (!panel.seen || panel.led(LED_PROGRAM) || steps > 95) {
    sauna.timerGoal = -1;
    Serial.println("Sauna: couldn't set the timer");
    return;
  }
  // The digits blink while they're being set. Wait for a lit reading from after the last press
  int tens = panel.timerAt(0);
  int ones = panel.timerAt(1);
  if (ones < 0 || tens == UNKNOWN || (int32_t)(panel.lastMs - pressMs) < 250) {
    return;
  }
  int shown = max(tens, 0) * 10 + ones;
  if (shown == working) {
    sauna.timerGoal = -1;
    Serial.printf("Sauna: timer set to %d min\n", shown);
  } else if (pressButton(shown < working ? KEY_TIME_UP : KEY_TIME_DOWN, 6)) {
    steps++;
    pressMs = millis();
  }
}

// A session started from HomeKit gets its timer set back to 90 at 60, for 2 hours in all, and is turned off
// at 2 hours whatever the timer says
void workSession(uint32_t startedMs) {
  if (!sauna.startedHere) {
    return;
  }
  if (!sauna.sessionOn && !sauna.heatersOn) {
    sauna.startedHere = false;
    sauna.timerGoal = -1;
    return;
  }
  sauna.elapsedMin = (millis() - startedMs) / 60000;
  if (sauna.heatWant >= 0) {
    return;
  }
  if (sauna.elapsedMin >= MAX_SESSION_MIN) {
    sauna.stop();
    return;
  }
  int t = min(PANEL_TIMER_MIN, MAX_SESSION_MIN - sauna.elapsedMin);
  if (sauna.timerGoal < 0 && sauna.timerMin > 0 && sauna.timerMin <= TOP_UP_AT_MIN && t - sauna.timerMin >= 10) {
    sauna.timerGoal = t;
  }
}

// Call every loop(), after sauna.follow()
void controlSauna(const PanelDecoder &panel) {
  static uint32_t startedMs = 0;
  if (!sauna.live) {
    return;
  }
  workHeat(panel, startedMs);
  workTimer(panel);
  workSession(startedMs);
}
