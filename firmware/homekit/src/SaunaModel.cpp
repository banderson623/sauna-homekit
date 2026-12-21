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
  timerMin = SESSION_MIN;
  Serial.println("Sauna: heat on");
}

void SaunaModel::stop() {
  sessionOn = false;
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
    if (--timerMin <= 0) {
      stop();
    }
  }
}
