/**
 * Chaos-Modus: Sub-GHz-Empfang als Klangquelle (App 2.1)
 *
 * Nutzt den internen CC1101 ueber die fuer Apps freigegebene subghz_devices-API
 * (gleiche Reihenfolge wie die offizielle Sub-GHz-App, applications/main/subghz/helpers/subghz_txrx.c).
 * Modulation: OOK 650 kHz asynchron, Frequenz 433,92 MHz. Der Empfaenger liefert ueber einen
 * Timer-Interrupt Pegel und Dauer jeder Flanke; der Pegel wird direkt in den Audio-Interrupt gemischt
 * (Scanner-Rauschen, Funksignale werden als Pulse hoerbar). Es wird NIE gesendet.
 *
 * Ausserdem: Infrarot-Empfaenger als Klangquelle (Pin lesen im Audio-Interrupt).
 */
#include "music_studio.h"

#include <furi_hal_infrared.h>

#include <lib/subghz/devices/devices.h>
#include <lib/subghz/devices/cc1101_configs.h>
#include <lib/subghz/devices/cc1101_int/cc1101_int_interconnect.h>

#define TAG        "MsChaos"
#define CHAOS_FREQ 433920000u

struct MsChaos {
    MsParams* p;
    const SubGhzDevice* radio;
    bool running;
    bool ir_on;
};

static void rf_capture_callback(bool level, uint32_t duration, void* context) {
    MsParams* p = context;
    p->rf_level = level;
    p->rf_edges++;
    /* Pulsdauer fuer den Fingerabdruck ablegen (voll: verwerfen) */
    const uint32_t w = p->rf.w;
    if(w - p->rf.r < MS_RF_RING) {
        p->rf.buf[w & (MS_RF_RING - 1u)] = (level ? 0x80000000u : 0u) | (duration & 0x7FFFFFFFu);
        p->rf.w = w + 1u;
    }
}

MsChaos* ms_chaos_alloc(MsParams* params) {
    MsChaos* c = malloc(sizeof(MsChaos));
    memset(c, 0, sizeof(MsChaos));
    c->p = params;
    subghz_devices_init();
    c->radio = subghz_devices_get_by_name(SUBGHZ_DEVICE_CC1101_INT_NAME);
    return c;
}

static void radio_stop(MsChaos* c) {
    if(!c->running) return;
    subghz_devices_stop_async_rx(c->radio);
    subghz_devices_idle(c->radio);
    subghz_devices_sleep(c->radio);
    c->p->rf_level = false;
    c->running = false;
}

static bool radio_start(MsChaos* c) {
    if(c->running) return true;
    if(!c->radio) return false;
    if(!subghz_devices_is_frequency_valid(c->radio, CHAOS_FREQ)) {
        FURI_LOG_W(TAG, "433.92 MHz not supported by the radio");
        return false;
    }
    subghz_devices_reset(c->radio);
    subghz_devices_idle(c->radio);
    subghz_devices_load_preset(
        c->radio,
        FuriHalSubGhzPresetCustom,
        (uint8_t*)subghz_device_cc1101_preset_ook_650khz_async_regs);
    subghz_devices_idle(c->radio);
    subghz_devices_set_frequency(c->radio, CHAOS_FREQ);
    subghz_devices_flush_rx(c->radio);
    subghz_devices_start_async_rx(c->radio, rf_capture_callback, c->p);
    c->running = true;
    return true;
}

bool ms_chaos_update_radio(MsChaos* c) {
    const bool want = c->p->chaos_on && c->p->chaos_rf;
    if(want) return radio_start(c);
    radio_stop(c);
    return true;
}

bool ms_chaos_radio_running(MsChaos* c) {
    return c->running;
}

/* Infrarot: der Empfaenger (TSOP, PA0) liefert das demodulierte Signal, aktiv low.
 * Die App liest den Pin nur als Eingang (kein Timer, keine IR-HAL), damit TIM2 frei fuer den Funk bleibt. */
bool ms_chaos_update_ir(MsChaos* c) {
    const bool want = c->p->chaos_on && c->p->chaos_ir;
    if(want && !c->ir_on) {
        if(furi_hal_infrared_is_busy()) return false;
        furi_hal_gpio_init(&gpio_infrared_rx, GpioModeInput, GpioPullNo, GpioSpeedLow);
        c->ir_on = true;
        c->p->ir_ready = true;
    } else if(!want && c->ir_on) {
        c->p->ir_ready = false;
        furi_hal_gpio_init_simple(&gpio_infrared_rx, GpioModeAnalog);
        c->ir_on = false;
    }
    return true;
}

void ms_chaos_free(MsChaos* c) {
    radio_stop(c);
    if(c->ir_on) {
        c->p->ir_ready = false;
        furi_hal_gpio_init_simple(&gpio_infrared_rx, GpioModeAnalog);
    }
    subghz_devices_deinit();
    free(c);
}
