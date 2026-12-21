#pragma once
#include "HomeSpan.h"
#include "SaunaModel.h"

// HomeKit services for the sauna. update() passes Home app changes to the model;
// loop() copies the model back, so HomeKit always shows what the sauna reports.

// Heater: current temperature, target temperature, Off/Heat.
struct SaunaThermostat : Service::Thermostat {
  SpanCharacteristic *currentState, *targetState, *current, *target;

  SaunaThermostat() : Service::Thermostat() {
    new Characteristic::ConfiguredName("Heater");
    currentState = new Characteristic::CurrentHeatingCoolingState(0);
    targetState = (new Characteristic::TargetHeatingCoolingState(0))->setValidValues(2, 0, 1);  // Off, Heat
    current = new Characteristic::CurrentTemperature(sauna.currentC);
    // HomeKit's default target range is 10-38°C, too low for a sauna: 104-149°F
    target = (new Characteristic::TargetTemperature(sauna.targetC))->setRange(40, 65, 0.5);
    new Characteristic::TemperatureDisplayUnits(1);  // Fahrenheit
  }

  boolean update() override {
    if (target->updated()) {
      sauna.targetC = target->getNewVal<float>();
    }
    if (targetState->updated()) {
      if (targetState->getNewVal() == 1) {
        sauna.start();
      } else {
        sauna.stop();
      }
    }
    return true;
  }

  void loop() override {
    int state = sauna.heating ? 1 : 0;
    if (targetState->getVal() != state) {
      targetState->setVal(state);
    }
    if (currentState->getVal() != state) {
      currentState->setVal(state);
    }
    if (current->timeVal() > 5000 && fabs(current->getVal<float>() - sauna.currentC) >= 0.1) {
      current->setVal(sauna.currentC);
    }
  }
};

struct SaunaLight : Service::LightBulb {
  SpanCharacteristic *on;

  SaunaLight() : Service::LightBulb() {
    new Characteristic::ConfiguredName("Light");
    on = new Characteristic::On(false);
  }

  boolean update() override {
    sauna.light = on->getNewVal();
    return true;
  }
};

// Timer: HomeKit has no timer service, but a Valve has a duration setting and a countdown.
// Turning it on starts the heater, and the heater turns it on. Both stop together.
struct SaunaTimer : Service::Valve {
  SpanCharacteristic *active, *inUse, *setDuration, *remaining;

  SaunaTimer() : Service::Valve() {
    new Characteristic::ConfiguredName("Timer");
    active = new Characteristic::Active(0);
    inUse = new Characteristic::InUse(0);
    new Characteristic::ValveType(0);  // generic valve
    setDuration = new Characteristic::SetDuration(sauna.durationS);  // 0-3600 s
    remaining = new Characteristic::RemainingDuration(0);
  }

  boolean update() override {
    if (setDuration->updated()) {
      sauna.durationS = setDuration->getNewVal();
    }
    if (active->updated()) {
      if (active->getNewVal()) {
        sauna.start();
      } else {
        sauna.stop();
      }
    }
    return true;
  }

  void loop() override {
    int on = sauna.heating ? 1 : 0;
    if (inUse->getVal() != on) {
      if (active->getVal() != on) {
        active->setVal(on);
      }
      inUse->setVal(on);
      remaining->setVal(sauna.remainingS);
    } else if (on && remaining->timeVal() > 10000) {
      // Keep the stored value fresh for whoever reads it next, without a notification
      remaining->setVal(sauna.remainingS, false);
    }
  }
};
