/**
 * Music Studio fuer Flipper Zero - Drum Machine + Synthesizer
 * Version 2.1: eigene Klangerzeugung (Sample-Synthese) mit PWM-Ausgabe + Chaos-Modus
 *   - Shield Rev 2.3/2.4: PA7 (TIM1, Header-Pin 2) -> RC-Filter -> LM386 -> Lautsprecher
 *   - ohne Shield:    interner Flipper-Lautsprecher (TIM16, PB8)
 */
#pragma once

#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <input/input.h>
#include "ms_math.h"

/* ------------------------------------------------------------------ Audio */
#define MS_SAMPLE_RATE  15625u /* 250 kHz PWM-Traeger / 16 (Repetition Counter) */
#define MS_PWM_FREQ     250000u /* 64 MHz / 256 -> 8 Bit Aufloesung */
#define MS_PWM_REPEAT   16u
#define MS_RB_SIZE      256u /* Ringpuffer (Zweierpotenz), 16 ms Latenz */
#define MS_BLOCK        64u
#define MS_DRUM_VOICES  6
#define MS_SYNTH_VOICES 4

/* ------------------------------------------------------------------ Sequencer */
#define MS_STEPS     16
#define MS_TRACKS    5 /* Kick, Snare, HiHat, Clap, Synth */
#define MS_TRACK_SYN 4
#define MS_NO_NOTE   0xFF
#define MS_BPM_MIN   60
#define MS_BPM_MAX   240

typedef enum {
    MsOutputShield = 0, /* PA7 -> Music Studio Shield */
    MsOutputInternal, /* eingebauter Lautsprecher */
} MsOutput;

typedef enum {
    MsWaveSine = 0,
    MsWaveSquare,
    MsWaveSaw,
    MsWaveTriangle,
    MsWaveCount,
} MsWave;

/* LFO (App 2.8): Ziel, Wellenform. Depth 0 = aus */
typedef enum {
    MsLfoFilter = 0, /* Master-Filter: Wah, Wobble (Drums und Synth) */
    MsLfoPitch, /* Tonhoehe des Synths: Vibrato */
    MsLfoVolume, /* Lautstaerke der ganzen Mischung: Tremolo */
    MsLfoDests,
} MsLfoDest;

typedef enum {
    MsLfoSine = 0,
    MsLfoTriangle,
    MsLfoSaw, /* faellt von oben nach unten */
    MsLfoSquare,
    MsLfoRandom, /* je Durchlauf ein neuer Zufallswert (Sample & Hold) */
    MsLfoWaves,
} MsLfoWave;

#define MS_LFO_RATES 8 /* Stufen im Takt, Index = lfo_rate / 16 */

/* Funk-Pulse: der Empfangs-Interrupt (chaos.c) schreibt, der Render-Thread liest.
 * Eintrag: Bit 31 = Pegel, Bits 0..30 = Dauer in us. */
#define MS_RF_RING 512u
typedef struct {
    volatile uint32_t w;
    volatile uint32_t r;
    uint32_t buf[MS_RF_RING];
} MsRfRing;

/* Zuletzt erkanntes Chaos-Signal (Anzeige) */
typedef enum {
    MsSigNone = 0,
    MsSigIr, /* IR-Protokoll erkannt: proto/addr/cmd gueltig */
    MsSigIrRaw, /* IR, Protokoll unbekannt: code = Fingerabdruck */
    MsSigRf, /* 433 MHz: code = Fingerabdruck */
} MsSigSource;

