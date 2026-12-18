/**
 * Music Studio Shield Rev 2.3: Potis, Taster, REC-LED, 5-V-Versorgung
 *
 * Potis (ADC):  RV1 FILTER PA6 (Kanal 11), RV2 RESONANCE PA4 (Kanal 9),
 *               RV3 ATTACK PC1 (Kanal 2),  RV4 RELEASE PC0 (Kanal 1)
 *               Poti-Oberseite liegt ueber R9 (1k) bei ca. 2,36 V, weil das ADC
 *               nur bis 2,5 V misst (interne Referenz).
 * Taster:       SW1 PLAY PB3, SW2 REC PB2, SW3 SHIFT PC3 - gegen GND, Pull-up 10k
 * LED:          LED2 REC an PB14 (Header-Pin 17) ueber 470 R
 */
#include "music_studio.h"
#include "ms_math.h"

/* Endwert: nominal 2,36 V; mit Poti-Toleranz +-20 % liegt der Anschlag bei ca. 2,2 ... 2,47 V.
 * Startwert 2150 mV, danach lernt die App das tatsaechliche Maximum je Poti (Auto-Kalibrierung). */
#define POT_FULL_MV_MIN 2150.0f
#define POT_ZERO_MV  25.0f
#define DEBOUNCE_CNT 2

static const GpioPin* const pot_pins[4] = {&gpio_ext_pa6, &gpio_ext_pa4, &gpio_ext_pc1, &gpio_ext_pc0};
static const FuriHalAdcChannel pot_channels[4] = {
    FuriHalAdcChannel11,
    FuriHalAdcChannel9,
    FuriHalAdcChannel2,
    FuriHalAdcChannel1};
static const GpioPin* const button_pins[3] = {&gpio_ext_pb3, &gpio_ext_pb2, &gpio_ext_pc3};

struct MsShield {
    FuriHalAdcHandle* adc;
    float smooth[4];
    float full_mv[4];
    uint8_t value[4];
    bool btn_state[3];
    uint8_t btn_count[3];
    bool otg_by_app;
};

MsShield* ms_shield_alloc(void) {
    MsShield* s = malloc(sizeof(MsShield));
    memset(s, 0, sizeof(MsShield));
    for(size_t i = 0; i < 4; i++) {
        furi_hal_gpio_init(pot_pins[i], GpioModeAnalog, GpioPullNo, GpioSpeedLow);
    }
    for(size_t i = 0; i < 3; i++) {
        furi_hal_gpio_init(button_pins[i], GpioModeInput, GpioPullUp, GpioSpeedLow);
    }
    furi_hal_gpio_write(&gpio_ibutton, false);
    furi_hal_gpio_init(&gpio_ibutton, GpioModeOutputPushPull, GpioPullNo, GpioSpeedLow);
    for(size_t i = 0; i < 4; i++) s->full_mv[i] = POT_FULL_MV_MIN;
    s->adc = furi_hal_adc_acquire();
    furi_hal_adc_configure_ex(
        s->adc,
        FuriHalAdcScale2500,
        FuriHalAdcClockSync64,
        FuriHalAdcOversample64,
        FuriHalAdcSamplingtime247_5);
    return s;
}

void ms_shield_free(MsShield* s) {
    furi_hal_adc_release(s->adc);
    for(size_t i = 0; i < 4; i++) furi_hal_gpio_init_simple(pot_pins[i], GpioModeAnalog);
    for(size_t i = 0; i < 3; i++) furi_hal_gpio_init_simple(button_pins[i], GpioModeAnalog);
    furi_hal_gpio_write(&gpio_ibutton, false);
    furi_hal_gpio_init_simple(&gpio_ibutton, GpioModeAnalog);
    if(s->otg_by_app) furi_hal_power_disable_otg();
    free(s);
}

bool ms_shield_poll(MsShield* s, uint8_t pots[4], MsButtons* buttons) {
    for(size_t i = 0; i < 4; i++) {
        const uint16_t raw = furi_hal_adc_read(s->adc, pot_channels[i]);
        const float mv = furi_hal_adc_convert_to_voltage(s->adc, raw);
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
            if(++s->btn_count[i] >= DEBOUNCE_CNT) {
                s->btn_state[i] = pressed;
                s->btn_count[i] = 0;
            }
        } else {
            s->btn_count[i] = 0;
        }
    }
    buttons->play = s->btn_state[0];
    buttons->rec = s->btn_state[1];
    buttons->shift = s->btn_state[2];
    return true;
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
