"""Draw schematic.svg and breadboard.svg, and check that the breadboard holes make the schematic's nets.

Run: python3 draw.py   (then rsvg-convert -z 2 X.svg -o X.png)
"""
COLOR = {"GND": "#222222", "5V": "#d62828", "3V3": "#f77f00", "STB_A": "#1d6fd1",
         "STB_B": "#8e44ad", "CLK": "#b8860b", "DIO": "#2a9d4a",
         "SCL": "#d6336c", "SDA": "#0b8fa8"}

# ---------- what plugs in where. Holes are column+row ("a45") or rails: T+ T- (top), B+ B- (bottom) ----------
SAUNA = [("1 GND", "f3"), ("2 5V", "f4"), ("3 STB a", "f5"), ("4 STB b", "f6"), ("5 CLK", "f7"), ("6 DIO", "f8")]
CONV_HV = ["HV1", "HV2", "HV", "GND", "HV3", "HV4"]
CONV_LV = ["LV1", "LV2", "LV", "GND", "LV3", "LV4"]
CONV_ROW = 18
ESP_ROW = 42
ESP_J1 = "3V3 3V3 RST 4 5 6 7 15 16 17 18 8 3 46 9 10 11 12 13 14 5V G".split()
ESP_J3 = "G TX RX 1 2 42 41 40 39 38 37 36 35 0 45 48 47 21 20 19 G G".split()

# label, net, from, to, lane (0 = straight; higher = further from the holes)
WIRES = [
    ("W1", "GND", "j3", "T-3", 0), ("W2", "5V", "j2", "T+2", 0),
    ("W3", "GND", "T-1", "B-1", 0), ("W4", "5V", "T+11", "B+11", 0),
    ("W5", "STB_A", "j5", "j23", 4), ("W6", "STB_B", "j6", "j22", 3),
    ("W7", "CLK", "j7", "j19", 2), ("W8", "DIO", "j8", "j18", 1),
    ("W9", "5V", "j20", "T+20", 0), ("W10", "GND", "j21", "T-21", 0),
    ("W11", "3V3", "a20", "a42", 5), ("W12", "GND", "a21", "B-21", 0),
    ("W13", "DIO", "a28", "a48", 4), ("W14", "CLK", "a29", "a47", 3),
    ("W15", "STB_B", "a30", "a46", 2), ("W16", "STB_A", "a31", "a45", 1),
    ("W17", "GND", "a63", "B-63", 0), ("J1", "5V", "a62", "B+62", 0),
]
RESISTORS = [("R1", "DIO", "d18", "e28"), ("R2", "CLK", "c19", "d29"),
             ("R3", "STB_B", "b22", "c30"), ("R4", "STB_A", "a23", "b31")]
# display: turned around so its pins sit in column j and its body hangs over the unused end of the top rails
OLED = [("SDA", "j28"), ("SCL", "j29"), ("VCC", "j30"), ("GND", "j31")]
# label, net, from, to, row where the wire turns, how far below row a it runs (negative = above row j,
# None = goes up to the rail)
OLED_WIRES = [("D1", "GND", "i31", "T-36", 36, None), ("D2", "3V3", "h30", "a43", 37, 22),
              ("D3", "SCL", "g29", "j46", 38, -58), ("D4", "SDA", "f28", "j45", 35, -32)]
FUSE = ("g4", "g2")
CAP = ("B+55", "B-55")


# ---------- connectivity check ----------
def strip(hole):
    if hole[0] in "TB":
        return hole[:2]
    return ("L" if hole[0] in "abcde" else "R") + hole[1:]


