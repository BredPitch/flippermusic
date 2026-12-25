# Music Studio Shield – Entwicklungs- und Chatverlauf (Übergabe an Claude Code)

Stand: 25.11.2026. Diese Datei fasst die Arbeit aus dem bisherigen Claude-Chat zusammen (Projekt „Flipper Zero Musik“, Stand bis 25.11.2026).
Die Projektbeschreibung mit Eckdaten, GPIO-Tabelle und Arbeitsweise steht in `CLAUDE.md`. Diese Datei ergänzt sie um drei Dinge: den Verlauf, die getroffenen Entscheidungen und die offenen Punkte.

---

## 1. Ziel und feste Regeln

- **Produkt:** Erweiterungsplatine („Shield“) für den Flipper Zero mit Drum-Machine und Synthesizer, dazu eine Flipper-App in C.
  - Verkauft wird das Shield als **Einsteiger-Lötbausatz**.
  - Nur THT-Bauteile, Pads ≥ 1,8 mm, Pad-Abstand ≥ 0,5 mm.
- **Regel des Nutzers (wörtlich):** „Bitte denke dir nichts aus und halte einfach Hardware Entwicklungsrichtlinien ein damit wir das pcb fertigen können.“
  - Maße und Pinbelegungen nur aus Herstellerunterlagen (Datenblatt, Zeichnung, offizielle Firmware, KiCad-Bibliothek).
  - Alles, was nicht belegt ist, wird als **„nicht verifiziert“** gekennzeichnet.
  - Eigene Rechnungen werden mit **[R]** gekennzeichnet.
- **Board-Eckdaten** (70 × 56 mm, Stecker J1A/J1B, J3 EXT) werden nicht ohne Rückfrage geändert. Der Nutzer wollte ausdrücklich die ursprüngliche Größe behalten.
- **Bestellen und bezahlen macht der Nutzer selbst.** Nichts in Warenkörbe legen, keine Konten anlegen.
- **Nutzungslimit:** Wird eine Aufgabe durch ein Limit unterbrochen, soll sie danach automatisch weiterlaufen.

---

## 2. Verlauf in Stationen

### 2.1 Anfang: Rev 1.x und App 1 (bis ca. 03.11.2026)
- **Erste App:** Dateien `music_studio.h`, `drum_machine.c`, `synthesizer.c`, `gpio_handler.c`, `main.c`, `application.fam`. Sie liegt archiviert in `firmware/flipper_music_app/`.
- **Erste Platine:** HTML/SVG-Ansicht (`hardware/flipper_music_pcb.html`, heute die Rev-2.5-Ansicht), KiCad-Dateien in `hardware/music_shield_kicad/` und die Lötanleitung `Loetanleitung.md` (Rev 1.2, 56 × 35 mm, PAM8403 SMD).
- **Stecker:** Nach mehreren Korrekturrunden steht die Steckerlösung fest: zwei gewinkelte einreihige Stiftleisten mit 17,78 mm Lücke zwischen Pin 8 und Pin 9, an der Platinenkante, sodass das Shield flach auf dem Flipper liegt.

### 2.2 Prüfung von Firmware und Klang (04.11.2026)
Bericht: `hardware/sound_emulation/BERICHT_firmware_und_klang.md`
- **App 1 ließ sich nicht kompilieren.** Es fehlten Typen über Dateigrenzen, und mehrere ADC- und View-Aufrufe gab es in der aktuellen Firmware nicht.
- **Kein Ton am Shield:** Alle Klänge gingen an den internen Summer. PC0 hat keine Hardware-PWM, PB3 hat keinen ADC-Kanal.
- **Klang:** `furi_hal_speaker` kann nur ein Rechteck erzeugen. Das reicht für Drums und Synth nicht, deshalb braucht die App eine eigene Klangerzeugung.

### 2.3 Bauteilrecherche THT (04.11.2026)
Bericht: `hardware/bauteile/BAUTEILE_RECHERCHE.md`, BOM-Vorschlag: `bom_tht_vorschlag.csv`
- **Audio:** Hardware-PWM gibt es per HAL nur auf **PA7 (TIM1)** und PA4 (LPTIM2). Audio liegt deshalb auf PA7.
- **Gewählte Bauteile:**
  - Verstärker: **LM386N-1** (DIP-8, Sockel)
  - Potis: **Alps RK09L1140A2U**
  - Taster: **Omron B3F-4050** (12 × 12 mm)
  - Drehknöpfe: Tayda A-5371
  - Lautsprecheranschluss: Schraubklemme Phoenix 1715721

### 2.4 Rev 2.2 und ihr unabhängiges Review
Review: `hardware/pcb_review/PCB_REVIEW.md` (Platine 70 × 50 mm)
- **Ergebnis:** Fertigbar, aber nicht freigabefähig.
- **Kritische Fehler:**
  - Taster-Footprints elektrisch um 90° verdreht, dadurch alle Taster dauerhaft auf GND.
  - PB3 ohne ADC-Kanal.
  - PC0 ohne PWM.
  - PAM8403 wird übersteuert.
