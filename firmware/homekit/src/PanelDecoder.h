#pragma once
#include <stdint.h>
#include <string.h>

// Turns STB b frames (docs/protocol.md) into what the panel shows and what that says about the
// sauna. No Arduino code in here, so test/replay.cpp can run real captures through it.

const int BLANK = -1;
const int UNKNOWN = -2;

// Display RAM 0
const uint8_t LED_F = 0x40;
const uint8_t LED_C = 0x20;
const uint8_t LED_POWER = 0x10;
const uint8_t LED_PROGRAM = 0x08;
const uint8_t LED_HEATING = 0x04;

// Key reply, as byte (1-5) * 8 + bit
// The lights are the other way round from the first key map: seen on the real sauna 12/22/26
const int KEY_EXTERIOR = 2 * 8 + 3;
const int KEY_INTERIOR = 3 * 8 + 0;
const int KEY_ON_OFF = 4 * 8 + 0;
const int KEY_TIME_DOWN = 1 * 8 + 0;
const int KEY_TIME_UP = 1 * 8 + 3;
const int KEY_TEMP_DOWN = 2 * 8 + 0;
const int KEY_TEMP_UP = 5 * 8 + 0;

const uint32_t SETTLE_MS = 1500;      // the panel blinks ~0.5 s on and off while a value is being set
const uint32_t SETTING_MS = 6500;     // how long the target can stay on the temperature digits after a Temp press
const uint32_t LONG_PRESS_MS = 1000;  // the interior button held this long means off. A guess, to confirm

inline int tempDigit(uint8_t b) {
  switch (b) {
    case 0x00: return BLANK;
    case 0x7E: return 0;
    case 0x12: return 1;
    case 0x5D: return 2;
    case 0x57: return 3;
    case 0x33: return 4;
    case 0x67: return 5;
    case 0x6F: return 6;
    case 0x52: return 7;
    case 0x7F: return 8;
    case 0x77: return 9;
  }
  return UNKNOWN;
}

// Two pairs of timer segments (a/c and d/f) aren't told apart yet, so some digits have several
// possible bytes. None of them clash.
inline int timerDigit(uint8_t b) {
  switch (b) {
    case 0x00: return BLANK;
    case 0x3F: return 0;
    case 0x0C: case 0x18: return 1;
    case 0x4F: case 0x5B: case 0x6E: case 0x7A: return 2;
    case 0x5D: case 0x7C: return 3;
    case 0x4D: case 0x59: case 0x6C: case 0x78: return 4;
    case 0x75: return 5;
    case 0x77: return 6;
    case 0x1C: return 7;
    case 0x7F: return 8;
    case 0x7D: return 9;
  }
  return UNKNOWN;
}

inline int twoDigits(int tens, int ones) {
  return ones < 0 || tens == UNKNOWN ? BLANK : (tens > 0 ? tens * 10 : 0) + ones;
}

// The numbers in a display frame's 14 bytes, or BLANK. The hundreds digit's wiring is unknown, but it can only be a 1
inline int tempIn(const uint8_t *ram) {
  int t = twoDigits(tempDigit(ram[4]), tempDigit(ram[6]));
  return t >= 0 && ram[2] ? t + 100 : t;
}

inline int timerIn(const uint8_t *ram) {
  return twoDigits(timerDigit(ram[8]), timerDigit(ram[10]));
}

// A number that only counts once it has stopped changing (and blinking)
struct Settled {
  int candidate = BLANK;
  uint32_t since = 0;
  int value = BLANK;

  void see(int v, uint32_t ms) {
    if (v != candidate) {
      candidate = v;
      since = ms;
    }
    if (v >= 0 && ms - since >= SETTLE_MS) {
      value = v;
    }
  }
};

struct PanelDecoder {
  // What the panel shows right now, blinking included
  uint8_t ram[14] = {};
  bool seen = false;
  uint32_t lastMs = 0;

  // What that means
  Settled temp;                // whole degrees * 2, +1 if °F
  Settled timer;               // minutes
  bool sessionOn = false;
  bool exteriorLight = false;  // the lights aren't on the display: counted from button presses,
  bool interiorLight = false;  // assuming they start off
  int interiorSteps = 0;

  uint32_t settingUntil = 0;   // the temperature digits may be the target until then

