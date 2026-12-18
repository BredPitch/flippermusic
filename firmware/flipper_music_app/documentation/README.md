# Music Studio – Flipper Zero App

**Drum Machine + Synthesizer mit GPIO-Erweiterung**

---

## Übersicht

Music Studio ist eine vollständige Musikproduktions-App für den Flipper Zero. Sie kombiniert eine **16-Schritt-Drummaschine** und einen **virtuellen Synthesizer** in einer Anwendung. Über die **GPIO-Schnittstelle** können externe Potentiometer und Tasten angeschlossen werden, um Synthesizer-Parameter in Echtzeit zu steuern.

---

## Features

### Drummaschine
| Feature | Details |
|---|---|
| Tracks | 4 (Kick, Snare, Hi-Hat, Clap) |
| Schritte | 16 pro Pattern |
| BPM | 60–240 (einstellbar) |
| Swing | 0–100% |
| Patterns | 8 speicherbare Patterns |
| Velocity | 0–127 pro Schritt |

### Synthesizer
| Feature | Details |
|---|---|
| Wellenformen | Sine, Square, Sawtooth, Triangle |
| Oktaven | 4 (C0–C3) |
| Noten | Chromatisch (C bis H) |
| Hüllkurve | ADSR (Attack/Decay/Sustain/Release) |
| Filter | Cutoff + Resonance |
| LFO | Rate + Depth (Vibrato) |
| Arpeggiator | Off / Up / Down / Up-Down |

### GPIO-Erweiterung
| Pin | Funktion | Typ |
|---|---|---|
| PA7 | Filter Cutoff | Analog (Poti) |
| PA6 | Resonance | Analog (Poti) |
| PA4 | Attack | Analog (Poti) |
| PB3 | Release | Analog (Poti) |
| PB2 | Record-Taste | Digital (Taster) |
| PC3 | Play-Taste | Digital (Taster) |
| PC1 | Shift-Taste | Digital (Taster) |

---

## Navigation

### Hauptmenü
```
↑↓    Menüpunkt auswählen
OK    Bestätigen / Öffnen
Back  App beenden
```

### Drummaschine
```
↑↓    Track wechseln (Kick / Snare / HiHat / Clap)
←→    Schritt-Cursor bewegen (1–16)
OK    Schritt ein-/ausschalten
OK (lang)  Play / Stop
Back  Zurück zum Menü
```

**Tipp:** Während des Abspielens zeigt ein Punkt über dem aktuellen Schritt die Spielposition an. Bei jedem Takt (Step 1, 5, 9, 13) blinkt die LED rot.

### Synthesizer
```
←→    Note wechseln (chromatisch: C bis H)
↑↓    Parameter auswählen
OK    Note spielen (solange gehalten)
OK (lang)  Parameter erhöhen (+1)
Back (kurz)  Parameter verringern (–1)
Back (lang)  Zurück zum Menü
```

**Parameter-Übersicht:**
```
Zeile 1:  OCT | WAVE | ATK | DCY | SUS | RLS
Zeile 2:  CUT | RES  | LFO | LDEP| ARP | VOL
```

### GPIO-Einstellungen
```
↑↓    Eintrag auswählen
OK    GPIO-Pin aktivieren / deaktivieren
Back  Zurück zum Menü
```

---

## Hardware-Aufbau: GPIO-Erweiterung

### Benötigte Bauteile
- 4× 10 kΩ Potentiometer (für Poti-Eingänge)
- 3× Taster (Momentary Push Button)
- 3× 10 kΩ Widerstand (Pull-Up für Taster)
- Breadboard + Jumperkabel

### Schaltung Potentiometer

```
Flipper 3V3 ──────┬─────────────────────────────
                  │
              [Poti oben]
                  │
              [Poti Schleifer] ─── GPIO (PA7/PA6/PA4/PB3)
                  │
              [Poti unten]
                  │
Flipper GND ──────┴─────────────────────────────
```

### Schaltung Taster (Pull-Up)

```
Flipper 3V3 ──── 10kΩ ──┬──── GPIO (PB2/PC3/PC1)
                         │
                      [Taster]
                         │
Flipper GND ─────────────┘
```

**Hinweis:** Low-Pegel (0V) = Taste gedrückt (Active Low durch Pull-Up)