/* Parameter, die UI/Potis schreiben und die Audio-Engine liest (je ein Wert pro Feld, keine Sperre noetig). */
typedef struct {
    volatile uint8_t filter; /* 0..127 */
    volatile uint8_t resonance; /* 0..127 */
    volatile uint8_t attack; /* 0..127 */
    volatile uint8_t release; /* 0..127 */
    volatile uint8_t decay; /* 0..127 */
    volatile uint8_t sustain; /* 0..127 */
    volatile uint8_t volume; /* 0..127 */
    volatile uint8_t wave; /* MsWave */
    volatile uint8_t bpm;
    /* Chaos-Modus (App 2.1) */
    volatile bool chaos_on; /* Hauptschalter (CHAOS-Taster) */
    volatile bool chaos_ir; /* Infrarot-Empfaenger hoerbar + Trigger */
    volatile bool chaos_rf; /* Sub-GHz-Empfang 433,92 MHz hoerbar + Filtermodulation */
    volatile bool chaos_random; /* Pattern veraendert sich jeden Takt */
    volatile bool chaos_vibro; /* Vibrationsmotor auf Kick */
    volatile bool chaos_led; /* RGB-LED im Takt */
    volatile uint8_t chaos_depth; /* 0..127 Mischanteil der Rohsignale */
    /* von chaos.c geschrieben, von der Audio-Engine gelesen */
    volatile bool ir_ready; /* IR-Pin als Eingang eingerichtet */
    volatile bool rf_level; /* aktueller Pegel des Funkempfaengers */
    volatile uint32_t rf_edges; /* Flankenzaehler Funk */
    MsRfRing rf; /* Pulsdauern fuer den Fingerabdruck */
    /* von der Audio-Engine geschrieben: zuletzt erkanntes Signal (sig_seq zaehlt hoch) */
    volatile uint32_t sig_seq;
    volatile uint8_t sig_src; /* MsSigSource */
    volatile uint8_t sig_proto;
    volatile uint32_t sig_addr;
    volatile uint32_t sig_cmd; /* bei IrRaw/Rf: Fingerabdruck */
    /* von der Audio-Engine geschrieben, fuer die Anzeige (0..100) */
    volatile uint8_t meter_ir;
    volatile uint8_t meter_rf;
    volatile uint8_t lfo_ph; /* Phase des LFO 0..255 */
    /* Sound-Design (App 2.2) */
    volatile int8_t tune[MS_TRACKS - 1]; /* Halbtoene -12..+12 je Drum-Spur */
    volatile uint8_t ddecay[MS_TRACKS - 1]; /* Ausklingen je Drum-Spur 0..127, 64 = normal */
    volatile uint8_t swing; /* 0..127: ungerade Sechzehntel spaeter */
    volatile uint8_t glide; /* 0..127: Portamento des Synths */
    volatile uint8_t envmod; /* 0..127: Synth-Huellkurve oeffnet das Filter */
    volatile uint8_t drive; /* 0..127: Uebersteuerung */
    volatile uint8_t crush; /* 0..127: weniger Bits und Abtastrate */
    volatile uint8_t dly_time; /* 0 = aus, 1..4 = 1/16, 1/8, 3/16, 1/4 */
    volatile uint8_t dly_fb; /* 0..127 Rueckkopplung */
    volatile uint8_t dly_mix; /* 0..127 Anteil */
    /* Samples je Drum-Spur: 8 Bit, MS_SAMPLE_RATE. smp_len = 0: eingebauter Drum-Klang */
    const int8_t* volatile smp[MS_TRACKS - 1];
    volatile uint32_t smp_len[MS_TRACKS - 1];
    /* Pattern A/B (App 2.3) */
    volatile uint8_t pat_mode; /* MsPatA, MsPatB, MsPatAB (wechselt jeden Takt) */
    volatile uint8_t pat_playing; /* von der Engine: welches Pattern gerade laeuft */
    /* MIDI ueber J3 (App 2.4) */
    volatile uint8_t midi_ch; /* Synth-Kanal 0..15 (Anzeige 1..16), Drums immer Kanal 10 */
    volatile uint8_t midi_sync; /* MsSyncSend: Flipper sendet Clock, MsSyncFollow: folgt der Clock */
    volatile bool midi_clock_in; /* von der Engine: externe Clock laeuft gerade */
    /* Aufnahme (App 2.5): bei laufendem Pattern schreibt auch MIDI IN ins Pattern */
    volatile bool rec;
    /* Stumme Spuren (App 2.8): der Sequencer laesst sie aus, live gespielte Toene klingen weiter */
    volatile bool mute[MS_TRACKS];
    /* LFO (App 2.8) */
    volatile uint8_t lfo_dest; /* MsLfoDest */
    volatile uint8_t lfo_wave; /* MsLfoWave */
    volatile bool lfo_sync; /* true: Rate im Takt, false: Rate in Hz */
    volatile uint8_t lfo_rate; /* 0..127, siehe ms_lfo_hz bzw. MS_LFO_RATES */
    volatile uint8_t lfo_depth; /* 0..127, 0 = aus */
    /* BASS (App 3.0): eigene Stimme nach Art der TB-303, alle Werte 0..127 */
    volatile uint8_t bass_wave; /* 0 = Saegezahn, 1 = Rechteck */
    volatile uint8_t bass_cut, bass_res, bass_env, bass_dec, bass_acc, bass_drive, bass_level;
    volatile bool bass_mute;
    volatile uint8_t bass_key; /* Grundton des Generators, MIDI-Note 24..47 */
    volatile bool pat_hold; /* A+B: laufendes Pattern wiederholen, solange es bearbeitet wird */
} MsParams;

