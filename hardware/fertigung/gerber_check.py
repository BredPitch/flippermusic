#!/usr/bin/env python3
"""Unabhaengige Pruefung der erzeugten Fertigungsdaten.

Liest die Gerber- und Bohrdateien so, wie ein Hersteller sie liest (eigener Parser, nicht die
Layout-Daten), rastert sie mit 0,025 mm und prueft gegen die Netzliste aus dem Layout:
  * jedes Netz durchgehend verbunden (Kupfer beider Lagen + durchkontaktierte Bohrungen)
  * keine Verbindung zwischen verschiedenen Netzen (Kurzschluss)
  * Mindestabstand zwischen verschiedenen Netzen, Kupfer zum Rand, Kupfer zu unkontaktierten Bohrungen
  * Restring an allen Bohrungen, Loetstopp-Oeffnung an allen Pads, Druck nicht auf Pads
  * keine Kupferinseln ohne Anschluss
    python3 gerber_check.py <Platinen-Ordner> <Gerber-Ordner> <Praefix>"""
import math, os, re, sys
import numpy as np
import cv2

RES = 40            # Pixel pro mm (0,025 mm)
SH = 4              # Festkomma fuer cv2 (1/16 Pixel)
F = 1 << SH


def parse_gerber(path):
    """-> Liste von Zeichenbefehlen (pol, kind, data) in mm, y nach oben."""
    txt = open(path).read()
    ap, cmds = {}, []
    pol, cur, x, y, region = 'D', None, 0.0, 0.0, None
    for blk in re.findall(r'%[^%]*%|[^*%\s][^*]*\*', txt):
        blk = blk.strip()
        if blk.startswith('%'):
            b = blk.strip('%').rstrip('*')
            m = re.match(r'ADD(\d+)([CRO]),([\d.]+)(?:X([\d.]+))?', b)
            if m: ap[int(m.group(1))] = (m.group(2), float(m.group(3)), float(m.group(4) or m.group(3)))
            elif b.startswith('LP'): pol = b[2]
            elif b.startswith('FS'): assert b == 'FSLAX46Y46', b
            elif b.startswith('MO'): assert b == 'MOMM', b
            continue
        b = blk.rstrip('*')
        if b in ('G01', 'M02'): continue
        if b == 'G36': region = []; continue
        if b == 'G37': cmds.append((pol, 'region', region)); region = None; continue
        m = re.fullmatch(r'D(\d+)', b)
        if m and int(m.group(1)) >= 10: cur = int(m.group(1)); continue
        m = re.fullmatch(r'(?:X(-?\d+))?(?:Y(-?\d+))?D0([123])', b)
        if not m: raise ValueError(f'{path}: unbekannter Befehl {b}')
        nx = int(m.group(1)) / 1e6 if m.group(1) else x
        ny = int(m.group(2)) / 1e6 if m.group(2) else y
        op = m.group(3)
        if region is not None:
            if op == '2': region.append((nx, ny))
            elif op == '1': region.append((nx, ny))
        elif op == '3': cmds.append((pol, 'flash', (ap[cur], nx, ny)))
        elif op == '1': cmds.append((pol, 'line', (ap[cur], x, y, nx, ny)))
        x, y = nx, ny
    return cmds


def parse_drill(path):
    tools, holes, cur = {}, [], None
    for line in open(path):
        line = line.strip()
        m = re.fullmatch(r'T(\d+)C([\d.]+)', line)
        if m: tools[int(m.group(1))] = float(m.group(2)); continue
        m = re.fullmatch(r'T(\d+)', line)
        if m: cur = int(m.group(1)); continue
        m = re.fullmatch(r'X([-\d.]+)Y([-\d.]+)(?:G85X([-\d.]+)Y([-\d.]+))?', line)
        if m:
            x1, y1 = float(m.group(1)), float(m.group(2))
            x2, y2 = (float(m.group(3)), float(m.group(4))) if m.group(3) else (x1, y1)
            holes.append((tools[cur], x1, y1, x2, y2))
    return holes


