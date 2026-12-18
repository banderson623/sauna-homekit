// Simulated sauna accessory for bench testing before we know the CTRL protocol.
// The switch "heats" the fake temperature toward 58°C (~136°F); off lets it cool to room temp.
// Once the protocol is known, the state here comes from the real controller instead.
#include "HomeSpan.h"

const float ROOM_C = 21.0;
const float SAUNA_C = 58.0;

float temperatureC = ROOM_C;
bool heating = false;

struct SaunaSwitch : Service::Switch {
  SpanCharacteristic *on;

  SaunaSwitch() : Service::Switch() {
    // Always boot off: no auto-restart after a power cut (docs/safety.md #6)
    on = new Characteristic::On(false);
  }

  boolean update() override {
    heating = on->getNewVal();
    return true;
  }
};

struct SaunaTemperature : Service::TemperatureSensor {
  SpanCharacteristic *temp;

  SaunaTemperature() : Service::TemperatureSensor() {
    temp = new Characteristic::CurrentTemperature(temperatureC);
  }

  void loop() override {
    if (temp->timeVal() < 5000) {
      return;
    }
    float target = heating ? SAUNA_C : ROOM_C;
    temperatureC += (target - temperatureC) * 0.05;
    temp->setVal(temperatureC);
  }
};

void setup() {
  Serial.begin(115200);
  homeSpan.begin(Category::Sensors, "Sauna");

  new SpanAccessory();
  new Service::AccessoryInformation();
  new Characteristic::Identify();
  new Characteristic::Manufacturer("DIY");
  new Characteristic::Model("sauna-homekit (simulated)");

  new SaunaSwitch();
  new SaunaTemperature();
}

void loop() {
  homeSpan.poll();
}
