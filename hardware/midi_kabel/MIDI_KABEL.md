# MIDI-Kabel für J3 EXT (App 2.4)

Stand 21.12.2026. MIDI ohne Zusatzplatine: Die wenigen Bauteile sitzen im Kabel unter Schrumpfschlauch.
Das Kabel steckt auf **J3 EXT** an der Oberkante des Shields Rev 2.5 und endet in zwei DIN-Steckern, genau wie ein
USB-MIDI-Kabel. Theremin und MIDI-Kabel nutzen beide J3, deshalb geht nur eines von beiden gleichzeitig.

**Am Gerät noch nicht getestet:** Die App-Seite ist am PC geprüft (siehe unten). Ein Kabel nach dieser Anleitung wurde noch nicht gebaut.

## Schaltung (nach MIDI-Spezifikation CA-033, 3,3-V-Signalisierung)

### MIDI OUT (Stecker mit der Markierung „OUT“ → in die Buchse **MIDI IN** des anderen Geräts)

| J3 | Bauteil im Kabel | DIN-Stecker |
|---|---|---|
| Pin 5 (PB6) | 10 Ω, 0,25 W | Pin 5 |
| Pin 1 (3V3) | 33 Ω, **0,5 W** | Pin 4 |
| Pin 2 (GND) | – | Pin 2 (Schirm) |

- Werte aus CA-033 (MIDI 1.0 Electrical Specification Update 2014), Tabelle zu Figure 1: bei +3,3 V ist RA = 33 Ω 5 % 0,5 W und RC = 10 Ω 5 % 0,25 W.
  Die 0,5 W braucht RA laut Spezifikation für den Fall, dass Pin 4 im Kabel gegen Masse kurzschließt (bis 0,38 W).
- Die Widerstände sitzen am **Flipper-Ende** des Kabels. Dort begrenzen sie den Strom auch bei einem Kurzschluss im Kabel.
- Die App schaltet PB6 als Open-Drain wie einen Open-Collector-Treiber. Diesen Fall setzt CA-033 für 3,3 V voraus. Ein Kurzschluss von Pin 5 nach Masse schadet dem Flipper dadurch nicht.
- Strom bei 3,3 V und einem typischen Empfänger mit 220 Ω und Optokoppler: ca. 7 mA (CA-033: 7,2 mA mit 6N138).

### MIDI IN (Stecker mit der Markierung „IN“ → in die Buchse **MIDI OUT** des anderen Geräts)

Optokoppler **H11L1** (DIP-6, Schmitt-Trigger). Pinbelegung laut Datenblatt Isocom H11L1 (DD93224):
1 Anode, 2 Kathode, 3 frei, 4 Ausgang VO, 5 GND, 6 VCC. Betriebsspannung 3 … 15 V, LED an → Ausgang LOW.

| von | Bauteil | nach |
|---|---|---|
| DIN Pin 4 | 220 Ω | H11L1 Pin 1 (Anode) |
| DIN Pin 5 | – | H11L1 Pin 2 (Kathode) |
| H11L1 Pin 1 | 1N4148, **Ring (Kathode) zu Pin 1** | H11L1 Pin 2 |
| H11L1 Pin 6 | – | J3 Pin 1 (3V3) |
| H11L1 Pin 5 | – | J3 Pin 6 (GND) |
| H11L1 Pin 4 | – | J3 Pin 3 (PA14) |
| H11L1 Pin 6 | 1 kΩ | H11L1 Pin 4 (Pull-up) |
| H11L1 Pin 6 | 100 nF | H11L1 Pin 5 (Abblockung) |

- **Schirm und Pin 2 des IN-Kabels bleiben offen** (abschneiden, isolieren). CA-033: Pin 2 der MIDI-IN-Seite darf keine Gleichstromverbindung zur Masse haben, sonst entsteht eine Brummschleife.
- Die Diode schützt die LED, falls Pin 4 und 5 vertauscht sind. Dann kommen keine Daten an, kaputt geht nichts.
- Die vier Bauteile passen direkt an die Beinchen des H11L1: Diode zwischen Pin 1 und 2, Kondensator zwischen Pin 5 und 6, 1 kΩ von Pin 6 zu Pin 4. Danach alles mit Schrumpfschlauch überziehen.

## Teile

| Anzahl | Teil | Hinweis |
|---|---|---|
| 1 | MIDI-Kabel 5-pol. DIN Stecker–Stecker, ≥ 1 m | wird in der Mitte durchgeschnitten, jede Hälfte = ein Zweig |
| 1 | Buchsenleiste 1 × 6, Raster 2,54 mm, gerade | passt auf J3 (gewinkelte Stiftleiste Würth 61300611021). Genaue Bestellnummer **nicht verifiziert** |
| 1 | H11L1 (Isocom H11L1 oder onsemi H11L1M), DIP-6 | Pinbelegung oben aus dem Isocom-Datenblatt |
| 1 | 1N4148 | |
| 1 | Widerstand 10 Ω, 0,25 W | |
| 1 | Widerstand 33 Ω, 0,5 W | |
| 1 | Widerstand 220 Ω, 0,25 W | |
| 1 | Widerstand 1 kΩ, 0,25 W | |
| 1 | Keramikkondensator 100 nF | |
| – | Schrumpfschlauch 2 … 12 mm, Litze | |

