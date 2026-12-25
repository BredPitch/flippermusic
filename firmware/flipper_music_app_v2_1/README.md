# Music Studio 3.2 für Flipper Zero

🇬🇧 [English guide](../../README.md) · [Versionsgeschichte und Testprotokolle](ENTWICKLUNG.md)

![DRUMS](../../docs/screens/drums.png)

Drum Machine und Synthesizer mit eigener Klangerzeugung. Die App berechnet jeden Klang selbst
(15.625 Abtastwerte pro Sekunde) und gibt ihn als 8-Bit-PWM aus:

- **mit Music Studio Shield Rev 2.3 bis 2.5:** auf PA7 (Header-Pin 2) → Tiefpass → LM386 → Lautsprecher
- **ohne Shield:** über den eingebauten Flipper-Lautsprecher (Einstellung *Output: Flipper*)

**Shield-Erkennung (seit 01.12.2026):** Beim Start schaltet die App an PB3/PB2/PC3 kurz den internen Pull-down ein.
Mit Shield ziehen dessen 10-kΩ-Pull-ups (R1–R3) die Leitungen auf HIGH. Sind mindestens 2 von 3 HIGH, gilt das Shield als erkannt.
**Ohne Shield** startet die App direkt mit *Output: Flipper* und *Knobs: off* und meldet „No shield: Flipper speaker“.

**Fertige App-Dateien** (`firmware/build/`), je nach Firmware auf dem Flipper:

| Firmware | Datei | API |
|---|---|---|
| Offiziell 1.5.1 | `music_studio_v3_2_official_fw1.5.1_api88.fap` | 88.2 |
| Momentum mntm-012 | `music_studio_v3_2_momentum_mntm-012_api87.fap` | 87.1 |
| Unleashed unlshd-097 | `music_studio_v3_2_unleashed_unlshd-097_api88.fap` | 88.30 |

Die Datei kommt auf die SD-Karte nach `apps/Media/`, zum Beispiel mit qFlipper oder der Flipper-App fürs Handy.
Nach einem Firmware-Update muss die App eventuell neu gebaut werden, sonst meldet der Flipper eine API-Abweichung.

## Bedienung

Die App hat neun Seiten (DRUMS → SYNTH → BASS → KIT → FX → LFO → SOUND → CHAOS → SETS). **Back kurz** wechselt zur nächsten Seite, **Back gedrückt halten** beendet die App.

### Seite DRUMS (Sequencer, 16 Schritte, 5 Spuren)

| Taste | Funktion |
| --- | --- |
| ◀ / ▶ | Schritt wählen. Links von Schritt 1 (und rechts von Schritt 16) liegt der Spurbuchstabe |
| OK auf dem Spurbuchstaben | Spur stumm / wieder an. Stumme Spur: Buchstabe durchgestrichen, kleine Kästchen. Gilt für Pattern A und B und für MIDI OUT; live gespielte Töne klingen weiter |
| ▲ / ▼ | Spur wählen: Kick, Snare, HiHat, Clap, Synth |
| OK | Schritt an/aus. Auf der Synth-Spur wird die Note gesetzt, die auf der Seite SYNTH eingestellt ist |
| OK halten | Start / Stop |
| SHIFT (Shield) + ◀ / ▶ | Tempo −/+ 5 BPM |
| SHIFT (Shield) + OK | Spur leeren |
| SHIFT (Shield) + ▲ / ▼ | Drum-Spur: Schritt normal / leise. Synth-Spur: Note des Schritts |

### Seite SYNTH

<img src="../../docs/screens/synth.png" width="384" alt="synth">

| Taste | Funktion |
| --- | --- |
| OK halten | Ton spielt, solange OK gedrückt ist |
| ▲ / ▼ | Halbton höher / tiefer. Während OK gehalten wird, gleitet die Tonhöhe mit (Legato) |
| ◀ / ▶ | Oktave tiefer / höher |
| SHIFT (Shield) + ▲ / ▼ | Wellenform: Sinus, Rechteck, Säge, Dreieck |
| SHIFT + Potis | Note, Oktave, Decay, Sustain (siehe *SHIFT-Potiebene*) |

