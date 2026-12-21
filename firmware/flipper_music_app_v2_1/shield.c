/**
 * Music Studio Shield Rev 2.3/2.4: Potis, Taster, REC-LED, 5-V-Versorgung
 *
 * Potis (ADC):  RV1 FILTER PA6 (Kanal 11), RV2 RESONANCE PA4 (Kanal 9),
 *               RV3 ATTACK PC1 (Kanal 2),  RV4 RELEASE PC0 (Kanal 1)
 *               Poti-Oberseite liegt ueber R9 (1k) bei ca. 2,36 V, weil das ADC
 *               nur bis 2,5 V misst (interne Referenz).
 * Taster:       SW1 PLAY PB3, SW2 REC PB2, SW3 SHIFT PC3 - gegen GND, Pull-up 10k
 * LED:          LED2 REC an PB14 (Header-Pin 17) ueber 470 R
 * Rev 2.4:      SW4 CHAOS an PB7 (Header-Pin 14, USART RX) ueber R10 1k gegen GND.
 *               PB7 gehoert sonst der seriellen Schnittstelle (Log, Erweiterungsmodule). Die App schaltet
 *               deshalb die Erkennung von Erweiterungsmodulen ab und belegt die USART, solange sie laeuft
 *               (wie die GPIO-App des Flipper: expansion_disable + furi_hal_serial_control_acquire).
 */
#include "music_studio.h"
#include "ms_math.h"

#include <expansion/expansion.h>
#include <stm32wbxx_ll_gpio.h>

#define TAG "MsShield"

/* Endwert: nominal 2,36 V; mit Poti-Toleranz +-20 % liegt der Anschlag bei ca. 2,2 ... 2,47 V.
 * Startwert 2150 mV, danach lernt die App das tatsaechliche Maximum je Poti (Auto-Kalibrierung). */
#define POT_FULL_MV_MIN 2150.0f
#define POT_ZERO_MV     25.0f
#define DEBOUNCE_CNT    2 /* Loslassen: 2 Abfragen (40 ms) */
#define DEBOUNCE_PRESS \
    3 /* Druecken: 3 Abfragen (60 ms) gegen kurze Stoerimpulse, z. B. Wackelkontakt */
static const char* const btn_names[3] = {"PLAY", "REC", "SHIFT"}; /* fuer das Debug-Log */

static const GpioPin* const pot_pins[4] =
    {&gpio_ext_pa6, &gpio_ext_pa4, &gpio_ext_pc1, &gpio_ext_pc0};
static const FuriHalAdcChannel pot_channels[4] =
    {FuriHalAdcChannel11, FuriHalAdcChannel9, FuriHalAdcChannel2, FuriHalAdcChannel1};
static const GpioPin* const button_pins[3] = {&gpio_ext_pb3, &gpio_ext_pb2, &gpio_ext_pc3};

struct MsShield {
    FuriHalAdcHandle* adc;
    float smooth[4];
    float full_mv[4];
    uint16_t mv[4]; /* letzte Messung, fuer das Diagnose-Log */
    uint8_t value[4];
    bool btn_state[3];
    uint8_t btn_count[3];
    bool otg_by_app;
    bool midi_uart; /* USART laeuft fuer MIDI OUT */
    Expansion* expansion;
    FuriHalSerialHandle* serial; /* NULL: USART belegt, CHAOS-Taster nicht nutzbar */
    bool chaos_state;
    uint8_t chaos_count;
    bool present; /* Shield beim Start erkannt */
};

/* Shield-Erkennung: Auf dem Shield ziehen R1-R3 (10 kOhm) die Tasterleitungen PB3/PB2/PC3 nach 3V3.
 * Mit internem Pull-down (STM32WB typ. 40 kOhm) lesen sie mit Shield HIGH (ca. 2,6 V), ohne Shield LOW.
 * Mindestens 2 von 3 HIGH: ein beim Start gedrueckter Taster verhindert die Erkennung nicht. */
