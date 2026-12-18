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

#define TAG     "MsAudio"
#define RB_MASK (MS_RB_SIZE - 1u)
#define SINE_N  256
#define SR      ((float)MS_SAMPLE_RATE)
#define PI_F    MS_PI

#define KEY_LIVE 1
#define KEY_SEQ  2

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
} DrumType;

typedef struct {
    bool active;
    DrumType type;
    uint32_t n, len;
    float amp, env_a, env_b, k_a, k_b, pitch_env, k_p, ph;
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
    float ph, dt, env, tri;
    EnvStage stage;
} SynthVoice;

struct MsEngine {
    MsParams* p;
    MsPattern* pat;
    MsOutput out;
    bool output_on;

    /* Ringpuffer: rb_w schreibt nur der Render-Thread, rb_r nur der Interrupt */
    uint8_t rb[MS_RB_SIZE];
    volatile uint32_t rb_r;
    volatile uint32_t rb_w;
    volatile uint32_t underruns;

    FuriThread* thread;
    volatile bool thread_run;
    FuriMessageQueue* queue;

    DrumVoice drums[MS_DRUM_VOICES];
    SynthVoice syn[MS_SYNTH_VOICES];
    uint32_t voice_age;
    float svf_ic1, svf_ic2, svf_a1, svf_a2, svf_a3;
    uint32_t noise;
    float sine[SINE_N + 1];

