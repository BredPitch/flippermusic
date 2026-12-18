#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#define UNUSED(x) (void)(x)
#define MAX(a,b) ((a)>(b)?(a):(b))
#define MIN(a,b) ((a)<(b)?(a):(b))
#define CLAMP(x, upper, lower) (MIN(upper, MAX(x, lower)))   /* core_defines.h */
#define furi_assert(x) ((void)(x))
#define FuriWaitForever 0xFFFFFFFFU
#define FURI_DEPRECATED __attribute__((deprecated))
typedef struct FuriThread FuriThread; typedef struct FuriMutex FuriMutex; typedef struct FuriTimer FuriTimer;
typedef void* FuriThreadId; typedef int FuriStatus;
typedef enum {FuriMutexTypeNormal, FuriMutexTypeRecursive} FuriMutexType;
typedef enum {FuriTimerTypeOnce, FuriTimerTypePeriodic} FuriTimerType;
typedef void (*FuriTimerCallback)(void* context);
typedef int32_t (*FuriThreadCallback)(void* context);
FuriMutex* furi_mutex_alloc(FuriMutexType); void furi_mutex_free(FuriMutex*);
FuriStatus furi_mutex_acquire(FuriMutex*, uint32_t); FuriStatus furi_mutex_release(FuriMutex*);
FuriTimer* furi_timer_alloc(FuriTimerCallback func, FuriTimerType type, void* context);
void furi_timer_free(FuriTimer*); FuriStatus furi_timer_start(FuriTimer* instance, uint32_t ticks); FuriStatus furi_timer_stop(FuriTimer*);
FuriThread* furi_thread_alloc(void); void furi_thread_set_name(FuriThread*, const char*); void furi_thread_set_stack_size(FuriThread*, size_t);
void furi_thread_set_context(FuriThread*, void*); void furi_thread_set_callback(FuriThread*, FuriThreadCallback); void furi_thread_start(FuriThread*);
bool furi_thread_join(FuriThread*); void furi_thread_free(FuriThread*); FuriThreadId furi_thread_get_id(FuriThread*); uint32_t furi_thread_flags_set(FuriThreadId, uint32_t);
void furi_delay_us(uint32_t); void furi_delay_ms(uint32_t);
void* furi_record_open(const char*); void furi_record_close(const char*);
#define RECORD_GUI "gui"
#define RECORD_NOTIFICATION "notification"
/* GPIO */
typedef struct { void* port; uint16_t pin; } GpioPin;
typedef enum {GpioModeInput, GpioModeOutputPushPull, GpioModeAltFunctionPushPull, GpioModeAnalog} GpioMode;
typedef enum {GpioPullNo, GpioPullUp, GpioPullDown} GpioPull;
typedef enum {GpioSpeedLow, GpioSpeedMedium, GpioSpeedHigh, GpioSpeedVeryHigh} GpioSpeed;
void furi_hal_gpio_init(const GpioPin*, GpioMode, GpioPull, GpioSpeed); void furi_hal_gpio_init_simple(const GpioPin*, GpioMode);
bool furi_hal_gpio_read(const GpioPin*);
extern const GpioPin gpio_ext_pc0, gpio_ext_pc1, gpio_ext_pc3, gpio_ext_pb2, gpio_ext_pb3, gpio_ext_pa4, gpio_ext_pa6, gpio_ext_pa7, gpio_speaker, gpio_ibutton;
/* ADC laut developer.flipper.net furi_hal_adc.h */
typedef struct FuriHalAdcHandle FuriHalAdcHandle;
typedef enum {FuriHalAdcChannel0, FuriHalAdcChannel1, FuriHalAdcChannel2, FuriHalAdcChannel4=4, FuriHalAdcChannel9=9, FuriHalAdcChannel11=11, FuriHalAdcChannel12=12, FuriHalAdcChannelNone} FuriHalAdcChannel;
void furi_hal_adc_init(void); FuriHalAdcHandle* furi_hal_adc_acquire(void); void furi_hal_adc_release(FuriHalAdcHandle*);
void furi_hal_adc_configure(FuriHalAdcHandle*); uint16_t furi_hal_adc_read(FuriHalAdcHandle* handle, FuriHalAdcChannel channel);
/* Speaker laut furi_hal_speaker.h */
__attribute__((warn_unused_result)) bool furi_hal_speaker_acquire(uint32_t timeout); void furi_hal_speaker_release(void); bool furi_hal_speaker_is_mine(void);
void furi_hal_speaker_start(float frequency, float volume); void furi_hal_speaker_set_volume(float volume); void furi_hal_speaker_stop(void);
/* GUI laut view.h / view_dispatcher.h */
typedef struct Canvas Canvas; typedef struct View View; typedef struct ViewDispatcher ViewDispatcher; typedef struct Gui Gui; typedef struct Submenu Submenu;
typedef enum {FontPrimary, FontSecondary} Font; typedef enum {ColorWhite, ColorBlack} Color;
void canvas_clear(Canvas*); void canvas_set_font(Canvas*, Font); void canvas_draw_str(Canvas*, int32_t, int32_t, const char*);
void canvas_draw_line(Canvas*, int32_t, int32_t, int32_t, int32_t); void canvas_draw_box(Canvas*, int32_t, int32_t, size_t, size_t);
void canvas_draw_frame(Canvas*, int32_t, int32_t, size_t, size_t); void canvas_draw_dot(Canvas*, int32_t, int32_t); void canvas_set_color(Canvas*, Color);
typedef enum {InputKeyUp, InputKeyDown, InputKeyRight, InputKeyLeft, InputKeyOk, InputKeyBack, InputKeyMAX} InputKey;
typedef enum {InputTypePress, InputTypeRelease, InputTypeShort, InputTypeLong, InputTypeRepeat} InputType;
typedef struct { uint32_t sequence; InputKey key; InputType type; } InputEvent;
typedef void (*ViewDrawCallback)(Canvas* canvas, void* model); typedef bool (*ViewInputCallback)(InputEvent* event, void* context);
typedef enum {ViewModelTypeNone, ViewModelTypeLockFree, ViewModelTypeLocking} ViewModelType;
View* view_alloc(void); void view_free(View*); void view_set_draw_callback(View*, ViewDrawCallback); void view_set_input_callback(View*, ViewInputCallback);
void view_set_context(View*, void*); void view_allocate_model(View* view, ViewModelType type, size_t size); void* view_get_model(View* view); void view_commit_model(View* view, bool update);
#define with_view_model(view, type, code, update) { type = view_get_model(view); { code }; view_commit_model(view, update); }
typedef enum {ViewDispatcherTypeDesktop, ViewDispatcherTypeWindow, ViewDispatcherTypeFullscreen} ViewDispatcherType;
typedef bool (*ViewDispatcherNavigationEventCallback)(void* context);
ViewDispatcher* view_dispatcher_alloc(void); void view_dispatcher_free(ViewDispatcher*); FURI_DEPRECATED void view_dispatcher_enable_queue(ViewDispatcher*);
void view_dispatcher_attach_to_gui(ViewDispatcher*, Gui*, ViewDispatcherType); void view_dispatcher_add_view(ViewDispatcher*, uint32_t, View*); void view_dispatcher_remove_view(ViewDispatcher*, uint32_t);
void view_dispatcher_switch_to_view(ViewDispatcher*, uint32_t); void view_dispatcher_run(ViewDispatcher*);
void view_dispatcher_set_navigation_event_callback(ViewDispatcher* view_dispatcher, ViewDispatcherNavigationEventCallback callback); void view_dispatcher_set_event_callback_context(ViewDispatcher*, void*);
typedef void (*SubmenuItemCallback)(void* context, uint32_t index);
Submenu* submenu_alloc(void); void submenu_free(Submenu*); View* submenu_get_view(Submenu*); void submenu_add_item(Submenu*, const char*, uint32_t, SubmenuItemCallback, void*);
typedef struct NotificationApp NotificationApp; typedef const void* NotificationSequence[];
void notification_message(NotificationApp*, const NotificationSequence*);
extern const NotificationSequence sequence_blink_red_10, sequence_blink_green_10, sequence_blink_blue_10, sequence_display_backlight_on;
