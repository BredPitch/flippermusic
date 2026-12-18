#include "music_studio.h"

// ─────────────────────────────────────────────────────────────
//  About-Screen Rendering
// ─────────────────────────────────────────────────────────────

void about_render(Canvas* canvas, void* model) {
    UNUSED(model);
    canvas_clear(canvas);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 20, 12, "Music Studio");
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 20, 22, "v1.0.0  Flipper Zero");
    canvas_draw_line(canvas, 0, 24, 128, 24);
    canvas_draw_str(canvas, 2, 34, "Drummaschine + Synthesizer");
    canvas_draw_str(canvas, 2, 42, "GPIO: Poti + Tasten support");
    canvas_draw_line(canvas, 0, 53, 128, 53);
    canvas_draw_str(canvas, 2, 63, "OK/Back: Zurueck zum Menu");
}

// ─────────────────────────────────────────────────────────────
//  App allozieren + Views registrieren
// ─────────────────────────────────────────────────────────────

MusicStudioApp* music_studio_app_alloc(void) {
    MusicStudioApp* app = malloc(sizeof(MusicStudioApp));
    furi_assert(app);
    memset(app, 0, sizeof(MusicStudioApp));

    // ── Furi-Systeme ────────────────────────────────────────
    app->gui           = furi_record_open(RECORD_GUI);
    app->notifications = furi_record_open(RECORD_NOTIFICATION);
    app->state_mutex   = furi_mutex_alloc(FuriMutexTypeNormal);

    // ── Zustände initialisieren ─────────────────────────────
    drum_machine_init(&app->drum);
    synth_init(&app->synth);

    // GPIO-Standardkonfiguration: alles deaktiviert
    memset(&app->gpio, 0, sizeof(GpioConfig));

    // ── Beat-Timer ──────────────────────────────────────────
    uint32_t period_ms = 60000 / DEFAULT_BPM / 4;
    app->beat_timer = furi_timer_alloc(drum_beat_timer_callback, FuriTimerTypePeriodic, app);

    // ── ViewDispatcher ──────────────────────────────────────
    app->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_enable_queue(app->view_dispatcher);
    view_dispatcher_attach_to_gui(
        app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    // ── Hauptmenü (Submenu) ─────────────────────────────────
    app->main_menu = submenu_alloc();
    submenu_add_item(app->main_menu, "Drum Machine",   AppViewDrumMachine,
                     music_studio_submenu_callback, app);
    submenu_add_item(app->main_menu, "Synthesizer",    AppViewSynthesizer,
                     music_studio_submenu_callback, app);
    submenu_add_item(app->main_menu, "GPIO Einstellungen", AppViewGpioSettings,
                     music_studio_submenu_callback, app);
    submenu_add_item(app->main_menu, "Info",           AppViewAbout,
                     music_studio_submenu_callback, app);

    view_dispatcher_add_view(
        app->view_dispatcher, AppViewMainMenu, submenu_get_view(app->main_menu));

    // ── Drum Machine View ───────────────────────────────────
    app->drum_view = view_alloc();
    view_set_draw_callback(app->drum_view, drum_machine_render);
    view_set_input_callback(app->drum_view, drum_input_handler);
    view_set_context(app->drum_view, app);
    view_allocate_model(app->drum_view, ViewModelTypeLocking, sizeof(DrumViewModel));
    view_dispatcher_add_view(app->view_dispatcher, AppViewDrumMachine, app->drum_view);

    // Drum-Model initialisieren
    with_view_model(
        app->drum_view,
        DrumViewModel* vm,
        {
            memcpy(&vm->drum, &app->drum, sizeof(DrumMachineState));
            vm->cursor_track = 0;
            vm->cursor_step  = 0;
            vm->view_offset  = 0;
        },
        true);

    // ── Synthesizer View ────────────────────────────────────
    app->synth_view = view_alloc();
    view_set_draw_callback(app->synth_view, synth_render);
    view_set_input_callback(app->synth_view, synth_input_handler);
    view_set_context(app->synth_view, app);
    view_allocate_model(app->synth_view, ViewModelTypeLocking, sizeof(SynthViewModel));
    view_dispatcher_add_view(app->view_dispatcher, AppViewSynthesizer, app->synth_view);

    with_view_model(
        app->synth_view,
        SynthViewModel* vm,
        {
            memcpy(&vm->synth, &app->synth, sizeof(SynthState));
            vm->selected_param = SynthParamOctave;
            vm->note_playing   = false;
        },
        true);

    // ── GPIO Settings View ──────────────────────────────────
    app->gpio_view = view_alloc();
    view_set_draw_callback(app->gpio_view, gpio_settings_render);
    view_set_input_callback(app->gpio_view, gpio_input_handler);
    view_set_context(app->gpio_view, app);
    view_allocate_model(app->gpio_view, ViewModelTypeLocking, sizeof(GpioViewModel));
    view_dispatcher_add_view(app->view_dispatcher, AppViewGpioSettings, app->gpio_view);

    with_view_model(
        app->gpio_view,
        GpioViewModel* vm,
        {
            memcpy(&vm->gpio, &app->gpio, sizeof(GpioConfig));
            vm->cursor = 0;
        },
        true);

    // ── About View ──────────────────────────────────────────
    app->about_view = view_alloc();
    view_set_draw_callback(app->about_view, about_render);
    view_set_context(app->about_view, app);
    view_dispatcher_add_view(app->view_dispatcher, AppViewAbout, app->about_view);

    // ── Zurück-Callback ─────────────────────────────────────
    view_dispatcher_set_navigation_event_callback(
        app->view_dispatcher, music_studio_back_event_callback);
    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);

    // ── GPIO-Thread starten ─────────────────────────────────
    app->gpio_thread = furi_thread_alloc();
    furi_thread_set_name(app->gpio_thread, "MusicStudioGPIO");
    furi_thread_set_stack_size(app->gpio_thread, 2048);
    furi_thread_set_context(app->gpio_thread, app);
    furi_thread_set_callback(app->gpio_thread, gpio_thread_func);
    furi_thread_start(app->gpio_thread);

    return app;
}

