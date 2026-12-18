# Music Studio Shield – Bauteilrecherche THT (Stand 04.11.2026)

Platine 70 × 50 mm, 2 Lagen, liegt flach neben dem Flipper Zero, gesteckt über Right-Angle-Stiftleisten 1×8 + 1×10 (RM 2,54).

**Regeln dieser Recherche**
- Jeder technische Wert stammt aus einer Quelle, die per WebSearch/WebFetch geöffnet wurde. Die Quelle steht in der Zeile oder im Quellenverzeichnis (Kürzel `[Sxx]`, Abschnitt 9).
- Fehlt ein Wert, steht dort **„nicht im Datenblatt gefunden“** bzw. „nicht gefunden“.
- Viele Datenblatt-PDFs (Alps, Alpha, Bourns, Omron) haben ihre Maßzeichnungen nur als Grafik. Das Abruf-Werkzeug liefert davon nur unbeschriftete Zahlen. Solche Werte sind als **„Zeichnungstext, Zuordnung unsicher“** markiert. **Vor dem Fertigen gegen das Original-PDF bzw. ein Muster nachmessen.**
- **Reichelt** ließ sich über die Websuche nicht erreichen (keine Treffer, kein Abruf möglich). Reichelt-Preise sind deshalb **nicht verifiziert**. Verwendet wurden Mouser, DigiKey, LCSC, Farnell/element14, RS, Bürklin (Deutschland), Tayda und Thonk.
- Währungsumrechnung für die Summen: 1 EUR = 1,1170 USD (27.10.2026), 1 GBP = 1,1927 EUR (26.10.2026) `[S86]`.
- Begriffe: „vertikal“ heißt hier **Achse senkrecht zur Platine** (Platine liegt flach, Achse zeigt nach oben). **Achtung, Bourns benennt das genau umgekehrt.** Bei Bourns heißt diese Bauform „Horizontal/Rear Mount“ (Modell **-4**). „Vertical/Side Mount“ (-2/-3/-7/-8) bedeutet dort, dass die Achse parallel zur Platine liegt `[S18]`.

---

## 0. Wichtige Befunde vorab (Pinbelegung!)

| Befund | Quelle |
|---|---|
| **PWM-Ausgang per Flipper-HAL gibt es nur auf PA7 (TIM1) und PA4 (LPTIM2)**: `FuriHalPwmOutputIdTim1PA7`, `FuriHalPwmOutputIdLptim2PA4`. **PC0 hat keinen HAL-PWM-Kanal.** Den Audioausgang deshalb auf **PA7 (Pin 2)** legen (Alternative PA4, Pin 4). | [S84] |
| ADC-fähig sind PC0 (Pin 16, ADC-Kanal 1), PC1 (15, Kanal 2), PC3 (7, Kanal 4), PA4 (4, Kanal 9), PA6 (3, Kanal 11) und PA7 (2, Kanal 12). **PB2 (6) und PB3 (5) haben keinen ADC** (`FuriHalAdcChannelNone`). Die Quelle ist die Pin-Tabelle der Firmware (Target f18 in einem Firmware-Mirror; die Pinnummern am Header stimmen mit der Flipper-Doku überein). | [S85] |
| Pin 1 (5 V): „The maximum load is 1.2 A“. Im Akkubetrieb ist 5 V standardmäßig aus: **Main Menu > GPIO > „5V on GPIO“ = ON**. Pin 9 (3,3 V): max. 1,2 A, standardmäßig an, aber **während Firmware-Update und microSD-Mount kurz abgeschaltet**. GPIO: „Each pin can source up to 20 mA“. Gesamtleistung der I/O ≤ 5 W, sonst kann der Akkuschutz den Flipper abschalten. Die Pins sind „+3.3 V tolerant“ (5-V-Toleranz ist nicht angegeben, also nie 5 V auf einen GPIO legen). | [S1] |

**Empfohlene Belegung** (4 Potis auf ADC, Audio auf PWM-Pin, Taster auf Pins ohne ADC):

| Flipper-Pin | Signal | Funktion |
|---|---|---|
| 1 | 5V | Verstärker-Versorgung (LM386 Pin 6) |
| 2 | PA7 | **Audio-PWM (TIM1)** → Koppel-C → Teiler/RC → LM386 Pin 3 |
| 3 | PA6 | Poti 1 (ADC 11) |
| 4 | PA4 | Taster SHIFT (alternativ 2. PWM-Kanal LPTIM2) |
| 5 | PB3 | Taster REC (kein ADC) |
| 6 | PB2 | Taster PLAY (kein ADC) |
| 7 | PC3 | Poti 2 (ADC 4) |
| 8, 11, 18 | GND | Masse (alle drei verbinden) |
| 9 | 3V3 | Poti-Versorgung, Pull-ups, PWR-LED |
| 15 | PC1 | Poti 3 (ADC 2) |
| 16 | PC0 | Poti 4 (ADC 1). Statt Audio, siehe oben. |
| 17 | PB14 | REC-LED (die Flipper-Doku führt Pin 17 als 1-Wire/iButton) |

---

## 1. Potentiometer 10 k linear, THT, vertikal (Hauptwunsch: „guter Gegenwiderstand“)

Drehmoment-Umrechnung: 1 gf·cm = 0,0981 mN·m. Datenblätter geben nur **Spannen** an (Fertigungsstreuung), keine garantierte Haptik. Typen mit Metallachse und hoher Momenten-Obergrenze (RK09L, RD901F) sind die Kandidaten mit dem größten spezifizierten Widerstand.

### 1.1 Vergleich

| # | Hersteller / Teilenummer | Gehäusebreite | Achse | Drehmoment (Datenblatt) | Lebensdauer | Rastung | Preis / Verfügbarkeit | Quellen |
|---|---|---|---|---|---|---|---|---|
| A | **Alps RK09L1140A2U** (RK09L, vertikal, einfach) | nicht im Datenblatt gefunden (Serie „9mm Size“) | **Metall**, abgeflacht (D/Flat), Ø 6 mm, **20 mm** lang | **2–25 mN·m** (≈ 20–255 gf·cm) | **15.000 Zyklen** | ohne (Option C1 = mit Mittenrastung in der Serie) | Mouser: **2,45 $ (1) / 2,05 $ (10) / 1,70 $ (100)**, 210 Stück auf Lager, 2.000 bestellt, Werkslaufzeit 20 Wochen. LCSC C470448 (Preis nicht gefunden). | [S7] [S9] [S10] |
| B | **Alpha RD901F-40-15F-B10K** (Tayda A-5589) bzw. **RD901F-40-15R1-B10K** (Thonk, T18 geriffelt) | Basis 9,5 mm (Tayda) | **Metall**, D-Achse Ø 6 mm, D-Fläche Ø 4,5 × 7 mm, **15 mm** (10 + 5) | **20–250 gf·cm** (≈ 2,0–24,5 mN·m); Rastmoment 30–250 gf·cm (Variante mit Rastung) | **15.000 Zyklen** (Rastung: 5.000) | Variante „0CD“ mit Mittenrastung (Rastung bei 150° ± 5°) | Tayda: **1,21 $** (keine Staffel), 892 auf Lager. Thonk T18: **1,69 £** (1), −32 % ab 100 Stück. | [S11] [S12] [S13] |
| C | **Alpha RV09AF-40-20K-B10K** | nicht gefunden (Jameco: „Body diameter 9 mm“) | Kunststoff (isoliert), geriffelt, 20 mm | 10–100 gf·cm (≈ 1,0–9,8 mN·m); Rastmoment 20–120 gf·cm | 10.000 ohne Rastung / 5.000 mit | optional „0C“ | Mouser: **1,33 € (1) / 1,12 € (25) / 0,946 € (100)**, 1.239 auf Lager | [S14] [S15] [S16] |
| D | **Alps RK09K1130A5R** bzw. „RK09K113 10K LIN“ | **9,8 mm** („9.8mm width“) | isoliert (Kunststoff); 15/20/25/30 mm in der Serie | **1–8 mN·m** | **5.000 Zyklen** | optional (C1) | LCSC C209779: ab 0,42 $, **nicht auf Lager**. Bürklin: **1,75 € (1) / 1,38 € (100)** | [S2] [S5] [S6] |
| E | **Bourns PTV09A-4020F-B103** (F = Flachachse) bzw. **-4020U-B103** (U = Riffel 40 Zähne) | nicht gefunden | isoliert, 20 mm | 10–100 g·cm | 10.000 Zyklen | Code „2“ = Mittenrastung | Farnell UK (-4020U): **0,717 £ (1) / 0,471 £ (100)**, 538 Lager. LCSC (-4020F): ab 0,6855 $, 125 Lager | [S17] [S19] [S20] |
| F | **Bourns PTV111** (11 mm), z. B. PTV111-3415A-B103 | 11 mm (laut Titel) | isoliert, flach, 15 mm | **20–200 g·cm**; Rastmoment 30–300 g·cm | 10.000 Zyklen | Code „2“ = Mittenrastung | element14 AU: 2,51 AUD (1) / 1,61 AUD (100), 1.082 Lager | [S21] [S22] |
| G | **Song Huei R0904N-B10K, L-25KQ** | 9,7 mm (L 11,6, H 6,8 mm) | geriffelt, 40 Zähne, 17 mm, mit Strichmarkierung | widersprüchlich: 10–80 gf·cm „rotational torque“ [S24] bzw. 30–150 gf·cm [S23] | 15.000 Zyklen | Variante „center notched“ | amplifiedparts (USA): 1,05 $ (1) / 0,90 $ (50) | [S23] [S24] |
| (H) | Tayda RV9012NO-PA20B7.0-B10K (Budget) | 9,8 mm | Kunststoff geriffelt, 12,4 mm | nicht im Datenblatt gefunden | nicht gefunden | nicht gefunden | 0,45 $ | [S25] |

