#!/usr/bin/env python3
"""Autorouter + exakte DRC fuer Music Studio Shield CHAOS (Vorschlag; THT-Kit-Regeln + vorbestueckte SMD-Teile + Touch-Feld).
2 Lagen: F.Cu Signale, B.Cu = GND-Flaeche (Signale nur wenn noetig).
Raster 0.1 mm, Dijkstra/A* mit Abstands-Karten (EDT). Danach unabhaengige, exakte
Pruefung (Kapsel/Rechteck-Geometrie): Abstand, Randabstand, Bohrung, Konnektivitaet, GND-Flaeche."""
import math, heapq, sys, json, os, random
import numpy as np
from scipy import ndimage as ndi
import generate_layout as G

R = 0.1
NX, NY = int(round(G.W / R)) + 1, int(round(G.H / R)) + 1
XS, YS = np.arange(NX) * R, np.arange(NY) * R
CLR = 0.30          # Routing-Abstand Bahn/Via <-> Bahn/Via (Regel 0,25)
CLR_MIN = 0.25      # DRC-Minimum Bahn <-> Bahn
CLR_PAD = 0.55      # Routing-Abstand zu THT-Pads (Regel 0,5: Loetbruecken beim Handloeten vermeiden)
CLR_PAD_MIN = 0.5   # DRC-Minimum Bahn/Via/Flaeche <-> Pad
EDGE = 0.3
RAS = 0.08          # Raster-Toleranz
VIA_D, VIA_DRILL = 0.8, 0.4
VIA_COST = float(os.environ.get('VIA_COST', 100))
B_FACTOR = float(os.environ.get('BFAC', 3.0))

WIDTH = {'+5V': 0.8, 'AOUT': 0.8, 'SPK_P': 0.8, '+3V3': 0.4, 'VPOT': 0.4, 'GND': 0.4}
DEFW = 0.3


def width(net): return WIDTH.get(net, DEFW)


# ----------------------------------------------------------------- Modell
nets = {}
def nid(n):
    if n not in nets: nets[n] = len(nets) + 1
    return nets[n]


class Pad:
    pass


pads = []
nc_counter = 5000
for c in G.comps:
    for p in c['pads']:
        q = Pad()
        q.ref, q.n = c['ref'], p['n']
        q.x, q.y = c['x'] + p['dx'], c['y'] + p['dy']
        q.w, q.h, q.shape = p['w'], p['h'], p['shape']
        q.smd = c['smd']
        q.net = p['net']
        if q.net is None:
            nc_counter += 1
            q.id = nc_counter
        else:
            q.id = nid(q.net)
        q.drill = p['drill']
        pads.append(q)
HOLE_ID = 9000


def pad_rect(q):
    return (q.x - q.w / 2, q.y - q.h / 2, q.x + q.w / 2, q.y + q.h / 2)


def pad_is_circle(q):
    return q.shape == 'circle' and not q.smd


# ----------------------------------------------------------------- Raster
cu = np.zeros((2, NX, NY), dtype=np.int32)
padm = np.zeros((2, NX, NY), dtype=bool)
tracks, vias = [], []     # tracks: dict(net,layer,x1,y1,x2,y2,w); vias: dict(net,x,y)


def sl(v0, v1, n):
    return max(0, int(math.floor(v0 / R))), min(n - 1, int(math.ceil(v1 / R)))


def paint_rect(l, x0, y0, x1, y1, i, pm=False):
    a, b = sl(x0, x1, NX); c, d = sl(y0, y1, NY)
    X = XS[a:b + 1][:, None]; Y = YS[c:d + 1][None, :]
    m = (X >= x0 - 1e-9) & (X <= x1 + 1e-9) & (Y >= y0 - 1e-9) & (Y <= y1 + 1e-9)
    cu[l, a:b + 1, c:d + 1][m] = i
    if pm: padm[l, a:b + 1, c:d + 1] |= m


