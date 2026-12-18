#!/usr/bin/env python3
"""Fertigungsdaten (Gerber X2 + Excellon) direkt aus den Layout-Daten erzeugen.

    python3 gerber_export.py <Platinen-Ordner> <Ausgabe-Ordner> <Dateipraefix>

Liest generate_layout.py (Bauteile, Pads, Bohrungen, Bestueckungsdruck) und routing.json
(Leiterbahnen, Vias) des Platinen-Ordners. Erzeugt:
  <p>-F_Cu.gtl  <p>-B_Cu.gbl  <p>-F_Mask.gts  <p>-B_Mask.gbs  <p>-F_Silkscreen.gto
  <p>-Edge_Cuts.gm1  <p>-PTH.drl  <p>-NPTH.drl
GND-Flaeche auf B.Cu nach den Regeln der KiCad-Zone: Abstand 0,5 mm zu fremden Netzen,
0,5 mm zum Rand, Waermefalle 0,5 mm Spalt / 4 Stege 0,5 mm, Inseln ohne GND-Verbindung entfernt.
Die Flaeche wird mit Polaritaeten (LPD/LPC) beschrieben, wie es der Gerber-Standard vorsieht."""
import importlib.util, json, math, os, sys

POUR_CLR = 0.5      # Abstand Flaeche <-> fremdes Kupfer / Bohrung
POUR_EDGE = 0.5     # Abstand Flaeche <-> Platinenrand
TH_GAP = 0.5        # Waermefalle Spalt
TH_W = 0.5          # Waermefalle Stegbreite
MASK_EXP = 0.05     # Loetstopp-Freistellung je Seite
VIA_D, VIA_DRILL = 0.8, 0.4


def load(board_dir):
    sys.path.insert(0, board_dir)
    spec = importlib.util.spec_from_file_location('gl_' + os.path.basename(board_dir), os.path.join(board_dir, 'generate_layout.py'))
    G = importlib.util.module_from_spec(spec)
    cwd = os.getcwd(); os.chdir(board_dir)
    try:
        spec.loader.exec_module(G)
    finally:
        os.chdir(cwd)
    rt = json.load(open(os.path.join(board_dir, 'routing.json')))
    for t in rt['tracks']: t['layer'] = int(t['layer'])
    return G, rt


class Gerber:
    def __init__(self, H, func, polarity_note=''):
        self.H = H; self.func = func; self.ap = {}; self.body = []; self.cur_ap = None; self.pol = 'D'
        self.note = polarity_note

    def c(self, v): return f'{int(round(v * 1e6))}'

    def xy(self, x, y): return f'X{self.c(x)}Y{self.c(self.H - y)}'

    def aperture(self, kind, a, b=None):
        key = (kind, round(a, 4), None if b is None else round(b, 4))
        if key not in self.ap:
            self.ap[key] = 10 + len(self.ap)
        d = self.ap[key]
        if self.cur_ap != d:
            self.body.append(f'D{d}*'); self.cur_ap = d

    def polarity(self, p):
        if p != self.pol:
            self.body.append(f'%LP{p}*%'); self.pol = p

    def flash(self, x, y): self.body.append(self.xy(x, y) + 'D03*')

    def line(self, x1, y1, x2, y2, w):
        self.aperture('C', w)
        self.body.append(self.xy(x1, y1) + 'D02*'); self.body.append(self.xy(x2, y2) + 'D01*')

    def region(self, pts):
        self.body.append('G36*'); self.body.append(self.xy(*pts[0]) + 'D02*')
        for p in pts[1:] + [pts[0]]: self.body.append(self.xy(*p) + 'D01*')
        self.body.append('G37*')

    def rect_region(self, x0, y0, x1, y1): self.region([(x0, y0), (x1, y0), (x1, y1), (x0, y1)])

    def pad(self, shape, x, y, w, h, grow=0.0):
        w2, h2 = w + 2 * grow, h + 2 * grow
        if shape == 'circle': self.aperture('C', w2)
        elif shape == 'oval': self.aperture('O', w2, h2)
        else: self.aperture('R', w2, h2)
        self.flash(x, y)

    def text(self):
        L = ['%TF.GenerationSoftware,MusicStudio,gerber_export.py,1.0*%', '%TF.SameCoordinates,Original*%',
             f'%TF.FileFunction,{self.func}*%', '%FSLAX46Y46*%', '%MOMM*%', 'G01*', '%LPD*%']
        for (kind, a, b), d in sorted(self.ap.items(), key=lambda t: t[1]):
            L.append(f'%ADD{d}C,{a:.4f}*%' if kind == 'C' else f'%ADD{d}{kind},{a:.4f}X{b:.4f}*%')
        return '\n'.join(L + self.body + ['M02*']) + '\n'


