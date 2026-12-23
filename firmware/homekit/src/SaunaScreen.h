#pragma once
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <Wire.h>
#include "PanelDecoder.h"
#include "SaunaBus.h"
#include "SaunaModel.h"

// Shows what the sauna's own panel shows. SSD1306 on I2C, mounted upside down (docs/wiring/README.md).
// Optional: with no display attached this does nothing, and one plugged in later is picked up.
const int SCREEN_SDA = 1;
const int SCREEN_SCL = 2;
const int SCREEN_HEIGHT = 64;  // a 128x32 module needs 32 here and a smaller layout

Adafruit_SSD1306 screen(128, SCREEN_HEIGHT, &Wire, -1, 200000);  // 200 kHz, half the default, for jumper wires

// The library's begin() returns true even with nothing attached, so ask the bus.
// Returns the display's address, or 0 if it isn't there.
int findScreen() {
  // An unpowered display holds SDA low, which looks like an answer
  if (!gpio_get_level((gpio_num_t)SCREEN_SDA)) {
    return 0;
  }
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
  Wire.setTimeOut(50);  // ms
}

// The segments of each digit, bit 0 = a (top), then clockwise b-f, bit 6 = g (middle)
const uint8_t SEGMENTS[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

// A 17x31 seven-segment digit. BLANK draws nothing; a byte we can't read draws a small "?"
void drawDigit(int x, int y, int digit) {
  if (digit == UNKNOWN) {
    screen.setCursor(x + 6, y + 12);
    screen.print("?");
  }
  if (digit < 0) {
    return;
  }
  const int bars[7][4] = {{2, 0, 13, 3}, {14, 2, 3, 12}, {14, 17, 3, 12}, {2, 28, 13, 3}, {0, 17, 3, 12}, {0, 2, 3, 12}, {2, 14, 13, 3}};
  for (int i = 0; i < 7; i++) {
    if (SEGMENTS[digit] & (1 << i)) {
      screen.fillRect(x + bars[i][0], y + bars[i][1], bars[i][2], bars[i][3], SSD1306_WHITE);
    }
  }
}

// Text that's highlighted when on, like the panel's lit indicators
void drawLabel(int x, int y, const char *text, bool on) {
  if (on) {
    screen.fillRect(x - 1, y, strlen(text) * 6 + 1, 9, SSD1306_WHITE);
  }
  screen.setTextColor(on ? SSD1306_BLACK : SSD1306_WHITE);
  screen.setCursor(x, y + 1);
  screen.print(text);
  screen.setTextColor(SSD1306_WHITE);
}

void drawPanel(const PanelDecoder &panel) {
  drawLabel(1, 0, "POWER", panel.led(LED_POWER));
  drawLabel(38, 0, "HEATING", panel.led(LED_HEATING));
  drawLabel(86, 0, "PROGRAM", panel.led(LED_PROGRAM));
  for (int i = 0; i < 3; i++) {
    drawDigit(i * 20, 14, panel.tempAt(i));
  }
  if (panel.led(LED_F | LED_C)) {
    screen.drawCircle(63, 16, 2, SSD1306_WHITE);
    screen.setTextSize(2);
    screen.setCursor(68, 14);
    screen.print(panel.led(LED_F) ? "F" : "C");
    screen.setTextSize(1);
  }
  drawDigit(90, 14, panel.timerAt(0));
  drawDigit(110, 14, panel.timerAt(1));
  // Not on the real panel: the lights, counted from button presses
  drawLabel(62, 55, "LIGHT", panel.exteriorLight);
  drawLabel(98, 55, "COLOR", panel.interiorLight);
}

// Which wire is loose when the display doesn't answer. The display's own pull-ups hold SDA and SCL
// high through its VCC, so a line that reads low isn't connected.
const char *screenProblem() {
  Wire.end();
  pinMode(SCREEN_SDA, INPUT_PULLDOWN);
  pinMode(SCREEN_SCL, INPUT_PULLDOWN);
  delay(2);
  bool sda = digitalRead(SCREEN_SDA);
  bool scl = digitalRead(SCREEN_SCL);
  setupScreen();
  if (!sda && !scl) return "check VCC, or both SDA and SCL";
  if (!sda) return "check SDA";
  if (!scl) return "check SCL";
  return "check GND";
}

// Looks for the display once a second and redraws when something changed.
// Every 5 s it also sets the display up again and redraws, because a loose wire can garble the
// picture or reset the display without us noticing.
void updateScreen(const PanelDecoder &panel) {
  static uint32_t lastLook = -1000;
  static uint32_t lastDraw = 0;
  static uint32_t lastSetup = 0;
  static int address = 0;
  static String shown;
  static String problem;

  if (millis() - lastLook >= 1000) {
    lastLook = millis();
    int found = findScreen();
    if (found != address) {
      address = found;
      shown = "";
      problem = "";
      if (found) {
        Serial.printf("Screen: found at 0x%02X\n", found);
      }
    }
    if (!found) {
      String p = screenProblem();
      if (p != problem) {
        problem = p;
        Serial.printf("Screen: not found, %s\n", p.c_str());
      }
    }
  }
  if (!address || millis() - lastDraw < 50) {
    return;
  }
  lastDraw = millis();

  bool wifi = WiFi.status() == WL_CONNECTED;
  String now = String(wifi) + panel.seen + sauna.live + panel.exteriorLight + panel.interiorLight;
  for (int i = 0; i < 14; i++) {
    now += String(panel.ram[i]) + ",";
  }
  bool setup = shown == "" || millis() - lastSetup >= 5000;
  if (now == shown && !setup) {
    return;
  }
  shown = now;
  if (setup) {
    lastSetup = millis();
    screen.begin(SSD1306_SWITCHCAPVCC, address, true, false);
    screen.setRotation(2);
    screen.setTextColor(SSD1306_WHITE);
  }

  screen.clearDisplay();
  screen.setTextSize(1);
  if (panel.seen) {
    drawPanel(panel);
  } else {
    // No made-up numbers here
    screen.setTextSize(2);
    screen.setCursor(0, 8);
    screen.print("No panel\nsignal");
    screen.setTextSize(1);
    if (!sauna.live) {
      screen.setCursor(62, 56);
      screen.print(" SIMULATED");
    }
  }
  screen.setCursor(0, 56);
  screen.print(wifi ? "WiFi OK" : "No WiFi");
  screen.display();
}

// Runs on core 0. Reading the panel's bus blocks core 1 for up to 3 ms at a time, and with the display on the
// same core its I2C transfers timed out and took the bus reading down with them.
void screenTask(void *) {
  setupScreen();
  while (true) {
    updateScreen(readBus());
    delay(20);
  }
}

void startScreen() {
  xTaskCreatePinnedToCore(screenTask, "screen", 8192, NULL, 1, NULL, 0);
}
