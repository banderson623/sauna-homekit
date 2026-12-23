#pragma once
#include <Preferences.h>
#include "SaunaBus.h"
#include "SaunaModel.h"

// Remembers the lights in flash, because the panel's bus never says whether they're on. Packed in a byte:
// bit 0 exterior on, bit 1 interior on, bits 4-6 interior color.
Preferences lightStore;
int lightsSaved = -1;

int packLights(const PanelDecoder &p) {
  return p.exteriorLight | p.interiorLight << 1 | p.interiorSteps % INTERIOR_COUNT << 4;
}

// Call in setup(), before setupBus(). After losing power the lights are assumed off, since the sauna most likely
// lost it too. After an update or a crash they're as they were.
void restoreLights() {
  lightStore.begin("lights");
  lightsSaved = lightStore.getUChar("state", 0);
  if (esp_reset_reason() != ESP_RST_POWERON) {
    busPanel.interiorSteps = lightsSaved >> 4;
    busPanel.exteriorLight = lightsSaved & 1;
    busPanel.interiorLight = lightsSaved & 2;
  }
  Serial.printf("Lights: restored exterior %s, interior %s, %s\n", busPanel.exteriorLight ? "on" : "off",
                busPanel.interiorLight ? "on" : "off", INTERIOR[busPanel.interiorSteps].name);
}

// Call every loop(). Writing flash stalls the bus reader for a moment, which could break a press in two, so it
// waits for 2 quiet seconds.
void saveLights(const PanelDecoder &panel) {
  static int last = -1;
  static uint32_t since = 0;
  int now = packLights(panel);
  if (now != last || pressing()) {
    last = now;
    since = millis();
  } else if (sauna.live && now != lightsSaved && millis() - since > 2000) {
    lightStore.putUChar("state", now);
    lightsSaved = now;
    Serial.println("Lights: saved");
  }
}
