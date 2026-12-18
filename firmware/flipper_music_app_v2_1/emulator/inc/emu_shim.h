/* Emulator-Shim: bildet die von der App genutzte Flipper-API fuer WebAssembly nach.
 * Die App-Quellen (main.c, audio_engine.c, shield.c, chaos.c) werden UNVERAENDERT eingebunden. */
#pragma once
typedef unsigned char uint8_t; typedef signed char int8_t; typedef unsigned short uint16_t; typedef short int16_t;
typedef unsigned int uint32_t; typedef int int32_t; typedef unsigned long long uint64_t; typedef long long int64_t;
typedef unsigned long size_t; typedef long ssize_t;
#define bool _Bool
#define true 1
#define false 0
#define NULL ((void*)0)
#define IMPORT(n) __attribute__((import_module("env"), import_name(n)))

/* ---------------- libc-Ersatz */
void* memset(void* d, int c, size_t n); void* memcpy(void* d, const void* s, size_t n);
void* malloc(size_t n); void free(void* p); size_t strlen(const char* s);
size_t strlcpy(char* d, const char* s, size_t n);
int snprintf(char* buf, size_t n, const char* fmt, ...);
float powf(float x, float y);

/* ---------------- furi */
#define UNUSED(x) (void)(x)
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, upper, lower) (MIN(upper, MAX(x, lower)))
#define FURI_LOG_E(tag, ...) ((void)0)
#define FURI_LOG_W(tag, ...) ((void)0)
#define FURI_LOG_I(tag, ...) ((void)0)
#define FURI_LOG_D(tag, ...) ((void)0)
static inline void furi_delay_us(uint32_t us) { (void)us; }
#define furi_check(x) ((void)0)
#define furi_assert(x) ((void)0)
#define __DMB() ((void)0)
#define FuriWaitForever 0xFFFFFFFFu
typedef enum { FuriStatusOk = 0, FuriStatusError = -1 } FuriStatus;
typedef struct FuriMessageQueue FuriMessageQueue;
typedef struct FuriThread FuriThread; typedef struct FuriMutex FuriMutex;
typedef int32_t (*FuriThreadCallback)(void*);
typedef enum { FuriThreadPriorityHigh = 1 } FuriThreadPriority;
typedef enum { FuriMutexTypeNormal = 0 } FuriMutexType;
FuriMessageQueue* furi_message_queue_alloc(uint32_t cnt, uint32_t size);
void furi_message_queue_free(FuriMessageQueue* q);
FuriStatus furi_message_queue_put(FuriMessageQueue* q, const void* m, uint32_t t);
FuriStatus furi_message_queue_get(FuriMessageQueue* q, void* m, uint32_t t);
static inline FuriThread* furi_thread_alloc_ex(const char* n, uint32_t s, FuriThreadCallback c, void* x) { (void)n;(void)s;(void)c;(void)x; return (FuriThread*)1; }
static inline void furi_thread_set_priority(FuriThread* t, FuriThreadPriority p) { (void)t;(void)p; }
static inline void furi_thread_start(FuriThread* t) { (void)t; } /* Render-Thread wird vom Emulator getaktet */
static inline void furi_thread_join(FuriThread* t) { (void)t; }
static inline void furi_thread_free(FuriThread* t) { (void)t; }
static inline FuriMutex* furi_mutex_alloc(FuriMutexType t) { (void)t; return (FuriMutex*)1; }
static inline FuriStatus furi_mutex_acquire(FuriMutex* m, uint32_t t) { (void)m;(void)t; return FuriStatusOk; }
static inline void furi_mutex_release(FuriMutex* m) { (void)m; }
static inline void furi_mutex_free(FuriMutex* m) { (void)m; }
extern uint32_t emu_tick_ms;
static inline uint32_t furi_get_tick(void) { return emu_tick_ms; }
static inline uint32_t furi_ms_to_ticks(uint32_t ms) { return ms; }
static inline void furi_delay_tick(uint32_t t) { (void)t; }
static inline void* furi_record_open(const char* n) { (void)n; return (void*)1; }
static inline void furi_record_close(const char* n) { (void)n; }
#define RECORD_GUI "gui"
#define RECORD_NOTIFICATION "notification"
#define RECORD_EXPANSION "expansion"

