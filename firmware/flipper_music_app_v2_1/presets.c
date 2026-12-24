/**
 * Presets (App 2.9): fertige Grooves mit Klang- und Effekteinstellungen.
 * Tempo, Swing und Grundfiguren nach Tutorials (Quellen: README, Abschnitt SETS); Basslinien und Klang sind eigene.
 *
 * Drums: X = normal, o = leise (Ghost Note), . = Pause. Vier Zeichen = ein Viertel.
 * Das Master-Filter liegt auch auf den Drums, deshalb bleibt es ueberall recht weit offen.
 * Delay 3/16 passt erst ab 86 BPM in den Puffer.
 */
#include "music_studio.h"

/* MPC-Swing in Prozent (50 = gerade, 66 = Triole) -> Regler 0..127 */
#define SW(pct)     ((uint8_t)(((pct) - 50) * 381 / 50))
#define LFO(bars16) ((uint8_t)((bars16) * 16 + 8)) /* Stufe: 0 = 4 bar, 1 = 2 bar, 2 = 1 bar ... */

static const MsBassPreset acid_bass = {
    .notes =
        {{33, 0, 33, 45, 0, 33, 36, 0, 33, 33, 0, 45, 43, 0, 31, 33},
         {33, 0, 33, 45, 0, 33, 36, 0, 33, 40, 0, 45, 48, 46, 43, 31}},
    .flags = {"a.s..sa..a.b..s.", "a.s..sa.sa.bs.sa"},
    .wave = 0,
    .cut = 34,
    .res = 104,
    .env = 78,
    .dec = 52,
    .acc = 92,
    .drive = 52,
    .level = 104,
};