- **Für Anfänger ungeeignet:** Es fehlt der Bestückungsdruck, die GND-Fläche liegt zu nah an Pads, und es gibt Vias in SMD-Pads.

### 2.5 Rev 2.3 und App 2.0 (05.11.2026)
Review: `hardware/review_rev23_final/REVIEW.md`
- **Rev 2.3:**
  - Vollständig THT.
  - Audiokette: PA7 → Tiefpass → LM386.
  - Neue Pinbelegung (siehe GPIO-Tabelle in `CLAUDE.md`).
  - R9 1 kΩ begrenzt die Poti-Spannung, weil der ADC des Flipper nur bis 2,5 V misst.
- **App 2.0** (`firmware/flipper_music_app_v2/`) mit eigener Klangerzeugung:
  - Ausgabe als 8-Bit-PWM auf TIM1 mit 250 kHz Träger.
  - Abtastrate 15.625 Hz über RCR = 15.
  - Synth mit 4 Stimmen und PolyBLEP, Drums, resonantes Filter (SVF).
  - Eigene Mathe-Funktionen in `ms_math.h`, weil `sinf`, `expf` usw. für Apps nicht freigegeben sind.
- **Review-Ergebnis Platine:** Die Netzliste stimmt.
- **Review-Ergebnis App, Kritisch:**
  - K1: Die Aufnahme liegt durch 61–65 ms Pufferlatenz einen Schritt zu spät.
  - K2: Das Prüfskript meldete fälschlich „fehlerfrei“.
- **Review-Ergebnis App, Mittel:**
  - Use-after-free beim Beenden.
  - Live-Einspielen reagierte auf `InputTypeShort` statt auf `Press`.
  - `powf` wird je Sample aufgerufen.
  - Der GND-Zone fehlte die gespeicherte Füllung.
  - Am B3F-4050 fehlten die Löcher für die Positionierzapfen.
- **Review-Ergebnis App, Gering:** G1–G9, siehe REVIEW.md.

### 2.6 Varianten CHAOS und THEREMIN (05.11.2026)
Berichte:
- `hardware/chaos_variante/MACHBARKEIT_CHAOS.md`
- `hardware/chaos_variante/BESTUECKUNG_UND_TOUCH.md`
- `hardware/theremin_variante/MACHBARKEIT_THEREMIN.md`

Layout-Vorschläge: `hardware/music_shield_chaos/`, `hardware/music_shield_theremin/`

- **CHAOS mit Touch:** Der Flipper-eigene TSC ist für Touch unbrauchbar. Brauchbar wäre ein AT42QT1070, aber nur als SMD, also ab Werk bestückt.
- **THEREMIN:** zwei Oszillatoren mit Frequenzmessung.
- **Entscheidung des Nutzers:**
  - Die Platinengröße bleibt.
  - Das Hauptshield bekommt nur einen **CHAOS-Taster**. Der Chaos-Modus nutzt ausschließlich Quellen im Flipper: IR-Empfang, Sub-GHz-Empfang auf 433,92 MHz (**niemals senden**), Vibration, LED und Zufall.
  - Es gibt **keine Touch-Fläche**.
  - Das Theremin wird eine **separate Aufsteckplatine**.

### 2.7 Rev 2.4, App 2.1 und Rev 2.5 (05.11.2026)
- **Rev 2.4** (`hardware/music_shield_v2_4/`): 70 × 56 mm, dazu CHAOS-Taster SW4 an PB7 über R10 1 kΩ.
- **App 2.1** (`firmware/flipper_music_app_v2_1/`):
  - Neue Seite CHAOS (`chaos.c`).
  - Alle Review-Befunde eingearbeitet, darunter Ringpuffer 256 Samples mit herausgerechneter Latenz, Freigabe-Reihenfolge, Press statt Short und CCR-Preload.
  - Gegen die echten Firmware-Header kompiliert, offizielle Firmware Commit `9981d9d4` vom 30.10.2026.
  - Alle 191 externen Symbole sind laut `api_symbols.csv` für Apps freigegeben.
  - Chaos-Klangpfad auf dem PC simuliert, Ergebnis in `test_chaos_demo_15625Hz.wav`.
- **Rev 2.5** (`hardware/music_shield_v2_5/`): wie Rev 2.4, dazu **J3 EXT** (1 × 6 gewinkelt, oben mittig) für das Theremin.
  - Belegung: 1 = 3V3, 2 = GND, 3 = PA14 (FRQ), 4 = PA13 (SEL), 5 = PB6 (Reserve), 6 = GND.
- **Theremin-Add-on Rev 1.0** (`hardware/theremin_addon/`, Beschreibung in `THEREMIN_ADDON.md`):
  - 70 × 38 mm, 74HC132 + 74HC4040.
  - Zwei Antennen im Zeitmultiplex über SEL.
  - Steckverbinder J1: Buchse Würth 613006143121.
  - Die Platinen liegen Kante an Kante in einer Ebene.
- **Web** (`hardware/web/`):
  - `klanglabor.html`: Der echte Quelltext von App 2.1 als WebAssembly im Browser, mit Flipper-Tasten, Potis, Tastern und simulierten IR-/Funksignalen. Quellen und Build in `firmware/flipper_music_app_v2_1/emulator/`.
  - `bedienteile.html`: Übersicht der Bedienteile.

