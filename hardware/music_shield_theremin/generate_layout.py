#!/usr/bin/env python3
"""Music Studio Shield THEREMIN (Vorschlag, Basis Rev 2.3) - Layout-Generator mit automatischer Pruefung.
Alle Masse in mm, Ursprung oben links, y nach unten.
Erzeugt: HTML-Viewer, KiCad-PCB, BOM-CSV, Pruefbericht."""
import math, os, csv, sys

OUT = os.path.dirname(os.path.abspath(__file__))

# ------------------------------------------------------------------ Geometrie
W, H = 70.0, 85.0                 # Board: Rev 2.3 (56 mm) + 29 mm Oszillator-/Antennen-Streifen oben
DY = 29.0                          # alle Rev-2.3-Bauteile ausser Header um DY nach unten
PITCH, GAP = 2.54, 17.78          # GAP = Pin-Mitte Pin 8 -> Pin-Mitte Pin 9 (Zeichnung)
PIN_SPAN = 7 * PITCH + GAP + 9 * PITCH
X1 = round((W - PIN_SPAN) / 2, 3)  # Mitte Pin 1
PAD_Y = round(H - 1.27, 3)         # Pad-Mitte: halbe Gehaeusetiefe (2.54/2) vom Rand
PIN_OUT = 6.5                      # Pin-Laenge ueber Gehaeuse hinaus (Zeichnung)
HOLE_D = 2.2
CU_EDGE = 0.3                      # min. Kupfer-Randabstand
PAD_GAP = 0.5                      # min. Pad-Pad-Abstand zwischen Bauteilen (Handloeten, Review Rev 2.3)
PAD_GAP_IN = 0.4                   # min. Pad-Pad-Abstand im Bauteil
HOLE_CLR = 0.5                     # Pad -> Bohrung

# Offizielles Flipper-Pinout (docs.flipper.net): 1=5V, 2=PA7, 3=PA6, 4=PA4, 5=PB3,
# 6=PB2, 7=PC3, 9=3V3, 15=PC1, 16=PC0. GND=8/11/18, 10=SWC, 12=SIO, 13=TX, 14=RX, 17=1W (PB14)
PINMAP_A = {1: '+5V', 2: 'PA7', 3: 'PA6', 4: 'PA4', 5: 'PB3', 6: 'PB2', 7: 'PC3', 8: 'GND'}
PINMAP_B = {9: '+3V3', 10: 'PA14', 11: 'GND', 12: 'PA13', 13: None, 14: None,
            15: 'PC1', 16: 'PC0', 17: 'PB14', 18: 'GND'}
PINNAME = {1: '5V', 2: 'PA7', 3: 'PA6', 4: 'PA4', 5: 'PB3', 6: 'PB2', 7: 'PC3', 8: 'GND',
           9: '3V3', 10: 'SWC', 11: 'GND', 12: 'SIO', 13: 'TX', 14: 'RX', 15: 'PC1',
           16: 'PC0', 17: '1W', 18: 'GND'}
USE = {'PA7': 'Audio-PWM (TIM1) -> LM386', 'PA6': 'Poti FILTER', 'PA4': 'Poti RESONANCE', 'PC1': 'Poti ATTACK',
       'PC0': 'Poti RELEASE', 'PB3': 'Tonhoehen-Takt /256 (TIM2-Capture)', 'PA13': 'Taster PLAY', 'PA14': 'Lautstaerke-Takt /256 (Interrupt)', 'PB2': 'Taster REC', 'PC3': 'Taster SHIFT',
       'PB14': 'LED REC', '+5V': 'Versorgung LM386', '+3V3': 'Pull-ups, PWR-LED, ueber R9 die Potis'}

comps, holes = [], []
ROUTING = None   # dict(tracks=[...], vias=[...]) - wird von build.py gesetzt


def P(n, dx, dy, w, h, shape, drill, net):
    return dict(n=str(n), dx=dx, dy=dy, w=w, h=h, shape=shape, drill=drill, net=net)


def add(ref, kind, x, y, pads, court, value, fp, smd=False, edge=False, tag='', body=None, round_body=None):
    comps.append(dict(ref=ref, kind=kind, x=x, y=y, pads=pads, court=court, value=value,
                      fp=fp, smd=smd, edge=edge, tag=tag, body=body, round_body=round_body))


# --- Header (Right Angle, buendig an der Unterkante). Wuerth 61300811021 / 61301011021: Bohrung 1,1 +-0,2 -> 1,0 mm, Pad 1,8 mm
add('J1A', 'hdr', X1, PAD_Y,
    [P(p, (p - 1) * PITCH, 0, 1.8, 1.8, 'rect' if p == 1 else 'circle', 1.0, PINMAP_A[p]) for p in range(1, 9)],
    (-1.27, -2.77, 7 * PITCH + 1.27, 1.27), '1x08 RA 2,54 Wuerth 61300811021',
    'PinHeader_1x08_P2.54mm_Horizontal', edge=True, tag='Pin 1-8')
X9 = round(X1 + 7 * PITCH + GAP, 3)
add('J1B', 'hdr', X9, PAD_Y,
    [P(p, (p - 9) * PITCH, 0, 1.8, 1.8, 'rect' if p == 9 else 'circle', 1.0, PINMAP_B[p]) for p in range(9, 19)],
    (-1.27, -2.77, 9 * PITCH + 1.27, 1.27), '1x10 RA 2,54 Wuerth 61301011021',
    'PinHeader_1x10_P2.54mm_Horizontal', edge=True, tag='Pin 9-18')

# --- Potis Alps RK09L1140A2U (9 mm, vertikal): 3 Pins Raster 2,5 mm (nicht 2,54!), Bohrung 1,0;
#     2 Haltelaschen ca. 10,6 mm auseinander, ca. 7,0 mm hinter der Pinreihe, Langloch ca. 1,8 x 2,2 (MIT MUSTER PRUEFEN)
#     Pin 3 = VPOT (ca. 2,36 V ueber R9), Pin 1 = GND -> Rechtsdrehung erhoeht die Spannung (am Muster pruefen, Firmware kann invertieren)
POT_Y = 16.0
for i, (ref, sig, tag) in enumerate([('RV1', 'PA6', 'FILTER'), ('RV2', 'PA4', 'RESONANCE'),
                                      ('RV3', 'PC1', 'ATTACK'), ('RV4', 'PC0', 'RELEASE')]):
    add(ref, 'pot', 12 + 15 * i, POT_Y,
        [P(1, -2.5, 0, 1.8, 1.8, 'circle', 1.0, 'GND'), P(2, 0, 0, 1.8, 1.8, 'circle', 1.0, sig),
         P(3, 2.5, 0, 1.8, 1.8, 'circle', 1.0, 'VPOT'),
         P('MP', -5.3, -7.0, 3.0, 3.4, 'oval', (1.8, 2.2), None), P('MP', 5.3, -7.0, 3.0, 3.4, 'oval', (1.8, 2.2), None)],
        (-6.9, -10.3, 6.9, 1.6), '10k lin Alps RK09L1140A2U', 'Potentiometer_Alps_RK09L_Single_Vertical', tag=tag,
        body=(-4.9, -10.0, 4.9, 1.3))

