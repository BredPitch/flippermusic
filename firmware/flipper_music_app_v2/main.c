/**
 * Music Studio - Bedienung und Anzeige
 *
 * Seiten (Back kurz = naechste Seite, Back halten = beenden):
 *   DRUMS  - Sequencer: </> Schritt, ^/v Spur, OK Schritt setzen, OK halten Start/Stop
 *   SYNTH  - OK halten = Ton, ^/v Halbton, </> Oktave
 *   SOUND  - Einstellungen: ^/v Eintrag, </> Wert
 * Shield:  PLAY Start/Stop, REC Aufnahme an/aus, SHIFT halten = Zweitfunktion,
 *          4 Potis FILTER / RESONANCE / ATTACK / RELEASE (wirken live)
 */
#include "music_studio.h"

#include <gui/elements.h>
#include "ms_math.h"
#include <stdio.h>

typedef enum {
    PageDrums,
    PageSynth,
    PageSound,
    PageCount,
} Page;

typedef enum {
    ItemWave,
    ItemVolume,
    ItemDecay,
    ItemSustain,
    ItemTempo,
    ItemFilter,
    ItemResonance,
    ItemAttack,
    ItemRelease,
    ItemPots,
    ItemOutput,
    ItemPower,
    ItemCount,
} SoundItem;

typedef struct {
    Gui* gui;
    ViewPort* view_port;
    FuriMessageQueue* input_queue;
    FuriMutex* mutex;
    MsEngine* engine;
    MsShield* shield;
    MsParams params;
    MsPattern pattern;

    Page page;
    uint8_t cursor_step;
    uint8_t cursor_track;
    uint8_t note; /* MIDI-Note des Live-Synths */
    bool note_held;
    bool rec;
    bool shift_shield;
    MsButtons buttons_prev;
    bool pots_on;
    uint8_t pots[4];
    MsOutput output;
    bool output_ok;
    bool power_5v;
    uint8_t sound_sel;
    bool running;
    char toast[28];
    uint32_t toast_until;
} App;

static const char* const track_names[MS_TRACKS] = {"Kick", "Snare", "HiHat", "Clap", "Synth"};
static const char* const track_letters[MS_TRACKS] = {"K", "S", "H", "C", "Y"};
static const char* const wave_names[MsWaveCount] = {"Sinus", "Rechteck", "Saege", "Dreieck"};
static const char* const note_names[12] =
    {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "H"};

static void toast(App* app, const char* text) {
    strlcpy(app->toast, text, sizeof(app->toast));
    app->toast_until = furi_get_tick() + furi_ms_to_ticks(1200);
}

static void note_text(uint8_t note, char* buf, size_t len) {
    snprintf(buf, len, "%s%d", note_names[note % 12], (int)(note / 12) - 1);
}

/* ------------------------------------------------------------------ Audio-Ausgabe */
static void apply_output(App* app) {
    ms_engine_stop(app->engine);
    if(app->output == MsOutputShield) {
        app->power_5v = ms_shield_enable_5v(app->shield);
    }
    app->output_ok = ms_engine_start(app->engine, app->output);
    if(!app->output_ok) toast(app, "Lautsprecher belegt");
}

static void toggle_play(App* app) {
    if(ms_engine_is_playing(app->engine)) {
        ms_engine_send(app->engine, MsEvStop, 0, 0);
    } else {
        ms_engine_send(app->engine, MsEvPlay, 0, 0);
    }
}

static void toggle_rec(App* app) {
    app->rec = !app->rec;
    ms_shield_set_rec_led(app->shield, app->rec);
    toast(app, app->rec ? "Aufnahme an" : "Aufnahme aus");
}

/* Live-Anschlag auf Spur t; bei laufender Aufnahme wird er in das Pattern geschrieben */
static void hit_track(App* app, uint8_t t, uint8_t note) {
    const int8_t rs = app->rec ? ms_engine_record_step(app->engine) : -1;
    if(t < MS_TRACK_SYN) {
        ms_engine_send(app->engine, MsEvDrum, t, 0);
        if(rs >= 0) app->pattern.steps[t][rs] = true;
    } else if(rs >= 0) {
        app->pattern.notes[rs] = note;
    }
}

