/**
 * Bildschirmschoner: Delfin am Instrument, Acid-Smiley laeuft durch die Szene
 *
 * Der Delfin (eigene Zeichnung, tools/make_dolphin.py) steht HINTER dem Pult und schaut zum Publikum.
 * Drum-Machine und Keyboard liegen deshalb richtig herum fuer ihn: Pads und Tastenvorderkanten zeigen nach
 * oben (zu ihm), tiefe Toene und Spur 1 liegen im Bild rechts, das Lauflicht laeuft von rechts nach links.
 * Wir sehen vorne die Rueckwand des Geraets. Alles folgt dem Sequencer; laeuft nichts, schlafen beide.
 * Nach gut einer Minute waechst der Smiley von der rechten Box in die Bildmitte und schmilzt (melt).
 * Nur Ganzzahlen und wenige Zeichenbefehle, ca. 12 Bilder/s (siehe main.c).
 */
#include "saver.h"
#include "saver_sprites.h"

#include <stddef.h>

#define SCENE_MS 8000u /* so lange je Instrument */
#define BREAK_MS 1500u /* davon am Ende: Arm hoch, Maul auf */

#define SPK_L   2 /* Lautsprecher: linke Kante, Breite 20 */
#define SPK_R   106
#define SPK_Y   23
#define DESK_Y  44 /* Hinterkante des Pults (beim Delfin) */
#define PANEL_Y 58 /* Rueckwand des Geraets, zum Publikum */

/* Dreieckschwingung -amp..amp */
static int tri(uint32_t t, uint32_t period, int amp) {
    const int ph = (int)((t % period) * 4u * (uint32_t)amp / period); /* 0..4*amp */
    return ph < 2 * amp ? ph - amp : 3 * amp - ph;
}

static void draw_sprite(Canvas* c, int x, int y, const Sprite* s) {
    canvas_set_color(c, ColorWhite);
    for(uint32_t i = 0; i < s->n_fill; i++)
        canvas_draw_box(c, x + s->fill[i][0], y + s->fill[i][1], s->fill[i][2], 1);
    canvas_set_color(c, ColorBlack);
    for(uint32_t i = 0; i < s->n_line; i++)
        canvas_draw_box(c, x + s->line[i][0], y + s->line[i][1], s->line[i][2], 1);
}

static void draw_note_glyph(Canvas* c, int x, int y) {
    canvas_draw_disc(c, x, y, 1);
    canvas_draw_line(c, x + 1, y, x + 1, y - 5);
    canvas_draw_line(c, x + 1, y - 5, x + 3, y - 3);
}

/* Lichtkegel von oben, nur gepunktet (wenige Pixel, wirkt grau) */
static void draw_beam(Canvas* c, int x0, int x1, bool bright) {
    for(int y = 1; y < DESK_Y; y += 2) {
        const int mid = x0 + (x1 - x0) * y / DESK_Y;
        const int half = 1 + y / 6;
        const int gap = bright ? 2 : 4;
        for(int x = mid - half + ((y / 2) % 2) * gap / 2; x <= mid + half; x += gap)
            if(x >= 0 && x < 128) canvas_draw_dot(c, x, y);
    }
}

static void draw_speaker(Canvas* c, int x, uint32_t kick_age) {
    canvas_set_color(c, ColorBlack);
    canvas_draw_box(c, x, SPK_Y, 20, 31);
    canvas_set_color(c, ColorWhite);
    canvas_draw_frame(c, x, SPK_Y, 20, 31);
    const bool kick = kick_age < 130;
    canvas_draw_circle(c, x + 9, 42, kick ? 8 : 7);
    if(kick) canvas_draw_circle(c, x + 9, 42, 5);
    canvas_draw_disc(c, x + 9, 42, kick ? 3 : 2);
    canvas_draw_circle(c, x + 9, 29, 2);
}

/* ---------------------------------------------------------------- Acid-Smiley */
typedef enum {
    SmWalk,
    SmJump,
    SmDance,
    SmSleep,
} SmileyMode;