def paint_seg(l, x1, y1, x2, y2, hw, i, pm=False):
    a, b = sl(min(x1, x2) - hw, max(x1, x2) + hw, NX)
    c, d = sl(min(y1, y2) - hw, max(y1, y2) + hw, NY)
    X = XS[a:b + 1][:, None]; Y = YS[c:d + 1][None, :]
    dx, dy = x2 - x1, y2 - y1
    L2 = dx * dx + dy * dy
    if L2 < 1e-12:
        t = np.zeros_like(X * Y)
    else:
        t = np.clip(((X - x1) * dx + (Y - y1) * dy) / L2, 0, 1)
    px, py = x1 + t * dx, y1 + t * dy
    m = (X - px) ** 2 + (Y - py) ** 2 <= hw * hw + 1e-9
    cu[l, a:b + 1, c:d + 1][m] = i
    if pm: padm[l, a:b + 1, c:d + 1] |= m


def paint_pad(q):
    for l in ([0] if q.smd else [0, 1]):
        if pad_is_circle(q):
            paint_seg(l, q.x, q.y, q.x, q.y, q.w / 2, q.id, True)
        else:
            paint_rect(l, *pad_rect(q), q.id, True)


def reset():
    ID2NAME.clear(); ID2NAME.update({v: k for k, v in nets.items()})
    build_static_masks()
    cu[:] = 0; padm[:] = False
    tracks.clear(); vias.clear()
    for q in pads: paint_pad(q)
    for hx, hy in G.holes:
        for l in (0, 1):
            paint_seg(l, hx, hy, hx, hy, G.HOLE_D / 2 + 0.05, HOLE_ID, True)


def cell(x, y): return int(round(x / R)), int(round(y / R))


# ----------------------------------------------------------------- Karten
def edge_mask(hw):
    m = np.zeros((NX, NY), dtype=bool)
    lim = EDGE + hw + 0.02
    m |= (XS[:, None] < lim) | (XS[:, None] > G.W - lim) | (YS[None, :] < lim) | (YS[None, :] > G.H - lim)
    return m


def dist_map(l, i):
    other = (cu[l] != 0) & (cu[l] != i)
    if not other.any(): return np.full((NX, NY), 1e3)
    return ndi.distance_transform_edt(~other) * R


thtm = np.zeros((2, NX, NY), dtype=bool)   # THT-Pads und Bohrungen (0,5-mm-Regel)
touchm = np.zeros((NX, NY), dtype=bool)     # Touch-Pads (F.Cu)
TOUCH_REFS = {'T1', 'T2', 'T3', 'T4', 'T5', 'T6'}
TOUCH_CLR = 1.0                             # fremde Bahnen/Vias >= 1 mm von Touch-Pads
_k = G.KEEPOUT_RECT
KEEP_B = (XS[:, None] >= _k[0]) & (XS[:, None] <= _k[2]) & (YS[None, :] >= _k[1]) & (YS[None, :] <= _k[3])
THT_LABELS = {f'{q.ref}.{q.n}' for q in pads if not q.smd}
TOUCH_LABELS = {f'{q.ref}.{q.n}' for q in pads if q.ref in TOUCH_REFS}


def build_static_masks():
    thtm[:] = False
    touchm[:] = False
    for q in pads:
        a, b = sl(q.x - q.w / 2 - 0.01, q.x + q.w / 2 + 0.01, NX)
        c, d = sl(q.y - q.h / 2 - 0.01, q.y + q.h / 2 + 0.01, NY)
        X = XS[a:b + 1][:, None]; Y = YS[c:d + 1][None, :]
        if pad_is_circle(q):
            m = (X - q.x) ** 2 + (Y - q.y) ** 2 <= (q.w / 2) ** 2 + 1e-9
        else:
            m = (abs(X - q.x) <= q.w / 2 + 1e-9) & (abs(Y - q.y) <= q.h / 2 + 1e-9)
        if not q.smd:
            thtm[0, a:b + 1, c:d + 1] |= m
            thtm[1, a:b + 1, c:d + 1] |= m
        if q.ref in TOUCH_REFS:
            touchm[a:b + 1, c:d + 1] |= m
    for hx, hy in G.holes:
        m = (XS[:, None] - hx) ** 2 + (YS[None, :] - hy) ** 2 <= (G.HOLE_D / 2 + 0.05) ** 2
        thtm[0] |= m
        thtm[1] |= m


ID2NAME = {}


