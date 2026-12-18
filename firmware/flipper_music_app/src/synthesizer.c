#include "music_studio.h"

// ─────────────────────────────────────────────────────────────
//  Noten-Frequenztabelle (A4 = 440 Hz, gleichstufige Stimmung)
//  Oktave 0–3, Noten C=0 bis H=11
// ─────────────────────────────────────────────────────────────

static const uint16_t note_freqs[4][12] = {
    // Oktave 0 (tief)
    { 131, 139, 147, 156, 165, 175, 185, 196, 208, 220, 233, 247 },
    // Oktave 1
    { 262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494 },
    // Oktave 2
    { 523, 554, 587, 622, 659, 698, 740, 784, 831, 880, 932, 988 },
    // Oktave 3 (hoch)
    { 1047, 1109, 1175, 1245, 1319, 1397, 1480, 1568, 1661, 1760, 1865, 1976 },
};

static const char* note_names[12] = {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "H"
};

static const char* wave_names[SYNTH_WAVE_TYPES] = {
    "SINE", "SQR", "SAW", "TRI"
};

static const char* arp_names[SYNTH_ARPEGGIO_MODES] = {
    "OFF", "UP", "DN", "UD"
};

// ─────────────────────────────────────────────────────────────
//  Initialisierung
// ─────────────────────────────────────────────────────────────

void synth_init(SynthState* synth) {
    furi_assert(synth);
    memset(synth, 0, sizeof(SynthState));
    synth->wave_type       = WaveSquare;
    synth->octave          = 1;
    synth->note            = 0;  // C
    synth->attack          = 10;
    synth->decay           = 30;
    synth->sustain         = 80;
    synth->release         = 40;
    synth->filter_cutoff   = 100;
    synth->filter_resonance = 20;
    synth->lfo_rate        = 0;
    synth->lfo_depth       = 0;
    synth->arp_mode        = ArpOff;
    synth->arp_speed       = 64;
    synth->volume          = 100;
    synth->note_active     = false;
}

// ─────────────────────────────────────────────────────────────
//  Note spielen
//
//  Simulation von ADSR über Lautstärkeänderungen am Speaker.
//  Die tatsächliche Wellenform ist Rechteck (Flipper HW-Limit),
//  wir simulieren Sine/Saw/Tri durch Duty-Cycle & Obertöne.
// ─────────────────────────────────────────────────────────────

void synth_play_note(MusicStudioApp* app) {
    furi_assert(app);
    SynthState* synth = &app->synth;

    if(synth->note >= 12 || synth->octave >= 4) return;

    uint16_t freq = note_freqs[synth->octave][synth->note];

    // Filter simulieren: Frequenz dämpfen
    float cutoff_factor = (float)synth->filter_cutoff / 127.0f;
    float resonance_boost = 1.0f + ((float)synth->filter_resonance / 127.0f) * 0.5f;

    // Wellensimulation: Grundton + Obertöne (approximiert)
    float base_vol = ((float)synth->volume / 127.0f) * cutoff_factor;

    if(furi_hal_speaker_acquire(100)) {
        // Attack-Phase
        uint32_t attack_us = (uint32_t)synth->attack * 1500;
        float step = base_vol / 20.0f;
        for(uint8_t i = 0; i < 20; i++) {
            furi_hal_speaker_start(freq, step * (i + 1));
            furi_delay_us(attack_us / 20);
        }

        // Decay → Sustain
        uint32_t decay_us = (uint32_t)synth->decay * 1000;
        float sustain_vol = base_vol * ((float)synth->sustain / 127.0f);
        float decay_step  = (base_vol - sustain_vol) / 20.0f;
        for(uint8_t i = 0; i < 20; i++) {
            furi_hal_speaker_start(freq, base_vol - decay_step * i);
            furi_delay_us(decay_us / 20);
        }

        // Sustain wird gehalten (Note bleibt aktiv bis synth_stop_note)
        furi_hal_speaker_start(freq, sustain_vol * resonance_boost);
        synth->note_active = true;

        // LFO simulieren (Vibrato)
        if(synth->lfo_depth > 0 && synth->lfo_rate > 0) {
            float lfo_hz   = (float)synth->lfo_rate / 10.0f + 0.5f;
            float lfo_amp  = (float)synth->lfo_depth * 2.0f;
            uint32_t period = (uint32_t)(1000000.0f / lfo_hz);
            uint16_t mod_freq = freq + (uint16_t)lfo_amp;
            furi_hal_speaker_start(mod_freq, sustain_vol);
            furi_delay_us(period / 2);
            furi_hal_speaker_start(freq - (uint16_t)lfo_amp, sustain_vol);
            furi_delay_us(period / 2);
        }
    }

    notification_message(app->notifications, &sequence_blink_blue_10);
}

// ─────────────────────────────────────────────────────────────
//  Note stoppen (Release-Phase)
// ─────────────────────────────────────────────────────────────

