/* LFO und Stummschaltung (App 2.8): misst am PC, ob beides wirkt und im Takt liegt. */
#include <math.h>
#include "../../flipper_music_app_v2_1/audio_engine.c"
#include "midi_stub.h"
#include <stdio.h>

static int fails;
static void check(const char* what, bool ok, double v) {
    printf("%-58s %10.3f  %s\n", what, v, ok ? "ok" : "FEHLER");
    if(!ok) fails++;
}

#define SECS 8
#define N    (SECS * 15625 / 64 * 64)
static float buf[N];
static uint8_t phase[N / 64];
static int8_t stp[N / 64];
static uint32_t pos_in[N / 64];

static void base(MsParams* p, MsPattern* pat) {
    memset(p, 0, sizeof *p);
    memset(pat, 0, 2 * sizeof *pat);
    for(int k = 0; k < 4; k++) p->ddecay[k] = 64;
    p->filter = 127; p->resonance = 10; p->sustain = 127; p->decay = 60; p->release = 20;
    p->volume = 80; p->bpm = 120; p->wave = MsWaveSine; p->lfo_sync = true; p->lfo_rate = 72;
    for(int b = 0; b < 2; b++)
        for(int s = 0; s < MS_STEPS; s++) pat[b].notes[s] = pat[b].chaos_notes[s] = MS_NO_NOTE;
}
static void run(MsParams* p, MsPattern* pat, int note, bool play) {
    tq_r = tq_w = 0;
    MsEngine* e = ms_engine_alloc(p, pat);
    e->noise = 4711;
    if(play) ms_engine_send(e, MsEvPlay, 0, 0);
    if(note) ms_engine_send(e, MsEvNoteOn, (uint8_t)note, 0);
    for(int b = 0; b < N / 64; b++) {
        uint8_t o[64];
        e->blk_pos = (uint32_t)b * 64;
        handle_events(e);
        const uint32_t cd = e->countdown;
        render_block(e, o, 64);
        phase[b] = p->lfo_ph;
        stp[b] = e->step;
        pos_in[b] = cd;
        for(int i = 0; i < 64; i++) buf[b * 64 + i] = ((float)o[i] - 128.0f) / 127.0f;
    }
    free(e);
}
static double rms(int a, int n) {
    double s = 0;
    for(int i = a; i < a + n; i++) s += buf[i] * buf[i];
    return sqrt(s / n);
}
static double hz(int a, int n) { /* Nulldurchgaenge aufwaerts, interpoliert */
    double first = -1, last = -1; int c = 0;
    for(int i = a + 1; i < a + n; i++)
        if(buf[i - 1] < 0 && buf[i] >= 0) {
            const double t = i - buf[i] / (buf[i] - buf[i - 1]);
            if(first < 0) first = t; else c++;
            last = t;
        }
    return c ? c * 15625.0 / (last - first) : 0;
}

