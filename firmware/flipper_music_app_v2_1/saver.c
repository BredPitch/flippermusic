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
/* Alle 6 Rundgaenge des Smileys steht er 0,5 s nach MELT_AT tanzend auf der rechten Box */
#define MELT_AT    63000u
#define MELT_EVERY 81240u
#define MELT_GROW  4000u /* waechst in die Mitte */
#define MELT_FULL  20000u /* bis hier wird alles weicher und laenger */
#define MELT_SINK  31000u /* ab hier sackt der Kopf in die Pfuetze */
#define MELT_DOWN  35800u /* alles liegt am Boden */
#define MELT_MORPH 36300u /* aus der Pfuetze steigt KEEP GROOVIN */
#define MELT_FOG2  44500u /* Nebel verdeckt die Schrift, dahinter kommt die Buehne zurueck */
#define MELT_BACK  47000u
#define MELT_END   50000u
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

/* Diskonebel: steigt vom Boden auf und verdeckt nach und nach alles, was schon gezeichnet ist.
 * level 0 = weg, 256 = dicht. Drei wandernde Wellen ergeben die Schwaden, ein 4 x 4-Raster die Graustufen.
 * Gerechnet wird je 4 x 2 Pixel, sonst kostet der Nebel zu viel Zeit */
static void fog(Canvas* c, uint32_t t, int level) {
    static const uint8_t bayer[4][4] = {
        {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    if(level <= 0) return;
    int8_t a[32], b[64], d[64];
    for(int i = 0; i < 32; i++)
        a[i] = (int8_t)wave(t + (uint32_t)i * 300u, 5200u, 40);
    for(int i = 0; i < 64; i++) {
        b[i] = (int8_t)wave(t * 2u + (uint32_t)i * 340u, 6100u, 44);
        d[i] = (int8_t)wave(t + (uint32_t)(64 - i) * 480u, 4700u, 40);
    }
    for(int y = 0; y < 64; y += 2) {
        const int front = MIN(level * 4 - (63 - y) * 8, 400);
        if(front < -62) continue;
        const bool full = front >= 320; /* dicht: Zeilen in einem Stueck loeschen */
        canvas_set_color(c, ColorBlack);
        if(full) canvas_draw_box(c, 0, y, 128, 2);
        uint8_t light[32],
            dark[32]; /* Stufe 0..16 je Zelle: so viele von 16 Punkten sind hell bzw. verdeckt */
        for(int x = 0; x < 32; x++) {
            const int n = a[x] + b[x + y / 4] + d[x + (63 - y) / 4]; /* -124..124 */
            const int cover = CLAMP(front + n / 2, 256, 0);
            const int v = cover * MAX(n + 66, 0) / 340;
            dark[x] = (uint8_t)((cover + 8) / 16);
            light[x] = (uint8_t)((v + 8) / 16);
        }
        for(int pass = full ? 1 : 0; pass < 2; pass++) {
            const uint8_t* lv = pass ? light : dark;
            canvas_set_color(c, pass ? ColorWhite : ColorBlack);
            for(int x = 0; x < 32; x++) {
                if(!lv[x]) continue;
                if(lv[x] >= 16) {
                    canvas_draw_box(c, x * 4, y, 4, 2);
                    continue;
                }
                for(int j = 0; j < 2; j++)
                    for(int i = 0; i < 4; i++)
                        if(bayer[(y + j) & 3][i] < lv[x]) canvas_draw_dot(c, x * 4 + i, y + j);
            }
        }
    }
    canvas_set_color(c, ColorWhite);
}

/* Buchstaben: 8 x 12 Zellen zu 2 x 2 Pixeln, Bit 7 = links */
enum {
    GlA,
    GlC,
    GlI,
    GlD,
    GlK,
    GlE,
    GlP,
    GlG,
    GlR,
    GlO,
    GlV,
    GlN
};
static const uint8_t glyph[12][12] = {
    {0x3C, 0x7E, 0xE7, 0xC3, 0xC3, 0xC3, 0xFF, 0xFF, 0xC3, 0xC3, 0xC3, 0xC3}, /* A */
    {0x3E, 0x7F, 0xE3, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xE3, 0x7F, 0x3E}, /* C */
    {0xFF, 0xFF, 0x3C, 0x3C, 0x3C, 0x3C, 0x3C, 0x3C, 0x3C, 0x3C, 0xFF, 0xFF}, /* I */
    {0xFC, 0xFE, 0xC7, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xC7, 0xFE, 0xFC}, /* D */
    {0xC3, 0xC7, 0xCE, 0xDC, 0xF8, 0xF0, 0xF0, 0xF8, 0xDC, 0xCE, 0xC7, 0xC3}, /* K */
    {0xFF, 0xFF, 0xC0, 0xC0, 0xC0, 0xFC, 0xFC, 0xC0, 0xC0, 0xC0, 0xFF, 0xFF}, /* E */
    {0xFE, 0xFF, 0xC3, 0xC3, 0xC3, 0xFF, 0xFE, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0}, /* P */
    {0x3E, 0x7F, 0xE3, 0xC0, 0xC0, 0xC0, 0xCF, 0xCF, 0xC3, 0xE3, 0x7F, 0x3E}, /* G */
    {0xFE, 0xFF, 0xC3, 0xC3, 0xC3, 0xFF, 0xFE, 0xDC, 0xCE, 0xC7, 0xC3, 0xC3}, /* R */
    {0x3C, 0x7E, 0xE7, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xE7, 0x7E, 0x3C}, /* O */
    {0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xE7, 0x66, 0x66, 0x7E, 0x3C, 0x18}, /* V */
    {0xC3, 0xE3, 0xE3, 0xF3, 0xF3, 0xDB, 0xDB, 0xCF, 0xCF, 0xC7, 0xC7, 0xC3}}; /* N */

/* Schmelzende Buchstaben: A C links, I D rechts. Sie laufen von oben her herunter: die Oberkante sackt je Spalte
 * verschieden weit ein, Wuelste wandern an den Balken abwaerts, von jeder Unterkante haengen Tropfen */
static void melt_letters(Canvas* c, uint32_t m, uint32_t beat_age) {
    static const uint8_t left[4] = {2, 21, 91, 110};
    /* wie weit die Oberkante einsackt, Stuetzstellen alle 4 Pixel */
    static const uint8_t sag[4][5] = {
        {8, 3, 1, 4, 9}, {7, 2, 3, 6, 9}, {3, 6, 5, 2, 5}, {2, 4, 7, 5, 9}};
    /* Tropfen: Spalte, Zeile, an deren Unterkante er haengt, groesste Laenge */
    static const uint8_t drip[4][5][3] = {
        {{0, 11, 20}, {1, 11, 8}, {6, 11, 14}, {3, 2, 5}, {4, 7, 13}},
        {{2, 11, 9}, {4, 11, 21}, {6, 11, 6}, {6, 2, 5}, {3, 1, 4}},
        {{1, 11, 15}, {3, 11, 7}, {6, 11, 22}, {0, 1, 7}, {7, 1, 4}},
        {{0, 11, 10}, {3, 11, 19}, {5, 11, 7}, {3, 1, 6}, {5, 1, 3}}};
    /* Balken, an denen Wuelste herunterlaufen: linke Spalte, Breite */
    static const uint8_t bar[4][2][2] = {
        {{0, 2}, {6, 2}}, {{0, 2}, {0, 2}}, {{2, 4}, {2, 4}}, {{0, 2}, {6, 2}}};
    for(int k = 0; k < 4; k++) {
        const uint32_t t0 = 5000u + (uint32_t)k * 450u; /* fallen nacheinander aus dem Nebel */
        if(m < t0) continue;
        const int soft = ramp(m, t0 + 1500u, MELT_FULL + 2000u, 0, 256);
        const int sink = ramp(m, MELT_SINK - 1500u + (uint32_t)k * 300u, MELT_DOWN - 600u, 0, 256);
        int top = ramp(m, t0, t0 + 380u, -26, 12) + sink * 49 / 256;
        if(!sink && beat_age < 150 && ((m / 480u) & 1u) == (uint32_t)(k & 1)) top--;
        int8_t edge[16][13]; /* Oberkante jeder Zelle je Pixelspalte, [12] = Unterkante */
        for(int x = 0; x < 16; x++) {
            const int sg = (sag[k][x / 4] * (4 - x % 4) + sag[k][x / 4 + 1] * (x % 4)) * soft / 4;
            for(int y = 0; y <= 12; y++) {
                const int v = y * 2 * 256 + sg * (12 - y) / 12 + soft * y * 4 / 11;
                edge[x][y] = (int8_t)(top + v / 256 * (256 - sink) / 256);
            }
        }
        canvas_set_color(c, ColorWhite);
        int sway[12];
        for(int y = 0; y < 12; y++) {
            sway[y] = left[k] +
                      wave(m + (uint32_t)(y * 170 + k * 500), 2300u, 2) * soft * y / (256 * 11);
            for(int x = 0; x < 16; x++)
                if((glyph[k][y] & (0x80u >> (x / 2))) && edge[x][y] < 64)
                    canvas_draw_box(
                        c, sway[y] + x, edge[x][y], 1, (size_t)MAX(1, edge[x][y + 1] - edge[x][y]));
        }
        for(int d = 0; d < 5; d++) {
            const int x = drip[k][d][0], y0 = drip[k][d][1];
            int len = drip[k][d][2] * soft / 256;
            if(len > 2) len += tri(m + (uint32_t)(d * 700 + k * 300), 2600u, 1);
            len = len * (256 - sink) / 256;
            if(len < 1) continue;
            const int px = sway[y0] + x * 2, y = edge[x * 2][y0 + 1];
            const int w = y0 == 11 ? 3 : 2;
            canvas_draw_box(c, px, y - 1, (size_t)w, (size_t)(len + 1));
            if(w == 3) canvas_draw_dot(c, px + 1, y + len);
            if(d == 0 && soft == 256 && !sink) { /* loser Tropfen */
                const int ph = (int)((m + (uint32_t)(k * 700)) % 3300u) / 20;
                const int fy = y + len + ph * ph / 250;
                if(fy < 62) canvas_draw_box(c, px, fy, 2, 3);
            }
        }
        if(soft > 40 &&
           !sink) /* Wuelste: loesen sich an der Oberkante und laufen den Balken hinab */
            for(int d = 0; d < 2; d++) {
                const uint32_t per = 3400u + (uint32_t)d * 900u;
                const int ph = (int)((m + (uint32_t)(k * 1300 + d * 1700)) % per);
                const int x = bar[k][d][0], w = bar[k][d][1] * 2;
                const int y0 = edge[x * 2][0] + 2, y1 = edge[x * 2][12];
                const int y = y0 + (int)((int64_t)(y1 - y0) * ph / (int)per * ph / (int)per);
                const int px = sway[MIN(11, MAX(0, (y - top) / 3))] + x * 2;
                canvas_set_color(c, ColorWhite);
                /* Wulst: ragt links und rechts einen Pixel heraus, darunter eine Kerbe */
                canvas_draw_box(c, px - 1, y - 2, (size_t)(w + 2), 4);
                canvas_set_color(c, ColorBlack);
                canvas_draw_dot(c, px, y + 3);
                canvas_draw_dot(c, px + w - 1, y + 3);
                canvas_set_color(c, ColorWhite);
            }
        if(soft > 150) { /* kleine Pfuetze je Buchstabe */
            const int w = (soft - 150) * 16 / 106 + sink * 6 / 256;
            canvas_draw_box(c, left[k] + 8 - w / 2, 62, (size_t)w, 2);
        }
    }
}

/* Pfuetze ueber die ganze Breite: half = halbe Breite */
static void puddle(Canvas* c, uint32_t m, int half) {
    if(half <= 0) return;
    for(int dx = -half; dx <= half; dx++) {
        const int edge = half - (dx < 0 ? -dx : dx);
        const int y = 62 - (edge > 8) - (edge > 20 && ((dx + (int)(m / 160u)) & 15) < 7);
        canvas_draw_box(c, 64 + dx, y, 1, (size_t)(64 - y));
    }
}

/* Aus der Masse am Boden ziehen sich die Buchstaben KEEP GROOVIN hoch, stehen und huepfen im Takt */
static void keep_groovin(Canvas* c, uint32_t m, uint32_t beat_age) {
    static const uint8_t text[11] = {GlK, GlE, GlE, GlP, GlG, GlR, GlO, GlO, GlV, GlI, GlN};
    canvas_set_color(c, ColorWhite);
    puddle(c, m, ramp(m, MELT_MORPH + 1500u, MELT_MORPH + 4600u, 63, 0));
    for(int k = 0; k < 11; k++) {
        const bool low = k >= 4;
        const int left = low ? 1 + (k - 4) * 18 : 29 + k * 18;
        int top = low ? 36 : 6;
        const uint32_t t0 = MELT_MORPH + (low ? 1500u + (uint32_t)((k - 4) * 3 % 7) * 130u :
                                                (uint32_t)(k * 3 % 4) * 200u);
        if(m < t0) continue;
        if(m > MELT_MORPH + 4300u && beat_age < 170 && ((m / 480u + (uint32_t)k) & 1u)) top -= 2;
        for(int x = 0; x < 8; x++) {
            /* Jede Spalte steigt als geschlossene Masse, benachbarte fast gleich schnell. Oben angekommen laufen
             * die Loecher und der Raum unter dem Buchstaben leer, der Rest haengt noch kurz als Faden */
            const uint32_t tc =
                t0 + (uint32_t)(200 + wave((uint32_t)(x * 150 + k * 700), 1500u, 200));
            const int lin = ramp(m, tc, tc + 1300u, 0, 256);
            if(!lin) continue;
            const int up = 256 - (256 - lin) * (256 - lin) / 256; /* schnell hoch, sanft an */
            const int open =
                ramp(m, tc + 800u, tc + 2000u + (uint32_t)((x * 5 + k) % 4) * 150u, 0, 256);
            const int px = left + x * 2 +
                           wave(m + (uint32_t)(x * 60 + k * 400), 1100u, 2) * (256 - lin) / 256;
            int gap = -1; /* Oberkante des Lochs */
            for(int j = 0; j <= 12; j++) {
                const int y = 63 + (top + j * 2 - 63) * up / 256;
                const bool on = j < 12 && (glyph[text[k]][j] & (0x80u >> x));
                if(on || j == 12) {
                    const int end = j == 12 ? 63 : y;
                    if(gap >= 0 && end > gap) {
                        const int len = (end - gap) * (256 - open) / 256;
                        if(len > 0)
                            canvas_draw_box(
                                c, px, gap, (j == 12 && open > 90) ? 1 : 2, (size_t)len);
                    }
                    if(j == 12) break;
                    const int next = 63 + (top + (j + 1) * 2 - 63) * up / 256;
                    canvas_draw_box(c, px, y, 2, (size_t)MAX(1, next - y));
                    gap = next;
                }
            }
        }
    }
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
    const int sink = ramp(m, MELT_SINK, MELT_DOWN, 0, 256);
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
    if(soft > 128) /* Pfuetze: waechst und schlaegt Wellen */
        puddle(c, m, MIN(63, (soft - 128) * 44 / 128 + sink * 20 / 256));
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

/* ---------------------------------------------------------------- Traum (Stopp) */
#define DREAM_WAIT  4000u /* erst schlafen */
#define DREAM_CYCLE 20000u
#define DREAM_LEN   15000u /* davon mit Blase, zwei Szenen im Wechsel */

/* Delfin in halber Groesse (jede zweite Zeile des grossen), 24 x 16 */
static void mini_dolphin(Canvas* c, int x, int y, bool flip, int bottom) {
    canvas_set_color(c, ColorWhite);
    for(uint32_t i = 0; i < spr_body.n_fill; i++) {
        const int fx = spr_body.fill[i][0], fy = spr_body.fill[i][1],
                  w = (spr_body.fill[i][2] + 1) / 2;
        if((fy & 1) || !w || y + fy / 2 > bottom) continue;
        canvas_draw_box(c, flip ? x + 24 - fx / 2 - w : x + fx / 2, y + fy / 2, (size_t)w, 1);
    }
    canvas_set_color(c, ColorBlack);
    canvas_draw_box(c, flip ? x + 7 : x + 15, y + 6, 2, 3); /* Auge */
    canvas_draw_line(c, flip ? x : x + 18, y + 12, flip ? x + 5 : x + 23, y + 12); /* Maul */
    canvas_draw_frame(c, flip ? x + 17 : x + 4, y + 7, 3, 5); /* Kopfhoerer */
}

/* Beide traeumen dieselbe Szene: eine Blase, von jedem Schlaefer fuehren kleine Blasen hin. false = gerade keine */
static bool dream(Canvas* c, uint32_t t) {
    if(t < DREAM_WAIT) return false;
    const uint32_t d = (t - DREAM_WAIT) % DREAM_CYCLE;
    if(d >= DREAM_LEN) return false;
    static const uint8_t dots[6][4] = {/* x, y, Radius, ab (1/10 s) */
                                       {61, 13, 1, 1},
                                       {104, 5, 1, 2},
                                       {94, 3, 1, 4},
                                       {59, 8, 1, 6},
                                       {83, 4, 2, 6},
                                       {70, 4, 2, 8}};
    canvas_set_color(c, ColorWhite);
    for(int k = 0; k < 6; k++)
        if(d > dots[k][3] * 100u) canvas_draw_circle(c, dots[k][0], dots[k][1], dots[k][2]);
    if(d < 1000 || d > DREAM_LEN - 250u) return true; /* am Ende platzt zuerst die grosse */
    /* Wolke: heller Rand, innen dunkel; waechst aus der Mitte */
    const int g = ramp(d, 1000u, 1500u, 60, 256);
    static const int8_t puff[10][3] = {
        {-19, 7, 7},
        {-20, -5, 7},
        {-10, -9, 7},
        {1, -10, 6},
        {11, -9, 7},
        {20, -5, 7},
        {20, 7, 7},
        {10, 10, 7},
        {-1, 11, 6},
        {-11, 10, 7}};
    const int bx = 28, by = 18;
    for(int pass = 0; pass < 2; pass++) {
        canvas_set_color(c, pass ? ColorBlack : ColorWhite);
        for(int k = 0; k < 10; k++)
            canvas_draw_disc(
                c,
                bx + puff[k][0] * g / 256,
                by + puff[k][1] * g / 256,
                (size_t)(puff[k][2] * g / 256 + 1 - pass));
    }
    canvas_draw_box(
        c, bx - 22 * g / 256, by - 11 * g / 256, (size_t)(45 * g / 256), (size_t)(23 * g / 256));
    if(d < 1500) return true;
    const uint32_t beat = t / 480u; /* getraeumt wird in 125 BPM */
    const bool hit = t % 480u < 170u;
    if(((d - 1500u) / 6700u) % 2u == 0u) { /* Auftritt: Delfin am Pult, Smiley tanzt daneben */
        mini_dolphin(c, bx - 25, by - 11 + (hit ? 1 : 0), false, by + 4);
        canvas_set_color(c, ColorBlack);
        canvas_draw_box(c, bx - 25, by + 4, 25, 9);
        canvas_set_color(c, ColorWhite);
        canvas_draw_line(c, bx - 21, by + 1, bx - 24, by - (hit ? 2 : 6)); /* Flosse pumpt */
        canvas_draw_frame(c, bx - 24, by + 5, 23, 7);
        for(uint32_t k = 0; k < 4; k++)
            canvas_draw_box(
                c,
                bx - 21 + (int)k * 5,
                by + 7,
                (beat & 3u) == k ? 3 : 1,
                (beat & 3u) == k ? 3 : 1);
    } else { /* Tanz: der Delfin huepft und dreht sich zum Smiley und zurueck */
        const bool flip = (beat & 2u) != 0u;
        const int y = by - 7 - (hit ? 0 : 3);
        mini_dolphin(c, bx - 23, y, flip, by + 11);
        canvas_set_color(c, ColorWhite);
        const int up = (beat & 1u) ? 5 : -3;
        canvas_draw_line(c, bx - 20, y + 14, bx - 24, y + 14 - up);
        canvas_draw_line(c, bx - 5, y + 14, bx - 1, y + 14 + up);
        canvas_draw_line(c, bx - 19, by + 12, bx + 19, by + 12);
    }
    draw_smiley(c, bx + 12, by + 11, 1, SmDance, t / 240u);
    canvas_set_color(c, ColorWhite);
    return true;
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
    const int32_t mt = s->playing ? melt_time(t) : -1; /* wer schlaeft, schmilzt nicht */
    if(mt >= (int32_t)MELT_GROW && mt < (int32_t)MELT_BACK) {
        /* Buehne frei: Delfin, Pult und Boxen sind im Nebel verschwunden */
        const uint32_t m = (uint32_t)mt;
        if(m < MELT_MORPH) {
            fog(c, t, ramp(m, MELT_GROW, 7400u, 256, 0));
            melt_letters(c, m, beat_age);
            melt(c, m, beat_age, true);
        } else {
            keep_groovin(c, m, beat_age);
            fog(c, t, ramp(m, MELT_FOG2, MELT_BACK, 0, 256));
        }
        canvas_set_color(c, ColorBlack);
        return;
    }
    const bool growing = mt >= 0 && mt < (int32_t)MELT_GROW;
    const int haze = mt < 0  ? 0 :
                     growing ? ramp((uint32_t)mt, 0, MELT_GROW - 200u, 0, 256) :
                               ramp((uint32_t)mt, MELT_BACK, MELT_END, 256, 0);
    if(haze >= 224) { /* alles verdeckt: die Buehne gar nicht erst zeichnen */
        fog(c, t, haze);
        if(growing) melt(c, (uint32_t)mt, beat_age, true);
        canvas_set_color(c, ColorBlack);
        return;
    }
    if(s->playing) { /* zwei Scheinwerfer schwenken, auf den Schlag heller */
        const bool bright = beat_age < 170;
        draw_beam(c, 33, 33 + tri(t, 3400u, 24), bright);
        draw_beam(c, 95, 95 - tri(t + 600u, 3400u, 24), bright);
    }
    draw_speaker(c, SPK_L, kick_age);
    draw_speaker(c, SPK_R, kick_age);

    const int sm_x = growing ? SM_BOX_R : smiley(c, s);

    /* Delfin: taucht zu Beginn hinter dem Pult auf, wippt und wiegt sich im Takt, schlaeft bei Stopp */
    int dx = s->playing ? 38 : 50,
        dy = 13; /* schlafend weiter rechts: links ist Platz fuer die Traumblase */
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
        /* Traumblase oder Zzz */
        if(!dream(c, t)) {
            const uint32_t ph = (t / 450u) % 6u;
            canvas_set_font(c, FontSecondary);
            canvas_draw_str(c, dx + 38 + (int)ph * 2, 18 - (int)ph * 2, "z");
            if(ph > 2) canvas_draw_str(c, dx + 43 + (int)ph, 12 - (int)ph, "Z");
        }
    }
    if(growing) { /* Nebel steigt vor der Buehne auf, der Smiley waechst davor */
        fog(c, t, haze);
        melt(c, (uint32_t)mt, beat_age, true);
    } else if(mt >= 0) {
        fog(c, t, haze);
    }
    canvas_set_color(c, ColorBlack);
}
