/** Bildschirmschoner: Buehnenszene mit Delfin und Acid-Smiley. Bekommt nur den Stand des Sequencers,
 * damit die Szene auch am PC gezeichnet werden kann (firmware/pruefungen/saver_vorschau). */
#pragma once

#include <gui/canvas.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t t; /* ms seit dem Einblenden */
    bool playing;
    uint8_t step; /* 0..15 */
    bool hit[4]; /* Kick, Snare, HiHat, Clap auf diesem Schritt */
    int16_t note; /* Synth-Note des Schritts, -1 = keine */
    /* von ms_saver_draw gefuehrt; vor dem ersten Bild auf 0 */
    uint8_t last_step;
    uint32_t beat_t, kick_t, clap_t;
} MsSaver;

void ms_saver_draw(Canvas* c, MsSaver* s);