int main(void) {
    static MsParams p; static MsPattern pat[2];
    /* Volume, frei laufend, Rechteck: laut/leise im Wechsel */
    base(&p, pat); p.lfo_dest = MsLfoVolume; p.lfo_wave = MsLfoSquare; p.lfo_depth = 127; p.lfo_sync = false; p.lfo_rate = 60;
    run(&p, pat, 57, false);
    double lo = 9, hi = 0; int sw = 0; bool was = false;
    for(int i = 8000; i + 256 < N; i += 256) {
        const double r = rms(i, 256); if(r < lo) lo = r; if(r > hi) hi = r;
        if(i > 8000 && (r > 0.1) != was) sw++;
        was = r > 0.1;
    }
    check("Volume/Square Tiefe 127: leiseste Stelle", lo < 0.01, lo);
    check("Volume/Square Tiefe 127: lauteste Stelle", hi > 0.15, hi);
    const double f = sw / 2.0 / ((N - 8000) / 15625.0);
    check("Volume frei: gemessene Rate / ms_lfo_hz", fabs(f / ms_lfo_hz(60) - 1) < 0.12, f / ms_lfo_hz(60));
    /* Pitch: Sinus 440 Hz, Tiefe 127 = +-1 Oktave */
    base(&p, pat); p.lfo_dest = MsLfoPitch; p.lfo_wave = MsLfoSquare; p.lfo_depth = 127; p.lfo_sync = false; p.lfo_rate = 0; /* 0,1 Hz: 5 s hoch, dann tief */
    run(&p, pat, 69, false);
    check("Pitch oben (soll 880 Hz)", fabs(hz(15625, 15625) - 880) < 3, hz(15625, 15625));
    check("Pitch unten (soll 220 Hz)", fabs(hz(6 * 15625, 15625) - 220) < 2, hz(6 * 15625, 15625));
    p.lfo_depth = 32; run(&p, pat, 69, false);
    check("Pitch Tiefe 32: feines Vibrato (< 1 Halbton)", hz(15625, 15625) > 445 && hz(15625, 15625) < 466, hz(15625, 15625));
    /* Hoechste MIDI-Note mit Pitch: darf nicht aus der Sinustabelle laufen */
    p.lfo_depth = 127;
    for(int w = 0; w < MsWaveCount; w++) { p.wave = (uint8_t)w; run(&p, pat, 127, false); }
    check("Note 127 + Pitch + alle Wellen: kein Absturz", true, 0);
    /* Filter: Saegezahn, Hoehenanteil (Betrag der Differenzen) schwankt. Gerechnet ca. 5,3:
     * offen = 4 A je Periode, bei 60 Hz Grenzfrequenz bleibt vom 110-Hz-Saegezahn nur der gedaempfte Grundton */
    for(int d = 0; d <= 127; d += 127) {
        base(&p, pat); p.wave = MsWaveSaw; p.filter = 64; p.lfo_dest = MsLfoFilter; p.lfo_wave = MsLfoSine; p.lfo_depth = (uint8_t)d; p.lfo_sync = false; p.lfo_rate = 64;
        run(&p, pat, 45, false);
        double a = 9, z = 0;
        for(int i = 16000; i + 512 < N; i += 512) {
            double q = 0; for(int k = 1; k < 512; k++) q += fabs(buf[i + k] - buf[i + k - 1]);
            q /= 512; if(q < a) a = q; if(q > z) z = q;
        }
        check(d ? "Filter Tiefe 127: Hoehen max/min" : "Filter Tiefe 0: Hoehen max/min", d ? z / a > 4 : z / a < 1.4, z / a);
    }
    /* Takt: Phase muss zur Sequencer-Position passen, auch mit Swing */
    static const double per[MS_LFO_RATES] = {64, 32, 16, 8, 4, 2, 4.0 / 3, 1};
    for(int k = 0; k < MS_LFO_RATES; k++) {
        base(&p, pat); p.lfo_depth = 60; p.lfo_rate = (uint8_t)(k * 16 + 8); p.swing = 100; p.bpm = 173;
        run(&p, pat, 0, true);
        const uint32_t sl = step_samples(173), sg = sl * 100 / 381;
        double worst = 0; int abs_step = 0; int8_t last = 0;
        for(int b = 2; b < N / 64; b++) { /* Block b beginnt im Schritt stp[b-1], Rest pos_in[b] */
            if(stp[b - 1] != last) { abs_step++; last = stp[b - 1]; }
            const double len = abs_step % 2 ? sl - sg : sl + sg;
            double ph = (abs_step + 1 - pos_in[b] / len) / per[k];
            ph -= floor(ph);
            double er = fabs(ph - phase[b] / 255.0); if(er > 0.5) er = 1 - er;
            if(er > worst) worst = er;
        }
        char t[64]; snprintf(t, sizeof t, "Takt, Periode %.2f Schritte: groesster Phasenfehler", per[k]);
        check(t, worst < 0.006, worst);
    }
    /* Mute: gleiche Ausgabe wie ein Pattern ohne diese Spur */
    static float ref[N];
    for(int t = 0; t < MS_TRACKS; t++) {
        for(int m = 0; m < 2; m++) {
            base(&p, pat);
            for(int s = 0; s < MS_STEPS; s++) {
                for(int u = 0; u < 4; u++) pat[0].steps[u][s] = (s + u) % 3 == 0 && !(m == 0 && u == t);
                if(s % 2 == 0 && !(m == 0 && t == MS_TRACK_SYN)) pat[0].notes[s] = (uint8_t)(48 + s);
            }
            p.mute[t] = m == 1;
            run(&p, pat, 0, true);
            if(m == 0) memcpy(ref, buf, sizeof buf);
        }
        char s[64]; snprintf(s, sizeof s, "Mute Spur %d = Pattern ohne diese Spur", t);
        check(s, memcmp(ref, buf, sizeof buf) == 0 && rms(0, N) > 0.01, rms(0, N));
    }
    base(&p, pat); for(int t = 0; t < MS_TRACKS; t++) p.mute[t] = true;
    for(int s = 0; s < MS_STEPS; s++) { pat[0].steps[0][s] = true; pat[0].notes[s] = 60; }
    run(&p, pat, 0, true);
    check("alle Spuren stumm: Stille", rms(0, N) < 0.0001, rms(0, N));
    p.mute[0] = true; run(&p, pat, 60, true);
    check("Synth stumm, live gespielte Note klingt", rms(0, N) > 0.05, rms(0, N));
    printf(fails ? "%d FEHLER\n" : "alles ok\n", fails);
    return fails != 0;
}