### 2.8 Leiterplatten-Anbieter (05./06.11.2026, ergänzt 12. und 22.11.)
Bericht: `hardware/fertigung/LEITERPLATTEN_ANBIETER.md`
- **Verglichen:** AISLER, LeitOn, Beta LAYOUT, WEdirekt, Multi-CB, Eurocircuits, JLCPCB, PCBWay und weitere.
- **Zoll seit 01.07.2026:** 3 € Pauschalzoll je Position, dazu bei JLCPCB 2 € Handling Fee.
- **Wunsch des Nutzers:** Fertigung möglichst in Deutschland, kleinste Menge.

### 2.9 Footprint-Prüfung und Fertigungsdaten (12.11.2026)
- **Footprint-Prüfung** gegen die offizielle KiCad-Bibliothek und die Herstellerzeichnungen (`footprint_check.py`). Korrigiert in Rev 2.5:
  - **Poti RK09L** nach der Alps-Zeichnung: Lage der Anschlüsse, Laschenschlitze mit 11,3 mm Abstand, 7,5 mm hinter der Pinreihe. Die KiCad-Bibliothek weicht hier von Alps ab, Alps gilt.
  - **B3F-4050:** 2 NPTH mit Ø 1,8 mm für die Positionierzapfen, nach Omron „PCB Mounting“.
  - **LED-Bohrung:** von 0,8 auf 0,9 mm.
  - **CHAOS-Taster:** Omron B3F-1052 (1,47 N, 300.000 Schaltspiele) mit Kappe B32-1030 gelb.
- **Danach** neu platziert (Poti-Reihe bei y = 17) und neu geroutet: 173 Segmente, 18 Vias, alle 25 Netze verbunden, keine Verstöße.
- **KiCad ist in der Arbeitsumgebung nicht installiert.** Deshalb entstanden eigene Skripte:
  - `gerber_export.py`: Gerber X2 und Excellon, inklusive GND-Fläche auf B.Cu mit Thermals; Inseln werden entfernt, Vias abgedeckt.
  - `gerber_check.py`: Unabhängige Gegenprüfung. Liest Gerber- und Bohrdateien ein, rastert mit 40 px/mm und vergleicht mit der Netzliste. Geprüft werden Kurzschlüsse, Unterbrechungen, Abstände, Restring, Lötstopp und Druck.
- **Ergebnis:** Beide Platinen bestehen alle Prüfungen (Details in `hardware/fertigung/BESTELLUNG.md`, Abschnitt 5). Zuletzt erneut geprüft am 22.11.2026.
- **Kopie auf den PC:** Alle Projektdateien wurden nach `Documents\music_shield` kopiert, C-Dateien nach `firmware`, der Rest nach `hardware`. `CLAUDE.md` wurde angelegt.

### 2.10 Preise und Bestellpaket (12. und 22.11.2026)
- **Online-Kalkulatoren**, manuelle Eingabe, 5 Stück, bleifreies HASL:
  - **JLCPCB:** Shield und Theremin je **$5.20**, Versand nach DE ab **$6.58**.
  - **PCBWay:** Shield **$5.00**. Theremin-Preis und Versand nach DE fehlen noch.
- **AISLER** laut Preisformel, je 3 Stück: Shield 19,88 € netto, Theremin 17,35 € netto, Versand kostenlos.
- **Hochladen ging nicht:** Das eingebaute Browserfenster kann keine Dateien hochladen.
- **`hardware/fertigung/BESTELLUNG.md`** enthält: hochzuladende Dateien, Bestelloptionen, Preise, Prüfungen vor dem Bezahlen, Prüfergebnis, Korrekturen und offene Punkte.
- **Empfehlung für den ersten Prototyp:** AISLER.

### 2.11 MIDI über J3 im Kabel (21.12.2026, App 2.4)
- **Wunsch:** Flipper per MIDI synchronisieren (Master oder Slave), Noten spielen, Pattern umschalten, in ein bestehendes DIN-MIDI-Setup einbinden.
- **USB-MIDI verworfen:** Der Flipper ist nur USB-Gerät, kein Host. Ein USB-MIDI-Kabel bräuchte einen Host, also eine teure Host-Box. Direkt am USB-A-Host eines Ableton Move ginge es, aber dort steckt schon das USB-MIDI-Kabel des Nutzers.
- **Entscheidung (Nutzer):** keine Zusatzplatine. Die Bauteile sitzen im Kabel: `hardware/midi_kabel/MIDI_KABEL.md`.
  - OUT: PB6 (USART TX, Open-Drain) mit 10 Ω, 3V3 mit 33 Ω (0,5 W). Werte aus MIDI-Spezifikation CA-033 für 3,3 V.
  - IN: H11L1 mit 220 Ω, 1N4148, 1 kΩ Pull-up, 100 nF, an PA14.