/* cx = Mitte, feet = unterste Pixelreihe; dir = Blickrichtung +1/-1, phase = Schrittbild / Taktschlag */
static void draw_smiley(Canvas* c, int cx, int feet, int dir, SmileyMode mode, uint32_t phase) {
    const int leg = mode == SmSleep ? 0 : 5;
    int cy = feet - leg - 7;
    if(mode == SmWalk && (phase & 1u)) cy--; /* wippt beim Gehen */
    if(mode == SmDance && !(phase & 1u)) cy++; /* geht auf den Schlag in die Knie */

    canvas_set_color(c, ColorBlack);
    canvas_draw_disc(c, cx, cy, 8);
    canvas_set_color(c, ColorWhite);
    canvas_draw_disc(c, cx, cy, 7);

    /* Beine mit Schuhen */
    const int hip = cy + 7;
    if(mode == SmWalk) {
        static const int8_t foot_x[4] = {4, 1, -4, -1};
        static const int8_t foot_up[4] = {0, 0, 0, 2};
        for(uint32_t k = 0; k < 2; k++) {
            const uint32_t f = (phase + k * 2u) & 3u;
            const int fx = cx + dir * foot_x[f], fy = feet - foot_up[f];
            canvas_draw_line(c, cx + (k ? 1 : -1), hip, fx, fy);
            canvas_draw_line(c, fx, fy, fx + dir * 2, fy);
        }
    } else if(mode == SmJump) {
        canvas_draw_line(c, cx - 2, hip, cx - 5, hip + 3);
        canvas_draw_line(c, cx - 5, hip + 3, cx - 6, hip + 2);
        canvas_draw_line(c, cx + 2, hip, cx + 5, hip + 3);
        canvas_draw_line(c, cx + 5, hip + 3, cx + 6, hip + 2);
    } else if(mode == SmDance) {
        const int kick_l = (phase & 3u) == 1u ? 3 : 0, kick_r = (phase & 3u) == 3u ? 3 : 0;
        canvas_draw_line(c, cx - 2, hip, cx - 3 - kick_l, feet - kick_l / 2);
        canvas_draw_line(
            c, cx - 3 - kick_l, feet - kick_l / 2, cx - 5 - kick_l, feet - kick_l / 2);
        canvas_draw_line(c, cx + 2, hip, cx + 3 + kick_r, feet - kick_r / 2);
        canvas_draw_line(
            c, cx + 3 + kick_r, feet - kick_r / 2, cx + 5 + kick_r, feet - kick_r / 2);
    }

    /* Arme */
    if(mode == SmWalk) {
        const int swing = (phase & 2u) ? 2 : -2;
        canvas_draw_line(c, cx - 8, cy + 2, cx - 10, cy + 3 + swing);
        canvas_draw_line(c, cx + 8, cy + 2, cx + 10, cy + 3 - swing);
    } else if(mode != SmSleep) {
        const bool up_l = mode == SmJump || (phase & 2u), up_r = mode == SmJump || !(phase & 2u);
        canvas_draw_line(c, cx - 8, cy, cx - 10, cy + (up_l ? -5 : 4));
        canvas_draw_line(c, cx + 8, cy, cx + 10, cy + (up_r ? -5 : 4));
    }

    /* Gesicht: ovale Augen, breites Grinsen; schaut beim Gehen etwas zur Seite */
    canvas_set_color(c, ColorBlack);
    const int fx = cx + ((mode == SmWalk || mode == SmJump) ? dir : 0);
    if(mode == SmSleep) {
        canvas_draw_line(c, fx - 4, cy - 2, fx - 2, cy - 2);
        canvas_draw_line(c, fx + 2, cy - 2, fx + 4, cy - 2);
        canvas_draw_line(c, fx - 2, cy + 3, fx + 2, cy + 3);
        return;
    }
    canvas_draw_box(c, fx - 3, cy - 4, 2, 4);
    canvas_draw_box(c, fx + 2, cy - 4, 2, 4);
    canvas_draw_line(c, fx - 5, cy + 1, fx - 3, cy + 3);
    canvas_draw_line(c, fx + 5, cy + 1, fx + 3, cy + 3);
    canvas_draw_line(c, fx - 2, cy + 4, fx + 2, cy + 4);
}

/* Weg des Smileys: ueber die eine Box, runter auf die Buehne, hinter dem Delfin durch, rauf auf die andere
 * Box, raus. Auf jeder Box wird getanzt. Der naechste Durchgang laeuft in Gegenrichtung. */
#define SM_MS_PX  45u /* ms je Pixel */
#define SM_DANCE  2600u /* ms Tanz je Box */
#define SM_PAUSE  1500u
#define SM_X0     (-12)
#define SM_BOX_L  12
#define SM_BOX_R  116
#define SM_X1     140
#define SM_GROUND 45

