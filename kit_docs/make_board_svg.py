#!/usr/bin/env python3
"""Draws print-friendly placement diagrams of the Music Studio Shield Rev 2.5
for the kit manual (kit_docs/img/*.svg).

Positions come straight from hardware/music_shield_v2_5/generate_layout.py,
so the diagrams always match the board. One SVG per assembly step; the parts
of that step are drawn dark and labelled, everything else stays light grey.

    python make_board_svg.py
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
BOARD = os.path.join(HERE, '..', 'hardware', 'music_shield_v2_5')
sys.path.insert(0, BOARD)
import generate_layout as G  # noqa: E402  (only builds the data model, no files)

OUT = os.path.join(HERE, 'img')
os.makedirs(OUT, exist_ok=True)

INK, MID, FAINT, ACC, PAPER, HIFILL = '#111', '#555', '#c8c8c8', '#ff3b6b', '#fff', '#ffe3ea'

# Labels printed next to the highlighted parts (value as the builder sees it)
VALUE = {
    'R1': '10k', 'R2': '10k', 'R3': '10k', 'R4': '470R', 'R5': '470R', 'R6': '47k', 'R7': '2k2',
    'R8': '10R', 'R9': '1k', 'R10': '1k', 'C1': '1µF', 'C2': '10nF', 'C3': '100nF', 'C7': '47nF',
    'C4': '100µF', 'C5': '10µF', 'C6': '220µF', 'LED1': 'green', 'LED2': 'red', 'U1': 'socket',
    'SW1': 'PLAY', 'SW2': 'REC', 'SW3': 'SHIFT', 'SW4': 'CHAOS', 'J2': 'speaker',
    'J1A': 'pins 1–8', 'J1B': 'pins 9–18', 'J3': 'EXT',
    'RV1': 'FILTER', 'RV2': 'RESO', 'RV3': 'ATTACK', 'RV4': 'RELEASE',
}

STEPS = {
    'overview': None,
    'step1_resistors': ['R1', 'R2', 'R3', 'R4', 'R5', 'R6', 'R7', 'R8', 'R9', 'R10'],
    'step2_ceramic': ['C1', 'C2', 'C3', 'C7'],
    'step3_socket': ['U1'],
    'step4_leds': ['LED1', 'LED2'],
    'step5_elcos': ['C4', 'C5', 'C6'],
    'step6_buttons': ['SW1', 'SW2', 'SW3', 'SW4'],
    'step7_terminal': ['J2'],
    'step8_headers': ['J1A', 'J1B', 'J3'],
    'step9_pots': ['RV1', 'RV2', 'RV3', 'RV4'],
}


def f(v):
    return f'{v:.2f}'.rstrip('0').rstrip('.')


def pad_svg(c, p, col, hi):
    x, y = c['x'] + p['dx'], c['y'] + p['dy']
    if p.get('npth'):
        return f'<circle cx="{f(x)}" cy="{f(y)}" r="{f(p["w"] / 2)}" fill="{col}"/>'
    sw = 0.25 if hi else 0.18
    hole = f'<circle cx="{f(x)}" cy="{f(y)}" r="{f(min(p["w"], p["h"]) * 0.22)}" fill="{col}"/>'
    if p['shape'] == 'rect':
        return (f'<rect x="{f(x - p["w"] / 2)}" y="{f(y - p["h"] / 2)}" width="{f(p["w"])}" height="{f(p["h"])}" '
                f'fill="{PAPER}" stroke="{col}" stroke-width="{sw}"/>' + hole)
    if p['shape'] == 'oval':
        r = min(p['w'], p['h']) / 2
        return (f'<rect x="{f(x - p["w"] / 2)}" y="{f(y - p["h"] / 2)}" width="{f(p["w"])}" height="{f(p["h"])}" rx="{f(r)}" '
                f'fill="{PAPER}" stroke="{col}" stroke-width="{sw}"/>')
    return f'<circle cx="{f(x)}" cy="{f(y)}" r="{f(p["w"] / 2)}" fill="{PAPER}" stroke="{col}" stroke-width="{sw}"/>' + hole


def body_svg(c, col, hi):
    """Simplified outline of the part as seen from above."""
    k, x, y = c['kind'], c['x'], c['y']
    sw = 0.35 if hi else 0.2
    fill = HIFILL if hi else 'none'
    o = []
    st = f'stroke="{col}" stroke-width="{sw}"'
    pads = c['pads']
    if k in ('res', 'cap'):
        a, b = pads[0], pads[1]
        bx0, by0, bx1, by1 = c['body']
        o.append(f'<line x1="{f(x + a["dx"])}" y1="{f(y + a["dy"])}" x2="{f(x + b["dx"])}" y2="{f(y + b["dy"])}" {st}/>')
        rx = 0.6 if k == 'res' else 1.0
        o.append(f'<rect x="{f(x + bx0)}" y="{f(y + by0)}" width="{f(bx1 - bx0)}" height="{f(by1 - by0)}" rx="{rx}" fill="{fill if hi else PAPER}" {st}/>')
    elif k == 'elko':
        r = c['round_body'] / 2
        o.append(f'<circle cx="{f(x)}" cy="{f(y)}" r="{f(r)}" fill="{fill}" {st}/>')
        # minus stripe on the side of pad 2
        b = pads[1]
        sx = x + (r * 0.62 if b['dx'] > 0 else -r * 0.62) if b['dx'] else x
        sy = y + (r * 0.62 if b['dy'] > 0 else -r * 0.62) if b['dy'] else y
        if b['dx']:
            o.append(f'<line x1="{f(sx)}" y1="{f(y - r * 0.75)}" x2="{f(sx)}" y2="{f(y + r * 0.75)}" stroke="{col}" stroke-width="{f(r * 0.35)}"/>')
        else:
            o.append(f'<line x1="{f(x - r * 0.75)}" y1="{f(sy)}" x2="{f(x + r * 0.75)}" y2="{f(sy)}" stroke="{col}" stroke-width="{f(r * 0.35)}"/>')
        a = pads[0]
        px, py = x + a['dx'], y + a['dy']
        ox = -1.9 if a['dx'] <= 0 else 1.9
        o.append(f'<text x="{f(px + ox)}" y="{f(py - 1.0)}" class="pol" fill="{col}">+</text>')
    elif k == 'led':
        r = c['round_body'] / 2
        # flat side on the cathode (K) side = pad 1, left
        o.append(f'<path d="M {f(x - r * 0.8)} {f(y - r * 0.6)} A {f(r)} {f(r)} 0 1 1 {f(x - r * 0.8)} {f(y + r * 0.6)} Z" fill="{fill}" {st}/>')
        k_ = pads[0]
        o.append(f'<text x="{f(x + k_["dx"])}" y="{f(y - r - 0.6)}" class="pol" fill="{col}">K</text>')
    elif k == 'ic':
        bx0, by0, bx1, by1 = c['body']
        o.append(f'<rect x="{f(x + bx0)}" y="{f(y + by0)}" width="{f(bx1 - bx0)}" height="{f(by1 - by0)}" fill="{fill}" {st}/>')
        cx = x + (bx0 + bx1) / 2
        o.append(f'<path d="M {f(cx - 1.1)} {f(y + by0)} A 1.1 1.1 0 0 0 {f(cx + 1.1)} {f(y + by0)}" fill="{PAPER}" {st}/>')
    elif k == 'pot':
        bx0, by0, bx1, by1 = c['body']
        o.append(f'<rect x="{f(x + bx0)}" y="{f(y + by0)}" width="{f(bx1 - bx0)}" height="{f(by1 - by0)}" fill="{fill}" {st}/>')
        o.append(f'<circle cx="{f(x)}" cy="{f(y - 7.5)}" r="3.0" fill="{PAPER}" {st}/>')
    elif k == 'sw':
        bx0, by0, bx1, by1 = c['body']
        o.append(f'<rect x="{f(x + bx0)}" y="{f(y + by0)}" width="{f(bx1 - bx0)}" height="{f(by1 - by0)}" fill="{fill}" {st}/>')
        rr = 3.6 if bx1 - bx0 > 8 else 1.7
        o.append(f'<circle cx="{f(x)}" cy="{f(y)}" r="{f(rr)}" fill="{PAPER}" {st}/>')
    elif k == 'term':
        bx0, by0, bx1, by1 = c['body']
        o.append(f'<rect x="{f(x + bx0)}" y="{f(y + by0)}" width="{f(bx1 - bx0)}" height="{f(by1 - by0)}" fill="{fill}" {st}/>')
        # wire entry on the left board edge
        for p in pads:
            o.append(f'<path d="M {f(x + bx0 - 0.1)} {f(y + p["dy"] - 1)} l -1.2 1 l 1.2 1" fill="none" {st}/>')
    elif k in ('hdr', 'ext'):
        x0, y0, x1, y1 = c['court']
        if k == 'hdr':   # plastic between pads and bottom edge, pins point down
            o.append(f'<rect x="{f(x + x0)}" y="{f(y - 1.27)}" width="{f(x1 - x0)}" height="2.54" fill="{fill}" {st}/>')
            for p in pads:
                px = x + p['dx']
                o.append(f'<line x1="{f(px)}" y1="{f(G.H)}" x2="{f(px)}" y2="{f(G.H + G.PIN_OUT)}" stroke="{col}" stroke-width="0.64"/>')
        else:            # J3: plastic at the top edge, pins point up
            o.append(f'<rect x="{f(x + x0)}" y="{f(y - 1.27)}" width="{f(x1 - x0)}" height="2.54" fill="{fill}" {st}/>')
            for p in pads:
                px = x + p['dx']
                o.append(f'<line x1="{f(px)}" y1="0" x2="{f(px)}" y2="{f(-G.J3_PIN)}" stroke="{col}" stroke-width="0.64"/>')
    return ''.join(o)


def label_pos(c):
    """Where to print ref + value of a highlighted part."""
    k, x, y = c['kind'], c['x'], c['y']
    if k == 'pot':
        return x, y - 7.5 + 0.5, 'mid'
    if k == 'sw':
        return x, y + 0.5, 'mid'
    if k == 'hdr':
        return x + (c['pads'][-1]['dx']) / 2, y - 3.4, 'mid'
    if k == 'ext':
        return x + (c['pads'][-1]['dx']) / 2, y + 3.3, 'mid'
    if k == 'ic':
        return x + 3.81, y + 4.3, 'mid'
    if k == 'term':
        return x + 0.2, y + 2.54, 'mid'
    if k == 'led':
        return x, y + 3.6, 'mid'
    if k == 'elko':
        return x, y + c['round_body'] / 2 + 1.9, 'mid'
    return x, y, 'mid'


def draw(name, hilite, theme=None):
    global INK, MID, FAINT, PAPER, HIFILL
    saved = (INK, MID, FAINT, PAPER, HIFILL)
    if theme:
        INK, MID, FAINT, PAPER, HIFILL = theme
    pad = 3.0
    vx0, vy0 = -pad, -G.J3_PIN - 1.5
    vw, vh = G.W + 2 * pad, G.H + G.PIN_OUT + G.J3_PIN + 3.0
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{f(vx0)} {f(vy0)} {f(vw)} {f(vh)}" '
         f'font-family="Inter, Segoe UI, Arial, sans-serif">',
         '<style>.ref{font-size:2.1px;font-weight:700;text-anchor:middle;dominant-baseline:central}'
         '.val{font-size:1.75px;text-anchor:middle;dominant-baseline:central}'
         '.pol{font-size:2.4px;font-weight:800;text-anchor:middle;dominant-baseline:central}'
         f'.tiny{{font-size:1.5px;text-anchor:middle;fill:{MID}}}text{{fill:{INK}}}</style>',
         f'<rect x="0" y="0" width="{G.W}" height="{G.H}" rx="1.5" fill="{PAPER}" stroke="{INK}" stroke-width="0.45"/>']
    for hx, hy in G.holes:
        o.append(f'<circle cx="{hx}" cy="{hy}" r="1.1" fill="none" stroke="{MID}" stroke-width="0.3"/>')
        o.append(f'<circle cx="{hx}" cy="{hy}" r="2.3" fill="none" stroke="{FAINT}" stroke-width="0.2" stroke-dasharray="0.5 0.5"/>')
    later = []
    for c in G.comps:
        hi = hilite is None or c['ref'] in hilite
        col = INK if hi else FAINT
        block = body_svg(c, col, hi and hilite is not None) + ''.join(pad_svg(c, p, col, hi) for p in c['pads'])
        (later if hi else o).append(block)
    o += later
    # labels last so they sit on top
    for c in G.comps:
        hi = hilite is None or c['ref'] in hilite
        if not hi:
            continue
        x, y, _ = label_pos(c)
        k = c['kind']
        ref, val = c['ref'], VALUE.get(c['ref'], '')
        small = 'style="font-weight:700;font-size:1.45px"'
        if k in ('res', 'cap'):
            # resistors: ref + value fit on the body; ceramic caps are too small -> ref only
            t = f'{ref} {val}' if (k == 'res' and hilite is not None) else ref
            vert = abs(c['pads'][0]['dx']) < 0.01
            rot = f' transform="rotate(-90 {f(x)} {f(y)})"' if vert else ''
            o.append(f'<text x="{f(x)}" y="{f(y)}" class="val" {small}{rot}>{t}</text>')
            continue
        if k == 'elko':
            o.append(f'<text x="{f(c["x"])}" y="{f(c["y"] - 1.55)}" class="val" style="font-weight:700;font-size:1.3px">{ref}</text>')
            if hilite is not None:
                o.append(f'<text x="{f(c["x"])}" y="{f(c["y"] + 1.6)}" class="val" style="font-size:1.1px">{val}</text>')
            continue
        if k == 'led' and hilite is None:
            o.append(f'<text x="{f(x)}" y="{f(y - 0.4)}" class="val" {small}>{ref}</text>')
            continue
        o.append(f'<text x="{f(x)}" y="{f(y - 1.2)}" class="ref">{ref}</text>')
        o.append(f'<text x="{f(x)}" y="{f(y + 1.0)}" class="val">{val}</text>')
    # header pin numbers
    for c in G.comps:
        if c['kind'] == 'hdr':
            for p in c['pads']:
                if int(p['n']) in (1, 8, 9, 18):
                    o.append(f'<text x="{f(c["x"] + p["dx"])}" y="{f(G.H + G.PIN_OUT + 1.4)}" class="tiny">{p["n"]}</text>')
    o.append(f'<text x="{f(G.W / 2)}" y="{f(G.H + G.PIN_OUT - 1.5)}" class="tiny">↓ into the Flipper ↓</text>')
    o.append('</svg>')
    with open(os.path.join(OUT, name + '.svg'), 'w', encoding='utf-8') as fh:
        fh.write('\n'.join(o))


for n, h in STEPS.items():
    draw(n, h)
# dark variant for the 40C3 flyer (colours of the congress web design)
draw('overview_dark', None, ('#dff0d4', '#75b44b', '#2d3f2a', '#001300', '#162915'))
print('wrote', len(STEPS), 'diagrams to', OUT)