## Bau

1. Kabel halbieren und auf beiden Hälften ca. 4 cm abisolieren. Mit dem Durchgangsprüfer suchen, welche Ader an Pin 4 und welche an Pin 5 des Steckers geht. Pin 2 ist der mittlere Stift, Pin 4 und 5 liegen direkt daneben. Meist ist der Schirm mit Pin 2 verbunden.
2. Eine Hälfte mit „OUT“ beschriften, die andere mit „IN“ (Klebeband).
3. Den OUT-Zweig nach der ersten Tabelle anschließen, Widerstände an die Buchsenleiste löten und einzeln mit Schrumpfschlauch isolieren.
4. Den IN-Zweig um den H11L1 aufbauen. Beim IN-Kabel den Schirm nicht anschließen.
5. Über die ganze Buchsenleiste mit allen Bauteilen einen großen Schrumpfschlauch ziehen. Pin 1 auf der Leiste markieren (3V3, auf dem Shield beschriftet).
6. Vor dem ersten Einstecken messen: J3 Pin 1 nach Pin 2 kein Kurzschluss, Pin 1 nach Pin 3 ca. 1 kΩ.

## App

SOUND-Seite:
- **MIDI (J3)** auf `on` stellen.
- **MIDI clock** auf `send` stellen: Der Flipper ist Master und sendet Clock, Start/Stop und Noten. Oder auf `follow` stellen: Der Flipper folgt einer fremden Clock, die Kopfzeile zeigt dann `EXT` statt `BPM`.
- **MIDI channel** legt den Synth-Kanal fest, Standard 1. Die Drums liegen immer auf Kanal 10: Kick 36, Snare 38, HiHat 42, Clap 39.

**Gesendet wird:**
- Clock (24 pro Viertel), Start, Stop.
- Drum-Noten und Synth-Noten des Sequencers.
- Live gespielte Synth-Noten.

Die Bytes gehen raus, wenn der zugehörige Ton hörbar wird, also im Gleichlauf mit dem Klang.

**Empfangen wird:**
- Clock, Start, Stop, Continue und Song Position (nur bei `follow`).
- Noten auf dem Synth-Kanal (4 Stimmen) und Drum-Noten auf Kanal 10.
- Program Change 1/2/3 schaltet auf Pattern A, B oder A+B.
- Controller: CC 74 Filter, CC 71 Resonance, CC 73 Attack, CC 72 Release, CC 7 Volume, CC 123 All Notes Off.

Der Empfang läuft als Software-UART über PA14. Grund: Der Empfangspin der seriellen Schnittstelle, PB7, ist der CHAOS-Taster.

## Prüfung

- PC-Test `firmware/pruefungen/hosttest_v2_1/miditest.c`:
  - Als Master bei 120 BPM mit Swing laufen 120,01 BPM. Die Clock weicht höchstens 0,03 ms ab, die erste Clock liegt auf Schritt 0.
  - Beim Folgen einer Clock mit 127 BPM und ±0,13 ms Jitter weichen die Schritte höchstens 0,35 ms ab.
  - Nach einem harten Tempowechsel von 127 auf 96 BPM ist die Abweichung nach 1 s unter 1,6 ms.
  - Der erste Schritt nach Start liegt um die Pufferlatenz zu spät (12,6 ms). Danach regelt die App das aus.
- Gerät (offizielle Firmware 1.5.1): MIDI an und Abspielen laufen ohne Audio-Aussetzer, die App beendet sich sauber. Datenübertragung über das Kabel ist noch **nicht** geprüft. Schnelltest ohne Kabel: eine Drahtbrücke von J3 Pin 5 nach J3 Pin 3 schickt die eigenen Bytes zurück. Das Log (`log debug`) zeigt dann alle 2 s `MIDI rx …, errors …`.

## Bekannte Grenzen

- 3,3-V-MIDI funktioniert laut CA-033 mit allen Empfängern, die die Spezifikation einhalten. Möglicherweise nicht mit Geräten ohne Optokoppler oder mit Geräten, die sich aus Pin 4 versorgen.
- Ein Kurzschluss zwischen Pin 4 und Pin 5 im OUT-Kabel, während PB6 auf LOW zieht, belastet PB6 mit ca. 75 mA. Das ist mehr, als der Pin verträgt. Deshalb sitzen die Widerstände am Flipper-Ende, und das Kabel muss gut isoliert sein.
- Läuft die App nicht, fließt kein Strom. Das andere Gerät sieht dann eine offene Leitung.