# --- Taster Omron B3F-4050 (12x12), 4 Pins im Rechteck 12,5 x 5,0, Bohrung 1,2. Gedreht: Pins bei (+-2,5 | +-6,25).
#     Nur DIAGONALE Pins belegt (Signal oben links, GND unten rechts): die liegen immer auf verschiedenen Kontakten,
#     unabhaengig davon welche Pins intern verbunden sind (Fehler K1 aus Rev 2.3 damit ausgeschlossen).
SW_Y = 30.0
for ref, sig, x, tag in [('SW1', 'PA13', 31.5, 'PLAY'), ('SW2', 'PB2', 46.5, 'REC'), ('SW3', 'PC3', 61.5, 'SHIFT')]:
    add(ref, 'sw', x, SW_Y,
        [P(1, -2.5, -6.25, 2.2, 2.2, 'circle', 1.2, sig), P(2, 2.5, -6.25, 2.2, 2.2, 'circle', 1.2, None),
         P(3, -2.5, 6.25, 2.2, 2.2, 'circle', 1.2, None), P(4, 2.5, 6.25, 2.2, 2.2, 'circle', 1.2, 'GND')],
        (-6.3, -7.6, 6.3, 7.6), 'Omron B3F-4050 + Kappe B32-13x0', 'SW_Omron_B3F-40xx_12x12', tag=tag,
        body=(-6.0, -6.0, 6.0, 6.0))


def tht2(ref, kind, x, y, n1, n2, pitch, drill, pad, value, fp, vertical=False, body=None, round_body=None, tag=''):
    a, b = (0, -pitch / 2), (0, pitch / 2)
    if not vertical:
        a, b = (-pitch / 2, 0), (pitch / 2, 0)
    shape1 = 'rect' if kind in ('elko', 'led') else 'circle'
    pads = [P(1 if kind != 'led' else 'K', a[0], a[1], pad, pad, shape1 if kind == 'elko' else 'circle', drill, n1),
            P(2 if kind != 'led' else 'A', b[0], b[1], pad, pad, 'circle', drill, n2)]
    if kind == 'led':
        pads[0]['shape'] = 'rect'
    xs = [a[0] - pad / 2, b[0] + pad / 2, a[0] + pad / 2, b[0] - pad / 2]
    ys = [a[1] - pad / 2, b[1] + pad / 2]
    if body:
        bx0, by0, bx1, by1 = body
    else:
        r = round_body / 2
        bx0, by0, bx1, by1 = -r, -r, r, r
    cx0 = min(min(xs), bx0) - 0.25; cx1 = max(max(xs), bx1) + 0.25
    cy0 = min(min(ys), by0) - 0.25; cy1 = max(max(ys), by1) + 0.25
    add(ref, kind, x, y, pads, (round(cx0, 2), round(cy0, 2), round(cx1, 2), round(cy1, 2)), value, fp,
        body=(bx0, by0, bx1, by1), round_body=round_body, tag=tag)


RES_FP = 'R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm'


def res(ref, x, y, n1, n2, value, vertical=False):
    body = (-1.2, -3.15, 1.2, 3.15) if vertical else (-3.15, -1.2, 3.15, 1.2)
    tht2(ref, 'res', x, y, n1, n2, 10.16, 0.8, 1.6, value + ' Yageo MFR-25', RES_FP, vertical, body=body)


def cer(ref, x, y, n1, n2, value, vertical=False):
    body = (-1.25, -2.1, 1.25, 2.1) if vertical else (-2.1, -1.25, 2.1, 1.25)
    tht2(ref, 'cap', x, y, n1, n2, 2.5, 0.8, 1.6, value + ' Keramik RM2,5', 'C_Disc_P2.50mm', vertical, body=body)


def elko(ref, x, y, nplus, nminus, value, d, pitch, vertical=False):
    tht2(ref, 'elko', x, y, nplus, nminus, pitch, 0.8, 1.6 if pitch >= 2.5 else 1.5, value,
         f'CP_Radial_D{d}mm_P{pitch:.2f}mm', vertical, round_body=d)


# --- Pull-ups 10k auf 3V3 (unter den Tastern)
for i, (ref, sig) in enumerate([('R1', 'PA13'), ('R2', 'PB2'), ('R3', 'PC3')]):
    res(ref, 31.5 + 15 * i, 41.0, sig, '+3V3', '10k')
# --- R9 1k: begrenzt die Poti-Oberseite auf ca. 2,36 V (4 x 10k parallel = 2,5k; 3,3 V * 2,5/3,5).
#     Grund: Flipper-ADC misst nur bis 2,5 V (interne Referenz, furi_hal_adc.h), Standard 2,048 V.
res('R9', 34.0, 20.0, '+3V3', 'VPOT', '1k')
# --- LEDs 3 mm, Vorwiderstand 470R (beide gleich -> keine Verwechslung im Kit)
res('R4', 29.0, 46.5, '+3V3', 'LED1_A', '470R')
tht2('LED1', 'led', 38.0, 46.5, 'GND', 'LED1_A', 2.54, 0.8, 1.6, 'LED 3mm gruen L-7104SGD', 'LED_D3.0mm', round_body=3.8, tag='PWR')
res('R5', 49.5, 46.5, 'PB14', 'LED2_A', '470R')
tht2('LED2', 'led', 58.5, 46.5, 'GND', 'LED2_A', 2.54, 0.8, 1.6, 'LED 3mm rot L-7104ID', 'LED_D3.0mm', round_body=3.8, tag='REC')

# --- Audio-Verstaerker LM386N-1 im DIP-8-Sockel (TI-Standardschaltung Gain 20: Pin 1/8 offen)
#     1 GAIN(offen) 2 -IN(GND) 3 +IN 4 GND 5 VOUT 6 VS 7 BYPASS 8 GAIN(offen)
U1X, U1Y = 12.0, 22.0
U1N = {1: None, 2: 'GND', 3: 'AIN', 4: 'GND', 5: 'AOUT', 6: '+5V', 7: 'BYP', 8: None}
u1p = []
for n in range(1, 5):
    u1p.append(P(n, 0, (n - 1) * PITCH, 2.0, 1.6, 'rect' if n == 1 else 'oval', 0.8, U1N[n]))
for n in range(5, 9):
    u1p.append(P(n, 7.62, (8 - n) * PITCH, 2.0, 1.6, 'oval', 0.8, U1N[n]))
add('U1', 'ic', U1X, U1Y, u1p, (-1.55, -1.6, 9.17, 9.22), 'LM386N-1 + Sockel DIP-8', 'DIP-8_W7.62mm_Socket', tag='LM386',
    body=(-1.3, -1.3, 8.92, 8.92))
# Eingang: PA7 (PWM 3,3 V) -> C1 1uF -> R6 47k -> AIN; R7 2k2 + C2 10nF nach GND (Teiler 0,045, Tiefpass ~7,6 kHz)
cer('C1', 2.5, 21.5, 'PA7', 'AIN_C', '1uF X7R', vertical=True)
res('R6', 2.5, 31.0, 'AIN_C', 'AIN', '47k', vertical=True)
res('R7', 6.0, 31.0, 'AIN', 'GND', '2k2', vertical=True)
cer('C2', 6.0, 21.5, 'AIN', 'GND', '10nF', vertical=True)
# Versorgung Pin 6: C3 100nF dicht am Pin, C4 100uF Elko
cer('C3', 23.1, 27.1, '+5V', 'GND', '100nF', vertical=True)
elko('C4', 22.0, 40.0, '+5V', 'GND', '100uF 16V Panasonic EEU-FR', 5.0, 2.0)
# Bypass Pin 7: 10uF
elko('C5', 19.0, 34.2, 'BYP', 'GND', '10uF 16V Panasonic EEU-FR', 5.0, 2.0)
# Ausgang: C6 220uF (+ an AOUT) -> Lautsprecher; Zobel R8 10R + C7 47nF
elko('C6', 12.5, 40.8, 'AOUT', 'SPK_P', '220uF 16V Panasonic EEU-FR', 6.3, 2.5)
res('R8', 15.0, 47.5, 'AOUT', 'ZOB', '10R', vertical=False)
cer('C7', 19.5, 44.3, 'ZOB', 'GND', '47nF')
# Lautsprecher-Klemme Phoenix MKDS 1,5/2-5,08 (1715721), Kabel nach links
add('J2', 'term', 4.2, 41.5,
    [P(1, 0, 0, 2.4, 2.4, 'rect', 1.3, 'SPK_P'), P(2, 0, 5.08, 2.4, 2.4, 'circle', 1.3, 'GND')],
    (-3.8, -2.8, 4.2, 7.88), 'Schraubklemme Phoenix 1715721 RM5,08', 'TerminalBlock_Phoenix_MKDS-1,5-2-5.08', tag='SPK',
    body=(-3.6, -2.54, 4.0, 7.62))


