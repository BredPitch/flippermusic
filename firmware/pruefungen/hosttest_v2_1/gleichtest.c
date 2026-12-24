/* Gleichheitstest: rendert viele zufaellige Einstellungen und gibt Audio und MIDI als Pruefsumme aus.
 * Einmal mit der aktuellen, einmal mit einer alten audio_engine.c uebersetzen und die Ausgaben vergleichen:
 *   -DENGINE='"pfad/audio_engine.c"' (bis App 2.6 dazu -DALT)   Aufruf: gleichtest [Anzahl] */
#include <math.h>
#ifndef ENGINE
#define ENGINE "../../flipper_music_app_v2_1/audio_engine.c"
#endif
#include ENGINE
#include <stdio.h>
#include <time.h>

static uint32_t sum; /* FNV ueber alles, was die Engine ausgibt */
static void add(uint32_t v) { sum = (sum ^ v) * 16777619u; }
void ms_midi_send(MsMidi* m, uint32_t due, const uint8_t* b, size_t n) {
    (void)m;
    add(due);
    for(size_t i = 0; i < n; i++) add(b[i]);
}
bool ms_midi_receive(MsMidi* m, uint8_t* b, uint32_t* pos) { (void)m; (void)b; (void)pos; return false; }
void ms_midi_isr(MsMidi* m, uint32_t play_pos) { (void)m; (void)play_pos; }

static uint32_t rs;
static uint32_t rnd(uint32_t n) { rs = rs * 1664525u + 1013904223u; return (rs >> 8) % n; }
static uint8_t knob(void) { const uint32_t k = rnd(6); return k == 0 ? 0 : k == 1 ? 127 : (uint8_t)rnd(128); }
static void turn(MsParams* p, uint32_t k) {
    switch(k) {
    case 0: p->filter = knob(); break;
    case 1: p->resonance = knob(); break;
    case 2: p->attack = knob(); break;
    case 3: p->release = knob(); break;
    case 4: p->decay = knob(); break;
    case 5: p->sustain = knob(); break;
    case 6: p->volume = knob(); break;
    case 7: p->wave = (uint8_t)rnd(MsWaveCount); break;
    case 8: p->bpm = (uint8_t)(60 + rnd(181)); break;
    case 9: p->swing = knob(); break;
    case 10: p->glide = knob(); break;
    case 11: p->envmod = knob(); break;
    case 12: p->drive = rnd(2) ? 0 : knob(); if(p->drive && p->drive < 48) p->drive = 48; break; /* darunter ab App 3.1 sanfter */
    case 13: p->crush = rnd(2) ? 0 : knob(); break;
    case 14: p->dly_time = (uint8_t)rnd(MS_DLY_TIMES); break;
    case 15: p->dly_fb = knob(); break;
    case 16: p->dly_mix = knob(); break;
    case 17: p->tune[rnd(4)] = (int8_t)((int)rnd(25) - 12); break;
    case 18: p->ddecay[rnd(4)] = knob(); break;
    case 19: p->pat_mode = (uint8_t)rnd(MsPatModes); break;
    case 20: p->chaos_on = p->chaos_random = rnd(2); break;
    }
}
#define KNOBS 21

int main(int argc, char** argv) {
    const int runs = argc > 1 ? atoi(argv[1]) : 300;
    static int8_t smp[4001];
    for(int i = 0; i < 4000; i++) smp[i] = (int8_t)(100.0 * sin(i * 0.11) * exp(-i / 1500.0));
    clock_t t0 = clock();
    double samples = 0;
    for(int r = 0; r < runs; r++) {
        rs = 77u + (uint32_t)r * 7919u;
        sum = 2166136261u;
        MsParams p;
        MsPattern pat[2];
        memset(&p, 0, sizeof p);
        memset(pat, 0, sizeof pat);
        for(int k = 0; k < 3; k++) p.ddecay[k] = 64;
        p.volume = 100;
        p.bpm = 120;
        for(uint32_t k = 0; k < KNOBS; k++) turn(&p, k);
        for(int b = 0; b < 2; b++)
            for(int s = 0; s < MS_STEPS; s++) {
                for(int t = 0; t < 4; t++) pat[b].steps[t][s] = rnd(3) == 0;
                pat[b].notes[s] = rnd(2) ? (uint8_t)(24 + rnd(73)) : MS_NO_NOTE;
                pat[b].chaos_notes[s] = MS_NO_NOTE;
            }
        if(rnd(3) == 0) {
            const uint32_t t = rnd(4);
            p.smp[t] = smp;
            p.smp_len[t] = 4000;
        }
        tq_r = tq_w = 0;
        MsEngine* e = ms_engine_alloc(&p, pat);
#ifndef ALT
        ms_engine_delay(e); /* alte Fassung belegte den Puffer immer */
#endif
        e->noise = 12345u + (uint32_t)r;
        if(rnd(2)) e->midi = (MsMidi*)&p; /* nur "vorhanden", ms_midi_* oben sind Platzhalter */
        for(int b = 0; b < 1500; b++) { /* 6 s */
            if(b == 3 || (b % 500) == 499) ms_engine_send(e, MsEvPlay, 0, 0);
            if(rnd(400) == 0) ms_engine_send(e, MsEvStop, 0, 0);
            if(rnd(25) == 0) turn(&p, rnd(KNOBS));
            if(rnd(40) == 0) ms_engine_send(e, MsEvDrum, (uint8_t)rnd(4), 0);
            if(rnd(60) == 0) ms_engine_send(e, MsEvPreview, (uint8_t)(24 + rnd(73)), 0);
            uint8_t o[MS_BLOCK];
            e->blk_pos = (uint32_t)b * MS_BLOCK;
            handle_events(e);
            render_block(e, o, MS_BLOCK);
            for(size_t k = 0; k < MS_BLOCK; k++) add(o[k]);
            add((uint32_t)e->step);
            add(e->countdown);
            samples += MS_BLOCK;
        }
        printf("%d %08x\n", r, sum);
        free((void*)e->dly);
        free(e);
    }
    fprintf(stderr, "%.0f ns je Sample\n", 1e9 * (clock() - t0) / CLOCKS_PER_SEC / samples);
    return 0;
}
