/**
 * Music Studio - Bedienung und Anzeige
 *
 * Seiten (Back kurz = naechste Seite, mit SHIFT vorige, Back halten = beenden):
 *   DRUMS  - Sequencer: </> Schritt, ^/v Spur, OK Schritt setzen, OK halten Start/Stop
 *            links neben Schritt 1 liegt der Spurbuchstabe: OK schaltet dort die Spur stumm
 *   SYNTH  - OK halten = Ton, ^/v Halbton, </> Oktave
 *   BASS   - Basslinie nach Art der TB-303: </> Schritt, ^/v Ton, OK Ton/Akzent/Slide weiterschalten;
 *            links neben Schritt 1 liegt die Liste mit Generator und Klang. Potis: Cutoff, Resonanz, Env, Decay
 *   KIT    - je Drum-Spur Tune, Decay und Klangquelle (eingebaut oder WAV-Sample von der SD-Karte)
 *   FX     - Delay (taktsynchron, Feedback), Drive, Crush, Swing, Glide, Env-Mod
 *   LFO    - langsame Schwingung auf Filter, Tonhoehe oder Lautstaerke, im Takt oder frei
 *   SETS   - Presets und 8 Speicherplaetze (</> wechselt die Liste), OK laden, OK halten speichern
 *   SOUND  - Einstellungen: ^/v Eintrag, </> Wert
 *   CHAOS  - Chaos-Modus: Quellen und Effekte waehlen, Pegelanzeige IR/Funk
 * SHIFT gehalten: die 4 Potis steuern eine zweite Ebene je Seite (Anzeige unten). Ein Poti
 *          uebernimmt erst, wenn es bewegt wird (kein Sprung beim Umschalten).
 * Wer an einem Poti dreht, sieht Name, Balken und Wert kurz in der Hilfezeile (knob_popup).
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
#include "saver.h"

#define SAMPLE_DIR   EXT_PATH("apps_data/music_studio/samples")
#define SESSION_PATH EXT_PATH("apps_data/music_studio/session.mss")
#define SET_PATH     EXT_PATH("apps_data/music_studio/set%u.mss") /* 0 = Stand vor dem letzten Laden */
#define SET_SLOTS    9 /* 0 = Undo, 1..8 */

