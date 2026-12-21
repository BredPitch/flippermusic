/* PC-Test MIDI (App 2.4): Master-Clock senden und einer externen Clock folgen */
#include <math.h>
#include "../../flipper_music_app_v2_1/audio_engine.c"

/* ---- Platzhalter fuer midi.c: Senden protokollieren, Empfang aus einer Liste */
#define LOG_N 20000
static uint32_t tx_due[LOG_N];
static uint8_t tx_b[LOG_N];
static int tx_n;
#define IN_N 20000
static uint32_t in_pos[IN_N];
static uint8_t in_b[IN_N];
static int in_w, in_r;
static uint32_t play_now;
void ms_midi_send(MsMidi* m, uint32_t due, const uint8_t* b, size_t n) {
    (void)m;
    for(size_t i = 0; i < n && tx_n < LOG_N; i++) {
        tx_due[tx_n] = due;
        tx_b[tx_n++] = b[i];
    }
}
bool ms_midi_receive(MsMidi* m, uint8_t* b, uint32_t* pos) {
    (void)m;
    if(in_r == in_w || in_pos[in_r] > play_now) return false; /* noch nicht angekommen */
    *b = in_b[in_r];
    *pos = in_pos[in_r++];
    return true;
}
void ms_midi_isr(MsMidi* m, uint32_t p) { (void)m; (void)p; }
static void in_put(uint32_t pos, uint8_t b) { in_pos[in_w] = pos; in_b[in_w++] = b; }

static uint32_t lcg = 7;
static int jit(int a) { lcg = lcg * 1664525u + 1013904223u; return (int)((lcg >> 8) % (2 * a + 1)) - a; }

/* Engine N Samples laufen lassen wie Render-Thread + Interrupt; Schrittanfaenge mitschreiben */
static uint32_t step_at[4096];
static int steps_seen;
static void run(MsEngine* e, int n) {
    for(int i = 0; i < n; i++) {
        while(MS_RB_SIZE - (e->rb_w - e->rb_r) >= MS_BLOCK) {
            uint8_t b[MS_BLOCK];
            e->blk_pos = e->rb_w;
            const uint32_t before = e->step_abs;
            const bool was = e->playing;
            handle_events(e);
            render_block(e, b, MS_BLOCK);
            if(e->playing) {
                /* neue Schritte dieses Blocks (step_abs zaehlt hoch, Start setzt zurueck) */
                uint32_t from = (was && before != UINT32_MAX) ? before + 1 : 0;
                if(!was) steps_seen = 0;
                for(uint32_t k = from; k <= e->step_abs && k < 4096; k++) step_at[k] = e->step_pos[k & 7u], steps_seen = (int)k + 1;
            }
            e->rb_w += MS_BLOCK;
        }
        play_now = e->rb_r;
        e->rb_r++;
    }
}

static MsEngine* mk(MsParams* p, MsPattern* pats) {
    memset(pats, 0, 2 * sizeof(MsPattern));
    for(int i = 0; i < 16; i++) pats[0].notes[i] = pats[0].chaos_notes[i] = pats[1].notes[i] = pats[1].chaos_notes[i] = MS_NO_NOTE;
    for(int i = 0; i < 16; i += 4) pats[0].steps[0][i] = 1;
    pats[0].steps[1][4] = pats[0].steps[1][12] = 1;
    pats[0].notes[0] = 48; pats[0].notes[8] = 55;
    memcpy(&pats[1], &pats[0], sizeof(MsPattern));
    MsEngine* e = ms_engine_alloc(p, pats);
    ms_engine_set_midi(e, (MsMidi*)1);
    play_now = 0;
    e->rb_r = 0;
    for(int i = 0; i < 128; i++) e->rb[i] = 128;
    e->rb_w = 128;
    return e;
}

