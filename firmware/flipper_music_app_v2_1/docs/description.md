# Music Studio

A drum machine and synthesizer with its own sound engine (8-bit PWM, 15.6 kHz). It plays through the Flipper's built-in speaker, or much louder through the **Music Studio Shield**, an add-on board with amplifier, four knobs and four buttons.

## Pages

- **DRUMS**: 16-step sequencer with kick, snare, hi-hat, clap and a synth track. Every synth step can have its own note, so you can build melodies. Two patterns A and B, played alone or alternating every bar. Move left from step 1 to the track letter and press OK to mute a track
- **SYNTH**: play notes live with the arrow keys, four waveforms, octave switch
- **BASS**: a bass voice in the style of the TB-303 with its own filter, accent and slide per step, and a generator for new acid lines
- **KIT**: tune, decay and sound of each drum, including your own WAV samples
- **FX**: tempo-synced delay with feedback, drive, bitcrusher, swing, glide and filter envelope
- **LFO**: moves filter, pitch or volume, synced to the tempo or free, five waveforms
- **SOUND**: volume, envelope, tempo, patterns, output, display light, screensaver
- **CHAOS**: the Flipper's own receivers (infrared, Sub-GHz 433.92 MHz receive only) mutate the pattern, and every remote control code gets its own sound
- **SETS**: ten presets (techno, acid, house, deep house, hip-hop, trap, dub, dub techno, UK garage, drum and bass) and eight slots for your own sets. Hold OK to save, undo brings back what you had before loading

## Shield controls

- Knobs: filter, resonance, attack, release (cutoff, resonance, envelope and decay on the BASS page)
- Hold SHIFT for a second knob layer on every page
- SHIFT + down makes a drum step soft (ghost note), SHIFT + up loud again
- Turning a knob briefly shows its name and value
- Buttons: PLAY, REC (live recording), SHIFT, CHAOS
- Pad mode (SHIFT + REC): PLAY, REC and CHAOS play kick, snare and the selected track, or root, fifth and octave on the SYNTH page. Hold SHIFT for start/stop, record and leaving pad mode

## MIDI

With the shield and a DIY cable on its J3 header (two resistors for MIDI out, an optocoupler for MIDI in, build guide on GitHub) the Flipper becomes part of a classic 5-pin MIDI setup. It sends clock, start/stop and its notes, or follows an external clock. Incoming notes play the synth (channel of your choice) and the drums (channel 10), program change 1 to 3 selects pattern A, B or A+B, and CC 74, 71, 73, 72 and 7 control filter, resonance, attack, release and volume.

## Your session

Patterns A and B and all settings are saved when you leave the app and come back on the next start.

## Screensaver

After a few seconds without input a dolphin with headphones jams along on stage to your pattern while an acid smiley dances across the speakers. After about a minute the smiley grows and melts. Both fall asleep and dream of the show when the music stops. Any key brings you back.

## Samples

Put mono or stereo 8/16-bit WAV files into **apps_data/music_studio/samples** on the SD card and choose them on the KIT page.

## Hardware

The app runs without any add-on. Shield schematic, layout and build guide: [github.com/BredPitch/flippermusic](https://github.com/BredPitch/flippermusic)
