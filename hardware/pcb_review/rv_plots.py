#!/usr/bin/env python3
"""Pruefbilder mit markierten Problemstellen."""
import sys, json, math
import numpy as np
import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, Rectangle, FancyBboxPatch
sys.path.insert(0, '/mnt/user-data/outputs/pcb_review')
import rv_model as RM
D = '/mnt/user-data/outputs/pcb_review/'
M = RM.load(D + 'input_copy.kicad_pcb')
R = json.load(open(D + 'rv_results.json')); E = json.load(open(D + 'rv_extra.json'))
A = np.load(D + 'rv_raster.npz')
RES, X0, Y0, S = 0.01, -1.0, -1.0, 4    # Downsample 0.04 mm
F = A['F'][::S, ::S] != 0; B = A['B'][::S, ::S] != 0; Z = A['Z'][::S, ::S]
ext = [X0, X0 + A['F'].shape[1] * RES, Y0 + A['F'].shape[0] * RES, Y0]

def base(ax, layers=('F', 'B', 'Z'), alpha=1.0):
    img = np.ones(F.shape + (3,)) * np.array([0.10, 0.22, 0.12])          # Substrat
    if 'Z' in layers: img[Z] = [0.20, 0.35, 0.65]
    if 'B' in layers: img[B] = [0.35, 0.55, 0.95]
    if 'F' in layers: img[F] = [0.90, 0.35, 0.25] if 'B' not in layers else [0.92, 0.40, 0.30]
    ax.imshow(img, extent=ext, interpolation='nearest', alpha=alpha)
    for P in M['pads']:
        if P.drill > 0: ax.add_patch(Circle((P.x, P.y), P.drill / 2, color='k', zorder=3))
    for V in M['vias']: ax.add_patch(Circle((V.x, V.y), V.drill / 2, color='k', zorder=3))
    ax.add_patch(Rectangle((0, 0), 70, 50, fill=False, ec='yellow', lw=1))
    for f in M['fps']:
        if f['crtyd'] is not None:
            x1, y1, x2, y2 = f['crtyd']
            ax.add_patch(Rectangle((x1, y1), x2 - x1, y2 - y1, fill=False, ec='w', lw=0.4, ls=':', alpha=.6))
            ax.text((x1 + x2) / 2, y1 - 0.3, f['ref'], color='w', fontsize=6, ha='center', va='bottom')
    ax.set_xlim(-1, 71); ax.set_ylim(51, -1); ax.set_aspect('equal')
    ax.set_xlabel('x [mm]'); ax.set_ylabel('y [mm]')

def mark(ax, x, y, txt, col='red', r=1.2, fs=7, dx=1.5, dy=-1.5):
    ax.add_patch(Circle((x, y), r, fill=False, ec=col, lw=1.6, zorder=5))
    ax.annotate(txt, (x, y), (x + dx, y + dy), color=col, fontsize=fs, weight='bold', zorder=6,
                bbox=dict(boxstyle='round,pad=0.15', fc='white', ec=col, alpha=0.85),
                arrowprops=dict(arrowstyle='-', color=col, lw=0.8))

# ---------------------------------------------------------------- 1 Uebersicht mit Fehlern
fig, ax = plt.subplots(figsize=(14, 10.5), dpi=130)
base(ax)
K = [(10, 25, 'K1 SW1: PB2-GND intern gebrueckt', 4.6, -9.5, -6.8), (22, 25, 'K1 SW2: PC3-GND', 4.6, 2, -7), (34, 25, 'K1 SW3: PC1-GND', 4.6, 2, -7),
     (57, 15.5, 'K2 RV4 an PB3: kein ADC', 2.0, -6, 3.5), (59.5, 40, 'K3 PC0: keine HW-PWM', 1.0, -15, 3),
     (35, 45, 'K4 GND-Zone ungefuellt (0 filled_polygon)', 3, -10, 2.5), (60.5, 35, 'K5 3,3-Vss PWM direkt an INL', 1.5, 1.0, -5.5)]
for x, y, t, r, dx, dy in K: mark(ax, x, y, t, 'red', r, 7, dx, dy)
Mm = [(56, 35, 'M1 C3 VREF 100 nF', 1.2, -3, 7), (49.3, 27.9, 'M2 Entkoppl. 9-18 mm Weg', 1.5, -16, 0),
      (10.17, 40.92, 'M4 0,305 mm LED1.A-PA7', 0.8, -9, 6.5), (10, 33.5, 'M6 Bahn zw. R1-Pads', 0.9, -9, -3), (14, 41, 'M6 R4', 0.9, 1.5, 4.5),
      (48, 29.8, 'M6 +5V 0,325 mm an U1.7/8', 0.9, -16, 3), (15, 37.5, 'M8 +5V/3V3 auf B.Cu teilen GND', 1.2, -6, -5)]
for x, y, t, r, dx, dy in Mm: mark(ax, x, y, t, 'orange', r, 6.5, dx, dy)
for v in R['via_in_pad']:
    ax.add_patch(Circle(v[4], 0.55, fill=False, ec='magenta', lw=1.2, zorder=5))
ax.text(1, 52.8, 'rot = kritisch, orange = mittel, magenta Kreise = Via im SMD-Pad (M7). Rot/Orange-Kupfer = F.Cu, hellblau = B.Cu-Bahnen, dunkelblau = berechnete GND-Fuellung B.Cu',
        fontsize=8, color='k')
ax.set_ylim(54, -1)
ax.set_title('Music Studio Shield Rev 2.2 - unabhaengige Pruefung: Uebersicht der Befunde (Draufsicht)')
fig.tight_layout(); fig.savefig(D + 'review_01_uebersicht.png'); plt.close(fig)

