/* PC-Ersatz fuer die Flipper-Leinwand: 128 x 64 Pixel im Speicher (siehe vorschau.c) */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct Canvas Canvas;
typedef struct {
    int w, h;
    const char* px; /* '#' = gesetzt */
} Icon;
typedef enum {
    ColorWhite,
    ColorBlack
} Color;
typedef enum {
    FontPrimary,
    FontSecondary
} Font;
#define COUNT_OF(x)       (sizeof(x) / sizeof((x)[0]))
#define CLAMP(x, hi, lo)  ((x) > (hi) ? (hi) : ((x) < (lo) ? (lo) : (x)))
void canvas_set_color(Canvas* c, Color col);
void canvas_set_font(Canvas* c, Font f);
void canvas_set_bitmap_mode(Canvas* c, bool alpha);
void canvas_draw_dot(Canvas* c, int x, int y);
void canvas_draw_box(Canvas* c, int x, int y, size_t w, size_t h);
void canvas_draw_frame(Canvas* c, int x, int y, size_t w, size_t h);
void canvas_draw_line(Canvas* c, int x1, int y1, int x2, int y2);
void canvas_draw_circle(Canvas* c, int x, int y, size_t r);
void canvas_draw_disc(Canvas* c, int x, int y, size_t r);
void canvas_draw_icon(Canvas* c, int x, int y, const Icon* i);
void canvas_draw_str(Canvas* c, int x, int y, const char* s);
