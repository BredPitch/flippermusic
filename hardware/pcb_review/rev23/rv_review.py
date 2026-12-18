#!/usr/bin/env python3
"""Unabhaengige Pruefung Music Studio Shield Rev 2.2.
Verfahren A: Raster 0,01 mm + euklidische Distanztransformation (scipy) je Netz/Lage.
Verfahren B: analytische Kern-Geometrie (Punkt/Strecke/Polygon + Radius) zur Verfeinerung der Minima.
Zonenfuellung, Konnektivitaet (Komponenten-Labeling), Soll/Ist-Netzliste, Lötseiten-Analyse."""
import sys, math, json, itertools, collections
import numpy as np
from scipy import ndimage as ndi
sys.path.insert(0, '/mnt/user-data/outputs/pcb_review/rev23')
import rv_model as RM

SRC = '/mnt/user-data/outputs/pcb_review/rev23/input_copy.kicad_pcb'
OUT = '/mnt/user-data/outputs/pcb_review/rev23/'
RES = 0.01
X0, Y0 = -1.0, -1.0
M = RM.load(SRC)

# Board-Outline
assert M['edges'] and M['edges'][0][0] == 'gr_rect'
_, BX1, BY1, BX2, BY2 = M['edges'][0]
NX = int(round((BX2 - X0 + 1) / RES)); NY = int(round((BY2 - Y0 + 1) / RES))
LAYERS = ('F.Cu', 'B.Cu')

# Netz-IDs: unbeschaltete Pads bekommen eigene Pseudo-Netze
NETNAME = dict(M['nets'])
pseudo = 1000
for P in M['pads']:
    if P.netid == 0 and P.cu:
        P.netid = pseudo; NETNAME[pseudo] = f"<NC {P.ref}.{P.num}>"; pseudo += 1
GND = [k for k, v in M['nets'].items() if v == 'GND'][0]

def ij(x, y):
    return int(math.floor((x - X0) / RES)), int(math.floor((y - Y0) / RES))

def prim_mask(pr, extra=0.0):
    """liefert (i0,j0,mask) fuer Primitive (aufgeblasen um extra)."""
    pts = pr.points(); r = pr.r + extra
    xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
    i0, j0 = ij(min(xs) - r - 2 * RES, min(ys) - r - 2 * RES)
    i1, j1 = ij(max(xs) + r + 2 * RES, max(ys) + r + 2 * RES)
    i0, j0 = max(i0, 0), max(j0, 0); i1, j1 = min(i1, NX - 1), min(j1, NY - 1)
    X = X0 + (np.arange(i0, i1 + 1) + 0.5) * RES
    Y = Y0 + (np.arange(j0, j1 + 1) + 0.5) * RES
    XX, YY = np.meshgrid(X, Y)
    if pr.kind == 'pt':
        d = np.hypot(XX - pts[0][0], YY - pts[0][1])
        m = d <= r
    elif pr.kind == 'seg':
        (ax, ay), (bx, by) = pr.data
        dx, dy = bx - ax, by - ay; L2 = dx * dx + dy * dy
        t = np.zeros_like(XX) if L2 == 0 else np.clip(((XX - ax) * dx + (YY - ay) * dy) / L2, 0, 1)
        d = np.hypot(XX - (ax + t * dx), YY - (ay + t * dy))
        m = d <= r
    else:  # konvexes Polygon (Rechteck)
        P = pr.data; n = len(P)
        inside = np.ones_like(XX, bool)
        sgn = 1 if sum((P[(k+1)%n][0]-P[k][0])*(P[(k+1)%n][1]+P[k][1]) for k in range(n)) < 0 else -1
        for k in range(n):
            (x1, y1), (x2, y2) = P[k], P[(k + 1) % n]
            cr = (x2 - x1) * (YY - y1) - (y2 - y1) * (XX - x1)
            inside &= (cr * sgn >= 0) if True else None
        if not inside.any():  # Orientierung andersrum
            inside = np.ones_like(XX, bool)
            for k in range(n):
                (x1, y1), (x2, y2) = P[k], P[(k + 1) % n]
                inside &= ((x2 - x1) * (YY - y1) - (y2 - y1) * (XX - x1)) * -sgn >= 0
        m = inside
        if r > 0:
            dmin = np.full_like(XX, 1e9)
            for k in range(n):
                (ax, ay), (bx, by) = P[k], P[(k + 1) % n]
                dx, dy = bx - ax, by - ay; L2 = dx * dx + dy * dy
                t = np.clip(((XX - ax) * dx + (YY - ay) * dy) / L2, 0, 1)
                dmin = np.minimum(dmin, np.hypot(XX - (ax + t * dx), YY - (ay + t * dy)))
            m = m | (dmin <= r)
    return i0, j0, m

