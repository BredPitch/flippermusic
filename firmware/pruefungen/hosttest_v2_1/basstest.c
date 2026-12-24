/* BASS (App 3.0): Generator, 303-Stimme und Pattern-Halt bei A+B. Aufruf: basstest [Zielordner fuer WAV] */
#include <math.h>
#include "../../flipper_music_app_v2_1/audio_engine.c"
#include "../../flipper_music_app_v2_1/presets.c"
#undef rnd
#include "../../flipper_music_app_v2_1/bass.c"
#include "midi_stub.h"
#include <stdio.h>

#define MAXN (15625 * 60)
static uint8_t out[MAXN + 64];
static int fails;
static MsParams p;
static MsPattern pat[2];

static void check(bool ok, const char* what) {
    printf("%-58s %s\n", what, ok ? "ok" : "FEHLER");
    fails += !ok;
}
static void reset(void) {
    memset(&p, 0, sizeof p);
    memset(pat, 0, sizeof pat);
    for(int k = 0; k < 2; k++) for(int i = 0; i < 16; i++) pat[k].notes[i] = pat[k].chaos_notes[i] = pat[k].bass[i] = MS_NO_NOTE;
    p.volume = 100; p.bpm = 128; p.filter = 127; p.ddecay[0] = p.ddecay[1] = p.ddecay[2] = p.ddecay[3] = 64;
    p.bass_cut = 40; p.bass_res = 96; p.bass_env = 72; p.bass_dec = 50; p.bass_acc = 90; p.bass_drive = 40; p.bass_level = 100;
}
static MsEngine* start(void) {
    tq_r = tq_w = 0;
    MsEngine* e = ms_engine_alloc(&p, pat);
    e->noise = 4711;
    ms_engine_send(e, MsEvPlay, 0, 0);
    return e;
}
static void block(MsEngine* e, int i) { e->blk_pos = (uint32_t)i; handle_events(e); render_block(e, out + i, 64); }
static double rms(int a, int n) { double q = 0; for(int i = a; i < a + n; i++) { const double x = (out[i] - 128) / 127.0; q += x * x; } return sqrt(q / n); }
/* Grundfrequenz per Autokorrelation */
static double pitch(int a, int n) {
    double best = -1e9; int lag = 0; static double v[600];
    for(int l = 40; l < 500; l++) { double q = 0; for(int i = a; i < a + n; i++) q += (out[i] - 128.0) * (out[i + l] - 128.0); v[l] = q; if(q > best) best = q, lag = l; }
    for(int l = 41; l < lag; l++) if(v[l] > 0.93 * best && v[l] >= v[l - 1] && v[l] >= v[l + 1]) { lag = l; break; }
    return 15625.0 / lag;
}
static void wav(const char* dir, const char* name, int n) {
    char fn[300]; snprintf(fn, sizeof fn, "%s/%s", dir, name);
    FILE* f = fopen(fn, "wb"); if(!f) return;
    uint32_t h[11] = {0x46464952, 36 + n, 0x45564157, 0x20746d66, 16, 0x00010001, 15625, 15625, 0x00080001, 0x61746164, n};
    fwrite(h, 4, 11, f); fwrite(out, 1, n, f); fclose(f);
}

