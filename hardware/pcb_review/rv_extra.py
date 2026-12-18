#!/usr/bin/env python3
"""Zusatzanalysen: Leiterweg-Laengen (Entkopplung), IPC-2221-Strom, Silkscreen-Schaetzung."""
import sys, math, json, heapq, collections
sys.path.insert(0, '/mnt/user-data/outputs/pcb_review')
import rv_model as RM
M = RM.load('/mnt/user-data/outputs/pcb_review/input_copy.kicad_pcb')
OUT = '/mnt/user-data/outputs/pcb_review/'

def pad(ref, num):
    return [p for p in M['pads'] if p.ref == ref and p.num == num][0]

# ---------------- Graph je Netz (Lagen ueber Vias/THT verbunden)
def build_graph(netid):
    segs = [s for s in M['segs'] if s.netid == netid]
    vias = [v for v in M['vias'] if v.netid == netid]
    pads = [p for p in M['pads'] if p.netid == netid]
    # Split-Punkte (T-Abzweige) je Segment
    cuts = collections.defaultdict(list)
    ends = [(s, (s.x1, s.y1)) for s in segs] + [(s, (s.x2, s.y2)) for s in segs]
    for s, e in ends:
        for t in segs:
            if t is s or t.layer != s.layer: continue
            d = RM.pt_seg(*e, t.x1, t.y1, t.x2, t.y2)
            if d < (s.w + t.w) / 2:
                dx, dy = t.x2 - t.x1, t.y2 - t.y1; L2 = dx * dx + dy * dy
                u = max(0, min(1, ((e[0] - t.x1) * dx + (e[1] - t.y1) * dy) / L2))
                cuts[t.idx].append((u, (t.x1 + u * dx, t.y1 + u * dy)))
    G = collections.defaultdict(list)
    def add(a, b, w):
        G[a].append((b, w)); G[b].append((a, w))
    nodes = []
    for s in segs:
        pts = sorted([(0, (s.x1, s.y1)), (1, (s.x2, s.y2))] + cuts[s.idx])
        for (u1, p1), (u2, p2) in zip(pts, pts[1:]):
            add((s.layer, round(p1[0], 3), round(p1[1], 3)), (s.layer, round(p2[0], 3), round(p2[1], 3)), math.dist(p1, p2))
        for _, p in pts: nodes.append((s.layer, round(p[0], 3), round(p[1], 3), s.w))
    # Knoten verschmelzen (gleiche Lage, Abstand < Breite)
    for i, a in enumerate(nodes):
        for b in nodes[i + 1:]:
            if a[0] == b[0] and 0 < math.dist(a[1:3], b[1:3]) < (a[3] + b[3]) / 2:
                add(a[:3], b[:3], math.dist(a[1:3], b[1:3]))
    for v in vias:
        vn = ('V', v.x, v.y)
        for n in nodes:
            if math.dist(n[1:3], (v.x, v.y)) <= v.size / 2 + n[3] / 2: add(vn, n[:3], math.dist(n[1:3], (v.x, v.y)))
    for p in pads:
        pn = ('P', p.ref, p.num)
        for n in nodes:
            if n[0] in p.cu:
                pp = [q for q in RM.pad_prims(p) if q.layer == n[0]][0]
                if RM.gap(RM.Prim('pt', n[1:3], n[3] / 2, n[0], 0, None, ''), pp) <= 1e-6:
                    add(pn, n[:3], math.dist(n[1:3], (p.x, p.y)))
        # benachbarte Pads desselben Bauteils, die direkt per Bahn verbunden sind, laufen ueber Knoten
    return G

def path_len(netid, a, b):
    G = build_graph(netid)
    src, dst = ('P',) + a, ('P',) + b
    dist = {src: 0}; pq = [(0, src)]
    while pq:
        d, u = heapq.heappop(pq)
        if u == dst: return round(d, 2)
        if d > dist.get(u, 1e9): continue
        for v, w in G[u]:
            if d + w < dist.get(v, 1e9): dist[v] = d + w; heapq.heappush(pq, (d + w, v))
    return None

out = {}
NET = {v: k for k, v in M['nets'].items()}
dec = []
for cap, cpin, ipin in [(('C1', '1'), None, ('U1', '6')), (('C2', '1'), None, ('U1', '6')),
                        (('C1', '1'), None, ('U1', '4')), (('C2', '1'), None, ('U1', '4')),
                        (('C2', '1'), None, ('U1', '13')), (('C6', '1'), None, ('U1', '13')),
                        (('C6', '1'), None, ('U1', '4')), (('C3', '1'), None, ('U1', '8')),
                        (('C4', '2'), None, ('U1', '7')), (('C5', '1'), None, ('U1', '10'))]:
    P, Q = pad(*cap), pad(*ipin)
    eu = math.dist((P.x, P.y), (Q.x, Q.y))
    pl = path_len(P.netid, cap, ipin)
    dec.append((f"{cap[0]}.{cap[1]}", f"{ipin[0]}.{ipin[1]}", P.net, round(eu, 2), pl))
