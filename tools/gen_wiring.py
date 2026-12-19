"""Draws docs/images/wiring.svg and docs/images/board-map.svg.

The pins come from src/config.h and the positions from hardware/card.py, so
the drawings always match the code and the 3D model.
Run:  pip install cadquery
      python tools/gen_wiring.py
"""
import os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "hardware"))
import card as C

cfg = dict(re.findall(r"#define PIN_(\w+)\s+(\d+)", open(os.path.join(ROOT, "src", "config.h")).read()))
LABEL = {1: "D0", 2: "D1", 3: "D2", 4: "D3", 5: "D4", 6: "D5", 43: "D6", 44: "D7", 7: "D8", 8: "D9", 9: "D10"}
P = lambda n: LABEL[int(cfg[n])]
INK, PAPER, CREAM = "#2b2440", "#f4e9d8", "#fffaf0"
PALETTE = ["#1c8aa8", "#7758cf", "#2f8f5b", "#c9771f", "#c92c68", "#5b6b2f"]
FONT = 'font-family="Verdana, sans-serif"'


def save(name, w, h, body):
    with open(os.path.join(ROOT, "docs", "images", name), "w", newline="\n") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" {FONT} font-size="14" fill="{INK}">'
                f'<rect width="{w}" height="{h}" fill="{PAPER}"/>{body}</svg>\n')


# ---------------- wiring ----------------
LEFT = [("Big screen (ST7789)", [("VCC", "3V3"), ("GND", "GND"), ("SCL", P("TFT_SCLK")), ("SDA", P("TFT_MOSI")), ("RES", P("TFT_RST")),
         ("DC", P("TFT_DC")), ("CS", P("TFT_CS")), ("BLK", P("TFT_BL"))]),
        ("NEXT button", [("one side", P("BTN_NEXT")), ("other side", "GND")])]
RIGHT = [("Small screen (SSD1306)", [("VCC", "3V3"), ("GND", "GND"), ("SCL", P("I2C_SCL")), ("SDA", P("I2C_SDA"))]),
         ("Tilt sensor (MPU6050)", [("VCC", "3V3"), ("GND", "GND"), ("SCL", P("I2C_SCL")), ("SDA", P("I2C_SDA"))]),
         ("PUSH button", [("one side", P("BTN_PUSH")), ("other side", "GND")])]
out = []


def block(x, y, title, rows, left):
    h = 42 + 28 * len(rows)
    out.append(f'<rect x="{x}" y="{y}" width="240" height="{h}" rx="8" fill="{CREAM}" stroke="{INK}" stroke-width="2"/>'
               f'<text x="{x + 120}" y="{y + 25}" text-anchor="middle" font-weight="bold">{title}</text>')
    for i, (pin, to) in enumerate(rows):
        yy = y + 50 + i * 28
        colour = INK if to == "GND" else "#c9431f" if to == "3V3" else PALETTE[(i - 2) % 6]
        x0, x1 = (x + 240, 450) if left else (x, 650)
        out.append(f'<text x="{x + 226 if left else x + 14}" y="{yy + 5}" text-anchor="{"end" if left else "start"}">{pin}</text>'
                   f'<path d="M{x0},{yy} H{x1}" stroke="{colour}" stroke-width="3"/>'
                   f'<text x="{x1 + (12 if left else -12)}" y="{yy + 5}" fill="{CREAM}" text-anchor="{"start" if left else "end"}">{to}</text>')
    return y + h + 24


y = 64
for t, r in LEFT:
    y = block(50, y, t, r, True)
y2 = 64
for t, r in RIGHT:
    y2 = block(810, y2, t, r, False)
bottom = max(y, y2)
chip = f'<rect x="450" y="54" width="200" height="{bottom - 64}" rx="12" fill="{INK}"/><text x="550" y="38" text-anchor="middle" font-size="18" font-weight="bold">XIAO ESP32-S3</text>'
by = bottom + 46
battery = (f'<path d="M470,{bottom - 10} V{by + 24} H400" fill="none" stroke="{INK}" stroke-width="3"/><path d="M630,{bottom - 10} V{by + 24} H800" fill="none" stroke="#c9431f" stroke-width="3"/>'
           f'<path d="M920,{by + 24} H1080 V{by + 92} H225 V{by + 48}" fill="none" stroke="#c9431f" stroke-width="3"/>'
           f'<rect x="50" y="{by}" width="350" height="48" rx="8" fill="{CREAM}" stroke="{INK}" stroke-width="2"/><text x="225" y="{by + 30}" text-anchor="middle" font-weight="bold">Battery (3.7 V LiPo with protection)</text>'
           f'<rect x="800" y="{by}" width="120" height="48" rx="8" fill="{CREAM}" stroke="{INK}" stroke-width="2"/><text x="860" y="{by + 30}" text-anchor="middle" font-weight="bold">Switch</text>'
           f'<text x="480" y="{by + 4}">BAT-</text><text x="640" y="{by + 4}" fill="#c9431f">BAT+</text><text x="408" y="{by + 44}">black wire</text><text x="300" y="{by + 82}" fill="#c9431f">red wire, through the switch</text>')
