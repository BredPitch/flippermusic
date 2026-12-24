/**
 * Audio-Engine: Sample-Synthese + PWM-Ausgabe
 *
 * Ausgabeweg Shield:   furi_hal_pwm_start(FuriHalPwmOutputIdTim1PA7, 250 kHz) richtet TIM1 auf PA7 ein
 *                      (64 MHz / 256 -> ARR = 255, 8 Bit). Der Repetition Counter (RCR = 15) erzeugt nur
 *                      jede 16. Periode ein Update-Ereignis -> 15.625 Hz Abtastrate. In diesem Interrupt
 *                      wird der naechste Abtastwert als Tastgrad (CCR1) geschrieben.
 *                      Auf der Platine glaettet R6/R7/C2 (Tiefpass ca. 7,9 kHz) das PWM zu Audio.
 * Ausgabeweg intern:   Lautsprecher-Timer TIM16 (PB8) wird ueber furi_hal_speaker_acquire/start belegt
 *                      und danach genauso auf 8 Bit / 250 kHz / RCR 15 umgestellt.
 *
 * Ein eigener Thread rechnet Bloecke a 64 Samples in einen Ringpuffer (1024 Samples = 65 ms),
 * der Interrupt liest daraus. Beide Seiten schreiben nur ihren eigenen Index.
 */
#include "music_studio.h"

#include "ms_math.h"
#include <stm32wbxx_ll_tim.h>
#include <lib/infrared/encoder_decoder/infrared.h>
#include <storage/storage.h>
#include <furi/core/memmgr_heap.h>

#define DLY_N    8192u /* Delay-Puffer: 0,52 s */
#define DLY_MASK (DLY_N - 1u)

#define MEM_RESERVE (16u * 1024u)

/* Die Firmware uebersetzt Apps mit -Os. Nur was 15.625-mal je Sekunde rechnet, wird auf Tempo uebersetzt;
 * was selten laeuft (MS_COLD), bleibt klein und wird dort nicht hineinkopiert. */
#if defined(__GNUC__) && !defined(__clang__)
#define MS_HOT __attribute__((optimize("O2")))
#else
#define MS_HOT
#endif
#define MS_COLD __attribute__((noinline))

#define TAG     "MsAudio"
#define RB_MASK (MS_RB_SIZE - 1u)
#define SINE_N  256
#define SR      ((float)MS_SAMPLE_RATE)
#define PI_F    MS_PI

#define KEY_LIVE  1
#define KEY_SEQ   2
#define KEY_CHAOS 3 /* Ton eines erkannten IR-/Funksignals */
#define KEY_PREV  4 /* Vorhoeren einer Schritt-Note */
#define KEY_MIDI  0x80u /* Noten von MIDI IN: Taste = 0x80 | Note (je Note eine eigene Stimme) */

/* MIDI */
#define MIDI_DRUM_CH 9u /* Kanal 10 */
#define MIDI_VEL     100u
#define MIDI_SOFT    45u
#define SOFT_AMP     0.4f /* leiser Schritt */
#define EXT_GAIN     0.6f /* Phasenkorrektur je Vergleich (alle 2 Schritte) */

/* Chaos-Signalerkennung */
#define IR_RING 64u /* IR-Flanken vom Interrupt zum Render-Thread */
#define IR_US   64u /* Abtastraster des IR-Pins: 1 / 15.625 Hz = 64 us */
#define IR_RAW_N \
    128u /* Dauern je Burst fuer den Fingerabdruck unbekannter Protokolle (ganzer Code) */
#define RF_TAIL     24u /* letzte Pulse vor einer Funkpause bilden den Fingerabdruck */
#define RF_GAP_US   3500u /* laengere Pause = Ende eines Funkpakets */
#define RF_MIN_T_US 120u /* kuerzester Puls eines echten Senders (Rauschen ist kuerzer) */

/* ------------------------------------------------------------------ Filter */
typedef struct {
    float b0, b1, b2, a1, a2, z1, z2;
} Biquad;

typedef enum {
    BqLowpass,
    BqHighpass,
    BqBandpass,
} BqType;

static void bq_set(Biquad* f, BqType type, float fc, float q) {
    const float w = 2.0f * PI_F * fc / SR;
    const float c = ms_cosf(w), s = ms_sinf(w), al = s / (2.0f * q);
    float b0, b1, b2;
    const float a0 = 1.0f + al, a1 = -2.0f * c, a2 = 1.0f - al;
    if(type == BqLowpass) {
        b0 = (1.0f - c) / 2.0f;
        b1 = 1.0f - c;
        b2 = b0;
    } else if(type == BqHighpass) {
        b0 = (1.0f + c) / 2.0f;
        b1 = -(1.0f + c);
        b2 = b0;
    } else {
        b0 = al;
        b1 = 0.0f;
        b2 = -al;
    }
    f->b0 = b0 / a0;
    f->b1 = b1 / a0;
    f->b2 = b2 / a0;
    f->a1 = a1 / a0;
    f->a2 = a2 / a0;
    f->z1 = 0.0f;
    f->z2 = 0.0f;
}

static inline float bq_run(Biquad* f, float x) {
    const float y = f->b0 * x + f->z1;
    f->z1 = f->b1 * x - f->a1 * y + f->z2;
    f->z2 = f->b2 * x - f->a2 * y;
    return y;
}

/* ------------------------------------------------------------------ Stimmen */
typedef enum {
    DrumKick,
    DrumSnare,
    DrumHat,
    DrumClap,
    DrumSample, /* Sample von der SD-Karte */
} DrumType;

typedef struct {
    bool active;
    DrumType type;
    uint8_t track;
    uint32_t n, len;
    float amp, env_a, env_b, k_a, k_b, pitch_env, k_p, ph;
    float tf; /* Tonhoehenfaktor (TUNE) */
    const int8_t* smp;
    float pos, rate;
    Biquad flt;
} DrumVoice;

typedef enum {
    StageAttack,
    StageDecay,
    StageSustain,
    StageRelease,
} EnvStage;

typedef struct {
    bool active;
    uint8_t key;
    uint8_t note;
    uint32_t age;
    float ph, dt, dt_target, env, tri;
    bool pluck; /* feste kurze Huellkurve (Chaos-Ton), unabhaengig von den Potis */
    EnvStage stage;
} SynthVoice;

/* Bass nach Art der TB-303: ein Oszillator, 4-Pol-Tiefpass, abfallende Filter-Huellkurve, Akzent, Slide */
typedef struct {
    bool active;
    bool on; /* Taste gehalten */
    bool accent;
    bool tie; /* Schritt gleitet in den naechsten */
    uint32_t gate; /* Rest der Tondauer in Samples */
    float ph, dt, dt_target;
    float vca, amp; /* Lautstaerke: Verlauf und geglaetteter Wert (kein Knacken) */
    float fenv; /* Filter-Huellkurve 1 -> 0 */
    float acc_c; /* laedt sich bei Akzenten auf: mehrere hintereinander oeffnen das Filter immer weiter */
    float s1, s2, s3, s4;
} BassVoice;

typedef struct {
    float atk_inc, dec_k, sus, rel_k;
    float glide_k; /* Anteil je Sample, um den die Tonhoehe zum Ziel gleitet */
    float pluck_k; /* Ausklingen des Chaos-Tons */
    float pitch; /* LFO auf die Tonhoehe: Frequenzfaktor, 1 = aus */
    uint8_t wave;
} EnvCoeffs;

/* Zwischenspeicher: Potenzen und Tangens nur rechnen, wenn sich der Regler geaendert hat */
typedef struct {
    bool valid;
    uint8_t attack, decay, sustain, release, glide, resonance, crush;
    float fpos;
    EnvCoeffs env;
    float crush_q;
    uint8_t crush_hold;
} RenderCoeffs;

struct MsEngine {
    MsParams* p;
    MsPattern* pats; /* A und B */
    MsPattern* pat; /* das gerade laufende */
    uint8_t ab_next; /* A+B: welches Pattern im naechsten Takt */
    MsOutput out;
    bool output_on;

    /* Ringpuffer: rb_w schreibt nur der Render-Thread, rb_r nur der Interrupt */
    uint8_t rb[MS_RB_SIZE];
    volatile uint32_t rb_r;
    volatile uint32_t rb_w;
    volatile uint32_t underruns;
    /* Diagnose (nur Log-Stufe debug): Signalpegel je Sekunde */
    uint32_t dbg_n; /* Samples seit der letzten Unterlauf-Pruefung */
    uint32_t dbg_underruns; /* zuletzt gemeldeter Stand */

    FuriThread* thread;
    volatile bool thread_run;
    FuriMessageQueue* queue;

    DrumVoice drums[MS_DRUM_VOICES];
    SynthVoice syn[MS_SYNTH_VOICES];
    BassVoice bass;
    uint32_t voice_age;
    float svf_ic1, svf_ic2, svf_a1, svf_a2, svf_a3;
    RenderCoeffs co; /* aus den Reglern berechnet, nur bei Aenderung neu */
    uint32_t noise;
    float sine[SINE_N + 1];

    volatile bool playing;
    volatile int8_t step;
    volatile uint32_t countdown;
    volatile uint32_t step_len;
    uint32_t seq_gate;

    /* Chaos-Modus */
    bool ir_prev; /* nur Interrupt */
    uint8_t sig_drum; /* letzter Klang eines erkannten Signals (fuer Wiederholungen) */
    int8_t sig_semis;
    volatile uint32_t ir_edges; /* Interrupt zaehlt, Render-Thread liest */
    uint32_t ir_seen;
    uint32_t ir_quiet; /* Samples seit der letzten IR-Aktivitaet */
    float ir_meter;
    uint32_t rf_seen;
    float rf_fast, rf_slow, rf_act;

    /* Signalerkennung: verschiedene Fernbedienungen/Tasten -> verschiedene Klaenge */
    uint32_t now; /* Samples seit Start (Render-Thread) */
    uint32_t chaos_gate; /* Restdauer des Chaos-Tons */
    uint32_t prev_gate; /* Restdauer des Vorhoer-Tons */
    uint16_t ir_ring[IR_RING]; /* Bit 15 = Pegel (true = Lichtpuls), Bits 0..14 = Dauer in Samples */
    volatile uint32_t ir_rw; /* schreibt der Interrupt */
    volatile uint32_t ir_rr; /* schreibt der Render-Thread */
    uint16_t ir_cnt; /* Interrupt: Samples seit der letzten Flanke */
    InfraredDecoderHandler* ir_dec;
    bool ir_burst; /* Burst laeuft, noch nicht ausgewertet */
    bool ir_burst_known; /* in diesem Burst wurde ein Protokoll erkannt */
    uint8_t ir_raw_n;
    uint16_t ir_raw[IR_RAW_N];
    uint32_t rf_tail[RF_TAIL];
    uint32_t rf_n; /* Pulse seit der letzten Funkpause */
    uint32_t rf_prev_hash, rf_prev_t, rf_last_hash, rf_last_t;

    /* Effekte (App 2.2) */
    float glide_dt; /* Tonhoehe der letzten Note, Startpunkt fuer Glide */
    float env_follow; /* Huellkurve der lautesten Synth-Stimme (Env-Mod) */
    int16_t* volatile dly; /* Delay-Puffer, erst belegt, wenn das Delay hoerbar wird (ms_engine_delay) */
    uint32_t dly_w;
    uint32_t dly_clean; /* so viele Samples am Stueck geloescht (ab DLY_N ist der Puffer leer) */
    float dly_lp; /* Tiefpass in der Rueckkopplung (analoger Charakter) */
    uint8_t crush_cnt;
    float crush_hold;

    /* LFO (App 2.8) */
    float lfo_ph; /* Phase 0..1 */
    float lfo_rnd; /* Zufallswert des laufenden Durchgangs */
    float lfo_gain; /* Lautstaerke am Ende des letzten Blocks, 1 = unveraendert */

