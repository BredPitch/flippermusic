#include "music_studio.h"

// ─────────────────────────────────────────────────────────────
//  GPIO – Initialisierung
//
//  Anschlussplan (Flipper Zero GPIO-Header):
//
//  Pin  │ Funktion           │ Typ    │ Beschreibung
//  ─────┼────────────────────┼────────┼──────────────────────
//  PA7  │ Filter Cutoff Pot  │ ADC    │ 10kΩ Poti an 3V3+GND
//  PA6  │ Resonance Pot      │ ADC    │ 10kΩ Poti an 3V3+GND
//  PA4  │ Attack Pot         │ ADC    │ 10kΩ Poti an 3V3+GND
//  PB3  │ Release Pot        │ ADC    │ 10kΩ Poti an 3V3+GND
//  PB2  │ Ext. Record Taste  │ DIG IN │ Taster nach GND + 10kΩ Pull-Up
//  PC3  │ Ext. Play Taste    │ DIG IN │ Taster nach GND + 10kΩ Pull-Up
//  PC1  │ Shift Taste        │ DIG IN │ Taster nach GND + 10kΩ Pull-Up
//  3V3  │ Versorgung Poti    │ PWR    │ +3,3V
//  GND  │ Masse              │ GND    │ Gemeinsame Masse
//
//  Schaltung Poti:
//    3V3 ─── [Poti Oben] ─── GPIO_Ax ─── [Poti Unten] ─── GND
//
//  Schaltung Taster:
//    3V3 ─── 10kΩ ─── GPIO_Px ─── [Taster] ─── GND
//    (Pull-Up; Low = gedrückt)
// ─────────────────────────────────────────────────────────────

void gpio_setup(GpioConfig* cfg) {
    furi_assert(cfg);

    // ADC-Pins (Potentiometer) – Analog Input
    if(cfg->pot_filter_enabled) {
        furi_hal_gpio_init(GPIO_POT_FILTER, GpioModeAnalog, GpioPullNo, GpioSpeedLow);
    }
    if(cfg->pot_resonance_enabled) {
        furi_hal_gpio_init(GPIO_POT_RESONANCE, GpioModeAnalog, GpioPullNo, GpioSpeedLow);
    }
    if(cfg->pot_attack_enabled) {
        furi_hal_gpio_init(GPIO_POT_ATTACK, GpioModeAnalog, GpioPullNo, GpioSpeedLow);
    }
    if(cfg->pot_release_enabled) {
        furi_hal_gpio_init(GPIO_POT_RELEASE, GpioModeAnalog, GpioPullNo, GpioSpeedLow);
    }

    // Digitale Tasten – Input mit Pull-Up
    if(cfg->btn_record_enabled) {
        furi_hal_gpio_init(GPIO_BTN_RECORD, GpioModeInput, GpioPullUp, GpioSpeedLow);
    }
    if(cfg->btn_play_enabled) {
        furi_hal_gpio_init(GPIO_BTN_PLAY, GpioModeInput, GpioPullUp, GpioSpeedLow);
    }
    if(cfg->btn_shift_enabled) {
        furi_hal_gpio_init(GPIO_BTN_SHIFT, GpioModeInput, GpioPullUp, GpioSpeedLow);
    }
}

// ─────────────────────────────────────────────────────────────
//  GPIO zurücksetzen (beim Beenden)
// ─────────────────────────────────────────────────────────────

void gpio_teardown(GpioConfig* cfg) {
    furi_assert(cfg);

    // Alle Pins auf sicheren Standardzustand
    if(cfg->pot_filter_enabled)
        furi_hal_gpio_init_simple(GPIO_POT_FILTER, GpioModeAnalog);
    if(cfg->pot_resonance_enabled)
        furi_hal_gpio_init_simple(GPIO_POT_RESONANCE, GpioModeAnalog);
    if(cfg->pot_attack_enabled)
        furi_hal_gpio_init_simple(GPIO_POT_ATTACK, GpioModeAnalog);
    if(cfg->pot_release_enabled)
        furi_hal_gpio_init_simple(GPIO_POT_RELEASE, GpioModeAnalog);
    if(cfg->btn_record_enabled)
        furi_hal_gpio_init_simple(GPIO_BTN_RECORD, GpioModeAnalog);
    if(cfg->btn_play_enabled)
        furi_hal_gpio_init_simple(GPIO_BTN_PLAY, GpioModeAnalog);
    if(cfg->btn_shift_enabled)
        furi_hal_gpio_init_simple(GPIO_BTN_SHIFT, GpioModeAnalog);
}

// ─────────────────────────────────────────────────────────────
//  ADC auslesen und auf 0–127 skalieren
//
//  Flipper HAL: furi_hal_adc_read() gibt 12-Bit-Wert zurück (0–4095)
//  Wir normalisieren auf MIDI-Bereich 0–127.
// ─────────────────────────────────────────────────────────────