### Seite BASS

<img src="../../docs/screens/bass.png" width="384" alt="bass"> <img src="../../docs/screens/bass_list.png" width="384" alt="bass_list">

Balken = Tonhöhe, Linie dazwischen = Slide. Untere Reihe: Rahmen = Ton, gefüllt = Akzent, Punkt = Pause.

| Taste | Schritte |
| --- | --- |
| ◀ / ▶ | Schritt wählen; über den Rand hinaus öffnet sich die Liste |
| ▲ / ▼ | Ton ändern (leerer Schritt: Ton setzen) |
| OK | weiterschalten: Ton → Akzent → Slide → beides → Pause (geht auch ohne Shield) |
| OK halten | Start / Stop |
| SHIFT + ▲ / ▼ | Akzent / Slide an und aus |
| SHIFT + ◀ / ▶ | Oktave tiefer / höher |
| SHIFT + OK | neue Acid-Linie |

- **Liste:** *New acid line* erzeugt eine Linie im sichtbaren Pattern, *Previous line* tauscht mit der vorigen. *Key* verschiebt A und B gemeinsam.
  Dazu Wave (Saw/Square), Cutoff, Resonance, Env mod, Decay, Accent, Drive, Level und Track (stumm). OK auf einem Wert führt zurück zu den Schritten.
- **Potis auf dieser Seite:** Cutoff, Resonance, Env mod, Decay; mit SHIFT Accent, Drive, Level, BPM. Auf den anderen Seiten bleiben sie, was sie waren.
- **Slide** gleitet ohne neuen Anschlag in den nächsten Schritt und wirkt nur, wenn dort ein Ton steht. Mehrere **Akzente** hintereinander öffnen das Filter immer weiter.
- Der Bass läuft durch Drive, Delay und Crush der Seite FX, seit 3.1 aber nicht mehr durch das Master-Filter. FILTER und der LFO auf Filter bewegen ihn also nicht.
- Die Bass-Spur wird nicht über MIDI gesendet und nicht live aufgenommen.

### Seite KIT

<img src="../../docs/screens/kit.png" width="384" alt="kit">

▲ / ▼ Spur (Kick, Snare, HiHat, Clap), OK nächste Spalte, ◀ / ▶ ändert. Jede Änderung spielt die Drum einmal an.

| Spalte | Wirkung |
| --- | --- |
| Tune | −12 … +12 Halbtöne (Kick/Snare: Tonhöhe, HiHat/Clap: Filterfrequenz, Sample: Abspielgeschwindigkeit) |
| Decay | Ausklingen 0–127, 64 = wie bisher (Faktor ×0,25 … ×4, zusätzlich zum RELEASE-Poti). Beim Sample: 127 = ganz ausspielen |
| Sound | ▶ öffnet die Dateiauswahl für WAV-Dateien, ◀ schaltet zurück auf den eingebauten Klang |

**Samples:** WAV-Dateien liegen in `/ext/apps_data/music_studio/samples/` (legt die App beim Start an).
PCM 8 oder 16 Bit, mono oder stereo, 4–96 kHz. Beim Laden wird auf 15.625 Hz umgerechnet (linear), auf 8 Bit
normalisiert und auf höchstens 1 s gekürzt; alle Samples zusammen höchstens 40 KB (≈ 2,6 s). Die Auswahl
wird mit der Sitzung gespeichert. Zum Testen liegen vier selbst erzeugte Beispiele in `firmware/samples/`.
Hinweis: Der Dateibrowser zeigt „..“ und lässt nach oben navigieren; BACK im Sample-Ordner schließt ihn.

### Seite FX

<img src="../../docs/screens/fx.png" width="384" alt="fx">

▲ / ▼ wählt, ◀ / ▶ ändert. Reihenfolge im Signalweg: Filter → Drive → Delay → Crush → Lautstärke.