static int smiley(Canvas* c, const MsSaver* s) {
    if(!s->playing) { /* schlaeft auf der rechten Box */
        draw_smiley(c, SM_BOX_R, SPK_Y - 1, 1, SmSleep, 0);
        return SM_BOX_R;
    }
    const uint32_t cycle = (uint32_t)(SM_X1 - SM_X0) * SM_MS_PX + 2u * SM_DANCE + SM_PAUSE;
    const uint32_t n = s->t / cycle;
    const bool back = n & 1u;
    uint32_t u = s->t % cycle;
    const uint32_t d1 = (uint32_t)(SM_BOX_L - SM_X0) * SM_MS_PX; /* Ankunft Box 1 */
    const uint32_t d2 = d1 + SM_DANCE + (uint32_t)(SM_BOX_R - SM_BOX_L) * SM_MS_PX;
    bool dance = false;
    if(u >= d1) {
        if(u < d1 + SM_DANCE) {
            dance = true;
            u = d1;
        } else if(u < d2) {
            u -= SM_DANCE;
        } else if(u < d2 + SM_DANCE) {
            dance = true;
            u = d2 - SM_DANCE;
        } else {
            u -= 2u * SM_DANCE;
        }
    }
    int x = SM_X0 + (int)(u / SM_MS_PX); /* immer von links gerechnet, Szene ist symmetrisch */
    if(x > SM_X1) return -100; /* Pause */

    int feet = SPK_Y - 1;
    SmileyMode mode = dance ? SmDance : SmWalk;
    /* Spruenge: 16..32 von der Box, 96..112 wieder hinauf (Parabel) */
    if(x >= 32 && x <= 96) {
        feet = SM_GROUND;
    } else if((x > 16 && x < 32) || (x > 96 && x < 112)) {
        const int k = x < 64 ? x - 16 : 112 - x; /* 0 = Box, 16 = Boden */
        const int low = SM_GROUND - (SPK_Y - 1);
        feet = SPK_Y - 1 + (low * k * k) / 256 - (k * (16 - k)) / 24;
        mode = SmJump;
    }
    if(back) x = 128 - x;
    /* tanzt auf Achteln, laeuft nach Weg */
    draw_smiley(
        c, x, feet, back ? -1 : 1, mode, dance ? (uint32_t)s->step / 2u : (uint32_t)(u / 180u));
    return x;
}

/* ---------------------------------------------------------------- Instrumente (aus Sicht des Delfins) */
/* Pultflaeche als Trapez: hinten (oben) schmaler. x zu Anteil u/den in Zeile y */
static int desk_x(int u, int den, int y) {
    const int in = 5 * (PANEL_Y - y) / (PANEL_Y - DESK_Y);
    return 22 + in + u * (83 - 2 * in) / den;
}

static void draw_drums(Canvas* c, const MsSaver* s) {
    for(int k = 0; k < 4;
        k++) { /* Pads beim Delfin, Spur 1 (Kick) an seiner linken Hand = rechts */
        const int x = desk_x(2 + (3 - k) * 19, 78, 48);
        if(s->playing && s->hit[k])
            canvas_draw_box(c, x, DESK_Y + 2, 16, 7);
        else
            canvas_draw_frame(c, x, DESK_Y + 2, 16, 7);
    }
    for(int i = 0; i < 16; i++) { /* Lauflicht: Schritt 1 rechts */
        const int x = desk_x(2 + (15 - i) * 5, 80, 55);
        if(s->playing && i == s->step)
            canvas_draw_box(c, x, DESK_Y + 10, 3, 3);
        else
            canvas_draw_dot(c, x + 1, DESK_Y + 11);
    }
}

