#!/usr/bin/env python3
"""Baut alle Ausgaben aus Platzierung (generate_layout.py) + Routing (routing.json).
  python3 build.py            -> prueft, schreibt HTML/KiCad/BOM/Bericht
  python3 build.py --save out_X.json  -> Router-Ergebnis als routing.json uebernehmen
Das Routing selbst: python3 route_layout.py (ca. 3 min)."""
import json, hashlib, os, sys
import generate_layout as G
import route_layout as r

HERE = os.path.dirname(os.path.abspath(__file__))
RJ = os.path.join(HERE, 'routing.json')


def signature():
    items = sorted((q.ref, q.n, round(q.x, 3), round(q.y, 3), str(q.net)) for q in r.pads)
    return hashlib.sha1(json.dumps(items).encode()).hexdigest()[:12]


if len(sys.argv) > 2 and sys.argv[1] == '--save':
    d = json.load(open(sys.argv[2]))
    [t.update(layer=int(t['layer'])) for t in d['tracks']]
    json.dump(dict(sig=signature(), tracks=d['tracks'], vias=d['viaslist']), open(RJ, 'w'), default=float)
    print('routing.json gespeichert, Signatur', signature()); sys.exit(0)

res, viol, nets = G.run_checks()
res = list(res); viol = list(viol)
rt = json.load(open(RJ))
for t in rt['tracks']: t['layer'] = int(t['layer'])
if rt['sig'] != signature():
    res.append(('Routing passt zur Platzierung', False, 'Platzierung geaendert - route_layout.py neu starten'))
    viol.append('Routing veraltet')
else:
    r.reset()
    r.tracks[:] = rt['tracks']; r.vias[:] = rt['vias']
    for t in r.tracks: r.paint_seg(t['layer'], t['x1'], t['y1'], t['x2'], t['y2'], t['w'] / 2, r.nid(t['net']))
    for v in r.vias:
        for l in (0, 1): r.paint_seg(l, v['x'], v['y'], v['x'], v['y'], r.VIA_D / 2, r.nid(v['net']))
    dv = r.drc()
    cn = r.connectivity()
    gb = r.gnd_check()
    nb = sum(1 for t in r.tracks if t['layer'] == 1)
    wmin = min(t['w'] for t in r.tracks)
    res.append(('Routing: Abstand Bahn-Bahn >= 0,25 mm, Bahn/Via-Pad >= 0,5 mm (exakte Geometrie, beide Lagen)', not dv, f'{len(dv)} Verstoesse' if dv else 'alle Paare geprueft'))
    res.append(('Routing: Kupfer-Randabstand >= 0,3 mm', not any('Rand' in x for x in dv), ''))
    res.append(('Routing: Bohrung-Kupfer >= 0,25 / Bohrung-Bohrung >= 0,25 mm', not any('Bohrung' in x for x in dv), f'{len(r.vias)} Vias 0,8/0,4'))
    res.append((f'Routing: alle {len(cn)} Signal-/Versorgungsnetze vollstaendig verbunden', all(v[0] for v in cn.values()),
                ', '.join(k for k, v in cn.items() if not v[0]) or 'keine offenen Verbindungen'))
    res.append(('Routing: GND-Flaeche (B.Cu, 0,5 mm Abstand) erreicht alle GND-Pads und -Vias', not gb, ', '.join(gb) or 'zusammenhaengend'))
    res.append((f'Routing: Bahnbreiten {wmin:g}-0,8 mm (Signal 0,3 / 3V3 0,4 / 5V, Ausgang, Lautsprecher 0,8)', wmin >= 0.3, ''))
    res.append((f'Routing: {len(r.tracks)} Segmente, davon {nb} auf B.Cu, {len(r.vias)} Vias', True, f'Gesamtlaenge {sum(((t["x2"]-t["x1"])**2+(t["y2"]-t["y1"])**2)**.5 for t in r.tracks):.0f} mm'))
    # B.Cu-Bahnen/Vias in Sperrflaechen?
    ko_bad = []
    for t in r.tracks:
        if t['layer'] != 1: continue
        for (x0, y0, x1, y1) in G.ROUTE_KEEPOUT_BCU:
            hw = t['w'] / 2
            if max(t['x1'], t['x2']) + hw > x0 and min(t['x1'], t['x2']) - hw < x1 and max(t['y1'], t['y2']) + hw > y0 and min(t['y1'], t['y2']) - hw < y1:
                ko_bad.append(t['net'])
    for v in r.vias:
        for (x0, y0, x1, y1) in G.ROUTE_KEEPOUT_BCU:
            if x0 - 0.4 < v['x'] < x1 + 0.4 and y0 - 0.4 < v['y'] < y1 + 0.4: ko_bad.append('Via ' + v['net'])
    res.append(('Sperrflaechen B.Cu (Antennen, GND-Kontakt) frei von Bahnen und Vias', not ko_bad, ', '.join(ko_bad)))
    viol += [f'Sperrflaeche verletzt: {x}' for x in ko_bad]
    viol += dv + [f'unverbunden: {k}' for k, v in cn.items() if not v[0]] + [f'GND nicht angebunden: {x}' for x in gb]
    G.ROUTING = rt

rep = ['PRUEFBERICHT Music Studio Shield THEREMIN (Vorschlag) (Platzierung + Routing)', f'Board {G.W} x {G.H} mm', '']
for n, c, d in res:
    rep.append(('[OK]  ' if c else '[FEHLER] ') + n + (f'  ({d})' if d else ''))
rep += [''] + (['Verstoesse:'] + viol if viol else ['Keine Verstoesse.'])
open(os.path.join(HERE, 'pruefbericht.txt'), 'w').write('\n'.join(rep))
print('\n'.join(rep))
G.write_html(res, viol, nets)
G.write_kicad(nets)
G.write_bom()
# KiCad-Projekt mit passenden Regeln
pro = json.load(open(os.path.join(HERE, '..', 'music_shield_v2_2', 'music_shield_v2_2.kicad_pro')))
pro['meta']['filename'] = 'music_shield_theremin.kicad_pro'
pro['net_settings']['classes'] = [pro['net_settings']['classes'][0]]
pro['net_settings']['classes'][0].update(clearance=0.25, track_width=0.3, via_diameter=0.8, via_drill=0.4)
pro['board']['design_settings']['rules'].update(min_clearance=0.25, min_track_width=0.3, min_copper_edge_clearance=0.3, min_hole_clearance=0.25)
pro['board']['design_settings']['track_widths'] = [0.3, 0.4, 0.8]
pro['board']['design_settings']['via_dimensions'] = [{'diameter': 0.8, 'drill': 0.4}]
pro['sheets'] = []
pro['text_variables']['REVISION'] = 'THEREMIN-Vorschlag'
json.dump(pro, open(os.path.join(HERE, 'music_shield_theremin.kicad_pro'), 'w'), indent=2)
sys.exit(1 if viol else 0)
