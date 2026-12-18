#include "music_studio.h"

// ─────────────────────────────────────────────────────────────
//  Drummaschine – Initialisierung
// ─────────────────────────────────────────────────────────────

void drum_machine_init(DrumMachineState* drum) {
    furi_assert(drum);
    memset(drum, 0, sizeof(DrumMachineState));
    drum->bpm           = DEFAULT_BPM;
    drum->current_step  = 0;
    drum->current_track = 0;
    drum->swing         = 0;
    drum->is_playing    = false;
    drum->is_recording  = false;
    drum->active_pattern = 0;

    // Standard-Pattern: 4/4 Kick auf 1 und 3, Snare auf 2 und 4
    drum->steps[DrumKick][0]  = true;
    drum->steps[DrumKick][4]  = true;
    drum->steps[DrumKick][8]  = true;
    drum->steps[DrumKick][12] = true;

    drum->steps[DrumSnare][4]  = true;
    drum->steps[DrumSnare][12] = true;

    drum->steps[DrumHiHat][0]  = true;
    drum->steps[DrumHiHat][2]  = true;
    drum->steps[DrumHiHat][4]  = true;
    drum->steps[DrumHiHat][6]  = true;
    drum->steps[DrumHiHat][8]  = true;
    drum->steps[DrumHiHat][10] = true;
    drum->steps[DrumHiHat][12] = true;
    drum->steps[DrumHiHat][14] = true;

    // Standard-Velocity
    for(uint8_t t = 0; t < DRUM_TRACKS; t++) {
        for(uint8_t s = 0; s < DRUM_STEPS; s++) {
            drum->velocity[t][s] = 100;
        }
    }
}

// ─────────────────────────────────────────────────────────────
//  Schritt umschalten
// ─────────────────────────────────────────────────────────────

void drum_machine_toggle_step(DrumMachineState* drum, uint8_t track, uint8_t step) {
    furi_assert(drum);
    if(track < DRUM_TRACKS && step < DRUM_STEPS) {
        drum->steps[track][step] = !drum->steps[track][step];
    }
}

// ─────────────────────────────────────────────────────────────
//  BPM setzen und Timer neu berechnen
// ─────────────────────────────────────────────────────────────

void drum_machine_set_bpm(DrumMachineState* drum, uint8_t bpm) {
    furi_assert(drum);
    drum->bpm = CLAMP(bpm, MIN_BPM, MAX_BPM);
}

// ─────────────────────────────────────────────────────────────
//  Klangerzeugung per Flipper-Speaker
//
//  Der Flipper-Speaker (furi_hal_speaker) erzeugt eine
//  rechteckige Wellenform bei gegebener Frequenz.
//  Wir nutzen kurze Pulse für verschiedene Drumklänge:
//
//  Kick  → tiefes schnelles Glissando 150→50 Hz
//  Snare → Noise-ähnlich: Frequenzrauschen 800→200 Hz
//  HiHat → kurzer Hochton 8000 Hz
//  Clap  → dreifaches kurzes 1200 Hz Burst
// ─────────────────────────────────────────────────────────────

void drum_play_sound(DrumTrack track, uint8_t velocity) {
    float vol = (float)velocity / 127.0f;

    switch(track) {
    case DrumKick: {
        // Pitch-Bend nach unten simulieren
        if(furi_hal_speaker_acquire(50)) {
            for(uint16_t freq = 150; freq > 40; freq -= 10) {
                furi_hal_speaker_set_volume(vol);
                furi_hal_speaker_start(freq, vol);
                furi_delay_us(500);
            }
            furi_hal_speaker_stop();
            furi_hal_speaker_release();
        }
        break;
    }
    case DrumSnare: {
        // Weißes-Rauschen-Approximation: alternierende Frequenzen
        if(furi_hal_speaker_acquire(50)) {
            for(uint8_t i = 0; i < 20; i++) {
                uint16_t freq = 400 + (i * 37) % 600;
                furi_hal_speaker_start(freq, vol * 0.7f);
                furi_delay_us(400);
            }
            furi_hal_speaker_stop();
            furi_hal_speaker_release();
        }
        break;
    }
    case DrumHiHat: {
        if(furi_hal_speaker_acquire(50)) {
            furi_hal_speaker_start(8000, vol * 0.4f);
            furi_delay_us(8000);
            furi_hal_speaker_stop();
            furi_hal_speaker_release();
        }
        break;
    }
    case DrumClap: {
        if(furi_hal_speaker_acquire(50)) {
            for(uint8_t burst = 0; burst < 3; burst++) {
                furi_hal_speaker_start(1200, vol * 0.6f);
                furi_delay_us(1500);
                furi_hal_speaker_stop();
                furi_delay_us(800);
            }
            furi_hal_speaker_release();
        }
        break;
    }
    }
}