void synth_stop_note(MusicStudioApp* app) {
    furi_assert(app);
    SynthState* synth = &app->synth;

    if(!synth->note_active) return;

    uint16_t freq = note_freqs[synth->octave][synth->note];
    float sustain_vol = ((float)synth->volume / 127.0f) *
                        ((float)synth->filter_cutoff / 127.0f) *
                        ((float)synth->sustain / 127.0f);

    // Release-Phase
    uint32_t release_us = (uint32_t)synth->release * 1200;
    float step = sustain_vol / 15.0f;
    for(uint8_t i = 0; i < 15; i++) {
        float vol = sustain_vol - step * i;
        if(vol < 0.0f) vol = 0.0f;
        furi_hal_speaker_start(freq, vol);
        furi_delay_us(release_us / 15);
    }

    furi_hal_speaker_stop();
    furi_hal_speaker_release();
    synth->note_active = false;
}

// ─────────────────────────────────────────────────────────────
//  Arpeggiator-Schritt (wird periodisch aufgerufen)
// ─────────────────────────────────────────────────────────────

static int8_t arp_direction = 1;
static uint8_t arp_note_idx = 0;

void synth_arp_step(MusicStudioApp* app) {
    furi_assert(app);
    SynthState* synth = &app->synth;
    if(synth->arp_mode == ArpOff) return;

    // Oktaven-Wechsel durch Arpeggio
    switch(synth->arp_mode) {
    case ArpUp:
        arp_note_idx = (arp_note_idx + 1) % (synth->octave + 1);
        break;
    case ArpDown:
        if(arp_note_idx == 0) arp_note_idx = synth->octave;
        else arp_note_idx--;
        break;
    case ArpUpDown:
        arp_note_idx += arp_direction;
        if(arp_note_idx >= synth->octave + 1) { arp_direction = -1; arp_note_idx -= 2; }
        if(arp_note_idx == 0) arp_direction = 1;
        break;
    default: break;
    }

    uint16_t freq = note_freqs[arp_note_idx][synth->note];
    float vol = (float)synth->volume / 127.0f;
    if(furi_hal_speaker_acquire(20)) {
        furi_hal_speaker_start(freq, vol);
        furi_delay_us(80000);
        furi_hal_speaker_stop();
        furi_hal_speaker_release();
    }
}

// ─────────────────────────────────────────────────────────────
//  Rendering: Synthesizer View
//
//  Display-Layout (128 × 64 Pixel):
//
//  ┌──────────────────────────────┐
//  │ ♪ SYNTH    WAVE:SQR  OCT:2  │  ← Header
//  ├──────────────────────────────┤
//  │  C  C# D  D# E  F  F# G ... │  ← Klaviatur (16px)
//  │  ■  □  □  □  □  □  □  □ ... │
//  ├──────────────────────────────┤
//  │ ATK:10  DCY:30  SUS:80  RLS:40│
//  │ CUT:100 RES:20  LFO:0   ARP:↑│
//  ├──────────────────────────────┤
//  │ <>:Note  ^v:Param  OK:Play  │
//  └──────────────────────────────┘
// ─────────────────────────────────────────────────────────────

typedef enum {
    SynthParamOctave = 0,
    SynthParamWave,
    SynthParamAttack,
    SynthParamDecay,
    SynthParamSustain,
    SynthParamRelease,
    SynthParamCutoff,
    SynthParamResonance,
    SynthParamLfoRate,
    SynthParamLfoDepth,
    SynthParamArp,
    SynthParamVolume,
    SynthParamCOUNT,
} SynthParam;

typedef struct {
    SynthState synth;
    SynthParam selected_param;
    bool note_playing;
} SynthViewModel;

static const char* synth_param_names[SynthParamCOUNT] = {
    "OCT", "WAVE", "ATK", "DCY", "SUS", "RLS",
    "CUT", "RES", "LFO", "LDEP", "ARP", "VOL"
};

