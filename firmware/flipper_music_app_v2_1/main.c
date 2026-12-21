/**
 * Music Studio - Bedienung und Anzeige
 *
 * Seiten (Back kurz = naechste Seite, Back halten = beenden):
 *   DRUMS  - Sequencer: </> Schritt, ^/v Spur, OK Schritt setzen, OK halten Start/Stop
 *   SYNTH  - OK halten = Ton, ^/v Halbton, </> Oktave
 *   KIT    - je Drum-Spur Tune, Decay und Klangquelle (eingebaut oder WAV-Sample von der SD-Karte)
 *   FX     - Delay (taktsynchron, Feedback), Drive, Crush, Swing, Glide, Env-Mod
 *   SOUND  - Einstellungen: ^/v Eintrag, </> Wert
 *   CHAOS  - Chaos-Modus: Quellen und Effekte waehlen, Pegelanzeige IR/Funk
 * SHIFT gehalten: die 4 Potis steuern eine zweite Ebene je Seite (Anzeige unten). Ein Poti
 *          uebernimmt erst, wenn es bewegt wird (kein Sprung beim Umschalten).
 * Shield:  PLAY Start/Stop, REC Aufnahme an/aus, SHIFT halten = Zweitfunktion,
 *          4 Potis FILTER / RESONANCE / ATTACK / RELEASE (wirken live)
 *          Rev 2.4: CHAOS = Chaos-Modus an/aus, SHIFT + CHAOS = Notaus (Chaos aus, Zufall verworfen)
 */
#include "music_studio.h"

#include <gui/elements.h>
#include <notification/notification_messages.h>
#include "ms_math.h"
#include <stdio.h>
#include <stddef.h>
#include <lib/infrared/encoder_decoder/infrared.h>
#include <dialogs/dialogs.h>
#include <storage/storage.h>
#include "music_studio_icons.h"

#define SAMPLE_DIR   EXT_PATH("apps_data/music_studio/samples")
#define SESSION_PATH EXT_PATH("apps_data/music_studio/session.mss")

typedef enum {
    PageDrums,
    PageSynth,
    PageKit,
    PageFx,
    PageSound,
    PageChaos,
    PageCount,
} Page;

typedef enum {
    FxItemDelay,
    FxItemFeedback,
    FxItemDelayMix,
    FxItemDrive,
    FxItemCrush,
    FxItemSwing,
    FxItemGlide,
    FxItemEnvMod,
    FxItemCount,
} FxItem;

typedef enum {
    KitColTune,
    KitColDecay,
    KitColSound,
    KitColCount,
} KitCol;

typedef enum {
    ChaosItemOn,
    ChaosItemIr,
    ChaosItemRf,
    ChaosItemRandom,
    ChaosItemVibro,
    ChaosItemLed,
    ChaosItemDepth,
    ChaosItemKeep,
    ChaosItemDrop,
    ChaosItemCount,
} ChaosItem;

typedef enum {
    ItemWave,
    ItemVolume,
    ItemDecay,
    ItemSustain,
    ItemTempo,
    ItemPattern,
    ItemCopy,
    ItemClear,
    ItemRec,
    ItemPads,
    ItemFilter,
    ItemResonance,
    ItemAttack,
    ItemRelease,
    ItemPots,
    ItemOutput,
    ItemPower,
    ItemLight,
    ItemSaver,
    ItemMidi,
    ItemMidiClock,
    ItemMidiCh,
    ItemCount,
} SoundItem;

/* Bildschirmschoner: Wartezeit in Sekunden, 0 = aus */
static const uint8_t saver_secs[] = {0, 5, 15, 30, 60};
#define SAVER_OPTS (sizeof(saver_secs) / sizeof(saver_secs[0]))

typedef struct {
    Gui* gui;
    ViewPort* view_port;
    FuriMessageQueue* input_queue;
    FuriMutex* mutex;
    MsEngine* engine;
    MsShield* shield;
    MsParams params;
    MsPattern pats[2]; /* Pattern A und B */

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
    uint32_t sig_seq_seen; /* zuletzt angezeigtes Chaos-Signal */
    /* Poti-Ebenen: ein Poti wirkt erst, wenn es nach dem Umschalten bewegt wurde */
    uint8_t pot_ref[4];
    bool pot_caught[4];
    uint8_t pot_applied[4]; /* SHIFT-Ebene: zuletzt uebernommener Wert (nur Aenderungen wirken) */
    uint32_t
        shift_ctx; /* Seite/Spur/Schritt: aendert sich das, muessen die Potis neu bewegt werden */
    /* Display-Licht und Bildschirmschoner */
    bool light_always;
    bool light_enforced;
    uint8_t saver_sel;
    bool saver_on;
    uint32_t saver_t0;
    uint32_t last_input;
    int8_t saver_eat; /* Taste, deren Rest (bis Loslassen) nach dem Aufwecken verschluckt wird */
    /* FX / KIT */
    uint8_t fx_sel;
    uint8_t kit_row;
    uint8_t kit_col;
    int8_t kit_load; /* Spur, fuer die der Dateidialog geoeffnet werden soll, -1 = keiner */
    char smp_name[MS_TRACKS - 1][14];
    char smp_file[MS_TRACKS - 1]
                 [64]; /* Dateiname im Sample-Ordner, wird mit der Sitzung gespeichert */
    char smp_last[64]; /* zuletzt gewaehlte Datei, Startpunkt fuer den naechsten Dialog */
    uint32_t sig_until;
    /* Chaos */
    MsChaos* chaos;
    MsMidi* midi;
    bool midi_on;
    /* Pad-Modus: PLAY, REC und CHAOS am Shield spielen Drums bzw. Noten */
    bool pads;
    uint8_t pad_held[3]; /* je Taster gehaltene Note, MS_NO_NOTE = keine */
    uint8_t pad_note; /* gerade klingende Pad-Note */
    NotificationApp* notif;
    uint8_t chaos_sel;
    int8_t fx_last_step;
    uint32_t vibro_off_at;
    uint32_t led_off_at;
} App;

static const char* const track_names[MS_TRACKS] = {"Kick", "Snare", "HiHat", "Clap", "Synth"};
static const char* const track_letters[MS_TRACKS] = {"K", "S", "H", "C", "Y"};
static const char* const wave_names[MsWaveCount] = {"Sine", "Square", "Saw", "Triangle"};
/* Pattern, das angezeigt und bearbeitet wird: A, B oder bei A+B das gerade laufende */
static uint8_t edit_index(App* app) {
    const uint8_t m = app->params.pat_mode;
    if(m < MsPatAB) return m;
    return ms_engine_is_playing(app->engine) ? (app->params.pat_playing & 1u) : 0;
}
#define PAT(app) (&(app)->pats[edit_index(app)])

static void apply_light(App* app);
static void toast(App* app, const char* text);

/* MIDI ueber J3: PB6 sendet (USART 31.250 Baud), PA14 empfaengt (Software-UART) */
static void apply_midi(App* app) {
    if(app->midi_on) {
        if(!ms_shield_midi_uart(app->shield, true)) {
            app->midi_on = false;
            toast(app, "USART busy: no MIDI");
            return;
        }
        ms_midi_set_output(app->midi, true);
        ms_midi_set_input(app->midi, true);
        toast(app, "MIDI: J3 pin 3 in, 5 out");
    } else {
        ms_midi_set_input(app->midi, false);
        ms_midi_set_output(app->midi, false);
        ms_shield_midi_uart(app->shield, false);
        app->params.midi_clock_in = false;
    }
}