/* 14 weisse Tasten = 2 Oktaven, tiefe Toene rechts. Liefert die x-Mitte der gespielten Taste oder -1 */
static int draw_keys(Canvas* c, const MsSaver* s) {
    static const int8_t white_of[12] = {0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6};
    int white = -1, black = -1;
    if(s->playing && s->note >= 0) {
        const int oct = (s->note / 12) % 2, n = s->note % 12;
        if(white_of[n] >= 0)
            white = oct * 7 + white_of[n];
        else
            black = oct * 7 + white_of[n - 1];
    }
    for(int k = 1; k < 14; k++)
        canvas_draw_line(c, desk_x(k, 14, DESK_Y), DESK_Y, desk_x(k, 14, PANEL_Y), PANEL_Y);
    if(white >= 0)
        for(int y = DESK_Y + 1; y < DESK_Y + 8; y++)
            canvas_draw_line(c, desk_x(13 - white, 14, y), y, desk_x(14 - white, 14, y), y);
    for(int k = 0; k < 13;
        k++) { /* schwarze Tasten hinten = von uns aus vorne, zwischen k und k+1 */
        if(k % 7 == 2 || k % 7 == 6) continue;
        const int x = 62 + (6 - k) * 6; /* festes Raster, damit alle Luecken gleich sind */
        if(k == black) { /* gedrueckt: nur Umriss */
            canvas_set_color(c, ColorWhite);
            canvas_draw_box(c, x, DESK_Y + 7, 5, 7);
            canvas_set_color(c, ColorBlack);
            canvas_draw_frame(c, x, DESK_Y + 7, 5, 7);
        } else {
            canvas_draw_box(c, x, DESK_Y + 7, 5, 7);
        }
    }
    if(white >= 0) return desk_x(27 - 2 * white, 28, DESK_Y + 4);
    if(black >= 0) return desk_x(13 - black, 14, DESK_Y + 4);
    return -1;
}

/* Rueckwand zum Publikum: LED-Pegel von der Mitte nach aussen, faellt nach jedem Schlag ab */
static void draw_panel(Canvas* c, const MsSaver* s) {
    canvas_set_color(c, ColorBlack);
    canvas_draw_box(c, 22, PANEL_Y, 84, 6);
    canvas_set_color(c, ColorWhite);
    canvas_draw_frame(c, 22, PANEL_Y, 84, 6);
    if(!s->playing) return;
    const uint32_t kick = s->t - s->kick_t, clap = s->t - s->clap_t;
    int level = 1 + (kick < 450 ? (int)((450 - kick) / 50u) : 0);
    const int level2 = clap < 300 ? (int)((300 - clap) / 45u) : 0;
    if(level2 > level) level = level2;
    for(int i = 0; i < level; i++) {
        canvas_draw_box(c, 65 + i * 4, PANEL_Y + 2, 3, 2);
        canvas_draw_box(c, 60 - i * 4, PANEL_Y + 2, 3, 2);
    }
}

/* ---------------------------------------------------------------- Schmelzender Acid-Smiley */
/* Alle 6 Rundgaenge des Smileys steht er 0,5 s nach MELT_AT tanzend auf der rechten Box; bei Stopp schlaeft er dort */
#define MELT_AT    63000u
#define MELT_EVERY 81240u
#define MELT_GROW  4000u /* waechst in die Mitte */
#define MELT_FULL  20000u /* bis hier wird alles weicher und laenger */
#define MELT_SINK  31000u /* ab hier sackt der Kopf in die Pfuetze */
#define MELT_END   37000u
#define MELT_R     22

static int isqrt(int v) {
    int r = 0;
    while((r + 1) * (r + 1) <= v)
        r++;
    return r;
}

/* Verlauf a -> b, solange t von t0 bis t1 laeuft */
static int ramp(uint32_t t, uint32_t t0, uint32_t t1, int a, int b) {
    if(t <= t0) return a;
    if(t >= t1) return b;
    return a + (b - a) * (int)(t - t0) / (int)(t1 - t0);
}

/* weiche Welle -amp..amp aus Parabelboegen */
static int wave(uint32_t t, uint32_t period, int amp) {
    const int x = tri(t, period, 64); /* -64..64 */
    const int y = x * (128 - (x < 0 ? -x : x)) / 64; /* an den Spitzen rund */
    return (y * amp + (y < 0 ? -32 : 32)) / 64;
}

/* Zeit seit Beginn des Schmelzens oder -1 */
static int32_t melt_time(uint32_t t) {
    if(t < MELT_AT) return -1;
    const uint32_t m = (t - MELT_AT) % MELT_EVERY;
    return m < MELT_END ? (int32_t)m : -1;
}

