"""Decode TM1628 bus frames (STB/CLK/DIO) from a KingstVIS .kvdat: DIO sampled on CLK rising edges, LSB first."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kvdat
samples, rate, chans = kvdat.load(sys.argv[1])
# usage: tm1628.py FILE STB_A STB_B CLK DIO [MAX_FRAMES]
STB = {"a": int(sys.argv[2]), "b": int(sys.argv[3])}
CLK, DIO = int(sys.argv[4]), int(sys.argv[5])
us = 1e6 / rate

def windows(ch):
    init, edges = chans[ch]
    out = []
    level = init
    prev = 0
    for e in edges:
        if level == 0:
            out.append((prev, e))
        level ^= 1
        prev = e
    return out

clk_init, clk_edges = chans[CLK]
rises = []
level = clk_init
for e in clk_edges:
    level ^= 1
    if level == 1:
        rises.append(e)

frames = []
for name, ch in STB.items():
    for s, e in windows(ch):
        bits = []
        for r in rises:
            if s < r < e:
                bits.append(kvdat.level_at(chans[DIO], r))
        data = []
        for i in range(0, len(bits) - 7, 8):
            b = 0
            for j in range(8):
                b |= bits[i + j] << j
            data.append(b)
        frames.append((s, name, len(bits), data))
frames.sort()
for s, name, n, data in frames[:int(sys.argv[6]) if len(sys.argv) > 6 else 60]:
    print("%9.1f us  STB %s  %3d bits  %s" % (s * us, name, n, " ".join("%02X" % b for b in data)))
