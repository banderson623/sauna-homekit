"""Read KingstVIS .kvdat captures (Kingst LA1010) and summarize them.

The format isn't documented; this is what we worked out from our own captures (KingstVIS 3.6.6):

    <?xml ...><settings>...</settings>\\n   XML settings (threshold, device)
    "kvdat\\0"
    2 bytes ?, u40 total samples at +2, u40 sample rate (Hz) at +10, ...   (we only read those two)
    then one block per channel:
        "##D\\0"
        u8  channel number
        u8  initial level (0 or 1)
        u16 ?
        u32 edge count (includes a final entry equal to the total sample count)
        u32 ?
        count x u40 little-endian sample index of each edge

Might fall down on other KingstVIS versions, other devices, or captures with a trigger.

Usage:
    python3 discovery/analysis/kvdat.py CAPTURE.kvdat                 summary per channel
    python3 discovery/analysis/kvdat.py CAPTURE.kvdat START_US END_US  ASCII waveform
"""
import bisect
import collections
import struct
import sys


def u40(data, offset):
    return int.from_bytes(data[offset:offset + 5], "little")


def load(path):
    data = open(path, "rb").read()
    start = data.index(b"kvdat\x00") + 6
    samples = u40(data, start + 2)
    rate = u40(data, start + 10)
    channels = {}
    pos = start
    while True:
        block = data.find(b"##D\x00", pos)
        if block < 0:
            break
        channel, initial, _, count, _ = struct.unpack_from("<BBHII", data, block + 4)
        edges = []
        for k in range(count):
            edges.append(u40(data, block + 16 + k * 5))
        # the last entry is the end of the capture, not a real edge
        if edges and edges[-1] >= samples:
            edges.pop()
        channels[channel] = (initial, edges)
        pos = block + 4
    return samples, rate, channels


def level_at(channel, t):
    initial, edges = channel
    return initial ^ (bisect.bisect_right(edges, t) & 1)


def bursts(edges, gap):
    """Group edges separated by less than `gap` samples. Returns (start, end, edge count) tuples."""
    groups = []
    if not edges:
        return groups
    start = edges[0]
    last = edges[0]
    n = 1
    for e in edges[1:]:
        if e - last > gap:
            groups.append((start, last, n))
            start = e
            n = 0
        last = e
        n += 1
    groups.append((start, last, n))
    return groups


def summary(path):
    samples, rate, channels = load(path)
    us = 1_000_000 / rate
    print(f"{path}: {samples} samples at {rate / 1e6:g} MHz = {samples / rate * 1000:.1f} ms")
    for number in sorted(channels):
        initial, edges = channels[number]
        if not edges:
            print(f"ch{number}: flat {'high' if initial else 'low'}")
            continue
        widths = {0: collections.Counter(), 1: collections.Counter()}
        level = initial
        prev = 0
        for e in edges:
            widths[level][e - prev] += 1
            level ^= 1
            prev = e
        widths[level][samples - prev] += 1
        high = 0
        for width, count in widths[1].items():
            high += width * count
        groups = bursts(edges, int(rate / 1000))  # 1 ms of quiet splits bursts
        period = ""
        if len(groups) > 2:
            period = f", burst every {(groups[-1][0] - groups[1][0]) / (len(groups) - 2) * us / 1000:.1f} ms"
        glitches = widths[0][1] + widths[1][1]
        print(f"ch{number}: starts {'high' if initial else 'low'}, {len(edges)} edges, high {high / samples:.0%} of the time, "
              f"{len(groups)} bursts{period}, {glitches} one-sample glitches")
        print(f"   common high widths (us): {fmt(widths[1], us)}")
        print(f"   common low widths  (us): {fmt(widths[0], us)}")


def fmt(counter, us):
    parts = []
    for width, count in counter.most_common(6):
        parts.append(f"{width * us:g}x{count}")
    return ", ".join(parts)


def waveform(path, start_us, end_us, columns=120):
    samples, rate, channels = load(path)
    t0 = int(start_us * rate / 1_000_000)
    t1 = int(end_us * rate / 1_000_000)
    step = max(1, (t1 - t0) // columns)
    print(f"{start_us}-{end_us} us, {step * 1_000_000 / rate:g} us per column, * = several edges in one column")
    for number in sorted(channels):
        initial, edges = channels[number]
        line = ""
        for t in range(t0, t1, step):
            inside = bisect.bisect_right(edges, t + step) - bisect.bisect_right(edges, t)
            if inside > 1:
                line += "*"
            elif level_at(channels[number], t + step - 1):
                line += "‾"
            else:
                line += "_"
        print(f"ch{number:<2} {line}")


if __name__ == "__main__":
    if len(sys.argv) == 4:
        waveform(sys.argv[1], float(sys.argv[2]), float(sys.argv[3]))
    else:
        summary(sys.argv[1])
