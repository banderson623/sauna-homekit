#pragma once
#include <Arduino.h>
#include <driver/gpio.h>
#include "ButtonHold.h"
#include "PanelDecoder.h"

// Listens to the panel's bus (docs/protocol.md) on plain inputs with no pull-ups or pull-downs. It can also
// press buttons (pressButton, at the bottom), but only when PANEL_CONTROL is on. Otherwise nothing here
// ever writes to a pin.
//
// Read in software on purpose. The level converter's clock rises slowly, and the SPI slave hardware
// counted extra ticks on every edge (120 bits came in as ~200).
#ifndef BUS_STB_B
#define BUS_STB_A 4
#define BUS_STB_B 5
#define BUS_CLK 6
#define BUS_DIO 7
#endif

// Lets the Home app press the light, time and ON/OFF buttons. False = listen only
#ifndef PANEL_CONTROL
#define PANEL_CONTROL true
#endif

const uint32_t BUS_TIMEOUT_MS = 2000;      // the display is resent every ~103 ms
const uint32_t FRAME_CYCLES = 240 * 6000;  // 6 ms at 240 MHz; the longest frame is about 3

struct BusFrame {
  uint8_t data[16];
  int bits;
  int slot;  // 0 = STB_A low, 1 = STB_B low (display writes come on both)
  bool ours;     // a key read we answered
  int finished;  // the button, on the last read of a press that went out whole
};

// A button press on its way to the empty panel slot
volatile int txIdle = 5;                        // "no button" replies before and after it
const uint32_t REPLY_STALL_CYCLES = 240 * 500;  // clock stopped for 500 us (its longest pause is ~70)
volatile int txKey = 0;                         // 0 = not pressing, and DIO is only an input
volatile int txReads = 0;                       // how many key reads the button is held for
volatile int txCount = 0;
volatile uint32_t txStrobe = 0;                 // the empty slot's strobe
volatile uint32_t txAborts = 0;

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
  bool replying = false;
  uint32_t lastClock = start;
  while (esp_cpu_get_cycle_count() - start < FRAME_CYCLES) {
    uint32_t in = REG_READ(GPIO_IN_REG);
    if ((in & STBS) == STBS) {
      break;
    }
    // Let go of DIO at once if the other panel is addressed or the clock stops
    if (replying && ((in & STBS) != (STBS & ~txStrobe) || esp_cpu_get_cycle_count() - lastClock > REPLY_STALL_CYCLES)) {
      REG_WRITE(GPIO_OUT_W1TS_REG, 1 << BUS_DIO);
      replying = false;
      txAborts++;
      txKey = 0;
    }
    if (!(in & 1 << BUS_CLK)) {
      low++;
      if (low == 1) {
        lastClock = esp_cpu_get_cycle_count();
        if (txKey && f.bits == 8 && f.data[0] == 0x42 && (in & STBS) == (STBS & ~txStrobe)) {
          replying = true;
        }
        // Like the TM1628: put the next bit out as CLK falls. 0 pulls DIO low, 1 lets go
        if (replying && f.bits < 48) {
          bool held = txCount >= txIdle && txCount < txIdle + txReads;
          bool one = held && f.bits == txKey;  // key numbers are byte * 8 + bit, as in the frame
          REG_WRITE(one ? GPIO_OUT_W1TS_REG : GPIO_OUT_W1TC_REG, 1 << BUS_DIO);
        }
      }
    } else {
      // Two low samples in a row before a rise counts, so a slow edge isn't counted twice
      if (low >= 2 && f.bits < 128) {
        if (in & 1 << BUS_DIO) {
          f.data[f.bits / 8] |= 1 << (f.bits % 8);
        }
        f.bits++;
      }
      if (low) {
        lastClock = esp_cpu_get_cycle_count();
      }
      low = 0;
    }
    f.slot = in & 1 << BUS_STB_A ? 1 : 0;
  }
  if (replying) {
    REG_WRITE(GPIO_OUT_W1TS_REG, 1 << BUS_DIO);
    f.ours = true;
    if (++txCount >= txIdle * 2 + txReads) {
      f.finished = txKey;
      txKey = 0;
    }
  }
  if (!txKey) {
    REG_WRITE(GPIO_ENABLE_W1TC_REG, 1 << BUS_DIO);  // back to only an input
  }
  if (f.bits >= 48) {  // the shorter ones are commands we don't use
    xQueueSendFromISR(busFrames, &f, NULL);
  }
}

// How many key reads in a row nobody answered (all FF), per slot. Only an empty slot may be answered for.
volatile int emptyReads[2] = {};
volatile int answeredReads[2] = {};

void countEmpty(const BusFrame &f) {
  if (f.bits != 48 || f.data[0] != 0x42) {
    return;
  }
  bool empty = true;
  for (int i = 1; i < 6; i++) {
    empty = empty && f.data[i] == 0xFF;
  }
  emptyReads[f.slot] = empty ? emptyReads[f.slot] + 1 : 0;
  answeredReads[f.slot] = empty ? 0 : answeredReads[f.slot] + 1;
}