| Eintrag | Wirkung |
| --- | --- |
| Delay | aus, 1/16, 1/8, 3/16, 1/4 – folgt dem Tempo (Puffer 8192 Werte = 0,52 s, bei langsamen Tempi wird gekürzt) |
| Feedback | Rückkopplung bis 85 %, mit leichtem Tiefpass im Rückweg |
| Delay mix | Lautstärke der Echos |
| Drive | weiche Übersteuerung (x/(1+|x|)) mit Pegelausgleich; wird bis Stufe 48 sanft eingeblendet |
| Crush | weniger Bits (bis 2 Bit) und Sample-and-Hold (bis ÷8) |
| Swing | gerade Sechzehntel länger, ungerade kürzer, bis zum Triolen-Shuffle |
| Glide | Portamento des Synths (5 ms … 0,6 s) |
| Env mod | Hüllkurve der lautesten Synth-Stimme öffnet das Filter (303-artig, mit RESONANCE) |

### Seite LFO

<img src="../../docs/screens/lfo.png" width="384" alt="lfo">

▲ / ▼ wählt, ◀ / ▶ ändert. Das Bild rechts zeigt einen Durchlauf, die gepunktete Linie die aktuelle Stelle.

| Eintrag | Wirkung |
| --- | --- |
| Rate | Sync *BPM*: 4 bar, 2 bar, 1 bar, 1/2, 1/4, 1/8, 1/8T (Triole), 1/16, an Schritt 1 ausgerichtet. Sync *free*: 0,1–12,8 Hz |
| Depth | Stärke 0–127, 0 = aus (Startwert) |
| Target | Filter (Wah/Wobble, auf die ganze Mischung), Pitch (Vibrato des Synths, ganz auf ±1 Oktave), Volume (Tremolo der ganzen Mischung) |
| Wave | Sine, Triangle, Saw (fallend), Square, Random (je Durchlauf ein Zufallswert) |
| Sync | BPM / free |

### SHIFT-Potiebene

<img src="../../docs/screens/shift_layer.png" width="384" alt="shift_layer">

Solange SHIFT gehalten wird, steuern die Potis andere Werte; ein Kasten über der Hilfezeile zeigt die Belegung.
Ein Poti übernimmt erst, wenn es nach dem Umschalten um mindestens 4 Schritte bewegt wurde (kein Sprung).
Das gilt auch beim Loslassen von SHIFT für die normale Ebene.

| Seite | FILTER · RESO · ATTACK · RELEASE |
| --- | --- |
| SYNTH | Note (Halbton in der Oktave) · Oktave (C1–C6) · Decay · Sustain |
| DRUMS, KIT | Tune · Decay der gewählten Spur · Swing · Tempo (Synth-Spur: Glide · Env mod · Swing · Tempo) |
| FX | Feedback · Delay mix · Drive · Crush |
| BASS | Accent · Drive · Level · Tempo (ohne SHIFT: Cutoff · Resonance · Env mod · Decay) |
| LFO | Rate · Depth · Target · Wave |
| SOUND | Volume · Decay · Sustain · Glide |
| CHAOS | Amount |

### Seite SOUND

<img src="../../docs/screens/sound.png" width="384" alt="sound">

▲ / ▼ wählt den Eintrag, ◀ / ▶ ändert den Wert.

| Eintrag | Wirkung |
| --- | --- |
| Waveform, Volume, Decay, Sustain | Klang des Synths und Gesamtlautstärke |
| Tempo | 60–240 BPM |
| Pattern | A, B oder A+B (wechselt jeden Takt); am Shield SHIFT + PLAY |
| Copy A to B, Clear pattern | mit OK ausführen |
| Record | Aufnahme an/aus wie der REC-Taster |
| Shield buttons | normal oder pads (Pad-Modus, auch SHIFT + REC) |
| Filter, Resonance, Attack, Release | wie die vier Potis, für den Betrieb ohne Shield |
| Knobs | ohne Shield auf *off* stellen, dann gelten die vier Einträge darüber |
| Output | Shield oder Flipper (eingebauter Lautsprecher) |
| 5V Pin 1 | Versorgung des Verstärkers, schaltet die App selbst |
| Display light | immer an oder automatisch |
| Dolphin | wird hier nicht verraten |
| MIDI (J3), MIDI clock, MIDI channel | MIDI über das Kabel an J3, siehe unten |

