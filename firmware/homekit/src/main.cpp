// Simulated sauna for Apple Home: heater (thermostat), IR heaters switch, interior and exterior lights, timer.
// Nothing here touches the sauna bus yet. See SaunaModel for where real readings will go.
#include "HomeSpan.h"
#include "SaunaModel.h"
#include "SaunaServices.h"

void setup() {
  Serial.begin(115200);
  homeSpan.begin(Category::Thermostats, "Sauna");

  new SpanAccessory();
  new Service::AccessoryInformation();
  new Characteristic::Identify();
  new Characteristic::Manufacturer("DIY");
  new Characteristic::Model("sauna-homekit (simulated)");

  new SaunaThermostat();
  new SaunaPower();
  new SaunaColorLight();
  new SaunaLight("Exterior Light", sauna.exteriorLight);
  new SaunaTimer();
}

void loop() {
  sauna.simulate();
  homeSpan.poll();
}