// ─────────────────────────────────────────────────────────────
//  Einen Schritt abspielen (alle aktiven Tracks)
// ─────────────────────────────────────────────────────────────

void drum_machine_play_step(MusicStudioApp* app, uint8_t step) {
    furi_assert(app);
    DrumMachineState* drum = &app->drum;

    // Swing-Offset für ungerade Schritte
    if(drum->swing > 0 && (step % 2 == 1)) {
        uint32_t swing_delay_us = (uint32_t)drum->swing * 200;
        furi_delay_us(swing_delay_us);
    }

    for(uint8_t track = 0; track < DRUM_TRACKS; track++) {
        if(drum->steps[track][step]) {
            drum_play_sound((DrumTrack)track, drum->velocity[track][step]);
        }
    }

    // LED-Feedback: kurzes Blinken bei jedem Schritt
    if(step % 4 == 0) {
        notification_message(app->notifications, &sequence_blink_red_10);
    }
}

// ─────────────────────────────────────────────────────────────
//  Beat-Timer Callback
// ─────────────────────────────────────────────────────────────

void drum_beat_timer_callback(void* context) {
    MusicStudioApp* app = (MusicStudioApp*)context;
    furi_assert(app);

    furi_mutex_acquire(app->state_mutex, FuriWaitForever);
    if(app->drum.is_playing) {
        drum_machine_play_step(app, app->drum.current_step);
        app->drum.current_step = (app->drum.current_step + 1) % DRUM_STEPS;
        view_commit_model(app->drum_view, NULL, false);
    }
    furi_mutex_release(app->state_mutex);
}

// ─────────────────────────────────────────────────────────────
//  Rendering: Drum Machine View
//
//  Display-Layout (128 × 64 Pixel):
//
//  ┌──────────────────────────────┐
//  │ ♪ DRUM  BPM:120  ▶  [PAT:1] │  ← Header (8px)
//  ├──────────────────────────────┤
//  │KICK  ■ □ □ □ ■ □ □ □ ...   │  ← Track 0 (12px)
//  │SNAR  □ □ □ □ ■ □ □ □ ...   │  ← Track 1
//  │HHAT  ■ □ ■ □ ■ □ ■ □ ...   │  ← Track 2
//  │CLAP  □ □ □ □ □ □ □ □ ...   │  ← Track 3
//  ├──────────────────────────────┤
//  │ ↕Track  ←→Step  OK:Toggle   │  ← Footer (8px)
//  └──────────────────────────────┘
// ─────────────────────────────────────────────────────────────

typedef struct {
    DrumMachineState drum;
    uint8_t cursor_track;
    uint8_t cursor_step;
    uint8_t view_offset; // Scrolloffset: welche 16 Steps sichtbar
} DrumViewModel;

