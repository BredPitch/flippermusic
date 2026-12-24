# Music Studio 3.2 für Flipper Zero (mit Chaos-Modus und MIDI)

> **Neu in 3.2 (24.12.2026): Diskonebel, KEEP GROOVIN, Potiwerte im Bildschirmschoner**
> - **Schmelzszene:** Bühne und Delfin verschwinden im Diskonebel, die Buchstaben A C I D laufen auch von oben herunter, und aus der Pfütze steigt KEEP GROOVIN. Danach gibt der Nebel die Bühne wieder frei.
> - **Potis im Bildschirmschoner:** Beim Drehen erscheinen Name, Balken und Wert unten, die Szene läuft weiter.
> - **Shield-Taster beenden den Bildschirmschoner** und wirken dabei sofort (PLAY startet oder stoppt also wie gewohnt). Bei Tasten am Flipper weckt der erste Druck nur auf.

> **Neu in 3.1 (24.12.2026): Bass-Regler greifen, sanfterer Drive, ACID und Träume**
> - **Bass:** läuft nicht mehr durch das Master-Filter; Resonance, Env mod, Decay und Accent wirken deutlich stärker.
> - **Drive** (FX und Bass) setzt sanft ein statt schon bei Stufe 1 zu verzerren; die Presets nutzen ihn kaum noch oder gar nicht.
> - **Bildschirmschoner:** Neben dem schmelzenden Smiley schmelzen links A C und rechts I D. Bei Stopp schmilzt nichts mehr, stattdessen träumen Delfin und Smiley vom Auftritt und vom Tanzen.

> **Neu in 3.0 (24.12.2026): Acid-Bass, ruhiges Bearbeiten, schmelzender Smiley**
> - **Seite BASS:** einstimmiger Bass nach Art der TB-303 mit eigenem Filter, Akzent und Slide je Schritt und einem Generator für Acid-Linien.
> - **A+B springt beim Bearbeiten nicht mehr um:** Solange du auf DRUMS oder BASS Tasten drückst, wiederholt sich das sichtbare Pattern
>   (Anzeige *=A* / *=B*). 3 s nach der letzten Taste geht es am nächsten Taktende weiter. Bei laufender Aufnahme gilt das nicht.
> - **Bildschirmschoner:** Nach gut einer Minute wächst der Acid-Smiley in die Bildmitte und schmilzt zur Pfütze, danach geht die Show weiter.

> **Neu in 2.9 (24.12.2026): Presets, Speicherplätze, leise Schritte**
> - **Seite SETS:** 10 fertige Grooves (Techno, Acid, House, Deep House, Hip-Hop, Trap, Dub, Dub Techno, UK Garage, Drum+Bass) und
>   8 eigene Speicherplätze für Pattern A/B samt Klang, Effekten, LFO, Mute und Samples. Vor jedem Laden sichert die App den alten Stand (*Undo*).
> - **Leise Schritte (Ghost Notes):** DRUMS, SHIFT + ▼ setzt den Schritt leise, SHIFT + ▲ normal. Halb hohes Kästchen, 40 % Pegel, MIDI-Anschlag 45.
> - **SHIFT + Back** geht eine Seite zurück; von DRUMS aus liegt SETS damit direkt daneben.

> **Neu in 2.8 (24.12.2026): LFO, Wertanzeige, Spuren stummschalten**
> - **LFO** (neue Seite LFO): bewegt Filter, Tonhöhe des Synths oder Lautstärke, im Takt (4 Takte … 1/16) oder frei (0,1–12,8 Hz).
> - **Wertanzeige:** Wer an einem Poti dreht, sieht auf jeder Seite 1,5 s lang Name, Balken und Wert in der Hilfezeile, auch in der SHIFT-Ebene.
>   Ein Poti mit Wackelkontakt wird erkannt und braucht einen größeren Weg, damit die Anzeige nicht von selbst aufgeht.
> - **Stummschalten:** Auf DRUMS mit ◀ von Schritt 1 auf den Spurbuchstaben gehen, OK schaltet die Spur stumm. Mit ▲/▼ zur nächsten Spur.
> - Sitzungen aus 2.7 werden weiter geladen. Ohne LFO und Mute ist der Klang bitgleich mit 2.7.

> **Neu in 2.7 (22.12.2026): viel weniger Rechenzeit, gleicher Klang**
> - **Anzeige:** Neu gezeichnet wird nur, wenn sich etwas Sichtbares ändert (höchstens 25 Bilder/s, mindestens 4; Schoner ca. 12).
> - **Klangerzeugung:** Filter- und Hüllkurvenwerte werden nur bei Reglerbewegung neu berechnet, die Stimmen laufen in Schleifen je
>   Abschnitt statt je Sample, Stille kostet fast nichts. Im PC-Test mit 400 zufälligen Einstellungen **bitgleich** mit 2.6 (`gleichtest.c`).
> - **Speicher:** Der Delay-Puffer (16 KB) wird erst belegt, wenn das Delay gebraucht wird. Reicht der Speicher für ein Sample oder das
>   Delay nicht, kommt eine Meldung statt eines Absturzes.
> - **Unruhiges Poti:** Licht und Bildschirmschoner reagieren nur noch auf deutliches Drehen (rund ein Fünftel des Wegs), nicht auf
>   einen Wackelkontakt. Der Klang folgt den Potis wie bisher sofort.
>
> Gemessen am Gerät (Offiziell 1.5.1, `top` im CLI, CPU in %):
>
> | | Anzeige 2.6 → 2.7 | Audio 2.6 → 2.7 | frei 2.6 → 2.7 |
> |---|---|---|---|
> | Stopp, alle Seiten | 43–63 → 3–4 | 12,6 → 2,6 | ca. 16–33 → 87–89 |
> | Wiedergabe, alle Seiten | 43–63 → 6–9 | ca. 27 → 14–16 | → 69–74 |
> | Wiedergabe mit Chaos (nur 2.7 gemessen) | 25 | 19 | 51 |