/* ------------------------------------------------------------------ Eingaben */
static bool is_step(const InputEvent* ev) {
    return ev->type == InputTypeShort || ev->type == InputTypeRepeat;
}

static void input_drums(App* app, const InputEvent* ev) {
    const bool shift = app->shift_shield;
    if(ev->key == InputKeyLeft && is_step(ev)) {
        if(shift) {
            app->params.bpm = MAX(MS_BPM_MIN, app->params.bpm - 5);
        } else {
            app->cursor_step = (app->cursor_step + MS_STEPS - 1) % MS_STEPS;
        }
    } else if(ev->key == InputKeyRight && is_step(ev)) {
        if(shift) {
            app->params.bpm = MIN(MS_BPM_MAX, app->params.bpm + 5);
        } else {
            app->cursor_step = (app->cursor_step + 1) % MS_STEPS;
        }
    } else if(ev->key == InputKeyUp && is_step(ev)) {
        app->cursor_track = (app->cursor_track + MS_TRACKS - 1) % MS_TRACKS;
    } else if(ev->key == InputKeyDown && is_step(ev)) {
        app->cursor_track = (app->cursor_track + 1) % MS_TRACKS;
    } else if(
        ev->key == InputKeyOk && ev->type == InputTypePress && app->rec && !shift &&
        ms_engine_is_playing(app->engine)) {
        hit_track(app, app->cursor_track, app->note); /* live einspielen: Zeitpunkt des Drucks zaehlt */
    } else if(ev->key == InputKeyOk && ev->type == InputTypeShort) {
        const uint8_t t = app->cursor_track, s = app->cursor_step;
        if(shift) { /* SHIFT + OK: Spur leeren */
            for(size_t i = 0; i < MS_STEPS; i++) {
                if(t < MS_TRACK_SYN)
                    app->pattern.steps[t][i] = false;
                else
                    app->pattern.notes[i] = MS_NO_NOTE;
            }
            toast(app, "Spur geleert");
        } else if(app->rec && ms_engine_is_playing(app->engine)) {
            /* schon beim Druck aufgenommen */
        } else if(t < MS_TRACK_SYN) {
            app->pattern.steps[t][s] = !app->pattern.steps[t][s];
            if(app->pattern.steps[t][s]) ms_engine_send(app->engine, MsEvDrum, t, 0);
        } else {
            app->pattern.notes[s] = (app->pattern.notes[s] == MS_NO_NOTE) ? app->note : MS_NO_NOTE;
        }
    } else if(ev->key == InputKeyOk && ev->type == InputTypeLong) {
        toggle_play(app);
    }
}

static void input_synth(App* app, const InputEvent* ev) {
    const bool shift = app->shift_shield;
    if(ev->key == InputKeyOk) {
        if(ev->type == InputTypePress) {
            app->note_held = true;
            ms_engine_send(app->engine, MsEvNoteOn, app->note, 0);
            if(app->rec) hit_track(app, MS_TRACK_SYN, app->note);
        } else if(ev->type == InputTypeRelease) {
            app->note_held = false;
            ms_engine_send(app->engine, MsEvNoteOff, 0, 0);
        }
        return;
    }
    if(!is_step(ev)) return;
    int n = app->note;
    if(ev->key == InputKeyUp) {
        if(shift)
            app->params.wave = (app->params.wave + 1) % MsWaveCount;
        else
            n += 1;
    } else if(ev->key == InputKeyDown) {
        if(shift)
            app->params.wave = (app->params.wave + MsWaveCount - 1) % MsWaveCount;
        else
            n -= 1;
    } else if(ev->key == InputKeyRight) {
        n += 12;
    } else if(ev->key == InputKeyLeft) {
        n -= 12;
    }
    if(n < 24) n = 24;
    if(n > 96) n = 96;
    if(n != app->note) {
        app->note = (uint8_t)n;
        /* Note gehalten: Tonhoehe gleitend aendern (Legato) */
        if(app->note_held) ms_engine_send(app->engine, MsEvNoteOn, app->note, 1);
    }
}