# ---------------------------------------------------------------- 2 Loetseite: THT-Pad-Abstand zu Fremdkupfer B.Cu
fig, ax = plt.subplots(figsize=(14, 10), dpi=130)
base(ax, layers=('B', 'Z'))
pads = {f"{p.ref}.{p.num}": p for p in M['pads']}
for gB, gF, name, net, kind, sx, dr in R['solder']:
    P = pads[name]
    c = 'red' if gB < 0.35 else ('orange' if gB < 0.5 else 'lime')
    ax.add_patch(Circle((P.x, P.y), sx / 2 + 0.25, fill=False, ec=c, lw=1.4, zorder=6))
    if gB < 0.5:
        ax.text(P.x, P.y + sx / 2 + 0.9, f"{gB:.2f}", color=c, fontsize=5.5, ha='center', zorder=7, weight='bold')
ax.set_title('Loetseite B.Cu (Ansicht von oben, nicht gespiegelt): kleinster Abstand THT-Pad -> fremdes Kupfer\n'
             'rot < 0,35 mm (Bruecken-Risiko), orange 0,35-0,5 mm, gruen >= 0,5 mm (Empfehlung Kit, Erfahrungswert)')
fig.tight_layout(); fig.savefig(D + 'review_02_loetseite_bcu.png'); plt.close(fig)

# ---------------------------------------------------------------- 3 Abstands-Hotspots F.Cu
fig, ax = plt.subplots(figsize=(14, 10), dpi=130)
base(ax, layers=('F',))
seen = set()
for g, Lr, a, b in R['pairsB']:
    if Lr != 'F.Cu' or g >= 0.35: continue
    # Ort: Mittelpunkt der naechsten Punkte (vereinfachend: Raster-Ort aus pairsA)
    pass
for g, Lr, n1, n2, x, y in R['pairsA']:
    if Lr != 'F.Cu' or g >= 0.36: continue
    key = (round(x), round(y))
    if key in seen: continue
    seen.add(key)
    c = 'red' if g < 0.33 else 'orange'
    ax.add_patch(Circle((x, y), 0.6, fill=False, ec=c, lw=1.4, zorder=6))
    ax.text(x + 0.7, y - 0.5, f"{g:.2f} {n1}/{n2}", color=c, fontsize=5, zorder=7,
            bbox=dict(boxstyle='round,pad=0.1', fc='white', ec='none', alpha=0.7))
ax.set_title('F.Cu: Kupfer-Kupfer-Abstaende < 0,36 mm (Raster-EDT 0,01 mm, analytisch bestaetigt)\n'
             'rot < 0,33 mm, orange 0,33-0,36 mm. Minimum 0,30 mm -> alle >= JLCPCB 0,127 (Bahn) / 0,2 (Pad-Bahn).\n'
             'JLCPCB-Grenze 0,33 mm gilt nur THT-Pad<->Bahn: betroffen LED1.A-PA7 (0,305) und J1B.14-Via PB14 (0,32)', fontsize=10)
fig.tight_layout(); fig.savefig(D + 'review_03_abstaende_fcu.png'); plt.close(fig)

# ---------------------------------------------------------------- 4 Detail: Taster-Footprint und U1-Entkopplung
fig, axs = plt.subplots(1, 2, figsize=(14, 7), dpi=130)
ax = axs[0]; base(ax, layers=('F', 'B', 'Z'))
ax.set_xlim(4.5, 15.5); ax.set_ylim(29.5, 20.5)
sw = [p for p in M['pads'] if p.ref == 'SW1']
for p in sw:
    ax.text(p.x, p.y - 1.25, f"{p.num}:{p.net}", color='white', fontsize=9, ha='center', weight='bold')
ax.plot([6.75, 13.25], [22.75, 22.75], color='yellow', lw=4, alpha=0.8, label='interne Kontaktfeder (6,5 mm-Paar, lt. KiCad SW_PUSH_6mm)')
ax.plot([6.75, 13.25], [27.25, 27.25], color='yellow', lw=4, alpha=0.8)
ax.legend(loc='lower center', fontsize=8)
ax.set_title('K1: SW1 - Pads 6,5 mm auseinander sind im Taster\nfest verbunden -> PB2 liegt dauerhaft auf GND', fontsize=10)
ax = axs[1]; base(ax, layers=('F',))
ax.set_xlim(44, 68); ax.set_ylim(44, 18)
u = {p.num: p for p in M['pads'] if p.ref == 'U1'}
for n in ('4', '6', '13', '8'):
    ax.text(u[n].x, u[n].y, n, color='w', fontsize=7, ha='center', va='center', weight='bold', zorder=8)
lines = []
for c, pin, net, eu, pl in E['decoupling']:
    P = pads[c]; Q = u[pin.split('.')[1]]
    if c in ('C1.1', 'C2.1', 'C6.1', 'C3.1'):
        ax.plot([P.x, Q.x], [P.y, Q.y], color='cyan', lw=0.8, ls='--')
    lines.append(f"{c:5s} -> {pin:6s} {eu:5.1f} mm Luftlinie / {pl:5.1f} mm Leiterweg")
ax.text(44.5, 43.5, "\n".join(lines), fontsize=6.5, family='monospace', va='bottom',
        bbox=dict(boxstyle='round,pad=0.3', fc='white', alpha=0.85))
ax.add_patch(Circle((53.5, 25.5), 0.0))
ax.set_title('M1/M2: U1 PAM8403 - Entkopplungs-Abstaende\n(kein Kondensator direkt an PVDD-Pins 4/13)', fontsize=10)
fig.tight_layout(); fig.savefig(D + 'review_04_details_taster_u1.png'); plt.close(fig)
print('ok')