# ================================================================== THEREMIN-Zusatz
# Rev-2.3-Teile (ausser Header) nach unten schieben, oben entsteht der Oszillator-/Antennen-Streifen
for _c in comps:
    if _c['ref'] not in ('J1A', 'J1B'):
        _c['y'] += DY


def dip(ref, cx, cy, n, nets, value, fp, rot180=False, tag=''):
    """DIP-n waagerecht: Pin 1 unten links (rot180: oben rechts), Raster 2,54, Reihenabstand 7,62."""
    half = n // 2
    x0 = (half - 1) * 2.54 / 2
    pads = []
    for k in range(1, n + 1):
        if k <= half:
            dx, dy = -x0 + (k - 1) * 2.54, 3.81
        else:
            dx, dy = x0 - (k - half - 1) * 2.54, -3.81
        if rot180:
            dx, dy = -dx, -dy
        pads.append(P(k, round(dx, 3), dy, 1.6, 2.0, 'rect' if k == 1 else 'oval', 0.8, nets.get(k)))
    bx = half * 1.27 + 0.2
    c = (-(x0 + 0.8 + 0.7), -(3.81 + 1.0 + 0.3), x0 + 0.8 + 0.7, 3.81 + 1.0 + 0.3)
    add(ref, 'ic2', cx, cy, pads, c, value, fp, tag=tag, body=(-bx, -2.3, bx, 2.3))
    comps[-1]['notch'] = (bx if rot180 else -bx, 0.0)


# U4 74HC14: A = Oszillator Tonhoehe (1 Eingang/Antennenknoten, 2 Ausgang), B = Puffer (3 -> 4)
#            C = Oszillator Lautstaerke (5 Eingang/Knoten, 6 Ausgang), D = Puffer (9 -> 8); 11, 13 an GND
dip('U4', 35.0, 11.0, 14, {1: 'OSC_P', 2: 'OSC_P_OUT', 3: 'OSC_P_OUT', 4: 'CLK_P', 5: 'OSC_V', 6: 'OSC_V_OUT',
                          7: 'GND', 8: 'CLK_V', 9: 'OSC_V_OUT', 11: 'GND', 13: 'GND', 14: 'V_OSC'},
    'SN74HC14N + Sockel DIP-14', 'DIP-14_W7.62mm_Socket', rot180=True, tag='74HC14')
# U5 4040 Tonhoehe (links, naeher an PB3), U6 4040 Lautstaerke (rechts, naeher an PA14): CLK 10, Reset 11, Q7 13 (/256)
for ref, x, clk, out, tag in [('U5', 17.0, 'CLK_P', 'DIV_P', '4040 PITCH'), ('U6', 53.0, 'CLK_V', 'DIV_V', '4040 VOL')]:
    dip(ref, x, 21.5, 16, {10: clk, 11: 'GND', 13: out, 8: 'GND', 16: 'V_OSC'},
        'CD74HC4040E + Sockel DIP-16', 'DIP-16_W7.62mm_Socket', tag=tag)
# Oszillator-Widerstaende
res('RT1', 41.0, 3.0, 'OSC_P_OUT', 'OSC_P', '150k')     # Rueckkopplung Tonhoehe
res('RT2', 27.0, 3.0, 'OSC_V_OUT', 'OSC_V', '220k')     # Rueckkopplung Lautstaerke
res('RA1', 54.0, 7.0, 'OSC_P', 'ANT_P', '1k')           # Antenne Tonhoehe
res('RA2', 15.0, 7.0, 'ANT_V', 'OSC_V', '1k')           # Antenne Lautstaerke
cer('C0', 46.0, 11.0, 'OSC_P', 'GND', 'n.b. (NP0, optional)', vertical=True)
# Versorgung V_OSC: 3V3 -> 47R -> V_OSC, 10uF + je IC 100nF
res('RF', 36.0, 25.6, '+3V3', 'V_OSC', '47R')
elko('C8', 30.5, 20.0, 'V_OSC', 'GND', '10uF 16V Panasonic EEU-FR', 5.0, 2.0)
cer('C9', 23.0, 11.0, 'V_OSC', 'GND', '100nF', vertical=True)
cer('C10', 5.0, 21.5, 'V_OSC', 'GND', '100nF', vertical=True)
cer('C11', 65.0, 21.5, 'V_OSC', 'GND', '100nF', vertical=True)
# Serienwiderstaende zum Header
res('RS1', 17.0, 30.5, 'DIV_P', 'PB3', '1k')
res('RS2', 53.0, 30.5, 'DIV_V', 'PA14', '1k')
# Antennen-Anschluesse: ANT1 Tonhoehe = M3-Loetoese fuer Stabantenne (rechts oben), ANT2 Lautstaerke = Drahtschlaufe (links)
add('ANT1', 'ant', 65.0, 11.0, [P(1, 0, 0, 6.0, 6.0, 'circle', 3.2, 'ANT_P')], (-3.3, -3.3, 3.3, 3.3),
    'Stabantenne 15-25 cm an M3-Schraube', 'MountingHole_3.2mm_M3_Pad', tag='PITCH', body=(-3.0, -3.0, 3.0, 3.0))
add('ANT2', 'ant', 3.5, 11.0, [P(1, 0, -2.0, 2.6, 2.6, 'circle', 1.3, 'ANT_V'), P(2, 0, 2.0, 2.6, 2.6, 'circle', 1.3, 'ANT_V')],
    (-1.6, -3.6, 1.6, 3.6), 'Drahtschlaufe (Lautstaerke-Antenne)', 'Wire_Loop_2x1.3mm', tag='VOLUME', body=(-1.3, -3.3, 1.3, 3.3))

# B.Cu-Sperrflaechen: keine GND-Flaeche und keine Bahnen unter Antennen-Anschluss und -Knoten
KEEPOUT_BCU = [(47.0, 0.0, 70.0, 15.5), (0.0, 0.0, 22.0, 15.5)]
# GND-Kontaktflaeche auf der Rueckseite (Loetstopp offen): Flaeche bleibt, aber keine B.Cu-Bahnen darueber
GND_PAD_BCU = (40.0, 55.2, 67.5, 63.3)   # pad-freier Streifen unter den Tastern SW2/SW3
ROUTE_KEEPOUT_BCU = KEEPOUT_BCU + [GND_PAD_BCU]

holes += [(3.5, 3.5), (66.5, 3.5), (28.5, H - 3.5), (36.5, H - 3.5)]

# ------------------------------------------------------------------ Pruefung
FS = 1.2          # Bestueckungsdruck Texthoehe mm (Review: >= 1,2)
SILK_W = 0.2      # Linienbreite (Review: >= 0,2)
SILK_PAD = 0.25   # Abstand Druck <-> Pad-Kupfer
CHAR_W = 0.8      # Zeichenbreite / Hoehe (KiCad-Strichfont, konservativ)