/* ---------------- GPIO */
typedef struct { int id; } GpioPin;
enum { PIN_PA4, PIN_PA6, PIN_PA7, PIN_PB2, PIN_PB3, PIN_PB6, PIN_PB7, PIN_PC0, PIN_PC1, PIN_PC3, PIN_PB14, PIN_IR, PIN_COUNT };
extern const GpioPin gpio_ext_pa4, gpio_ext_pa6, gpio_ext_pb2, gpio_ext_pb3, gpio_ext_pc0, gpio_ext_pc1, gpio_ext_pc3,
    gpio_ibutton, gpio_infrared_rx, gpio_usart_rx;
typedef enum { GpioModeInput, GpioModeOutputPushPull, GpioModeAnalog, GpioModeAltFunctionPushPull } GpioMode;
typedef enum { GpioPullNo, GpioPullUp, GpioPullDown } GpioPull;
typedef enum { GpioSpeedLow, GpioSpeedVeryHigh } GpioSpeed;
extern uint8_t emu_pin_level[PIN_COUNT];
static inline void furi_hal_gpio_init(const GpioPin* g, GpioMode m, GpioPull p, GpioSpeed s) { (void)g;(void)m;(void)p;(void)s; }
static inline void furi_hal_gpio_init_simple(const GpioPin* g, GpioMode m) { (void)g;(void)m; }
static inline bool furi_hal_gpio_read(const GpioPin* g) { return emu_pin_level[g->id] != 0; }
void emu_gpio_write(int id, bool level);
static inline void furi_hal_gpio_write(const GpioPin* g, bool v) { emu_gpio_write(g->id, v); }

/* ---------------- ADC */
typedef struct FuriHalAdcHandle FuriHalAdcHandle;
typedef enum { FuriHalAdcChannel1 = 1, FuriHalAdcChannel2 = 2, FuriHalAdcChannel4 = 4, FuriHalAdcChannel9 = 9, FuriHalAdcChannel11 = 11 } FuriHalAdcChannel;
typedef enum { FuriHalAdcScale2500 } FuriHalAdcScale; typedef enum { FuriHalAdcClockSync64 } FuriHalAdcClock;
typedef enum { FuriHalAdcOversample64 } FuriHalAdcOversample; typedef enum { FuriHalAdcSamplingtime247_5 } FuriHalAdcSamplingTime;
static inline FuriHalAdcHandle* furi_hal_adc_acquire(void) { return (FuriHalAdcHandle*)1; }
static inline void furi_hal_adc_release(FuriHalAdcHandle* h) { (void)h; }
static inline void furi_hal_adc_configure_ex(FuriHalAdcHandle* h, FuriHalAdcScale s, FuriHalAdcClock c, FuriHalAdcOversample o, FuriHalAdcSamplingTime t) { (void)h;(void)s;(void)c;(void)o;(void)t; }
uint16_t furi_hal_adc_read(FuriHalAdcHandle* h, FuriHalAdcChannel ch);
static inline float furi_hal_adc_convert_to_voltage(FuriHalAdcHandle* h, uint16_t raw) { (void)h; return (float)raw * 2500.0f / 4095.0f; }

/* ---------------- Power, PWM, Lautsprecher, Interrupt, Zufall */
extern bool emu_otg;
static inline bool furi_hal_power_is_otg_enabled(void) { return emu_otg; }
static inline bool furi_hal_power_enable_otg(void) { emu_otg = true; return true; }
static inline void furi_hal_power_disable_otg(void) { emu_otg = false; }
static inline void furi_hal_power_insomnia_enter(void) {}
static inline void furi_hal_power_insomnia_exit(void) {}
typedef enum { FuriHalPwmOutputIdTim1PA7 } FuriHalPwmOutputId;
static inline void furi_hal_pwm_start(FuriHalPwmOutputId id, uint32_t f, uint8_t d) { (void)id;(void)f;(void)d; }
static inline void furi_hal_pwm_stop(FuriHalPwmOutputId id) { (void)id; }
static inline bool furi_hal_speaker_acquire(uint32_t t) { (void)t; return true; }
static inline void furi_hal_speaker_release(void) {}
static inline void furi_hal_speaker_start(float f, float v) { (void)f;(void)v; }
static inline void furi_hal_speaker_stop(void) {}
typedef enum { FuriHalInterruptIdTim1UpTim16 } FuriHalInterruptId;
static inline void furi_hal_interrupt_set_isr(FuriHalInterruptId id, void (*isr)(void*), void* ctx) { (void)id;(void)isr;(void)ctx; }
uint32_t furi_hal_random_get(void);
static inline bool furi_hal_infrared_is_busy(void) { return false; }