- **App 2.4:**
  - Neue Datei `midi.c`.
  - Der Audio-Interrupt sendet die Bytes, wenn der zugehörige Ton hörbar wird.
  - Empfang per Software-UART (Flanken-Interrupt plus DWT-Zyklenzähler), weil PB7 der CHAOS-Taster ist.
  - Folgen der externen Clock: Tempo wird geglättet, die Phase alle 2 Schritte nachgeregelt.
  - SOUND-Seite: *MIDI (J3)*, *MIDI clock* (send/follow), *MIDI channel*.
- **Geprüft:**
  - PC-Test `firmware/pruefungen/hosttest_v2_1/miditest.c`: Master-Clock auf 0,03 ms genau; beim Folgen höchstens 0,35 ms Abweichung.
  - Gerät: MIDI an plus Abspielen ohne Aussetzer.
  - **Offen:** Datenübertragung über Kabel bzw. eine Brücke von J3 Pin 5 nach Pin 3, ein gebautes Kabel, Test am Ableton Move.

### 2.12 Aufnahme, Pads und Speichern (21.12.2026, App 2.5)
- **Frage des Nutzers:** Wo landen Aufnahmen? Bis 2.4 nur im Arbeitsspeicher, beim Beenden weg.
  Jetzt `apps_data/music_studio/session.mss` (458 Byte, Felder nur hinten anhängen, Werte werden beim Laden begrenzt).
- REC auch im SOUND-Menü; MIDI IN nimmt bei REC auf; Live-Drums gehen per MIDI raus.
- **Pad-Modus** (Wunsch: Drums/Synth über die Shield-Taster spielen): SHIFT + REC. Belegung hängt von der Seite ab, die normalen
  Tasterfunktionen liegen dann auf SHIFT. Am Gerät nur über das Menü geprüft, die Taster selbst noch nicht.
- **Geprüft:** PC-Test `miditest.c` Teil 4 (Snare früh in Schritt 5 → Schritt 5, Note spät in Schritt 6 → Schritt 7, sonst nichts
  verändert; Live-Clap Note-On/-Off). Gerät: Sitzung gespeichert (458 Byte) und nach Neustart geladen (130 BPM), freier Heap mit App 51 KB.

### 2.13 Bildschirmschoner überarbeitet (21.12.2026, App 2.6)
- **Rückmeldung des Nutzers:** Szene noch zu einfach, Instrumente liegen falsch herum zum Delfin, Wunsch nach einem laufenden Acid-Smiley.
- Instrumente um 180° gedreht (Pads und Tastenvorderkanten zum Delfin, Rückwand mit LED-Pegel zum Publikum), Smiley mit Lauf-,
  Sprung- und Tanzbildern, Scheinwerfer, Sonnenbrille, Arm hoch vor dem Instrumentenwechsel. Szene in `saver.c` ausgelagert.
- **Geprüft:** PC-Vorschau (`firmware/pruefungen/saver_vorschau/`), Build für alle drei Firmwares ohne Warnungen, `ufbt lint` ohne Befund.
  Gerät (Offiziell 1.5.1): Szene per Bildschirmmitschnitt gesehen, ca. 12 neue Bilder/s, 0 Unterläufe. Erster Entwurf brauchte 45 %
  CPU im Anzeige-Thread, nach Umbau (Striche statt Icons, letztes Bild wiederverwenden) 15,5 %. Bei einem Mitschnitt riss einmal
  die USB-Verbindung ab (ca. 1 min, kein Neustart); Ursache offen, bei den Wiederholungen nicht wieder aufgetreten.
- **Befund:** Das RELEASE-Poti (RV4, PC0) springt am Testaufbau ohne Berührung um ca. 10 von 127 Stufen, die anderen drei sind ruhig.
  Dadurch startet der Schoner verspätet. Verdacht: Lötstelle oder Kontakt an RV4 (dort auch die falschen SHIFT-Meldungen).
- **Offen:** Momentum und Unleashed am Gerät (mit 2.7 erledigt).

### 2.14 Rechenzeit gesenkt (22.12.2026, App 2.7)
- **Wunsch des Nutzers:** mehr CPU frei, ohne Funktion oder Klang zu verlieren; Tests auch auf Momentum und Unleashed.
- Anzeige zeichnet nur noch bei Änderungen, Audio-Engine rechnet in Abschnitten statt je Sample, ADC mittelt 16- statt 64-fach
  (Rauschen am Gerät gleich). CPU frei bei Wiedergabe jetzt 69–74 %, im Stopp 87–89 % (2.6: ca. 16–33 %).
- Delay-Puffer erst bei Bedarf, Speicherprüfung vor Samples und Delay (vorher Absturz möglich).
- Licht und Schoner reagieren auf den Mittelwert der Potis je Sekunde, damit das springende RELEASE-Poti sie nicht aufhält.
- **Geprüft:** Klang bitgleich mit 2.6 (400 Zufallsläufe am PC), alle drei Firmwares am Gerät (Tabelle in `ENTWICKLUNG.md` der App).
- **Befund:** RV4 springt weiterhin ohne Berührung (Mittelwert 70–84, bis 24 Stufen je Sekunde; die anderen höchstens 2). Hardware prüfen.

