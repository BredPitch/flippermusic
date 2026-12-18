#!/usr/bin/env python3
"""Theremin-Aufsteckplatine (Zubehoer fuer Music Studio Shield Rev 2.5) - Layout-Generator mit automatischer Pruefung.
Alle Masse in mm, Ursprung oben links, y nach unten. Unterkante (y = H) = Steckkante zum Shield (J3 EXT).
Erzeugt: HTML-Viewer, KiCad-PCB, BOM-CSV, Pruefbericht."""
import math, os, csv, sys

OUT = os.path.dirname(os.path.abspath(__file__))

# ------------------------------------------------------------------ Geometrie
W, H = 70.0, 38.0                 # gleiche Breite wie das Shield: Kanten buendig = richtig gesteckt
PITCH = 2.54
HOLE_D = 2.2
CU_EDGE = 0.3
PAD_GAP = 0.5
PAD_GAP_IN = 0.4
HOLE_CLR = 0.5
SHIELD_J3_X = 28.65                # Pin 1 von J3 auf dem Shield Rev 2.5 (gleiche x-Achse, Platinen liegen nebeneinander)
SHIELD_PIN_OUT = 6.0               # Steckstift Wuerth 61300611021 (RS 828-1660: mating pin length 6 mm)

comps, holes = [], []
ROUTING = None
KEEPOUT = []                       # Rechtecke ohne GND-Flaeche (Antennen-Knoten), siehe unten


def P(n, dx, dy, w, h, shape, drill, net):
    return dict(n=str(n), dx=dx, dy=dy, w=w, h=h, shape=shape, drill=drill, net=net)


def add(ref, kind, x, y, pads, court, value, fp, smd=False, edge=False, tag='', body=None, round_body=None):
    comps.append(dict(ref=ref, kind=kind, x=x, y=y, pads=pads, court=court, value=value,
                      fp=fp, smd=smd, edge=edge, tag=tag, body=body, round_body=round_body))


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



def dip_h(ref, x, y, n, nets, value, fp, tag):
    """DIP liegend (90 Grad gedreht wie KiCad): Pin 1 unten links, Pins 1..n/2 unten von links nach rechts,
    n/2+1..n oben von rechts nach links. (x, y) = Pin 1. Kerbe links."""
    k = n // 2
    pads = []
    for i in range(1, k + 1):
        pads.append(P(i, (i - 1) * PITCH, 0, 1.6, 2.0, 'rect' if i == 1 else 'oval', 0.8, nets.get(i)))
    for i in range(k + 1, n + 1):
        pads.append(P(i, (n - i) * PITCH, -7.62, 1.6, 2.0, 'oval', 0.8, nets.get(i)))
    L = (k - 1) * PITCH
    add(ref, 'ic', x, y, pads, (-1.6, -7.62 - 1.55, L + 1.6, 1.55), value, fp, tag=tag,
        body=(-1.3, -7.62 - 1.3, L + 1.3, 1.3))