static uint8_t* item_value(App* app, SoundItem it) {
    switch(it) {
    case ItemVolume:
        return (uint8_t*)&app->params.volume;
    case ItemDecay:
        return (uint8_t*)&app->params.decay;
    case ItemSustain:
        return (uint8_t*)&app->params.sustain;
    case ItemFilter:
        return (uint8_t*)&app->params.filter;
    case ItemResonance:
        return (uint8_t*)&app->params.resonance;
    case ItemAttack:
        return (uint8_t*)&app->params.attack;
    case ItemRelease:
        return (uint8_t*)&app->params.release;
    default:
        return NULL;
    }
}

static void input_sound(App* app, const InputEvent* ev) {
    if(!is_step(ev)) return;
    if(ev->key == InputKeyUp) {
        app->sound_sel = (app->sound_sel + ItemCount - 1) % ItemCount;
        return;
    }
    if(ev->key == InputKeyDown) {
        app->sound_sel = (app->sound_sel + 1) % ItemCount;
        return;
    }
    int dir = 0;
    if(ev->key == InputKeyRight) dir = 1;
    if(ev->key == InputKeyLeft) dir = -1;
    if(ev->key == InputKeyOk) dir = 1;
    if(dir == 0) return;
    const SoundItem it = (SoundItem)app->sound_sel;
    const int stepw = (ev->type == InputTypeRepeat) ? 8 : 4;
    const bool toggle_item = (it == ItemWave || it == ItemPots || it == ItemOutput || it == ItemPower);
    if(toggle_item && ev->type != InputTypeShort) return;
    switch(it) {
    case ItemWave:
        app->params.wave = (app->params.wave + MsWaveCount + dir) % MsWaveCount;
        break;
    case ItemTempo:
        app->params.bpm = (uint8_t)CLAMP(app->params.bpm + dir * 5, MS_BPM_MAX, MS_BPM_MIN);
        break;
    case ItemPots:
        app->pots_on = !app->pots_on;
        break;
    case ItemOutput:
        app->output = (app->output == MsOutputShield) ? MsOutputInternal : MsOutputShield;
        apply_output(app);
        break;
    case ItemPower:
        if(app->power_5v) {
            app->power_5v = ms_shield_disable_5v(app->shield);
            toast(app, app->power_5v ? "5V von anderer App an" : "5V an Pin 1 aus");
        } else {
            app->power_5v = ms_shield_enable_5v(app->shield);
            toast(app, app->power_5v ? "5V an Pin 1 an" : "5V nicht verfuegbar");
        }
        break;
    default: {
        if(app->pots_on && it >= ItemFilter && it <= ItemRelease) {
            toast(app, "Wert kommt vom Poti");
            break;
        }
        uint8_t* v = item_value(app, it);
        if(v) *v = (uint8_t)CLAMP((int)*v + dir * stepw, 127, 0);
        break;
    }
    }
}

static void handle_input(App* app, const InputEvent* ev) {
    if(ev->key == InputKeyBack) {
        if(ev->type == InputTypeLong) {
            app->running = false;
        } else if(ev->type == InputTypeShort) {
            if(app->note_held) {
                app->note_held = false;
                ms_engine_send(app->engine, MsEvNoteOff, 0, 0);
            }
            app->page = (Page)((app->page + 1) % PageCount);
        }
        return;
    }
    switch(app->page) {
    case PageDrums:
        input_drums(app, ev);
        break;
    case PageSynth:
        input_synth(app, ev);
        break;
    default:
        input_sound(app, ev);
        break;
    }
}

/* Shield-Taster (Flanken) und Potis */
static void poll_shield(App* app) {
    uint8_t pots[4];
    MsButtons b;
    if(!ms_shield_poll(app->shield, pots, &b)) return;
    memcpy(app->pots, pots, sizeof(pots));
    if(app->pots_on) {
        app->params.filter = pots[0];
        app->params.resonance = pots[1];
        app->params.attack = pots[2];
        app->params.release = pots[3];
    }
    if(b.play && !app->buttons_prev.play) toggle_play(app);
    if(b.rec && !app->buttons_prev.rec) toggle_rec(app);
    app->shift_shield = b.shift;
    app->buttons_prev = b;
}