int main(void) {
    const double SR_ = MS_SAMPLE_RATE;
    /* ---------- 1) Master: 120 BPM, Swing 64 */
    {
        MsParams p = {.filter = 70, .resonance = 40, .attack = 10, .release = 40, .decay = 40, .sustain = 90, .volume = 100,
                      .wave = MsWaveSaw, .bpm = 120, .swing = 64, .midi_ch = 0, .midi_sync = MsSyncSend};
        MsPattern pats[2];
        MsEngine* e = mk(&p, pats);
        run(e, 1000);
        tx_n = 0;
        ms_engine_send(e, MsEvPlay, 0, 0);
        run(e, (int)(SR_ * 8));
        ms_engine_send(e, MsEvStop, 0, 0);
        run(e, 500);
        int fa = -1, fc = -1, clocks = 0, on10 = 0, on1 = 0, off = 0;
        uint32_t first_clk = 0, last_clk = 0, prev = 0;
        double maxdev = 0;
        for(int i = 0; i < tx_n; i++) {
            const uint8_t b = tx_b[i];
            if(b == 0xFA && fa < 0) fa = i;
            if(b == 0xFC) fc = i;
            if(b == 0xF8 && fa >= 0 && fc < 0) {
                if(!clocks) first_clk = tx_due[i];
                else {
                    const double d = (double)(tx_due[i] - prev) - SR_ * 60.0 / (24 * 120);
                    if(fabs(d) > maxdev) maxdev = fabs(d);
                }
                prev = last_clk = tx_due[i];
                clocks++;
            }
            if(b == 0x99) on10++;
            if(b == 0x90) on1++;
            if(b == 0x80 || b == 0x89) off++;
        }
        const double bpm = 60.0 * SR_ * (clocks - 1) / (24.0 * (last_clk - first_clk));
        printf("MASTER 120 BPM, Swing 64: Start %s, Clocks %d in 8 s (erwartet ~384), Tempo %.2f BPM, groesste Abweichung je Clock %.1f Samples (%.2f ms)\n",
               fa >= 0 ? "ja" : "NEIN", clocks, bpm, maxdev, maxdev * 1000 / SR_);
        printf("  erste Clock auf Schritt 0: %s (Start-Byte zuerst: %s), Noten Kanal 10: %d, Kanal 1: %d, Note-Off: %d, Stop: %s\n",
               first_clk == step_at[0] ? "ja" : "NEIN", (fa >= 0 && tx_b[fa + 1] == 0xF8) ? "ja" : "NEIN", on10, on1, off, fc >= 0 ? "ja" : "NEIN");
        ms_engine_free(e);
    }
    /* ---------- 2) Folgen: externe Clock 127 BPM, nach 8 s Wechsel auf 96 BPM, Jitter +-2 Samples (128 us) */
    {
        MsParams p = {.filter = 70, .resonance = 40, .attack = 10, .release = 40, .decay = 40, .sustain = 90, .volume = 100,
                      .wave = MsWaveSaw, .bpm = 120, .swing = 0, .midi_ch = 0, .midi_sync = MsSyncFollow};
        MsPattern pats[2];
        MsEngine* e = mk(&p, pats);
        /* Clock-Zeitpunkte erzeugen: 1 s Vorlauf ohne Start, dann Start */
        double t = 2000, T = SR_ * 60.0 / (24 * 127);
        double clk_t[3000]; int nclk = 0, startclk = -1;
        while(t < SR_ * 16) {
            if(nclk == 48 && startclk < 0) { in_put((uint32_t)(t - T / 2), 0xFA); startclk = nclk; }
            if(t > SR_ * 8 + 2000 && T < SR_ * 60.0 / (24 * 100)) {} /* */
            if(t > SR_ * 8) T = SR_ * 60.0 / (24 * 96);
            clk_t[nclk++] = t;
            in_put((uint32_t)(t + jit(2)), 0xF8);
            t += T;
        }
        in_put((uint32_t)(SR_ * 16 + 100), 0xFC);
        run(e, (int)(SR_ * 17));
        /* Schritt k soll hoerbar auf Clock startclk + 6k liegen */
        double e_early = 0, e_late = 0, worst0 = 0;
        int n1 = 0, n2 = 0;
        for(int k = 0; k < steps_seen; k += 2) {
            const int c = startclk + 6 * k;
            if(c >= nclk) break;
            const double err = (double)step_at[k] - clk_t[c];
            if(k == 0) worst0 = err;
            const double tk = clk_t[c];
            if(k >= 8 && tk < SR_ * 8) { if(fabs(err) > e_early) e_early = fabs(err); n1++; }
            if(tk > SR_ * 7.5 && tk < SR_ * 12 && getenv("DBG")) printf("    t=%.2f s err %+.2f ms\n", tk / SR_, err * 1000 / SR_);
            if(tk > SR_ * 8 + SR_ * 1.0 && tk < SR_ * 16) { if(fabs(err) > e_late) e_late = fabs(err); n2++; }
        }
        printf("FOLGEN: Schritte %d, erster Schritt %+.1f ms (Pufferlatenz, danach eingeregelt)\n", steps_seen, worst0 * 1000 / SR_);
        printf("  127 BPM ab Schritt 8: groesste Abweichung %.2f ms (%d Vergleiche)\n", e_early * 1000 / SR_, n1);
        printf("  nach Wechsel auf 96 BPM (ab 1 s danach): groesste Abweichung %.2f ms (%d Vergleiche), angezeigt %u BPM\n",
               e_late * 1000 / SR_, n2, p.bpm);
        printf("  nach Stop: spielt %s\n", e->playing ? "NOCH (Fehler)" : "nicht mehr");
        ms_engine_free(e);
    }
    /* ---------- 3) Noten, Program Change, CC von aussen */
    {
        MsParams p = {.filter = 70, .resonance = 40, .attack = 10, .release = 40, .decay = 40, .sustain = 90, .volume = 100,
                      .wave = MsWaveSaw, .bpm = 120, .midi_ch = 2, .midi_sync = MsSyncSend};
        MsPattern pats[2];
        MsEngine* e = mk(&p, pats);
        in_w = in_r = 0;
        in_put(1000, 0x92); in_put(1000, 60); in_put(1000, 100); /* Note On Kanal 3 */
        in_put(1001, 64); in_put(1001, 90);                       /* Running Status: zweite Note */
        in_put(1002, 0xF8);                                       /* Realtime mitten drin (ignoriert, Master) */
        in_put(1003, 0xB2); in_put(1003, 74); in_put(1003, 5);    /* CC74 Filter = 5 */
        in_put(1004, 0xC2); in_put(1004, 1);                      /* Program 2 = Pattern B */
        in_put(1005, 0x99); in_put(1005, 38); in_put(1005, 127);  /* Snare Kanal 10 */
        in_put(1006, 0xF0); in_put(1006, 0x7E); in_put(1006, 0x01); in_put(1006, 0xF7); /* SysEx ueberspringen */
        in_put(1007, 0x92); in_put(1007, 60); in_put(1007, 0);    /* Note Off als Velocity 0 */
        run(e, 1300);
        int act = 0, held = 0, snare = 0;
        for(int i = 0; i < MS_SYNTH_VOICES; i++) { if(e->syn[i].active) act++; if(e->syn[i].active && e->syn[i].stage != StageRelease) held++; }
        for(int i = 0; i < MS_DRUM_VOICES; i++) if(e->drums[i].active && e->drums[i].type == DrumSnare) snare++;
        printf("EMPFANG: Synth-Stimmen gehalten %d (erwartet 1: Note 64), Filter %u (erwartet 5), Pattern %u (erwartet 1 = B), Snare %s\n",
               held, p.filter, p.pat_mode, snare ? "ausgeloest" : "NICHT ausgeloest");
        ms_engine_free(e);
    }
    /* ---------- 4) Aufnahme (App 2.5): MIDI IN schreibt bei REC ins Pattern, Live-Drums gehen per MIDI raus */
    {
        MsParams p = {.filter = 70, .resonance = 40, .attack = 10, .release = 40, .decay = 40, .sustain = 90, .volume = 100,
                      .wave = MsWaveSaw, .bpm = 120, .midi_ch = 0, .midi_sync = MsSyncSend, .rec = true};
        MsPattern pats[2];
        MsEngine* e = mk(&p, pats);
        MsPattern before;
        memcpy(&before, &pats[0], sizeof(MsPattern));
        in_w = in_r = 0;
        run(e, 1000);
        ms_engine_send(e, MsEvPlay, 0, 0);
        run(e, (int)(SR_ * 1));
        const double len = SR_ * 60.0 / 120 / 4;
        /* Takt 2: Schritt k hoerbar bei step_at[0] + (16 + k) * len */
        const uint32_t t5 = step_at[0] + (uint32_t)((16 + 5) * len);
        const uint32_t t6 = step_at[0] + (uint32_t)((16 + 6) * len);
        in_put(t5 + 300, 0x99); in_put(t5 + 300, 38); in_put(t5 + 300, 100);   /* Snare frueh in Schritt 5 -> 5 */
        in_put(t5 + 320, 0x89); in_put(t5 + 320, 38); in_put(t5 + 320, 0);
        in_put(t6 + 1500, 0x90); in_put(t6 + 1500, 67); in_put(t6 + 1500, 90); /* Note spaet in Schritt 6 -> 7 */
        in_put(t6 + 1700, 0x80); in_put(t6 + 1700, 67); in_put(t6 + 1700, 0);
        run(e, (int)(SR_ * 2));
        tx_n = 0;
        ms_engine_send(e, MsEvDrum, 3, 0); /* Clap live */
        run(e, (int)(len * 2));
        int changed = 0;
        for(int t = 0; t < 4; t++)
            for(int i = 0; i < 16; i++)
                if(pats[0].steps[t][i] != before.steps[t][i] && !(t == 1 && i == 5)) changed++;
        for(int i = 0; i < 16; i++)
            if(pats[0].notes[i] != before.notes[i] && i != 7) changed++;
        int clap_on = -1, clap_off = -1;
        for(int i = 0; i + 2 < tx_n; i++) {
            if(tx_b[i] == 0x99 && tx_b[i + 1] == 39 && tx_b[i + 2] > 0 && clap_on < 0) clap_on = i;
            if(tx_b[i] == 0x89 && tx_b[i + 1] == 39 && clap_on >= 0) clap_off = i;
        }
        printf("AUFNAHME: Snare auf Schritt 5 %s, Note 67 auf Schritt 7 %s (ist %u), sonst veraendert %d\n",
               pats[0].steps[1][5] ? "ja" : "NEIN", pats[0].notes[7] == 67 ? "ja" : "NEIN", pats[0].notes[7], changed);
        printf("  Live-Clap per MIDI: Note-On %s, Note-Off %s (%.0f ms spaeter)\n", clap_on >= 0 ? "ja" : "NEIN",
               clap_off >= 0 ? "ja" : "NEIN", clap_off >= 0 ? ((double)tx_due[clap_off] - tx_due[clap_on]) * 1000 / SR_ : 0.0);
        ms_engine_free(e);
    }
    return 0;
}
