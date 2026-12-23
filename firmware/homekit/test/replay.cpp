// Replays real captures through PanelDecoder and checks the result. Not a PlatformIO test; run
// test/run.sh. Input: lines of "<ms> <bits> <hex bytes>" from discovery/analysis/frames.py.
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "../src/PanelDecoder.h"

std::string state(const PanelDecoder &p) {
  char s[160];
  snprintf(s, sizeof s, "leds %02X | temp %d%d%d timer %d%d | settled %.1fC %dmin | session %d ext %d int %d step %d",
           p.ram[0], p.tempAt(0), p.tempAt(1), p.tempAt(2), p.timerAt(0), p.timerAt(1),
           p.temp.value < 0 ? -1 : p.currentC(), p.timer.value, p.sessionOn, p.exteriorLight, p.interiorLight, p.interiorSteps);
  return s;
}

int main(int argc, char **argv) {
  FILE *f = fopen(argv[1], "r");
  PanelDecoder p;
  std::string last;
  char line[200];
  while (fgets(line, sizeof line, f)) {
    char *at = line;
    double ms = strtod(at, &at);
    int bits = strtol(at, &at, 10);
    uint8_t data[16] = {};
    for (int i = 0; i < (bits + 7) / 8 && i < 16; i++) {
      data[i] = strtol(at, &at, 16);
    }
    p.frame(data, bits, (uint32_t)ms);
    std::string s = state(p);
    if (s != last) {
      printf("%8.3f s  %s\n", ms / 1000, s.c_str());
      last = s;
    }
  }
}