/* ------------------------------------------------------------------ Anzeige */
static void draw_header(Canvas* c, App* app, const char* title) {
    canvas_set_font(c, FontPrimary);
    canvas_draw_str(c, 0, 8, title);
    canvas_set_font(c, FontSecondary);
    char buf[16];
    snprintf(buf, sizeof(buf), "%u BPM", app->params.bpm);
    canvas_draw_str_aligned(c, 92, 1, AlignRight, AlignTop, buf);
    if(ms_engine_is_playing(app->engine)) {
        /* Play-Dreieck */
        for(int i = 0; i < 4; i++) canvas_draw_line(c, 97 + i, 1 + i, 97 + i, 8 - i);
    } else {
        canvas_draw_box(c, 97, 2, 2, 6);
        canvas_draw_box(c, 100, 2, 2, 6);
    }
    if(app->rec) {
        canvas_draw_rbox(c, 105, 0, 23, 9, 2);
        canvas_set_color(c, ColorWhite);
        canvas_draw_str(c, 108, 8, "REC");
        canvas_set_color(c, ColorBlack);
    }
    canvas_draw_line(c, 0, 10, 127, 10);
}

static void draw_footer(Canvas* c, App* app, const char* text) {
    canvas_set_font(c, FontSecondary);
    if(app->toast_until && furi_get_tick() < app->toast_until) {
        canvas_draw_box(c, 0, 55, 128, 9);
        canvas_set_color(c, ColorWhite);
        canvas_draw_str_aligned(c, 64, 56, AlignCenter, AlignTop, app->toast);
        canvas_set_color(c, ColorBlack);
    } else {
        canvas_draw_str_aligned(c, 64, 56, AlignCenter, AlignTop, text);
    }
}

static void draw_drums(Canvas* c, App* app) {
    draw_header(c, app, "DRUMS");
    const int8_t play = ms_engine_current_step(app->engine);
    canvas_set_font(c, FontSecondary);
    for(uint8_t t = 0; t < MS_TRACKS; t++) {
        const int y = 12 + t * 8;
        canvas_draw_str(c, 1, y + 7, track_letters[t]);
        for(uint8_t s = 0; s < MS_STEPS; s++) {
            const int x = 11 + s * 7;
            const bool on = (t < MS_TRACK_SYN) ? app->pattern.steps[t][s] :
                                                 (app->pattern.notes[s] != MS_NO_NOTE);
            if(on)
                canvas_draw_box(c, x + 1, y + 1, 5, 5);
            else if(s % 4 == 0)
                canvas_draw_frame(c, x + 1, y + 1, 5, 5);
            else
                canvas_draw_dot(c, x + 3, y + 3);
            if(t == app->cursor_track && s == app->cursor_step) canvas_draw_frame(c, x, y, 7, 7);
        }
    }
    if(play >= 0) canvas_draw_box(c, 11 + play * 7 + 1, 52, 5, 2);
    char buf[32];
    if(app->cursor_track == MS_TRACK_SYN && app->pattern.notes[app->cursor_step] != MS_NO_NOTE) {
        char n[6];
        note_text(app->pattern.notes[app->cursor_step], n, sizeof(n));
        snprintf(buf, sizeof(buf), "%s %u: %s  OK lang=Play", track_names[app->cursor_track], app->cursor_step + 1, n);
    } else {
        snprintf(buf, sizeof(buf), "%s %u  OK lang=Play", track_names[app->cursor_track], app->cursor_step + 1);
    }
    draw_footer(c, app, buf);
}

static void draw_wave_icon(Canvas* c, uint8_t wave, int x0, int y0, int w, int h) {
    canvas_draw_frame(c, x0, y0, w, h);
    const int mid = y0 + h / 2, amp = h / 2 - 2;
    int px = x0 + 1, py = mid;
    for(int i = 0; i <= w - 3; i++) {
        const float p = (float)i / (float)(w - 3) * 2.0f; /* zwei Perioden */
        const float ph = p - (int)p;
        float v;
        switch(wave) {
        case MsWaveSine:
            v = ms_sinf(ph * 6.2831853f);
            break;
        case MsWaveSquare:
            v = ph < 0.5f ? 1.0f : -1.0f;
            break;
        case MsWaveSaw:
            v = 2.0f * ph - 1.0f;
            break;
        default:
            v = ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph;
            break;
        }
        const int x = x0 + 1 + i, y = mid - (int)(v * amp);
        if(i) canvas_draw_line(c, px, py, x, y);
        px = x;
        py = y;
    }
}

