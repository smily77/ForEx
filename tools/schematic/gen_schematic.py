#!/usr/bin/env python3
"""Erzeugt den Schaltplan der ForEx-2.x-Hardware als SVG.

    python tools/schematic/gen_schematic.py

Ausgabe: Cirquit/Forex_2_cirquit.svg
Die PDF-Fassung entsteht daraus per Browser-Druck, z. B. mit Chrome headless
(--print-to-pdf) auf eine HTML-Seite, die das SVG mit @page size 1300px 1030px
einbindet.

Leitungen werden als Polylinien mit Netznamen angegeben. Kreuzungen
verschiedener Netze bekommen automatisch einen Bogen, Verbindungen
(T-Abzweige) einen Punkt - dadurch ist der Plan eindeutig lesbar.
"""
from pathlib import Path

OUT = Path(__file__).resolve().parents[2] / "Cirquit" / "Forex_2_cirquit.svg"
W, H = 1300, 1030

C_5V, C_3V3, C_GND = "#e07b00", "#d62728", "#111"
C_LTE, C_SPI, C_PRG, C_ANA = "#1a9a3a", "#1f5fbf", "#555", "#111"
FONT = "font-family='Arial, Helvetica, sans-serif'"

parts = []      # SVG-Elemente der Bauteile
wires = []      # (netz, farbe, [(x,y), ...])
dots = []       # Verbindungspunkte


def svg(s):
    parts.append(s)


def text(x, y, s, size=14, anchor="start", weight="normal", color="#111"):
    svg(f"<text x='{x}' y='{y}' {FONT} font-size='{size}' text-anchor='{anchor}' "
        f"font-weight='{weight}' fill='{color}'>{s}</text>")


def wire(net, color, *pts):
    wires.append((net, color, list(pts)))


def dot(x, y):
    dots.append((x, y))


def box(x, y, w, h, fill="#fff", stroke="#111", sw=1.6, rx=0):
    svg(f"<rect x='{x}' y='{y}' width='{w}' height='{h}' rx='{rx}' fill='{fill}' "
        f"stroke='{stroke}' stroke-width='{sw}'/>")


def line(x1, y1, x2, y2, color="#111", sw=1.6):
    svg(f"<line x1='{x1}' y1='{y1}' x2='{x2}' y2='{y2}' stroke='{color}' stroke-width='{sw}'/>")


# ---------- Symbole ----------------------------------------------------------

def gnd(x, y, direction="down"):
    """Massesymbol am Punkt (x,y)."""
    if direction == "down":
        line(x, y, x, y + 10)
        line(x - 11, y + 10, x + 11, y + 10, sw=2)
        line(x - 7, y + 14, x + 7, y + 14, sw=2)
        line(x - 3, y + 18, x + 3, y + 18, sw=2)
    else:  # left
        line(x, y, x - 10, y)
        line(x - 10, y - 11, x - 10, y + 11, sw=2)
        line(x - 14, y - 7, x - 14, y + 7, sw=2)
        line(x - 18, y - 3, x - 18, y + 3, sw=2)


def supply(x, y, label, color, direction="up"):
    """Versorgungsfahne (+5V / +3,3V) am Punkt (x,y)."""
    if direction == "up":
        line(x, y, x, y - 14, color, 2)
        line(x - 10, y - 14, x + 10, y - 14, color, 2.4)
        text(x, y - 20, label, 13, "middle", "bold", color)
    else:  # left
        line(x, y, x - 14, y, color, 2)
        line(x - 14, y - 9, x - 14, y + 9, color, 2.4)
        text(x - 19, y + 5, label, 13, "end", "bold", color)


def resistor(x, y, vertical, label, kind="R"):
    """Widerstand mit Mitte (x,y), Körper 44x16. Anschlüsse ±22 auf der Achse."""
    if vertical:
        box(x - 8, y - 22, 16, 44)
        text(x + 14, y + 5, label, 13)
    else:
        box(x - 22, y - 8, 44, 16)
        text(x, y + 30 if kind == "POT" else y - 13, label, 13, "middle")
    if kind == "POT":  # Trimmer: Pfeil quer durch den Körper
        svg(f"<line x1='{x - 26}' y1='{y + 16}' x2='{x + 24}' y2='{y - 16}' stroke='#111' "
            f"stroke-width='1.4' marker-end='url(#arr)'/>")
    if kind == "LDR":  # Fotowiderstand: zwei einfallende Lichtpfeile
        for dy in (-12, 2):
            svg(f"<line x1='{x - 34}' y1='{y + dy - 12}' x2='{x - 14}' y2='{y + dy}' "
                f"stroke='#111' stroke-width='1.3' marker-end='url(#arr)'/>")


