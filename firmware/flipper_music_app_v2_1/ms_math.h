/**
 * Kleine Mathe-Helfer: sinf/cosf/tanf/expf/fmodf/abs sind in der Flipper-Firmware
 * NICHT fuer Apps exportiert (targets/f7/api_symbols.csv, Markierung "-"), powf schon.
 */
#pragma once
#include <math.h> /* nur fuer powf (exportiert) */

#define MS_PI 3.14159265f

/* Sinus ueber Bereichsreduktion auf [-pi/2, pi/2] und Taylor-Polynom 9. Ordnung (Fehler < 1e-5) */
static inline float ms_sinf(float x) {
    const float two_pi = 2.0f * MS_PI;
    x = x - two_pi * (float)(int)(x / two_pi);
    if(x > MS_PI) x -= two_pi;
    if(x < -MS_PI) x += two_pi;
    if(x > MS_PI / 2.0f) x = MS_PI - x;
    if(x < -MS_PI / 2.0f) x = -MS_PI - x;
    const float x2 = x * x;
    return x *
           (1.0f - x2 / 6.0f * (1.0f - x2 / 20.0f * (1.0f - x2 / 42.0f * (1.0f - x2 / 72.0f))));
}

static inline float ms_cosf(float x) {
    return ms_sinf(x + MS_PI / 2.0f);
}

static inline float ms_tanf(float x) {
    return ms_sinf(x) / ms_cosf(x);
}

static inline float ms_expf(float x) {
    return powf(2.718281828f, x);
}

static inline int ms_abs(int x) {
    return x < 0 ? -x : x;
}
