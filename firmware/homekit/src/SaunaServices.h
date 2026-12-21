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

// The panel's "IR heating panels on" button. Runs until turned off, or SESSION_S at most.
struct SaunaPower : Service::Switch {
  SpanCharacteristic *on;

  SaunaPower() : Service::Switch() {
    new Characteristic::ConfiguredName("IR Heaters");
    on = new Characteristic::On(false);  // boots off every time (docs/safety.md #6)
  }

  boolean update() override {
    if (on->getNewVal()) {
      sauna.start();
    } else {
      sauna.stop();
    }
    return true;
  }

  void loop() override {
    if (on->getVal() != sauna.heating) {
      on->setVal(sauna.heating);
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
    light = on->getNewVal();
    Serial.printf("Sauna: %s %s\n", name, light ? "on" : "off");
    return true;
  }
};

// Interior light: the panel button steps through a fixed set of colors and a long press turns
// it off, so any color picked in the Home app snaps to the nearest one the panel has.
// The board's RGB LED (GPIO 48) mirrors it, dimmed.
struct SaunaColorLight : Service::LightBulb {
  SpanCharacteristic *on, *hue, *saturation;
  Pixel *led = new Pixel(48);

  SaunaColorLight() : Service::LightBulb() {
    led->set(Pixel::HSV(0, 0, 0));
    new Characteristic::ConfiguredName("Interior Light");
    on = new Characteristic::On(false);
    hue = new Characteristic::Hue(INTERIOR_HUES[0]);
    saturation = new Characteristic::Saturation(100);
  }

  boolean update() override {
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
    led->set(Pixel::HSV(INTERIOR_HUES[sauna.interiorColor], 100, sauna.interiorLight ? 20 : 0));
    Serial.printf("Sauna: Interior Light %s, color %d\n", sauna.interiorLight ? "on" : "off", sauna.interiorColor);
    return true;
  }

  int hueDistance(int h) {
    int d = abs(h - (int)hue->getNewVal<float>());
    return min(d, 360 - d);
  }

  void loop() override {
    // Show the color the panel actually has, not the one that was picked
    int h = INTERIOR_HUES[sauna.interiorColor];
    if ((int)hue->getVal<float>() != h || saturation->getVal<float>() != 100) {
      hue->setVal(h);
      saturation->setVal(100);
    }
  }
};
