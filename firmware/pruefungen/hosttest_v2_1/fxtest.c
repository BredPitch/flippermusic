/* PC-Test: aendert jede FX-Einstellung den Klang hoerbar?
 * Rendert 8 Takte eines Patterns (Drums + Synth-Melodie) mit Grundeinstellung und je einer geaenderten
 * Einstellung und misst den Unterschied: rel = RMS(Differenz) / RMS(Grundeinstellung). */
#include <math.h>
#include "../../flipper_music_app_v2_1/audio_engine.c"
#include "midi_stub.h"

#define SECS 8
static MsParams base_params(void) {
    MsParams p = {.filter = 100, .resonance = 20, .attack = 10, .release = 40, .decay = 40, .sustain = 90,
                  .volume = 100, .wave = MsWaveSaw, .bpm = 120, .ddecay = {64, 64, 64, 64},
                  .dly_fb = 48, .dly_mix = 40};
    return p;
}
static void base_pattern(MsPattern* pat) {
    memset(pat, 0, sizeof *pat);
    static const uint8_t mel[16] = {36, 0, 48, 0, 39, 0, 43, 0, 36, 0, 46, 0, 41, 0, 43, 0};
    for(int i = 0; i < 16; i++) {
        pat->notes[i] = mel[i] ? mel[i] : MS_NO_NOTE;
        pat->chaos_notes[i] = MS_NO_NOTE;
    }
    for(int i = 0; i < 16; i += 4) pat->steps[0][i] = 1;
    pat->steps[1][4] = pat->steps[1][12] = 1;
    for(int i = 2; i < 16; i += 4) pat->steps[2][i] = 1;
    pat->steps[2][7] = pat->steps[2][15] = 1; /* ungerade Sechzehntel, damit Swing etwas zu verschieben hat */
}
static int render(MsParams p, float* out) {
    MsPattern pat[2];
    base_pattern(&pat[0]);
    base_pattern(&pat[1]);
    tq_r = tq_w = 0;
    MsEngine* e = ms_engine_alloc(&p, pat);
    ms_engine_delay(e); /* macht in der App die Oberflaeche, sobald das Delay hoerbar ist */
    ms_engine_send(e, MsEvPlay, 0, 0);
    const int n = MS_SAMPLE_RATE * SECS;
    uint8_t b[MS_BLOCK];
    for(int i = 0; i < n; i += MS_BLOCK) {
        handle_events(e);
        render_block(e, b, MS_BLOCK);
        for(int k = 0; k < MS_BLOCK && i + k < n; k++) out[i + k] = ((float)b[k] - 128.0f) / 127.0f;
    }
    ms_engine_free(e);
    return n;
}
static float rms(const float* a, int n) { double s = 0; for(int i = 0; i < n; i++) s += a[i] * a[i]; return (float)sqrt(s / n); }