> **Neu in 2.6 (21.12.2026): Bildschirmschoner mit mehr Leben** (eigene Datei `saver.c`)
> - **Instrumente richtig herum:** Der Delfin steht hinter dem Pult, also zeigen Pads und Tastenvorderkanten zu ihm. Aus
>   unserer Sicht liegen Kick und tiefe Töne rechts, und das Lauflicht läuft von rechts nach links. Vorne sieht man die
>   Rückwand des Geräts mit LED-Pegel (Ausschlag bei Kick, Snare, Clap).
> - **Acid-Smiley** läuft durch die Szene: tanzt auf der einen Box, springt auf die Bühne, geht hinter dem Delfin durch,
>   springt auf die andere Box, tanzt und geht ab. Der nächste Durchgang kommt von der anderen Seite.
> - Zwei Scheinwerfer schwenken und werden auf den Schlag heller. Der Delfin wiegt sich im Takt, trägt am Keyboard eine
>   Sonnenbrille und reißt vor jedem Instrumentenwechsel den Arm hoch. Bei Stopp schlafen Delfin und Smiley.
> - Sparsam gezeichnet: Figuren als Striche statt Icons (`saver_sprites.h`, erzeugt von `tools/make_dolphin.py`); lösen andere
>   Ansichten Bilder aus, erscheint das letzte Bild noch einmal (nicht bei Momentum, dort fehlt Apps der Zugriff auf den Bildpuffer).
>   Am Gerät gemessen (Offiziell 1.5.1, Wiedergabe): Anzeige-Thread 15,5 % CPU statt 45 % im ersten Entwurf, 49 % frei, 0 Unterläufe,
>   freier Heap 44 KB. Zum Vergleich: Die normale DRUMS-Seite (50 Bilder/s) braucht 44 %.
> - Vorschau ohne Flipper: `firmware/pruefungen/saver_vorschau/` (zeichnet `saver.c` unverändert am PC, `saver.gif`).

> **Neu in 2.5 (21.12.2026):**
> - **Sitzung wird gespeichert:** Beim Beenden schreibt die App Pattern A/B und die Einstellungen (Klang, KIT, FX, Tempo,
>   Pattern-Modus, MIDI, gewählte Samples) nach `apps_data/music_studio/session.mss` und lädt sie beim nächsten Start.
>   Fehlt die Datei, startet das Demo-Pattern. Nicht gespeichert: REC, Pad-Modus, Chaos an/aus. Neu im SOUND-Menü: *Clear pattern*.
> - **REC ohne Shield:** SOUND → *Record* on/off (wie der REC-Taster).
> - **MIDI wird mit aufgenommen:** Bei REC und laufendem Pattern schreiben Noten auf dem Synth-Kanal und Drums auf Kanal 10
>   in das Pattern, auf den Schritt, der beim Empfang hörbar war. Live gespielte Drums gehen jetzt auch per MIDI raus.
> - **Pad-Modus:** SHIFT + REC (oder SOUND → *Shield buttons* pads). Dann spielen PLAY, REC und CHAOS:
>   auf der SYNTH-Seite Grundton, Quinte und Oktave der gewählten Note (Pfeiltasten wählen den Grundton, Note klingt,
>   solange der Taster gedrückt ist); auf allen anderen Seiten Kick, Snare und die Spur unter dem Cursor (DRUMS) bzw.
>   die gewählte Drum (KIT), sonst HiHat. Mit SHIFT: PLAY = Start/Stop, REC = Pad-Modus aus, CHAOS = Aufnahme an/aus.
>   Kopfzeile zeigt PAD. Bei REC werden die Pads aufgenommen; die Entprellzeit der Taster (40–60 ms) wird dabei herausgerechnet.
>   Die Taster selbst reagieren wegen der Entprellung etwa 50 ms verzögert.

> **Neu in 2.4 (21.12.2026): MIDI über J3** mit einem Kabel, in dem die Bauteile stecken; Bauanleitung in
> `hardware/midi_kabel/MIDI_KABEL.md`. MIDI OUT an J3 Pin 5 (PB6, USART 31.250 Baud), MIDI IN an J3 Pin 3 (PA14, Software-UART).
> SOUND → *MIDI (J3)* on/off, *MIDI clock* send (Flipper ist Master: Clock, Start/Stop, Noten) / follow (folgt einer
> fremden Clock, Kopfzeile zeigt EXT), *MIDI channel* 1–16 für den Synth, Drums immer Kanal 10 (36/38/42/39).
> Empfang: Noten, Program Change 1/2/3 = Pattern A/B/A+B, CC 74/71/73/72/7 = Filter/Resonance/Attack/Release/Volume.
> Neue Datei `midi.c`; Test am PC: `firmware/pruefungen/hosttest_v2_1/miditest.c`. Am Gerät nur ohne Kabel geprüft.

