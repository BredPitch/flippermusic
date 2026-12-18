/* Music Studio App 2.1 im Browser: die vier App-Dateien werden unveraendert eingebunden,
 * nur die Flipper-API (emu_shim.h) ist nachgebildet. Der Browser taktet Audio-Interrupt,
 * Render-Thread und Hauptschleife. */
#include "emu_shim.h"


#include "audio_engine.c"
#undef TAG
#include "shield.c"
#include "chaos.c"
#undef TAG
#include "main.c"

#define EXPORT(n) __attribute__((export_name(n)))
IMPORT("pin_write") void js_pin_write(int id, int level);
IMPORT("notify") void js_notify(int kind);

/* ------------------------------------------------------------------ libc */
extern unsigned char __heap_base;
static unsigned char* heap_ptr = &__heap_base;
void* malloc(size_t n) {
    n = (n + 15u) & ~(size_t)15u;
    unsigned char* p = heap_ptr;
    heap_ptr += n;
    size_t need = (size_t)heap_ptr;
    size_t have = __builtin_wasm_memory_size(0) * 65536u;
    if(need > have) __builtin_wasm_memory_grow(0, (need - have + 65535u) / 65536u);
    return p;
}
void free(void* p) { (void)p; }
void* memset(void* d, int c, size_t n) { unsigned char* p = d; while(n--) *p++ = (unsigned char)c; return d; }
void* memcpy(void* d, const void* s, size_t n) { unsigned char* a = d; const unsigned char* b = s; while(n--) *a++ = *b++; return d; }
size_t strlen(const char* s) { size_t n = 0; while(s[n]) n++; return n; }
size_t strlcpy(char* d, const char* s, size_t n) {
    size_t l = strlen(s);
    if(n) { size_t c = l < n - 1 ? l : n - 1; memcpy(d, s, c); d[c] = 0; }
    return l;
}
static void put(char* b, size_t n, size_t* i, char c) { if(*i + 1 < n) b[*i] = c; (*i)++; }
int snprintf(char* buf, size_t n, const char* f, ...) {
    __builtin_va_list ap; __builtin_va_start(ap, f);
    size_t i = 0;
    for(; *f; f++) {
        if(*f != '%') { put(buf, n, &i, *f); continue; }
        f++;
        if(*f == 's') { const char* s = __builtin_va_arg(ap, const char*); while(*s) put(buf, n, &i, *s++); }
        else if(*f == 'd' || *f == 'u') {
            long long v = (*f == 'd') ? (long long)__builtin_va_arg(ap, int) : (long long)__builtin_va_arg(ap, unsigned);
            char t[24]; int k = 0;
            if(v < 0) { put(buf, n, &i, '-'); v = -v; }
            do { t[k++] = (char)('0' + v % 10); v /= 10; } while(v);
            while(k) put(buf, n, &i, t[--k]);
        } else if(*f == '%') put(buf, n, &i, '%');
    }
    if(n) buf[i < n ? i : n - 1] = 0;
    __builtin_va_end(ap);
    return (int)i;
}
/* powf fuer x > 0: 2^(y*log2 x) */
static float log2_pos(float x) {
    union { float f; uint32_t u; } v = {x};
    int e = (int)((v.u >> 23) & 255u) - 127;
    v.u = (v.u & 0x007FFFFFu) | 0x3F800000u; /* m in [1,2) */
    float m = v.f, t = (m - 1.0f) / (m + 1.0f), t2 = t * t;
    float ln = 2.0f * t * (1.0f + t2 * (1.0f / 3 + t2 * (1.0f / 5 + t2 * (1.0f / 7 + t2 / 9))));
    return (float)e + ln * 1.44269504f;
}
static float exp2_f(float y) {
    if(y < -126.0f) return 0.0f;
    if(y > 127.0f) y = 127.0f;
    int i = (int)y; if((float)i > y) i--;
    float f = (y - (float)i) * 0.69314718f, r = 1.0f, term = 1.0f;
    for(int k = 1; k < 9; k++) { term *= f / (float)k; r += term; }
    union { float f; uint32_t u; } v; v.u = (uint32_t)(i + 127) << 23;
    return r * v.f;
}
float powf(float x, float y) {
    if(y == 0.0f) return 1.0f;
    if(x <= 0.0f) return 0.0f;
    return exp2_f(y * log2_pos(x));
}