int main(void) {
    const int N = MS_SAMPLE_RATE * SECS;
    float* ref = malloc(N * sizeof(float));
    float* x = malloc(N * sizeof(float));
    MsParams p0 = base_params();
    render(p0, ref);
    const float r0 = rms(ref, N);
    printf("Grundeinstellung: RMS %.3f (Delay aus, Drive/Crush/Swing/Glide/EnvMod 0)\n\n", r0);
    struct { const char* name; size_t off; uint8_t pre_dly; } items[] = {
        {"Delay mix (Delay aus)", offsetof(MsParams, dly_mix), 0},
        {"Feedback  (Delay aus)", offsetof(MsParams, dly_fb), 0},
        {"Delay mix (Delay 1/8)", offsetof(MsParams, dly_mix), 2},
        {"Feedback  (Delay 1/8)", offsetof(MsParams, dly_fb), 2},
        {"Drive", offsetof(MsParams, drive), 0},
        {"Crush", offsetof(MsParams, crush), 0},
        {"Swing", offsetof(MsParams, swing), 0},
        {"Glide", offsetof(MsParams, glide), 0},
        {"Env mod", offsetof(MsParams, envmod), 0},
    };
    static const uint8_t vals[] = {0, 8, 16, 32, 64, 96, 127};
    printf("%-24s", "Einstellung \\ Wert");
    for(size_t v = 0; v < sizeof vals; v++) printf("%7u", vals[v]);
    printf("\n");
    for(size_t i = 0; i < sizeof items / sizeof items[0]; i++) {
        printf("%-24s", items[i].name);
        for(size_t v = 0; v < sizeof vals; v++) {
            MsParams p = p0;
            p.dly_time = items[i].pre_dly;
            MsParams pr = p0;
            pr.dly_time = items[i].pre_dly;
            *((uint8_t*)&p + items[i].off) = vals[v];
            /* Vergleich gegen dieselbe Delay-Stellung, damit nur der eine Regler zaehlt */
            float* rr = ref;
            static float* tmp = NULL;
            if(items[i].pre_dly) {
                if(!tmp) tmp = malloc(N * sizeof(float));
                *((uint8_t*)&pr + items[i].off) = 0;
                render(pr, tmp);
                rr = tmp;
            }
            render(p, x);
            double d = 0;
            for(int k = 0; k < N; k++) d += (x[k] - rr[k]) * (x[k] - rr[k]);
            printf("%7.2f", sqrt(d / N) / r0);
        }
        printf("\n");
    }
    printf("\nWert = RMS(Unterschied) / RMS(Grundeinstellung); unter ~0,05 kaum hoerbar.\n");

    /* Swing: wann kommt der Off-Beat (Schritt 8, 0-basiert 7) im zweiten Takt? Nur HiHat auf Schritt 7 */
    printf("\nSwing -> Verschiebung Schritt 8 [ms]:");
    for(size_t v = 0; v < sizeof vals; v++) {
        MsParams p = p0;
        p.swing = vals[v];
        p.filter = 127;
        MsPattern pat[2];
        memset(pat, 0, sizeof pat);
        for(int i = 0; i < 16; i++) pat[0].notes[i] = pat[1].notes[i] = MS_NO_NOTE, pat[0].chaos_notes[i] = pat[1].chaos_notes[i] = MS_NO_NOTE;
        pat[0].steps[2][7] = pat[1].steps[2][7] = 1;
        tq_r = tq_w = 0;
        MsEngine* e = ms_engine_alloc(&p, pat);
        ms_engine_send(e, MsEvPlay, 0, 0);
        uint8_t b[MS_BLOCK];
        int onset = -1;
        const int bar = (int)step_samples(p.bpm) * 16;
        for(int i = 0; i < 2 * bar + MS_BLOCK && onset < 0; i += MS_BLOCK) {
            handle_events(e);
            render_block(e, b, MS_BLOCK);
            for(int k = 0; k < MS_BLOCK; k++)
                if(i + k > bar && onset < 0 && (b[k] > 140 || b[k] < 116)) onset = i + k - bar;
        }
        ms_engine_free(e);
        const float nominal = 7.0f * step_samples(p0.bpm);
        printf(" %u:%+.0f", vals[v], (onset - nominal) * 1000.0f / MS_SAMPLE_RATE);
    }
    printf("\n");

    /* Helligkeit (RMS der Ableitung / RMS): steigt, wenn das Filter weiter oeffnet */
    printf("Env mod -> Helligkeit (FILTER 60 / 127):");
    for(int f = 0; f < 2; f++) {
        printf("%s", f ? "  |" : "");
        for(size_t v = 0; v < sizeof vals; v++) {
            MsParams p = p0;
            p.envmod = vals[v];
            p.filter = f ? 127 : 60;
            render(p, x);
            double d = 0, s2 = 0;
            for(int k = 1; k < N; k++) d += (x[k] - x[k - 1]) * (x[k] - x[k - 1]), s2 += x[k] * x[k];
            printf(" %.3f", sqrt(d / s2));
        }
    }
    printf("\n");
    return 0;
}