static void draw_synth(Canvas* c, App* app) {
    draw_header(c, app, "SYNTH");
    char buf[32];
    note_text(app->note, buf, sizeof(buf));
    canvas_set_font(c, FontPrimary);
    canvas_draw_str(c, 2, 28, buf);
    if(app->note_held) canvas_draw_rframe(c, 0, 17, 30, 15, 2);
    canvas_set_font(c, FontSecondary);
    canvas_draw_str(c, 2, 42, wave_names[app->params.wave]);
    draw_wave_icon(c, app->params.wave, 34, 14, 28, 18);
    /* Huellkurve aus ATTACK / DECAY / SUSTAIN / RELEASE */
    const int x0 = 66, y0 = 14, w = 60, h = 26;
    canvas_draw_frame(c, x0, y0, w, h);
    const int ya = y0 + 2, yb = y0 + h - 2;
    const int ax = x0 + 1 + app->params.attack * 14 / 127;
    const int dx = ax + 2 + app->params.decay * 12 / 127;
    const int sy = yb - (yb - ya) * app->params.sustain / 127;
    const int sx = x0 + w - 18;
    const int rx = MIN(x0 + w - 2, sx + 2 + app->params.release * 14 / 127);
    canvas_draw_line(c, x0 + 1, yb, ax, ya);
    canvas_draw_line(c, ax, ya, dx, sy);
    canvas_draw_line(c, dx, sy, sx, sy);
    canvas_draw_line(c, sx, sy, rx, yb);
    /* Filter-Balken */
    canvas_draw_str(c, 34, 42, "F");
    canvas_draw_frame(c, 40, 36, 38, 6);
    canvas_draw_box(c, 41, 37, app->params.filter * 36 / 127, 4);
    canvas_draw_str(c, 82, 50, "R");
    canvas_draw_frame(c, 88, 44, 38, 6);
    canvas_draw_box(c, 89, 45, app->params.resonance * 36 / 127, 4);
    canvas_draw_str(c, 34, 50, app->pots_on ? "Potis" : "manuell");
    draw_footer(c, app, "OK=Ton ^v Note <> Oktave");
}

static void draw_sound(Canvas* c, App* app) {
    draw_header(c, app, "SOUND");
    canvas_set_font(c, FontSecondary);
    const uint8_t rows = 5;
    uint8_t first = 0;
    if(app->sound_sel >= rows) first = app->sound_sel - rows + 1;
    for(uint8_t r = 0; r < rows && first + r < ItemCount; r++) {
        const SoundItem it = (SoundItem)(first + r);
        const int y = 12 + r * 9;
        char label[16], val[20];
        val[0] = 0;
        switch(it) {
        case ItemWave:
            strlcpy(label, "Wellenform", sizeof(label));
            strlcpy(val, wave_names[app->params.wave], sizeof(val));
            break;
        case ItemVolume:
            strlcpy(label, "Lautstaerke", sizeof(label));
            break;
        case ItemDecay:
            strlcpy(label, "Decay", sizeof(label));
            break;
        case ItemSustain:
            strlcpy(label, "Sustain", sizeof(label));
            break;
        case ItemTempo:
            strlcpy(label, "Tempo", sizeof(label));
            snprintf(val, sizeof(val), "%u BPM", app->params.bpm);
            break;
        case ItemFilter:
            strlcpy(label, "Filter", sizeof(label));
            break;
        case ItemResonance:
            strlcpy(label, "Resonanz", sizeof(label));
            break;
        case ItemAttack:
            strlcpy(label, "Attack", sizeof(label));
            break;
        case ItemRelease:
            strlcpy(label, "Release", sizeof(label));
            break;
        case ItemPots:
            strlcpy(label, "Potis", sizeof(label));
            strlcpy(val, app->pots_on ? "an" : "aus", sizeof(val));
            break;
        case ItemOutput:
            strlcpy(label, "Ausgabe", sizeof(label));
            strlcpy(val, app->output == MsOutputShield ? "Shield" : "Flipper", sizeof(val));
            break;
        default:
            strlcpy(label, "5V Pin 1", sizeof(label));
            strlcpy(val, app->power_5v ? "an" : "aus", sizeof(val));
            break;
        }
        if(!val[0]) {
            uint8_t* v = item_value(app, it);
            const bool from_pot = app->pots_on && it >= ItemFilter && it <= ItemRelease;
            snprintf(val, sizeof(val), from_pot ? "%u Poti" : "%u", v ? *v : 0);
        }
        if(it == app->sound_sel) {
            canvas_draw_box(c, 0, y, 128, 9);
            canvas_set_color(c, ColorWhite);
        }
        canvas_draw_str(c, 3, y + 8, label);
        canvas_draw_str_aligned(c, 124, y + 1, AlignRight, AlignTop, val);
        canvas_set_color(c, ColorBlack);
    }
    draw_footer(c, app, "^v Eintrag  <> Wert");
}