Piher: Die KiCad-Bibliothek enthält PC-16 (16 mm) und PT-xx-Trimmer [S26]. Ein passendes 9-mm-Drehpoti von Piher wurde nicht gefunden. Ein 16-mm-Poti passt nicht ins Raster: 4 × 16 mm und mindestens 20 mm Raster ergeben ≥ 76 mm bei einer Platinenbreite von 70 mm.

### 1.2 Platz bei 15 mm Raster
- 9-mm-Typen sind 9,5–9,8 mm breit [S2] [S12] [S24]. Bei 15 mm Mitte-Mitte bleiben **5–5,5 mm Luft** zwischen den Gehäusen. **Das passt.**
- PTV111 (11 mm) lässt 4 mm Luft. Das passt auch.
- Knopfdurchmesser **höchstens ca. 12 mm**, damit 3 mm Fingerspalt bleiben. Empfohlen werden 10 mm.
- Bauhöhe: RK09L mit 20-mm-Achse plus Knopf ergibt hohe Knöpfe. Für eine flache Bauform ist die 15-mm-Achse (RD901F) günstiger. Die RK09L-Serie gibt es auch mit 12,5/15/17,5 mm Achse [S7]. Eine Bestellnummer für 15 mm + 10 k lin wurde nicht gefunden; beim Alps-Vertrieb anfragen.

### 1.3 Footprint 9-mm-Snap-in vertikal (aus Datenblatt-Text)

| Typ | Pins | Bohrung Pins | Haltelaschen (gelötet, für Stabilität) | Quelle / Sicherheit |
|---|---|---|---|---|
| Alps RK09K113 (vertikal) | 3 Pins, **Raster 2,5 mm** (Bürklin: „contact distance 2.5 mm“) | **3 × Ø 1,0 mm** („3-ø1 holes“) | Zeichnungstext enthält 2.1, 1.8, 3.3, 5, **7**, 8.2, **10.6**, 9.8, 7.4. Wahrscheinlich: Laschenabstand 10,6 mm, Pinreihe → Laschenachse 7,0 mm, Laschenbohrung ca. 1,8 × 2,1 mm (Langloch). Leiterplattendicke T = 1,6 mm. | [S2] [S3] [S4] [S6]. Pinraster sicher, Laschen: **Zuordnung unsicher** |
| Bourns PTV09A-4 (Achse senkrecht) | Klemmenabstand gesamt **5,0 mm** (also 2,5-mm-Raster) | **3 × Ø 1,0 +0,2/−0** | 2 Plätze mit **1,8 +0,2/−0** und **2,2 +0,2/−0** (Langloch), außerdem die Maße 10,6 / 7,0 / 7,4 / 5,0 im Layout „Horizontal/Rear Mount“ | [S17] [S18]. **Zuordnung unsicher**, aber die Zahlen sind deckungsgleich mit Alps |
| Song Huei R0904N | **Pinabstand 2,5 mm** | nicht gefunden | **Laschenabstand 11,4 mm** | [S24] |
| Alps RK09L (vertikal) | Zeichnung nicht maschinenlesbar | „3-φ1 holes“ | nicht gefunden | [S8]. KiCad-Footprint `Potentiometer_Alps_RK09L_Single_Vertical` [S26]. **Achtung: KiCad-Issue #2544 meldet eine vertauschte Pinnummerierung** dieses Footprints und anderer vertikaler Alps-Footprints [S27]. |
| Alpha RD901F-40 | Datenblatt bei Thonk ist ein reines Bild-PDF (kein Text) | nicht gefunden | nicht gefunden | KiCad hat Alpha-Einträge **RD901F/RD902F** [S26] |

**Arbeitsgrundlage Layout (9-mm-Familie):** 3 Pins in einer Reihe, Raster 2,5 mm (nicht 2,54!), Bohrung 1,0 mm. Zwei Laschen-Langlöcher ca. 1,8 × 2,2 mm, ca. 10,6 mm auseinander (Song Huei: 11,4 mm), Laschenachse ca. 7,0 mm hinter der Pinreihe. Laschen **immer verlöten**, das gibt mechanische Stabilität beim Drehen. **Vor der Serie 1 Muster jedes Typs bestellen und mit Schieblehre gegen den Footprint prüfen.**

### 1.4 Empfehlung Poti
- **Top-1: Alps RK09L1140A2U.** Begründung: höchste spezifizierte Obergrenze des Drehmoments (2–25 mN·m), **15.000 Zyklen**, **Metallachse** (D-Flach, verträgt Madenschrauben-Knöpfe), Markenhersteller über Mouser/DigiKey/LCSC beziehbar. Nachteil: 20-mm-Achse (hoch), Mouser-Lager klein (210 Stück), 20 Wochen Laufzeit. Bei 100 Kits (400 Stück) **frühzeitig bestellen**.
- **Günstige Alternative: Alpha RD901F-40-15F-B10K** (Tayda 1,21 $) bzw. -15R1 (Thonk). Gleiche Momentenspanne 20–250 gf·cm, 15.000 Zyklen, Metall-D-Achse 15 mm (flacher). Der Bezug läuft über Kit-Händler, nicht über die Distribution.
- **Budget: Bourns PTV09A-4020F-B103** (≈ 0,47 £ ab 100). Deutlich leichtgängiger (10–100 g·cm), Kunststoffachse.

### 1.5 Drehknöpfe
| Knopf | passt zu | Maße | Preis | Quelle |
|---|---|---|---|---|
| Tayda A-5371 „Aluminum D Shaft Knob 3010 Black“ | D-Achse 6 mm × 4,5 mm (RK09L, RD901F-15F) | Ø 10 × 8 mm, Aluminium | 0,55 $ | [S74] |
| Thonk Stubby Knob T18 | T18-Achse (RD901F-15R1, Alpha T18) | Ø 9,85 × 11 mm | 0,63 £ (−15 % ab 100) | [S76] |
| Tayda A-6121 | 6 mm, 18 Zähne (Riffel) | Ø 12 × 12 mm | 0,55 $ | [S75] |

---

