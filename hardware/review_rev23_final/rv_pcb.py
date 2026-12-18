#!/usr/bin/env python3
"""
Unabhaengige Pruefung music_shield_v2_3.kicad_pcb (Review Rev 2.3, eigener Code).

Verfahren (bewusst anders als die 0,1-mm-Rasterung des Projekts):
  * eigener S-Expression-Parser
  * Kupfer als exakte Primitive: Kreis/Kapsel (Punkt/Strecke + Radius) bzw. Rechteck (konvexes Polygon)
  * DRC analytisch: Abstand Kern-Geometrie minus Radien (Strecke-Strecke, Strecke-Polygon exakt)
  * Konnektivitaet: Ueberlappung (Abstand <= 0) auf gemeinsamer Lage, THT/Vias auf beiden Lagen
  * GND-Zone (B.Cu): eigene Fuellungs-Naeherung auf 0,02-mm-Raster mit analytischen Abstandsfeldern,
    min_thickness-Oeffnung, Thermal-Spokes, Inseln -> Zusammenhang
  * Ist-Netzliste (aus Geometrie) gegen Soll-Schaltung aus der Aufgabenstellung (nicht aus dem Projekt)
"""
import json
import math
import sys
from collections import defaultdict

import numpy as np
from scipy import ndimage

PCB = "/mnt/user-data/outputs/music_shield_v2_3/music_shield_v2_3.kicad_pcb"
OUT = "/mnt/user-data/outputs/review_rev23_final"


# ------------------------------------------------------------------ S-Expression
def tokenize(s):
    i, n = 0, len(s)
    while i < n:
        c = s[i]
        if c in "()":
            yield c
            i += 1
        elif c.isspace():
            i += 1
        elif c == '"':
            j = i + 1
            buf = []
            while s[j] != '"':
                if s[j] == "\\":
                    j += 1
                buf.append(s[j])
                j += 1
            yield ('"', "".join(buf))
            i = j + 1
        else:
            j = i
            while j < n and not s[j].isspace() and s[j] not in "()":
                j += 1
            yield s[i:j]
            i = j


def parse(s):
    stack = [[]]
    for t in tokenize(s):
        if t == "(":
            stack.append([])
        elif t == ")":
            x = stack.pop()
            stack[-1].append(x)
        else:
            stack[-1].append(t[1] if isinstance(t, tuple) else t)
    return stack[0][0]


def find(node, key):
    return [c for c in node if isinstance(c, list) and c and c[0] == key]


def find1(node, key):
    r = find(node, key)
    return r[0] if r else None