static void melt(Canvas* c, uint32_t m, uint32_t beat_age, bool playing) {
    /* Tropfen am Kinn: Mitte, halbe Breite, groesste Laenge ab Kopfrand, Verzoegerung in 1/8 s */
    static const int8_t drip[6][4] = {
        {-19, 3, 27, 0},
        {-10, 3, 14, 10},
        {-2, 2, 5, 30},
        {6, 3, 18, 5},
        {13, 2, 6, 24},
        {20, 3, 22, 3}};
    const int soft = ramp(m, 3000u, MELT_FULL, 0, 256); /* 0 = heil, 256 = geschmolzen */
    const int sink = ramp(m, MELT_SINK, MELT_END - 1200u, 0, 256);
    const int hop = (playing && m < MELT_SINK && beat_age < 150) ? 1 : 0;
    const int cx = ramp(m, 0, MELT_GROW, SM_BOX_R, 64);
    const int cy = ramp(m, 0, MELT_GROW, 10, 24) + hop + sink * 38 / 256;
    const int rx = ramp(m, 0, MELT_GROW, 8, MELT_R) + soft * 2 / 256 + sink * 26 / 256;
    int ry = ramp(m, 0, MELT_GROW, 8, MELT_R) - sink * 21 / 256;
    if(ry < 1) ry = 1;

    int len[6];
    for(int k = 0; k < 6; k++) {
        const uint32_t t0 = 3500u + (uint32_t)drip[k][3] * 125u;
        len[k] = ramp(m, t0, MELT_FULL + 4000u, 0, drip[k][2]);
        if(len[k] > 2) len[k] += tri(m + (uint32_t)k * 700u, 2600u, 1); /* zittert */
        len[k] = len[k] * (256 - sink) / 256;
    }
    /* erst ein schwarzer Rand, dann der helle Kopf: spaltenweise von oben bis zum tiefsten Tropfen */
    for(int pass = 0; pass < 2; pass++) {
        canvas_set_color(c, pass ? ColorWhite : ColorBlack);
        const int o = pass ? 0 : 2;
        for(int dx = -rx - o; dx <= rx + o; dx++) {
            const int ax = MIN(dx < 0 ? -dx : dx, rx);
            const int h = ry * isqrt((rx * rx + rx - ax * ax) * 16) / (rx * 4 + 2);
            int bottom = cy + h;
            for(int k = 0; k < 6; k++) {
                int d = dx - drip[k][0];
                if(d < 0) d = -d;
                const int w = drip[k][1];
                if(len[k] < 1 || d > w + 1) continue;
                /* rundes Ende; eine Spalte daneben kurzer Ansatz wie eine Kehle */
                const int l = d > w ? len[k] / 5 : len[k] - (w - isqrt(w * w - d * d));
                if(cy + h + l > bottom) bottom = cy + h + l;
            }
            const int top = cy - h - o;
            canvas_draw_box(c, cx + dx, top, 1, (size_t)MAX(1, bottom + o - top + 1));
        }
    }
    canvas_set_color(c, ColorWhite);
    if(soft > 200 && sink < 200) { /* Tropfen loesen sich und fallen schneller werdend */
        for(int k = 0; k < 3; k++) {
            static const int8_t from[3] = {-11, 5, 12};
            const int ph = (int)((m + (uint32_t)k * 900u) % 2700u) / 20; /* 0..134 */
            const int y = cy + ry + 8 + k * 2 + ph * ph / 300;
            if(ph < 90 && y < 66) {
                canvas_draw_box(c, cx + from[k] - 1, y, 3, 3);
                canvas_draw_box(c, cx + from[k], y - 3, 1, 3);
            }
        }
    }
    if(soft > 128) { /* Pfuetze: waechst, schlaegt Wellen und laeuft am Ende ab */
        const int half =
            (soft - 128) * 44 / 128 + sink * 16 / 256 - ramp(m, MELT_END - 1500u, MELT_END, 0, 62);
        for(int dx = -half; dx <= half; dx++) {
            const int edge = half - (dx < 0 ? -dx : dx);
            const int y = 62 - (edge > 8) - (edge > 20 && ((dx + (int)(m / 160u)) & 15) < 7);
            canvas_draw_box(c, 64 + dx, y, 1, (size_t)(64 - y));
        }
    }
    if(ry < 9) return; /* Kopf ist zerflossen */

    /* Gesicht, waechst mit dem Kopf mit */
    canvas_set_color(c, ColorBlack);
    const int eye_h = (ry * 5 / 9) + soft * 5 / 256, eye_w = MAX(1, ry / 7);
    const int eye_y = cy - ry * 5 / 9;
    for(int side = -1; side <= 1; side += 2) {
        const int ex = cx + side * (rx * 3 / 10);
        for(int j = 0; j < eye_h; j++) {
            /* Oval; geschmolzen haengt die untere Haelfte schmal zur Seite */
            const int v = 2 * j - eye_h + 1;
            int w = eye_w * isqrt((eye_h * eye_h - v * v) * 16) / (eye_h * 4);
            int bend = 0;
            if(j > eye_h / 2) {
                w -= (soft > 128 && w > 1) ? 1 : 0;
                bend = soft * (j - eye_h / 2) / 3 / 256 +
                       (soft > 160 ? tri(m + (uint32_t)j * 90u, 1800u, 1) : 0);
            }
            canvas_draw_box(c, ex - w + bend, eye_y + j, (size_t)(2 * w + 1), 1);
        }
    }
    const int half = rx * 6 / 10, base = cy + ry * 2 / 10;
    const int thick = ry > 14 ? 2 : 1;
    int last = base;
    for(int dx = -half; dx <= half; dx++) { /* Mund: Bogen, geschmolzen mit laufenden Wellen */
        int y = base + (half * half - dx * dx) * (ry * 4 / 10) / (half * half);
        y += wave((uint32_t)(dx + half) * 100u + m / 3u, 1000u, soft * 3 / 256);
        const int from = dx == -half ? y : MIN(last, y), to = dx == -half ? y : MAX(last, y);
        canvas_draw_box(c, cx + dx, from, 1, (size_t)(to - from + thick));
        last = y;
    }
    if(ry > 14) /* Mundwinkel */
        for(int side = -1; side <= 1; side += 2) {
            const int x = cx + side * half;
            canvas_draw_line(c, x - 2, base - 1 - side, x + 2, base - 1 + side);
            canvas_draw_line(c, x - 2, base - side, x + 2, base + side);
        }
}

