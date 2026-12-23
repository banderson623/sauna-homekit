// Sauna for Apple Home: temperature, heat, interior and exterior lights. Follows the real panel when
// its bus is wired up (listen only), and simulates a sauna until then.
#include "HomeSpan.h"
#include "LightMemory.h"
#include "SaunaBus.h"
#include "SaunaControl.h"
#include "SaunaModel.h"
#include "SaunaScreen.h"
#include "SaunaServices.h"

void setup() {
  Serial.begin(115200);
  restoreLights();
  setupBus();
  startScreen();
  homeSpan.begin(Category::Sensors, "Sauna");

  new SpanAccessory();
  new Service::AccessoryInformation();
  new Characteristic::Identify();
  new Characteristic::Manufacturer("DIY");
  new Characteristic::Model("sauna-homekit (simulated)");

  new SaunaTemperature();
  new SaunaHeat();
  new SaunaColorLight();
  new SaunaLight("Exterior Light", sauna.exteriorLight);
  // New services go last: inserting one renumbers the rest and breaks pairing
}

void loop() {
  checkPress();
  PanelDecoder panel = readBus();
  sauna.follow(panel);
  controlSauna(panel);
  saveLights(panel);
  sauna.simulate();
  homeSpan.poll();
}
