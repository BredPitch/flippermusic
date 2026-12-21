/* Zeichnet den Bildschirmschoner (saver.c der App, unveraendert) am PC.
 * Aufruf: vorschau <play 0|1> <Dauer ms> > bilder.bin   (je Bild 128*64 Byte, 80 ms Abstand wie auf dem Geraet)
 * Kreise nach dem Verfahren der u8g2-Bibliothek, Text nur angedeutet. */
#include "../../flipper_music_app_v2_1/saver.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

struct Canvas {
    uint8_t px[64][128];
    uint8_t col;
    long dots;
};
void canvas_set_color(Canvas* c, Color col) {
    c->col = col == ColorBlack;
}
void canvas_set_font(Canvas* c, Font f) {
    (void)c;
    (void)f;
}
void canvas_set_bitmap_mode(Canvas* c, bool a) {
    (void)c;
    (void)a;
}
void canvas_draw_dot(Canvas* c, int x, int y) {
    c->dots++;
    if(x >= 0 && x < 128 && y >= 0 && y < 64) c->px[y][x] = c->col;
}
void canvas_draw_box(Canvas* c, int x, int y, size_t w, size_t h) {
    for(int j = 0; j < (int)h; j++)
        for(int i = 0; i < (int)w; i++)
            canvas_draw_dot(c, x + i, y + j);
}
void canvas_draw_frame(Canvas* c, int x, int y, size_t w, size_t h) {
    canvas_draw_box(c, x, y, w, 1);
    canvas_draw_box(c, x, y + (int)h - 1, w, 1);
    canvas_draw_box(c, x, y, 1, h);
    canvas_draw_box(c, x + (int)w - 1, y, 1, h);
}
void canvas_draw_line(Canvas* c, int x1, int y1, int x2, int y2) {
    int dx = abs(x2 - x1), dy = -abs(y2 - y1), sx = x1 < x2 ? 1 : -1, sy = y1 < y2 ? 1 : -1;
    int e = dx + dy;
    while(1) {
        canvas_draw_dot(c, x1, y1);
        if(x1 == x2 && y1 == y2) break;
        const int e2 = 2 * e;
        if(e2 >= dy) e += dy, x1 += sx;
        if(e2 <= dx) e += dx, y1 += sy;
    }
}
static void round_(Canvas* c, int x0, int y0, int r, bool fill) {
    int f = 1 - r, dx = 1, dy = -2 * r, x = 0, y = r;
    while(1) {
        const int p[2][2] = {{x, y}, {y, x}};
        for(int k = 0; k < 2; k++)
            for(int sx = -1; sx <= 1; sx += 2) {
                const int a = p[k][0], b = p[k][1];
                if(fill)
                    for(int j = -b; j <= b; j++)
                        canvas_draw_dot(c, x0 + sx * a, y0 + j);
                else
                    canvas_draw_dot(c, x0 + sx * a, y0 - b), canvas_draw_dot(c, x0 + sx * a, y0 + b);
            }
        if(x >= y) break;
        if(f >= 0) y--, dy += 2, f += dy;
        x++, dx += 2, f += dx;
    }
}
void canvas_draw_circle(Canvas* c, int x, int y, size_t r) {
    round_(c, x, y, (int)r, false);
}
void canvas_draw_disc(Canvas* c, int x, int y, size_t r) {
    round_(c, x, y, (int)r, true);
}
void canvas_draw_icon(Canvas* c, int x, int y, const Icon* i) {
    for(int k = 0; k < i->w * i->h; k++)
        if(i->px[k] == '#') canvas_draw_dot(c, x + k % i->w, y + k / i->w);
}
void canvas_draw_str(Canvas* c, int x, int y, const char* s) {
    const int n = *s == 'Z' ? 5 : 3;
    canvas_draw_line(c, x, y - n, x + n, y - n);
    canvas_draw_line(c, x + n, y - n, x, y);
    canvas_draw_line(c, x, y, x + n, y);
}

int main(int argc, char** argv) {
    const bool play = argc < 2 || atoi(argv[1]);
    const uint32_t len = argc > 2 ? (uint32_t)atoi(argv[2]) : 32000u;
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    static const char* pat[4] = {
        "#...#...#...#..#", "....#.......#...", "..#...#...#...##", "............#..."};
    static const int8_t notes[16] = {36, -1, 36, 48, -1, 39, 36, -1, 43, -1, 46, 36, -1, 55, 41, 58};
    static Canvas c;
    MsSaver s;
    memset(&s, 0, sizeof(s));
    long worst = 0;
    for(uint32_t t = 0; t < len; t += 80) {
        s.t = t;
        s.playing = play;
        s.step = play ? (uint8_t)((t / 120u) % 16u) : 0; /* 125 BPM */
        for(int k = 0; k < 4; k++)
            s.hit[k] = play && pat[k][s.step] == '#';
        s.note = play ? notes[s.step] : -1;
        c.dots = 0;
        ms_saver_draw(&c, &s);
        if(c.dots > worst) worst = c.dots;
        fwrite(c.px, 1, sizeof(c.px), stdout);
    }
    fprintf(stderr, "max. Pixelzugriffe je Bild: %ld\n", worst);
    return 0;
}