    volatile bool playing;
    volatile int8_t step;
    volatile uint32_t countdown;
    volatile uint32_t step_len;
    uint32_t seq_gate;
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
static void drum_trigger(MsEngine* e, DrumType type, float amp) {
    /* freie Stimme suchen, sonst die am weitesten fortgeschrittene ersetzen */
    DrumVoice* v = &e->drums[0];
    for(size_t i = 0; i < MS_DRUM_VOICES; i++) {
        if(!e->drums[i].active) {
            v = &e->drums[i];
            break;
        }
        if(e->drums[i].n > v->n) v = &e->drums[i];
    }
    /* RELEASE-Poti verlaengert/verkuerzt das Ausklingen (Faktor 0,35 ... 2,55) */
    const float ds = 0.35f + ((float)e->p->release / 127.0f) * 2.2f;
    memset(v, 0, sizeof(DrumVoice));
    v->active = true;
    v->type = type;
    v->amp = amp;
    v->env_a = 1.0f;
    v->env_b = 1.0f;
    switch(type) {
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
        bq_set(&v->flt, BqHighpass, 1500.0f, 0.7f);
        break;
    case DrumHat:
        v->len = (uint32_t)(0.25f * ds * SR);
        v->k_b = ms_expf(-1.0f / (0.035f * ds * SR));
        bq_set(&v->flt, BqHighpass, 5000.0f, 0.7f);
        break;
    case DrumClap:
        v->len = (uint32_t)(0.6f * ds * SR);
        v->k_b = ms_expf(-1.0f / (0.13f * ds * SR));
        v->k_a = ms_expf(-1.0f / (0.004f * SR)); /* Abklingen eines Bursts */
        v->env_b = 0.8f;
        bq_set(&v->flt, BqBandpass, 1200.0f, 1.4f);
        break;
    }
}

static float drum_sample(MsEngine* e, DrumVoice* v) {
    float y = 0.0f;
    switch(v->type) {
    case DrumKick: {
        const float f = 50.0f + 110.0f * v->pitch_env;
        v->pitch_env *= v->k_p;
        v->ph += f / SR;
        if(v->ph >= 1.0f) v->ph -= 1.0f;
        y = sine_lookup(e, v->ph) * v->env_a * 1.1f;
        v->env_a *= v->k_a;
        break;
    }
    case DrumSnare:
        v->ph += 185.0f / SR;
        if(v->ph >= 1.0f) v->ph -= 1.0f;
        y = sine_lookup(e, v->ph) * v->env_a * 0.55f + bq_run(&v->flt, noise_next(e)) * v->env_b * 0.75f;
        v->env_a *= v->k_a;
        v->env_b *= v->k_b;
        break;
    case DrumHat:
        y = bq_run(&v->flt, noise_next(e)) * v->env_b * 0.7f;
        v->env_b *= v->k_b;
        break;
    case DrumClap: {
        const uint32_t burst = (uint32_t)(0.01f * SR);
        float env;
        if(v->n < 3 * burst) {
            if(v->n % burst == 0) v->env_a = 1.0f; /* neuer Burst */
            env = v->env_a;
            v->env_a *= v->k_a;
        } else {
            env = v->env_b;
            v->env_b *= v->k_b;
        }
        y = bq_run(&v->flt, noise_next(e)) * env * 1.6f;
        break;
    }
    }
    v->n++;
    if(v->n >= v->len) v->active = false;
    return y * v->amp;
}

/* ------------------------------------------------------------------ Synth */
static float midi_to_hz(uint8_t note) {
    return 440.0f * powf(2.0f, ((float)note - 69.0f) / 12.0f);
}

static void synth_note_on(MsEngine* e, uint8_t note, uint8_t key, bool legato) {
    /* Legato: laufende Stimme derselben Taste nur umstimmen (Tonhoehe aendern ohne neuen Anschlag) */
    for(size_t i = 0; i < MS_SYNTH_VOICES; i++) {
        SynthVoice* v = &e->syn[i];
        if(v->active && v->key == key && v->stage != StageRelease) {
            if(legato) {
                v->note = note;
                v->dt = midi_to_hz(note) / SR;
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
    v->dt = midi_to_hz(note) / SR;
    v->stage = StageAttack;
}

static void synth_note_off(MsEngine* e, uint8_t key) {
    for(size_t i = 0; i < MS_SYNTH_VOICES; i++) {
        SynthVoice* v = &e->syn[i];
        if(v->active && v->key == key && v->stage != StageRelease) {
            v->stage = StageRelease;
            v->key = 0;
        }
    }
}

typedef struct {
    float atk_inc, dec_k, sus, rel_k;
    uint8_t wave;
} EnvCoeffs;

static float synth_sample(SynthVoice* v, const EnvCoeffs* c, const MsEngine* e) {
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
    const float p = v->ph, dt = v->dt;
    float x;
    switch(c->wave) {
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

/* ------------------------------------------------------------------ Sequencer */
static uint32_t step_samples(uint8_t bpm) {
    if(bpm < MS_BPM_MIN) bpm = MS_BPM_MIN;
    if(bpm > MS_BPM_MAX) bpm = MS_BPM_MAX;
    return (MS_SAMPLE_RATE * 15u) / bpm; /* Sechzehntel: 60 s / BPM / 4 */
}

static void seq_do_step(MsEngine* e) {
    const int8_t s = e->step;
    static const DrumType map[4] = {DrumKick, DrumSnare, DrumHat, DrumClap};
    for(size_t t = 0; t < 4; t++) {
        if(e->pat->steps[t][s]) drum_trigger(e, map[t], 1.0f);
    }
    const uint8_t note = e->pat->notes[s];
    if(note != MS_NO_NOTE) {
        synth_note_on(e, note, KEY_SEQ, false);
        e->seq_gate = (e->step_len * 4u) / 5u; /* Note klingt 80 % des Schritts */
    }
}

/* ------------------------------------------------------------------ Render */
static void handle_events(MsEngine* e) {
    MsEvent ev;
    while(furi_message_queue_get(e->queue, &ev, 0) == FuriStatusOk) {
        switch(ev.type) {
        case MsEvNoteOn:
            synth_note_on(e, ev.a, KEY_LIVE, ev.b != 0);
            break;
        case MsEvNoteOff:
            synth_note_off(e, KEY_LIVE);
            break;
        case MsEvDrum:
            if(ev.a < 4) drum_trigger(e, (DrumType)ev.a, 1.0f);
            break;
        case MsEvPlay:
            e->step_len = step_samples(e->p->bpm);
            e->step = -1;
            e->countdown = 0;
            e->playing = true;
            break;
        case MsEvStop:
            e->playing = false;
            e->step = -1;
            synth_note_off(e, KEY_SEQ);
            break;
        }
    }
}

static void render_block(MsEngine* e, uint8_t* out, size_t n) {
    const MsParams* p = e->p;
    /* Hüllkurven-Koeffizienten (Potis wirken live) */
    EnvCoeffs c;
    const float a = (float)p->attack / 127.0f, d = (float)p->decay / 127.0f, r = (float)p->release / 127.0f;
    c.atk_inc = 1.0f / ((0.003f + a * a * 1.5f) * SR);
    c.dec_k = ms_expf(-1.0f / ((0.05f + d * d * 1.5f) * SR / 4.0f));
    c.sus = (float)p->sustain / 127.0f;
    c.rel_k = ms_expf(-1.0f / ((0.02f + r * r * 2.5f) * SR / 4.0f));
    c.wave = p->wave;
    /* Master-Tiefpass (TPT-SVF): FILTER = Grenzfrequenz, RESONANCE = Resonanz */
    float fc = 60.0f * powf(2.0f, ((float)p->filter / 127.0f) * 7.4f);
    if(fc > 0.42f * SR) fc = 0.42f * SR;
    const float q = 0.6f + ((float)p->resonance / 127.0f) * 9.0f;
    const float g = ms_tanf(PI_F * fc / SR), k = 1.0f / q;
    e->svf_a1 = 1.0f / (1.0f + g * (g + k));
    e->svf_a2 = g * e->svf_a1;
    e->svf_a3 = g * e->svf_a2;
    const float vol = ((float)p->volume / 127.0f) * 0.9f;
    if(e->playing) e->step_len = step_samples(p->bpm);

    for(size_t i = 0; i < n; i++) {
        if(e->playing) {
            if(e->countdown == 0) {
                e->step = (int8_t)((e->step + 1) % MS_STEPS);
                seq_do_step(e);
                e->countdown = e->step_len;
            }
            e->countdown--;
            if(e->seq_gate && --e->seq_gate == 0) synth_note_off(e, KEY_SEQ);
        }
        float s = 0.0f;
        for(size_t v = 0; v < MS_DRUM_VOICES; v++)
            if(e->drums[v].active) s += drum_sample(e, &e->drums[v]);
        for(size_t v = 0; v < MS_SYNTH_VOICES; v++)
            if(e->syn[v].active) s += synth_sample(&e->syn[v], &c, e);
        /* Filter */
        const float v3 = s - e->svf_ic2;
        const float v1 = e->svf_a1 * e->svf_ic1 + e->svf_a2 * v3;
        const float v2 = e->svf_ic2 + e->svf_a2 * e->svf_ic1 + e->svf_a3 * v3;
        e->svf_ic1 = 2.0f * v1 - e->svf_ic1;
        e->svf_ic2 = 2.0f * v2 - e->svf_ic2;
        s = v2 * vol;
        /* weiche Begrenzung */
        if(s > 3.0f) s = 3.0f;
        if(s < -3.0f) s = -3.0f;
        s = s * (27.0f + s * s) / (27.0f + 9.0f * s * s);
        out[i] = (uint8_t)(128.0f + s * 127.0f);
    }
}

static int32_t render_thread(void* context) {
    MsEngine* e = context;
    uint8_t block[MS_BLOCK];
    while(e->thread_run) {
        const uint32_t used = e->rb_w - e->rb_r;
        if(MS_RB_SIZE - used < MS_BLOCK) {
            furi_delay_tick(1);
            continue;
        }
        handle_events(e);
        render_block(e, block, MS_BLOCK);
        uint32_t w = e->rb_w;
        for(size_t i = 0; i < MS_BLOCK; i++) {
            e->rb[(w + i) & RB_MASK] = block[i];
        }
        __DMB();
        e->rb_w = w + MS_BLOCK;
    }
    return 0;
}

/* ------------------------------------------------------------------ Interrupt */
static void audio_isr(void* context) {
    MsEngine* e = context;
    TIM_TypeDef* tim = (e->out == MsOutputShield) ? TIM1 : TIM16;
    if(!LL_TIM_IsActiveFlag_UPDATE(tim)) return;
    LL_TIM_ClearFlag_UPDATE(tim);
    uint32_t value = 128;
    const uint32_t r = e->rb_r;
    if(r != e->rb_w) {
        value = e->rb[r & RB_MASK];
        e->rb_r = r + 1;
    } else {
        e->underruns++;
    }
    LL_TIM_OC_SetCompareCH1(tim, value);
}

/* ------------------------------------------------------------------ API */
MsEngine* ms_engine_alloc(MsParams* params, MsPattern* pattern) {
    MsEngine* e = malloc(sizeof(MsEngine));
    memset(e, 0, sizeof(MsEngine));
    e->p = params;
    e->pat = pattern;
    e->step = -1;
    e->noise = 0x12345678u;
    for(size_t i = 0; i <= SINE_N; i++) {
        e->sine[i] = ms_sinf(2.0f * PI_F * (float)i / (float)SINE_N);
    }
    e->queue = furi_message_queue_alloc(32, sizeof(MsEvent));
    e->thread = furi_thread_alloc_ex("MsAudio", 2048, render_thread, e);
    furi_thread_set_priority(e->thread, FuriThreadPriorityHigh);
    return e;
}

void ms_engine_free(MsEngine* e) {
    ms_engine_stop(e);
    furi_thread_free(e->thread);
    furi_message_queue_free(e->queue);
    free(e);
}

bool ms_engine_start(MsEngine* e, MsOutput output) {
    if(e->output_on) ms_engine_stop(e);
    e->out = output;

    /* Puffer halb mit Ruhepegel (Tastgrad 50 %) vorfuellen */
    e->rb_r = 0;
    for(size_t i = 0; i < MS_RB_SIZE / 2; i++) e->rb[i] = 128;
    e->rb_w = MS_RB_SIZE / 2;
    e->underruns = 0;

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
            FURI_LOG_E(TAG, "Lautsprecher belegt");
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
        LL_TIM_OC_EnablePreload(TIM16, LL_TIM_CHANNEL_CH1); /* neuer Tastgrad erst ab naechster Periode */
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
}

void ms_engine_send(MsEngine* e, MsEventType type, uint8_t a, uint8_t b) {
    MsEvent ev = {.type = type, .a = a, .b = b};
    furi_message_queue_put(e->queue, &ev, 0);
}

/* Hoerbare Sequencer-Position: Render-Position minus Pufferfuellstand (Latenz).
 * Liefert Schritt und Position im Schritt (Samples). */
static bool audible_pos(MsEngine* e, int32_t* step, int32_t* pos, int32_t* len) {
    if(!e->playing || e->step < 0) return false;
    const int32_t l = (int32_t)e->step_len;
    if(l <= 0) return false;
    const int32_t lag = (int32_t)(e->rb_w - e->rb_r);
    const int32_t total = l * MS_STEPS;
    int32_t abs_pos = (int32_t)e->step * l + (l - (int32_t)e->countdown) - lag;
    abs_pos %= total;
    if(abs_pos < 0) abs_pos += total;
    *step = abs_pos / l;
    *pos = abs_pos % l;
    *len = l;
    return true;
}

int8_t ms_engine_current_step(MsEngine* e) {
    int32_t st, pos, len;
    return audible_pos(e, &st, &pos, &len) ? (int8_t)st : -1;
}

bool ms_engine_is_playing(MsEngine* e) {
    return e->playing;
}

uint32_t ms_engine_underruns(MsEngine* e) {
    return e->underruns;
}

/* Fuer die Aufnahme: Schritt, auf den ein Anschlag jetzt gerundet wird (aktueller oder naechster). */
int8_t ms_engine_record_step(MsEngine* e) {
    int32_t st, pos, len;
    if(!audible_pos(e, &st, &pos, &len)) return -1;
    return (pos < len / 2) ? (int8_t)st : (int8_t)((st + 1) % MS_STEPS);
}
