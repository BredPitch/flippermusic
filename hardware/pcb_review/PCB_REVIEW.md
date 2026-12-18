# Unabhängiges Hardware-Review – Music Studio Shield Rev 2.2

Geprüft wurde `music_shield_v2_2/music_shield_v2_2.kicad_pcb`. Gearbeitet habe ich auf einer Kopie, `pcb_review/input_copy.kicad_pcb`.
Gegenstand: 70,0 × 50,0 mm, 2 Lagen. Die Datei enthält 90 Pads (davon 4 NPTH), 115 Segmente (12 davon auf B.Cu), 22 Vias und eine GND-Zone auf B.Cu.
Koordinaten sind in mm angegeben, KiCad-Ursprung oben links, y wächst nach unten.

**Methodik (unabhängig von `route_layout.py`, aus dem Design-Ordner wird nichts importiert):**

* **Eigener Parser:** `rv_model.py` ist ein eigener s-expression-Tokenizer. Er liest Pads, Segmente, Vias, die Zone, die Kontur, Courtyards und Silk.
* **Verfahren A (Rasterverfahren):** `rv_review.py` rastert das Kupfer je Lage mit **0,01 mm** und bestimmt die Abstände mit einer euklidischen Distanztransformation (`scipy.ndimage`), getrennt je Netz.
  * Konnektivität: Komponenten-Labeling je Lage, Lagenwechsel über Vias und THT-Pads (Union-Find).
  * Zonenfüllung im eigenen Modell: Zonenpolygon (0,4 mm Rand) minus 0,3 mm um fremdes B.Cu-Kupfer, minus Bohrungen (+0,3 mm). Dazu Thermal-Spalt 0,3 mm und Speichen 0,4 mm. Mindestdicke 0,25 mm per morphologischer Öffnung. Inseln ohne GND-Anschluss werden entfernt.
* **Verfahren B (analytisch):** Kern-Geometrie (Punkt, Strecke oder Polygon) plus Radius, paarweise. Damit habe ich alle Minima aus Verfahren A verfeinert. Beide Verfahren stimmen auf ≤ 0,02 mm überein, z. B. Minimum F.Cu 0,300 mm in beiden.
* `rv_extra.py` berechnet die Leiterweg-Längen (Dijkstra über das Bahn-Netz, inklusive T-Abzweigen), Ströme nach IPC-2221 und eine Silkscreen-Schätzung.
* `rv_plots.py` erzeugt die Prüfbilder.
* Die Rohdaten liegen in `rv_results.json` und `rv_extra.json`.

---

## 1. Fazit

**Leiterplatte fertigbar: bedingt ja.**
* Die geometrischen Fertigungsregeln von JLCPCB (2 Lagen, Standard) sind bis auf zwei Grenzfälle eingehalten.
* Es gibt keine Kurzschlüsse, keine offenen Netze, keine Stummel, keine spitzen Winkel und keine doppelten Segmente.
* **Voraussetzung:** Die GND-Zone wird vor dem Gerber-Export in KiCad gefüllt (K4).

**Als Produkt bzw. Bausatz freigabefähig: nein.** Vier Fehler kann kein geometrischer DRC finden. Mindestens zwei davon machen Kernfunktionen unbrauchbar:

1. **K1:** Die Taster-Footprints sind elektrisch um 90° verdreht belegt. PB2, PC3 und PC1 liegen dadurch über die interne Kontaktfeder des Tasters **dauerhaft auf GND**. Alle drei Taster sind wirkungslos.
2. **K2:** RV4 hängt an **PB3, und PB3 hat keinen ADC-Kanal**. Der Release-Regler funktioniert damit nicht.
3. **K3:** Das Audiosignal kommt von **PC0, und PC0 hat in der Flipper-HAL keine Hardware-PWM**. Hardware-PWM gibt es dort nur auf PA7 (TIM1) und PA4 (LPTIM2).
4. **K5:** Das 3,3-Vss-PWM-Signal geht ohne Teiler und ohne Tiefpass auf INL. Der PAM8403 hat bis zu 24 dB Verstärkung, das Signal wird also massiv übersteuert. Das Datenblatt warnt vor Clipping bei hoher Lautstärke.

Hinzu kommen Punkte, die für ein **Anfänger-Kit** wichtig sind:
* kein Bestückungsdruck mit Polaritäts- und Pin-1-Markierung,
* GND-Fläche mit nur 0,30 mm Abstand an 32 THT-Signalpads auf der Lötseite,
* Vias in SMD-Pads,
* Leiterbahnen zwischen 0805-Pads,
* zu kleiner VREF-Kondensator,
* weit entfernte Entkopplung.

Die bisherige Prüfung (`pruefbericht.txt`) meldet „Keine Verstöße“. Ihre geometrischen Aussagen kann ich im Wesentlichen bestätigen. Die Schaltungs- und Bauteilfehler K1, K2, K3 und K5 deckt sie aber nicht ab.

---

## 2. Fehlerliste nach Schwere

### Kritisch

