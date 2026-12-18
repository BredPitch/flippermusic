#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Klang-Emulation der Flipper-Zero-App "Music Studio" (flipper_music_app/src).

Bildet die Klangerzeugung aus drum_machine.c / synthesizer.c 1:1 nach (gleiche
Frequenzen, Lautstaerken, furi_delay_us-Zeiten, Schleifen) und simuliert, was
der Timer TIM16 der Flipper-Firmware daraus am Pin macht.

Firmware-Modell von furi_hal_speaker (geprueft an targets/f7/furi_hal/furi_hal_speaker.c,
Mirror: code.popov.link/mirrors/unleashed-firmware/.../furi_hal_speaker.c):
  * TIM16 CH1, PWM1-Modus, Prescaler 500 -> Zaehltakt 64 MHz/500 = 128 kHz
  * autoreload = (SystemCoreClock / 500 / frequency) - 1, begrenzt auf 2..65535 (uint32-Abschneiden)
  * compare    = clamp(volume,0,1)^3 * autoreload / 2   (Minimum 1)  -> max. 50 % Tastgrad
  * furi_hal_speaker_start() ruft jedes Mal LL_TIM_Init() auf; LL_TIM_Init erzeugt am Ende
    ein Update-Event (UG), das den Zaehler auf 0 setzt -> jeder start()-Aufruf startet die
    Periode neu (Phasen-Reset).
  * furi_hal_speaker_set_volume() schreibt nur CCR (kein Reset).
  * volume <= 0 in start() -> stop().
ANNAHMEN (im Bericht gekennzeichnet):
  * Laufzeit der HAL-Aufrufe selbst = 0 (nur furi_delay_us zaehlt), Timer-Tick der App = 1 ms.
  * Pin nach stop() = 0 V.
  * Kette a): Coin-Buzzer des Flipper (Spezifikation 100-2500 Hz, docs.flipper.net) grob als
    Hochpass 2. Ordnung 800 Hz + Resonanzueberhoehung +8 dB bei 2 kHz + Tiefpass 2. Ordnung 4 kHz.
  * Kette b): Pin 0/3,3 V -> 470 nF in Ri = 20 kOhm (Annahme; Datenblatt nennt nur Grenzen
    15k/18k..85k, User-Guide-Referenzdesign 20k) -> Verstaerkung 24 dB (Datenblatt, x15,85)
    -> hartes Clipping bei +-5 V (BTL an 5-V-Versorgung) -> 40-mm-8-Ohm-Lautsprecher als
    Hochpass 2. Ordnung 150 Hz + Tiefpass 2. Ordnung 8 kHz (Annahme).