# GND-Seite der Entkopplung: Cap-GND-Pad -> naechste GND-Via (Weg ueber Flaeche ~ Luftlinie)
gv = [v for v in M['vias'] if v.net == 'GND']
gnd_side = []
for c in ('C1', 'C2', 'C3', 'C5'):
    P = pad(c, '2'); v = min(gv, key=lambda v: math.dist((v.x, v.y), (P.x, P.y)))
    gnd_side.append((c, round(math.dist((v.x, v.y), (P.x, P.y)), 2), (v.x, v.y)))
# PGND/GND-Pins -> Via
for n in ('2', '11', '15'):
    P = pad('U1', n); v = min(gv, key=lambda v: math.dist((v.x, v.y), (P.x, P.y)))
    gnd_side.append((f"U1.{n}", round(math.dist((v.x, v.y), (P.x, P.y)), 2), (v.x, v.y)))
# Loop: +5V-Weg Header -> C1
loop5 = path_len(NET['+5V'], ('J1A', '1'), ('C1', '1'))
loop5b = path_len(NET['+5V'], ('J1A', '1'), ('U1', '4'))
# Lautsprecherbahnen
spk = (path_len(NET['SPK_P'], ('U1', '1'), ('J2', '1')), path_len(NET['SPK_N'], ('U1', '3'), ('J2', '2')))

# ---------------- IPC-2221: I = k * dT^0.44 * A^0.725 (A in mil^2, k=0.048 aussen)
def ipc_I(w_mm, dT=10, oz=1.0):
    t_mil = 1.378 * oz; w_mil = w_mm / 0.0254
    return 0.048 * dT ** 0.44 * (w_mil * t_mil) ** 0.725
def ipc_w(I, dT=10, oz=1.0):
    A = (I / (0.048 * dT ** 0.44)) ** (1 / 0.725); return A / (1.378 * oz) * 0.0254
ipc = {w: (round(ipc_I(w, 10), 2), round(ipc_I(w, 20), 2)) for w in (0.25, 0.3, 0.4, 0.5, 0.8, 1.0)}
# Stroeme
I4 = math.sqrt(3.0 / 4) ; I8 = math.sqrt(1.7 / 8)
Isup4 = 3.0 / 0.83 / 5 + 0.012; Isup8 = 1.7 / 0.89 / 5 + 0.011
currents = {'SPK_rms_4ohm_3W': round(I4, 3), 'SPK_peak_4ohm': round(I4 * math.sqrt(2), 3),
            'SPK_rms_8ohm_1.7W': round(I8, 3), 'SPK_peak_8ohm': round(I8 * math.sqrt(2), 3),
            'Supply_5V_avg_4ohm_3W(1ch)': round(Isup4, 3), 'Supply_5V_avg_8ohm_1.7W': round(Isup8, 3),
            'w_for_1.22A_dT10': round(ipc_w(1.22), 3), 'w_for_0.74A_dT10': round(ipc_w(0.74), 3),
            'w_for_1.0A_dT10': round(ipc_w(1.0), 3)}
# Spannungsabfall 5V-Weg (Kupfer 1 oz, rho=1.72e-8)
def R_trace(L_mm, w_mm, oz=1.0): return 1.72e-8 * (L_mm / 1000) / ((w_mm / 1000) * 35e-6 * oz)
vdrop = round(R_trace(loop5 or 0, 0.4) * Isup4, 3)

# ---------------- Silkscreen-Schaetzung: Referenztexte vs. Pads/Rand
silk = []
allp = [q for p in M['pads'] for q in RM.pad_prims(p) if q.layer == 'F.Cu']
for F in M['fps']:
    t = F.get('reftext')
    if not t: continue
    w = len(t['text']) * 0.9 * t['h']; h = t['h']
    box = RM.Prim('poly', [(t['x'] - w / 2, t['y'] - h / 2), (t['x'] + w / 2, t['y'] - h / 2), (t['x'] + w / 2, t['y'] + h / 2), (t['x'] - w / 2, t['y'] + h / 2)], t['th'] / 2, 'F.Cu', 0, None, '')
    hits = [q.label for q in allp if RM.gap(box, q) < 0.15]
    vh = [f"Via#{v.idx}" for v in M['vias'] if RM.gap(box, RM.Prim('pt', (v.x, v.y), v.size / 2, 'F.Cu', 0, None, '')) < 0]
    edge = min(t['x'] - w / 2, 70 - t['x'] - w / 2, t['y'] - h / 2, 50 - t['y'] - h / 2) - t['th'] / 2
    silk.append((F['ref'], t['text'], round(t['x'], 2), round(t['y'], 2), t['h'], t['th'], hits, vh, round(edge, 2)))

out.update({'decoupling': dec, 'gnd_side': gnd_side, 'loop5_J1A1_C1': loop5, 'loop5_J1A1_U1.4': loop5b,
            'spk_len': spk, 'ipc': ipc, 'currents': currents, 'vdrop_5V_at_Isup4': vdrop,
            'R_5V_path_mOhm': round(R_trace(loop5 or 0, 0.4) * 1000, 1), 'silk': silk})
json.dump(out, open(OUT + 'rv_extra.json', 'w'), indent=1, default=str)
for k, v in out.items(): print(k, v)