typedef enum {
    PageDrums,
    PageSynth,
    PageBass,
    PageKit,
    PageFx,
    PageLfo,
    PageSound,
    PageChaos,
    PageSets,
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

/* Reihenfolge wie die Potis der SHIFT-Ebene */
typedef enum {
    LfoItemRate,
    LfoItemDepth,
    LfoItemDest,
    LfoItemWave,
    LfoItemSync,
    LfoItemCount,
} LfoItem;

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

typedef enum {
    BassItemNew,
    BassItemPrev,
    BassItemKey,
    BassItemWave,
    BassItemCut, /* ab hier vier Werte in der Reihenfolge der Potis */
    BassItemRes,
    BassItemEnv,
    BassItemDec,
    BassItemAcc,
    BassItemDrive,
    BassItemLevel,
    BassItemMute,
    BassItemCount,
} BassItem;

#define PAT_HOLD_MS \
    3000u /* A+B: so lange nach der letzten Taste bleibt das bearbeitete Pattern stehen */

/* Bildschirmschoner: Wartezeit in Sekunden, 0 = aus */
static const uint8_t saver_secs[] = {0, 5, 15, 30, 60};
#define SAVER_OPTS (sizeof(saver_secs) / sizeof(saver_secs[0]))

/* Was die Seite SETS von einem Speicherplatz anzeigt */
typedef struct {
    bool used;
    uint8_t bpm;
    char name[12];
} SetInfo;

typedef enum {
    SetReqNone,
    SetReqPreset,
    SetReqLoad,
    SetReqSave,
} SetReq;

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
    bool cursor_head; /* Cursor auf dem Spurbuchstaben (Spur stumm schalten) statt auf einem Schritt */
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
    bool toast_keep; /* Meldung nicht von der Wertanzeige ueberdecken lassen */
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
    bool shift_seen; /* SHIFT war beim Start des Schoners schon gedrueckt */
    uint32_t shift_t0; /* SHIFT am Shield gedrueckt seit, 0 = losgelassen */
    MsSaver saver;
    /* Neu zeichnen nur, wenn sich etwas geaendert hat (ui_tick) */
    volatile bool ui_dirty; /* Eingabe, Taster oder Meldung */
    uint32_t ui_hash; /* Pruefsumme ueber alles, was die Seiten anzeigen */
    uint32_t ui_last; /* letztes Bild */
    volatile bool frame_due; /* neues Bild faellig; sonst letztes Bild aus frame_buf zeigen */
    uint8_t frame_buf[1024];
    uint32_t last_input;
    /* Erkennung echter Poti-Drehungen (knobs_turned) */
    uint8_t knob_n, knob_min[4], knob_max[4], knob_ref[4];
    uint16_t knob_sum[4];
    /* Wertanzeige beim Drehen (knob_popup) */
    uint32_t knob_until; /* sichtbar bis, 0 = aus */
    uint8_t knob_i; /* angezeigtes Poti */
    uint8_t knob_pos[4]; /* Stellung, ab der eine Bewegung zaehlt */
    uint8_t knob_warm; /* Abfragen seit dem Start: die Glaettung laeuft erst ein */
    uint8_t knob_mean[4]; /* Mittelwert der letzten Sekunde */
    uint8_t knob_noise[4]; /* Unruhe eines Wackelkontakts in Stufen, 0 = ruhig */
    uint8_t knob_shaky[4]; /* unruhige Sekunden in Folge */
    int8_t saver_eat; /* Taste, deren Rest (bis Loslassen) nach dem Aufwecken verschluckt wird */
    /* FX / KIT */
    uint8_t fx_sel;
    uint8_t lfo_sel;
    /* BASS */
    uint8_t bass_step;
    bool bass_list; /* Liste mit Generator und Klang statt der Schritte */
    uint8_t bass_sel;
    uint8_t bass_note; /* Ton fuer leere Schritte */
    uint8_t bass_old[2][MS_STEPS]; /* Linie vor dem letzten "New line": Noten, Merkmale */
    int8_t bass_old_pat; /* gehoert zu Pattern 0/1, -1 = keine */
    uint32_t last_edit; /* letzte Taste beim Bearbeiten eines Patterns, 0 = keine */
    /* SETS */
    bool set_slots; /* Liste: false = Presets, true = Speicherplaetze */
    uint8_t set_sel[2]; /* Auswahl je Liste */
    char set_name[12]; /* woher das aktuelle Set stammt */
    SetInfo set_info[SET_SLOTS];
    uint8_t set_req; /* SetReq: Dateizugriff erledigt die Hauptschleife */
    uint8_t set_req_i;
    uint32_t set_confirm; /* belegten Platz ueberschreiben: zweites Halten bis zu diesem Zeitpunkt */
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
static const char* const lfo_dests[MsLfoDests] = {"Filter", "Pitch", "Volume"};
static const char* const lfo_waves[MsLfoWaves] = {"Sine", "Triangle", "Saw", "Square", "Random"};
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
    app->toast_keep = false;
    app->knob_until = 0; /* neueste Anzeige gewinnt */
    app->ui_dirty = true;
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
                if(!ms_step_on(pat, &app->params, t, i))
                    pat->steps[t][i] = MsStepOff;
                else if(!pat->steps[t][i])
                    pat->steps[t][i] = MsStepOn; /* leise Schritte bleiben leise */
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
    if(p->chaos_vibro && ms_step_heard(pat, p, 0, st)) {
        notification_message(app->notif, &sequence_set_vibro_on);
        app->vibro_off_at = now + furi_ms_to_ticks(35);
    }
    if(p->chaos_led) {
        static const NotificationSequence seq_white = {
            &message_red_255, &message_green_255, &message_blue_255, &message_do_not_reset, NULL};
        const NotificationSequence* seq = NULL;
        if(ms_step_heard(pat, p, 0, st))
            seq = &sequence_set_only_red_255;
        else if(ms_step_heard(pat, p, 1, st))
            seq = &sequence_set_only_green_255;
        else if(ms_step_heard(pat, p, 3, st))
            seq = &seq_white;
        else if(ms_step_heard(pat, p, 2, st))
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

/* Cursor: Spurbuchstabe, Schritt 1 ... 16, dann wieder der Spurbuchstabe */
static void cursor_move(App* app, int dir) {
    const int n = MS_STEPS + 1;
    const int pos = ((app->cursor_head ? 0 : app->cursor_step + 1) + n + dir) % n;
    app->cursor_head = pos == 0;
    if(pos) app->cursor_step = (uint8_t)(pos - 1);
}

static void input_drums(App* app, const InputEvent* ev) {
    const bool shift = app->shift_shield;
    if(ev->key == InputKeyLeft && is_step(ev)) {
        if(shift) {
            app->params.bpm = MAX(MS_BPM_MIN, app->params.bpm - 5);
        } else {
            cursor_move(app, -1);
        }
    } else if(ev->key == InputKeyRight && is_step(ev)) {
        if(shift) {
            app->params.bpm = MIN(MS_BPM_MAX, app->params.bpm + 5);
        } else {
            cursor_move(app, 1);
        }
    } else if(
        (ev->key == InputKeyUp || ev->key == InputKeyDown) && is_step(ev) && shift &&
        app->cursor_track == MS_TRACK_SYN && !app->cursor_head) {
        step_note_change(
            app, ev->key == InputKeyUp ? 1 : -1); /* SHIFT + hoch/runter: Note dieses Schritts */
    } else if(
        (ev->key == InputKeyUp || ev->key == InputKeyDown) && is_step(ev) && shift &&
        !app->cursor_head) { /* SHIFT + hoch/runter auf einer Drum-Spur: Schritt normal/leise */
        PAT(app)->steps[app->cursor_track][app->cursor_step] = ev->key == InputKeyUp ? MsStepOn :
                                                                                       MsStepSoft;
    } else if(ev->key == InputKeyUp && is_step(ev)) {
        app->cursor_track = (app->cursor_track + MS_TRACKS - 1) % MS_TRACKS;
    } else if(ev->key == InputKeyDown && is_step(ev)) {
        app->cursor_track = (app->cursor_track + 1) % MS_TRACKS;
    } else if(
        ev->key == InputKeyOk && ev->type == InputTypePress && app->rec && !shift &&
        !app->cursor_head && ms_engine_is_playing(app->engine)) {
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
        } else if(app->cursor_head) {
            app->params.mute[t] = !app->params.mute[t];
        } else if(app->rec && ms_engine_is_playing(app->engine)) {
            /* schon beim Druck aufgenommen */
        } else if(t < MS_TRACK_SYN) {
            PAT(app)->steps[t][s] = PAT(app)->steps[t][s] ? MsStepOff : MsStepOn;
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

/* ------------------------------------------------------------------ BASS */
static volatile uint8_t* bass_value(App* app, uint8_t it) {
    MsParams* p = &app->params;
    volatile uint8_t* const v[] = {
        &p->bass_cut,
        &p->bass_res,
        &p->bass_env,
        &p->bass_dec,
        &p->bass_acc,
        &p->bass_drive,
        &p->bass_level};
    return (it >= BassItemCut && it <= BassItemLevel) ? v[it - BassItemCut] : NULL;
}

/* Ton des Schritts anspielen, solange das Pattern steht (laeuft es, hoert man ihn ohnehin) */
static void bass_preview(App* app, uint8_t s) {
    const MsPattern* pat = PAT(app);
    if(ms_bass_valid(pat->bass[s]) && !ms_engine_is_playing(app->engine))
        ms_engine_send(app->engine, MsEvBass, pat->bass[s], pat->bflag[s]);
}

static void bass_set_note(App* app, int note) {
    MsPattern* pat = PAT(app);
    const uint8_t s = app->bass_step;
    app->bass_note = (uint8_t)CLAMP(note, MS_BASS_MAX, MS_BASS_MIN);
    if(!ms_bass_valid(pat->bass[s])) pat->bflag[s] = 0;
    pat->bass[s] = app->bass_note;
    bass_preview(app, s);
}

static void bass_new_line(App* app) {
    const uint8_t k = edit_index(app);
    MsPattern* pat = &app->pats[k];
    for(size_t i = 0; i < MS_STEPS; i++) {
        app->bass_old[0][i] = pat->bass[i];
        app->bass_old[1][i] = pat->bflag[i];
    }
    app->bass_old_pat = (int8_t)k;
    ms_bass_generate(pat, app->params.bass_key, furi_hal_random_get());
    toast(app, k ? "New line in pattern B" : "New line in pattern A");
}

/* Linie vor "New line" zurueckholen; noch einmal tauscht wieder zurueck */
static void bass_prev_line(App* app) {
    if(app->bass_old_pat < 0) {
        toast(app, "No previous line");
        return;
    }
    MsPattern* pat = &app->pats[app->bass_old_pat];
    for(size_t i = 0; i < MS_STEPS; i++) {
        const uint8_t n = pat->bass[i], f = pat->bflag[i];
        pat->bass[i] = app->bass_old[0][i];
        pat->bflag[i] = app->bass_old[1][i];
        app->bass_old[0][i] = n;
        app->bass_old[1][i] = f;
    }
    toast(app, app->bass_old_pat ? "Lines swapped (B)" : "Lines swapped (A)");
}

/* Grundton aendern: beide Patterns wandern mit, solange alle Toene im Bereich bleiben */
static void bass_transpose(App* app, int dir) {
    const int key = app->params.bass_key + dir;
    if(key < MS_BASS_MIN || key > MS_BASS_MIN + 23) return;
    for(size_t k = 0; k < 2; k++)
        for(size_t i = 0; i < MS_STEPS; i++) {
            const uint8_t n = app->pats[k].bass[i];
            if(ms_bass_valid(n) && !ms_bass_valid((uint8_t)(n + dir))) {
                toast(app, "Line at end of range");
                return;
            }
        }
    for(size_t k = 0; k < 2; k++)
        for(size_t i = 0; i < MS_STEPS; i++)
            if(ms_bass_valid(app->pats[k].bass[i]))
                app->pats[k].bass[i] = (uint8_t)(app->pats[k].bass[i] + dir);
    app->params.bass_key = (uint8_t)key;
}

static void input_bass_list(App* app, const InputEvent* ev) {
    MsParams* p = &app->params;
    const uint8_t it = app->bass_sel;
    if(ev->key == InputKeyUp) {
        app->bass_sel = (it + BassItemCount - 1) % BassItemCount;
        return;
    }
    if(ev->key == InputKeyDown) {
        app->bass_sel = (it + 1) % BassItemCount;
        return;
    }
    const bool once = ev->type == InputTypeShort;
    if(ev->key == InputKeyOk) {
        if(!once) return;
        if(it == BassItemNew)
            bass_new_line(app);
        else if(it == BassItemPrev)
            bass_prev_line(app);
        else
            app->bass_list = false;
        return;
    }
    const int dir = ev->key == InputKeyRight ? 1 : -1;
    volatile uint8_t* v = bass_value(app, it);
    if(v) {
        *v = (uint8_t)CLAMP((int)*v + dir * (once ? 4 : 8), 127, 0);
        if(it <= BassItemDec) { /* der neue Wert gilt, bis das Poti bewegt wird */
            const uint8_t k = it - BassItemCut;
            app->pot_ref[k] = app->pots[k];
            app->pot_caught[k] = false;
        }
    } else if(it == BassItemKey) {
        bass_transpose(app, dir);
    } else if(!once) {
        return;
    } else if(it == BassItemWave) {
        p->bass_wave = !p->bass_wave;
    } else if(it == BassItemMute) {
        p->bass_mute = !p->bass_mute;
    } else { /* New line / Previous line: zurueck zu den Schritten */
        app->bass_list = false;
        app->bass_step = dir > 0 ? 0 : MS_STEPS - 1;
    }
}

static void input_bass(App* app, const InputEvent* ev) {
    if(ev->key == InputKeyOk && ev->type == InputTypeLong) {
        toggle_play(app);
        return;
    }
    if(!is_step(ev)) return;
    const bool shift = app->shift_shield;
    if(app->bass_list && !shift) {
        input_bass_list(app, ev);
        return;
    }
    if(shift && ev->key == InputKeyOk) {
        if(ev->type == InputTypeShort) bass_new_line(app);
        return;
    }
    if(app->bass_list) return;
    MsPattern* pat = PAT(app);
    const uint8_t s = app->bass_step;
    const bool on = ms_bass_valid(pat->bass[s]);
    if(ev->key == InputKeyLeft || ev->key == InputKeyRight) {
        const int dir = ev->key == InputKeyRight ? 1 : -1;
        if(shift) { /* Oktave */
            const int n = on ? pat->bass[s] + 12 * dir : app->bass_note;
            if(ms_bass_valid((uint8_t)n)) bass_set_note(app, n);
        } else if((dir < 0 && s == 0) || (dir > 0 && s == MS_STEPS - 1)) {
            app->bass_list = true;
            app->bass_sel = BassItemNew;
        } else {
            app->bass_step = (uint8_t)(s + dir);
        }
    } else if(ev->key == InputKeyUp || ev->key == InputKeyDown) {
        const bool up = ev->key == InputKeyUp;
        if(shift) {
            if(ev->type != InputTypeShort) return;
            if(!on) bass_set_note(app, app->bass_note);
            pat->bflag[s] ^= up ? MsBassAccent : MsBassSlide;
            bass_preview(app, s);
        } else {
            bass_set_note(app, on ? pat->bass[s] + (up ? 1 : -1) : app->bass_note);
        }
    } else if(ev->key == InputKeyOk && ev->type == InputTypeShort) {
        /* aus -> Ton -> Akzent -> Slide -> beides -> aus: geht auch ohne Shield */
        if(!on) {
            bass_set_note(app, app->bass_note);
        } else if(pat->bflag[s] >= (MsBassAccent | MsBassSlide)) {
            pat->bass[s] = MS_NO_NOTE;
            pat->bflag[s] = 0;
        } else {
            pat->bflag[s]++;
            bass_preview(app, s);
        }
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
            pat->bass[i] = MS_NO_NOTE;
            pat->bflag[i] = 0;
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
    app->toast_keep = true;
}

/* ------------------------------------------------------------------ LFO */
static void lfo_rate_text(const MsParams* p, char* buf, size_t len) {
    static const char* const div[MS_LFO_RATES] = {
        "4 bar", "2 bar", "1 bar", "1/2", "1/4", "1/8", "1/8T", "1/16"};
    if(p->lfo_sync) {
        strlcpy(buf, div[(p->lfo_rate >> 4) % MS_LFO_RATES], len);
    } else {
        const uint8_t t = (uint8_t)(ms_lfo_hz(p->lfo_rate) * 10.0f + 0.5f); /* 1 ... 128 */
        snprintf(buf, len, "%u.%u Hz", (uint8_t)(t / 10u), (uint8_t)(t % 10u));
    }
}

static void input_lfo(App* app, const InputEvent* ev) {
    if(!is_step(ev)) return;
    if(ev->key == InputKeyUp) {
        app->lfo_sel = (app->lfo_sel + LfoItemCount - 1) % LfoItemCount;
        return;
    }
    if(ev->key == InputKeyDown) {
        app->lfo_sel = (app->lfo_sel + 1) % LfoItemCount;
        return;
    }
    int dir = 0;
    if(ev->key == InputKeyRight || ev->key == InputKeyOk) dir = 1;
    if(ev->key == InputKeyLeft) dir = -1;
    if(!dir) return;
    MsParams* p = &app->params;
    const int stepw = (ev->type == InputTypeRepeat) ? 8 : 4;
    if(app->lfo_sel == LfoItemDepth) {
        p->lfo_depth = (uint8_t)CLAMP((int)p->lfo_depth + dir * stepw, 127, 0);
    } else if(app->lfo_sel == LfoItemRate && !p->lfo_sync) {
        p->lfo_rate = (uint8_t)CLAMP((int)p->lfo_rate + dir * stepw, 127, 0);
    } else if(ev->type != InputTypeShort) {
        return;
    } else if(app->lfo_sel == LfoItemRate) {
        const int k = CLAMP((p->lfo_rate >> 4) + dir, MS_LFO_RATES - 1, 0);
        p->lfo_rate = (uint8_t)(k * 16 + 8); /* Mitte der Stufe */
    } else if(app->lfo_sel == LfoItemDest) {
        p->lfo_dest = (uint8_t)((p->lfo_dest + MsLfoDests + dir) % MsLfoDests);
    } else if(app->lfo_sel == LfoItemWave) {
        p->lfo_wave = (uint8_t)((p->lfo_wave + MsLfoWaves + dir) % MsLfoWaves);
    } else {
        p->lfo_sync = !p->lfo_sync;
    }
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

/* ------------------------------------------------------------------ SETS: Presets und Speicherplaetze */
static void input_sets(App* app, const InputEvent* ev) {
    uint8_t* sel = &app->set_sel[app->set_slots];
    const uint8_t count = app->set_slots ? SET_SLOTS : ms_preset_count();
    if(ev->key != InputKeyOk) {
        if(!is_step(ev)) return;
        app->set_confirm = 0;
        if(ev->key == InputKeyUp) *sel = (*sel + count - 1) % count;
        if(ev->key == InputKeyDown) *sel = (*sel + 1) % count;
        if((ev->key == InputKeyLeft || ev->key == InputKeyRight) && ev->type == InputTypeShort)
            app->set_slots = !app->set_slots;
        return;
    }
    if(ev->type == InputTypeShort) {
        app->set_confirm = 0;
        if(app->set_slots && !app->set_info[*sel].used) {
            toast(app, *sel ? "Empty: hold OK to save" : "Nothing to undo");
            return;
        }
        app->set_req_i = *sel;
        app->set_req = app->set_slots ? SetReqLoad : SetReqPreset;
    } else if(ev->type == InputTypeLong) {
        if(!app->set_slots) {
            toggle_play(app);
        } else if(*sel == 0) {
            toast(app, "Choose slot 1 to 8");
        } else if(
            app->set_info[*sel].used &&
            (!app->set_confirm || (int32_t)(app->set_confirm - furi_get_tick()) < 0)) {
            app->set_confirm = furi_get_tick() + furi_ms_to_ticks(4000);
            toast(app, "Hold again to overwrite");
        } else {
            app->set_confirm = 0;
            app->set_req_i = *sel;
            app->set_req = SetReqSave;
        }
    }
}

static void handle_input(App* app, const InputEvent* ev) {
    app->ui_dirty = true;
    app->knob_until = 0; /* Seite, Spur oder Eintrag kann wechseln */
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
            app->page = (Page)((app->page + (app->shift_shield ? PageCount - 1 : 1)) % PageCount);
            app->set_confirm = 0;
        }
        return;
    }
    if(app->page == PageDrums || app->page == PageBass) app->last_edit = app->last_input | 1u;
    switch(app->page) {
    case PageBass:
        input_bass(app, ev);
        break;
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
    case PageLfo:
        input_lfo(app, ev);
        break;
    case PageSound:
        input_sound(app, ev);
        break;
    case PageSets:
        input_sets(app, ev);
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
            else if(!app->cursor_head)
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
    case PageLfo:
        if(i == 0) p->lfo_rate = v;
        if(i == 1) p->lfo_depth = v;
        if(i == 2) p->lfo_dest = (uint8_t)(v * MsLfoDests / 128);
        if(i == 3) p->lfo_wave = (uint8_t)(v * MsLfoWaves / 128);
        break;
    case PageSound:
        if(i == 0) p->volume = v;
        if(i == 1) p->decay = v;
        if(i == 2) p->sustain = v;
        if(i == 3) p->glide = v;
        break;
    case PageSets:
        break;
    case PageBass:
        if(i == 0) p->bass_acc = v;
        if(i == 1) p->bass_drive = v;
        if(i == 2) p->bass_level = v;
        if(i == 3) p->bpm = (uint8_t)(MS_BPM_MIN + v * (MS_BPM_MAX - MS_BPM_MIN) / 127);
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
        l[0] = (t < MS_TRACK_SYN) ? "Tune" : (app->cursor_head ? dash : "Note");
        l[1] = (t < MS_TRACK_SYN) ? "Decay" : "Glide";
        l[2] = "Swing", l[3] = "BPM";
        break;
    }
    case PageFx:
        l[0] = "Fdback", l[1] = "DlyMix", l[2] = "Drive", l[3] = "Crush";
        break;
    case PageLfo:
        l[0] = "Rate", l[1] = "Depth", l[2] = "Target", l[3] = "Wave";
        break;
    case PageSound:
        l[0] = "Volume", l[1] = "Decay", l[2] = "Sustain", l[3] = "Glide";
        break;
    case PageSets:
        break;
    case PageBass:
        l[0] = "Accent", l[1] = "Drive", l[2] = "Level", l[3] = "BPM";
        break;
    default:
        l[0] = "Amount";
        break;
    }
}

/* Name und Wert zu Poti i fuer die Wertanzeige; false: das Poti hat auf dieser Seite keine Funktion */
static bool knob_text(App* app, uint8_t i, char* name, size_t nlen, char* val, size_t vlen) {
    const MsParams* p = &app->params;
    if(!app->shift_shield && app->page == PageBass) {
        static const char* const names[4] = {"Cutoff", "Resonance", "Env mod", "Decay"};
        strlcpy(name, names[i], nlen);
        snprintf(val, vlen, "%u", *bass_value(app, BassItemCut + i));
        return true;
    }
    if(!app->shift_shield) {
        static const char* const names[4] = {"Filter", "Resonance", "Attack", "Release"};
        const uint8_t v[4] = {p->filter, p->resonance, p->attack, p->release};
        strlcpy(name, names[i], nlen);
        snprintf(val, vlen, "%u", v[i]);
        return true;
    }
    const char* l[4];
    shift_labels(app, l);
    if(l[i][0] == '-') return false;
    strlcpy(name, l[i], nlen);
    uint8_t v = 0;
    switch(app->page) {
    case PageSynth:
        if(i < 2) {
            note_text(app->note, val, vlen);
            return true;
        }
        v = (i == 2) ? p->decay : p->sustain;
        break;
    case PageDrums:
    case PageKit: {
        const uint8_t t = (app->page == PageKit) ? app->kit_row : app->cursor_track;
        if(i < 2) snprintf(name, nlen, "%s %s", track_names[t], l[i]);
        if(i == 0) {
            if(t < MS_TRACK_SYN)
                snprintf(val, vlen, "%+d", p->tune[t]);
            else
                note_text(PAT(app)->notes[app->cursor_step], val, vlen);
            return true;
        }
        if(i == 1) v = (t < MS_TRACK_SYN) ? p->ddecay[t] : p->glide;
        if(i == 2) v = p->swing;
        if(i == 3) v = p->bpm;
        break;
    }
    case PageFx: {
        static const char* const names[4] = {"Feedback", "Delay mix", "Drive", "Crush"};
        const uint8_t f[4] = {p->dly_fb, p->dly_mix, p->drive, p->crush};
        strlcpy(name, names[i], nlen);
        v = f[i];
        break;
    }
    case PageLfo:
        if(i == 0) {
            lfo_rate_text(p, val, vlen);
            return true;
        }
        if(i >= 2) {
            strlcpy(
                val,
                i == 2 ? lfo_dests[p->lfo_dest % MsLfoDests] : lfo_waves[p->lfo_wave % MsLfoWaves],
                vlen);
            return true;
        }
        v = p->lfo_depth;
        break;
    case PageSound: {
        const uint8_t f[4] = {p->volume, p->decay, p->sustain, p->glide};
        v = f[i];
        break;
    }
    case PageBass: {
        const uint8_t f[4] = {p->bass_acc, p->bass_drive, p->bass_level, p->bpm};
        v = f[i];
        break;
    }
    default:
        v = p->chaos_depth;
        break;
    }
    snprintf(val, vlen, "%u", v);
    return true;
}

static bool knob_popup_on(App* app) {
    return app->knob_until && (int32_t)(app->knob_until - furi_get_tick()) > 0;
}

/* Wertanzeige oeffnen bzw. verlaengern, wenn sich ein Poti deutlich bewegt hat. Ein Poti mit Wackelkontakt
 * (knob_noise) braucht einen groesseren Weg, sonst wuerde die Anzeige staendig aufgehen. */
static void knob_popup(App* app, const uint8_t pots[4]) {
    if(app->knob_warm < 25) { /* 0,5 s */
        app->knob_warm++;
        memcpy(app->knob_pos, pots, sizeof(app->knob_pos));
        return;
    }
    const bool toast_on = app->toast_until && furi_get_tick() < app->toast_until;
    for(uint8_t i = 0; i < 4; i++) {
        if(!app->pot_caught[i]) continue; /* wirkt noch nicht */
        const bool open = knob_popup_on(app) && app->knob_i == i;
        const int noise = app->knob_noise[i];
        if(ms_abs((int)pots[i] - (int)app->knob_pos[i]) < (open ? 2 + noise : 4 + noise * 3 / 2))
            continue;
        app->knob_pos[i] = pots[i];
        if(toast_on && app->toast_keep) continue;
        app->knob_i = i;
        app->knob_until = furi_get_tick() + furi_ms_to_ticks(1500);
        app->ui_dirty = true;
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

/* Dreht jemand an einem Poti? Je Sekunde Mittelwert und Spannweite: ein Wackelkontakt springt kurz weg und zurueck,
 * der Mittelwert bleibt. So haelt er weder das Licht an noch den Bildschirmschoner auf. Der Klang folgt den Potis sofort. */
static bool knobs_turned(App* app, const uint8_t pots[4]) {
    const bool first = app->knob_n == 0;
    for(size_t i = 0; i < 4; i++) {
        if(first || pots[i] < app->knob_min[i]) app->knob_min[i] = pots[i];
        if(first || pots[i] > app->knob_max[i]) app->knob_max[i] = pots[i];
        app->knob_sum[i] = (uint16_t)((first ? 0u : app->knob_sum[i]) + pots[i]);
    }
    if(++app->knob_n < 50) return false; /* 50 Abfragen = 1 s */
    app->knob_n = 0;
    bool turned = false;
    for(size_t i = 0; i < 4; i++) {
        const uint8_t mean = (uint8_t)(app->knob_sum[i] / 50u);
        /* Unruhe: Werte streuen, der Mittelwert bleibt. Erst ab 3 solchen Sekunden, Drehen ist kein Wackelkontakt */
        const int spread = app->knob_max[i] - app->knob_min[i];
        if(spread >= 4 && ms_abs((int)mean - (int)app->knob_mean[i]) * 2 < spread) {
            if(app->knob_shaky[i] < 10) app->knob_shaky[i]++;
        } else if(app->knob_shaky[i]) {
            app->knob_shaky[i]--;
        }
        if(app->knob_shaky[i] < 3)
            app->knob_noise[i] = 0;
        else
            app->knob_noise[i] = (uint8_t)MAX(MIN(spread, 20), app->knob_noise[i] - 2);
        app->knob_mean[i] = mean;
        if(app->knob_noise[i] && !(knob_popup_on(app) && app->knob_i == i))
            app->knob_pos[i] = mean; /* langsames Driften zaehlt nicht als Drehen */
        if(ms_abs((int)mean - (int)app->knob_ref[i]) >= 24 ||
           app->knob_max[i] - app->knob_min[i] >= 40) {
            app->knob_ref[i] = mean;
            turned = true;
        }
    }
    return turned;
}

/* Shield-Taster (Flanken) und Potis */
static void poll_shield(App* app) {
    uint8_t pots[4];
    MsButtons b;
    if(!ms_shield_poll(app->shield, pots, &b)) return;
    const bool moved = knobs_turned(app, pots);
    memcpy(app->pots, pots, sizeof(pots));
    /* SHIFT-Ebene gehoert zu Seite, Spur und Schritt: wechselt eins davon, erst nach Bewegung uebernehmen */
    const uint32_t ctx = ((uint32_t)app->page << 24) | ((uint32_t)app->kit_row << 16) |
                         ((uint32_t)app->cursor_track << 8) |
                         (app->cursor_head ? 0x80u : app->cursor_step);
    if(b.shift != app->shift_shield) app->knob_until = 0;
    /* Die BASS-Seite belegt auch die Potis ohne SHIFT anders: beim Betreten und Verlassen neu fangen */
    const bool bass_now = app->page == PageBass, bass_was = (app->shift_ctx >> 24) == PageBass;
    if(b.shift != app->shift_shield || (b.shift && ctx != app->shift_ctx) ||
       bass_now != bass_was) {
        for(size_t i = 0; i < 4; i++) {
            app->pot_ref[i] = pots[i];
            app->pot_caught[i] = false;
        }
    }
    app->shift_ctx = ctx;
    for(size_t i = 0; i < 4; i++) {
        if(!app->pot_caught[i] && ms_abs((int)pots[i] - (int)app->pot_ref[i]) >=
                                      4 + app->knob_noise[i]) { /* Wackelkontakt zaehlt nicht */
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
        } else if(bass_now) {
            for(uint8_t i = 0; i < 4; i++)
                if(app->pot_caught[i]) *bass_value(app, BassItemCut + i) = pots[i];
        } else {
            if(app->pot_caught[0]) app->params.filter = pots[0];
            if(app->pot_caught[1]) app->params.resonance = pots[1];
            if(app->pot_caught[2]) app->params.attack = pots[2];
            if(app->pot_caught[3]) app->params.release = pots[3];
        }
    }
    if(app->pots_on) knob_popup(app, pots);
    const bool edge = (b.play && !app->buttons_prev.play) || (b.rec && !app->buttons_prev.rec) ||
                      (b.chaos && !app->buttons_prev.chaos) ||
                      (b.shift != app->buttons_prev.shift);
    if(edge) app->ui_dirty = true;
    if(edge || (moved && app->pots_on)) shield_activity(app);
    /* Taster beenden den Bildschirmschoner und wirken zugleich, Potis nicht. SHIFT zaehlt erst nach 0,15 s:
     * so weckt ihn eine wacklige SHIFT-Leitung beim Drehen nicht auf */
    const uint32_t now = furi_get_tick();
    if(!b.shift) {
        app->shift_t0 = 0;
        app->shift_seen = false;
    } else if(!app->shift_t0)
        app->shift_t0 = now | 1u;
    if(app->saver_on &&
       ((b.play && !app->buttons_prev.play) || (b.rec && !app->buttons_prev.rec) ||
        (b.chaos && !app->buttons_prev.chaos) ||
        (app->shift_t0 && !app->shift_seen && now - app->shift_t0 >= furi_ms_to_ticks(150)))) {
        app->saver_on = false;
        app->last_input = now;
        app->ui_dirty = true;
    }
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

/* Pattern-Anzeige: A, B oder AB (abwechselnd); "=A" heisst: bleibt stehen, solange bearbeitet wird */
static void draw_pattern_box(Canvas* c, App* app) {
    static const char* const m[MsPatModes] = {"A", "B", "AB"};
    const char* text = m[app->params.pat_mode % MsPatModes];
    if(app->params.pat_hold) text = edit_index(app) ? "=B" : "=A";
    canvas_set_font(c, FontSecondary);
    canvas_draw_rbox(c, 39, 0, 14, 9, 2);
    canvas_set_color(c, ColorWhite);
    canvas_draw_str_aligned(c, 46, 1, AlignCenter, AlignTop, text);
    canvas_set_color(c, ColorBlack);
}

static void draw_drums(Canvas* c, App* app) {
    draw_header(c, app, "DRUMS");
    draw_pattern_box(c, app);
    const int8_t play = ms_engine_current_step(app->engine);
    canvas_set_font(c, FontSecondary);
    for(uint8_t t = 0; t < MS_TRACKS; t++) {
        const int y = 12 + t * 8;
        const bool muted = app->params.mute[t];
        if(app->cursor_head && t == app->cursor_track) {
            canvas_draw_box(c, 0, y, 9, 8);
            canvas_set_color(c, ColorWhite);
        }
        canvas_draw_str(c, 2, y + 7, track_letters[t]);
        if(muted) canvas_draw_line(c, 0, y + 3, 8, y + 3); /* stumm: Buchstabe durchgestrichen */
        canvas_set_color(c, ColorBlack);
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
            } else if(on && muted) /* stumm: kleine Kaestchen */
                canvas_draw_box(c, x + 2, y + 2, 3, 3);
            else if(on && t < MS_TRACK_SYN && pat->steps[t][s] == MsStepSoft) /* leise: halb hoch */
                canvas_draw_box(c, x + 1, y + 4, 5, 2);
            else if(on)
                canvas_draw_box(c, x + 1, y + 1, 5, 5);
            else if(s % 4 == 0)
                canvas_draw_frame(c, x + 1, y + 1, 5, 5);
            else
                canvas_draw_dot(c, x + 3, y + 3);
            if(!app->cursor_head && t == app->cursor_track && s == app->cursor_step)
                canvas_draw_frame(c, x, y, 7, 7);
        }
    }
    if(play >= 0) canvas_draw_box(c, 11 + play * 7 + 1, 52, 5, 2);
    char buf[32];
    const uint8_t cur_note = ms_step_note(PAT(app), &app->params, app->cursor_step);
    const bool cur_muted = app->params.mute[app->cursor_track];
    if(app->cursor_head) {
        snprintf(
            buf,
            sizeof(buf),
            "%s %s  OK=%s",
            track_names[app->cursor_track],
            cur_muted ? "muted" : "on",
            cur_muted ? "Unmute" : "Mute");
    } else if(cur_muted) {
        snprintf(
            buf,
            sizeof(buf),
            "%s %u (track muted)",
            track_names[app->cursor_track],
            app->cursor_step + 1);
    } else if(app->cursor_track == MS_TRACK_SYN && cur_note != MS_NO_NOTE) {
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
        (app->cursor_track == MS_TRACK_SYN && !app->cursor_head) ? "SHIFT: ^v Note <> BPM" :
        app->cursor_head                                         ? "SHIFT: <> Tempo  OK Clear" :
                                                                   "SHIFT: ^v Loud/Soft <> BPM");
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

static void draw_bass(Canvas* c, App* app) {
    draw_header(c, app, "BASS");
    draw_pattern_box(c, app);
    const MsParams* p = &app->params;
    const MsPattern* pat = PAT(app);
    char buf[32];
    if(app->bass_list) {
        static const char* const labels[BassItemCount] = {
            "New acid line",
            "Previous line",
            "Key",
            "Wave",
            "Cutoff",
            "Resonance",
            "Env mod",
            "Decay",
            "Accent",
            "Drive",
            "Level",
            "Track"};
        char vals[BassItemCount][12];
        for(uint8_t i = 0; i < BassItemCount; i++) {
            const volatile uint8_t* v = bass_value(app, i);
            if(v)
                snprintf(vals[i], sizeof(vals[0]), "%u", *v);
            else
                strlcpy(vals[i], "OK", sizeof(vals[0]));
        }
        note_text(p->bass_key, vals[BassItemKey], sizeof(vals[0]));
        strlcpy(vals[BassItemWave], p->bass_wave ? "Square" : "Saw", sizeof(vals[0]));
        strlcpy(vals[BassItemMute], p->bass_mute ? "muted" : "on", sizeof(vals[0]));
        draw_rows(c, app->bass_sel, BassItemCount, labels, vals);
        draw_footer(
            c,
            app,
            app->bass_sel <= BassItemPrev ? "OK Create   > Steps" : "<> Value   OK Steps",
            "SHIFT+OK = New line");
        return;
    }
    /* Tonhoehen: der Ausschnitt richtet sich nach der Linie, y 13..40 */
    int lo = 127, hi = 0;
    for(size_t s = 0; s < MS_STEPS; s++)
        if(ms_bass_valid(pat->bass[s])) {
            lo = MIN(lo, (int)pat->bass[s]);
            hi = MAX(hi, (int)pat->bass[s]);
        }
    const int span = MAX(24, hi - lo);
    int px = 0, py = 0;
    bool tied = false;
    for(uint8_t s = 0; s < MS_STEPS; s++) {
        const int x = s * 8;
        const uint8_t f = pat->bflag[s];
        const bool on = ms_bass_valid(pat->bass[s]);
        if(on) {
            const int y = 38 - (pat->bass[s] - lo) * 24 / span;
            canvas_draw_box(c, x + 1, y, 5, 3);
            if(tied) canvas_draw_line(c, px, py, x + 1, y + 1); /* Slide verbindet die Toene */
            px = x + 5;
            py = y + 1;
        }
        tied = on && (f & MsBassSlide);
        /* Schrittzeile: Rahmen = Ton, gefuellt = Akzent, Punkt = Pause */
        if(on && (f & MsBassAccent))
            canvas_draw_box(c, x + 1, 44, 5, 5);
        else if(on)
            canvas_draw_frame(c, x + 1, 44, 5, 5);
        else
            canvas_draw_dot(c, x + 3, 46);
        if(on && (f & MsBassSlide)) canvas_draw_line(c, x + 6, 48, x + 8, 48);
        if(s % 4 == 0 && s)
            for(int y = 13; y < 42; y += 4)
                canvas_draw_dot(c, x - 1, y);
    }
    canvas_draw_rframe(c, app->bass_step * 8 - (app->bass_step ? 1 : 0), 12, 9, 39, 2);
    const int8_t play = ms_engine_current_step(app->engine);
    if(play >= 0) canvas_draw_box(c, play * 8 + 1, 52, 5, 2);
    const uint8_t s = app->bass_step;
    if(p->bass_mute) {
        snprintf(buf, sizeof(buf), "Bass muted   < List");
    } else if(ms_bass_valid(pat->bass[s])) {
        static const char* const flags[4] = {"", "accent", "slide", "accent+slide"};
        char n[6];
        note_text(pat->bass[s], n, sizeof(n));
        snprintf(buf, sizeof(buf), "%u: %s %s", s + 1u, n, flags[pat->bflag[s] & 3u]);
    } else {
        snprintf(buf, sizeof(buf), "%u: -   OK Note  hold Play", s + 1u);
    }
    draw_footer(c, app, buf, "^Accent vSlide <>Oct OK New");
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

static void draw_lfo(Canvas* c, App* app) {
    draw_header(c, app, "LFO");
    canvas_set_font(c, FontSecondary);
    static const char* const labels[LfoItemCount] = {"Rate", "Depth", "Target", "Wave", "Sync"};
    const MsParams* p = &app->params;
    for(uint8_t it = 0; it < LfoItemCount; it++) {
        const int y = 11 + it * 9;
        char val[12];
        if(it == LfoItemRate)
            lfo_rate_text(p, val, sizeof(val));
        else if(it == LfoItemDest)
            strlcpy(val, lfo_dests[p->lfo_dest % MsLfoDests], sizeof(val));
        else if(it == LfoItemWave)
            strlcpy(val, lfo_waves[p->lfo_wave % MsLfoWaves], sizeof(val));
        else if(it == LfoItemSync)
            strlcpy(val, p->lfo_sync ? "BPM" : "free", sizeof(val));
        else if(p->lfo_depth)
            snprintf(val, sizeof(val), "%u", p->lfo_depth);
        else
            strlcpy(val, "off", sizeof(val));
        if(it == app->lfo_sel) {
            canvas_draw_box(c, 0, y, 77, 9);
            canvas_set_color(c, ColorWhite);
        }
        canvas_draw_str(c, 2, y + 8, labels[it]);
        canvas_draw_str_aligned(c, 75, y + 1, AlignRight, AlignTop, val);
        canvas_set_color(c, ColorBlack);
    }
    /* ein Durchlauf der Schwingung, Hoehe = Tiefe; die Linie zeigt, wo der LFO gerade steht */
    const int x0 = 81, y0 = 13, w = 47, h = 40, mid = y0 + h / 2;
    canvas_draw_frame(c, x0, y0, w, h);
    static const int8_t rnd[5] = {40, -75, 100, -20, 65}; /* Beispielstufen fuer Random */
    int py = mid;
    for(int i = 0; i < w - 2; i++) {
        const float v = ms_lfo_shape(
            p->lfo_wave, (float)i / (float)(w - 2), (float)rnd[i * 5 / (w - 2)] / 100.0f);
        const int y = mid - (int)(v * (float)(h / 2 - 3) * (float)p->lfo_depth / 127.0f);
        canvas_draw_line(c, x0 + 1 + i, i ? py : y, x0 + 1 + i, y);
        py = y;
    }
    if(p->lfo_depth) {
        const int x = x0 + 1 + p->lfo_ph * (w - 3) / 255;
        for(int y = y0 + 1; y < y0 + h - 1; y += 2)
            canvas_draw_dot(c, x, y);
    }
    draw_footer(c, app, "^v Item  <> Value", "SHIFT+CHAOS = Panic");
}

static void draw_sets(Canvas* c, App* app) {
    draw_header(c, app, app->set_slots ? "MY SETS" : "PRESETS");
    canvas_set_font(c, FontSecondary);
    const uint8_t sel = app->set_sel[app->set_slots], rows = 4;
    const uint8_t count = app->set_slots ? SET_SLOTS : ms_preset_count();
    const uint8_t first = sel >= rows ? sel - rows + 1 : 0;
    elements_scrollbar_pos(c, 127, 12, 42, sel, count);
    for(uint8_t r = 0; r < rows && first + r < count; r++) {
        const uint8_t it = first + r;
        const int y = 12 + r * 10;
        const SetInfo* s = &app->set_info[app->set_slots ? it : 0];
        char label[20], val[10];
        val[0] = 0;
        if(!app->set_slots) {
            strlcpy(label, ms_preset_get(it)->name, sizeof(label));
            snprintf(val, sizeof(val), "%u BPM", ms_preset_get(it)->bpm);
        } else {
            const char* name = s->used ? s->name : "-";
            if(it)
                snprintf(label, sizeof(label), "%u  %s", it, name);
            else
                snprintf(label, sizeof(label), "Undo: %s", name);
            if(s->used) snprintf(val, sizeof(val), "%u BPM", s->bpm);
        }
        if(it == sel) {
            canvas_draw_box(c, 0, y, 124, 10);
            canvas_set_color(c, ColorWhite);
        }
        canvas_draw_str(c, 3, y + 8, label);
        canvas_draw_str_aligned(c, 121, y + 1, AlignRight, AlignTop, val);
        canvas_set_color(c, ColorBlack);
    }
    const char* hint = !app->set_slots ? "OK Load  hold Play  > My sets" :
                       sel             ? "OK Load  hold Save  < Presets" :
                                         "OK: back to before loading";
    draw_footer(c, app, hint, "SHIFT+CHAOS = Panic");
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
    if(!app->shift_shield || !app->pots_on || app->page == PageSets) return;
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

/* Wertanzeige: ersetzt fuer 1,5 s die Hilfezeile, verdeckt also nichts von der Seite */
static void draw_knob(Canvas* c, App* app) {
    if(!app->pots_on || !knob_popup_on(app)) return;
    char name[18], val[10];
    if(!knob_text(app, app->knob_i, name, sizeof(name), val, sizeof(val))) return;
    canvas_set_font(c, FontSecondary);
    canvas_draw_box(c, 0, 55, 128, 9);
    canvas_set_color(c, ColorWhite);
    canvas_draw_str(c, 2, 63, name);
    canvas_draw_frame(c, 60, 57, 28, 5);
    canvas_draw_box(c, 60, 57, 1 + app->pots[app->knob_i] * 27 / 127, 5);
    canvas_draw_str_aligned(c, 126, 56, AlignRight, AlignTop, val);
    canvas_set_color(c, ColorBlack);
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

/* ------------------------------------------------------------------ Bildschirmschoner (Szene: saver.c) */
static void draw_saver(Canvas* c, App* app) {
    MsSaver* s = &app->saver;
    s->t = furi_get_tick() - app->saver_t0;
    s->playing = ms_engine_is_playing(app->engine);
    const int8_t st = ms_engine_current_step(app->engine);
    s->step = st < 0 ? 0 : (uint8_t)st;
    const MsPattern* pat =
        &app->pats[s->playing ? (app->params.pat_playing & 1u) : edit_index(app)];
    for(uint8_t k = 0; k < 4; k++)
        s->hit[k] = s->playing && ms_step_heard(pat, &app->params, k, s->step);
    uint8_t note = s->playing ? ms_note_heard(pat, &app->params, s->step) : MS_NO_NOTE;
    if(note == MS_NO_NOTE && s->playing && !app->params.bass_mute &&
       ms_bass_valid(pat->bass[s->step]))
        note = pat->bass[s->step];
    s->note = note == MS_NO_NOTE ? -1 : (int16_t)note;
    ms_saver_draw(c, s);
}

static void draw_page(Canvas* c, App* app) {
    canvas_clear(c);
    if(app->saver_on) {
        draw_saver(c, app);
        if(app->pots_on &&
           knob_popup_on(app)) { /* Potiwert unten ueber der weiterlaufenden Szene */
            canvas_set_color(c, ColorBlack);
            canvas_draw_box(c, 0, 53, 128, 11);
            canvas_set_color(c, ColorWhite);
            canvas_draw_line(c, 0, 53, 127, 53);
            canvas_set_color(c, ColorBlack);
            draw_knob(c, app);
        }
        return;
    }
    switch(app->page) {
    case PageDrums:
        draw_drums(c, app);
        break;
    case PageSynth:
        draw_synth(c, app);
        break;
    case PageBass:
        draw_bass(c, app);
        break;
    case PageKit:
        draw_kit(c, app);
        break;
    case PageFx:
        draw_fx(c, app);
        break;
    case PageLfo:
        draw_lfo(c, app);
        break;
    case PageSound:
        draw_sound(c, app);
        break;
    case PageSets:
        draw_sets(c, app);
        break;
    default:
        draw_chaos(c, app);
        break;
    }
    draw_shift_knobs(c, app);
    draw_knob(c, app);
}

static void draw_callback(Canvas* c, void* ctx) {
    App* app = ctx;
    if(furi_mutex_acquire(app->mutex, 25) != FuriStatusOk) return;
        /* Auch andere Ansichten (z. B. das Menue hinter der App) loesen Bilder aus: dann das letzte Bild wiederholen */
#ifdef FW_ORIGIN_Momentum
    draw_page(c, app); /* Momentum gibt den Bildpuffer nicht fuer Apps frei: immer neu zeichnen */
#else
    uint8_t* buf = canvas_get_buffer(c);
    const bool cache = canvas_get_buffer_size(c) == sizeof(app->frame_buf);
    if(cache && !app->frame_due) {
        memcpy(buf, app->frame_buf, sizeof(app->frame_buf));
    } else {
        app->frame_due = false;
        draw_page(c, app);
        if(cache) memcpy(app->frame_buf, buf, sizeof(app->frame_buf));
    }
#endif
    furi_mutex_release(app->mutex);
}

/* ------------------------------------------------------------------ Wann neu zeichnen? */
static uint32_t hash_bytes(uint32_t h, const volatile void* data, size_t n) {
    const volatile uint8_t* b = data;
    while(n--)
        h = (h ^ *b++) * 16777619u;
    return h;
}

/* Alle 20 ms: hat sich Sichtbares geaendert? Parameter und Pattern koennen auch MIDI, Chaos-Zufall oder Aufnahme aendern.
 * Hoechstens 25 Bilder/s, ohne Aenderung 4 (Meldungen laufen ab, Signalanzeige). */
static bool ui_tick(App* app) {
    const uint32_t now = furi_get_tick(), age = now - app->ui_last;
    bool due;
    if(app->saver_on) { /* Bildschirmschoner: ca. 12 Bilder/s, spart Akku und entlastet die USB-Bildschirmuebertragung */
        due = age >= furi_ms_to_ticks(76);
    } else {
        if(age < furi_ms_to_ticks(38)) return false;
        const MsParams* p = &app->params;
        const int8_t step = ms_engine_current_step(app->engine);
        uint32_t h = hash_bytes(2166136261u, &step, sizeof(step));
        h = hash_bytes(h, p, offsetof(MsParams, ir_ready));
        h = hash_bytes(h, &p->sig_seq, sizeof(p->sig_seq));
        h = hash_bytes(h, p->tune, sizeof(MsParams) - offsetof(MsParams, tune));
        if(app->page == PageChaos) h = hash_bytes(h, &p->meter_ir, 2); /* Pegel IR und Funk */
        if(app->page == PageLfo && p->lfo_depth) { /* wandernde Linie, 44 Stellungen */
            const uint8_t x = (uint8_t)(p->lfo_ph * 44u / 255u);
            h = hash_bytes(h, &x, 1);
        }
        h = hash_bytes(h, app->pats, sizeof(app->pats));
        h = hash_bytes(h, app->pots, sizeof(app->pots));
        due = app->ui_dirty || h != app->ui_hash || age >= furi_ms_to_ticks(250);
        app->ui_hash = h;
    }
    if(!due) return false;
    app->ui_dirty = false;
    app->ui_last = now;
    app->frame_due = true;
    return true;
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
        p->bass[i] = MS_NO_NOTE;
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
    uint8_t mute[MS_TRACKS]; /* ab App 2.8 */
    uint8_t lfo_dest, lfo_wave, lfo_sync, lfo_rate, lfo_depth;
    char set_name[12]; /* ab App 2.9 */
    uint8_t bass[2][MS_STEPS], bflag[2][MS_STEPS]; /* ab App 3.0 */
    uint8_t bass_wave, bass_cut, bass_res, bass_env, bass_dec, bass_acc, bass_drive, bass_level;
    uint8_t bass_mute, bass_key;
} Session;

static void session_from_app(App* app, Session* f) {
    const MsParams* p = &app->params;
    memcpy(f->magic, SESSION_MAGIC, 4);
    for(size_t k = 0; k < 2; k++)
        for(size_t i = 0; i < MS_STEPS; i++) {
            for(size_t t = 0; t < MS_TRACK_SYN; t++)
                f->steps[k][t][i] = app->pats[k].steps[t][i];
            f->notes[k][i] = app->pats[k].notes[i];
            f->bass[k][i] = app->pats[k].bass[i];
            f->bflag[k][i] = app->pats[k].bflag[i];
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
    for(size_t t = 0; t < MS_TRACKS; t++)
        f->mute[t] = p->mute[t];
    f->lfo_dest = p->lfo_dest;
    f->lfo_wave = p->lfo_wave;
    f->lfo_sync = p->lfo_sync;
    f->lfo_rate = p->lfo_rate;
    f->lfo_depth = p->lfo_depth;
    memcpy(f->set_name, app->set_name, sizeof(f->set_name));
    f->bass_wave = p->bass_wave;
    f->bass_cut = p->bass_cut;
    f->bass_res = p->bass_res;
    f->bass_env = p->bass_env;
    f->bass_dec = p->bass_dec;
    f->bass_acc = p->bass_acc;
    f->bass_drive = p->bass_drive;
    f->bass_level = p->bass_level;
    f->bass_mute = p->bass_mute;
    f->bass_key = p->bass_key;
}

static uint8_t v127(uint8_t v) {
    return v > 127 ? 127 : v;
}

/* Werte begrenzen: eine beschaedigte Datei darf nichts Ungueltiges in die Engine bringen */
/* device: auch Lautstaerke, MIDI, Licht und Schoner (Neustart); beim Laden eines Sets bleiben sie, wie sie sind */
static void session_to_app(App* app, const Session* f, bool device) {
    MsParams* p = &app->params;
    for(size_t k = 0; k < 2; k++)
        for(size_t i = 0; i < MS_STEPS; i++) {
            for(size_t t = 0; t < MS_TRACK_SYN; t++) {
                const uint8_t v = f->steps[k][t][i];
                app->pats[k].steps[t][i] = v > MsStepSoft ? MsStepOn : v;
            }
            const uint8_t n = f->notes[k][i];
            app->pats[k].notes[i] = (n >= 24 && n <= 96) ? n : MS_NO_NOTE;
            app->pats[k].bass[i] = ms_bass_valid(f->bass[k][i]) ? f->bass[k][i] : MS_NO_NOTE;
            app->pats[k].bflag[i] = f->bflag[k][i] & (MsBassAccent | MsBassSlide);
        }
    p->filter = v127(f->filter);
    p->resonance = v127(f->resonance);
    p->attack = v127(f->attack);
    p->release = v127(f->release);
    p->decay = v127(f->decay);
    p->sustain = v127(f->sustain);
    if(device) p->volume = v127(f->volume);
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
    if(device) {
        p->midi_ch = f->midi_ch & 15u;
        p->midi_sync = f->midi_sync ? MsSyncFollow : MsSyncSend;
        app->midi_on = f->midi_on != 0;
        app->light_always = f->light_always != 0;
        app->saver_sel = f->saver_sel % SAVER_OPTS;
    }
    app->note = (uint8_t)CLAMP(f->note, 96, 24);
    memcpy(app->set_name, f->set_name, sizeof(app->set_name));
    app->set_name[sizeof(app->set_name) - 1] = 0;
    for(size_t t = 0; t < MS_TRACKS; t++)
        p->mute[t] = f->mute[t] != 0;
    p->lfo_dest = f->lfo_dest % MsLfoDests;
    p->lfo_wave = f->lfo_wave % MsLfoWaves;
    p->lfo_sync = f->lfo_sync != 0;
    p->lfo_rate = v127(f->lfo_rate);
    p->lfo_depth = v127(f->lfo_depth);
    p->bass_wave = f->bass_wave & 1u;
    p->bass_cut = v127(f->bass_cut);
    p->bass_res = v127(f->bass_res);
    p->bass_env = v127(f->bass_env);
    p->bass_dec = v127(f->bass_dec);
    p->bass_acc = v127(f->bass_acc);
    p->bass_drive = v127(f->bass_drive);
    p->bass_level = v127(f->bass_level);
    p->bass_mute = f->bass_mute != 0;
    p->bass_key = (uint8_t)CLAMP(f->bass_key, MS_BASS_MIN + 23, MS_BASS_MIN);
    app->bass_note = p->bass_key;
    app->bass_old_pat = -1; /* die gemerkte Linie gehoert zum alten Stand */
}

static bool session_write(App* app, const char* path) {
    Session* f = malloc(sizeof(Session));
    memset(f, 0, sizeof(Session));
    session_from_app(app, f);
    Storage* st = furi_record_open(RECORD_STORAGE);
    storage_simply_mkdir(st, EXT_PATH("apps_data/music_studio"));
    File* file = storage_file_alloc(st);
    const bool ok = storage_file_open(file, path, FSAM_WRITE, FSOM_CREATE_ALWAYS) &&
                    storage_file_write(file, f, sizeof(Session)) == sizeof(Session);
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
    if(!ok) FURI_LOG_E("MusicStudio", "Not saved: %s", path);
    free(f);
    return ok;
}

/* Liest eine Sitzung nach f; Felder, die eine aeltere Datei nicht hat, behalten die aktuellen Werte */
static bool session_read(App* app, const char* path, Session* f) {
    memset(f, 0, sizeof(Session));
    session_from_app(app, f);
    Storage* st = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(st);
    bool ok = false;
    if(storage_file_open(file, path, FSAM_READ, FSOM_OPEN_EXISTING)) {
        const size_t n = storage_file_read(file, f, sizeof(Session));
        ok = n >= offsetof(Session, filter) && memcmp(f->magic, SESSION_MAGIC, 4) == 0;
    }
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
    return ok;
}

/* Samples zu app->smp_file laden; false = mindestens eine Datei fehlt (eingebauter Klang) */
static bool samples_reload(App* app) {
    bool ok = true;
    for(uint8_t t = 0; t < MS_TRACK_SYN;
        t++) /* erst alle freigeben: der Speicher reicht nicht fuer beide Saetze */
        ms_engine_load_sample(app->engine, t, NULL);
    FuriString* path = furi_string_alloc();
    for(uint8_t t = 0; t < MS_TRACK_SYN; t++) {
        app->smp_name[t][0] = 0;
        if(!app->smp_file[t][0]) continue;
        furi_string_printf(path, "%s/%s", SAMPLE_DIR, app->smp_file[t]);
        if(ms_engine_load_sample(app->engine, t, furi_string_get_cstr(path))) {
            app->smp_file[t][0] = 0;
            ok = false;
            continue;
        }
        strlcpy(app->smp_name[t], app->smp_file[t], sizeof(app->smp_name[t]));
        char* dot = strrchr(app->smp_name[t], '.');
        if(dot) *dot = 0;
    }
    furi_string_free(path);
    return ok;
}

/* Beim Start: gespeicherte Sitzung laden (fehlt sie, bleibt das Demo-Pattern), danach die Samples */
static void session_load(App* app) {
    Session* f = malloc(sizeof(Session));
    if(session_read(app, SESSION_PATH, f)) {
        session_to_app(app, f, true);
        samples_reload(app);
    }
    free(f);
}

static void set_info_update(App* app, uint8_t slot, const Session* f) {
    SetInfo* s = &app->set_info[slot];
    s->used = true;
    s->bpm = f->bpm;
    memcpy(s->name, f->set_name, sizeof(s->name));
    s->name[sizeof(s->name) - 1] = 0;
}

/* Beim Start: welche Speicherplaetze sind belegt? */
static void sets_scan(App* app) {
    Session* f = malloc(sizeof(Session));
    char path[64];
    for(uint8_t i = 0; i < SET_SLOTS; i++) {
        snprintf(path, sizeof(path), SET_PATH, i);
        if(session_read(app, path, f)) set_info_update(app, i, f);
    }
    free(f);
}

static bool set_store(App* app, uint8_t slot) {
    char path[64];
    snprintf(path, sizeof(path), SET_PATH, slot);
    const bool ok = session_write(app, path);
    if(ok) {
        SetInfo* s = &app->set_info[slot];
        s->used = true;
        s->bpm = app->params.bpm;
        memcpy(s->name, app->set_name, sizeof(s->name));
    }
    return ok;
}

/* Auftrag der Seite SETS ausfuehren (Hauptschleife, Anzeige nicht gesperrt). Vor jedem Laden wird der
 * aktuelle Stand als Platz 0 gesichert (Undo). Lautstaerke, MIDI, Licht und Schoner bleiben unveraendert. */
static void set_run(App* app) {
    const uint8_t req = app->set_req, i = app->set_req_i;
    app->set_req = SetReqNone;
    char msg[28];
    if(req == SetReqSave) {
        const bool ok = set_store(app, i);
        if(ok)
            snprintf(msg, sizeof(msg), "Saved in slot %u", i);
        else
            strlcpy(msg, "Not saved: SD card?", sizeof(msg));
    } else {
        Session* f = NULL;
        if(req == SetReqLoad) {
            f = malloc(sizeof(Session));
            char path[64];
            snprintf(path, sizeof(path), SET_PATH, i);
            if(!session_read(app, path, f)) {
                free(f);
                furi_mutex_acquire(app->mutex, FuriWaitForever);
                app->set_info[i].used = false;
                toast(app, "Cannot read this set");
                furi_mutex_release(app->mutex);
                return;
            }
        }
        const bool undo_ok = set_store(app, 0);
        furi_mutex_acquire(app->mutex, FuriWaitForever);
        chaos_drop(app);
        if(f) {
            session_to_app(app, f, false);
        } else {
            const MsPreset* s = ms_preset_get(i);
            ms_preset_apply(s, &app->params, app->pats);
            app->bass_note = app->params.bass_key;
            app->bass_old_pat = -1;
            strlcpy(app->set_name, s->name, sizeof(app->set_name));
            for(uint8_t t = 0; t < MS_TRACK_SYN; t++)
                app->smp_file[t][0] = 0; /* Presets sind auf die eingebauten Drums abgestimmt */
        }
        for(size_t k = 0; k < 4; k++) { /* geladene Werte gelten, bis ein Poti bewegt wird */
            app->pot_ref[k] = app->pots[k];
            app->pot_caught[k] = false;
        }
        furi_mutex_release(app->mutex);
        free(f);
        const bool smp_ok = samples_reload(app);
        snprintf(
            msg,
            sizeof(msg),
            "%s%s",
            app->set_name,
            !smp_ok  ? ": WAV missing" :
            !undo_ok ? ", no undo" :
                       " loaded");
    }
    furi_mutex_acquire(app->mutex, FuriWaitForever);
    toast(app, msg);
    furi_mutex_release(app->mutex);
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
        .dly_mix = 0,
        .lfo_sync = true, /* Tiefe 0: der LFO wirkt, sobald Depth aufgedreht wird */
        .lfo_rate = 72, /* 1/4 */
        .bass_cut = 40,
        .bass_res = 96,
        .bass_env = 72,
        .bass_dec = 50,
        .bass_acc = 90,
        .bass_drive = 14,
        .bass_level = 100,
        .bass_key = 33}; /* A1 */
    app->bass_note = app->params.bass_key;
    app->bass_old_pat = -1;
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
    app->ui_dirty = true;
    app->frame_due = true;
    { /* Ordner fuer eigene Samples anlegen, damit man ihn per qFlipper findet */
        Storage* st = furi_record_open(RECORD_STORAGE);
        storage_simply_mkdir(st, EXT_PATH("apps_data/music_studio"));
        storage_simply_mkdir(st, SAMPLE_DIR);
        furi_record_close(RECORD_STORAGE);
    }
    strlcpy(app->set_name, "Demo", sizeof(app->set_name));
    session_load(app); /* Pattern und Einstellungen vom letzten Mal */
    sets_scan(app);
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
            if(app->params.dly_time && app->params.dly_mix && !ms_engine_delay(app->engine)) {
                furi_mutex_acquire(app->mutex, FuriWaitForever);
                app->params.dly_mix = 0;
                toast(app, "Delay: not enough memory");
                furi_mutex_release(app->mutex);
            }
            /* A+B: waehrend der Bearbeitung nicht umblaettern, danach am naechsten Taktende weiter */
            app->params.pat_hold = app->last_edit && !app->rec &&
                                   app->params.pat_mode == MsPatAB &&
                                   ms_engine_is_playing(app->engine) &&
                                   now - app->last_edit < furi_ms_to_ticks(PAT_HOLD_MS);
            if(ui_tick(app)) view_port_update(app->view_port);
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
        if(app->set_req) set_run(app);
        const uint32_t wait = (uint32_t)saver_secs[app->saver_sel] * 1000u;
        if(!app->saver_on && wait && furi_get_tick() - app->last_input >= furi_ms_to_ticks(wait)) {
            app->saver_t0 = furi_get_tick();
            memset(&app->saver, 0, sizeof(app->saver));
            app->ui_last = app->saver_t0 - furi_ms_to_ticks(100); /* sofort zeichnen */
            app->saver_on = true;
            app->shift_seen =
                app->shift_shield; /* schon gehaltenes SHIFT weckt nicht sofort wieder */
        }
    }

    session_write(app, SESSION_PATH); /* Pattern und Einstellungen fuer den naechsten Start */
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
