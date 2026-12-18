# Bestellpaket Leiterplatten – Music Studio Shield Rev 2.5 und Theremin-Add-on Rev 1.0

Stand: 25.11.2026 (Shield-Daten neu, siehe Abschnitt 5a). Preise: Kalkulatoren vom 12.11.2026 bzw. AISLER-Preisformel (Quellen in `LEITERPLATTEN_ANBIETER.md`, Abschnitt 0b).
Bestellen und bezahlen musst du selbst. Die Warenkörbe sind vorbereitet (Abschnitt 1a), bestellt ist noch nichts.

## 1. Hochzuladende Dateien

| Platine | Datei | Inhalt |
|---|---|---|
| Shield Rev 2.5, 70 × 56 mm | `music_shield_rev2_5_gerber.zip` (25.11.2026, erzeugt mit **KiCad 10.0.8**) | F_Cu, B_Cu, F_Mask, B_Mask, F_Silkscreen, Edge_Cuts, PTH.drl, NPTH.drl (Gerber, Excellon) |
| Theremin-Add-on Rev 1.0, 70 × 38 mm | `theremin_addon_rev1_0_gerber.zip` (12.11.2026, eigener Exporter) | gleiche Lagen |

Auf dem PC liegen sie unter `Documents\music_shield\hardware\fertigung\`.
Bitte die ZIP-Dateien hochladen, nicht die `.kicad_pcb`.
- Shield: Die `.kicad_pcb` besteht den KiCad-DRC (0 Fehler). Die ZIP wurde daraus mit KiCad erzeugt.
- Theremin: Die `.kicad_pcb` ist unvollständig (8 kurze Verbindungsstücke zur Padmitte fehlen, die erst `gerber_export.py` ergänzt). Für das Theremin gilt nur die ZIP.

## 1a. Vorbereitete Warenkörbe (07./08.12.2026, im Brave-Browser, noch nicht bestellt)

| Händler | Inhalt | Betrag | Lieferung | Hinweis |
|---|---|---|---|---|
| **AISLER** (Projekt GPFZHZUP) – **am 08.12.2026 bestellt** (Bestellung 2026-14035, laut Bestätigungsseite im Browser) | 12 Platinen Shield Rev 2.5, Beautiful Boards, 1,6 mm, HASL bleifrei, 35 µm, grün/weiß, **Blitz-Service** | 82,51 € netto / **98,19 € brutto** | Versand voraussichtlich **09.12.2026** | Ohne Blitz-Service erst am 05.01.2027, also zu spät. Bestellen geht nur mit AISLER-Konto. |
| **DigiKey** (Web-Kennung **380399462**) | 27 Positionen für **12 Sätze**, ohne Potis, Knöpfe und CHAOS-Taster (Liste: `hardware/bauteile/digikey_warenkorb_shield.csv`) | **162,46 €** (zzgl. MwSt.) | alles sofort lieferbar | 47 kΩ als `13-MFR-25FRF52-47KCT-ND` (lagernd), weil `MFR-25FBF52-47K-ND` erst im Februar 2027 kommt. Staffelpreise: 1 kΩ, 470 Ω und schwarze Kappen je 25 Stück, Abstandsbolzen 50 Stück (jeweils billiger als die genaue Menge). Der alte Warenkorb 380398055 (10 Sätze) ist nicht mehr gültig. |
| **TME** (Gast-Warenkorb, Bestellnummer 36143885, angelegt 08.12.2026) | 48 × Alps RK09L1140A2U, 48 × Drehknopf SR Passives **GC6D-12X4.5D** (weiße Strichmarke), 12 × Omron B3F-1050, 100 × Schraube M2 × 5 Bossard B2X5/BN660 (Liste mit Links: `hardware/bauteile/tme_warenkorb_shield.csv`) | 60,96 € + 24,72 € + 2,40 € + 2,16 € = **90,24 €** + 7,90 € Versand = **98,14 € netto** (116,79 € brutto laut TME) | alles lagernd, DHL Paket 1–2 Werktage | **Ersetzt Mouser (Entscheidung 08.12.2026).** Als Gast zeigt TME einen **2-Stunden-Countdown**, der bei jeder Aktivität neu startet; ohne Aktivität ist der Warenkorb danach weg. Dann die 4 Positionen über die Links in der CSV neu einlegen (Quick Buy geht nur mit Konto). **Wer sich während des Einkaufs bei TME anmeldet, verliert den Gast-Warenkorb.** Als Gast nur Online-Vorkasse (z. B. PayPal). Die Potis sind bei DigiKey erst ab 28.12.2026 lieferbar. **CHAOS-Taster B3F-1050 statt B3F-1052:** gleiche Bauform und Kappe B32-1030, 1,0 N statt 1,47 N; B3F-1052 wäre erst ab 17.12.2026 lieferbar. |
| ~~Mouser~~ | am 08.12.2026 geleert. Ersatzliste mit Davies 1221-J: `hardware/bauteile/mouser_ersatzliste.csv` | – | – | Nur nötig, falls der TME-Knopf beim Prototyp nicht passt (Davies 1221-J: Ø 12 mm, Höhe 14 mm, 6-mm-Achse mit Abflachung 4,5 mm, 1,51 €). |

**Reichelt (geprüft am 07.12.2026):** als Ersatz für DigiKey/Mouser nicht geeignet.
- Nicht im Sortiment: Alps RK09L1140A2U, Kappen B32-1310 und B32-1030, B3F-1052, Würth 61300811021, Panasonic EEU-FR1C221.
- LM386: nur LM386N-4 (5–18 V, an 5 V an der Untergrenze), nicht LM386N-1.
- Phoenix MKDS 1,5/2-5,08: ausverkauft. B3F-4050: erst ab 14.12.2026.
- Ab Lager: nur B3F-1050.

## 1b. Sparoptionen (Preisvergleich 07.12.2026, alle Preise netto)

**TME** (tme.eu, Versand aus Polen): DHL Paket 7,90 € netto bis 15 kg, 1–2 Werktage. Die Preise unten sind von der TME-Suche abgelesen.

| Teil | bisher | TME | 12 Sätze bisher → TME |
|---|---|---|---|
| Poti Alps RK09L1140A2U (**gleiches Teil**), 48 Stk. | Mouser 1,94 € | **1,27 €** (ab 10), 1.651 lagernd | 93,12 € → 60,96 € |
| Drehknopf, 48 Stk. | Davies 1221-J, Mouser 1,51 € | SR Passives **GC6D-12X4.5A** 0,435 € (ab 20), 3.530 lagernd | 72,48 € → 20,88 € |
| CHAOS-Taster Omron B3F-1050, 12 Stk. | Mouser 0,297 € | 0,200 € (ab 10), 6.843 lagernd | 3,56 € → 2,40 € |
| Schrauben M2 × 5, Bossard B2X5/BN660 (Zylinderkopf, PH1, A2), 100 Stk. | fehlen bisher | 0,0216 € (ab 100) | – → 2,16 € |
| Versand | Mouser kostenlos | 7,90 € | – → 7,90 € |
| **Summe** | **Mouser 169,16 €** | | **TME 94,30 €** |

Ergebnis: **TME ersetzt Mouser komplett** und spart rund **75 € netto** (≈ 6 € je Satz); die Schrauben sind dabei schon enthalten. Es bleiben drei Händler (AISLER, DigiKey, TME). **Am 08.12.2026 so entschieden und umgesetzt.** Knopf danach auf Wunsch geändert: **GC6D-12X4.5D** (gleiche Bauform, weiße Strichmarke mit Punkt statt schwarzem Pfeil, 0,516 €); TME-Summe damit 98,14 € netto.
- Knopfauswahl (08.12.2026): Der Wunschknopf SR Passives GMN-2GY passt nicht (Ø 16 mm bei 15 mm Potiabstand, Bohrung für gerändelte Achse). Bei TME gibt es mit D-Achse und höchstens 13 mm nur GC6D-12X4.5A/-D; CLIFF K88 (Ø 12) erst ab 30.12.2026; CLIFF K85 (Ø 14, Kerbentiefe laut TME nur 1 mm) und K87 (Ø 16,8) passen nicht sicher bzw. gar nicht; Knöpfe mit Madenschraube ab 2,13 €.
- Knopf GC6D-12X4.5A/-D: TME-Daten: Ø 12 mm, Achse 6 mm mit **D-Schnitt, Kerbentiefe 1,5 mm** (also Abflachung 4,5 mm wie beim Poti), oben schwarzer Pfeil (-A) bzw. weiße Strichmarke mit Punkt (-D), aufgepresst. Ein Herstellerdatenblatt war nicht zu finden, deshalb sind **Höhe und Bohrungstiefe nicht verifiziert**. Ersatz, falls er beim ersten Prototyp nicht passt: Davies 1221-J bei Mouser (lagernd, 1–2 Tage Lieferzeit).
- Nur die Potis zu TME (Knöpfe bleiben Davies bei Mouser): spart rund 22 €, braucht aber vier Händler.
- Kleinkram, der den Umbau des DigiKey-Warenkorbs nicht lohnt: B3F-4050 bei TME 0,32 € statt 0,387 € (−2,42 €), LM386N-1 0,63 € statt 0,783 € (−1,84 €). Teurer bei TME: Kappe B32-1310 (0,751 €).
- Nicht bei TME: Würth-Stiftleisten 613008/613010/613006…; Schraubklemme Phoenix 1715721 ausverkauft; Lautsprecher 28 mm nicht lagernd.

**Geprüft, keine Ersparnis:**
- **Lautsprecher:** Der CMS-28528N-L152 (3,54 €) liegt bei DigiKey schon fast beim billigsten lagernden 8-Ω-Typ (ab 2,97 €, ohne Anschlusslitzen).
- **Stiftleisten:** Eine abbrechbare 1×40-Leiste wäre etwa 1 € je Satz billiger. Die Würth-Maße sind aber gegen die Flipper-Zeichnung geprüft, und das Ablängen kostet Arbeit. Nicht empfohlen.
- **Abstandsbolzen:** TME TFF-M2X10/DR111 (Messing) 0,368 € statt 0,396 € – vernachlässigbar.
- **Leiterplatten bei JLCPCB statt AISLER:** geschätzt rund 60 € billiger (Schätzung aus den Preisen in Abschnitt 3 plus MwSt./Zoll; der Preis für 12 Stück ist nicht abgefragt), aber mit Versand aus China und Zollabfertigung kurz vor Weihnachten kaum vor dem 16.–19.12. zu erwarten. Außerdem gilt der Vorzug für einen deutschen Hersteller. Nicht empfohlen.

## 2. Bestelloptionen (für alle drei Anbieter gleich)

| Option | Wert | Hinweis |
|---|---|---|
| Lagen | 2 | |
| Material | FR-4, Standard-TG | |
| Dicke | 1,6 mm | |
| Kupfer außen | 1 oz / 35 µm | |
| Kleinste Bahn / Abstand | Design: 0,30 mm / 0,32 mm gemessen | jede Standardoption (z. B. 6/6 mil) reicht |
| Kleinste Bohrung | 0,4 mm (Vias) | Standardoption 0,3 mm reicht |
| Oberfläche | **HASL bleifrei** | für einen verkauften Bausatz wegen RoHS |
| Lötstopp / Druck | grün / weiß | Druck nur oben, unten gibt es keine Druckdatei |
| Vias | abgedeckt (tented) | in den Gerber-Dateien schon so angelegt |
| Menge | **10 Shield-Platinen** (Stand 25.11.2026: 10 Bausätze, davon 1–2 Prototypen) | AISLER liefert in 3er-Sets, also 12 Stk. (4 Sets); JLCPCB und PCBWay 10 Stk. Die Preise in Abschnitt 3 gelten für die kleinste Menge und ändern sich |

## 3. Preise je Anbieter (kleinste Menge)

| Anbieter | Shield | Theremin | Versand nach DE | Dazu kommt |
|---|---|---|---|---|
| **AISLER** (Fertigung EU) | 3 Stk. **19,88 € netto** (≈ 23,66 € brutto) | 3 Stk. **17,35 € netto** (≈ 20,65 € brutto) | kostenlos | Formelpreis. Den genauen Preis zeigt erst der Upload |
| **JLCPCB** (China) | 5 Stk. **$5.20** | 5 Stk. **$5.20** | ab **$6.58** (9–11 WT) oder $9.65 EuroPacket (4–7 WT) | 19 % MwSt., 3 € Pauschalzoll und 2 € Handling Fee je Positionszeile (B2C) |
| **PCBWay** (China) | 5 Stk. **$5.00** | nicht abgelesen | nicht abgelesen | Zoll und MwSt. laut Kalkulator nicht enthalten |

**Empfehlung für den ersten Prototyp:** AISLER. Es ist die kleinste Menge (3 Stück), der Versand ist kostenlos, es gibt keine Zollabwicklung, die Fertigung erfolgt in der EU, und der Formelpreis liegt bei etwa 44 € brutto für beide Platinen. JLCPCB ist billiger, aber erst nach Zoll, MwSt. und Versand lässt sich der Endpreis vergleichen.

## 4. Vor dem Bezahlen prüfen

1. **Vorschau ansehen:** Alle drei Anbieter zeigen nach dem Upload ein Bild der Platine. In der Vorschau vergleichen:
   - Maße 70 × 56 bzw. 70 × 38 mm;
   - beide Kupferlagen vorhanden;
   - Bohrungen an den Pads;
   - Beschriftung lesbar und nicht gespiegelt.
   Vergleichsbilder: `gerber_shield_rev2_5/music_shield_v2_5-ansicht_gerber.png` und `gerber_theremin_addon/theremin_addon-ansicht_gerber.png`.
2. **Lagen-Zuordnung:** Erkennt der Anbieter eine Datei nicht automatisch, ordne sie so zu:
   - `.gtl` = Top Copper
   - `.gbl` = Bottom Copper
   - `.gts` / `.gbs` = Lötstopp oben / unten
   - `.gto` = Druck oben
   - `.gm1` = Kontur
   - `PTH.drl` / `NPTH.drl` = Bohrungen mit / ohne Durchkontaktierung
3. **JLCPCB:** Die Option für die Auftragsnummer auf der Platine prüfen (Ort angeben oder entfernen). Ob das Entfernen etwas kostet, ist nicht verifiziert.

## 5. Prüfergebnis der Fertigungsdaten (eigene Prüfung, erneut am 22.11.2026)

Ein eigenständiges Prüfprogramm (`gerber_check.py`) liest die Gerber- und Bohrdateien ein, rastert sie mit 40 Pixel/mm und vergleicht das Ergebnis mit der Netzliste.

| Prüfung | Shield | Theremin |
|---|---|---|
| Alle Netze verbunden, keine Kurzschlüsse, keine Kupferinseln | OK (44 Netze) | OK (28 Netze) |
| Kleinster Abstand zwischen Netzen (Grenze 0,25 mm) | 0,32 mm | 0,32 mm |
| Kupfer zum Rand (Grenze 0,3 mm) | 0,38 mm | 0,52 mm |
| Kupfer zu Befestigungsbohrungen (Grenze 0,4 mm) | 0,49 mm | 0,49 mm |
| Kleinster Restring (Grenze 0,15 mm) | 0,21 mm | 0,21 mm |
| Lötstopp offen an allen Pads / Vias abgedeckt | OK (114 Pads / 18 Vias) | OK (72 Pads / 11 Vias) |
| Druck nicht auf Lötflächen, keine Linien unter 0,12 mm | OK | OK |
| Kontur geschlossen | 70,0 × 56,0 mm | 70,0 × 38,0 mm |
| Bohrungen | 126 PTH + 10 NPTH | 83 PTH + 2 NPTH |

Die Footprints wurden mit der offiziellen KiCad-Bibliothek verglichen (`footprint_check.py`).

### 5a. Shield: erneute Prüfung am 25.11.2026 (KiCad 10.0.8 verfügbar)

| Prüfung | Ergebnis |
|---|---|
| KiCad-DRC auf `music_shield_v2_5.kicad_pcb` (Flächen neu gefüllt, Projektregeln strenger als JLCPCB/AISLER) | **0 Verstöße, 0 offene Verbindungen, 0 Footprint-Fehler** |
| `build.py` (eigene Platzierungs- und Routing-Prüfung) | keine Verstöße |
| `gerber_check.py` auf den KiCad-Gerbern | alle 13 Punkte OK (Kupfer zu Befestigungsbohrungen 0,47 mm) |
| Vergleich KiCad-Gerber gegen `gerber_export.py` | F.Cu, Lötstopp, Kontur identisch; 136/136 Bohrungen gleich; B.Cu nur in der GND-Füllung verschieden |
| Flipper-Stecker gegen offizielle Zeichnung „External Module (B9)“ | Pin 1→8 = 17,78, Pin 8→9 = 17,78, Pin 9→18 = 22,86 mm: stimmt; 8er-Gruppe von vorn gesehen links |
| Poti gegen Alps-Zeichnung RK09L1140A2U | Laschen 11,3 mm, Schlitz 1,8 × 1,1, 7,5 mm hinter der Pinreihe: stimmt |
| Firmware App 2.1 gegen Platine | Pins, ADC-Kanäle, OTG-5V, ADC-Skala 2,5 V, PWM auf PA7: stimmt |

Am 25.11. korrigiert (gegenüber der ZIP vom 12.11.):
- **Bauteilbezeichnungen** (R1, C3, U1 …) standen in der `.kicad_pcb` als unsichtbare Felder. Jetzt sind sie Bestückungsdruck. Die alte ZIP hatte sie, weil `gerber_export.py` sie selbst zeichnet.
- **LED1-Kathode:** Sie hing in der KiCad-Füllung nur an einer abgeschlossenen GND-Insel. Jetzt führt eine direkte GND-Bahn (0,5 mm, B.Cu) in die Hauptfläche.
- **Unkontaktierte Bohrungen** (Befestigung, Tasterzapfen): 0,5 mm Abstand der GND-Fläche, vorher 0,25 mm in KiCad.
- **Bestückungsdruck:** Die J3-Beschriftung liegt nicht mehr unter den Potis. „RESONANCE“ heißt jetzt „RESO“ und steht im Kreis von RV2. Keine Überlappungen mehr (KiCad-DRC).
- Projektbibliothek `MusicShield.pretty` und `fp-lib-table` werden mit erzeugt. Stehende Bauteile sind korrekt um 270° gedreht.

## 6. Seit Rev 2.4 korrigiert (nach Herstellerzeichnungen)

- Poti Alps RK09L1140A2U: Lage der Anschlüsse, Lage und Größe der Befestigungslaschen nach der Alps-Zeichnung. Die KiCad-Bibliothek weicht hier von Alps ab, verwendet wurde Alps.
- Taster Omron B3F-4050: die beiden Bohrungen für die Haltezapfen (Ø 1,8 mm, NPTH) nach der Omron-Zeichnung „PCB Mounting“ ergänzt.
- LED-Bohrung von 0,8 auf 0,9 mm vergrößert.
- CHAOS-Taster: Omron B3F-1052 (1,47 N, 300.000 Schaltspiele) mit Kappe B32-1030 gelb.

## 7. Offene Punkte (Restrisiko)

- Bauteilmuster nachmessen (Poti, Taster, Buchsen), bevor eine Kleinserie bestellt wird.
- Shield: Laut `CLAUDE.md` sollen Pads ≥ 1,8 mm sein. Elkos (1,5–1,6 mm), Widerstände, Keramik-Cs und LEDs (1,6 mm) liegen darunter. Fertigbar ist das, es geht nur um die Lötfreundlichkeit. Bei den Elkos mit 2,0 mm Raster ist 1,8 mm nicht möglich (Pad-Abstand würde 0,2 mm). **Entscheidung 25.11.2026: Prototyp so bestellen. Beim Probelöten bewerten, ob die Pads für die Kleinserie vergrößert werden.**
- Shield: Flipper empfiehlt 1,0–1,2 mm Plattenstärke. Das gilt für Module mit Zungen, die in den Gehäuseschlitz greifen. Das Shield hat keine Zungen, die Kante liegt auf der Schulterlinie der Flipper-Zeichnung. 1,6 mm ist deshalb unkritisch, am Muster prüfen.
- Theremin: Die KiCad-Datei hat 8 offene Verbindungen (nur Datei, nicht Gerber) und 3 überlappende Beschriftungen in KiCad-Schrift. Für die Bestellung gilt die ZIP.
- Theremin, geprüft am 25.11.2026:
  - **74HC132:** TI SN74HC132N gegen TI SCLS034H, alle 14 Pins und die Gatterfunktion stimmen.
  - **74HC4040:** TI CD74HC4040E gegen TI SCHS203E, Pins stimmen; CP Pin 10 zählt auf der fallenden Flanke, MR Pin 11 ist aktiv HIGH und liegt auf GND. Achtung: TI benennt die Ausgänge Q1–Q12, das Layout und der Bestückungsdruck verwenden die Philips-Namen Q0–Q11. Pin 2 heißt bei TI Q6 und auf der Platine „Q5“. Die Teilerangaben :64/:128/:256 stimmen.
  - **Buchse J1:** Würth 613006143121, Bohrung 1,02 ± 0,05 mm, Gehäusehöhe 2,5 mm, Kontaktmitte damit 1,25 mm. Das passt zu J3 am Shield (61300611021, 2,54 mm, Mitte 1,27 mm).
  - **Noch offen:** Oszillatorfrequenzen und Kennlinie lassen sich nur am Muster messen.
- PCBWay: Theremin-Preis und Versand nach Deutschland fehlen noch.
- AISLER: Genauer Preis erst nach Upload. Außerdem nicht verifiziert: Kostet jedes Design eine eigene Job Fee? Ist das HASL bleifrei?