## 2. Taster (REC, PLAY, SHIFT)

| Kandidat | Größe | Betätigungskraft (Datenblatt) | Hub | Lebensdauer | Pinraster / Bohrung | Preis | Quellen |
|---|---|---|---|---|---|---|---|
| **Omron B3F-4050** (12×12, erhabener Stößel, Höhe 7,3 mm) | 12 × 12 mm | **1,27 ± 0,49 N (130 ± 50 gf)** (Familie B3F-4@@0) | Vorlaufweg 0,25 mm (+0,2/−0,1); Zuordnung zur Variante im Text unsicher | **3.000.000** bei 1,27 N (Omron); LCSC: 3 Mio. | Zeichnungstext: **12,5 ± 0,1 / 5 ± 0,1 mm**, Bohrung **4 × Ø 1,2 ± 0,05**, ggf. 2 × Ø 1,8 für Positionierzapfen. Zuordnung unsicher; laut Omron-Gruppierung evtl. Variante mit Masseanschluss (5 Pins). LCSC nennt 4 Pins: **vor dem Layout prüfen** | LCSC: **0,196 $ (5+) / 0,139 $ (150+) / 0,118 $ (500+)**, 7.665 Lager | [S28] [S30] [S31] [S32] |
| Omron B3F-4055 | 12 × 12 mm | **2,55 ± 0,69 N (260 ± 70 gf)**, deutlicher Druckpunkt | wie oben | 1.000.000 | wie oben | Preis nicht gefunden | [S28] |
| Omron B3F-4000 (flach, 4,3 mm) | 12 × 12 × 3,5 mm (Gehäuse) | 1,27 N | – | 3.000.000 | wie oben | Bürklin: 0,29 € (nur 500er-Staffel), 0 Lager | [S28] [S35] |
| Omron B3F-1000 / -1002 / -1005 | 6 × 6 mm | 0,98 N / **1,47 N** / 2,55 N | 0,25 mm | 1 Mio. / 300.000 / 100.000 | **6,5 × 4,5 mm** (± 0,1), Bohrung Ø 1,0 (Zuordnung unsicher) | B3F-1000 LCSC ab 0,0978 $, 4.935 Lager | [S28] [S29] [S36] |
| E-Switch TL1105 (z. B. TL1105SPF160Q + Kappe) | 6 × 6 mm | 100 / **160** / 250 ± 50 gf | 0,25 typ. | 100.000 | nicht im Datenblatt gefunden (Zeichnung: 7,00 × 4,50) | nicht gefunden | [S37] [S38] |
| C&K PTS125 | 12 × 12 | Datenblatt nicht abrufbar (Weiterleitung auf eine nicht freigegebene Domain) | – | laut C&K-News „up to 5 Million Cycles“ (Suchtreffer, nicht geöffnet) | – | – | – |
| Tayda 6×6 „Wealth Metal“ (Budget/Prototyp) | 6 × 6, Höhe 4,3–13 mm | nicht gefunden | – | – | – | 0,04 $ | [S39] |

**Kappen:** Omron **B32-1300-Serie (12 × 12 mm)**, z. B. **B32-1310 schwarz** und **B32-1380 rot**. Laut Omron sind sie „Designed Specially for Projected-plunger-type B3F…“, passend zu 12×12 B3F-4000/5000 [S33]. RS UK: **0,32 £ (5–120) / 0,304 £ (125–495)** [S34]. Günstig: Tayda A-5566 Kappe 12×12×7,3 mm grau, 0,08 $ [S39].

**Empfehlung Taster:** **Omron B3F-4050 + B32-13x0-Kappe** (REC rot B32-1380, PLAY/SHIFT schwarz B32-1310). 12×12 ist groß und für Anfänger gut lötbar (4 robuste Pins), mit 3 Mio. Zyklen. Wer einen „klickigeren“ Druckpunkt will, nimmt die **B3F-4055 (2,55 N)**. Bei 1,27 N ist der Taster für Performance angenehm leicht. Lötlehre: Die Pins im 12,5 × 5,0-mm-Raster können nicht verdreht eingesetzt werden, wenn der Footprint rechteckig ist. Trotzdem im Silkscreen markieren, welche Pins intern verbunden sind (laut Datenblatt-Anschlussbild; nicht textlich gefunden).

---

## 3. Verstärker für ein Anfänger-Kit an 5 V

### 3.1 Datenblattwerte

| Größe | **TI LM386N-1** (PDIP-8) | **Diodes PAM8403** (SOP-16) | NXP TDA7052A (DIP-8) |
|---|---|---|---|
| Versorgung (Betrieb) | **4–12 V** | 2,5–5,5 V (abs. max. 6,0 V) | 4,5–18 V |
| Abs. max. Versorgung | 15 V | 6,0 V | – |
| Ausgangsleistung | **VS = 6 V, 8 Ω, THD 10 %: 250 mW min / 325 mW typ.** Für 5 V: nicht im Datenblatt gefunden | 5 V, 8 Ω: **1,2 W min / 1,4 W typ (1 % THD)**, 1,5/1,8 W (10 %) | 6 V, 8 Ω, 10 %: 1,0 / 1,1 W |
| Verstärkung | 26 dB (Pin 1/8 offen = 20-fach), 46 dB mit 10 µF an Pin 1–8 | 24 dB typ (23–25) | 35,5 dB, per DC regelbar |
| Eingangswiderstand | **50 kΩ** | nicht direkt angegeben (intern RI ≥ 18 kΩ) | 20 kΩ typ |
| **Max. Eingangsspannung** | **± 0,4 V (abs. max.)** | −0,3 V … VDD + 0,3 V; Übersteuerung (Clipping) laut Datenblatt vermeiden, kann das IC schädigen | – |
| Ruhestrom | 4 mA typ / 8 mA max (6 V) | 16 mA typ / 20 mA max | 7 / 12 mA |
| Status | aktiv (Bürklin, RS lieferbar) | aktiv | **„No Longer Manufactured“** (element14) |
| Quellen | [S40] [S41] [S42] | [S45] | [S49] [S50] |

Weitere THT-Class-D-Bausteine: **MPS MP7720DP-LF** wird bei DigiKey als „Class D 8-PDIP“ geführt. Versorgungsbereich und Lieferstatus waren auf der Seite **nicht abrufbar** [S51]. Er ist laut Bezeichnung ein 20-W-Typ und für 5 V vermutlich ungeeignet (nicht verifiziert). Ein **für 5 V geeigneter, aktiver THT-Class-D-Verstärker wurde nicht gefunden.**

### 3.2 Optionen

| Option | Vorteile | Nachteile | Kosten |
|---|---|---|---|
| (a) PAM8403DR-H SMD, von JLCPCB vorbestückt | 1,4 W an 8 Ω, effizient, wenige Bauteile | Das Kit ist nicht mehr „reines THT“; Bestückungskosten bei JLCPCB nicht recherchiert; BTL-Ausgang (beide Lautsprecherpole aktiv, nie an GND) | LCSC C17337: ab 0,2591 $, 3.545 Lager [S46] |
| (b) **LM386N-1 im DIP-8-Sockel** | reines THT, 6 externe Bauteile, Sockel schützt vor Hitzeschäden, IC tauschbar, aktiv bei TI | nur ca. 0,2–0,3 W (Abschätzung, s. u.), Klasse AB, Ausgangs-Elko nötig | Bürklin **0,666 €** [S43]; RS UK 0,65 £ (40+) [S44] |
| (c) PAM8403-Fertigmodul mit Stiftleiste | THT-tauglich, 1,4 W | No-Name-Module, schwankende Qualität und Lieferbarkeit (Berrybase XH-M179 1,20 € **nicht lieferbar**, 25 × 16 mm, Lötpads ohne Rasterangabe [S47]; AZ-Delivery 4,99 € mit Poti, 20 × 28 mm [S48]). Für ein kommerzielles Kit ein Beschaffungsrisiko. | 1,20–4,99 € |
| (d) THT-Class-D | – | nicht gefunden (s. o.) | – |