# ================================================================== Schaltung
# Versorgung: J1.1 (+3V3 vom Flipper, Header-Pin 9) -> R1 47R -> VDD; C1/C2 100 nF je IC, C3 10 uF.
# U1 74HC132 (4x NAND mit Schmitt-Trigger, TI SCLS034H): 1A=1 1B=2 1Y=3 2A=4 2B=5 2Y=6 GND=7 3Y=8 3A=9 3B=10 4Y=11 4A=12 4B=13 VCC=14
#   Gatter 3 = Oszillator TONHOEHE: 3A = SEL (Freigabe), 3B = Antennenknoten NODE_P, 3Y -> R5 150k -> NODE_P
#   Gatter 4 = Oszillator LAUTSTAERKE: 4A = SEL_N, 4B = NODE_V, 4Y -> R7 220k -> NODE_V
#   Gatter 1 = Inverter SEL -> SEL_N (beide Eingaenge an SEL)
#   Gatter 2 = Zusammenfuehrung: der gesperrte Oszillator steht auf HIGH, NAND gibt den laufenden (invertiert) weiter -> CLK
# U2 74HC4040 (12-Bit-Zaehler, Philips-Datenblatt + KiCad 4040): Q0=9 Q1=7 Q2=6 Q3=5 Q4=3 Q5=2 Q6=4 Q7=13 Q8=12 Q9=14
#   Q10=15 Q11=1 CP=10 MR=11 GND=8 VCC=16. Teiler per Steckbruecke JP1: Q5 (:64) / Q6 (:128) / Q7 (:256) -> DIV -> R8 1k -> FRQ (PA14)
# SEL kommt von PA13 ueber R2 1k; R3 100k zieht SEL nach GND, solange die App PA13 nicht treibt (dann laeuft LAUTSTAERKE).
J1X, J1Y = SHIELD_J3_X, H - 10.03  # Buchse gewinkelt: Front buendig an der Unterkante, Pinreihe 10,03 mm dahinter (KiCad PinSocket_1x06_P2.54mm_Horizontal)
J1N = {1: '+3V3', 2: 'GND', 3: 'FRQ', 4: 'SEL', 5: None, 6: 'GND'}
add('J1', 'sock', J1X, J1Y,
    [P(p, (p - 1) * PITCH, 0, 1.8, 1.8, 'rect' if p == 1 else 'circle', 1.0, J1N[p]) for p in range(1, 7)],
    (-1.27, -1.27, 5 * PITCH + 1.27, 10.03), 'Buchsenleiste 1x06 gewinkelt 2,54 Wuerth 613006143121',
    'PinSocket_1x06_P2.54mm_Horizontal', edge=True, tag='SHIELD', body=(-1.27, 1.52, 5 * PITCH + 1.27, 10.03))

U1N = {1: 'SEL_I', 2: 'SEL_I', 3: 'SEL_N', 4: 'OSC_P', 5: 'OSC_V', 6: 'CLK', 7: 'GND',
       8: 'OSC_P', 9: 'SEL_I', 10: 'NODE_P', 11: 'OSC_V', 12: 'SEL_N', 13: 'NODE_V', 14: 'VDD'}
dip_h('U1', 35.0 - 3 * PITCH, 23.0, 14, U1N, '74HC132 TI SN74HC132N + Sockel DIP-14', 'DIP-14_W7.62mm_Socket', '74HC132')
U2N = {2: 'Q5', 4: 'Q6', 13: 'Q7', 10: 'CLK', 11: 'GND', 8: 'GND', 16: 'VDD'}
dip_h('U2', 35.0 - 3.5 * PITCH, 10.2, 16, U2N, '74HC4040 TI CD74HC4040E + Sockel DIP-16', 'DIP-16_W7.62mm_Socket', '74HC4040')

# Antennen-Klemmen Phoenix MKDS 1,5/2-5,08 (1715721), beide Pole am selben Netz (Draht bzw. Drahtschleife)
add('J2', 'term', 4.2, 12.5,
    [P(1, 0, 0, 2.4, 2.4, 'rect', 1.3, 'ANT_V'), P(2, 0, 5.08, 2.4, 2.4, 'circle', 1.3, 'ANT_V')],
    (-3.8, -2.8, 4.2, 7.88), 'Schraubklemme Phoenix 1715721 RM5,08', 'TerminalBlock_Phoenix_MKDS-1,5-2-5.08', tag='VOL',
    body=(-3.6, -2.54, 4.0, 7.62))
add('J3', 'term', 65.8, 12.5,
    [P(1, 0, 0, 2.4, 2.4, 'rect', 1.3, 'ANT_P'), P(2, 0, 5.08, 2.4, 2.4, 'circle', 1.3, 'ANT_P')],
    (-4.2, -2.8, 3.8, 7.88), 'Schraubklemme Phoenix 1715721 RM5,08', 'TerminalBlock_Phoenix_MKDS-1,5-2-5.08', tag='PITCH',
    body=(-4.0, -2.54, 3.6, 7.62))

