#!/usr/bin/env python3
"""Unabhaengiger KiCad-s-expression-Parser + Geometriemodell (Review, nicht vom Design-Autor).
Importiert NICHTS aus dem Design-Ordner. Liest nur eine Kopie der .kicad_pcb."""
import math, re

# ---------------------------------------------------------------- s-expr
_tok = re.compile(r'\s*(\(|\)|"(?:[^"\\]|\\.)*"|[^\s()"]+)')

def parse_sexpr(text):
    stack, cur = [], []
    pos = 0
    for m in _tok.finditer(text):
        t = m.group(1)
        if t == '(':
            stack.append(cur); cur = []
        elif t == ')':
            done = cur; cur = stack.pop(); cur.append(done)
        else:
            if t.startswith('"'):
                t = bytes(t[1:-1], 'utf-8').decode('unicode_escape')
                cur.append(('S', t))
            else:
                cur.append(t)
    assert not stack
    return cur[0]

def head(n):
    return n[0] if isinstance(n, list) and n and isinstance(n[0], str) else None

def children(n, name):
    return [c for c in n if isinstance(c, list) and head(c) == name]

def child(n, name):
    c = children(n, name)
    return c[0] if c else None

def sval(v):
    return v[1] if isinstance(v, tuple) else v

def fl(v):
    return float(sval(v))

# ---------------------------------------------------------------- model
class Pad:
    def __repr__(self):
        return f"{self.ref}.{self.num}({self.net})"

class Seg:
    pass

class Via:
    pass

def rot(x, y, ang):
    a = math.radians(-ang)  # KiCad: positive = CCW on screen (y down) -> clockwise math
    c, s = math.cos(a), math.sin(a)
    return x * c - y * s, x * s + y * c