> **Flipper-App-Katalog (21.12.2026):** Lizenz MIT (`LICENSE`). Katalogtexte auf Englisch in `docs/description.md`
> und `docs/changelog.md` (nur erlaubtes Markdown: Überschrift 1/2, fett, kursiv, Listen, Links), Bilder in `screenshots/`
> (512 × 256, nur Orange 254/138/44 und Schwarz, aus dem Bildschirmspeicher des Flippers). Das Katalog-Manifest liegt in
> `docs/catalog_manifest.yml` (Kopie für den Pull Request an flipperdevices/flipper-application-catalog,
> Pfad dort `applications/Media/music_studio/manifest.yml`). Code mit `ufbt format` formatiert, `ufbt lint` ohne Befund.
> Log nur noch bei Fehlern bzw. auf Stufe debug; die Pegelmeldung jede Sekunde ist entfallen (Unterläufe werden als Warnung gemeldet).
> Der Emulator liegt jetzt in `firmware/klanglabor_emulator/` (nicht mehr im App-Ordner, sonst würde er mitgeprüft).
> Fehler behoben: Beim Beenden mit geladenem WAV-Sample ging ein Ereignis an die schon freigegebene Warteschlange.

> **Neu in 2.3 (21.12.2026):**
> - **Pattern A/B** wie bei der TR-8: SOUND → *Pattern* A, B oder A+B (wechselt jeden Takt), Shield: SHIFT + PLAY.
>   Umgeschaltet wird immer zum nächsten Takt. B startet als Kopie von A; SOUND → *Copy A to B*. Die DRUMS-Seite zeigt
>   oben A, B oder AB und bei A+B das gerade laufende Pattern.
> - **Melodien in der Synth-Spur:** DRUMS, Spur Y: SHIFT + ▲/▼ ändert die Note des gewählten Schritts (mit Vorhören);
>   SHIFT + FILTER-Poti stellt sie direkt ein (C2–C6). Ein leerer Schritt beginnt mit der Note der SYNTH-Seite.
> - **SHIFT-Potiebene nur bei echter Bewegung:** Nach Wechsel von Seite, Spur oder Schritt muss ein Poti erst bewegt werden;
>   vorher überschrieb ein ruhendes Poti den neu gewählten Schritt bzw. die neue Spur.
> - **FX überarbeitet** (am PC gemessen, `firmware/pruefungen/hosttest_v2_1/fxtest.c`): Delay startet auf 1/8 mit Mix 0,
>   Feedback/Mix schalten ein ausgeschaltetes Delay auf 1/8 (vorher wirkungslos). Crush ist ab 1 hörbar (vorher erst ab ~20).
>   Env mod senkt die Grundfrequenz und öffnet darüber – wirkt jetzt auch bei ganz offenem FILTER (vorher wirkungslos)
>   und war vorher ab ~30 am Anschlag. Swing verschiebt Schritt 2, 4, 6 … um bis zu 42 ms bei 120 BPM; im Demo-Pattern
>   liegt dort nichts, deshalb war er dort nicht zu hören.
> - **Display-Licht:** SOUND → *Display light* always (Standard) / auto. Bei auto halten Shield-Taster und Potis das Licht an.
> - **Delfin-Bildschirmschoner:** SOUND → *Dolphin* aus / nach 5, 15 (Standard), 30, 60 s ohne Eingabe. Bühnenszene im Stil
>   der Flipper-Animationen (schwarzer Grund, Sterne, zwei Lautsprecher): ein eigener Delfin mit Kopfhörern (gezeichnet von
>   `tools/make_dolphin.py`, keine Bilder aus der Firmware übernommen) taucht hinter dem Gerät auf und spielt im echten Takt –
>   Lauflicht und Pads folgen dem Sequencer, die Flossen schlagen bei Treffern, der Kopf nickt auf jede Viertel, die
>   Lautsprecher pumpen mit der Kick, Noten steigen auf. Alle 8 s wechselt er ans Keyboard (die gespielte Taste ist gedrückt).
>   Bei Stopp schläft er auf dem Gerät ein (Zzz). Eine Flipper-Taste weckt auf (die Taste wird dabei verschluckt);
>   Shield-Taster und Potis funktionieren weiter. Der Schoner zeichnet nur ca. 12 Bilder/s (spart Akku; mit 50 Bildern/s
>   brach beim Testen die USB-Bildschirmübertragung ab und der Flipper startete zweimal neu).
> - **Taster-Entprellung:** Drücken zählt erst nach 3 Abfragen (60 ms), Loslassen nach 2. Jeder Tasterwechsel und jeder
>   verworfene kurze Impuls steht mit den vier Poti-Spannungen im Log (`log debug`, z. B. „SHIFT gedrueckt  Potis 2431 1217
>   1630 1817 mV“) – so lassen sich Wackelkontakte und Kriechströme finden.
> - **Befund am Bausatz (21.12.2026):** SHIFT löste abhängig vom RELEASE-Poti aus. Im Log fiel bei jedem SHIFT-„Druck“ die
>   RV4-Spannung (PC0) von 1,83 V auf 0,7 V und die übrigen Potis um 7 % – zwischen PC3 und PC0 besteht ein Kriechweg von
>   ca. 1,4 kΩ (gerechnet). PC3 und PC0 laufen auf der Oberseite nebeneinander (Abstand 0,4–0,65 mm an der PC3-Durchkontaktierung
>   bei x 58 / y 39 und am PC3-Ende von R3). Kein Firmwarefehler; Abhilfe: Stelle reinigen/prüfen (Anleitung, Fehlersuche).

> **Neu in 2.2 (18.12.2026):** Seiten **KIT** (Tune/Decay je Drum-Spur, eigene WAV-Samples) und **FX**
> (Delay mit Feedback, Drive, Crush, Swing, Glide, Env-Mod), **SHIFT-Potiebene** auf jeder Seite,
> IR/433-Signale klingen je Taste bzw. Code verschieden. Details unten bei den Seiten und im Abschnitt *Gerätetest*.
> Der Ordner heißt weiter `flipper_music_app_v2_1`.

Drum Machine und Synthesizer mit eigener Klangerzeugung. Die App berechnet jeden Klang selbst
(15.625 Abtastwerte pro Sekunde) und gibt ihn als 8-Bit-PWM aus:

- **mit Music Studio Shield Rev 2.3 bis 2.5:** auf PA7 (Header-Pin 2) → Tiefpass → LM386 → Lautsprecher
- **ohne Shield:** über den eingebauten Flipper-Lautsprecher (Einstellung *Ausgabe: Flipper*)

**Shield-Erkennung (seit 01.12.2026):** Beim Start schaltet die App an PB3/PB2/PC3 kurz den internen Pull-down ein.
Mit Shield ziehen dessen 10-kΩ-Pull-ups (R1–R3) die Leitungen auf HIGH. Sind mindestens 2 von 3 HIGH, gilt das Shield als erkannt.
**Ohne Shield** startet die App direkt mit *Ausgabe: Flipper* und *Potis: aus* und meldet „Kein Shield: Flipper-Lautsprecher“.
Vorher startete sie immer mit *Ausgabe: Shield* und blieb ohne Shield stumm (Befund beim ersten Gerätetest).

**Fertige App-Dateien** (`firmware/build/`), je nach Firmware auf dem Flipper:

| Firmware | Datei | API |
|---|---|---|
| Offiziell 1.5.1 | `music_studio_v3_2_official_fw1.5.1_api88.fap` | 88.2 |
| Momentum mntm-012 | `music_studio_v3_2_momentum_mntm-012_api87.fap` | 87.1 |
| Unleashed unlshd-097 | `music_studio_v3_2_unleashed_unlshd-097_api88.fap` | 88.30 |

Die Datei kommt auf die SD-Karte nach `apps/Media/`, zum Beispiel mit qFlipper oder der Flipper-App fürs Handy.
Nach einem Firmware-Update muss die App eventuell neu gebaut werden, sonst meldet der Flipper eine API-Abweichung.

**Bildschirmtexte englisch (seit 08.12.2026, für die 40C3-Ausgabe):** Alle Texte auf dem Flipper-Display sind jetzt englisch.
Die Beschreibung unten verwendet noch die alten deutschen Namen. Zuordnung:

| bisher | jetzt |
|---|---|
| Wellenform: Sinus / Rechteck / Saege / Dreieck | Waveform: Sine / Square / Saw / Triangle |
| Lautstaerke, Resonanz, Potis, Ausgabe, an / aus | Volume, Resonance, Knobs, Output, on / off |
| Infrarot, Funk 433, Zufall, Anteil | Infrared, Radio 433, Random, Amount |
| Zufall behalten / verwerfen | Keep random / Discard random |
| Notenname H | B |
| „Kein Shield: Flipper-Lautsprecher“, „USART belegt: CHAOS nur im Menue“ | „No shield: Flipper speaker“, „USART busy: CHAOS via menu“ |

Ebenfalls neu: `application.fam` nennt die Quelldateien ausdrücklich (`sources=`), weil ufbt sonst `emulator/emu.c` mitbaut und abbricht.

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

### Seite SYNTH (live spielen)

| Taste | Funktion |
| --- | --- |
| OK halten | Ton spielt, solange OK gedrückt ist |
| ▲ / ▼ | Halbton höher / tiefer. Während OK gehalten wird, gleitet die Tonhöhe mit (Legato) |
| ◀ / ▶ | Oktave tiefer / höher |
| SHIFT (Shield) + ▲ / ▼ | Wellenform: Sinus, Rechteck, Säge, Dreieck |
| SHIFT + Potis | Note, Oktave, Decay, Sustain (siehe *SHIFT-Potiebene*) |

### Seite BASS (neu in 3.0)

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

### Seite KIT (neu in 2.2)

▲ / ▼ Spur (Kick, Snare, HiHat, Clap), OK nächste Spalte, ◀ / ▶ ändert. Jede Änderung spielt die Drum einmal an.

| Spalte | Wirkung |
| --- | --- |
| Tune | −12 … +12 Halbtöne (Kick/Snare: Tonhöhe, HiHat/Clap: Filterfrequenz, Sample: Abspielgeschwindigkeit) |
| Decay | Ausklingen 0–127, 64 = wie bisher (Faktor ×0,25 … ×4, zusätzlich zum RELEASE-Poti). Beim Sample: 127 = ganz ausspielen |
| Sound | ▶ öffnet die Dateiauswahl für WAV-Dateien, ◀ schaltet zurück auf den eingebauten Klang |

**Samples:** WAV-Dateien liegen in `/ext/apps_data/music_studio/samples/` (legt die App beim Start an).
PCM 8 oder 16 Bit, mono oder stereo, 4–96 kHz. Beim Laden wird auf 15.625 Hz umgerechnet (linear), auf 8 Bit
normalisiert und auf höchstens 1 s gekürzt; alle Samples zusammen höchstens 40 KB (≈ 2,6 s). Samples werden nicht
gespeichert. Zum Testen liegen vier selbst erzeugte Beispiele in `firmware/samples/`.
Hinweis: Der Dateibrowser zeigt „..“ und lässt nach oben navigieren; BACK im Sample-Ordner schließt ihn.

### Seite FX (neu in 2.2)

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

### Seite LFO (neu in 2.8)

▲ / ▼ wählt, ◀ / ▶ ändert. Das Bild rechts zeigt einen Durchlauf, die gepunktete Linie die aktuelle Stelle.