### 2.15 Schaltplan und Nachbau-Anleitung (22.12.2026)
- Schaltplan zu Rev 2.5 als KiCad-Datei (`hardware/music_shield_v2_5/schematic.py` erzeugt ihn), PDF, Verdrahtungsliste und
  Lochraster-Anleitung in `hardware/diy_build/`. Netzliste stimmt mit der Platine überein (32 Bauteile, 26 Netze, 90 Pins), ERC und DRC ohne Fehler.
- App-Katalog: Manifest und PR-Text auf 2.7, `tools/bundle.py` bestanden. Es gibt noch keinen Pull Request.
- **Offen:** Lochraster-Aufbau nicht ausprobiert; Screenshots `ss0`–`ss6` mit qFlipper neu aufnehmen (Katalogregel); Hardware-Lizenz festlegen.

### 2.16 Falsches SHIFT: Verbindung zwischen SHIFT und RELEASE an R3 (24.12.2026)

- **Messung am Gerät** (`firmware/pruefungen/leitungstest/`, zieht einzelne Leitungen kurz auf Masse und liest die anderen): Zwischen PC3 (SHIFT)
  und PC0 (RELEASE) liegt eine wacklige Verbindung von ca. 3 bis 6 kΩ. Steht RELEASE nahe 0 V, fällt SHIFT von 3,3 V auf ca. 0,8 bis 1,3 V
  und gilt als gedrückt. Bei RELEASE über ca. 1 V trat in dieser Messung kein falsches SHIFT auf.
- **Ausgeschlossen:** Versorgung (die anderen Potis blieben ruhig, Fehler auch ohne 5 V) und Flipper (Shield abgezogen: keine Verbindung,
  166 Messungen). Eine Software-Ursache scheidet aus, weil das Testprogramm die Pins direkt misst.
- **Wahrscheinliche Stelle: R3.** Die RELEASE-Bahn (Oberseite) läuft 2,0 bis 2,6 mm neben dem SHIFT-Pad unter der linken Endkappe von R3 durch.
  Dazwischen liegen nur Lötstopp- und Widerstandslack. Beim Drücken und Hebeln an R3 verschwand der Fehler für ca. 60 s und kam nach dem
  Wiederaufstecken kurz zurück. Endgültig bestätigt ist die Stelle erst, wenn der Fehler nach dem Anheben von R3 wegbleibt.
- **Korrektur:** Die Aussage vom 21.12., das Layout sei als Ursache ausgeschlossen, war falsch. DRC und Gerber-Prüfung kennen nur Kupferabstände,
  keine Bauteilkörper. Auch unter Draht oder Endkappe von R2, R4, R5, R7, R8 und R9 kreuzen fremde Bahnen.
- **Abhilfe:** Widerstände mit ca. 2 mm Abstand einlöten (Anleitung Schritt 1 geändert, dort stand „flat onto the board“).
  Für eine nächste Revision die Bahnen unter den Widerständen auf die Unterseite legen und die Prüfung in `build.py` ergänzen.
- **Nachmessung nach dem Anheben von R3 (24.12.2026, Zellstoff untergelegt, nicht gereinigt):** Der Fehler ist noch da. SHIFT folgt weiter RELEASE
  und nicht der Masse (RELEASE ca. 1,5 V: SHIFT ca. 2,2 V; RELEASE ca. 2,4 V: SHIFT über 2,5 V; RELEASE 0 V: SHIFT ca. 0,8 bis über 2,5 V, driftend).
  Die Verbindung hat jetzt meist ca. 3 bis 11 kΩ, zeitweise mehr. Der Körper von R3 allein ist damit nicht die Ursache. Ein driftender Wert im
  kΩ-Bereich spricht eher für einen leitenden Belag (z. B. Flussmittelreste) als für Metallkontakt; **nicht verifiziert**.
  Engste Stelle beider Netze ist weiterhin die Ecke am linken Ende von R3: SHIFT-Via (58,0/39,0) zur RELEASE-Bahn 0,37 mm Kupferabstand,
  R3-Pad 1 zur Bahn 0,66 mm. Nächste Schritte: Zellstoff entfernen, reinigen, trocknen, erneut messen. Bleibt der Fehler, die RELEASE-Bahn
  beidseitig der Stelle trennen und mit einem isolierten Draht von RV4 Pin 2 zu J1B Pin 16 überbrücken.
- Das Springen des RELEASE-Potis (2.13, 2.14) passt zur selben Ursache: Über die wacklige Verbindung zieht R3 die Poti-Spannung hoch.

### 2.17 LFO, Wertanzeige und Stummschalten (24.12.2026, App 2.8)
- **Wunsch des Nutzers:** Bedienung verbessern: LFO, beim Drehen der Potis kurz den Wert sehen, Drum-Spuren einzeln stummschalten.
- **LFO** als eigene Seite, damit alle vier Potis mit SHIFT darauf liegen. Ein LFO, ein Ziel (Filter, Pitch, Volume); Depth 0 = aus.
- **Wertanzeige** in der Hilfezeile, verdeckt also nichts. Springende Potis (RV4, siehe 2.13) werden erkannt und brauchen einen größeren Weg.
  PC-Rechnung: bei Sprüngen von 10 Stufen nach den ersten Sekunden keine Fehlanzeige mehr; bei 24 Stufen erscheint sie erst ab ca. 34 Stufen Drehung.