static bool shield_detect(void) {
    uint8_t high = 0;
    for(size_t i = 0; i < 3; i++) {
        furi_hal_gpio_init(button_pins[i], GpioModeInput, GpioPullDown, GpioSpeedLow);
    }
    furi_delay_us(200);
    for(size_t i = 0; i < 3; i++) {
        if(furi_hal_gpio_read(button_pins[i])) high++;
    }
    return high >= 2;
}

MsShield* ms_shield_alloc(void) {
    MsShield* s = malloc(sizeof(MsShield));
    memset(s, 0, sizeof(MsShield));
    for(size_t i = 0; i < 4; i++) {
        furi_hal_gpio_init(pot_pins[i], GpioModeAnalog, GpioPullNo, GpioSpeedLow);
    }
    s->present = shield_detect();
    FURI_LOG_I(TAG, "Shield %s", s->present ? "detected" : "not detected");
    for(size_t i = 0; i < 3; i++) {
        furi_hal_gpio_init(button_pins[i], GpioModeInput, GpioPullUp, GpioSpeedLow);
    }
    furi_hal_gpio_write(&gpio_ibutton, false);
    furi_hal_gpio_init(&gpio_ibutton, GpioModeOutputPushPull, GpioPullNo, GpioSpeedLow);
    for(size_t i = 0; i < 4; i++)
        s->full_mv[i] = POT_FULL_MV_MIN;
    /* CHAOS-Taster an PB7 */
    s->expansion = furi_record_open(RECORD_EXPANSION);
    expansion_disable(s->expansion);
    s->serial = furi_hal_serial_control_acquire(FuriHalSerialIdUsart);
    if(s->serial) furi_hal_gpio_init(&gpio_usart_rx, GpioModeInput, GpioPullUp, GpioSpeedLow);
    s->adc = furi_hal_adc_acquire();
    furi_hal_adc_configure_ex(
        s->adc,
        FuriHalAdcScale2500,
        FuriHalAdcClockSync64,
        FuriHalAdcOversample16, /* 4 Potis in 0,3 ms statt 1 ms; geglaettet wird in ms_shield_poll */
        FuriHalAdcSamplingtime247_5);
    return s;
}

void ms_shield_free(MsShield* s) {
    furi_hal_adc_release(s->adc);
    for(size_t i = 0; i < 4; i++)
        furi_hal_gpio_init_simple(pot_pins[i], GpioModeAnalog);
    for(size_t i = 0; i < 3; i++)
        furi_hal_gpio_init_simple(button_pins[i], GpioModeAnalog);
    furi_hal_gpio_write(&gpio_ibutton, false);
    furi_hal_gpio_init_simple(&gpio_ibutton, GpioModeAnalog);
    if(s->otg_by_app) furi_hal_power_disable_otg();
    ms_shield_midi_uart(s, false);
    if(s->serial) {
        furi_hal_gpio_init_simple(&gpio_usart_rx, GpioModeAnalog);
        furi_hal_serial_control_release(s->serial);
    }
    expansion_enable(s->expansion);
    furi_record_close(RECORD_EXPANSION);
    free(s);
}