| # | Befund | Ort (mm) | Beleg / Quelle | Abhilfe |
|---|---|---|---|---|
| **K1** | **Taster SW1–SW3 falsch belegt.** Im Footprint tragen die Pads mit 4,5 mm Abstand (gleiches x, z. B. SW1 (6,75/22,75) und (6,75/27,25)) dasselbe Netz PB2. Die Pads mit 6,5 mm Abstand (gleiches y) sind PB2 bzw. GND. Bei 6×6-Tastern sind aber die **Pins mit 6,5 mm Abstand intern fest verbunden**. Im KiCad-Footprint `SW_PUSH_6mm` haben die Pads (0/0) und (6,5/0) beide die Nummer 1, die Pads (0/4,5) und (6,5/4,5) beide die Nummer 2. Folge: PB2–GND, PC3–GND und PC1–GND sind dauerhaft kurzgeschlossen (über 10 kΩ Pull-up, daher kein Schaden). Jeder Taster liest permanent „gedrückt“. | SW1 (10/25), SW2 (22/25), SW3 (34/25) | KiCad-Footprint [12]; Adafruit [13]: „rows across from each other … connected“. Vor der Freigabe mit dem Datenblatt des gewählten Tasters oder per Durchgangsprüfung bestätigen. | Netze umbelegen: Signal auf Pad (−3,25/−2,25) und (+3,25/−2,25), GND auf (−3,25/+2,25) und (+3,25/+2,25). Alternativ Footprint `SW_PUSH_6mm` aus der KiCad-Bibliothek verwenden. |
| **K2** | **RV4 („Release“) an PB3, und PB3 hat keinen ADC.** Die Belegung entspricht dem Pinout (J1A.5 = PB3). PB3 ist laut Flipper-Firmware aber `FuriHalAdcChannelNone`. ADC-fähig sind PA7 (Kanal 12), PA6 (11), PA4 (9), PC3 (4), PC1 (2) und PC0 (1). | RV4 (57/10,5), Netz PB3 | Firmware `furi_hal_resources.c` [6] | Potis nur an ADC-Pins legen, Vorschlag in Abschnitt 6.1 |
| **K3** | **Audio-PWM an PC0.** In der Flipper-HAL gibt es PWM-Ausgänge nur auf **PA7 (TIM1)** und **PA4 (LPTIM2)**. PC0 hat in den Tabellen keinen Timer-Ausgang. Audio wäre nur per Software- bzw. DMA-Bitbanging möglich, mit Jitter und hoher CPU-Last. | C4 (60,5/35), Netz PC0 → J1B.16 | `furi_hal_pwm.h` [7], Timer-AF-Tabelle [8], [15] | Audio auf PA7 (oder PA4) legen, PC0 als Poti-ADC verwenden |
| **K4** | **GND-Zone in der Datei ungefüllt.** Die Datei enthält `fill yes`, aber **0 `filled_polygon`**. Sämtliche GND-Verbindungen hängen an dieser Fläche: 23 GND-Pads, 7 GND-Vias. Es gibt keine einzige GND-Bahn zwischen zwei Bauteilen. Wird ohne Neufüllung exportiert, z. B. mit `kicad-cli`, ist GND auf der Platine komplett offen. Mit gefüllter Zone (mein Modell) sind alle 23 GND-Pads verbunden, die Zone ist zusammenhängend (3088 mm²). | ganze B.Cu | `input_copy.kicad_pcb` Z. 398; KiCad-Forum [14]: CLI-Export füllt nicht neu und warnt nicht | In KiCad Zonen füllen (Taste **B**), speichern, DRC mit „Zonen neu füllen“, erst dann Gerber erzeugen. Im Gerber-Viewer prüfen, ob die B.Cu-Fläche vorhanden ist. |
| **K5** | **Eingangspegel.** PC0 wird über C4 (470 nF) direkt auf INL (Pin 7) geführt, mit 3,3 Vss Rechteck und ohne Teiler oder Tiefpass. Der PAM8403 verstärkt bis 24 dB (≈ 15,8-fach), daraus würden ≈ 52 Vss. Das ist weit über dem BTL-Hub bei 5 V, also hartes Clipping. Das Datenblatt nennt Clipping bei hoher Lautstärke als Schadensrisiko. Außerdem gelangt der PWM-Träger ungefiltert in den Class-D-Verstärker. | C4 (60,5/35) → U1.7 (49,3/29,2) | Diodes-Datenblatt [2]: Gain max. 24 dB, Clipping-Warnung | Teiler mit RC-Tiefpass vor C4, siehe Abschnitt 6.1 |

### Mittel

