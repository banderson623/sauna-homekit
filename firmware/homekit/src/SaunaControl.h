#pragma once
#include "SaunaBus.h"
#include "SaunaModel.h"

// Turns what the Home app asked for into button presses, one at a time, checking the panel's display after each.
// Used only when following the real sauna.

const uint32_t LED_WAIT_MS = 2500;  // HEATING lit 0.7 s after ON/OFF, and went out 0.3 s after

// From fully off, ON/OFF only wakes the panel. From awake it starts the heat, so this presses only while the panel
// is dark.
void workWake(const PanelDecoder &panel) {
  static int tries = 0;
  static uint32_t pressMs = -LED_WAIT_MS;
  if (pressing()) {
    pressMs = millis();
    return;
  }
  if (sauna.awake || !sauna.wakeWant || !panel.seen) {
    sauna.wakeWant = false;
    tries = 0;
    return;
  }
  if (millis() - pressMs < LED_WAIT_MS) {
    return;
  }
  if (tries >= 2) {
    Serial.println("Sauna: couldn't wake it");
    sauna.wakeWant = false;
    sauna.heatWant = -1;
  } else if (pressButton(KEY_ON_OFF, 8)) {
    Serial.println("Sauna: waking it");
    tries++;
    pressMs = millis();
  }
}

// ON/OFF is one button that steps, so a wrong guess about the state would do the opposite. Hence:
// starting gets a single press once the sauna is awake, and stopping presses again if HEATING is lit afterward.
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
    sauna.targetWant = true;
    Serial.println("Sauna: heat is on");
    return;
  }
  // Even for a new request: right after a press, HEATING doesn't show yet what it did
  if (millis() - pressMs < LED_WAIT_MS) {
    return;
  }
  if (working == 1 && !panel.seen) {
    sauna.heatWant = -1;  // never hold on to a start and send it later
    return;
  }
  if (working == 1 && !sauna.awake && tries == 0) {
    sauna.wakeWant = true;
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

// Gets a number on the panel to a goal with its arrow buttons: holds for a big change, then taps without waiting
// for each one, then looks at the display and corrects.
struct Stepper {
  const char *name;
  int upKey, downKey;
  bool temp;               // the target only shows after a Temp press, and only for about 5 s
  int working = -1;
  int rounds = 0;
  int taps = 0;            // still to send
  int sent = 0;
  int before = 0;
  int key = 0;
  bool canHold = true;
  bool held = false;
  uint32_t pressMs = 0;
  uint32_t startMs = 0;
  int tapReads = 4;        // ~80 ms. Grows if the panel misses taps

  Stepper(const char *name, int upKey, int downKey, bool temp) : name(name), upKey(upKey), downKey(downKey), temp(temp) {}

  // Returns the goal, or -1 once it's done or given up
  int work(const PanelDecoder &panel, int goal, int highest) {
    if (goal != working) {
      working = goal;
      rounds = taps = sent = 0;
      held = false;
      canHold = true;
      startMs = millis();
      pressMs = startMs - 10000;
    }
    if (goal < 0) {
      return -1;
    }
    if (pressing()) {
      pressMs = millis();
      return goal;
    }
    if (!panel.seen || panel.led(LED_PROGRAM) || rounds > 15) {
      Serial.printf("Sauna: couldn't set the %s\n", name);
      return working = -1;
    }
    if (taps > 0) {
      if (pressButton(key, tapReads)) {
        taps--;
      }
      return goal;
    }
    if (temp && millis() - pressMs > 3000) {
      // One press down brings the target up on the display
      sent = 0;
      if (pressButton(downKey, 8)) {
        rounds++;
      }
      return goal;
    }
    // The digits blink while they're being set. Wait for a lit reading from after the last press
    int shown = temp ? tempIn(panel.ram) : timerIn(panel.ram);
    if (shown < 0 || (int32_t)(panel.lastMs - pressMs) < 220) {
      return goal;
    }
    int moved = abs(shown - before);
    if (held && moved < 3) {
      canHold = false;
    }
    if (sent && moved < sent && tapReads < 8) {
      tapReads += 2;
    }
    held = false;
    sent = 0;
    if (shown == goal) {
      Serial.printf("Sauna: %s set to %d in %.1f s\n", name, shown, (millis() - startMs) / 1000.0);
      return working = -1;
    }
    rounds++;
    before = shown;
    key = goal > shown ? upKey : downKey;
    int away = abs(goal - shown);
    if (canHold && away >= 12) {
      // Stop further short of the top, where going past could wrap around to the bottom
      held = holdButton(key, shown, goal, goal >= highest - 1 ? 7 : 3);
    } else {
      taps = sent = away;
    }
    return goal;
  }
};

// A session started from HomeKit gets its timer set back to 90 at 60, for 2 hours in all, and is turned off
// at 2 hours whatever the timer says
void workSession(uint32_t startedMs) {
  if (!sauna.startedHere) {
    return;
  }
  if (!sauna.sessionOn && !sauna.heatersOn) {
    sauna.startedHere = false;
    sauna.targetWant = false;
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
  static Stepper target("target", KEY_TEMP_UP, KEY_TEMP_DOWN, true);
  static Stepper timer("timer", KEY_TIME_UP, KEY_TIME_DOWN, false);
  if (sauna.heatWant >= 0) {
    releaseHold();  // turning heat off can't wait for the timer
  }
  workWake(panel);
  if (sauna.wakeWant) {
    return;
  }
  workHeat(panel, startedMs);
  if (sauna.heatWant < 0) {
    bool f = panel.led(LED_F);
    if (sauna.targetWant) {
      sauna.targetWant = target.work(panel, f ? TARGET_F : TARGET_F_IN_C, f ? 158 : 70) >= 0;
    } else {
      target.work(panel, -1, 0);
      sauna.timerGoal = timer.work(panel, sauna.timerGoal, PANEL_TIMER_MIN);
    }
  }
  workSession(startedMs);
}