def dist_pad(l, i):
    other = (cu[l] != 0) & (cu[l] != i) & thtm[l]
    if not other.any(): return np.full((NX, NY), 1e3)
    return ndi.distance_transform_edt(~other) * R


_DT = None


def dist_touch():
    global _DT
    if _DT is None:
        _DT = ndi.distance_transform_edt(~touchm) * R if touchm.any() else np.full((NX, NY), 1e3)
    return _DT


def maps_for(i, hw):
    D = [dist_map(0, i), dist_map(1, i)]
    Dp = [dist_pad(0, i), dist_pad(1, i)]
    B = [(D[l] < hw + CLR + RAS) | (Dp[l] < hw + CLR_PAD + RAS) | edge_mask(hw) for l in (0, 1)]
    vr = VIA_D / 2
    Bv = [(D[l] < vr + CLR + RAS) | (Dp[l] < vr + CLR_PAD + RAS) | edge_mask(vr) for l in (0, 1)]
    viaok = ~(Bv[0] | Bv[1]) & ~padm[0] & ~padm[1]
    # B.Cu unter dem Touch-Feld (+3 mm) gesperrt, keine Vias dort
    B[1] = B[1] | KEEP_B
    viaok &= ~KEEP_B
    # fremde Netze halten 1 mm Abstand zu den Touch-Pads (F.Cu)
    name = ID2NAME.get(i, '')
    if not name.startswith('EL'):
        Dt = dist_touch()
        B[0] = B[0] | (Dt < hw + TOUCH_CLR + RAS)
        viaok &= Dt >= vr + TOUCH_CLR + RAS
    return B, viaok


# ----------------------------------------------------------------- Suche
MOVES = [(1, 0, 1.0), (1, 1, 1.4142), (0, 1, 1.0), (-1, 1, 1.4142),
         (-1, 0, 1.0), (-1, -1, 1.4142), (0, -1, 1.0), (1, -1, 1.4142)]
T45 = float(os.environ.get('T45', 4.0))     # Knickstrafe 45 Grad (Zellen = 0.1 mm)
T90 = float(os.environ.get('T90', 12.0))    # Knickstrafe 90 Grad


def search(srcs, tgt, B, viaok, box, hbox=None, smd_only=False, allow_via=True):
    """A* mit Richtungszustand (8 Richtungen) -> gerade Bahnen, nur 45/90 Grad, Knickstrafen."""
    ix0, ix1, iy0, iy1 = box
    w, h = ix1 - ix0 + 1, iy1 - iy0 + 1
    wh = w * h
    blk = []
    for l in (0, 1):
        blk += B[l][ix0:ix1 + 1, iy0:iy1 + 1].ravel().tolist()
    tg = []
    for l in (0, 1):
        tg += tgt[l][ix0:ix1 + 1, iy0:iy1 + 1].ravel().tolist()
    vok = viaok[ix0:ix1 + 1, iy0:iy1 + 1].ravel().tolist()
    if hbox:
        hx0, hx1, hy0, hy1 = hbox

    def hf(x, y):
        if not hbox: return 0.0
        dx = max(hx0 - x, 0, x - hx1); dy = max(hy0 - y, 0, y - hy1)
        return max(dx, dy) + 0.4142 * min(dx, dy)
    dist, prev, heap = {}, {}, []
    for (l, ix, iy) in srcs:
        if not (ix0 <= ix <= ix1 and iy0 <= iy <= iy1): continue
        u = ((l * w + ix - ix0) * h + iy - iy0) * 9 + 8
        dist[u] = 0.0
        heapq.heappush(heap, (hf(ix, iy), 0.0, u))
    while heap:
        f, g, k = heapq.heappop(heap)
        if g > dist.get(k, 1e18): continue
        u, d = divmod(k, 9)
        if tg[u] and d != 8 or (tg[u] and d == 8 and g == 0):
            if g == 0 and not tg[u]: pass
        if tg[u] and g > 0:
            path = []
            kk = k
            while kk is not None:
                uu = kk // 9
                l, r = divmod(uu, wh); x, y = divmod(r, h)
                path.append((l, x + ix0, y + iy0)); kk = prev.get(kk)
            return path[::-1]
        l, r = divmod(u, wh); x, y = divmod(r, h)
        fac = 1.0 if l == 0 else B_FACTOR
        for nd, (dx, dy, c) in enumerate(MOVES):
            if d != 8:
                dl = min((nd - d) % 8, (d - nd) % 8)
                if dl >= 3: continue
                pen = 0.0 if dl == 0 else (T45 if dl == 1 else T90)
            else:
                pen = 0.0
            nx, ny = x + dx, y + dy
            if nx < 0 or ny < 0 or nx >= w or ny >= h: continue
            v = l * wh + nx * h + ny
            if blk[v]: continue
            if dx and dy:
                if blk[l * wh + nx * h + y] or blk[l * wh + x * h + ny]: continue
            ng = g + c * fac + pen
            kv = v * 9 + nd
            if ng < dist.get(kv, 1e18):
                dist[kv] = ng; prev[kv] = k
                heapq.heappush(heap, (ng + hf(nx + ix0, ny + iy0), ng, kv))
        if allow_via and d != 8 or (allow_via and d == 8):
            if vok[x * h + y]:
                v2 = (1 - l) * wh + x * h + y
                if not blk[v2]:
                    ng = g + VIA_COST
                    kv = v2 * 9 + 8
                    if ng < dist.get(kv, 1e18):
                        dist[kv] = ng; prev[kv] = k
                        heapq.heappush(heap, (ng + hf(x + ix0, y + iy0), ng, kv))
    return None


