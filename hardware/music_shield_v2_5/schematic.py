#!/usr/bin/env python3
"""Schaltplan (KiCad) zum Music Studio Shield Rev 2.5 erzeugen und gegen die Platine pruefen.

  python3 schematic.py [Pfad zur KiCad-Installation]

Schreibt music_shield_v2_5.kicad_sch und MusicShield.kicad_sym, exportiert PDF und SVG nach ../diy_build/
und vergleicht die von KiCad gelesene Netzliste Pin fuer Pin mit generate_layout.py (Quelle der Platine).
Einheit der Koordinaten: 1,27 mm, y nach unten."""
import glob, os, subprocess, sys, uuid
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(HERE, '..', 'werkzeuge'), HERE]
from sexpr import parse, dump, find, uq
import generate_layout as G

U = 1.27
NAME = 'music_shield_v2_5'
DIY = os.path.join(HERE, '..', 'diy_build')
KICAD = sys.argv[1] if len(sys.argv) > 1 else (sorted(glob.glob(os.path.expanduser('~/AppData/Local/Programs/KiCad/*'))) or [''])[-1]
SYM = os.path.join(KICAD, 'share', 'kicad', 'symbols')
CLI = os.path.join(KICAD, 'bin', 'kicad-cli.exe' if os.name == 'nt' else 'kicad-cli')
NS = uuid.uuid5(uuid.NAMESPACE_URL, 'https://github.com/BredPitch/flippermusic/' + NAME)
_n = 0


def uid(tag=''):
    global _n
    _n += 1
    return f'"{uuid.uuid5(NS, f"{tag}{_n}")}"'


ROOT = uid('root')
q = lambda s: '"' + str(s).replace('"', '\\"') + '"'
mm = lambda v: f'{round(v * U, 3):g}'
libs, items, wires, pins_abs = {}, [], [], []


# ------------------------------------------------------------------ Symbole
def stock(lib, name, new=None, renum=None):
    """Symbol aus der KiCad-Bibliothek; mit new/renum als eigene Kopie (Pin-Nummern wie auf der Platine)."""
    t = parse(open(os.path.join(SYM, lib + '.kicad_sym'), encoding='utf-8').read())
    s = [e for e in find(t, 'symbol') if uq(e[1]) == name][0]
    if new:
        for u in find(s, 'symbol'):
            u[1] = q(uq(u[1]).replace(name, new, 1))
            for p in find(u, 'pin'):
                nr = find(p, 'number')[0]
                nr[1] = q(renum.get(uq(nr[1]), uq(nr[1])))
        s[1] = q(new)
    reg(('MusicShield:' + new) if new else f'{lib}:{name}', s)


def reg(key, s):
    libs[key] = s


def header(name, desc, plist):
    """Stiftleiste mit Pin-Namen, Anschluesse rechts, 5,08 mm Abstand."""
    n = len(plist)
    h = (n - 1) * 2
    s = f'''(symbol "{name}" (pin_names (offset 1.016)) (exclude_from_sim no) (in_bom yes) (on_board yes)
      (property "Reference" "J" (at 0 {mm(h + 4)} 0) (effects (font (size 1.27 1.27))))
      (property "Value" "{name}" (at 0 {mm(-h - 4)} 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
      (property "Datasheet" "" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
      (property "Description" "{desc}" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
      (symbol "{name}_0_1" (rectangle (start {mm(-6)} {mm(h + 2.5)}) (end {mm(6)} {mm(-h - 2.5)})
        (stroke (width 0.254) (type default)) (fill (type background))))
      (symbol "{name}_1_1" ''' + ' '.join(
        f'(pin passive line (at {mm(10)} {mm(h - 4 * i)} 180) (length {mm(4)}) (name "{nm}" (effects (font (size 1.27 1.27))))'
        f' (number "{nr}" (effects (font (size 1.27 1.27)))))' for i, (nr, nm) in enumerate(plist)) + '))'
    reg('MusicShield:' + name, parse(s))


for l, n in [('Amplifier_Audio', 'LM386'), ('Device', 'R'), ('Device', 'C'), ('Device', 'C_Polarized'), ('Device', 'R_Potentiometer'),
             ('Connector', 'Screw_Terminal_01x02'), ('power', '+3V3'), ('power', '+5V'), ('power', 'GND'), ('power', 'PWR_FLAG')]:
    stock(l, n)