def pnp(x, y):
    """PNP-Transistor, Basis links bei (x-22,y), Emitter oben (x+12,y-34),
    Kollektor unten (x+12,y+34)."""
    svg(f"<circle cx='{x + 4}' cy='{y}' r='24' fill='#fff' stroke='#111' stroke-width='1.6'/>")
    line(x - 22, y, x - 6, y)
    line(x - 6, y - 14, x - 6, y + 14, sw=2.6)
    # Emitter mit Pfeil zur Basis hin (PNP)
    svg(f"<line x1='{x + 12}' y1='{y - 20}' x2='{x - 4}' y2='{y - 7}' stroke='#111' "
        f"stroke-width='1.6' marker-end='url(#arr)'/>")
    line(x + 12, y - 20, x + 12, y - 34)
    line(x - 6, y + 7, x + 12, y + 20)
    line(x + 12, y + 20, x + 12, y + 34)
    text(x + 34, y + 5, "PNP", 12)


def header(x, y, title, pins, rowh, numbers=True, extra=None, width=96):
    """Stiftleiste: Pins als Zeilen, Anschluss links bei x."""
    text(x + width / 2, y - 10, title, 14, "middle", "bold")
    for i, p in enumerate(pins):
        ry = y + i * rowh
        grey = p.startswith("~")
        label = p.lstrip("~")
        box(x, ry, width, rowh)
        text(x + 8, ry + rowh / 2 + 5, label, 14, color="#aaa" if grey else "#111")
        if numbers:
            box(x + width, ry, 30, rowh)
            text(x + width + 15, ry + rowh / 2 + 5, str(i + 1), 13, "middle")
        if extra and extra.get(i + 1):
            text(x + width + 42, ry + rowh / 2 + 5, extra[i + 1], 13, color=C_SPI)


# ---------- Bauteile platzieren ---------------------------------------------

svg("<defs><marker id='arr' markerWidth='8' markerHeight='8' refX='7' refY='4' orient='auto'>"
    "<path d='M0,0 L8,4 L0,8 z' fill='#111'/></marker></defs>")
svg(f"<rect width='{W}' height='{H}' fill='#fff'/>")
text(40, 40, "ForEx 2.x – Schaltplan", 22, weight="bold")
text(40, 62, "ESP8266 (ESP-12) · ST7735-TFT · BK-7670-LTE-Modul (SIMCom A7670E) · "
     "Versorgung 5 V", 14, color="#444")

# Stromversorgung
text(40, 112, "Stromversorgung", 14, weight="bold")
header(40, 140, "", ["+5V", "GND"], 30, numbers=False, width=70)
text(40, 225, "USB / Netzteil 5 V", 12, color="#444")
box(360, 128, 150, 60, rx=4)
text(435, 152, "DC/DC", 14, "middle", "bold")
text(435, 172, "5 V → 3,3 V", 13, "middle")
wire("5V", C_5V, (110, 155), (360, 155))
wire("5V", C_5V, (510, 155), (580, 155))
supply(580, 155, "+3,3V", C_3V3)
dot(220, 155)
wire("5V", C_5V, (220, 155), (220, 135))
supply(220, 135, "+5V", C_5V)
wire("GND", C_GND, (110, 185), (170, 185), (170, 195))
gnd(170, 195)
wire("GND", C_GND, (435, 188), (435, 205))
gnd(435, 205)

# BK-7670 LTE-Modul
box(40, 300, 220, 150, fill="#f3faf4", rx=4)
text(118, 328, "BK-7670", 16, "middle", "bold")
text(118, 347, "LTE-Modul", 13, "middle")
text(118, 364, "(SIMCom A7670E)", 12, "middle", color="#444")
for lbl, yy in (("VIN", 320), ("GND", 350), ("RXD", 390), ("TXD", 420)):
    text(252, yy + 5, lbl, 13, "end")
text(52, 440, "SIM + Antenne", 12, color="#444")
wire("5V", C_5V, (260, 320), (290, 320))
supply(290, 320, "+5V", C_5V)
wire("GND", C_GND, (260, 350), (310, 350), (310, 356))
gnd(310, 356)
wire("LTE_RX", C_LTE, (260, 390), (420, 390), (420, 628), (520, 628))   # ESP TX → Modul RX
wire("LTE_TX", C_LTE, (260, 420), (400, 420), (400, 660), (520, 660))   # Modul TX → ESP RX