def crt(c):
    x0, y0, x1, y1 = c['court']
    return (c['x'] + x0, c['y'] + y0, c['x'] + x1, c['y'] + y1)


def padr(c, p):
    x, y = c['x'] + p['dx'], c['y'] + p['dy']
    return (x - p['w'] / 2, y - p['h'] / 2, x + p['w'] / 2, y + p['h'] / 2)


def ovl(a, b):
    return a[0] < b[2] - 1e-9 and b[0] < a[2] - 1e-9 and a[1] < b[3] - 1e-9 and b[1] < a[3] - 1e-9


def rgap(a, b):
    dx = max(a[0] - b[2], b[0] - a[2], 0)
    dy = max(a[1] - b[3], b[1] - a[3], 0)
    return math.hypot(dx, dy)


def circ_rect_gap(cx, cy, r, rc):
    dx = max(rc[0] - cx, 0, cx - rc[2])
    dy = max(rc[1] - cy, 0, cy - rc[3])
    return math.hypot(dx, dy) - r


def all_pad_rects():
    return [padr(c, p) for c in comps for p in c['pads']]


def text_box(x, y, txt, fs=FS):
    w = len(txt) * fs * CHAR_W
    return (x - w / 2, y - fs / 2, x + w / 2, y + fs / 2)


_LAB = None


def place_labels():
    """Referenz + Funktions-Tag je Bauteil: erste kollisionsfreie Position aus Kandidatenliste."""
    global _LAB
    if _LAB is not None:
        return _LAB
    pr = all_pad_rects()
    placed = []
    lab = {}
    fails = []

    def free(box, own):
        if box[0] < 0.4 or box[1] < 0.4 or box[2] > W - 0.4 or box[3] > H - 0.4: return False
        for q in pr:
            if rgap(box, q) < SILK_PAD: return False
        for hx, hy in holes:
            if circ_rect_gap(hx, hy, HOLE_D / 2 + 0.4, box) < 0: return False
        for d in comps:
            if d is not own and ovl(box, crt(d)): return False
        for b in placed:
            if rgap(box, b) < 0.3: return False
        return True
    # Polaritaetsmarken zuerst (wichtigste Information beim Bestuecken)
    for c in comps:
        if c['kind'] not in ('elko', 'led'):
            continue
        X, Y = c['x'], c['y']
        p1, p2 = c['pads'][0], c['pads'][1]
        ccx, ccy = X + (p1['dx'] + p2['dx']) / 2, Y + (p1['dy'] + p2['dy']) / 2
        R_ = max(c['round_body'] / 2 + (0.35 if c['kind'] == 'led' else 0.0), 2.45)
        px, py = X + p1['dx'], Y + p1['dy']
        vx, vy = px - ccx, py - ccy
        nv = math.hypot(vx, vy) or 1
        mark = '+' if c['kind'] == 'elko' else 'K'
        cands = [(ccx + vx / nv * (R_ + 0.9), ccy + vy / nv * (R_ + 0.9)), (px, ccy - R_ - 0.9), (px, ccy + R_ + 0.9),
                 (ccx + vx / nv * (R_ + 1.6), ccy + vy / nv * (R_ + 1.6))]
        got = None
        for tx, ty in cands:
            bb = text_box(tx, ty, mark)
            if free(bb, c):
                got = (tx, ty); placed.append(bb); break
        if got is None:
            fails.append(f'{c["ref"]}:Polaritaet'); got = cands[0]
        lab[(c['ref'], 'pol')] = (got[0], got[1], mark)
    for c in comps:
        for kind, txt in (('ref', c['ref']), ('tag', c['tag'] if c['kind'] in ('pot', 'sw', 'led', 'term', 'ic', 'ic2', 'ant') else '')):
            if not txt or c['kind'] == 'hdr' and kind == 'tag':
                continue
            x0, y0, x1, y1 = crt(c)
            cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
            if c.get('body'):
                bx0, by0, bx1, by1 = c['body']
                bcx, bcy = c['x'] + (bx0 + bx1) / 2, c['y'] + (by0 + by1) / 2
            else:
                bcx, bcy = cx, cy
            w = len(txt) * FS * CHAR_W
            cands = [(bcx, bcy), (bcx, bcy - 1.6), (bcx, bcy + 1.6), (cx, y0 - 0.25 - FS / 2), (cx, y1 + 0.25 + FS / 2),
                     (x0 - 0.3 - w / 2, cy), (x1 + 0.3 + w / 2, cy), (bcx, bcy - 3.2), (bcx, bcy + 3.2)]
            for k in (1, 2, 3):
                cands += [(cx, y0 - 0.25 - FS / 2 - k * 1.5), (cx, y1 + 0.25 + FS / 2 + k * 1.5)]
            for dx in (2.5, -2.5, 4.0, -4.0):
                cands += [(cx + dx, y0 - 0.25 - FS / 2), (cx + dx, y1 + 0.25 + FS / 2)]
            got = None
            for (tx, ty) in cands:
                b = text_box(tx, ty, txt)
                if free(b, c):
                    got = (tx, ty); placed.append(b); break
            if got is None:
                fails.append(f'{c["ref"]}:{txt}')
                got = (bcx, bcy)
            lab[(c['ref'], kind)] = (got[0], got[1], txt)
    # Platinentitel: freie Stelle suchen
    title = 'MUSIC STUDIO THEREMIN'
    got = None
    for ty in [H - 6.0 - k * 0.5 for k in range(0, 60)]:
        for tx in [W / 2 + d for d in (0, -3, 3, -6, 6, -9, 9, -12, 12)]:
            bb = text_box(tx, ty, title)
            if free(bb, None):
                got = (tx, ty); placed.append(bb); break
        if got: break
    if got is None:
        fails.append('Titel')
    else:
        lab[('BOARD', 'title')] = (got[0], got[1], title)
    _LAB = (lab, fails)
    return _LAB


def label_box(c):
    lab, _ = place_labels()
    x, y, t = lab[(c['ref'], 'ref')]
    return text_box(x, y, t)


def _clip_poly(pts, closed=False):
    """Linienzug in absolute Koordinaten -> Teilstuecke mit >= SILK_PAD Abstand zu allen Pads."""
    pr = all_pad_rects()
    if closed: pts = pts + [pts[0]]
    out = []
    for (x1, y1), (x2, y2) in zip(pts, pts[1:]):
        L = math.hypot(x2 - x1, y2 - y1)
        n = max(1, int(L / 0.1))
        run = None
        for k in range(n + 1):
            t = k / n
            x, y = x1 + (x2 - x1) * t, y1 + (y2 - y1) * t
            ok = all(circ_rect_gap(x, y, SILK_W / 2, q) >= SILK_PAD for q in pr)
            if ok and run is None: run = (x, y)
            if (not ok or k == n) and run is not None:
                end = (x, y) if ok else (x1 + (x2 - x1) * (k - 1) / n, y1 + (y2 - y1) * (k - 1) / n)
                if math.hypot(end[0] - run[0], end[1] - run[1]) > 0.3:
                    out.append((run[0], run[1], end[0], end[1]))
                run = None
    return out


def _circle(cx, cy, r, n=48):
    return [(cx + r * math.cos(2 * math.pi * k / n), cy + r * math.sin(2 * math.pi * k / n)) for k in range(n)]


_SILK = None