stock('Device', 'LED', 'LED_KA', {'1': 'K', '2': 'A'})
stock('Switch', 'SW_Push', 'SW_Push_1_4', {'2': '4'})
FL = {1: '5V', 2: 'A7', 3: 'A6', 4: 'A4', 5: 'B3', 6: 'B2', 7: 'C3', 8: 'GND', 9: '3V3', 10: 'SWC', 11: 'GND', 12: 'SIO', 13: 'TX',
      14: 'RX', 15: 'C1', 16: 'C0', 17: '1W', 18: 'GND'}
header('Flipper_GPIO_1-8', 'Flipper Zero GPIO header, pins 1 to 8', [(p, FL[p]) for p in range(1, 9)])
header('Flipper_GPIO_9-18', 'Flipper Zero GPIO header, pins 9 to 18', [(p, FL[p]) for p in range(9, 19)])
header('EXT_1x06', 'Accessory header', [(1, '3V3'), (2, 'GND'), (3, 'FRQ'), (4, 'SEL'), (5, 'TX'), (6, 'GND')])

FP = {c['ref']: 'MusicShield:' + c['fp'] for c in G.comps}


# ------------------------------------------------------------------ Zeichnen
def tf(px, py, rot, mir):
    """Pin (Bibliothek, y nach oben) -> Blatt (y nach unten)."""
    if mir == 'x':
        py = -py
    for _ in range(rot // 90):
        px, py = -py, px
    return px, -py


def text_eff(size=1.27, just='', hide=False):
    return f'(effects (font (size {size} {size})){f" (justify {just})" if just else ""}{" (hide yes)" if hide else ""})'


_pw = 0


def sym(key, ref, val, x, y, rot=0, mir=None, rp=None, vp=None, just='left'):
    """Symbol setzen; rp/vp: Lage von Referenz und Wert relativ zur Mitte. Gibt Pin -> (x, y) zurueck."""
    global _pw
    power = key.startswith('power:')
    if power:
        _pw += 1
        ref = f'#{"FLG" if "FLAG" in key else "PWR"}{_pw:02d}'
        up = key != 'power:GND'
        rp, vp, just = (0, 0), (0, -3.4 if up else 3.2), ''
    fa = 90 if rot in (90, 270) else 0
    out = {}
    for u in find(libs[key], 'symbol'):
        for p in find(u, 'pin'):
            a = find(p, 'at')[0]
            dx, dy = tf(float(a[1]) / U, float(a[2]) / U, rot, mir)
            out[uq(find(p, 'number')[0][1])] = (round(x + dx, 3), round(y + dy, 3))
    pins_abs.extend(out.values())
    fp = '' if power else FP[ref]
    prop = lambda n, v, d, hide, j='': f'(property "{n}" {q(v)} (at {mm(x + d[0])} {mm(y + d[1])} {fa}) {text_eff(1.27, j, hide)})'
    items.append(f'(symbol (lib_id "{key}") (at {mm(x)} {mm(y)} {rot}){f" (mirror {mir})" if mir else ""} (unit 1) (exclude_from_sim no)'
                 f' (in_bom {"no" if power else "yes"}) (on_board yes) (dnp no) (uuid {uid(ref)}) '
                 + prop('Reference', ref, rp, power, just) + prop('Value', val, vp, 'FLAG' in key, just)
                 + prop('Footprint', fp, (0, 0), True) + prop('Datasheet', '', (0, 0), True)
                 + ' '.join(f'(pin "{n}" (uuid {uid(ref)}))' for n in out)
                 + f' (instances (project "{NAME}" (path "/{uq(ROOT)}" (reference "{ref}") (unit 1)))))')
    return out


def wire(*pts):
    for a, b in zip(pts, pts[1:]):
        assert a[0] == b[0] or a[1] == b[1], (a, b)
        wires.append((a, b))


def pwr(name, x, y):
    sym('power:' + name, '', name, x, y)


def label(txt, x, y, left=False):
    items.append(f'(global_label "{txt}" (shape bidirectional) (at {mm(x)} {mm(y)} {180 if left else 0})'
                 f' {text_eff(1.27, "right" if left else "left")} (uuid {uid(txt)}))')
    pins_abs.append((x, y))


def note(txt, x, y, size=1.27, just='left top'):
    items.append(f'(text {q(txt)} (exclude_from_sim no) (at {mm(x)} {mm(y)} 0) {text_eff(size, just)} (uuid {uid("t")}))')


def block(title, x0, y0, x1, y1):
    items.append(f'(rectangle (start {mm(x0)} {mm(y0)}) (end {mm(x1)} {mm(y1)}) (stroke (width 0.2) (type dash) (color 130 130 130 1))'
                 f' (fill (type none)) (uuid {uid("b")}))')
    note(title, x0 + 1.5, y0 + 1.2, 1.8)


def nc(x, y):
    items.append(f'(no_connect (at {mm(x)} {mm(y)}) (uuid {uid("nc")}))')


V = dict(rp=(2.6, -1), vp=(2.6, 1.2))            # stehendes Bauteil: Text rechts
Hz = dict(rot=90, rp=(0, -4.6), vp=(0, -2.7), just='')   # liegendes Bauteil: Text darueber

# --- Flipper-Stecker und J3 (links)
block('FLIPPER ZERO GPIO', 10.5, 10.5, 57, 107)
USES = {2: 'audio PWM', 3: 'knob FILTER', 4: 'knob RESO', 5: 'button PLAY', 6: 'button REC', 7: 'button SHIFT', 14: 'button CHAOS',
        15: 'knob ATTACK', 16: 'knob RELEASE', 17: 'REC LED', 10: 'EXT', 12: 'EXT', 13: 'EXT'}


def conn(key, ref, val, x, y, n0, nets):
    p = sym(key, ref, val, x, y, rp=(0, -(len(nets) * 2 + 2.2)), vp=(0, len(nets) * 2 + 2.4), just='')
    for i, net in enumerate(nets):
        px, py = p[str(n0 + i)]
        if net in ('GND', '+5V', '+3V3'):
            flag = ref != 'J3' and (n0 + i) in (1, 8, 9)
            gx = px + 5 if net != 'GND' or n0 + i in (8, 18, 6) else px + (12 if ref == 'J3' else 25)   # Platz fuer die Beschriftung darunter
            end = px + 18
            wire((px, py), (gx, py), *([(end, py)] if flag else []))
            pwr(net, gx, py)
            if flag:
                sym('power:PWR_FLAG', '', 'PWR_FLAG', end, py)
        else:
            wire((px, py), (px + 3, py))
            label(net, px + 3, py)
            if ref != 'J3':
                note(USES[n0 + i], px + 12.5, py, 1.1, 'left')


conn('MusicShield:Flipper_GPIO_1-8', 'J1A', 'pin header 1x08', 19, 34, 1, [G.PINMAP_A[p] for p in range(1, 9)])
conn('MusicShield:Flipper_GPIO_9-18', 'J1B', 'pin header 1x10', 19, 81, 9, [G.PINMAP_B[p] for p in range(9, 19)])
block('ACCESSORY PORT (optional)', 10.5, 110, 57, 146)
conn('MusicShield:EXT_1x06', 'J3', 'pin header 1x06', 19, 129, 1, [G.J3N[p] for p in range(1, 7)])

# --- Verstaerker
block('AUDIO: LOW-PASS AND AMPLIFIER', 60, 10.5, 177, 64)
Y = 38
label('PA7', 72, Y, True)
c1 = sym('Device:C', 'C1', '1uF', 77, Y, **Hz); wire((72, Y), c1['1'])
r6 = sym('Device:R', 'R6', '47k', 88, Y, **Hz); wire(c1['2'], r6['1'])
u1 = sym('Amplifier_Audio:LM386', 'U1', 'LM386N-1', 118, Y + 2, rp=(5, -5.6), vp=(5, -3.6))
wire(r6['2'], (95, Y), (103, Y), u1['3'])
for ref, val, x, k in (('R7', '2k2', 95, 'Device:R'), ('C2', '10nF', 103, 'Device:C')):
    p = sym(k, ref, val, x, Y + 6, **V)
    wire((x, Y), p['1']); pwr('GND', *p['2'])
wire(u1['2'], (111, Y + 4), (111, Y + 8)); pwr('GND', 111, Y + 8)
wire(u1['4'], (116, Y + 10)); pwr('GND', 116, Y + 10)
nc(*u1['1']); nc(*u1['8'])
wire((89, 20), (105, 20), (116, 20), u1['6']); pwr('+5V', 116, 20)
for ref, val, x, k in (('C4', '100uF 16V', 89, 'Device:C_Polarized'), ('C3', '100nF', 105, 'Device:C')):
    p = sym(k, ref, val, x, 25, **V)
    wire((x, 20), p['1']); pwr('GND', *p['2'])
c5 = sym('Device:C_Polarized', 'C5', '10uF 16V', 129, 25, **V)
wire(u1['7'], (118, 22), c5['1']); pwr('GND', *c5['2'])
ya = u1['5'][1]
wire(u1['5'], (138, ya)); r8 = sym('Device:R', 'R8', '10R', 138, ya + 5, **V); wire((138, ya), r8['1'])
c7 = sym('Device:C', 'C7', '47nF', 138, ya + 13, **V); wire(r8['2'], c7['1']); pwr('GND', *c7['2'])
c6 = sym('Device:C_Polarized', 'C6', '220uF 16V', 151, ya, **Hz); wire((138, ya), c6['1'])
j2 = sym('Connector:Screw_Terminal_01x02', 'J2', 'speaker 8 ohm', 166, ya, rp=(0, -5), vp=(0, -3), just='')
wire(c6['2'], j2['1']); wire(j2['2'], (160, ya + 2), (160, ya + 6)); pwr('GND', 160, ya + 6)
note('gain 20 (pins 1 and 8 open)', 113, 58, 1.1)
note('divider 47k / 2k2 brings 3.3 V PWM down to\\namplifier level, low-pass about 7.9 kHz', 62, 55, 1.1)

# --- LEDs
block('LEDS', 180, 10.5, 222, 64)
for ref, r, col, x in (('LED1', 'R4', 'green, PWR', 187), ('LED2', 'R5', 'red, REC', 208)):
    rr = sym('Device:R', r, '470R', x, 27, **V)
    ld = sym('MusicShield:LED_KA', ref, col, x, 37, rot=90, rp=(3.6, -1), vp=(3.6, 1.2), just='right')
    wire(rr['2'], ld['A']); wire(ld['K'], (x, 43)); pwr('GND', x, 43)
    if ref == 'LED1':
        wire((x, 22), rr['1']); pwr('+3V3', x, 22)
    else:
        wire((x - 3, 21), (x, 21), rr['1']); label('PB14', x - 3, 21, True)

# --- Potis
block('KNOBS (10k linear)', 60, 67, 222, 98)
r9 = sym('Device:R', 'R9', '1k', 71, 76, **Hz)
wire((65, 76), r9['1']); pwr('+3V3', 65, 76)
rail = [r9['2']]
for (ref, net, fn), x in zip((('RV1', 'PA6', 'FILTER'), ('RV2', 'PA4', 'RESO'), ('RV3', 'PC1', 'ATTACK'), ('RV4', 'PC0', 'RELEASE')), (92, 122, 152, 182)):
    p = sym('Device:R_Potentiometer', ref, fn, x, 85, mir='x', rp=(-2.4, -1), vp=(-2.4, 1.2), just='right')
    rail.append((x, 76)); wire((x, 76), p['3']); wire(p['1'], (x, 90)); pwr('GND', x, 90)
    wire(p['2'], (x + 6, 85)); label(net, x + 6, 85)
wire(*rail)
note('R9 limits the knob\\nvoltage to 2.36 V, the\\nADC reads up to 2.5 V.\\nTurning clockwise must\\nraise the voltage.', 201, 70, 1.1)

# --- Taster
block('BUTTONS', 60, 101, 222, 129.5)
for (ref, r, net, fn), x in zip((('SW1', 'R1', 'PB3', 'PLAY'), ('SW2', 'R2', 'PB2', 'REC'), ('SW3', 'R3', 'PC3', 'SHIFT')), (76, 108, 140)):
    p = sym('Device:R', r, '10k', x, 110, rot=180, just='right', **V)
    s = sym('MusicShield:SW_Push_1_4', ref, fn, x, 121, rot=270, rp=(3.4, -1), vp=(3.4, 1.2))
    wire((x, 106), p['2']); pwr('+3V3', x, 106)
    wire(p['1'], (x, 115), s['1']); wire((x, 115), (x - 4, 115)); label(net, x - 4, 115, True); pwr('GND', *s['4'])
r10 = sym('Device:R', 'R10', '1k', 180, 115, **Hz); label('PB7', 173, 115, True); wire((173, 115), r10['1'])
s = sym('MusicShield:SW_Push_1_4', 'SW4', 'CHAOS', 190, 121, rot=270, rp=(3.4, -1), vp=(3.4, 1.2))
wire(r10['2'], (190, 115), s['1']); pwr('GND', *s['4'])
note('no pull-up needed:\\nthe app switches on\\nthe one inside the\\nFlipper', 206, 106, 1.1)

note('NOTES', 61, 135, 1.8)
note('All parts are through-hole. Electrolytic capacitors and LEDs have a polarity.\\n'
     'Signal names on arrows are Flipper pins; equal names are connected.\\n'
     'Never connect 5V to any other Flipper pin.\\n'
     'Build guide without the PCB: hardware/diy_build/README.md', 61, 139, 1.27)

# ------------------------------------------------------------------ Verbindungspunkte
pts = [p for w in wires for p in w]
for p in sorted(set(pts + pins_abs)):
    ends = pts.count(p) + pins_abs.count(p)
    mid = sum(1 for a, b in wires if p not in (a, b) and min(a[0], b[0]) <= p[0] <= max(a[0], b[0]) and min(a[1], b[1]) <= p[1] <= max(a[1], b[1]))
    if ends + 2 * mid >= 3:
        items.append(f'(junction (at {mm(p[0])} {mm(p[1])}) (diameter 0) (color 0 0 0 0) (uuid {uid("j")}))')
for a, b in wires:
    items.append(f'(wire (pts (xy {mm(a[0])} {mm(a[1])}) (xy {mm(b[0])} {mm(b[1])})) (stroke (width 0) (type default)) (uuid {uid("w")}))')

own = {k.split(':')[1]: s for k, s in libs.items() if k.startswith('MusicShield:')}
with open(os.path.join(HERE, 'MusicShield.kicad_sym'), 'w', encoding='utf-8', newline='\n') as f:
    f.write('(kicad_symbol_lib (version 20251024) (generator "music_shield") ' + '\n'.join(dump(s) for s in own.values()) + ')\n')
with open(os.path.join(HERE, 'sym-lib-table'), 'w', newline='\n') as f:
    f.write('(sym_lib_table\n  (version 7)\n  (lib (name "MusicShield")(type "KiCad")(uri "${KIPRJMOD}/MusicShield.kicad_sym")(options "")(descr "Symbole Music Studio Shield"))\n)\n')
emb = []
for k, s in libs.items():
    s = list(s); s[1] = q(k); emb.append(dump(s))
SCH = os.path.join(HERE, NAME + '.kicad_sch')
with open(SCH, 'w', encoding='utf-8', newline='\n') as f:
    f.write(f'(kicad_sch (version 20250114) (generator "music_shield") (uuid {ROOT}) (paper "A4")\n'
            '(title_block (title "Music Studio Shield for Flipper Zero") (date "2026-12-22") (rev "2.5")'
            ' (comment 1 "github.com/BredPitch/flippermusic"))\n(lib_symbols ' + '\n'.join(emb) + ')\n' + '\n'.join(items)
            + '\n(sheet_instances (path "/" (page "1")))\n(embedded_fonts no))\n')

# ------------------------------------------------------------------ Export und Vergleich mit der Platine
os.makedirs(DIY, exist_ok=True)


def cli(*a):
    r = subprocess.run([CLI, *a], capture_output=True, text=True, encoding='utf-8', errors='replace')
    if r.returncode:
        sys.exit(f'kicad-cli {a[:3]}: {r.stdout}{r.stderr}')


tmp = os.path.join(HERE, '_netz.tmp')
cli('sch', 'export', 'netlist', '--format', 'kicadsexpr', '-o', tmp, SCH)
nl = parse(open(tmp, encoding='utf-8').read()); os.remove(tmp)
sch = {frozenset((uq(find(n, 'ref')[0][1]), uq(find(n, 'pin')[0][1])) for n in find(net, 'node')) for net in find(find(nl, 'nets')[0], 'net')}
sch = {s for s in sch if len(s) > 1}
pcb = {}
for c in G.comps:
    for p in c['pads']:
        if p['net']:
            pcb.setdefault(p['net'], set()).add((c['ref'], p['n']))
pcb = {k: frozenset(v) for k, v in pcb.items()}
bad = [(k, sorted(v)) for k, v in pcb.items() if v not in sch] + [('nur im Schaltplan', sorted(s)) for s in sch if s not in pcb.values()]
refs = {uq(find(c, 'ref')[0][1]) for c in find(find(nl, 'components')[0], 'comp')}
bad += [('Bauteile', sorted(refs ^ {c['ref'] for c in G.comps}))] if refs != {c['ref'] for c in G.comps} else []
if bad:
    [print('ABWEICHUNG', b) for b in bad]; sys.exit(1)
print(f'Schaltplan = Platine: {len(refs)} Bauteile, {len(pcb)} Netze, {sum(map(len, pcb.values()))} Pins gleich')
# Verdrahtungsliste zum Abhaken, aus derselben Netzliste
DESC = {'GND': 'ground', '+5V': '5 V from the Flipper (amplifier only)', '+3V3': '3.3 V from the Flipper', 'VPOT': 'knob supply, about 2.36 V',
        'AIN_C': 'between C1 and R6', 'AIN': 'amplifier input', 'BYP': 'amplifier bypass', 'AOUT': 'amplifier output', 'ZOB': 'between R8 and C7',
        'SPK_P': 'speaker +', 'LED1_A': 'PWR LED', 'LED2_A': 'REC LED', 'CHAOS_SW': 'between R10 and SW4', 'PA7': 'audio PWM', 'PB14': 'REC LED signal',
        'PA6': 'knob FILTER', 'PA4': 'knob RESO', 'PC1': 'knob ATTACK', 'PC0': 'knob RELEASE', 'PB3': 'button PLAY', 'PB2': 'button REC',
        'PC3': 'button SHIFT', 'PB7': 'button CHAOS', 'PA14': 'accessory port', 'PA13': 'accessory port', 'PB6': 'accessory port'}
POL = {c['ref'] for c in G.comps if c['kind'] == 'elko'}


def pin_name(ref, n):
    if ref in POL: return f'{ref} {"+" if n == "1" else "minus"}'
    if ref.startswith('LED'): return f'{ref} {"anode (long leg)" if n == "A" else "cathode (short leg)"}'
    if ref[0] in 'RC' and ref[1] != 'V': return ref
    if ref.startswith('J1'): return f'Flipper pin {n}'
    return f'{ref} pin {n}'


ORDER = ['GND', '+5V', '+3V3', 'VPOT', 'PA7', 'AIN_C', 'AIN', 'BYP', 'AOUT', 'ZOB', 'SPK_P', 'PA6', 'PA4', 'PC1', 'PC0', 'PB3', 'PB2', 'PC3', 'PB7',
         'CHAOS_SW', 'LED1_A', 'PB14', 'LED2_A', 'PA14', 'PA13', 'PB6']
assert sorted(ORDER) == sorted(pcb)
key = lambda t: (not t[0].startswith('J1'), t[0], t[1].zfill(2))
rows = [f'| [ ] | **{n}** | {DESC[n]} | ' + ' · '.join(pin_name(*t) for t in sorted(pcb[n], key=key)) + ' |' for n in ORDER]
with open(os.path.join(DIY, 'WIRING.md'), 'w', encoding='utf-8', newline='\n') as f:
    f.write('# Wiring list\n\nGenerated from the netlist of the Rev 2.5 board by `music_shield_v2_5/schematic.py`; do not edit by hand.\n'
            'Everything in one row is connected together. Resistors and ceramic capacitors have no direction: one leg goes to each of their two rows.\n'
            'Parts for the accessory port (J3) are optional.\n\n| Done | Net | What it is | Connect all of these |\n|---|---|---|---|\n' + '\n'.join(rows) + '\n\n'
            'Not connected: U1 pins 1 and 8. Buttons: SW pin 1 and pin 4 are the two sides of the switch.\n'
            'Knobs seen from the front with the pins at the bottom: pin 1 left, pin 2 middle (wiper), pin 3 right.\n')
cli('sch', 'export', 'pdf', '-o', os.path.join(DIY, 'schematic.pdf'), SCH)
cli('sch', 'export', 'svg', '-o', DIY, SCH)
svg = open(os.path.join(DIY, NAME + '.svg'), encoding='utf-8').read(); os.remove(os.path.join(DIY, NAME + '.svg'))
i = svg.index('</desc>') + 7   # weisser Grund, sonst im dunklen GitHub-Design unlesbar
with open(os.path.join(DIY, 'schematic.svg'), 'w', encoding='utf-8', newline='\n') as f:
    f.write(svg[:i] + '\n<rect width="100%" height="100%" fill="#ffffff"/>' + svg[i:])