  uint8_t lastRam[14] = {};
  // Per panel slot, because their replies alternate
  int lastKey[2] = {};
  int key[2] = {};
  uint32_t keyMs[2] = {};

  bool led(uint8_t mask) const {
    return ram[0] & mask;
  }

  // Hundreds, tens, ones. The hundreds digit's wiring is unknown, but it can only be a 1.
  int tempAt(int i) const {
    if (i == 0) {
      return ram[2] ? 1 : BLANK;
    }
    return tempDigit(ram[2 + i * 2]);
  }

  int timerAt(int i) const {
    return timerDigit(ram[8 + i * 2]);
  }

  float currentC() const {
    int degrees = temp.value / 2;
    return temp.value % 2 ? (degrees - 32) / 1.8 : degrees;
  }

  // The signal is gone (sauna unplugged, loose cable): nothing we knew still holds
  void lost() {
    *this = PanelDecoder();
  }

  // slot: which strobe the frame came on, 0 or 1. Doesn't matter for display writes
  void frame(const uint8_t *data, int bits, uint32_t ms, int slot = 0) {
    if (bits == 120 && data[0] == 0xC0) {
      display(data + 1, ms);
    } else if (bits == 48 && data[0] == 0x42) {
      keys(data + 1, ms, slot);
    }
  }

  void display(const uint8_t *data, uint32_t ms) {
    // Believe it once it comes twice in a row. It's resent every ~103 ms anyway
    bool same = memcmp(data, lastRam, 14) == 0;
    memcpy(lastRam, data, 14);
    if (!same) {
      return;
    }
    // Only a rising edge starts a session: HEATING stays lit for a moment after ON/OFF turns it
    // off, and goes out mid-session whenever the sauna sits at its target
    if ((data[0] & LED_HEATING) && !led(LED_HEATING)) {
      sessionOn = true;
    }
    // POWER goes dark when the sauna is fully off. The lights only work while it's on
    if (led(LED_POWER) && !(data[0] & LED_POWER)) {
      exteriorLight = interiorLight = sessionOn = false;
    }
    memcpy(ram, data, 14);
    seen = true;
    lastMs = ms;

    // In SET mode the digits are the delayed start's hours and minutes
    bool program = led(LED_PROGRAM);
    int t = program || settingTemp(ms) ? BLANK : tempIn(ram);
    temp.see(t < 0 ? BLANK : t * 2 + (led(LED_F) ? 1 : 0), ms);
    timer.see(program ? BLANK : timerIn(ram), ms);
    if (timer.value == 0) {
      sessionOn = false;
    }
  }

  bool settingTemp(uint32_t ms) const {
    return settingUntil && (int32_t)(settingUntil - ms) > 0;
  }

  // Call while a button is down, whoever is pressing it
  void held(int k, uint32_t ms) {
    if (k == KEY_TEMP_UP || k == KEY_TEMP_DOWN) {
      settingUntil = ms + SETTING_MS;
    }
  }

  void keys(const uint8_t *data, uint32_t ms, int slot) {
    int k = 0;
    for (int i = 0; i < 5; i++) {
      for (int bit = 0; bit < 8; bit++) {
        if (data[i] & (1 << bit)) {
          if (k || (bit != 0 && bit != 3)) {
            return;  // two keys, or a bit no button uses: noise
          }
          k = (i + 1) * 8 + bit;
        }
      }
    }
    held(k, ms);
    bool same = k == lastKey[slot];
    lastKey[slot] = k;
    if (!same || k == key[slot]) {
      return;
    }
    if (key[slot]) {
      released(key[slot], ms - keyMs[slot]);
    }
    if (k) {
      pressed(k);
    }
    key[slot] = k;
    keyMs[slot] = ms;
  }

  void pressed(int k) {
    if (k == KEY_ON_OFF && sessionOn) {
      sessionOn = false;
    }
    if (k == KEY_EXTERIOR && led(LED_POWER)) {
      exteriorLight = !exteriorLight;
    }
  }

  // The interior button steps through colors, and a long press turns it off
  void released(int k, uint32_t heldMs) {
    if (k != KEY_INTERIOR || !led(LED_POWER)) {
      return;
    }
    if (heldMs >= LONG_PRESS_MS) {
      interiorLight = false;
    } else if (interiorLight) {
      interiorSteps++;
    } else {
      interiorLight = true;
      interiorSteps = 0;  // it always comes on white
    }
  }
};
