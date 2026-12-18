#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Erweiterung der Klang-Emulation fuer Hardware Rev 2.3 (LM386-Kette an PA7).

c) "_c_rev23_lm386_codeheute": exakt das Pin-Signal, das der heutige Code ueber
   furi_hal_speaker_start() erzeugt (TIM16-Modell aus emulate_music_studio.py),
   gedanklich auf PA7 ausgegeben, ueber die neue Analogkette.
d) "_d_rev23_lm386_mit_synthese": VORGESCHLAGENE FIRMWARE-ERWEITERUNG (nicht der
   aktuelle Code): Sample-Synthese mit 31,25 kHz, 8 bit, ausgegeben als PWM-DAC auf
   TIM1/PA7 mit 62,5 kHz Traeger (ARR = 1023, compare = sample*4), jedes Sample fuer
   2 PWM-Perioden (Repetition Counter = 1), Update per DMA.

Analogkette Rev 2.3 (Werte vom Auftraggeber, Datenblattwerte belegt im Bericht):
  PA7 0/3,3 V -> C1 1 uF -> R6 47k -> AIN; an AIN: R7 2k2, C2 10 nF, Rin(LM386) 50k nach GND
  -> LM386N-1 Verstaerkung 20 (26 dB, Pins 1/8 offen), Ausgang um Vs/2, 5 V Versorgung
  -> 220 uF -> 8 Ohm (Visaton K 40), Zobel 10 Ohm + 47 nF.
ANNAHMEN:
  * LM386-Ausgangshub an 5 V / 8 Ohm: 3,6 Vss (+-1,8 V) mit weichem Knie ab 80 %
    (abgeleitet aus 325 mW @ 6 V/8 Ohm/10 % THD -> ~4,6 Vss bei 6 V, minus ~1 V bei 5 V).
  * LM386-Bandbreite 300 kHz als Tiefpass 1. Ordnung.
  * Zobel wirkt nur auf die Last bei HF; bei idealer Ausgangs-Spannungsquelle keine Wirkung
    auf die Lautsprecherspannung -> nicht modelliert.
  * Lautsprecher Visaton K 40: Hochpass 2. Ordnung bei fs = 520 Hz (Q = 1,0 angenommen),
    Tiefpass 2. Ordnung 6 kHz (Datenblatt: 350-6000 Hz).
  * TIM1-CH1N-Polaritaet (ggf. invertiert) ist akustisch irrelevant und nicht modelliert.
