/**
 * Music Studio fuer Flipper Zero - Drum Machine + Synthesizer
 * Version 2: eigene Klangerzeugung (Sample-Synthese) mit PWM-Ausgabe
 *   - Shield Rev 2.3: PA7 (TIM1, Header-Pin 2) -> RC-Filter -> LM386 -> Lautsprecher
 *   - ohne Shield:    interner Flipper-Lautsprecher (TIM16, PB8)
 */
#pragma once

#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <input/input.h>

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
} MsParams;

typedef struct {
    volatile bool steps[MS_TRACKS - 1][MS_STEPS]; /* Drum-Spuren */
    volatile uint8_t notes[MS_STEPS]; /* Synth-Spur: MIDI-Note oder MS_NO_NOTE */
} MsPattern;

/* Ereignisse UI -> Audio-Engine */
typedef enum {
    MsEvNoteOn,
    MsEvNoteOff,
    MsEvDrum,
    MsEvPlay,
    MsEvStop,
} MsEventType;

typedef struct {
    MsEventType type;
    uint8_t a; /* Note bzw. Spur */
    uint8_t b; /* Taste-ID bzw. Aufnahme-Flag */
} MsEvent;

typedef struct MsEngine MsEngine;

/* audio_engine.c */
MsEngine* ms_engine_alloc(MsParams* params, MsPattern* pattern);
void ms_engine_free(MsEngine* engine);
bool ms_engine_start(MsEngine* engine, MsOutput output);
void ms_engine_stop(MsEngine* engine);
void ms_engine_send(MsEngine* engine, MsEventType type, uint8_t a, uint8_t b);
int8_t ms_engine_current_step(MsEngine* engine); /* -1 = gestoppt */
bool ms_engine_is_playing(MsEngine* engine);
uint32_t ms_engine_underruns(MsEngine* engine);
int8_t ms_engine_record_step(MsEngine* engine); /* Aufnahme: auf welchen Schritt ein Anschlag jetzt faellt */

/* shield.c */
typedef struct {
    bool play;
    bool rec;
    bool shift;
} MsButtons;

typedef struct MsShield MsShield;
MsShield* ms_shield_alloc(void);
void ms_shield_free(MsShield* shield);
/* Liest Potis (0..127) und entprellte Taster. Gibt false zurueck, wenn das ADC gerade belegt ist. */
bool ms_shield_poll(MsShield* shield, uint8_t pots[4], MsButtons* buttons);
void ms_shield_set_rec_led(MsShield* shield, bool on);
bool ms_shield_enable_5v(MsShield* shield);
bool ms_shield_disable_5v(MsShield* shield); /* schaltet nur ab, wenn die App die 5 V eingeschaltet hat; liefert den neuen Zustand */