static uint8_t adc_to_midi(const GpioPin* pin) {
    // ADC-Kanal ermitteln
    FuriHalAdcChannel ch = furi_hal_adc_get_channel(pin);
    uint16_t raw = furi_hal_adc_read(FuriHalAdcHandle1, ch);
    // 12-Bit → 7-Bit (0–127)
    return (uint8_t)(raw >> 5);
}

// ─────────────────────────────────────────────────────────────
//  Potentiometer periodisch lesen und Synth-Parameter setzen
// ─────────────────────────────────────────────────────────────

void gpio_read_potentiometers(MusicStudioApp* app) {
    furi_assert(app);
    GpioConfig* cfg   = &app->gpio;
    SynthState* synth = &app->synth;

    // ADC initialisieren (falls nötig)
    furi_hal_adc_init();

    furi_mutex_acquire(app->state_mutex, FuriWaitForever);

    if(cfg->pot_filter_enabled) {
        uint8_t val = adc_to_midi(GPIO_POT_FILTER);
        // Sanftes Glätten (IIR-Tiefpass): neuer Wert = 75% alt + 25% neu
        cfg->adc_filter_value = (uint8_t)(cfg->adc_filter_value * 3 / 4 + val / 4);
        synth->filter_cutoff  = cfg->adc_filter_value;
    }

    if(cfg->pot_resonance_enabled) {
        uint8_t val = adc_to_midi(GPIO_POT_RESONANCE);
        cfg->adc_resonance_value = (uint8_t)(cfg->adc_resonance_value * 3 / 4 + val / 4);
        synth->filter_resonance  = cfg->adc_resonance_value;
    }

    if(cfg->pot_attack_enabled) {
        uint8_t val = adc_to_midi(GPIO_POT_ATTACK);
        cfg->adc_attack_value = (uint8_t)(cfg->adc_attack_value * 3 / 4 + val / 4);
        synth->attack         = cfg->adc_attack_value;
    }

    if(cfg->pot_release_enabled) {
        uint8_t val = adc_to_midi(GPIO_POT_RELEASE);
        cfg->adc_release_value = (uint8_t)(cfg->adc_release_value * 3 / 4 + val / 4);
        synth->release         = cfg->adc_release_value;
    }

    furi_mutex_release(app->state_mutex);
    furi_hal_adc_deinit();
}

// ─────────────────────────────────────────────────────────────
//  Externe Tasten abfragen
// ─────────────────────────────────────────────────────────────

static bool last_btn_play   = true;  // Pull-Up: inaktiv = high
static bool last_btn_record = true;
static bool last_btn_shift  = true;

void gpio_poll_buttons(MusicStudioApp* app) {
    furi_assert(app);
    GpioConfig* cfg = &app->gpio;

    // ── Ext. Play/Stop ──────────────────────────────────────
    if(cfg->btn_play_enabled) {
        bool state = furi_hal_gpio_read(GPIO_BTN_PLAY);
        if(!state && last_btn_play) {
            // Fallende Flanke → Taste gedrückt
            furi_mutex_acquire(app->state_mutex, FuriWaitForever);
            DrumMachineState* drum = &app->drum;
            drum->is_playing = !drum->is_playing;
            if(drum->is_playing) {
                drum->current_step = 0;
                uint32_t period_ms = 60000 / drum->bpm / 4;
                furi_timer_start(app->beat_timer, period_ms);
                notification_message(app->notifications, &sequence_blink_green_10);
            } else {
                furi_timer_stop(app->beat_timer);
            }
            furi_mutex_release(app->state_mutex);
        }
        last_btn_play = state;
    }

    // ── Ext. Record ─────────────────────────────────────────
    if(cfg->btn_record_enabled) {
        bool state = furi_hal_gpio_read(GPIO_BTN_RECORD);
        if(!state && last_btn_record) {
            furi_mutex_acquire(app->state_mutex, FuriWaitForever);
            app->drum.is_recording = !app->drum.is_recording;
            notification_message(app->notifications, &sequence_blink_red_10);
            furi_mutex_release(app->state_mutex);
        }
        last_btn_record = state;
    }

    // ── Shift (kein State, wird anderswo geprüft) ───────────
    if(cfg->btn_shift_enabled) {
        last_btn_shift = furi_hal_gpio_read(GPIO_BTN_SHIFT);
    }
}

// ─────────────────────────────────────────────────────────────
//  GPIO-Thread: läuft parallel, pollt alle 20ms
// ─────────────────────────────────────────────────────────────