def abs_pads(G):
    out = []
    for c in G.comps:
        for p in c['pads']:
            out.append(dict(ref=c['ref'], n=p['n'], x=c['x'] + p['dx'], y=c['y'] + p['dy'], w=p['w'], h=p['h'],
                            shape=p['shape'], drill=p['drill'], net=p['net'], smd=c.get('smd', False), npth=p.get('npth', False)))
    return out


def text_regions(txt, cx, cy, fs, box_w):
    """Text als gefuellte Konturen (DejaVu Sans Bold), Hoehe der Grossbuchstaben = 0,72 * fs, mittig auf (cx, cy)."""
    from matplotlib.textpath import TextPath
    from matplotlib.font_manager import FontProperties
    fp = FontProperties(family='DejaVu Sans', weight='bold')
    ref = TextPath((0, 0), 'H', size=1.0, prop=fp).get_extents()
    tp = TextPath((0, 0), txt, size=1.0, prop=fp)
    ext = tp.get_extents()
    s = 0.72 * fs / ref.height
    sx = s
    if ext.width * s > box_w: sx = box_w / ext.width
    polys = tp.to_polygons(closed_only=True)
    out = []
    for poly in polys:
        pts = [(cx + (px - ext.x0 - ext.width / 2) * sx, cy - (py - ref.height / 2) * s) for px, py in poly[:-1]]
        area = sum(pts[i][0] * pts[i - 1][1] - pts[i - 1][0] * pts[i][1] for i in range(len(pts))) / 2
        out.append((area, pts))
    return out