### GPIO-Header Pinbelegung (Flipper Zero)

```
         ┌─────────────────────────┐
         │  1   2   3   4   5   6  │
         │  7   8   9  10  11  12  │
         │ 13  14  15  16  17  18  │
         └─────────────────────────┘

Pin  1: 5V        Pin  2: GND
Pin  3: 3V3       Pin  4: GND
Pin  5: PA7 ◄─── Filter Poti
Pin  6: PA6 ◄─── Resonance Poti
Pin  7: PA4 ◄─── Attack Poti
Pin  8: PB3 ◄─── Release Poti
Pin  9: PB2 ◄─── Record Button
Pin 10: PC3 ◄─── Play Button
Pin 11: PC1 ◄─── Shift Button
```

---

## Kompilierung & Installation

### Voraussetzungen
- Flipper Zero Firmware SDK (ufbt oder vollständiges SDK)
- `arm-none-eabi-gcc`
- Python 3.8+

### Mit ufbt (empfohlen)

```bash
# ufbt installieren
pip install ufbt

# In App-Verzeichnis wechseln
cd flipper_music_app/

# Kompilieren
ufbt

# Auf Flipper flashen (USB)
ufbt launch
```

### Mit vollem SDK

```bash
git clone --recursive https://github.com/flipperdevices/flipperzero-firmware.git
cd flipperzero-firmware
cp -r /pfad/zu/flipper_music_app applications_user/music_studio
./fbt fap_music_studio
# .fap-Datei auf SD-Karte kopieren: /ext/apps/Music/
```

---

## Dateistruktur

```
flipper_music_app/
├── application.fam          # App-Manifest
├── src/
│   ├── music_studio.h       # Haupt-Header (alle Typen & Prototypen)
│   ├── main.c               # App-Lifecycle, ViewDispatcher, Menü
│   ├── drum_machine.c       # Drummaschine: Logic, Rendering, Input
│   ├── synthesizer.c        # Synthesizer: ADSR, Rendering, Input
│   └── gpio_handler.c       # GPIO: ADC, Poll-Thread, Settings-View
├── resources/
│   └── music_studio_icon.png
└── documentation/
    └── README.md            # Diese Datei
```

---

## Technische Details

### Sound-Erzeugung
Der Flipper Zero Speaker erzeugt nur Rechteckwellen. Die App simuliert verschiedene Wellenformen und Klänge durch:
- **Kick:** Frequenz-Glissando 150→40 Hz
- **Snare:** Pseudo-Noise durch alternierende Frequenzen
- **Hi-Hat:** Kurzer 8 kHz Burst
- **Clap:** Dreifaches 1,2 kHz Burst
- **Synth:** Angesteuerte Frequenz + ADSR-Simulation durch Lautstärkerampen

### GPIO-Thread
Ein separater FuriThread pollt alle **20ms** (= 50 Hz) die GPIO-Pins:
- ADC-Werte werden per **IIR-Tiefpass** geglättet (`new = 0.75×alt + 0.25×neu`)
- Flanken-Detektion für Tasten (Active-Low)
- Thread-sichere Zustandsübergabe via `FuriMutex`

### Speicherlayout
- App-Stack: 4 KB
- GPIO-Thread-Stack: 2 KB
- Alle Zustände: statisch im Heap (kein dynamisches Allokieren im Loop)

---

## Bekannte Einschränkungen

1. **Speaker-Qualität:** Nur Rechteckwellen möglich – kein echter Sinus/Säge-Sound
2. **Kein MIDI:** Kein MIDI-In/Out (Flipper hat keine DIN-5-Buchse)
3. **Pattern-Speicherung:** Aktuell nur im RAM – kein persistentes Speichern auf SD-Karte (geplant in v1.1)
4. **Gleichzeitiger Sound:** Drum + Synth können nicht gleichzeitig spielen (nur ein Speaker)

---

## Roadmap

- [ ] Pattern auf SD-Karte speichern/laden
- [ ] MIDI-over-USB (Flipper als MIDI-Gerät)
- [ ] BPM per Tap-Tempo einstellen
- [ ] Step-Sequencer für Synth-Melodien
- [ ] 8 Drum-Tracks mit externem I2C-Expander
- [ ] Bluetooth MIDI (über BT-Modul am GPIO)
