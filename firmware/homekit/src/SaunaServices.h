#pragma once
#include "HomeSpan.h"
#include "SaunaModel.h"

// HomeKit services for the sauna. update() passes Home app changes to the model;
// loop() copies the model back, so HomeKit always shows what the sauna reports.

// Heater: current and target temperature. The mode is fixed at Heat because the panel has no
// mode, just a separate button for the IR panels (SaunaPower). The tile shows "Idle" until
// that's on, then "Heating to ...".
struct SaunaThermostat : Service::Thermostat {
  SpanCharacteristic *currentState, *current, *target;

  SaunaThermostat() : Service::Thermostat() {
    new Characteristic::ConfiguredName("Heater");
    currentState = new Characteristic::CurrentHeatingCoolingState(0);
    (new Characteristic::TargetHeatingCoolingState(1))->setValidValues(1, 1);  // Heat only
    current = new Characteristic::CurrentTemperature(sauna.currentC);
    // HomeKit's default target range is 10-38°C, too low for a sauna: 104-149°F
    target = (new Characteristic::TargetTemperature(sauna.targetC))->setRange(40, 65, 0.5);
    new Characteristic::TemperatureDisplayUnits(1);  // Fahrenheit
  }

  boolean update() override {
    if (target->updated()) {
      sauna.targetC = target->getNewVal<float>();
    }
    return true;
  }

  void loop() override {
    int state = sauna.heating ? 1 : 0;
    if (currentState->getVal() != state) {
      currentState->setVal(state);
    }
    if (current->timeVal() > 5000 && fabs(current->getVal<float>() - sauna.currentC) >= 0.1) {
      current->setVal(sauna.currentC);
    }
  }
};

// The panel's "IR heating panels on" button. Starts a session for the timer's minutes.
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
struct SaunaColorLight : Service::LightBulb {
  SpanCharacteristic *on, *hue, *saturation;

  SaunaColorLight() : Service::LightBulb() {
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

// Timer: HomeKit has no timer service, and the Home app only shows a countdown on water valves.
// So it's a Fan that always reads on, whose speed is minutes (1-60). Like the panel's timer
// it only sets the session length; while the IR heaters run it counts down and changing it
// changes the time left. Turning the tile off is ignored.
struct SaunaTimer : Service::Fan {
  SpanCharacteristic *active, *minutes;

  SaunaTimer() : Service::Fan() {
    new Characteristic::ConfiguredName("Timer");
    active = new Characteristic::Active(1);
    minutes = (new Characteristic::RotationSpeed(sauna.durationS / 60))->setRange(0, 60, 1);
  }

  boolean update() override {
    int m = minutes->getNewVal();
    if (minutes->updated() && m > 0) {
      sauna.durationS = m * 60;
      if (sauna.heating) {
        sauna.remainingS = m * 60;
      }
    }
    return true;
  }

  void loop() override {
    int m = sauna.heating ? (sauna.remainingS + 59) / 60 : sauna.durationS / 60;
    if (active->getVal() != 1) {
      active->setVal(1);
    }
    if (minutes->getVal() != m) {
      minutes->setVal(m);
    }
  }
};