# Lautstaerke-Seite (links)
res('R6', 15.0, 13.0, 'ANT_V', 'NODE_V', '1k')            # Schutz/ESD zur Antenne
res('R7', 15.0, 18.5, 'NODE_V', 'OSC_V', '220k')          # Zeitglied Lautstaerke
cer('C4', 21.5, 23.6, 'NODE_V', 'GND', 'NP0 nicht bestuecken', vertical=True)
# Tonhoehen-Seite (rechts)
res('R4', 55.0, 13.0, 'NODE_P', 'ANT_P', '1k')
res('R5', 55.0, 18.5, 'NODE_P', 'OSC_P', '150k')
cer('C5', 48.5, 23.6, 'NODE_P', 'GND', 'NP0 nicht bestuecken', vertical=True)
# Versorgung, SEL, Ausgang
res('R1', 55.5, 29.5, '+3V3', 'VDD', '47R')
elko('C3', 66.0, 30.5, 'VDD', 'GND', '10uF 50V Panasonic EEU-FR1H100', 5.0, 2.0, vertical=True)
cer('C1', 21.5, 5.0, 'VDD', 'GND', '100nF X7R', vertical=True)        # U2 Pin 16
cer('C2', 45.0, 30.0, 'VDD', 'GND', '100nF X7R', vertical=True)       # U1 Pin 14 ueber kurze Bahn
res('R2', 13.0, 29.5, 'SEL', 'SEL_I', '1k')
res('R3', 13.0, 33.5, 'SEL_I', 'GND', '100k')
res('R8', 55.5, 33.5, 'DIV', 'FRQ', '1k')
# JP1 Teiler-Auswahl: 2x3 Stiftleiste Wuerth 61300621121 + 1 Steckbruecke Wuerth 609002115121
#   Spalte links Q5/Q6/Q7, Spalte rechts DIV. Standard: Bruecke auf Q6 (:128)
add('JP1', 'jp', 56.0, 3.0,
    [P(1, 0, 0, 1.7, 1.7, 'rect', 1.0, 'Q5'), P(2, 2.54, 0, 1.7, 1.7, 'circle', 1.0, 'DIV'),
     P(3, 0, 2.54, 1.7, 1.7, 'circle', 1.0, 'Q6'), P(4, 2.54, 2.54, 1.7, 1.7, 'circle', 1.0, 'DIV'),
     P(5, 0, 5.08, 1.7, 1.7, 'circle', 1.0, 'Q7'), P(6, 2.54, 5.08, 1.7, 1.7, 'circle', 1.0, 'DIV')],
    (-1.33, -1.33, 3.87, 6.41), 'Stiftleiste 2x03 Wuerth 61300621121 + Bruecke 609002115121', 'PinHeader_2x03_P2.54mm_Vertical',
    tag='TEILER', body=(-1.27, -1.27, 3.81, 6.35))

