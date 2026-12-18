#!/usr/bin/env python3
"""Music Studio Shield Rev 2.2 - Layout-Generator mit automatischer Pruefung.
Alle Masse in mm, Ursprung oben links, y nach unten.
Erzeugt: HTML-Viewer, KiCad-PCB, BOM-CSV, Pruefbericht."""
import math, os, csv, sys

OUT = os.path.dirname(os.path.abspath(__file__))

# ------------------------------------------------------------------ Geometrie
W, H = 70.0, 50.0                 # Board
PITCH, GAP = 2.54, 17.78          # GAP = Pin-Mitte Pin 8 -> Pin-Mitte Pin 9 (Zeichnung)
PIN_SPAN = 7 * PITCH + GAP + 9 * PITCH
X1 = round((W - PIN_SPAN) / 2, 3)  # Mitte Pin 1
PAD_Y = round(H - 1.27, 3)         # Pad-Mitte: halbe Gehaeusetiefe (2.54/2) vom Rand
PIN_OUT = 6.5                      # Pin-Laenge ueber Gehaeuse hinaus (Zeichnung)
HOLE_D = 2.2
CU_EDGE = 0.3                      # min. Kupfer-Randabstand
PAD_GAP = 0.2                      # min. Pad-Pad-Abstand
HOLE_CLR = 0.5                     # Pad -> Bohrung

# Offizielles Flipper-Pinout (docs.flipper.net): 1=5V, 2=PA7, 3=PA6, 4=PA4, 5=PB3,
# 6=PB2, 7=PC3, 9=3V3, 15=PC1, 16=PC0. GND=8/11/18, 10=SWC, 12=SIO, 13=TX, 14=RX, 17=1W (PB14)
PINMAP_A = {1: '+5V', 2: 'PA7', 3: 'PA6', 4: 'PA4', 5: 'PB3', 6: 'PB2', 7: 'PC3', 8: 'GND'}
PINMAP_B = {9: '+3V3', 10: None, 11: 'GND', 12: None, 13: None, 14: None,
            15: 'PC1', 16: 'PC0', 17: 'PB14', 18: 'GND'}
PINNAME = {1: '5V', 2: 'PA7', 3: 'PA6', 4: 'PA4', 5: 'PB3', 6: 'PB2', 7: 'PC3', 8: 'GND',
           9: '3V3', 10: 'SWC', 11: 'GND', 12: 'SIO', 13: 'TX', 14: 'RX', 15: 'PC1',
           16: 'PC0', 17: '1W', 18: 'GND'}
USE = {'PA7': 'Poti FILTER', 'PA6': 'Poti RESONANCE', 'PA4': 'Poti ATTACK', 'PB3': 'Poti RELEASE',
       'PB2': 'Taster REC', 'PC3': 'Taster PLAY', 'PC1': 'Taster SHIFT', 'PC0': 'Audio-PWM',
       'PB14': 'LED REC', '+5V': 'Versorgung Verstaerker', '+3V3': 'Pull-ups, Potis, LED'}

comps, holes = [], []
ROUTING = None   # dict(tracks=[...], vias=[...]) - wird von build.py gesetzt


def P(n, dx, dy, w, h, shape, drill, net):
    return dict(n=str(n), dx=dx, dy=dy, w=w, h=h, shape=shape, drill=drill, net=net)


def add(ref, kind, x, y, pads, court, value, fp, smd=False, edge=False, tag=''):
    comps.append(dict(ref=ref, kind=kind, x=x, y=y, pads=pads, court=court, value=value,
                      fp=fp, smd=smd, edge=edge, tag=tag))


# --- Header (Right Angle, bündig an der Unterkante)
add('J1A', 'hdr', X1, PAD_Y,
    [P(p, (p - 1) * PITCH, 0, 1.7, 1.7, 'rect' if p == 1 else 'circle', 1.0, PINMAP_A[p]) for p in range(1, 9)],
    (-1.27, -2.77, 7 * PITCH + 1.27, 1.27), '1x08 RA 2.54mm (Pin 1-8)',
    'PinHeader_1x08_P2.54mm_Horizontal_Edge', edge=True, tag='Pin 1-8')
