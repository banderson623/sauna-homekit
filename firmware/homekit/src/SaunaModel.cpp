#include "SaunaModel.h"

SaunaModel sauna;

const float AMBIENT_C = 21;
const float HEAT_TIME_CONSTANT_S = 300;  // simulated sauna gets ~63% of the way there in 5 min

void SaunaModel::start() {
  if (!armed) {
    Serial.println("Sauna: not armed, ignoring start");
    return;
  }
  sessionOn = true;
  startedHere = true;
  elapsedMin = 0;
  timerMin = PANEL_TIMER_MIN;
  Serial.println("Sauna: heat on");
}

// Sets the panel's timer back to 90 at 60, never past MAX_SESSION_MIN in all. A session started
// at the panel is left alone. On the real sauna this presses Time ▲ (only while armed, #5) and
// trusts the timer digits the display shows afterward.
void SaunaModel::topUpTimer() {
  if (!startedHere || timerMin > TOP_UP_AT_MIN) {
    return;
  }
  int t = min(PANEL_TIMER_MIN, MAX_SESSION_MIN - elapsedMin);
  if (t > timerMin) {
    timerMin = t;
    Serial.printf("Sauna: timer back to %d min (%d min in)\n", t, elapsedMin);
  }
}

void SaunaModel::stop() {
  sessionOn = false;
  startedHere = false;
  timerMin = 0;
  Serial.println("Sauna: heat off");
}

// Stands in for the panel once a second: the heaters cycle to hold the target, the temperature
// follows, and the timer ends the session at 00 like the real one.
void SaunaModel::simulate() {
  static uint32_t last = millis();
  static int seconds = 0;
  if (millis() - last < 1000) {
    return;
  }
  last += 1000;

  heatersOn = sessionOn && currentC < TARGET_C - (heatersOn ? 0 : 1);
  float goal = heatersOn ? TARGET_C + 2 : AMBIENT_C;
  currentC += (goal - currentC) / HEAT_TIME_CONSTANT_S;

  if (sessionOn && ++seconds >= 60) {
    seconds = 0;
    elapsedMin++;
    if (--timerMin <= 0) {
      stop();
    } else {
      topUpTimer();
    }
  }
}