### Pad-Modus

SHIFT + REC macht PLAY, REC und CHAOS zu Pads: auf SYNTH Grundton, Quinte und Oktave der gewählten Note, sonst Kick, Snare und die gewählte Spur
(DRUMS, KIT) bzw. HiHat. Mit SHIFT: PLAY = Start/Stop, REC = Pad-Modus aus, CHAOS = Aufnahme an/aus.

### MIDI

Kabel für J3: [MIDI_KABEL.md](../../hardware/midi_kabel/MIDI_KABEL.md). *MIDI clock* send: der Flipper gibt Clock, Start/Stop und Noten aus. follow: er folgt einer
fremden Clock (Kopfzeile EXT). Synth auf dem gewählten Kanal, Drums auf Kanal 10. Empfang: Noten, Program Change 1/2/3 = Pattern A/B/A+B,
CC 74/71/73/72/7 = Filter/Resonance/Attack/Release/Volume.

### Seite CHAOS

<img src="../../docs/screens/chaos.png" width="384" alt="chaos">

▲ / ▼ wählt den Eintrag, OK oder ◀ / ▶ schaltet um. Rechts zeigen zwei Balken, wie viel gerade
über Infrarot (IR) und Funk (RF) ankommt; ein durchgestrichener Balken heißt: Quelle aus.

| Eintrag | Wirkung |
| --- | --- |
| Chaos | Hauptschalter (auch mit dem CHAOS-Taster auf dem Shield Rev 2.4) |
| Infrared | Der IR-Empfänger des Flipper wird hörbar (Knattern). Jeder Code wird mit dem Infrarot-Decoder der Firmware erkannt (NEC, Samsung, RC5, SIRC …); unbekannte Codes bekommen einen Fingerabdruck aus dem ganzen Burst (bis 128 Flanken). Aus Gerät und Taste entsteht ein Hash, der Drum-Klang, Stimmung (±6 Halbtöne) und einen kurzen Ton (Moll-Pentatonik, feste Hüllkurve, unabhängig von den Potis) wählt – jede Taste klingt anders, dieselbe Taste immer gleich. Gehaltene Taste: Wirbel mit derselben Drum. Die Hilfezeile zeigt das erkannte Signal |
| Radio 433 | Der Sub-GHz-Empfänger (433,92 MHz, OOK) wird hörbar: Grundrauschen als Knistern, Funksignale als Pulse. Pakete (Ende nach 3,5 ms Ruhe) werden über die letzten 24 Pulse gehasht; derselbe Code muss zweimal innerhalb von 300 ms kommen und spielt dann wie bei IR einen eigenen Klang. Ändert sich die Funkaktivität, öffnet sich das Filter. **Es wird nur empfangen, nie gesendet** |
| Random | Am Anfang jedes Takts wird ein Drum-Schritt umgedreht und manchmal eine Synth-Note (Moll-Pentatonik) oder Pause gesetzt. Das eigentliche Pattern bleibt unverändert; auf DRUMS sind Zufallsschritte als Rahmen mit Punkt zu sehen |
| Vibration | Vibrationsmotor pulst auf jede Kick (folgt der Vibrations-Einstellung des Flipper) |
| LED | RGB-LED blinkt im Takt: Kick rot, Snare grün, Clap weiß, HiHat blau |
| Amount | wie laut IR und Funk dazugemischt werden und wie stark der Funk das Filter öffnet (0–127) |
| Keep random | übernimmt die Zufallsänderungen fest ins Pattern |
| Discard random | löscht die Zufallsänderungen, das Original-Pattern spielt wieder |