save("wiring.svg", 1100, by + 112, chip + "".join(out) + battery)

# ---------------- soldering map ----------------
S = 8.6
W, H = C.BOARD[0] * S, C.BOARD[1] * S
XIAO_TOP = ["D6", "D5", "D4", "D3", "D2", "D1", "D0"]         # row 6, from the left in the front view
XIAO_BOTTOM = ["D7", "D8", "D9", "D10", "3V3", "GND", "5V"]   # row 0


def view(ox, oy, title, back):
    X = lambda x: ox + (C.BOARD[0] - x if back else x) * S
    Y = lambda y: oy + (C.BOARD[1] - y) * S
    b = [f'<text x="{ox + W / 2}" y="{oy - 18}" text-anchor="middle" font-size="18" font-weight="bold">{title}</text>',
         f'<rect x="{ox}" y="{oy}" width="{W}" height="{H}" rx="6" fill="#2f8f5b"/>']
    for c in range(C.COLS):
        for r in range(C.ROWS):
            x, yy = C.hole(c, r)
            b.append(f'<circle cx="{X(x):.1f}" cy="{Y(yy):.1f}" r="2.6" fill="#1d5c3a"/>')
    for p in C.POSTS:
        b.append(f'<circle cx="{X(p[0]):.1f}" cy="{Y(p[1]):.1f}" r="8" fill="{PAPER}"/>')

    def part(name, c, size, pins, fill, text="#fffaf0", dy=0):
        b.append(f'<rect x="{X(c[0]) - size[0] * S / 2:.1f}" y="{Y(c[1]) - size[1] * S / 2:.1f}" width="{size[0] * S:.1f}" height="{size[1] * S:.1f}" rx="5" fill="{fill}" fill-opacity=".86" stroke="{INK}" stroke-width="2"/>')
        for x, yy in pins:
            b.append(f'<circle cx="{X(x):.1f}" cy="{Y(yy):.1f}" r="5" fill="#ffd65a" stroke="{INK}"/>')
        for i, line in enumerate(name.split("|")):
            b.append(f'<text x="{X(c[0]):.1f}" y="{Y(c[1]) + 5 + dy + i * 18:.1f}" text-anchor="middle" font-weight="bold" fill="{text}">{line}</text>')

    if not back:
        part("Big screen", C.TFT_C, C.TFT, C.TFT_PINS, "#2b3f8f")
        part("Small screen", C.OLED_C, C.OLED, C.OLED_PINS, "#2b3f8f")
        for n, p in C.BUTTONS.items():
            legs = [(p[0] + i * 1.5 * C.GRID[2], p[1] + j * C.GRID[2]) for i in (-1, 1) for j in (-1, 1)]
            part(n, p, (6.4, 6.4), legs, INK)
        part("XIAO", C.XIAO_C, C.XIAO, C.XIAO_PINS, INK)
        ux = X(C.XIAO_C[0] + 8.3)
        b.append(f'<rect x="{ux - 3.7 * S:.1f}" y="{Y(C.XIAO_C[1]) - 4.5 * S:.1f}" width="{7.4 * S:.1f}" height="{9 * S:.1f}" rx="8" fill="#c9ccd6" stroke="{INK}"/><text x="{ux:.1f}" y="{Y(C.XIAO_C[1]) + 5:.1f}" text-anchor="middle" font-size="12">USB</text>')
        for names, row, dy in ((XIAO_TOP, 6, 17), (XIAO_BOTTOM, 0, -10)):
            for i, n in enumerate(names):
                x, yy = C.hole(16 + i, row)
                b.append(f'<text x="{X(x):.1f}" y="{Y(yy) + dy:.1f}" text-anchor="middle" font-size="7.5" font-weight="bold" fill="#fffaf0">{n}</text>')
    else:
        part("Battery|(taped on, no pins)", C.BAT_C, C.BATTERY, [], "#c9ccd6", INK)
        part("Tilt|sensor", C.MPU_C, C.MPU, C.MPU_PINS, "#2b3f8f")
        part("", C.SWITCH_C, (8.6, 3.6), C.SWITCH_PINS, "#c9ccd6", INK)
        b.append(f'<text x="{X(C.SWITCH_C[0] - 6):.1f}" y="{Y(C.SWITCH_C[1]) + 5:.1f}" fill="#fffaf0" font-weight="bold">Switch</text>')
    return "".join(b)


note = (f'<text x="{W + 50}" y="{H + 92}" text-anchor="middle">Yellow dots are the holes the pins go through. The pin names are printed on each part: follow those, because sellers use different orders.</text>')
save("board-map.svg", int(2 * W + 100), int(H + 116), view(30, 60, "Front of the board", False) + view(W + 70, 60, "Back of the board (turned over)", True) + note)
print("wiring.svg and board-map.svg written")