PRIMS = RM.all_prims(M)
for pr in PRIMS:
    if pr.netid == 0 and hasattr(pr.obj, 'netid'): pr.netid = pr.obj.netid

# ---------------------------------------------------------------- Raster der Leiterbahnen/Pads
owner = {L: np.zeros((NY, NX), np.int16) for L in LAYERS}
shorts = collections.defaultdict(lambda: [0, None])
for pr in PRIMS:
    i0, j0, m = prim_mask(pr)
    O = owner[pr.layer][j0:j0 + m.shape[0], i0:i0 + m.shape[1]]
    clash = m & (O != 0) & (O != pr.netid)
    if clash.any():
        for other in np.unique(O[clash]):
            key = (pr.layer,) + tuple(sorted((int(other), pr.netid)))
            jj, ii = np.argwhere(clash & (O == other))[0]
            shorts[key][0] += int((clash & (O == other)).sum())
            shorts[key][1] = (X0 + (i0 + ii + .5) * RES, Y0 + (j0 + jj + .5) * RES)
    O[m] = pr.netid

# ---------------------------------------------------------------- Zonenfuellung B.Cu (eigenes Modell)
Z = M['zones'][0]
zc = Z['clearance']; tg = Z['thermal_gap']; tb = Z['thermal_bridge']; mt = Z['min_thickness']
EDGE_CLR = 0.4    # Vorgabe Auftrag: 0,4 mm Rand (Zone liegt ohnehin 0,4 mm innen)
HOLE_CLR = 0.5
L = Z['layer']
X = X0 + (np.arange(NX) + .5) * RES; Y = Y0 + (np.arange(NY) + .5) * RES
zpoly = Z['pts']
zx0, zx1 = min(p[0] for p in zpoly), max(p[0] for p in zpoly)
zy0, zy1 = min(p[1] for p in zpoly), max(p[1] for p in zpoly)
zone = np.zeros((NY, NX), bool)
ia, ja = ij(max(zx0, BX1 + EDGE_CLR), max(zy0, BY1 + EDGE_CLR)); ib, jb = ij(min(zx1, BX2 - EDGE_CLR), min(zy1, BY2 - EDGE_CLR))
zone[ja:jb, ia:ib] = True
foreign = (owner[L] != 0) & (owner[L] != Z['netid'])
d_foreign = ndi.distance_transform_edt(~foreign) * RES
zone &= d_foreign > zc + RES / 2
# Bohrungen (NPTH + alle Bohrungen) mit Lochabstand
holes = np.zeros((NY, NX), bool)
for P in M['pads']:
    if P.drill > 0:
        i0, j0, m = prim_mask(RM.Prim('pt', (P.x, P.y), (max(P.drill_oval) if P.drill_oval else P.drill) / 2, L, 0, None, ''), HOLE_CLR if P.kind == 'np_thru_hole' else 0)
        holes[j0:j0 + m.shape[0], i0:i0 + m.shape[1]] |= m