**Empfehlung: (b) LM386N-1 mit 8-Pin-Sockel.** Für einen 40-mm-Lautsprecher auf dem Tisch reicht die Lautstärke, und das Kit bleibt komplett THT. Wer mehr Pegel braucht, bietet später eine „Pro“-Variante mit vorbestücktem PAM8403 an.

### 3.3 LM386-Schaltung (TI „Gain = 20, Minimum Parts“, Fig. 10) und Pegelanpassung

Laut TI-Datenblatt `[S40]` (Werte aus dem Abbildungstext): Eingang mit 10-kΩ-Element, **Ausgangskondensator 250 µF**, Boucherot/Zobel **0,05 µF + 10 Ω** (der Abbildungstext zeigt 0,05 µF und „10“ am Ausgang), Pin 1/8 offen (Gain 20). Der Pin-7-Bypass hat in der Abbildung keinen lesbaren Wert, in der PSRR-Messbedingung steht C_BYPASS = 10 µF. Versorgung: „It is recommended to place a capacitor to GND close to the LM386 power supply pin“, ohne Wertangabe. Eingänge sind „ground referenced“, der Ausgang biast sich selbst auf VS/2 `[S42]`.

**Konkrete Werte für das Kit**

| Ref | Wert | Funktion | Begründung |
|---|---|---|---|
| C_K | **1 µF** Keramik X7R | Koppelkondensator vom Flipper-PWM (PA7) | entfernt den DC-Mittelwert des PWM (0…3,3 V). Hochpass mit R1 + R2‖Rin ≈ 49 kΩ: f = 1/(2π·49 k·1 µ) ≈ **3,2 Hz** |
| R1 | **47 kΩ** | Spannungsteiler oben | |
| R2 | **2,2 kΩ** | Spannungsteiler unten (nach GND) | R2 ‖ Rin(50 kΩ) = 2,11 kΩ → Teiler 2,11/(47 + 2,11) = **0,043**. 3,3 Vss → **0,14 Vss** = ± 71 mV am Pin 3. Das liegt **weit unter ± 0,4 V abs. max.** (ohne Teiler wären es ± 1,65 V, das ist **unzulässig**). |
| C_F | **10 nF** Keramik | RC-Tiefpass parallel zu R2 (glättet PWM-Träger/Oberwellen) | R_Thevenin = 47 k ‖ 2,11 k ≈ 2,02 kΩ → f_g = 1/(2π·2,02 k·10 n) ≈ **7,9 kHz** (der Visaton K40 spielt laut Datenblatt bis 6 kHz) |
| — | Pin 1/8 offen | Gain 20 (26 dB) | Ausgang ≈ 0,14 Vss × 20 = **2,8 Vss** um VS/2 = 2,5 V. Bei Rechtecksignal ≈ (1,4 V)²/8 Ω ≈ **0,25 W** (Rechnung; Aussteuergrenze bei 5 V ist nicht im Datenblatt gefunden). Bei hörbarem Clipping R2 auf 1,5 kΩ senken (→ ca. 1,9 Vss). |
| C_OUT | **220 µF / 16 V** Elko | Ausgangskoppel-C (TI: 250 µF) | Hochpass mit 8 Ω: 1/(2π·8·220 µ) ≈ **90 Hz**, unkritisch, weil der Lautsprecher erst ab 350 Hz spielt |
| R_Z + C_Z | **10 Ω + 47 nF** | Zobel (TI: 10 Ω + 0,05 µF) | 47 nF ist der nächstliegende E-Reihen-Wert zu 0,05 µF |
| C_BYP | **10 µF** Elko an Pin 7 | Bypass (PSRR-Messbedingung TI: 10 µF) | |
| C_VS | **100 nF** Keramik + **100 µF** Elko an Pin 6 | Versorgungsentkopplung | TI: „capacitor … close to the power supply pin“ |
| Pin 2, 4 | GND | | |

Hinweis zur PWM: Ist das Flipper-Signal eine PWM mit hohem Träger (Duty = Amplitude), liefert der Tiefpass das Audio. Sind es Rechtecktöne, bleibt es ein Rechteck (Chiptune-Charakter). In beiden Fällen gilt die Pegelrechnung.

**Zum Vergleich PAM8403:** 24 dB ≈ 15,8-fach. Für 1,4 W an 8 Ω braucht der Ausgang 3,35 V eff., also ca. 0,21 V eff. ≈ **0,6 Vss** Eingang (Sinus). Ein 3,3-V-Rechteck übersteuert den Baustein, also braucht auch er einen Teiler von ca. 1:6–1:10.

---

## 4. Restliche Bauteile (alle THT)

| Ref | Bauteil | Hersteller / Teilenummer | Footprint / Raster (Datenblatt) | Händler / Preis | Quelle |
|---|---|---|---|---|---|
| R | Metallschicht 0,25 W, 1 % | Yageo **MFR-25FBF52-** + Wert (z. B. -10K, -470R, -47K, -2K2, -10R) | Körper **6,3 ± 0,5 × Ø 2,4 ± 0,2 mm**, Draht **Ø 0,55 ± 0,05 mm**. Raster **10,16 mm** (abgeleitet: Körper 6,3 mm plus Biegeradius; Raster selbst nicht im Datenblatt gefunden). Bohrung **0,8 mm** (Ableitung: 0,55 + 0,25). Max. Arbeitsspannung 250 V | LCSC C1519255 (10 k): ab **0,0095 $**, 6.400 Lager | [S52] [S53] |
| C 100 nF | Keramik X7R 50 V | Vishay **K104K15X7RF53L2** (Schüttgut) | **RM 2,5 mm**, Körper 4 × 2,6 × 4 mm, Draht Ø 0,5 mm (Serie). Code: letzte Ziffer 2 = 2,5 mm, 5 = 5,0 mm | Farnell BE: **0,106 € (10+) / 0,0869 € (100+)**, 161.718 Lager | [S54] [S55] |
| C 10 nF | Keramik X7R 50 V | Vishay **K103K15X7RF53L2** | RM 2,5 (gleicher Code) | Preis nicht gefunden | [S55] |
| C 47 nF | Keramik X7R 50 V (Zobel) | Vishay **K473K15X7RF53L2** | RM 2,5 (gleicher Code) | Preis nicht gefunden (nur DigiKey-Suchtreffer) | [S58] |
| C 1 µF | Keramik X7R 50 V (Koppel-C) | Vishay **K105M20X7RF53L2** | RM 2,5 (Code „L2“) | Preis nicht gefunden (nur DigiKey-Suchtreffer) | [S57] |
| C 220 µF | Elko 16 V, 105 °C, 5000 h | Panasonic **EEU-FR1C221** | **Ø 6,3 × 11,2 mm, RM 2,5 mm** | RS UK: 0,155 £ (25er-Pack) / 0,135 £ (200+) | [S59] |
| C 100 µF | Elko 16 V | Panasonic **EEU-FR1C101** | **Ø 5 × 11 mm, RM 2,0 mm** | LCSC C278532: ab 0,053 $, **nicht auf Lager** | [S60] |
| C 10 µF | Elko 50 V | Panasonic **EEU-FR1H100** | **Ø 5 × 11 mm, RM 2,0 mm** | Bürklin: **0,345 € (1) / 0,152 € (50) / 0,127 € (250)**, 2.889 Lager | [S61] |
| (nicht nehmen) | Nichicon UVR1C101MDD | — | — | **End of Life**, Abkündigung | [S62] |
| LED1 PWR | 3 mm grün diffus | Kingbright **L-7104SGD** | 3 mm (T-1). Vf **2,2 V typ / 2,5 V max @ 20 mA**, IF max 25 mA. Pinabstand nicht im Datenblatt gefunden (Zeichnung) | RS BE: **0,222 € (100er-Pack)** | [S63] [S64] |
| LED2 REC | 3 mm rot diffus | Kingbright **L-7104ID** | Vf **1,9 V typ / 2,3 V max @ 10 mA**, IF max 30 mA | RS IE: **0,217 € (100er-Pack)** | [S65] [S66] |
| (Option) | 3 mm rot Low-Current | Kingbright L-7104LID („Low current operating IF=2mA“) | Vf 2,5 V | RS IE 0,172 € | [S67] |
| J1 | Stiftleiste 1×8, 90°, RM 2,54 | Würth **61300811021** (WR-PHD) | Stecklänge **6 mm**, Lötstift **3 mm**, Stift 0,64 mm, **Bohrung Ø 1,1 ± 0,2 mm**, vergoldet | RS UK: **0,69 £ (5–95) / 0,364 £ (100–370)**, 445 Lager | [S68] [S69] |
| J2 | Stiftleiste 1×10, 90° | Würth **61301011021** | wie J1 | Bürklin: **1,40 € (1) / 1,27 € (50) / 1,17 € (150)** | [S70] [S69] |
| J3 | Schraubklemme 2-pol. RM 5,08 | Phoenix Contact **MKDS 1,5/ 2-5,08 (1715721)** | RM 5,08, B 10,16 × H 17,3 mm, Leiter 0,14–2,5 mm². Bohrung: nicht gefunden (Erfahrungswert 1,3 mm, gegen das Phoenix-PDF prüfen) | Bürklin: **1,02 € (1) / 0,77 € (100)** | [S71] |
| LS1 | Lautsprecher 8 Ω, 40 mm | Visaton **K 40 – 8 Ω** | Ø 40 mm, Einbauloch 36,5 mm, 1 W Nenn / 2 W max, 350–6000 Hz, 83 dB (1 W/1 m), 10 g. Anschluss: nicht gefunden | Bürklin: **5,25 € (1)** | [S72] [S73] |
| Knöpfe | siehe 1.5 | Tayda A-5371 | Ø 10 × 8 mm | 0,55 $ | [S74] |
| IC-Sockel | DIP-8, 7,62 mm | TE **1-2199298-2** oder Tayda A-001 | **Reihenabstand 7,62 mm**, Raster 2,54 mm | Tayda: **0,028 $ (50) / 0,026 $ (100)** | [S77] [S78] |
| Abstandsbolzen | M2, 10 mm, Innen/Innen, Messing, SW 4 | Würth **970100244** | passt zu Bohrung 2,2 mm (M2) | Bürklin: **0,62 € (1) / 0,44 € (100)** | [S79] |