static const MsPreset presets[] = {
    {
        /* rollend: Ghost-Kick vor Schlag 2 und 4, Offbeat-Hat ueber leisen Sechzehnteln */
        .name = "Techno",
        .bpm = 131,
        .swing = SW(52),
        .drums =
            {{"X..oX...X..oX...", "......o..o....o.", "ooXoooXoooXoooXo", "....X.......X..o"},
             {"X..oX...X..oX.o.", "......o..o..o.o.", "ooXoooXoooXooXXo", "....X..o....X.o."}},
        .notes =
            {{0, 41, 41, 41, 0, 41, 41, 41, 0, 41, 41, 41, 0, 41, 44, 41},
             {0, 41, 41, 41, 0, 41, 41, 53, 0, 41, 41, 41, 0, 39, 44, 41}},
        .tune = {-1, -5, 0, 0},
        .ddecay = {70, 50, 50, 56},
        .filter = 108,
        .resonance = 28,
        .attack = 0,
        .release = 36,
        .decay = 62,
        .sustain = 10,
        .wave = MsWaveSaw,
        .drive = 28,
        .dly_time = 3,
        .dly_fb = 50,
        .dly_mix = 20,
        .lfo_rate = LFO(0),
        .lfo_depth = 26,
        .lfo_wave = MsLfoSine,
    },
    {
        .name = "Acid",
        .bpm = 128,
        .swing = SW(50),
        .drums =
            {{"X...X...X...X...", "................", "..X...X...X...X.", "....X.......X..."},
             {"X...X...X...X..o", "..........o.ooXX", "..X...X...X.o.X.", "....X.......X..."}},
        .tune = {0, 0, 0, 0},
        .ddecay = {66, 56, 80, 64},
        .filter = 122,
        .resonance = 8,
        .attack = 0,
        .release = 34,
        .decay = 70,
        .sustain = 40,
        .wave = MsWaveSquare,
        .drive = 10,
        .dly_time = 3,
        .dly_fb = 40,
        .dly_mix = 18,
        .lfo_rate = LFO(0),
        .lfo_depth = 0,
        .lfo_wave = MsLfoTriangle,
        .bass = &acid_bass,
    },
    {
        /* offene Hat auf den Offbeats, leise Hats auf den geraden Sechzehnteln, Zusatz-Kick am Taktende */
        .name = "House",
        .bpm = 124,
        .swing = SW(55),
        .drums =
            {{"X...X...X...X.o.", "................", ".oXo.oXo.oXo.oXo", "....X.......X..."},
             {"X...X..oX...X...", ".......o.......o", ".oXo.oXo.oXo.oXo", "....X.......X..o"}},
        .notes =
            {{48, 0, 0, 48, 0, 0, 51, 0, 0, 48, 0, 0, 46, 0, 43, 0},
             {48, 0, 0, 48, 0, 0, 51, 0, 0, 53, 0, 51, 0, 0, 46, 0}},
        .tune = {0, 2, 0, 0},
        .ddecay = {64, 50, 78, 64},
        .filter = 118,
        .resonance = 14,
        .attack = 0,
        .release = 40,
        .decay = 70,
        .sustain = 50,
        .wave = MsWaveSquare,
        .drive = 12,
        .dly_time = 2,
        .dly_fb = 30,
        .dly_mix = 8,
        .lfo_rate = LFO(2),
        .lfo_depth = 0,
        .lfo_wave = MsLfoSine,
    },
    {
        /* mehr Swing, leise Kicks, Akkordton auf dem ersten Offbeat mit Echo */
        .name = "Deep House",
        .bpm = 122,
        .swing = SW(58),
        .drums =
            {{"X...X...X..oX...", ".......o.o......", "o.Xo..X.o.Xo.oX.", "....X.......X..."},
             {"X...X..oX...X.o.", ".......o.o.....o", "o.Xo..X.o.Xo.oXo", "....X.......X..."}},
        .notes =
            {{48, 0, 63, 0, 0, 0, 0, 48, 0, 0, 46, 0, 0, 0, 58, 0},
             {44, 0, 60, 0, 0, 0, 0, 44, 0, 0, 43, 0, 0, 58, 0, 0}},
        .tune = {-1, 4, 1, -1},
        .ddecay = {68, 44, 70, 60},
        .filter = 108,
        .resonance = 16,
        .attack = 4,
        .release = 46,
        .decay = 95,
        .sustain = 85,
        .wave = MsWaveTriangle,
        .drive = 10,
        .dly_time = 3,
        .dly_fb = 60,
        .dly_mix = 46,
        .lfo_rate = LFO(1),
        .lfo_depth = 16,
        .lfo_wave = MsLfoSine,
    },
    {
        /* Boom Bap: Kick auf 1 und um Schlag 3, Snare-Geister, Hats in Achteln laut/leise */
        .name = "Hip-Hop",
        .bpm = 88,
        .swing = SW(60),
        .drums =
            {{"X......oX.X.....", "....X..o.o..X...", "X.o.X.o.X.o.X.o.", "....o.......o..."},
             {"X......X..X....o", "....X..o....X..o", "X.o.X.ooX.o.X.X.", "....o.......o..."}},
        .notes =
            {{40, 0, 0, 0, 0, 0, 0, 40, 43, 0, 45, 0, 0, 0, 0, 0},
             {40, 0, 0, 0, 0, 0, 0, 40, 0, 0, 47, 0, 45, 0, 43, 0}},
        .tune = {-1, -2, -2, -2},
        .ddecay = {66, 66, 48, 54},
        .filter = 104,
        .resonance = 10,
        .attack = 2,
        .release = 44,
        .decay = 90,
        .sustain = 80,
        .wave = MsWaveTriangle,
        .drive = 30,
        .dly_time = 2,
        .dly_fb = 30,
        .dly_mix = 0,
        .lfo_rate = LFO(2),
        .lfo_depth = 0,
        .lfo_wave = MsLfoSine,
    },
    {
        /* Halftime: Clap auf Schlag 3, der tiefe Sinus folgt der Kick und gleitet (808) */
        .name = "Trap",
        .bpm = 140,
        .swing = SW(50),
        .drums =
            {{"X.....X...X.....", "..............oo", "X.o.X.o.X.o.XoXo", "........X......."},
             {"X..X......X..X..", "........o.......", "X.oXX.o.X.o.X.oX", "........X......."}},
        .notes =
            {{36, 0, 0, 0, 0, 0, 36, 0, 0, 0, 39, 0, 0, 0, 0, 0},
             {36, 0, 0, 36, 0, 0, 0, 0, 0, 0, 34, 0, 0, 31, 0, 0}},
        .tune = {-3, 3, 3, 0},
        .ddecay = {60, 34, 26, 52},
        .filter = 120,
        .resonance = 8,
        .attack = 0,
        .release = 92,
        .decay = 110,
        .sustain = 110,
        .wave = MsWaveSine,
        .glide = 34,
        .drive = 30,
        .dly_time = 3,
        .dly_fb = 30,
        .dly_mix = 0,
        .lfo_rate = LFO(2),
        .lfo_depth = 0,
        .lfo_wave = MsLfoSine,
    },
    {
        /* A = One Drop (Schlag 1 frei, Kick und Rim zusammen), B = Steppers (Kick auf jedem Viertel).
         * Halbes Tempo gezaehlt (72 statt 144), damit der Swing auf den Hats liegt. Hohe Noten = Skank auf den Offbeats */
        .name = "Dub",
        .bpm = 72,
        .swing = SW(60),
        .drums =
            {{"....X.......X...", "....X.......X...", "X.X.XoX.X.X.XoX.", "................"},
             {"X...X...X...X...", "....X..o....X..o", "X.X.XoX.X.X.XoXo", "................"}},
        .notes =
            {{45, 0, 57, 0, 0, 0, 57, 45, 48, 0, 57, 0, 0, 43, 57, 0},
             {41, 0, 57, 0, 0, 0, 57, 41, 43, 0, 59, 0, 0, 43, 59, 0}},
        .tune = {-2, 5, 0, 0},
        .ddecay = {72, 46, 44, 64},
        .filter = 104,
        .resonance = 18,
        .attack = 2,
        .release = 42,
        .decay = 80,
        .sustain = 60,
        .wave = MsWaveTriangle,
        .drive = 20,
        .dly_time = 2,
        .dly_fb = 88,
        .dly_mix = 44,
        .lfo_rate = LFO(1),
        .lfo_depth = 22,
        .lfo_wave = MsLfoSine,
    },
    {
        /* gerade Kick, Bewegung nur aus Echo (punktierte Achtel) und langsamem Filter */
        .name = "Dub Techno",
        .bpm = 126,
        .swing = SW(50),
        .drums =
            {{"X...X...X...X...", "............o...", "..X...X...X...X.", ".......o.....o.."},
             {"X...X...X...X...", "....o.......o...", "..X...X...X...Xo", ".....o.....o...."}},
        .notes =
            {{39, 0, 0, 63, 0, 0, 0, 0, 0, 0, 66, 0, 39, 0, 0, 0},
             {39, 0, 0, 63, 0, 0, 58, 0, 0, 0, 0, 0, 44, 0, 0, 0}},
        .tune = {-2, 0, 0, 4},
        .ddecay = {74, 60, 56, 40},
        .filter = 102,
        .resonance = 24,
        .attack = 2,
        .release = 40,
        .decay = 96,
        .sustain = 70,
        .wave = MsWaveSquare,
        .drive = 14,
        .dly_time = 3,
        .dly_fb = 92,
        .dly_mix = 84,
        .lfo_rate = LFO(0),
        .lfo_depth = 36,
        .lfo_wave = MsLfoSine,
    },
    {
        /* 2-Step: Kick auf 1 und dem Offbeat von Schlag 3, viel Swing, Rim-Geister */
        .name = "UK Garage",
        .bpm = 132,
        .swing = SW(66),
        .drums =
            {{"X.........X.....", "...o...o.o.....o", "..Xo..X..oX...Xo", "....X.......X..."},
             {"Xo........X..o..", "...o...o......oo", "..Xo..Xo.oX...Xo", "....X.......X..."}},
        .notes =
            {{43, 0, 0, 55, 0, 0, 43, 0, 0, 46, 0, 0, 0, 53, 0, 0},
             {39, 0, 0, 51, 0, 0, 39, 0, 0, 41, 0, 0, 0, 53, 0, 50}},
        .tune = {1, 5, 2, 1},
        .ddecay = {58, 40, 56, 58},
        .filter = 118,
        .resonance = 14,
        .attack = 0,
        .release = 38,
        .decay = 72,
        .sustain = 80,
        .wave = MsWaveSquare,
        .drive = 26,
        .dly_time = 3,
        .dly_fb = 36,
        .dly_mix = 14,
        .lfo_rate = LFO(2),
        .lfo_depth = 0,
        .lfo_wave = MsLfoSine,
    },
    {
        /* Two-Step: Kick 1 und 11, Snare 5 und 13, dazwischen leise Snares */
        .name = "Drum+Bass",
        .bpm = 174,
        .swing = SW(52),
        .drums =
            {{"X.........X.....", "....X..o.o..X...", "X.X.X.XoXoX.X.X.", "................"},
             {"X.........X..o..", "....X.oo.o..X..o", "X.X.X.XoXoX.X.Xo", "................"}},
        .notes =
            {{41, 0, 0, 0, 0, 0, 0, 41, 0, 0, 44, 0, 0, 0, 0, 39},
             {41, 0, 0, 0, 0, 0, 0, 41, 0, 0, 48, 0, 46, 0, 44, 0}},
        .tune = {2, 2, 1, 0},
        .ddecay = {50, 60, 44, 64},
        .filter = 116,
        .resonance = 18,
        .attack = 0,
        .release = 50,
        .decay = 96,
        .sustain = 90,
        .wave = MsWaveSaw,
        .glide = 20,
        .drive = 36,
        .dly_time = 3,
        .dly_fb = 30,
        .dly_mix = 0,
        .lfo_rate = LFO(4),
        .lfo_depth = 14,
        .lfo_wave = MsLfoSine,
    },
};