/* ---------------------------------------------------------------- Szene */
void ms_saver_draw(Canvas* c, MsSaver* s) {
    const uint32_t t = s->t;
    if(s->playing && (s->step != s->last_step || t < 100)) {
        if(s->step / 4 != s->last_step / 4) s->beat_t = t;
        if(s->hit[0]) s->kick_t = t;
        if(s->hit[1] || s->hit[3]) s->clap_t = t;
        s->last_step = s->step;
    }
    const uint32_t beat_age = t - s->beat_t;
    const uint32_t kick_age = s->playing ? t - s->kick_t : 1000u;
    const uint32_t scene_t = t % SCENE_MS;
    const bool keys_scene = s->playing && ((t / SCENE_MS) % 2u) == 1u;
    const bool brk = s->playing && scene_t >= SCENE_MS - BREAK_MS;

    canvas_set_color(c, ColorBlack);
    canvas_draw_box(c, 0, 0, 128, 64);
    canvas_set_color(c, ColorWhite);
    /* Sterne, funkeln langsam */
    static const uint8_t stars[][2] = {
        {6, 4}, {27, 12}, {100, 6}, {121, 14}, {82, 2}, {92, 13}, {36, 5}, {25, 33}, {101, 36}};
    for(size_t i = 0; i < COUNT_OF(stars); i++)
        if(((t / 700u) + i) % 5u) canvas_draw_dot(c, stars[i][0], stars[i][1]);
    if(s->playing) { /* zwei Scheinwerfer schwenken, auf den Schlag heller */
        const bool bright = beat_age < 170;
        draw_beam(c, 33, 33 + tri(t, 3400u, 24), bright);
        draw_beam(c, 95, 95 - tri(t + 600u, 3400u, 24), bright);
    }
    draw_speaker(c, SPK_L, kick_age);
    draw_speaker(c, SPK_R, kick_age);

    const int32_t mt = melt_time(t);
    if(mt >= (int32_t)MELT_GROW && mt < (int32_t)(MELT_END - 1000u)) {
        melt(
            c, (uint32_t)mt, beat_age, s->playing); /* Buehne ist frei: Delfin und Pult pausieren */
        canvas_set_color(c, ColorBlack);
        return;
    }
    const int sm_x = mt < 0 ? smiley(c, s) : SM_BOX_R;

    /* Delfin: taucht zu Beginn hinter dem Pult auf, wippt und wiegt sich im Takt, schlaeft bei Stopp */
    int dx = 38, dy = 13;
    if(s->playing) {
        dy = beat_age < 150 ? 4 : (beat_age < 260 ? 3 : 2);
        dx += ((s->step / 4) % 2) ? 1 : -1;
        if(brk) dy -= beat_age < 150 ? 0 : 2;
    }
    if(t < 700) dy += (int)(40u - 40u * t / 700u);
    if(brk) { /* Arm hoch, pumpt auf den Schlag */
        const int uy = dy + 11 + (beat_age < 170 ? 4 : 0);
        draw_sprite(c, dx - 12, uy - 1, &spr_up_l);
    }
    draw_sprite(c, dx - 1, dy - 1, &spr_body);
    if(keys_scene) { /* Sonnenbrille */
        canvas_draw_box(c, dx + 26, dy + 11, 10, 5);
        canvas_draw_line(c, dx + 27, dy + 16, dx + 34, dy + 16);
        canvas_draw_line(c, dx + 13, dy + 13, dx + 26, dy + 11);
        canvas_set_color(c, ColorWhite);
        canvas_draw_line(c, dx + 28, dy + 14, dx + 30, dy + 12);
        canvas_set_color(c, ColorBlack);
    } else if(!s->playing || (t % 4000u) < 160u) { /* Augen zu: Lid als Bogen */
        canvas_set_color(c, ColorWhite);
        canvas_draw_box(c, dx + 28, dy + 11, 6, 7);
        canvas_set_color(c, ColorBlack);
        canvas_draw_line(c, dx + 29, dy + 15, dx + 32, dy + 15);
        canvas_draw_dot(c, dx + 28, dy + 14);
        canvas_draw_dot(c, dx + 33, dy + 14);
    }
    if(brk) { /* Maul auf */
        canvas_draw_line(c, dx + 38, dy + 25, dx + 46, dy + 25);
        canvas_draw_line(c, dx + 40, dy + 26, dx + 45, dy + 26);
    }

    /* Instrument */
    canvas_set_color(c, ColorWhite);
    for(int y = DESK_Y; y < PANEL_Y; y++)
        canvas_draw_box(c, desk_x(0, 1, y), y, desk_x(1, 1, y) - desk_x(0, 1, y) + 1, 1);
    canvas_set_color(c, ColorBlack);
    canvas_draw_line(c, desk_x(0, 1, DESK_Y), DESK_Y, desk_x(1, 1, DESK_Y), DESK_Y);
    int arm_l = dx + 3, arm_r = dx + 26;
    bool down_l, down_r;
    if(!keys_scene) {
        draw_drums(c, s);
        down_l = s->hit[2] || s->hit[3];
        down_r = s->hit[0] || s->hit[1];
    } else {
        const int key = draw_keys(c, s);
        down_l = down_r = false;
        if(key >= 0) { /* die naehere Flosse wandert zur gespielten Taste */
            if(key < 62) {
                arm_l = CLAMP(key - 8, dx + 14, dx - 6);
                down_l = true;
            } else {
                arm_r = CLAMP(key - 12, dx + 36, dx + 16);
                down_r = true;
            }
        }
    }
    draw_panel(c, s);
    if(s->playing || t < 700) {
        if(!brk) draw_sprite(c, arm_l, dy + (down_l ? 27 : 23), &spr_arm_l);
        draw_sprite(c, arm_r, dy + (down_r ? 27 : 23), &spr_arm_r);
    }

    canvas_set_color(c, ColorWhite);
    if(s->playing) {
        /* Noten steigen aus den Lautsprechern, wo gerade kein Smiley ist */
        for(int i = 0; i < 4; i++) {
            const uint32_t ph = (t / 40u + (uint32_t)i * 17u) % 40u;
            const int x = (i % 2 ? 110 : 6) + (int)((ph / 6u) % 2u) + (i / 2) * 7;
            const int y = 20 - (int)ph / 2;
            if(y > 5 && (x - sm_x > 16 || sm_x - x > 16)) draw_note_glyph(c, x, y);
        }
    } else {
        /* Zzz */
        const uint32_t ph = (t / 450u) % 6u;
        canvas_set_font(c, FontSecondary);
        canvas_draw_str(c, dx + 40 + (int)ph * 2, 18 - (int)ph * 2, "z");
        if(ph > 2) canvas_draw_str(c, dx + 46 + (int)ph, 12 - (int)ph, "Z");
    }
    if(mt >= 0)
        melt(
            c, (uint32_t)mt, beat_age, s->playing); /* waechst vor der Szene heran bzw. laeuft ab */
    canvas_set_color(c, ColorBlack);
}