// A long press that's let go when the display gets near a number. Watched from busTask, because HomeSpan can keep
// loop() busy long enough to overshoot.
ButtonHold hold;
volatile bool holding = false;
int heldValue = BLANK;

void watchHold(const BusFrame &f) {
  if (!holding) {
    return;
  }
  int v = BLANK;
  if (f.bits == 120 && f.data[0] == 0xC0) {
    bool temp = txKey == KEY_TEMP_UP || txKey == KEY_TEMP_DOWN;
    v = temp ? tempIn(f.data + 1) : timerIn(f.data + 1);
  }
  if (!txKey || hold.done(v, millis())) {
    txReads = max(1, txCount - txIdle);
    holding = false;
  }
}

// Its own task, so HomeSpan being busy doesn't make us miss button presses
void busTask(void *) {
  BusFrame f;
  while (true) {
    xQueueReceive(busFrames, &f, portMAX_DELAY);
    xSemaphoreTake(busLock, portMAX_DELAY);
    watchHold(f);
    if (f.ours) {
      busPanel.held(txKey, millis());
      // Count our own press once, when it's done, instead of decoding it back off the bus
      if (f.finished) {
        busPanel.pressed(f.finished);
        busPanel.released(f.finished, txReads * 20.6);
      }
    } else {
      busPanel.frame(f.data, f.bits, millis(), f.slot);
      countEmpty(f);
    }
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

// True from the start of a press until half a second after it, when its result has been counted
bool pressBusy = false;
uint32_t pressGapMs = 500;

bool pressing() {
  return pressBusy;
}

// Presses a button by answering key reads as a second panel in the empty slot. The real panel keeps working,
// and its replies are never touched. SET and F/C are never pressed. Returns false if it won't.
bool isArrow(int key) {
  return key == KEY_TIME_UP || key == KEY_TIME_DOWN || key == KEY_TEMP_UP || key == KEY_TEMP_DOWN;
}

const int MAX_READS = 600;  // ~12 s

// quick: for presses in a row
bool pressButton(int key, int reads, bool quick = false) {
  bool allowed = key == KEY_EXTERIOR || key == KEY_INTERIOR || key == KEY_ON_OFF || isArrow(key);
  if (!PANEL_CONTROL || !allowed || reads < 1 || reads > MAX_READS || pressBusy) {
    return false;
  }
  PanelDecoder panel = readBus();
  // Exactly one slot must be empty and the other must have a panel in it, for the last second or so
  int slot = emptyReads[0] >= 50 && answeredReads[1] >= 50 ? 0 : emptyReads[1] >= 50 && answeredReads[0] >= 50 ? 1 : -1;
  if (slot < 0 || !panel.seen) {
    return false;
  }
  pressBusy = true;
  txStrobe = 1 << (slot ? BUS_STB_B : BUS_STB_A);
  txReads = reads;
  txCount = 0;
  // Open drain, let go: it can pull DIO low but never push it high
  gpio_set_level((gpio_num_t)BUS_DIO, 1);
  gpio_set_direction((gpio_num_t)BUS_DIO, GPIO_MODE_INPUT_OUTPUT_OD);
  gpio_set_pull_mode((gpio_num_t)BUS_DIO, GPIO_FLOATING);
  holding = false;
  txIdle = isArrow(key) || quick ? 2 : 5;
  pressGapMs = isArrow(key) ? 60 : quick ? 300 : 500;
  if (!isArrow(key)) {
    Serial.printf("Panel: pressing %s for %d reads\n", key == KEY_ON_OFF ? "ON/OFF" : key == KEY_EXTERIOR ? "exterior light" : "interior light", reads);
  }
  txKey = key;
  return true;
}

// Holds an arrow until the display is `stopShort` or so from `to`
bool holdButton(int key, int from, int to, int stopShort) {
  if (!isArrow(key) || !pressButton(key, MAX_READS)) {
    return false;
  }
  hold.start(from, to, stopShort, millis());
  holding = true;
  return true;
}

void releaseHold() {
  if (holding) {
    holding = false;
    txReads = max(1, txCount - txIdle);
  }
}

// Call every loop(). Drops a press that isn't picked up (bus gone quiet), so it can't go out later
void checkPress() {
  static uint32_t since = 0;
  static bool sending = false;
  if (sending != (txKey != 0)) {
    sending = !sending;
    since = millis();
    if (!sending && pressGapMs == 500) {
      Serial.printf("Panel: press done, answered %d key reads, %lu aborted so far\n", txCount, (unsigned long)txAborts);
    }
  }
  if (sending && millis() - since > 2500 + txReads * 25) {
    txKey = 0;
    gpio_set_direction((gpio_num_t)BUS_DIO, GPIO_MODE_INPUT);
    Serial.println("Panel: press timed out");
  }
  if (!sending && !txKey && pressBusy && millis() - since > pressGapMs) {
    pressBusy = false;
  }
}
