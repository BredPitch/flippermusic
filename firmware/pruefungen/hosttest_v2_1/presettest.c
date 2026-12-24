/* Presets (App 2.9): prueft die Tabelle und rendert jedes Preset als WAV (Pattern A und B im Wechsel).
 * Aufruf: presettest [Zielordner]   ohne Ordner nur Pruefung */
#include <math.h>
#include "../../flipper_music_app_v2_1/audio_engine.c"
#include "../../flipper_music_app_v2_1/presets.c"
#include "midi_stub.h"
#include <stdio.h>

#define MAXN (15625 * 40)
static uint8_t out[MAXN + 64];
static int fails;

static double render(const MsPreset* s, int bars, int mode, int* count, double* clip) { /* mode 0 alles, 1 Drums, 2 Synth */
    static MsParams p; static MsPattern pat[2];
    memset(&p, 0, sizeof p); memset(pat, 0, sizeof pat);
    p.volume = 100;
    ms_preset_apply(s, &p, pat);
    if(mode == 1) p.mute[MS_TRACK_SYN] = true;
    if(mode == 2) for(int t = 0; t < 4; t++) p.mute[t] = true;
    tq_r = tq_w = 0;
    MsEngine* e = ms_engine_alloc(&p, pat);
    e->noise = 4711;
    ms_engine_delay(e);
    ms_engine_send(e, MsEvPlay, 0, 0);
    int n = (int)(step_samples(p.bpm) * 16 * bars); if(n > MAXN) n = MAXN;
    double q = 0; int c = 0;
    for(int i = 0; i < n; i += 64) {
        e->blk_pos = (uint32_t)i; handle_events(e); render_block(e, out + i, 64);
        for(int k = 0; k < 64; k++) { const double x = (out[i + k] - 128) / 127.0; q += x * x; if(fabs(x) > 0.93) c++; }
    }
    free((void*)e->dly); free(e);
    *count = n; *clip = 100.0 * c / n;
    return 10 * log10(q / n + 1e-9);
}

int main(int argc, char** argv) {
    printf("%-11s BPM Swing  Pegel  Drums  Synth  begrenzt\n", "Preset");
    for(int i = 0; i < ms_preset_count(); i++) {
        const MsPreset* s = ms_preset_get((uint8_t)i);
        bool ok = s->bpm >= MS_BPM_MIN && s->bpm <= MS_BPM_MAX && s->wave < MsWaveCount && s->lfo_wave < MsLfoWaves && s->dly_time < MS_DLY_TIMES;
        const uint8_t v[] = {s->swing, s->filter, s->resonance, s->attack, s->release, s->decay, s->sustain, s->envmod, s->glide, s->drive, s->dly_fb, s->dly_mix, s->lfo_rate, s->lfo_depth};
        for(size_t k = 0; k < sizeof v; k++) ok &= v[k] <= 127;
        for(int b = 0; b < 2; b++) {
            for(int t = 0; t < 4; t++) { ok &= strlen(s->drums[b][t]) == 16 && strspn(s->drums[b][t], "Xo.") == 16; ok &= s->tune[t] >= -12 && s->tune[t] <= 12 && s->ddecay[t] <= 127; }
            for(int k = 0; k < 16; k++) ok &= s->notes[b][k] == 0 || (s->notes[b][k] >= 24 && s->notes[b][k] <= 96);
        }
        if(s->bass) for(int b = 0; b < 2; b++) for(int k = 0; k < 16; k++) { /* Slide braucht einen Folgeton */
            const char f = s->bass->flags[b][k]; const uint8_t n = s->bass->notes[b][k], nx = k < 15 ? s->bass->notes[b][k + 1] : s->bass->notes[!b][0];
            ok &= n == 0 || ms_bass_valid(n); if(f != '.') ok &= n != 0; if(f == 's' || f == 'b') ok &= nx != 0; }
        ok &= step_samples(s->bpm) * s->dly_time < DLY_N; /* Echo passt ungekuerzt in den Puffer */
        int n; double c, d;
        const double dr = render(s, 4, 1, &n, &d), sy = render(s, 4, 2, &n, &d), all = render(s, 8, 0, &n, &c);
        ok &= c < 1.0;
        printf("%-11s %3u  %2.0f %%  %5.1f  %5.1f  %5.1f  %5.2f %%  %s\n", s->name, s->bpm, 50 + s->swing * 50 / 381.0, all, dr, sy, c, ok ? "ok" : "FEHLER");
        fails += !ok;
        if(argc > 1) {
            char fn[300]; snprintf(fn, sizeof fn, "%s/%02d_%s.wav", argv[1], i + 1, s->name);
            FILE* f = fopen(fn, "wb"); if(!f) return 2;
            uint32_t h[11] = {0x46464952, 36 + n, 0x45564157, 0x20746d66, 16, 0x00010001, 15625, 15625, 0x00080001, 0x61746164, n};
            fwrite(h, 4, 11, f); fwrite(out, 1, n, f); fclose(f);
        }
    }
    printf(fails ? "%d FEHLER\n" : "alles ok\n", fails);
    return fails != 0;
}