/* ---------------- Timer (nur fuer den Audio-Interrupt) */
typedef struct { int dummy; } TIM_TypeDef;
extern TIM_TypeDef emu_tim1, emu_tim16;
#define TIM1 (&emu_tim1)
#define TIM16 (&emu_tim16)
#define LL_TIM_CHANNEL_CH1 1
extern uint32_t emu_pwm_compare;
#define LL_TIM_IsActiveFlag_UPDATE(t) 1
#define LL_TIM_ClearFlag_UPDATE(t) ((void)0)
#define LL_TIM_OC_SetCompareCH1(t, v) (emu_pwm_compare = (v))
#define LL_TIM_SetRepetitionCounter(t, v) ((void)0)
#define LL_TIM_GenerateEvent_UPDATE(t) ((void)0)
#define LL_TIM_EnableIT_UPDATE(t) ((void)0)
#define LL_TIM_DisableIT_UPDATE(t) ((void)0)
#define LL_TIM_DisableCounter(t) ((void)0)
#define LL_TIM_EnableCounter(t) ((void)0)
#define LL_TIM_SetPrescaler(t, v) ((void)0)
#define LL_TIM_SetAutoReload(t, v) ((void)0)
#define LL_TIM_OC_EnablePreload(t, c) ((void)0)

/* ---------------- Serial / Expansion */
typedef enum { FuriHalSerialIdUsart } FuriHalSerialId;
typedef struct FuriHalSerialHandle FuriHalSerialHandle;
typedef struct Expansion Expansion;
static inline FuriHalSerialHandle* furi_hal_serial_control_acquire(FuriHalSerialId id) { (void)id; return (FuriHalSerialHandle*)1; }
static inline void furi_hal_serial_control_release(FuriHalSerialHandle* h) { (void)h; }
static inline void expansion_disable(Expansion* e) { (void)e; }
static inline void expansion_enable(Expansion* e) { (void)e; }

/* ---------------- Sub-GHz (Empfang wird vom Emulator gespeist) */
typedef struct SubGhzDevice SubGhzDevice;
typedef enum { FuriHalSubGhzPresetCustom } FuriHalSubGhzPreset;
#define SUBGHZ_DEVICE_CC1101_INT_NAME "cc1101_int"
extern const uint8_t subghz_device_cc1101_preset_ook_650khz_async_regs[];
extern void* emu_rf_cb; extern void* emu_rf_ctx; extern bool emu_rf_on;
static inline void subghz_devices_init(void) {}
static inline void subghz_devices_deinit(void) {}
static inline const SubGhzDevice* subghz_devices_get_by_name(const char* n) { (void)n; return (const SubGhzDevice*)1; }
static inline bool subghz_devices_is_frequency_valid(const SubGhzDevice* d, uint32_t f) { (void)d; return f >= 387000000u && f <= 464000000u; }
static inline void subghz_devices_reset(const SubGhzDevice* d) { (void)d; }
static inline void subghz_devices_idle(const SubGhzDevice* d) { (void)d; }
static inline void subghz_devices_sleep(const SubGhzDevice* d) { (void)d; }
static inline void subghz_devices_load_preset(const SubGhzDevice* d, FuriHalSubGhzPreset p, uint8_t* r) { (void)d;(void)p;(void)r; }
static inline uint32_t subghz_devices_set_frequency(const SubGhzDevice* d, uint32_t f) { (void)d; return f; }
static inline void subghz_devices_flush_rx(const SubGhzDevice* d) { (void)d; }
static inline void subghz_devices_start_async_rx(const SubGhzDevice* d, void* cb, void* ctx) { (void)d; emu_rf_cb = cb; emu_rf_ctx = ctx; emu_rf_on = true; }
static inline void subghz_devices_stop_async_rx(const SubGhzDevice* d) { (void)d; emu_rf_on = false; }