**LED-Vorwiderstände (3,3 V, Ziel 2–3 mA):**
- Grün (PWR an 3V3): R = (3,3 − 2,2 V)/2 mA = 550 Ω → **560 Ω ≈ 1,96 mA**. Mit 470 Ω sind es 2,34 mA.
- Rot (REC an GPIO): R = (3,3 − 1,9 V)/3 mA ≈ 467 Ω → **470 Ω ≈ 2,98 mA**. Das ist weit unter 20 mA pro Pin [S1].
- **Kit-Tipp:** Für beide LEDs **470 Ω** nehmen (2,3 bzw. 3,0 mA). Ein Wert weniger heißt weniger Verwechslungsgefahr. Vf bei 2–3 mA liegt etwas unter dem Datenblatt-Prüfstrom, der Strom wird also leicht höher als gerechnet.

---

## 5. Footprint-Geometrie aller gewählten THT-Teile (für die Layout-Umstellung)

| Bauteil | Pin-Positionen (relativ) | Bohrung | Umriss / Höhe | Sicherheit / Quelle |
|---|---|---|---|---|
| Poti Alps RK09L1140A2U / 9-mm-Familie | 3 Pins in Reihe, **2,5 mm** Raster (0 / 2,5 / 5,0). 2 Laschen ca. **7,0 mm** hinter der Pinreihe, ca. **10,6 mm** auseinander, symmetrisch zur Mittelpin-Achse | Pins **Ø 1,0**; Laschen-Langloch ca. **1,8 × 2,2** | Breite 9,5–9,8 mm, Tiefe ca. 10,6–11,6 mm (Song Huei: 11,6) | Pinraster gesichert [S6] [S24]; Laschen aus Zeichnungstext [S3] [S18], **mit Muster prüfen**. KiCad `Potentiometer_Alps_RK09L_Single_Vertical` + Issue #2544 beachten [S26] [S27] |
| Taster Omron B3F-4050 | 4 Pins im Rechteck **12,5 × 5,0 mm** | **4 × Ø 1,2 ± 0,05** (+ ggf. 2 × Ø 1,8 Positionierzapfen) | 12 × 12 mm, Höhe 7,3 mm (mit Kappe B32-1300: 12 × 12 mm Kappe) | Zeichnungstext [S30], Höhe [S31]. **Pinzahl (4 oder 5) am Muster prüfen** |
| LM386N-1 + Sockel | 2 × 4 Pins, **2,54 mm** Raster, **7,62 mm** Reihenabstand | nicht im Datenblatt gefunden (KiCad-Standard `DIP-8_W7.62mm` verwenden) | PDIP-Körper 9,60 × 6,35 mm | [S42] [S77] [S78] |
| Widerstand MFR-25 | 2 Pins, **10,16 mm** (abgeleitet) | 0,8 mm (abgeleitet aus Draht Ø 0,55) | 6,3 × Ø 2,4 mm | [S52] |
| Keramik-C Vishay K…15/20…53L2 | 2 Pins, **2,5 mm** | nicht gefunden (Draht Ø 0,5 → 0,8 mm empfohlen, abgeleitet) | 4 × 2,6 × 4 mm (Größe 15) | [S54] [S55] |
| Elko 220 µF EEU-FR1C221 | 2 Pins, **2,5 mm** | nicht gefunden (0,8 mm üblich) | Ø 6,3, H 11,2 | [S59] |
| Elko 100 µF / 10 µF EEU-FR1C101 / -1H100 | 2 Pins, **2,0 mm** | nicht gefunden | Ø 5, H 11 | [S60] [S61] |
| LED 3 mm | 2 Pins; Raster nicht im Datenblatt-Text gefunden (Zeichnung). KiCad `LED_D3.0mm` (2,54 mm) mit Muster abgleichen | – | Linse 3 × 4,6 mm (L-7104ID) | [S65] |
| Stiftleiste WR-PHD 90° 1×8 / 1×10 | n Pins, **2,54 mm** | **Ø 1,1 ± 0,2** | Stecklänge 6 mm, Lötstift 3 mm, Stift 0,64 mm | [S68] [S69] |
| Schraubklemme MKDS 1,5/2-5,08 | 2 Pins, **5,08 mm** | nicht gefunden (Phoenix-PDF nicht abrufbar) | 10,16 × 17,3 mm (B × H) | [S71] |
| Montagelöcher | M2-Bohrung **2,2 mm** (Vorgabe) | 2,2 mm | Bolzen SW 4 → Freifläche Ø ≥ 4,6 mm um das Loch | [S79] |

---

## 6. Review

### 6.1 Anfänger-Löten
| Thema | Bewertung / Maßnahme |
|---|---|
| Pinabstände | Alles ≥ 2,0 mm. Der LM386 im Sockel (2,54 mm) und die Stiftleisten sind die engsten Lötstellen. **Ok.** Achtung: **Potis haben 2,5 mm, nicht 2,54 mm**. Im Footprint exakt übernehmen. |
| Polarität | Elkos (3 Stück: 220 µ, 100 µ, 10 µ), LEDs (2), IC-Sockel/LM386 (Kerbe). Silkscreen: „+“ am Elko-Pad, quadratisches Pad = Anode bzw. Elko-Plus, Kerbe am Sockel zeichnen. |
| Verwechslungsgefahr | 8 Widerstände mit 5 Werten (10 k, 470, 47 k, 2,2 k, 10 Ω). Pull-ups und Teiler über die Bestückungsreihenfolge gruppieren und in Tütchen beschriften. Keramik-Cs 100 n / 10 n / 47 n / 1 µ sehen gleich aus und tragen nur kleine Aufdrucke (104/103/473/105): **nach Wert getrennt verpacken**. Die gleichen Vorwiderstände (470 Ω) für beide LEDs sparen einen Wert. |
| Hitze | LM386 **nur über den Sockel**. Potis: Kunststoffgehäuse, Lötstellen kurz halten. Laschen brauchen mehr Wärme (große Pads). Taster: Omron gibt Lötbedingungen an (nicht ausgewertet). |
| Mechanik | Poti-Laschen verlöten. Die Stiftleiste zuerst nur an je einem Pin heften, am Flipper ausrichten, dann fertig löten. |

