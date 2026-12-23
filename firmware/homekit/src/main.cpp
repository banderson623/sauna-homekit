// Simulated sauna for Apple Home: temperature, heat, interior and exterior lights.
// Nothing here touches the sauna bus yet. See SaunaModel for where real readings will go.
#include "HomeSpan.h"
#include "SaunaModel.h"
#include "SaunaScreen.h"
#include "SaunaServices.h"

void setup() {
  Serial.begin(115200);
  setupScreen();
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
  new SaunaReady();  // new services go last: inserting one renumbers the rest and breaks pairing
}

void loop() {
  sauna.simulate();
  updateScreen();
  homeSpan.poll();
}