/* Klangunterschied zwischen zwei Reglerstellungen: mittlerer Abstand der Pegel in 20 Baendern (dB), lauteste Baender zaehlen */
static void bands(double* b) {
    for(int k = 0; k < 20; k++) {
        const double f = 60 * pow(2, k * 0.33); double q = 0;
        for(int j = 0; j < 40; j++) { double re = 0, im = 0; const double w = 2 * 3.14159265358979 * f * (1 + 0.004 * (j % 5 - 2)) / 15625;
            for(int i = 0; i < 390; i++) { const double x = (out[i + j * 390] - 128) / 127.0; re += x * cos(w * i); im += x * sin(w * i); } q += re * re + im * im; }
        b[k] = 10 * log10(q / 40 / 390 + 1e-5);
    }
}
static void bass_line(void) { static const uint8_t n[8] = {33, 33, 45, 0, 36, 33, 0, 43}; for(int i = 0; i < 16; i++) { pat[0].bass[i] = n[i & 7] ? n[i & 7] : MS_NO_NOTE; pat[0].bflag[i] = i % 5 == 0; } }
static double effect(volatile uint8_t* v, int a, int b, int filter) {
    double x[20], y[20], d = 0;
    for(int k = 0; k < 2; k++) { reset(); bass_line(); p.filter = (uint8_t)filter; *v = (uint8_t)(k ? b : a); MsEngine* e = start(); for(int i = 0; i < 15680; i += 64) block(e, i); free(e); bands(k ? y : x); }
    for(int k = 0; k < 20; k++) d += fabs(x[k] - y[k]);
    return d / 20;
}