# ------------------------------------------------------------------ Modell
def load():
    tree = parse(open(PCB, encoding="utf-8").read())
    nets = {int(n[1]): n[2] for n in find(tree, "net")}
    pads, tracks, vias, holes = [], [], [], []
    for fp in find(tree, "footprint"):
        at = find1(fp, "at")
        fx, fy = float(at[1]), float(at[2])
        frot = float(at[3]) if len(at) > 3 else 0.0
        ref = None
        for p in find(fp, "property"):
            if p[1] == "Reference":
                ref = p[2]
        for pd in find(fp, "pad"):
            num, kind, shape = pd[1], pd[2], pd[3]
            pat = find1(pd, "at")
            px, py = float(pat[1]), float(pat[2])
            prot = float(pat[3]) if len(pat) > 3 else 0.0
            a = math.radians(frot)
            # KiCad: y nach unten, Drehung gegen den Uhrzeigersinn in Bildschirmsicht
            ax = fx + px * math.cos(a) + py * math.sin(a)
            ay = fy - px * math.sin(a) + py * math.cos(a)
            sz = find1(pd, "size")
            w, h = float(sz[1]), float(sz[2])
            dr = find1(pd, "drill")
            if dr[1] == "oval":
                dw, dh = float(dr[2]), float(dr[3])
            else:
                dw = dh = float(dr[1])
            net = find1(pd, "net")
            d = dict(ref=ref, num=num, kind=kind, shape=shape, x=ax, y=ay, w=w, h=h,
                     rot=frot + prot, dw=dw, dh=dh, decl=(net[2] if net else ""),
                     layers=("F.Cu", "B.Cu"))
            if kind == "np_thru_hole":
                holes.append(d)
            else:
                pads.append(d)
    for s in find(tree, "segment"):
        st, en = find1(s, "start"), find1(s, "end")
        tracks.append(dict(x1=float(st[1]), y1=float(st[2]), x2=float(en[1]), y2=float(en[2]),
                           w=float(find1(s, "width")[1]), layer=find1(s, "layer")[1],
                           decl=nets[int(find1(s, "net")[1])]))
    for v in find(tree, "via"):
        at = find1(v, "at")
        vias.append(dict(x=float(at[1]), y=float(at[2]), size=float(find1(v, "size")[1]),
                         drill=float(find1(v, "drill")[1]), decl=nets[int(find1(v, "net")[1])]))
    zones = []
    for z in find(tree, "zone"):
        pts = find1(find1(z, "polygon"), "pts")
        poly = [(float(p[1]), float(p[2])) for p in pts[1:]]
        cp = find1(z, "connect_pads")
        clr = float(find1(cp, "clearance")[1])
        fill = find1(z, "fill")
        tg = float(find1(fill, "thermal_gap")[1])
        tb = float(find1(fill, "thermal_bridge_width")[1])
        zones.append(dict(net=find1(z, "net_name")[1], layer=find1(z, "layer")[1], poly=poly,
                          clearance=clr, min_th=float(find1(z, "min_thickness")[1]),
                          thermal_gap=tg, thermal_bridge=tb,
                          has_fill=bool(find(z, "filled_polygon"))))
    edge = find1(tree, "gr_rect")
    return dict(nets=nets, pads=pads, tracks=tracks, vias=vias, holes=holes, zones=zones,
                edge=(float(find1(edge, "start")[1]), float(find1(edge, "start")[2]),
                      float(find1(edge, "end")[1]), float(find1(edge, "end")[2])))


# ------------------------------------------------------------------ Geometrie
# Primitive: ("cap", (x1,y1,x2,y2), r)  Kreis = Kapsel mit x1=x2,y1=y2
#            ("poly", [(x,y)...], r)    konvexes Polygon, optional gerundet um r
def pad_prim(p):
    if p["shape"] == "circle":
        return ("cap", (p["x"], p["y"], p["x"], p["y"]), p["w"] / 2)
    if p["shape"] == "oval":
        w, h = p["w"], p["h"]
        a = math.radians(p["rot"])
        if w >= h:
            l = (w - h) / 2
            ux, uy = math.cos(a), -math.sin(a)
            r = h / 2
        else:
            l = (h - w) / 2
            ux, uy = math.sin(a), math.cos(a)
            r = w / 2
        return ("cap", (p["x"] - ux * l, p["y"] - uy * l, p["x"] + ux * l, p["y"] + uy * l), r)
    # rect
    a = math.radians(p["rot"])
    c, s = math.cos(a), math.sin(a)
    pts = []
    for dx, dy in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
        lx, ly = dx * p["w"] / 2, dy * p["h"] / 2
        pts.append((p["x"] + lx * c + ly * s, p["y"] - lx * s + ly * c))
    return ("poly", pts, 0.0)


def track_prim(t):
    return ("cap", (t["x1"], t["y1"], t["x2"], t["y2"]), t["w"] / 2)


def via_prim(v):
    return ("cap", (v["x"], v["y"], v["x"], v["y"]), v["size"] / 2)


def pt_seg(px, py, x1, y1, x2, y2):
    dx, dy = x2 - x1, y2 - y1
    L = dx * dx + dy * dy
    t = 0.0 if L == 0 else max(0.0, min(1.0, ((px - x1) * dx + (py - y1) * dy) / L))
    return math.hypot(px - (x1 + t * dx), py - (y1 + t * dy))