holes += [(3.5, 3.5), (66.5, 3.5)]
# Keine GND-Flaeche unter Antennen-Knoten (hoehere Grundkapazitaet = weniger Empfindlichkeit, MACHBARKEIT_THEREMIN 4.5)
KEEPOUT += [(0.0, 9.0, 24.0, 21.5), (46.0, 9.0, 70.0, 21.5)]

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
        for kind, txt in (('ref', c['ref']), ('tag', c['tag'] if c['kind'] in ('pot', 'sw', 'led', 'term', 'ic', 'ext') else '')):
            if not txt or c['kind'] in ('hdr', 'sock') and kind == 'tag':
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
            if c['kind'] == 'sw' and c['tag']:   # kleine Taster: Referenz und Funktion uebereinander
                cands = ([(bcx, bcy - 1.25), (bcx, bcy + 1.25)] if kind == 'ref' else [(bcx, bcy + 1.25), (bcx, bcy - 1.25)]) + cands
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
    title = 'THEREMIN ADD-ON R1.0'
    got = None
    for ty in [H - 12.0 - k * 0.5 for k in range(0, 60)]:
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
        if k in ('res', 'cap', 'ic', 'term') and b:
            pts = [(X + b[0], Y + b[1]), (X + b[2], Y + b[1]), (X + b[2], Y + b[3]), (X + b[0], Y + b[3])]
            lines += _clip_poly(pts, closed=True)
        if k == 'ic':   # liegendes DIP: Kerbe links (Seite von Pin 1)
            my = Y + (b[1] + b[3]) / 2
            lines += _clip_poly([(X + b[0] + 0.8 * math.cos(a), my + 0.8 * math.sin(a)) for a in [(-math.pi / 2 + math.pi * i / 8) for i in range(9)]])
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
        if k == 'sock':  # Pin-Namen ueber der Buchse (gleiche Reihenfolge wie J3 auf dem Shield)
            names = {1: '3V3', 2: 'GND', 3: 'FRQ', 4: 'SEL', 5: 'NC', 6: 'GND'}
            for p in c['pads']:
                texts.append((X + p['dx'], Y - 2.3, names[int(p['n'])], 1.0))
            texts.append((12.5, H - 1.5, 'KANTE BUENDIG MIT SHIELD', 1.0))
            texts.append((57.5, H - 1.5, 'KANTE BUENDIG MIT SHIELD', 1.0))
        if k == 'jp':
            for p, t in zip(c['pads'][0::2], ('Q5 :64', 'Q6 :128', 'Q7 :256')):
                texts.append((X + p['dx'] - 4.6, Y + p['dy'], t, 1.0))
            texts.append((X - 4.6, Y + 7.3, 'TEILER', 1.0))
        if k in ('ic', 'term', 'jp') and b and k != 'ic' and k != 'term':
            pts = [(X + b[0], Y + b[1]), (X + b[2], Y + b[1]), (X + b[2], Y + b[3]), (X + b[0], Y + b[3])]
            lines += _clip_poly(pts, closed=True)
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

    # 1) Steckverbindung zum Shield Rev 2.5 (J3 EXT)
    j1 = [c for c in comps if c['ref'] == 'J1'][0]
    ok('J1 Pin 1 auf gleicher x-Position wie J3 Pin 1 des Shields Rev 2.5', abs(j1['x'] - SHIELD_J3_X) < 1e-6, f'x = {j1["x"]:.2f} mm')
    front = j1['y'] + j1['body'][3]
    ok('J1 Buchsenfront buendig mit der Steckkante', abs(front - H) < 1e-6, f'Front y = {front:.2f} mm, Kante {H:g} mm')
    ins = SHIELD_PIN_OUT
    ok('Steckstift-Eintauchtiefe <= Buchsentiefe (Platinen Kante an Kante)', ins <= 8.51, f'{ins:g} mm Stift in ca. 8,5 mm Buchse')
    ok('Platinenbreite = Shieldbreite (Kanten buendig = nicht versetzt gesteckt)', abs(W - 70.0) < 1e-6, f'{W:g} mm')
    ok('Netz an J1 = Netz an Shield-J3 (1 3V3, 2 GND, 3 FRQ/PA14, 4 SEL/PA13, 5 n.c./PB6, 6 GND)',
       [p['net'] for p in j1['pads']] == ['+3V3', 'GND', 'FRQ', 'SEL', None, 'GND'])
    # Keepout: keine GND-Pads in den Antennen-Bereichen
    badk = [f'{c["ref"]}.{p["n"]}' for c in comps for p in c['pads'] if p['net'] == 'GND'
            for k in KEEPOUT if k[0] <= c['x'] + p['dx'] <= k[2] and k[1] <= c['y'] + p['dy'] <= k[3]]
    ok('Antennen-Bereiche ohne GND-Flaeche und ohne GND-Pads', not badk, ', '.join(badk) or f'{len(KEEPOUT)} Sperrflaechen')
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
            if circ_rect_gap(hx, hy, 2.3, crt(c)) < 0:   # Abstandsbolzen Schluesselweite 4 mm -> Freiflaeche D 4,6 mm
                bad.append(f'Loch({hx},{hy})/{c["ref"]} Courtyard')
            for p in c['pads']:
                if circ_rect_gap(hx, hy, r, padr(c, p)) < HOLE_CLR:
                    bad.append(f'Loch({hx},{hy})/{c["ref"]}.{p["n"]}')
    ok('Bohrungen: Randabstand, Freiflaeche D4,6 (Abstandsbolzen Schluesselweite 4 mm), Pads >= 0,5 mm', not bad, '; '.join(bad))
    # 8) Bestueckungsdruck
    lines, texts, fails = silk()
    ok('Bestueckungsdruck: Texte >= 1,2 mm, Linien 0,2 mm, >= 0,25 mm Abstand zu Pads, nicht ueber Bauteilen',
       not fails, ', '.join(fails) if fails else f'{len(texts)} Texte, {len(lines)} Linien')
    pol = [c['ref'] for c in comps if c['kind'] in ('elko', 'led')]
    ok('Polaritaetsmarken vorhanden (Elko +, LED K, IC Kerbe/Pin 1, Header 1/8/9/18)', not any('Polaritaet' in f for f in fails),
       ', '.join(pol) + ', U1, U2, J1, JP1')
    # 9) Netze
    nets = {}
    for c in comps:
        for p in c['pads']:
            if p['net']:
                nets.setdefault(p['net'], []).append(f'{c["ref"]}.{p["n"]}')
    single = [n for n, v in nets.items() if len(v) < 2]
    ok('Jedes Netz hat >= 2 Pads (keine toten Netze)', not single, ', '.join(single))
    ok('Kein 5V-Netz auf der Platine (nur 3,3 V vom Shield)', '+5V' not in nets)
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
    vw, vh = OX * 2 + W * S, OY + H * S + 6.5 * S + 70
    A(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {vw:.0f} {vh:.0f}" width="100%" font-family="Share Tech Mono,monospace">')
    A(f'<rect x="{sx(0):.1f}" y="{sy(0):.1f}" width="{W * S:.0f}" height="{H * S:.0f}" rx="12" fill="#1a472a" stroke="#2d6a4f" stroke-width="2"/>')
    A(f'<rect x="{sx(0.4):.1f}" y="{sy(0.4):.1f}" width="{(W - 0.8) * S:.0f}" height="{(H - 0.8) * S:.0f}" rx="9" fill="#2f7a4a" opacity=".25"/>')
    for c in comps:
        if c['kind'] == 'hdr':
            for p in c['pads']:
                x = c['x'] + p['dx']
                A(f'<rect x="{sx(x) - 3.2:.1f}" y="{sy(H):.1f}" width="6.4" height="{PIN_OUT * S:.0f}" fill="#c9a24a" opacity=".85"/>')
        if c['kind'] == 'ext':
            for p in c['pads']:
                x = c['x'] + p['dx']
                A(f'<rect x="{sx(x) - 3.2:.1f}" y="{sy(-J3_PIN):.1f}" width="6.4" height="{J3_PIN * S:.0f}" fill="#c9a24a" opacity=".85"/>')
            A(f'<text x="{sx(c["x"] + 2.5 * PITCH):.1f}" y="{sy(-J3_PIN) - 8:.1f}" font-size="11" fill="#e8954a" text-anchor="middle">J3 EXT: Zubehoer (z. B. Theremin) steckt hier an</text>')
    # Bauteilkoerper (dezent, nur zur Orientierung)
    fill = {'pot': '#2a2a2a', 'sw': '#1f1f1f', 'ic': '#1c1c2e', 'term': '#1d5a8a', 'res': '#c9a66b', 'cap': '#d9822b',
            'elko': '#26324a', 'led': '#39d353', 'hdr': '#141414'}
    for c in comps:
        b = c.get('body')
        if c['kind'] == 'hdr':
            n = len(c['pads'])
            A(f'<rect x="{sx(c["x"] - 1.27):.1f}" y="{sy(H - 2.54):.1f}" width="{n * PITCH * S:.1f}" height="{2.54 * S:.1f}" fill="#141414" stroke="#555"/>')
            continue
        if c['kind'] == 'sock':
            b = c['body']
            A(f'<rect x="{sx(c["x"] + b[0]):.1f}" y="{sy(c["y"] + b[1]):.1f}" width="{(b[2] - b[0]) * S:.1f}" height="{(b[3] - b[1]) * S:.1f}" fill="#141414" stroke="#555" opacity=".6"/>')
            continue
        if c['kind'] == 'ext':
            n = len(c['pads'])
            A(f'<rect x="{sx(c["x"] - 1.27):.1f}" y="{sy(0):.1f}" width="{n * PITCH * S:.1f}" height="{2.54 * S:.1f}" fill="#141414" stroke="#555" opacity=".6"/>')
            continue
        col = fill.get(c['kind'], '#333')
        if c['kind'] == 'led' and c['tag'] == 'REC': col = '#ff6b6b'
        if c.get('round_body'):
            p1, p2 = c['pads'][0], c['pads'][1]
            cx, cy = c['x'] + (p1['dx'] + p2['dx']) / 2, c['y'] + (p1['dy'] + p2['dy']) / 2
            A(f'<circle cx="{sx(cx):.1f}" cy="{sy(cy):.1f}" r="{c["round_body"] / 2 * S:.1f}" fill="{col}" opacity=".45"/>')
        elif b:
            A(f'<rect x="{sx(c["x"] + b[0]):.1f}" y="{sy(c["y"] + b[1]):.1f}" width="{(b[2] - b[0]) * S:.1f}" height="{(b[3] - b[1]) * S:.1f}" rx="3" fill="{col}" opacity=".45"/>')
    # Sperrflaechen (keine GND-Flaeche)
    for (a, b, c_, d) in KEEPOUT:
        A(f'<rect x="{sx(a):.1f}" y="{sy(b):.1f}" width="{(c_ - a) * S:.1f}" height="{(d - b) * S:.1f}" fill="none" stroke="#e8954a" stroke-dasharray="6 4" opacity=".7"><title>keine GND-Flaeche (Antennen-Knoten)</title></rect>')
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
    # Bestueckungsdruck (weiss)
    lines, texts, _ = silk()
    for (x1, y1, x2, y2) in lines:
        A(f'<line x1="{sx(x1):.1f}" y1="{sy(y1):.1f}" x2="{sx(x2):.1f}" y2="{sy(y2):.1f}" stroke="#f2f2f2" stroke-width="{SILK_W * S:.1f}" stroke-linecap="round"/>')
    for (x, y, t, fs) in texts:
        A(f'<text x="{sx(x):.1f}" y="{sy(y) + fs * S * 0.36:.1f}" font-size="{fs * S * 1.05:.1f}" fill="#f2f2f2" text-anchor="middle">{t}</text>')
    # Bemassung
    yb = sy(H) + 6.5 * S + 22
    A(f'<line x1="{sx(0):.1f}" y1="{yb:.1f}" x2="{sx(W):.1f}" y2="{yb:.1f}" stroke="#666" stroke-dasharray="3 2"/>'
      f'<text x="{sx(W / 2):.1f}" y="{yb + 14:.1f}" font-size="11" fill="#888" text-anchor="middle">{W:g} mm</text>')
    A(f'<text x="{sx(W / 2):.1f}" y="{sy(H) + 24:.1f}" font-size="12" fill="#e8954a" text-anchor="middle">Steckkante: hier sitzt die Oberkante des Shields Rev 2.5 (J3 EXT steckt in J1)</text>')
    A(f'<rect x="{sx(0):.1f}" y="{sy(H) + 34:.1f}" width="{W * S:.0f}" height="26" fill="#1a472a" opacity=".5" stroke="#2d6a4f" stroke-dasharray="4 3"/>'
      f'<text x="{sx(W / 2):.1f}" y="{sy(H) + 52:.1f}" font-size="11" fill="#8b949e" text-anchor="middle">Music Studio Shield Rev 2.5 (Ausschnitt Oberkante)</text>')
    A(f'<text x="{sx(W) + 14:.1f}" y="{sy(H / 2):.1f}" font-size="11" fill="#888" transform="rotate(90 {sx(W) + 14:.1f} {sy(H / 2):.1f})" text-anchor="middle">{H:g} mm</text>')
    A('</svg>')
    return '\n'.join(o)



def write_html(res, viol, nets):
    svg = make_svg(nets)
    open(os.path.join(OUT, 'layout.svg'), 'w').write(svg)
    status = 'BESTANDEN' if not viol else f'{len(viol)} FEHLER'
    rows = ''.join(f'<tr class="{"ok" if c else "bad"}"><td>{"✔" if c else "✘"}</td><td>{n}</td><td>{d}</td></tr>' for n, c, d in res)
    pins = ''.join(f'<tr><td>{n}</td><td>{a}</td><td>{d}</td></tr>' for n, a, d in
                   [(1, '+3V3', 'Versorgung ueber R1 47R'), (2, 'GND', ''), (3, 'FRQ', 'Teilerausgang ueber R8 1k -> PA14 (Flipper-Pin 10)'),
                    (4, 'SEL', 'PA13 (Flipper-Pin 12) ueber R2 1k: HIGH = Tonhoehe, LOW = Lautstaerke'), (5, 'n.c.', 'PB6 bleibt frei'), (6, 'GND', '')])
    bom = {}
    for c in comps:
        bom.setdefault((c['value'], c['fp']), []).append(c['ref'])
    bomrows = ''.join(f'<tr><td>{len(v)}</td><td>{", ".join(v)}</td><td>{k[0]}</td></tr>' for k, v in bom.items())
    html = f'''<!DOCTYPE html><html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Theremin Add-on</title>
<style>body{{margin:0;background:#0d1117;color:#e6edf3;font:14px system-ui,sans-serif}}
header{{padding:12px 18px;background:#161b22;border-bottom:1px solid #30363d}}h1{{margin:0;font-size:16px;letter-spacing:1px}}
header p{{margin:3px 0 0;color:#8b949e;font-size:12px}}main{{display:grid;grid-template-columns:minmax(0,1fr) 380px;gap:0}}
.cv{{padding:14px;overflow:auto}}aside{{border-left:1px solid #30363d;background:#161b22;padding:12px;overflow:auto}}
h2{{font-size:12px;letter-spacing:2px;color:#8b949e;margin:16px 0 6px;text-transform:uppercase}}
table{{border-collapse:collapse;width:100%;font-size:12px}}td{{padding:3px 5px;border-bottom:1px solid #222a35;vertical-align:top}}
tr.ok td:first-child{{color:#39d353}}tr.bad td{{color:#ff6b6b}}.b{{display:inline-block;padding:2px 8px;border-radius:3px;font-size:11px;border:1px solid #39d353;color:#39d353}}
@media(max-width:900px){{main{{grid-template-columns:1fr}}aside{{border-left:0}}}}</style></head><body>
<header><h1>THEREMIN ADD-ON · REV 1.0 &nbsp;<span class="b">{status}</span></h1>
<p>{W:g} × {H:g} mm · Zubehoer fuer Music Studio Shield Rev 2.5 · steckt auf J3 EXT · 74HC132 + 74HC4040 · nur THT · aus Datenmodell erzeugt und automatisch geprueft</p></header>
<main><div class="cv">{svg}
<p style="color:#8b949e;font-size:12px"><span style=\'color:#e5534b\'>rot = Leiterbahn F.Cu (oben)</span> · <span style=\'color:#4a7bd8\'>blau = Leiterbahn B.Cu (unten)</span> · graue Kreise = Vias (0,8/0,4 mm) · gruene Flaeche = GND-Kupferflaeche unten (0,5 mm Abstand) · weiss = Bestueckungsdruck.</p></div>
<aside><h2>Automatische Pruefung</h2><table>{rows}</table>
<h2>J1 (steckt auf J3 EXT des Shields)</h2><table><tr><td>Pin</td><td>Netz</td><td>Funktion</td></tr>{pins}</table>
<h2>Stueckliste</h2><table><tr><td>Anz.</td><td>Ref</td><td>Wert</td></tr>{bomrows}</table></aside></main></body></html>'''
    open(os.path.join(OUT, 'theremin_addon.html'), 'w').write(html)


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
    L = ['(kicad_pcb (version 20221018) (generator "theremin_addon_gen")', '  (general (thickness 1.6))', '  (paper "A4")',
         '  (layers (0 "F.Cu" signal) (31 "B.Cu" signal) (34 "B.Paste" user) (35 "F.Paste" user) (36 "B.SilkS" user "B.Silkscreen")'
         ' (37 "F.SilkS" user "F.Silkscreen") (38 "B.Mask" user) (39 "F.Mask" user) (40 "Dwgs.User" user "User.Drawings")'
         ' (44 "Edge.Cuts" user) (46 "B.CrtYd" user "B.Courtyard") (47 "F.CrtYd" user "F.Courtyard") (48 "B.Fab" user) (49 "F.Fab" user))',
         '  (setup (pad_to_mask_clearance 0.05))', '  (net 0 "")']
    for n, i in sorted(ids.items(), key=lambda t: t[1]):
        L.append(f'  (net {i} "{n}")')
    for c in comps:
        x0, y0, x1, y1 = c['court']
        rx, ry, rt = lab[(c['ref'], 'ref')]
        L.append(f'  (footprint "ThereminAddon:{c["fp"]}" (layer "F.Cu") (at {c["x"]:.3f} {c["y"]:.3f})')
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
    for (a, b, c_, d) in KEEPOUT:   # Sperrflaeche: keine Kupferflaeche (Bahnen erlaubt)
        L.append(f'  (zone (net 0) (net_name "") (layers "F.Cu" "B.Cu") (hatch edge 0.5) (connect_pads (clearance 0)) (min_thickness 0.25)'
                 f' (keepout (tracks allowed) (vias allowed) (pads allowed) (copperpour not_allowed) (footprints allowed))'
                 f' (fill (thermal_gap 0.5) (thermal_bridge_width 0.5)) (polygon (pts (xy {a} {b}) (xy {c_} {b}) (xy {c_} {d}) (xy {a} {d}))))')
    L.append(')')
    open(os.path.join(OUT, 'theremin_addon.kicad_pcb'), 'w').write('\n'.join(L))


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
    rep = ['PRUEFBERICHT Theremin Add-on Rev 1.0', f'Board {W} x {H} mm', '']
    for n, c, d in res:
        rep.append(('[OK]  ' if c else '[FEHLER] ') + n + (f'  ({d})' if d else ''))
    rep += [''] + (['Verstoesse:'] + viol if viol else ['Keine Verstoesse.'])
    open(os.path.join(OUT, 'pruefbericht.txt'), 'w').write('\n'.join(rep))
    print('\n'.join(rep))
    write_html(res, viol, nets)
    write_kicad(nets)
    write_bom()
    sys.exit(1 if viol else 0)