def load(path):
    root = parse_sexpr(open(path, encoding='utf-8').read())
    M = {'nets': {}, 'pads': [], 'segs': [], 'vias': [], 'zones': [], 'edges': [], 'fps': []}
    for n in children(root, 'net'):
        M['nets'][int(n[1])] = sval(n[2])
    for fp in children(root, 'footprint'):
        at = child(fp, 'at'); fx, fy = fl(at[1]), fl(at[2]); fr = fl(at[3]) if len(at) > 3 else 0.0
        ref = None
        for p in children(fp, 'property'):
            if sval(p[1]) == 'Reference': ref = sval(p[2])
        for p in children(fp, 'fp_text'):
            if sval(p[1]) == 'reference': ref = sval(p[2])
        attr = child(fp, 'attr')
        F = {'ref': ref, 'lib': sval(fp[1]), 'x': fx, 'y': fy, 'rot': fr,
             'attr': [sval(a) for a in attr[1:]] if attr else [], 'crtyd': None, 'silk': [], 'pads': []}
        for r in children(fp, 'fp_rect'):
            lay = sval(child(r, 'layer')[1])
            s = child(r, 'start'); e = child(r, 'end')
            box = (fx + fl(s[1]), fy + fl(s[2]), fx + fl(e[1]), fy + fl(e[2]))
            if 'CrtYd' in lay: F['crtyd'] = box
            if 'Silk' in lay: F['silk'].append(('rect', box))
        for g in children(fp, 'fp_line'):
            lay = sval(child(g, 'layer')[1])
            if 'Silk' in lay:
                st = child(g, 'stroke'); w = fl(child(st, 'width')[1]) if st else fl(child(g, 'width')[1])
                a = child(g, 'start'); b = child(g, 'end')
                ax_, ay_ = rot(fl(a[1]), fl(a[2]), fr); bx_, by_ = rot(fl(b[1]), fl(b[2]), fr)
                F.setdefault('silk_lines', []).append(((fx + ax_, fy + ay_), (fx + bx_, fy + by_), w))
        for kind in ('fp_circle', 'fp_arc', 'fp_poly'):
            for g in children(fp, kind):
                lay = sval(child(g, 'layer')[1])
                if 'Silk' in lay: F['silk'].append((kind, g))
        # Referenz-Text (Silk) mitnehmen
        for p in children(fp, 'property'):
            if sval(p[1]) == 'Reference':
                pa = child(p, 'at'); lay = sval(child(p, 'layer')[1])
                eff = child(p, 'effects'); font = child(eff, 'font') if eff else None
                sz = child(font, 'size') if font else None; th = child(font, 'thickness') if font else None
                F['reftext'] = {'x': fx + fl(pa[1]), 'y': fy + fl(pa[2]), 'layer': lay, 'text': sval(p[2]),
                                'h': fl(sz[1]) if sz else 1.0, 'th': fl(th[1]) if th else 0.15}
        for p in children(fp, 'pad'):
            P = Pad()
            P.ref = ref; P.num = sval(p[1]); P.kind = sval(p[2]); P.shape = sval(p[3])
            pa = child(p, 'at'); px, py = fl(pa[1]), fl(pa[2]); pr = fl(pa[3]) if len(pa) > 3 else 0.0
            dx, dy = rot(px, py, fr)
            P.x, P.y = fx + dx, fy + dy; P.rot = fr + pr
            sz = child(p, 'size'); P.sx, P.sy = fl(sz[1]), fl(sz[2])
            dr = child(p, 'drill')
            P.drill_oval = None
            if dr and sval(dr[1]) == 'oval':
                P.drill_oval = (fl(dr[2]), fl(dr[3])); P.drill = min(P.drill_oval)
            else:
                P.drill = fl(dr[1]) if dr else 0.0
            lays = [sval(l) for l in child(p, 'layers')[1:]]
            P.layers = lays
            P.cu = []
            for l in lays:
                if l in ('*.Cu', 'F.Cu') and P.kind != 'np_thru_hole': P.cu.append('F.Cu')
                if l in ('*.Cu', 'B.Cu') and P.kind != 'np_thru_hole': P.cu.append('B.Cu')
            P.cu = sorted(set(P.cu))
            if P.kind == 'np_thru_hole' and P.sx <= P.drill + 1e-6:
                P.cu = []
            nn = child(p, 'net')
            P.netid = int(nn[1]) if nn else 0
            P.net = sval(nn[2]) if nn else ''
            P.mask = any('Mask' in l for l in lays)
            F['pads'].append(P); M['pads'].append(P)
        M['fps'].append(F)
    for s in children(root, 'segment'):
        S = Seg()
        a = child(s, 'start'); b = child(s, 'end')
        S.x1, S.y1, S.x2, S.y2 = fl(a[1]), fl(a[2]), fl(b[1]), fl(b[2])
        S.w = fl(child(s, 'width')[1]); S.layer = sval(child(s, 'layer')[1]); S.netid = int(child(s, 'net')[1])
        S.net = M['nets'][S.netid]
        S.idx = len(M['segs'])
        M['segs'].append(S)
    for v in children(root, 'via'):
        V = Via(); a = child(v, 'at')
        V.x, V.y = fl(a[1]), fl(a[2]); V.size = fl(child(v, 'size')[1]); V.drill = fl(child(v, 'drill')[1])
        V.netid = int(child(v, 'net')[1]); V.net = M['nets'][V.netid]
        V.layers = [sval(l) for l in child(v, 'layers')[1:]]
        V.idx = len(M['vias'])
        M['vias'].append(V)
    for z in children(root, 'zone'):
        poly = child(z, 'polygon'); pts = [(fl(p[1]), fl(p[2])) for p in children(child(poly, 'pts'), 'xy')]
        cp = child(z, 'connect_pads'); clr = fl(child(cp, 'clearance')[1]) if cp and child(cp, 'clearance') else 0.0
        fill = child(z, 'fill')
        tg = child(fill, 'thermal_gap'); tb = child(fill, 'thermal_bridge_width')
        M['zones'].append({'netid': int(child(z, 'net')[1]), 'net': sval(child(z, 'net_name')[1]),
                           'layer': sval(child(z, 'layer')[1]), 'pts': pts, 'clearance': clr,
                           'min_thickness': fl(child(z, 'min_thickness')[1]),
                           'thermal_gap': fl(tg[1]) if tg else 0.5, 'thermal_bridge': fl(tb[1]) if tb else 0.5,
                           'filled_polygons': len(children(z, 'filled_polygon'))})
    for g in children(root, 'gr_rect') + children(root, 'gr_line'):
        if 'Edge' in sval(child(g, 'layer')[1]):
            s = child(g, 'start'); e = child(g, 'end')
            M['edges'].append((head(g), fl(s[1]), fl(s[2]), fl(e[1]), fl(e[2])))
    setup = child(root, 'setup')
    M['pad_to_mask'] = fl(child(setup, 'pad_to_mask_clearance')[1]) if setup and child(setup, 'pad_to_mask_clearance') else None
    M['gr_text'] = []
    for t in children(root, 'gr_text'):
        a = child(t, 'at'); eff = child(t, 'effects'); font = child(eff, 'font')
        sz = child(font, 'size'); th = child(font, 'thickness')
        M['gr_text'].append({'text': sval(t[1]), 'x': fl(a[1]), 'y': fl(a[2]), 'layer': sval(child(t, 'layer')[1]),
                             'h': fl(sz[1]), 'w': fl(sz[2]), 'th': fl(th[1]) if th else 0.15})
    M['silk_lines'] = []
    for g in children(root, 'gr_line') + children(root, 'gr_rect') + children(root, 'gr_circle') + children(root, 'gr_arc'):
        lay = sval(child(g, 'layer')[1])
        if 'Silk' not in lay: continue
        st = child(g, 'stroke'); w = fl(child(st, 'width')[1]) if st else fl(child(g, 'width')[1])
        s0 = child(g, 'start'); e0 = child(g, 'end')
        if head(g) == 'gr_line':
            M['silk_lines'].append(((fl(s0[1]), fl(s0[2])), (fl(e0[1]), fl(e0[2])), w))
        elif head(g) == 'gr_rect':
            x1, y1, x2, y2 = fl(s0[1]), fl(s0[2]), fl(e0[1]), fl(e0[2])
            for a, b in (((x1, y1), (x2, y1)), ((x2, y1), (x2, y2)), ((x2, y2), (x1, y2)), ((x1, y2), (x1, y1))):
                M['silk_lines'].append((a, b, w))
        else:
            M['silk_other'] = M.get('silk_other', 0) + 1
    return M

