#pragma once
#include <Arduino.h>
#include "PanelDecoder.h"

// Listens to the panel's bus (docs/protocol.md). Listen only (docs/safety.md #4): all four pins are
// plain inputs with no pull-ups or pull-downs, and nothing here ever writes to them.
//
// Read in software on purpose. The level converter's clock rises slowly, and the SPI slave hardware
// counted extra ticks on every edge (120 bits came in as ~200).
#ifndef BUS_STB_B
#define BUS_STB_A 4
#define BUS_STB_B 5
#define BUS_CLK 6
#define BUS_DIO 7
#endif

const uint32_t BUS_TIMEOUT_MS = 2000;      // the display is resent every ~103 ms
const uint32_t FRAME_CYCLES = 240 * 6000;  // 6 ms at 240 MHz; the longest frame is about 3

struct BusFrame {
  uint8_t data[16];
  int bits;
};

PanelDecoder busPanel;
SemaphoreHandle_t busLock = xSemaphoreCreateMutex();
QueueHandle_t busFrames = xQueueCreate(16, sizeof(BusFrame));

// Runs when either STB goes low and stays until it's high again, sampling DIO as CLK rises.
// It listens to both, so it doesn't matter which one is the real panel: display writes go to both,
// and the empty slot's key replies are all FF, which PanelDecoder ignores.
void IRAM_ATTR readFrame() {
  const uint32_t STBS = 1 << BUS_STB_A | 1 << BUS_STB_B;
  BusFrame f = {};
  uint32_t start = esp_cpu_get_cycle_count();
  int low = 0;
  while (esp_cpu_get_cycle_count() - start < FRAME_CYCLES) {
    uint32_t in = REG_READ(GPIO_IN_REG);
    if ((in & STBS) == STBS) {
      break;
    }
    if (!(in & 1 << BUS_CLK)) {
      low++;
    } else {
      // Two low samples in a row before a rise counts, so a slow edge isn't counted twice
      if (low >= 2 && f.bits < 128) {
        if (in & 1 << BUS_DIO) {
          f.data[f.bits / 8] |= 1 << (f.bits % 8);
        }
        f.bits++;
      }
      low = 0;
    }
  }
  if (f.bits >= 48) {  // the shorter ones are commands we don't use
    xQueueSendFromISR(busFrames, &f, NULL);
  }
}

// Its own task, so HomeSpan being busy doesn't make us miss button presses
void busTask(void *) {
  BusFrame f;
  while (true) {
    xQueueReceive(busFrames, &f, portMAX_DELAY);
    xSemaphoreTake(busLock, portMAX_DELAY);
    busPanel.frame(f.data, f.bits, millis());
    xSemaphoreGive(busLock);
  }
}

void setupBus() {
  for (int pin : {BUS_STB_A, BUS_STB_B, BUS_CLK, BUS_DIO}) {
    pinMode(pin, INPUT);
  }
  xTaskCreatePinnedToCore(busTask, "bus", 4096, NULL, 5, NULL, 0);
  attachInterrupt(BUS_STB_A, readFrame, FALLING);
  attachInterrupt(BUS_STB_B, readFrame, FALLING);
}

// A copy of the panel as last heard. `seen` is false when there's no signal.
PanelDecoder readBus() {
  xSemaphoreTake(busLock, portMAX_DELAY);
  if (busPanel.seen && millis() - busPanel.lastMs > BUS_TIMEOUT_MS) {
    busPanel.lost();
  }
  PanelDecoder p = busPanel;
  xSemaphoreGive(busLock);
  return p;
}
