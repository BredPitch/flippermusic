#!/usr/bin/env python3
"""Mehrfach-Routing: probiert die Netz-Reihenfolge aus route_layout.ORDER und einige gemischte
Reihenfolgen, behaelt das beste fehlerfreie Ergebnis (wenig Vias, kurze Bahnen) und speichert es.

    python3 route_multi.py <Platinen-Ordner> <ergebnis.json> [Versuche, Standard 8]
    python3 <Platinen-Ordner>/build.py --save <ergebnis.json>     # uebernimmt das Ergebnis

Ein Versuch dauert ca. 3 min. So wurde am 12.11.2026 Rev 2.5 geroutet."""
import sys, json, random, os

board = os.path.abspath(sys.argv[1]); out = os.path.abspath(sys.argv[2])
tries = int(sys.argv[3]) if len(sys.argv) > 3 else 8
sys.path.insert(0, board); os.chdir(board)
import route_layout as r

best = None
orders = [r.ORDER] + [None] * (tries - 1)
for k, o in enumerate(orders):
    if o is None:
        o = r.ORDER[:]; random.Random(k).shuffle(o)
    ok, msg = r.run(o)
    print(k, ok, msg, flush=True)
    if ok:
        v = r.drc(); cn = r.connectivity(); gb = r.gnd_check()
        print(' DRC', len(v), 'offen', [a for a, b in cn.items() if not b[0]], 'GND', gb,
              'Bahnen', len(r.tracks), 'Vias', len(r.vias), flush=True)
        if not v and all(b[0] for b in cn.values()) and not gb:
            score = len(r.vias) * 5 + sum(((t['x2'] - t['x1']) ** 2 + (t['y2'] - t['y1']) ** 2) ** .5 for t in r.tracks)
            if best is None or score < best[0]:
                best = (score, [dict(t) for t in r.tracks], [dict(v_) for v_ in r.vias])
                json.dump(dict(tracks=best[1], viaslist=best[2]), open(out, 'w'), default=float)
                print(' gespeichert, score', round(score, 1), flush=True)
            if k >= 2:
                break
print('FERTIG', best is not None)