| Eintrag | Wirkung |
| --- | --- |
| Rate | Sync *BPM*: 4 bar, 2 bar, 1 bar, 1/2, 1/4, 1/8, 1/8T (Triole), 1/16, an Schritt 1 ausgerichtet. Sync *free*: 0,1–12,8 Hz |
| Depth | Stärke 0–127, 0 = aus (Startwert) |
| Target | Filter (Wah/Wobble, auf die ganze Mischung), Pitch (Vibrato des Synths, ganz auf ±1 Oktave), Volume (Tremolo der ganzen Mischung) |
| Wave | Sine, Triangle, Saw (fallend), Square, Random (je Durchlauf ein Zufallswert) |
| Sync | BPM / free |

### SHIFT-Potiebene (neu in 2.2)

Solange SHIFT gehalten wird, steuern die Potis andere Werte; ein Kasten über der Hilfezeile zeigt die Belegung.
Ein Poti übernimmt erst, wenn es nach dem Umschalten um mindestens 4 Schritte bewegt wurde (kein Sprung).
Das gilt auch beim Loslassen von SHIFT für die normale Ebene.

| Seite | FILTER · RESO · ATTACK · RELEASE |
| --- | --- |
| SYNTH | Note (Halbton in der Oktave) · Oktave (C1–C6) · Decay · Sustain |
| DRUMS, KIT | Tune · Decay der gewählten Spur · Swing · Tempo (Synth-Spur: Glide · Env mod · Swing · Tempo) |
| FX | Feedback · Delay mix · Drive · Crush |
| LFO | Rate · Depth · Target · Wave |
| SOUND | Lautstärke · Decay · Sustain · Glide |
| CHAOS | Anteil |

### Seite SOUND (Einstellungen)

▲ / ▼ wählt den Eintrag, ◀ / ▶ ändert den Wert. Einträge: Wellenform, Lautstärke, Decay, Sustain,
Tempo, Filter, Resonanz, Attack, Release, *Potis an/aus*, *Ausgabe Shield/Flipper*, *5V an Pin 1*.
Ohne Shield auf *Potis: aus* stellen, dann lassen sich Filter, Resonanz, Attack und Release hier einstellen.

### Seite CHAOS (neu in 2.1)

▲ / ▼ wählt den Eintrag, OK oder ◀ / ▶ schaltet um. Rechts zeigen zwei Balken, wie viel gerade
über Infrarot (IR) und Funk (RF) ankommt; ein durchgestrichener Balken heißt: Quelle aus.

| Eintrag | Wirkung |
| --- | --- |
| Chaos | Hauptschalter (auch mit dem CHAOS-Taster auf dem Shield Rev 2.4) |
| Infrarot | Der IR-Empfänger des Flipper wird hörbar (Knattern). **Seit 2.2:** Jeder Code wird mit dem Infrarot-Decoder der Firmware erkannt (NEC, Samsung, RC5, SIRC …); unbekannte Codes bekommen einen Fingerabdruck aus dem ganzen Burst (bis 128 Flanken). Aus Gerät und Taste entsteht ein Hash, der Drum-Klang, Stimmung (±6 Halbtöne) und einen kurzen Ton (Moll-Pentatonik, feste Hüllkurve, unabhängig von den Potis) wählt – jede Taste klingt anders, dieselbe Taste immer gleich. Gehaltene Taste: Wirbel mit derselben Drum. Die Hilfezeile zeigt das erkannte Signal |
| Funk 433 | Der Sub-GHz-Empfänger (433,92 MHz, OOK) wird hörbar: Grundrauschen als Knistern, Funksignale als Pulse. **Seit 2.2:** Pakete (Ende nach 3,5 ms Ruhe) werden über die letzten 24 Pulse gehasht; derselbe Code muss zweimal innerhalb von 300 ms kommen und spielt dann wie bei IR einen eigenen Klang. Ändert sich die Funkaktivität, öffnet sich das Filter. **Es wird nur empfangen, nie gesendet** |
| Zufall | Am Anfang jedes Takts wird ein Drum-Schritt umgedreht und manchmal eine Synth-Note (Moll-Pentatonik) oder Pause gesetzt. Das eigentliche Pattern bleibt unverändert; auf DRUMS sind Zufallsschritte als Rahmen mit Punkt zu sehen |
| Vibration | Vibrationsmotor pulst auf jede Kick (folgt der Vibrations-Einstellung des Flipper) |
| LED | RGB-LED blinkt im Takt: Kick rot, Snare grün, Clap weiß, HiHat blau |
| Anteil | wie laut IR und Funk dazugemischt werden und wie stark der Funk das Filter öffnet (0–127) |
| Zufall behalten | übernimmt die Zufallsänderungen fest ins Pattern |
| Zufall verwerfen | löscht die Zufallsänderungen, das Original-Pattern spielt wieder |

Chaos aus lässt die Zufallsänderungen liegen (beim nächsten Chaos an geht es dort weiter).
**SHIFT + CHAOS** auf dem Shield ist der Notaus: Chaos aus und Zufall verworfen.

### Seite SETS (neu in 2.9)

◀ / ▶ wechselt zwischen *PRESETS* und *MY SETS*, ▲ / ▼ wählt.

| Taste | PRESETS | MY SETS |
| --- | --- | --- |
| OK | laden (auch während das Pattern läuft) | Platz laden; *Undo* holt den Stand vor dem letzten Laden zurück |
| OK halten | Start / Stop | in Platz 1–8 speichern. Ist der Platz belegt: innerhalb von 4 s noch einmal halten |

- Geladene Klangwerte gelten, bis ein Poti bewegt wird. Lautstärke, MIDI, Licht und Bildschirmschoner ändern sich beim Laden nicht.
- Presets schalten auf die eingebauten Drums und auf Pattern A+B. Ein gespeicherter Platz heißt wie das Preset, aus dem er entstanden ist.
- Dateien: `apps_data/music_studio/set1.mss` … `set8.mss`, `set0.mss` = Undo. Beim Beenden speichert die App weiterhin `session.mss`.