zone &= ~holes
# GND-THT-Pads: Thermal (Spalt tg, Speichen tb). Annahme KiCad-Standard: Rundpad 45 Grad, Rechteckpad 0/90 Grad
gnd_tht = [P for P in M['pads'] if P.netid == Z['netid'] and L in P.cu]
for P in gnd_tht:   # Thermal-Spalt um eigene GND-Pads freistellen
    pp = [q for q in RM.pad_prims(P) if q.layer == L][0]
    i0p, j0p, padm = prim_mask(pp, tg)
    zone[j0p:j0p + padm.shape[0], i0p:i0p + padm.shape[1]] &= ~padm
spokes = np.zeros((NY, NX), bool)
spoke_masks = {}
for P in gnd_tht:
    ang0 = 45.0 if P.shape == 'circle' else 0.0   # Annahme KiCad-Standard
    rp = max(P.sx, P.sy) / 2
    lst = []
    for k in range(4):
        a = math.radians(ang0 + 90 * k)
        ex, ey = P.x + math.cos(a) * (rp + tg + 0.2), P.y + math.sin(a) * (rp + tg + 0.2)
        pr = RM.Prim('seg', ((P.x, P.y), (ex, ey)), tb / 2, L, 0, None, '')
        i0, j0, m = prim_mask(pr)
        dfs = d_foreign[j0:j0 + m.shape[0], i0:i0 + m.shape[1]]
        if (m & ~(dfs > zc + RES / 2)).any():
            lst.append(None); continue          # Speiche wuerde Fremdkupfer verletzen
        spokes[j0:j0 + m.shape[0], i0:i0 + m.shape[1]] |= m
        lst.append((i0, j0, m, (ex, ey)))
    spoke_masks[(P.ref, P.num)] = lst
# Mindestdicke: Oeffnung mit Kreis-Strukturelement Radius mt/2
rr = int(round(mt / 2 / RES))
yy, xx = np.mgrid[-rr:rr + 1, -rr:rr + 1]; disk = (xx * xx + yy * yy) <= rr * rr
zone_open = ndi.binary_opening(zone, structure=disk)
removed_thin = zone & ~zone_open
zone = zone_open
# Speichen nur dort, wo sie auf (gefuellte) Zone treffen
zone_fill = zone | (spokes & ~holes)
# Inseln: nur Teile, die GND-Pads/-Vias beruehren, bleiben
gnd_cu = (owner[L] == Z['netid'])
lab, nlab = ndi.label(zone_fill | gnd_cu)
keep = set(np.unique(lab[gnd_cu])) - {0}
islands = []
for k in range(1, nlab + 1):
    if k not in keep:
        area = (lab == k).sum() * RES * RES
        jj, ii = np.argwhere(lab == k)[0]
        islands.append((area, X0 + ii * RES, Y0 + jj * RES))
zone_final = zone_fill & np.isin(lab, list(keep))
# Spoke-Zaehlung: Speichen, deren Aussenende auf verbleibender Flaeche (ohne Speichen) landet
spoke_info = {}
for key, lst in spoke_masks.items():
    n = 0
    for it in lst:
        if it is None: continue
        ex, ey = it[3]; i, j = ij(ex, ey)
        if zone_open[j-3:j+4, i-3:i+4].any() and np.isin(lab[j, i], list(keep)): n += 1
    spoke_info[key] = n

# ---------------------------------------------------------------- Konnektivitaet (Labeling je Lage)
copper = {Lr: owner[Lr] != 0 for Lr in LAYERS}
copper['B.Cu'] = copper['B.Cu'] | zone_final
comp = {}
for Lr in LAYERS:
    comp[Lr], _ = ndi.label(copper[Lr], structure=np.ones((3, 3)))
parent = {}
def find(a):
    while parent.setdefault(a, a) != a:
        parent[a] = parent.setdefault(parent[a], parent[a]); a = parent[a]
    return a
def union(a, b): parent[find(a)] = find(b)

def label_at(Lr, x, y):
    i, j = ij(x, y); return ('C', Lr, int(comp[Lr][j, i]))