uint8_t ms_preset_count(void) {
    return COUNT_OF(presets);
}

const MsPreset* ms_preset_get(uint8_t i) {
    return &presets[i % COUNT_OF(presets)];
}

/* Pattern und Klang uebernehmen. Lautstaerke, MIDI und Chaos-Schalter bleiben, wie sie sind. */
void ms_preset_apply(const MsPreset* s, MsParams* p, MsPattern pats[2]) {
    for(size_t k = 0; k < 2; k++)
        for(size_t i = 0; i < MS_STEPS; i++) {
            for(size_t t = 0; t < MS_TRACK_SYN; t++) {
                const char c = s->drums[k][t][i];
                pats[k].steps[t][i] = c == 'X' ? MsStepOn : (c == 'o' ? MsStepSoft : MsStepOff);
                pats[k].flip[t][i] = false;
            }
            pats[k].notes[i] = s->notes[k][i] ? s->notes[k][i] : MS_NO_NOTE;
            pats[k].chaos_notes[i] = MS_NO_NOTE;
            const uint8_t bn = s->bass ? s->bass->notes[k][i] : 0;
            const char bf = s->bass ? s->bass->flags[k][i] : '.';
            pats[k].bass[i] = bn ? bn : MS_NO_NOTE;
            pats[k].bflag[i] = (uint8_t)((bf == 'a' || bf == 'b' ? MsBassAccent : 0) |
                                         (bf == 's' || bf == 'b' ? MsBassSlide : 0));
        }
    for(size_t t = 0; t < MS_TRACK_SYN; t++) {
        p->tune[t] = s->tune[t];
        p->ddecay[t] = s->ddecay[t];
    }
    for(size_t t = 0; t < MS_TRACKS; t++)
        p->mute[t] = false;
    p->bass_mute = false;
    if(s->bass) {
        const MsBassPreset* b = s->bass;
        p->bass_wave = b->wave;
        p->bass_cut = b->cut;
        p->bass_res = b->res;
        p->bass_env = b->env;
        p->bass_dec = b->dec;
        p->bass_acc = b->acc;
        p->bass_drive = b->drive;
        p->bass_level = b->level;
        p->bass_key = b->notes[0][0];
    }
    p->pat_mode = MsPatAB;
    p->bpm = s->bpm;
    p->swing = s->swing;
    p->filter = s->filter;
    p->resonance = s->resonance;
    p->attack = s->attack;
    p->release = s->release;
    p->decay = s->decay;
    p->sustain = s->sustain;
    p->wave = s->wave;
    p->envmod = s->envmod;
    p->glide = s->glide;
    p->drive = s->drive;
    p->crush = 0;
    p->dly_time = s->dly_time;
    p->dly_fb = s->dly_fb;
    p->dly_mix = s->dly_mix;
    p->lfo_dest = MsLfoFilter;
    p->lfo_wave = s->lfo_wave;
    p->lfo_sync = true;
    p->lfo_rate = s->lfo_rate;
    p->lfo_depth = s->lfo_depth;
}