def seg_seg(a, b):
    (x1, y1, x2, y2), (x3, y3, x4, y4) = a, b

    def orient(ax, ay, bx, by, cx, cy):
        return (bx - ax) * (cy - ay) - (by - ay) * (cx - ax)

    d1 = orient(x3, y3, x4, y4, x1, y1)
    d2 = orient(x3, y3, x4, y4, x2, y2)
    d3 = orient(x1, y1, x2, y2, x3, y3)
    d4 = orient(x1, y1, x2, y2, x4, y4)
    if ((d1 > 0) != (d2 > 0)) and ((d3 > 0) != (d4 > 0)) and d1 * d2 < 0 and d3 * d4 < 0:
        return 0.0
    return min(pt_seg(x1, y1, x3, y3, x4, y4), pt_seg(x2, y2, x3, y3, x4, y4),
               pt_seg(x3, y3, x1, y1, x2, y2), pt_seg(x4, y4, x1, y1, x2, y2))


def pt_in_poly(px, py, pts):
    sgn = 0
    for i in range(len(pts)):
        ax, ay = pts[i]
        bx, by = pts[(i + 1) % len(pts)]
        cr = (bx - ax) * (py - ay) - (by - ay) * (px - ax)
        if cr != 0:
            s = 1 if cr > 0 else -1
            if sgn == 0:
                sgn = s
            elif s != sgn:
                return False
    return True


def core_dist(A, B):
    ka, ga, _ = A
    kb, gb, _ = B
    if ka == "cap" and kb == "cap":
        return seg_seg(ga, gb)
    if ka == "poly" and kb == "cap":
        A, B = B, A
        ka, ga, kb, gb = kb, gb, ka, ga
    if ka == "cap" and kb == "poly":
        x1, y1, x2, y2 = ga
        if pt_in_poly(x1, y1, gb) or pt_in_poly(x2, y2, gb):
            return 0.0
        return min(seg_seg(ga, (gb[i][0], gb[i][1], gb[(i + 1) % 4][0], gb[(i + 1) % 4][1]))
                   for i in range(len(gb)))
    # poly-poly
    for (x, y) in ga:
        if pt_in_poly(x, y, gb):
            return 0.0
    for (x, y) in gb:
        if pt_in_poly(x, y, ga):
            return 0.0
    return min(seg_seg((ga[i][0], ga[i][1], ga[(i + 1) % len(ga)][0], ga[(i + 1) % len(ga)][1]),
                       (gb[j][0], gb[j][1], gb[(j + 1) % len(gb)][0], gb[(j + 1) % len(gb)][1]))
               for i in range(len(ga)) for j in range(len(gb)))


def dist(A, B):
    return core_dist(A, B) - A[2] - B[2]


# ------------------------------------------------------------------ Soll-Schaltung (Aufgabenstellung)
SOLL = {
    "+5V": ["J1A.1", "U1.6", "C3.1", "C4.1"],
    "PA7": ["J1A.2", "C1.1"],
    "AIN_C": ["C1.2", "R6.1"],
    "AIN": ["R6.2", "R7.1", "C2.1", "U1.3"],
    "PA6": ["J1A.3", "RV1.2"],
    "PA4": ["J1A.4", "RV2.2"],
    "PB3": ["J1A.5", "SW1.1", "R1.1"],
    "PB2": ["J1A.6", "SW2.1", "R2.1"],
    "PC3": ["J1A.7", "SW3.1", "R3.1"],
    "GND": ["J1A.8", "J1B.11", "J1B.18", "R7.2", "C2.2", "U1.2", "U1.4", "C3.2", "C4.2", "C5.2",
            "C7.2", "J2.2", "RV1.1", "RV2.1", "RV3.1", "RV4.1", "SW1.4", "SW2.4", "SW3.4",
            "LED1.K", "LED2.K"],
    "+3V3": ["J1B.9", "R9.1", "R1.2", "R2.2", "R3.2", "R4.1"],
    "PC1": ["J1B.15", "RV3.2"],
    "PC0": ["J1B.16", "RV4.2"],
    "PB14": ["J1B.17", "R5.1"],
    "VPOT": ["R9.2", "RV1.3", "RV2.3", "RV3.3", "RV4.3"],
    "LED1_A": ["R4.2", "LED1.A"],
    "LED2_A": ["R5.2", "LED2.A"],
    "BYP": ["U1.7", "C5.1"],
    "AOUT": ["U1.5", "C6.1", "R8.1"],
    "SPK_P": ["C6.2", "J2.1"],
    "ZOB": ["R8.2", "C7.1"],
}
SOLL_OPEN = ["U1.1", "U1.8", "J1B.10", "J1B.12", "J1B.13", "J1B.14",
             "SW1.2", "SW1.3", "SW2.2", "SW2.3", "SW3.2", "SW3.3"]