**Quellen der Grooves.** Tempo, Swing und Grundfiguren folgen diesen Anleitungen; Basslinien, Klangeinstellungen und Details der Ghost Notes sind eigene.
Acid ist ohne Quelle entstanden.

| Stil | Übernommen | Quelle |
| --- | --- | --- |
| Techno | 131 BPM, Ghost-Kick vor Schlag 2 und 4, Offbeat-Hat über Sechzehnteln, leise Claps | [Attack: Rolling Techno](https://www.attackmagazine.com/technique/beat-dissected/rolling-techno/) |
| House | 124 BPM, Hats auf geraden Sechzehnteln, Swing 52–56 % | [Beat Kitchen](https://beatkitchen.io/guides/electronic-music/03-drum-programming/), [Attack: Chicago House](https://www.attackmagazine.com/technique/beat-dissected/80s-style-chicago-house/) |
| Deep House | 120–125 BPM, leise Kicks, Akkord auf dem ersten Offbeat | [Attack: Dusted Deep House](https://www.attackmagazine.com/technique/beat-dissected/dusted-deep-house/) |
| Hip-Hop | 88 BPM, leisere Kick auf Schritt 8, Snare 5/13, leise Snare am Ende | [Native Instruments](https://www.native-instruments.com/blogs/blog/hip-hop-drums-101), [NI: drum patterns](https://www.native-instruments.com/blogs/blog/drum-patterns) |
| Trap | 140 BPM halftime, Clap auf Schlag 3 | [Beat Kitchen](https://beatkitchen.io/guides/electronic-music/03-drum-programming/), [MusicRadar](https://www.musicradar.com/how-to/how-to-program-6-classic-hip-hop-trap-and-grime-beats) |
| Dub | A = One Drop, B = Steppers | [MusicRadar](https://www.musicradar.com/how-to/how-to-program-a-typical-one-drop-reggae-beat-and-add-fills), [Wikipedia](https://en.wikipedia.org/wiki/One_drop_rhythm) |
| Dub Techno | gerade, Bewegung aus Echo in punktierten Achteln (Tempo eigene Wahl, die Quelle nennt 145) | [Attack: Basic Channel](https://www.attackmagazine.com/technique/beat-dissected/basic-channel-style-dub-techno/) |
| UK Garage | 124–132 BPM, Kick auf 1 und Schritt 11, starker Swing | [Attack: UK Garage](https://www.attackmagazine.com/technique/beat-dissected/uk-garage/) |
| Drum+Bass | 174 BPM, Kick 1/11, Snare 5/13, leise Zwischenschläge | [MusicRadar](https://www.musicradar.com/how-to/how-to-program-6-different-jungle-and-drum-n-bass-grooves), [NI](https://www.native-instruments.com/blogs/blog/drum-patterns) |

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
| CHAOS (nur Rev 2.4) | Chaos-Modus an/aus; mit SHIFT: Notaus |

Die Potis wirken sofort. Sie werden alle 20 ms gelesen.

## Hardware-Hinweise

- Die App schaltet die 5 V an Header-Pin 1 selbst ein (`furi_hal_power_enable_otg`) und beim Beenden wieder aus, falls sie sie eingeschaltet hat.
- Das ADC des Flipper misst nur bis 2,5 V. Auf dem Shield Rev 2.3 begrenzt R9 (1 kΩ) die Poti-Oberseite deshalb auf ca. 2,36 V.
- Belegte Pins: PA7 Audio, PA6/PA4/PC1/PC0 Potis, PB3/PB2/PC3 Taster, PB14 REC-LED, ab Rev 2.4 zusätzlich PB7 CHAOS-Taster (Header-Pin 14).
- PB7 ist sonst der Empfangspin der seriellen Schnittstelle (Log-Ausgabe, Erkennung von Erweiterungsmodulen). Solange die App läuft,
  schaltet sie die Erkennung von Erweiterungsmodulen ab und belegt die Schnittstelle – wie die GPIO-App des Flipper
  (`expansion_disable`, `furi_hal_serial_control_acquire`). Beim Beenden wird beides zurückgegeben. Ist die Schnittstelle
  schon belegt (z. B. USB-UART-Brücke aktiv), meldet die App „USART belegt“; Chaos lässt sich dann über die Seite CHAOS schalten.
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

Geprüft wurde bisher (Stand 05.11.2026, offizielle Firmware Commit 9981d9d4 vom 30.10.2026):
- Kompilierung aller Dateien gegen die echten Firmware-Header (Host-GCC, ohne Fehler und ohne Warnungen in App-Code).
- Jedes von der App benutzte externe Symbol (191, inkl. Sub-GHz, Expansion, Serial, Notification) ist in `targets/f7/api_symbols.csv` mit `+` für Apps freigegeben.
- Chaos-Klangpfad auf dem PC simuliert (Audio-Engine + Interrupt mit nachgebildetem IR-Signal einer NEC-Fernbedienung und Funkrauschen/Sender):
  kein Pufferunterlauf, keine Übersteuerung bei Anteil 64, Original-Pattern bleibt unverändert. Ergebnis: `test_chaos_demo_15625Hz.wav`
  (0–4 s Rauschen + Zufall, 4–7 s Fernbedienung gehalten, 9–12 s 433-MHz-Sender).
  Der Prüflauf erkennt im Gegentest sowohl gesperrte Funktionen (z. B. `sinf`) als auch Tippfehler.
- Unabhängiges Review (Timer-Konfiguration TIM1/TIM16, Interrupt, Threads, Bedienlogik); alle Befunde sind eingearbeitet.

**Gerätetest 01.12.2026** (Flipper Zero, offizielle Firmware 1.5.1, ohne Shield):
- Build mit `ufbt` gegen die SDKs von Offiziell 1.5.1, Momentum mntm-012 und Unleashed unlshd-095: ohne Fehler und Warnungen. `APPCHK` hat bei allen drei bestanden.
- **Neu gebaut am 08.12.2026** (englische Texte) gegen Offiziell 1.5.1 (API 88.2), Momentum mntm-012 (API 87.1) und Unleashed unlshd-097 (API 88.30; vorher unlshd-095): ohne Fehler und Warnungen, `APPCHK` bestanden. Am Gerät noch nicht wieder getestet; das Web-Klanglabor (`emulator/emu.wasm`) ist nicht neu gebaut (kein clang auf diesem PC).
- **18.12.2026, App 2.2:** KIT, FX, SHIFT-Potiebene, Samples, IR/433 je Code. Alle drei Builds ohne Warnungen (`firmware/build/music_studio_v2_2_*.fap`, alte 2.1-Dateien in `build/alt_v2_1/`). Am Gerät (Offiziell 1.5.1, mit Shield) geprüft: alle Seiten per Bildschirmfoto, WAV laden (16 Bit mono/stereo 44,1 kHz, 8 Bit 22,05 kHz), Samples während der Wiedergabe entfernen, Wiedergabe mit vier Samples + Delay (Feedback 80) + Drive + Crush: **0 Unterläufe**. Freier Heap mit App ≈ 74 KB ohne Samples, ≈ 42 KB mit 33 KB Samples; während des Dateidialogs sank das Minimum auf ≈ 26 KB. **Nicht geprüft:** SHIFT-Potiebene (braucht die echte SHIFT-Taste), IR/433 je Taste (braucht Fernbedienung), Momentum/Unleashed am Gerät.
- **18.12.2026, Anzeige:** SYNTH neu angeordnet (Filterbalken lag in der Hüllkurve), SOUND zeigt 4 Zeilen mit Scrollbalken (Hilfezeile überdeckte die 5. Zeile). Solange SHIFT am Shield gehalten wird, zeigt die Hilfezeile die Zweitfunktionen der Seite (DRUMS: Tempo/Spur leeren, SYNTH: Wellenform, sonst SHIFT+CHAOS = Panic). Am Gerät per Bildschirmfoto geprüft (Offiziell 1.5.1); alle drei Builds neu, ohne Warnungen. emu.wasm weiterhin nicht neu gebaut.
- Auf dem Gerät laufen gelassen: etwa 10 Minuten mit *Ausgabe: Shield* und 2 Minuten mit dem internen Lautsprecher, beide Male **0 Pufferunterläufe**. Die App ließ sich sauber beenden, Rückgabewert 0. Die USART wurde zurückgegeben (Expansion-Einstellungen neu geladen).
- Befund: Ohne Shield war die App stumm, weil sie mit *Ausgabe: Shield* startete. Behoben durch die Shield-Erkennung. Danach kam der Ton über den internen Lautsprecher.
- Diagnose: Neue Unterläufe meldet die App als Warnung (`log debug` im CLI); ein leeres Protokoll heißt: keine im Messzeitraum. Beim Stoppen der Ausgabe schreibt sie die Unterläufe auf Stufe *info*.
- **21.12.2026, App 2.3:** alle drei Builds ohne Warnungen (`firmware/build/music_studio_v2_3_*.fap`, 2.2 in `build/alt_v2_2/`). PC-Test der Engine (`fxtest.c`, `run.c`) mit zig cc: Chaos-Test unverändert (0 Unterläufe, Kick-Pattern unverändert). Am Gerät (Offiziell 1.5.1, mit Shield) kurz geprüft: Start, DRUMS mit Pattern-Anzeige, Bildschirmschoner erscheint nach 15 s und zeigt den dösenden Delfin. **Nicht geprüft:** A+B-Wechsel hörbar, Schritt-Noten mit SHIFT (braucht die Shield-Taste), Delfin bei laufendem Pattern, Momentum/Unleashed am Gerät.
- **19.12.2026, App 2.2 auf allen drei Firmwares am Gerät getestet** (derselbe Flipper, nacheinander umgeflasht, danach zurück auf Offiziell 1.5.1 und interne Einstellungen aus der Sicherung wiederhergestellt). Je Firmware: passende `.fap` installiert (md5 geprüft), alle 6 Seiten per Bildschirmfoto, WAV über den Dateidialog geladen, Wiedergabe mit Sample + Delay 1/8 (Feedback 68) + Drive 32, App sauber beendet. Test ohne Shield (Ausgabe Flipper-Lautsprecher).

  | Firmware | API | Anzeige | Sample laden | Unterläufe | freier Heap (min.) |
  |---|---|---|---|---|---|
  | Momentum mntm-012 | 87.1 | ok | ok | 0 | 74,8 KB (62,6 KB) |
  | Unleashed unlshd-097 | 88.30 | ok | ok | 0 | 67,6 KB (54,0 KB) |
  | Offiziell 1.5.1 | 88.2 | ok | ok | 0 | 73,3 KB (61,1 KB) |

  Hinweis zum Umflashen per CLI: `storage extract` kann auf dem Flipper keine `.tgz` entpacken („Decompression failed“); die Update-Dateien müssen entpackt auf die SD-Karte. Nach dem Wechsel zwischen Firmwares fehlte `/int/.key.u2f` – daher vorher `update backup` und danach `update restore`.

- **22.12.2026, App 2.7 auf allen drei Firmwares am Gerät getestet** (umgeflasht, danach zurück auf Offiziell 1.5.1, interne Einstellungen wiederhergestellt).
  Je Firmware der ausgelieferte Build: 6 Seiten per Bildschirmfoto, WAV geladen, Wiedergabe mit Sample, Delay, Drive und Crush, Chaos an, Bildschirmschoner, sauber beendet.
  Unterläufe: je 8 s Protokoll mit Chaos ohne Meldung; auf Offiziell zusätzlich Gesamtzähler über einen kompletten Durchlauf (Diagnose-Build) 0 und 35 s Wiedergabe ohne Meldung.

  | Firmware | API | CPU frei: Stopp / Wiedergabe / alle FX / Chaos | Heap frei mit Sample und Delay (min.) | Schoner |
  |---|---|---|---|---|
  | Offiziell 1.5.1 | 88.2 | 88 / 73 / 68 / 51 % | 50 KB (38 KB) | 12 Bilder/s |
  | Momentum mntm-012 | 87.1 | 88 / 74 / 70 / 50 % | 52 KB (39 KB) | 12 Bilder/s |
  | Unleashed unlshd-097 | 88.30 | 87 / 76 / 70 / 53 % | 45 KB (31 KB) | 12 Bilder/s |

  Volle Belegung (Offiziell): zweimal `chord.wav` plus Delay läuft, das dritte `chord.wav` wird abgelehnt (40-KB-Grenze), noch 17 KB frei. Die neue Speicherprüfung selbst ist nur am PC geprüft (Delay). Taster am Shield, MIDI-Kabel und Pad-Modus wurden dabei nicht geprüft.

- **24.12.2026, App 2.8:** Alle drei Builds ohne Warnungen, `ufbt lint` ohne Befund. PC-Test: ohne LFO und Mute bitgleich mit 2.7 (400 Läufe),
  LFO und Mute in `lfotest.c`. Am Gerät (Offiziell 1.5.1, mit Shield): Sitzung aus 2.7 geladen, DRUMS mit Mute und LFO-Seite per Bildschirmfoto,
  Wertanzeige mit simulierten Potibewegungen (Testbuild), rund 40 s ohne Berührung keine Fehlanzeige. Alle Schritte aller Spuren plus LFO auf das Filter,
  Lautstärke 0: 12 s Protokoll ohne Unterlauf, Audio 29 % CPU. **Nicht geprüft:** Klang des LFO mit dem Ohr, Drehen an echten Potis, Momentum und Unleashed am Gerät.

- **24.12.2026, App 3.0 (enthält 2.9):** Alle drei Builds ohne Warnungen, `ufbt lint` ohne Befund. PC-Tests: 20.000 erzeugte Linien gültig, Tonhöhe, Slide,
  Akzent, Filter bei allen Extremwerten stabil, Pattern-Halt (`basstest.c`); Presets gültig (`presettest.c`); ohne Bass und leise Schritte bitgleich mit 2.7.
  Am Flipper (Offiziell 1.5.1, mit Shield, stumm): BASS, SETS (Laden bei laufendem Pattern, Speichern, Überschreibschutz, Undo), Pattern-Halt und Schmelzszene bedient; alle Spuren, Bass, Delay und Drive
  gleichzeitig ohne Unterlauf in zwei 12-s-Messfenstern, Audio ca. 38 % CPU (nachgemessen), rund 7 KB Speicher frei im ungünstigsten Moment mit Delay, ohne Delay 19 KB. Klang nur gemessen, nicht gehört.
- **24.12.2026, App 3.1:** Alle drei Builds ohne Warnungen, `ufbt lint` ohne Befund. `basstest.c` misst jetzt die Wirkung jedes Bass-Reglers, auch bei fast geschlossenem Master-Filter;
  ohne Bass und mit Drive 0 oder ab 48 bitgleich mit 3.0. Am Flipper (Offiziell 1.5.1, stumm): alle Spuren, Bass und Effekte ohne Unterlauf in zwei 12-s-Fenstern (normale Szene und ACID),
  Audio 39 % CPU, Anzeige bis 28 %; Traum bei Stopp geprüft. Klang nur gemessen, nicht gehört.
- **24.12.2026, App 3.2:** Alle drei Builds ohne Warnungen, `ufbt lint` ohne Befund. Am Flipper (Offiziell 1.5.1, stumm) mit einer Testfassung, die Poti und SHIFT simuliert und die Szene
  vorzieht: ganze Schmelzszene, Potiwert über Bühne und Buchstaben, SHIFT beendet den Schoner. Kein Unterlauf; Anzeige im Nebel kurz 45–50 % CPU, sonst 17–30 %, Audio 39 %.
  Die zuerst veröffentlichte Datei für die offizielle Firmware enthielt versehentlich Testcode und wurde am selben Tag ersetzt.
  Speicher frei im ungünstigsten Moment mit Delay rund 4 KB. **Nicht geprüft:** echtes Drehen und echte Taster im Schoner, Momentum und Unleashed am Gerät.

**Noch nicht am Gerät geprüft:** Shield-Betrieb (Potis, Taster, LM386), CHAOS-Quellen und CPU-Last bei starkem Funkrauschen.
Beim Test auf dem Gerät besonders auf Knacken (Pufferunterlauf, `ms_engine_underruns()`), CPU-Last
und das Zusammenspiel mit dem internen Lautsprecher achten. Für den Chaos-Modus zusätzlich prüfen: CPU-Last bei starkem
Funkrauschen (jede Flanke ist ein Interrupt, wie bei „Read RAW“ der Sub-GHz-App) und ob der IR-Empfänger ohne IR-Bibliothek
Signale liefert (laut Firmware-Quelltext hat er keine eigene Stromversorgungs-Schaltung, das ist aber am Gerät zu bestätigen).