| # | Befund | Ort (mm) | Ist-Wert | Quelle / Bewertung |
|---|---|---|---|---|
| M1 | VREF-Kondensator C3 hat **100 nF**. Das Datenblatt empfiehlt 0,47–1,0 µF und nennt ihn „den kritischsten Kondensator“ (Pop-Geräusche, THD, Rauschen). | C3 (56/35) | 100 nF | Diodes [2] |
| M2 | **Entkopplung zu weit entfernt.** An den PVDD-Pins 4 und 13 sitzt kein Kondensator. C1 und C2 (1 µF) sind 7,2–10,5 mm Luftlinie bzw. 9,3–17,8 mm Leiterweg entfernt. Der Bulk-Elko C6 liegt 27–32 mm Leiterweg weg. Es fehlt der empfohlene Keramikkondensator ≥ 20 µF. | U1 (52/26), C1/C2 (47 bzw. 51,5/35) | C1→U1.6 9,3 mm, C2→U1.13 17,8 mm, C6→U1.4 32,5 mm | Datenblatt: 1 µF „as close as possible“ an VDD plus ≥ 20 µF nahe am Verstärker [2]. Zielwert ≤ 2 mm ist ein Erfahrungswert. |
| M3 | **Lötseite (B.Cu): GND-Fläche nur 0,30 mm** vom Pad entfernt, an **32 THT-Pads** fremder Netze. Betroffen sind alle Header-Signalpins, die Poti-Pins 1 und 2, Taster, LED-Anoden, C6+ und J2. Für Anfänger besteht Brückengefahr: Lötstopp-Steg nur ≈ 0,25 mm. | siehe Bild 02 | 0,30 mm | JLCPCB „PTH-to-track ≥ 0,33 mm“ [1] ist **formal unterschritten**, falls JLCPCB die Regel auch auf Flächen anwendet (auf der Seite nicht getrennt angegeben). Für ein Kit empfehle ich ≥ 0,5 mm (Erfahrungswert). |
| M4 | THT-Pad zu Bahn unter 0,33 mm auf F.Cu: LED1.A–PA7 **0,305 mm**. J1B.14 zu Via PB14 **0,321 mm**. LED1.K zu +5V genau 0,33 mm. | (10,17/40,92); (53,72/47,94); (5,84/40,92) | 0,305 / 0,321 / 0,330 | JLCPCB PTH-to-track 0,33 mm; Pad mit Bohrung zu Pad mit Bohrung 0,5 mm [1]. Ob der Via als „Pad mit Bohrung“ zählt, ist nicht eindeutig. |
| M5 | **Kein Bestückungsdruck außer den Referenz-Texten.** Es gibt keine Bauteilkonturen, keinen Pin-1-Punkt an U1 (alle 16 Pads sind gleich rechteckig!), keine Kathodenmarke an den LEDs (K-Pad ist rund), kein „+“ am Elko C6 (Pad 1 ist rund), kein +/− an J2, keine Werte und keine Header-Pinbeschriftung. Für ein Anfänger-Kit ist das ein hohes Risiko für Verpolung und verdrehten Einbau. Ein verdrehter U1 bekommt 5 V an den Ausgangspins. | alle Bauteile | 0 Silk-Elemente außer Referenzen | Kit-Praxis (Erfahrungswert) |
| M6 | **Bahnen in Lötnähe unter Bauteilen:** PA7 läuft zwischen den R1-Pads (0,325 mm zu beiden Pads), PA4 zwischen den R4-Pads (0,325 mm). Die +5V-Bahn bei x = 48,0 verläuft 0,325 mm vor den Pad-Spitzen von U1.7 und U1.8, also genau dort, wo die Lötspitze aufsetzt. Alles ist lötstoppbedeckt, eine Brücke entsteht nur bei Lötstopp-Schaden. Für Anfänger ist das dennoch riskant. | R1 (10/33,5), R4 (14/41), (48,0/28,6–33,5) | 0,325 mm | JLCPCB Pad-Bahn 0,2 mm ist erfüllt. Für Handlötung empfehle ich ≥ 0,4–0,5 mm (Erfahrungswert). |
| M7 | **11 Vias überlappen SMD-Pads** um 0,23–0,375 mm: U1.2, U1.11, U1.15, C1.1, C1.2, C2.2, C3.2, C5.2, R1.2, R2.2 und R3.2. Lot läuft beim Handlöten in die Bohrung. Bei GND-Vias unter U1 kann das Lötzinn auf der Rückseite austreten. | magentafarbene Kreise in Bild 01 | Überlappung bis 0,375 mm | Erfahrungswert: Via-Kante ≥ 0,3 mm vom Pad |
| M8 | **+5V-Versorgung und Rückstrompfad.** +5V wird von J1A.1 (x = 5,8) mit **51,5 mm Länge**, 0,4 mm Breite und 4 Vias zu C1 geführt. R ≈ 63 mΩ, das ergibt ≈ 46 mV Abfall bei 0,74 A. Der Abschnitt x = 8,1…21,9 / y = 37,5 liegt **auf B.Cu**, ebenso +3V3 bei y = 34,3 (x = 10,9…22,3). Beide schneiden die GND-Fläche genau unter dem Hinleiter, deshalb kann der Rückstrom nicht unter der Versorgungsbahn zurückfließen und die Stromschleife wird groß. | (8–45/34–38) | Breite 0,4 mm, nach IPC-2221 1,23 A bei ΔT = 10 K | Strom ist ausreichend, die Reserve aber gering (Spitzen). Layout: Erfahrungswert. |
| M9 | **Poti-Pads 2,0 mm bei 2,5 mm Raster.** Es bleiben nur **0,50 mm** zwischen den Pads: genau der JLCPCB-Mindestwert für Pads mit Bohrung und das höchste THT-Brückenrisiko auf der Platine. | RV1–RV4 (y = 15,5) | 0,50 mm | JLCPCB [1]: ≥ 0,5 mm (eingehalten, Grenzwert) |

### Gering

