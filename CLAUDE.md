# Flipper Zero Music Studio Shield

Kombinierte Drum-Machine + Synthesizer-Erweiterungsplatine für den Flipper Zero.
Wird als **Einsteiger-Lötbausatz** (inkl. PCB) verkauft – alle Entscheidungen
(Bauteilwahl, Footprints, Anleitung) müssen einsteigertauglich bleiben:
nur THT-Bauteile, Pads ≥ 1,8 mm, Pad-Pad-Abstand ≥ 0,5 mm.

Stand: 25.11.2026 – aktuelle Platine **Rev 2.5**, aktuelle App **3.2** (24.12.2026, Ordner `flipper_music_app_v2_1`, mit MIDI über J3, Pad-Modus, Sitzung speichern, LFO, Mute je Spur, Presets, 8 Speicherplätze und 303-Bass), Fertigungsdaten bestellfertig.

**Zuerst lesen:** `ENTWICKLUNGSVERLAUF.md` (Verlauf, Entscheidungen, offene Punkte nach Priorität)
und `hardware/fertigung/BESTELLUNG.md` (Bestellpaket, Preise, Prüfergebnis).

## Ordnerstruktur
- `README.md` – englische Anleitung zur App für Besucher (QR-Code auf dem Flyer führt hierher; der Bildschirmschoner bleibt dort absichtlich unerklärt),
  Bilder in `docs/screens/` (App 3.2, vom Gerät)
- `kit_docs/` – Bauanleitung, Sticker, 40C3-Flyer (`flyer_40c3.html`, `build_flyer.py` erzeugt A5, A4 2-fach und PNG, dunkel und hell)
- `firmware/` – Flipper-Apps in C (Build mit ufbt)
  - `flipper_music_app_v2_1/` – **aktuell (App 3.2)**: eigene Klangerzeugung (8-Bit-PWM, 15.625 Hz), Pattern A/B,
    Seiten DRUMS/SYNTH/BASS/KIT/FX/LFO/SOUND/CHAOS/SETS, WAV-Samples, SHIFT-Potiebene, MIDI über J3. Dateien: main.c, audio_engine.c, shield.c, chaos.c, midi.c, saver.c (Bildschirmschoner), presets.c (Preset-Grooves), bass.c (Generator für Basslinien),
    README.md (Bedienung, Deutsch), ENTWICKLUNG.md (Versionsgeschichte, Testprotokolle),
    music_studio.h, ms_math.h, application.fam, music_studio_10px.png, saver_sprites.h (Delfin, erzeugt von tools/make_dolphin.py)
  - `klanglabor_emulator/` – App-Quellen als WebAssembly für das Klanglabor (Stand App 2.1, noch nicht auf 2.3 gebracht)
  - `flipper_music_app_v2/`, `flipper_music_app/` – ältere Stände (nur Archiv)
  - `pruefungen/` – C-Prüfprogramme (Compile-/Symbolprüfung), `saver_vorschau/` zeichnet den Bildschirmschoner am PC (GIF)
- `hardware/` – Platinen und Unterlagen
  - `music_shield_v2_5/` – **aktuelle Platine**: generate_layout.py (Platzierung),
    route_layout.py (Router), build.py (Prüfung + KiCad/HTML/BOM), routing.json,
    music_shield_v2_5.kicad_pcb/.kicad_pro, bom.csv, pruefbericht.txt; schematic.py erzeugt den Schaltplan
    (.kicad_sch, MusicShield.kicad_sym) und vergleicht ihn Pin für Pin mit der Platine
  - `diy_build/` – Nachbau ohne Kit (Englisch): README.md, schematic.pdf/.svg und WIRING.md (beide von schematic.py erzeugt)
  - `theremin_addon/` – Theremin-Aufsteckplatine Rev 1.0 (70 × 38 mm)
  - `midi_kabel/` – MIDI-Kabel für J3 (Bauteile im Kabel, keine Platine): MIDI_KABEL.md
  - `fertigung/` – Gerber-/Bohrdaten, gerber_export.py, gerber_check.py, footprint_check.py,
    LEITERPLATTEN_ANBIETER.md, BESTELLUNG.md, Gerber-ZIPs beider Platinen
  - `music_shield_v2_2` … `_v2_4`, `music_shield_kicad/`, `music_shield_chaos/`,
    `music_shield_theremin/` – ältere Stände/Vorschläge (Archiv)
  - `web/` – Klanglabor (App-Emulator) und Bedienteile-Übersicht als HTML
