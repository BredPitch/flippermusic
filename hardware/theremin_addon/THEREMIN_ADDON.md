# Theremin-Aufsteckplatine Rev 1.0 (Zubehör für Music Studio Shield Rev 2.5)

Stand 05.11.2026. Alles THT, 2 DIP-ICs, Versorgung 3,3 V vom Shield. Zwei Antennen wie beim echten Theremin
(Tonhöhe rechts als Stab, Lautstärke links als Schleife), gemessen über **einen** Flipper-Eingang im Zeitmultiplex.

Kennzeichnung: **[R]** = eigene Rechnung, **nicht verifiziert** = Annahme/Schätzung ohne Beleg, muss am Muster geprüft werden.

## 1. Steckverbindung Shield ↔ Theremin

| | Shield Rev 2.5 | Theremin-Platine |
|---|---|---|
| Bauteil | **J3 EXT: Stiftleiste 1×06 gewinkelt**, Würth **61300611021** (WR-PHD, Steckstift 6 mm, Lötstift 3 mm, vergoldet; [RS 828-1660](https://uk.rs-online.com/web/p/pcb-headers/8281660)) | **J1: Buchsenleiste 1×06 gewinkelt**, Würth **613006143121** (WR-PHD, 3 A, vergoldet; [RS 205-3170](https://uk.rs-online.com/web/p/pcb-sockets/2053170), Datenblatt: Pl 12,7 mm, L 13,2 mm, Bohrung 1,02 mm) |
| Lage | Oberkante, mittig (Pin 1 bei x = 28,65 mm, Pin 6 bei 41,35 mm), Kunststoff bündig an der Kante, Stifte zeigen 6 mm nach außen | Unterkante, gleiche x-Position, Buchsenfront bündig an der Kante (Pinreihe 10,03 mm hinter der Kante, Maß aus KiCad-Footprint `PinSocket_1x06_P2.54mm_Horizontal`) |
| Ergebnis | beide Platinen liegen **in einer Ebene Kante an Kante**, wie das Shield selbst am Flipper (J1A/J1B sind dieselbe Bauart) | Stift taucht 6 mm in die ca. 8,5 mm tiefe Buchse |

**Warum am Shield eine Stiftleiste und keine Buchse:** Eine gewinkelte Buchse ist ca. 8,5 mm tief, die Pinreihe liegt
1,5 mm dahinter (KiCad-Footprint, passend zu den Würth-Maßen 8,5 / 10 mm). Sie würde bis y ≈ 10 mm in die Platine
ragen; dort sitzen ab y = 5,7 mm die Potis. Ohne Bauteile zu verschieben passt nur die flache gewinkelte Stiftleiste
(Pads 1,27 mm vom Rand, Gehäuse bis 4,04 mm). Eine über den Rand hinausragende Buchse wäre mechanisch nur an den
Lötstiften gehalten – nicht anfängertauglich. Eine stehende Buchse würde die Theremin-Platine ca. 11 mm über das Shield
heben (Kollision mit den Poti-Knöpfen möglich, zusätzliche Stützen nötig).

**Pinbelegung J3 (Shield) = J1 (Theremin):**

| Pin | Netz | Flipper | Funktion |
|---|---|---|---|
| 1 | +3V3 | Header-Pin 9 | Versorgung (Theremin: über R1 47 Ω) |
| 2 | GND | | |
| 3 | FRQ | Header-Pin 10, PA14 | Teilerausgang → Flipper-Eingang (EXTI-Leitung 14, einziger freier Pin mit nutzbarem Interrupt) |
| 4 | SEL | Header-Pin 12, PA13 | Flipper-Ausgang: HIGH = Tonhöhen-Oszillator, LOW = Lautstärke-Oszillator |
| 5 | (PB6) | Header-Pin 13 | Reserve, auf der Theremin-Platine nicht angeschlossen |
| 6 | GND | | |

**Mechanik / Fehlstecken:**
- Höhe: Kontaktmitte bei beiden Bauteilen ca. 1,27 mm über der Platine (KiCad-3D-Modelle; die Würth-Zeichnungen
  konnten nicht vollständig gelesen werden → **nicht verifiziert**, am Muster messen). Beide Platinen auf gleich hohen
  Abstandsbolzen (Shield: Würth 970100244, M2 × 10 mm; Theremin: 2 Bohrungen 2,2 mm an der Außenkante für dieselben Bolzen).
  Dann liegen beide auf dem Tisch eben.
- Versatz um einen Pin: beide Platinen sind 70 mm breit, die Kanten müssen bündig sein (Bestückungsdruck „KANTE BUENDIG MIT SHIELD“ an der Steckkante, Pin-Namen 3V3/GND/FRQ/SEL auf beiden Platinen).
  Ein Versatz um 2,54 mm ist sichtbar, ein Stift bliebe außen frei.
- Verdreht (Theremin kopfüber): Kontakte lägen dann auf Höhe der Bauteile statt 1,27 mm → lässt sich nicht stecken.
  Ein mechanischer Verpolschutz (Kodierung) fehlt aber; das ist bei Stiftleisten nicht möglich.
- **Risiko freie Stifte:** Ohne aufgestecktes Zubehör stehen die 6 Stifte von J3 frei (3V3 neben GND). Ein Metallteil
  kann 3V3 kurzschließen. Ob der 3V3-Ausgang des Flipper kurzschlussfest ist, ist **nicht verifiziert**. Gegenmittel:
  eine einzelne Buchsenleiste 613006143121 als Schutzkappe beilegen (Vorschlag, nicht verifiziert ob gewünscht).

## 2. Schaltung (2 DIP-ICs)

```
SEL (PA13) --[R2 1k]--+-- U1 Pin 9 (3A)  Freigabe Tonhoehe
                       +-- U1 Pin 1,2 (Gatter 1 = Inverter) --> SEL_N --> U1 Pin 12 (4A) Freigabe Lautstaerke
                       +--[R3 100k]-- GND   (App aus: SEL LOW -> Lautstaerke-Oszillator laeuft)

Tonhoehe:   J3 (Klemme, Stab) --[R4 1k]-- NODE_P --> U1 Pin 10 (3B);  U1 Pin 8 (3Y) = OSC_P --[R5 150k]--> NODE_P
            C5 (NP0, nicht bestuecken) NODE_P -> GND
Lautstaerke: J2 (Klemme, Schleife) --[R6 1k]-- NODE_V --> U1 Pin 13 (4B); U1 Pin 11 (4Y) = OSC_V --[R7 220k]--> NODE_V
            C4 (NP0, nicht bestuecken) NODE_V -> GND
Zusammenfuehrung: U1 Gatter 2: Pin 4 (2A) = OSC_P, Pin 5 (2B) = OSC_V -> Pin 6 (2Y) = CLK
            (gesperrter Oszillator steht auf HIGH, das NAND gibt den laufenden invertiert weiter)
Teiler:     U2 74HC4040 Pin 10 (CP) = CLK, Pin 11 (MR) = GND
            JP1: Q5 (Pin 2, :64) / Q6 (Pin 4, :128) / Q7 (Pin 13, :256) --Bruecke--> DIV --[R8 1k]--> FRQ (PA14)
Versorgung: +3V3 --[R1 47R]-- VDD;  C3 10 uF;  C1 100 nF an U2 Pin 16;  C2 100 nF an U1 Pin 14 (VCC);  GND U1 Pin 7, U2 Pin 8
```

- **Bauteilwahl:** 74HC132 (4 NAND-Gatter mit Schmitt-Trigger) erledigt beide Oszillatoren mit Freigabe, den Inverter
  für SEL und die Zusammenführung in **einem** IC. Zusammen mit einem 74HC4040 sind es **2 DIP-ICs**. Die Variante
  74HC14 + Gatter bräuchte für Freigabe/Umschaltung mindestens ein drittes IC (74HC00 o. ä.); mit zwei Teilern wie im
  ersten Machbarkeitsbericht wären es 3 ICs und zwei Eingänge am Flipper, die hier nicht frei sind.
- **Pinbelegungen:** 74HC132 aus TI-Datenblatt SCLS034H (1A=1 1B=2 1Y=3 2A=4 2B=5 2Y=6 GND=7 3Y=8 3A=9 3B=10 4Y=11
  4A=12 4B=13 VCC=14; [Kopie](https://pdf.elecfans.com/BURR-BROWN/SN74HC132N.html)), gleich mit KiCad `74xx.lib`
  (74LS132). 4040 aus Philips-Datenblatt 74HC4040 ([pira.cz](https://pira.cz/pdf/74HC4040.pdf)) und KiCad `4xxx.lib`:
  Q0=9 Q1=7 Q2=6 Q3=5 Q4=3 Q5=2 Q6=4 Q7=13 Q8=12 Q9=14 Q10=15 Q11=1 CP=10 MR=11 GND=8 VCC=16. Die Pinzeichnung des
  TI CD74HC4040E war im Abruf nicht lesbar → **vor der Bestellung im TI-Datenblatt SCHS203E prüfen** (gleiche Industrie-Pinbelegung erwartet).
  Der 4040 zählt auf der fallenden Flanke (TI SCHS203E, Philips).
- **Schutz:** R4/R6 1 kΩ zwischen Antenne und IC-Eingang (Berührung/ESD, Standardpraxis, Wirkung nicht verifiziert),
  R2/R8 1 kΩ in den Leitungen zum Flipper (Fehlkonfiguration, SWD-Pins).
- **Layout:** Unter Antennen-Klemmen, R4–R7 liegt **keine GND-Fläche** (zwei Sperrflächen, auch im KiCad-Export als
  Keepout), damit die Grundkapazität klein bleibt. Tonhöhe rechts, Lautstärke links, ICs in der Mitte.

## 3. Erwartete Frequenzen [R]

Schmitt-RC-Oszillator T ≈ 0,94·R·C mit den 74HC14-Schwellen (interpoliert auf 3,3 V, Machbarkeitsbericht 4.2). Die
Schwellen des 74HC132 liegen in derselben Größenordnung, die Werte aus dem Datenblatt-Abruf waren aber nicht eindeutig
→ **nicht verifiziert**, f0 am Muster messen. C = Antenne + ca. 3 pF Eingang + Streukapazität.

| | C 10 pF | 15 pF | 20 pF | 30 pF | nach Q5 :64 (20 pF) | Q6 :128 | Q7 :256 |
|---|---|---|---|---|---|---|---|
| Tonhöhe R5 150 kΩ | 708 kHz | 472 kHz | 354 kHz | 236 kHz | 5,5 kHz | 2,8 kHz | 1,4 kHz |
| Lautstärke R7 220 kΩ | 483 kHz | 322 kHz | 241 kHz | 161 kHz | 3,8 kHz | 1,9 kHz | 0,9 kHz |

Der 4040 schafft laut TI SCHS203E typ. 30 MHz bei 4,5 V; bei 3,3 V weniger, aber weit über 1 MHz (Philips: 6 MHz bei 2 V)
→ ausreichend. Stromaufnahme der beiden HC-ICs bei < 1 MHz: unter 1 mA [R, grob].
Steckbrücke JP1 (Standard Q6 :128) erlaubt am Prototyp die Wahl: kleinerer Teiler = mehr Flanken pro Messfenster
(feiner), aber mehr Interrupts im Flipper.

## 4. Multiplex und Messung in der App (Konzept, keine App-Änderung in diesem Schritt)

1. **SEL umschalten alle 10 ms** (PA13 Push-Pull-Ausgang, `gpio_swdio`). Am genauesten im Audio-Interrupt der App
   (15 625 Hz → alle 156 Samples = 9,98 ms).
2. **FRQ auf PA14** (`gpio_swclk`) als `GpioModeInterruptRise`, `furi_hal_gpio_add_int_callback`. Der Callback schreibt
   `DWT->CYCCNT` (64 MHz) in einen Ringpuffer. EXTI-Leitung 14 ist frei (PB14 ist in der App ein Ausgang),
   Belege im Machbarkeitsbericht 2.3.
3. **Auswertung je Fenster:** die ersten 2 Teiler-Flanken nach dem Umschalten verwerfen (der Zähler läuft durch, die
   erste Periode enthält Takte beider Oszillatoren, der neu gestartete Oszillator braucht eine halbe Periode zum
   Anschwingen). Dann Reziprokzählung: f = (N−1)·Teiler / (t_letzte − t_erste), besser lineare Regression über alle
   Zeitstempel.
4. **Ergebnis:** je Antenne alle 20 ms ein Messwert über ca. 8 ms. Netzbrumm: Die Fenster derselben Antenne
   wiederholen sich alle 20 ms = Periode von 50 Hz → Brumm erscheint als fester Versatz statt als Vibrato und wird von
   der Kalibrierung geschluckt [R]; für 60-Hz-Netze gilt das nicht.
5. **Auflösung [R]:** EXTI-Jitter geschätzt 1–3 µs (nicht verifiziert) auf 8 ms → 1·10⁻⁴…4·10⁻⁴ je Messung ohne
   Mittelung. Das ist gröber als die TIM2-Capture-Lösung des Machbarkeitsberichts (PB3 ist hier aber PLAY und nicht
   frei). Nah an der Antenne (Änderung 10⁻³…10⁻²) reicht es, der ferne Spielbereich wird grob. Abhilfe: Teiler Q5,
   Regression, Glättung.
6. **Latenz [R]:** bis 20 ms Messzyklus + 12–16 ms Audiopuffer ≈ 30–35 ms (Machbarkeitsbericht mit TIM2: 25–29 ms).
7. Kalibrierung wie im Machbarkeitsbericht (Hände weg 2 s, Auto-Nullpunkt). Beim Beenden PA13/PA14 wieder analog
   bzw. SWD (`furi_hal_debug_enable`, falls Debug an).

## 5. Antennen (Normteile)

| Antenne | Ausführung | Befestigung |
|---|---|---|
| Tonhöhe (rechts, J3) | starre Aderleitung **H07V-U 1,5 mm²** (PVC-isoliert), ca. 30 cm, Ende 7 mm abisoliert; senkrecht nach oben gebogen | Schraubklemme Phoenix 1715721 (MKDS 1,5/2-5,08, wie J2 am Shield), beide Pole am selben Netz |
| Lautstärke (links, J2) | gleiche Leitung, ca. 40 cm, zur waagerechten Schleife (ca. 10 cm Durchmesser) gebogen, beide Enden in die Klemme | wie oben |

Längen und Schleifengröße sind Startwerte (**nicht verifiziert**) und werden am Prototyp abgestimmt. Die Isolierung
schützt vor direkter Berührung. Händler/Artikelnummer der Leitung nicht festgelegt (Normbezeichnung H07V-U).

## 6. Stückliste Theremin-Platine (alles THT)

| Ref | Anz. | Bauteil | Hersteller-Nr. | Quelle |
|---|---|---|---|---|
| U1 | 1 | 4× NAND Schmitt-Trigger, PDIP-14 | TI SN74HC132N | [RS 0443025](https://uk.rs-online.com/web/p/logic-gates/0443025P) |
| U2 | 1 | 12-Bit-Binärzähler, PDIP-16 | TI CD74HC4040E | [DigiKey 1507114](https://punchouttest.digikey.at/en/products/detail/texas-instruments/CD74HC4040E/1507114); LCSC C2879060 laut Machbarkeitsbericht nur 35 Stück |
| – | 1+1 | IC-Sockel DIP-16 / DIP-14, 7,62 mm | CNC Tech 243-16-1-03 / 243-14-1-03 | [DigiKey 3441570](https://www.digikey.com/en/products/detail/cnc-tech/243-16-1-03/3441570); DIP-14-Typ derselben Serie nicht einzeln geprüft |
| J1 | 1 | Buchsenleiste 1×06 gewinkelt | Würth 613006143121 | [RS 205-3170](https://uk.rs-online.com/web/p/pcb-sockets/2053170) |
| J2, J3 | 2 | Schraubklemme 2-pol. RM 5,08 | Phoenix Contact 1715721 | wie Shield (Bürklin 63P4164) |
| JP1 | 1 | Stiftleiste 2×03 gerade | Würth 61300621121 | [RS 828-1522](https://ie.rs-online.com/web/p/pcb-headers/8281522) |
| – | 1 | Steckbrücke 2,54 mm mit Griff | Würth 609002115121 | [DigiKey 9920882](https://www.digikey.co.za/en/products/detail/würth-elektronik/609002115121/9920882) |
| R1 | 1 | 47 Ω 0,25 W 1 % | Yageo MFR-25FBF52-47R | Serie wie Shield |
| R2, R4, R6, R8 | 4 | 1 kΩ | Yageo MFR-25FBF52-1K | wie Shield |
| R3 | 1 | 100 kΩ | Yageo MFR-25FBF52-100K | – |
| R5 | 1 | 150 kΩ | Yageo MFR-25FBF52-150K | – |
| R7 | 1 | 220 kΩ | Yageo MFR-25FBF52-220K | – |
| C1, C2 | 2 | 100 nF X7R RM 2,5 | Vishay K104K15X7RF53L2 | wie Shield (Farnell 1141775) |
| C3 | 1 | 10 µF 50 V Elko D5 RM 2,0 | Panasonic EEU-FR1H100 | wie Shield (Bürklin 38D2828) |
| C4, C5 | (2) | NP0, **nicht bestücken** (Footprint zum Absenken von f0) | – | – |
| MH1, MH2 | 2 | Abstandsbolzen M2 × 10 mm | Würth 970100244 | wie Shield |
| ANT | 0,7 m | Aderleitung H07V-U 1,5 mm² | Normbezeichnung | – |

Lagerbestände und Preise wurden in diesem Schritt nicht neu abgefragt.

**Shield Rev 2.5 zusätzlich:** J3 Würth 61300611021 (1×06 gewinkelt), sonst wie Rev 2.4.

## 7. Risiken und offene Prototyp-Messungen

| Punkt | Status |
|---|---|
| f0 beider Oszillatoren mit echter Antenne, Teilerwahl Q5/Q6/Q7 | messen |
| Kennlinie Δf/f über Abstand 2–40 cm (Hand am Flipper / Tisch mit Akku / USB am PC) | messen |
| EXTI-Jitter auf PA14 (Standardabweichung über 10 s bei fester Hand) | messen, entscheidet über den fernen Spielbereich |
| Einkopplung 250-kHz-Audio-PWM vom Shield (Mitziehen bei f0 ≈ n·125 kHz) | messen: Audio stumm vs. laut; ggf. R5/R7 tauschen |
| Anschwingen nach Umschalten (wie viele Flanken verwerfen) | messen |
| Höhe der Steckkontakte Stift/Buchse, Ebenheit beider Platinen auf 10-mm-Bolzen | am Muster prüfen |
| Kurzschlussfestigkeit 3V3 bei freien J3-Stiften | nicht verifiziert |
| EMV: Oszillatoren 0,2–0,7 MHz strahlen über die Antennen ab | Vorprüfung vor Verkauf |
| Pinbelegung TI CD74HC4040E | im TI-Datenblatt bestätigen |
