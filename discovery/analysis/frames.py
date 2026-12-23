"""Dump every STB b frame of a capture as "<ms> <bits> <hex bytes>", for the firmware's decoder test.

Usage: frames.py CAPTURE.kvdat STB_CHANNEL CLK_CHANNEL DIO_CHANNEL
"""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bisect
import kvdat

samples, rate, channels = kvdat.load(sys.argv[1])
stb = channels[int(sys.argv[2])]
clk = channels[int(sys.argv[3])]
dio = channels[int(sys.argv[4])]

# edges alternate, so rising edges are every other one
rises = clk[1][clk[0]::2]
falls = stb[1][1 - stb[0]::2]
for start in falls:
    i = bisect.bisect_right(stb[1], start)
    if i == len(stb[1]):
        break
    end = stb[1][i]
    data = []
    n = 0
    for r in rises[bisect.bisect_right(rises, start):bisect.bisect_left(rises, end)]:
        if n % 8 == 0:
            data.append(0)
        data[-1] |= kvdat.level_at(dio, r) << (n % 8)
        n += 1
    print("%.3f %d %s" % (start / rate * 1000, n, " ".join("%02X" % b for b in data)))