# Pads/Vias verbinden Lagen
nodes = {}
for P in M['pads']:
    if not P.cu: continue
    key = ('P', P.ref, P.num); nodes[key] = P
    for Lr in P.cu:
        lb = label_at(Lr, P.x, P.y)
        if lb[2] == 0: print('WARN pad center not copper', P)
        union(key, lb)
for V in M['vias']:
    for Lr in LAYERS: union(('V', V.idx), label_at(Lr, V.x, V.y))
groups = collections.defaultdict(list)
for key, P in nodes.items():
    groups[find(key)].append(P)
actual = sorted([sorted(g, key=lambda p: (p.ref, p.num)) for g in groups.values()], key=lambda g: (g[0].ref, g[0].num))

# ---------------------------------------------------------------- Abstands-DRC Verfahren A (Raster/EDT)
MARG = 0.8
pairs = {}
for Lr in LAYERS:
    O = owner[Lr].copy()
    if Lr == 'B.Cu': O[zone_final & (O == 0)] = Z['netid']
    for n in np.unique(O):
        if n == 0: continue
        js, is_ = np.nonzero(O == n)
        a0 = max(js.min() - int(MARG / RES), 0); a1 = min(js.max() + int(MARG / RES), NY - 1)
        b0 = max(is_.min() - int(MARG / RES), 0); b1 = min(is_.max() + int(MARG / RES), NX - 1)
        sub = O[a0:a1 + 1, b0:b1 + 1]
        d = ndi.distance_transform_edt(sub != n) * RES
        oth = (sub != 0) & (sub != n)
        for m in np.unique(sub[oth]):
            mm = sub == m
            dm = np.where(mm, d, 1e9); k = np.argmin(dm); g = dm.flat[k] - RES  # Kante-Kante
            if g < MARG - 0.1:
                jj, ii = divmod(k, sub.shape[1])
                key = (Lr,) + tuple(sorted((int(n), int(m))))
                val = (round(g, 3), X0 + (b0 + ii + .5) * RES, Y0 + (a0 + jj + .5) * RES)
                if key not in pairs or pairs[key][0] > val[0]: pairs[key] = val

# ---------------------------------------------------------------- Verfahren B (analytisch) fuer Objektpaare
def analytic_pairs(thr=0.6):
    out = []
    byl = collections.defaultdict(list)
    for pr in PRIMS: byl[pr.layer].append(pr)
    for Lr, lst in byl.items():
        for A, B in itertools.combinations(lst, 2):
            if A.netid == B.netid: continue
            # Bounding-Box-Vorfilter
            pa, pb = A.points(), B.points()
            if (min(p[0] for p in pa) - A.r > max(p[0] for p in pb) + B.r + thr or
                min(p[0] for p in pb) - B.r > max(p[0] for p in pa) + A.r + thr or
                min(p[1] for p in pa) - A.r > max(p[1] for p in pb) + B.r + thr or
                min(p[1] for p in pb) - B.r > max(p[1] for p in pa) + A.r + thr):
                continue
            g = RM.gap(A, B)
            if g < thr: out.append((round(g, 4), Lr, A, B))
    return sorted(out, key=lambda t: t[0])
APAIRS = analytic_pairs()

# ---------------------------------------------------------------- Rand, Bohrungen, Restring
edge_min = []
for pr in PRIMS:
    pts = pr.points()
    dx = min(min(p[0] - BX1, BX2 - p[0]) for p in pts) if pr.kind != 'poly' else min(min(p[0] - BX1, BX2 - p[0]) for p in pts)
    dy = min(min(p[1] - BY1, BY2 - p[1]) for p in pts)
    edge_min.append((round(min(dx, dy) - pr.r, 3), pr.label, pr.layer))
edge_min.sort()
# Bohrung -> fremdes Kupfer (je Lage), Bohrung -> Bohrung
drills = []
for P in M['pads']:
    if P.drill > 0: drills.append(((P.x, P.y), max(P.drill_oval) if P.drill_oval else P.drill, P.netid, f"Pad {P.ref}.{P.num}", P.kind))