| # | Befund | Ort |
|---|---|---|
| G1 | **Benennung der Lautsprecher-Polarität.** Laut Diodes-Datenblatt [2] ist Pin 1 = **−OUT_L** und Pin 3 = **+OUT_L**. Das vom Nutzer genannte datasheetq-Pinout [3] nennt es umgekehrt. Elektrisch egal (BTL, nur die Phase ändert sich). Ein späteres „+“ an J2 wäre nach Diodes aber falsch beschriftet. | J2 (64/25) |
| G2 | U1.9 ist laut Diodes NC. Eine ältere PAM-Version [4] nennt Pin 9 GND. Pin 9 zusätzlich an GND zu legen, schadet in beiden Fällen nicht. | U1.9 (54,7/30,4) |
| G3 | MUTE und SHDN liegen fest auf +5V. Es gibt keine Software-Abschaltung, Ruhestrom ≈ 10 mA [2]. Optional: SHDN an einen freien GPIO legen. | U1.5, U1.12 |
| G4 | Silk-Linienbreite 0,15 mm liegt unter JLCPCB 0,153 mm. Die Referenzen H1 und H2 bei (3,5/0,5) und (66,5/0,5) ragen bis über die Board-Kante (−0,07 mm). Die LED1- und LED2-Referenz liegt auf Vias. | Silk |
| G5 | Ein T-Abzweig +3V3 endet 0,1 mm neben der Bahnachse (16,1/15,5). Elektrisch verbunden (Überlappung), aber unsauber. | (16,1/15,5) |
| G6 | Zonenfüllung: 14 kleine Inseln zwischen den Header-Pins (zusammen 5,3 mm²) entfernt KiCad. Die Header-GND-Pins J1A.8, J1B.11 und J1B.18 erreichen bei 45°-Speichen (Annahme: KiCad-Standard für Rundpads) nur **2 von 4 Speichen**. Das reicht (KiCad-Minimum 2). | y ≈ 48,7 |
| G7 | Keine Ferrite an den Lautsprecherausgängen. Das Datenblatt empfiehlt sie ohne LC-Filter [2] (EMV). | J2 |
| G8 | Footprint `Pot_9mm_Vertical_Simplified` hat keine Befestigungslaschen. Typische 9-mm-Potis haben welche (Erfahrungswert). Lochbild gegen das Datenblatt des gewählten Potis prüfen. | RV1–RV4 |
| G9 | Abmessung 70 × 50 mm. Frühere Projektangaben nannten 69,5 × 40 mm. Bitte mechanisch gegen den Flipper bzw. das Gehäuse prüfen. Die Header-Lochmitte liegt 1,27 mm vor der Kante (Pads 0,42 mm von der Kante); Körperlage des RA-Headers mit dessen Datenblatt prüfen. | Kontur |
| G10 | +5V am GPIO ist bei Akkubetrieb ab Werk aus. Es muss in GPIO → „5V on GPIO“ oder per App eingeschaltet werden. Maximal 1,2 A [5]. Gehört in die Anleitung. | – |
| G11 | Header-Bohrung 1,0 mm für 0,64-mm-Vierkantstifte (Diagonale ≈ 0,91 mm, Erfahrungswert). Das liegt unter der IPC-Level-A-Formel (Stift + 0,25 = 1,16 mm) [11], entspricht aber dem KiCad- bzw. Praxis-Standard. Einpressen ist möglich, Löten unkritisch. | J1A/J1B |