"""
import json
import os
import sys

import numpy as np
from scipy import signal
from scipy.io import wavfile

OUT = os.path.dirname(os.path.abspath(__file__))
FS = 44100
OS = 32                      # Ueberabtastung fuer die Pin-Simulation
FS_HI = FS * OS              # 1,4112 MHz
TIM_CLK = 64_000_000 // 500  # 128 kHz Zaehltakt TIM16
VDD_IO = 3.3

# ---------------------------------------------------------------------------
#  Modell furi_hal_speaker (TIM16)
# ---------------------------------------------------------------------------


def calc_arr(freq):
    arr = TIM_CLK / float(freq) - 1.0
    arr = int(arr)                     # Zuweisung float -> uint32_t schneidet ab
    return min(max(arr, 2), 0xFFFF)


def calc_ccr(volume, arr):
    v = min(max(volume, 0.0), 1.0)
    v = v * v * v
    c = int(v * arr / 2)
    return 1 if c == 0 else c


class SpeakerSim:
    """Zeichnet die Timer-Zustaende als Segmente auf (t_reset, t_start, t_end, arr, ccr)."""

    def __init__(self):
        self.t = 0.0
        self.segs = []
        self.cur = None   # [t_reset, t_start, arr, ccr]
        self.owned = False
        self.log = []

    # -- HAL-API ---------------------------------------------------------
    def acquire(self, timeout_ms=0):
        if self.owned:
            # FuriMutex Normal, nicht rekursiv: zweites acquire laeuft in den Timeout
            self.t += timeout_ms / 1000.0
            return False
        self.owned = True
        return True

    def release(self):
        self.owned = False

    def _close(self):
        if self.cur is not None:
            t_reset, t_start, arr, ccr = self.cur
            if self.t > t_start:
                self.segs.append((t_reset, t_start, self.t, arr, ccr))
            self.cur = None

    def start(self, freq, volume):
        if volume <= 0:
            self.stop()
            return
        arr = calc_arr(freq)
        ccr = calc_ccr(volume, arr)
        self._close()
        self.cur = [self.t, self.t, arr, ccr]   # LL_TIM_Init -> UG -> Zaehler = 0
        self.log.append(("start", round(self.t * 1e3, 3), freq, round(volume, 4), arr, ccr))

    def set_volume(self, volume):
        if volume <= 0:
            self.stop()
            return
        if self.cur is None:
            return
        t_reset, _, arr, _ = self.cur
        ccr = calc_ccr(volume, arr)
        self._close()
        self.cur = [t_reset, self.t, arr, ccr]  # nur CCR, kein Reset

    def stop(self):
        self._close()

    def delay_us(self, us):
        self.t += us * 1e-6

    def wait_until(self, t):
        if t > self.t:
            self.t = t

    def finish(self, t_end):
        self.wait_until(t_end)
        self._close()
        return self.t

    # -- Pin-Signal ------------------------------------------------------
    def render_pin(self, duration):
        n = int(np.ceil(duration * FS_HI))
        pin = np.zeros(n, dtype=np.float64)
        for t_reset, t0, t1, arr, ccr in self.segs:
            a = int(np.ceil(t0 * FS_HI))
            b = min(int(np.ceil(t1 * FS_HI)), n)
            if b <= a:
                continue
            idx = np.arange(a, b)
            ticks = np.floor((idx / FS_HI - t_reset) * TIM_CLK + 1e-9).astype(np.int64)
            cnt = np.mod(ticks, arr + 1)
            pin[a:b] = (cnt < ccr).astype(np.float64)    # PWM1, aufwaerts: high solange CNT < CCR
        return pin * VDD_IO


# ---------------------------------------------------------------------------
#  Portierung drum_machine.c (drum_play_sound, Zeilen 77-129)
# ---------------------------------------------------------------------------
DRUM_KICK, DRUM_SNARE, DRUM_HIHAT, DRUM_CLAP = range(4)
DRUM_NAMES = ["kick", "snare", "hihat", "clap"]


def drum_play_sound(spk, track, velocity):
    vol = float(velocity) / 127.0
    if track == DRUM_KICK:
        if spk.acquire(50):
            freq = 150
            while freq > 40:                       # for(freq=150; freq>40; freq-=10)
                spk.set_volume(vol)
                spk.start(freq, vol)
                spk.delay_us(500)
                freq -= 10
            spk.stop()
            spk.release()
    elif track == DRUM_SNARE:
        if spk.acquire(50):
            for i in range(20):
                freq = 400 + (i * 37) % 600
                spk.start(freq, vol * 0.7)
                spk.delay_us(400)
            spk.stop()
            spk.release()
    elif track == DRUM_HIHAT:
        if spk.acquire(50):
            spk.start(8000, vol * 0.4)
            spk.delay_us(8000)
            spk.stop()
            spk.release()
    elif track == DRUM_CLAP:
        if spk.acquire(50):
            for _ in range(3):
                spk.start(1200, vol * 0.6)
                spk.delay_us(1500)
                spk.stop()
                spk.delay_us(800)
            spk.release()


def default_pattern():
    """drum_machine_init(), Zeilen 18-41 (identisch zum geforderten Demo-Pattern)."""
    steps = [[False] * 16 for _ in range(4)]
    for s in (0, 4, 8, 12):
        steps[DRUM_KICK][s] = True
    for s in (4, 12):
        steps[DRUM_SNARE][s] = True
    for s in range(0, 16, 2):
        steps[DRUM_HIHAT][s] = True
    vel = [[100] * 16 for _ in range(4)]
    return steps, vel


def render_pattern(spk, bpm=120, bars=2, swing=0, t0=0.05):
    steps, vel = default_pattern()
    period = (60000 // bpm // 4) / 1000.0            # Zeile 308: 60000/bpm/4 ms
    for k in range(16 * bars):
        step = k % 16
        spk.wait_until(t0 + k * period)              # Timer-Callback feuert
        if swing > 0 and step % 2 == 1:              # Zeilen 140-143
            spk.delay_us(swing * 200)
        for track in range(4):
            if steps[track][step]:
                drum_play_sound(spk, track, vel[track][step])
    return t0 + 16 * bars * period


# ---------------------------------------------------------------------------
#  Portierung synthesizer.c (synth_play_note / synth_stop_note, Zeilen 63-144)
# ---------------------------------------------------------------------------
NOTE_FREQS = [
    [131, 139, 147, 156, 165, 175, 185, 196, 208, 220, 233, 247],
    [262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494],
    [523, 554, 587, 622, 659, 698, 740, 784, 831, 880, 932, 988],
    [1047, 1109, 1175, 1245, 1319, 1397, 1480, 1568, 1661, 1760, 1865, 1976],
]


def synth_default():
    return dict(wave_type=1, octave=1, note=0, attack=10, decay=30, sustain=80, release=40,
                filter_cutoff=100, filter_resonance=20, lfo_rate=0, lfo_depth=0,
                volume=100, note_active=False)


def u16(x):
    return int(x) & 0xFFFF


def synth_play_note(spk, s):
    if s["note"] >= 12 or s["octave"] >= 4:
        return
    freq = NOTE_FREQS[s["octave"]][s["note"]]
    cutoff_factor = s["filter_cutoff"] / 127.0
    resonance_boost = 1.0 + (s["filter_resonance"] / 127.0) * 0.5
    base_vol = (s["volume"] / 127.0) * cutoff_factor
    # wave_type wird im Original nirgends verwendet
    if spk.acquire(100):
        attack_us = s["attack"] * 1500
        step = base_vol / 20.0
        for i in range(20):
            spk.start(freq, step * (i + 1))
            spk.delay_us(attack_us // 20)
        decay_us = s["decay"] * 1000
        sustain_vol = base_vol * (s["sustain"] / 127.0)
        decay_step = (base_vol - sustain_vol) / 20.0
        for i in range(20):
            spk.start(freq, base_vol - decay_step * i)
            spk.delay_us(decay_us // 20)
        spk.start(freq, sustain_vol * resonance_boost)
        s["note_active"] = True
        if s["lfo_depth"] > 0 and s["lfo_rate"] > 0:
            lfo_hz = s["lfo_rate"] / 10.0 + 0.5
            lfo_amp = s["lfo_depth"] * 2.0
            period = int(1000000.0 / lfo_hz)
            spk.start(u16(freq + u16(lfo_amp)), sustain_vol)
            spk.delay_us(period // 2)
            spk.start(u16(freq - u16(lfo_amp)), sustain_vol)   # uint16-Unterlauf moeglich
            spk.delay_us(period // 2)


def synth_stop_note(spk, s):
    if not s["note_active"]:
        return
    freq = NOTE_FREQS[s["octave"]][s["note"]]
    sustain_vol = (s["volume"] / 127.0) * (s["filter_cutoff"] / 127.0) * (s["sustain"] / 127.0)
    release_us = s["release"] * 1200
    step = sustain_vol / 15.0
    for i in range(15):
        vol = max(sustain_vol - step * i, 0.0)
        spk.start(freq, vol)
        spk.delay_us(release_us // 15)
    spk.stop()
    spk.release()
    s["note_active"] = False


def ok_press(spk, s, t_release):
    """Kurzer OK-Druck: Input-Reihenfolge Press -> Release -> Short (input.h).
    Release ruft synth_stop_note (Zeile 381), Short ruft synth_play_note (Zeile 376)."""
    spk.wait_until(t_release)
    synth_stop_note(spk, s)
    synth_play_note(spk, s)


def render_melody(spk, notes, octave=1, spacing=0.30, t0=0.05, hold_last=0.30):
    s = synth_default()
    s["octave"] = octave
    t = t0
    for n in notes:
        s["note"] = n          # Notenwechsel per Links/Rechts aendert den Klang erst beim naechsten OK
        ok_press(spk, s, t)
        t += spacing
    spk.wait_until(t - spacing + hold_last)
    synth_stop_note(spk, s)    # Back -> music_studio_back_event_callback -> synth_stop_note
    return spk.t


# ---------------------------------------------------------------------------
#  Analoge Ketten
# ---------------------------------------------------------------------------

def decimate(x_hi):
    return signal.resample_poly(x_hi, 1, OS)


def peaking_sos(f0, gain_db, q, fs):
    a = 10 ** (gain_db / 40.0)
    w0 = 2 * np.pi * f0 / fs
    alpha = np.sin(w0) / (2 * q)
    b = np.array([1 + alpha * a, -2 * np.cos(w0), 1 - alpha * a])
    aa = np.array([1 + alpha / a, -2 * np.cos(w0), 1 - alpha / a])
    return np.hstack([b / aa[0], aa / aa[0]])[None, :]


SOS_BUZZER = np.vstack([
    signal.butter(2, 800, "highpass", fs=FS, output="sos"),
    peaking_sos(2000, 8.0, 1.5, FS),
    signal.butter(2, 4000, "lowpass", fs=FS, output="sos"),
])
SOS_SPEAKER = np.vstack([
    signal.butter(2, 150, "highpass", fs=FS, output="sos"),
    signal.butter(2, 8000, "lowpass", fs=FS, output="sos"),
])
R_IN = 20e3
C_IN = 470e-9
GAIN = 10 ** (24 / 20.0)
V_CLIP = 5.0


def chain_a(pin_hi):
    """Coin-Buzzer direkt am TIM16-Pin (PB8)."""
    x = decimate(pin_hi)
    return signal.sosfilt(SOS_BUZZER, x)


def chain_b(pin_hi):
    """Pin -> 470 nF / Ri -> PAM8403 24 dB -> Clipping +-5 V -> Lautsprecher."""
    rc = R_IN * C_IN
    dt = 1.0 / FS_HI
    a = rc / (rc + dt)
    hp = signal.lfilter([a, -a], [1.0, -a], pin_hi)   # 1. Ordnung, fc = 1/(2*pi*Ri*Ci)
    v_out = np.clip(hp * GAIN, -V_CLIP, V_CLIP)        # Differenzspannung am Lautsprecher
    clip_ratio = float(np.mean(np.abs(hp * GAIN) > V_CLIP))
    y = decimate(v_out)
    return signal.sosfilt(SOS_SPEAKER, y), clip_ratio


# ---------------------------------------------------------------------------
#  Szenarien
# ---------------------------------------------------------------------------

def scenario_single_drum(track):
    spk = SpeakerSim()
    spk.wait_until(0.05)
    drum_play_sound(spk, track, 100)
    dur = spk.finish(0.40)
    return spk, dur


def scenario_single_note():
    spk = SpeakerSim()
    s = synth_default()
    ok_press(spk, s, 0.05)
    spk.wait_until(0.65)        # Note klingt bis zum naechsten Ereignis weiter
    synth_stop_note(spk, s)
    dur = spk.finish(spk.t + 0.15)
    return spk, dur


MELODY = [0, 2, 4, 5, 7, 9, 7, 4, 0]    # C D E F G A G E C (Oktave 1 = C4..)


def scenario_melody():
    spk = SpeakerSim()
    render_melody(spk, MELODY, octave=1, spacing=0.30)
    dur = spk.finish(spk.t + 0.2)
    return spk, dur


def scenario_pattern():
    spk = SpeakerSim()
    t_end = render_pattern(spk, bpm=120, bars=2)
    dur = spk.finish(t_end + 0.1)
    return spk, dur


# ---------------------------------------------------------------------------
#  Ausgabe
# ---------------------------------------------------------------------------

def write_wav(name, y, scale):
    y = np.clip(y / scale, -1.0, 1.0)
    wavfile.write(os.path.join(OUT, name), FS, (y * 32767).astype(np.int16))


def spectrogram_png(name, y, title):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib.colors import LinearSegmentedColormap

    cmap = LinearSegmentedColormap.from_list(
        "seq_blue", ["#ffffff", "#cde2fb", "#86b6ef", "#3987e5", "#1c5cab", "#0d366b"])
    f, t, sxx = signal.spectrogram(y, FS, window="hann", nperseg=2048, noverlap=2048 - 256,
                                   scaling="spectrum")
    db = 10 * np.log10(sxx + 1e-12)
    db -= db.max()
    fig, ax = plt.subplots(figsize=(10, 4.2), dpi=120)
    m = ax.pcolormesh(t, f, db, shading="auto", cmap=cmap, vmin=-80, vmax=0, rasterized=True)
    ax.set_yscale("log")
    ax.set_ylim(50, 20000)
    ax.set_xlabel("Zeit (s)")
    ax.set_ylabel("Frequenz (Hz)")
    ax.set_title(title, fontsize=11, loc="left")
    for s in ("top", "right"):
        ax.spines[s].set_visible(False)
    cb = fig.colorbar(m, ax=ax, pad=0.01)
    cb.set_label("Pegel relativ zum Maximum (dB)")
    cb.outline.set_visible(False)
    fig.tight_layout()
    fig.savefig(os.path.join(OUT, name))
    plt.close(fig)


def pin_detail_png(name, singles):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    fig, axes = plt.subplots(len(singles), 1, figsize=(10, 7), dpi=120, sharex=True)
    for ax, (label, spk) in zip(axes, singles):
        pin = spk.render_pin(0.08)
        t_ms = (np.arange(len(pin)) / FS_HI - 0.05) * 1e3
        sel = (t_ms >= -1) & (t_ms <= 25)
        ax.plot(t_ms[sel], pin[sel], color="#2a78d6", linewidth=1.2)
        ax.set_ylim(-0.3, 3.6)
        ax.set_yticks([0, 3.3])
        ax.set_ylabel("V")
        ax.set_title(label, fontsize=10, loc="left")
        for s in ("top", "right"):
            ax.spines[s].set_visible(False)
        ax.grid(axis="x", color="#e6e6e3", linewidth=0.6)
    axes[-1].set_xlabel("Zeit ab Trigger (ms)")
    fig.suptitle("Pin-Signal TIM16 (wie der Code es erzeugt)", x=0.01, ha="left", fontsize=11)
    fig.tight_layout()
    fig.savefig(os.path.join(OUT, name))
    plt.close(fig)


def main():
    scenarios = {}
    for tr in range(4):
        scenarios[f"drum_{DRUM_NAMES[tr]}"] = scenario_single_drum(tr)
    scenarios["synth_note_C4"] = scenario_single_note()
    scenarios["synth_melodie"] = scenario_melody()
    scenarios["demo_pattern_120bpm"] = scenario_pattern()

    res_a, res_b, info = {}, {}, {}
    for key, (spk, dur) in scenarios.items():
        pin = spk.render_pin(dur)
        res_a[key] = chain_a(pin)
        res_b[key], clip = chain_b(pin)
        info[key] = dict(dauer_s=round(dur, 3), clip_anteil_b=round(clip, 4),
                         start_aufrufe=len(spk.log), erste_aufrufe=spk.log[:6],
                         letzte_aufrufe=spk.log[-3:])
        print(f"{key:22s} dur={dur:.3f}s  start()-Aufrufe={len(spk.log):4d}  Clipping b={clip*100:.1f}%")

    # gemeinsame Normierung je Kette (Pegel innerhalb einer Kette vergleichbar)
    peak_a = max(np.max(np.abs(v)) for v in res_a.values()) * 1.12
    peak_b = max(np.max(np.abs(v)) for v in res_b.values()) * 1.12
    files = []
    for key in scenarios:
        fa = f"{key}_a_code_buzzer.wav"
        fb = f"{key}_b_extern_pam8403.wav"
        write_wav(fa, res_a[key], peak_a)
        write_wav(fb, res_b[key], peak_b)
        files += [fa, fb]

    spectrogram_png("spektrogramm_demo_pattern_a_code_buzzer.png", res_a["demo_pattern_120bpm"] / peak_a,
                    "Demo-Pattern 120 BPM – a) wie der Code es tut (TIM16 -> Coin-Buzzer, Modell)")
    spectrogram_png("spektrogramm_demo_pattern_b_extern_pam8403.png", res_b["demo_pattern_120bpm"] / peak_b,
                    "Demo-Pattern 120 BPM – b) gleiches PWM-Signal über 470 nF -> PAM8403 -> 40-mm-Lautsprecher")
    spectrogram_png("spektrogramm_synth_melodie_a_code_buzzer.png", res_a["synth_melodie"] / peak_a,
                    "Synth-Melodie C D E F G A G E C – a) Coin-Buzzer (Modell)")
    spectrogram_png("spektrogramm_synth_melodie_b_extern_pam8403.png", res_b["synth_melodie"] / peak_b,
                    "Synth-Melodie C D E F G A G E C – b) PAM8403 + Lautsprecher (Modell)")
    pin_detail_png("pin_signal_drums.png", [
        ("Kick: 11 x start(150..50 Hz) alle 500 µs – Zähler-Reset vor erstem Umschalten = 5,5-ms-Rechteckpuls",
         scenarios["drum_kick"][0]),
        ("Snare: 20 x start(400..~1000 Hz) alle 400 µs – Pulsfolge mit 2,5 kHz",
         scenarios["drum_snare"][0]),
        ("HiHat: 8 kHz, compare = 1 von 16 Takten (6,25 %), 8 ms", scenarios["drum_hihat"][0]),
        ("Clap: 3 x (1,5 ms 1207,5 Hz mit 4,7 % Tastgrad + 0,8 ms Pause)", scenarios["drum_clap"][0]),
    ])

    # Timer-Tabellen fuer den Bericht
    table = {}
    for f in [50, 150, 262, 400, 523, 1047, 1200, 1976, 8000]:
        arr = calc_arr(f)
        table[f] = dict(arr=arr, f_ist=round(TIM_CLK / (arr + 1), 2))
    vols = {}
    for v in [1.0, 100 / 127, 0.7 * 100 / 127, 0.6 * 100 / 127, 0.4 * 100 / 127, 0.62, 0.452, 0.39]:
        vols[round(v, 3)] = dict(tastgrad_prozent=round(min(max(v, 0), 1) ** 3 * 50, 2))
    with open(os.path.join(OUT, "emulation_info.json"), "w", encoding="utf-8") as fh:
        json.dump(dict(szenarien=info, frequenz_quantisierung=table, volume_zu_tastgrad=vols,
                       dateien=files), fh, indent=1, ensure_ascii=False)
    print("Dateien:", *files, sep="\n  ")


if __name__ == "__main__":
    sys.exit(main())