def path_to_items(path, net, w):
    """Zellenpfad -> Segmente (collinear zusammengefasst) + Vias."""
    segs, vs = [], []
    i = 0
    while i < len(path):
        j = i
        while j + 1 < len(path) and path[j + 1][0] == path[i][0]:
            j += 1
        run = path[i:j + 1]
        # Eckpunkte
        pts = [run[0]]
        for k in range(1, len(run) - 1):
            d1 = (run[k][1] - run[k - 1][1], run[k][2] - run[k - 1][2])
            d2 = (run[k + 1][1] - run[k][1], run[k + 1][2] - run[k][2])
            if d1 != d2: pts.append(run[k])
        if len(run) > 1: pts.append(run[-1])
        for a, b in zip(pts, pts[1:]):
            segs.append(dict(net=net, layer=run[0][0], x1=float(a[1]) * R, y1=float(a[2]) * R, x2=float(b[1]) * R, y2=float(b[2]) * R, w=w))
        if j + 1 < len(path):
            vs.append(dict(net=net, x=float(path[j][1]) * R, y=float(path[j][2]) * R))
        i = j + 1
    return segs, vs


def commit(segs, vs, net):
    i = nid(net)
    for s in segs:
        paint_seg(s['layer'], s['x1'], s['y1'], s['x2'], s['y2'], s['w'] / 2, i)
        tracks.append(s)
    for v in vs:
        for l in (0, 1):
            paint_seg(l, v['x'], v['y'], v['x'], v['y'], VIA_D / 2, i)
        vias.append(v)


def conn_mask_add(cm, q=None, segs=(), vs=()):
    if q is not None:
        for l in ([0] if q.smd else [0, 1]):
            tmp = np.zeros((NX, NY), dtype=np.int32)
            # Pad-Zellen
            a, b = sl(q.x - q.w / 2, q.x + q.w / 2, NX); c, d = sl(q.y - q.h / 2, q.y + q.h / 2, NY)
            sub = (cu[l, a:b + 1, c:d + 1] == q.id)
            cm[l, a:b + 1, c:d + 1] |= sub
    for s in segs:
        a, b = sl(min(s['x1'], s['x2']) - s['w'] / 2, max(s['x1'], s['x2']) + s['w'] / 2, NX)
        c, d = sl(min(s['y1'], s['y2']) - s['w'] / 2, max(s['y1'], s['y2']) + s['w'] / 2, NY)
        cm[s['layer'], a:b + 1, c:d + 1] |= (cu[s['layer'], a:b + 1, c:d + 1] == nid(s['net']))
    for v in vs:
        for l in (0, 1):
            a, b = sl(v['x'] - .4, v['x'] + .4, NX); c, d = sl(v['y'] - .4, v['y'] + .4, NY)
            cm[l, a:b + 1, c:d + 1] |= (cu[l, a:b + 1, c:d + 1] == nid(v['net']))