### 6.2 Elektrik / Strombudget
| Schiene | Verbraucher | Strom (Rechnung) | Limit [S1] |
|---|---|---|---|
| 3V3 (Pin 9) | 4 Potis 10 k: 4 × 0,33 mA = 1,32 mA. Pull-ups (gedrückt): ≤ 0,99 mA. PWR-LED ≈ 2,3 mA | **≈ 4,6 mA** | 1,2 A |
| GPIO REC-LED | 3,0 mA | 3 mA | 20 mA/Pin |
| 5V (Pin 1) LM386 | Ruhestrom 4 mA typ (6 V). Bei ca. 0,2 W an 8 Ω: Spitzenstrom 0,22 A, Mittelwert ≈ 0,07 A (Klasse-AB-Abschätzung) | **≈ 0,1 A** | 1,2 A, gesamt ≤ 5 W |
| 5V bei PAM8403 (Vergleich) | 1,4 W / 0,9 Wirkungsgrad / 5 V | **≈ 0,31 A** | 1,2 A |

Alles mit großer Reserve. Hinweise: (1) 3V3 fällt beim microSD-Mount kurz aus. Die App sollte unplausible ADC-Werte in dieser Zeit verwerfen. (2) Kein Signal über 3,3 V an GPIO. (3) Der Ausgangs-Elko des LM386 verhindert DC am Lautsprecher.

### 6.3 Lieferbarkeit / Abkündigung
- **Nichicon UVR: EOL** [S62]. Deshalb Panasonic EEU-FR gewählt.
- **TDA7052A: nicht mehr gefertigt** [S50].
- Alps RK09K1130A5R: LCSC ohne Lager [S5]. RK09L: Mouser 210 Stück, 20 Wochen [S9]. **Für die Serie rechtzeitig Rahmenbestellung oder Second Source (Alpha RD901F)** einplanen.
- PAM8403-Module: No-Name, Berrybase nicht lieferbar [S47].
- Panasonic EEU-FR1C101: LCSC ohne Lager [S60], weitere Quelle nötig (Mouser/DigiKey nicht geprüft).

### 6.4 Kosten pro Kit (Top-Variante: RK09L + B3F-4050 + LM386, ohne Platine)

| Pos. | Anz. | Preis/Stk @1 (EUR) | Preis/Stk @100 Kits (EUR) |
|---|---|---|---|
| Poti RK09L1140A2U | 4 | 2,19 | 1,52 |
| Knopf Tayda A-5371 | 4 | 0,49 | 0,49 |
| Taster B3F-4050 | 3 | 0,18 (5er-Mindestmenge) | 0,12 (150+) |
| Kappe B32-13x0 | 3 | 0,38 | 0,36 |
| LED grün / rot | 1 + 1 | 0,22 / 0,22 (100er-Pack) | 0,22 / 0,22 |
| Widerstände MFR-25 | 8 | 0,0085 (LCSC-Preis des 10-k-Werts, für alle Werte angesetzt; andere Werte nicht geprüft) | 0,0085 |
| C 100 nF | 2 | 0,106 | 0,087 |
| C 1 µF / 10 nF / 47 nF | je 1 | **Preis nicht gefunden** (nicht in der Summe) | – |
| Elko 220 µF / 100 µF / 10 µF | je 1 | 0,18 / 0,05 / 0,35 | 0,16 / 0,05 / 0,15 |
| LM386N-1 | 1 | 0,67 | 0,67 |
| DIP-8-Sockel | 1 | 0,03 | 0,02 |
| Stiftleiste 1×8 / 1×10 | 1 + 1 | 0,82 / 1,40 | 0,43 / 1,27 |
| Schraubklemme | 1 | 1,02 | 0,77 |
| Lautsprecher K40 | 1 | 5,25 | 5,25 (keine Staffel gefunden) |
| Abstandsbolzen M2 (Annahme 4 Löcher; Schrauben nicht recherchiert) | 4 | 0,62 | 0,44 |
| **Summe pro Kit** | | **≈ 25,38 €** | **≈ 20,74 €** (→ 100 Kits ≈ 2.074 €) |
| davon ohne Lautsprecher + Bolzen | | ≈ 17,65 € | ≈ 13,73 € |
| Variante Poti Alpha RD901F (Tayda) | | ≈ 20,94 € | ≈ 16,30 € |
| Variante Poti Bourns PTV09A (Farnell) | | ≈ 20,02 € | ≈ 16,90 € |

Gemischte Händler und Mindestmengen (RS-LEDs nur im 100er-Pack, LCSC 5er) bedeuten, dass Stückpreis „@1“ nicht „Bestellwert für 1 Kit“ ist. Versand, Zoll und MwSt-Behandlung sind uneinheitlich: Bürklin-Preise laut Seite inkl. MwSt, RS/Farnell exkl. MwSt.

---

## 7. Steckbrett-Prototyp

| Teil | Empfehlung | Preis | Quelle |
|---|---|---|---|
| Breadboard | BusBoard **BB830** (830 Kontakte) | Mouser EU **9,00 €** (1), 8,56 € (10) | [S80] |
| Kabel Flipper → Breadboard | Der Flipper hat eine **Buchsenleiste**, also **Male-Male-Dupont-Jumper**, 20 cm, 2,54 mm. Z. B. AZ-Delivery 40 Stück | 3,19 € (zurzeit ausverkauft) | [S81] |
| Potis | Adafruit **4133** (10 k lin, Griffknopf integriert, **2,54 mm Pinabstand, breadboard-tauglich**) oder Bourns **3386P-1-103LF** (Trimmer, von oben einstellbar, 9,53 × 9,53 × 4,83 mm; Pinlage nicht angegeben) | 0,91 £ (CoolComponents) / 1,20 € (RS AT) | [S82] [S83] |
| Haptik-Test | je 1 Muster RK09L1140A2U, RD901F, PTV09A **auf Lochraster** löten (2,5-mm-Pins passen nicht ins 2,54-mm-Breadboard) | s. Abschn. 1 | – |
| Taster | Tayda 6×6 (A-5128, 7,5 mm) 0,04 $ oder Omron B3F-1000 (ab 0,098 $). 12×12 B3F-4050 (12,5 × 5-mm-Raster) nur auf Lochraster | s. Abschn. 2 | [S39] [S36] |
| LEDs, Widerstände, Cs | wie BOM (alle THT, breadboard-tauglich) | s. Abschn. 4 | |
| Verstärker | **LM386N-1** (DIP-8 über die Mittelrille) + 220 µF + 10 Ω/47 nF + 10 µF. Alternativ PAM8403-Modul zum A/B-Vergleich der Lautstärke | 0,67 € / 1,20–4,99 € | [S43] [S47] [S48] |
| Lautsprecher | Visaton K40 8 Ω, Litzen anlöten | 5,25 € | [S72] |
| Messtechnik | Multimeter: 5 V an Pin 1 nach „5V on GPIO = ON“ prüfen, VS/2 ≈ 2,5 V am LM386-Ausgang (Pin 5, vor dem Elko), Ruhestrom. Oszilloskop (falls vorhanden): PWM an PA7, Signal nach dem Tiefpass (Soll: ≈ 0,14 Vss), Clipping am Ausgang. Konkrete Messgeräte wurden nicht recherchiert. | – | |

**Verdrahtungstabelle Prototyp**

