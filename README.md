# Music Studio Shield for Flipper Zero

**Turn your Flipper Zero into a drum machine and synthesizer.** The app has its own sound engine: 16-step drums, a four-voice synth,
a 303-style acid bass, effects, an LFO, your own samples and MIDI. The shield adds an amplifier, four knobs and four buttons.
It is a through-hole soldering kit for beginners, made as a 40C3 special edition.

**You don't need the shield to try it:** the app also plays through the Flipper's built-in speaker.

| | | |
|:---:|:---:|:---:|
| [![DRUMS](docs/screens/drums.png)](#drums) | [![SYNTH](docs/screens/synth.png)](#synth) | [![BASS](docs/screens/bass.png)](#bass) |
| [![KIT](docs/screens/kit.png)](#kit) | [![FX](docs/screens/fx.png)](#fx) | [![LFO](docs/screens/lfo.png)](#lfo) |
| [![SOUND](docs/screens/sound.png)](#sound) | [![CHAOS](docs/screens/chaos.png)](#chaos) | [![SETS](docs/screens/presets.png)](#sets) |

[Install](#install) · [First beat](#your-first-beat-in-one-minute) · [Controls](#controls) · [All pages](#the-nine-pages) · [Recording](#record-live) · [Pads](#pad-mode) ·
[Samples](#your-own-samples) · [MIDI](#midi) · [Help](#something-not-working) · [Hardware](#hardware) · 🇩🇪 [Bedienung auf Deutsch](firmware/flipper_music_app_v2_1/README.md)

---

## Install

1. Download the file that matches the firmware on your Flipper:

   | Firmware | File |
   |---|---|
   | Official 1.5.1 | [music_studio_v3_2_official_fw1.5.1_api88.fap](firmware/build/music_studio_v3_2_official_fw1.5.1_api88.fap) |
   | Momentum mntm-012 | [music_studio_v3_2_momentum_mntm-012_api87.fap](firmware/build/music_studio_v3_2_momentum_mntm-012_api87.fap) |
   | Unleashed unlshd-097 | [music_studio_v3_2_unleashed_unlshd-097_api88.fap](firmware/build/music_studio_v3_2_unleashed_unlshd-097_api88.fap) |

2. Copy it to the SD card into `apps/Media/`, for example with qFlipper or the Flipper mobile app.
3. With shield: plug it in first. Then start **Apps → Media → Music Studio**.

The app detects the shield when it starts. Without a shield it switches to the Flipper's own speaker.

## Your first beat in one minute

1. Press **Back** until you see **PRESETS**. Pick a groove with **↑ ↓** and load it with **OK**.
2. Hold **OK**. The groove plays.
3. Press **Back** once to get to **DRUMS**. Move with the arrow keys and press **OK** to set or remove steps while it plays.
4. Press **Back** twice more for **BASS** and turn the knobs (without shield: press **←** on step 1 to open the list of sound settings).
5. Do you like it? Go back to **SETS**, press **→** for **MY SETS**, choose a slot and hold **OK** to save.

## Controls

These work on every page:

| Key | What it does |
|---|---|
| **Back** | next page: DRUMS → SYNTH → BASS → KIT → FX → LFO → SOUND → CHAOS → SETS |
| **SHIFT + Back** | previous page (SHIFT is a button on the shield) |
| **hold Back** | leave the app. Your session is saved and comes back next time |

### On the shield

| Control | Normal | With SHIFT held |
|---|---|---|
| **PLAY** | start / stop | pattern A → B → A+B |
| **REC** | live recording on / off (red LED) | [pad mode](#pad-mode) on |
| **CHAOS** | [chaos mode](#chaos) on / off | panic: chaos off, random changes thrown away |
| **FILTER** | how bright everything sounds (drums and synth) | see below |
| **RESONANCE** | emphasis at the filter edge, up to whistling | see below |
| **ATTACK** | how slowly synth notes fade in | see below |
| **RELEASE** | how long synth notes and drums ring out | see below |

Turn a knob and its name and value appear at the bottom of the screen:

<img src="docs/screens/knob_value.png" width="384" alt="Turning the FILTER knob shows its name and value">

### Second knob layer

Hold **SHIFT** and the four knobs control something else. A box on the screen shows what.
A knob takes over only after you move it a little, so values never jump.

<img src="docs/screens/shift_layer.png" width="384" alt="DRUMS page with SHIFT held: the knobs are now Tune, Decay, Swing and BPM">

| Page | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
|---|---|---|---|---|
| DRUMS, KIT | tune of the track | decay of the track | swing | tempo |
| DRUMS, synth track | note of the step | glide | swing | tempo |
| SYNTH | note | octave | decay | sustain |
| BASS | accent | drive | level | tempo |
| BASS, *without* SHIFT | cutoff | resonance | env mod | decay |
| FX | feedback | delay mix | drive | crush |
| LFO | rate | depth | target | wave |
| SOUND | volume | decay | sustain | glide |
| CHAOS | amount | – | – | – |

---

## The nine pages

### DRUMS

<img src="docs/screens/drums.png" width="512" alt="DRUMS page">

A sequencer with 16 steps and five tracks: **K**ick, **S**nare, **H**i-hat, **C**lap and s**Y**nth.
A tall block is a normal step, a flat one is a soft step (ghost note).

| Key | What it does |
|---|---|
| **← →** | choose the step |
| **↑ ↓** | choose the track |
| **OK** | step on / off |
| **hold OK** | start / stop |
| **←** from step 1, then **OK** | mute the track |
| **SHIFT + ↑ / ↓** | drums: step loud / soft. Synth track: change the note of the step |
| **SHIFT + ← / →** | tempo −5 / +5 BPM |
| **SHIFT + OK** | clear the track |

**Two patterns:** A and B play alone or take turns every bar (A+B). Switch with SHIFT + PLAY or on the SOUND page.
While you edit in A+B mode the pattern you see keeps repeating (shown as **=A** or **=B**). Three seconds after your last key press they take turns again.

**Melodies:** every step on the synth track has its own note.

### SYNTH

<img src="docs/screens/synth.png" width="512" alt="SYNTH page">

Play notes live. The screen shows note, waveform, envelope, filter (F) and resonance (R).

| Key | What it does |
|---|---|
| **hold OK** | the note sounds as long as you hold it |
| **↑ ↓** | one semitone up / down. The pitch glides if you keep OK pressed |
| **← →** | one octave down / up |
| **SHIFT + ↑ / ↓** | waveform: sine, square, saw, triangle |

### BASS

<img src="docs/screens/bass.png" width="512" alt="BASS page"> <img src="docs/screens/bass_list.png" width="512" alt="BASS page, list with sound settings">

One bass voice in the style of the TB-303 with its own filter. The bars show the pitch, and a line between two bars is a slide.
In the row below, a frame is a note, a filled block is an accent and a dot is a rest.

| Key | What it does |
|---|---|
| **← →** | choose the step. Past the edge you get to the list |
| **↑ ↓** | change the note |
| **OK** | step through note → accent → slide → both → rest |
| **hold OK** | start / stop |
| **SHIFT + ↑ / ↓** | accent / slide on and off |
| **SHIFT + ← / →** | octave down / up |
| **SHIFT + OK** | **write a new acid line** |

The list has *New acid line*, *Previous line* (swaps with the last one), *Key* (moves the whole line), wave, cutoff, resonance, env mod, decay, accent, drive,
level and mute. The bass has its own filter, so the FILTER knob on the other pages does not touch it. It goes through drive, delay and crush.

### KIT

<img src="docs/screens/kit.png" width="512" alt="KIT page">

Shape each drum. **↑ ↓** chooses the drum, **OK** the column, **← →** changes the value. You hear the drum after every change.

| Column | What it does |
|---|---|
| **Tune** | −12 to +12 semitones |
| **Decay** | short to long, 64 is normal |
| **Sound** | **→** opens [your WAV samples](#your-own-samples), **←** goes back to the built-in sound |

### FX

<img src="docs/screens/fx.png" width="512" alt="FX page">

**↑ ↓** chooses, **← →** changes.

| Effect | What it does |
|---|---|
| **Delay** | echo in time with the beat: off, 1/16, 1/8, 3/16, 1/4 |
| **Feedback** | how often the echo repeats |
| **Delay mix** | how loud the echo is |
| **Drive** | warm to rough distortion |
| **Crush** | fewer bits and a lower sample rate, for crunchy lo-fi |
| **Swing** | shifts every second step, up to a shuffle |
| **Glide** | synth notes slide into each other |
| **Env mod** | every synth note opens the filter. Turn up the resonance for acid |

### LFO

<img src="docs/screens/lfo.png" width="512" alt="LFO page">

Moves one setting up and down for you. The picture shows one round, the dotted line is where you are.

| Entry | Options |
|---|---|
| **Rate** | in time: 4 bars, 2 bars, 1 bar, 1/2, 1/4, 1/8, 1/8 triplet, 1/16. Free: 0.1 to 12.8 Hz |
| **Depth** | how strong, 0 is off |
| **Target** | *Filter* (wah, wobble), *Pitch* (vibrato), *Volume* (tremolo) |
| **Wave** | sine, triangle, saw, square, random |
| **Sync** | *BPM* or *free* |

### SOUND

<img src="docs/screens/sound.png" width="512" alt="SOUND page">

All general settings. **↑ ↓** chooses, **← →** changes.

| Entry | What it does |
|---|---|
| **Waveform, Volume, Decay, Sustain** | the sound of the synth and the overall volume |
| **Tempo** | 60 to 240 BPM |
| **Pattern** | A, B or A+B |
| **Copy A to B, Clear pattern** | press OK |
| **Record** | the same as the REC button, for playing without a shield |
| **Shield buttons** | *normal* or *pads*, see [pad mode](#pad-mode) |
| **Filter, Resonance, Attack, Release** | the four knobs as menu entries, for playing without a shield |
| **Knobs** | *off* if no shield is connected |
| **Output** | *Shield* or *Flipper* (built-in speaker) |
| **5V Pin 1** | power for the shield's amplifier. The app switches it for you |
| **Display light** | *always* on or *auto* |
| **Dolphin** | not explained here. Put the Flipper down for a moment and see |
| **MIDI (J3), MIDI clock, MIDI channel** | see [MIDI](#midi) |

### CHAOS

<img src="docs/screens/chaos.png" width="512" alt="CHAOS page">

Your surroundings join the band. The Flipper listens to infrared remotes and 433.92 MHz radio and turns them into sound.
**It only receives and never transmits.** The bars on the right show how much is coming in. This works without a shield too.

| Entry | What it does |
|---|---|
| **Chaos** | main switch, the same as the CHAOS button |
| **Infrared** | point a remote at the Flipper: every button gets its own drum and note, and it is always the same one |
| **Radio 433** | hiss becomes crackle, and many 433 MHz remotes get their own sounds |
| **Random** | changes one drum step at the start of every bar and sometimes a synth note. Your own pattern stays safe |
| **Vibration, LED** | the Flipper buzzes on every kick and flashes with the drums |
| **Amount** | how loud infrared and radio are in the mix |
| **Keep random** | turns the random changes into your pattern |
| **Discard random** | brings your own pattern back |

### SETS

<img src="docs/screens/presets.png" width="512" alt="PRESETS list"> <img src="docs/screens/my_sets.png" width="512" alt="MY SETS list">

**→** and **←** switch between the two lists.

- **PRESETS:** ten grooves to start from: Techno, Acid, House, Deep House, Hip-Hop, Trap, Dub, Dub Techno, UK Garage, Drum+Bass.
  **OK** loads one, even while the music is playing.
- **MY SETS:** eight slots for patterns, bass, sounds and effects. **OK** loads, **hold OK** saves. If a slot is in use, hold OK a second time to overwrite it.
- **Undo** (top of MY SETS) brings back what you had before the last load.

---

## Record live

1. Start the pattern and press **REC** (without shield: SOUND → *Record*).
2. On **DRUMS**, press **OK** in time: the hit lands on the nearest step of the chosen track.
3. On **SYNTH**, play notes with **OK**: they go to the synth track.

Pads and incoming MIDI notes are recorded as well.

## Pad mode

**SHIFT + REC** turns the shield buttons into pads.

| Page | PLAY | REC | CHAOS |
|---|---|---|---|
| SYNTH | chosen note | fifth | octave |
| all others | kick | snare | hi-hat, or the chosen track on DRUMS and KIT |

With **SHIFT** held the buttons are PLAY = start / stop, REC = leave pad mode, CHAOS = recording on / off.

## Your own samples

Copy WAV files to `apps_data/music_studio/samples/` on the SD card and choose them on the [KIT](#kit) page.

- 8 or 16 bit, mono or stereo, 4 to 96 kHz
- up to 1 second each and about 2.6 seconds in total
- four examples are in [`firmware/samples/`](firmware/samples/)

## MIDI

With a small DIY cable on the shield's **J3** header the Flipper joins a classic 5-pin MIDI setup. Turn it on under SOUND → *MIDI (J3)*.

- **Sends:** clock, start / stop, drums on channel 10 and synth notes. The bass is not sent.
- **Receives:** notes for synth (channel of your choice) and drums (channel 10), or an external clock (*MIDI clock* → *follow*).
- **Program change 1 / 2 / 3** selects pattern A / B / A+B.
- **CC 74, 71, 73, 72, 7** control filter, resonance, attack, release and volume.

Build guide for the cable: [MIDI_KABEL.md](hardware/midi_kabel/MIDI_KABEL.md) (German). So far MIDI has been tested on a PC, but not yet with a finished cable.

## Something not working?

| Problem | Try this |
|---|---|
| The app does not start or complains about the API | The file does not match your firmware. See [Install](#install) |
| No sound with the shield | SOUND → *Output* must be *Shield* and *5V Pin 1* must be *on*. Is the volume up? Plug the shield in before you start the app |
| No sound without the shield | SOUND → *Output* → *Flipper* |
| Filter, attack and so on won't change | SOUND → *Knobs*: *on* with the shield, *off* without |
| SHIFT functions appear by themselves | Clean flux residue around R3, next to the SHIFT button, and keep R3 about 2 mm above the board. More in the [manual](kit_docs/Music_Studio_Shield_Manual_EN.pdf) |
| "USART busy" | Another function uses the serial port. Switch chaos on from the CHAOS page |

---

## Hardware

<img src="kit_docs/img/overview.svg" width="420" alt="Music Studio Shield Rev 2.5, top view">

Rev 2.5, 70 × 56 mm, through-hole parts only: LM386 amplifier, screw terminal for an 8 Ω speaker, four knobs, four buttons, header J3 for add-ons.

| You want to … | Start here |
|---|---|
| solder the kit | [Assembly manual (PDF)](kit_docs/Music_Studio_Shield_Manual_EN.pdf) |
| build it on perfboard or a breadboard | [DIY guide](hardware/diy_build/README.md), [schematic (PDF)](hardware/diy_build/schematic.pdf), [wiring checklist](hardware/diy_build/WIRING.md) |
| order the bare board | [Gerber files](hardware/fertigung/music_shield_rev2_5_gerber.zip) |
| open the design in KiCad | [`hardware/music_shield_v2_5/`](hardware/music_shield_v2_5/) |

## For developers

Build the app with [ufbt](https://pypi.org/project/ufbt/):

```
cd firmware/flipper_music_app_v2_1
ufbt          # builds music_studio.fap
ufbt launch   # builds, copies and starts it on the Flipper
```

| Folder | Content |
|---|---|
| [`firmware/flipper_music_app_v2_1/`](firmware/flipper_music_app_v2_1/) | source code of the current app. German manual in its README, version history and test reports in `ENTWICKLUNG.md` |
| [`firmware/build/`](firmware/build/) | ready-made `.fap` files, older versions in `alt_…` |
| [`firmware/pruefungen/`](firmware/pruefungen/) | test programs that run on a PC |
| [`hardware/`](hardware/) | boards, production data, MIDI cable, theremin add-on (no app support yet) |
| [`kit_docs/`](kit_docs/) | manual, flyer, stickers |

Most working notes are in German. Start with [ENTWICKLUNGSVERLAUF.md](ENTWICKLUNGSVERLAUF.md).

## Licence

The app is released under the [MIT licence](firmware/flipper_music_app_v2_1/LICENSE). No licence has been chosen yet for the hardware files and the manual.

Independent hobby project, not affiliated with Flipper Devices Inc. or the Chaos Computer Club e.V. "Flipper Zero" is a trademark of its owner.