def pad_src(q, B):
    out = []
    ix, iy = cell(q.x, q.y)
    for l in ([0] if q.smd else [0, 1]):
        if not B[l][ix, iy]: out.append((l, ix, iy))
    return out


def route_net(net):
    group = [q for q in pads if q.net == net]
    if len(group) < 2: return True
    hw = width(net) / 2
    i = nid(net)
    B, viaok = maps_for(i, hw)
    cm = np.zeros((2, NX, NY), dtype=bool)
    first = min(group, key=lambda q: (q.y * -1, q.x))
    conn_mask_add(cm, q=first)
    done = [first]
    rest = [q for q in group if q is not first]
    while rest:
        # naechstes Pad (Luftlinie zu verbundenen Pads/Tracks)
        pts = [(d.x, d.y) for d in done]
        for t in tracks:
            if t['net'] == net: pts += [(t['x1'], t['y1']), (t['x2'], t['y2'])]
        rest.sort(key=lambda q: min(math.hypot(q.x - a, q.y - b) for a, b in pts))
        q = rest.pop(0)
        srcs = pad_src(q, B)
        if not srcs: return False
        xs, ys = np.nonzero(cm[0] | cm[1])
        ok = False
        for margin in (6.0, 14.0, 80.0):
            m = int(margin / R)
            box = (max(0, min(xs.min(), srcs[0][1]) - m), min(NX - 1, max(xs.max(), srcs[0][1]) + m),
                   max(0, min(ys.min(), srcs[0][2]) - m), min(NY - 1, max(ys.max(), srcs[0][2]) + m))
            hbox = (xs.min(), xs.max(), ys.min(), ys.max())
            path = search(srcs, cm, B, viaok, box, hbox)
            if path: ok = True; break
        if not ok: return False
        segs, vs = path_to_items(path, net, width(net))
        commit(segs, vs, net)
        conn_mask_add(cm, q=q, segs=segs, vs=vs)
        done.append(q)
        B, viaok = maps_for(i, hw)
    return True


# --------------------------------------------------------- GND: SMD-Pad -> Via -> Flaeche (B.Cu)
def pour_components():
    gid = nid('GND')
    other = (cu[1] != 0) & (cu[1] != gid)
    d = ndi.distance_transform_edt(~other) * R if other.any() else np.full((NX, NY), 1e3)
    free = (d >= 0.5 + 0.03) & ~edge_mask(0.1) & ~KEEP_B   # Zonenabstand 0,5 mm, keine Flaeche unter dem Touch-Feld
    free = ndi.binary_erosion(free, iterations=1)
    lab, n = ndi.label(free)
    return lab, free


def route_gnd_smd():
    gid = nid('GND')
    hw = width('GND') / 2
    for q in [p for p in pads if p.net == 'GND' and p.smd]:
        B, viaok = maps_for(gid, hw)
        lab, free = pour_components()
        ref = [p for p in pads if p.net == 'GND' and not p.smd][0]
        rl = lab[cell(ref.x, ref.y)]
        if rl == 0:
            # Referenz-Pad liegt in Sperrzone der Flaeche -> naechste freie Zelle
            rl = 1
        main = (lab == rl)
        tgt = np.zeros((2, NX, NY), dtype=bool)
        tgt[0] = viaok & main & ~B[0] & ~B[1]
        srcs = pad_src(q, B)
        if not srcs: return False, q
        ix, iy = cell(q.x, q.y)
        m = int(6.0 / R)
        box = (max(0, ix - m), min(NX - 1, ix + m), max(0, iy - m), min(NY - 1, iy + m))
        path = search(srcs, tgt, B, viaok, box, None, allow_via=False)
        if not path: return False, q
        segs, _ = path_to_items(path, 'GND', width('GND'))
        end = path[-1]
        vs = [dict(net='GND', x=float(end[1]) * R, y=float(end[2]) * R)]
        commit(segs, vs, 'GND')
    return True, None