static const char* const note_names[12] =
    {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static void toast(App* app, const char* text) {
    strlcpy(app->toast, text, sizeof(app->toast));
    app->toast_until = furi_get_tick() + furi_ms_to_ticks(1800);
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
    if(!app->output_ok) toast(app, "Speaker busy");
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
    app->params.rec = app->rec; /* auch MIDI IN nimmt auf */
    ms_shield_set_rec_led(app->shield, app->rec);
    toast(app, app->rec ? "Record on" : "Record off");
}

/* Live-Anschlag auf Spur t; bei laufender Aufnahme wird er in das Pattern geschrieben.
 * ago_ms: so lange liegt der Druck schon zurueck (Entprellung der Shield-Taster) */
static void hit_track(App* app, uint8_t t, uint8_t note, uint32_t ago_ms) {
    const int8_t rs = app->rec ? ms_engine_record_step(app->engine, ago_ms) : -1;
    if(t < MS_TRACK_SYN) {
        ms_engine_send(app->engine, MsEvDrum, t, 0);
        if(rs >= 0) PAT(app)->steps[t][rs] = true;
    } else if(rs >= 0) {
        PAT(app)->notes[rs] = note;
    }
}

/* ------------------------------------------------------------------ Pads */
/* Taster werden 3 (PLAY, REC) bzw. 2 (CHAOS) Abfragen zu 20 ms entprellt: im Mittel liegt der Druck so lange zurueck */
static const uint8_t pad_ago_ms[3] = {50, 50, 30};

static void pad_release_all(App* app) {
    for(size_t k = 0; k < 3; k++)
        app->pad_held[k] = MS_NO_NOTE;
    if(app->pad_note != MS_NO_NOTE) ms_engine_send(app->engine, MsEvNoteOff, 0, 0);
    app->pad_note = MS_NO_NOTE;
}

static void set_pads(App* app, bool on) {
    pad_release_all(app);
    app->pads = on;
    toast(app, on ? "Pads on, SHIFT+REC: off" : "Pads off");
}

static void pad_note_on(App* app, uint8_t k, uint8_t n) {
    ms_engine_send(app->engine, MsEvNoteOn, n, 0);
    app->pad_held[k] = n;
    app->pad_note = n;
    if(app->rec) hit_track(app, MS_TRACK_SYN, n, pad_ago_ms[k]);
}

/* SYNTH-Seite: Grundton, Quinte, Oktave (Grundton mit den Pfeiltasten waehlen).
 * Sonst: Kick, Snare und die Spur unter dem Cursor (DRUMS) bzw. die gewaehlte Drum (KIT), sonst HiHat. */
static void pad_down(App* app, uint8_t k) {
    if(app->page == PageSynth) {
        static const uint8_t interval[3] = {0, 7, 12};
        pad_note_on(app, k, (uint8_t)CLAMP(app->note + interval[k], 96, 24));
        return;
    }
    uint8_t t = k;
    if(k == 2) {
        const uint8_t sel = (app->page == PageKit) ? app->kit_row : app->cursor_track;
        t = (sel >= 2 && sel < MS_TRACKS) ? sel : 2;
    }
    if(t < MS_TRACK_SYN)
        hit_track(app, t, app->note, pad_ago_ms[k]);
    else
        pad_note_on(app, k, app->note);
}

static void pad_up(App* app, uint8_t k) {
    const uint8_t n = app->pad_held[k];
    if(n == MS_NO_NOTE) return;
    app->pad_held[k] = MS_NO_NOTE;
    if(n ==
       app->pad_note) { /* nur loslassen, wenn kein spaeteres Pad die Stimme uebernommen hat */
        ms_engine_send(app->engine, MsEvNoteOff, 0, 0);
        app->pad_note = MS_NO_NOTE;
    }
}

/* Pad-Modus: PLAY, REC und CHAOS spielen. Mit SHIFT: PLAY = Start/Stop, REC = Pads aus, CHAOS = Aufnahme */
static void pads_buttons(App* app, const MsButtons* b);

/* ------------------------------------------------------------------ Chaos */
static void fx_off(App* app) {
    if(app->vibro_off_at) {
        notification_message(app->notif, &sequence_reset_vibro);
        app->vibro_off_at = 0;
    }
    if(app->led_off_at) {
        notification_message(app->notif, &sequence_reset_rgb);
        app->led_off_at = 0;
    }
}

static void chaos_drop(App* app) {
    for(size_t k = 0; k < 2; k++) {
        for(size_t t = 0; t < MS_TRACK_SYN; t++)
            for(size_t i = 0; i < MS_STEPS; i++)
                app->pats[k].flip[t][i] = false;
        for(size_t i = 0; i < MS_STEPS; i++)
            app->pats[k].chaos_notes[i] = MS_NO_NOTE;
    }
}

/* Zufalls-Aenderungen fest ins Pattern uebernehmen */
static void chaos_keep(App* app) {
    for(size_t k = 0; k < 2; k++) {
        MsPattern* pat = &app->pats[k];
        for(uint8_t t = 0; t < MS_TRACK_SYN; t++)
            for(uint8_t i = 0; i < MS_STEPS; i++)
                pat->steps[t][i] = ms_step_on(pat, &app->params, t, i);
        for(uint8_t i = 0; i < MS_STEPS; i++)
            pat->notes[i] = ms_step_note(pat, &app->params, i);
    }
    chaos_drop(app);
}

/* Funk und Infrarot passend zu den Schaltern starten/stoppen */
static void apply_chaos(App* app) {
    if(!ms_chaos_update_radio(app->chaos)) {
        app->params.chaos_rf = false;
        toast(app, "Radio 433 unavailable");
    }
    if(!ms_chaos_update_ir(app->chaos)) {
        app->params.chaos_ir = false;
        toast(app, "Infrared is busy");
    }
    if(!app->params.chaos_on) fx_off(app);
}

static void toggle_chaos(App* app, bool panic) {
    if(panic) {
        app->params.chaos_on = false;
        chaos_drop(app);
        toast(app, "Panic: chaos off");
    } else {
        app->params.chaos_on = !app->params.chaos_on;
        toast(app, app->params.chaos_on ? "CHAOS on" : "Chaos off");
    }
    apply_chaos(app);
}

/* Vibration und RGB-LED im Takt der hoerbaren Schritte */
static void fx_tick(App* app) {
    const uint32_t now = furi_get_tick();
    if(app->vibro_off_at && (int32_t)(now - app->vibro_off_at) >= 0) {
        notification_message(app->notif, &sequence_reset_vibro);
        app->vibro_off_at = 0;
    }
    if(app->led_off_at && (int32_t)(now - app->led_off_at) >= 0) {
        notification_message(app->notif, &sequence_reset_rgb);
        app->led_off_at = 0;
    }
    const int8_t st = ms_engine_current_step(app->engine);
    if(st == app->fx_last_step) return;
    app->fx_last_step = st;
    if(st < 0 || !app->params.chaos_on) return;
    const MsPattern* pat = &app->pats[app->params.pat_playing & 1u];
    const MsParams* p = &app->params;
    if(p->chaos_vibro && ms_step_on(pat, p, 0, st)) {
        notification_message(app->notif, &sequence_set_vibro_on);
        app->vibro_off_at = now + furi_ms_to_ticks(35);
    }
    if(p->chaos_led) {
        static const NotificationSequence seq_white = {
            &message_red_255, &message_green_255, &message_blue_255, &message_do_not_reset, NULL};
        const NotificationSequence* seq = NULL;
        if(ms_step_on(pat, p, 0, st))
            seq = &sequence_set_only_red_255;
        else if(ms_step_on(pat, p, 1, st))
            seq = &sequence_set_only_green_255;
        else if(ms_step_on(pat, p, 3, st))
            seq = &seq_white;
        else if(ms_step_on(pat, p, 2, st))
            seq = &sequence_set_only_blue_255;
        if(seq) {
            notification_message(app->notif, seq);
            app->led_off_at = now + furi_ms_to_ticks(50);
        }
    }
}

/* ------------------------------------------------------------------ Eingaben */
static bool is_step(const InputEvent* ev) {
    return ev->type == InputTypeShort || ev->type == InputTypeRepeat;
}

/* Note des gewaehlten Synth-Schritts aendern (leerer Schritt: beginnt mit der Note der SYNTH-Seite) */
static void step_note_set(App* app, uint8_t note) {
    MsPattern* pat = PAT(app);
    const uint8_t s = app->cursor_step;
    if(pat->notes[s] == note) return;
    pat->notes[s] = note;
    ms_engine_send(app->engine, MsEvPreview, note, 0);
}

static void step_note_change(App* app, int dir) {
    const uint8_t cur = PAT(app)->notes[app->cursor_step];
    const int n = (cur == MS_NO_NOTE) ? app->note : CLAMP((int)cur + dir, 96, 24);
    step_note_set(app, (uint8_t)n);
}

static void cycle_pattern(App* app, int dir) {
    static const char* const names[MsPatModes] = {
        "Pattern A", "Pattern B", "Pattern A+B (alternate)"};
    app->params.pat_mode = (uint8_t)((app->params.pat_mode + MsPatModes + dir) % MsPatModes);
    toast(app, names[app->params.pat_mode]);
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
    } else if(
        (ev->key == InputKeyUp || ev->key == InputKeyDown) && is_step(ev) && shift &&
        app->cursor_track == MS_TRACK_SYN) {
        step_note_change(
            app, ev->key == InputKeyUp ? 1 : -1); /* SHIFT + hoch/runter: Note dieses Schritts */
    } else if(ev->key == InputKeyUp && is_step(ev)) {
        app->cursor_track = (app->cursor_track + MS_TRACKS - 1) % MS_TRACKS;
    } else if(ev->key == InputKeyDown && is_step(ev)) {
        app->cursor_track = (app->cursor_track + 1) % MS_TRACKS;
    } else if(
        ev->key == InputKeyOk && ev->type == InputTypePress && app->rec && !shift &&
        ms_engine_is_playing(app->engine)) {
        hit_track(
            app,
            app->cursor_track,
            app->note,
            0); /* live einspielen: Zeitpunkt des Drucks zaehlt */
    } else if(ev->key == InputKeyOk && ev->type == InputTypeShort) {
        const uint8_t t = app->cursor_track, s = app->cursor_step;
        if(shift) { /* SHIFT + OK: Spur leeren */
            for(size_t i = 0; i < MS_STEPS; i++) {
                if(t < MS_TRACK_SYN)
                    PAT(app)->steps[t][i] = false;
                else
                    PAT(app)->notes[i] = MS_NO_NOTE;
            }
            toast(app, "Track cleared");
        } else if(app->rec && ms_engine_is_playing(app->engine)) {
            /* schon beim Druck aufgenommen */
        } else if(t < MS_TRACK_SYN) {
            PAT(app)->steps[t][s] = !PAT(app)->steps[t][s];
            if(PAT(app)->steps[t][s]) ms_engine_send(app->engine, MsEvDrum, t, 0);
        } else {
            PAT(app)->notes[s] = (PAT(app)->notes[s] == MS_NO_NOTE) ? app->note : MS_NO_NOTE;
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
            if(app->rec) hit_track(app, MS_TRACK_SYN, app->note, 0);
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
    const bool toggle_item =
        (it == ItemWave || it == ItemPots || it == ItemOutput || it == ItemPower ||
         it == ItemPattern || it == ItemCopy || it == ItemLight || it == ItemSaver ||
         it == ItemMidi || it == ItemMidiClock || it == ItemClear || it == ItemRec ||
         it == ItemPads);
    if(toggle_item && ev->type != InputTypeShort) return;
    switch(it) {
    case ItemWave:
        app->params.wave = (app->params.wave + MsWaveCount + dir) % MsWaveCount;
        break;
    case ItemTempo:
        app->params.bpm = (uint8_t)CLAMP(app->params.bpm + dir * 5, MS_BPM_MAX, MS_BPM_MIN);
        break;
    case ItemPattern:
        cycle_pattern(app, dir);
        break;
    case ItemCopy:
        memcpy(&app->pats[1], &app->pats[0], sizeof(MsPattern));
        toast(app, "A copied to B");
        break;
    case ItemClear: {
        MsPattern* pat = PAT(app);
        for(size_t i = 0; i < MS_STEPS; i++) {
            for(size_t t = 0; t < MS_TRACK_SYN; t++)
                pat->steps[t][i] = false;
            pat->notes[i] = MS_NO_NOTE;
        }
        toast(app, edit_index(app) ? "Pattern B cleared" : "Pattern A cleared");
        break;
    }
    case ItemRec:
        toggle_rec(app);
        break;
    case ItemPads:
        set_pads(app, !app->pads);
        break;
    case ItemLight:
        app->light_always = !app->light_always;
        apply_light(app);
        break;
    case ItemSaver:
        app->saver_sel = (uint8_t)((app->saver_sel + SAVER_OPTS + dir) % SAVER_OPTS);
        break;
    case ItemMidi:
        app->midi_on = !app->midi_on;
        apply_midi(app);
        break;
    case ItemMidiClock:
        app->params.midi_sync = (app->params.midi_sync == MsSyncSend) ? MsSyncFollow : MsSyncSend;
        app->params.midi_clock_in = false;
        break;
    case ItemMidiCh:
        if(ev->type == InputTypeShort)
            app->params.midi_ch = (uint8_t)((app->params.midi_ch + 16 + dir) % 16);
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
            toast(app, app->power_5v ? "5V on (other app)" : "Pin 1 5V off");
        } else {
            app->power_5v = ms_shield_enable_5v(app->shield);
            toast(app, app->power_5v ? "Pin 1 5V on" : "5V not available");
        }
        break;
    default: {
        if(app->pots_on && it >= ItemFilter && it <= ItemRelease) {
            toast(app, "Value set by knob");
            break;
        }
        uint8_t* v = item_value(app, it);
        if(v) *v = (uint8_t)CLAMP((int)*v + dir * stepw, 127, 0);
        break;
    }
    }
}

static void input_chaos(App* app, const InputEvent* ev) {
    if(!is_step(ev)) return;
    if(ev->key == InputKeyUp) {
        app->chaos_sel = (app->chaos_sel + ChaosItemCount - 1) % ChaosItemCount;
        return;
    }
    if(ev->key == InputKeyDown) {
        app->chaos_sel = (app->chaos_sel + 1) % ChaosItemCount;
        return;
    }
    int dir = 0;
    if(ev->key == InputKeyRight || ev->key == InputKeyOk) dir = 1;
    if(ev->key == InputKeyLeft) dir = -1;
    if(dir == 0) return;
    const ChaosItem it = (ChaosItem)app->chaos_sel;
    if(it == ChaosItemDepth) {
        const int stepw = (ev->type == InputTypeRepeat) ? 8 : 4;
        app->params.chaos_depth =
            (uint8_t)CLAMP((int)app->params.chaos_depth + dir * stepw, 127, 0);
        return;
    }
    if(ev->type != InputTypeShort) return;
    MsParams* p = &app->params;
    switch(it) {
    case ChaosItemOn:
        toggle_chaos(app, false);
        return;
    case ChaosItemIr:
        p->chaos_ir = !p->chaos_ir;
        break;
    case ChaosItemRf:
        p->chaos_rf = !p->chaos_rf;
        break;
    case ChaosItemRandom:
        p->chaos_random = !p->chaos_random;
        break;
    case ChaosItemVibro:
        p->chaos_vibro = !p->chaos_vibro;
        break;
    case ChaosItemLed:
        p->chaos_led = !p->chaos_led;
        break;
    case ChaosItemKeep:
        chaos_keep(app);
        toast(app, "Random kept in pattern");
        break;
    case ChaosItemDrop:
        chaos_drop(app);
        toast(app, "Random discarded");
        break;
    default:
        break;
    }
    apply_chaos(app);
}

/* Feedback oder Mix bei ausgeschaltetem Delay: Delay auf 1/8 einschalten, sonst haette der Regler keine Wirkung */
static void delay_auto_on(App* app) {
    app->params.dly_time = 2;
    toast(app, "Delay on: 1/8");
}

static void input_fx(App* app, const InputEvent* ev) {
    if(!is_step(ev)) return;
    if(ev->key == InputKeyUp) {
        app->fx_sel = (app->fx_sel + FxItemCount - 1) % FxItemCount;
        return;
    }
    if(ev->key == InputKeyDown) {
        app->fx_sel = (app->fx_sel + 1) % FxItemCount;
        return;
    }
    int dir = 0;
    if(ev->key == InputKeyRight || ev->key == InputKeyOk) dir = 1;
    if(ev->key == InputKeyLeft) dir = -1;
    if(!dir) return;
    MsParams* p = &app->params;
    if(app->fx_sel == FxItemDelay) {
        if(ev->type == InputTypeShort)
            p->dly_time = (uint8_t)((p->dly_time + MS_DLY_TIMES + dir) % MS_DLY_TIMES);
        return;
    }
    volatile uint8_t* v = NULL;
    switch((FxItem)app->fx_sel) {
    case FxItemFeedback:
        v = &p->dly_fb;
        break;
    case FxItemDelayMix:
        v = &p->dly_mix;
        break;
    case FxItemDrive:
        v = &p->drive;
        break;
    case FxItemCrush:
        v = &p->crush;
        break;
    case FxItemSwing:
        v = &p->swing;
        break;
    case FxItemGlide:
        v = &p->glide;
        break;
    default:
        v = &p->envmod;
        break;
    }
    const int stepw = (ev->type == InputTypeRepeat) ? 8 : 4;
    *v = (uint8_t)CLAMP((int)*v + dir * stepw, 127, 0);
    if((app->fx_sel == FxItemFeedback || app->fx_sel == FxItemDelayMix) && p->dly_time == 0)
        delay_auto_on(app);
}

static void kit_preview(App* app) {
    ms_engine_send(app->engine, MsEvDrum, app->kit_row, 0);
}

static void input_kit(App* app, const InputEvent* ev) {
    if(ev->key == InputKeyOk && ev->type == InputTypeLong) {
        toggle_play(app);
        return;
    }
    if(!is_step(ev)) return;
    MsParams* p = &app->params;
    const uint8_t t = app->kit_row;
    switch(ev->key) {
    case InputKeyUp:
        app->kit_row = (app->kit_row + MS_TRACK_SYN - 1) % MS_TRACK_SYN;
        return;
    case InputKeyDown:
        app->kit_row = (app->kit_row + 1) % MS_TRACK_SYN;
        return;
    case InputKeyOk:
        if(ev->type == InputTypeShort) app->kit_col = (app->kit_col + 1) % KitColCount;
        return;
    default:
        break;
    }
    const int dir = (ev->key == InputKeyRight) ? 1 : -1;
    if(app->kit_col == KitColTune) {
        p->tune[t] = (int8_t)CLAMP((int)p->tune[t] + dir, 12, -12);
        kit_preview(app);
    } else if(app->kit_col == KitColDecay) {
        const int stepw = (ev->type == InputTypeRepeat) ? 8 : 4;
        p->ddecay[t] = (uint8_t)CLAMP((int)p->ddecay[t] + dir * stepw, 127, 0);
        if(ev->type == InputTypeShort) kit_preview(app);
    } else if(ev->type == InputTypeShort) {
        if(dir > 0) {
            app->kit_load =
                (int8_t)t; /* Dialog oeffnet die Hauptschleife (ohne gesperrte Anzeige) */
        } else if(p->smp_len[t]) {
            ms_engine_load_sample(app->engine, t, NULL);
            app->smp_name[t][0] = 0;
            app->smp_file[t][0] = 0;
            toast(app, "Built-in sound");
            kit_preview(app);
        }
    }
}

static void handle_input(App* app, const InputEvent* ev) {
    app->last_input = furi_get_tick();
    /* Bildschirmschoner: die Taste weckt nur auf, ihr Rest bis zum Loslassen wird verschluckt */
    if(app->saver_eat >= 0 && ev->key == (InputKey)app->saver_eat) {
        if(ev->type == InputTypeRelease) app->saver_eat = -1;
        return;
    }
    if(app->saver_on) {
        app->saver_on = false;
        app->saver_eat = (ev->type == InputTypeRelease) ? -1 : (int8_t)ev->key;
        return;
    }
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
    case PageKit:
        input_kit(app, ev);
        break;
    case PageFx:
        input_fx(app, ev);
        break;
    case PageSound:
        input_sound(app, ev);
        break;
    default:
        input_chaos(app, ev);
        break;
    }
}