static void draw_callback(Canvas* c, void* ctx) {
    App* app = ctx;
    if(furi_mutex_acquire(app->mutex, 25) != FuriStatusOk) return;
    canvas_clear(c);
    switch(app->page) {
    case PageDrums:
        draw_drums(c, app);
        break;
    case PageSynth:
        draw_synth(c, app);
        break;
    default:
        draw_sound(c, app);
        break;
    }
    furi_mutex_release(app->mutex);
}

static void input_callback(InputEvent* ev, void* ctx) {
    App* app = ctx;
    furi_message_queue_put(app->input_queue, ev, FuriWaitForever);
}

/* ------------------------------------------------------------------ Start */
static void pattern_demo(MsPattern* p) {
    memset((void*)p, 0, sizeof(MsPattern));
    for(size_t i = 0; i < MS_STEPS; i++) p->notes[i] = MS_NO_NOTE;
    for(size_t i = 0; i < MS_STEPS; i += 4) p->steps[0][i] = true; /* Kick 1/5/9/13 */
    p->steps[1][4] = true; /* Snare 5/13 */
    p->steps[1][12] = true;
    for(size_t i = 0; i < MS_STEPS; i += 2) p->steps[2][i] = true; /* HiHat */
}

int32_t music_studio_app(void* p) {
    UNUSED(p);
    App* app = malloc(sizeof(App));
    memset(app, 0, sizeof(App));
    app->params = (MsParams){
        .filter = 100,
        .resonance = 20,
        .attack = 10,
        .release = 40,
        .decay = 40,
        .sustain = 90,
        .volume = 100,
        .wave = MsWaveSaw,
        .bpm = 120};
    pattern_demo(&app->pattern);
    app->note = 60; /* C4 */
    app->running = true;
    app->output = MsOutputShield;
    app->pots_on = true;

    app->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    app->input_queue = furi_message_queue_alloc(16, sizeof(InputEvent));
    app->shield = ms_shield_alloc();
    app->engine = ms_engine_alloc(&app->params, &app->pattern);
    apply_output(app);

    app->view_port = view_port_alloc();
    view_port_draw_callback_set(app->view_port, draw_callback, app);
    view_port_input_callback_set(app->view_port, input_callback, app);
    app->gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(app->gui, app->view_port, GuiLayerFullscreen);

    uint32_t last_poll = 0;
    while(app->running) {
        InputEvent ev;
        if(furi_message_queue_get(app->input_queue, &ev, 10) == FuriStatusOk) {
            furi_mutex_acquire(app->mutex, FuriWaitForever);
            handle_input(app, &ev);
            furi_mutex_release(app->mutex);
        }
        const uint32_t now = furi_get_tick();
        if(now - last_poll >= furi_ms_to_ticks(20)) {
            last_poll = now;
            furi_mutex_acquire(app->mutex, FuriWaitForever);
            poll_shield(app);
            furi_mutex_release(app->mutex);
            view_port_update(app->view_port);
        }
    }

    /* Zuerst die Anzeige abmelden: danach ruft der GUI-Thread draw_callback nicht mehr auf */
    view_port_enabled_set(app->view_port, false);
    gui_remove_view_port(app->gui, app->view_port);
    view_port_free(app->view_port);
    furi_record_close(RECORD_GUI);
    ms_engine_send(app->engine, MsEvStop, 0, 0);
    ms_engine_free(app->engine);
    ms_shield_free(app->shield);
    furi_message_queue_free(app->input_queue);
    furi_mutex_free(app->mutex);
    free(app);
    return 0;
}