# ----------------------------------------------------------------- exakte DRC
def d_pp(p, a, b):
    return math.hypot(p[0] - a[0], p[1] - a[1]) if a == b else _dps(p, a, b)


def _dps(p, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    L2 = dx * dx + dy * dy
    t = 0 if L2 == 0 else max(0, min(1, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / L2))
    return math.hypot(p[0] - a[0] - t * dx, p[1] - a[1] - t * dy)


def _ccw(a, b, c): return (c[1] - a[1]) * (b[0] - a[0]) - (b[1] - a[1]) * (c[0] - a[0])


def d_ss(a, b, c, d):
    def inter():
        d1, d2 = _ccw(a, b, c), _ccw(a, b, d)
        d3, d4 = _ccw(c, d, a), _ccw(c, d, b)
        return d1 * d2 < 0 and d3 * d4 < 0
    if inter(): return 0.0
    return min(_dps(a, c, d), _dps(b, c, d), _dps(c, a, b), _dps(d, a, b))


def d_pr(p, r):
    dx = max(r[0] - p[0], 0, p[0] - r[2]); dy = max(r[1] - p[1], 0, p[1] - r[3])
    return math.hypot(dx, dy)


def d_sr(a, b, r):
    # Segment trifft Rechteck?
    if d_pr(a, r) == 0 or d_pr(b, r) == 0: return 0.0
    corners = [(r[0], r[1]), (r[2], r[1]), (r[2], r[3]), (r[0], r[3])]
    best = min(d_pr(a, r), d_pr(b, r))
    for k in range(4):
        best = min(best, d_ss(a, b, corners[k], corners[(k + 1) % 4]))
    return best


def d_rr(a, b):
    dx = max(a[0] - b[2], b[0] - a[2], 0); dy = max(a[1] - b[3], b[1] - a[3], 0)
    return math.hypot(dx, dy)


def items(layer):
    """Alle Kupferobjekte einer Lage als (net,kind,geom,radius,label)."""
    out = []
    for q in pads:
        if q.smd and layer == 1: continue
        n = q.net if q.net else f'NC_{q.ref}_{q.n}'
        if pad_is_circle(q):
            out.append((n, 'cap', ((q.x, q.y), (q.x, q.y)), q.w / 2, f'{q.ref}.{q.n}'))
        else:
            out.append((n, 'rect', pad_rect(q), 0, f'{q.ref}.{q.n}'))
    for t in tracks:
        if t['layer'] == layer:
            out.append((t['net'], 'cap', ((t['x1'], t['y1']), (t['x2'], t['y2'])), t['w'] / 2, 'Bahn'))
    for v in vias:
        out.append((v['net'], 'cap', ((v['x'], v['y']), (v['x'], v['y'])), VIA_D / 2, 'Via'))
    return out


def dist_items(a, b):
    na, ka, ga, ra, _ = a; nb, kb, gb, rb, _ = b
    if ka == 'cap' and kb == 'cap':
        return d_ss(ga[0], ga[1], gb[0], gb[1]) - ra - rb
    if ka == 'rect' and kb == 'rect':
        return d_rr(ga, gb)
    if ka == 'rect':
        a, b = b, a; ga, gb = gb, ga; ra, rb = rb, ra
    return d_sr(ga[0], ga[1], gb) - ra


def drc():
    viol = []
    for layer in (0, 1):
        it = items(layer)
        # Bounding-Box Vorfilter
        def bb(x):
            n, k, g, r, _ = x
            if k == 'rect': return g
            return (min(g[0][0], g[1][0]) - r, min(g[0][1], g[1][1]) - r, max(g[0][0], g[1][0]) + r, max(g[0][1], g[1][1]) + r)
        B = [bb(x) for x in it]
        def isp(x): return x[4] not in ('Bahn', 'Via')
        for i in range(len(it)):
            for j in range(i + 1, len(it)):
                if it[i][0] == it[j][0]: continue
                pi, pj = isp(it[i]), isp(it[j])
                if pi and pj and it[i][4].split('.')[0] == it[j][4].split('.')[0]: continue   # Pads im selben Bauteil (Footprint)
                tht = (pi and it[i][4] in THT_LABELS) or (pj and it[j][4] in THT_LABELS)
                req = CLR_PAD_MIN if tht else (0.2 if (pi and pj) else CLR_MIN)
                if layer == 0 and ((it[i][4] in TOUCH_LABELS and not pj) or (it[j][4] in TOUCH_LABELS and not pi)):
                    req = max(req, TOUCH_CLR)
                a, b = B[i], B[j]
                if a[0] - req > b[2] or b[0] - req > a[2] or a[1] - req > b[3] or b[1] - req > a[3]: continue
                d = dist_items(it[i], it[j])
                if d < req - 1e-6:
                    viol.append(f'Abstand {"F" if layer == 0 else "B"}.Cu {it[i][4]}({it[i][0]}) <-> {it[j][4]}({it[j][0]}): {d:.3f} mm < {req}')
        for x, bbx in zip(it, B):
            if bbx[0] < EDGE - 1e-6 or bbx[1] < EDGE - 1e-6 or bbx[2] > G.W - EDGE + 1e-6 or bbx[3] > G.H - EDGE + 1e-6:
                viol.append(f'Randabstand {x[4]}({x[0]}) {"F" if layer == 0 else "B"}.Cu: Kupfer naeher als {EDGE} mm am Rand')
        # Bohrungen (NPTH): Kupfer-Abstand >= 0.25
        for hx, hy in G.holes:
            for x in it:
                n, k, g, r, lab = x
                if k == 'rect': d = d_pr((hx, hy), g) - G.HOLE_D / 2
                else: d = d_pp((hx, hy), g[0], g[1]) - r - G.HOLE_D / 2
                if d < 0.25 - 1e-6:
                    viol.append(f'Bohrung ({hx},{hy}) zu nah an {lab}: {d:.3f} mm')
    # Sperrflaeche unter dem Touch-Feld: keine Bahnen/Vias auf B.Cu
    k0, k1, k2, k3 = G.KEEPOUT_RECT
    for t in tracks:
        if t['layer'] == 1:
            for (x, y) in ((t['x1'], t['y1']), (t['x2'], t['y2'])):
                if k0 - t['w'] / 2 < x < k2 + t['w'] / 2 and k1 - t['w'] / 2 < y < k3 + t['w'] / 2:
                    viol.append(f'B.Cu-Bahn ({t["net"]}) in der Touch-Sperrflaeche')
    for v in vias:
        if k0 - VIA_D / 2 < v['x'] < k2 + VIA_D / 2 and k1 - VIA_D / 2 < v['y'] < k3 + VIA_D / 2:
            viol.append(f'Via ({v["net"]}) in der Touch-Sperrflaeche')
    # Track-Breite / Via-Masse
    for t in tracks:
        if t['w'] < 0.2 - 1e-9: viol.append('Bahn zu schmal')
    # Via-Bohrung zu anderen Bohrungen >= 0.25 (Kante-Kante)
    drills = [(q.x, q.y, (max(q.drill) if isinstance(q.drill, (tuple, list)) else q.drill) / 2, f'{q.ref}.{q.n}') for q in pads if q.drill]
    drills += [(v['x'], v['y'], VIA_DRILL / 2, 'Via') for v in vias]
    for i in range(len(drills)):
        for j in range(i + 1, len(drills)):
            a, b = drills[i], drills[j]
            if a[3] != 'Via' and b[3] != 'Via': continue
            d = math.hypot(a[0] - b[0], a[1] - b[1]) - a[2] - b[2]
            if d < 0.25 - 1e-6: viol.append(f'Bohrung-Bohrung {a[3]} <-> {b[3]}: {d:.3f} mm')
    return viol


def connectivity():
    """Union-Find ueber exakte Geometrie je Netz (Pads, Bahnen, Vias, beide Lagen)."""
    res = {}
    for net in sorted({q.net for q in pads if q.net}):
        if net == 'GND': continue
        nodes = []   # (layer, item)
        for layer in (0, 1):
            for x in items(layer):
                if x[0] == net: nodes.append((layer, x))
        par = list(range(len(nodes)))
        def f(a):
            while par[a] != a:
                par[a] = par[par[a]]; a = par[a]
            return a
        for i in range(len(nodes)):
            for j in range(i + 1, len(nodes)):
                li, a = nodes[i]; lj, b = nodes[j]
                same_obj_other_layer = (a[4] == b[4] and a[4] != 'Bahn' and a[4] != 'Via')  # THT-Pad / Via
                if li != lj and not same_obj_other_layer and not (a[4] == 'Via' and b[4] == 'Via' and a[2] == b[2]): continue
                if li == lj or same_obj_other_layer or (a[4] == 'Via' and a[2] == b[2]):
                    if li != lj: par[f(i)] = f(j); continue
                    if dist_items(a, b) <= 1e-6: par[f(i)] = f(j)
        # Vias verbinden beide Lagen
        for i in range(len(nodes)):
            for j in range(len(nodes)):
                if nodes[i][1][4] == 'Via' and nodes[j][1][4] == 'Via' and nodes[i][1][2] == nodes[j][1][2]:
                    par[f(i)] = f(j)
        comps_ = {}
        for i, (l, x) in enumerate(nodes):
            if x[4] not in ('Bahn', 'Via'):
                comps_.setdefault(f(i), set()).add(x[4])
        # alle Pads in einer Komponente?
        padlabels = {x[4] for l, x in nodes if x[4] not in ('Bahn', 'Via')}
        groups = list(comps_.values())
        res[net] = (len(groups) == 1 and groups[0] == padlabels, groups)
    return res


def gnd_check():
    lab, free = pour_components()
    gid = nid('GND')
    ref = [p for p in pads if p.net == 'GND' and not p.smd][0]
    bad = []
    # THT-GND-Pads / Vias muessen in derselben Flaeche liegen: Referenz = groesste Komponente
    sizes = np.bincount(lab.ravel()); sizes[0] = 0
    main = sizes.argmax()
    pts = [(f'{q.ref}.{q.n}', q.x, q.y) for q in pads if q.net == 'GND' and not q.smd]
    pts += [('Via', v['x'], v['y']) for v in vias if v['net'] == 'GND']
    for lab_, x, y in pts:
        ix, iy = cell(x, y)
        # Umgebung 0.9 mm: Flaeche muss erreichbar sein
        a, b = max(0, ix - 9), min(NX, ix + 10); c, d = max(0, iy - 9), min(NY, iy + 10)
        if not (lab[a:b, c:d] == main).any():
            bad.append(lab_)
    return bad


def run(order, seed=None):
    reset()
    # Touch-/Chip-Netze zuerst (enger Faecher am SOIC), danach die GND-Vias der SMD-Teile, dann der Rest
    gnd_done = False
    for net in order:
        if not route_net(net):
            return False, f'Netz {net} nicht routbar'
        if net == 'CHANGE':
            ok, bad = route_gnd_smd()
            if not ok: return False, f'GND-Via fuer {bad.ref}.{bad.n} nicht moeglich'
            gnd_done = True
    if not gnd_done:
        ok, bad = route_gnd_smd()
        if not ok: return False, f'GND-Via fuer {bad.ref}.{bad.n} nicht moeglich'
    return True, 'ok'


ORDER = ['KEY3', 'KEY2', 'KEY4', 'KEY1', 'KEY5', 'KEY0', 'KEY6', 'EL0', 'EL1', 'EL2', 'EL3', 'EL4', 'EL5', 'EL6',
         'CHANGE', 'SCL', 'SDA', 'CHAOS_IN', 'CHAOS_SW',
         'PA7', 'AIN_C', 'AIN', 'BYP', 'AOUT', 'SPK_P', 'ZOB', 'PA6', 'PA4', 'PB3', 'PB2', 'PC3',
         'PC1', 'PC0', 'PB14', 'LED1_A', 'LED2_A', 'VPOT', '+3V3', '+5V']

if __name__ == '__main__':
    ok, msg = run(ORDER)
    print(ok, msg)
    if ok:
        v = drc(); print('DRC-Verstoesse:', len(v)); [print(' ', x) for x in v[:20]]
        print('Konnektivitaet:', {k: r[0] for k, r in connectivity().items()})
        print('GND-Flaeche, nicht angebunden:', gnd_check())
        print('Bahnen', len(tracks), 'Vias', len(vias))