- **Mute** über den Spurbuchstaben links von Schritt 1, geht damit auch ohne Shield (kein SHIFT nötig). Gilt nur für den Sequencer.
- **Geprüft:** siehe `ENTWICKLUNG.md` der App (Gerätetest 24.12.2026). **Offen:** LFO anhören, echte Potis drehen, Momentum/Unleashed am Gerät;
  gedruckte Anleitung (`kit_docs/manual_en.html`) steht noch auf App 2.3; Katalogbilder um die LFO-Seite ergänzen, `commit_sha` im Manifest setzen.

### 2.18 Presets, Speicherplätze, leise Schritte (24.12.2026, App 2.9)
- **Wunsch des Nutzers:** Sitzung mit Einstellungen speichern, Presets mit fertigen Grooves (Techno, House, Hip-Hop, Dub ...), dazu recherchieren.
- Seite SETS: 10 Presets (`presets.c`), 8 Plätze, Undo vor jedem Laden. Grooves nach Tutorials, Quellen in `ENTWICKLUNG.md` der App.
- Leise Schritte ergänzt, weil Ghost Notes in fast allen Quellen vorkommen und die App nur an/aus kannte.
- Das Filter liegt auch auf den Drums, deshalb bleibt es in den Presets weit offen; Delay 3/16 nur ab 86 BPM (Puffer).
- **Geprüft:** PC-Tests, am Gerät zusammen mit 3.0. **Offen:** Presets anhören und nach Gehör abstimmen.

### 2.19 303-Bass, Pattern-Halt, schmelzender Smiley (24.12.2026, App 3.0)
- **Wünsche des Nutzers:** Acid-Basslinien auf einer eigenen Seite, kein Umspringen von A+B während der Bearbeitung, der Smiley soll nach einer Weile schmelzen.
- Bass als eigene Stimme mit eigenem 4-Pol-Filter, damit Cutoff und Resonanz die Drums nicht mitziehen. Eigene Spur neben den fünf vorhandenen, weil auf DRUMS kein Platz ist.
- OK schaltet Ton, Akzent und Slide durch, damit alles ohne Shield erreichbar bleibt.
- Halt: 3 s nach der letzten Taste, dann am nächsten Taktende weiter.
- Schmelzszene: eigene Zeichnung per Formel (keine fremde Grafik), Delfin und Pult pausieren solange.
- **Geprüft:** PC-Tests; am Flipper (Offiziell 1.5.1): BASS, SETS (Laden bei laufendem Pattern, Speichern, Überschreibschutz, Undo), Pattern-Halt und Schmelzszene bedient; alle Spuren, Bass, Delay und Drive
  gleichzeitig ohne Unterlauf in zwei 12-s-Messfenstern, Audio ca. 38 % CPU (nachgemessen), rund 7 KB Speicher frei im ungünstigsten Moment mit Delay, ohne Delay 19 KB. Klang nur gemessen, nicht gehört.
- **Offen:** Klang des Basses und der Presets nach Gehör, echtes Drehen der Potis auf BASS, Momentum/Unleashed am Gerät, Bass über MIDI.

### 2.20 Bass-Regler, Drive, ACID und Traumblase (24.12.2026, App 3.1)
- **Rückmeldung des Nutzers nach dem Hören:** Auf BASS wirkt nur der Cutoff, Env mod kaum; Drive der Presets klingt an der Anlage kratzig; im Schlaf soll der Smiley nicht schmelzen, dafür eine Traumblase; Buchstaben A C / I D neben dem Smiley.
- **Ursache Bass (gemessen):** Das Master-Filter lag dahinter und verschluckte die Obertöne. Außerdem war das Bassfilter im Begrenzer (keine Resonanz), und der Decay-Bereich war viel länger als ein Ton (ca. 70 ms).
  Jetzt mischt sich der Bass hinter dem Master-Filter ein. Klangunterschied über den Reglerweg bei fast geschlossenem Master-Filter: Resonance 1,4 → 10 dB, Env mod 1,1 → 8,5 dB, Decay 0,3 → 10,5 dB.
- **Drive** wird sanft eingeblendet; Presets nur noch 0–10 (Bass im Acid-Preset 14 statt 52).
- **Geprüft:** PC-Tests; am Flipper stumm ohne Unterlauf, Audio 39 % CPU (3.0 unter gleichen Bedingungen 38 %), ACID-Szene und Traum per Bildschirmfoto.
- **Offen:** Urteil des Nutzers nach Gehör an der Anlage.

