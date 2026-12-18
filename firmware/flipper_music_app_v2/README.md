# Music Studio 2.0 für Flipper Zero

Drum Machine und Synthesizer mit eigener Klangerzeugung. Die App berechnet jeden Klang selbst
(15.625 Abtastwerte pro Sekunde) und gibt ihn als 8-Bit-PWM aus:

- **mit Music Studio Shield Rev 2.3:** auf PA7 (Header-Pin 2) → Tiefpass → LM386 → Lautsprecher
- **ohne Shield:** über den eingebauten Flipper-Lautsprecher (Einstellung *Ausgabe: Flipper*)

## Bedienung

Die App hat drei Seiten. **Back kurz** wechselt zur nächsten Seite, **Back gedrückt halten** beendet die App.

### Seite DRUMS (Sequencer, 16 Schritte, 5 Spuren)

| Taste | Funktion |
| --- | --- |
| ◀ / ▶ | Schritt wählen |
| ▲ / ▼ | Spur wählen: Kick, Snare, HiHat, Clap, Synth |
| OK | Schritt an/aus. Auf der Synth-Spur wird die Note gesetzt, die auf der Seite SYNTH eingestellt ist |
| OK halten | Start / Stop |
| SHIFT (Shield) + ◀ / ▶ | Tempo −/+ 5 BPM |
| SHIFT (Shield) + OK | Spur leeren |

### Seite SYNTH (live spielen)

| Taste | Funktion |
| --- | --- |
| OK halten | Ton spielt, solange OK gedrückt ist |
| ▲ / ▼ | Halbton höher / tiefer. Während OK gehalten wird, gleitet die Tonhöhe mit (Legato) |
| ◀ / ▶ | Oktave tiefer / höher |
| SHIFT (Shield) + ▲ / ▼ | Wellenform: Sinus, Rechteck, Säge, Dreieck |

### Seite SOUND (Einstellungen)

▲ / ▼ wählt den Eintrag, ◀ / ▶ ändert den Wert. Einträge: Wellenform, Lautstärke, Decay, Sustain,
Tempo, Filter, Resonanz, Attack, Release, *Potis an/aus*, *Ausgabe Shield/Flipper*, *5V an Pin 1*.
Ohne Shield auf *Potis: aus* stellen, dann lassen sich Filter, Resonanz, Attack und Release hier einstellen.

### Shield-Bedienelemente

| Element | Funktion |
| --- | --- |
| RV1 FILTER | Tiefpass-Grenzfrequenz für alles (Drums und Synth), von dumpf bis hell |
| RV2 RESONANCE | Betonung an der Filterkante (bis zum Pfeifen) |
| RV3 ATTACK | Einblendzeit der Synth-Töne |
| RV4 RELEASE | Ausklingzeit der Synth-Töne und Länge der Drums |
| PLAY | Start / Stop |
| REC | Aufnahme an/aus (rote LED). Bei laufendem Pattern werden Anschläge auf den nächsten Schritt gerundet ins Pattern geschrieben: auf DRUMS mit OK in der gewählten Spur, auf SYNTH jeder gespielte Ton in die Synth-Spur |
| SHIFT | gedrückt halten für die Zweitfunktionen oben |

Die Potis wirken sofort. Sie werden alle 20 ms gelesen.

## Hardware-Hinweise

- Die App schaltet die 5 V an Header-Pin 1 selbst ein (`furi_hal_power_enable_otg`) und beim Beenden wieder aus, falls sie sie eingeschaltet hat.
- Das ADC des Flipper misst nur bis 2,5 V. Auf dem Shield Rev 2.3 begrenzt R9 (1 kΩ) die Poti-Oberseite deshalb auf ca. 2,36 V.
- Belegte Pins: PA7 Audio, PA6/PA4/PC1/PC0 Potis, PB3/PB2/PC3 Taster, PB14 REC-LED.

## Technik

| Teil | Umsetzung |
| --- | --- |
| PWM | `furi_hal_pwm_start(FuriHalPwmOutputIdTim1PA7, 250000, 50)` → TIM1, 64 MHz / 256 = 250 kHz, 8 Bit |
| Abtastrate | Repetition Counter RCR = 15 → Update-Interrupt alle 16 Perioden = 15.625 Hz (`FuriHalInterruptIdTim1UpTim16`) |
| Puffer | Render-Thread (Priorität High, gibt die CPU ab, sobald der Puffer voll ist) rechnet Blöcke à 64 Samples in einen Ringpuffer von 256 Samples (12–16 ms Latenz). Aufnahme und Schrittanzeige rechnen diese Latenz heraus |
| Mathematik | `sinf`, `cosf`, `tanf`, `expf`, `fmodf` und `abs` sind in der Firmware **nicht** für Apps freigegeben (`api_symbols.csv`). Die App nutzt deshalb eigene Funktionen in `ms_math.h` (nur `powf` ist freigegeben) |
| Drums | Kick: Sinus mit Tonhöhen-Hüllkurve 160 → 50 Hz; Snare: 185-Hz-Ton + Rauschen (Hochpass 1,5 kHz); HiHat: Rauschen (Hochpass 5 kHz); Clap: drei Rausch-Bursts + Ausklang (Bandpass 1,2 kHz) |
| Synth | 4 Stimmen, Sinus/Rechteck/Säge/Dreieck mit PolyBLEP gegen Aliasing, ADSR-Hüllkurve |
| Filter | resonanter Tiefpass (State-Variable-Filter) auf der ganzen Mischung |

## Bauen

```
ufbt          # baut music_studio.fap
ufbt launch   # baut, kopiert auf den Flipper und startet
```

Geprüft wurde bisher (Stand 05.11.2026, offizielle Firmware Commit 9981d9d4 vom 30.10.2026):
- Kompilierung aller Dateien gegen die echten Firmware-Header (Host-GCC, ohne Fehler und ohne Warnungen in App-Code).
- Jedes von der App benutzte externe Symbol (148) ist in `targets/f7/api_symbols.csv` mit `+` für Apps freigegeben.
  Der Prüflauf erkennt im Gegentest sowohl gesperrte Funktionen (z. B. `sinf`) als auch Tippfehler.
- Unabhängiges Review (Timer-Konfiguration TIM1/TIM16, Interrupt, Threads, Bedienlogik); alle Befunde sind eingearbeitet.

**Nicht geprüft** ist der Lauf auf einem echten Flipper: Hier gab es keinen ARM-Compiler und kein Gerät.
Beim ersten Test auf dem Gerät besonders auf Knacken (Pufferunterlauf, `ms_engine_underruns()`), CPU-Last
und das Zusammenspiel mit dem internen Lautsprecher achten.