# Breitenklassen laut Aufgabenstellung
WIDTH = defaultdict(lambda: 0.3)
WIDTH.update({"+3V3": 0.4, "VPOT": 0.4, "+5V": 0.8, "AOUT": 0.8, "SPK_P": 0.8})


# ------------------------------------------------------------------ Zonenfuellung (Naeherung)
def zone_fill(m, items, res=0.02):
    z = m["zones"][0]
    x0, y0, x1, y1 = m["edge"]
    nx, ny = int(round((x1 - x0) / res)), int(round((y1 - y0) / res))
    xs = x0 + (np.arange(nx) + 0.5) * res
    ys = y0 + (np.arange(ny) + 0.5) * res
    X, Y = np.meshgrid(xs, ys)
    poly = z["poly"]
    px = np.array([p[0] for p in poly])
    py = np.array([p[1] for p in poly])
    inside = (X >= px.min()) & (X <= px.max()) & (Y >= py.min()) & (Y <= py.max())  # Rechteck
    fill = inside.copy()
    clr = z["clearance"]
    gap = z["thermal_gap"]

    def field_cut(prim, margin):
        k, g, r = prim
        if k == "cap":
            xa, ya, xb, yb = g
            bx0, bx1 = min(xa, xb) - r - margin - res, max(xa, xb) + r + margin + res
            by0, by1 = min(ya, yb) - r - margin - res, max(ya, yb) + r + margin + res
        else:
            bx0 = min(p[0] for p in g) - margin - res
            bx1 = max(p[0] for p in g) + margin + res
            by0 = min(p[1] for p in g) - margin - res
            by1 = max(p[1] for p in g) + margin + res
        i0, i1 = max(0, int((bx0 - x0) / res)), min(nx, int((bx1 - x0) / res) + 1)
        j0, j1 = max(0, int((by0 - y0) / res)), min(ny, int((by1 - y0) / res) + 1)
        sx, sy = X[j0:j1, i0:i1], Y[j0:j1, i0:i1]
        if k == "cap":
            dx, dy = xb - xa, yb - ya
            L = dx * dx + dy * dy
            t = np.zeros_like(sx) if L == 0 else np.clip(((sx - xa) * dx + (sy - ya) * dy) / L, 0, 1)
            d = np.hypot(sx - (xa + t * dx), sy - (ya + t * dy)) - r
        else:
            cx = sum(p[0] for p in g) / 4
            cy = sum(p[1] for p in g) / 4
            # achsparalleles Rechteck (alle Rechteck-Pads hier ohne Drehung)
            hw = max(p[0] for p in g) - cx
            hh = max(p[1] for p in g) - cy
            qx = np.abs(sx - cx) - hw
            qy = np.abs(sy - cy) - hh
            d = np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0)
        return (j0, j1, i0, i1), d

    spokes = []
    for it in items:
        if "B.Cu" not in it["layers"]:
            continue
        same = it["net"] == z["net"]
        if same and it["type"] == "pad":
            # Thermal: Freiraum thermal_gap um das Pad, Spokes spaeter
            (j0, j1, i0, i1), d = field_cut(it["prim"], gap)
            fill[j0:j1, i0:i1] &= ~(d < gap)
            spokes.append(it)
        elif same:
            continue  # Vias/Bahnen gleichen Netzes: volle Anbindung
        else:
            (j0, j1, i0, i1), d = field_cut(it["prim"], clr)
            fill[j0:j1, i0:i1] &= ~(d < clr)
    for h in m["holes"]:
        prim = ("cap", (h["x"], h["y"], h["x"], h["y"]), h["dw"] / 2)
        (j0, j1, i0, i1), d = field_cut(prim, clr)
        fill[j0:j1, i0:i1] &= ~(d < clr)
    # min_thickness: Oeffnung mit Radius min_th/2
    rr = int(round(z["min_th"] / 2 / res))
    yy, xx = np.mgrid[-rr:rr + 1, -rr:rr + 1]
    disk = (xx * xx + yy * yy) <= rr * rr
    fill = ndimage.binary_opening(fill, structure=disk)
    # Spokes: 4 Stege Breite thermal_bridge, 0 und 45 Grad; zaehlen, wie viele die Fuellung erreichen
    spoke_info = {}
    bw = z["thermal_bridge"]
    for it in spokes:
        k, g, r = it["prim"]
        if k == "cap":
            cx, cy = (g[0] + g[2]) / 2, (g[1] + g[3]) / 2
        else:
            cx = sum(p[0] for p in g) / 4
            cy = sum(p[1] for p in g) / 4
        best = None
        for base in (0.0, 45.0):
            ok = 0
            segs = []
            for q in range(4):
                a = math.radians(base + 90 * q)
                ux, uy = math.cos(a), math.sin(a)
                # vom Padrand bis Padrand + gap + 2*res muss Fuellung (bzw. Steg) liegen; wir pruefen den Zielpunkt
                # Abstand Mittelpunkt -> Padrand entlang Richtung
                lo, hi = 0.0, 10.0
                for _ in range(40):
                    mid = (lo + hi) / 2
                    pt = ("cap", (cx + ux * mid, cy + uy * mid, cx + ux * mid, cy + uy * mid), 0)
                    if dist(pt, it["prim"]) <= 0:
                        lo = mid
                    else:
                        hi = mid
                tip = lo + gap + 0.06
                tx, ty = cx + ux * tip, cy + uy * tip
                i, j = int((tx - x0) / res), int((ty - y0) / res)
                # Steg-Ende muss auf Fuellung treffen, die mind. bw/2 breit ist
                w2 = max(1, int(bw / 2 / res))
                win = fill[max(0, j - w2):j + w2 + 1, max(0, i - w2):i + w2 + 1] if 0 <= i < nx and 0 <= j < ny else np.zeros((1, 1), bool)
                hit = bool(win.size and win.mean() > 0.6)
                ok += hit
                segs.append((cx, cy, tx, ty, hit))
            if best is None or ok > best[0]:
                best = (ok, base, segs)
        spoke_info[it["id"]] = best
        # Stege ins Kupferbild eintragen (fuer Zusammenhang)
        for (ax, ay, bx, by, hit) in best[2]:
            if not hit:
                continue
            prim = ("cap", (ax, ay, bx, by), bw / 2)
            (j0, j1, i0, i1), d = field_cut(prim, 0)
            fill[j0:j1, i0:i1] |= (d <= 0)
    # GND-Objekte mit voller Anbindung (Vias/B.Cu-Bahnen) ins Bild
    for it in items:
        if it["net"] == z["net"] and "B.Cu" in it["layers"]:
            (j0, j1, i0, i1), d = field_cut(it["prim"], 0)
            fill[j0:j1, i0:i1] |= (d <= 0)
    return dict(fill=fill, res=res, x0=x0, y0=y0, nx=nx, ny=ny, spokes=spoke_info, field_cut=field_cut)