| Flipper-Pin | Signal | → Bauteil / Netz |
|---|---|---|
| 1 | 5V | LM386 Pin 6, 100 nF + 100 µF nach GND. **Vorher: Flipper > GPIO > „5V on GPIO“ = ON** [S1] |
| 2 | PA7 | **Audio-PWM** → C_K 1 µF → R1 47 k → Knoten → LM386 Pin 3. Am Knoten: R2 2,2 k ‖ C_F 10 nF nach GND |
| 3 | PA6 | Schleifer Poti 1 |
| 4 | PA4 | Taster SHIFT gegen GND, 10 k Pull-up nach 3V3 |
| 5 | PB3 | Taster REC gegen GND, 10 k Pull-up nach 3V3 |
| 6 | PB2 | Taster PLAY gegen GND, 10 k Pull-up nach 3V3 |
| 7 | PC3 | Schleifer Poti 2 |
| 8 | GND | Masseschiene (−) |
| 9 | 3V3 | Plusschiene (+3V3): Poti-Enden „oben“, Pull-ups, PWR-LED über 470 Ω |
| 11 | GND | Masseschiene |
| 15 | PC1 | Schleifer Poti 3 |
| 16 | PC0 | Schleifer Poti 4. **Nicht für Audio verwenden, kein HAL-PWM** [S84] |
| 17 | PB14 | 470 Ω → LED rot (Anode), Kathode → GND |
| 18 | GND | Masseschiene |
| — | — | LM386: Pin 2 + 4 → GND; Pin 5 → 220 µF (+) → Lautsprecher → GND; Pin 5 → 10 Ω → 47 nF → GND; Pin 7 → 10 µF (+) → GND; Pin 1/8 offen |
| — | — | Poti-Enden: oben 3V3, unten GND (alle 4) |

Falls die bestehende App noch PB3 als ADC (Release) und PC0 als Audio nutzt: Beides ändern (PB3 ohne ADC, PC0 ohne HAL-PWM, siehe Abschnitt 0).

---

## 8. Zusammenfassung Empfehlung

| Funktion | Wahl | Alternative |
|---|---|---|
| Poti | **Alps RK09L1140A2U** (Metallachse, 2–25 mN·m, 15k Zyklen) | Alpha RD901F-40-15F-B10K (20–250 gf·cm, Tayda 1,21 $); Budget Bourns PTV09A-4020F-B103 |
| Knopf | Tayda A-5371 Alu-D Ø 10 mm | Thonk Stubby T18 (für RD901F-15R1) |
| Taster | **Omron B3F-4050** + B32-1310/-1380 | B3F-4055 (2,55 N), 6×6 B3F-1002 (1,47 N) |
| Verstärker | **TI LM386N-1 + DIP-8-Sockel** | PAM8403 vorbestückt (Pro-Variante) |
| Audio-Pin | **PA7 (Pin 2)** | PA4 (Pin 4) |

---

## 9. Quellenverzeichnis

