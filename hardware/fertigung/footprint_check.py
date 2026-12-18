#!/usr/bin/env python3
"""Vergleicht die Footprints der Platinen mit der offiziellen KiCad-Bibliothek (kicad-footprints).
Geprueft: Anzahl Pads, Abstand jedes Pads zu Pad 1 (lageunabhaengig), Bohrung, Padgroesse (Toleranzen siehe unten).
    python3 footprint_check.py <kicad-footprints-Ordner> <Platinen-Ordner>..."""
import math, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gerber_export as E

LIB = {
    'Potentiometer_Alps_RK09L_Single_Vertical': 'Potentiometer_THT.pretty/Potentiometer_Alps_RK09L_Single_Vertical',
    'SW_Omron_B3F-10xx_6x6': 'Button_Switch_THT.pretty/SW_TH_Tactile_Omron_B3F-100x',
    'SW_Omron_B3F-40xx_12x12': 'Button_Switch_THT.pretty/SW_SPST_Omron_B3F-40xx',
    'PinHeader_1x06_P2.54mm_Horizontal': 'Connector_PinHeader_2.54mm.pretty/PinHeader_1x06_P2.54mm_Horizontal',
    'PinHeader_1x08_P2.54mm_Horizontal': 'Connector_PinHeader_2.54mm.pretty/PinHeader_1x08_P2.54mm_Horizontal',
    'PinHeader_1x10_P2.54mm_Horizontal': 'Connector_PinHeader_2.54mm.pretty/PinHeader_1x10_P2.54mm_Horizontal',
    'PinHeader_2x03_P2.54mm_Vertical': 'Connector_PinHeader_2.54mm.pretty/PinHeader_2x03_P2.54mm_Vertical',
    'PinSocket_1x06_P2.54mm_Horizontal': 'Connector_PinSocket_2.54mm.pretty/PinSocket_1x06_P2.54mm_Horizontal',
    'TerminalBlock_Phoenix_MKDS-1,5-2-5.08': 'TerminalBlock_Phoenix.pretty/TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal',
    'DIP-8_W7.62mm_Socket': 'Package_DIP.pretty/DIP-8_W7.62mm_Socket',
    'DIP-14_W7.62mm_Socket': 'Package_DIP.pretty/DIP-14_W7.62mm_Socket',
    'DIP-16_W7.62mm_Socket': 'Package_DIP.pretty/DIP-16_W7.62mm_Socket',
    'CP_Radial_D5.0mm_P2.00mm': 'Capacitor_THT.pretty/CP_Radial_D5.0mm_P2.00mm',
    'CP_Radial_D6.3mm_P2.50mm': 'Capacitor_THT.pretty/CP_Radial_D6.3mm_P2.50mm',
    'C_Disc_P2.50mm': 'Capacitor_THT.pretty/C_Disc_D5.0mm_W2.5mm_P2.50mm',
    'LED_D3.0mm': 'LED_THT.pretty/LED_D3.0mm',
    'R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm': 'Resistor_THT.pretty/R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal',
}


def lib_pads(path):
    t = open(path, encoding='utf-8').read()
    out = []
    # KiCad <= 7: ein Pad pro Zeile; KiCad 8+: Pad ueber mehrere Zeilen -> bis zum naechsten Pad/Modell/Dateiende
    for m in re.finditer(r'\(pad\s+"?([^"\s]*)"?\s+(\w+)\s+(\w+)(.*?)(?=\n\s*\(pad\s|\n\s*\(model\s|\n\s*\(embedded|\Z)', t, re.S):
        body = m.group(0)
        at = re.search(r'\(at ([-\d.]+) ([-\d.]+)', body)
        size = re.search(r'\(size ([-\d.]+) ([-\d.]+)', body)
        dr = re.search(r'\(drill (oval )?([-\d.]+)(?: ([-\d.]+))?', body)
        if not at: continue
        d = None
        if dr: d = (float(dr.group(2)), float(dr.group(3))) if dr.group(1) else float(dr.group(2))
        out.append(dict(n=m.group(1), x=float(at.group(1)), y=float(at.group(2)), w=float(size.group(1)), h=float(size.group(2)), drill=d, kind=m.group(2)))
    return out


def sig(pads):
    p1 = [p for p in pads if p['n'] == '1']
    if not p1: return None
    p1 = p1[0]
    return sorted((p['n'], round(math.hypot(p['x'] - p1['x'], p['y'] - p1['y']), 2)) for p in pads if p['n'] and p['drill'] is not None)


def main(lib, boards):
    rows, bad = [], 0
    for bd in boards:
        G, _ = E.load(os.path.abspath(bd))
        seen = set()
        for c in G.comps:
            fp = c['fp']
            if fp in seen: continue
            seen.add(fp)
            if fp not in LIB: rows.append((os.path.basename(bd), fp, 'keine Bibliotheks-Entsprechung', False)); bad += 1; continue
            L = lib_pads(os.path.join(lib, LIB[fp] + '.kicad_mod'))
            ours = [dict(n=p['n'], x=p['dx'], y=p['dy'], w=p['w'], h=p['h'], drill=p['drill']) for p in c['pads']]
            notes, ok = [], True
            if len(L) != len(ours): notes.append(f'Padzahl {len(ours)} statt {len(L)}'); ok = False
            sl, so = sig(L), sig(ours)
            if sl and so:
                dl = dict(sl); do = dict(so)
                for n in dl:
                    if n not in do: notes.append(f'Pad {n} fehlt'); ok = False
                    elif abs(dl[n] - do[n]) > 0.05: notes.append(f'Pad {n}: {do[n]} statt {dl[n]} mm von Pad 1'); ok = False
            ld = sorted({(min(p['drill']) if isinstance(p['drill'], tuple) else p['drill']) for p in L if p['drill']})
            od = sorted({(min(p['drill']) if isinstance(p['drill'], (tuple, list)) else p['drill']) for p in ours if p['drill']})
            for d in od:
                if not any(abs(d - x) <= 0.21 for x in ld): notes.append(f'Bohrung {d} (Bibliothek {ld})'); ok = False
            if od != ld: notes.append(f'Bohrungen {od} / Bibliothek {ld}')
            lsz = sorted({(p['w'], p['h']) for p in L if p['drill']}); osz = sorted({(p['w'], p['h']) for p in ours if p['drill']})
            if lsz != osz: notes.append(f'Pads {osz} / Bibliothek {lsz}')
            rows.append((os.path.basename(bd), fp, '; '.join(notes) or 'identisch', ok))
            bad += not ok
    for b, fp, n, ok in rows: print(('[OK]     ' if ok else '[ABWEICH] ') + f'{b}: {fp}: {n}')
    return rows, bad


if __name__ == '__main__':
    rows, bad = main(sys.argv[1], sys.argv[2:])
    sys.exit(1 if bad else 0)