**Positiv bestätigt:**
* keine Kurzschlüsse (Raster-Überlappung = 0),
* keine Stummel bzw. Antennen,
* keine doppelten oder kollinear überlappenden Segmente,
* keine spitzen Winkel (alle 56 Knicke 135°),
* keine Bahn durch ein Fremdnetz-Pad (nur Seg #31 SPK_N streift das eigene Pad U1.3),
* GND-THT-Pads mit Thermals (Spalt 0,3 mm, 4 Speichen à 0,4 mm), gut lötbar,
* kein Courtyard-Überlapp (knappster: J1B zu C6 mit 0,21 mm),
* NPTH ≥ 2,97 mm von Kupfer.

---

## 3. Netzlistenvergleich

Die **Soll-Netzliste** habe ich selbst aus dem Schaltungszweck abgeleitet: Flipper-Pinout, PAM8403-Datenblatt [2], Potis an 3V3/Schleifer/GND, Taster gegen GND mit 10-kΩ-Pull-up an 3V3, LEDs mit Vorwiderstand, Koppel-C, Entkopplung.
Die **Ist-Netzliste** stammt aus der Geometrie (Raster-Labeling inklusive meiner Zonenfüllung), nicht aus den Netznamen der Datei.

| Netz | Soll (eigene Ableitung) | Ist aus Geometrie | Ergebnis |
|---|---|---|---|
| +5V | J1A.1, U1.4/13 (PVDD), U1.6 (VDD), U1.5 MUTE (high = aktiv), U1.12 SHDN (high), C1.1, C2.1, C6.+ | identisch (9 Pads) | OK |
| GND | J1A.8, J1B.11, J1B.18, U1.2/15 (PGND), U1.11, C1.2, C2.2, C3.2, C5.2, C6.−, RV1–4.3, SW-GND-Seite, LED1.K, LED2.K | identisch (23 Pads), **nur über die Zone** | OK, aber nur mit gefüllter Zone (K4) |
| +3V3 | J1B.9, RV1–4.1, R1–R3 (Pull-ups), R4 | identisch (9 Pads) | OK |
| PA7 | J1A.2 – RV1.2 (ADC Kanal 12) | identisch | OK. PA7 wäre aber der beste PWM-Pin (K3). |
| PA6 | J1A.3 – RV2.2 (ADC 11) | identisch | OK |
| PA4 | J1A.4 – RV3.2 (ADC 9) | identisch | OK |
| PB3 | J1A.5 – RV4.2 **(Soll: Poti braucht ADC)** | J1A.5 – RV4.2 | **FEHLER K2**: PB3 hat keinen ADC |
| PB2 | J1A.6 – SW1 (Signalseite) – R1.1 | geometrisch J1A.6, R1.1, SW1.1, SW1.2 | **FEHLER K1**: Über die Tastermechanik ist SW1.1 mit SW1.3 = GND verbunden, also PB2 = GND |
| PC3 | J1A.7 – SW2 – R2.1 | J1A.7, R2.1, SW2.1, SW2.2 | **FEHLER K1** (PC3 = GND). PC3 ist zudem ein verschwendeter ADC-Pin. |
| PC1 | J1B.15 – SW3 – R3.1 | J1B.15, R3.1, SW3.1, SW3.2 | **FEHLER K1** (PC1 = GND) |
| PC0 | J1B.16 – (Teiler/Tiefpass) – C4.1 **(Soll: PWM-fähiger Pin)** | J1B.16 – C4.1 | **FEHLER K3 und K5** |
| PB14 | J1B.17 – R5.1 (LED2 ≈ (3,3 − 1,9 V)/220 Ω ≈ 6 mA ≤ 20 mA [5]) | identisch | OK |
| LED1_A / LED2_A | R4.2 – LED1.A / R5.2 – LED2.A | identisch | OK. Polarität nicht markiert (M5). |
| AIN_L | C4.2 – U1.7 (INL) | identisch | OK |
| AIN_R | U1.10 (INR) – C5 – GND (unbenutzter Eingang AC-geerdet) | identisch | OK |
| VREF | U1.8 – C3 – GND | identisch | Verdrahtung OK, Wert falsch (M1) |
| SPK_P / SPK_N | U1.1 / U1.3 (linker BTL-Ausgang) → J2.1 / J2.2, **kein** Bezug zu GND | U1.1–J2.1, U1.3–J2.2 | OK (Polaritätsbenennung siehe G1) |
| nicht beschaltet | J1B.10 SWC, J1B.12 SIO, J1B.13 TX, J1B.14 RX, U1.14/16 (rechter Ausgang), U1.9 | jeweils isoliert | OK |

Kein GPIO-Netz berührt +5V (Flipper-I/O sind 3,3-V-Pins [5]).
Die Ist-Gruppen sind 1:1 identisch mit den Netznamen der Datei. Der Router hat also korrekt verbunden. Die Fehler liegen in der **Schaltungs- bzw. Footprint-Definition**.

---

## 4. Design-Richtlinien

| Regel | Quelle | Ist-Wert (Ort) | OK? |
|---|---|---|---|
| Min. Bahnbreite ≥ 0,127 mm | JLCPCB [1] | 0,25 mm (Signal), 0,3 (3V3/GND), 0,4 (+5V), 0,5 (SPK) | OK |
| Bahn–Bahn ≥ 0,127 mm | JLCPCB [1] | **0,300** (SPK_P/SPK_N, 50–56/20,3) | OK |
| Pad–Bahn ≥ 0,2 mm | JLCPCB [1] | 0,300 (U1.16/SPK_P), 0,325 (R1, R4, U1.7/8) | OK |
| PTH-Pad–Bahn ≥ 0,33 mm | JLCPCB [1] | **0,305** LED1.A/PA7; Zone 0,30 an 32 Pads | **Nein** (Grenzfall) |
| Via–Bahn ≥ 0,254 mm | JLCPCB [1] | 0,3235 | OK |
| Pad mit Bohrung zu Pad mit Bohrung (versch. Netze) ≥ 0,5 mm | JLCPCB [1] | 0,50 (Potis); Via #7 zu J1B.14: 0,32 | Grenzwert / unklar |
| Bohrung–Bohrung ≥ 0,5 mm | JLCPCB [1] | 0,871 (J1B.14 / Via PB14) | OK |
| Bohrung–Kupfer (eigenes Verfahren) | – | min. 0,521 (Via PB14 zu J1B.14) | OK |
| Via ≥ 0,5 mm Ø / ≥ 0,3 mm Bohrung | JLCPCB [1] | 0,8 / 0,4 | OK |
| Via-Restring ≥ 0,13 mm | JLCPCB [1] | 0,20 | OK |
| PTH-Restring ≥ 0,25 mm | JLCPCB [1] | min. 0,35 (Header), 0,40 (SW, RV), 0,45 (LED, C6), 0,55 (J2) | OK |
| Kupfer–Kontur ≥ 0,2 mm (gefräst) | JLCPCB [1] | 0,42 (Header-Pads), Zone 0,40 | OK |
| Silk-Linie ≥ 0,153 mm, Text ≥ 1,0 mm | JLCPCB [1] | 0,15 / 1,0 | Linie knapp **nein**, Text Grenzwert |
| Lötstopp-Steg ≥ 0,2 mm (grün), Erweiterung 0,05 | JLCPCB [1] | U1: 0,67 − 2 · 0,05 = 0,57; Erweiterung 0,05 | OK |
| Leiterabstand 0–15 V, außen unbeschichtet (B2) ≥ 0,1 mm, Bauteilanschluss (A6) ≥ 0,13 mm | IPC-2221 Tab. 6-1 [10] | ≥ 0,30 | OK |
| Strom +5V: 0,4 mm, 1 oz, außen | IPC-2221: I = 0,048 · ΔT^0,44 · A^0,725 [9] → 1,23 A (ΔT 10 K) | Bedarf ≈ 0,74 A Mittel bei 4 Ω/3 W, 83 % Wirkungsgrad [2] | OK, Reserve klein |
| Strom SPK: 0,5 mm | IPC-2221 → 1,45 A (ΔT 10 K) | 0,87 A eff. / 1,22 A Spitze (4 Ω, 3 W); 0,46 / 0,65 A (8 Ω, 1,7 W) | OK |
| +5V-Pin Flipper ≤ 1,2 A, GPIO ≤ 20 mA | Flipper-Doku [5] | ≈ 0,75 A; LED2 ≈ 6 mA | OK |
| Entkopplung 1 µF so nah wie möglich an VDD, plus ≥ 20 µF nahe | PAM8403 [2] | 9,3 mm Weg (VDD), 17,8 mm (PVDD 13), kein ≥ 20 µF Keramik | **Nein** |
| VREF 0,47–1 µF | PAM8403 [2] | 100 nF | **Nein** |
| Eingang nicht übersteuern (Gain bis 24 dB) | PAM8403 [2] | 3,3 Vss direkt | **Nein** |
| ADC nur an ADC-Pins | Flipper-Firmware [6] | PB3 ohne ADC | **Nein** |
| HW-PWM nur PA7/PA4 | Flipper-HAL [7] | PC0 | **Nein** |
| Rückstrompfad: durchgehende GND-Fläche unter Versorgungs- und Audio-Leitungen | Erfahrungswert | B.Cu-Segmente von +5V und +3V3 schneiden die Fläche unter dem +5V-Weg | **Nein** (M8) |
| Thermals an GND-THT-Pads | Erfahrungswert | Spalt 0,3, 4 × 0,4 mm Speichen, Header-GND 2 Speichen | OK |
| Bohrung = Pin + 0,25 (Level A); Pad = Bohrung + 2 · (0,05 + 0,3) | IPC-7251/2222 laut [11] | Pads 1,7/1,0, 1,8/0,9, 1,8/1,0, 2,0/1,2, 2,4/1,3 erfüllen Pad ≥ Bohrung + 0,7 | OK (Bohrung Header siehe G11) |
| Bauteil-Polaritäten und Pin 1 markiert | Kit-Praxis (Erfahrungswert) | fehlt | **Nein** |
| Montagelöcher | – | 4 × M2 (2,2 mm), 2,4 mm Lochrand zur Kante, ≥ 2,97 mm zu Kupfer | OK |
| Bahnen unter SMD-Körpern | Erfahrungswert | R1 (PA7) und R4 (PA4) zwischen den Pads; 6 weitere Bahnen schneiden 0805-Courtyards am Rand (≤ 0,15 mm); 5 Bahnen unter dem U1-Körper (verbinden U1-Pins, unkritisch) | Mittel (M6) |

---

## 5. Anfänger-Lötbarkeit

| Bauteil | Pad / Bohrung, Restring, Zwischenraum | Lötseiten-Abstand zu Fremdkupfer (B.Cu) | Bewertung |
|---|---|---|---|
| J1A/J1B Header RA 2,54 | 1,7 / 1,0, Ring 0,35, Spalt 0,84 | **0,30** (GND-Fläche) an allen Signalpins; J1B.15/16 zu PB14-Bahn 0,46 | Pads OK (Standard). Fläche zu nah. Header vor dem Löten bündig fixieren. |
| RV1–RV4 Poti 9 mm | 2,0 / 1,2, Ring 0,4, **Spalt 0,50** | 0,30 (Pins 1, 2) | **Höchstes Brückenrisiko** (enger Spalt und Fläche) |
| SW1–SW3 Taster 6×6 | 1,8 / 1,0, Ring 0,4 | 0,30 (Signalpins) | Löten gut; **Belegung falsch (K1)** |
| LED1/LED2 3 mm | 1,8 / 0,9, Ring 0,45, Spalt 0,74 | 0,30 (A); F.Cu LED1.A–PA7 0,305 | OK. **Kathode nicht markiert** |
| C6 Elko 6,3 | 1,8 / 0,9, Ring 0,45, Spalt 0,70 | 0,30 (+) | OK. **„+“ fehlt** |
| J2 Klemme 5,08 | 2,4 / 1,3, Ring 0,55 | 0,30 | Gut |
| GND-THT-Pads | Thermal 0,3 / 4 × 0,4 | – | Gut lötbar, kein Wärmesog |
| 0805 R/C (10 Stück) | 1,0 × 1,45, Pad-Spalt 0,9 | – | Machbar. Bahn zwischen den Pads bei R1/R4 (0,325 mm). Vias in 8 Pads (M7). |
| U1 SOP-16 1,27 | 1,55 × 0,6, Spalt 0,67; Pad-Außenkante 3,475 mm von der Mitte | – | Für Anfänger der schwierigste Teil: kein Pin-1-Merkmal, 3 GND-Vias in Pads, +5V-Bahn 0,325 mm vor Pad 7/8. Pad-Überstand über die Pin-Spitze nur ≈ 0,4–0,6 mm (bei JEDEC-SOIC E = 5,8–6,2 mm, Erfahrungswert). Für Handlötung 0,8–1,0 mm Überstand empfehlenswert. |

Bild `review_02_loetseite_bcu.png` zeigt alle 50 THT-Pads farbcodiert:
* 32 Pads rot (< 0,35 mm),
* 2 Pads orange (0,35–0,5 mm: J1B.15/16 zur PB14-Bahn),
* 16 Pads grün (≥ 0,5 mm; ausschließlich GND-Pads).

---

## 6. Konkrete Regelwerte für die Überarbeitung (Rev 2.3)

### 6.1 Schaltung und Pinbelegung

* **Pinzuordnung** (nur ADC- bzw. PWM-fähige Pins laut [6], [7]):
  * Audio-PWM: **PA7** (TIM1), alternativ PA4 (LPTIM2).
  * Potis: **PA6, PA4, PC3, PC0** (alle ADC; bei Audio auf PA4 stattdessen PA7 nehmen).
  * Taster: **PB2, PB3, PC1**.
  * LED: PB14.
  * C-Firmware (`gpio_handler.c`) entsprechend anpassen.
* **Taster-Footprint:** Gleiches Netz auf die beiden Pads mit **6,5 mm Abstand**. Am einfachsten den KiCad-Footprint `Button_Switch_THT:SW_PUSH_6mm` verwenden. Belegung mit dem Datenblatt des gekauften Tasters oder per Multimeter bestätigen.
* **Eingangsnetz (Berechnung):** PWM → 10 kΩ → Knoten. Am Knoten 1 kΩ und 10 nF nach GND, dann 470 nF → INL.
  * Teiler 1/11: aus 3,3 Vss werden 0,3 Vss.
  * Grenzfrequenz: f_g = 1 / (2π · (10 k ∥ 1 k) · 10 nF) ≈ 17,5 kHz.
  * Ausgang bei 24 dB: ≈ 4,8 Vss, also unter dem BTL-Hub von 10 Vss.
  * Optional ein Lautstärke-Poti als Teiler.
* **VREF:** 1 µF X7R (Datenblatt 0,47–1 µF).
* **Entkopplung:**
  * 1 µF X7R direkt an **jeden** PVDD-Pin (4 und 13) und an VDD (6), Abstand Pad zu Pad **≤ 2 mm** (Erfahrungswert).
  * Zusätzlich ≥ 10–22 µF Keramik ≤ 5 mm entfernt (Datenblatt: ≥ 20 µF nahe).
  * GND-Via ≤ 1 mm neben jedem Kondensator-GND-Pad und neben jedem PGND-Pin.
  * C6 (100 µF) behalten.
* Optional: U1.9 an GND legen, SHDN an einen GPIO, Ferrite (z. B. 600 Ω @ 100 MHz, Erfahrungswert) an SPK_P/SPK_N.

### 6.2 Layout-Regeln (Zahlen)

| Parameter | Wert für Rev 2.3 | Grundlage |
|---|---|---|
| Standard-Signalbahn | **0,30 mm** | Erfahrungswert (JLCPCB min. 0,127) |
| +3V3 | **0,40 mm** | Erfahrungswert |
| +5V und SPK_P/N | **≥ 0,80 mm** (IPC-2221: 2,0 A bei ΔT 10 K, 1 oz) | IPC-2221 [9], Bedarf 0,74 A Mittel / 1,22 A Spitze |
| +5V-Weg | **komplett auf F.Cu**, keine B.Cu-Segmente unter dem Hin- oder Rückweg, ≤ 2 Vias (dann doppelt) | Erfahrungswert |
| Bahn–Bahn | **≥ 0,25 mm** | Erfahrungswert (JLCPCB 0,127) |
| Bahn–SMD-Pad | **≥ 0,30 mm**; keine Bahn zwischen den Pads eines 0805 und nicht parallel vor den Pad-Spitzen eines SOIC (≥ 0,5 mm) | Erfahrungswert |
| **Bahn und Fläche zu THT-Pad, beide Lagen** | **≥ 0,50 mm** (absolutes Minimum 0,33) | JLCPCB 0,33 [1]; 0,5 = Erfahrungswert für Kits |
| Zonen-Abstand / Thermal-Spalt / Speiche | **0,50 / 0,50 / 0,50 mm** | Erfahrungswert |
| THT-Bohrung | Pin-Diagonale bzw. Durchmesser **+ 0,25 mm** (IPC Level A) | [11] |
| THT-Pad (rund) | **≥ Bohrung + 0,8 mm** (Restring ≥ 0,4); für 1,0-mm-Bohrung **2,0 mm**, wenn das Raster ≥ 2,8 mm erlaubt | [11] (min. + 0,7), Kit-Zuschlag = Erfahrungswert |
| THT-Pads im 2,54-Raster | rund **1,8 mm** (Spalt 0,74) oder oval **1,7 × 2,4 mm** quer zur Reihe | Erfahrungswert |
| Poti-Pads 2,5-mm-Raster | **≤ 1,8 mm** (Spalt ≥ 0,7) | JLCPCB ≥ 0,5 [1]; 0,7 = Erfahrungswert |
| Pad-Spalt mit Bohrung (versch. Netze) | **≥ 0,7 mm** | JLCPCB min. 0,5 [1] |
| Via | **0,8 / 0,4 mm** beibehalten; **kein Via im Pad**, Via-Kante ≥ 0,3 mm von SMD-Pads und ≥ 0,5 mm von THT-Pads | JLCPCB min. 0,5/0,3 [1]; Abstände = Erfahrungswert |
| 0805 | HandSolder-Pads 1,20 × 1,40 mm (KiCad `*_0805_2012Metric_Pad1.20x1.40mm_HandSolder`) oder auf **1206** wechseln | Erfahrungswert |
| SOP-16 | Pad 0,6 × ≥ 2,0 mm, Pad-Überstand über die Pin-Spitze ≥ 0,8 mm | Erfahrungswert (JEDEC-Maße im PAM8403-Datenblatt prüfen) |
| Kupfer–Kante | **≥ 0,5 mm** (Header-Pads ausgenommen) | JLCPCB 0,2 [1] |
| Silkscreen | Linie **≥ 0,2 mm**, Text **≥ 1,2 mm**, Silk–Pad ≥ 0,15 mm | JLCPCB 0,153 / 1,0 / 0,15 [1] |
| Polarität | Pin-1-Punkt U1; quadratisches K-Pad und Flat-Kontur an den LEDs; quadratisches „+“-Pad und „+“ an C6; +/− an J2; Header-Pins beschriftet (5V, 3V3, GND, PA7…); Bauteilwerte im Silk | Kit-Praxis (Erfahrungswert) |
| Freigabe-Ablauf | Zonen füllen → KiCad-DRC (inklusive „Unconnected“ und „Zone fill“) → Gerber im Viewer prüfen (B.Cu-Fläche vorhanden?) | [14] |

---

## 7. Prüfbilder

* `review_01_uebersicht.png`: alle Befunde markiert (rot = kritisch, orange = mittel, magenta = Via im Pad); F.Cu, B.Cu und die berechnete GND-Füllung.
* `review_02_loetseite_bcu.png`: Lötseite; jedes THT-Pad mit seinem Mindestabstand zu Fremdkupfer.
* `review_03_abstaende_fcu.png`: alle F.Cu-Abstände < 0,36 mm mit Wert und Netzpaar.
* `review_04_details_taster_u1.png`: links K1 (interne Tasterfeder gegen Netzbelegung), rechts M1/M2 (Entkopplungswege um U1).

## 8. Quellen

1. JLCPCB PCB Capabilities: https://api.jlcpcb.com/capabilities/Capabilities
2. Diodes PAM8403 Datenblatt (HTML bei DigiKey): https://www.digikey.at/htmldatasheets/production/1282044/0/0/1/pam8403dr-h.html
3. PAM8403 Pinout (vom Nutzer genannt): https://datasheetq.com/pdf-html/765152/ETC/3page/PAM8403.html
4. PAM8403 ältere Datenblattversion (Kyohritsu): https://www.kyohritsu.com/eclib/OTHER/DATASHEET/pam8403.pdf
5. Flipper Zero Doku GPIO & Module (5 V/3,3 V max. 1,2 A, GPIO 20 mA): https://docs.flipper.net/zero/gpio-and-modules
6. Flipper-Firmware `furi_hal_resources.c` (ADC-Kanäle je Pin): https://code.popov.link/mirrors/unleashed-firmware/src/commit/4b9b1769f77ab4ac2da65ab8289c8daaae8219ec/targets/f18/furi_hal/furi_hal_resources.c
7. Flipper HAL `furi_hal_pwm.h` (PWM nur PA7/TIM1, PA4/LPTIM2): https://developer.flipper.net/flipperzero/doxygen/furi__hal__pwm_8h.html
8. GPIO-Signals-Wiki (Timer-Alternate-Functions): https://github.com/jamisonderek/flipper-zero-tutorials/wiki/GPIO-Signals
9. IPC-2221A-Stromformel (k = 0,048 außen, ΔT^0,44, A^0,725 in mil²): https://docs.rs/pcb-toolkit/0.1.5/src/pcb_toolkit/current.rs.html
10. IPC-2221 Tabelle 6-1 (B2/A6-Werte): https://philipmcgaw.com/creepage-and-clearance/
11. THT-Loch- und Pad-Größen nach IPC-7251/IPC-2221 (Level A + 0,25 mm; Pad = Bohrung + 2 · (0,05 + 0,3)): https://chris-denney-m8zo.squarespace.com/blog/category/PCB+Design ; https://www.aivon.com/blog/pcb-assembly/design-rules-for-through-hole-assembly-optimizing-pcb-layout-for-reliability-and-manufacturability (Sekundärquellen, IPC-Norm selbst nicht frei verfügbar)
12. KiCad-Footprint SW_PUSH_6mm (gleiche Pad-Nummer im 6,5-mm-Abstand): https://github.com/KiCad/Buttons_Switches_THT.pretty/blob/master/SW_PUSH_6mm_h9.5mm.kicad_mod
13. Adafruit, Push Buttons: https://learn.adafruit.com/adabox001/push-buttons
14. KiCad-Forum: Zonen-Refill im CLI-Export: https://forum.kicad.info/t/refill-zones-via-cli-or-custom-drc-rule-for-out-of-date-zones/52649
15. Mecrisp-Cube BSP Flipper (Pinfunktionen): https://www.spyr.ch/twiki/bin/view/MecrispCube/BoardSupportPackageFlipper?rev=15

**Als Erfahrungswert gekennzeichnet** sind alle Werte ohne Quellnummer: Kit-Abstände 0,5 mm, Entkopplung ≤ 2 mm, HandSolder-Padmaße, Silk 0,2/1,2 mm, Ferritwert, JEDEC-Maße und die Thermal-Speichen-Annahme 45°.