/* Rate ohne Takt: 0,1 ... 12,8 Hz */
static inline float ms_lfo_hz(uint8_t rate) {
    return 0.1f * powf(2.0f, (float)rate * 7.0f / 127.0f);
}

/* Wellenform bei Phase ph (0..1), Ergebnis -1..1; rnd = aktueller Zufallswert */
static inline float ms_lfo_shape(uint8_t wave, float ph, float rnd) {
    switch(wave) {
    case MsLfoSine:
        return ms_sinf(2.0f * MS_PI * ph);
    case MsLfoTriangle:
        return ph < 0.25f ? 4.0f * ph : (ph < 0.75f ? 2.0f - 4.0f * ph : 4.0f * ph - 4.0f);
    case MsLfoSaw:
        return 1.0f - 2.0f * ph;
    case MsLfoSquare:
        return ph < 0.5f ? 1.0f : -1.0f;
    default:
        return rnd;
    }
}

enum {
    MsSyncSend,
    MsSyncFollow,
};

enum {
    MsPatA,
    MsPatB,
    MsPatAB,
    MsPatModes,
};

#define MS_DLY_TIMES   5
#define MS_SMP_MAX_LEN MS_SAMPLE_RATE /* hoechstens 1 s je Sample */
#define MS_SMP_BUDGET  (40u * 1024u) /* Speicher fuer alle Samples zusammen */

/* Drum-Schritt */
enum {
    MsStepOff,
    MsStepOn,
    MsStepSoft, /* leise, Ghost Note (App 2.9) */
};

/* Bass-Schritt: Merkmale */
enum {
    MsBassAccent = 1, /* lauter, Filter oeffnet weiter */
    MsBassSlide = 2, /* gleitet ohne neuen Anschlag in den naechsten Schritt */
};
#define MS_BASS_MIN 24 /* C1 */
#define MS_BASS_MAX 72 /* C5 */

typedef struct {
    volatile uint8_t steps[MS_TRACKS - 1][MS_STEPS]; /* Drum-Spuren: MsStepOff/On/Soft */
    volatile uint8_t notes[MS_STEPS]; /* Synth-Spur: MIDI-Note oder MS_NO_NOTE */
    /* Chaos-Zufall: Aenderungen liegen als Ueberlagerung ueber dem Pattern, das Original bleibt erhalten */
    volatile bool flip[MS_TRACKS - 1][MS_STEPS]; /* Drum-Schritt umgedreht */
    volatile uint8_t chaos_notes[MS_STEPS]; /* Ersatznote, MS_NO_NOTE = keine, MS_REST = Pause */
    /* BASS (App 3.0): Note MS_BASS_MIN..MS_BASS_MAX oder MS_NO_NOTE, dazu MsBassAccent / MsBassSlide */
    volatile uint8_t bass[MS_STEPS];
    volatile uint8_t bflag[MS_STEPS];
} MsPattern;

#define MS_REST 0xFE

