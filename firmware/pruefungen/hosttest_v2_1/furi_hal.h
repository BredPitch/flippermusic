#pragma once
typedef struct{int d;} GpioPin; typedef enum{FuriHalPwmOutputIdTim1PA7} FuriHalPwmOutputId;
typedef enum{FuriHalInterruptIdTim1UpTim16} FuriHalInterruptId;
static void furi_hal_pwm_start(int a,unsigned b,unsigned c){(void)a;(void)b;(void)c;} static void furi_hal_pwm_stop(int a){(void)a;}
static void furi_hal_interrupt_set_isr(int a,void(*f)(void*),void*c){(void)a;(void)f;(void)c;}
static bool furi_hal_speaker_acquire(int t){(void)t;return 1;} static void furi_hal_speaker_start(float a,float b){(void)a;(void)b;}
static void furi_hal_speaker_stop(void){} static void furi_hal_speaker_release(void){}
static GpioPin gpio_infrared_rx; static bool mock_ir_pin = true;
static inline bool furi_hal_gpio_read(const GpioPin* g){(void)g;return mock_ir_pin;}
static uint32_t furi_hal_random_get(void){return 0xC0FFEEu;}
static void furi_hal_power_insomnia_enter(void){} static void furi_hal_power_insomnia_exit(void){}