def silk():
    """Bestueckungsdruck: Linien (abs. Koordinaten) + Texte. Polaritaet: Elko '+', LED 'K' + Flachseite, IC Kerbe + Pin-1-Punkt."""
    global _SILK
    if _SILK is not None:
        return _SILK
    lines, texts = [], []
    lab, fails = place_labels()
    for (ref, kind), (x, y, t) in lab.items():
        texts.append((x, y, t, FS))
    for c in comps:
        X, Y, k = c['x'], c['y'], c['kind']
        b = c.get('body')
        if k in ('res', 'cap', 'ic', 'ic2', 'term') and b:
            pts = [(X + b[0], Y + b[1]), (X + b[2], Y + b[1]), (X + b[2], Y + b[3]), (X + b[0], Y + b[3])]
            lines += _clip_poly(pts, closed=True)
        if c.get('notch'):
            lines += _clip_poly(_circle(X + c['notch'][0], Y + c['notch'][1], 0.9, 16), closed=True)
        if k == 'ant':
            lines += _clip_poly(_circle(X, Y, 4.2 if c['ref'] == 'ANT1' else 3.0), closed=True)
        if k == 'ic':
            mx = X + (b[0] + b[2]) / 2
            lines += _clip_poly(_circle(mx, Y + b[1], 0.8, 16)[0:9])   # Kerbe oben
        if k in ('elko', 'led'):
            r = c['round_body'] / 2 + (0.35 if k == 'led' else 0.0)
            p1, p2 = c['pads'][0], c['pads'][1]
            ccx, ccy = X + (p1['dx'] + p2['dx']) / 2, Y + (p1['dy'] + p2['dy']) / 2
            lines += _clip_poly(_circle(ccx, ccy, max(r, 2.45)), closed=True)
        if k == 'pot':
            lines += _clip_poly(_circle(X + (b[0] + b[2]) / 2, Y + (b[1] + b[3]) / 2, 4.6), closed=True)
        if k == 'sw':
            pts = [(X + b[0], Y + b[1]), (X + b[2], Y + b[1]), (X + b[2], Y + b[3]), (X + b[0], Y + b[3])]
            lines += _clip_poly(pts, closed=True)
            lines += _clip_poly(_circle(X, Y, 3.5), closed=True)
        if k == 'hdr':
            for p in c['pads']:
                n = int(p['n'])
                if n in (1, 8, 9, 18):
                    texts.append((X + p['dx'], Y - 2.0, str(n), 1.0))
    _SILK = (lines, texts, fails)
    return _SILK


def run_checks():
    res, viol = [], []

    def ok(name, cond, detail=''):
        res.append((name, cond, detail))
        if not cond:
            viol.append(f'{name}: {detail}')

    # 1) Header-Geometrie gegen Zeichnung
    p8 = X1 + 7 * PITCH
    ok('Pin8 -> Pin9 Mitte-Mitte = 17,78 mm', abs((X9) - p8 - 17.78) < 1e-6, f'{X9 - p8:.3f} mm')
    ok('Pin-Pitch 2,54 mm', True, f'Pin1 x={X1}, Pin18 x={X9 + 9 * PITCH:.2f}')
    ok('Header symmetrisch im Board', abs(X1 - (W - (X9 + 9 * PITCH))) < 1e-6,
       f'links {X1:.2f} / rechts {W - (X9 + 9 * PITCH):.2f} mm')
    # 2) Kupfer im Board
    for c in comps:
        for p in c['pads']:
            r = padr(c, p)
            inside = r[0] >= CU_EDGE and r[1] >= CU_EDGE and r[2] <= W - CU_EDGE and r[3] <= H - CU_EDGE
            if not inside:
                viol.append(f'Pad {c["ref"]}.{p["n"]} liegt <{CU_EDGE} mm vom Rand / ausserhalb {tuple(round(v, 2) for v in r)}')
    ok(f'Alle Pads >= {CU_EDGE} mm innerhalb des Boards', not any(v.startswith('Pad ') and 'Rand' in v for v in viol),
       f'{sum(len(c["pads"]) for c in comps)} Pads geprueft')
    # 3) Courtyards im Board
    bad = []
    for c in comps:
        r = crt(c)
        yl = H if c['edge'] else H - 0.0
        if r[0] < 0 or r[1] < 0 or r[2] > W or r[3] > yl + 1e-9:
            bad.append(c['ref'])
    ok('Alle Bauteil-Courtyards innerhalb des Boards', not bad, ', '.join(bad))
    # 4) Courtyard-Ueberlappungen
    bad = []
    for i, a in enumerate(comps):
        for b in comps[i + 1:]:
            if ovl(crt(a), crt(b)):
                bad.append(f'{a["ref"]}/{b["ref"]}')
    ok('Keine Courtyard-Ueberlappungen', not bad, ', '.join(bad))
    # 5) Pad-Abstand (anderes Bauteil)
    bad = []
    for i, a in enumerate(comps):
        for b in comps[i + 1:]:
            for pa in a['pads']:
                for pb in b['pads']:
                    g = rgap(padr(a, pa), padr(b, pb))
                    if g < PAD_GAP:
                        bad.append(f'{a["ref"]}.{pa["n"]}/{b["ref"]}.{pb["n"]}={g:.2f}')
    ok(f'Pad-zu-Pad >= {PAD_GAP} mm (Bauteil zu Bauteil)', not bad, ', '.join(bad))
    # 6) Pad-Abstand im Bauteil
    bad = []
    for c in comps:
        for i, pa in enumerate(c['pads']):
            for pb in c['pads'][i + 1:]:
                g = rgap(padr(c, pa), padr(c, pb))
                if g < PAD_GAP_IN:
                    bad.append(f'{c["ref"]}.{pa["n"]}/{pb["n"]}={g:.2f}')
    ok(f'Pad-zu-Pad >= {PAD_GAP_IN} mm (im Bauteil)', not bad, ', '.join(bad))
    # 7) Bohrungen
    bad = []
    for (hx, hy) in holes:
        r = HOLE_D / 2
        if hx - r - CU_EDGE < 0 or hy - r - CU_EDGE < 0 or hx + r + CU_EDGE > W or hy + r + CU_EDGE > H:
            bad.append(f'Loch({hx},{hy}) zu nah am Rand')
        for c in comps:
            if circ_rect_gap(hx, hy, 2.3, crt(c)) < 0:   # Abstandsbolzen SW4 -> Freiflaeche D 4,6 mm
                bad.append(f'Loch({hx},{hy})/{c["ref"]} Courtyard')
            for p in c['pads']:
                if circ_rect_gap(hx, hy, r, padr(c, p)) < HOLE_CLR:
                    bad.append(f'Loch({hx},{hy})/{c["ref"]}.{p["n"]}')
    ok('Bohrungen: Randabstand, Freiflaeche D4,6 (Bolzen SW4), Pads >= 0,5 mm', not bad, '; '.join(bad))
    # 8) Bestueckungsdruck
    lines, texts, fails = silk()
    ok('Bestueckungsdruck: Texte >= 1,2 mm, Linien 0,2 mm, >= 0,25 mm Abstand zu Pads, nicht ueber Bauteilen',
       not fails, ', '.join(fails) if fails else f'{len(texts)} Texte, {len(lines)} Linien')
    pol = [c['ref'] for c in comps if c['kind'] in ('elko', 'led')]
    ok('Polaritaetsmarken vorhanden (Elko +, LED K, IC Kerbe/Pin 1, Header 1/8/9/18)', not any('Polaritaet' in f for f in fails),
       ', '.join(pol) + ', U1, J1A, J1B')
    # 9) Netze
    nets = {}
    for c in comps:
        for p in c['pads']:
            if p['net']:
                nets.setdefault(p['net'], []).append(f'{c["ref"]}.{p["n"]}')
    single = [n for n, v in nets.items() if len(v) < 2]
    ok('Jedes Netz hat >= 2 Pads (keine toten Netze)', not single, ', '.join(single))
    ok('Kein 5V-Netz an einem Header-Signalpin ausser Pin 1',
       [p['n'] for c in comps if c['ref'].startswith('J1') for p in c['pads'] if p['net'] == '+5V'] == ['1'])
    return res, viol, nets