for V in M['vias']:
    drills.append(((V.x, V.y), V.drill, V.netid, f"Via#{V.idx} {V.net}", 'via'))
hole_cu = []
for (c, dr, nid, lab_, kind) in drills:
    H = RM.Prim('pt', c, dr / 2, None, nid, None, lab_)
    for pr in PRIMS:
        if pr.netid == nid and kind != 'np_thru_hole': continue
        if pr.obj is not None and hasattr(pr.obj, 'x') and getattr(pr.obj, 'x', None) == c[0] and getattr(pr.obj, 'y', None) == c[1]:
            if kind != 'np_thru_hole': continue
        g = RM.gap(H, pr)
        if g < 0.6: hole_cu.append((round(g, 3), lab_, pr.label, pr.layer))
hole_cu.sort()
hole_hole = []
for a, b in itertools.combinations(drills, 2):
    g = math.hypot(a[0][0] - b[0][0], a[0][1] - b[0][1]) - a[1] / 2 - b[1] / 2
    hole_hole.append((round(g, 3), a[3], b[3], a[2] == b[2]))
hole_hole.sort()
rings = []
for P in M['pads']:
    if P.drill > 0 and P.cu:
        rings.append((round((min(P.sx, P.sy) - P.drill) / 2, 3), f"{P.ref}.{P.num}", P.sx, P.drill))
for V in M['vias']:
    rings.append((round((V.size - V.drill) / 2, 3), f"Via#{V.idx}", V.size, V.drill))
rings.sort()

# ---------------------------------------------------------------- Bahn-Topologie: Winkel, Stummel, Doppel
def eq(a, b, t=1e-4): return abs(a[0] - b[0]) < t and abs(a[1] - b[1]) < t
def touches_obj(pt, S, Lr, r):
    """beruehrt Endpunkt pt (mit Radius r) ein anderes Kupferobjekt gleichen Netzes auf Lage Lr?"""
    me = RM.Prim('pt', pt, r, Lr, S.netid, None, '')
    hits = []
    for pr in PRIMS:
        if pr.layer != Lr or pr.netid != S.netid or pr.obj is S: continue
        if RM.gap(me, pr) <= 1e-6: hits.append(pr.label)
    return hits
angles, stubs, dups = [], [], []
for S in M['segs']:
    for end in ((S.x1, S.y1), (S.x2, S.y2)):
        h = touches_obj(end, S, S.layer, S.w / 2)
        if not h: stubs.append((S.idx, S.net, S.layer, end))
for A, B in itertools.combinations(M['segs'], 2):
    if A.layer != B.layer or A.netid != B.netid: continue
    ea = [(A.x1, A.y1), (A.x2, A.y2)]; eb = [(B.x1, B.y1), (B.x2, B.y2)]
    if (eq(ea[0], eb[0]) and eq(ea[1], eb[1])) or (eq(ea[0], eb[1]) and eq(ea[1], eb[0])):
        dups.append((A.idx, B.idx, 'identisch'))
        continue
    # kollinear ueberlappend
    va = (ea[1][0] - ea[0][0], ea[1][1] - ea[0][1]); vb = (eb[1][0] - eb[0][0], eb[1][1] - eb[0][1])
    cr = va[0] * vb[1] - va[1] * vb[0]
    if abs(cr) < 1e-6 and RM.pt_seg(*eb[0], *ea[0], *ea[1]) < 1e-4:
        la = math.hypot(*va)
        t = sorted([((p[0] - ea[0][0]) * va[0] + (p[1] - ea[0][1]) * va[1]) / la for p in eb])
        ov = min(la, t[1]) - max(0, t[0])
        if ov > 1e-3: dups.append((A.idx, B.idx, f'kollinear ueberlappend {ov:.2f} mm'))
    for pa in ea:
        for pb in eb:
            if eq(pa, pb):
                qa = ea[1] if pa is ea[0] else ea[0]; qb = eb[1] if pb is eb[0] else eb[0]
                v1 = (qa[0] - pa[0], qa[1] - pa[1]); v2 = (qb[0] - pb[0], qb[1] - pb[1])
                n1, n2 = math.hypot(*v1), math.hypot(*v2)
                if n1 * n2 == 0: continue
                ang = math.degrees(math.acos(max(-1, min(1, (v1[0] * v2[0] + v1[1] * v2[1]) / (n1 * n2)))))
                # beteiligte Endpunkte in Pad? dann egal
                in_pad = any(p.netid == A.netid and A.layer in p.cu and RM.gap(RM.Prim('pt', pa, 0, A.layer, 0, None, ''), pp) <= 0
                             for p in M['pads'] for pp in RM.pad_prims(p) if pp.layer == A.layer)
                angles.append((round(ang, 1), A.idx, B.idx, A.net, A.layer, pa, in_pad))