/* ---------------- GUI / Input */
typedef struct Canvas Canvas; typedef struct ViewPort ViewPort; typedef struct Gui Gui;
typedef enum { FontPrimary, FontSecondary } Font;
typedef enum { AlignLeft, AlignRight, AlignTop, AlignBottom, AlignCenter } Align;
typedef enum { ColorWhite = 0, ColorBlack = 1, ColorXOR = 2 } Color;
typedef enum { GuiLayerFullscreen } GuiLayer;
typedef enum { InputKeyUp, InputKeyDown, InputKeyRight, InputKeyLeft, InputKeyOk, InputKeyBack } InputKey;
typedef enum { InputTypePress, InputTypeRelease, InputTypeShort, InputTypeLong, InputTypeRepeat } InputType;
typedef struct { uint32_t sequence; InputKey key; InputType type; } InputEvent;
IMPORT("cv_clear") void canvas_clear(Canvas* c);
IMPORT("cv_font") void canvas_set_font(Canvas* c, Font f);
IMPORT("cv_color") void canvas_set_color(Canvas* c, Color col);
IMPORT("cv_str") void canvas_draw_str(Canvas* c, int32_t x, int32_t y, const char* s);
IMPORT("cv_str_al") void canvas_draw_str_aligned(Canvas* c, int32_t x, int32_t y, Align h, Align v, const char* s);
IMPORT("cv_line") void canvas_draw_line(Canvas* c, int32_t x1, int32_t y1, int32_t x2, int32_t y2);
IMPORT("cv_box") void canvas_draw_box(Canvas* c, int32_t x, int32_t y, int32_t w, int32_t h);
IMPORT("cv_frame") void canvas_draw_frame(Canvas* c, int32_t x, int32_t y, int32_t w, int32_t h);
IMPORT("cv_rbox") void canvas_draw_rbox(Canvas* c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r);
IMPORT("cv_rframe") void canvas_draw_rframe(Canvas* c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r);
IMPORT("cv_dot") void canvas_draw_dot(Canvas* c, int32_t x, int32_t y);
typedef void (*ViewPortDrawCallback)(Canvas*, void*); typedef void (*ViewPortInputCallback)(InputEvent*, void*);
static inline ViewPort* view_port_alloc(void) { return (ViewPort*)1; }
static inline void view_port_free(ViewPort* v) { (void)v; }
static inline void view_port_draw_callback_set(ViewPort* v, ViewPortDrawCallback cb, void* c) { (void)v;(void)cb;(void)c; }
static inline void view_port_input_callback_set(ViewPort* v, ViewPortInputCallback cb, void* c) { (void)v;(void)cb;(void)c; }
static inline void view_port_update(ViewPort* v) { (void)v; }
static inline void view_port_enabled_set(ViewPort* v, bool e) { (void)v;(void)e; }
static inline void gui_add_view_port(Gui* g, ViewPort* v, GuiLayer l) { (void)g;(void)v;(void)l; }
static inline void gui_remove_view_port(Gui* g, ViewPort* v) { (void)g;(void)v; }

/* ---------------- Notification (LED, Vibration) */
typedef struct NotificationApp NotificationApp;
typedef struct { int kind; } NotificationMessage;
typedef const NotificationMessage* NotificationSequence[];
extern const NotificationMessage message_red_255, message_green_255, message_blue_255, message_do_not_reset, message_vibro_on;
extern const NotificationSequence sequence_reset_vibro, sequence_set_vibro_on, sequence_reset_rgb,
    sequence_set_only_red_255, sequence_set_only_green_255, sequence_set_only_blue_255;
void notification_message(NotificationApp* app, const NotificationSequence* seq);