def build(G, rt, islands=()):
    W, H = G.W, G.H
    pads = abs_pads(G)
    keep = getattr(G, 'KEEPOUT', [])
    tr, vias = list(rt['tracks']), rt['vias']
    # Der Router behandelt nicht-runde Pads als Rechteck. Endet eine Bahn in der Rechteck-Ecke eines ovalen Pads,
    # liegt das Ende ausserhalb der echten Padform: Verbindungsstueck zur Padmitte ergaenzen (bleibt im Pad-Rechteck).
    def inside_shape(q, x, y):
        dx, dy = abs(x - q['x']), abs(y - q['y'])
        if q['shape'] == 'circle': return math.hypot(dx, dy) <= q['w'] / 2 - 0.05
        if q['shape'] == 'oval':
            r = min(q['w'], q['h']) / 2
            ex, ey = max(0.0, dx - (q['w'] / 2 - r)), max(0.0, dy - (q['h'] / 2 - r))
            return math.hypot(ex, ey) <= r - 0.05
        return dx <= q['w'] / 2 and dy <= q['h'] / 2
    extra = []
    for t in tr:
        for (x, y) in ((t['x1'], t['y1']), (t['x2'], t['y2'])):
            for q in pads:
                if q['net'] != t['net'] or q.get('npth') or not (t['layer'] == 0 or q['drill']): continue
                if abs(x - q['x']) <= q['w'] / 2 + 1e-6 and abs(y - q['y']) <= q['h'] / 2 + 1e-6 and not inside_shape(q, x, y):
                    extra.append(dict(t, x1=x, y1=y, x2=q['x'], y2=q['y']))
    tr += extra
    files = {}
    # ---------------- Kupfer
    for L, name, func in ((0, 'F_Cu', 'Copper,L1,Top'), (1, 'B_Cu', 'Copper,L2,Bot')):
        g = Gerber(H, func)
        if L == 1:
            g.polarity('D'); g.rect_region(POUR_EDGE, POUR_EDGE, W - POUR_EDGE, H - POUR_EDGE)
            g.polarity('C')
            for (a, b, c_, d) in keep: g.rect_region(a, b, c_, d)
            def clear_foreign():
                g.polarity('C')
                for q in pads:
                    if q['net'] != 'GND' and q['drill']: g.pad(q['shape'], q['x'], q['y'], q['w'], q['h'], POUR_CLR)
                for t in tr:
                    if t['layer'] == 1 and t['net'] != 'GND': g.line(t['x1'], t['y1'], t['x2'], t['y2'], t['w'] + 2 * POUR_CLR)
                for v in vias:
                    if v['net'] != 'GND': g.aperture('C', VIA_D + 2 * POUR_CLR); g.flash(v['x'], v['y'])
                for hx, hy in G.holes: g.aperture('C', G.HOLE_D + 2 * POUR_CLR); g.flash(hx, hy)
            clear_foreign()
            gp = [q for q in pads if q['net'] == 'GND' and q['drill'] and not any(k[0] <= q['x'] <= k[2] and k[1] <= q['y'] <= k[3] for k in keep)]
            for q in gp: g.pad(q['shape'], q['x'], q['y'], q['w'], q['h'], TH_GAP)
            g.polarity('D')
            for q in gp:
                lx, ly = q['w'] / 2 + TH_GAP + 0.3, q['h'] / 2 + TH_GAP + 0.3
                g.line(q['x'] - lx, q['y'], q['x'] + lx, q['y'], TH_W)
                g.line(q['x'], q['y'] - ly, q['x'], q['y'] + ly, TH_W)
            clear_foreign()
            g.polarity('C')
            e = POUR_EDGE   # Stege nicht ueber den Flaechenrand hinaus
            for (a, b, c_, d) in ((-1, -1, W + 1, e), (-1, H - e, W + 1, H + 1), (-1, -1, e, H + 1), (W - e, -1, W + 1, H + 1)):
                g.rect_region(a, b, c_, d)
            for (a, b, c_, d) in keep: g.rect_region(a, b, c_, d)
            for poly in islands: g.region(poly)
            g.polarity('D')
        for q in pads:
            if q['npth']: continue            # Bohrung ohne Kupfer
            if q['drill'] or L == 0: g.pad(q['shape'], q['x'], q['y'], q['w'], q['h'])
        for t in tr:
            if t['layer'] == L: g.line(t['x1'], t['y1'], t['x2'], t['y2'], t['w'])
        for v in vias: g.aperture('C', VIA_D); g.flash(v['x'], v['y'])
        files[name] = g
    # ---------------- Loetstopp (Vias abgedeckt)
    for name, func in (('F_Mask', 'Soldermask,Top'), ('B_Mask', 'Soldermask,Bot')):
        g = Gerber(H, func)
        for q in pads:
            if q['drill'] or name == 'F_Mask': g.pad(q['shape'], q['x'], q['y'], q['w'], q['h'], MASK_EXP)   # bei NPTH: Lochdurchmesser + Freistellung
        for hx, hy in G.holes: g.aperture('C', G.HOLE_D + 2 * MASK_EXP); g.flash(hx, hy)
        files[name] = g
    # ---------------- Bestueckungsdruck
    g = Gerber(H, 'Legend,Top')
    lines, texts, _ = G.silk()
    for (a, b, c_, d) in lines: g.line(a, b, c_, d, G.SILK_W)
    for (x, y, t, fs) in texts:
        regs = text_regions(t, x, y, fs, len(t) * fs * G.CHAR_W)
        for area, pts in regs:            # Aussenkonturen hell, Innenkonturen (Loecher in O, A, ...) loeschen
            if area < 0: g.polarity('D'); g.region(pts)
        for area, pts in regs:
            if area >= 0: g.polarity('C'); g.region(pts)
        g.polarity('D')
    files['F_Silkscreen'] = g
    # ---------------- Kontur
    g = Gerber(H, 'Profile,NP')
    for (a, b, c_, d) in ((0, 0, W, 0), (W, 0, W, H), (W, H, 0, H), (0, H, 0, 0)): g.line(a, b, c_, d, 0.1)
    files['Edge_Cuts'] = g
    # ---------------- Bohrungen
    pth = [(q['x'], q['y'], q['drill']) for q in pads if q['drill'] and not q['npth']] + [(v['x'], v['y'], VIA_DRILL) for v in vias]
    npth = [(hx, hy, G.HOLE_D) for hx, hy in G.holes] + [(q['x'], q['y'], q['drill']) for q in pads if q['npth']]
    return files, pth, npth, pads


