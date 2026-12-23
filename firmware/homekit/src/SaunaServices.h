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
    if (want >= 0 && (millis() - since > 10000 || (!pressing() && light == (want == 1)))) {
      want = -1;
    }
    if (want == 1 && !sauna.awake) {
      sauna.wakeWant = true;  // the lights need the sauna on, without heat
    } else if (want >= 0 && !pressing()) {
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

// Interior light: a short press steps through INTERIOR and a long press turns it off, so a color picked in the
// Home app goes to the closest one the light has, passing the ones between. The board's RGB LED (GPIO 38) shows it too.
struct SaunaColorLight : Service::LightBulb {
  SpanCharacteristic *on, *hue, *saturation;
  Pixel *led = new Pixel(38);
  LightRequest request;
  int colorWant = -1;
  int presses = 0;
  uint32_t pickedMs = 0;

  SaunaColorLight() : Service::LightBulb() {
    led->set(Pixel::HSV(0, 0, 0));
    new Characteristic::ConfiguredName("Interior Light");
    on = new Characteristic::On(false);
    hue = new Characteristic::Hue(INTERIOR[0].hue);
    saturation = new Characteristic::Saturation(INTERIOR[0].saturation);
  }

  boolean update() override {
    bool picked = hue->updated() || saturation->updated();
    int color = nearestInterior(hue->getNewVal<float>(), saturation->getNewVal<float>());
    if (!sauna.live) {
      sauna.interiorLight = on->getNewVal();
      if (picked) {
        sauna.interiorColor = color;
      }
      return true;
    }
    if (on->updated()) {
      request.ask(on->getNewVal());
    }
    if (picked) {
      Serial.printf("Sauna: picked %s\n", INTERIOR[color].name);
      colorWant = color;
      presses = 0;
      pickedMs = millis();
      if (!sauna.interiorLight) {
        request.ask(true);
      }
    }
    if (on->updated() && !on->getNewVal()) {
      colorWant = -1;
    }
    return true;
  }

  // Steps toward the picked color. Waits a moment first, because dragging on the color wheel picks several
  void stepColor() {
    if (pressing() || millis() - pickedMs < 600) {
      return;
    }
    if (!sauna.live || !sauna.interiorLight || sauna.interiorColor == colorWant || presses > 12) {
      colorWant = -1;
    } else if (pressButton(KEY_INTERIOR, 6, true)) {
      presses++;
    }
  }

  void loop() override {
    static int lit = 0;
    const LightColor &color = INTERIOR[sauna.interiorColor];
    int now = sauna.interiorLight ? sauna.interiorColor + 1 : 0;
    if (now != lit) {
      lit = now;
      led->set(Pixel::HSV(color.hue, color.saturation, sauna.interiorLight ? 20 : 0));
    }
    bool switching = request.work(sauna.interiorLight, KEY_INTERIOR, sauna.interiorLight ? LONG_PRESS : SHORT_PRESS);
    if (!switching && on->getVal() != sauna.interiorLight) {
      on->setVal(sauna.interiorLight);
    }
    if (colorWant >= 0) {
      if (!switching) {
        stepColor();
      }
    } else if ((int)hue->getVal<float>() != color.hue || (int)saturation->getVal<float>() != color.saturation) {
      // Show the color the light has, not the one that was picked
      hue->setVal(color.hue);
      saturation->setVal(color.saturation);
    }
  }
};