"""
import os
import sys

import numpy as np
from scipy import signal
from scipy.io import wavfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import emulate_music_studio as base  # noqa: E402

OUT = base.OUT
FS = base.FS
FS_HI = base.FS_HI
VDD_IO = 3.3

# ---------------------------------------------------------------------------
#  Analogkette Rev 2.3
# ---------------------------------------------------------------------------
C1, R6, R7, C2, RIN = 1e-6, 47e3, 2.2e3, 10e-9, 50e3
RSH = R7 * RIN / (R7 + RIN)
GAIN = 20.0
V_SWING = 1.8          # ANNAHME: +-1,8 V (3,6 Vss)
KNEE = 0.8
C_OUT, R_SPK = 220e-6, 8.0


def input_network_sos():
    # H(s) = s*C1*Rsh / (1 + s*(R6*C1 + Rsh*C2 + Rsh*C1) + s^2*R6*C1*Rsh*C2)
    b = [C1 * RSH, 0.0]
    a = [R6 * C1 * RSH * C2, R6 * C1 + RSH * C2 + RSH * C1, 1.0]
    z, p, k = signal.tf2zpk(b, a)
    zd, pd, kd = signal.bilinear_zpk(z, p, k, FS_HI)
    return signal.zpk2sos(zd, pd, kd)


SOS_IN = input_network_sos()
SOS_BW = signal.butter(1, 300e3, "lowpass", fs=FS_HI, output="sos")
SOS_OUTCAP = signal.butter(1, 1 / (2 * np.pi * R_SPK * C_OUT), "highpass", fs=FS_HI, output="sos")


def spk_sos():
    # Hochpass 2. Ordnung, fs = 520 Hz, Q = 1.0 (ANNAHME)
    w0 = 2 * np.pi * 520.0
    q = 1.0
    b, a = signal.bilinear([1, 0, 0], [1, w0 / q, w0 * w0], FS)
    hp = signal.tf2sos(b, a)
    lp = signal.butter(2, 6000, "lowpass", fs=FS, output="sos")
    return np.vstack([hp, lp])


SOS_SPK = spk_sos()


def soft_limit(x):
    k = KNEE * V_SWING
    ax = np.abs(x)
    y = np.where(ax <= k, ax, k + (V_SWING - k) * np.tanh((ax - k) / (V_SWING - k)))
    return np.sign(x) * y


def chain_rev23(pin_hi):
    """pin_hi: Pinspannung in V (0..3,3) mit FS_HI. Rueckgabe: Schalldruck-Proxy (44,1 kHz),
    Lautsprecherspannung (FS_HI-dezimiert auf 44,1 kHz) und Clipping-Anteil."""
    ain = signal.sosfilt(SOS_IN, pin_hi)
    v_lin = signal.sosfilt(SOS_BW, ain * GAIN)          # Wechselanteil um Vs/2
    v_amp = soft_limit(v_lin)
    clip = float(np.mean(np.abs(v_lin) > KNEE * V_SWING))
    v_spk = signal.sosfilt(SOS_OUTCAP, v_amp)          # 220 uF in 8 Ohm
    v_spk_lo = base.decimate(v_spk)
    return signal.sosfilt(SOS_SPK, v_spk_lo), v_spk_lo, clip, float(np.max(np.abs(v_lin)))


# ---------------------------------------------------------------------------
#  d) Vorgeschlagene Synthese (31,25 kHz, 8 bit) + PWM-DAC 62,5 kHz auf TIM1
# ---------------------------------------------------------------------------
SR = 31250
PWM_F = 62500.0
PWM_T = 1.0 / PWM_F
RNG = np.random.default_rng(23)


def t_axis(dur):
    return np.arange(int(round(dur * SR))) / SR


def env_exp(t, tau):
    return np.exp(-t / tau)


def kick(vel=100):
    t = t_axis(0.40)
    f = 50.0 + 100.0 * np.exp(-t / 0.035)          # Pitch-Envelope 150 -> 50 Hz
    ph = 2 * np.pi * np.cumsum(f) / SR
    return (vel / 127) * 0.95 * np.sin(ph) * env_exp(t, 0.16)


def snare(vel=100):
    t = t_axis(0.25)
    n = RNG.uniform(-1, 1, len(t))
    n = signal.sosfilt(signal.butter(1, 500, "highpass", fs=SR, output="sos"), n)
    tone = np.sin(2 * np.pi * 180 * t) * env_exp(t, 0.05)
    return (vel / 127) * (0.65 * n * env_exp(t, 0.06) + 0.5 * tone)


def hihat(vel=100):
    t = t_axis(0.10)
    n = RNG.uniform(-1, 1, len(t))
    n = signal.sosfilt(signal.butter(2, 7000, "highpass", fs=SR, output="sos"), n)
    return (vel / 127) * 0.8 * n * env_exp(t, 0.025)


def clap(vel=100):
    t = t_axis(0.25)
    n = RNG.uniform(-1, 1, len(t))
    n = signal.sosfilt(signal.butter(2, [900, 2500], "bandpass", fs=SR, output="sos"), n)
    e = np.zeros_like(t)
    for d in (0.0, 0.010, 0.020):
        m = t >= d
        e[m] += env_exp(t[m] - d, 0.004)
    m = t >= 0.030
    e[m] += 0.7 * env_exp(t[m] - 0.030, 0.07)
    return (vel / 127) * 1.6 * n * e


DRUMS = [kick, snare, hihat, clap]


def polyblep(t, dt):
    y = np.zeros_like(t)
    m1 = t < dt
    x = t[m1] / dt
    y[m1] = x + x - x * x - 1.0
    m2 = t > 1.0 - dt
    x = (t[m2] - 1.0) / dt
    y[m2] = x * x + x + x + 1.0
    return y


def osc(freq, n, wave):
    dt = freq / SR
    ph = np.mod(np.arange(n) * dt, 1.0)
    if wave == "saw":
        return 2.0 * ph - 1.0 - polyblep(ph, dt)
    return 1.0 - 4.0 * np.abs(ph - 0.5)            # Dreieck


def svf_lowpass(x, fc, q):
    """Simper/TPT State-Variable-Filter (Tiefpass mit Resonanz), fc darf ein Array sein."""
    fc = np.broadcast_to(np.asarray(fc, dtype=float), x.shape)
    y = np.zeros_like(x)
    ic1 = ic2 = 0.0
    k = 1.0 / q
    for i in range(len(x)):
        g = np.tan(np.pi * min(fc[i], 0.45 * SR) / SR)
        a1 = 1.0 / (1.0 + g * (g + k))
        a2 = g * a1
        a3 = g * a2
        v3 = x[i] - ic2
        v1 = a1 * ic1 + a2 * v3
        v2 = ic2 + a2 * ic1 + a3 * v3
        ic1 = 2 * v1 - ic1
        ic2 = 2 * v2 - ic2
        y[i] = v2
    return y


def cutoff_hz(c):        # Vorschlag: 0..127 -> 100 Hz..10 kHz exponentiell
    return 100.0 * 100.0 ** (c / 127.0)


def reso_q(r):           # Vorschlag: 0..127 -> Q 0,707..10
    return 0.707 + (r / 127.0) * 9.3


def adsr(n_gate, s):
    """Zeiten aus dem Code abgeleitet: attack*1500 us, decay*1000 us, release*1200 us."""
    a = max(int(s["attack"] * 1.5e-3 * SR), 1)
    d = max(int(s["decay"] * 1.0e-3 * SR), 1)
    r = max(int(s["release"] * 1.2e-3 * SR), 1)
    sus = s["sustain"] / 127.0
    e = np.concatenate([np.linspace(0, 1, a, endpoint=False),
                        np.linspace(1, sus, d, endpoint=False)])
    if n_gate > len(e):
        e = np.concatenate([e, np.full(n_gate - len(e), sus)])
    e = e[:n_gate]
    last = e[-1] if len(e) else 0.0
    return np.concatenate([e, np.linspace(last, 0, r)])


def synth_note(freq, gate_s, s, wave, cutoff=None):
    env = adsr(int(gate_s * SR), s)
    x = osc(freq, len(env), wave)
    fc = cutoff_hz(s["filter_cutoff"]) if cutoff is None else cutoff
    if np.ndim(fc):
        fc = np.resize(fc, len(x))
    y = svf_lowpass(x, fc, reso_q(s["filter_resonance"]))
    return (s["volume"] / 127.0) * 0.8 * y * env


def place(buf, x, t0):
    i = int(round(t0 * SR))
    j = min(i + len(x), len(buf))
    buf[i:j] += x[: j - i]


def to_u8(x):
    return np.clip(np.round(128 + 127 * np.clip(x, -1, 1)), 0, 255).astype(np.int64)


def pwm_dac_pin(samples_u8, dur):
    """Exakte Flaechen-Mittelung des 62,5-kHz-PWM-Signals je FS_HI-Sample."""
    n_per = int(np.ceil(dur / PWM_T)) + 2
    s_idx = np.minimum(np.arange(n_per) // 2, len(samples_u8) - 1)   # 2 Perioden je Sample
    duty = (samples_u8[s_idx] * 4) / 1024.0                         # compare = s*4, ARR = 1023
    cum = np.concatenate([[0.0], np.cumsum(duty * PWM_T)])

    def high_time(t):
        j = np.floor(t / PWM_T).astype(np.int64)
        p = t - j * PWM_T
        return cum[j] + np.minimum(p, duty[j] * PWM_T)

    n = int(np.ceil(dur * FS_HI))
    edges = np.arange(n + 1) / FS_HI
    h = high_time(edges)
    return np.diff(h) * FS_HI * VDD_IO


def d_single(track, dur=0.40):
    buf = np.zeros(int(dur * SR))
    place(buf, DRUMS[track](100), 0.05)
    return buf, dur


def d_note(wave="saw"):
    s = base.synth_default()
    dur = 0.85
    buf = np.zeros(int(dur * SR))
    place(buf, synth_note(base.NOTE_FREQS[1][0], 0.60, s, wave), 0.05)
    return buf, dur


def d_melody():
    s = base.synth_default()
    spacing, gate = 0.30, 0.22
    dur = 0.05 + spacing * len(base.MELODY) + 0.25
    buf = np.zeros(int(dur * SR))
    for i, n in enumerate(base.MELODY):
        c = 40 + (110 - 40) * i / (len(base.MELODY) - 1)          # Cutoff-Fahrt 40 -> 110
        place(buf, synth_note(base.NOTE_FREQS[1][n], gate, s, "saw", cutoff_hz(c)), 0.05 + i * spacing)
    return buf, dur


def d_pattern():
    steps, vel = base.default_pattern()
    period = (60000 // 120 // 4) / 1000.0
    dur = 0.05 + 32 * period + 0.3
    buf = np.zeros(int(dur * SR))
    for k in range(32):
        st = k % 16
        for tr in range(4):
            if steps[tr][st]:
                place(buf, 0.55 * DRUMS[tr](vel[tr][st]), 0.05 + k * period)
    return buf, dur


# ---------------------------------------------------------------------------
#  Hauptprogramm
# ---------------------------------------------------------------------------

def main():
    jobs_c = {}
    for tr in range(4):
        jobs_c[f"drum_{base.DRUM_NAMES[tr]}"] = base.scenario_single_drum(tr)
    jobs_c["synth_note_C4"] = base.scenario_single_note()
    jobs_c["synth_melodie"] = base.scenario_melody()
    jobs_c["demo_pattern_120bpm"] = base.scenario_pattern()

    jobs_d = {f"drum_{base.DRUM_NAMES[tr]}": d_single(tr) for tr in range(4)}
    jobs_d["synth_note_C4"] = d_note("saw")
    jobs_d["synth_note_C4_dreieck"] = d_note("tri")
    jobs_d["synth_melodie"] = d_melody()
    jobs_d["demo_pattern_120bpm"] = d_pattern()

    res = {}
    stats = []
    for key, (spk, dur) in jobs_c.items():
        y, vs, clip, vmax = chain_rev23(spk.render_pin(dur))
        res[("c", key)] = y
        stats.append(("c", key, clip, vmax, float(np.max(np.abs(vs)))))
    for key, (buf, dur) in jobs_d.items():
        u8 = to_u8(buf)
        pin = pwm_dac_pin(u8, dur)
        y, vs, clip, vmax = chain_rev23(pin)
        res[("d", key)] = y
        stats.append(("d", key, clip, vmax, float(np.max(np.abs(vs)))))

    # gemeinsame Normierung fuer c und d (gleiche Kette -> Pegel direkt vergleichbar)
    peak = max(np.max(np.abs(v)) for v in res.values()) * 1.12
    suffix = {"c": "_c_rev23_lm386_codeheute.wav", "d": "_d_rev23_lm386_mit_synthese.wav"}
    files = []
    for (var, key), y in res.items():
        fn = key + suffix[var]
        base.write_wav(fn, y, peak)
        files.append(fn)

    print(f"{'Var':3s} {'Szenario':24s} {'Clip(>Knie)%':>12s} {'Vpk LM386 lin':>14s} {'Vpk Lautspr.':>13s}")
    for var, key, clip, vmax, vs in stats:
        print(f"{var:3s} {key:24s} {clip*100:12.2f} {vmax:14.2f} {vs:13.2f}")

    # Restträger am Ausgang (d, Stille-Sample 128 -> 50 % Duty)
    pin = pwm_dac_pin(np.full(int(0.05 * SR), 128), 0.05)
    ain = signal.sosfilt(SOS_IN, pin)
    v = signal.sosfilt(SOS_BW, ain * GAIN)[int(0.03 * FS_HI):]
    print(f"Restträger 62,5 kHz am LM386-Ausgang (Ruhe, 50 % Duty): {np.ptp(v)*1000:.0f} mVss")

    base.spectrogram_png("spektrogramm_demo_pattern_c_rev23_lm386_codeheute.png",
                         res[("c", "demo_pattern_120bpm")] / peak,
                         "Demo-Pattern 120 BPM – c) Code heute, Signal auf PA7 -> Rev 2.3 LM386 -> Visaton K 40 (Modell)")
    base.spectrogram_png("spektrogramm_demo_pattern_d_rev23_lm386_mit_synthese.png",
                         res[("d", "demo_pattern_120bpm")] / peak,
                         "Demo-Pattern 120 BPM – d) VORSCHLAG Sample-Synthese 31,25 kHz/8 bit, PWM-DAC 62,5 kHz -> LM386")
    base.spectrogram_png("spektrogramm_synth_melodie_c_rev23_lm386_codeheute.png",
                         res[("c", "synth_melodie")] / peak,
                         "Synth-Melodie – c) Code heute über Rev 2.3 / LM386 (Modell)")
    base.spectrogram_png("spektrogramm_synth_melodie_d_rev23_lm386_mit_synthese.png",
                         res[("d", "synth_melodie")] / peak,
                         "Synth-Melodie – d) VORSCHLAG Säge + Resonanz-Tiefpass (Cutoff-Fahrt) über LM386")

    # Pegel-Kennwerte
    for (var, key), y in res.items():
        x = y / peak
        w = int(0.02 * FS)
        r = np.sqrt(np.convolve(x ** 2, np.ones(w) / w, "same")).max()
        fr, p = signal.welch(x, FS, nperseg=4096)
        print(f"{var} {key:24s} maxRMS20ms {20*np.log10(r+1e-12):6.1f} dBFS  Schwerpunkt {(fr*p).sum()/p.sum():6.0f} Hz")
    print("Dateien:", *files, sep="\n  ")


if __name__ == "__main__":
    sys.exit(main())