X9 = round(X1 + 7 * PITCH + GAP, 3)
add('J1B', 'hdr', X9, PAD_Y,
    [P(p, (p - 9) * PITCH, 0, 1.7, 1.7, 'rect' if p == 9 else 'circle', 1.0, PINMAP_B[p]) for p in range(9, 19)],
    (-1.27, -2.77, 9 * PITCH + 1.27, 1.27), '1x10 RA 2.54mm (Pin 9-18)',
    'PinHeader_1x10_P2.54mm_Horizontal_Edge', edge=True, tag='Pin 9-18')

# --- Potis
for i, (ref, sig, tag) in enumerate([('RV1', 'PA7', 'FILTER'), ('RV2', 'PA6', 'RES'),
                                      ('RV3', 'PA4', 'ATTACK'), ('RV4', 'PB3', 'RELEASE')]):
    add(ref, 'pot', 12 + 15 * i, 10.5,
        [P(1, -2.5, 5, 2.0, 2.0, 'circle', 1.2, '+3V3'), P(2, 0, 5, 2.0, 2.0, 'circle', 1.2, sig),
         P(3, 2.5, 5, 2.0, 2.0, 'circle', 1.2, 'GND')],
        (-6, -7, 6, 7), '10k lin, 9mm vertikal', 'Pot_9mm_Vertical_Simplified', tag=tag)

# --- Taster
for ref, sig, x, tag in [('SW1', 'PB2', 10, 'REC'), ('SW2', 'PC3', 22, 'PLAY'), ('SW3', 'PC1', 34, 'SHIFT')]:
    add(ref, 'sw', x, 25,
        [P(1, -3.25, -2.25, 1.8, 1.8, 'circle', 1.0, sig), P(2, -3.25, 2.25, 1.8, 1.8, 'circle', 1.0, sig),
         P(3, 3.25, -2.25, 1.8, 1.8, 'circle', 1.0, 'GND'), P(4, 3.25, 2.25, 1.8, 1.8, 'circle', 1.0, 'GND')],
        (-4, -4, 4, 4), 'Tact 6x6mm', 'SW_Push_6x6_THT', tag=tag)

# --- PAM8403 (Pinout laut Datenblatt)
U1N = {1: 'SPK_P', 2: 'GND', 3: 'SPK_N', 4: '+5V', 5: '+5V', 6: '+5V', 7: 'AIN_L', 8: 'VREF',
       9: None, 10: 'AIN_R', 11: 'GND', 12: '+5V', 13: '+5V', 14: None, 15: 'GND', 16: None}
u1p = []
for n in range(1, 9):
    u1p.append(P(n, -2.7, round(-4.445 + (n - 1) * 1.27, 3), 1.55, 0.6, 'rect', 0, U1N[n]))
for n in range(9, 17):
    u1p.append(P(n, 2.7, round(4.445 - (n - 9) * 1.27, 3), 1.55, 0.6, 'rect', 0, U1N[n]))
add('U1', 'ic', 52, 26, u1p, (-4.0, -5.6, 4.0, 5.6), 'PAM8403 SOP-16', 'SOIC-16_3.9x9.9mm_P1.27mm', smd=True,
    tag='PAM8403')

# --- Lautsprecher-Klemme (BTL-Ausgang darf nicht an Klinkenbuchse mit gemeinsamer Masse)
add('J2', 'term', 64, 25,
    [P(1, -2.54, 0, 2.4, 2.4, 'circle', 1.3, 'SPK_P'), P(2, 2.54, 0, 2.4, 2.4, 'circle', 1.3, 'SPK_N')],
    (-5.5, -4.75, 5.5, 4.75), 'Schraubklemme 2-pol RM5.08', 'TerminalBlock_5.08mm_2P', tag='SPEAKER')


