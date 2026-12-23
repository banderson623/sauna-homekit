#pragma once
#include <stdint.h>

// Decides when to let go of a held Time or Temp button. The panel counts faster the longer it's held, so this
// predicts where the count is now from how fast it was going. It lets go early; taps do the rest.
struct ButtonHold {
  int goal = 0;
  int margin = 0;
  int last = -1;
  float rate = 0;  // steps per ms
  uint32_t lastMs = 0;

  void start(int from, int to, int stopShort, uint32_t ms) {
    goal = to;
    margin = stopShort;
    last = from;
    lastMs = ms;
    rate = 0;
  }

  // v: the number on the display, or negative if it can't be read. True = let go
  bool done(int v, uint32_t ms) {
    int left = goal > last ? goal - last : last - goal;
    if (v >= 0 && v != last) {
      int now = goal > v ? goal - v : v - goal;
      if (now >= left) {
        return true;  // passed it, or wrapped around
      }
      float r = (float)(left - now) / (ms - lastMs > 0 ? ms - lastMs : 1);
      rate = r > rate * 0.7f ? r : rate * 0.7f;
      last = v;
      lastMs = ms;
      left = now;
    }
    if (ms - lastMs > 1500) {
      return true;  // it isn't counting
    }
    return left - rate * (ms - lastMs + 300) <= margin;
  }
};