### 2.21 Diskonebel, KEEP GROOVIN, Potiwerte im Schoner (24.12.2026, App 3.2)
- **Wünsche des Nutzers:** Buchstaben auch von oben schmelzen, weicher Übergang durch Diskonebel, am Ende KEEP GROOVIN aus der Masse; Potiwerte im Schoner zeigen, der nur durch Tasten endet.
- Vorher beendeten Shield-Taster den Schoner nicht. SHIFT zählt erst nach 0,15 s, damit die wacklige SHIFT-Leitung des Prototyps (2.16) ihn nicht beim Drehen beendet.
- Nebel: Punkteraster aus drei wandernden Wellen. Teuer ist das Zeichnen der Einzelpunkte (kurz 45–50 % CPU); Audio hat Vorrang und blieb ohne Unterlauf.
- **Speicher wird knapp:** rund 4 KB frei im ungünstigsten Moment mit Delay (3.1: 7 KB). Vor weiteren großen Funktionen Platz schaffen.
- **Korrektur (Build „Offiziell“):** Die erste veröffentlichte Datei enthielt Testcode (simulierte Potis, abgeschaltete Shield-Taster). Ursache: Testfassung und App wurden gleichzeitig gebaut,
  ufbt nutzt für beide denselben Ordner `~/.ufbt/build`. Quellcode, Momentum- und Unleashed-Build waren nicht betroffen. Datei ersetzt; im Schoner 39 s ohne Potianzeige.
  **Regel:** nie zwei Builds mit demselben `UFBT_HOME` gleichzeitig, vor der Auslieferung `ufbt -c` und Neubau.
- **Offen:** echte Potis und Taster im Schoner.

---

## 3. Aktueller Stand (was gilt)

| Teil | Aktuell | Ordner |
|---|---|---|
| Platine | **Rev 2.5**, 70 × 56 mm | `hardware/music_shield_v2_5/` |
| Zubehör | **Theremin-Add-on Rev 1.0**, 70 × 38 mm | `hardware/theremin_addon/` |
| Fertigungsdaten | `music_shield_rev2_5_gerber.zip`, `theremin_addon_rev1_0_gerber.zip` | `hardware/fertigung/` |
| App | **Music Studio 3.2** (DRUMS, SYNTH, BASS, KIT, FX, LFO, SOUND, CHAOS, SETS, MIDI über J3, Pad-Modus, Sitzung speichern) | `firmware/flipper_music_app_v2_1/` |
| MIDI-Kabel | Bauteile im Kabel, steckt auf J3 | `hardware/midi_kabel/` |
| Emulator | Klanglabor (App 2.1 als WebAssembly) | `hardware/web/klanglabor.html` |
| Archiv | Rev 1.x, 2.2, 2.3, 2.4, CHAOS-/THEREMIN-Vorschläge, App 1 und 2.0 | übrige Ordner |

---

## 4. Werkzeuge und Befehle

Benötigte Python-Pakete: `numpy`, `scipy`, `opencv-python`, `matplotlib` (für die Gerber-Schrift).

```bash
# Platine prüfen und KiCad-, HTML-, BOM- und Prüfbericht-Dateien neu schreiben (im Platinenordner)
python3 build.py
# nach Änderungen an der Platzierung neu routen (ca. 3 min), dann übernehmen
python3 route_layout.py
python3 build.py --save <router-ergebnis.json>

# Gerber erzeugen und unabhängig prüfen (in hardware/fertigung)
python3 gerber_export.py ../music_shield_v2_5 gerber_shield_rev2_5 music_shield_v2_5
python3 gerber_check.py  ../music_shield_v2_5 gerber_shield_rev2_5 music_shield_v2_5
python3 gerber_export.py ../theremin_addon gerber_theremin_addon theremin_addon
python3 gerber_check.py  ../theremin_addon gerber_theremin_addon theremin_addon
# danach die 8 Gerber-/Bohrdateien je Platine neu zippen (ohne die PNG-Ansicht)

# Footprints gegen die KiCad-Bibliothek prüfen (braucht einen Klon von github.com/KiCad/kicad-footprints)
python3 footprint_check.py <kicad-footprints-Ordner> ../music_shield_v2_5 ../theremin_addon

# mehrere Routing-Versuche, bestes fehlerfreies Ergebnis behalten, dann übernehmen
python3 hardware/werkzeuge/route_multi.py hardware/music_shield_v2_5 route_best.json
python3 hardware/music_shield_v2_5/build.py --save route_best.json

# Audio-Engine von App 2.1 auf dem PC testen (schreibt chaos_demo.wav, erwartet „underruns 0“)
cd firmware/pruefungen/hosttest_v2_1 && gcc -O2 -I. run.c -lm -o run && ./run

# Firmware
cd firmware/flipper_music_app_v2_1 && ufbt && ufbt launch
```

Nicht im Projektordner liegen, weil sie sich jederzeit neu klonen lassen:
- die offizielle Flipper-Firmware (github.com/flipperdevices/flipperzero-firmware, geprüft gegen Commit `9981d9d4` vom 30.10.2026);
- die KiCad-Footprint-Bibliothek (github.com/KiCad/kicad-footprints).

- **Router:** Gitter-A*. Ovale und runde Pads behandelt er als Rechteck. `gerber_export.py` ergänzt deshalb Verbindungsstücke zur Padmitte.
- **Vorsicht bei der `.kicad_pcb`:** Sie wurde ohne KiCad erzeugt und nie in KiCad geöffnet. Für die Bestellung gelten die Gerber-ZIPs.

