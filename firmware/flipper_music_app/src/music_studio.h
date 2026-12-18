#pragma once

#include <furi.h>
#include <furi_hal.h>
#include <furi_hal_gpio.h>
#include <gui/gui.h>
#include <gui/view.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/submenu.h>
#include <gui/modules/popup.h>
#include <notification/notification_messages.h>
#include <input/input.h>
#include <storage/storage.h>

// ─────────────────────────────────────────────────────────────
//  Konstanten
// ─────────────────────────────────────────────────────────────

#define MUSIC_STUDIO_APP_NAME   "Music Studio"
#define MUSIC_STUDIO_VERSION    "1.0.0"

// Drummaschine
#define DRUM_TRACKS             4       // Kick, Snare, HiHat, Clap
#define DRUM_STEPS              16      // 16 Schritte pro Pattern
#define DRUM_PATTERNS           8       // 8 speicherbare Patterns
#define DEFAULT_BPM             120
#define MIN_BPM                 60
#define MAX_BPM                 240

// Synthesizer
#define SYNTH_OCTAVES           4
#define SYNTH_NOTES_PER_OCTAVE  12
#define SYNTH_WAVE_TYPES        4       // Sine, Square, Sawtooth, Triangle
#define SYNTH_ARPEGGIO_MODES    4

// GPIO Pins für externe Hardware
#define GPIO_POT_FILTER         &gpio_ext_pa7   // Analog: Filter Cutoff
#define GPIO_POT_RESONANCE      &gpio_ext_pa6   // Analog: Resonance
#define GPIO_POT_ATTACK         &gpio_ext_pa4   // Analog: Attack
#define GPIO_POT_RELEASE        &gpio_ext_pb3   // Analog: Release
#define GPIO_BTN_RECORD         &gpio_ext_pb2   // Digital: Record-Taste
#define GPIO_BTN_PLAY           &gpio_ext_pc3   // Digital: Play-Taste
#define GPIO_BTN_SHIFT          &gpio_ext_pc1   // Digital: Shift (Zusatzfunktionen)

// ─────────────────────────────────────────────────────────────
//  App-Zustände / Views
// ─────────────────────────────────────────────────────────────

typedef enum {
    AppViewMainMenu,
    AppViewDrumMachine,
    AppViewSynthesizer,
    AppViewSequencer,
    AppViewGpioSettings,
    AppViewAbout,
} AppView;

// ─────────────────────────────────────────────────────────────
//  Drummaschinen-Datenstrukturen
// ─────────────────────────────────────────────────────────────

typedef enum {
    DrumKick = 0,
    DrumSnare,
    DrumHiHat,
    DrumClap,
} DrumTrack;

typedef struct {
    bool steps[DRUM_TRACKS][DRUM_STEPS];    // Aktive Schritte
    uint8_t velocity[DRUM_TRACKS][DRUM_STEPS]; // Lautstärke 0-127
    uint8_t bpm;
    uint8_t current_step;
    uint8_t current_track;
    uint8_t swing;                          // Swing 0-100%
    bool is_playing;
    bool is_recording;
    uint8_t active_pattern;
} DrumMachineState;

// ─────────────────────────────────────────────────────────────
//  Synthesizer-Datenstrukturen
// ─────────────────────────────────────────────────────────────

typedef enum {
    WaveSine = 0,
    WaveSquare,
    WaveSawtooth,
    WaveTriangle,
} WaveType;

typedef enum {
    ArpOff = 0,
    ArpUp,
    ArpDown,
    ArpUpDown,
} ArpeggioMode;

typedef struct {
    WaveType wave_type;
    uint8_t octave;             // 0-3
    uint8_t note;               // 0-11 (C bis H)
    uint8_t attack;             // 0-127 (ms)
    uint8_t decay;              // 0-127
    uint8_t sustain;            // 0-127
    uint8_t release;            // 0-127
    uint8_t filter_cutoff;      // 0-127
    uint8_t filter_resonance;   // 0-127
    uint8_t lfo_rate;           // 0-127
    uint8_t lfo_depth;          // 0-127
    ArpeggioMode arp_mode;
    uint8_t arp_speed;          // 0-127
    uint8_t volume;             // 0-127
    bool note_active;
} SynthState;

// ─────────────────────────────────────────────────────────────
//  GPIO-Konfiguration
// ─────────────────────────────────────────────────────────────

typedef struct {
    bool pot_filter_enabled;
    bool pot_resonance_enabled;
    bool pot_attack_enabled;
    bool pot_release_enabled;
    bool btn_record_enabled;
    bool btn_play_enabled;
    bool btn_shift_enabled;
    uint8_t adc_filter_value;
    uint8_t adc_resonance_value;
    uint8_t adc_attack_value;
    uint8_t adc_release_value;
} GpioConfig;

// ─────────────────────────────────────────────────────────────
//  Haupt-App-Struktur
// ─────────────────────────────────────────────────────────────

typedef struct {
    // Furi/GUI
    ViewDispatcher* view_dispatcher;
    Submenu*        main_menu;
    Gui*            gui;
    NotificationApp* notifications;

    // App-Zustand
    AppView         current_view;
    DrumMachineState drum;
    SynthState      synth;
    GpioConfig      gpio;

    // Threading
    FuriThread*     drum_thread;
    FuriThread*     gpio_thread;
    FuriMutex*      state_mutex;

    // Sound
    FuriTimer*      beat_timer;

    // Views (custom)
    View*           drum_view;
    View*           synth_view;
    View*           gpio_view;
    View*           about_view;
} MusicStudioApp;

// ─────────────────────────────────────────────────────────────
//  Funktionsprototypen
// ─────────────────────────────────────────────────────────────

// App lifecycle
MusicStudioApp* music_studio_app_alloc(void);
void            music_studio_app_free(MusicStudioApp* app);
int32_t         music_studio_app(void* p);

// Drum Machine
void drum_machine_init(DrumMachineState* drum);
void drum_machine_toggle_step(DrumMachineState* drum, uint8_t track, uint8_t step);
void drum_machine_play_step(MusicStudioApp* app, uint8_t step);
void drum_machine_set_bpm(DrumMachineState* drum, uint8_t bpm);
void drum_play_sound(DrumTrack track, uint8_t velocity);

// Synthesizer
void synth_init(SynthState* synth);
void synth_play_note(MusicStudioApp* app);
void synth_stop_note(MusicStudioApp* app);
void synth_set_wave(SynthState* synth, WaveType wave);

// GPIO
void gpio_setup(GpioConfig* gpio);
void gpio_read_potentiometers(MusicStudioApp* app);
void gpio_poll_buttons(MusicStudioApp* app);

// Rendering
void drum_machine_render(Canvas* canvas, void* model);
void synth_render(Canvas* canvas, void* model);
void gpio_settings_render(Canvas* canvas, void* model);
void about_render(Canvas* canvas, void* model);

// Input Handler
bool drum_input_handler(InputEvent* event, void* context);
bool synth_input_handler(InputEvent* event, void* context);
bool gpio_input_handler(InputEvent* event, void* context);
