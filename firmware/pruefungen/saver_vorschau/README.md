# Vorschau des Bildschirmschoners am PC

Bindet `../../flipper_music_app_v2_1/saver.c` unverändert ein und ersetzt nur die Flipper-Leinwand (`gui/canvas.h`, `vorschau.c`).
Test-Pattern bei 125 BPM, ein Bild alle 80 ms wie auf dem Gerät.

```bash
uv run --with pillow python vorschau.py [Zielordner]   # ohne Angabe: dieser Ordner
```

Ergebnis: `saver.gif` (32 s, läuft), `saver_stop.gif` (Stopp) und `saver_bogen.png` (Einzelbilder). Das Zzz ist nur angedeutet,
weil die Flipper-Schrift am PC fehlt. Der Smiley schmilzt ab 63 s: `vorschau 1 102000 62000` gibt nur die Bilder ab 62 s aus. Rechenzeit und Unterläufe lassen sich so nicht prüfen, das geht nur am Gerät.