# ESP8266 / ESP-12
box(540, 480, 180, 280, fill="#fafafa", rx=4)
text(630, 590, "ESP8266", 16, "middle", "bold")
text(630, 610, "ESP-12", 13, "middle")
text(630, 628, "(Draufsicht)", 12, "middle", color="#444")
left = ["GND", "GPIO15", "GPIO2", "GPIO0", "GPIO5", "GPIO4", "RXD", "TXD"]
right = ["VCC", "GPIO13", "GPIO12", "GPIO14", "GPIO16", "CH_PD", "ADC", "REST"]
for i, (l, r) in enumerate(zip(left, right)):
    yy = 500 + 32 * i
    line(520, yy, 540, yy)
    line(720, yy, 740, yy)
    text(546, yy + 4, l, 12)
    text(714, yy + 4, r, 12, "end")

wire("GND", C_GND, (520, 500), (495, 500))
gnd(495, 500, "left")
wire("3V3", C_3V3, (740, 500), (765, 500))
supply(765, 500, "+3,3V", C_3V3)
wire("3V3", C_3V3, (740, 660), (770, 660))
supply(770, 660, "+3,3V", C_3V3)

# TFT-Stiftleiste (ST7735)
TX, TY, RH = 1060, 360, 30
tft_pins = ["GND", "VCC", "", "–", "–", "Reset", "A0", "SDA", "SCK", "CS",
            "~SCK", "~MISO", "~MOSI", "~CS", "LED+", "LED–"]
header(TX, TY, "ST7735 TFT 1,8\"", tft_pins, RH,
       extra={6: "GPIO12", 7: "GPIO2", 8: "GPIO13", 9: "GPIO14", 10: "GPIO15"})
text(TX + 48, TY + 16 * RH + 18, "Pins 11–14: SD-Karte (frei)", 11, "middle", color="#888")


def row(n):
    return TY + (n - 1) * RH + RH // 2


wire("GND", C_GND, (TX, row(1)), (TX - 18, row(1)))
gnd(TX - 18, row(1), "left")
wire("3V3", C_3V3, (TX, row(2)), (TX - 18, row(2)))
supply(TX - 18, row(2), "+3,3V", C_3V3, "left")
wire("GND", C_GND, (TX, row(16)), (TX - 18, row(16)))
gnd(TX - 18, row(16), "left")

# SPI / Steuerleitungen zum TFT
wire("MOSI", C_SPI, (740, 532), (900, 532), (900, row(8)), (TX, row(8)))       # GPIO13 → SDA
wire("TFT_RST", C_SPI, (740, 564), (880, 564), (880, row(6)), (TX, row(6)))    # GPIO12 → Reset
wire("SCK", C_SPI, (740, 596), (920, 596), (920, row(9)), (TX, row(9)))        # GPIO14 → SCK
wire("TFT_DC", C_SPI, (520, 564), (450, 564), (450, 400), (960, 400),
     (960, row(7)), (TX, row(7)))                                               # GPIO2 → A0
wire("TFT_CS", C_SPI, (520, 532), (470, 532), (470, 420), (940, 420),
     (940, row(10)), (TX, row(10)))                                             # GPIO15 → CS
# GPIO15 braucht 10k nach GND (Boot-Modus)
dot(940, row(10))
wire("TFT_CS", C_SPI, (940, row(10)), (940, 702))
resistor(940, 724, True, "10k")
wire("GND", C_GND, (940, 746), (940, 760))
gnd(940, 760)

# Helligkeitssensor: 500k-Trimmer nach 3,3V, LDR nach GND, Mitte an ADC
dot(820, 692)
wire("ADC", C_ANA, (740, 692), (820, 692), (838, 692))
resistor(860, 692, False, "500k", "POT")
wire("3V3", C_3V3, (882, 692), (900, 692))
supply(900, 692, "+3,3V", C_3V3)
wire("ADC", C_ANA, (820, 692), (820, 714))
resistor(820, 736, True, "LDR", "LDR")
wire("GND", C_GND, (820, 758), (820, 772))
gnd(820, 772)