/* SHIFT-Ebene der Potis je Seite. i = Poti (0 FILTER, 1 RESONANCE, 2 ATTACK, 3 RELEASE), v = 0..127 */
static void shift_pot(App* app, uint8_t i, uint8_t v) {
    MsParams* p = &app->params;
    switch(app->page) {
    case PageSynth: {
        int semi = (app->note - 24) % 12, oct = (app->note - 24) / 12;
        if(i == 0) semi = v * 12 / 128;
        if(i == 1) oct = v * 6 / 128;
        if(i == 2) p->decay = v;
        if(i == 3) p->sustain = v;
        if(i < 2) {
            const uint8_t n = (uint8_t)(24 + oct * 12 + semi);
            if(n != app->note) {
                app->note = n;
                if(app->note_held) ms_engine_send(app->engine, MsEvNoteOn, app->note, 1);
            }
        }
        break;
    }
    case PageDrums:
    case PageKit: {
        const uint8_t t = (app->page == PageKit) ? app->kit_row : app->cursor_track;
        if(i == 0) {
            if(t < MS_TRACK_SYN)
                p->tune[t] = (int8_t)(v * 25 / 128 - 12);
            else
                step_note_set(app, (uint8_t)(36 + v * 48 / 127)); /* C2 ... C6 */
        }
        if(i == 1) {
            if(t < MS_TRACK_SYN)
                p->ddecay[t] = v;
            else
                p->glide = v;
        }
        if(i == 2) p->swing = v;
        if(i == 3) p->bpm = (uint8_t)(MS_BPM_MIN + v * (MS_BPM_MAX - MS_BPM_MIN) / 127);
        break;
    }
    case PageFx:
        if(i == 0) p->dly_fb = v;
        if(i == 1) p->dly_mix = v;
        if(i < 2 && p->dly_time == 0) delay_auto_on(app);
        if(i == 2) p->drive = v;
        if(i == 3) p->crush = v;
        break;
    case PageSound:
        if(i == 0) p->volume = v;
        if(i == 1) p->decay = v;
        if(i == 2) p->sustain = v;
        if(i == 3) p->glide = v;
        break;
    default:
        if(i == 0) p->chaos_depth = v;
        break;
    }
}