/* Schritt so, wie er gerade gespielt wird (mit Chaos-Ueberlagerung) */
static inline bool ms_step_on(const MsPattern* pat, const MsParams* p, uint8_t t, uint8_t s) {
    const bool on = pat->steps[t][s] != MsStepOff;
    return (p->chaos_on && p->chaos_random) ? (on != pat->flip[t][s]) : on;
}
static inline uint8_t ms_step_note(const MsPattern* pat, const MsParams* p, uint8_t s) {
    if(p->chaos_on && p->chaos_random && pat->chaos_notes[s] != MS_NO_NOTE)
        return pat->chaos_notes[s] == MS_REST ? MS_NO_NOTE : pat->chaos_notes[s];
    return pat->notes[s];
}

/* Was der Sequencer wirklich spielt: wie oben, aber ohne stumme Spuren */
static inline bool ms_step_heard(const MsPattern* pat, const MsParams* p, uint8_t t, uint8_t s) {
    return !p->mute[t] && ms_step_on(pat, p, t, s);
}
static inline uint8_t ms_note_heard(const MsPattern* pat, const MsParams* p, uint8_t s) {
    return p->mute[MS_TRACK_SYN] ? MS_NO_NOTE : ms_step_note(pat, p, s);
}

static inline bool ms_bass_valid(uint8_t note) {
    return note >= MS_BASS_MIN && note <= MS_BASS_MAX;
}

/* Ereignisse UI -> Audio-Engine */
typedef enum {
    MsEvNoteOn,
    MsEvNoteOff,
    MsEvDrum,
    MsEvPlay,
    MsEvStop,
    MsEvDrumsOff, /* alle Drum-Stimmen sofort aus (vor dem Austausch eines Samples) */
    MsEvPreview, /* Note a kurz anspielen (Schritt-Note bearbeiten) */
    MsEvBass, /* Bass-Note a mit Merkmalen b kurz anspielen */
} MsEventType;

typedef struct {
    MsEventType type;
    uint8_t a; /* Note bzw. Spur */
    uint8_t b; /* Taste-ID bzw. Aufnahme-Flag */
} MsEvent;

typedef struct MsEngine MsEngine;

/* chaos.c: Funkempfang (nur Empfang, nie Senden) */
typedef struct MsChaos MsChaos;
MsChaos* ms_chaos_alloc(MsParams* params);
void ms_chaos_free(MsChaos* chaos);
/* Startet/stoppt den Sub-GHz-Empfang je nach params->chaos_on && params->chaos_rf. Liefert false,
 * wenn das Funkmodul die Frequenz nicht unterstuetzt. */
bool ms_chaos_update_radio(MsChaos* chaos);
bool ms_chaos_radio_running(MsChaos* chaos);
/* Richtet den Infrarot-Empfaenger (PA0) als Eingang ein bzw. gibt ihn frei. false = IR gerade belegt. */
bool ms_chaos_update_ir(MsChaos* chaos);

/* midi.c: MIDI ueber J3 (PB6 senden, PA14 empfangen) */
typedef struct MsMidi MsMidi;
MsMidi* ms_midi_alloc(void);
void ms_midi_free(MsMidi* midi);
void ms_midi_set_output(
    MsMidi* midi,
    bool on); /* USART muss vorher auf 31.250 Baud stehen (shield.c) */
void ms_midi_set_input(MsMidi* midi, bool on);
bool ms_midi_output_on(MsMidi* midi);
bool ms_midi_input_on(MsMidi* midi);
/* Render-Thread: Bytes senden, sobald der Sample-Index due gespielt wird */
void ms_midi_send(MsMidi* midi, uint32_t due, const uint8_t* b, size_t n);
/* Render-Thread: naechstes empfangenes Byte und der Sample-Index, der beim Empfang gerade spielte */
bool ms_midi_receive(MsMidi* midi, uint8_t* b, uint32_t* pos);
/* Audio-Interrupt, einmal je Sample */
void ms_midi_isr(MsMidi* midi, uint32_t play_pos);
void ms_midi_stats(MsMidi* midi, uint32_t* rx_bytes, uint32_t* rx_errors, uint32_t* tx_dropped);

/* bass.c: neue Acid-Linie in pat schreiben (gleicher seed -> gleiche Linie) */
void ms_bass_generate(MsPattern* pat, uint8_t key, uint32_t seed);

