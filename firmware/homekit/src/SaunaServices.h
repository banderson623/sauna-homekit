#pragma once
#include "HomeSpan.h"
#include "SaunaBus.h"
#include "SaunaModel.h"

// HomeKit services for the sauna. update() passes Home app changes to the model;
// loop() copies the model back, so HomeKit always shows what the sauna reports.

// Current temperature only. The target isn't settable from HomeKit: the sauna always heats to
// its maximum (TARGET_C).
struct SaunaTemperature : Service::TemperatureSensor {
  SpanCharacteristic *current;

  SaunaTemperature() : Service::TemperatureSensor() {
    new Characteristic::ConfiguredName("Temperature");
    current = new Characteristic::CurrentTemperature(sauna.currentC);
  }

  void loop() override {
    if (current->timeVal() > 5000 && fabs(current->getVal<float>() - sauna.currentC) >= 0.1) {
      current->setVal(sauna.currentC);
    }
  }
};

// The panel's "IR heating panels on" button. A HeaterCooler (Heat mode only, no target) so the
// Home app files it under Climate instead of "Other". Runs until turned off or the panel's
// timer reaches 00 (2 hours at most, see topUpTimer). Shows Heating while the HEATING LED is lit and Idle while it cycles off.
struct SaunaHeat : Service::HeaterCooler {
  SpanCharacteristic *active, *state, *current;

  SaunaHeat() : Service::HeaterCooler() {
    new Characteristic::ConfiguredName("Heat");
    active = new Characteristic::Active(0);  // boots off every time (docs/safety.md #6)
    state = new Characteristic::CurrentHeaterCoolerState(0);
    (new Characteristic::TargetHeaterCoolerState(1))->setValidValues(1, 1);  // Heat only
    current = new Characteristic::CurrentTemperature(sauna.currentC);
  }

  boolean update() override {
    if (active->getNewVal()) {
      sauna.start();
    } else {
      sauna.stop();
    }
    return true;
  }

  void loop() override {
    if (sauna.heatWant < 0 && active->getVal() != sauna.sessionOn) {
      active->setVal(sauna.sessionOn);
    }
    int s = !sauna.sessionOn ? 0 : sauna.heatersOn ? 2 : 1;  // inactive, heating, idle
    if (state->getVal() != s) {
      state->setVal(s);
    }
    if (current->timeVal() > 5000 && fabs(current->getVal<float>() - sauna.currentC) >= 0.1) {
      current->setVal(sauna.currentC);
    }
  }
};

// Key reads come every ~20.6 ms. The panel's own presses last 7-11 reads
const int SHORT_PRESS = 8;
const int LONG_PRESS = 73;  // ~1.5 s

// What the Home app asked a light to be. Quick taps wait for the press before them, and the last one wins.
struct LightRequest {
  int want = -1;
  uint32_t since = 0;

  void ask(bool on) {
    want = on;
    since = millis();
  }

  // Call every loop(). Presses the button if it's still needed. True while the tile should keep showing the request
  bool work(bool light, int key, int reads) {
    if (want >= 0 && (millis() - since > 6000 || (!pressing() && light == (want == 1)))) {
      want = -1;
    }
    if (want >= 0 && !pressing()) {
      pressButton(key, reads);
    }
    return want >= 0;
  }
};

// Following the real panel, a tap presses the button (if PANEL_CONTROL is on). The tile then follows what
// the bus shows, and goes back if the press didn't happen.
struct SaunaLight : Service::LightBulb {
  SpanCharacteristic *on;
  const char *name;
  bool &light;
  LightRequest request;

  SaunaLight(const char *name, bool &light) : Service::LightBulb(), name(name), light(light) {
    new Characteristic::ConfiguredName(name);
    on = new Characteristic::On(false);
  }

  boolean update() override {
    if (!sauna.live) {
      light = on->getNewVal();
      Serial.printf("Sauna: %s %s\n", name, light ? "on" : "off");
    } else {
      request.ask(on->getNewVal());
    }
    return true;
  }

  void loop() override {
    if (!request.work(light, KEY_EXTERIOR, SHORT_PRESS) && on->getVal() != light) {
      on->setVal(light);
    }
  }
};