/* Bezeichnungen der SHIFT-Potiebene fuer die Anzeige */
static void shift_labels(App* app, const char* l[4]) {
    static const char* const dash = "-";
    l[0] = l[1] = l[2] = l[3] = dash;
    switch(app->page) {
    case PageSynth:
        l[0] = "Note", l[1] = "Octave", l[2] = "Decay", l[3] = "Sustain";
        break;
    case PageDrums:
    case PageKit: {
        const uint8_t t = (app->page == PageKit) ? app->kit_row : app->cursor_track;
        l[0] = (t < MS_TRACK_SYN) ? "Tune" : "Note";
        l[1] = (t < MS_TRACK_SYN) ? "Decay" : "Glide";
        l[2] = "Swing", l[3] = "BPM";
        break;
    }
    case PageFx:
        l[0] = "Fdback", l[1] = "DlyMix", l[2] = "Drive", l[3] = "Crush";
        break;
    case PageSound:
        l[0] = "Volume", l[1] = "Decay", l[2] = "Sustain", l[3] = "Glide";
        break;
    default:
        l[0] = "Amount";
        break;
    }
}

/* Bedienung am Shield: haelt das Display an (Modus auto) und zaehlt als Aktivitaet fuer den Bildschirmschoner */
static void shield_activity(App* app) {
    app->last_input = furi_get_tick();
    if(!app->light_always) notification_message(app->notif, &sequence_display_backlight_on);
}

static void apply_light(App* app) {
    if(app->light_always && !app->light_enforced) {
        notification_message(app->notif, &sequence_display_backlight_enforce_on);
        app->light_enforced = true;
    } else if(!app->light_always && app->light_enforced) {
        notification_message(app->notif, &sequence_display_backlight_enforce_auto);
        app->light_enforced = false;
    }
}

/* Shield-Taster (Flanken) und Potis */
static void poll_shield(App* app) {
    uint8_t pots[4];
    MsButtons b;
    if(!ms_shield_poll(app->shield, pots, &b)) return;
    bool moved = false;
    for(size_t i = 0; i < 4; i++)
        if(ms_abs((int)pots[i] - (int)app->pots[i]) >= 4)
            moved = true; /* Zittern weckt den Bildschirmschoner nicht */
    memcpy(app->pots, pots, sizeof(pots));
    /* SHIFT-Ebene gehoert zu Seite, Spur und Schritt: wechselt eins davon, erst nach Bewegung uebernehmen */
    const uint32_t ctx = ((uint32_t)app->page << 24) | ((uint32_t)app->kit_row << 16) |
                         ((uint32_t)app->cursor_track << 8) | app->cursor_step;
    if(b.shift != app->shift_shield || (b.shift && ctx != app->shift_ctx)) {
        for(size_t i = 0; i < 4; i++) {
            app->pot_ref[i] = pots[i];
            app->pot_caught[i] = false;
        }
    }
    app->shift_ctx = ctx;
    for(size_t i = 0; i < 4; i++) {
        if(!app->pot_caught[i] && ms_abs((int)pots[i] - (int)app->pot_ref[i]) >= 4) {
            app->pot_caught[i] = true;
            app->pot_applied[i] = 0xFF; /* sofort uebernehmen */
        }
    }
    if(app->pots_on) {
        if(b.shift) {
            /* nur echte Aenderungen anwenden, sonst wuerde ein ruhendes Poti jeden neu gewaehlten Schritt ueberschreiben */
            for(uint8_t i = 0; i < 4; i++)
                if(app->pot_caught[i] && pots[i] != app->pot_applied[i]) {
                    shift_pot(app, i, pots[i]);
                    app->pot_applied[i] = pots[i];
                }
        } else {
            if(app->pot_caught[0]) app->params.filter = pots[0];
            if(app->pot_caught[1]) app->params.resonance = pots[1];
            if(app->pot_caught[2]) app->params.attack = pots[2];
            if(app->pot_caught[3]) app->params.release = pots[3];
        }
    }
    const bool edge = (b.play && !app->buttons_prev.play) || (b.rec && !app->buttons_prev.rec) ||
                      (b.chaos && !app->buttons_prev.chaos) ||
                      (b.shift != app->buttons_prev.shift);
    if(edge || (moved && app->pots_on)) shield_activity(app);
    if(app->pads) {
        pads_buttons(app, &b);
    } else {
        if(b.play && !app->buttons_prev.play) {
            if(b.shift)
                cycle_pattern(app, 1); /* SHIFT + PLAY: Pattern A -> B -> A+B */
            else
                toggle_play(app);
        }
        if(b.rec && !app->buttons_prev.rec) {
            if(b.shift)
                set_pads(app, true); /* SHIFT + REC: Pad-Modus */
            else
                toggle_rec(app);
        }
        if(b.chaos && !app->buttons_prev.chaos) toggle_chaos(app, b.shift);
    }
    app->shift_shield = b.shift;
    app->buttons_prev = b;
}

static void pads_buttons(App* app, const MsButtons* b) {
    const MsButtons* o = &app->buttons_prev;
    const bool down[3] = {b->play && !o->play, b->rec && !o->rec, b->chaos && !o->chaos};
    const bool up[3] = {!b->play && o->play, !b->rec && o->rec, !b->chaos && o->chaos};
    for(uint8_t k = 0; k < 3; k++) {
        if(up[k]) pad_up(app, k);
        if(!down[k]) continue;
        if(!b->shift)
            pad_down(app, k);
        else if(k == 0)
            toggle_play(app);
        else if(k == 1)
            set_pads(app, false);
        else
            toggle_rec(app);
        if(!app->pads) return;
    }
}

/* ------------------------------------------------------------------ Anzeige */
static void draw_header(Canvas* c, App* app, const char* title) {
    canvas_set_font(c, FontPrimary);
    canvas_draw_str(c, 0, 8, title);
    canvas_set_font(c, FontSecondary);
    char buf[16];
    /* EXT: Tempo kommt von der MIDI-Clock */
    const bool ext = app->midi_on && app->params.midi_sync == MsSyncFollow &&
                     app->params.midi_clock_in;
    snprintf(buf, sizeof(buf), "%u %s", app->params.bpm, ext ? "EXT" : "BPM");
    canvas_draw_str_aligned(c, 92, 1, AlignRight, AlignTop, buf);
    if(ms_engine_is_playing(app->engine)) {
        /* Play-Dreieck */
        for(int i = 0; i < 4; i++)
            canvas_draw_line(c, 97 + i, 1 + i, 97 + i, 8 - i);
    } else {
        canvas_draw_box(c, 97, 2, 2, 6);
        canvas_draw_box(c, 100, 2, 2, 6);
    }
    if((app->params.chaos_on || app->pads) && !app->rec) {
        canvas_draw_frame(c, 105, 0, 23, 9);
        canvas_draw_str(c, app->pads ? 108 : 107, 8, app->pads ? "PAD" : "CHS");
    }
    if(app->rec) {
        canvas_draw_rbox(c, 105, 0, 23, 9, 2);
        canvas_set_color(c, ColorWhite);
        canvas_draw_str(c, 108, 8, "REC");
        canvas_set_color(c, ColorBlack);
    }
    canvas_draw_line(c, 0, 10, 127, 10);
}

/* shift_text: Hinweis, solange SHIFT am Shield gehalten wird (NULL = keiner) */
static void draw_footer(Canvas* c, App* app, const char* text, const char* shift_text) {
    canvas_set_font(c, FontSecondary);
    const bool toast_on = app->toast_until && furi_get_tick() < app->toast_until;
    if(app->pads) shift_text = "PLAY:run REC:off CHAOS:rec"; /* Pad-Modus: SHIFT-Belegung */
    const char* inv = toast_on ? app->toast :
                                 ((app->shift_shield && shift_text) ? shift_text : NULL);
    if(inv) {
        canvas_draw_box(c, 0, 55, 128, 9);
        canvas_set_color(c, ColorWhite);
        canvas_draw_str_aligned(c, 64, 56, AlignCenter, AlignTop, inv);
        canvas_set_color(c, ColorBlack);
    } else if(text) {
        canvas_draw_str_aligned(c, 64, 56, AlignCenter, AlignTop, text);
    }
}