- [S1] Flipper Docs GPIO: https://docs.flipper.net/zero/gpio-and-modules
- [S2] Alps RK09K/RK09D Serie: https://www.electronshik.ru/pdf/r/RK09K_RK09D.pdf
- [S3] Alps RK09K (alldatasheet HTML): https://html.alldatasheet.net/html-pdf/328812/ALPS/RK09K1130A5R/208/2/RK09K1130A5R.html
- [S4] Alps RK09K/D Spezifikation: https://manualmachine.com/datasheet/rk09d1130a1l/27850073-specification
- [S5] LCSC RK09K1130A5R: https://www.lcsc.com/product-detail/C209779.html
- [S6] Bürklin RK09K113 10K LIN: https://buerklin.com/en/p/alps/potentiometers/rk09k113-10k-lin/68E8620
- [S7] Alps RK09L Datenblatt: https://tencell.com/product_images/Datasheets/RK09L%20Series%20Datasheet.pdf
- [S8] Alps RK09L (elecfans): https://pdf.elecfans.com/ALPS/RK09L1120A69.html
- [S9] Mouser RK09L1140A2U: https://www.mouser.com/en/ProductDetail/688-RK09L1140A2U
- [S10] RS RK09L1140A2U: https://kr.rs-online.com/web/p/potentiometers/7293423
- [S11] Alpha RD901F-40 Spezifikation: https://www.taydaelectronics.com/datasheets/files/SP26020021_RD901F-40-15R1-B10K-0CD-1.pdf
- [S12] Tayda RD901F-40-15F-B10K: https://www.taydaelectronics.com/10k-ohm-linear-taper-potentiometer-d-shaft-pcb-9mm.html
- [S13] Thonk Alpha 9 mm vertikal T18: https://www.thonk.co.uk/shop/alpha-9mm-pots-vertical-t18/
- [S14] Alpha RV09 Datenblatt: https://static.chipdip.ru/lib/265/DOC029265854.pdf
- [S15] Mouser RV09AF-40-20K-B10K: https://www.mouser.fr/ProductDetail/317-2090F-10K
- [S16] Jameco RV09AF-40-20K-B10K: https://www.jameco.com/z/RV09AF-40-20K-B10K-Taiwan-Alpha-9mm-Linear-Taper-Potentiometer-10K-Ohm-50mW-20-20mm-Long-Vertical-Knurled-Shaft_2272207.html
- [S17] Bourns PTV09: https://www.bourns.com/data/global/pdfs/PTV09.pdf
- [S18] Bourns PTV09 (HTML, Layouts/Bestellschlüssel): https://datasheetq.com/pdf-html/925721/Bourns/1page/PTV09A-7030F-C203.html
- [S19] Farnell PTV09A-4020U-B103: https://uk.farnell.com/bourns/ptv09a-4020u-b103/pot-rotary-10kohm-9mm-20/dp/2519610
- [S20] LCSC PTV09A-4020F-B103: https://www.lcsc.com/product-detail/C5848782.html
- [S21] Bourns PTV111: https://www.bourns.com/PDFs/ptv111.pdf
- [S22] element14 PTV111-3415A-B103: https://au.element14.com/bourns/ptv111-3415a-b103/pot-rotary-10kohm-15mm-20/dp/2469529
- [S23] Song Huei R0904N (Thonk): https://www.thonk.co.uk/wp-content/uploads/2014/10/R0904N_Thonk.pdf
- [S24] Song Huei 9 mm (amplifiedparts): https://www.amplifiedparts.com/products/potentiometer-song-huei-linear-9mm-tall
- [S25] Tayda RV9012NO 10k: https://www.taydaelectronics.com/tayda-10k-ohm-linear-taper-potentiometer-round-knurled-plastic-shaft-pcb-9mm.html
- [S26] KiCad Potentiometer_THT: https://kicad.github.io/footprints/Potentiometer_THT
- [S27] KiCad-Issue #2544: https://gitlab.com/kicad/libraries/kicad-footprints/-/issues/2544
- [S28] Omron B3F Kennwerte: https://www.manualslib.com/manual/497136/Omron-B3f.html?page=3
- [S29] Omron B3F 6×6-Maße: https://www.manualsdir.com/manuals/204491/omron-b3f.html?page=4
- [S30] Omron B3F 12×12-Maße: https://www.manualsdir.com/manuals/204491/omron-b3f.html?page=6
- [S31] LCSC B3F-4050: https://www.lcsc.com/product-detail/C86707.html
- [S32] Rapid B3F-4050: https://www.rapidonline.com/omron-tactile-pcb-switch-b3f-4050-12x12-projected-78-0288
- [S33] Omron B32 Kappen: https://www.mouser.com/datasheet/2/307/en-b32-13586.pdf
- [S34] RS B32-1310: https://uk.rs-online.com/web/p/tactile-switch-caps/7944058?gb=s
- [S35] Bürklin B3F-4000: https://buerklin.com/en/p/omron/tactile-switches/b3f-4000/13G7560
- [S36] LCSC B3F-1000: https://www.lcsc.com/product-detail/C93157.html
- [S37] E-Switch TL1105: https://pccomponents.com/datasheets/ESWIT-TL1105.PDF
- [S38] TL1105JAF160R1RBLK: https://www.mouser.com/datasheet/3/315/1/TL1105JAF160R1RBLK.pdf
- [S39] Tayda Tact-Switches: https://www.taydaelectronics.com/electromechanical/switches-key-pad/tact-switch.html
- [S40] TI LM386 (DigiKey HTML): https://www.digikey.at/htmldatasheets/production/3514971/0/0/1/lm386.html
- [S41] LM386 PDF: https://www.mikrocontroller.net/attachment/257760/LM386.pdf
- [S42] TI LM386 Document Viewer: https://ti.com/document-viewer/LM386/datasheet/GUID-63A59BFA-26D6-4A0A-A81D-BC615DB2E710.html
- [S43] Bürklin LM386N-1/NOPB: https://www.buerklin.com/en/p/texas-instruments/audio-ics/lm386n-1-nopb/70S1304
- [S44] RS LM386N-1/NOPB: https://uk.rs-online.com/web/p/audio-amplifier-ics/2264809 (die Spezifikationsangaben dieser Seite, z. B. „12 V min“, widersprechen TI und sind ignoriert; nur der Preis wurde übernommen)
- [S45] PAM8403 Datenblatt (DigiKey HTML): https://www.digikey.at/htmldatasheets/production/1282044/0/0/1/pam8403dr-h.html
- [S46] LCSC PAM8403DR-H: https://lcsc.com/product-detail/Audio-Power-OpAmps_Diodes-Incorporated_PAM8403DR_Diodes-Incorporated-PAM8403DR_C17337.html
- [S47] Berrybase PAM8403-Modul: https://www.berrybase.de/pam8403-class-d-mini-verstaerkermodul-2x-3w
- [S48] AZ-Delivery PAM8403: https://www.az-delivery.de/en/products/pam8403-digitaler-mini-audio-verstarker-2x-3-watt-dc-5v-leistungsverstarkerplatine-mit-potentiometer-fur-diy-lautsprecher-und-kopfhorer-inklusive-ebook
- [S49] TDA7052A: https://faculty.weber.edu/fonbrown/EE3710/datasheets/TDA7052A.pdf
- [S50] element14 TDA7052A/N2: https://sg.element14.com/nxp/tda7052a-n2/ic-amp-audio-vol-control-1w/dp/526198
- [S51] DigiKey MP7720DP-LF: https://www.digikey.com.mx/en/products/detail/monolithic-power-systems-inc/MP7720DP-LF/5292744
- [S52] Yageo MFR: https://www.pdp8online.com/mfm/board/datasheets/Yageo_MFR.pdf
- [S53] LCSC MFR-25FBF52-10K: https://www.lcsc.com/product-detail/C1519255.html
- [S54] Farnell K104K15X7RF53L2: https://be.farnell.com/vishay/k104k15x7rf53l2/cap-0-1-f-50v-10-x7r/dp/1141775
- [S55] Vishay K-Serie Bestellschlüssel: https://ru.elcodis.com/parts/4205189/K103K15X7RF5TL2_p2.html
- [S56] Farnell K104K15X7RF5TL2: https://ie.farnell.com/vishay/k104k15x7rf5tl2/cap-0-1-f-50v-10-x7r/dp/2860097
- [S57] DigiKey K105M20X7RF53L2 (nur Suchtreffer): https://www.digikey.de/en/products/detail/vishay-beyschlag-draloric-bc-components/K105M20X7RF53L2/2820556
- [S58] DigiKey K473K15X7RF53L2 (nur Suchtreffer): https://www.digikey.de/en/products/detail/vishay-beyschlag-draloric-bc-components/K473K15X7RF53L2/2823278
- [S59] RS EEU-FR1C221: https://uk.rs-online.com/web/p/aluminium-capacitors/9232758
- [S60] LCSC EEU-FR1C101: https://lcsc.com/product-detail/Aluminum-Electrolytic-Capacitors-Leaded_PANASONIC-EEUFR1C101_C278532.html
- [S61] Bürklin EEU-FR1H100: https://www.buerklin.com/en/p/panasonic/electrolytic-capacitors/eeufr1h100/38D2828
- [S62] Mouser UVR1C101MDD (EOL): https://www.mouser.ca/ProductDetail/647-UVR1C101MDD
- [S63] RS L-7104SGD: https://befr.rs-online.com/web/p/leds/6192852
- [S64] Kingbright L-7104SGD Datenblatt: https://vikiwat.com/userfiles/productimages/142888/files/142888.pdf
- [S65] RS L-7104ID: https://ie.rs-online.com/web/p/leds/6192644
- [S66] Kingbright L-7104ID Datenblatt: https://docs.rs-online.com/eb11/0900766b81385120.pdf
- [S67] RS L-7104LID: https://ie.rs-online.com/web/p/leds/8609829
- [S68] RS Würth 61300811021: https://uk.rs-online.com/web/p/pcb-headers/8281673
- [S69] Würth WR-PHD 90° Datenblatt: https://docs.rs-online.com/b362/0900766b81346517.pdf
- [S70] Bürklin Würth 61301011021: https://www.buerklin.com/en/p/wuerth-elektronik-eisos/pcb-connection-systems/61301011021/56F8198
- [S71] Bürklin Phoenix 1715721: https://www.buerklin.com/en/p/phoenix-contact/pcb-terminal-blocks/1715721/63P4164
- [S72] Bürklin Visaton K40 8 Ω: https://www.buerklin.com/en/p/visaton/acoustic-signal-transmitters/k40-8-ohm/38M540
- [S73] Visaton K40 Datenblatt: https://www.mouser.com/datasheet/2/700/k40_8-1285079.pdf
- [S74] Tayda Alu-D-Knopf: https://www.taydaelectronics.com/aluminum-d-shaft-knob-3010-black.html
- [S75] Tayda Knopf 12×12: https://www.taydaelectronics.com/black-control-knob-12x12mm-shaft-hole-6x18t.html
- [S76] Thonk Stubby T18: https://www.thonk.co.uk/shop/stubby-knobs-t18/
- [S77] Tayda DIP-8-Sockel: https://www.taydaelectronics.com/8-pin-dip-ic-socket-adaptor-solder-type.html?qty=1
- [S78] DigiKey TE 1-2199298-2: https://www.digikey.at/en/products/detail/te-connectivity-amp-connectors/1-2199298-2/5022039
- [S79] Bürklin Würth 970100244: https://www.buerklin.com/en/p/wuerth-elektronik-eisos/spacer-bolts/970100244/18H9113
- [S80] Mouser BB830: https://eu.mouser.com/ProductDetail/854-BB830
- [S81] AZ-Delivery Jumper M-M: https://www.az-delivery.de/en/products/40-stk-jumper-wire-male-to-male-20-zentimeter
- [S82] Adafruit 4133 (CoolComponents): https://coolcomponents.co.uk/products/potentiometer-with-built-in-knob-10k-ohm-id-4133
- [S83] RS Bourns 3386P-1-103LF: https://at.rs-online.com/web/p/trimmerpotentiometer/5222693
- [S84] Flipper furi_hal_pwm.h: https://developer.flipper.net/flipperzero/doxygen/furi__hal__pwm_8h.html
- [S85] Flipper GPIO/ADC-Tabelle (furi_hal_resources.c): https://code.popov.link/mirrors/unleashed-firmware/src/commit/4b9b1769f77ab4ac2da65ab8289c8daaae8219ec/targets/f18/furi_hal/furi_hal_resources.c
- [S86] Wechselkurse: https://www.poundsterlinglive.com/history/EUR-USD-2026 und https://www.poundsterlinglive.com/history/GBP-EUR-2026
- [S87] amplifiedparts Alpha 9 mm vertikal D-Achse (mit Gewindebuchse, 12 mm breit; nicht gewählt): https://www.amplifiedparts.com/node/46254
