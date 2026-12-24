<!-- Text fuer den Pull Request an flipperdevices/flipper-application-catalog.
     Datei im Katalog-Repo: applications/Media/music_studio/manifest.yml (Inhalt: flipper_music_app_v2_1/docs/catalog_manifest.yml)
     Branch-Vorschlag: BredPitch/music_studio_3.1
     Alles ab "# Application Submission" in das PR-Formular kopieren. Haekchen und KI-Angabe bitte selbst pruefen.
     VOR DEM EINREICHEN: die Bilder ss0 bis ss6 mit qFlipper neu aufnehmen (Katalogregel: unveraenderte qFlipper-Screenshots),
     danach commit_sha im Manifest auf den neuen Commit setzen. -->

# Application Submission

- Music Studio 3.1 (first submission): a drum machine and synthesizer with its own sound engine (8-bit PWM at 15.625 kHz on PA7, or the built-in speaker)
- 16-step sequencer (kick, snare, hi-hat, clap, synth track with a note per step), patterns A and B (alternating every bar)
- Live synth page, drum kit page with tuning, decay and user WAV samples (read from apps_data/music_studio/samples)
- FX: tempo-synced delay with feedback, drive, bitcrusher, swing, glide, filter envelope
- LFO on filter, pitch or volume (tempo-synced or free), mute per track, knob value display
- BASS page: 303-style bass voice with accent, slide and a line generator
- SETS page: ten presets and eight save slots with undo; soft steps (ghost notes)
- CHAOS page: the Flipper's infrared receiver and Sub-GHz receiver (433.92 MHz, receive only, no transmission) mutate the pattern
- MIDI in and out (clock, start/stop, notes) through the shield's expansion header with a DIY cable
- Patterns and settings are saved on exit (apps_data/music_studio/session.mss), recording from the menu, pad mode for the shield buttons
- Dolphin screensaver that plays along with the pattern (own pixel art, limited to about 12 fps)
- Light on the CPU: about 70 % idle during playback, measured with top on firmware 1.5.1

# Extra Requirements

- None. The app works with the Flipper's built-in speaker.
- Optional: the Music Studio Shield add-on board (open hardware in the same repository) adds an LM386 amplifier, four knobs (ADC on PA6, PA4, PC1, PC0) and four buttons (PB3, PB2, PC3, PB7). While the app runs it switches on 5 V on pin 1 (OTG) for the amplifier and uses PB7 (USART RX) as a button input, so expansion modules are disabled during that time and re-enabled on exit. MIDI uses PA14 and PB6 on the same board.

# Author Checklist (Fill this out)

- [x] I've read the [contribution guidelines](../blob/HEAD/documentation/Contributing.md) and my PR follows them
- [x] I own the code I'm submitting or have code owner's permission to submit it
- [x] I have performed a self-review of my own code
- [x] I have commented my code, particularly in hard-to-understand areas (comments are in German)
- [x] I [have validated](../blob/HEAD/documentation/Contributing.md#validating-manifest) the manifest file(s) with `python3 tools/bundle.py --nolint applications/CATEGORY/APPID/manifest.yml bundle.zip`

# AI usage disclosure (Fill this out)

- Fully AI generated - explain what all the generated code does in moderate detail.

- The code was written with Claude (Anthropic) as a coding assistant; I specified the features and built the hardware. Version 2.7 was run on a real Flipper Zero with official firmware 1.5.1 (all pages, sample loading, effects, CHAOS receivers, screensaver, clean exit). Version 2.8 (LFO, mute, knob value display) and versions 3.0 and 3.1 (BASS, SETS, screensaver) were run on the same device and firmware. Not yet verified on hardware: MIDI with a cable connected and pad mode with the shield buttons. What the code does:
  - audio_engine.c: a render thread fills a ring buffer with 64-sample blocks (4-voice synth with ADSR and resonant state-variable filter, six drum voices (synthesized or WAV samples), delay, drive, bitcrusher); a TIM1 update interrupt writes one 8-bit sample per 16 PWM periods (250 kHz carrier) to PA7, or the internal speaker is used. A 16-step sequencer with patterns A/B and swing runs inside the render thread.
  - main.c: user interface (nine pages, screensaver), input handling, settings, session file, WAV file selection via the dialogs service; it redraws the screen only when something visible changed.
  - presets.c: table of the ten presets.
  - bass.c: generator for bass lines.
  - shield.c: reads the four knobs with the ADC and the buttons with debouncing, controls the REC LED and 5 V OTG, temporarily takes the USART to use PB7 as a button.
  - chaos.c: receive-only Sub-GHz (433.92 MHz, async RX edges) and infrared input that change the pattern; nothing is transmitted.
  - midi.c: sends and receives MIDI bytes (31250 baud) on the expansion header, including clock.
  - saver.c, saver_sprites.h: the screensaver scene, drawn from run-length sprites.
  - Bundle validated locally with tools/bundle.py (lint and build passed).

# Reviewer Checklist (Don't fill this out, and don't remove it from the template)

- [ ] Bundle is valid
- [ ] There are no obvious issues with the source code
- [ ] I've ran this application and verified its functionality