def check():
    parent = {}

    def find(x):
        parent.setdefault(x, x)
        while parent[x] != x:
            x = parent[x]
        return x

    for w in WIRES + OLED_WIRES:
        name, net, a, b = w[:4]
        parent[find(strip(a))] = find(strip(b))
    for name, net, a, b in RESISTORS:   # series parts count as connections here
        parent[find(strip(a))] = find(strip(b))
    parent[find(strip(FUSE[0]))] = find(strip(FUSE[1]))

    pins = {}
    for name, hole in SAUNA:
        pins["sauna " + name] = strip(hole)
    for i in range(6):
        pins["conv " + CONV_HV[i] + (" (hv)" if i == 3 else "")] = "R%d" % (CONV_ROW + i)
        pins["conv " + CONV_LV[i] + (" (lv)" if i == 3 else "")] = "L%d" % (CONV_ROW + i)
    for i in range(22):
        pins["esp J1-%d %s" % (i + 1, ESP_J1[i])] = "L%d" % (ESP_ROW + i)
        pins["esp J3-%d %s" % (i + 1, ESP_J3[i])] = "R%d" % (ESP_ROW + i)
    for name, hole in OLED:
        pins["oled " + name] = strip(hole)
    pins["C1 +"], pins["C1 -"] = strip(CAP[0]), strip(CAP[1])

    want = [
        {"sauna 1 GND", "conv GND (hv)", "conv GND (lv)", "esp J1-22 G", "C1 -", "oled GND"},
        {"sauna 2 5V", "conv HV", "esp J1-21 5V", "C1 +"},
        {"conv LV", "esp J1-1 3V3"}, {"esp J1-2 3V3", "oled VCC"},
        {"esp J3-5 2", "oled SCL"}, {"esp J3-4 1", "oled SDA"},
        {"sauna 3 STB a", "conv HV4"}, {"conv LV4", "esp J1-4 4"},
        {"sauna 4 STB b", "conv HV3"}, {"conv LV3", "esp J1-5 5"},
        {"sauna 5 CLK", "conv HV2"}, {"conv LV2", "esp J1-6 6"},
        {"sauna 6 DIO", "conv HV1"}, {"conv LV1", "esp J1-7 7"},
    ]
    groups = {}
    for pin, s in pins.items():
        groups.setdefault(find(s), set()).add(pin)
    got = []
    for g in groups.values():
        if len(g) > 1:
            got.append(g)
    for w in want:
        assert w in got, "missing net %s" % w
    assert len(got) == len(want), "extra connections: %s" % got

    used = {}
    ends = [FUSE[0], FUSE[1], CAP[0], CAP[1]]
    for name, hole in SAUNA + OLED:
        ends.append(hole)
    for w in WIRES + OLED_WIRES + RESISTORS:
        ends += [w[2], w[3]]
    for i in range(6):
        ends += ["e%d" % (CONV_ROW + i), "g%d" % (CONV_ROW + i)]
    for h in ends:
        assert h not in used, "two leads in hole " + h
        used[h] = 1
    print("OK: %d nets match, no hole used twice" % len(want))


# ---------- svg helpers ----------
out = []


def add(s):
    out.append(s)


def text(x, y, s, size=14, color="#222", anchor="middle", weight="normal", rot=None):
    r = ' transform="rotate(%d %.1f %.1f)"' % (rot, x, y) if rot is not None else ""
    add('<text x="%.1f" y="%.1f" font-size="%s" fill="%s" text-anchor="%s" font-weight="%s"%s>%s</text>'
        % (x, y, size, color, anchor, weight, r, s))


def rect(x, y, w, h, fill, stroke="none", rx=4, sw=1.5, extra=""):
    add('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="%s" stroke="%s" rx="%s" stroke-width="%s" %s/>'
        % (x, y, w, h, fill, stroke, rx, sw, extra))


def path(points, color, width=5, halo=True, dash=""):
    d = "M" + " L".join(map(lambda p: "%.1f %.1f" % p, points))
    style = 'fill="none" stroke-linejoin="round" stroke-linecap="round"'
    if halo:
        add('<path d="%s" stroke="#fff" stroke-width="%s" %s/>' % (d, width + 4, style))
    add('<path d="%s" stroke="%s" stroke-width="%s" %s %s/>' % (d, color, width, style, dash))


def dot(x, y, color, r=5):
    add('<circle cx="%.1f" cy="%.1f" r="%s" fill="%s"/>' % (x, y, r, color))


def save(name, w, h):
    head = ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" width="%d" height="%d" '
            'font-family="Helvetica, Arial, sans-serif"><rect width="100%%" height="100%%" fill="#fff"/>' % (w, h, w, h))
    with open(name, "w") as f:
        f.write(head + "\n".join(out) + "</svg>\n")
    out.clear()


# ---------- breadboard ----------
P = 23
X0 = 60
Y = {"T-": 160, "T+": 183}
for i, c in enumerate("jihgf"):
    Y[c] = 305 + i * P
for i, c in enumerate("edcba"):
    Y[c] = 305 + 4 * P + 3 * P + i * P
Y["B+"] = Y["a"] + 192
Y["B-"] = Y["B+"] + P


def xy(hole):
    if hole[0] in "TB":
        return X0 + int(hole[2:]) * P, Y[hole[:2]]
    return X0 + int(hole[1:]) * P, Y[hole[0]]


