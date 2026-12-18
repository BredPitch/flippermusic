#!/usr/bin/env python3
"""Nachrechnung R9/VPOT, Poti-Endwert in der App, LM386-Eingangspegel, Filter, Aufnahme-Latenz."""
import math
par = lambda *r: 1 / sum(1 / x for x in r)
print("== R9 / VPOT (4 Potis parallel, R9 1k +-1 %)")
for v33 in (3.25, 3.30, 3.35):
    for tol in (-0.20, -0.10, 0.0, 0.10, 0.20):
        for r9 in (990, 1000, 1010):
            pass
        rp = 10e3 * (1 + tol) / 4
        v = v33 * rp / (rp + 1000)
        app = min(1, max(0, (v * 1000 - 25) / (2300 - 25))) * 127
        print(f"3V3={v33:.2f} V  Poti {tol*100:+.0f} %  VPOT={v:.3f} V  App-Endwert ~{app:5.1f}  ueber 2,5 V: {v>2.5}")
print("Strom R9:", 3.3 / (2500 + 1000) * 1e3, "mA")
print("\n== LM386-Eingang")
rin = 50e3
r7p = par(2200, rin)
k = r7p / (47e3 + r7p)
vpk = 3.3 / 2 * k
print(f"Teiler AIN/PA7 = {k:.4f}; Vollaussteuerung +-1,65 V -> +-{vpk*1e3:.1f} mV (Grenze +-400 mV, Reserve x{0.4/vpk:.1f})")
print(f"Schaltflanke 0->3,3 V an PA7 (Worst Case) -> {3.3*k*1e3:.0f} mV")
print(f"Ausgang (Gain 20): {vpk*20:.2f} Vpk -> an 8 Ohm {(vpk*20)**2/2/8*1e3:.0f} mW Sinus-Aequivalent")
rth = par(47e3, 2200, rin)
fc = 1 / (2 * math.pi * rth * 10e-9)
print(f"Tiefpass R6||R7||Rin={rth:.0f} Ohm, C2 10 nF -> fc={fc:.0f} Hz; 250 kHz gedaempft um {20*math.log10(math.hypot(1,250e3/fc)):.1f} dB")
car = 4 / math.pi * 1.65 * k / math.hypot(1, 250e3 / fc)
print(f"250-kHz-Traegerrest an Pin 3 ~{car*1e3:.1f} mV, am Ausgang ~{car*20*1e3:.0f} mV")
fhp = 1 / (2 * math.pi * (47e3 + r7p) * 1e-6)
print(f"Hochpass C1 1 uF: {fhp:.1f} Hz; Hochpass C6 220 uF an 8 Ohm: {1/(2*math.pi*8*220e-6):.0f} Hz")
for f in (3000, 5000, 7000):
    im = 15625 - f
    att = 20 * math.log10(math.hypot(1, im / fc))
    sinc = 20 * math.log10(abs(math.sin(math.pi * im / 15625) / (math.pi * im / 15625)))
    print(f"Spiegel von {f} Hz bei {im} Hz: RC {-att:.1f} dB, Halteglied {sinc:.1f} dB")
print("\n== Aufnahme-Latenz (Ringpuffer 1024, Render-Thread fuellt ab 64 frei)")
SR = 15625
for bpm in (60, 120, 180, 240):
    L = SR * 15 // bpm
    for lat in (960, 1024):
        print(f"BPM {bpm}: Schritt {L/SR*1e3:.1f} ms, Pufferlatenz {lat/SR*1e3:.1f} ms = {lat/L:.2f} Schritte")
# Simulation: Anschlag genau zur hoerbaren Zeit o (ms) in Schritt k -> welcher Schritt wird geschrieben?
def rec(o_ms, bpm, lat):
    L = SR * 15 // bpm
    p = int(o_ms * SR / 1000) + lat  # Render-Position relativ zum Beginn des hoerbaren Schritts k
    step = p // L
    pos = p % L
    return step + (0 if pos < L // 2 else 1)
for bpm in (90, 120, 180):
    L = SR * 15 // bpm
    wrong = sum(1 for o in range(0, int(L / SR * 1000)) if rec(o, bpm, 990) != (0 if o < L / SR * 500 else 1))
    print(f"BPM {bpm}: Anteil falsch quantisierter Anschlaege bei gleichverteiltem Zeitpunkt: {wrong/int(L/SR*1000)*100:.0f} %;"
          f" Anschlag 0-20 ms nach Schrittbeginn -> Schritt +{rec(10,bpm,990)}")