class Canvas:
    def __init__(self, W, H):
        self.W, self.H = W, H
        self.img = np.zeros((int(round(H * RES)) + 1, int(round(W * RES)) + 1), np.uint8)

    def p(self, x, y): return (int(round(x * RES * F)), int(round((self.H - y) * RES * F)))

    def circle(self, x, y, d, v):
        cv2.circle(self.img, self.p(x, y), int(round(d / 2 * RES * F)), v, -1, cv2.LINE_8, SH)

    def poly(self, pts, v):
        cv2.fillPoly(self.img, [np.array([self.p(*q) for q in pts], np.int32)], v, cv2.LINE_8, SH)

    def stadium(self, x1, y1, x2, y2, d, v):
        self.circle(x1, y1, d, v); self.circle(x2, y2, d, v)
        L = math.hypot(x2 - x1, y2 - y1)
        if L > 1e-9:
            nx, ny = -(y2 - y1) / L * d / 2, (x2 - x1) / L * d / 2
            self.poly([(x1 + nx, y1 + ny), (x2 + nx, y2 + ny), (x2 - nx, y2 - ny), (x1 - nx, y1 - ny)], v)

    def draw(self, cmds):
        for pol, kind, d in cmds:
            v = 255 if pol == 'D' else 0
            if kind == 'region': self.poly(d, v)
            elif kind == 'flash':
                (k, a, b), x, y = d
                if k == 'C': self.circle(x, y, a, v)
                elif k == 'R': self.poly([(x - a / 2, y - b / 2), (x + a / 2, y - b / 2), (x + a / 2, y + b / 2), (x - a / 2, y + b / 2)], v)
                else:
                    r = min(a, b)
                    if a >= b: self.stadium(x - (a - b) / 2, y, x + (a - b) / 2, y, r, v)
                    else: self.stadium(x, y - (b - a) / 2, x, y + (b - a) / 2, r, v)
            else:
                (k, a, b), x1, y1, x2, y2 = d
                assert k == 'C'
                self.stadium(x1, y1, x2, y2, a, v)
        return self.img > 0


def rasters(gdir, pf, W, H):
    def g(name, ext): return Canvas(W, H).draw(parse_gerber(os.path.join(gdir, f'{pf}-{name}.{ext}')))
    return dict(F=g('F_Cu', 'gtl'), B=g('B_Cu', 'gbl'), FM=g('F_Mask', 'gts'), BM=g('B_Mask', 'gbs'),
                S=g('F_Silkscreen', 'gto'), E=g('Edge_Cuts', 'gm1'),
                pth=parse_drill(os.path.join(gdir, f'{pf}-PTH.drl')), npth=parse_drill(os.path.join(gdir, f'{pf}-NPTH.drl')))


def px(x, y, H):
    """Layout-Koordinaten (y nach unten) -> Pixel (Zeile, Spalte)."""
    return int(round(y * RES)), int(round(x * RES))


class UF:
    def __init__(self): self.p = {}
    def f(self, a):
        self.p.setdefault(a, a)
        while self.p[a] != a: self.p[a] = self.p[self.p[a]]; a = self.p[a]
        return a
    def u(self, a, b): self.p[self.f(a)] = self.f(b)


def connectivity(R, pads, H, vias_xy):
    lab = {L: cv2.connectedComponents(R[L].astype(np.uint8), connectivity=8)[1] for L in ('F', 'B')}
    uf = UF()
    for d, x1, y1, x2, y2 in R['pth']:            # durchkontaktiert: beide Lagen an der Bohrung verbinden
        r, c = int(round((H - y1) * RES)), int(round(x1 * RES))   # Bohrdatei: y nach oben
        a, b = lab['F'][r, c], lab['B'][r, c]
        if a and b: uf.u(('F', a), ('B', b))
    node = {}
    for q in pads:
        if q.get('npth'): continue
        r, c = px(q['x'], q['y'], H)
        ls = ['F'] if q['smd'] else ['F', 'B']
        ids = [(L, lab[L][r, c]) for L in ls if lab[L][r, c]]
        for i in ids[1:]: uf.u(ids[0], i)
        node[(q['ref'], q['n'], q['x'], q['y'])] = uf.f(ids[0]) if ids else None
    node = {k: (uf.f(v) if v else None) for k, v in node.items()}
    return lab, uf, node