def breadboard():
    text(40, 42, "Breadboard layout", 26, anchor="start", weight="bold")
    text(40, 68, "Holes match a full-size (63-row) breadboard. The gaps beside the rails are drawn wider than real so the wires are visible.",
         15, "#555", "start")
    rect(X0 - 14, 134, 64 * P + 28, Y["B-"] + 30 - 134, "#f4f1ea", "#c9c3b4", 10)
    rect(X0 - 4, Y["f"] + P * 1.05, 64 * P + 8, P * 0.9, "#e2ddd0", rx=2)
    for r, col in (("T-", "#222"), ("T+", "#d62828"), ("B+", "#d62828"), ("B-", "#222")):
        off = -13 if r in ("T-", "B+") else 13
        add('<line x1="%d" x2="%d" y1="%d" y2="%d" stroke="%s" stroke-width="1.5" opacity=".6"/>'
            % (X0 + P * .6, X0 + P * 63.4, Y[r] + off, Y[r] + off, col))
        text(X0 - 26, Y[r] + 6, "GND" if r[1] == "-" else "5V", 14, col, weight="bold")
        text(X0 + 64 * P + 32, Y[r] + 6, "GND" if r[1] == "-" else "5V", 14, col, weight="bold")
    for n in range(1, 64):
        for k in Y:
            add('<rect x="%.1f" y="%.1f" width="7" height="7" rx="1.5" fill="#b9b3a4"/>' % (X0 + n * P - 3.5, Y[k] - 3.5))
        if n == 1 or n % 5 == 0:
            text(X0 + n * P, 128, n, 12, "#666")
            text(X0 + n * P, Y["B-"] + 45, n, 12, "#666")
    for c in "abcdefghij":
        text(X0 + 4, Y[c] + 4, c, 12, "#777")
        text(X0 + 64 * P - 4, Y[c] + 4, c, 12, "#777")

    # ESP32 board: J1 in column b, J3 in column i
    x1, x2 = X0 + ESP_ROW * P, X0 + (ESP_ROW + 21) * P
    top, bot = Y["i"], Y["b"]
    rect(x1 - 52, top - 13, x2 - x1 + 72, bot - top + 26, "#1f2a33", "#000", 6)
    rect(x1 - 46, top + 32, 150, bot - top - 64, "#c4c9cd", "#888", 3)
    rect(x1 - 46, top + 32, 34, bot - top - 64, "#3a3a3a", "#888", 3)
    text(x1 - 29, (top + bot) / 2, "antenna", 12, "#ddd", rot=-90)
    text(x1 + 46, (top + bot) / 2 - 2, "ESP32-S3", 16, "#333", weight="bold")
    text(x1 + 46, (top + bot) / 2 + 17, "N8R8", 13, "#333")
    text(x1 + 260, (top + bot) / 2 + 5, "ESP32-S3 dev board", 18, "#fff", weight="bold")
    rect(x2 - 34, top + 38, 64, 36, "#d5d8da", "#777", 6)
    rect(x2 - 34, bot - 74, 64, 36, "#d5d8da", "#777", 6)
    text(x2 - 2, top + 61, "USB", 13)
    text(x2 - 2, bot - 51, "USB", 13)
    for i in range(22):
        x = X0 + (ESP_ROW + i) * P
        for y in (top, bot):
            dot(x, y, "#e9c46a", 5)
        hot = i in (0, 1, 3, 4, 5, 6, 20, 21)
        text(x, bot - 11, ESP_J1[i], 11.5 if hot else 10, "#ffe08a" if hot else "#93a1ab", weight="bold" if hot else "normal")
        hot = i in (3, 4)
        text(x, top + 20, ESP_J3[i], 11.5 if hot else 10, "#ffe08a" if hot else "#93a1ab", weight="bold" if hot else "normal")

    # converter: HV pins in column g, LV pins in column e
    x1, x2 = X0 + CONV_ROW * P, X0 + (CONV_ROW + 5) * P
    rect(x1 - 13, Y["g"] - 12, x2 - x1 + 26, Y["e"] - Y["g"] + 24, "#b3202a", "#701018", 4)
    text((x1 + x2) / 2, (Y["g"] + Y["e"]) / 2 + 5, "level converter", 14, "#fff", weight="bold")
    for i in range(6):
        x = x1 + i * P
        dot(x, Y["g"], "#e9c46a")
        dot(x, Y["e"], "#e9c46a")
        text(x, Y["g"] + 18, CONV_HV[i], 9.5, "#fff", weight="bold")
        text(x, Y["e"] - 10, CONV_LV[i], 9.5, "#fff", weight="bold")

    # sauna header, in column f, cable leaving over the channel
    xa, xb = xy("f3")[0], xy("f8")[0]
    ribbon = Y["B-"] + 95
    for i in range(6):
        x = xa + i * P
        add('<line x1="%.1f" x2="%.1f" y1="%.1f" y2="%.1f" stroke="#a9a6bb" stroke-width="13"/>' % (x, x, Y["f"], ribbon))
        add('<line x1="%.1f" x2="%.1f" y1="%.1f" y2="%.1f" stroke="#d9d7e6" stroke-width="9"/>' % (x, x, Y["f"], ribbon))
    rect(xa - 14, Y["f"] - 11, xb - xa + 28, 64, "#fbfbf7", "#999", 3)
    for i, key in enumerate(["GND", "5V", "STB_A", "STB_B", "CLK", "DIO"]):
        x = xa + i * P
        dot(x, Y["f"], "#888", 4)
        text(x, Y["f"] + 22, i + 1, 15, COLOR[key], weight="bold")
        text(x + 4, Y["f"] + 48, ["GND", "5V", "STBa", "STBb", "CLK", "DIO"][i], 9.5, COLOR[key], weight="bold", rot=-55)
    text(xb + 26, ribbon - 20, "gray spare cable to the ceiling box (pin 1 on the left)", 16, "#555", "start", "bold")

    # parts
    (fx1, fy), (fx2, _) = xy(FUSE[0]), xy(FUSE[1])
    path([(fx2, fy), (fx1, fy)], "#888", 3, False)
    rect(fx2 + 7, fy - 9, fx1 - fx2 - 14, 18, "#f2b632", "#9a6b00", 8)
    text((fx1 + fx2) / 2, fy + 5, "F1", 12, weight="bold")
    for name, net, a, b in RESISTORS:
        (ax, ay), (bx, by) = xy(a), xy(b)
        path([(ax, ay), (bx, by)], "#777", 2.5, False)
        mx, my = (ax + bx) / 2 + 46, ay + (by - ay) * ((ax + bx) / 2 + 46 - ax) / (bx - ax)
        rect(mx - 27, my - 8, 54, 16, "#e8d3a8", "#8a6d3b", 6)
        text(mx, my + 5, name, 12, weight="bold")
        dot(ax, ay, "#777", 3.5)
        dot(bx, by, "#777", 3.5)
    (cx, cy), (_, cy2) = xy(CAP[0]), xy(CAP[1])
    path([(cx, cy), (cx, cy2 + 40)], "#777", 2.5, False)
    dot(cx, cy, "#777", 4)
    dot(cx, cy2, "#777", 4)
    add('<circle cx="%.1f" cy="%.1f" r="25" fill="#27408b" stroke="#111"/>' % (cx, cy2 + 48))
    text(cx, cy2 + 53, "C1", 14, "#fff", weight="bold")
    text(cx + 34, cy2 + 66, "470 µF, 10 V or more", 14, "#333", "start")
    text(cx + 34, cy2 + 84, "+ leg in 5V, striped leg in GND", 13, "#333", "start")

    for name, net, a, b, lane in WIRES:
        (ax, ay), (bx, by) = xy(a), xy(b)
        col = COLOR[net]
        if lane:
            y = ay - 21 - lane * 18 if a[0] == "j" else ay + 21 + lane * 19
            pts = [(ax, ay), (ax, y), (bx, y), (bx, by)]
            lx, ly = (ax + bx) / 2, y
        else:
            pts = [(ax, ay), (bx, by)]
            lx, ly = ax, (ay + by) / 2 + (6 if a[0] != "T" else 0)
        ly += {"W4": 0, "W9": 24, "W10": -34, "W17": 38, "W1": -20, "W2": 8}.get(name, 0)
        if name == "J1":
            path(pts, col, 7)
        else:
            path(pts, col)
        dot(ax, ay, col, 5.5)
        dot(bx, by, col, 5.5)
        w = 9 * len(name) + 8
        rect(lx - w / 2, ly - 8, w, 16, "#fff", col, 4, 1.5)
        text(lx, ly + 4.5, name, 12, col, weight="bold")
    for name, net, a, b, turn, depth in OLED_WIRES:
        (ax, ay), (bx, by) = xy(a), xy(b)
        tx = X0 + turn * P
        pts = [(ax, ay), (tx, ay), (bx, by)]
        if depth:
            lane = Y["a"] + depth if depth > 0 else Y["j"] + depth
            pts = [(ax, ay), (tx, ay), (tx, lane), (bx, lane), (bx, by)]
        col = COLOR[net]
        path(pts, col)
        dot(ax, ay, col, 5.5)
        dot(bx, by, col, 5.5)
        ly = Y["e"] - 32 if depth else Y["j"] - 60
        if depth and depth < 0:
            tx, ly = (tx + bx) / 2, lane
        rect(tx - 13, ly - 8, 26, 16, "#fff", col, 4, 1.5)
        text(tx, ly + 4.5, name, 12, col, weight="bold")

    # display, upside down as seen from here
    x1, x2 = X0 + 24.4 * P, X0 + 34.6 * P
    ytop = Y["j"] - 225
    rect(x1, ytop, x2 - x1, Y["j"] + 12 - ytop, "#17427a", "#0b2545", 6)
    rect(x1 + 10, ytop + 40, x2 - x1 - 20, 125, "#05070a", "#333", 3)
    text((x1 + x2) / 2, ytop + 95, "SSD1306 display", 18, "#8fe3ff", weight="bold")
    text((x1 + x2) / 2, ytop + 118, "(mounted upside down)", 13, "#8fe3ff")
    for name, hole in OLED:
        x, y = xy(hole)
        dot(x, y, "#e9c46a")
        text(x, y - 12, name, 9.5, "#fff", weight="bold")
    x, y = xy("a62")
    text(x - 18, y + 78, "J1: pull this out", 14, COLOR["5V"], "end", "bold")
    text(x - 18, y + 96, "before plugging in USB", 14, COLOR["5V"], "end", "bold")

    y = Y["B-"] + 135
    x = 60
    for key, label in (("GND", "GND"), ("5V", "5 V"), ("3V3", "3.3 V"), ("STB_A", "STB a (GPIO 4)"), ("STB_B", "STB b (GPIO 5)"),
                       ("CLK", "CLK (GPIO 6)"), ("DIO", "DIO (GPIO 7)"),
                       ("SCL", "SCL (GPIO 2)"), ("SDA", "SDA (GPIO 1)")):
        path([(x, y), (x + 34, y)], COLOR[key], 6, False)
        text(x + 44, y + 5, label, 15, anchor="start")
        x += 62 + 8 * len(label)
    text(60, y + 32, "R1–R4: 330 Ω.   F1: 0.5 A resettable fuse.", 15, anchor="start")
    save("breadboard.svg", 1610, y + 55)


