# Music Studio Shield für Flipper Zero

Drum-Machine und Synthesizer als Erweiterungsplatine für den Flipper Zero – ein Einsteiger-Lötbausatz
(nur THT-Bauteile), 40C3 Special Edition.

- **Platine:** Rev 2.5, 70 × 56 mm, LM386-Verstärker, 4 Potis, 4 Taster, Anschluss J3 für Zubehör
- **App:** Music Studio 3.0 – eigene Klangerzeugung (8-Bit-PWM, 15.625 Hz), Seiten DRUMS, SYNTH, BASS (303-Stil), KIT, FX, LFO, SOUND, CHAOS, SETS (Presets und Speicherplätze),
  WAV-Samples, SHIFT-Potiebene, Pattern A/B, Bildschirmschoner mit Delfin und Acid-Smiley, MIDI über J3, Chaos-Modus mit IR- und 433-MHz-Empfang (nur Empfang)

## Selber nachbauen (build your own)

Alles Nötige für den Nachbau auf Lochraster oder Steckbrett liegt in [`hardware/diy_build/`](hardware/diy_build/README.md) (Englisch):
[Schaltplan als PDF](hardware/diy_build/schematic.pdf), [Verdrahtungsliste zum Abhaken](hardware/diy_build/WIRING.md), Teileliste und Prüfschritte.
Wer die Platine selbst bestellen will, findet dort auch den Link zu den Gerber-Daten.

## Wo liegt was

| Ordner | Inhalt |
|---|---|
| `firmware/flipper_music_app_v2_1/` | Quellcode der aktuellen App (Version 3.0), Bedienung in der README dort; `docs/` und `screenshots/` für den Flipper-App-Katalog |
| `firmware/klanglabor_emulator/` | App als WebAssembly für das Klanglabor (noch Stand App 2.1) |
| `firmware/build/` | fertige `.fap`-Dateien für Offiziell 1.5.1, Momentum mntm-012, Unleashed unlshd-097 |
| `firmware/samples/` | selbst erzeugte Beispiel-WAVs für die KIT-Seite |
| `hardware/diy_build/` | Nachbau ohne Kit: Schaltplan, Verdrahtungsliste, Anleitung (Englisch) |
| `hardware/music_shield_v2_5/` | aktuelle Platine (KiCad-Projekt mit Schaltplan und Layout, Skripte, BOM, Prüfbericht) |
| `hardware/fertigung/` | Gerber-/Bohrdaten und Bestellunterlagen |
| `hardware/theremin_addon/` | Theremin-Aufsteckplatine Rev 1.0 |
| `hardware/midi_kabel/` | MIDI-Kabel für J3 (Bauteile im Kabel, keine Platine) |
| `kit_docs/` | englische Bauanleitung (PDF + HTML) und 40C3-Flyer |

Zum Einstieg: `CLAUDE.md` (Eckdaten) und `ENTWICKLUNGSVERLAUF.md` (Verlauf, offene Punkte).

App bauen: im App-Ordner `ufbt` ausführen (siehe README im App-Ordner).

## Lizenz

Die App (`firmware/flipper_music_app_v2_1/`) steht unter der MIT-Lizenz, siehe `LICENSE` dort.
Für Hardware-Dateien und Anleitung ist noch keine Lizenz festgelegt.