def check(bd, gdir, pf, verbose=True):
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import gerber_export as E
    G, rt = E.load(os.path.abspath(bd))
    pads = E.abs_pads(G)
    W, H = G.W, G.H
    R = rasters(gdir, pf, W, H)
    res = []
    # --- Netze
    lab, uf, node = connectivity(R, pads, H, None)
    netof = {}
    for q in pads:
        if q.get('npth'): continue        # Bohrung ohne Kupfer, kein Netz
        n = q['net'] or f'NC:{q["ref"]}.{q["n"]}'
        netof.setdefault(n if q['net'] else n + f'@{q["x"]:.1f}', set()).add(node[(q['ref'], q['n'], q['x'], q['y'])])
    groups = {}
    for n, s in netof.items():
        for gid in s: groups.setdefault(gid, set()).add(n)
    opens = [n for n, s in netof.items() if len(s) > 1 or None in s]
    shorts = [sorted(s) for gid, s in groups.items() if gid is not None and len(s) > 1]
    res.append(('Alle Netze durchgehend verbunden (Gerber + Bohrungen)', not opens, ', '.join(opens) or f'{len(netof)} Netze'))
    res.append(('Keine Kurzschluesse zwischen Netzen', not shorts, '; '.join('+'.join(s) for s in shorts) or 'keine'))
    # --- Kupferinseln und Abstaende
    gid_of = {}
    for L in ('F', 'B'):
        n = lab[L].max()
        gid_of[L] = np.zeros(n + 1, dtype=object)
        for i in range(1, n + 1): gid_of[L][i] = uf.f((L, i))
    used = {g for g in node.values() if g}
    for v in rt['vias']:
        r, c = px(v['x'], v['y'], H)
        for L in ('F', 'B'):
            if lab[L][r, c]: used.add(uf.f((L, lab[L][r, c])))
    isl = {L: [i for i in range(1, lab[L].max() + 1) if gid_of[L][i] not in used] for L in ('F', 'B')}
    nisl = sum(len(v) for v in isl.values())
    res.append(('Keine Kupferinseln ohne Anschluss', nisl == 0, f'{nisl} Inseln' if nisl else 'keine'))
    # Abstand zwischen verschiedenen Netzen (je Lage)
    worst = []
    for L in ('F', 'B'):
        lb = lab[L]
        G2 = np.zeros_like(lb)
        keys = {}
        for i in range(1, lb.max() + 1):
            k = gid_of[L][i]
            keys.setdefault(k, len(keys) + 1)
            G2[lb == i] = keys[k]
        for k, gi in keys.items():
            m = G2 == gi
            dt = cv2.distanceTransform((~m).astype(np.uint8), cv2.DIST_L2, 5) / RES
            other = (G2 != 0) & ~m
            if other.any():
                d = float(dt[other].min()) - 1.0 / RES   # Pixel-Kante
                nets = '+'.join(sorted(groups.get(k, {'?'})))
                worst.append((d, L, nets))
    worst.sort()
    dmin = worst[0][0] if worst else 99
    res.append(('Abstand zwischen verschiedenen Netzen >= 0,25 mm', dmin >= 0.25 - 1.5 / RES,
                f'kleinster Abstand {dmin:.2f} mm ({worst[0][1]}.Cu, {worst[0][2]})' if worst else ''))
    # Rand
    edge = np.ones_like(R['F'], np.uint8); edge[1:-1, 1:-1] = 0
    dte = cv2.distanceTransform((1 - edge).astype(np.uint8), cv2.DIST_L2, 5) / RES
    de = min(float(dte[R[L]].min()) for L in ('F', 'B'))
    res.append(('Kupfer-Randabstand >= 0,3 mm', de >= 0.3 - 1.5 / RES, f'{de:.2f} mm'))
    # unkontaktierte Bohrungen
    hn = np.zeros_like(R['F'], np.uint8)
    for d, x1, y1, x2, y2 in R['npth']:
        cv2.circle(hn, (int(x1 * RES * F), int((R['F'].shape[0] - 1 - y1 * RES) * F)), int(d / 2 * RES * F), 1, -1, cv2.LINE_8, SH)
    dth = cv2.distanceTransform((1 - hn).astype(np.uint8), cv2.DIST_L2, 5) / RES
    dn = min(float(dth[R[L]].min()) for L in ('F', 'B')) if R['npth'] else 99
    res.append(('Kupfer zu Befestigungsbohrungen >= 0,4 mm', dn >= 0.4 - 1.5 / RES, f'{dn:.2f} mm'))
    # Restring
    rings = []
    for d, x1, y1, x2, y2 in R['pth']:
        r, c = int(round(R['F'].shape[0] - 1 - y1 * RES)), int(round(x1 * RES))
        rr = int((d / 2 + 0.6) * RES)
        for L in ('F', 'B'):
            sub = R[L][max(0, r - rr):r + rr + 1, max(0, c - rr):c + rr + 1]
            yy, xx = np.mgrid[max(0, r - rr) - r:min(R[L].shape[0], r + rr + 1) - r, max(0, c - rr) - c:min(R[L].shape[1], c + rr + 1) - c]
            dist = np.hypot(yy, xx) / RES
            gap = (~sub) & (dist >= d / 2)
            ring = float(dist[gap].min() - d / 2) if gap.any() else 0.6
            if x1 == x2 and y1 == y2: rings.append((ring, d, x1, y1, L))
    rmin = min(rings)
    res.append(('Restring an allen durchkontaktierten Bohrungen >= 0,15 mm', rmin[0] >= 0.15 - 1.5 / RES,
                f'kleinster {rmin[0]:.2f} mm (Bohrung {rmin[1]} bei {rmin[2]:.1f}/{rmin[3]:.1f})'))
    # Loetstopp: jedes Pad offen, Druck nicht auf offenem Kupfer
    miss = [f'{q["ref"]}.{q["n"]}' for q in pads if not R['FM'][px(q['x'], q['y'], H)] or (q['drill'] and not R['BM'][px(q['x'], q['y'], H)])]
    res.append(('Loetstopp-Oeffnung an allen Pads (beide Seiten)', not miss, ', '.join(miss) or f'{len(pads)} Pads'))
    vt = sum(1 for v in rt['vias'] if R['FM'][px(v['x'], v['y'], H)])
    res.append(('Vias mit Loetstopp abgedeckt', vt == 0, f'{len(rt["vias"])} Vias' + (f', {vt} offen' if vt else '')))
    sp = int((R['S'] & R['FM'] & R['F']).sum())
    res.append(('Bestueckungsdruck nicht auf Loetflaechen', sp == 0, f'{sp / RES / RES:.3f} mm2 Ueberlappung'))
    # Druck: duennste Linie (Erosion)
    k = max(1, int(round(0.12 * RES / 2)))
    er = cv2.erode(R['S'].astype(np.uint8), cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (2 * k + 1, 2 * k + 1)))
    lost = cv2.connectedComponents(R['S'].astype(np.uint8))[0] - cv2.connectedComponents(er)[0]
    res.append(('Druck: keine Strukturen duenner als 0,12 mm', lost <= 0, f'{max(lost, 0)} zu duenne Teile' if lost > 0 else 'ok'))
    # Kontur
    res.append(('Platinenkontur geschlossen', bool(R['E'][0, :].all() and R['E'][-1, :].all() and R['E'][:, 0].all() and R['E'][:, -1].all()), f'{W} x {H} mm'))
    res.append((f'Bohrungen: {len(R["pth"])} durchkontaktiert, {len(R["npth"])} ohne Kontakt', True,
                'Durchmesser ' + ', '.join(f'{d:g}' for d in sorted({h[0] for h in R['pth'] + R['npth']}))))
    if verbose:
        for n, ok, d in res: print(('[OK]     ' if ok else '[FEHLER] ') + n + (f'  ({d})' if d else ''))
    return res, R, lab, isl, G


