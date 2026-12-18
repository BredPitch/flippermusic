"""SPICE-Simulation des Audio-Pfads Music Studio Shield Rev 2.5 mit dem ngspice aus KiCad 10.
Netze/Werte aus hardware/music_shield_v2_5/generate_layout.py:
  PA7 -C1 1u- AIN_C -R6 47k- AIN ; R7 2k2 AIN-GND ; C2 10n AIN-GND ; U1 Pin3 = AIN, Pin2 = GND
  U1 Pin5 = AOUT ; C6 220u AOUT(+) -> SPK_P ; Lautsprecher 8 Ohm SPK_P-GND ; R8 10R AOUT-ZOB ; C7 47n ZOB-GND
Eingangssignal wie in audio_engine.c: TIM1-PWM 250 kHz, CCR = 0..255 von 256, neuer Wert alle 16 Perioden (15,625 kHz),
value = (uint8_t)(128 + s*127).
LM386N-1 als Verhaltensmodell aus TI-Datenblattwerten: Rin 50 k (Pin 3 nach GND), Verstaerkung 20 (Pin 1/8 offen),
Ausgang Ruhepunkt VS/2, Bandbreite 300 kHz, Aussteuergrenze je 0,7 V von den Schienen [R, aus 325 mW / 8 Ohm / 6 V / THD 10 %]."""
import ctypes, math, os, sys
import numpy as np

KICAD_BIN = os.environ.get("KICAD_BIN", os.path.expandvars(r"%LOCALAPPDATA%\Programs\KiCad\10.0\bin"))
OUT = os.path.dirname(os.path.abspath(__file__))
VS, VIO = 5.0, 3.3
T_PWM, REPEAT = 4e-6, 16
HEAD = 0.7

log = []
def _send_char(s, i, u):
    log.append(s.decode(errors='replace')); return 0
def _send_stat(s, i, u): return 0
def _exit(st, unl, quit_, i, u): return 0
CB_CHAR = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_char_p, ctypes.c_int, ctypes.c_void_p)
CB_EXIT = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_int, ctypes.c_bool, ctypes.c_bool, ctypes.c_int, ctypes.c_void_p)
cb1, cb2, cb3 = CB_CHAR(_send_char), CB_CHAR(_send_stat), CB_EXIT(_exit)
os.add_dll_directory(KICAD_BIN)
ng = ctypes.CDLL(os.path.join(KICAD_BIN, "ngspice.dll"))
ng.ngSpice_Init(cb1, cb2, cb3, None, None, None, None)


def cmd(c):
    ng.ngSpice_Command(c.encode())


def pwm_pwl(samples, path):
    """samples: Folge von s in [-1, 1], je Abtastwert 16 PWM-Perioden."""
    with open(path, 'w') as f:
        t = 0.0
        f.write(f"0 0\n")
        for s in samples:
            v = int(128.0 + s * 127.0) & 0xFF
            hi = v / 256.0 * T_PWM
            for _ in range(REPEAT):
                if v > 0:
                    f.write(f"{t + 5e-9:.10e} {VIO}\n{t + hi - 5e-9:.10e} {VIO}\n{t + hi + 5e-9:.10e} 0\n")
                f.write(f"{t + T_PWM - 5e-9:.10e} 0\n")
                t += T_PWM
    return t


NET = """* Audio Rev 2.5
{v1}
C1 pa7 ain_c 1u ic=1.65
R6 ain_c ain 47k
R7 ain 0 2.2k
C2 ain 0 10n
* LM386N-1 Verhaltensmodell
Rin ain 0 50k
Bg g1 0 V = 20*V(ain)
Rp g1 g2 1k
Cp g2 0 {cp}
Bo o1 0 V = min(max({vmid} + V(g2), {vlo}), {vhi})
Ro o1 aout 0.2
* Ausgang
C6 aout spk 220u ic={vmid}
Rspk spk 0 8
R8 aout zob 10
C7 zob 0 47n
.end
"""


def run(name, samples, t_settle):
    pwl = os.path.join(OUT, name + '.pwl').replace('\\', '/')
    tend = pwm_pwl(samples, pwl)
    cir = os.path.join(OUT, name + '.cir')
    pts = open(pwl).read().split()
    v1 = 'V1 pa7 0 PWL(\n' + '\n'.join('+ ' + ' '.join(pts[i:i + 16]) for i in range(0, len(pts), 16)) + ' )'
    open(cir, 'w').write(NET.format(v1=v1, cp=f"{1 / (2 * math.pi * 1e3 * 300e3):.4e}", vmid=VS / 2, vlo=HEAD, vhi=VS - HEAD))
    data = os.path.join(OUT, name + '.dat').replace('\\', '/')
    cmd('remcirc'); cmd(f'source {cir}'.replace('\\', '/'))
    cmd(f'tran 0.25u {tend:.6e} 0 0.1u uic')
    cmd('linearize v(pa7) v(ain) v(aout) v(spk)')
    cmd(f'wrdata {data} v(pa7) v(ain) v(aout) v(spk)')
    if not os.path.exists(data):
        print('\n'.join(log[-40:])); sys.exit(1)
    d = np.loadtxt(data)
    t = d[:, 0]; m = t >= t_settle
    return t[m], d[m, 1], d[m, 3], d[m, 5], d[m, 7]