- `.claude/skills/` – Elektronik-Skills (kicad, emc, spice, bom, datasheets,
  jlcpcb, pcbway, lcsc, digikey, mouser, element14, platformio, kicad-cli,
  kicad-file-format)

## Board-Eckdaten (festgelegt, nicht ohne Rückfrage ändern)
- Abmessungen: **70 mm × 56 mm**, 2 Lagen, FR4 1,6 mm (Größe bleibt; die größeren
  Touch-/Theremin-Varianten wurden deshalb verworfen)
- Stecker zum Flipper: abgewinkelte Stiftleisten **J1A 1×8** (Würth 61300811021, Pins 1–8)
  und **J1B 1×10** (Würth 61301011021, Pins 9–18) bündig an der Unterkante;
  **17,78 mm Mitte Pin 8 → Mitte Pin 9**; Shield liegt flach auf dem Flipper
- **J3 EXT** (Rev 2.5): gewinkelte Stiftleiste 1×6 (Würth 61300611021) mittig an der
  Oberkante für Zubehör (Theremin): 1 = 3V3, 2 = GND, 3 = PA14 (FRQ), 4 = PA13 (SEL),
  5 = PB6 (Reserve, MIDI OUT), 6 = GND. Das MIDI-Kabel nutzt Pin 3 (PA14) als MIDI IN und Pin 5 (PB6) als MIDI OUT
- 4 Befestigungslöcher 2,2 mm (M2)

## GPIO-Belegung (Flipper-Header-Pin → Signal)
| Pin | Signal | Funktion |
|---|---|---|
| 1 | 5V | Versorgung LM386 (App schaltet 5 V per OTG ein) |
| 2 | PA7 | Audio-PWM (TIM1, 250 kHz Träger) → Tiefpass → LM386 |
| 3 | PA6 | Poti RV1 FILTER (ADC) |
| 4 | PA4 | Poti RV2 RESONANCE (ADC) |
| 5 | PB3 | Taster SW1 PLAY |
| 6 | PB2 | Taster SW2 REC |
| 7 | PC3 | Taster SW3 SHIFT |
| 8, 11, 18 | GND | Masse |
| 9 | 3V3 | Pull-ups, PWR-LED, Poti-Versorgung über R9 1 kΩ (ADC misst nur bis 2,5 V) |
| 10 | PA14 | J3 EXT FRQ (Zubehör) |
| 12 | PA13 | J3 EXT SEL (Zubehör) |
| 13 | PB6 | J3 EXT Reserve |
| 14 | PB7 | Taster SW4 CHAOS über R10 1 kΩ (App belegt dafür die USART) |
| 15 | PC1 | Poti RV3 ATTACK (ADC) |
| 16 | PC0 | Poti RV4 RELEASE (ADC) |
| 17 | PB14 | LED2 REC |

## Audio
PA7 → C1 1 µF → R6 47 kΩ / R7 2,2 kΩ + C2 10 nF (Tiefpass ~7,9 kHz) → **LM386N-1**
(DIP-8 im Sockel, Verstärkung 20, C5 10 µF Bypass, C3/C4 Entkopplung) → C6 220 µF →
Schraubklemme J2 (Phoenix 1715721) für 8-Ω-Lautsprecher; Zobel R8 10 Ω + C7 47 nF.