Chaos aus lässt die Zufallsänderungen liegen (beim nächsten Chaos an geht es dort weiter).
**SHIFT + CHAOS** auf dem Shield ist der Notaus: Chaos aus und Zufall verworfen.

### Seite SETS

<img src="../../docs/screens/presets.png" width="384" alt="presets"> <img src="../../docs/screens/my_sets.png" width="384" alt="my_sets">

◀ / ▶ wechselt zwischen *PRESETS* und *MY SETS*, ▲ / ▼ wählt.

| Taste | PRESETS | MY SETS |
| --- | --- | --- |
| OK | laden (auch während das Pattern läuft) | Platz laden; *Undo* holt den Stand vor dem letzten Laden zurück |
| OK halten | Start / Stop | in Platz 1–8 speichern. Ist der Platz belegt: innerhalb von 4 s noch einmal halten |

- Geladene Klangwerte gelten, bis ein Poti bewegt wird. Lautstärke, MIDI und Licht ändern sich beim Laden nicht.
- Presets schalten auf die eingebauten Drums und auf Pattern A+B. Ein gespeicherter Platz heißt wie das Preset, aus dem er entstanden ist.
- Dateien: `apps_data/music_studio/set1.mss` … `set8.mss`, `set0.mss` = Undo. Beim Beenden speichert die App weiterhin `session.mss`.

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
| CHAOS | Chaos-Modus an/aus; mit SHIFT: Notaus |

Die Potis wirken sofort. Sie werden alle 20 ms gelesen.

## Hardware-Hinweise

- Die App schaltet die 5 V an Header-Pin 1 selbst ein (`furi_hal_power_enable_otg`) und beim Beenden wieder aus, falls sie sie eingeschaltet hat.
- Das ADC des Flipper misst nur bis 2,5 V. Auf dem Shield Rev 2.3 begrenzt R9 (1 kΩ) die Poti-Oberseite deshalb auf ca. 2,36 V.
- Belegte Pins: PA7 Audio, PA6/PA4/PC1/PC0 Potis, PB3/PB2/PC3 Taster, PB14 REC-LED, ab Rev 2.4 zusätzlich PB7 CHAOS-Taster (Header-Pin 14).
- PB7 ist sonst der Empfangspin der seriellen Schnittstelle (Log-Ausgabe, Erkennung von Erweiterungsmodulen). Solange die App läuft,
  schaltet sie die Erkennung von Erweiterungsmodulen ab und belegt die Schnittstelle – wie die GPIO-App des Flipper
  (`expansion_disable`, `furi_hal_serial_control_acquire`). Beim Beenden wird beides zurückgegeben. Ist die Schnittstelle
  schon belegt (z. B. USB-UART-Brücke aktiv), meldet die App „USART busy“; Chaos lässt sich dann über die Seite CHAOS schalten.
- Ohne Rev-2.4-Shield funktioniert der Chaos-Modus vollständig über die Seite CHAOS: alle Quellen sind im Flipper eingebaut.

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
| Chaos: Infrarot | IR-Empfänger (PA0, aktiv low) wird als einfacher Eingang gelesen, im Audio-Interrupt 15.625-mal pro Sekunde, und ohne Pufferverzögerung zugemischt. Die IR-Bibliothek der Firmware wird bewusst nicht benutzt: sie belegt TIM2, den der Funkempfang braucht |
| Chaos: Funk | interner CC1101 über `subghz_devices_*` (gleiche Reihenfolge wie die Sub-GHz-App: reset, idle, Preset OOK 650 kHz async, Frequenz, flush, async RX). Der Timer-Interrupt des Funkempfangs meldet jede Flanke; der Pegel wird im Audio-Interrupt zugemischt |
| Chaos: Vibration/LED | über den Notification-Dienst (`sequence_set_vibro_on`, `sequence_set_only_red_255` …), synchron zum hörbaren Schritt |

## Bauen

```
ufbt          # baut music_studio.fap
ufbt launch   # baut, kopiert auf den Flipper und startet
```