static void draw_drums(Canvas* c, App* app) {
    draw_header(c, app, "DRUMS");
    { /* Pattern-Anzeige: A, B oder AB (abwechselnd) */
        static const char* const m[MsPatModes] = {"A", "B", "AB"};
        canvas_set_font(c, FontSecondary);
        canvas_draw_rbox(c, 39, 0, 14, 9, 2);
        canvas_set_color(c, ColorWhite);
        canvas_draw_str_aligned(
            c, 46, 1, AlignCenter, AlignTop, m[app->params.pat_mode % MsPatModes]);
        canvas_set_color(c, ColorBlack);
    }
    const int8_t play = ms_engine_current_step(app->engine);
    canvas_set_font(c, FontSecondary);
    for(uint8_t t = 0; t < MS_TRACKS; t++) {
        const int y = 12 + t * 8;
        canvas_draw_str(c, 1, y + 7, track_letters[t]);
        for(uint8_t s = 0; s < MS_STEPS; s++) {
            const int x = 11 + s * 7;
            const MsPattern* pat = PAT(app);
            const bool base = (t < MS_TRACK_SYN) ? pat->steps[t][s] :
                                                   (pat->notes[s] != MS_NO_NOTE);
            const bool on = (t < MS_TRACK_SYN) ?
                                ms_step_on(pat, &app->params, t, s) :
                                (ms_step_note(pat, &app->params, s) != MS_NO_NOTE);
            const bool changed =
                (on != base) ||
                (t == MS_TRACK_SYN && on && ms_step_note(pat, &app->params, s) != pat->notes[s]);
            if(on && changed) { /* vom Chaos-Zufall gesetzt: Rahmen mit Punkt */
                canvas_draw_frame(c, x + 1, y + 1, 5, 5);
                canvas_draw_dot(c, x + 3, y + 3);
            } else if(changed) { /* vom Zufall entfernt: leer */
            } else if(on)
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
    const uint8_t cur_note = ms_step_note(PAT(app), &app->params, app->cursor_step);
    if(app->cursor_track == MS_TRACK_SYN && cur_note != MS_NO_NOTE) {
        char n[6];
        note_text(cur_note, n, sizeof(n));
        snprintf(
            buf,
            sizeof(buf),
            "%s %u: %s  OK hold=Play",
            track_names[app->cursor_track],
            app->cursor_step + 1,
            n);
    } else {
        snprintf(
            buf,
            sizeof(buf),
            "%s %u  OK hold=Play",
            track_names[app->cursor_track],
            app->cursor_step + 1);
    }
    draw_footer(
        c,
        app,
        buf,
        app->cursor_track == MS_TRACK_SYN ? "SHIFT: ^v Note <> BPM" : "SHIFT: <> Tempo  OK Clear");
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
    /* Zeile 1 (y 13-37): Note + Wellenform | Wellen-Symbol | Huellkurve
     * Zeile 2 (y 39-45): Filter- und Resonanz-Balken, Zeile 3 (y 47-54): Potis/manuell */
    canvas_set_font(c, FontPrimary);
    canvas_draw_str(c, 2, 24, buf);
    if(app->note_held) canvas_draw_rframe(c, 0, 13, 31, 14, 2);
    canvas_set_font(c, FontSecondary);
    canvas_draw_str(c, 2, 35, wave_names[app->params.wave]);
    draw_wave_icon(c, app->params.wave, 34, 13, 28, 18);
    /* Huellkurve aus ATTACK / DECAY / SUSTAIN / RELEASE */
    const int x0 = 66, y0 = 13, w = 62, h = 24;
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
    canvas_draw_str(c, 2, 46, "F");
    canvas_draw_frame(c, 9, 40, 52, 6);
    canvas_draw_box(c, 10, 41, app->params.filter * 50 / 127, 4);
    canvas_draw_str(c, 67, 46, "R");
    canvas_draw_frame(c, 75, 40, 53, 6);
    canvas_draw_box(c, 76, 41, app->params.resonance * 51 / 127, 4);
    canvas_draw_str(c, 2, 54, app->pots_on ? "Knobs" : "manual");
    draw_footer(c, app, "OK=Note ^v Pitch <> Oct", "SHIFT: ^v Waveform");
}

static void draw_sound(Canvas* c, App* app) {
    draw_header(c, app, "SOUND");
    canvas_set_font(c, FontSecondary);
    const uint8_t rows = 4;
    uint8_t first = 0;
    if(app->sound_sel >= rows) first = app->sound_sel - rows + 1;
    elements_scrollbar_pos(c, 127, 12, 42, app->sound_sel, ItemCount);
    for(uint8_t r = 0; r < rows && first + r < ItemCount; r++) {
        const SoundItem it = (SoundItem)(first + r);
        const int y = 12 + r * 10;
        char label[16], val[20];
        val[0] = 0;
        switch(it) {
        case ItemWave:
            strlcpy(label, "Waveform", sizeof(label));
            strlcpy(val, wave_names[app->params.wave], sizeof(val));
            break;
        case ItemVolume:
            strlcpy(label, "Volume", sizeof(label));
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
        case ItemPattern: {
            static const char* const m[MsPatModes] = {"A", "B", "A+B"};
            strlcpy(label, "Pattern", sizeof(label));
            strlcpy(val, m[app->params.pat_mode % MsPatModes], sizeof(val));
            break;
        }
        case ItemCopy:
            strlcpy(label, "Copy A to B", sizeof(label));
            strlcpy(val, "OK", sizeof(val));
            break;
        case ItemClear:
            strlcpy(label, "Clear pattern", sizeof(label));
            strlcpy(val, "OK", sizeof(val));
            break;
        case ItemRec:
            strlcpy(label, "Record", sizeof(label));
            strlcpy(val, app->rec ? "on" : "off", sizeof(val));
            break;
        case ItemPads:
            strlcpy(label, "Shield buttons", sizeof(label));
            strlcpy(val, app->pads ? "pads" : "normal", sizeof(val));
            break;
        case ItemLight:
            strlcpy(label, "Display light", sizeof(label));
            strlcpy(val, app->light_always ? "always" : "auto", sizeof(val));
            break;
        case ItemSaver:
            strlcpy(label, "Dolphin", sizeof(label));
            if(saver_secs[app->saver_sel])
                snprintf(val, sizeof(val), "after %us", saver_secs[app->saver_sel]);
            else
                strlcpy(val, "off", sizeof(val));
            break;
        case ItemMidi:
            strlcpy(label, "MIDI (J3)", sizeof(label));
            strlcpy(val, app->midi_on ? "on" : "off", sizeof(val));
            break;
        case ItemMidiClock:
            strlcpy(label, "MIDI clock", sizeof(label));
            strlcpy(val, app->params.midi_sync == MsSyncSend ? "send" : "follow", sizeof(val));
            break;
        case ItemMidiCh:
            strlcpy(label, "MIDI channel", sizeof(label));
            snprintf(val, sizeof(val), "%u", app->params.midi_ch + 1u);
            break;
        case ItemFilter:
            strlcpy(label, "Filter", sizeof(label));
            break;
        case ItemResonance:
            strlcpy(label, "Resonance", sizeof(label));
            break;
        case ItemAttack:
            strlcpy(label, "Attack", sizeof(label));
            break;
        case ItemRelease:
            strlcpy(label, "Release", sizeof(label));
            break;
        case ItemPots:
            strlcpy(label, "Knobs", sizeof(label));
            strlcpy(val, app->pots_on ? "on" : "off", sizeof(val));
            break;
        case ItemOutput:
            strlcpy(label, "Output", sizeof(label));
            strlcpy(val, app->output == MsOutputShield ? "Shield" : "Flipper", sizeof(val));
            break;
        case ItemPower:
            strlcpy(label, "5V Pin 1", sizeof(label));
            strlcpy(val, app->power_5v ? "on" : "off", sizeof(val));
            break;
        default:
            break;
        }
        if(!val[0]) {
            uint8_t* v = item_value(app, it);
            const bool from_pot = app->pots_on && it >= ItemFilter && it <= ItemRelease;
            snprintf(val, sizeof(val), from_pot ? "%u knob" : "%u", v ? *v : 0);
        }
        if(it == app->sound_sel) {
            canvas_draw_box(c, 0, y, 124, 10);
            canvas_set_color(c, ColorWhite);
        }
        canvas_draw_str(c, 3, y + 8, label);
        canvas_draw_str_aligned(c, 121, y + 1, AlignRight, AlignTop, val);
        canvas_set_color(c, ColorBlack);
    }
    draw_footer(c, app, "^v Item  <> Value", "SHIFT+CHAOS = Panic");
}

/* Liste mit 4 sichtbaren Zeilen und Scrollbalken (FX) */
static void
    draw_rows(Canvas* c, uint8_t sel, uint8_t count, const char* const* labels, char vals[][12]) {
    const uint8_t rows = 4;
    uint8_t first = 0;
    if(sel >= rows) first = sel - rows + 1;
    elements_scrollbar_pos(c, 127, 12, 42, sel, count);
    for(uint8_t r = 0; r < rows && first + r < count; r++) {
        const uint8_t it = first + r;
        const int y = 12 + r * 10;
        if(it == sel) {
            canvas_draw_box(c, 0, y, 124, 10);
            canvas_set_color(c, ColorWhite);
        }
        canvas_draw_str(c, 3, y + 8, labels[it]);
        canvas_draw_str_aligned(c, 121, y + 1, AlignRight, AlignTop, vals[it]);
        canvas_set_color(c, ColorBlack);
    }
}

static void draw_fx(Canvas* c, App* app) {
    draw_header(c, app, "FX");
    canvas_set_font(c, FontSecondary);
    static const char* const labels[FxItemCount] = {
        "Delay", "Feedback", "Delay mix", "Drive", "Crush", "Swing", "Glide", "Env mod"};
    static const char* const times[MS_DLY_TIMES] = {"off", "1/16", "1/8", "3/16", "1/4"};
    const MsParams* p = &app->params;
    char vals[FxItemCount][12];
    strlcpy(vals[FxItemDelay], times[p->dly_time % MS_DLY_TIMES], sizeof(vals[0]));
    const uint8_t nums[FxItemCount] = {
        0, p->dly_fb, p->dly_mix, p->drive, p->crush, p->swing, p->glide, p->envmod};
    for(uint8_t i = 1; i < FxItemCount; i++)
        snprintf(vals[i], sizeof(vals[0]), "%u", nums[i]);
    draw_rows(c, app->fx_sel, FxItemCount, labels, vals);
    draw_footer(c, app, "^v Item  <> Value", "SHIFT+CHAOS = Panic");
}

static void draw_kit(Canvas* c, App* app) {
    draw_header(c, app, "KIT");
    canvas_set_font(c, FontSecondary);
    const MsParams* p = &app->params;
    static const int col_x[KitColCount] = {14, 40, 66}; /* linke Kante je Spalte */
    static const int col_w[KitColCount] = {24, 24, 61};
    canvas_draw_str(c, 16, 19, "Tune");
    canvas_draw_str(c, 41, 19, "Decay");
    canvas_draw_str(c, 68, 19, "Sound");
    for(uint8_t t = 0; t < MS_TRACK_SYN; t++) {
        const int y = 21 + t * 8;
        canvas_draw_str(c, 2, y + 7, track_letters[t]);
        char v[KitColCount][16];
        snprintf(v[0], sizeof(v[0]), "%+d", p->tune[t]);
        snprintf(v[1], sizeof(v[1]), "%u", p->ddecay[t]);
        strlcpy(v[2], p->smp_len[t] ? app->smp_name[t] : "built-in", sizeof(v[2]));
        for(uint8_t k = 0; k < KitColCount; k++) {
            const bool sel = (t == app->kit_row && k == app->kit_col);
            if(sel) {
                canvas_draw_box(c, col_x[k], y, col_w[k], 9);
                canvas_set_color(c, ColorWhite);
            }
            canvas_draw_str(c, col_x[k] + 2, y + 7, v[k]);
            canvas_set_color(c, ColorBlack);
        }
        if(t == app->kit_row) canvas_draw_str(c, 8, y + 7, ">");
    }
    const char* hint = (app->kit_col == KitColSound) ? "OK Col > Load WAV < Off" :
                                                       "OK Column  <> Value";
    draw_footer(c, app, hint, "SHIFT+CHAOS = Panic");
}

/* SHIFT gehalten: Belegung der 4 Potis ueber der Hilfezeile einblenden */
static void draw_shift_knobs(Canvas* c, App* app) {
    if(!app->shift_shield || !app->pots_on) return;
    const char* l[4];
    shift_labels(app, l);
    canvas_set_font(c, FontSecondary);
    canvas_set_color(c, ColorWhite);
    canvas_draw_box(c, 0, 44, 128, 11);
    canvas_set_color(c, ColorBlack);
    canvas_draw_frame(c, 0, 44, 128, 11);
    for(int i = 0; i < 4; i++) {
        canvas_draw_str_aligned(c, 16 + i * 32, 46, AlignCenter, AlignTop, l[i]);
        if(i) canvas_draw_line(c, i * 32, 45, i * 32, 53);
    }
}

static void draw_meter(Canvas* c, int x, const char* label, uint8_t level, bool active) {
    canvas_draw_str_aligned(c, x + 4, 12, AlignCenter, AlignTop, label);
    canvas_draw_frame(c, x, 21, 9, 32);
    if(!active) {
        canvas_draw_line(c, x, 21, x + 8, 52);
        return;
    }
    const int h = level * 30 / 100;
    if(h > 0) canvas_draw_box(c, x + 1, 52 - h, 7, h);
}

static void draw_chaos(Canvas* c, App* app) {
    draw_header(c, app, "CHAOS");
    canvas_set_font(c, FontSecondary);
    const MsParams* p = &app->params;
    const uint8_t rows = 5;
    uint8_t first = 0;
    if(app->chaos_sel >= rows) first = app->chaos_sel - rows + 1;
    for(uint8_t r = 0; r < rows && first + r < ChaosItemCount; r++) {
        const ChaosItem it = (ChaosItem)(first + r);
        const int y = 11 + r * 9;
        char label[18], val[8];
        val[0] = 0;
        switch(it) {
        case ChaosItemOn:
            strlcpy(label, "Chaos", sizeof(label));
            strlcpy(val, p->chaos_on ? "ON" : "off", sizeof(val));
            break;
        case ChaosItemIr:
            strlcpy(label, "Infrared", sizeof(label));
            strlcpy(val, p->chaos_ir ? "on" : "off", sizeof(val));
            break;
        case ChaosItemRf:
            strlcpy(label, "Radio 433", sizeof(label));
            strlcpy(val, p->chaos_rf ? "on" : "off", sizeof(val));
            break;
        case ChaosItemRandom:
            strlcpy(label, "Random", sizeof(label));
            strlcpy(val, p->chaos_random ? "on" : "off", sizeof(val));
            break;
        case ChaosItemVibro:
            strlcpy(label, "Vibration", sizeof(label));
            strlcpy(val, p->chaos_vibro ? "on" : "off", sizeof(val));
            break;
        case ChaosItemLed:
            strlcpy(label, "LED", sizeof(label));
            strlcpy(val, p->chaos_led ? "on" : "off", sizeof(val));
            break;
        case ChaosItemDepth:
            strlcpy(label, "Amount", sizeof(label));
            snprintf(val, sizeof(val), "%u", p->chaos_depth);
            break;
        case ChaosItemKeep:
            strlcpy(label, "Keep random", sizeof(label));
            break;
        default:
            strlcpy(label, "Discard random", sizeof(label));
            break;
        }
        if(it == app->chaos_sel) {
            canvas_draw_box(c, 0, y, 102, 9);
            canvas_set_color(c, ColorWhite);
        }
        canvas_draw_str(c, 2, y + 8, label);
        canvas_draw_str_aligned(c, 100, y + 1, AlignRight, AlignTop, val);
        canvas_set_color(c, ColorBlack);
    }
    draw_meter(c, 106, "IR", p->meter_ir, p->chaos_on && p->chaos_ir);
    draw_meter(c, 118, "RF", p->meter_rf, p->chaos_on && ms_chaos_radio_running(app->chaos));
    /* zuletzt erkanntes Signal 3 s lang anzeigen */
    char sig[28];
    const char* sig_text = NULL;
    if(p->sig_seq != app->sig_seq_seen) {
        app->sig_seq_seen = p->sig_seq;
        app->sig_until = furi_get_tick() + 3000;
    }
    if(p->chaos_on && app->sig_until && furi_get_tick() < app->sig_until) {
        switch(p->sig_src) {
        case MsSigIr: {
            const char* name = infrared_get_protocol_name((InfraredProtocol)p->sig_proto);
            snprintf(
                sig,
                sizeof(sig),
                "IR %s %lX:%lX",
                name ? name : "?",
                (unsigned long)p->sig_addr,
                (unsigned long)p->sig_cmd);
            break;
        }
        case MsSigIrRaw:
            snprintf(sig, sizeof(sig), "IR unknown #%04lX", (unsigned long)p->sig_cmd);
            break;
        default:
            snprintf(sig, sizeof(sig), "433 MHz #%04lX", (unsigned long)p->sig_cmd);
            break;
        }
        sig_text = sig;
    }
    draw_footer(c, app, sig_text, "SHIFT+CHAOS = Panic"); /* Signal, Meldung oder SHIFT-Hinweis */
}

/* ------------------------------------------------------------------ Bildschirmschoner: Delfin spielt mit
 * Buehne mit schwarzem Hintergrund im Stil der Flipper-Animationen. Der Delfin (eigene Zeichnung,
 * tools/make_dolphin.py) spielt im echten Takt: Pads und Lauflicht folgen dem Sequencer, die Arme schlagen
 * bei Treffern, der Kopf nickt auf jede Viertel, die Lautsprecher pumpen mit der Kick.
 * Laeuft nichts, schlaeft er auf dem Geraet ein. Erst Maske weiss, dann Linien schwarz zeichnen. */
static void draw_masked(Canvas* c, int x, int y, const Icon* mask, const Icon* lines) {
    canvas_set_bitmap_mode(c, true); /* leere Pixel durchsichtig lassen */
    canvas_set_color(c, ColorWhite);
    canvas_draw_icon(c, x, y, mask);
    canvas_set_color(c, ColorBlack);
    canvas_draw_icon(c, x, y, lines);
    canvas_set_bitmap_mode(c, false);
}

static void draw_note_glyph(Canvas* c, int x, int y) {
    canvas_draw_disc(c, x, y, 1);
    canvas_draw_line(c, x + 1, y, x + 1, y - 5);
    canvas_draw_line(c, x + 1, y - 5, x + 3, y - 3);
}

static void draw_speaker(Canvas* c, int x, bool kick) {
    canvas_draw_frame(c, x, 20, 20, 33);
    const int r = kick ? 7 : 6;
    canvas_draw_circle(c, x + 9, 40, r);
    if(kick) canvas_draw_circle(c, x + 9, 40, r - 2);
    canvas_draw_disc(c, x + 9, 40, 2);
    canvas_draw_circle(c, x + 9, 26, 2);
}

static void draw_saver(Canvas* c, App* app) {
    const uint32_t t = furi_get_tick() - app->saver_t0;
    const bool playing = ms_engine_is_playing(app->engine);
    int8_t st = ms_engine_current_step(app->engine);
    if(st < 0) st = 0;
    const MsPattern* pat = &app->pats[playing ? (app->params.pat_playing & 1u) : edit_index(app)];
    bool hit[4] = {false, false, false, false};
    for(uint8_t k = 0; k < 4 && playing; k++)
        hit[k] = ms_step_on(pat, &app->params, k, (uint8_t)st);
    const uint8_t note = playing ? ms_step_note(pat, &app->params, (uint8_t)st) : MS_NO_NOTE;
    const bool keys_scene = playing &&
                            ((t / 8000u) % 2u) == 1u; /* alle 8 s: Drum-Machine <-> Keyboard */

    canvas_set_color(c, ColorBlack);
    canvas_draw_box(c, 0, 0, 128, 64);
    canvas_set_color(c, ColorWhite);
    /* Sterne, funkeln langsam */
    static const uint8_t stars[][2] = {
        {6, 4}, {20, 10}, {100, 6}, {118, 14}, {60, 1}, {86, 11}, {32, 2}};
    for(size_t i = 0; i < COUNT_OF(stars); i++)
        if(((t / 700u) + i) % 5u) canvas_draw_dot(c, stars[i][0], stars[i][1]);
    draw_speaker(c, 2, hit[0]);
    draw_speaker(c, 106, hit[0]);

    /* Delfin: taucht zu Beginn hinter dem Geraet auf, nickt im Takt, schlaeft bei Stopp */
    const int dx = 38;
    int dy = 2;
    if(!playing)
        dy = 13; /* Kopf liegt auf dem Geraet */
    else if(st % 4 == 0)
        dy = 3;
    if(t < 700) dy += (int)(40u - 40u * t / 700u);
    draw_masked(c, dx, dy, &I_dph_body_m, &I_dph_body);
    const bool blink = !playing || (t % 4000u) < 160u || (keys_scene && note != MS_NO_NOTE);
    if(blink) { /* Augen zu: Lid als Bogen */
        canvas_set_color(c, ColorWhite);
        canvas_draw_box(c, dx + 28, dy + 11, 6, 7);
        canvas_set_color(c, ColorBlack);
        canvas_draw_line(c, dx + 29, dy + 15, dx + 32, dy + 15);
        canvas_draw_dot(c, dx + 28, dy + 14);
        canvas_draw_dot(c, dx + 33, dy + 14);
    }

    /* Instrument im Vordergrund */
    const int bx = 22, by = 44;
    canvas_set_color(c, ColorWhite);
    canvas_draw_box(c, bx, by, 84, 20);
    canvas_set_color(c, ColorBlack);
    canvas_draw_frame(c, bx, by, 84, 20);
    int arm_l = dx + 3, arm_r = dx + 26;
    bool down_l = false, down_r = false;
    if(!keys_scene) {
        for(int i = 0; i < MS_STEPS; i++) { /* Lauflicht */
            const int x = bx + 3 + i * 5;
            if(playing && i == st)
                canvas_draw_box(c, x, by + 3, 3, 3);
            else
                canvas_draw_dot(c, x + 1, by + 4);
        }
        for(int k = 0; k < 4; k++) {
            const int x = bx + 5 + k * 19;
            if(hit[k])
                canvas_draw_box(c, x, by + 9, 14, 8);
            else
                canvas_draw_frame(c, x, by + 9, 14, 8);
        }
        down_l = hit[0] || hit[1];
        down_r = hit[2] || hit[3];
    } else {
        /* Keyboard: 14 weisse Tasten (2 Oktaven), gespielte Taste gedrueckt */
        static const int8_t white_of[12] = {0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6};
        int pressed_w = -1, pressed_b = -1;
        if(note != MS_NO_NOTE) {
            const int oct = (note / 12) % 2, n = note % 12;
            if(white_of[n] >= 0)
                pressed_w = oct * 7 + white_of[n];
            else
                pressed_b = oct * 7 + white_of[n - 1];
        }
        const int kx = bx + 2, ky = by + 4;
        for(int k = 0; k < 14; k++) {
            if(k == pressed_w)
                canvas_draw_box(c, kx + k * 6, ky, 6, 15);
            else
                canvas_draw_frame(c, kx + k * 6, ky, 7, 15);
        }
        for(int k = 0; k < 14; k++) {
            const int m = k % 7;
            if(m == 2 || m == 6 || k == 13) continue; /* nach E und H keine schwarze Taste */
            const int x = kx + k * 6 + 4;
            canvas_set_color(c, ColorWhite);
            canvas_draw_box(c, x - 1, ky, 7, 10);
            canvas_set_color(c, ColorBlack);
            if(k == pressed_b)
                canvas_draw_frame(c, x, ky, 5, 9);
            else
                canvas_draw_box(c, x, ky, 5, 9);
        }
        if(note != MS_NO_NOTE) { /* rechte Flosse wandert zur gespielten Taste */
            const int key = pressed_w >= 0 ? pressed_w : pressed_b;
            arm_r = CLAMP(kx + key * 6 - 6, dx + 34, dx + 14);
            down_r = true;
        }
        down_l = playing && (st % 8 == 0);
    }
    if(playing || t < 700) {
        draw_masked(c, arm_l, dy + (down_l ? 30 : 25), &I_dph_arm_l_m, &I_dph_arm_l);
        draw_masked(c, arm_r, dy + (down_r ? 30 : 25), &I_dph_arm_r_m, &I_dph_arm_r);
    }

    canvas_set_color(c, ColorWhite);
    canvas_set_font(c, FontSecondary);
    if(playing) {
        /* Noten steigen aus den Lautsprechern */
        for(int i = 0; i < 4; i++) {
            const uint32_t ph = (t / 40u + (uint32_t)i * 17u) % 40u;
            const int x = (i % 2 ? 110 : 6) + (int)((ph / 6u) % 2u) + (i / 2) * 7;
            const int y = 18 - (int)ph / 2;
            if(y > 2) draw_note_glyph(c, x, y);
        }
    } else {
        /* Zzz */
        const uint32_t ph = (t / 450u) % 6u;
        canvas_draw_str(c, dx + 40 + (int)ph * 2, 18 - (int)ph * 2, "z");
        if(ph > 2) canvas_draw_str(c, dx + 46 + (int)ph, 12 - (int)ph, "Z");
    }
    canvas_set_color(c, ColorBlack);
}

static void draw_callback(Canvas* c, void* ctx) {
    App* app = ctx;
    if(furi_mutex_acquire(app->mutex, 25) != FuriStatusOk) return;
    canvas_clear(c);
    if(app->saver_on) {
        draw_saver(c, app);
        furi_mutex_release(app->mutex);
        return;
    }
    switch(app->page) {
    case PageDrums:
        draw_drums(c, app);
        break;
    case PageSynth:
        draw_synth(c, app);
        break;
    case PageKit:
        draw_kit(c, app);
        break;
    case PageFx:
        draw_fx(c, app);
        break;
    case PageSound:
        draw_sound(c, app);
        break;
    default:
        draw_chaos(c, app);
        break;
    }
    draw_shift_knobs(c, app);
    furi_mutex_release(app->mutex);
}

static void input_callback(InputEvent* ev, void* ctx) {
    App* app = ctx;
    furi_message_queue_put(app->input_queue, ev, FuriWaitForever);
}

/* ------------------------------------------------------------------ Start */
static void pattern_demo(MsPattern* p) {
    memset((void*)p, 0, sizeof(MsPattern));
    for(size_t i = 0; i < MS_STEPS; i++) {
        p->notes[i] = MS_NO_NOTE;
        p->chaos_notes[i] = MS_NO_NOTE;
    }
    for(size_t i = 0; i < MS_STEPS; i += 4)
        p->steps[0][i] = true; /* Kick 1/5/9/13 */
    p->steps[1][4] = true; /* Snare 5/13 */
    p->steps[1][12] = true;
    for(size_t i = 0; i < MS_STEPS; i += 2)
        p->steps[2][i] = true; /* HiHat */
}

/* WAV auswaehlen und laden; laeuft ohne gesperrte Anzeige, weil der Dialog den GUI-Thread braucht */
static void kit_load_sample(App* app) {
    const uint8_t t = (uint8_t)app->kit_load;
    app->kit_load = -1;
    Storage* st = furi_record_open(RECORD_STORAGE);
    storage_simply_mkdir(st, EXT_PATH("apps_data/music_studio"));
    storage_simply_mkdir(st, SAMPLE_DIR);
    furi_record_close(RECORD_STORAGE);
    DialogsApp* dialogs = furi_record_open(RECORD_DIALOGS);
    /* Startpfad muss eine Datei im Ordner sein, sonst oeffnet der Browser den uebergeordneten Ordner */
    FuriString* path = furi_string_alloc();
    if(app->smp_last[0])
        furi_string_printf(path, "%s/%s", SAMPLE_DIR, app->smp_last);
    else
        furi_string_printf(path, "%s/x.wav", SAMPLE_DIR);
    DialogsFileBrowserOptions opt;
    dialog_file_browser_set_basic_options(&opt, ".wav", NULL);
    opt.base_path = SAMPLE_DIR;
    view_port_enabled_set(app->view_port, false);
    const bool chosen = dialog_file_browser_show(dialogs, path, path, &opt);
    view_port_enabled_set(app->view_port, true);
    furi_record_close(RECORD_DIALOGS);
    FURI_LOG_D("MusicStudio", "Dialog %d: %s", chosen, furi_string_get_cstr(path));
    if(chosen) {
        const char* err = ms_engine_load_sample(app->engine, t, furi_string_get_cstr(path));
        furi_mutex_acquire(app->mutex, FuriWaitForever);
        if(err) {
            toast(app, err);
        } else {
            const char* full = furi_string_get_cstr(path);
            const char* base = strrchr(full, '/');
            base = base ? base + 1 : full;
            strlcpy(app->smp_name[t], base, sizeof(app->smp_name[t]));
            strlcpy(app->smp_last, base, sizeof(app->smp_last));
            strlcpy(app->smp_file[t], base, sizeof(app->smp_file[t]));
            char* dot = strrchr(app->smp_name[t], '.');
            if(dot) *dot = 0;
            toast(app, "Sample loaded");
            kit_preview(app);
        }
        furi_mutex_release(app->mutex);
    }
    furi_string_free(path);
}

/* ------------------------------------------------------------------ Sitzung speichern */
/* Pattern A/B und Einstellungen in apps_data/music_studio/session.mss. Nur Bytes, kein Fuellbyte im Aufbau.
 * Neue Felder nur hinten anhaengen: eine aeltere, kuerzere Datei laesst sie auf dem Startwert. */
#define SESSION_MAGIC "MSS1"
typedef struct {
    char magic[4];
    uint8_t steps[2][MS_TRACKS - 1][MS_STEPS];
    uint8_t notes[2][MS_STEPS];
    uint8_t filter, resonance, attack, release, decay, sustain, volume, wave, bpm;
    uint8_t chaos_ir, chaos_rf, chaos_random, chaos_vibro, chaos_led, chaos_depth;
    int8_t tune[MS_TRACKS - 1];
    uint8_t ddecay[MS_TRACKS - 1];
    uint8_t swing, glide, envmod, drive, crush, dly_time, dly_fb, dly_mix;
    uint8_t pat_mode, midi_ch, midi_sync, midi_on;
    uint8_t note, light_always, saver_sel;
    char smp_file[MS_TRACKS - 1][64];
} Session;

static void session_from_app(App* app, Session* f) {
    const MsParams* p = &app->params;
    memcpy(f->magic, SESSION_MAGIC, 4);
    for(size_t k = 0; k < 2; k++)
        for(size_t i = 0; i < MS_STEPS; i++) {
            for(size_t t = 0; t < MS_TRACK_SYN; t++)
                f->steps[k][t][i] = app->pats[k].steps[t][i];
            f->notes[k][i] = app->pats[k].notes[i];
        }
    f->filter = p->filter;
    f->resonance = p->resonance;
    f->attack = p->attack;
    f->release = p->release;
    f->decay = p->decay;
    f->sustain = p->sustain;
    f->volume = p->volume;
    f->wave = p->wave;
    f->bpm = p->bpm;
    f->chaos_ir = p->chaos_ir;
    f->chaos_rf = p->chaos_rf;
    f->chaos_random = p->chaos_random;
    f->chaos_vibro = p->chaos_vibro;
    f->chaos_led = p->chaos_led;
    f->chaos_depth = p->chaos_depth;
    for(size_t t = 0; t < MS_TRACK_SYN; t++) {
        f->tune[t] = p->tune[t];
        f->ddecay[t] = p->ddecay[t];
        memcpy(f->smp_file[t], app->smp_file[t], sizeof(f->smp_file[t]));
    }
    f->swing = p->swing;
    f->glide = p->glide;
    f->envmod = p->envmod;
    f->drive = p->drive;
    f->crush = p->crush;
    f->dly_time = p->dly_time;
    f->dly_fb = p->dly_fb;
    f->dly_mix = p->dly_mix;
    f->pat_mode = p->pat_mode;
    f->midi_ch = p->midi_ch;
    f->midi_sync = p->midi_sync;
    f->midi_on = app->midi_on;
    f->note = app->note;
    f->light_always = app->light_always;
    f->saver_sel = app->saver_sel;
}

static uint8_t v127(uint8_t v) {
    return v > 127 ? 127 : v;
}

/* Werte begrenzen: eine beschaedigte Datei darf nichts Ungueltiges in die Engine bringen */
static void session_to_app(App* app, const Session* f) {
    MsParams* p = &app->params;
    for(size_t k = 0; k < 2; k++)
        for(size_t i = 0; i < MS_STEPS; i++) {
            for(size_t t = 0; t < MS_TRACK_SYN; t++)
                app->pats[k].steps[t][i] = f->steps[k][t][i] != 0;
            const uint8_t n = f->notes[k][i];
            app->pats[k].notes[i] = (n >= 24 && n <= 96) ? n : MS_NO_NOTE;
        }
    p->filter = v127(f->filter);
    p->resonance = v127(f->resonance);
    p->attack = v127(f->attack);
    p->release = v127(f->release);
    p->decay = v127(f->decay);
    p->sustain = v127(f->sustain);
    p->volume = v127(f->volume);
    p->wave = f->wave % MsWaveCount;
    p->bpm = (uint8_t)CLAMP(f->bpm, MS_BPM_MAX, MS_BPM_MIN);
    p->chaos_ir = f->chaos_ir != 0;
    p->chaos_rf = f->chaos_rf != 0;
    p->chaos_random = f->chaos_random != 0;
    p->chaos_vibro = f->chaos_vibro != 0;
    p->chaos_led = f->chaos_led != 0;
    p->chaos_depth = v127(f->chaos_depth);
    for(size_t t = 0; t < MS_TRACK_SYN; t++) {
        p->tune[t] = (int8_t)CLAMP(f->tune[t], 12, -12);
        p->ddecay[t] = v127(f->ddecay[t]);
        memcpy(app->smp_file[t], f->smp_file[t], sizeof(app->smp_file[t]));
        app->smp_file[t][sizeof(app->smp_file[t]) - 1] = 0;
    }
    p->swing = v127(f->swing);
    p->glide = v127(f->glide);
    p->envmod = v127(f->envmod);
    p->drive = v127(f->drive);
    p->crush = v127(f->crush);
    p->dly_time = f->dly_time > 4 ? 4 : f->dly_time;
    p->dly_fb = v127(f->dly_fb);
    p->dly_mix = v127(f->dly_mix);
    p->pat_mode = f->pat_mode % MsPatModes;
    p->midi_ch = f->midi_ch & 15u;
    p->midi_sync = f->midi_sync ? MsSyncFollow : MsSyncSend;
    app->midi_on = f->midi_on != 0;
    app->note = (uint8_t)CLAMP(f->note, 96, 24);
    app->light_always = f->light_always != 0;
    app->saver_sel = f->saver_sel % SAVER_OPTS;
}

static void session_save(App* app) {
    Session* f = malloc(sizeof(Session));
    memset(f, 0, sizeof(Session));
    session_from_app(app, f);
    Storage* st = furi_record_open(RECORD_STORAGE);
    storage_simply_mkdir(st, EXT_PATH("apps_data/music_studio"));
    File* file = storage_file_alloc(st);
    bool ok = storage_file_open(file, SESSION_PATH, FSAM_WRITE, FSOM_CREATE_ALWAYS) &&
              storage_file_write(file, f, sizeof(Session)) == sizeof(Session);
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
    if(!ok) FURI_LOG_E("MusicStudio", "Session not saved");
    free(f);
}

/* Beim Start: gespeicherte Sitzung laden (fehlt sie, bleibt das Demo-Pattern), danach die Samples */
static void session_load(App* app) {
    Session* f = malloc(sizeof(Session));
    memset(f, 0, sizeof(Session));
    session_from_app(app, f); /* Startwerte fuer Felder, die eine aeltere Datei nicht hat */
    Storage* st = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(st);
    bool ok = false;
    if(storage_file_open(file, SESSION_PATH, FSAM_READ, FSOM_OPEN_EXISTING)) {
        Session tmp;
        memcpy(&tmp, f, sizeof(Session));
        const size_t n = storage_file_read(file, &tmp, sizeof(Session));
        if(n >= offsetof(Session, filter) && memcmp(tmp.magic, SESSION_MAGIC, 4) == 0) {
            memcpy(f, &tmp, sizeof(Session));
            ok = true;
        }
    }
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
    if(ok) {
        session_to_app(app, f);
        FuriString* path = furi_string_alloc();
        for(uint8_t t = 0; t < MS_TRACK_SYN; t++) {
            if(!app->smp_file[t][0]) continue;
            furi_string_printf(path, "%s/%s", SAMPLE_DIR, app->smp_file[t]);
            if(ms_engine_load_sample(app->engine, t, furi_string_get_cstr(path))) {
                app->smp_file[t][0] = 0; /* Datei fehlt: eingebauter Klang */
                continue;
            }
            strlcpy(app->smp_name[t], app->smp_file[t], sizeof(app->smp_name[t]));
            char* dot = strrchr(app->smp_name[t], '.');
            if(dot) *dot = 0;
        }
        furi_string_free(path);
    }
    free(f);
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
        .bpm = 120,
        .chaos_ir = true,
        .chaos_rf = true,
        .chaos_random = true,
        .chaos_vibro = true,
        .chaos_led = true,
        .chaos_depth = 64,
        .ddecay = {64, 64, 64, 64},
        .dly_time = 2, /* 1/8, aber Mix 0: Delay-Mix-Regler wirkt sofort */
        .dly_fb = 48,
        .dly_mix = 0};
    for(size_t i = 0; i < 4; i++)
        app->pot_caught[i] = true; /* beim Start gelten die Potis sofort */
    app->kit_load = -1;
    pattern_demo(&app->pats[0]);
    memcpy(&app->pats[1], &app->pats[0], sizeof(MsPattern)); /* B startet als Kopie von A */
    app->light_always = true;
    app->saver_sel = 2; /* Delfin nach 15 s */
    app->pad_note = MS_NO_NOTE;
    for(size_t k = 0; k < 3; k++)
        app->pad_held[k] = MS_NO_NOTE;
    app->saver_eat = -1;
    app->fx_last_step = -1;
    app->note = 60; /* C4 */
    app->running = true;
    app->output = MsOutputShield;
    app->pots_on = true;

    app->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    app->input_queue = furi_message_queue_alloc(16, sizeof(InputEvent));
    app->shield = ms_shield_alloc();
    if(!ms_shield_present(app->shield)) {
        /* ohne Shield: eingebauter Lautsprecher, Potis aus (offene ADC-Pins liefern Zufallswerte) */
        app->output = MsOutputInternal;
        app->pots_on = false;
    }
    app->engine = ms_engine_alloc(&app->params, app->pats);
    app->midi = ms_midi_alloc();
    ms_engine_set_midi(app->engine, app->midi);
    app->chaos = ms_chaos_alloc(&app->params);
    app->notif = furi_record_open(RECORD_NOTIFICATION);
    apply_light(app);
    app->last_input = furi_get_tick();
    { /* Ordner fuer eigene Samples anlegen, damit man ihn per qFlipper findet */
        Storage* st = furi_record_open(RECORD_STORAGE);
        storage_simply_mkdir(st, EXT_PATH("apps_data/music_studio"));
        storage_simply_mkdir(st, SAMPLE_DIR);
        furi_record_close(RECORD_STORAGE);
    }
    session_load(app); /* Pattern und Einstellungen vom letzten Mal */
    apply_light(app);
    if(app->midi_on) apply_midi(app);
    apply_output(app);
    if(!ms_shield_present(app->shield))
        toast(app, "No shield: Flipper speaker");
    else if(!ms_shield_has_chaos_button(app->shield))
        toast(app, "USART busy: CHAOS via menu");

    app->view_port = view_port_alloc();
    view_port_draw_callback_set(app->view_port, draw_callback, app);
    view_port_input_callback_set(app->view_port, input_callback, app);
    app->gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(app->gui, app->view_port, GuiLayerFullscreen);

    uint32_t last_poll = 0, last_midi_log = 0;
    uint8_t frame_div = 0;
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
            /* Bildschirmschoner nur mit ca. 12 Bildern/s: spart Akku und entlastet die USB-Bildschirmuebertragung */
            if(!app->saver_on || ++frame_div >= 4) {
                frame_div = 0;
                view_port_update(app->view_port);
            }
        }
        fx_tick(app);
        if(app->midi_on && now - last_midi_log >= furi_ms_to_ticks(2000)) {
            /* Diagnose (Log-Stufe debug): empfangene Bytes, Rahmenfehler, verworfene Sendebytes */
            uint32_t rx, err, drop;
            ms_midi_stats(app->midi, &rx, &err, &drop);
            FURI_LOG_D("MsMidi", "MIDI rx %lu, errors %lu, tx dropped %lu", rx, err, drop);
            last_midi_log = now;
        }
        if(app->kit_load >= 0) kit_load_sample(app);
        const uint32_t wait = (uint32_t)saver_secs[app->saver_sel] * 1000u;
        if(!app->saver_on && wait && furi_get_tick() - app->last_input >= furi_ms_to_ticks(wait)) {
            app->saver_on = true;
            app->saver_t0 = furi_get_tick();
        }
    }

    session_save(app); /* Pattern und Einstellungen fuer den naechsten Start */
    /* Zuerst die Anzeige abmelden: danach ruft der GUI-Thread draw_callback nicht mehr auf */
    view_port_enabled_set(app->view_port, false);
    gui_remove_view_port(app->gui, app->view_port);
    view_port_free(app->view_port);
    furi_record_close(RECORD_GUI);
    ms_engine_send(app->engine, MsEvStop, 0, 0);
    app->midi_on = false;
    apply_midi(app);
    ms_engine_free(app->engine); /* stoppt den Audio-Interrupt, der MIDI sendet */
    ms_midi_free(app->midi);
    app->params.chaos_on = false;
    ms_chaos_free(app->chaos); /* Funk aus, IR-Pin frei */
    fx_off(app);
    notification_message(app->notif, &sequence_reset_vibro);
    notification_message(app->notif, &sequence_reset_rgb);
    app->light_always = false;
    apply_light(app); /* Display-Licht wieder der Flipper-Einstellung ueberlassen */
    furi_record_close(RECORD_NOTIFICATION);
    ms_shield_free(app->shield);
    furi_message_queue_free(app->input_queue);
    furi_mutex_free(app->mutex);
    free(app);
    return 0;
}