## Bedienteile (Auswahl)
- Potis: 4 × Alps RK09L1140A2U, 10 kΩ linear, Metallachse senkrecht zur Platine
  (Footprint nach Alps-Zeichnung: Laschenschlitze 11,3 mm Abstand, 7,5 mm hinter der Pinreihe)
- Drehknöpfe: SR Passives GC6D-12X4.5D (Ø 12 mm, schwarz, weiße Strichmarke, D-Achse 6 mm/4,5 mm, TME; Höhe nicht
  verifiziert, am Prototyp prüfen). Max. Ø ≈ 13 mm, weil die Potis nur 15 mm Abstand haben (GMN-2GY mit 16 mm passt nicht).
  Tayda A-5371 und Davies 1221-J (Mouser) verworfen
- Bezug (Entscheidung 08.12.2026): AISLER (Platinen), DigiKey (Rest), TME (Potis, Knöpfe, CHAOS-Taster, M2-Schrauben)
- Taster: Omron B3F-4050 12 × 12 (mit 2 Löchern 1,8 mm für die Positionierzapfen),
  Kappen B32-1310 schwarz / B32-1380 rot (REC)
- CHAOS: Omron B3F-1050 (6 × 6, Stößel für Kappe, 1,0 N; ersetzt am 07.12.2026 den B3F-1052 wegen Lieferzeit,
  gleiche Bauform) + Kappe B32-1030 gelb

## Varianten / Entscheidungen
- Hauptshield hat einen **CHAOS-Taster**; der Chaos-Modus nutzt nur Flipper-interne
  Quellen (IR-Empfang, Sub-GHz-Empfang 433,92 MHz – nie senden –, Vibration, LED, Zufall).
- **Theremin** ist eine separate Aufsteckplatine (74HC132 + 74HC4040, Zeitmultiplex zweier
  Antennen über SEL), gesteckt in J3 per Buchse (Würth 613006143121). App-Unterstützung fehlt noch.
- Fertigung bevorzugt bei einem **Hersteller in Deutschland**, kleinste Menge (AISLER: 3er-Sets).
- Nächste bekannte Alternative: Flizzer Tracker (lab.flipper.net) – das Shield soll
  ergänzende Funktionen bieten.

## Arbeitsweise
- Layout wird per Skript erzeugt: `python3 build.py` im Platinenordner prüft Platzierung
  und Routing und schreibt KiCad-Datei, HTML-Ansicht, BOM und Prüfbericht.
  Nach Platzierungsänderungen neu routen (route_layout.py).
- Fertigungsdaten: `fertigung/gerber_export.py` erzeugt Gerber X2 + Excellon inkl. GND-Fläche,
  `gerber_check.py` prüft die Dateien unabhängig (Netze, Abstände, Restring, Lötstopp),
  `footprint_check.py` vergleicht Footprints mit der KiCad-Bibliothek.
- KiCad selbst ist in der Arbeitsumgebung nicht verfügbar. Wer KiCad hat: Datei öffnen,
  Fläche füllen (B), DRC laufen lassen – als zweite Prüfung vor der Bestellung.
- Widerstände auf Rev 2.5 mit ca. 2 mm Abstand zur Platine einlöten: Unter R3 (SHIFT) läuft die RELEASE-Bahn, eine Verbindung dort löst falsches SHIFT aus. Anheben allein hat am Prototyp nicht gereicht, Stelle auch reinigen
  (`ENTWICKLUNGSVERLAUF.md` 2.16, Messprogramm `firmware/pruefungen/leitungstest/`).
- Bauteilmaße nur aus Herstellerunterlagen; Unbelegtes als „nicht verifiziert“ kennzeichnen.
- Firmware-Build mit ufbt.
- Bestellen/Bezahlen macht der Nutzer selbst – nie Warenkörbe füllen oder Konten anlegen.
- `hardware/music_shield_kicad/Loetanleitung.md` ist veraltet (Rev 1.2) und muss für Rev 2.5 neu geschrieben werden.