int main(int argc, char** argv) {
    /* 1. Generator: 20.000 Linien */
    bool ok = true; int same = 0; MsPattern a, b;
    memset(&a, 0, sizeof a);
    for(uint32_t s = 1; s <= 20000; s++) {
        const uint8_t key = (uint8_t)(24 + s % 24);
        b = a;
        ms_bass_generate(&a, key, s * 2654435761u);
        int n = 0, ac = 0, sl = 0;
        for(int i = 0; i < 16; i++) {
            const uint8_t x = a.bass[i], nx = a.bass[(i + 1) % 16];
            ok &= x == MS_NO_NOTE || (ms_bass_valid(x) && x >= key);
            if(x == MS_NO_NOTE) ok &= a.bflag[i] == 0; else n++;
            ac += (a.bflag[i] & 1) != 0;
            if(a.bflag[i] & 2) { sl++; ok &= nx != MS_NO_NOTE && nx != x; }
        }
        if(!(a.bass[0] == key && n >= 8 && ac >= 2 && sl >= 1)) { if(ok) printf("seed %u: n %d ac %d sl %d\n", s, n, ac, sl); ok = false; }
        same += !memcmp((void*)a.bass, (void*)b.bass, 32);
    }
    check(ok, "Generator: Toene, Akzente, Slides gueltig");
    check(same < 5, "Generator: Linien wiederholen sich nicht");

    /* 2. Tonhoehe und Slide */
    reset(); p.bpm = 60; p.bass_res = 20; p.bass_drive = 0; p.bass_cut = 60;
    pat[0].bass[0] = 45; pat[0].bflag[0] = MsBassSlide; pat[0].bass[1] = 57;
    MsEngine* e = start(); const int st = (int)step_samples(60);
    double env_max = 0;
    for(int i = 0; i < st * 4; i += 64) { block(e, i); if(i > st + 64 && i < st * 2 && e->bass.fenv > env_max) env_max = e->bass.fenv; }
    const double f0 = pitch(1500, 1500), f1 = pitch(st + 1400, 800);
    printf("  A2 %.1f Hz (110), nach Slide A3 %.1f Hz (220)\n", f0, f1);
    check(fabs(f0 - 110) < 2 && fabs(f1 - 220) < 5, "Tonhoehe und Slide");
    check(env_max < 0.5, "Slide ohne neuen Anschlag");
    check(rms(st * 2, 2000) < 0.003, "Note endet, danach Ruhe");
    free(e);

    /* 3. Akzent lauter */
    double lv[2];
    for(int k = 0; k < 2; k++) { reset(); p.bass_drive = 0; pat[0].bass[0] = 33; pat[0].bflag[0] = k ? MsBassAccent : 0; e = start(); for(int i = 0; i < 1920; i += 64) block(e, i); lv[k] = rms(0, 1000); free(e); }
    printf("  normal %.3f, Akzent %.3f\n", lv[0], lv[1]);
    check(lv[1] > lv[0] * 1.2, "Akzent ist lauter");

    /* 4. Stabil bei allen Extremwerten */
    ok = true; double peak = 0;
    for(int c = 0; c < 256; c++) {
        reset(); p.bass_wave = c & 1; p.bass_cut = c & 2 ? 127 : 0; p.bass_res = c & 4 ? 127 : 0; p.bass_env = c & 8 ? 127 : 0; p.bass_dec = c & 16 ? 127 : 0; p.bass_acc = c & 32 ? 127 : 0; p.bass_drive = c & 64 ? 127 : 0; p.bass_level = 127; p.bpm = c & 128 ? 240 : 60;
        for(int i = 0; i < 16; i++) { pat[0].bass[i] = i & 1 ? 72 : 24; pat[0].bflag[i] = (uint8_t)(i & 3); }
        e = start(); for(int i = 0; i < 15616; i += 64) { block(e, i); const double x = fabs((double)e->bass.s4); if(!(x < 20)) ok = false; if(x > peak) peak = x; }
        free(e);
    }
    printf("  groesster Filterzustand %.2f\n", peak);
    check(ok, "Filter stabil bei Extremwerten");

    /* Regler muessen deutlich hoerbar sein, auch wenn das Master-Filter weit zu ist */
    {
        volatile uint8_t* const v[] = {&p.bass_cut, &p.bass_res, &p.bass_env, &p.bass_dec, &p.bass_acc, &p.bass_drive};
        static const char* const nm[] = {"Cutoff", "Resonance", "Env mod", "Decay", "Accent", "Drive"};
        printf("  Unterschied in dB      0->64  64->127 | Master-Filter 48:  0->64  64->127\n");
        for(int k = 0; k < 6; k++) {
            const double a1 = effect(v[k], 0, 64, 127), a2 = effect(v[k], 64, 127, 127), b1 = effect(v[k], 0, 64, 48), b2 = effect(v[k], 64, 127, 48);
            printf("  %-18s %8.1f %8.1f %26.1f %8.1f\n", nm[k], a1, a2, b1, b2);
            check(a1 + a2 > (k >= 4 ? 3 : 7) && b1 + b2 > (k >= 4 ? 3 : 7), nm[k]); /* Akzent trifft nur jeden 5. Schritt, Drive soll sanft bleiben */
        }
    }

    /* 5. A+B: halten und danach weiterlaufen */
    reset(); p.pat_mode = MsPatAB; e = start(); const int bar = (int)step_samples(128) * 16; char seq[13] = {0};
    for(int i = 0, k = 0; k < 12; i += 64) { p.pat_hold = i > bar * 2 + 5000 && i < bar * 5 + 5000; block(e, i % MAXN & ~63); if(i >= bar * k + bar / 2) seq[k++] = p.pat_playing ? 'B' : 'A'; }
    printf("  Takte: %s (Bearbeitung in Takt 3 bis 6)\n", seq);
    check(!strcmp(seq, "ABAAAABABABA") , "Pattern bleibt stehen und laeuft danach weiter");
    free(e);

    /* 6. Hoerproben: Preset Acid, dann vier erzeugte Linien */
    if(argc > 1) {
        reset(); ms_preset_apply(ms_preset_get(1), &p, pat); p.volume = 100; e = start(); ms_engine_delay(e);
        const int b2 = (int)step_samples(p.bpm) * 32; int n = 0;
        for(int k = 0; k < 6; k++) {
            if(k >= 2) { ms_bass_generate(&pat[0], 33, 1000u + (uint32_t)k * 77777u); ms_bass_generate(&pat[1], 33, 5u + (uint32_t)k * 99991u); }
            for(int i = 0; i < b2 * (k ? 2 : 1) && n < MAXN; i += 64, n += 64) { if(k == 1) { p.bass_cut = (uint8_t)(34 + 60 * i / (b2 * 2)); } else p.bass_cut = 40; block(e, n); }
        }
        wav(argv[1], "Acid_Hoerprobe.wav", n);
        printf("  Hoerprobe %.1f s, Pegel %.1f dB\n", n / 15625.0, 20 * log10(rms(0, n)));
    }
    printf(fails ? "%d FEHLER\n" : "alles ok\n", fails);
    return fails != 0;
}