    /* MIDI (App 2.4) */
    MsMidi* midi;
    uint32_t blk_pos; /* Sample-Index (Zeitachse des Ringpuffers) des ersten Samples im Block */
    uint32_t pos; /* Sample-Index des gerade berechneten Samples */
    uint32_t clk_phase; /* Master-Clock: Phase in 1/6 Samples, 6 Clocks je Sechzehntel */
    bool midi_start; /* beim naechsten Schritt 0 "Start" senden */
    uint8_t drum_out; /* Bit je Drum-Spur: Note-Off steht noch aus */
    uint8_t seq_out; /* gesendete Sequencer-Note des Synths, MS_NO_NOTE = keine */
    uint8_t live_out; /* gesendete Live-Note */
    uint8_t in_rs, in_n, in_d[2]; /* Empfang: Status (Running Status), Datenbytes */
    bool in_sysex;
    uint16_t spp; /* Song Position Pointer (Sechzehntel) */
    uint32_t in_pos; /* Wiedergabeposition beim Empfang der aktuellen Meldung */
    float ext_t; /* Clock-Abstand in Samples (geglaettet), 0 = unbekannt */
    uint32_t ext_prev; /* Sample-Index der letzten Clock */
    bool ext_wait; /* Start/Continue empfangen, Schritt beginnt mit der naechsten Clock */
    bool ext_run; /* laeuft im Takt der externen Clock */
    uint32_t ext_n; /* Clocks seit dem Start */
    uint32_t step_abs; /* Schritte seit dem Start */
    uint32_t step_pos[8]; /* Sample-Index der letzten Schrittanfaenge */
};

static inline float noise_next(MsEngine* e) {
    /* xorshift32 */
    uint32_t x = e->noise;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    e->noise = x;
    return (float)(int32_t)x * (1.0f / 2147483648.0f);
}

static inline float sine_lookup(const MsEngine* e, float ph) {
    const float idx = ph * SINE_N;
    const int i = (int)idx;
    const float fr = idx - (float)i;
    return e->sine[i] + (e->sine[i + 1] - e->sine[i]) * fr;
}