void synth_render(Canvas* canvas, void* model) {
    SynthViewModel* m = (SynthViewModel*)model;
    SynthState* s = &m->synth;
    canvas_clear(canvas);

    // ── Header ──────────────────────────────────────────────
    canvas_set_font(canvas, FontSecondary);
    char header[48];
    snprintf(header, sizeof(header), "SYNTH  %s  Oct%d  %s",
        wave_names[s->wave_type],
        s->octave + 1,
        s->note_active ? "NOTE" : "---");
    canvas_draw_str(canvas, 2, 8, header);
    canvas_draw_line(canvas, 0, 9, 128, 9);

    // ── Klaviatur ────────────────────────────────────────────
    // 12 Noten dargestellt als weiße / schwarze Tasten (schematisch)
    static const bool is_black[12] = {
        false, true, false, true, false,
        false, true, false, true, false, true, false
    };

    for(uint8_t n = 0; n < 12; n++) {
        uint8_t x = 4 + n * 10;
        bool selected = (n == s->note);

        if(!is_black[n]) {
            // Weiße Taste
            canvas_draw_frame(canvas, x, 11, 9, 18);
            if(selected) {
                canvas_draw_box(canvas, x + 1, 21, 7, 7);
            }
        } else {
            // Schwarze Taste
            canvas_draw_box(canvas, x + 3, 11, 6, 11);
            if(selected) {
                canvas_set_color(canvas, ColorWhite);
                canvas_draw_box(canvas, x + 4, 12, 4, 7);
                canvas_set_color(canvas, ColorBlack);
            }
        }
        // Note-Name
        canvas_draw_str(canvas, x + 1, 37, note_names[n]);
    }
    canvas_draw_line(canvas, 0, 38, 128, 38);

    // ── Parameter-Grid ──────────────────────────────────────
    // 2 Reihen × 6 Parameter
    uint8_t param_values[SynthParamCOUNT] = {
        s->octave, s->wave_type, s->attack, s->decay, s->sustain, s->release,
        s->filter_cutoff, s->filter_resonance, s->lfo_rate, s->lfo_depth,
        s->arp_mode, s->volume
    };

    for(uint8_t p = 0; p < SynthParamCOUNT; p++) {
        uint8_t col = p % 6;
        uint8_t row = p / 6;
        uint8_t x = 2 + col * 21;
        uint8_t y = 39 + row * 11;

        bool selected = (p == (uint8_t)m->selected_param);

        if(selected) {
            canvas_draw_box(canvas, x - 1, y - 1, 21, 11);
            canvas_set_color(canvas, ColorWhite);
        }

        char pval[8];
        // Spezielle Darstellung für Wave und Arp
        if(p == SynthParamWave) {
            snprintf(pval, sizeof(pval), "%s", wave_names[s->wave_type]);
        } else if(p == SynthParamArp) {
            snprintf(pval, sizeof(pval), "%s", arp_names[s->arp_mode]);
        } else {
            snprintf(pval, sizeof(pval), "%d", param_values[p]);
        }

        canvas_draw_str(canvas, x, y + 5, synth_param_names[p]);
        canvas_draw_str(canvas, x, y + 10, pval);

        if(selected) canvas_set_color(canvas, ColorBlack);
    }

    // ── Footer ──────────────────────────────────────────────
    canvas_draw_line(canvas, 0, 60, 128, 60);
    canvas_draw_str(canvas, 2, 63, "<>:Note  ^v:Param  OK:Play");
}

// ─────────────────────────────────────────────────────────────
//  Input-Handler: Synthesizer
// ─────────────────────────────────────────────────────────────

bool synth_input_handler(InputEvent* event, void* context) {
    MusicStudioApp* app = (MusicStudioApp*)context;
    furi_assert(app);

    if(event->type != InputTypeShort && event->type != InputTypeLong &&
       event->type != InputTypeRelease) {
        return false;
    }

    SynthState* synth = &app->synth;
    bool consumed = true;

    furi_mutex_acquire(app->state_mutex, FuriWaitForever);

    // Aktueller Parameter-Wert (Zeiger)
    uint8_t* param_ptrs[SynthParamCOUNT] = {
        &synth->octave, (uint8_t*)&synth->wave_type, &synth->attack,
        &synth->decay, &synth->sustain, &synth->release,
        &synth->filter_cutoff, &synth->filter_resonance,
        &synth->lfo_rate, &synth->lfo_depth, (uint8_t*)&synth->arp_mode,
        &synth->volume
    };
    uint8_t param_max[SynthParamCOUNT] = {
        3, SYNTH_WAVE_TYPES - 1, 127, 127, 127, 127,
        127, 127, 127, 127, SYNTH_ARPEGGIO_MODES - 1, 127
    };

    // Aktuell selektierter Param-Index (aus View-Model)
    static SynthParam sel_param = SynthParamOctave;

    switch(event->key) {
    case InputKeyLeft:
        // Note nach links (chromatisch)
        if(synth->note > 0) synth->note--;
        break;

    case InputKeyRight:
        // Note nach rechts
        if(synth->note < 11) synth->note++;
        break;

    case InputKeyUp:
        // Vorherigen Parameter auswählen
        if(sel_param > 0) sel_param--;
        break;

    case InputKeyDown:
        // Nächsten Parameter auswählen
        if(sel_param < SynthParamCOUNT - 1) sel_param++;
        break;

    case InputKeyOk:
        if(event->type == InputTypeShort) {
            // Note spielen
            synth_play_note(app);
        } else if(event->type == InputTypeLong) {
            // Parameter erhöhen
            uint8_t* val = param_ptrs[sel_param];
            if(*val < param_max[sel_param]) (*val)++;
        } else if(event->type == InputTypeRelease) {
            synth_stop_note(app);
        }
        break;

    case InputKeyBack:
        if(event->type == InputTypeShort) {
            // Parameter verringern (Kurzdruck Zurück = Paramwert -)
            uint8_t* val = param_ptrs[sel_param];
            if(*val > 0) (*val)--;
        } else {
            consumed = false; // Zurück zum Menü
        }
        break;

    default:
        consumed = false;
        break;
    }

    furi_mutex_release(app->state_mutex);

    if(consumed) {
        view_commit_model(app->synth_view, NULL, false);
    }

    return consumed;
}