// ─────────────────────────────────────────────────────────────
//  Submenu-Callback (Menüauswahl)
// ─────────────────────────────────────────────────────────────

void music_studio_submenu_callback(void* context, uint32_t index) {
    MusicStudioApp* app = (MusicStudioApp*)context;
    view_dispatcher_switch_to_view(app->view_dispatcher, (AppView)index);
    app->current_view = (AppView)index;
}

// ─────────────────────────────────────────────────────────────
//  Zurück-Callback (Hardware-Zurück-Taste)
// ─────────────────────────────────────────────────────────────

bool music_studio_back_event_callback(void* context) {
    MusicStudioApp* app = (MusicStudioApp*)context;
    furi_assert(app);

    if(app->current_view != AppViewMainMenu) {
        // Drum stoppen beim Verlassen
        if(app->current_view == AppViewDrumMachine) {
            furi_mutex_acquire(app->state_mutex, FuriWaitForever);
            app->drum.is_playing = false;
            furi_timer_stop(app->beat_timer);
            furi_mutex_release(app->state_mutex);
        }
        // Note stoppen
        if(app->current_view == AppViewSynthesizer) {
            synth_stop_note(app);
        }
        view_dispatcher_switch_to_view(app->view_dispatcher, AppViewMainMenu);
        app->current_view = AppViewMainMenu;
        return true;
    }

    return false; // Lässt das System die App schließen
}

// ─────────────────────────────────────────────────────────────
//  App freigeben
// ─────────────────────────────────────────────────────────────

void music_studio_app_free(MusicStudioApp* app) {
    furi_assert(app);

    // GPIO-Thread beenden
    furi_thread_flags_set(furi_thread_get_id(app->gpio_thread), 0x1);
    furi_thread_join(app->gpio_thread);
    furi_thread_free(app->gpio_thread);

    // GPIO zurücksetzen
    gpio_teardown(&app->gpio);

    // Drum stoppen
    furi_timer_stop(app->beat_timer);
    furi_timer_free(app->beat_timer);

    // Speaker freigeben
    if(furi_hal_speaker_is_mine()) {
        furi_hal_speaker_stop();
        furi_hal_speaker_release();
    }

    // Views
    view_dispatcher_remove_view(app->view_dispatcher, AppViewMainMenu);
    view_dispatcher_remove_view(app->view_dispatcher, AppViewDrumMachine);
    view_dispatcher_remove_view(app->view_dispatcher, AppViewSynthesizer);
    view_dispatcher_remove_view(app->view_dispatcher, AppViewGpioSettings);
    view_dispatcher_remove_view(app->view_dispatcher, AppViewAbout);

    submenu_free(app->main_menu);
    view_free(app->drum_view);
    view_free(app->synth_view);
    view_free(app->gpio_view);
    view_free(app->about_view);
    view_dispatcher_free(app->view_dispatcher);

    // Mutexe
    furi_mutex_free(app->state_mutex);

    // Furi-Records schließen
    furi_record_close(RECORD_GUI);
    furi_record_close(RECORD_NOTIFICATION);

    free(app);
}

// ─────────────────────────────────────────────────────────────
//  App-Einstiegspunkt
// ─────────────────────────────────────────────────────────────

int32_t music_studio_app(void* p) {
    UNUSED(p);

    MusicStudioApp* app = music_studio_app_alloc();

    // Willkommens-Notification
    notification_message(app->notifications, &sequence_display_backlight_on);

    // Hauptmenü anzeigen
    view_dispatcher_switch_to_view(app->view_dispatcher, AppViewMainMenu);
    app->current_view = AppViewMainMenu;

    // Haupt-Event-Loop (blockiert bis App beendet)
    view_dispatcher_run(app->view_dispatcher);

    // Aufräumen
    music_studio_app_free(app);

    return 0;
}