static inline float poly_blep(float t, float dt) {
    if(t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if(t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

/* ------------------------------------------------------------------ Drums */
static void drum_trigger_ex(MsEngine* e, uint8_t track, float amp, int semis) {
    /* freie Stimme suchen, sonst die am weitesten fortgeschrittene ersetzen */
    DrumVoice* v = &e->drums[0];
    for(size_t i = 0; i < MS_DRUM_VOICES; i++) {
        if(!e->drums[i].active) {
            v = &e->drums[i];
            break;
        }
        if(e->drums[i].n > v->n) v = &e->drums[i];
    }
    if(track > 3) track = 3;
    const MsParams* p = e->p;
    /* RELEASE-Poti verlaengert/verkuerzt das Ausklingen (Faktor 0,35 ... 2,55), DECAY der Spur zusaetzlich x0,25..x4 */
    const float ds = (0.35f + ((float)p->release / 127.0f) * 2.2f) *
                     powf(2.0f, ((float)p->ddecay[track] - 64.0f) / 32.0f);
    const float tf = powf(2.0f, (float)(p->tune[track] + semis) / 12.0f);
    DrumType type = (DrumType)track;
    const uint32_t slen = p->smp_len[track];
    const int8_t* smp = p->smp[track];
    if(slen && smp) type = DrumSample;
    memset(v, 0, sizeof(DrumVoice));
    v->active = true;
    v->type = type;
    v->track = track;
    v->amp = amp;
    v->tf = tf;
    v->env_a = 1.0f;
    v->env_b = 1.0f;
    const float fmax = 0.45f * SR;
    switch(type) {
    case DrumSample:
        v->smp = smp;
        v->rate = tf;
        v->len = (uint32_t)((float)slen / tf);
        /* DECAY 127 = ganz ausspielen, kleiner = frueher ausblenden */
        v->k_b = ms_expf(
            -1.0f / ((0.03f + ((float)p->ddecay[track] / 127.0f) *
                                  ((float)p->ddecay[track] / 127.0f) * 3.0f) *
                     SR));
        v->pos = 0.0f;
        break;
    case DrumKick:
        v->len = (uint32_t)(0.7f * ds * SR);
        v->k_a = ms_expf(-1.0f / (0.22f * ds * SR));
        v->pitch_env = 1.0f;
        v->k_p = ms_expf(-1.0f / (0.035f * SR));
        break;
    case DrumSnare:
        v->len = (uint32_t)(0.45f * ds * SR);
        v->k_a = ms_expf(-1.0f / (0.06f * ds * SR));
        v->k_b = ms_expf(-1.0f / (0.11f * ds * SR));
        bq_set(&v->flt, BqHighpass, MIN(1500.0f * tf, fmax), 0.7f);
        break;
    case DrumHat:
        v->len = (uint32_t)(0.25f * ds * SR);
        v->k_b = ms_expf(-1.0f / (0.035f * ds * SR));
        bq_set(&v->flt, BqHighpass, MIN(5000.0f * tf, fmax), 0.7f);
        break;
    case DrumClap:
        v->len = (uint32_t)(0.6f * ds * SR);
        v->k_b = ms_expf(-1.0f / (0.13f * ds * SR));
        v->k_a = ms_expf(-1.0f / (0.004f * SR)); /* Abklingen eines Bursts */
        v->env_b = 0.8f;
        bq_set(&v->flt, BqBandpass, MIN(1200.0f * tf, fmax), 1.4f);
        break;
    }
}

static void drum_trigger(MsEngine* e, DrumType type, float amp) {
    drum_trigger_ex(e, (uint8_t)type, amp, 0);
}

static bool drum_noisy(const DrumVoice* v) {
    return v->type == DrumSnare || v->type == DrumHat || v->type == DrumClap;
}

/* n Samples einer Drum-Stimme auf mix addieren. nz/stride: Rauschwerte dieser Stimme */
static MS_HOT void
    drum_mix(const MsEngine* e, DrumVoice* v, float* mix, size_t n, const float* nz, size_t stride) {
    const uint32_t left = v->n < v->len ? v->len - v->n : 1u;
    const bool ends = n >= left;
    if(ends) n = left;
    const float amp = v->amp, k_a = v->k_a, k_b = v->k_b;
    float env_a = v->env_a, env_b = v->env_b, ph = v->ph;
    switch(v->type) {
    case DrumKick: {
        const float tf = v->tf, k_p = v->k_p;
        float pe = v->pitch_env;
        for(size_t i = 0; i < n; i++) {
            const float f = (50.0f + 110.0f * pe) * tf;
            pe *= k_p;
            ph += f / SR;
            if(ph >= 1.0f) ph -= 1.0f;
            mix[i] += sine_lookup(e, ph) * env_a * 1.1f * amp;
            env_a *= k_a;
        }
        v->pitch_env = pe;
        break;
    }
    case DrumSnare: {
        Biquad f = v->flt;
        const float inc = 185.0f * v->tf / SR;
        for(size_t i = 0; i < n; i++, nz += stride) {
            ph += inc;
            if(ph >= 1.0f) ph -= 1.0f;
            const float y = sine_lookup(e, ph) * env_a * 0.55f + bq_run(&f, *nz) * env_b * 0.75f;
            mix[i] += y * amp;
            env_a *= k_a;
            env_b *= k_b;
        }
        v->flt = f;
        break;
    }
    case DrumHat: {
        Biquad f = v->flt;
        for(size_t i = 0; i < n; i++, nz += stride) {
            mix[i] += bq_run(&f, *nz) * env_b * 0.7f * amp;
            env_b *= k_b;
        }
        v->flt = f;
        break;
    }
    case DrumSample: {
        /* lineare Interpolation; die Laenge ist beim Ausloesen auf das Sample begrenzt */
        const int8_t* smp = v->smp;
        const float rate = v->rate;
        float pos = v->pos;
        for(size_t i = 0; i < n; i++) {
            const uint32_t k = (uint32_t)pos;
            const float fr = pos - (float)k;
            const float a = (float)smp[k],
                        b = (float)smp[k + 1u]; /* Puffer hat ein Schutz-Sample am Ende */
            mix[i] += (a + (b - a) * fr) * (1.0f / 128.0f) * env_b * 1.1f * amp;
            env_b *= k_b;
            pos += rate;
        }
        v->pos = pos;
        break;
    }
    case DrumClap: {
        Biquad f = v->flt;
        const uint32_t burst = (uint32_t)(0.01f * SR);
        uint32_t t = v->n;
        for(size_t i = 0; i < n; i++, t++, nz += stride) {
            float env;
            if(t < 3 * burst) {
                if(t % burst == 0) env_a = 1.0f; /* neuer Burst */
                env = env_a;
                env_a *= k_a;
            } else {
                env = env_b;
                env_b *= k_b;
            }
            mix[i] += bq_run(&f, *nz) * env * 1.6f * amp;
        }
        v->flt = f;
        break;
    }
    }
    v->env_a = env_a;
    v->env_b = env_b;
    v->ph = ph;
    v->n += n;
    if(ends) v->active = false;
}

/* ------------------------------------------------------------------ Synth */
static float midi_to_hz(uint8_t note) {
    return 440.0f * powf(2.0f, ((float)note - 69.0f) / 12.0f);
}

static void synth_note_on(MsEngine* e, uint8_t note, uint8_t key, bool legato, bool pluck) {
    /* Legato: laufende Stimme derselben Taste nur umstimmen (Tonhoehe aendern ohne neuen Anschlag) */
    for(size_t i = 0; i < MS_SYNTH_VOICES; i++) {
        SynthVoice* v = &e->syn[i];
        if(v->active && v->key == key && v->stage != StageRelease) {
            if(legato) {
                v->note = note;
                v->dt_target = midi_to_hz(note) / SR;
                if(!e->p->glide) v->dt = v->dt_target;
                e->glide_dt = v->dt_target;
                return;
            }
            v->stage = StageRelease;
            v->key = 0;
        }
    }
    SynthVoice* v = NULL;
    for(size_t i = 0; i < MS_SYNTH_VOICES; i++) {
        if(!e->syn[i].active) {
            v = &e->syn[i];
            break;
        }
    }
    if(!v) { /* aelteste Stimme stehlen */
        v = &e->syn[0];
        for(size_t i = 1; i < MS_SYNTH_VOICES; i++)
            if(e->syn[i].age < v->age) v = &e->syn[i];
    }
    memset(v, 0, sizeof(SynthVoice));
    v->active = true;
    v->key = key;
    v->note = note;
    v->age = ++e->voice_age;
    v->dt_target = midi_to_hz(note) / SR;
    v->pluck = pluck;
    /* GLIDE: neue Note startet bei der Tonhoehe der vorherigen und gleitet hin */
    v->dt = (!pluck && e->p->glide && e->glide_dt > 0.0f) ? e->glide_dt : v->dt_target;
    if(!pluck) e->glide_dt = v->dt_target;
    v->stage = StageAttack;
    if(pluck) v->env = 1.0f;
}

static MS_COLD void synth_note_off(MsEngine* e, uint8_t key) {
    for(size_t i = 0; i < MS_SYNTH_VOICES; i++) {
        SynthVoice* v = &e->syn[i];
        if(v->active && v->key == key && v->stage != StageRelease) {
            v->stage = StageRelease;
            v->key = 0;
        }
    }
}

/* wave ist beim Aufruf eine Konstante: der Compiler baut je Wellenform eine eigene Schleife */
static inline __attribute__((always_inline)) float
    synth_sample(SynthVoice* v, const EnvCoeffs* c, const MsEngine* e, uint8_t wave) {
    if(v->dt != v->dt_target) {
        v->dt += (v->dt_target - v->dt) * c->glide_k;
        const float diff = v->dt_target - v->dt;
        if(diff < 1e-7f && diff > -1e-7f) v->dt = v->dt_target;
    }
    if(v->pluck) {
        v->env *= (v->stage == StageRelease) ? c->rel_k : c->pluck_k;
        if(v->env < 0.0005f) {
            v->active = false;
            return 0.0f;
        }
    } else
        switch(v->stage) {
        case StageAttack:
            v->env += c->atk_inc;
            if(v->env >= 1.0f) {
                v->env = 1.0f;
                v->stage = StageDecay;
            }
            break;
        case StageDecay:
            v->env = c->sus + (v->env - c->sus) * c->dec_k;
            if(v->env - c->sus < 0.001f) v->stage = StageSustain;
            break;
        case StageSustain:
            v->env = c->sus;
            break;
        case StageRelease:
            v->env *= c->rel_k;
            if(v->env < 0.0005f) {
                v->active = false;
                return 0.0f;
            }
            break;
        }
    const float p = v->ph, dt = v->dt * c->pitch;
    float x;
    switch(wave) {
    case MsWaveSine:
        x = sine_lookup(e, p);
        break;
    case MsWaveSquare:
        x = (p < 0.5f) ? 1.0f : -1.0f;
        x += poly_blep(p, dt);
        x -= poly_blep((p < 0.5f) ? p + 0.5f : p - 0.5f, dt);
        break;
    case MsWaveSaw:
        x = 2.0f * p - 1.0f;
        x -= poly_blep(p, dt);
        break;
    default: { /* Dreieck = integriertes Rechteck */
        float sq = (p < 0.5f) ? 1.0f : -1.0f;
        sq += poly_blep(p, dt);
        sq -= poly_blep((p < 0.5f) ? p + 0.5f : p - 0.5f, dt);
        v->tri = (v->tri + sq * 4.0f * dt) * 0.999f;
        x = v->tri;
        break;
    }
    }
    v->ph += dt;
    if(v->ph >= 1.0f) v->ph -= 1.0f;
    return x * v->env * 0.45f;
}

/* n Samples einer Synth-Stimme auf mix addieren */
static MS_HOT void
    synth_mix(const MsEngine* e, SynthVoice* voice, const EnvCoeffs* coeffs, float* mix, size_t n) {
    SynthVoice v = *voice; /* lokale Kopien bleiben in Registern */
    EnvCoeffs c = *coeffs;
    /* sehr hohe Noten: die Phase darf je Sample hoechstens um einen Durchlauf wachsen */
    const float top = MAX(v.dt, v.dt_target);
    if(c.pitch * top > 0.95f) c.pitch = 0.95f / top;
    switch(c.wave) {
    case MsWaveSine:
        for(size_t i = 0; i < n && v.active; i++)
            mix[i] += synth_sample(&v, &c, e, MsWaveSine);
        break;
    case MsWaveSquare:
        for(size_t i = 0; i < n && v.active; i++)
            mix[i] += synth_sample(&v, &c, e, MsWaveSquare);
        break;
    case MsWaveSaw:
        for(size_t i = 0; i < n && v.active; i++)
            mix[i] += synth_sample(&v, &c, e, MsWaveSaw);
        break;
    default:
        for(size_t i = 0; i < n && v.active; i++)
            mix[i] += synth_sample(&v, &c, e, MsWaveTriangle);
        break;
    }
    *voice = v;
}

/* ------------------------------------------------------------------ Bass */
/* DRIVE setzt sanft ein: bis DRIVE_FULL wird das verzerrte Signal eingeblendet. Vorher war schon Stufe 1 deutlich verzerrt */
#define DRIVE_FULL 48.0f
#define BASS_HOLD  0x7FFFFFFFu /* Tondauer bis zum naechsten Schritt (Slide) */

static void bass_note_on(MsEngine* e, uint8_t note, uint8_t flags, uint32_t gate) {
    BassVoice* b = &e->bass;
    const bool slide = b->tie && b->on; /* vorheriger Schritt gleitet hierher */
    if(!b->active) memset(b, 0, sizeof(BassVoice));
    b->dt_target = midi_to_hz(note) / SR;
    b->accent = (flags & MsBassAccent) != 0;
    b->tie = (flags & MsBassSlide) != 0;
    b->gate = b->tie ? BASS_HOLD : gate;
    if(!slide) {
        b->dt = b->dt_target;
        b->fenv = 1.0f;
        b->vca = 1.0f;
        if(b->accent) b->acc_c += (1.0f - b->acc_c) * 0.6f;
    }
    b->active = true;
    b->on = true;
}

static void bass_note_off(MsEngine* e) {
    e->bass.on = false;
    e->bass.tie = false;
}

static MS_HOT void bass_mix(MsEngine* e, float* mix, size_t n) {
    const MsParams* p = e->p;
    BassVoice b = e->bass;
    const float acc_now = b.accent ? (float)p->bass_acc / 127.0f : 0.0f;
    const float cut = (float)p->bass_cut / 127.0f, env = (float)p->bass_env / 127.0f,
                dec = (float)p->bass_dec / 127.0f, drv = (float)p->bass_drive / 127.0f;
    const float level = (float)p->bass_level / 127.0f * 0.62f;
    const float drive = 1.0f + drv * drv * 15.0f, make = 1.6f / (1.0f + 0.04f * drive);
    const float wet = MIN(1.0f, (float)p->bass_drive / 110.0f);
    const bool square = p->bass_wave != 0, dirty = p->bass_drive != 0;
    /* Decay 12 ms ... 0,8 s: ein Ton dauert nur rund 70 ms, die Wirkung muss darin liegen. Akzent verkuerzt etwas */
    const float tau = 0.012f * powf(2.0f, dec * 6.0f) * (1.0f - 0.35f * acc_now);
    /* 1 - 1/(tau * SR) statt exp(): bei diesen Zeiten auf 0,1 % gleich */
    const float kf = 1.0f - 1.0f / (tau * SR);
    const float kv = 1.0f - 1.0f / (1.6f * SR), kc = 1.0f - 1.0f / (0.16f * SR);
    const float ka = 1.0f / (0.0025f * SR), kg = 1.0f / (0.022f * SR);
    const float vol = 1.0f + 1.1f * acc_now;
    float r = (float)p->bass_res / 127.0f + 0.12f * acc_now;
    if(r > 1.0f) r = 1.0f;
    /* Eingang klein halten: im Begrenzer bleibt sonst kein Platz fuer die Resonanz. Ganz auf pfeift das Filter fast */
    const float k = 4.2f * r * (1.6f - 0.6f * r), in = 0.3f * (1.0f + 0.25f * k);
    while(n) {
        size_t m = MIN(n, (size_t)16); /* Filter jede Millisekunde nachstellen */
        if(b.on) m = MIN(m, b.gate);
        const float oct = 4.8f * cut + env * (5.5f * b.fenv * (1.0f + 0.3f * acc_now) - 0.8f) +
                          1.6f * acc_now * b.acc_c;
        float fc = 120.0f * powf(2.0f, oct);
        if(fc > 0.4f * SR) fc = 0.4f * SR;
        const float g = ms_tanf(PI_F * fc / SR), q = 1.0f / (1.0f + g), G = g * q;
        const float norm = 1.0f / (1.0f + k * G * G * G * G);
        const float target = b.on ? vol : 0.0f;
        for(size_t i = 0; i < m; i++) {
            b.dt += (b.dt_target - b.dt) * kg;
            const float ph = b.ph, dt = b.dt;
            float x;
            if(square) {
                x = (ph < 0.5f) ? 0.8f : -0.8f;
                x += 0.8f * poly_blep(ph, dt);
                x -= 0.8f * poly_blep((ph < 0.5f) ? ph + 0.5f : ph - 0.5f, dt);
            } else {
                x = 2.0f * ph - 1.0f - poly_blep(ph, dt);
            }
            b.ph += dt;
            if(b.ph >= 1.0f) b.ph -= 1.0f;
            /* Kette aus vier Tiefpaessen mit Gegenkopplung, Eingang weich begrenzt */
            const float fb = (((b.s1 * G + b.s2) * G + b.s3) * G + b.s4) * q;
            float u = (x * in - k * fb) * norm;
            if(u > 3.0f) u = 3.0f;
            if(u < -3.0f) u = -3.0f;
            u = u * (27.0f + u * u) / (27.0f + 9.0f * u * u);
            float v = (u - b.s1) * G, y = v + b.s1;
            b.s1 = y + v;
            v = (y - b.s2) * G, y = v + b.s2;
            b.s2 = y + v;
            v = (y - b.s3) * G, y = v + b.s3;
            b.s3 = y + v;
            v = (y - b.s4) * G, y = v + b.s4;
            b.s4 = y + v;
            b.fenv *= kf;
            b.vca *= kv;
            b.acc_c *= kc;
            b.amp += (target * b.vca - b.amp) * ka;
            y *= b.amp * 3.8f;
            if(dirty) {
                const float d = y * drive * 0.6f;
                y += (d / (1.0f + (d < 0.0f ? -d : d)) * make - y) * wet;
            }
            mix[i] += y * level;
        }
        mix += m;
        n -= m;
        if(b.on) {
            if(b.gate != BASS_HOLD) b.gate -= m;
            if(b.gate == 0) b.on = false;
        } else if(b.amp < 0.0005f) {
            b.active = false;
            break;
        }
    }
    e->bass = b;
}

/* ------------------------------------------------------------------ Sequencer */
static uint32_t step_samples(uint8_t bpm) {
    if(bpm < MS_BPM_MIN) bpm = MS_BPM_MIN;
    if(bpm > MS_BPM_MAX) bpm = MS_BPM_MAX;
    return (MS_SAMPLE_RATE * 15u) / bpm; /* Sechzehntel: 60 s / BPM / 4 */
}

static inline uint32_t rnd_next(MsEngine* e) {
    uint32_t x = e->noise;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    e->noise = x;
    return x;
}

/* Chaos-Zufall: zu Beginn jedes Takts eine Drum-Aenderung und manchmal eine neue Synth-Note.
 * Geaendert wird nur die Ueberlagerung (flip / chaos_notes), nie das eigentliche Pattern. */
static void chaos_mutate(MsEngine* e) {
    static const uint8_t scale[7] = {0, 3, 5, 7, 10, 12, 15}; /* Moll-Pentatonik */
    MsPattern* pat = e->pat;
    uint32_t r = rnd_next(e);
    const uint8_t t = (uint8_t)(r % 4u), st = (uint8_t)((r >> 8) % MS_STEPS);
    pat->flip[t][st] = !pat->flip[t][st];
    r = rnd_next(e);
    if(r & 1u) {
        const uint8_t sn = (uint8_t)((r >> 4) % MS_STEPS);
        const uint32_t k = (r >> 12) % 9u;
        pat->chaos_notes[sn] = (k >= 7u) ? MS_REST : (uint8_t)(48u + scale[k]);
    }
}

/* ------------------------------------------------------------------ MIDI OUT */
static MS_COLD void midi_out(MsEngine* e, uint8_t a, uint8_t b, uint8_t c, size_t n) {
    if(!e->midi) return;
    const uint8_t m[3] = {a, b, c};
    ms_midi_send(e->midi, e->pos, m, n);
}

static void midi_note(MsEngine* e, uint8_t ch, uint8_t note, bool on) {
    midi_out(e, (uint8_t)((on ? 0x90u : 0x80u) | ch), note, on ? MIDI_VEL : 0, 3);
}

static MS_COLD void midi_seq_off(MsEngine* e) {
    if(e->seq_out != MS_NO_NOTE) midi_note(e, e->p->midi_ch & 15u, e->seq_out, false);
    e->seq_out = MS_NO_NOTE;
}

static void midi_drums_off(MsEngine* e) {
    static const uint8_t dn[4] = {36, 38, 42, 39};
    for(uint8_t t = 0; t < 4; t++)
        if(e->drum_out & (1u << t)) midi_note(e, MIDI_DRUM_CH, dn[t], false);
    e->drum_out = 0;
}

static void seq_stop(MsEngine* e) {
    e->playing = false;
    e->step = -1;
    e->ext_run = false;
    e->ext_wait = false;
    bass_note_off(e);
    synth_note_off(e, KEY_SEQ);
    midi_seq_off(e);
    midi_drums_off(e);
}

static void seq_start(MsEngine* e, int8_t first_step) {
    e->step_len = step_samples(e->p->bpm);
    e->step = (int8_t)(first_step - 1);
    e->ab_next = 0; /* A+B beginnt mit A */
    e->countdown = 0;
    e->step_abs = UINT32_MAX; /* erster Schritt = 0 (gerade, liegt auf dem Clock-Raster) */
    e->playing = true;
}

static MS_COLD void seq_do_step(MsEngine* e) {
    const int8_t s = e->step;
    static const DrumType map[4] = {DrumKick, DrumSnare, DrumHat, DrumClap};
    if(s ==
       0) { /* Taktanfang: Pattern waehlen (Wechsel immer erst zum naechsten Takt, wie bei der TR-8) */
        uint8_t cur = e->p->pat_mode;
        if(cur >= MsPatAB) {
            cur = e->ab_next;
            /* wird gerade bearbeitet: dasselbe Pattern noch einmal (nicht beim allerersten Takt) */
            if(e->p->pat_hold && e->step_abs != 0u && e->step_abs != UINT32_MAX)
                cur = e->p->pat_playing & 1u;
            e->ab_next = cur ^ 1u;
        }
        e->pat = &e->pats[cur & 1u];
        e->p->pat_playing = cur & 1u;
    }
    if(s == 0 && e->p->chaos_on && e->p->chaos_random) chaos_mutate(e);
    static const uint8_t dn[4] = {36, 38, 42, 39}; /* GM-Drums: Kick, Snare, HiHat, Clap */
    midi_drums_off(e);
    for(size_t t = 0; t < 4; t++) {
        if(ms_step_heard(e->pat, e->p, t, s)) {
            const bool soft = e->pat->steps[t][s] == MsStepSoft;
            drum_trigger(e, map[t], soft ? SOFT_AMP : 1.0f);
            midi_out(e, 0x90u | MIDI_DRUM_CH, dn[t], soft ? MIDI_SOFT : MIDI_VEL, 3);
            e->drum_out |= (uint8_t)(1u << t);
        }
    }
    const uint8_t note = ms_note_heard(e->pat, e->p, s);
    if(note != MS_NO_NOTE) {
        synth_note_on(e, note, KEY_SEQ, false, false);
        e->seq_gate = (e->step_len * 4u) / 5u; /* Note klingt 80 % des Schritts */
        midi_seq_off(e);
        midi_note(e, e->p->midi_ch & 15u, note, true);
        e->seq_out = note;
    }
    const uint8_t bn = e->pat->bass[s];
    if(ms_bass_valid(bn) && !e->p->bass_mute)
        bass_note_on(e, bn, e->pat->bflag[s], (e->step_len * 3u) / 5u);
    else
        bass_note_off(e);
}

/* ------------------------------------------------------------------ MIDI IN */
/* Externe Clock: Schritt k (seit dem Start, gerade Zahl) gehoert hoerbar auf den Sample-Index pos.
 * Abweichung des eigenen Schrittanfangs teilweise ausgleichen, indem der laufende Schritt kuerzer/laenger wird. */
static void ext_align(MsEngine* e, uint32_t k, uint32_t pos) {
    if(!e->playing) return;
    if(k > e->step_abs) { /* eigener Sequencer liegt zurueck: naechsten Schritt sofort */
        e->countdown = 1;
        return;
    }
    if(e->step_abs - k >= 8u) return;
    const int32_t err = (int32_t)(e->step_pos[k & 7u] - pos); /* > 0: zu spaet */
    int32_t corr = (int32_t)((float)err * EXT_GAIN);
    const int32_t lim = (int32_t)e->step_len / 3;
    if(corr > lim) corr = lim;
    if(corr < -lim) corr = -lim;
    int32_t cd = (int32_t)e->countdown - corr;
    if(cd < 1) cd = 1;
    e->countdown = (uint32_t)cd;
}

static void midi_realtime(MsEngine* e, uint8_t b, uint32_t pos) {
    MsParams* p = e->p;
    if(p->midi_sync != MsSyncFollow) return;
    switch(b) {
    case 0xF8: { /* Clock */
        const uint32_t dt = pos - e->ext_prev;
        if(p->midi_clock_in && dt >= 20u && dt <= 4000u) {
            const float d = (float)dt;
            if(e->ext_t <= 0.0f || d > e->ext_t * 1.12f || d < e->ext_t * 0.89f)
                e->ext_t = d; /* Tempowechsel: sofort uebernehmen */
            else
                e->ext_t += (d - e->ext_t) * 0.08f;
        }
        e->ext_prev = pos;
        p->midi_clock_in = true;
        if(e->ext_wait) {
            e->ext_wait = false;
            e->ext_run = true;
            e->ext_n = 0;
            seq_start(e, (int8_t)(e->spp % MS_STEPS));
            if(e->ext_t > 0.0f) e->step_len = (uint32_t)(e->ext_t * 6.0f);
            e->step_pos[0] = e->blk_pos; /* Schritt 0 beginnt mit diesem Block */
            e->step = (int8_t)(e->spp % MS_STEPS);
            seq_do_step(e);
            e->countdown = e->step_len;
            e->step_abs = 0;
            ext_align(e, 0, pos);
        } else if(e->ext_run) {
            e->ext_n++;
            if(e->ext_n % 12u == 0u) ext_align(e, e->ext_n / 6u, pos);
        }
        break;
    }
    case 0xFA: /* Start */
        seq_stop(e);
        e->spp = 0;
        e->ext_wait = true;
        break;
    case 0xFB: /* Continue */
        seq_stop(e);
        e->ext_wait = true;
        break;
    case 0xFC: /* Stop */
        seq_stop(e);
        break;
    default:
        break;
    }
}

static int8_t rec_step(MsEngine* e, int32_t lag);
static MsPattern* rec_pattern(MsEngine* e);

static void midi_message(MsEngine* e, uint8_t st, uint8_t d0, uint8_t d1) {
    MsParams* p = e->p;
    const uint8_t ch = st & 0x0Fu, type = st & 0xF0u;
    if(st == 0xF2u) {
        e->spp = (uint16_t)(d0 | (d1 << 7));
        return;
    }
    if(type == 0x90u && d1 > 0u) {
        /* REC an: in das Pattern schreiben, auf den Schritt, der beim Empfang gerade hoerbar war */
        const int8_t rs = p->rec ? rec_step(e, (int32_t)(e->blk_pos - e->in_pos)) : -1;
        if(ch == (p->midi_ch & 15u)) {
            synth_note_on(e, d0, (uint8_t)(KEY_MIDI | d0), false, false);
            if(rs >= 0 && d0 >= 24u && d0 <= 96u) rec_pattern(e)->notes[rs] = d0;
        }
        if(ch == MIDI_DRUM_CH) {
            DrumType t;
            if(d0 == 35u || d0 == 36u)
                t = DrumKick;
            else if(d0 == 37u || d0 == 38u || d0 == 40u)
                t = DrumSnare;
            else if(d0 == 42u || d0 == 44u || d0 == 46u)
                t = DrumHat;
            else if(d0 == 39u)
                t = DrumClap;
            else
                return;
            drum_trigger(e, t, 0.3f + 0.7f * (float)d1 / 127.0f);
            if(rs >= 0) rec_pattern(e)->steps[t][rs] = true;
        }
        return;
    }
    if(ch != (p->midi_ch & 15u)) return;
    if(type == 0x80u || type == 0x90u) {
        synth_note_off(e, (uint8_t)(KEY_MIDI | d0));
    } else if(type == 0xB0u) {
        switch(d0) {
        case 7:
            p->volume = d1;
            break;
        case 71:
            p->resonance = d1;
            break;
        case 72:
            p->release = d1;
            break;
        case 73:
            p->attack = d1;
            break;
        case 74:
            p->filter = d1;
            break;
        case 120: /* All Sound Off */
        case 123: /* All Notes Off */
            for(size_t i = 0; i < MS_SYNTH_VOICES; i++)
                if(e->syn[i].key & KEY_MIDI) synth_note_off(e, e->syn[i].key);
            break;
        default:
            break;
        }
    } else if(type == 0xC0u) {
        if(d0 < MsPatModes) p->pat_mode = d0; /* Program 1/2/3 = Pattern A / B / A+B */
    }
}

static void midi_input(MsEngine* e) {
    uint8_t b;
    uint32_t pos;
    while(ms_midi_receive(e->midi, &b, &pos)) {
        if(b >= 0xF8u) {
            midi_realtime(e, b, pos);
            continue;
        }
        if(b & 0x80u) {
            e->in_sysex = (b == 0xF0u);
            e->in_n = 0;
            /* F0..F7 ausser Song Position haben hier keine Bedeutung */
            e->in_rs = (b < 0xF0u || b == 0xF2u) ? b : 0;
            continue;
        }
        if(e->in_sysex || !e->in_rs) continue;
        e->in_d[e->in_n++] = b;
        const uint8_t type = e->in_rs & 0xF0u;
        const uint8_t need = (type == 0xC0u || type == 0xD0u) ? 1u : 2u;
        if(e->in_n < need) continue;
        e->in_n = 0;
        e->in_pos = pos;
        midi_message(e, e->in_rs, e->in_d[0], e->in_d[1]);
        if(e->in_rs >= 0xF0u) e->in_rs = 0; /* kein Running Status fuer Systemmeldungen */
    }
    /* Clock bleibt aus: nach 0,5 s wieder eigenes Tempo */
    if(e->p->midi_clock_in && e->blk_pos - e->ext_prev > MS_SAMPLE_RATE / 2u) {
        e->p->midi_clock_in = false;
        e->ext_run = false;
    }
}

/* ------------------------------------------------------------------ Render */
static MS_COLD void handle_events(MsEngine* e) {
    MsEvent ev;
    e->pos = e->blk_pos;
    if(e->midi) midi_input(e);
    while(furi_message_queue_get(e->queue, &ev, 0) == FuriStatusOk) {
        switch(ev.type) {
        case MsEvNoteOn:
            synth_note_on(e, ev.a, KEY_LIVE, ev.b != 0, false);
            if(e->live_out != MS_NO_NOTE) midi_note(e, e->p->midi_ch & 15u, e->live_out, false);
            midi_note(e, e->p->midi_ch & 15u, ev.a, true);
            e->live_out = ev.a;
            break;
        case MsEvNoteOff:
            synth_note_off(e, KEY_LIVE);
            if(e->live_out != MS_NO_NOTE) midi_note(e, e->p->midi_ch & 15u, e->live_out, false);
            e->live_out = MS_NO_NOTE;
            break;
        case MsEvDrum:
            if(ev.a < 4) {
                static const uint8_t dn[4] = {36, 38, 42, 39};
                drum_trigger(e, (DrumType)ev.a, 1.0f);
                midi_note(e, MIDI_DRUM_CH, dn[ev.a], true);
                /* Note-Off: laeuft das Pattern, mit dem naechsten Schritt, sonst sofort */
                if(e->playing)
                    e->drum_out |= (uint8_t)(1u << ev.a);
                else
                    midi_note(e, MIDI_DRUM_CH, dn[ev.a], false);
            }
            break;
        case MsEvPlay:
            seq_start(e, 0);
            e->midi_start = (e->p->midi_sync == MsSyncSend);
            break;
        case MsEvPreview:
            synth_note_on(e, ev.a, KEY_PREV, false, false);
            e->prev_gate = MS_SAMPLE_RATE / 5u; /* 200 ms */
            break;
        case MsEvBass:
            e->bass.tie = false;
            bass_note_on(e, ev.a, ev.b & MsBassAccent, MS_SAMPLE_RATE / 6u);
            break;
        case MsEvDrumsOff:
            for(size_t i = 0; i < MS_DRUM_VOICES; i++)
                e->drums[i].active = false;
            break;
        case MsEvStop:
            if(e->playing && e->p->midi_sync == MsSyncSend) midi_out(e, 0xFC, 0, 0, 1);
            seq_stop(e);
            break;
        }
    }
}

/* ------------------------------------------------------------------ Chaos: Signale unterscheiden
 * Jedes erkannte Signal spielt einen Drum-Schlag plus einen kurzen Synth-Ton.
 * "dev" waehlt den Drum-Klang (welche Fernbedienung / welcher Sender), "cmd" die Tonhoehe (welche Taste).
 * Gleiches Signal -> immer gleicher Klang. Wiederholcodes (Taste gehalten) -> nur Drum, als Wirbel. */
static uint32_t fnv1a(uint32_t h, uint32_t v) {
    for(int i = 0; i < 4; i++) {
        h ^= (v >> (8 * i)) & 0xFFu;
        h *= 16777619u;
    }
    return h;
}

static void sig_play(MsEngine* e, uint32_t dev, uint32_t cmd, bool repeat) {
    static const uint8_t scale[7] = {
        0, 3, 5, 7, 10, 12, 15}; /* Moll-Pentatonik wie der Chaos-Zufall */
    /* jede Taste: eigener Drum-Klang, eigene Stimmung, eigener Ton; das Geraet faerbt alles mit */
    const uint32_t h = fnv1a(fnv1a(2166136261u, dev), cmd);
    const uint32_t key = h ^ (h >> 16);
    e->sig_drum = (uint8_t)(key % 4u);
    e->sig_semis = (int8_t)((int)((key >> 2) % 13u) - 6);
    drum_trigger_ex(e, e->sig_drum, repeat ? 0.6f : 0.9f, e->sig_semis);
    if(repeat) return;
    const uint8_t note = (uint8_t)(48u + scale[(key >> 6) % 7u] + 12u * ((key >> 9) % 2u));
    synth_note_on(e, note, KEY_CHAOS, false, true);
    e->chaos_gate = MS_SAMPLE_RATE / 3u; /* 330 ms */
}

static void sig_show(MsEngine* e, MsSigSource src, uint8_t proto, uint32_t addr, uint32_t cmd) {
    MsParams* p = e->p;
    p->sig_src = (uint8_t)src;
    p->sig_proto = proto;
    p->sig_addr = addr;
    p->sig_cmd = cmd;
    p->sig_seq++;
    FURI_LOG_D(
        TAG,
        "Signal src %u proto %u addr %lX cmd %lX",
        src,
        proto,
        (unsigned long)addr,
        (unsigned long)cmd);
}

static void ir_message(MsEngine* e, const InfraredMessage* m) {
    e->ir_burst_known = true;
    const uint32_t dev = fnv1a(fnv1a(2166136261u, m->protocol), m->address);
    sig_play(e, dev, m->command, m->repeat);
    if(!m->repeat) sig_show(e, MsSigIr, (uint8_t)m->protocol, m->address, m->command);
}

/* Burst ohne bekanntes Protokoll: Fingerabdruck aus den relativen Puls-/Pausenlaengen */
static void ir_raw_finish(MsEngine* e) {
    if(e->ir_raw_n < 8u) return;
    uint32_t t = 0xFFFFu;
    for(size_t i = 0; i < e->ir_raw_n; i++)
        if(e->ir_raw[i] < t) t = e->ir_raw[i];
    if(t == 0u) t = 1u;
    uint32_t h = 2166136261u;
    for(size_t i = 0; i < e->ir_raw_n; i++) {
        uint32_t q =
            (e->ir_raw[i] * 2u + t) / (2u * t); /* Vielfaches der kuerzesten Dauer, gerundet */
        if(q > 15u) q = 15u;
        h = fnv1a(h, q);
    }
    sig_play(e, h >> 16, h & 0xFFFFu, false);
    sig_show(e, MsSigIrRaw, 0, 0, h & 0xFFFFu);
}

static void ir_process(MsEngine* e) {
    while(e->ir_rr != e->ir_rw) {
        const uint16_t v = e->ir_ring[e->ir_rr & (IR_RING - 1u)];
        e->ir_rr = e->ir_rr + 1u;
        const bool level = (v & 0x8000u) != 0u;
        const uint32_t samples = v & 0x7FFFu;
        if(!level && samples * IR_US > 30000u) { /* lange Pause: naechster Burst beginnt */
            e->ir_burst = true;
            e->ir_burst_known = false;
            e->ir_raw_n = 0;
        } else if(e->ir_raw_n < IR_RAW_N) {
            e->ir_raw[e->ir_raw_n++] = (uint16_t)samples;
        }
        const InfraredMessage* m = infrared_decode(e->ir_dec, level, samples * IR_US);
        if(m) ir_message(e, m);
    }
}

/* Ruhe nach einem Burst: Protokolle mit variabler Laenge abschliessen, sonst Fingerabdruck */
static void ir_burst_end(MsEngine* e) {
    if(!e->ir_burst) return;
    e->ir_burst = false;
    const InfraredMessage* m = infrared_check_decoder_ready(e->ir_dec);
    if(m) ir_message(e, m);
    if(!e->ir_burst_known) ir_raw_finish(e);
}

/* Funk: Ende eines Pakets. Ein echter Sender wiederholt sein Paket mehrfach; erst wenn derselbe
 * Fingerabdruck zweimal hintereinander kommt, zaehlt er (zufaelliges Rauschen wiederholt sich nicht). */
static void rf_packet_end(MsEngine* e) {
    if(e->rf_n < RF_TAIL) {
        e->rf_n = 0;
        return;
    }
    uint32_t t = 0xFFFFFFFFu;
    for(size_t i = 0; i < RF_TAIL; i++) {
        const uint32_t d = e->rf_tail[i] & 0x7FFFFFFFu;
        if(d < t) t = d;
    }
    if(t >= RF_MIN_T_US) {
        uint32_t h = 2166136261u;
        for(uint32_t i = e->rf_n - RF_TAIL; i < e->rf_n; i++) { /* aelteste zuerst */
            const uint32_t v = e->rf_tail[i % RF_TAIL];
            uint32_t q = ((v & 0x7FFFFFFFu) * 2u + t) / (2u * t);
            if(q > 15u) q = 15u;
            h = fnv1a(h, q | ((v >> 27) & 0x10u));
        }
        const uint32_t window = (MS_SAMPLE_RATE * 3u) / 10u; /* 300 ms */
        if(h == e->rf_prev_hash && e->now - e->rf_prev_t < window) {
            const bool again = (h == e->rf_last_hash) &&
                               (e->now - e->rf_last_t < MS_SAMPLE_RATE / 4u);
            if(!again) {
                const bool held = (h == e->rf_last_hash) && (e->now - e->rf_last_t < window * 2u);
                sig_play(e, h >> 16, h & 0xFFFFu, held);
                if(!held) sig_show(e, MsSigRf, 0, 0, h & 0xFFFFu);
                e->rf_last_hash = h;
                e->rf_last_t = e->now;
            }
        }
        e->rf_prev_hash = h;
        e->rf_prev_t = e->now;
    }
    e->rf_n = 0;
}

static void rf_process(MsEngine* e) {
    MsRfRing* ring = &e->p->rf;
    uint32_t r = ring->r;
    const uint32_t w = ring->w;
    while(r != w) {
        const uint32_t v = ring->buf[r & (MS_RF_RING - 1u)];
        r++;
        const uint32_t d = v & 0x7FFFFFFFu;
        if(d >= RF_GAP_US) {
            rf_packet_end(e);
        } else if(d >= 20u) { /* Stoerspitzen ignorieren */
            e->rf_tail[e->rf_n % RF_TAIL] = v;
            e->rf_n++;
        }
    }
    ring->r = r;
}

/* Chaos-Auswertung je Block: IR- und Funksignale erkennen, Funkaktivitaet oeffnet das Filter */
static MS_COLD float chaos_block(MsEngine* e, size_t n) {
    MsParams* p = e->p;
    e->now += n;
    if(!p->chaos_on) {
        p->meter_ir = 0;
        p->meter_rf = 0;
        e->rf_act = 0.0f;
        e->ir_rr = e->ir_rw; /* Puffer leeren */
        p->rf.r = p->rf.w;
        e->rf_n = 0;
        return 0.0f;
    }
    /* Infrarot: Flanken dekodieren; 25 ms Ruhe beendet einen Burst */
    if(p->chaos_ir && e->ir_dec) ir_process(e);
    const uint32_t ir = e->ir_edges;
    if(ir != e->ir_seen) {
        e->ir_seen = ir;
        e->ir_quiet = 0;
        e->ir_meter = 1.0f;
    } else {
        if(e->ir_quiet < 0x40000000u) e->ir_quiet += n;
        e->ir_meter *= 0.97f;
        if(e->ir_dec && e->ir_quiet >= (MS_SAMPLE_RATE * 25u) / 1000u) ir_burst_end(e);
    }
    p->meter_ir = (uint8_t)(e->ir_meter * 100.0f);
    if(p->chaos_rf) {
        rf_process(e);
    } else {
        p->rf.r = p->rf.w;
        e->rf_n = 0;
    }
    /* Funk: Flanken pro Block, schneller gegen langsamen Mittelwert (gleichbleibendes Grundrauschen wird herausgerechnet) */
    float act = 0.0f;
    if(p->chaos_rf) {
        const uint32_t rf = p->rf_edges;
        const float d = (float)(rf - e->rf_seen);
        e->rf_seen = rf;
        e->rf_fast = e->rf_fast * 0.6f + d * 0.4f;
        e->rf_slow = e->rf_slow * 0.995f + d * 0.005f;
        /* Aenderung in beide Richtungen zaehlt: ein Sender verdraengt das Rauschen (andere Flankenrate) */
        act = 2.0f * (e->rf_fast - e->rf_slow) / (e->rf_slow + 4.0f);
        if(act < 0.0f) act = -act;
        if(act > 1.0f) act = 1.0f;
    }
    e->rf_act = e->rf_act * 0.9f + act * 0.1f;
    p->meter_rf = (uint8_t)(e->rf_act * 100.0f);
    return e->rf_act * ((float)p->chaos_depth / 127.0f);
}

static inline bool ms_tiny(float x) {
    return x < 1e-9f && x > -1e-9f;
}

/* Delay aus: Puffer nach und nach leeren */
static void dly_clear(MsEngine* e, int16_t* dly, size_t n) {
    for(size_t k = 0; k < n; k++)
        dly[(e->dly_w + k) & DLY_MASK] = 0;
    e->dly_clean += n;
}

/* LFO einen Block (4 ms) weiterstellen, Ergebnis -1..1. Im Takt haengt die Phase an der Sequencer-Position,
 * damit z. B. "1 bar" immer auf Schritt 1 beginnt; bei Stopp laeuft er im selben Tempo frei weiter. */
static MS_COLD float lfo_block(MsEngine* e, size_t n) {
    static const float steps[MS_LFO_RATES] = {
        64.0f, 32.0f, 16.0f, 8.0f, 4.0f, 2.0f, 4.0f / 3.0f, 1.0f};
    MsParams* p = e->p;
    float ph = e->lfo_ph;
    if(!p->lfo_sync) {
        ph += ms_lfo_hz(p->lfo_rate) * (float)n / SR;
    } else {
        const float period = steps[(p->lfo_rate >> 4) % MS_LFO_RATES];
        if(e->playing) {
            const uint32_t swing = (e->step_len * p->swing) / 381u;
            const uint32_t len = (e->step % 2 == 0) ? e->step_len + swing : e->step_len - swing;
            float rest = len ? (float)e->countdown / (float)len : 0.0f; /* Rest des Schritts */
            if(rest > 1.0f) rest = 1.0f;
            /* + 64: positiv auch direkt vor dem Taktwechsel (alle Perioden teilen 64 Schritte) */
            ph = (float)((e->step_abs + 1u) % 64u + 64u) - rest;
            ph /= period;
        } else {
            ph += (float)n / (period * (float)step_samples(p->bpm));
        }
    }
    ph -= (float)(int)ph;
    if(ph < e->lfo_ph) e->lfo_rnd = noise_next(e); /* neuer Durchgang */
    e->lfo_ph = ph;
    p->lfo_ph = (uint8_t)(ph * 255.0f);
    return ms_lfo_shape(p->lfo_wave, ph, e->lfo_rnd);
}

static MS_HOT void render_block(MsEngine* e, uint8_t* out, size_t n) {
    MsParams* p = e->p;
    const float rf_open = chaos_block(e, n);
    /* Hüllkurven-Koeffizienten (Potis wirken live) */
    RenderCoeffs* co = &e->co;
    const uint8_t attack = p->attack, decay = p->decay, sustain = p->sustain, release = p->release,
                  glide = p->glide, resonance = p->resonance, crush = p->crush;
    if(!co->valid || co->attack != attack || co->decay != decay || co->sustain != sustain ||
       co->release != release || co->glide != glide) {
        const float a = (float)attack / 127.0f, d = (float)decay / 127.0f,
                    r = (float)release / 127.0f;
        co->env.atk_inc = 1.0f / ((0.003f + a * a * 1.5f) * SR);
        co->env.dec_k = ms_expf(-1.0f / ((0.05f + d * d * 1.5f) * SR / 4.0f));
        co->env.sus = (float)sustain / 127.0f;
        co->env.rel_k = ms_expf(-1.0f / ((0.02f + r * r * 2.5f) * SR / 4.0f));
        const float gl = (float)glide / 127.0f;
        co->env.glide_k = glide ? 1.0f - ms_expf(-1.0f / ((0.005f + gl * gl * 0.6f) * SR)) : 1.0f;
        co->env.pluck_k = ms_expf(-1.0f / (0.12f * SR));
        co->attack = attack;
        co->decay = decay;
        co->sustain = sustain;
        co->release = release;
        co->glide = glide;
    }
    co->env.wave = p->wave;
    /* LFO: wirkt auf genau ein Ziel, Tiefe 0 kostet nichts */
    const uint8_t lfo_depth = p->lfo_depth, lfo_dest = p->lfo_dest;
    const float lfo_d = (float)lfo_depth / 127.0f;
    const float lfo = lfo_depth ? lfo_block(e, n) : 0.0f;
    /* Tonhoehe: quadratisch, damit feines Vibrato gut einstellbar ist; ganz auf = +-1 Oktave */
    co->env.pitch = (lfo_depth && lfo_dest == MsLfoPitch) ? powf(2.0f, lfo * lfo_d * lfo_d) : 1.0f;
    const float gain0 = e->lfo_gain;
    const float gain1 =
        (lfo_depth && lfo_dest == MsLfoVolume) ? 1.0f - lfo_d * (0.5f - 0.5f * lfo) : 1.0f;
    e->lfo_gain = gain1;
    /* ENV MOD: lauteste Synth-Stimme (Stand vom letzten Block) oeffnet das Filter, wie beim 303 */
    float env_now = 0.0f;
    for(size_t v = 0; v < MS_SYNTH_VOICES; v++)
        if(e->syn[v].active && e->syn[v].env > env_now) env_now = e->syn[v].env;
    e->env_follow = env_now;
    /* Master-Tiefpass (TPT-SVF): FILTER = Grenzfrequenz, RESONANCE = Resonanz */
    /* ENV MOD senkt die Grundfrequenz und laesst die Huellkurve darueber hinaus oeffnen (wirkt auch bei offenem FILTER) */
    const float em = (float)p->envmod / 127.0f;
    float fpos =
        (float)p->filter / 127.0f * (1.0f - 0.45f * em) + rf_open * 0.7f + em * env_now * 0.9f;
    if(lfo_depth && lfo_dest == MsLfoFilter) {
        fpos += lfo * lfo_d * 0.5f;
        if(fpos < 0.0f) fpos = 0.0f;
    }
    if(fpos > 1.0f) fpos = 1.0f;
    if(!co->valid || co->fpos != fpos || co->resonance != resonance) {
        float fc = 60.0f * powf(2.0f, fpos * 7.4f);
        if(fc > 0.42f * SR) fc = 0.42f * SR;
        const float q = 0.6f + ((float)resonance / 127.0f) * 9.0f;
        const float g = ms_tanf(PI_F * fc / SR), k = 1.0f / q;
        e->svf_a1 = 1.0f / (1.0f + g * (g + k));
        e->svf_a2 = g * e->svf_a1;
        e->svf_a3 = g * e->svf_a2;
        co->fpos = fpos;
        co->resonance = resonance;
    }
    const float vol = ((float)p->volume / 127.0f) * 0.9f;
    const bool ext = p->midi_sync == MsSyncFollow && p->midi_clock_in && e->ext_t > 0.0f;
    if(ext) { /* Tempo der externen Clock, BPM nur zur Anzeige */
        const float bpm = (float)MS_SAMPLE_RATE * 60.0f / (24.0f * e->ext_t);
        p->bpm = (uint8_t)CLAMP(bpm + 0.5f, (float)MS_BPM_MAX, (float)MS_BPM_MIN);
    }
    if(e->playing) e->step_len = ext ? (uint32_t)(e->ext_t * 6.0f) : step_samples(p->bpm);
    const bool clk_send = e->midi && p->midi_sync == MsSyncSend;
    const uint32_t clk_len = step_samples(p->bpm); /* gerades Raster fuer die Clock (ohne Swing) */
    /* Effekte: DRIVE, DELAY (taktsynchron), CRUSH */
    const uint8_t drive_p = p->drive;
    const float drive = 1.0f + ((float)drive_p / 127.0f) * ((float)drive_p / 127.0f) * 12.0f;
    static const uint8_t dly_steps[MS_DLY_TIMES] = {0, 1, 2, 3, 4};
    int16_t* const dly = e->dly; /* einmal je Block: die Oberflaeche darf den Puffer abmelden */
    uint32_t dly_d = 0;
    if(dly && p->dly_time > 0 && p->dly_time < MS_DLY_TIMES) {
        dly_d = step_samples(p->bpm) * dly_steps[p->dly_time];
        if(dly_d > DLY_N - 1u) dly_d = DLY_N - 1u;
    }
    const float dly_fb = ((float)p->dly_fb / 127.0f) * 0.85f;
    const float dly_mix = (float)p->dly_mix / 127.0f;
    /* CRUSH: ab 1 sofort hoerbar (5 Bit), bis 1 Bit und Abtastrate / 16 */
    if(!co->valid || co->crush != crush) {
        const float cr = (float)crush / 127.0f;
        co->crush_hold = (uint8_t)(1.0f + cr * cr * 15.0f);
        co->crush_q = crush ? 16.0f * powf(2.0f, -4.0f * cr) : 0.0f;
        co->crush = crush;
    }
    co->valid = true;
    /* SWING: gerade Schritte laenger, ungerade kuerzer (bis 2:1, Triolen-Shuffle) */
    const uint32_t swing_add = (e->step_len * p->swing) / 381u;

    /* Der Block zerfaellt in Abschnitte: Schritte, Notenenden und Clocks passieren nur am Anfang eines Abschnitts,
     * dazwischen rechnet jede Stimme und jede Stufe ihre eigene kurze Schleife. */
    float mix[MS_BLOCK];
    float nz[MS_BLOCK * 2]; /* Rauschen fuer alle Rausch-Stimmen des Abschnitts */
    for(size_t i = 0; i < n;) {
        e->pos = e->blk_pos + (uint32_t)i;
        if(e->playing) {
            if(e->countdown == 0) {
                e->step = (int8_t)((e->step + 1) % MS_STEPS);
                e->step_abs++;
                e->step_pos[e->step_abs & 7u] = e->pos;
                if(clk_send && (e->step_abs & 1u) == 0u) {
                    /* gerade Schritte liegen auf dem Clock-Raster: Clock hier ausrichten */
                    if(e->midi_start) midi_out(e, 0xFA, 0, 0, 1);
                    if(e->midi_start || e->clk_phase * 2u >= clk_len) midi_out(e, 0xF8, 0, 0, 1);
                    e->clk_phase = 0;
                    e->midi_start = false;
                }
                seq_do_step(e);
                e->countdown = (e->step % 2 == 0) ? e->step_len + swing_add :
                                                    e->step_len - swing_add;
            }
            e->countdown--;
            if(e->seq_gate && --e->seq_gate == 0) {
                synth_note_off(e, KEY_SEQ);
                midi_seq_off(e);
            }
        }
        if(clk_send) {
            e->clk_phase += 6u;
            if(e->clk_phase >= clk_len) {
                e->clk_phase -= clk_len;
                midi_out(e, 0xF8, 0, 0, 1);
            }
        }
        if(e->chaos_gate && --e->chaos_gate == 0) synth_note_off(e, KEY_CHAOS);
        if(e->prev_gate && --e->prev_gate == 0) synth_note_off(e, KEY_PREV);
        /* Samples bis zum naechsten Ereignis */
        size_t m = n - i;
        const bool playing = e->playing;
        if(playing) {
            m = MIN(m, e->countdown + 1u);
            if(e->seq_gate) m = MIN(m, e->seq_gate);
        }
        if(clk_send) m = MIN(m, e->clk_phase < clk_len ? (clk_len - e->clk_phase + 5u) / 6u : 1u);
        if(e->chaos_gate) m = MIN(m, e->chaos_gate);
        if(e->prev_gate) m = MIN(m, e->prev_gate);
        size_t noisy = 0; /* endet eine Rausch-Stimme, endet der Abschnitt (gleiche Rauschfolge) */
        for(size_t v = 0; v < MS_DRUM_VOICES; v++) {
            const DrumVoice* d = &e->drums[v];
            if(!d->active || !drum_noisy(d)) continue;
            noisy++;
            m = MIN(m, d->n < d->len ? d->len - d->n : 1u);
        }
        if(noisy) m = MIN(m, COUNT_OF(nz) / noisy);
        /* Zaehler ueber die uebrigen m - 1 Samples weiterstellen */
        const uint32_t skip = (uint32_t)m - 1u;
        if(playing) {
            e->countdown -= skip;
            if(e->seq_gate) e->seq_gate -= skip;
        }
        if(clk_send) e->clk_phase += 6u * skip;
        if(e->chaos_gate) e->chaos_gate -= skip;
        if(e->prev_gate) e->prev_gate -= skip;

        /* Stimmen */
        for(size_t k = 0; k < noisy * m; k++)
            nz[k] = noise_next(e);
        memset(mix, 0, m * sizeof(float));
        size_t nz_i = 0;
        bool silent = true;
        for(size_t v = 0; v < MS_DRUM_VOICES; v++) {
            DrumVoice* d = &e->drums[v];
            if(!d->active) continue;
            silent = false;
            drum_mix(e, d, mix, m, &nz[nz_i], noisy);
            if(drum_noisy(d)) nz_i++;
        }
        for(size_t v = 0; v < MS_SYNTH_VOICES; v++) {
            if(!e->syn[v].active) continue;
            synth_mix(e, &e->syn[v], &co->env, mix, m);
            silent = false;
        }
        if(e->bass.active) silent = false;
        /* Stille: keine Stimme, Filter ausgeklungen, kein Delay/Crush -> Ruhepegel ohne Rechnen */
        if(silent && !dly_d && !crush && ms_tiny(e->svf_ic1) && ms_tiny(e->svf_ic2)) {
            e->svf_ic1 = 0.0f;
            e->svf_ic2 = 0.0f;
            memset(&out[i], 128, m);
            if(dly && e->dly_clean < DLY_N) dly_clear(e, dly, m);
            e->dly_w += m;
            i += m;
            continue;
        }

        { /* Filter */
            const float a1 = e->svf_a1, a2 = e->svf_a2, a3 = e->svf_a3;
            float ic1 = e->svf_ic1, ic2 = e->svf_ic2;
            for(size_t k = 0; k < m; k++) {
                const float v3 = mix[k] - ic2;
                const float v1 = a1 * ic1 + a2 * v3;
                const float v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = 2.0f * v1 - ic1;
                ic2 = 2.0f * v2 - ic2;
                mix[k] = v2;
            }
            e->svf_ic1 = ic1;
            e->svf_ic2 = ic2;
        }
        /* Bass erst hier: er hat sein eigenes Filter, das Master-Filter wuerde dessen Wirkung verschlucken */
        if(e->bass.active) bass_mix(e, mix, m);
        if(drive_p) { /* Uebersteuerung mit Pegelausgleich */
            const float wet = MIN(1.0f, (float)drive_p / DRIVE_FULL);
            const float make = 1.6f / (1.0f + 0.04f * drive);
            for(size_t k = 0; k < m; k++) {
                const float x = mix[k] * drive;
                const float y = (x / (1.0f + (x < 0.0f ? -x : x))) * make;
                mix[k] = wet < 1.0f ? mix[k] + (y - mix[k]) * wet : y;
            }
        }
        if(dly_d) {
            float lp = e->dly_lp;
            for(size_t k = 0; k < m; k++) {
                const uint32_t w = e->dly_w + (uint32_t)k;
                const float d = (float)dly[(w - dly_d) & DLY_MASK] * (1.0f / 8192.0f);
                lp += (d - lp) * 0.45f; /* Hoehen in der Rueckkopplung leicht daempfen */
                float wv = mix[k] + lp * dly_fb;
                if(wv > 3.9f) wv = 3.9f;
                if(wv < -3.9f) wv = -3.9f;
                dly[w & DLY_MASK] = (int16_t)(wv * 8192.0f);
                mix[k] += d * dly_mix;
            }
            e->dly_lp = lp;
            e->dly_clean = 0;
        } else if(dly && e->dly_clean < DLY_N) {
            dly_clear(e, dly, m);
        }
        e->dly_w += m;
        if(crush) { /* Abtastrate und Aufloesung reduzieren */
            const float cq = co->crush_q;
            for(size_t k = 0; k < m; k++) {
                if(++e->crush_cnt >= co->crush_hold) {
                    e->crush_cnt = 0;
                    e->crush_hold = floorf(mix[k] * cq + 0.5f) / cq;
                }
                mix[k] = e->crush_hold;
            }
        }
        if(gain0 != 1.0f || gain1 != 1.0f) { /* Tremolo, ueber den Block gleitend (kein Knacken) */
            const float inc = (gain1 - gain0) / (float)n;
            float g = gain0 + inc * (float)i;
            for(size_t k = 0; k < m; k++) {
                g += inc;
                mix[k] *= g;
            }
        }
        for(size_t k = 0; k < m; k++) {
            float s = mix[k] * vol;
            /* weiche Begrenzung */
            if(s > 3.0f) s = 3.0f;
            if(s < -3.0f) s = -3.0f;
            s = s * (27.0f + s * s) / (27.0f + 9.0f * s * s);
            out[i + k] = (uint8_t)(128.0f + s * 127.0f);
        }
        i += m;
    }
}

static int32_t render_thread(void* context) {
    MsEngine* e = context;
    uint8_t block[MS_BLOCK];
    while(e->thread_run) {
        const uint32_t used = e->rb_w - e->rb_r;
        if(MS_RB_SIZE - used < MS_BLOCK) {
            /* schlafen, bis ein Block frei ist (statt jede Millisekunde nachzusehen) */
            const uint32_t missing = MS_BLOCK - (MS_RB_SIZE - used);
            furi_delay_tick(MAX(1u, missing * 1000u / MS_SAMPLE_RATE));
            continue;
        }
        e->blk_pos = e->rb_w;
        handle_events(e);
        render_block(e, block, MS_BLOCK);
        uint32_t w = e->rb_w;
        for(size_t i = 0; i < MS_BLOCK; i++)
            e->rb[(w + i) & RB_MASK] = block[i];
        e->dbg_n += MS_BLOCK;
        if(e->dbg_n >=
           MS_SAMPLE_RATE) { /* hoechstens einmal pro Sekunde, nur wenn Unterlaeufe dazukamen */
            if(e->underruns != e->dbg_underruns) {
                FURI_LOG_W(TAG, "Audio underruns: %lu", (unsigned long)e->underruns);
                e->dbg_underruns = e->underruns;
            }
            e->dbg_n = 0;
        }
        __DMB();
        e->rb_w = w + MS_BLOCK;
    }
    return 0;
}

/* ------------------------------------------------------------------ Interrupt */
static MS_HOT void audio_isr(void* context) {
    MsEngine* e = context;
    TIM_TypeDef* tim = (e->out == MsOutputShield) ? TIM1 : TIM16;
    if(!LL_TIM_IsActiveFlag_UPDATE(tim)) return;
    LL_TIM_ClearFlag_UPDATE(tim);
    int32_t value = 128;
    const uint32_t r = e->rb_r;
    if(r != e->rb_w) {
        value = e->rb[r & RB_MASK];
        e->rb_r = r + 1;
    } else {
        e->underruns++;
    }
    if(e->midi) ms_midi_isr(e->midi, r);
    /* Chaos: Rohsignale ohne Pufferverzoegerung dazumischen */
    const MsParams* p = e->p;
    if(p->chaos_on) {
        const int32_t d = p->chaos_depth >> 1; /* 0..63 von 128 */
        value = 128 + ((value - 128) * (256 - (int32_t)p->chaos_depth)) /
                          256; /* Platz fuer die Rohsignale */
        if(p->chaos_ir && p->ir_ready) {
            const bool ir = !furi_hal_gpio_read(&gpio_infrared_rx); /* aktiv low */
            if(e->ir_cnt < 0x7FFFu) e->ir_cnt++;
            if(ir != e->ir_prev) {
                /* abgelaufene Phase (Pegel + Dauer) an den Decoder im Render-Thread */
                const uint32_t w = e->ir_rw;
                if(w - e->ir_rr < IR_RING) {
                    e->ir_ring[w & (IR_RING - 1u)] =
                        (uint16_t)((e->ir_prev ? 0x8000u : 0u) | e->ir_cnt);
                    e->ir_rw = w + 1u;
                }
                e->ir_cnt = 0;
                e->ir_prev = ir;
                e->ir_edges++;
            }
            if(ir) value += d;
        }
        if(p->chaos_rf) value += p->rf_level ? (d >> 1) : -(d >> 1);
        if(value < 0) value = 0;
        if(value > 255) value = 255;
    }
    LL_TIM_OC_SetCompareCH1(tim, (uint32_t)value);
}

/* ------------------------------------------------------------------ API */
MsEngine* ms_engine_alloc(MsParams* params, MsPattern* patterns) {
    MsEngine* e = malloc(sizeof(MsEngine));
    memset(e, 0, sizeof(MsEngine));
    e->p = params;
    e->pats = patterns;
    e->pat = &patterns[0];
    e->step = -1;
    e->lfo_gain = 1.0f;
    e->seq_out = MS_NO_NOTE;
    e->live_out = MS_NO_NOTE;
    e->noise = furi_hal_random_get() | 1u; /* Startwert fuer Rauschen und Chaos-Zufall, nie 0 */
    for(size_t i = 0; i <= SINE_N; i++) {
        e->sine[i] = ms_sinf(2.0f * PI_F * (float)i / (float)SINE_N);
    }
    e->ir_dec = infrared_alloc_decoder();
    e->queue = furi_message_queue_alloc(32, sizeof(MsEvent));
    e->thread = furi_thread_alloc_ex("MsAudio", 2560, render_thread, e);
    furi_thread_set_priority(e->thread, FuriThreadPriorityHigh);
    return e;
}

void ms_engine_free(MsEngine* e) {
    ms_engine_stop(e);
    /* Samples vor der Warteschlange freigeben: ms_engine_load_sample schickt noch ein Ereignis */
    for(uint8_t t = 0; t < MS_TRACKS - 1; t++)
        ms_engine_load_sample(e, t, NULL);
    furi_thread_free(e->thread);
    furi_message_queue_free(e->queue);
    if(e->ir_dec) infrared_free_decoder(e->ir_dec);
    free(e->dly);
    free(e);
}

/* malloc bricht auf dem Flipper bei Speichermangel mit einem Absturz ab, deshalb vorher fragen.
 * MEM_RESERVE bleibt frei fuer Dateidialog und Log. */
static bool mem_ok(size_t n) {
    return memmgr_heap_get_max_free_block() > n + 64u && memmgr_get_free_heap() > n + MEM_RESERVE;
}

bool ms_engine_delay(MsEngine* e) {
    if(e->dly) return true;
    const size_t size = DLY_N * sizeof(int16_t);
    if(!mem_ok(size)) return false;
    int16_t* d = malloc(size);
    memset(d, 0, size);
    e->dly_clean = DLY_N;
    __DMB();
    e->dly = d;
    return true;
}

bool ms_engine_start(MsEngine* e, MsOutput output) {
    if(e->output_on) ms_engine_stop(e);
    e->out = output;

    /* Puffer halb mit Ruhepegel (Tastgrad 50 %) vorfuellen */
    e->rb_r = 0;
    for(size_t i = 0; i < MS_RB_SIZE / 2; i++)
        e->rb[i] = 128;
    e->rb_w = MS_RB_SIZE / 2;
    e->underruns = 0;
    e->dbg_n = 0;
    e->dbg_underruns = 0;

    e->thread_run = true;
    furi_thread_start(e->thread);

    if(output == MsOutputShield) {
        furi_hal_power_insomnia_enter(); /* kein STOP2-Schlaf, solange TIM1 laeuft */
        furi_hal_pwm_start(FuriHalPwmOutputIdTim1PA7, MS_PWM_FREQ, 50);
        LL_TIM_SetRepetitionCounter(TIM1, MS_PWM_REPEAT - 1u);
        LL_TIM_GenerateEvent_UPDATE(TIM1);
        LL_TIM_ClearFlag_UPDATE(TIM1);
        furi_hal_interrupt_set_isr(FuriHalInterruptIdTim1UpTim16, audio_isr, e);
        LL_TIM_EnableIT_UPDATE(TIM1);
    } else {
        if(!furi_hal_speaker_acquire(1000)) {
            FURI_LOG_E(TAG, "Speaker busy");
            e->thread_run = false;
            furi_thread_join(e->thread);
            return false;
        }
        furi_hal_speaker_start(1000.0f, 0.5f); /* Pin, Takt und Kanal einrichten */
        LL_TIM_DisableCounter(TIM16);
        LL_TIM_SetPrescaler(TIM16, 0);
        LL_TIM_SetAutoReload(TIM16, 255);
        LL_TIM_SetRepetitionCounter(TIM16, MS_PWM_REPEAT - 1u);
        LL_TIM_OC_SetCompareCH1(TIM16, 128);
        LL_TIM_OC_EnablePreload(
            TIM16, LL_TIM_CHANNEL_CH1); /* neuer Tastgrad erst ab naechster Periode */
        LL_TIM_GenerateEvent_UPDATE(TIM16);
        LL_TIM_ClearFlag_UPDATE(TIM16);
        furi_hal_interrupt_set_isr(FuriHalInterruptIdTim1UpTim16, audio_isr, e);
        LL_TIM_EnableIT_UPDATE(TIM16);
        LL_TIM_EnableCounter(TIM16);
    }
    e->output_on = true;
    return true;
}

void ms_engine_stop(MsEngine* e) {
    if(!e->output_on) return;
    TIM_TypeDef* tim = (e->out == MsOutputShield) ? TIM1 : TIM16;
    LL_TIM_DisableIT_UPDATE(tim);
    furi_hal_interrupt_set_isr(FuriHalInterruptIdTim1UpTim16, NULL, NULL);
    if(e->out == MsOutputShield) {
        furi_hal_pwm_stop(FuriHalPwmOutputIdTim1PA7);
        furi_hal_power_insomnia_exit();
    } else {
        furi_hal_speaker_stop();
        furi_hal_speaker_release();
    }
    e->thread_run = false;
    furi_thread_join(e->thread);
    e->output_on = false;
    /* Testhilfe: Pufferunterlaeufe seit dem Start (0 = Klangerzeugung immer rechtzeitig), im CLI per "log" sichtbar */
    FURI_LOG_I(
        TAG,
        "Output stopped (%s), underruns: %lu",
        (e->out == MsOutputShield) ? "Shield PA7" : "internal speaker",
        (unsigned long)e->underruns);
}

void ms_engine_send(MsEngine* e, MsEventType type, uint8_t a, uint8_t b) {
    MsEvent ev = {.type = type, .a = a, .b = b};
    furi_message_queue_put(e->queue, &ev, 0);
}

/* Hoerbare Sequencer-Position: Render-Position minus Pufferfuellstand (Latenz).
 * Liefert Schritt und Position im Schritt (Samples). */
/* Position im Pattern, die lag Samples vor der gerade berechneten Stelle liegt */
static bool pos_back(MsEngine* e, int32_t lag, int32_t* step, int32_t* pos, int32_t* len) {
    if(!e->playing || e->step < 0) return false;
    const int32_t l = (int32_t)e->step_len;
    if(l <= 0) return false;
    const int32_t total = l * MS_STEPS;
    int32_t abs_pos = (int32_t)e->step * l + (l - (int32_t)e->countdown) - lag;
    abs_pos %= total;
    if(abs_pos < 0) abs_pos += total;
    *step = abs_pos / l;
    *pos = abs_pos % l;
    *len = l;
    return true;
}

static bool audible_pos(MsEngine* e, int32_t* step, int32_t* pos, int32_t* len) {
    return pos_back(e, (int32_t)(e->rb_w - e->rb_r), step, pos, len);
}

/* Aufnahme: naechstgelegener Schritt (erste Haelfte = dieser, zweite Haelfte = naechster) */
static int8_t rec_step(MsEngine* e, int32_t lag) {
    int32_t st, pos, len;
    if(!pos_back(e, lag, &st, &pos, &len)) return -1;
    return (pos < len / 2) ? (int8_t)st : (int8_t)((st + 1) % MS_STEPS);
}

/* Pattern, in das aufgenommen wird: wie die Bearbeitung in main.c (A, B oder das gerade laufende) */
static MsPattern* rec_pattern(MsEngine* e) {
    const uint8_t m = e->p->pat_mode;
    return &e->pats[(m < MsPatAB ? m : e->p->pat_playing) & 1u];
}

int8_t ms_engine_current_step(MsEngine* e) {
    int32_t st, pos, len;
    return audible_pos(e, &st, &pos, &len) ? (int8_t)st : -1;
}

void ms_engine_set_midi(MsEngine* e, MsMidi* midi) {
    e->midi = midi;
}

bool ms_engine_is_playing(MsEngine* e) {
    return e->playing;
}

uint32_t ms_engine_underruns(MsEngine* e) {
    return e->underruns;
}

/* Fuer die Aufnahme: Schritt, auf den ein Anschlag jetzt gerundet wird (aktueller oder naechster). */
int8_t ms_engine_record_step(MsEngine* e, uint32_t ago_ms) {
    return rec_step(e, (int32_t)(e->rb_w - e->rb_r + ago_ms * MS_SAMPLE_RATE / 1000u));
}

/* ------------------------------------------------------------------ Samples (WAV von der SD-Karte) */
typedef struct {
    File* f;
    uint16_t ch, bits;
    uint32_t rate, frames, data_off;
    uint8_t buf[512];
    uint32_t buf_n, buf_i;
} WavReader;

static bool wav_read_exact(File* f, void* dst, uint32_t n) {
    return storage_file_read(f, dst, n) == n;
}

static uint32_t le32(const uint8_t* b) {
    return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) |
           ((uint32_t)b[3] << 24);
}

static uint16_t le16(const uint8_t* b) {
    return (uint16_t)(b[0] | (b[1] << 8));
}

/* RIFF-Kopf lesen; danach steht die Datei am Anfang der Audiodaten */
static const char* wav_open(WavReader* w) {
    uint8_t h[16];
    if(!wav_read_exact(w->f, h, 12) || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4))
        return "Not a WAV file";
    bool fmt_ok = false;
    for(int guard = 0; guard < 32; guard++) {
        if(!wav_read_exact(w->f, h, 8)) break;
        const uint32_t size = le32(h + 4);
        const uint64_t next = storage_file_tell(w->f) + size + (size & 1u);
        if(!memcmp(h, "fmt ", 4)) {
            if(size < 16 || !wav_read_exact(w->f, h, 16)) return "Bad WAV header";
            const uint16_t fmt = le16(h);
            w->ch = le16(h + 2);
            w->rate = le32(h + 4);
            w->bits = le16(h + 14);
            if(fmt != 1 && fmt != 0xFFFE) return "WAV must be PCM";
            if((w->bits != 8 && w->bits != 16) || w->ch < 1 || w->ch > 2)
                return "Only 8/16 bit mono/stereo";
            if(w->rate < 4000 || w->rate > 96000) return "Unusual sample rate";
            fmt_ok = true;
        } else if(!memcmp(h, "data", 4)) {
            if(!fmt_ok) return "Bad WAV header";
            w->data_off = (uint32_t)storage_file_tell(w->f);
            w->frames = size / (w->ch * (w->bits / 8u));
            return w->frames > 1 ? NULL : "WAV is empty";
        }
        if(!storage_file_seek(w->f, (uint32_t)next, true)) break;
    }
    return "No audio data";
}

static bool wav_rewind(WavReader* w) {
    w->buf_n = 0;
    w->buf_i = 0;
    return storage_file_seek(w->f, w->data_off, true);
}

/* naechster Frame als -1..1 (Stereo gemittelt) */
static bool wav_frame(WavReader* w, float* out) {
    const uint32_t bytes = w->ch * (w->bits / 8u);
    if(w->buf_i + bytes > w->buf_n) {
        const uint32_t keep = w->buf_n - w->buf_i;
        memmove(w->buf, w->buf + w->buf_i, keep);
        const uint32_t want = (sizeof(w->buf) - keep) / bytes * bytes;
        const uint16_t got = storage_file_read(w->f, w->buf + keep, (uint16_t)want);
        w->buf_n = keep + got;
        w->buf_i = 0;
        if(w->buf_n < bytes) return false;
    }
    const uint8_t* b = w->buf + w->buf_i;
    w->buf_i += bytes;
    float s = 0.0f;
    for(uint16_t c = 0; c < w->ch; c++) {
        if(w->bits == 8)
            s += ((float)b[c] - 128.0f) * (1.0f / 128.0f);
        else
            s += (float)(int16_t)le16(b + 2u * c) * (1.0f / 32768.0f);
    }
    *out = s / (float)w->ch;
    return true;
}

const char* ms_engine_load_sample(MsEngine* e, uint8_t track, const char* path) {
    if(track >= MS_TRACKS - 1) return "Bad track";
    MsParams* p = e->p;
    /* altes Sample abmelden: erst Laenge 0, dann laufende Drum-Stimmen beenden, dann freigeben */
    int8_t* old = (int8_t*)p->smp[track];
    if(old) {
        p->smp_len[track] = 0;
        ms_engine_send(e, MsEvDrumsOff, 0, 0);
        furi_delay_ms(40); /* Render-Thread arbeitet alle 4 ms seine Ereignisse ab */
        p->smp[track] = NULL;
        free(old);
    }
    if(!path) return NULL;

    uint32_t used = 0;
    for(uint8_t t = 0; t < MS_TRACKS - 1; t++)
        used += p->smp_len[t];

    Storage* st = furi_record_open(RECORD_STORAGE);
    WavReader* w = malloc(sizeof(WavReader));
    memset(w, 0, sizeof(WavReader));
    w->f = storage_file_alloc(st);
    const char* err = NULL;
    int8_t* data = NULL;
    uint32_t out_len = 0;
    if(!storage_file_open(w->f, path, FSAM_READ, FSOM_OPEN_EXISTING)) {
        err = "Cannot open file";
    } else {
        err = wav_open(w);
    }
    if(!err) {
        const float step = (float)w->rate / SR; /* Quell-Frames je Ziel-Sample */
        out_len = (uint32_t)((float)(w->frames - 1u) / step) + 1u;
        if(out_len > MS_SMP_MAX_LEN) out_len = MS_SMP_MAX_LEN;
        const uint32_t src_need = MIN(w->frames, (uint32_t)((float)out_len * step) + 2u);
        if(used + out_len + 1u > MS_SMP_BUDGET) {
            err = "Sample memory full";
        } else {
            if(!mem_ok(out_len + 1u) && e->dly && (!p->dly_time || !p->dly_mix)) {
                /* unhoerbares Delay gibt seinen Speicher ab */
                int16_t* d = e->dly;
                e->dly = NULL;
                furi_delay_ms(40);
                free(d);
            }
            if(mem_ok(out_len + 1u))
                data = malloc(out_len + 1u); /* +1: Schutz-Sample fuer die Interpolation */
            else
                err = "Not enough memory";
        }
        /* Durchgang 1: Spitzenwert (Normalisieren auf volle 8 Bit) */
        float peak = 0.0f;
        if(!err && wav_rewind(w)) {
            float x;
            for(uint32_t i = 0; i < src_need && wav_frame(w, &x); i++) {
                const float a = x < 0.0f ? -x : x;
                if(a > peak) peak = a;
            }
        }
        if(!err && peak < 0.001f) err = "WAV is silent";
        /* Durchgang 2: auf 15.625 Hz umrechnen (linear interpoliert) */
        if(!err && wav_rewind(w)) {
            const float gain = 127.0f / peak;
            float prev = 0.0f, cur = 0.0f, t = 0.0f;
            uint32_t k = 0;
            for(uint32_t i = 0; i < src_need && k < out_len; i++) {
                if(!wav_frame(w, &cur)) break;
                if(i == 0) {
                    prev = cur;
                    data[k++] = (int8_t)(cur * gain);
                    t = step;
                    continue;
                }
                while(t <= (float)i && k < out_len) {
                    const float fr = t - (float)(i - 1u);
                    float v = (prev + (cur - prev) * fr) * gain;
                    if(v > 127.0f) v = 127.0f;
                    if(v < -127.0f) v = -127.0f;
                    data[k++] = (int8_t)v;
                    t += step;
                }
                prev = cur;
            }
            out_len = k;
            if(out_len < 2) err = "WAV too short";
        }
    }
    storage_file_close(w->f);
    storage_file_free(w->f);
    free(w);
    furi_record_close(RECORD_STORAGE);
    if(err) {
        free(data);
        return err;
    }
    data[out_len] = 0;
    p->smp[track] = data;
    __DMB();
    p->smp_len[track] = out_len;
    FURI_LOG_I(TAG, "Sample track %u: %s, %lu samples", track, path, (unsigned long)out_len);
    return NULL;
}
