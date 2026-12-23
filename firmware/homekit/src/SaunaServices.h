#pragma once
#include "HomeSpan.h"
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
    if (active->getVal() != sauna.sessionOn) {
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

struct SaunaLight : Service::LightBulb {
  SpanCharacteristic *on;
  const char *name;
  bool &light;

  SaunaLight(const char *name, bool &light) : Service::LightBulb(), name(name), light(light) {
    new Characteristic::ConfiguredName(name);
    on = new Characteristic::On(false);
  }

  boolean update() override {
    if (!sauna.live) {
      light = on->getNewVal();
      Serial.printf("Sauna: %s %s\n", name, light ? "on" : "off");
    }
    return true;
  }

  void loop() override {
    if (on->getVal() != light) {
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

  SaunaColorLight() : Service::LightBulb() {
    led->set(Pixel::HSV(0, 0, 0));
    new Characteristic::ConfiguredName("Interior Light");
    on = new Characteristic::On(false);
    hue = new Characteristic::Hue(INTERIOR_HUES[0]);
    saturation = new Characteristic::Saturation(100);
  }

  boolean update() override {
    if (sauna.live) {
      return true;  // loop() puts the real state back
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
    if (on->getVal() != sauna.interiorLight) {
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