bool ms_shield_poll(MsShield* s, uint8_t pots[4], MsButtons* buttons) {
    for(size_t i = 0; i < 4; i++) {
        const uint16_t raw = furi_hal_adc_read(s->adc, pot_channels[i]);
        const float mv = furi_hal_adc_convert_to_voltage(s->adc, raw);
        s->mv[i] = (uint16_t)mv;
        if(mv * 0.985f > s->full_mv[i] && mv < 2500.0f) s->full_mv[i] = mv * 0.985f;
        float x = (mv - POT_ZERO_MV) / (s->full_mv[i] - POT_ZERO_MV);
        if(x < 0.0f) x = 0.0f;
        if(x > 1.0f) x = 1.0f;
        s->smooth[i] = s->smooth[i] * 0.6f + x * 127.0f * 0.4f;
        const int v = (int)(s->smooth[i] + 0.5f);
        /* Hysterese gegen Zittern, Endanschlaege immer durchlassen */
        if(ms_abs(v - (int)s->value[i]) >= 2 || v == 0 || v == 127) s->value[i] = (uint8_t)v;
        pots[i] = s->value[i];
    }
    for(size_t i = 0; i < 3; i++) {
        const bool pressed = !furi_hal_gpio_read(button_pins[i]); /* aktiv low */
        if(pressed != s->btn_state[i]) {
            if(++s->btn_count[i] >= (pressed ? DEBOUNCE_PRESS : DEBOUNCE_CNT)) {
                s->btn_state[i] = pressed;
                s->btn_count[i] = 0;
                /* Diagnose (log debug): Tasterwechsel mit Poti-Spannungen RV1..RV4, findet Kriechstroeme */
                FURI_LOG_D(
                    TAG,
                    "%s %s, pots %u %u %u %u mV",
                    btn_names[i],
                    pressed ? "down" : "up",
                    s->mv[0],
                    s->mv[1],
                    s->mv[2],
                    s->mv[3]);
            }
        } else {
            if(s->btn_count[i] &&
               !s->btn_state[i]) /* kurzer Stoerimpuls verworfen: im Log melden (Diagnose) */
                FURI_LOG_D(
                    TAG,
                    "%s glitch %u x 20 ms ignored, pots %u %u %u %u mV",
                    btn_names[i],
                    s->btn_count[i],
                    s->mv[0],
                    s->mv[1],
                    s->mv[2],
                    s->mv[3]);
            s->btn_count[i] = 0;
        }
    }
    buttons->play = s->btn_state[0];
    buttons->rec = s->btn_state[1];
    buttons->shift = s->btn_state[2];
    if(s->serial) {
        const bool pressed = !furi_hal_gpio_read(&gpio_usart_rx);
        if(pressed != s->chaos_state) {
            if(++s->chaos_count >= DEBOUNCE_CNT) {
                s->chaos_state = pressed;
                s->chaos_count = 0;
            }
        } else {
            s->chaos_count = 0;
        }
    }
    buttons->chaos = s->chaos_state;
    return true;
}

bool ms_shield_has_chaos_button(MsShield* s) {
    return s->serial != NULL;
}

bool ms_shield_present(MsShield* s) {
    return s->present;
}

void ms_shield_set_rec_led(MsShield* s, bool on) {
    UNUSED(s);
    furi_hal_gpio_write(&gpio_ibutton, on);
}

bool ms_shield_disable_5v(MsShield* s) {
    if(s->otg_by_app) {
        furi_hal_power_disable_otg();
        s->otg_by_app = false;
    }
    return furi_hal_power_is_otg_enabled();
}

bool ms_shield_enable_5v(MsShield* s) {
    if(!furi_hal_power_is_otg_enabled()) {
        if(furi_hal_power_enable_otg()) s->otg_by_app = true;
    }
    return furi_hal_power_is_otg_enabled();
}

bool ms_shield_midi_uart(MsShield* s, bool on) {
    if(!s->serial) return false;
    if(on == s->midi_uart) return true;
    if(on) {
        furi_hal_serial_init(s->serial, 31250);
        /* nur Senden: PB7 wieder als CHAOS-Taster */
        furi_hal_serial_disable_direction(s->serial, FuriHalSerialDirectionRx);
        furi_hal_gpio_init(&gpio_usart_rx, GpioModeInput, GpioPullUp, GpioSpeedLow);
        /* PB6 als Open-Drain wie ein Open-Collector-Treiber (CA-033): Kurzschluss im Kabel nach GND schadet nicht */
        LL_GPIO_SetPinOutputType(GPIOB, LL_GPIO_PIN_6, LL_GPIO_OUTPUT_OPENDRAIN);
        LL_GPIO_SetPinPull(GPIOB, LL_GPIO_PIN_6, LL_GPIO_PULL_NO);
    } else {
        furi_hal_serial_deinit(s->serial);
        furi_hal_gpio_init(&gpio_usart_rx, GpioModeInput, GpioPullUp, GpioSpeedLow);
        furi_hal_gpio_init_simple(&gpio_usart_tx, GpioModeAnalog);
    }
    s->midi_uart = on;
    return true;
}