// Interior light: the panel button steps through a fixed set of colors and a long press turns
// it off, so any color picked in the Home app snaps to the nearest one the panel has.
// The board's RGB LED (GPIO 38) mirrors it, dimmed.
struct SaunaColorLight : Service::LightBulb {
  SpanCharacteristic *on, *hue, *saturation;
  Pixel *led = new Pixel(38);
  LightRequest request;

  SaunaColorLight() : Service::LightBulb() {
    led->set(Pixel::HSV(0, 0, 0));
    new Characteristic::ConfiguredName("Interior Light");
    on = new Characteristic::On(false);
    hue = new Characteristic::Hue(INTERIOR_HUES[0]);
    saturation = new Characteristic::Saturation(100);
  }

  boolean update() override {
    if (sauna.live) {
      // On and off only. Picking a color goes back to the real one until we know the panel's colors
      if (on->updated()) {
        request.ask(on->getNewVal());
      }
      return true;
    }
    sauna.interiorLight = on->getNewVal();
    if (hue->updated()) {
      int best = 0;
      for (int i = 1; i < INTERIOR_COLORS; i++) {
        if (hueDistance(INTERIOR_HUES[i]) < hueDistance(INTERIOR_HUES[best])) {
          best = i;
        }
      }
      sauna.interiorColor = best;
    }
    Serial.printf("Sauna: Interior Light %s, color %d\n", sauna.interiorLight ? "on" : "off", sauna.interiorColor);
    return true;
  }

  int hueDistance(int h) {
    int d = abs(h - (int)hue->getNewVal<float>());
    return min(d, 360 - d);
  }

  void loop() override {
    static int lit = 0;
    int now = sauna.interiorLight ? sauna.interiorColor + 1 : 0;
    if (now != lit) {
      lit = now;
      led->set(Pixel::HSV(INTERIOR_HUES[sauna.interiorColor], 100, sauna.interiorLight ? 20 : 0));
    }
    if (!request.work(sauna.interiorLight, KEY_INTERIOR, sauna.interiorLight ? LONG_PRESS : SHORT_PRESS) &&
        on->getVal() != sauna.interiorLight) {
      on->setVal(sauna.interiorLight);
    }
    // Show the color the panel actually has, not the one that was picked
    int h = INTERIOR_HUES[sauna.interiorColor];
    if ((int)hue->getVal<float>() != h || saturation->getVal<float>() != 100) {
      hue->setVal(h);
      saturation->setVal(100);
    }
  }
};

// "Sauna Ready": an occupancy sensor that turns on once a session is on and it's past READY_C,
// so the Home app can send a notification. HomeKit has no tile that shows a time or forecast.
struct SaunaReady : Service::OccupancySensor {
  SpanCharacteristic *ready;

  SaunaReady() : Service::OccupancySensor() {
    new Characteristic::ConfiguredName("Sauna Ready");
    ready = new Characteristic::OccupancyDetected(0);
  }

  void loop() override {
    int r = sauna.sessionOn && sauna.currentC >= READY_C;
    if (ready->getVal() != r) {
      ready->setVal(r);
      Serial.printf("Sauna: %s\n", r ? "ready" : "not ready");
    }
  }
};

// Minutes on the panel's timer, as a Fan's speed because HomeKit has no timer. It always reads on, and turning
// it off does nothing. Setting it takes about a second per minute of change.
struct SaunaTimer : Service::Fan {
  SpanCharacteristic *active, *minutes;

  SaunaTimer() : Service::Fan() {
    new Characteristic::ConfiguredName("Timer");
    active = new Characteristic::Active(1);
    minutes = (new Characteristic::RotationSpeed(0))->setRange(0, PANEL_TIMER_MIN, 1);
  }

  boolean update() override {
    if (minutes->updated() && minutes->getNewVal() > 0) {
      sauna.setTimer(minutes->getNewVal());
    }
    return true;
  }

  void loop() override {
    if (active->getVal() != 1) {
      active->setVal(1);
    }
    int m = sauna.timerGoal > 0 ? sauna.timerGoal : sauna.timerMin;
    if (minutes->getVal() != m) {
      minutes->setVal(m);
    }
  }
};