# T-Abzweige (Endpunkt auf Mitte einer anderen Bahn) -> Winkel
tees = []
for A in M['segs']:
    for pa in ((A.x1, A.y1), (A.x2, A.y2)):
        for B in M['segs']:
            if B is A or B.layer != A.layer or B.netid != A.netid: continue
            if eq(pa, (B.x1, B.y1)) or eq(pa, (B.x2, B.y2)): continue
            d = RM.pt_seg(*pa, B.x1, B.y1, B.x2, B.y2)
            if d < (A.w + B.w) / 2:
                tees.append((A.idx, B.idx, A.net, A.layer, pa, round(d, 3)))
# Bahnen durch Pads (gleiches Netz, nicht am Endpunkt)
through = []
for S in M['segs']:
    sp = RM.Prim('seg', ((S.x1, S.y1), (S.x2, S.y2)), S.w / 2, S.layer, S.netid, S, '')
    for P in M['pads']:
        for pp in RM.pad_prims(P):
            if pp.layer != S.layer: continue
            if RM.gap(sp, pp) < 0:
                e_in = [RM.gap(RM.Prim('pt', e, 0, S.layer, 0, None, ''), pp) <= 1e-6 for e in ((S.x1, S.y1), (S.x2, S.y2))]
                if not any(e_in):
                    through.append((S.idx, S.net, f"{P.ref}.{P.num}", P.net, P.netid == S.netid))
# Bahnen unter Bauteilkoerpern (SMD-Courtyard, Bahn verbindet das Bauteil nicht)
under = []
for F in M['fps']:
    if F['crtyd'] is None: continue
    x1, y1, x2, y2 = F['crtyd']
    if 'smd' not in F['attr']: continue
    poly = RM.Prim('poly', [(x1, y1), (x2, y1), (x2, y2), (x1, y2)], 0, 'F.Cu', -1, None, F['ref'])
    fpnets = {p.netid for p in F['pads']}
    for S in M['segs']:
        if S.layer != 'F.Cu': continue
        sp = RM.Prim('seg', ((S.x1, S.y1), (S.x2, S.y2)), S.w / 2, S.layer, S.netid, S, '')
        if RM.gap(sp, poly) < 0:
            # verbindet das Segment ein Pad dieses Bauteils?
            conn = any(RM.gap(sp, pp) <= 0 for p in F['pads'] for pp in RM.pad_prims(p) if p.netid == S.netid and pp.layer == 'F.Cu')
            if not conn: under.append((F['ref'], S.idx, S.net))
# Vias in/an SMD-Pads
via_in_pad = []
for V in M['vias']:
    vp = RM.Prim('pt', (V.x, V.y), V.size / 2, 'F.Cu', V.netid, V, '')
    for P in M['pads']:
        if P.kind != 'smd': continue
        for pp in RM.pad_prims(P):
            g = RM.gap(vp, pp)
            if g < 0: via_in_pad.append((V.idx, V.net, f"{P.ref}.{P.num}", round(-g, 3), (V.x, V.y)))