# ---------- schematic ----------
def pin_box(x, y, w, h, title, sub, fill):
    rect(x, y, w, h, fill, "#333", 8, 2)
    text(x + w / 2, y - 30, title, 18, weight="bold")
    text(x + w / 2, y - 11, sub, 13, "#555")


def schematic():
    text(40, 42, "Schematic", 26, anchor="start", weight="bold")
    text(40, 68, "ESP32-S3 as a listener on the spare panel port, powered from the ceiling box", 15, "#555", "start")
    y5, ygnd = 130, 660
    ys = {"3V3": 270, "STB_A": 350, "STB_B": 410, "CLK": 470, "DIO": 530}
    pin_box(50, 215, 130, 395, "Spare cable", "6-pin, ceiling box", "#efeef6")
    pin_box(520, 235, 220, 355, "Level converter", "SparkFun BOB-12009", "#fbe6e6")
    pin_box(1070, 215, 190, 395, "ESP32-S3", "dev board", "#e6eef5")
    text(630, 420, "5 V  ⇄  3.3 V", 17, "#701018", weight="bold")
    text(630, 442, "10k pull-ups", 13, "#701018")
    text(630, 459, "on both sides", 13, "#701018")

    # 5V
    c = COLOR["5V"]
    path([(180, 245), (240, 245), (240, y5), (1010, y5), (1010, 245), (1070, 245)], c, 4, False)
    rect(287, y5 - 11, 74, 22, "#f2b632", "#9a6b00", 10)
    text(324, y5 + 5, "F1", 14, weight="bold")
    text(324, y5 - 20, "0.5 A resettable", 13, "#555")
    path([(470, y5), (470, 270), (520, 270)], c, 4, False)
    dot(470, y5, c)
    text(620, y5 - 14, "5 V (both red rails)", 15, c, weight="bold")
    rect(972, 160, 76, 50, "#fff")
    dot(1010, 166, c, 6)
    dot(1010, 204, c, 6)
    path([(1010, 166), (1010, 204)], c, 4, False, 'stroke-dasharray="7 6"')
    text(1010, y5 - 14, "J1: removable, OUT whenever USB is in", 15, c, weight="bold")
    text(168, 250, "2  5V", 15, anchor="end")
    text(530, 275, "HV", 15, anchor="start", weight="bold")
    text(1080, 250, "5V", 15, anchor="start", weight="bold")
    # C1
    path([(880, y5), (880, 178)], c, 4, False)
    dot(880, y5, c)
    rect(858, 178, 44, 5, "#333", rx=0)
    rect(858, 192, 44, 5, "#333", rx=0)
    path([(880, 197), (880, 225)], COLOR["GND"], 4, False)
    for i in range(3):
        rect(864 + i * 5, 225 + i * 6, 32 - i * 10, 3, "#222", rx=0)
    text(846, 184, "C1  470 µF", 14, anchor="end")
    text(846, 202, "+ side up", 12, "#555", "end")
    # 3V3
    path([(740, ys["3V3"]), (1070, ys["3V3"])], COLOR["3V3"], 4, False)
    text(730, ys["3V3"] + 5, "LV", 15, anchor="end", weight="bold")
    text(1080, ys["3V3"] + 5, "3V3", 15, anchor="start", weight="bold")
    text(900, ys["3V3"] - 10, "3.3 V, made by the ESP32 board", 14, COLOR["3V3"])
    # signals
    for net, pin, ch, gpio, r in (("STB_A", "3  STB a", 4, 4, "R4"), ("STB_B", "4  STB b", 3, 5, "R3"),
                                  ("CLK", "5  CLK", 2, 6, "R2"), ("DIO", "6  DIO", 1, 7, "R1")):
        y, c = ys[net], COLOR[net]
        path([(180, y), (520, y)], c, 4, False)
        path([(740, y), (1070, y)], c, 4, False)
        rect(868, y - 10, 74, 20, "#e8d3a8", "#8a6d3b", 4)
        text(905, y + 5, r + " 330", 13, weight="bold")
        text(168, y + 5, pin, 15, anchor="end")
        text(530, y + 5, "HV%d" % ch, 15, anchor="start", weight="bold")
        text(730, y + 5, "LV%d" % ch, 15, anchor="end", weight="bold")
        text(1080, y + 5, "GPIO %d" % gpio, 15, anchor="start", weight="bold")
    text(350, ys["STB_A"] - 10, "empty panel slot", 13, COLOR["STB_A"])
    text(350, ys["STB_B"] - 10, "real panel", 13, COLOR["STB_B"])
    text(350, ys["CLK"] - 10, "clock from ceiling box", 13, COLOR["CLK"])
    text(350, ys["DIO"] - 10, "data, shared", 13, COLOR["DIO"])
    # display
    pin_box(1470, 330, 170, 255, "Display", "SSD1306, I2C", "#e4f3f7")
    for net, label, y, gpio in (("3V3", "VCC", 365, "3V3"), ("SCL", "SCL", 425, "GPIO 2"),
                                ("SDA", "SDA", 485, "GPIO 1"), ("GND", "GND", 545, "G")):
        path([(1260, y), (1470, y)], COLOR[net], 4, False)
        text(1250, y + 5, gpio, 15, anchor="end", weight="bold")
        text(1482, y + 5, label, 15, anchor="start", weight="bold")
    # GND
    c = COLOR["GND"]
    path([(180, 585), (220, 585), (220, ygnd), (1030, ygnd), (1030, 585), (1070, 585)], c, 4, False)
    path([(630, 590), (630, ygnd)], c, 4, False)
    dot(630, ygnd, c)
    text(168, 590, "1  GND", 15, anchor="end")
    text(630, 580, "GND (both sides)", 14, weight="bold")
    text(1080, 590, "G", 15, anchor="start", weight="bold")
    text(420, ygnd - 12, "GND (both black rails)", 15, weight="bold")
    text(40, 710, "For now GPIO 4–7 are inputs only. DIO is the one line that would ever be driven, and only after bench testing (safety.md rule 4).",
         14, "#555", "start")
    save("schematic.svg", 1690, 735)


check()
breadboard()
schematic()