# ------------------------------------------------------------------ Hauptprogramm
def main():
    m = load()
    items = []
    for i, p in enumerate(m["pads"]):
        items.append(dict(id=f"{p['ref']}.{p['num']}", type="pad", prim=pad_prim(p), layers=p["layers"],
                          decl=p["decl"], src=p))
    # Montagelaschen MP doppelt -> eindeutige IDs
    seen = defaultdict(int)
    for it in items:
        seen[it["id"]] += 1
        if seen[it["id"]] > 1 or it["id"].endswith(".MP"):
            it["id"] = f"{it['id']}#{seen[it['id']]}"
    for i, t in enumerate(m["tracks"]):
        items.append(dict(id=f"T{i}", type="track", prim=track_prim(t), layers=(t["layer"],),
                          decl=t["decl"], src=t))
    for i, v in enumerate(m["vias"]):
        items.append(dict(id=f"V{i}", type="via", prim=via_prim(v), layers=("F.Cu", "B.Cu"),
                          decl=v["decl"], src=v))
    N = len(items)

    # ---------- Kontakt-Graph (ohne Zone)
    parent = list(range(N))

    def fnd(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a

    def uni(a, b):
        ra, rb = fnd(a), fnd(b)
        if ra != rb:
            parent[ra] = rb

    D = {}
    for a in range(N):
        for b in range(a + 1, N):
            if not set(items[a]["layers"]) & set(items[b]["layers"]):
                continue
            d = dist(items[a]["prim"], items[b]["prim"])
            D[(a, b)] = d
            if d <= 1e-9:
                uni(a, b)

    # ---------- Ist-Netz je Pad ohne Zone: Komponenten
    # Netznamen den Komponenten zuordnen ueber Soll-Pads
    pad_idx = {it["id"]: k for k, it in enumerate(items) if it["type"] == "pad"}

    # ---------- Zone: zuerst vorlaeufige Netze (deklariert) fuer Fuellung, dann Gegenpruefung
    for it in items:
        it["net"] = it["decl"]
    zf = zone_fill(m, items)
    fill = zf["fill"]
    lab, nlab = ndimage.label(fill)
    res, x0, y0 = zf["res"], zf["x0"], zf["y0"]

    def touching_labels(it):
        (j0, j1, i0, i1), d = zf["field_cut"](it["prim"], 0)
        sub = lab[j0:j1, i0:i1][(d <= res) & (lab[j0:j1, i0:i1] > 0)]
        return set(np.unique(sub).tolist())

    zone_members = defaultdict(list)
    for k, it in enumerate(items):
        if "B.Cu" not in it["layers"]:
            continue
        if it["net"] != "GND":
            # Kontrolle: Fremdnetz darf die Fuellung nicht beruehren
            tl = touching_labels(it)
            if tl:
                print("WARN Fremdnetz beruehrt Fuellung:", it["id"], it["net"])
            continue
        if it["type"] == "pad":
            ok, base, segs = zf["spokes"][it["id"]]
            if ok == 0:
                continue
        for L in touching_labels(it):
            zone_members[L].append(k)
    for L, ks in zone_members.items():
        for k in ks[1:]:
            uni(ks[0], k)

    # ---------- Vergleich Soll / Ist
    comp_pads = defaultdict(list)
    for pid, k in pad_idx.items():
        comp_pads[fnd(k)].append(pid)
    report = dict(soll_vs_ist=[], extra_contacts=[], open_pads=[], decl_mismatch=[])
    pad_comp = {pid: fnd(k) for pid, k in pad_idx.items()}
    for net, pl in SOLL.items():
        comps = {pad_comp[p] for p in pl}
        ist = sorted({q for c in comps for q in comp_pads[c]})
        missing_link = len(comps) > 1
        extra = sorted(set(ist) - set(pl))
        report["soll_vs_ist"].append(dict(net=net, soll=pl, fragmente=len(comps), fremd=extra,
                                          ok=(not missing_link and not extra)))
    for p in SOLL_OPEN:
        others = [q for q in comp_pads[pad_comp[p]] if q != p]
        trk = [items[k]["id"] for k in range(N) if fnd(k) == pad_comp[p] and items[k]["type"] != "pad"]
        report["open_pads"].append(dict(pad=p, verbunden_mit=others, bahnen=trk))
    # deklarierte Netze vs Geometrie
    for k, it in enumerate(items):
        if it["type"] == "pad":
            continue
        for k2 in range(N):
            if fnd(k2) == fnd(k) and items[k2]["type"] == "pad" and items[k2]["decl"] and items[k2]["decl"] != it["decl"]:
                report["decl_mismatch"].append((it["id"], it["decl"], items[k2]["id"], items[k2]["decl"]))
                break

    # ---------- GND nur ueber Zone?
    parent_nozone = list(range(N))

    def f2(a):
        while parent_nozone[a] != a:
            parent_nozone[a] = parent_nozone[parent_nozone[a]]
            a = parent_nozone[a]
        return a

    for (a, b), d in D.items():
        if d <= 1e-9:
            ra, rb = f2(a), f2(b)
            if ra != rb:
                parent_nozone[ra] = rb
    gnd_groups = defaultdict(list)
    for p in SOLL["GND"]:
        gnd_groups[f2(pad_idx[p])].append(p)
    report["gnd_ohne_zone_gruppen"] = list(gnd_groups.values())
    report["spokes"] = {pid: dict(stege_ok=v[0], winkel=v[1]) for pid, v in zf["spokes"].items()}
    report["zone_labels"] = int(nlab)
    report["zone_has_stored_fill"] = m["zones"][0]["has_fill"]

    # ---------- DRC analytisch
    viol = []
    allmin = defaultdict(lambda: (1e9, None))
    for (a, b), d in D.items():
        A, B = items[a], items[b]
        na, nb = A["decl"], B["decl"]
        # unverbundene Pads (SWx.2/3) sind physisch mit SWx.1 oder SWx.4 verbunden -> Fremdnetz fuer alle
        same = (na == nb and na != "")
        if same:
            continue
        ta, tb = A["type"], B["type"]
        kind = "-".join(sorted((ta, tb)))
        if kind == "pad-pad":
            ra, rb = A["id"].split(".")[0], B["id"].split(".")[0]
            lim = 0.4 if ra == rb else 0.5
            kind = "pad-pad(intern)" if ra == rb else "pad-pad"
        elif "pad" in kind:
            lim = 0.5
        else:
            lim = 0.25
        if d < allmin[kind][0]:
            allmin[kind] = (d, (A["id"], na, B["id"], nb))
        if d < lim - 1e-6:
            viol.append(dict(art=kind, a=A["id"], na=na, b=B["id"], nb=nb, abstand=round(d, 4), grenze=lim))
    report["drc_verstoesse"] = viol
    report["drc_minima"] = {k: dict(abstand=round(v[0], 4), paar=v[1]) for k, v in allmin.items()}
    # Randabstand Kupfer
    ex0, ey0, ex1, ey1 = m["edge"]
    emin = (1e9, None)
    for it in items:
        k, g, r = it["prim"]
        pts = [(g[0], g[1]), (g[2], g[3])] if k == "cap" else g
        for (x, y) in pts:
            d = min(x - ex0, ex1 - x, y - ey0, ey1 - y) - r
            if d < emin[0]:
                emin = (d, it["id"])
    report["rand_min"] = dict(abstand=round(emin[0], 4), objekt=emin[1])
    # Bohrung-Kupfer (fremde Netze) und Bohrung-Bohrung
    drills = [(p["x"], p["y"], max(p["dw"], p["dh"]) / 2, f"{p['ref']}.{p['num']}", p["decl"]) for p in m["pads"]]
    drills += [(v["x"], v["y"], v["drill"] / 2, f"V@{v['x']},{v['y']}", v["decl"]) for v in m["vias"]]
    drills += [(h["x"], h["y"], h["dw"] / 2, f"{h['ref']}", "") for h in m["holes"]]
    hh = (1e9, None)
    for i in range(len(drills)):
        for j in range(i + 1, len(drills)):
            a, b = drills[i], drills[j]
            if a[3].split(".")[0] == b[3].split(".")[0] and not a[3].startswith("V"):
                continue
            d = math.hypot(a[0] - b[0], a[1] - b[1]) - a[2] - b[2]
            if d < hh[0]:
                hh = (d, (a[3], b[3]))
    report["bohrung_bohrung_min"] = dict(abstand=round(hh[0], 4), paar=hh[1])
    hc = (1e9, None)
    for h in m["holes"]:
        hp = ("cap", (h["x"], h["y"], h["x"], h["y"]), h["dw"] / 2)
        for it in items:
            d = dist(hp, it["prim"])
            if d < hc[0]:
                hc = (d, (h["ref"], it["id"]))
    report["npth_kupfer_min"] = dict(abstand=round(hc[0], 4), paar=hc[1])
    # Bahnbreiten
    bw = []
    for i, t in enumerate(m["tracks"]):
        if abs(t["w"] - WIDTH[t["decl"]]) > 1e-6:
            bw.append((f"T{i}", t["decl"], t["w"], WIDTH[t["decl"]]))
    report["bahnbreite_abweichungen"] = bw
    # freie Bahnenden (dangling): Endpunkt beruehrt nichts ausser eigener Kette?
    dangling = []
    for k, it in enumerate(items):
        if it["type"] != "track":
            continue
        t = it["src"]
        for (x, y) in ((t["x1"], t["y1"]), (t["x2"], t["y2"])):
            pt = ("cap", (x, y, x, y), t["w"] / 2)
            hit = False
            for k2, it2 in enumerate(items):
                if k2 == k or not set(it2["layers"]) & set(it["layers"]):
                    continue
                if dist(pt, it2["prim"]) <= 1e-9:
                    hit = True
                    break
            if not hit:
                dangling.append((it["id"], t["decl"], x, y, t["layer"]))
    report["offene_bahnenden"] = dangling
    # Bahnen unter Bauteil-Pads? (Pads fremder Netze ueberlappt = Kurzschluss, schon in DRC)
    json.dump(report, open(f"{OUT}/rv_pcb_result.json", "w"), indent=1, default=str)
    np.savez_compressed(f"{OUT}/rv_zone_fill.npz", fill=fill, lab=lab, res=res, x0=x0, y0=y0)
    return m, items, report, zf, lab


if __name__ == "__main__":
    m, items, rep, zf, lab = main()
    print("Zone gespeicherte Fuellung:", rep["zone_has_stored_fill"], " Labels:", rep["zone_labels"])
    for r in rep["soll_vs_ist"]:
        print(("OK  " if r["ok"] else "FEHLER ") + r["net"], "Fragmente", r["fragmente"], "fremd", r["fremd"])
    print("Offen-Soll:", [(o["pad"], o["verbunden_mit"], o["bahnen"]) for o in rep["open_pads"] if o["verbunden_mit"] or o["bahnen"]])
    print("Deklariert-vs-Geometrie:", rep["decl_mismatch"][:10])
    print("GND ohne Zone:", rep["gnd_ohne_zone_gruppen"])
    print("Spokes:", {k: v for k, v in rep["spokes"].items()})
    print("DRC-Verstoesse:", len(rep["drc_verstoesse"]))
    for v in rep["drc_verstoesse"]:
        print("  ", v)
    print("DRC-Minima:")
    for k, v in rep["drc_minima"].items():
        print("  ", k, v)
    print("Rand:", rep["rand_min"], " Bohrung-Bohrung:", rep["bohrung_bohrung_min"], " NPTH-Kupfer:", rep["npth_kupfer_min"])
    print("Bahnbreiten-Abweichungen:", rep["bahnbreite_abweichungen"])
    print("Offene Bahnenden:", rep["offene_bahnenden"])