/* ------------------------------------------------------------------ furi-Nachbildung */
uint32_t emu_tick_ms;
uint8_t emu_pin_level[PIN_COUNT];
bool emu_otg;
TIM_TypeDef emu_tim1, emu_tim16;
uint32_t emu_pwm_compare = 128;
void* emu_rf_cb; void* emu_rf_ctx; bool emu_rf_on;
const uint8_t subghz_device_cc1101_preset_ook_650khz_async_regs[2] = {0, 0};
const GpioPin gpio_ext_pa4 = {PIN_PA4}, gpio_ext_pa6 = {PIN_PA6}, gpio_ext_pb2 = {PIN_PB2}, gpio_ext_pb3 = {PIN_PB3},
    gpio_ext_pc0 = {PIN_PC0}, gpio_ext_pc1 = {PIN_PC1}, gpio_ext_pc3 = {PIN_PC3}, gpio_ibutton = {PIN_PB14},
    gpio_infrared_rx = {PIN_IR}, gpio_usart_rx = {PIN_PB7};
void emu_gpio_write(int id, bool level) { emu_pin_level[id] = level; js_pin_write(id, level); }

static uint32_t rng = 0x2545F491u;
static uint32_t xr(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
uint32_t furi_hal_random_get(void) { return xr(); }

/* Potis: Spannung am Schleifer 0 ... 2,36 V (Rev 2.3/2.4: R9 1k vor der Poti-Oberseite) */
static float pot_pos[4];
uint16_t furi_hal_adc_read(FuriHalAdcHandle* h, FuriHalAdcChannel ch) {
    (void)h;
    int i = ch == FuriHalAdcChannel11 ? 0 : ch == FuriHalAdcChannel9 ? 1 : ch == FuriHalAdcChannel2 ? 2 : 3;
    float mv = pot_pos[i] * 2360.0f + (float)(int)(xr() % 7u) - 3.0f; /* etwas Rauschen wie beim echten ADC */
    if(mv < 0) mv = 0;
    return (uint16_t)(mv * 4095.0f / 2500.0f);
}

typedef struct { uint32_t size, cap, r, w; uint8_t* buf; } Q;
struct FuriMessageQueue { Q q; };
FuriMessageQueue* furi_message_queue_alloc(uint32_t cnt, uint32_t size) {
    FuriMessageQueue* m = malloc(sizeof(FuriMessageQueue));
    m->q.size = size; m->q.cap = cnt; m->q.r = m->q.w = 0; m->q.buf = malloc(cnt * size);
    return m;
}
void furi_message_queue_free(FuriMessageQueue* m) { (void)m; }
FuriStatus furi_message_queue_put(FuriMessageQueue* m, const void* msg, uint32_t t) {
    (void)t;
    if(m->q.w - m->q.r >= m->q.cap) return FuriStatusError;
    memcpy(m->q.buf + (m->q.w % m->q.cap) * m->q.size, msg, m->q.size); m->q.w++;
    return FuriStatusOk;
}
FuriStatus furi_message_queue_get(FuriMessageQueue* m, void* msg, uint32_t t) {
    (void)t;
    if(m->q.r == m->q.w) return FuriStatusError;
    memcpy(msg, m->q.buf + (m->q.r % m->q.cap) * m->q.size, m->q.size); m->q.r++;
    return FuriStatusOk;
}

/* Notification: Sequenzen erkennen und an die Seite melden */
const NotificationMessage message_red_255 = {1}, message_green_255 = {2}, message_blue_255 = {3},
    message_do_not_reset = {0}, message_vibro_on = {10};
static const NotificationMessage msg_rgb_off = {20}, msg_vibro_off = {11};
const NotificationSequence sequence_reset_vibro = {&msg_vibro_off, NULL};
const NotificationSequence sequence_set_vibro_on = {&message_vibro_on, &message_do_not_reset, NULL};
const NotificationSequence sequence_reset_rgb = {&msg_rgb_off, NULL};
const NotificationSequence sequence_set_only_red_255 = {&msg_rgb_off, &message_red_255, &message_do_not_reset, NULL};
const NotificationSequence sequence_set_only_green_255 = {&msg_rgb_off, &message_green_255, &message_do_not_reset, NULL};
const NotificationSequence sequence_set_only_blue_255 = {&msg_rgb_off, &message_blue_255, &message_do_not_reset, NULL};
void notification_message(NotificationApp* a, const NotificationSequence* seq) {
    (void)a;
    for(const NotificationMessage* const* m = *seq; *m; m++)
        if((*m)->kind) js_notify((*m)->kind);
}

/* ------------------------------------------------------------------ App-Instanz */
static App* app;
static uint32_t last_poll;

EXPORT("emu_init") void emu_init(uint32_t seed) {
    rng = seed | 1u;
    for(int i = 0; i < PIN_COUNT; i++) emu_pin_level[i] = 1; /* Taster offen (Pull-up), IR-Empfaenger in Ruhe HIGH */
    pot_pos[0] = 100.0f / 127.0f; pot_pos[1] = 20.0f / 127.0f; pot_pos[2] = 10.0f / 127.0f; pot_pos[3] = 40.0f / 127.0f;
    /* gleiche Initialisierung wie music_studio_app() in main.c, ohne GUI-Schleife */
    app = malloc(sizeof(App));
    memset(app, 0, sizeof(App));
    app->params = (MsParams){
        .filter = 100, .resonance = 20, .attack = 10, .release = 40, .decay = 40, .sustain = 90, .volume = 100,
        .wave = MsWaveSaw, .bpm = 120, .chaos_ir = true, .chaos_rf = true, .chaos_random = true,
        .chaos_vibro = true, .chaos_led = true, .chaos_depth = 64};
    pattern_demo(&app->pattern);
    app->fx_last_step = -1;
    app->note = 60;
    app->running = true;
    app->output = MsOutputShield;
    app->pots_on = true;
    app->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    app->input_queue = furi_message_queue_alloc(16, sizeof(InputEvent));
    app->shield = ms_shield_alloc();
    app->engine = ms_engine_alloc(&app->params, &app->pattern);
    app->chaos = ms_chaos_alloc(&app->params);
    app->notif = furi_record_open(RECORD_NOTIFICATION);
    apply_output(app);
}

EXPORT("emu_input") void emu_input(int key, int type) {
    InputEvent ev = {.sequence = 0, .key = (InputKey)key, .type = (InputType)type};
    handle_input(app, &ev);
}
EXPORT("emu_running") int emu_running(void) { return app->running; }
EXPORT("emu_set_pot") void emu_set_pot(int i, float v) { pot_pos[i & 3] = v; }
/* Shield-Taster: 0 PLAY (PB3), 1 REC (PB2), 2 SHIFT (PC3), 3 CHAOS (PB7) - aktiv low */
EXPORT("emu_set_button") void emu_set_button(int i, int pressed) {
    static const int pins[4] = {PIN_PB3, PIN_PB2, PIN_PC3, PIN_PB7};
    emu_pin_level[pins[i & 3]] = pressed ? 0 : 1;
}

/* Hauptschleife der App: alle 20 ms Shield abfragen, Effekte im Takt */
EXPORT("emu_advance_ms") void emu_advance_ms(uint32_t ms) {
    for(uint32_t k = 0; k < ms; k++) {
        emu_tick_ms++;
        if(emu_tick_ms - last_poll >= 20u) { last_poll = emu_tick_ms; poll_shield(app); }
        if(emu_tick_ms % 10u == 0) fx_tick(app);
    }
}
EXPORT("emu_draw") void emu_draw(void) { draw_callback((Canvas*)1, app); }

/* ------------------------------------------------------------------ Chaos-Quellen */
static int ir_hold; static uint32_t ir_t; /* Fernbedienung gehalten: NEC-Rahmen + Wiederholcode */
static float rf_noise = 2000.0f; /* Flanken pro Sekunde im Grundrauschen */
static int rf_tx; static uint32_t rf_t; /* Funkklingel sendet */
static bool rf_level_sim;
EXPORT("emu_ir_hold") void emu_ir_hold(int on) { if(on && !ir_hold) ir_t = 0; ir_hold = on; }
EXPORT("emu_rf_noise") void emu_rf_noise(float edges_per_s) { rf_noise = edges_per_s; }
EXPORT("emu_rf_tx") void emu_rf_tx(int on) { if(on && !rf_tx) rf_t = 0; rf_tx = on; }

static bool nec_level(uint32_t t_us) { /* true = Traeger an (Empfaenger LOW) */
    if(t_us < 108000u) { /* erster Rahmen: 9 ms an, 4,5 ms aus, 32 Bit, Stoppbit */
        if(t_us < 9000u) return true;
        if(t_us < 13500u) return false;
        uint32_t t = t_us - 13500u; static const uint32_t code = 0x20DF10EFu;
        for(int b = 0; b < 33; b++) {
            uint32_t bitlen = (b == 32) ? 560u : (((code >> b) & 1u) ? 2250u : 1120u);
            if(t < bitlen) return t < 560u;
            t -= bitlen;
        }
        return false;
    }
    uint32_t t = (t_us - 108000u) % 108000u; /* Wiederholcode alle 108 ms */
    if(t < 9000u) return true;
    if(t < 11250u) return false;
    return t < 11810u;
}
static bool tx_level(uint32_t t_us) { /* OOK-Funkklingel: 24 Bit, 400/1200 us, Pause 12 ms */
    static const uint32_t code = 0xA5C3E1u;
    uint32_t frame = 24u * 1600u + 12000u, t = t_us % frame;
    if(t >= 24u * 1600u) return false;
    uint32_t b = t / 1600u, p = t % 1600u;
    return ((code >> (23u - b)) & 1u) ? (p < 1200u) : (p < 400u);
}

/* ------------------------------------------------------------------ Audio */
static uint8_t out_buf[4096];
static uint32_t rf_us_since_edge;
EXPORT("emu_render") uint8_t* emu_render(int n) {
    MsEngine* e = app->engine;
    const uint32_t us_per_sample = 64u; /* 15.625 Hz */
    for(int i = 0; i < n && i < 4096; i++) {
        /* Render-Thread: Puffer fuellen, sobald ein Block Platz hat (wie render_thread) */
        if(e->output_on && MS_RB_SIZE - (e->rb_w - e->rb_r) >= MS_BLOCK) {
            uint8_t block[MS_BLOCK];
            handle_events(e);
            render_block(e, block, MS_BLOCK);
            for(size_t k = 0; k < MS_BLOCK; k++) e->rb[(e->rb_w + k) & RB_MASK] = block[k];
            e->rb_w += MS_BLOCK;
        }
        /* IR-Empfaenger (aktiv low) */
        if(ir_hold) { emu_pin_level[PIN_IR] = nec_level(ir_t) ? 0 : 1; ir_t += us_per_sample; }
        else emu_pin_level[PIN_IR] = 1;
        /* Funkempfang: Rauschen oder Sender -> Flanken an den Capture-Callback von chaos.c */
        if(emu_rf_on && emu_rf_cb) {
            bool lv;
            if(rf_tx) { lv = tx_level(rf_t); rf_t += us_per_sample; }
            else { float p = rf_noise * 64e-6f; lv = ((float)(xr() % 100000u) < p * 100000.0f) ? !rf_level_sim : rf_level_sim; }
            rf_us_since_edge += us_per_sample;
            if(lv != rf_level_sim) {
                rf_level_sim = lv;
                ((void (*)(bool, uint32_t, void*))emu_rf_cb)(lv, rf_us_since_edge, emu_rf_ctx);
                rf_us_since_edge = 0;
            }
        }
        /* Audio-Interrupt der App (audio_engine.c) */
        if(e->output_on) audio_isr(e); else emu_pwm_compare = 128;
        out_buf[i] = (uint8_t)emu_pwm_compare;
    }
    return out_buf;
}
EXPORT("emu_underruns") uint32_t emu_underruns(void) { return app->engine->underruns; }
EXPORT("emu_output") int emu_output(void) { return app->output; }
EXPORT("emu_chaos_on") int emu_chaos_on(void) { return app->params.chaos_on; }
EXPORT("emu_page") int emu_page(void) { return app->page; }
EXPORT("emu_playing") int emu_playing(void) { return ms_engine_is_playing(app->engine); }