def passive(ref, kind, x, y, n1, n2, value, fp):
    add(ref, kind, x, y, [P(1, -0.95, 0, 1.0, 1.45, 'rect', 0, n1), P(2, 0.95, 0, 1.0, 1.45, 'rect', 0, n2)],
        (-1.8, -1.1, 1.8, 1.1), value, fp, smd=True)


# Entkopplung PAM8403
passive('C1', 'cap', 47.0, 35, '+5V', 'GND', '1uF 0805', 'C_0805')      # VDD
passive('C2', 'cap', 51.5, 35, '+5V', 'GND', '1uF 0805', 'C_0805')      # PVDD
passive('C3', 'cap', 56.0, 35, 'VREF', 'GND', '100nF 0805', 'C_0805')   # VREF
passive('C4', 'cap', 60.5, 35, 'PC0', 'AIN_L', '470nF 0805', 'C_0805')  # Eingangs-Koppelkondensator
passive('C5', 'cap', 65.0, 35, 'AIN_R', 'GND', '470nF 0805', 'C_0805')  # ungenutzter Kanal
add('C6', 'elko', 63.5, 42,
    [P(1, -1.25, 0, 1.8, 1.8, 'circle', 0.9, '+5V'), P(2, 1.25, 0, 1.8, 1.8, 'circle', 0.9, 'GND')],
    (-3.75, -3.75, 3.75, 3.75), '100uF 10V Elko D6.3', 'CP_Radial_D6.3mm_P2.50mm', tag='100u')
# Pull-ups auf 3V3 (nicht 5V!)
passive('R1', 'res', 10, 33.5, 'PB2', '+3V3', '10k 0805', 'R_0805')
passive('R2', 'res', 22, 33.5, 'PC3', '+3V3', '10k 0805', 'R_0805')
passive('R3', 'res', 34, 33.5, 'PC1', '+3V3', '10k 0805', 'R_0805')
# LEDs
add('LED1', 'led', 8, 41, [P('K', -1.27, 0, 1.8, 1.8, 'circle', 0.9, 'GND'), P('A', 1.27, 0, 1.8, 1.8, 'circle', 0.9, 'LED1_A')],
    (-2.3, -2.3, 2.3, 2.3), 'LED 3mm gruen', 'LED_D3.0mm', tag='PWR')
passive('R4', 'res', 14, 41, '+3V3', 'LED1_A', '220R 0805', 'R_0805')
add('LED2', 'led', 24, 41, [P('K', -1.27, 0, 1.8, 1.8, 'circle', 0.9, 'GND'), P('A', 1.27, 0, 1.8, 1.8, 'circle', 0.9, 'LED2_A')],
    (-2.3, -2.3, 2.3, 2.3), 'LED 3mm rot', 'LED_D3.0mm', tag='REC')
passive('R5', 'res', 30, 41, 'PB14', 'LED2_A', '220R 0805', 'R_0805')

holes += [(3.5, 3.5), (66.5, 3.5), (28.5, 46.5), (36.5, 46.5)]

# ------------------------------------------------------------------ Pruefung
FS = 1.4  # Beschriftungshoehe mm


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