def spectrum(t, x, f):
    """Amplitude (Spitze) der Frequenz f per Projektion (Fenster: ganze Signalverlaeufe)."""
    w = np.hanning(len(x)); w /= w.mean()
    return 2 * abs(np.mean((x - x.mean()) * w * np.exp(-2j * math.pi * f * t)))


fs = 1 / (T_PWM * REPEAT)
res = {}
# A) Sinus 1 kHz Vollaussteuerung
n = int(0.030 * fs)
tA = run('sinus1k', [math.sin(2 * math.pi * 1000 * k / fs) for k in range(n)], 0.010)
# B) Rechteck 100 Hz Vollaussteuerung (Bassdrum-artiger Extremfall)
n = int(0.040 * fs)
tB = run('rechteck100', [1.0 if (k / fs * 100) % 1 < 0.5 else -1.0 for k in range(n)], 0.020)
# C) Stille (Wert 128)
n = int(0.010 * fs)
tC = run('stille', [0.0] * n, 0.004)

t, pa7, ain, aout, spk = tA
P = np.mean(spk ** 2) / 8
print('=== A Sinus 1 kHz, Vollaussteuerung ===')
print(f'AIN (LM386 Pin 3): min {ain.min()*1e3:.1f} mV, max {ain.max()*1e3:.1f} mV   (Grenze Datenblatt +-400 mV)')
print(f'AOUT: min {aout.min():.3f} V, max {aout.max():.3f} V   (Begrenzung im Modell bei {HEAD} / {VS-HEAD} V)')
print(f'Lautsprecher: {spk.max()-spk.min():.2f} Vss, Leistung {P*1e3:.0f} mW an 8 Ohm')
a1k = spectrum(t, spk, 1000)
for f in (15625 - 1000, 15625 + 1000, 250e3):
    print(f'  Lautsprecher bei {f/1e3:7.3f} kHz: {20*math.log10(spectrum(t, spk, f)/a1k):6.1f} dB rel. 1 kHz')
print(f'  AIN 250 kHz-Rest: {spectrum(t, ain, 250e3)*1e3:.2f} mV Spitze')
t, pa7, ain, aout, spk = tB
print('=== B Rechteck 100 Hz, Vollaussteuerung ===')
print(f'AIN: min {ain.min()*1e3:.1f} mV, max {ain.max()*1e3:.1f} mV;  AOUT: {aout.min():.3f} .. {aout.max():.3f} V')
print(f'Lautsprecher: {spk.min():.2f} .. {spk.max():.2f} V, Leistung {np.mean(spk**2)/8*1e3:.0f} mW;  Begrenzung erreicht: {aout.max() >= VS-HEAD-1e-3 or aout.min() <= HEAD+1e-3}')
t, pa7, ain, aout, spk = tC
print('=== C Stille (Wert 128) ===')
print(f'Lautsprecher Restwelligkeit: {(spk.max()-spk.min())*1e3:.2f} mVss, 250 kHz-Anteil {spectrum(t, spk, 250e3)*1e3:.3f} mV')

# AC-Frequenzgang
cir = os.path.join(OUT, 'ac.cir')
open(cir, 'w').write(NET.format(v1='V1 pa7 0 DC 1.65 AC 1', cp=f"{1/(2*math.pi*1e3*300e3):.4e}", vmid=VS/2, vlo=HEAD, vhi=VS-HEAD))
cmd('remcirc'); cmd(f'source {cir}'.replace('\\', '/'))
cmd('ac dec 50 5 1meg')
acd = os.path.join(OUT, 'ac.dat').replace('\\', '/')
cmd(f'wrdata {acd} vm(ain) vm(spk)')
d = np.loadtxt(acd); f = d[:, 0]; hain = d[:, 1]; hspk = d[:, 3]
ref = np.interp(1000, f, hspk)
print('=== AC Frequenzgang PA7 -> Lautsprecher (rel. 1 kHz) ===')
for fx in (20, 50, 100, 1000, 5000, 7900, 10000, 14625, 250e3):
    print(f'  {fx/1e3:8.3f} kHz: {20*math.log10(np.interp(fx, f, hspk)/ref):6.1f} dB')
db = 20 * np.log10(hspk / ref)
lo = f[np.argmax(db > -3)]; hi = f[len(db) - np.argmax(db[::-1] > -3) - 1]
print(f'  -3-dB-Grenzen: {lo:.0f} Hz .. {hi/1e3:.2f} kHz;  Gesamtverstaerkung bei 1 kHz: {20*math.log10(ref):.1f} dB')
np.save(os.path.join(OUT, 'ac.npy'), d)
print('ngspice-Fehler:', [l for l in log if 'error' in l.lower()][:5])