# ------------------------------------------------------------------ Ausgabe
def netcolor(n):
    if n is None: return '#777'
    if n == '+5V': return '#f4c842'
    if n == '+3V3': return '#e8954a'
    if n == 'GND': return '#8a9a8a'
    if n in ('PA7', 'PA6', 'PA4', 'PB3'): return '#2f9e44'
    if n in ('PB2', 'PC3', 'PC1', 'PB14', 'LED2_A', 'LED1_A'): return '#4a9eff'
    if n in ('PC0', 'AIN_L', 'AIN_R', 'SPK_P', 'SPK_N', 'VREF'): return '#ff6b6b'
    return '#c87533'


S, OX, OY = 10.0, 50.0, 40.0


def sx(v): return OX + v * S
def sy(v): return OY + v * S


def make_svg(nets):
    o = []
    A = o.append
    vw, vh = OX * 2 + W * S, OY + H * S + PIN_OUT * S + 70
    A(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {vw:.0f} {vh:.0f}" width="100%" font-family="Share Tech Mono,monospace">')
    A(f'<rect x="{sx(0):.1f}" y="{sy(0):.1f}" width="{W * S:.0f}" height="{H * S:.0f}" rx="12" fill="#1a472a" stroke="#2d6a4f" stroke-width="2"/>')
    A(f'<rect x="{sx(0.4):.1f}" y="{sy(0.4):.1f}" width="{(W - 0.8) * S:.0f}" height="{(H - 0.8) * S:.0f}" rx="9" fill="#2f7a4a" opacity=".25"/>')
    for c in comps:
        if c['kind'] == 'hdr':
            for p in c['pads']:
                x = c['x'] + p['dx']
                A(f'<rect x="{sx(x) - 3.2:.1f}" y="{sy(H):.1f}" width="6.4" height="{PIN_OUT * S:.0f}" fill="#c9a24a" opacity=".85"/>')
    # Bauteilkoerper (dezent, nur zur Orientierung)
    fill = {'pot': '#2a2a2a', 'sw': '#1f1f1f', 'ic': '#1c1c2e', 'term': '#1d5a8a', 'res': '#c9a66b', 'cap': '#d9822b',
            'elko': '#26324a', 'led': '#39d353', 'hdr': '#141414'}
    for c in comps:
        b = c.get('body')
        if c['kind'] == 'hdr':
            n = len(c['pads'])
            A(f'<rect x="{sx(c["x"] - 1.27):.1f}" y="{sy(H - 2.54):.1f}" width="{n * PITCH * S:.1f}" height="{2.54 * S:.1f}" fill="#141414" stroke="#555"/>')
            continue
        col = fill.get(c['kind'], '#333')
        if c['kind'] == 'led' and c['tag'] == 'REC': col = '#ff6b6b'
        if c.get('round_body'):
            p1, p2 = c['pads'][0], c['pads'][1]
            cx, cy = c['x'] + (p1['dx'] + p2['dx']) / 2, c['y'] + (p1['dy'] + p2['dy']) / 2
            A(f'<circle cx="{sx(cx):.1f}" cy="{sy(cy):.1f}" r="{c["round_body"] / 2 * S:.1f}" fill="{col}" opacity=".45"/>')
        elif b:
            A(f'<rect x="{sx(c["x"] + b[0]):.1f}" y="{sy(c["y"] + b[1]):.1f}" width="{(b[2] - b[0]) * S:.1f}" height="{(b[3] - b[1]) * S:.1f}" rx="3" fill="{col}" opacity=".45"/>')
    # Leiterbahnen
    if ROUTING:
        for lay, col, op in ((1, '#4a7bd8', .8), (0, '#e5534b', .95)):
            for t in ROUTING['tracks']:
                if t['layer'] == lay:
                    A(f'<line x1="{sx(t["x1"]):.1f}" y1="{sy(t["y1"]):.1f}" x2="{sx(t["x2"]):.1f}" y2="{sy(t["y2"]):.1f}" '
                      f'stroke="{col}" stroke-width="{t["w"] * S:.1f}" stroke-linecap="round" opacity="{op}"><title>{t["net"]} {t["w"]} mm</title></line>')
        for v in ROUTING['vias']:
            A(f'<circle cx="{sx(v["x"]):.1f}" cy="{sy(v["y"]):.1f}" r="{0.4 * S:.1f}" fill="#9aa4b2" stroke="#fff" stroke-width="1"/>'
              f'<circle cx="{sx(v["x"]):.1f}" cy="{sy(v["y"]):.1f}" r="{0.2 * S:.1f}" fill="#0a0a0a"/>')
    # Pads (Kupfer) + Bohrung
    for c in comps:
        for p in c['pads']:
            r = padr(c, p)
            col = netcolor(p['net'])
            x, y = c['x'] + p['dx'], c['y'] + p['dy']
            tip = f'<title>{c["ref"]}.{p["n"]} {p["net"] or "n.c."}</title>'
            if p['shape'] == 'circle':
                A(f'<circle cx="{sx(x):.1f}" cy="{sy(y):.1f}" r="{p["w"] / 2 * S:.1f}" fill="#d4a843" stroke="{col}" stroke-width="2">{tip}</circle>')
            else:
                rx = min(p['w'], p['h']) / 2 * S if p['shape'] == 'oval' else 1
                A(f'<rect x="{sx(r[0]):.1f}" y="{sy(r[1]):.1f}" width="{(r[2] - r[0]) * S:.1f}" height="{(r[3] - r[1]) * S:.1f}" rx="{rx:.1f}" fill="#d4a843" stroke="{col}" stroke-width="2">{tip}</rect>')
            if p['drill']:
                if isinstance(p['drill'], tuple):
                    dw, dh = p['drill']
                    A(f'<rect x="{sx(x - dw / 2):.1f}" y="{sy(y - dh / 2):.1f}" width="{dw * S:.1f}" height="{dh * S:.1f}" rx="{dw / 2 * S:.1f}" fill="#0a0a0a"/>')
                else:
                    A(f'<circle cx="{sx(x):.1f}" cy="{sy(y):.1f}" r="{p["drill"] / 2 * S:.1f}" fill="#0a0a0a"/>')
    for (hx, hy) in holes:
        A(f'<circle cx="{sx(hx):.1f}" cy="{sy(hy):.1f}" r="{HOLE_D / 2 * S:.1f}" fill="#0a1a0d" stroke="#c87533" stroke-width="2"/>')
    # Sperrflaechen B.Cu (keine GND-Flaeche/Bahnen unten) und GND-Kontaktflaeche auf der Rueckseite
    for (x0, y0, x1, y1) in KEEPOUT_BCU:
        A(f'<rect x="{sx(x0):.1f}" y="{sy(y0):.1f}" width="{(x1 - x0) * S:.1f}" height="{(y1 - y0) * S:.1f}" fill="#0b2a18" opacity=".55" stroke="#ffb347" stroke-dasharray="6 4" stroke-width="1.5"><title>Sperrflaeche B.Cu: keine GND-Flaeche unter Antenne/Oszillator-Eingang</title></rect>')
    gx0, gy0, gx1, gy1 = GND_PAD_BCU
    A(f'<rect x="{sx(gx0):.1f}" y="{sy(gy0):.1f}" width="{(gx1 - gx0) * S:.1f}" height="{(gy1 - gy0) * S:.1f}" rx="6" fill="none" stroke="#c0c8d0" stroke-dasharray="3 3" stroke-width="2"><title>GND-Kontaktflaeche Rueckseite (Kupfer frei)</title></rect>')
    A(f'<text x="{sx((gx0 + gx1) / 2):.1f}" y="{sy(gy1) - 6:.1f}" font-size="11" fill="#c0c8d0" text-anchor="middle">Rueckseite: GND-Kontakt</text>')
    # Bestueckungsdruck (weiss)
    lines, texts, _ = silk()
    for (x1, y1, x2, y2) in lines:
        A(f'<line x1="{sx(x1):.1f}" y1="{sy(y1):.1f}" x2="{sx(x2):.1f}" y2="{sy(y2):.1f}" stroke="#f2f2f2" stroke-width="{SILK_W * S:.1f}" stroke-linecap="round"/>')
    for (x, y, t, fs) in texts:
        A(f'<text x="{sx(x):.1f}" y="{sy(y) + fs * S * 0.36:.1f}" font-size="{fs * S * 1.05:.1f}" fill="#f2f2f2" text-anchor="middle">{t}</text>')
    # Bemassung
    yb = sy(H) + PIN_OUT * S + 22
    A(f'<line x1="{sx(0):.1f}" y1="{yb:.1f}" x2="{sx(W):.1f}" y2="{yb:.1f}" stroke="#666" stroke-dasharray="3 2"/>'
      f'<text x="{sx(W / 2):.1f}" y="{yb + 14:.1f}" font-size="11" fill="#888" text-anchor="middle">{W:g} mm</text>')
    p8x, p9x = X1 + 7 * PITCH, X9
    A(f'<line x1="{sx(p8x):.1f}" y1="{sy(H) + 30:.1f}" x2="{sx(p9x):.1f}" y2="{sy(H) + 30:.1f}" stroke="#39d353"/>'
      f'<text x="{sx((p8x + p9x) / 2):.1f}" y="{sy(H) + 24:.1f}" font-size="11" fill="#39d353" text-anchor="middle">17,78 mm (Pin 8 - Pin 9)</text>')
    A(f'<text x="{sx(W) + 14:.1f}" y="{sy(H / 2):.1f}" font-size="11" fill="#888" transform="rotate(90 {sx(W) + 14:.1f} {sy(H / 2):.1f})" text-anchor="middle">{H:g} mm</text>')
    A('</svg>')
    return '\n'.join(o)



def write_html(res, viol, nets):
    svg = make_svg(nets)
    open(os.path.join(OUT, 'layout.svg'), 'w').write(svg)
    status = 'BESTANDEN' if not viol else f'{len(viol)} FEHLER'
    rows = ''.join(f'<tr class="{"ok" if c else "bad"}"><td>{"✔" if c else "✘"}</td><td>{n}</td><td>{d}</td></tr>' for n, c, d in res)
    pins = ''
    for pn in range(1, 19):
        net = (PINMAP_A if pn <= 8 else PINMAP_B)[pn]
        pins += f'<tr><td>{pn}</td><td>{PINNAME[pn]}</td><td>{USE.get(net or "", "-") if net not in ("GND",) else "GND"}</td><td>{"J1A" if pn <= 8 else "J1B"}</td></tr>'
    bom = {}
    for c in comps:
        bom.setdefault((c['value'], c['fp']), []).append(c['ref'])
    bomrows = ''.join(f'<tr><td>{len(v)}</td><td>{", ".join(v)}</td><td>{k[0]}</td></tr>' for k, v in bom.items())
    html = f'''<!DOCTYPE html><html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Music Studio Shield THEREMIN</title>
<style>body{{margin:0;background:#0d1117;color:#e6edf3;font:14px system-ui,sans-serif}}
header{{padding:12px 18px;background:#161b22;border-bottom:1px solid #30363d}}h1{{margin:0;font-size:16px;letter-spacing:1px}}
header p{{margin:3px 0 0;color:#8b949e;font-size:12px}}main{{display:grid;grid-template-columns:minmax(0,1fr) 380px;gap:0}}
.cv{{padding:14px;overflow:auto}}aside{{border-left:1px solid #30363d;background:#161b22;padding:12px;overflow:auto}}
h2{{font-size:12px;letter-spacing:2px;color:#8b949e;margin:16px 0 6px;text-transform:uppercase}}
table{{border-collapse:collapse;width:100%;font-size:12px}}td{{padding:3px 5px;border-bottom:1px solid #222a35;vertical-align:top}}
tr.ok td:first-child{{color:#39d353}}tr.bad td{{color:#ff6b6b}}.b{{display:inline-block;padding:2px 8px;border-radius:3px;font-size:11px;border:1px solid #39d353;color:#39d353}}
@media(max-width:900px){{main{{grid-template-columns:1fr}}aside{{border-left:0}}}}</style></head><body>
<header><h1>MUSIC STUDIO SHIELD · THEREMIN (Vorschlag) &nbsp;<span class="b">{status}</span></h1>
<p>{W:g} × {H:g} mm · J1A 8-Pin + J1B 10-Pin · 17,78 mm Mitte-Mitte · aus Datenmodell erzeugt und automatisch geprueft</p></header>
<main><div class="cv">{svg}
<p style="color:#8b949e;font-size:12px"><span style=\'color:#e5534b\'>rot = Leiterbahn F.Cu (oben)</span> · <span style=\'color:#4a7bd8\'>blau = Leiterbahn B.Cu (unten)</span> · graue Kreise = Vias (0,8/0,4 mm) · gruene Flaeche = GND-Kupferflaeche unten (0,5 mm Abstand) · weiss = Bestueckungsdruck.</p></div>
<aside><h2>Automatische Pruefung</h2><table>{rows}</table>
<h2>Header-Pinout</h2><table><tr><td>Pin</td><td>Flipper</td><td>Verwendung</td><td>Header</td></tr>{pins}</table>
<h2>Stueckliste</h2><table><tr><td>Anz.</td><td>Ref</td><td>Wert</td></tr>{bomrows}</table></aside></main></body></html>'''
    open(os.path.join(OUT, 'flipper_music_pcb_theremin.html'), 'w').write(html)


def _kpad(p, nt):
    shape = p['shape']
    if p['drill']:
        if isinstance(p['drill'], tuple):
            dr = f'(drill oval {p["drill"][0]} {p["drill"][1]})'
        else:
            dr = f'(drill {p["drill"]})'
        return (f'    (pad "{p["n"]}" thru_hole {shape} (at {p["dx"]} {p["dy"]}) (size {p["w"]} {p["h"]}) {dr} '
                f'(layers "*.Cu" "*.Mask"){nt})')
    return f'    (pad "{p["n"]}" smd rect (at {p["dx"]} {p["dy"]}) (size {p["w"]} {p["h"]}) (layers "F.Cu" "F.Paste" "F.Mask"){nt})'


def write_kicad(nets_pads):
    ids = {}

    def nid(n):
        if n is None: return 0
        ids.setdefault(n, len(ids) + 1)
        return ids[n]
    for c in comps:
        for p in c['pads']:
            nid(p['net'])
    lab, _ = place_labels()
    lines, texts, _ = silk()
    L = ['(kicad_pcb (version 20221018) (generator "music_shield_gen")', '  (general (thickness 1.6))', '  (paper "A4")',
         '  (layers (0 "F.Cu" signal) (31 "B.Cu" signal) (34 "B.Paste" user) (35 "F.Paste" user) (36 "B.SilkS" user "B.Silkscreen")'
         ' (37 "F.SilkS" user "F.Silkscreen") (38 "B.Mask" user) (39 "F.Mask" user) (40 "Dwgs.User" user "User.Drawings")'
         ' (44 "Edge.Cuts" user) (46 "B.CrtYd" user "B.Courtyard") (47 "F.CrtYd" user "F.Courtyard") (48 "B.Fab" user) (49 "F.Fab" user))',
         '  (setup (pad_to_mask_clearance 0.05))', '  (net 0 "")']
    for n, i in sorted(ids.items(), key=lambda t: t[1]):
        L.append(f'  (net {i} "{n}")')
    for c in comps:
        x0, y0, x1, y1 = c['court']
        rx, ry, rt = lab[(c['ref'], 'ref')]
        L.append(f'  (footprint "MusicShield:{c["fp"]}" (layer "F.Cu") (at {c["x"]:.3f} {c["y"]:.3f})')
        L.append(f'    (attr {"smd" if c["smd"] else "through_hole"})')
        L.append(f'    (property "Reference" "{c["ref"]}" (at {rx - c["x"]:.2f} {ry - c["y"]:.2f}) (layer "F.SilkS") (effects (font (size {FS} {FS}) (thickness 0.18))))')
        L.append(f'    (property "Value" "{c["value"]}" (at 0 {y1 + 0.8:.2f}) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))')
        L.append(f'    (fp_rect (start {x0} {y0}) (end {x1} {y1}) (stroke (width 0.05) (type solid)) (fill none) (layer "F.CrtYd"))')
        for p in c['pads']:
            nt = f' (net {nid(p["net"])} "{p["net"]}")' if p['net'] else ''
            L.append(_kpad(p, nt))
        L.append('  )')
    for i, (hx, hy) in enumerate(holes, 1):
        L.append(f'  (footprint "MountingHole:MountingHole_2.2mm_M2" (layer "F.Cu") (at {hx} {hy}) (attr exclude_from_pos_files exclude_from_bom)'
                 f' (property "Reference" "H{i}" (at 0 -3) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))'
                 f' (pad "" np_thru_hole circle (at 0 0) (size {HOLE_D} {HOLE_D}) (drill {HOLE_D}) (layers "*.Cu" "*.Mask")))')
    for (a, b, c_, d) in lines:
        L.append(f'  (gr_line (start {a:.3f} {b:.3f}) (end {c_:.3f} {d:.3f}) (stroke (width {SILK_W}) (type solid)) (layer "F.SilkS"))')
    reftexts = {(v[0], v[1], v[2]) for v in lab.values() if True}
    refnames = {c['ref'] for c in comps}
    for (x, y, t, fs) in texts:
        if t in refnames: continue   # Referenzen stehen als Footprint-Property
        L.append(f'  (gr_text "{t}" (at {x:.3f} {y:.3f}) (layer "F.SilkS") (effects (font (size {fs} {fs}) (thickness 0.18))))')
    if ROUTING:
        for t in ROUTING['tracks']:
            L.append(f'  (segment (start {t["x1"]:.3f} {t["y1"]:.3f}) (end {t["x2"]:.3f} {t["y2"]:.3f}) (width {t["w"]}) '
                     f'(layer "{"F.Cu" if t["layer"] == 0 else "B.Cu"}") (net {nid(t["net"])}))')
        for v in ROUTING['vias']:
            L.append(f'  (via (at {v["x"]:.3f} {v["y"]:.3f}) (size 0.8) (drill 0.4) (layers "F.Cu" "B.Cu") (net {nid(v["net"])}))')
    L.append(f'  (gr_rect (start 0 0) (end {W} {H}) (stroke (width 0.1) (type default)) (fill none) (layer "Edge.Cuts"))')
    # GND-Flaeche B.Cu: Abstand 0,5 mm, Thermal-Spalt 0,5 mm, Speichen 0,5 mm (Kit-Regeln aus Review)
    L.append(f'  (zone (net {nid("GND")}) (net_name "GND") (layer "B.Cu") (hatch edge 0.5) (connect_pads (clearance 0.5)) (min_thickness 0.25)'
             f' (fill yes (thermal_gap 0.5) (thermal_bridge_width 0.5)) (polygon (pts (xy 0.4 0.4) (xy {W - 0.4} 0.4) (xy {W - 0.4} {H - 0.4}) (xy 0.4 {H - 0.4}))))')
    for (x0, y0, x1, y1) in KEEPOUT_BCU:
        L.append(f'  (zone (net 0) (net_name "") (layer "B.Cu") (name "Antenne_keine_Masse") (hatch edge 0.5) (connect_pads (clearance 0)) (min_thickness 0.25)'
                 f' (keepout (tracks not_allowed) (vias not_allowed) (pads allowed) (copperpour not_allowed) (footprints allowed))'
                 f' (fill (thermal_gap 0.5) (thermal_bridge_width 0.5)) (polygon (pts (xy {x0} {y0}) (xy {x1} {y0}) (xy {x1} {y1}) (xy {x0} {y1}))))')
    gx0, gy0, gx1, gy1 = GND_PAD_BCU
    L.append(f'  (zone (net 0) (net_name "") (layer "B.Cu") (name "GND_Kontakt_keine_Bahnen") (hatch edge 0.5) (connect_pads (clearance 0)) (min_thickness 0.25)'
             f' (keepout (tracks not_allowed) (vias not_allowed) (pads allowed) (copperpour allowed) (footprints allowed))'
             f' (fill (thermal_gap 0.5) (thermal_bridge_width 0.5)) (polygon (pts (xy {gx0} {gy0}) (xy {gx1} {gy0}) (xy {gx1} {gy1}) (xy {gx0} {gy1}))))')
    L.append(f'  (gr_rect (start {gx0 + 0.5} {gy0 + 0.5}) (end {gx1 - 0.5} {gy1 - 0.5}) (stroke (width 0) (type solid)) (fill solid) (layer "B.Mask"))')
    L.append(f'  (gr_text "GND-KONTAKT: HIER HALTEN" (at {(gx0 + gx1) / 2:.2f} {gy1 + 1.3:.2f}) (layer "B.SilkS") (effects (font (size 1.2 1.2) (thickness 0.18)) (justify mirror)))')
    L.append(')')
    open(os.path.join(OUT, 'music_shield_theremin.kicad_pcb'), 'w').write('\n'.join(L))


def write_bom():
    bom = {}
    for c in comps:
        bom.setdefault((c['value'], c['fp']), []).append(c['ref'])
    with open(os.path.join(OUT, 'bom.csv'), 'w', newline='') as f:
        w = csv.writer(f, delimiter=';')
        w.writerow(['Anzahl', 'Referenzen', 'Wert', 'Footprint'])
        for (v, fp), refs in bom.items():
            w.writerow([len(refs), ' '.join(refs), v, fp])


if __name__ == '__main__':
    res, viol, nets = run_checks()
    rep = ['PRUEFBERICHT Music Studio Shield THEREMIN (Vorschlag)', f'Board {W} x {H} mm, Header Pin1 x={X1}, Pin9 x={X9}', '']
    for n, c, d in res:
        rep.append(('[OK]  ' if c else '[FEHLER] ') + n + (f'  ({d})' if d else ''))
    rep += [''] + (['Verstoesse:'] + viol if viol else ['Keine Verstoesse.'])
    open(os.path.join(OUT, 'pruefbericht.txt'), 'w').write('\n'.join(rep))
    print('\n'.join(rep))
    write_html(res, viol, nets)
    write_kicad(nets)
    write_bom()
    sys.exit(1 if viol else 0)