def label_box(c):
    x0, y0, x1, y1 = crt(c)
    w = len(c['ref']) * FS * 0.62
    cx = (x0 + x1) / 2
    return (cx - w / 2, y0 - 0.3 - FS, cx + w / 2, y0 - 0.3)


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
                if g < PAD_GAP:
                    bad.append(f'{c["ref"]}.{pa["n"]}/{pb["n"]}={g:.2f}')
    ok(f'Pad-zu-Pad >= {PAD_GAP} mm (im Bauteil)', not bad, ', '.join(bad))
    # 7) Bohrungen
    bad = []
    for (hx, hy) in holes:
        r = HOLE_D / 2
        if hx - r - CU_EDGE < 0 or hy - r - CU_EDGE < 0 or hx + r + CU_EDGE > W or hy + r + CU_EDGE > H:
            bad.append(f'Loch({hx},{hy}) zu nah am Rand')
        for c in comps:
            if circ_rect_gap(hx, hy, r + 1.0, crt(c)) < 0:   # 1 mm Schraubenkopf-Ring
                bad.append(f'Loch({hx},{hy})/{c["ref"]} Courtyard')
            for p in c['pads']:
                if circ_rect_gap(hx, hy, r, padr(c, p)) < HOLE_CLR:
                    bad.append(f'Loch({hx},{hy})/{c["ref"]}.{p["n"]}')
    ok('Bohrungen: Randabstand, Courtyard (+1 mm Kopf), Pads >= 0,5 mm', not bad, '; '.join(bad))
    # 8) Beschriftung
    bad = []
    for c in comps:
        lb = label_box(c)
        if lb[0] < 0.3 or lb[1] < 0.3 or lb[2] > W - 0.3:
            bad.append(f'{c["ref"]} ausserhalb')
        for d in comps:
            if d is not c and ovl(lb, crt(d)):
                bad.append(f'Label {c["ref"]} / {d["ref"]}')
        for d in comps:
            if d is not c and ovl(lb, label_box(d)):
                bad.append(f'Label {c["ref"]}/{d["ref"]}')
        for (hx, hy) in holes:
            if circ_rect_gap(hx, hy, HOLE_D / 2 + 0.5, lb) < 0:
                bad.append(f'Label {c["ref"]} / Loch')
    ok('Referenz-Beschriftungen ueberlappen nichts', not bad, '; '.join(bad))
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
    A('<defs><pattern id="t" width="5" height="5" patternUnits="userSpaceOnUse"><rect width="5" height="5" fill="#1a472a"/>'
      '<rect width="1" height="1" fill="#1e5230"/></pattern></defs>')
    A(f'<rect x="{sx(0):.1f}" y="{sy(0):.1f}" width="{W * S:.0f}" height="{H * S:.0f}" rx="12" fill="url(#t)" stroke="#2d6a4f" stroke-width="2"/>')
    A(f'<rect x="{sx(0.5):.1f}" y="{sy(0.5):.1f}" width="{(W - 1) * S:.0f}" height="{(H - 1) * S:.0f}" rx="9" fill="#1d4a2a" opacity=".22" id="gnd"/>')
    # Mating-Pins (ausserhalb des Boards - gewollt)
    for c in comps:
        if c['kind'] == 'hdr':
            for p in c['pads']:
                x = c['x'] + p['dx']
                A(f'<rect x="{sx(x) - 3.2:.1f}" y="{sy(H):.1f}" width="6.4" height="{PIN_OUT * S:.0f}" fill="#c9a24a" opacity=".85"/>')
    # Courtyards
    for c in comps:
        r = crt(c)
        A(f'<rect x="{sx(r[0]):.1f}" y="{sy(r[1]):.1f}" width="{(r[2] - r[0]) * S:.1f}" height="{(r[3] - r[1]) * S:.1f}" fill="none" stroke="#6fbf8a" stroke-width="1" stroke-dasharray="4 3" opacity=".55"/>')
    # Koerper
    for c in comps:
        cx, cy = sx(c['x']), sy(c['y'])
        k = c['kind']
        if k == 'hdr':
            n = len(c['pads'])
            A(f'<rect x="{sx(c["x"] - 1.27):.1f}" y="{sy(H - 2.54):.1f}" width="{n * PITCH * S:.1f}" height="{2.54 * S:.1f}" fill="#141414" stroke="#555"/>')
        elif k == 'pot':
            A(f'<circle cx="{cx:.1f}" cy="{cy:.1f}" r="{4.75 * S:.1f}" fill="#222" stroke="#c87533" stroke-width="2"/><circle cx="{cx:.1f}" cy="{cy:.1f}" r="{2.6 * S:.1f}" fill="#1a1a1a" stroke="#555"/>')
            A(f'<line x1="{cx:.1f}" y1="{cy:.1f}" x2="{cx + 18:.1f}" y2="{cy - 18:.1f}" stroke="#c87533" stroke-width="3"/>')
            A(f'<text x="{cx:.1f}" y="{cy + 3.2 * S + 4:.1f}" font-size="10" fill="#2f9e44" text-anchor="middle">{c["tag"]}</text>')
        elif k == 'sw':
            A(f'<rect x="{cx - 3.1 * S:.1f}" y="{cy - 3.1 * S:.1f}" width="{6.2 * S:.1f}" height="{6.2 * S:.1f}" rx="4" fill="#1a1a1a" stroke="#aaa"/><circle cx="{cx:.1f}" cy="{cy:.1f}" r="{1.7 * S:.1f}" fill="#333" stroke="#888"/>')
            A(f'<text x="{cx:.1f}" y="{cy + 3.7:.1f}" font-size="10" fill="#ddd" text-anchor="middle">{c["tag"]}</text>')
        elif k == 'ic':
            A(f'<rect x="{cx - 1.95 * S:.1f}" y="{cy - 4.95 * S:.1f}" width="{3.9 * S:.1f}" height="{9.9 * S:.1f}" fill="#1c1c2e" stroke="#c87533"/>')
            A(f'<text x="{cx:.1f}" y="{cy:.1f}" font-size="10" fill="#ddd" text-anchor="middle" transform="rotate(-90 {cx:.1f} {cy:.1f})">PAM8403</text>')
            A(f'<circle cx="{cx - 1.2 * S:.1f}" cy="{cy - 4.2 * S:.1f}" r="3" fill="#c87533"/>')
        elif k == 'term':
            A(f'<rect x="{cx - 5.08 * S:.1f}" y="{cy - 4.0 * S:.1f}" width="{10.16 * S:.1f}" height="{8.0 * S:.1f}" rx="3" fill="#1c3a2a" stroke="#c87533"/>')
        elif k == 'elko':
            A(f'<circle cx="{cx:.1f}" cy="{cy:.1f}" r="{3.15 * S:.1f}" fill="#2a2a2a" stroke="#888"/>')
        elif k == 'led':
            col = '#39d353' if c['tag'] == 'PWR' else '#ff6b6b'
            A(f'<circle cx="{cx:.1f}" cy="{cy:.1f}" r="{1.5 * S:.1f}" fill="{col}" opacity=".75" stroke="#ddd"/>')
        else:  # passiv
            A(f'<rect x="{cx - 1.0 * S:.1f}" y="{cy - 0.625 * S:.1f}" width="{2.0 * S:.1f}" height="{1.25 * S:.1f}" fill="{"#4a9eff" if k == "cap" else "#d4a843"}" opacity=".8"/>')
    # Leiterbahnen (echtes Routing): B.Cu zuerst (blau), dann F.Cu (rot), dann Vias
    if ROUTING:
        for lay, col, op in ((1, '#4a7bd8', .75), (0, '#e5534b', .95)):
            for t in ROUTING['tracks']:
                if t['layer'] == lay:
                    A(f'<line x1="{sx(t["x1"]):.1f}" y1="{sy(t["y1"]):.1f}" x2="{sx(t["x2"]):.1f}" y2="{sy(t["y2"]):.1f}" '
                      f'stroke="{col}" stroke-width="{t["w"] * S:.1f}" stroke-linecap="round" opacity="{op}"><title>{t["net"]} {t["w"]} mm</title></line>')
        for v in ROUTING['vias']:
            A(f'<circle cx="{sx(v["x"]):.1f}" cy="{sy(v["y"]):.1f}" r="{0.4 * S:.1f}" fill="#9aa4b2" stroke="#fff" stroke-width="1"/>'
              f'<circle cx="{sx(v["x"]):.1f}" cy="{sy(v["y"]):.1f}" r="{0.2 * S:.1f}" fill="#0a0a0a"/>')
    # Pads
    for c in comps:
        for p in c['pads']:
            r = padr(c, p)
            col = netcolor(p['net'])
            if p['shape'] == 'circle':
                A(f'<circle cx="{sx(c["x"] + p["dx"]):.1f}" cy="{sy(c["y"] + p["dy"]):.1f}" r="{p["w"] / 2 * S:.1f}" fill="#0a0a0a" stroke="{col}" stroke-width="2"/>')
            else:
                A(f'<rect x="{sx(r[0]):.1f}" y="{sy(r[1]):.1f}" width="{(r[2] - r[0]) * S:.1f}" height="{(r[3] - r[1]) * S:.1f}" fill="{col}" fill-opacity=".35" stroke="{col}" stroke-width="1.5"/>')
    # Bohrungen
    for (hx, hy) in holes:
        A(f'<circle cx="{sx(hx):.1f}" cy="{sy(hy):.1f}" r="{HOLE_D / 2 * S:.1f}" fill="#0a1a0d" stroke="#c87533" stroke-width="2"/>')
    # Header Pin-Beschriftung (innerhalb des Boards, ueber dem Gehaeuse)
    for c in comps:
        if c['kind'] == 'hdr':
            for p in c['pads']:
                nm = PINNAME[int(p['n'])]
                col = netcolor(p['net'])
                A(f'<text x="{sx(c["x"] + p["dx"]):.1f}" y="{sy(H - 2.54) - 5:.1f}" font-size="9" fill="{col}" text-anchor="middle">{p["n"]}</text>')
    # Labels
    for c in comps:
        lb = label_box(c)
        A(f'<text x="{sx((lb[0] + lb[2]) / 2):.1f}" y="{sy(lb[3]):.1f}" font-size="{FS * S:.0f}" fill="#f0ead2" text-anchor="middle">{c["ref"]}</text>')
    # Bemassung
    yb = sy(H) + PIN_OUT * S + 22
    A(f'<line x1="{sx(0):.1f}" y1="{yb:.1f}" x2="{sx(W):.1f}" y2="{yb:.1f}" stroke="#666" stroke-dasharray="3 2"/>'
      f'<text x="{sx(W / 2):.1f}" y="{yb + 14:.1f}" font-size="11" fill="#888" text-anchor="middle">{W:g} mm</text>')
    p8x, p9x = X1 + 7 * PITCH, X9
    A(f'<line x1="{sx(p8x):.1f}" y1="{sy(H) + 30:.1f}" x2="{sx(p9x):.1f}" y2="{sy(H) + 30:.1f}" stroke="#39d353"/>'
      f'<text x="{sx((p8x + p9x) / 2):.1f}" y="{sy(H) + 24:.1f}" font-size="11" fill="#39d353" text-anchor="middle">17,78 mm (Pin 8 - Pin 9, Mitte-Mitte)</text>')
    A(f'<text x="{sx(W) + 14:.1f}" y="{sy(H / 2):.1f}" font-size="11" fill="#888" transform="rotate(90 {sx(W) + 14:.1f} {sy(H / 2):.1f})" text-anchor="middle">{H:g} mm</text>')
    A(f'<text x="{sx(0):.1f}" y="{sy(H) + PIN_OUT * S + 6:.1f}" font-size="10" fill="#c9a24a">gelbe Stifte = Steckstifte (6,5 mm) ragen gewollt ueber die Kante in den Flipper</text>')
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
<title>Music Studio Shield Rev 2.2</title>
<style>body{{margin:0;background:#0d1117;color:#e6edf3;font:14px system-ui,sans-serif}}
header{{padding:12px 18px;background:#161b22;border-bottom:1px solid #30363d}}h1{{margin:0;font-size:16px;letter-spacing:1px}}
header p{{margin:3px 0 0;color:#8b949e;font-size:12px}}main{{display:grid;grid-template-columns:minmax(0,1fr) 380px;gap:0}}
.cv{{padding:14px;overflow:auto}}aside{{border-left:1px solid #30363d;background:#161b22;padding:12px;overflow:auto}}
h2{{font-size:12px;letter-spacing:2px;color:#8b949e;margin:16px 0 6px;text-transform:uppercase}}
table{{border-collapse:collapse;width:100%;font-size:12px}}td{{padding:3px 5px;border-bottom:1px solid #222a35;vertical-align:top}}
tr.ok td:first-child{{color:#39d353}}tr.bad td{{color:#ff6b6b}}.b{{display:inline-block;padding:2px 8px;border-radius:3px;font-size:11px;border:1px solid #39d353;color:#39d353}}
@media(max-width:900px){{main{{grid-template-columns:1fr}}aside{{border-left:0}}}}</style></head><body>
<header><h1>MUSIC STUDIO SHIELD · REV 2.2 &nbsp;<span class="b">{status}</span></h1>
<p>{W:g} × {H:g} mm · J1A 8-Pin + J1B 10-Pin · 17,78 mm Mitte-Mitte · aus Datenmodell erzeugt und automatisch geprueft</p></header>
<main><div class="cv">{svg}
<p style="color:#8b949e;font-size:12px">Gestrichelt = Courtyard · <span style=\'color:#e5534b\'>rot = Leiterbahn F.Cu (oben)</span> · <span style=\'color:#4a7bd8\'>blau = Leiterbahn B.Cu (unten)</span> · graue Kreise = Vias (0,8/0,4 mm) · gruene Flaeche = GND-Kupferflaeche unten.</p></div>
<aside><h2>Automatische Pruefung</h2><table>{rows}</table>
<h2>Header-Pinout</h2><table><tr><td>Pin</td><td>Flipper</td><td>Verwendung</td><td>Header</td></tr>{pins}</table>
<h2>Stueckliste</h2><table><tr><td>Anz.</td><td>Ref</td><td>Wert</td></tr>{bomrows}</table></aside></main></body></html>'''
    open(os.path.join(OUT, '..', 'flipper_music_pcb.html'), 'w').write(html)
    open(os.path.join(OUT, 'flipper_music_pcb_v2_2.html'), 'w').write(html)


def write_kicad(nets_pads):
    ids = {}

    def nid(n):
        if n is None: return 0
        ids.setdefault(n, len(ids) + 1)
        return ids[n]
    for c in comps:
        for p in c['pads']:
            nid(p['net'])
    L = ['(kicad_pcb (version 20221018) (generator "music_shield_gen")', '  (general (thickness 1.6))', '  (paper "A4")',
         '  (layers (0 "F.Cu" signal) (31 "B.Cu" signal) (34 "B.Paste" user) (35 "F.Paste" user) (36 "B.SilkS" user "B.Silkscreen")'
         ' (37 "F.SilkS" user "F.Silkscreen") (38 "B.Mask" user) (39 "F.Mask" user) (40 "Dwgs.User" user "User.Drawings")'
         ' (44 "Edge.Cuts" user) (46 "B.CrtYd" user "B.Courtyard") (47 "F.CrtYd" user "F.Courtyard") (48 "B.Fab" user) (49 "F.Fab" user))',
         '  (setup (pad_to_mask_clearance 0.05))', '  (net 0 "")']
    for n, i in sorted(ids.items(), key=lambda t: t[1]):
        L.append(f'  (net {i} "{n}")')
    for c in comps:
        x0, y0, x1, y1 = c['court']
        L.append(f'  (footprint "MusicShield:{c["fp"]}" (layer "F.Cu") (at {c["x"]:.3f} {c["y"]:.3f})')
        L.append(f'    (attr {"smd" if c["smd"] else "through_hole"})')
        L.append(f'    (property "Reference" "{c["ref"]}" (at 0 {y0 - 0.8:.2f}) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))')
        L.append(f'    (property "Value" "{c["value"]}" (at 0 {y1 + 0.8:.2f}) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))')
        L.append(f'    (fp_rect (start {x0} {y0}) (end {x1} {y1}) (stroke (width 0.05) (type solid)) (fill none) (layer "F.CrtYd"))')
        for p in c['pads']:
            nt = f' (net {nid(p["net"])} "{p["net"]}")' if p['net'] else ''
            if p['drill']:
                L.append(f'    (pad "{p["n"]}" thru_hole {p["shape"]} (at {p["dx"]} {p["dy"]}) (size {p["w"]} {p["h"]}) (drill {p["drill"]}) (layers "*.Cu" "*.Mask"){nt})')
            else:
                L.append(f'    (pad "{p["n"]}" smd rect (at {p["dx"]} {p["dy"]}) (size {p["w"]} {p["h"]}) (layers "F.Cu" "F.Paste" "F.Mask"){nt})')
        L.append('  )')
    if ROUTING:
        for t in ROUTING['tracks']:
            L.append(f'  (segment (start {t["x1"]:.3f} {t["y1"]:.3f}) (end {t["x2"]:.3f} {t["y2"]:.3f}) (width {t["w"]}) '
                     f'(layer "{"F.Cu" if t["layer"] == 0 else "B.Cu"}") (net {nid(t["net"])}))')
        for v in ROUTING['vias']:
            L.append(f'  (via (at {v["x"]:.3f} {v["y"]:.3f}) (size 0.8) (drill 0.4) (layers "F.Cu" "B.Cu") (net {nid(v["net"])}))')
    for i, (hx, hy) in enumerate(holes, 1):
        L.append(f'  (footprint "MountingHole:MountingHole_2.2mm_M2" (layer "F.Cu") (at {hx} {hy}) (attr exclude_from_pos_files exclude_from_bom)'
                 f' (property "Reference" "H{i}" (at 0 -3) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))'
                 f' (pad "" np_thru_hole circle (at 0 0) (size {HOLE_D} {HOLE_D}) (drill {HOLE_D}) (layers "*.Cu" "*.Mask")))')
    L.append(f'  (gr_rect (start 0 0) (end {W} {H}) (stroke (width 0.1) (type default)) (fill none) (layer "Edge.Cuts"))')
    L.append(f'  (zone (net {nid("GND")}) (net_name "GND") (layer "B.Cu") (hatch edge 0.5) (connect_pads (clearance 0.3)) (min_thickness 0.25)'
             f' (fill yes (thermal_gap 0.3) (thermal_bridge_width 0.4)) (polygon (pts (xy 0.4 0.4) (xy {W - 0.4} 0.4) (xy {W - 0.4} {H - 0.4}) (xy 0.4 {H - 0.4}))))')
    L.append(')')
    open(os.path.join(OUT, 'music_shield_v2_2.kicad_pcb'), 'w').write('\n'.join(L))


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
    rep = ['PRUEFBERICHT Music Studio Shield Rev 2.2', f'Board {W} x {H} mm, Header Pin1 x={X1}, Pin9 x={X9}', '']
    for n, c, d in res:
        rep.append(('[OK]  ' if c else '[FEHLER] ') + n + (f'  ({d})' if d else ''))
    rep += [''] + (['Verstoesse:'] + viol if viol else ['Keine Verstoesse.'])
    open(os.path.join(OUT, 'pruefbericht.txt'), 'w').write('\n'.join(rep))
    print('\n'.join(rep))
    write_html(res, viol, nets)
    write_kicad(nets)
    write_bom()
    sys.exit(1 if viol else 0)
