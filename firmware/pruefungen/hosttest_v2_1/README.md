# PC-Test der Audio-Engine von App 2.1 (ohne Flipper)

Bindet `../../flipper_music_app_v2_1/audio_engine.c` unverändert ein. Die Flipper-Header ersetzen kleine Platzhalter (`furi.h`, `furi_hal.h` usw.).
Der Test spielt 16 Sekunden ein Pattern mit Chaos-Modus ab:
- 4–7 s: IR-Fernbedienung (NEC),
- 9–12 s: 433-MHz-Sender,
- sonst: Funkrauschen.

```bash
gcc -O2 -I. run.c -lm -o run && ./run    # schreibt chaos_demo.wav
```

Erwartete Ausgabe (geprüft am 25.11.2026):
`underruns 0  ir_edges 490  rf_edges 33822  flips 7  chaos_notes 4  meter_rf_max(9-12s) 23` und `kick base steps 4 (4 erwartet)`.