/* presets.c */
typedef struct {
    uint8_t notes[2][MS_STEPS]; /* 0 = keine */
    char flags[2][MS_STEPS + 1]; /* 'a' Akzent, 's' Slide, 'b' beides, '.' nichts */
    uint8_t wave, cut, res, env, dec, acc, drive, level;
} MsBassPreset;

typedef struct {
    char name[12];
    char drums[2][MS_TRACKS - 1][MS_STEPS + 1]; /* Pattern A/B: 'X' normal, 'o' leise, '.' Pause */
    uint8_t notes[2][MS_STEPS]; /* 0 = keine */
    int8_t tune[MS_TRACKS - 1];
    uint8_t ddecay[MS_TRACKS - 1];
    uint8_t bpm, swing, filter, resonance, attack, release, decay, sustain, wave;
    uint8_t envmod, glide, drive, dly_time, dly_fb, dly_mix;
    uint8_t lfo_rate, lfo_depth, lfo_wave; /* immer auf das Filter, im Takt */
    const MsBassPreset* bass; /* NULL = Bass-Spur leer */
} MsPreset;
uint8_t ms_preset_count(void);
const MsPreset* ms_preset_get(uint8_t i);
void ms_preset_apply(const MsPreset* s, MsParams* p, MsPattern pats[2]);

/* audio_engine.c */
MsEngine* ms_engine_alloc(
    MsParams* params,
    MsPattern* patterns); /* patterns: Feld mit 2 Eintraegen (A, B) */
void ms_engine_free(MsEngine* engine);
bool ms_engine_start(MsEngine* engine, MsOutput output);
void ms_engine_stop(MsEngine* engine);
void ms_engine_send(MsEngine* engine, MsEventType type, uint8_t a, uint8_t b);
int8_t ms_engine_current_step(MsEngine* engine); /* -1 = gestoppt */
bool ms_engine_is_playing(MsEngine* engine);
uint32_t ms_engine_underruns(MsEngine* engine);
void ms_engine_set_midi(MsEngine* engine, MsMidi* midi); /* NULL = ohne MIDI */
/* Aufnahme: auf welchen Schritt ein Anschlag faellt, der vor ago_ms Millisekunden hoerbar gewesen waere
 * (gleicht die Entprellzeit der Shield-Taster aus); -1 = Pattern laeuft nicht */
int8_t ms_engine_record_step(MsEngine* engine, uint32_t ago_ms);
/* Delay-Puffer (16 KB) belegen, falls noch nicht geschehen; false = zu wenig Speicher */
bool ms_engine_delay(MsEngine* engine);
/* Sample von der SD-Karte (WAV, PCM 8/16 Bit, mono/stereo, beliebige Rate) auf eine Drum-Spur laden.
 * Gibt eine kurze Fehlermeldung zurueck oder NULL bei Erfolg. path NULL = Sample entfernen. */
const char* ms_engine_load_sample(MsEngine* engine, uint8_t track, const char* path);

/* shield.c */
typedef struct {
    bool play;
    bool rec;
    bool shift;
    bool chaos; /* SW4 an PB7 (Rev 2.4) */
} MsButtons;

typedef struct MsShield MsShield;
MsShield* ms_shield_alloc(void);
void ms_shield_free(MsShield* shield);
/* Liest Potis (0..127) und entprellte Taster. Gibt false zurueck, wenn das ADC gerade belegt ist. */
bool ms_shield_poll(MsShield* shield, uint8_t pots[4], MsButtons* buttons);
void ms_shield_set_rec_led(MsShield* shield, bool on);
bool ms_shield_has_chaos_button(
    MsShield* shield); /* false: USART belegt (z. B. USB-UART-Bruecke) */
bool ms_shield_present(MsShield* shield); /* Shield beim Start erkannt (Pull-ups der Taster) */
bool ms_shield_enable_5v(MsShield* shield);
/* USART fuer MIDI OUT an PB6 einrichten (31.250 Baud, nur Senden, Open-Drain); PB7 bleibt CHAOS-Taster.
 * false: USART nicht verfuegbar. */
bool ms_shield_midi_uart(MsShield* shield, bool on);
bool ms_shield_disable_5v(
    MsShield*
        shield); /* schaltet nur ab, wenn die App die 5 V eingeschaltet hat; liefert den neuen Zustand */
