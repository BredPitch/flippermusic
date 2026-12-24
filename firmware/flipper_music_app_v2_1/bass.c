/**
 * Generator fuer Acid-Basslinien (Seite BASS, App 3.0). Reine Rechenlogik, am PC testbar (basstest.c).
 *
 * Eine Linie entsteht aus einem Motiv von 8 Schritten, das in der zweiten Takthaelfte mit kleinen
 * Aenderungen wiederkommt: Wiederholung macht sie eingaengig, die Abweichung haelt sie in Bewegung.
 */
#include "music_studio.h"

static uint32_t rnd(uint32_t* s) {
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x >> 8;
}

static bool chance(uint32_t* s, uint32_t percent) {
    return rnd(s) % 100u < percent;
}

/* Grundton am haeufigsten, dann Oktave; Rest aus Moll-Pentatonik oder phrygisch (kleine Sekunde) */
static uint8_t pick(uint32_t* s, uint8_t key, bool phrygian) {
    static const uint8_t minor[16] = {0, 0, 0, 0, 0, 0, 12, 12, 12, 3, 3, 7, 10, 10, 5, 15};
    static const uint8_t phryg[16] = {0, 0, 0, 0, 0, 0, 12, 12, 12, 1, 1, 7, 10, 3, 13, 8};
    return (uint8_t)(key + (phrygian ? phryg : minor)[rnd(s) % 16u]);
}

void ms_bass_generate(MsPattern* pat, uint8_t key, uint32_t seed) {
    uint32_t s = seed ? seed : 1u;
    uint8_t n[MS_STEPS], f[MS_STEPS];
    const bool phrygian = chance(&s, 40);
    const uint32_t dense = 60u + rnd(&s) % 25u;
    for(size_t i = 0; i < 8; i++) {
        n[i] = (i == 0 || chance(&s, dense)) ? pick(&s, key, phrygian) : MS_NO_NOTE;
        f[i] = chance(&s, (i & 1u) ? 40 : 25) ? MsBassAccent : 0;
        if(chance(&s, 32)) f[i] |= MsBassSlide;
    }
    n[0] = key;
    for(size_t i = 8; i < MS_STEPS; i++) {
        n[i] = n[i - 8];
        f[i] = f[i - 8];
        if(chance(&s, i < 12 ? 15 : 45)) /* zum Taktende hin freier */
            n[i] = chance(&s, dense) ? pick(&s, key, phrygian) : MS_NO_NOTE;
    }
    /* mindestens 8 Toene */
    size_t notes = 0;
    for(size_t i = 0; i < MS_STEPS; i++)
        notes += n[i] != MS_NO_NOTE;
    for(size_t i = 2; i < MS_STEPS && notes < 8; i++)
        if(n[i] == MS_NO_NOTE) {
            n[i] = pick(&s, key, phrygian);
            notes++;
        }
    /* Slide nur, wo ein anderer Ton folgt; mindestens zwei Akzente und ein Slide */
    size_t acc = 0, sl = 0, sl_at = MS_STEPS;
    for(size_t i = 0; i < MS_STEPS; i++) {
        const uint8_t next = n[(i + 1) % MS_STEPS];
        const bool can = n[i] != MS_NO_NOTE && next != MS_NO_NOTE && next != n[i];
        if(n[i] == MS_NO_NOTE) f[i] = 0;
        if(!can) f[i] &= (uint8_t)~MsBassSlide;
        if(can && sl_at == MS_STEPS) sl_at = i;
        acc += (f[i] & MsBassAccent) != 0;
        sl += (f[i] & MsBassSlide) != 0;
    }
    if(!sl &&
       sl_at == MS_STEPS) { /* Toene und Pausen im Wechsel: Oktave als Auftakt zu Schritt 1 */
        sl_at = MS_STEPS - 1;
        n[sl_at] = key + 12;
    }
    if(!sl) f[sl_at] |= MsBassSlide;
    for(size_t i = 3; i < MS_STEPS && acc < 2; i++)
        if(n[i] != MS_NO_NOTE && !(f[i] & MsBassAccent)) {
            f[i] |= MsBassAccent;
            acc++;
        }
    for(size_t i = 0; i < MS_STEPS; i++) {
        pat->bass[i] = n[i];
        pat->bflag[i] = f[i];
    }
}