---

## 5. Offene Punkte (nach Priorität)

> **Achtung (25.11.2026, 21:52–21:55 Uhr):** Auf dem PC wurde `hardware/music_shield_v2_5` neu gebaut und neu geroutet (jetzt 174 Segmente statt 173, Prüfbericht ohne Verstöße), vermutlich in einer Claude-Code-Sitzung. Die Gerber-ZIPs in `hardware/fertigung` stammen vom 12.11. und passen damit **nicht mehr** sicher zur aktuellen Platine. Vor der Bestellung neu exportieren und prüfen (Befehle in Abschnitt 4), danach neu zippen.

1. **Prototypen bestellen** (Nutzer). Anleitung: `hardware/fertigung/BESTELLUNG.md`. Vor dem Bezahlen die Gerber-Vorschau des Anbieters mit den `*-ansicht_gerber.png` vergleichen.
2. **Zweite Prüfung mit KiCad**, falls installiert:
   - Gerber-ZIPs im Gerber-Viewer öffnen.
   - Optional `kicad-cli` (DRC) auf die `.kicad_pcb` anwenden, vorher Zonen füllen.
   - Skills dafür liegen unter `.claude/skills/` (kicad, kicad-cli).
3. **App 2.1 auf echtem Flipper testen.** Das ist noch nie passiert, es gab weder ARM-Compiler noch Gerät. Zu prüfen:
   - `ufbt build`
   - Pufferunterläufe (`ms_engine_underruns()`)
   - CPU-Last, besonders bei starkem Funkrauschen
   - IR-Empfänger ohne IR-Bibliothek
   - USART-Belegung durch den CHAOS-Taster an PB7
4. **App-Unterstützung für das Theremin** (Seite THEREMIN) fehlt noch. Konzept in `THEREMIN_ADDON.md` Abschnitt 4:
   - SEL auf PA13 alle 10 ms umschalten.
   - FRQ auf PA14 per EXTI und `DWT->CYCCNT` messen.
   - Kalibrierung.
5. **Theremin-Prototyp messen** (`THEREMIN_ADDON.md` Abschnitt 7):
   - f0 der Oszillatoren und Wahl des Teilers
   - Kennlinie über den Abstand
   - EXTI-Jitter
   - Einkopplung der Audio-PWM
   - **Pinbelegung CD74HC4040E im TI-Datenblatt bestätigen**
   - Buchse J1 prüfen
6. **Bauteilmuster nachmessen** (Poti, Taster, Stecker), bevor eine Kleinserie bestellt wird.
7. **Lötanleitung neu schreiben.** `hardware/music_shield_kicad/Loetanleitung.md` gilt noch für Rev 1.2 (PAM8403, 56 × 35 mm), nicht für Rev 2.5. Grundlage: `music_shield_v2_5/bom.csv`.
8. **Kleinigkeiten am Layout:** Die J3-Beschriftung liegt teilweise unter den Poti-Gehäusen.
9. **Anbieter klären:**
   - AISLER: genauer Preis per Upload; ist das HASL bleifrei; kostet jedes Design eine eigene Job Fee.
   - PCBWay: Theremin-Preis und Versand nach DE.
10. **Noch offene Review-Punkte**, falls nicht schon erledigt (G-Punkte aus `review_rev23_final/REVIEW.md` am Gerät prüfen):
    - G6: Spiegelfrequenzen, eventuell ein zweiter RC-Pol.
    - G7: Masseführung im Audioteil.

---

## 6. Wichtige Dokumente

| Datei | Inhalt |
|---|---|
| `CLAUDE.md` | Projektregeln, Eckdaten, GPIO-Tabelle, Audio, Bauteile, Arbeitsweise |
| `hardware/fertigung/BESTELLUNG.md` | Bestellpaket mit Dateien, Optionen, Preisen und Prüfergebnis |
| `hardware/fertigung/LEITERPLATTEN_ANBIETER.md` | Anbietervergleich mit Quellen |
| `hardware/music_shield_v2_5/pruefbericht.txt` | Platzierungs- und Routing-Prüfung Rev 2.5 |
| `hardware/theremin_addon/THEREMIN_ADDON.md` | Theremin: Steckverbindung, Schaltung, Messkonzept, Risiken |
| `hardware/review_rev23_final/REVIEW.md` | Review Rev 2.3 und App 2.0 (Befunde K/M/G) |
| `hardware/pcb_review/PCB_REVIEW.md` | Review Rev 2.2 |
| `hardware/bauteile/BAUTEILE_RECHERCHE.md` | Bauteilauswahl mit Quellen |
| `hardware/sound_emulation/BERICHT_firmware_und_klang.md` | Analyse App 1, Pinfehler, Emulationsoptionen |
| `hardware/chaos_variante/*.md`, `hardware/theremin_variante/*.md` | Machbarkeitsberichte der Varianten |
| `firmware/flipper_music_app_v2_1/README.md` | Bedienung und Technik der App (Deutsch) |
| `firmware/flipper_music_app_v2_1/ENTWICKLUNG.md` | Versionsgeschichte, Quellen und Testprotokolle der App |