# ---------------------------------------------------------------- analytic geometry (Verfahren B)
def pt_seg(px, py, ax, ay, bx, by):
    dx, dy = bx - ax, by - ay
    L2 = dx * dx + dy * dy
    t = 0.0 if L2 == 0 else max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / L2))
    cx, cy = ax + t * dx, ay + t * dy
    return math.hypot(px - cx, py - cy)

def _ccw(a, b, c):
    return (c[1] - a[1]) * (b[0] - a[0]) - (b[1] - a[1]) * (c[0] - a[0])

def seg_seg(a, b, c, d):
    d1, d2, d3, d4 = _ccw(c, d, a), _ccw(c, d, b), _ccw(a, b, c), _ccw(a, b, d)
    if ((d1 > 0) != (d2 > 0)) and ((d3 > 0) != (d4 > 0)) and d1 * d2 != 0 and d3 * d4 != 0:
        return 0.0
    return min(pt_seg(*a, *c, *d), pt_seg(*b, *c, *d), pt_seg(*c, *a, *b), pt_seg(*d, *a, *b))

def in_poly(p, poly):
    x, y = p; ins = False
    for i in range(len(poly)):
        x1, y1 = poly[i]; x2, y2 = poly[(i + 1) % len(poly)]
        if (y1 > y) != (y2 > y) and x < (x2 - x1) * (y - y1) / (y2 - y1) + x1:
            ins = not ins
    return ins

class Prim:
    """Kern-Geometrie (Punkt, Strecke oder Polygon) + Aufblas-Radius."""
    def __init__(self, kind, data, r, layer, netid, obj, label):
        self.kind, self.data, self.r, self.layer, self.netid, self.obj, self.label = kind, data, r, layer, netid, obj, label
    def edges(self):
        if self.kind == 'pt': return [(self.data, self.data)]
        if self.kind == 'seg': return [self.data]
        P = self.data; return [(P[i], P[(i + 1) % len(P)]) for i in range(len(P))]
    def points(self):
        if self.kind == 'pt': return [self.data]
        if self.kind == 'seg': return list(self.data)
        return list(self.data)

def core_dist(A, B):
    if A.kind == 'poly':
        for p in B.points():
            if in_poly(p, A.data): return 0.0
    if B.kind == 'poly':
        for p in A.points():
            if in_poly(p, B.data): return 0.0
    best = 1e9
    for e1 in A.edges():
        for e2 in B.edges():
            best = min(best, seg_seg(e1[0], e1[1], e2[0], e2[1]))
    return best

def gap(A, B):
    return core_dist(A, B) - A.r - B.r

def pad_prims(P):
    out = []
    for L in P.cu:
        if P.shape == 'circle' or (P.shape == 'oval' and abs(P.sx - P.sy) < 1e-9):
            out.append(Prim('pt', (P.x, P.y), P.sx / 2, L, P.netid, P, f"Pad {P.ref}.{P.num}"))
        elif P.shape == 'oval':
            a = abs(P.sx - P.sy) / 2; r = min(P.sx, P.sy) / 2
            dx, dy = (a, 0) if P.sx > P.sy else (0, a)
            dx, dy = rot(dx, dy, P.rot)
            out.append(Prim('seg', ((P.x - dx, P.y - dy), (P.x + dx, P.y + dy)), r, L, P.netid, P, f"Pad {P.ref}.{P.num}"))
        else:
            hx, hy = P.sx / 2, P.sy / 2
            pts = [rot(*c, P.rot) for c in ((-hx, -hy), (hx, -hy), (hx, hy), (-hx, hy))]
            out.append(Prim('poly', [(P.x + a, P.y + b) for a, b in pts], 0.0, L, P.netid, P, f"Pad {P.ref}.{P.num}"))
    return out

def all_prims(M):
    pr = []
    for P in M['pads']:
        pr += pad_prims(P)
    for S in M['segs']:
        pr.append(Prim('seg', ((S.x1, S.y1), (S.x2, S.y2)), S.w / 2, S.layer, S.netid, S, f"Seg#{S.idx} {S.net} {S.layer}"))
    for V in M['vias']:
        for L in ('F.Cu', 'B.Cu'):
            pr.append(Prim('pt', (V.x, V.y), V.size / 2, L, V.netid, V, f"Via#{V.idx} {V.net}"))
    return pr
