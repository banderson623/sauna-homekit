#include "SaunaModel.h"

SaunaModel sauna;

const float AMBIENT_C = 21;
const float HEAT_TIME_CONSTANT_S = 300;  // simulated sauna gets ~63% of the way there in 5 min

void SaunaModel::start() {
  if (!armed) {
    Serial.println("Sauna: not armed, ignoring start");
    return;
  }
  heating = true;
  remainingS = SESSION_S;
  Serial.println("Sauna: heat on");
}

void SaunaModel::stop() {
  heating = false;
  remainingS = 0;
  Serial.println("Sauna: heat off");
}

// Runs once a second: temperature drifts toward the target (heating) or ambient (off),
// and the heat goes off when the session runs out.
void SaunaModel::simulate() {
  static uint32_t last = millis();
  if (millis() - last < 1000) {
    return;
  }
  last += 1000;

  float goal = heating ? TARGET_C : AMBIENT_C;
  currentC += (goal - currentC) / HEAT_TIME_CONSTANT_S;

  if (heating) {
    if (remainingS > 0) {
      remainingS--;
    }
    if (remainingS == 0) {
      stop();
    }
  }
}
