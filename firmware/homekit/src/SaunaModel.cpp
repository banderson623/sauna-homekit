#include "SaunaModel.h"

SaunaModel sauna;

const float AMBIENT_C = 21;
const float HEAT_TIME_CONSTANT_S = 300;  // simulated sauna gets ~63% of the way there in 5 min

void SaunaModel::start() {
  if (live) {
    if (!sessionOn && !heatersOn) {
      heatWant = 1;
    }
    return;
  }
  sessionOn = true;
  startedHere = true;
  elapsedMin = 0;
  timerMin = PANEL_TIMER_MIN;
  Serial.println("Sauna: heat on");
}

// Sets the panel's timer back to 90 at 60, never past MAX_SESSION_MIN in all. A session started
// at the panel is left alone. Simulation only; workSession() does it on the real sauna.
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
  if (live) {
    heatWant = 0;
    timerGoal = -1;
    targetWant = false;
    return;
  }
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
  if (live || millis() - last < 1000) {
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

// Copies what the real panel says. With the signal gone we can't claim it's heating, so everything
// reads off; the temperature stays at the last one heard.
void SaunaModel::follow(const PanelDecoder &panel) {
  static bool signal = false;
  if (panel.seen != signal) {
    signal = panel.seen;
    Serial.println(signal ? "Panel: signal found, following the real sauna" : "Panel: signal lost");
  }
  // What the panel's indicators and digits were at each change, for working out states we haven't seen
  static int leds = -1;
  int now = panel.seen ? panel.ram[0] : -1;
  if (now != leds) {
    leds = now;
    Serial.printf("Panel: indicators %02X, showing %d and %d\n", now & 0xFF, tempIn(panel.ram), timerIn(panel.ram));
  }
  live = live || panel.seen;
  if (!live) {
    return;
  }
  if (panel.temp.value >= 0) {
    currentC = panel.currentC();
  }
  timerMin = max(panel.timer.value, 0);
  awake = panel.led(LED_POWER);
  heatersOn = panel.led(LED_HEATING);
  delayedStart = panel.led(LED_PROGRAM);
  sessionOn = panel.sessionOn;
  if (exteriorLight != panel.exteriorLight || interiorLight != panel.interiorLight || interiorColor != panel.interiorSteps % INTERIOR_COUNT) {
    Serial.printf("Panel: exterior light %s, interior light %s, %s\n", panel.exteriorLight ? "on" : "off",
                  panel.interiorLight ? "on" : "off", INTERIOR[panel.interiorSteps % INTERIOR_COUNT].name);
  }
  exteriorLight = panel.exteriorLight;
  interiorLight = panel.interiorLight;
  interiorColor = panel.interiorSteps % INTERIOR_COUNT;
}
