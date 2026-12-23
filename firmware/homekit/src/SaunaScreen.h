#pragma once
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <Wire.h>
#include "SaunaModel.h"

// Status screen: SSD1306 on I2C, mounted upside down (docs/wiring/README.md).
// Optional: with no display attached this does nothing, and one plugged in later is picked up.
const int SCREEN_SDA = 18;
const int SCREEN_SCL = 17;
const int SCREEN_HEIGHT = 64;  // a 128x32 module needs 32 here and a smaller layout

Adafruit_SSD1306 screen(128, SCREEN_HEIGHT, &Wire, -1);

// The library's begin() returns true even with nothing attached, so ask the bus.
// Returns the display's address, or 0 if it isn't there.
int findScreen() {
  for (int address : {0x3C, 0x3D}) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      return address;
    }
  }
  return 0;
}

void setupScreen() {
  Wire.begin(SCREEN_SDA, SCREEN_SCL);
  Wire.setTimeOut(10);  // ms, so a stuck bus can't hold up HomeSpan
}

// Call every loop(). Checks once a second and only redraws when something changed.
void updateScreen() {
  static uint32_t last = 0;
  static int address = 0;
  static String shown;
  if (millis() - last < 1000) {
    return;
  }
  last = millis();

  int found = findScreen();
  if (found != address) {
    address = found;
    shown = "";
    Serial.printf(found ? "Screen: found at 0x%02X\n" : "Screen: disconnected\n", found);
    if (found) {
      screen.begin(SSD1306_SWITCHCAPVCC, found, true, false);
      screen.setRotation(2);
      screen.setTextColor(SSD1306_WHITE);
    }
  }
  if (!found) {
    return;
  }

  int tempF = round(sauna.currentC * 1.8 + 32);
  const char *state = !sauna.sessionOn ? "Off" : sauna.heatersOn ? "Heating" : "Idle";
  const char *wifi = WiFi.status() == WL_CONNECTED ? "WiFi OK" : "No WiFi";
  String now = String(tempF) + state + sauna.timerMin + wifi;
  if (now == shown) {
    return;
  }
  shown = now;

  screen.clearDisplay();
  screen.setTextSize(1);
  screen.setCursor(0, 0);
  screen.print(SIMULATED ? "SIMULATED" : "Sauna");
  screen.setCursor(86, 0);
  screen.print(wifi);

  screen.setTextSize(4);
  screen.setCursor(0, 13);
  screen.print(tempF);
  int x = screen.getCursorX();
  screen.drawCircle(x + 3, 16, 3, SSD1306_WHITE);
  screen.setTextSize(2);
  screen.setCursor(x + 10, 13);
  screen.print("F");

  screen.setCursor(0, 48);
  screen.print(state);
  if (sauna.sessionOn) {
    screen.setCursor(sauna.timerMin < 10 ? 104 : 92, 48);
    screen.print(sauna.timerMin);
    screen.print("m");
  }
  screen.display();
}
