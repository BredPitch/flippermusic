#!/usr/bin/env python3
"""Pruefbilder: Gesamtansicht (F.Cu/B.Cu/Zone-Naeherung/Bestueckungsdruck) und Detailausschnitte."""
import re
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.patches import Circle, FancyBboxPatch, Rectangle

sys.path.insert(0, "/mnt/user-data/outputs/review_rev23_final")
import rv_pcb  # noqa: E402

OUT = rv_pcb.OUT
m = rv_pcb.load()
z = np.load(f"{OUT}/rv_zone_fill.npz")
src = open(rv_pcb.PCB, encoding="utf-8").read()
silk = [tuple(map(float, g)) for g in re.findall(
    r'\(gr_line \(start ([\d.\-]+) ([\d.\-]+)\) \(end ([\d.\-]+) ([\d.\-]+)\).*?"F\.SilkS"', src)]
texts = re.findall(r'\(gr_text "([^"]*)" \(at ([\d.\-]+) ([\d.\-]+)\)', src)
refs = []
for fpm in re.finditer(r'\(footprint "[^"]+" \(layer "F.Cu"\) \(at ([\d.]+) ([\d.]+)\)(.*?)\n  \)', src, re.S):
    r = re.search(r'\(property "Reference" "([^"]+)" \(at ([\d.\-]+) ([\d.\-]+)\) \(layer "F.SilkS"\)', fpm.group(3))
    if r:
        refs.append((r.group(1), float(fpm.group(1)) + float(r.group(2)), float(fpm.group(2)) + float(r.group(3))))

NETCOL = {"GND": "#555555", "+5V": "#d62728", "+3V3": "#ff7f0e", "VPOT": "#e6a100", "AOUT": "#9467bd",
          "SPK_P": "#8c564b", "AIN": "#2ca02c", "AIN_C": "#17becf", "PA7": "#1f77b4"}


def draw(ax, xlim=None, ylim=None, title="", labels=True):
    fill = z["fill"]
    res, x0, y0 = float(z["res"]), float(z["x0"]), float(z["y0"])
    ny, nx = fill.shape
    ax.imshow(np.where(fill, 1.0, np.nan), extent=(x0, x0 + nx * res, y0 + ny * res, y0),
              cmap="Blues", vmin=0, vmax=3, alpha=0.55, interpolation="nearest", zorder=0)
    ex0, ey0, ex1, ey1 = m["edge"]
    ax.add_patch(Rectangle((ex0, ey0), ex1 - ex0, ey1 - ey0, fill=False, lw=1.2, ec="k", zorder=1))
    for t in m["tracks"]:
        col = NETCOL.get(t["decl"], "#3a7d3a")
        ls = "-" if t["layer"] == "F.Cu" else (0, (2, 1))
        lw_pt = t["w"] * 72 / 25.4 * fig_scale[0]
        ax.plot([t["x1"], t["x2"]], [t["y1"], t["y2"]], color=col, lw=lw_pt, solid_capstyle="round",
                ls=ls, alpha=0.9 if t["layer"] == "F.Cu" else 0.6, zorder=3)
    for p in m["pads"]:
        col = NETCOL.get(p["decl"], "#c8a000" if p["decl"] else "#bbbbbb")
        if p["shape"] == "rect":
            ax.add_patch(Rectangle((p["x"] - p["w"] / 2, p["y"] - p["h"] / 2), p["w"], p["h"], fc=col, ec="k", lw=0.3, zorder=4))
        elif p["shape"] == "oval":
            r = min(p["w"], p["h"]) / 2
            ax.add_patch(FancyBboxPatch((p["x"] - p["w"] / 2 + r, p["y"] - p["h"] / 2 + r), p["w"] - 2 * r, p["h"] - 2 * r,
                                        boxstyle=f"round,pad={r}", fc=col, ec="k", lw=0.3, zorder=4))
        else:
            ax.add_patch(Circle((p["x"], p["y"]), p["w"] / 2, fc=col, ec="k", lw=0.3, zorder=4))
        ax.add_patch(Circle((p["x"], p["y"]), max(p["dw"], p["dh"]) / 2, fc="white", ec="none", zorder=5))
    for v in m["vias"]:
        ax.add_patch(Circle((v["x"], v["y"]), v["size"] / 2, fc=NETCOL.get(v["decl"], "#3a7d3a"), ec="k", lw=0.3, zorder=4))
        ax.add_patch(Circle((v["x"], v["y"]), v["drill"] / 2, fc="white", zorder=5))
    for h in m["holes"]:
        ax.add_patch(Circle((h["x"], h["y"]), h["dw"] / 2, fc="white", ec="k", lw=0.6, zorder=5))
    for (a, b, c, d) in silk:
        ax.plot([a, c], [b, d], color="#cc00cc", lw=0.5, zorder=6)
    if labels:
        for (txt, x, y) in texts:
            ax.text(float(x), float(y), txt, color="#cc00cc", fontsize=5, ha="center", va="center", zorder=7, clip_on=True)
        for (r, x, y) in refs:
            ax.text(x, y, r, color="#990099", fontsize=5.5, ha="center", va="center", zorder=7, weight="bold", clip_on=True)
        for p in m["pads"]:
            if p["ref"] and p["ref"][0] in "UCLJS" and len(p["ref"]) <= 4:
                ax.text(p["x"], p["y"], p["num"], fontsize=3.2, ha="center", va="center", zorder=8, clip_on=True)
    ax.set_xlim(*(xlim or (ex0 - 1, ex1 + 1)))
    ax.set_ylim(*(ylim or (ey1 + 1, ey0 - 1)))
    ax.set_aspect("equal")
    ax.set_title(title, fontsize=8)
    ax.tick_params(labelsize=6)


fig_scale = [1.0]
fig, ax = plt.subplots(figsize=(14, 11.5))
fig_scale[0] = 14 / 72 * 72 / 1.0 * 0.16
draw(ax, title="Rev 2.3 - eigene Auswertung: F.Cu durchgezogen, B.Cu gestrichelt, blau = GND-Zone (eigene Fuellungs-Naeherung 0,02 mm), magenta = Bestueckungsdruck")
fig.tight_layout()
fig.savefig(f"{OUT}/pruef_01_gesamt.png", dpi=170)
plt.close(fig)

fig, axs = plt.subplots(1, 2, figsize=(14, 7.5))
fig_scale[0] = 0.5
draw(axs[0], (0, 27), (50, 13), "Audio-Teil: C1/R6/R7/C2 -> U1 (LM386) -> C6 -> J2, Zobel R8/C7, C3/C4/C5")
draw(axs[1], (33, 66), (50, 36), "Pull-ups, LEDs (K = Rechteck-Pad), Taster-Diagonalen SWx.1/SWx.4")
fig.tight_layout()
fig.savefig(f"{OUT}/pruef_02_details.png", dpi=170)
plt.close(fig)
print("ok")