void drum_machine_render(Canvas* canvas, void* model) {
    DrumViewModel* m = (DrumViewModel*)model;
    canvas_clear(canvas);

    // ── Header ──────────────────────────────────────────────
    canvas_set_font(canvas, FontSecondary);
    char header[48];
    snprintf(header, sizeof(header),
        "%s BPM:%d %s PAT:%d",
        "\x0E",                     // ♪ Musik-Noten-Symbol (custom)
        m->drum.bpm,
        m->drum.is_playing ? "\x10" : "\x11",  // ▶ / ■
        m->drum.active_pattern + 1);
    canvas_draw_str(canvas, 2, 8, header);
    canvas_draw_line(canvas, 0, 9, 128, 9);

    // ── Track-Namen ─────────────────────────────────────────
    const char* track_names[DRUM_TRACKS] = {"KICK", "SNAR", "HHAT", "CLAP"};
    uint8_t track_colors[DRUM_TRACKS] = {0}; // unused, monochrom

    for(uint8_t t = 0; t < DRUM_TRACKS; t++) {
        uint8_t y = 11 + t * 12;

        // Track-Name
        bool is_selected_track = (t == m->cursor_track);
        if(is_selected_track) {
            canvas_draw_box(canvas, 0, y - 1, 24, 10);
            canvas_set_color(canvas, ColorWhite);
        }
        canvas_draw_str(canvas, 1, y + 8, track_names[t]);
        if(is_selected_track) canvas_set_color(canvas, ColorBlack);

        // Schritt-Raster (16 Schritte)
        for(uint8_t s = 0; s < DRUM_STEPS; s++) {
            uint8_t x = 26 + s * 6;
            bool active = m->drum.steps[t][s];
            bool is_current = (s == m->drum.current_step && m->drum.is_playing);
            bool is_cursor  = (s == m->cursor_step && t == m->cursor_track);

            if(active) {
                // Gefülltes Quadrat
                canvas_draw_box(canvas, x, y + 1, 5, 8);
            } else {
                // Leer
                canvas_draw_frame(canvas, x, y + 1, 5, 8);
            }

            // Cursor-Indikator
            if(is_cursor) {
                canvas_draw_frame(canvas, x - 1, y, 7, 10);
            }
            // Spielposition: Dreieck oben
            if(is_current) {
                canvas_draw_dot(canvas, x + 2, y - 1);
                canvas_draw_dot(canvas, x + 2, y);
            }
        }
    }

    // ── Trenner ─────────────────────────────────────────────
    canvas_draw_line(canvas, 0, 59, 128, 59);

    // ── Footer ──────────────────────────────────────────────
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 63, "^v:Track  <>:Step  OK:Set  Back:Menu");
}

// ─────────────────────────────────────────────────────────────
//  Input-Handler: Drum Machine
// ─────────────────────────────────────────────────────────────

bool drum_input_handler(InputEvent* event, void* context) {
    MusicStudioApp* app = (MusicStudioApp*)context;
    furi_assert(app);

    if(event->type != InputTypeShort && event->type != InputTypeLong) {
        return false;
    }

    DrumMachineState* drum = &app->drum;
    bool consumed = true;

    furi_mutex_acquire(app->state_mutex, FuriWaitForever);

    switch(event->key) {
    case InputKeyUp:
        if(drum->current_track > 0) drum->current_track--;
        break;

    case InputKeyDown:
        if(drum->current_track < DRUM_TRACKS - 1) drum->current_track++;
        break;

    case InputKeyLeft:
        if(drum->current_step > 0) drum->current_step--;
        break;

    case InputKeyRight:
        if(drum->current_step < DRUM_STEPS - 1) drum->current_step++;
        break;

    case InputKeyOk:
        if(event->type == InputTypeShort) {
            // Step toggeln
            drum_machine_toggle_step(drum, drum->current_track, drum->current_step);
        } else if(event->type == InputTypeLong) {
            // Play/Stop umschalten
            drum->is_playing = !drum->is_playing;
            if(drum->is_playing) {
                drum->current_step = 0;
                uint32_t period_ms = 60000 / drum->bpm / 4; // 16tel
                furi_timer_start(app->beat_timer, period_ms);
                notification_message(app->notifications, &sequence_blink_green_10);
            } else {
                furi_timer_stop(app->beat_timer);
            }
        }
        break;

    case InputKeyBack:
        // BPM ändern mit Zurück-Taste während Shift
        if(event->type == InputTypeShort) {
            consumed = false; // Zurück zum Menü
        }
        break;

    default:
        consumed = false;
        break;
    }

    furi_mutex_release(app->state_mutex);

    if(consumed) {
        view_commit_model(app->drum_view, NULL, false);
    }

    return consumed;
}