def excellon(holes, H, plated):
    tools = {}
    for x, y, d in holes:
        key = d if not isinstance(d, (tuple, list)) else min(d)
        tools.setdefault(round(key, 3), []).append((x, y, d))
    L = ['M48', f'; DRILL file Music Studio, {"PTH" if plated else "NPTH"}, Masse in mm, Ursprung links unten',
         f'; #@! TF.FileFunction,{"Plated,1,2,PTH" if plated else "NonPlated,1,2,NPTH"}', 'FMAT,2', 'METRIC']
    order = sorted(tools)
    for i, d in enumerate(order, 1): L.append(f'T{i}C{d:.3f}')
    L += ['%', 'G90', 'G05']
    for i, d in enumerate(order, 1):
        L.append(f'T{i}')
        for x, y, dd in tools[d]:
            if isinstance(dd, (tuple, list)) and abs(dd[0] - dd[1]) > 1e-6:   # Langloch (Schlitz) als G85
                w, h = dd
                if h > w: x1, y1, x2, y2 = x, y - (h - w) / 2, x, y + (h - w) / 2
                else:     x1, y1, x2, y2 = x - (w - h) / 2, y, x + (w - h) / 2, y
                L.append(f'X{x1:.3f}Y{H - y1:.3f}G85X{x2:.3f}Y{H - y2:.3f}')
            else:
                L.append(f'X{x:.3f}Y{H - y:.3f}')
    L += ['T0', 'M30']
    return '\n'.join(L) + '\n'


EXT = {'F_Cu': 'gtl', 'B_Cu': 'gbl', 'F_Mask': 'gts', 'B_Mask': 'gbs', 'F_Silkscreen': 'gto', 'Edge_Cuts': 'gm1'}


def write(G, files, pth, npth, outdir, prefix):
    os.makedirs(outdir, exist_ok=True)
    paths = []
    for name, g in files.items():
        p = os.path.join(outdir, f'{prefix}-{name}.{EXT[name]}'); open(p, 'w').write(g.text()); paths.append(p)
    for nm, hl, pl in (('PTH', pth, True), ('NPTH', npth, False)):
        p = os.path.join(outdir, f'{prefix}-{nm}.drl'); open(p, 'w').write(excellon(hl, G.H, pl)); paths.append(p)
    return paths


if __name__ == '__main__':
    bd, od, pf = sys.argv[1:4]
    G, rt = load(os.path.abspath(bd))
    import gerber_check as C
    files, pth, npth, pads = build(G, rt)
    paths = write(G, files, pth, npth, od, pf)
    isl = C.find_islands(od, pf, G, pads)
    if isl:
        files, pth, npth, pads = build(G, rt, isl)
        paths = write(G, files, pth, npth, od, pf)
    print(f'{len(isl)} Inseln entfernt; geschrieben:', *[os.path.basename(p) for p in paths])