# GPIO0: Boot-Pin, 10k Pull-up, PWM über 470 Ω auf PNP → LED+
wire("GPIO0", C_ANA, (520, 596), (460, 596), (460, 880), (540, 880), (568, 880))
dot(460, 844)
dot(540, 880)
wire("GPIO0", C_ANA, (540, 880), (540, 852))
resistor(540, 830, True, "10k")
wire("3V3", C_3V3, (540, 808), (540, 798))
supply(540, 798, "+3,3V", C_3V3)
resistor(590, 880, False, "470")
wire("GPIO0", C_ANA, (612, 880), (648, 880))
pnp(670, 880)
wire("3V3", C_3V3, (682, 846), (682, 830))
supply(682, 830, "+3,3V", C_3V3)
wire("LED", C_ANA, (682, 914), (682, 960), (1000, 960), (1000, row(15)), (TX, row(15)))
text(880, 952, "PWM Hintergrundbeleuchtung", 12, "middle", color="#444")

# FTDI-Programmierstecker
FX, FY, FR = 40, 700, 32
header(FX, FY, "FTDI (Programmierung)",
       ["VCC", "TxD", "RxD", "GND", "Prog", "Reset"], FR, numbers=False, width=100)


def frow(n):
    return FY + (n - 1) * FR + FR // 2


fx = FX + 100
wire("3V3", C_3V3, (fx, frow(1)), (230, frow(1)))
supply(230, frow(1), "+3,3V", C_3V3)
wire("U0RX", C_PRG, (fx, frow(2)), (360, frow(2)), (360, 692), (520, 692))      # TxD → RXD
wire("U0TX", C_PRG, (fx, frow(3)), (380, frow(3)), (380, 724), (520, 724))      # RxD ← TXD
wire("GND", C_GND, (fx, frow(4)), (200, frow(4)))
gnd(200, frow(4), "down")
wire("GPIO0", C_PRG, (fx, frow(5)), (460, frow(5)))                              # Prog → GPIO0
wire("RST", C_PRG, (fx, frow(6)), (300, frow(6)), (300, 1000), (770, 1000),
     (770, 724), (740, 724))                                                     # Reset → REST

# Legende und Hinweise
LX, LY = 720, 140
text(LX, LY - 18, "Hinweise", 14, weight="bold")
notes = [
    "Gegenüber 1.x: BMP180, LiPo und Lader entfallen;",
    "GPIO4/5 sind jetzt die LTE-UART (SoftwareSerial, 19200 Bd).",
    "LTE-Modul direkt an 5 V (Sendespitzen bis ca. 2 A).",
]
for i, n in enumerate(notes):
    text(LX, LY + i * 18, n, 12, color="#333")

legend = [("5 V", C_5V), ("3,3 V", C_3V3), ("LTE-UART", C_LTE), ("TFT / SPI", C_SPI),
          ("Programmierung", C_PRG)]
for i, (lbl, col) in enumerate(legend):
    lx = LX + (i % 3) * 130
    ly = LY + 80 + (i // 3) * 22
    line(lx, ly - 4, lx + 26, ly - 4, col, 3)
    text(lx + 32, ly, lbl, 12)


# ---------- Leitungen mit Kreuzungsbögen zeichnen ---------------------------

def segments(pts):
    return list(zip(pts, pts[1:]))


def render_wire(net, color, pts):
    hops_r = 6
    d = f"M{pts[0][0]},{pts[0][1]}"
    for (x1, y1), (x2, y2) in segments(pts):
        if y1 == y2 and x1 != x2:
            # Kreuzungen mit senkrechten Segmenten anderer Netze suchen
            xs = []
            for onet, _, opts in wires:
                if onet == net:
                    continue
                for (a1, b1), (a2, b2) in segments(opts):
                    if a1 == a2 and min(x1, x2) + hops_r < a1 < max(x1, x2) - hops_r \
                            and min(b1, b2) < y1 < max(b1, b2):
                        xs.append(a1)
            sign = 1 if x2 > x1 else -1
            for xc in sorted(set(xs), reverse=(sign < 0)):
                d += f" L{xc - sign * hops_r},{y1} A{hops_r},{hops_r} 0 0 {1 if sign > 0 else 0} " \
                     f"{xc + sign * hops_r},{y1}"
        d += f" L{x2},{y2}"
    return (f"<path d='{d}' fill='none' stroke='{color}' stroke-width='2' "
            f"stroke-linejoin='round'/>")


body = [render_wire(*w) for w in wires]
body += [f"<circle cx='{x}' cy='{y}' r='4' fill='#111'/>" for x, y in dots]
out = (f"<svg xmlns='http://www.w3.org/2000/svg' width='{W}' height='{H}' "
       f"viewBox='0 0 {W} {H}'>\n" + "\n".join(parts[:2] + body + parts[2:]) + "\n</svg>\n")
OUT.write_text(out, encoding="utf-8")
print(f"geschrieben: {OUT}")
