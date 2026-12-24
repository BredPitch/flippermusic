# PC-Test der Audio-Engine von App 2.1 (ohne Flipper)

Bindet `../../flipper_music_app_v2_1/audio_engine.c` unverändert ein. Die Flipper-Header ersetzen kleine Platzhalter (`furi.h`, `furi_hal.h` usw.).
Der Test spielt 16 Sekunden ein Pattern mit Chaos-Modus ab:
- 4–7 s: IR-Fernbedienung (NEC),
- 9–12 s: 433-MHz-Sender,
- sonst: Funkrauschen.

```bash
gcc -O2 -I. run.c -lm -o run && ./run    # schreibt chaos_demo.wav
gcc -O2 -I. fxtest.c -lm -o fxtest && ./fxtest   # misst, wie stark jede FX-Einstellung den Klang aendert
```

Ohne gcc (Windows): `uvx --from ziglang python -m ziglang cc` statt `gcc` (zig bringt clang mit).
Seit App 2.2/2.3 braucht die Engine zusätzlich die Platzhalter `lib/infrared/encoder_decoder/infrared.h`
(Decoder erkennt nichts) und `storage/storage.h` (stdio); `ms_engine_alloc` bekommt zwei Patterns (A, B).

`fxtest` (21.12.2026): Delay mix/Feedback bei Delay aus 0,00 (deshalb jetzt Auto-Einschalten), Swing verschiebt
Schritt 8 um 0…42 ms, Env mod hellt bei FILTER 60 von 0,061 auf 0,386 auf.

Erwartete Ausgabe (geprüft am 22.12.2026, App 2.6 und 2.7 bitgleich):
`underruns 0  ir_edges 490  rf_edges 33822  flips 7  chaos_notes 6  meter_rf_max(9-12s) 23` und `kick base steps 4 (4 erwartet)`.

`miditest` (21.12.2026, App 2.4): MIDI-Logik ohne Hardware. Prüft Master-Clock (Tempo, Abstand, Start auf Schritt 0, Noten, Stop),
Folgen einer fremden Clock (127 BPM mit Jitter, harter Wechsel auf 96 BPM), Empfang (Running Status, Realtime mitten in
einer Meldung, CC, Program Change, Drums auf Kanal 10, SysEx) und ab App 2.5 Aufnahme über MIDI IN plus Live-Drums per MIDI. `run.c` und `fxtest.c` binden dafür `midi_stub.h` ein.

```bash
uvx --from ziglang python -m ziglang cc -O2 -I. miditest.c -lm -o miditest.exe && ./miditest.exe
```

`lfotest` (App 2.8, 24.12.2026): LFO auf Lautstärke, Tonhöhe (880/220 Hz bei ±1 Oktave) und Filter, Taktbindung aller 8 Stufen mit Swing
(Phasenfehler höchstens 0,4 %), Mute je Spur = gleiche Ausgabe wie ein Pattern ohne diese Spur.

```bash
uvx --from ziglang python -m ziglang cc -O2 -I. lfotest.c -lm -o lfotest.exe && ./lfotest.exe
```

`basstest` (seit App 3.0): Wirkung jedes Reglers, Generator, Tonhöhe, Slide, Akzent, Filterstabilität und Pattern-Halt bei A+B; mit Zielordner zusätzlich eine Hörprobe.

```bash
uvx --from ziglang python -m ziglang cc -O2 -I. basstest.c -lm -o basstest.exe && ./basstest.exe [Ordner]
```

`presettest` (App 2.9): prüft die Preset-Tabelle, misst Pegel und Balance und schreibt mit Zielordner je Preset eine WAV-Datei.

```bash
uvx --from ziglang python -m ziglang cc -O2 -I. presettest.c -lm -o presettest.exe && ./presettest.exe [Ordner]
```

`gleichtest` (ab App 2.7) beweist, dass ein Umbau der Audio-Engine den Klang nicht verändert: 400 zufällige Einstellungen mit je
6 Sekunden, dabei werden laufend Regler gedreht, Drums angeschlagen und Start/Stop gedrückt. Ausgegeben wird je Lauf eine Prüfsumme über
Audio, MIDI und Sequencer-Stand. Einmal mit der neuen, einmal mit einer alten `audio_engine.c` übersetzen und die Ausgaben vergleichen:

```bash
git show 4db471f:firmware/flipper_music_app_v2_1/audio_engine.c > alt.c
CC="uvx --from ziglang python -m ziglang cc -O2 -I. -I../../flipper_music_app_v2_1"
$CC gleichtest.c -lm -o neu.exe && $CC -DALT '-DENGINE="alt.c"' gleichtest.c -lm -o alt.exe
./neu.exe 400 > neu.txt; ./alt.exe 400 > alt.txt; diff alt.txt neu.txt && echo gleich
```