int32_t gpio_thread_func(void* context) {
    MusicStudioApp* app = (MusicStudioApp*)context;
    furi_assert(app);

    gpio_setup(&app->gpio);

    while(true) {
        gpio_read_potentiometers(app);
        gpio_poll_buttons(app);
        furi_delay_ms(20);  // 50 Hz Poll-Rate

        // View aktualisieren wenn GPIO aktiv
        if(app->gpio.pot_filter_enabled ||
           app->gpio.pot_resonance_enabled ||
           app->gpio.btn_play_enabled) {
            view_commit_model(app->synth_view, NULL, false);
            view_commit_model(app->drum_view, NULL, false);
        }
    }

    return 0;
}

// ─────────────────────────────────────────────────────────────
//  Rendering: GPIO-Einstellungen
//
//  ┌──────────────────────────────┐
//  │  GPIO SETTINGS               │
//  ├──────────────────────────────┤
//  │  [✓] PA7 → Filter Cutoff    │
//  │  [✓] PA6 → Resonance        │
//  │  [ ] PA4 → Attack           │
//  │  [ ] PB3 → Release          │
//  │  [✓] PB2 → Ext. Record Btn  │
//  │  [✓] PC3 → Ext. Play Btn    │
//  │  [ ] PC1 → Shift Btn        │
//  └──────────────────────────────┘
// ─────────────────────────────────────────────────────────────

typedef struct {
    GpioConfig gpio;
    uint8_t cursor;
} GpioViewModel;

static const struct {
    const char* label;
    const char* pin;
    const char* type;
} gpio_entries[] = {
    { "Filter Cutoff", "PA7", "POT" },
    { "Resonance",     "PA6", "POT" },
    { "Attack",        "PA4", "POT" },
    { "Release",       "PB3", "POT" },
    { "Record Button", "PB2", "BTN" },
    { "Play Button",   "PC3", "BTN" },
    { "Shift Button",  "PC1", "BTN" },
};

void gpio_settings_render(Canvas* canvas, void* model) {
    GpioViewModel* m = (GpioViewModel*)model;
    GpioConfig* cfg  = &m->gpio;
    canvas_clear(canvas);

    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 10, "GPIO Settings");
    canvas_draw_line(canvas, 0, 11, 128, 11);
    canvas_set_font(canvas, FontSecondary);

    bool* enables[7] = {
        &cfg->pot_filter_enabled,
        &cfg->pot_resonance_enabled,
        &cfg->pot_attack_enabled,
        &cfg->pot_release_enabled,
        &cfg->btn_record_enabled,
        &cfg->btn_play_enabled,
        &cfg->btn_shift_enabled,
    };

    for(uint8_t i = 0; i < 7; i++) {
        uint8_t y = 13 + i * 7;
        bool selected = (i == m->cursor);

        if(selected) {
            canvas_draw_box(canvas, 0, y - 1, 128, 7);
            canvas_set_color(canvas, ColorWhite);
        }

        // Checkbox
        canvas_draw_frame(canvas, 2, y, 5, 5);
        if(*enables[i]) {
            canvas_draw_line(canvas, 3, y + 2, 5, y + 4);
            canvas_draw_line(canvas, 5, y + 4, 7, y + 1);
        }

        // Pin + Label
        char row[48];
        snprintf(row, sizeof(row), "%s %-4s %s",
            gpio_entries[i].pin,
            gpio_entries[i].type,
            gpio_entries[i].label);
        canvas_draw_str(canvas, 10, y + 5, row);

        if(selected) canvas_set_color(canvas, ColorBlack);
    }

    canvas_draw_line(canvas, 0, 60, 128, 60);
    canvas_draw_str(canvas, 2, 63, "^v:Auswahl  OK:Toggle  Back:Zurueck");
}

// ─────────────────────────────────────────────────────────────
//  Input-Handler: GPIO-Einstellungen
// ─────────────────────────────────────────────────────────────

bool gpio_input_handler(InputEvent* event, void* context) {
    MusicStudioApp* app = (MusicStudioApp*)context;
    furi_assert(app);

    if(event->type != InputTypeShort) return false;

    static uint8_t cursor = 0;
    bool consumed = true;
    GpioConfig* cfg = &app->gpio;

    bool* enables[7] = {
        &cfg->pot_filter_enabled,
        &cfg->pot_resonance_enabled,
        &cfg->pot_attack_enabled,
        &cfg->pot_release_enabled,
        &cfg->btn_record_enabled,
        &cfg->btn_play_enabled,
        &cfg->btn_shift_enabled,
    };

    switch(event->key) {
    case InputKeyUp:
        if(cursor > 0) cursor--;
        break;
    case InputKeyDown:
        if(cursor < 6) cursor++;
        break;
    case InputKeyOk:
        *enables[cursor] = !*enables[cursor];
        // GPIO neu konfigurieren
        gpio_setup(cfg);
        break;
    case InputKeyBack:
        consumed = false;
        break;
    default:
        consumed = false;
        break;
    }

    if(consumed) {
        view_commit_model(app->gpio_view, NULL, false);
    }

    return consumed;
}