def find_islands(gdir, pf, G, pads):
    """Kupferinseln auf B.Cu (Flaechenreste ohne Anschluss) als Polygone in mm zurueckgeben."""
    import gerber_export as E
    R = rasters(gdir, pf, G.W, G.H)
    lab, uf, node = connectivity(R, pads, G.H, None)
    used = {g for g in node.values() if g}
    out = []
    for i in range(1, lab['B'].max() + 1):
        if uf.f(('B', i)) in used: continue
        m = (lab['B'] == i).astype(np.uint8)
        m = cv2.dilate(m, np.ones((5, 5), np.uint8))
        cs, _ = cv2.findContours(m, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
        for cnt in cs:
            pts = [(float(p[0][0]) / RES, float(p[0][1]) / RES) for p in cnt]   # Layout-Koordinaten (y nach unten)
            if len(pts) >= 3: out.append(pts)
    return out


def render(R, path, W, H, scale=1.0):
    """Ansicht von oben: Platine gruen, B.Cu dunkel, F.Cu hell, Druck weiss, Bohrungen schwarz."""
    h, w = R['F'].shape
    img = np.zeros((h, w, 3), np.uint8); img[:] = (40, 90, 30)
    img[R['B']] = (60, 140, 70)
    img[R['F']] = (90, 190, 110)
    img[R['F'] & R['FM']] = (90, 180, 210)
    img[R['S']] = (240, 240, 240)
    for d, x1, y1, x2, y2 in R['pth'] + R['npth']:
        p1 = (int(x1 * RES), int(h - 1 - y1 * RES)); p2 = (int(x2 * RES), int(h - 1 - y2 * RES))
        cv2.line(img, p1, p2, (20, 20, 20), max(1, int(d * RES)))
        cv2.circle(img, p1, int(d / 2 * RES), (20, 20, 20), -1)
        cv2.circle(img, p2, int(d / 2 * RES), (20, 20, 20), -1)
    if scale != 1.0: img = cv2.resize(img, None, fx=scale, fy=scale, interpolation=cv2.INTER_AREA)
    cv2.imwrite(path, img)


if __name__ == '__main__':
    bd, gd, pf = sys.argv[1:4]
    res, R, lab, isl, G = check(bd, gd, pf)
    render(R, os.path.join(gd, f'{pf}-ansicht_gerber.png'), G.W, G.H, 0.5)
    sys.exit(0 if all(ok for _, ok, _ in res) else 1)