# ---------------------------------------------------------------- Loetseite (B.Cu) fuer THT-Pads
solder = []
OB = owner['B.Cu'].copy(); OB[zone_final & (OB == 0)] = Z['netid']
for P in M['pads']:
    if P.kind != 'thru_hole': continue
    pp = [p for p in RM.pad_prims(P) if p.layer == 'B.Cu'][0]
    i0, j0, m = prim_mask(pp, 1.0)
    sub = OB[j0:j0 + m.shape[0], i0:i0 + m.shape[1]]
    i0b, j0b, mp = prim_mask(pp)
    padm = np.zeros_like(m); padm[j0b - j0:j0b - j0 + mp.shape[0], i0b - i0:i0b - i0 + mp.shape[1]] = mp
    d = ndi.distance_transform_edt(~padm) * RES
    fo = (sub != 0) & (sub != P.netid)
    gB = float(d[fo].min() - RES) if fo.any() else 9.9
    # Art des naechsten Fremdkupfers
    kind = ''
    if fo.any():
        k = np.argmin(np.where(fo, d, 1e9)); jj, ii = divmod(k, m.shape[1])
        nid = sub[jj, ii]; kind = NETNAME.get(int(nid), str(nid))
        zone_px = zone_final[j0 + jj, i0 + ii] and owner['B.Cu'][j0 + jj, i0 + ii] == 0
        kind += ' (Zone)' if zone_px else ''
    # F.Cu-Seite analog (ueber Pads/Bahnen)
    OF = owner['F.Cu'][j0:j0 + m.shape[0], i0:i0 + m.shape[1]]
    foF = (OF != 0) & (OF != P.netid)
    gF = float(d[foF].min() - RES) if foF.any() else 9.9
    solder.append((round(gB, 3), round(gF, 3), f"{P.ref}.{P.num}", P.net, kind, P.sx, P.drill))
solder.sort()

# ---------------------------------------------------------------- Ergebnis-Dump
res = {
    'board': (BX1, BY1, BX2, BY2), 'nets': {k: v for k, v in NETNAME.items()},
    'counts': {'pads': len(M['pads']), 'segs': len(M['segs']), 'vias': len(M['vias']),
               'segs_B': sum(1 for s in M['segs'] if s.layer == 'B.Cu')},
    'zone': {k: v for k, v in Z.items() if k != 'pts'}, 'zone_pts': Z['pts'],
    'zone_area_mm2': float(zone_final.sum() * RES * RES), 'islands': islands,
    'thin_removed_mm2': float(removed_thin.sum() * RES * RES),
    'spokes': {f"{a}.{b}": v for (a, b), v in spoke_info.items()},
    'shorts': {f"{k}": v for k, v in shorts.items()},
    'pairsA': sorted([(v[0], k[0], NETNAME.get(k[1]), NETNAME.get(k[2]), round(v[1], 2), round(v[2], 2)) for k, v in pairs.items()]),
    'pairsB': [(g, Lr, A.label, B.label) for g, Lr, A, B in APAIRS],
    'edge_min': edge_min[:12], 'hole_cu': hole_cu[:25], 'hole_hole': hole_hole[:12], 'rings': rings,
    'angles': angles, 'tees': tees, 'stubs': stubs, 'dups': dups, 'through': through, 'under': under,
    'via_in_pad': via_in_pad, 'solder': solder,
    'actual_groups': [[f"{p.ref}.{p.num}" for p in g] for g in actual],
    'widths': sorted(set((s.net, s.w) for s in M['segs'])),
    'pad_to_mask': M['pad_to_mask'],
}
json.dump(res, open(OUT + 'rv_results.json', 'w'), indent=1, default=str)
np.savez_compressed(OUT + 'rv_raster.npz', F=owner['F.Cu'], B=owner['B.Cu'], Z=zone_final)
print('done', len(APAIRS), 'analytic pairs <0.6;', len(pairs), 'raster pairs')
