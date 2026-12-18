# CHAOS-Variante: Bestückung, Touch-Chip und Pinplan (6 Touch-Tasten, 4 Potis)

Stand: 2026-11-05. Ergänzt `MACHBARKEIT_CHAOS.md`. Die neuen Vorgaben ersetzen dort Abschnitt 1d und 4.1: **6 Touch-Tasten statt 8 + Slider, alle 4 Potis bleiben (PA6, PA4, PC1, PC0), Breite möglichst 70 mm.**

**Kennzeichnung:** Jede Zahl hat eine Quelle in der Zeile (Kürzel → Quellenverzeichnis am Ende). **„nicht verifiziert“** = nicht belegt. **„Schätzung“** = eigene Rechnung aus belegten Einzelwerten. Firmware-Belege (`Datei:Zeile`) beziehen sich auf die lokale offizielle Firmware (`fwsrc/fw`, Commit `9981d9d`, 2026-10-30). `api` = `targets/f7/api_symbols.csv`. Web-Seiten habe ich am 2026-11-05 per WebFetch geöffnet. Die Inhalte kommen aus Zusammenfassungen, also bitte Preise vor der Bestellung im Original prüfen.

---

## 0. Ergebnis in Kürze

| Frage | Antwort |
|---|---|
| Bester Touch-Chip | **Microchip AT42QT1070-SSUR** (SOIC-14). 7 Kanäle im I2C-Modus: 6 Tasten + 1 Reserve. 1,8–5,5 V, keine Cs-Kondensatoren, I2C bis 400 kHz. **LCSC: 425 Stück lagernd** [B4]. JLC: Extended [B5] |
| Ab Werk bestücken? | **Ja, JLCPCB Economic PCBA.** Nur QT1070 + 7 × 10 kΩ + 1 × 100 nF (beide Passiven sind JLC-„Basic“). Alle THT-Teile bleiben einfach aus BOM/CPL heraus. Mehrkosten (Schätzung): **ca. 5,3 $ pro Platine bei 5 Stück, ca. 2,3 $ bei 50 Stück, ca. 1,9–2,3 $ bei 100 Stück** (Abschnitt 1.3) |
| Selbst löten (SOIC)? | Für **Anfänger nicht als Pflicht-Lötstelle**. SOIC ist das „einfachste“ IC-SMD-Gehäuse, braucht aber Flussmittel, Entlötlitze und Übung [B31][B32]. Empfehlung: vorbestückt. Optional ein Footprint mit verlängerten Pads für Reparatur oder eine „Pro“-Variante |
| THT-Alternative? | **Kein THT-Touch-IC mit ≥ 6 Kanälen gefunden.** DIP-Typen QT110/QT113 haben 1 Kanal, QT113H-D ist abgekündigt [B43]. Echte THT-Wege: (a) fertiges Modul mit Stiftleiste (MPR121-Breakout mit externen Elektroden [B40], Chip aber abgekündigt) oder **eigenes Touch-Modul** (QT1070 vorbestückt, Stiftleiste, Pads bleiben auf der Hauptplatine). (b) Software-Touch: zu wenige Pins. (c) Programmierter DIP-µC (PIC16F1829-I/P mit 12 mTouch-Kanälen [B45]) braucht eigene Firmware |
| I2C ohne PC0/PC1 | **Software-I2C (Bit-Banging) auf PA14 (SCL) / PA13 (SDA).** Beide Pins sind exportiert (`api:3980-3981`). Ohne Debug-Flag liegen sie analog und sind frei (`furi_hal_rtc.c:196-200`, `furi_hal_debug.c:28-37`). Die nötigen GPIO- und Delay-Funktionen sind exportiert. Ein fertiger Soft-I2C-Treiber existiert nicht, Vorlage ist der 1-Wire-Treiber der Firmware |
| Pinplan | PA14/PA13 = Soft-I2C · PB7 = CHAOS (1 kΩ Serie) · PB6 = Reserve · PC3 = SHIFT · PB3/PB2 = PLAY/REC · PB14 = LED · PA6/PA4/PC1/PC0 = 4 Potis (Abschnitt 4.5) |

---

## 1. Ab Werk bestücken: nur der Touch-Chip

### 1.1 Anbietervergleich (Gebühren)

| Anbieter | Setup | Schablone | Pro Teil / Lötstelle | Mindest-/Höchstmenge | Lieferzeit Bestückung | Teilbestückung (THT bleibt leer) | Quelle |
|---|---|---|---|---|---|---|---|
| **JLCPCB Economic** | **8,18 $** (Preisstand 9.10.2026); FAQ: 8,00 $ | **1,53 $**; FAQ: 1,50 $ | **3,07 $ je eindeutigem Extended-Teil**, Basic und Preferred Extended gratis (FAQ: 3 $). SMT **0,0017 $/Lötstelle**. „Confirm Parts Placement“ 0,45 $ (optional) | **min. 2, max. 50 Stück** (Panels zählen als Stück; Panel erlaubt ab > 30 Stück, Mouse-Bites). Einzelplatine 10 × 10 bis 470 × 500 mm, 0,8–1,6 mm, nur einseitig bestückt | 1–3 Tage, laut FAQ 90 % in 24 h | Ja. Nicht bestückte Durchkontaktierungen „bleiben frei für spätere Handbestückung“ (sinngemäß) | [B2] [B1] [B3] |
| **JLCPCB Standard** | 25,56 $ (einseitig) | 8,21 $ | 1,53 $ je eindeutigem Teil (auch Basic) | min. 2, max. 80.000; **Einzelplatine mindestens 70 × 70 mm** (sonst Panel) | ab 4 Tage | wie oben | [B2] [B3] |
| **PCBWay** | Aktion: **29 $ Bestückungspauschale** (max. 20 Platinen, max. 100 Teiletypen, Teile nur von PCBWay, 1–2 × pro Monat, Prüfung vorbehalten; Post vom 21.10.2026). Regulärer Preis nur per Online-Rechner | nicht verifiziert | nicht verifiziert | keine Mindestmenge genannt | nicht verifiziert | nicht verifiziert | [B22] [B23] |
| **Aisler (DE)** | Nur per Rechner. Formel: Setup + pro Panel + pro Bauteil, ohne Einzelpreise | **5,00 € + 0,095 €/cm²**, Beispiel 7 × 5 cm = 8,33 € (Stand Aug. 2023) | Beigestelltes Teil: **15 € je Bauteilzeile** | PCB: Vielfache von 3 | „Innerhalb von 6 Werktagen“ | nicht verifiziert (Teile lassen sich laut Seite „ausschließen“) | [B24] [B25] |
| **Eurocircuits** | „No Tooling Charges“, keine Mindestgebühr. Preise nur per Rechner | in Preis enthalten | nicht verifiziert | Proto: 1–5 Stück | 6 Arbeitstage (3 + 3) | SMT/THT/gemischt | [B26] [B27] |
| **Multi-CB** | Keine öffentlichen Bestückungspreise | Schablone ab 9,90 € (100 × 140 mm) | nicht verifiziert | nicht verifiziert | nicht verifiziert | nicht verifiziert | [B28] [B29] |

**Bewertung:** Nur bei JLCPCB sind alle Gebühren öffentlich, und dort kostet ein einzelnes Extended-Teil wenig. Aisler, Eurocircuits und Multi-CB sind für 5–100 Stück wahrscheinlich deutlich teurer (nicht verifiziert, keine Listenpreise), haben aber keinen Zoll und keine Einfuhrumsatzsteuer. Versand und Einfuhrabgaben für JLC nach DE sind **nicht verifiziert** und hier nicht eingerechnet.

### 1.2 Stückliste der SMD-Bestückung (Vorschlag)

| Pos. | Teil | Menge/Platine | LCSC-/JLC-Nr. | JLC-Klasse | Preis | Quelle |
|---|---|---|---|---|---|---|
| U2 | AT42QT1070-SSUR, SOIC-14 | 1 | C461610 | **Extended** | 1+: 2,6537 $ · 10+: 2,2514 $ · 30+: 1,9985 $ · 100+: 1,7407 $ (LCSC, 425 Stück lagernd) | [B4] [B5] |
| R | 10 kΩ 0805 (Rs, Datenblatt: 4,7–20 kΩ je Kanal) | 7 (6 Tasten + Reserve) | C17414 | **Basic** | ab 0,0015 $ | [B20] [B21] [B18] |
| C | 100 nF 0805 X7R (Abblockung, Datenblatt: 0,1 µF nah am IC) | 1 | C49678 | **Basic** | nicht verifiziert (Cent-Bereich, Schätzung) | [B19] [B18] |
| THT (Kit) | I2C-Pull-ups 4,7 kΩ (Datenblatt: 1–10 kΩ) | 2 | – | – | wie Rev 2.3-BOM | [B18] |

So entsteht genau **ein Extended-Teil (3,07 $ einmalig)**. Statt 7 Rs ginge auch „nur 2–4 SMD-Passive“, wenn die Rs als THT im Kit landen. Das spart aber kaum etwas, denn Basic-Teile kosten keine Ladegebühr, und die Lötstellen kosten 0,0017 $ [B1]. Dafür sitzen die Rs dann weiter vom IC weg (Einfluss nicht verifiziert).

### 1.3 Mehrkosten pro Platine (Schätzung, JLCPCB, ohne Versand und Zoll)

Rechenbasis: Fixkosten je Auftrag Economic = 8,18 + 1,53 + 3,07 = **12,78 $** [B2]. Lötstellen: 14 + 8 × 2 = 30 × 0,0017 $ = **0,05 $** [B1]. Passive Teile ca. 0,02 $ (Schätzung). Chippreis = LCSC-Staffel [B4]. JLC kann davon abweichen (z. B. Ausschuss-Zuschlag, nicht verifiziert).

| Stück | Variante | Fix/Stück | Chip | Lötstellen + Passive | **Mehrkosten/Platine** |
|---|---|---|---|---|---|
| 5 | Economic | 12,78/5 = 2,56 $ | 2,65 $ (1+) | 0,07 $ | **≈ 5,28 $** |
| 50 | Economic (Maximum je Auftrag) | 0,26 $ | 2,00 $ (30+) | 0,07 $ | **≈ 2,33 $** |
| 100 | Economic, 2 × 50 Aufträge | 0,26 $ | 2,00 $ (30+) | 0,07 $ | **≈ 2,33 $** (+ 2. Versand) |
| 100 | Economic, 50 Panels à 2 Platinen | 0,13 $ | 1,74 $ (100+) | 0,07 $ | **≈ 1,94 $** |
| 100 | Standard (Fix 25,56 + 8,21 + 3 × 1,53 = 38,36 $) | 0,38 $ | 1,74 $ | 0,07 $ | **≈ 2,19 $**, Platine < 70 × 70 mm muss ins Panel |
| ≤ 20 | PCBWay-Aktion (29 $ pauschal) | 29/5 = 5,80 $ (bei 5 Stück) | nicht verifiziert | – | **> 5,80 $ + Chip** |

Zum Vergleich ohne Bestückung: der Chip als Kit-Beilage ab Farnell BE **1,10 € (1+)** bei 16.715 Stück Lager (Vorbericht S6). Ab 50 Stück liegt der Werksaufpreis für die Bestückung selbst also nur bei ca. 0,3 $ pro Platine (Schätzung).

### 1.4 Variante „eigenes Touch-Modul“ (vorbestückt, mit Stiftleiste)

Ein kleines Modul trägt QT1070 + Rs + 100 nF und wird per **2,54-mm-Stiftleiste (THT)** auf die Hauptplatine gelötet. Die **Touch-Pads bleiben auf der Hauptplatine**, die Elektrodenleitungen laufen durch die Stiftleiste (6 Elektroden + VDD, GND, SDA, SCL = 10 Pins).

| Aspekt | Bewertung | Quelle |
|---|---|---|
| Hauptplatine | reines THT, ohne PCBA bestellbar, also auch bei Aisler/Multi-CB in DE | – |
| Modul bei JLC Economic | Einzelplatine ab 10 × 10 mm, Panel bis 250 × 250 mm, 2–50 Stück je Auftrag | [B3] |
| Kosten (Schätzung) | 100 Module als 10 Panels à 10: Fix 12,78 $/100 = 0,13 $ + Chip 1,74 $ + 0,07 $ ≈ **1,94 $ + Modul-PCB** (Modul-PCB-Preis nicht verifiziert) + Stiftleiste | [B2] [B4] |
| Risiko | Längere Elektrodenleitung durch die Stiftleiste. ST empfiehlt Leitungen < 10 cm (Vorbericht S15). Einfluss auf die Empfindlichkeit ist nicht verifiziert, das Muster muss man messen | – |

---

## 2. Selbst löten: SOIC-14 / SOIC-20 (1,27 mm)

### 2.1 Belege zur Schwierigkeit

| Quelle | Aussage | Beleg |
|---|---|---|
| mikrocontroller.net, Artikel „SMD Löten“ | SO-Gehäuse löten „gestaltet sich fast genauso einfach wie das Löten von Widerständen“. „Wichtig dabei ist, daß man sich die Zeit nimmt“. Rat: „erst mit den einfacheren SO-Packages anzufangen“. Bei TSSOP „oft nicht mehr möglich“. Werkzeug: geregelte Lötstation, Meißelspitze ca. 1,3 mm, Lot 0,5 mm, flüssiges Flussmittel, dünne Entlötlitze, Pinzette, Lupe ca. 5× | [B31] |
| SparkFun „SMD How To – 7“ | Methode: „Tack one pin down, review alignment, tack another different pin, then go to town“. Dazu: „Takes practice“ | [B32] |
| KiCad-Forum „SOIC-8 handsolder“ (Sept. 2025) | Mehrere Nutzer: SOIC mit Übung „easy“, SO-8 „piece of cake“ im Vergleich zu MSOP-10. **KiCad-`Package_SO` hat keine Hand-Solder-Varianten**, ein Nutzer baut „bigfoot“-Footprints mit breiten Eckpads | [B33] |

**Einordnung (meine Bewertung):** SOIC-14 ist für Anfänger **machbar, aber kein „Anfänger-THT-Erlebnis“**. Typische Fehler sind Brücken und ein verdrehter Chip. Zum Beheben braucht man Flussmittel und Entlötlitze, die in einem THT-Kit sonst fehlen. Die Ausfall- und Supportquote ist **nicht verifiziert**. SOIC-20 (QT2120) hat mehr Pins und ist daher etwas aufwendiger. SOP-16 (BS8112A-3) liegt in der Mitte.

### 2.2 Einsteiger-Bausätze mit SOIC

| Kit | SOIC-Inhalt | Zielgruppe | Preis / Status | Quelle |
|---|---|---|---|---|
| Kunkune „Soldering Practice Kit SMD/SMT Training for beginners“ | NE555 + CD4017 als „standard SOIC“, dazu 0805 | „Beginners“, „transitioning from through-hole to SMD“ | 2,90 £, ausverkauft | [B34] |
| openelab „SMD-Komponenten-Lötübungsbrett“ | SO-8, SO-16 (dazu QFP44, 0402–1206) | „Anfänger beginnen hier“ | 10,45 € | [B35] |
| Electrokit „Lödövning ytmonterad“ | SOIC-8/-16 (1,27 mm) u. v. m. | „challenge“ (eher Fortgeschrittene) | Artikel „outdated“ | [B36] |
| Tom Keddie „SMD Star“ | nur 0805, **kein SOIC** | Einsteiger-Kurse | 5 $, ausverkauft | [B37] |

Fazit: Es gibt Einsteiger-Kits mit SOIC. Das sind aber **ausdrücklich SMD-Übungskits**. Ein THT-Anfängerkit mit verpflichtendem SOIC habe ich nicht gefunden (nicht vollständig recherchiert).

### 2.3 Empfehlung

1. **Standard-Kit: QT1070 ab Werk vorbestückt** (Abschnitt 1). Der Kit-Charakter bleibt erhalten, weil alle anderen Teile THT bleiben.
2. **Footprint trotzdem handlötfreundlich**: Pads ca. 0,5–1 mm nach außen verlängern. Der Wert ist eine Schätzung, KiCad liefert keine Vorlage [B33]. Ob der verlängerte Footprint die Reflow-Ausbeute bei JLC beeinflusst, ist **nicht verifiziert**. Die Pads sollten im Zweifel innerhalb der IPC-Toleranz bleiben.
3. **Optionale „Pro/Bonus“-Variante**: Platine ohne PCBA plus Chip im Tütchen, Anleitung nach [B31]/[B32], Hinweis auf Flussmittel und Entlötlitze.

---

## 3. Ohne SMD: THT-Lösungen

### 3a) Fertige Module mit Stiftleiste

| Modul | Kanäle / Schnittstelle | Pads | Preis / Lager | Passt? | Quelle |
|---|---|---|---|---|---|
| Adafruit 1362 „Standalone 5-Pad“ (AT42QT1070) | 5, **nur Standalone**, I2C nicht nutzbar. Je Kanal ein Ausgang, der bei Berührung auf LOW geht | **externe Elektroden** möglich (Kupferfolie + Draht) | 7,50 $ (1–9), 18 auf Lager. exp-tech.de: 3,42 € netto, 6 Stück | **Nein**: 5 < 6 Kanäle und 5 Ausgangspins | [B38] [B39] |
| Adafruit 1982 MPR121-Breakout | 12, I2C 0x5A–0x5D | **externe Elektroden** möglich | 7,95 $ (1–9), 6,36 $ (100+), lagernd | Technisch **ja** (Soft-I2C, 2 Pins). **Aber:** NXP führt den MPR121 als „discontinued“ (Vorbericht S9). Kit-Preis hoch | [B40] |
| TTP229-Modul (RobotDyn u. a.) | 8/16, **„2-wire serial“, kein I2C**. Takt + Datenleitung lassen sich auf 2 beliebigen GPIOs bit-bangen | Pads **auf dem Modul**. Laut Seite auch an „any conductive material connected to its input pads“, Details nicht verifiziert | RobotDyn: „Discontinued“, Preis nicht angegeben | eher nein (Pads auf dem Modul, Lieferbarkeit unklar) | [B41] |
| TTP226-Modul | 8, parallel oder 4-Pin-seriell | Pads **auf dem Modul** | 9,62 RON, **47,4 × 46 mm** | **Nein** (zu groß, Pads auf dem Modul) | [B42] |
| **Eigenes QT1070-Modul** (Abschnitt 1.4) | 7, I2C | Pads auf der Hauptplatine | ≈ 1,94 $ + PCB (Schätzung) | **Ja**, empfohlene THT-Variante | [B2] [B4] |

### 3b) Software-Kapazitätsmessung per GPIO

| Verfahren | Pinbedarf für 6 Pads | Frei | Ergebnis | Beleg |
|---|---|---|---|---|
| CapacitiveSensor (Sende-Pin + je Pad 1 Empfangs-Pin) | 7 | 4 (PA13, PA14, PB6, PB7) | **reicht nicht** | Vorbericht 1c |
| ADCTouch (1 Pin je Pad, braucht **ADC-Pin**) | 6 ADC-Pins | 0. Die freien Pins haben `FuriHalAdcChannelNone` | **geht nicht** | `furi_hal_resources.c:108-128`; [B46] README |
| Multiplexer (CD4051) + 1 Messpin | ≥ 5 (3 Adresse + Sende + Empfang) | 4 | reicht nicht (und Mux-Kapazität, nicht verifiziert) | Ableitung |

### 3c) THT-Touch-ICs in DIP

| Kandidat | Kanäle | Gehäuse | Status | Quelle |
|---|---|---|---|---|
| Quantum/Microchip QT113H-D | 1 | 8-PDIP | **Obsolete** | [B43] |
| QT110-DG, QT115-D, QT150-D | 1 (Familie QT1xx) | 8-PDIP (DigiKey-Titel) | Status/Lager auf DigiKey nicht lesbar → nicht verifiziert | [B44] |
| TTP-, Holtek-BS8xxx-, CAP12xx-, QT10xx/QT2120-Typen | ≥ 6 | nur SOP/SSOP/QFN | – | [B4] [B8]–[B14] |
| **PIC16F1829-I/P** (Mikrocontroller) | **12 mTouch-Kanäle**, 2 × MSSP (I2C) | **20-PDIP** | RS UK: 1,84 £/Stk (5–20), 1,722 £ (100+), 280 lagernd | [B45] |
| ATmega328P-PU + ADCTouch | 6 (A0–A5) | 28-PDIP | Preis nicht verifiziert | [B46] |

**Fazit 3c:** Ein **dedizierter** Touch-IC mit ≥ 6 Kanälen in DIP ist mir nicht bekannt, und die Suche fand keinen. Der einzige reine THT-Weg ist ein **vorprogrammierter DIP-Mikrocontroller** als I2C-Slave. Das kostet eigene Touch-Firmware, das Flashen jedes Chips und eine eigene Robustheitsprüfung (nicht verifiziert). 🟡, nur sinnvoll, wenn „100 % THT“ Pflicht ist.

---

## 4. I2C ohne PC0/PC1: Software-I2C am Flipper

### 4.1 Firmware-Befunde

| Prüfpunkt | Befund | Beleg |
|---|---|---|
| Pins exportiert? | **Ja:** `gpio_swclk`, `gpio_swdio`, `gpio_usart_rx`, `gpio_usart_tx` sind `Variable,+` | `api:3980-3983` |
| Zuordnung | `gpio_swdio` = PA13 (Header-Pin 12), `gpio_swclk` = PA14 (Pin 10) | `furi_hal_resources.c:10-11, 108-118` |
| Zustand im Normalbetrieb | Beim Start: Debug-Flag gesetzt → `furi_hal_debug_enable()` (PA13 = SWDIO-AF mit Pull-up, PA14 = SWCLK-AF mit Pull-down). Sonst `furi_hal_debug_disable()` → **beide analog**. Das Flag ist standardmäßig aus und wird unter Einstellungen → System → Debug umgeschaltet | `furi_hal_rtc.c:196-200, 303-321`; `furi_hal_debug.c:11-37`; `system_settings.c:82-89` |
| Als GPIO nutzbar? | **Ja.** Das Feld `.debug = true` blendet die Pins nur in der GPIO-App aus (`gpio_items.c:13-28`) und erlaubt sie in der CLI nur im Debug-Modus (`cli_command_gpio.c:18-29`). Eine Hardware- oder API-Sperre gibt es nicht. Andere Firmware-Nutzer von PA13/PA14 gibt es außer dem Debug-Modul keine (grep in `applications/`, `lib/`) | wie angegeben |
| Debug-Konflikt | Wenn die App die Pins umkonfiguriert, ist SWD-Debugging **während die App läuft** nicht möglich. Bei einem Absturz schaltet `furi_check` SWD wieder ein (`check.c:170`). Die App kann den Debug-Modus erkennen (`furi_hal_rtc_is_flag_set`, `api:1649`) und warnen. `furi_hal_debug_enable/disable` sind ebenfalls exportiert (`api:1406-1407`) | wie angegeben |
| Bausteine für Bit-Banging | `furi_hal_gpio_init` (exportiert, `api:1432`) mit `GpioModeOutputOpenDrain` (`furi_hal_gpio.h:35`). `furi_hal_gpio_write/read` sind Inline über BSRR/IDR (`furi_hal_gpio.h:232-268`), d. h. **Rücklesen des Pins im Open-Drain-Modus funktioniert** (nötig für ACK und Clock-Stretching). `furi_delay_us` (`api:1281`) bzw. `furi_hal_cortex_delay_us` (`api:1386`) | wie angegeben |
| Fertiger Soft-I2C? | **Nein, nicht für Apps.** u8g2 enthält `u8x8_byte_sw_i2c` (`lib/u8g2/u8x8_byte.c:544, 592`), aber keine u8x8-I2C-Symbole sind exportiert (grep in `api`). Die Apps i2ctools (NaejEL @1840c30; Sniffer per GPIO-Interrupt, `i2csniffer.c:20-25`), i2c_tools_cli (@b53daec, Hardware-I2C), fake_chip_detector (@89ee443) und xbox_postcode_reader (@c50c2b4, Pins 15/16) enthalten keinen Bit-Bang-Master (grep). **Vorlage:** Der 1-Wire-Host der Firmware bit-bangt mit Open-Drain + `furi_delay_us` + `furi_hal_gpio_read` | `lib/one_wire/one_wire_host.c:131-139, 215` |

### 4.2 Datenblatt-Anforderungen an den Bit-Bang-Master

| IC | Max. Takt | Clock-Stretching | Weitere Timing-Punkte | Bewertung Bit-Bang | Quelle |
|---|---|---|---|---|---|
| **AT42QT1070** | 400 kHz | **Ja**: „The device extends the SCL low period by pulling the SCL line low“ (App. A.5) | Adresse fest 0x1B. Nach Soft-Reset 30 ms NACK. Kalibrierung nach Power-up typ. < 230 ms. Pull-ups 1–10 kΩ, Anstiegszeit ≤ 1 µs. Ein Bus-Timeout steht nicht im Datenblatt-Auszug | 🟢: Der Master muss nach dem Loslassen von SCL warten, bis SCL HIGH ist (mit Timeout, z. B. 1–2 ms, Wert ist eine Wahl). Niedriger Takt ist unkritisch | [B18] |
| Holtek BS8112A-3 / BS8116A-3 | **100 kbps** | **Ja** (Slave hält SCL LOW) | **Slave-seitige Timeout-Erkennung**, Wert nicht angegeben. Nach Einstellungsänderung ca. 0,5 s Neustart der Tasten | 🟡: Ein vom Audio-Interrupt unterbrochener Bit-Bang kann das unbekannte Timeout reißen | [B15] |
| AT42QT2120 | ≤ 400 kHz | nicht geprüft | Adresse 0x1C | 🟢/🟡, aber LCSC ausverkauft | Vorbericht S2; [B6] |

**Interrupts:** I2C ist taktsynchron, der Master bestimmt den Takt. Unterbrechungen durch den 15,625-kHz-Audio-ISR verlängern nur einzelne SCL-Phasen. Das ist zulässig, solange der Slave kein Timeout hat (QT1070: keins genannt). Den Bit-Bang deshalb **in einem eigenen Thread** laufen lassen, **nicht im ISR**, und IRQs nicht sperren (sonst Audio-Aussetzer). Abfragerate z. B. 50–100 Hz (Wahl, nicht verifiziert). Ein Lesezugriff umfasst ca. 30 Takte, das sind bei ca. 50–100 kHz effektiv ca. 0,3–0,6 ms (Schätzung).

### 4.3 PA13/PA14 oder PB6/PB7 für I2C?

| Kriterium | **PA14/PA13 (empfohlen)** | PB6/PB7 |
|---|---|---|
| Fremdnutzung außerhalb der App | keine (analog). Nur bei Debug-Flag SWD-AF | **Log-UART TX treibt PB6 Push-Pull** (`furi_hal_serial_control.c:98-104`). Der Expansion-Dienst überwacht PB7 auf fallende Flanke (Vorbericht 3) |
| Folge für I2C | – | Log-Daten erscheinen als Bus-Müll. Ein ACK oder Clock-Stretching des QT1070 zieht die Leitung LOW, während TX Push-Pull HIGH treibt (Kurzschluss). Jeder LOW-Puls auf PB7 kann den Expansion-Handshake auslösen. Serienwiderstände verschlechtern I2C |
| Nachteil | kein SWD-Debugging, solange die App läuft | – |

### 4.4 Code-Skizze (Prinzip, ungetestet)

```c
// SCL = gpio_swclk (PA14), SDA = gpio_swdio (PA13), externe 4,7-kΩ-Pull-ups an 3V3
furi_hal_gpio_write(&gpio_swclk, true); furi_hal_gpio_write(&gpio_swdio, true);
furi_hal_gpio_init(&gpio_swclk, GpioModeOutputOpenDrain, GpioPullNo, GpioSpeedLow);
furi_hal_gpio_init(&gpio_swdio, GpioModeOutputOpenDrain, GpioPullNo, GpioSpeedLow);

static bool scl_release(void) {               // mit Clock-Stretching (QT1070 App. A.5)
    furi_hal_gpio_write(&gpio_swclk, true);
    for(uint32_t t = 0; t < 2000; t++) {      // ~2 ms Timeout (Wahl)
        if(furi_hal_gpio_read(&gpio_swclk)) return true;
        furi_delay_us(1);
    }
    return false;                              // Bus hängt -> Fehler/Recovery
}
// Beim App-Ende: beide Pins zurück auf GpioModeAnalog; bei gesetztem Debug-Flag furi_hal_debug_enable().
```

### 4.5 Bester Pinplan (CHAOS, 6 Touch, 4 Potis)

| Pin | Signal | Funktion CHAOS | Beschaltung | Beleg |
|---|---|---|---|---|
| 1 | +5V | LM386 | wie Rev 2.3 | – |
| 2 | PA7 | Audio-PWM (TIM1) | wie Rev 2.3 | Vorbericht 4.1 |
| 3 | PA6 | **Poti 1** (ADC) | wie Rev 2.3 | `furi_hal_resources.c:79-83` |
| 4 | PA4 | **Poti 2** (ADC) | wie Rev 2.3 | `:84-89` |
| 5 | PB3 | PLAY | wie Rev 2.3 | `:90-94` |
| 6 | PB2 | REC | wie Rev 2.3 | `:95-99` |
| 7 | PC3 | SHIFT | wie Rev 2.3 | `:100-104` |
| 8/11/18 | GND | GND | – | – |
| 9 | 3V3 | VDD QT1070 + 2 × 4,7 kΩ Pull-up | 100 nF direkt am IC | [B18] |
| **10** | **PA14 (SWCLK)** | **Soft-I2C SCL** | 4,7 kΩ an 3V3 | `api:3980`; Abschnitt 4.1 |
| **12** | **PA13 (SWDIO)** | **Soft-I2C SDA** | 4,7 kΩ an 3V3 | `api:3981` |
| 13 | PB6 (TX) | **Reserve**. Optional QT1070-CHANGE (Open-Drain, 47 kΩ an VDD) **nur mit 1 kΩ Serie**. Für Polling nicht nötig | – | [B18]; Vorbericht 3 |
| **14** | **PB7 (RX)** | **CHAOS-Taster** gegen GND | **1 kΩ Serie**, interner Pull-up, in der App `expansion_disable` + `furi_hal_serial_control_acquire` | Vorbericht 3 (`expansion.h:43-47`, `gpio_app.c`) |
| 15 | PC1 | **Poti 3** (ADC) | wie Rev 2.3 | `:129-133` |
| 16 | PC0 | **Poti 4** (ADC) | wie Rev 2.3 | `:134-138` |
| 17 | PB14 | LED | wie Rev 2.3 | `:139-143` |

Der 7. QT1070-Kanal ist Reserve. Er könnte z. B. ein „HOLD“-Pad werden oder ein Touch-CHAOS-Pad. Dann bliebe PB7 frei, der CHAOS-Taster würde aber entfallen, was nicht der Vorgabe entspricht.

### 4.6 Pads bei 70 mm Breite (Schätzung)

- **1 Reihe × 6:** 6 × 8 mm + 5 × 3,5 mm = 65,5 mm. Bleiben ca. 2,25 mm je Rand, Höhe ca. 12–14 mm. AN2934: Breite min/typ 3/6 mm, Abstand min/typ 3/6 mm (Vorbericht S14). Das liegt am unteren Rand der Empfehlung.
- **2 × 3:** 3 × 12 mm + 2 × 4 mm = 44 mm breit, 2 × 12 mm + 4 mm = 28 mm hoch. Komfortablere Pads, mehr Höhe.
- Beides muss im Layout geprüft werden, Abstand zur PA7-PWM und zum LM386 maximieren (Vorbericht 1d).

---

## 5. Touch-IC-Vergleich (≥ 6 Kanäle, SOIC/SOP/SSOP)

| IC | Kanäle | Gehäuse | VDD | I2C | LCSC-Lager / Preis | JLC-Klasse | Bewertung | Quelle |
|---|---|---|---|---|---|---|---|---|
| **AT42QT1070-SSUR** | 7 (I2C); Standalone nur 4 + Guard | **SOIC-14** | 1,8–5,5 V | 0x1B fest, 400 kHz, Stretching | **425 Stk**; 2,6537 $ (1+) … 1,7407 $ (100+). Farnell BE: 16.715 Stk, 1,10 € (1+) | **Extended** | **Empfehlung** | [B4] [B5] [B18]; Vorbericht S6 |
| AT42QT2120-SU | 12 | SOIC-20 (300 mil) | 1,8–5,5 V | 0x1C | **Out of Stock**, ab 2,0561 $. Farnell NL: 948 Stk, 1,43 € | nicht verifiziert | Reserve, wenn mehr Kanäle nötig | [B6]; Vorbericht S1 |
| AT42QT2120-XU | 12 | TSSOP-20 | – | – | Out of Stock, ab 2,2927 $ | nicht verifiziert | TSSOP = Handlöten schwer [B31] | [B7] |
| Microchip CAP1206-1-SL | 6 | SOIC-14 (LCSC-Tabelle; Seitentext widersprüchlich: DFN-10) | 3–5,5 V | SMBus/I2C | **Out of Stock**; 0,9535 $ (1+) … 0,8841 $ (100+) | nicht verifiziert | genau 6, ohne Reserve. Nicht lieferbar | [B8] |
| Microchip CAP1208-1-SL-TR | 8 | SOIC-14 | 3–5,5 V | SMBus/I2C | **3 Stück**, ab 1,7575 $ | nicht verifiziert | Lager zu klein | [B9] |
| Microchip CAP1298-1-SL | 8 | SOIC-14 | nicht verifiziert | nicht verifiziert | JLC: 4 Stück | nicht angezeigt | Lager zu klein | [B10] |
| Holtek **BS8112A-3** | 12 | SOP-16 (Raster nicht verifiziert, üblich 1,27 mm) | 2,2–5,5 V | 0x50, **max. 100 kbps**, Stretching, **Slave-Timeout** | **931 Stk**, ab 0,373 $ | **Extended** | günstigste Alternative. Timeout beim Bit-Bang ist ein Risiko | [B13] [B14] [B15] |
| Holtek BS8116A-3 | 16 | SSOP-20 (150 mil) / SOP-20 (300 mil) | 2,2–5,5 V | wie BS8112A-3 | C89208: 368 Stk, ab 0,3324 $. C115090: Out of Stock | nicht verifiziert | SSOP schwerer von Hand | [B11] [B12] [B15] |
| Tontek TTP229-BSF | 8/16 | SSOP-28 | 2,4–5,5 V | **kein I2C** (2-Draht) | Out of Stock | nicht verifiziert | nein | Vorbericht S12/S13 |
| Infineon CY8CMBR3108 | 8 | **QFN-16** | – | I2C | LCSC C462528: Lager nicht geprüft | nicht verifiziert | QFN = nein | Suchergebnis LCSC/Elnec (Titel) |
| Microchip CAP1188 | 8 | QFN-24 | 3,0–3,6 V | – | – | Extended | nein | [B17]; Vorbericht S7 |
| Microchip CAP1203 | 3 | TDFN-8 | – | – | – | Extended | zu wenige Kanäle | [B16] |
| Azoteq IQS7222A | 8+ | QFN20/WLCSP | – | I2C | – | – | nein | Vorbericht S11 |

---

## 6. Offene Punkte

1. JLC-Endpreis mit echter Gerber/BOM/CPL im Online-Rechner bestätigen. Die 12,78 $ Fixkosten stammen aus einem JLC-Blog mit Preisstand 9.10.2026 [B2].
2. LCSC-Lager QT1070 (425 Stück) schwankt. Für Serien die Teile vorab bei JLC einlagern oder Global Sourcing nutzen (laut Forum [B30], nicht verifiziert).
3. QT1070-Detailbeschaltung (MODE-, RESET-, CHANGE-Pin im Comms-Modus) aus dem Datenblatt übernehmen [B18]. Hier nur auszugsweise geprüft.
4. Soft-I2C auf echter Hardware testen, zusammen mit laufendem Audio-ISR. Das Verhalten bei Debug-Flag = an prüfen.
5. Empfindlichkeit von 8-mm-Pads (1 × 6) bzw. eines Touch-Moduls mit Stiftleiste am Muster messen.
6. Versand und Einfuhrumsatzsteuer JLC → DE sind nicht eingerechnet (nicht verifiziert).

---

## Quellenverzeichnis (Abruf 2026-11-05)

| Nr. | Inhalt | URL |
|---|---|---|
| B1 | JLCPCB „98 PCB Assembly FAQs“ (Setup 8 $, Stencil 1,50 $, 3 $/Extended, 0,0017 $/Lötstelle, 90 % in 24 h) | https://jlcpcb.com/help/article/98-PCB-Assembly-FAQs |
| B2 | JLCPCB Blog „How to Reduce Prototype PCB Assembly Cost“ (Preisstand 9.10.2026: Economic 8,18/1,53/3,07 $, Standard 25,56/8,21/1,53 $) | https://jlcpcb.com/blog/reduce-pcb-assembly-cost-prototype |
| B3 | JLCPCB PCB Assembly Capabilities (Economic 2–50 Stk, Standard ≥ 70 × 70 mm) | https://jlcpcb.com/capabilities/pcb-assembly-capabilities |
| B4 | LCSC AT42QT1070-SSUR C461610 | https://www.lcsc.com/product-detail/C461610.html |
| B5 | JLCPCB Part AT42QT1070-SSUR (Extended) | https://jlcpcb.com/partdetail/MICROCHIP-AT42QT1070SSUR/C461610 |
| B6 | LCSC AT42QT2120-SU C1522282 | https://www.lcsc.com/product-detail/touch-sensors_microchip-tech-at42qt2120-su_C1522282.html |
| B7 | LCSC AT42QT2120-XU C1522278 | https://www.lcsc.com/product-detail/C1522278.html |
| B8 | LCSC CAP1206-1-SL C148030 | https://www.lcsc.com/product-detail/touch%20sensors_microchip%20tech_cap1206-1-sl_C148030.html |
| B9 | LCSC CAP1208-1-SL-TR C2652140 | https://www.lcsc.com/product-detail/Touch-Sensors_Microchip-Tech-CAP1208-1-SL-TR_C2652140.html |
| B10 | JLCPCB Part CAP1298-1-SL C1522287 | https://jlcpcb.com/de/partdetail/MicrochipTech-CAP1298_1SL/C1522287 |
| B11 | LCSC Holtek BS8116A-3 C89208 | https://www.lcsc.com/product-detail/C89208.html |
| B12 | LCSC Holtek BS8116A-3 C115090 | https://lcsc.com/product-detail/Touch-Sensors_Holtek-Semicon-BS8116A-3_C115090.html |
| B13 | LCSC Holtek BS8112A-3 C91296 | https://www.lcsc.com/product-detail/C91296.html?s_z=t_b_FH |
| B14 | JLCPCB Part BS8112A-3 (Extended) | https://jlcpcb.com/partdetail/HoltekSemicon-BS8112A3/C91296 |
| B15 | Holtek AN0366S, I2C der BS81x-3 (0x50, 100 kbps, Stretching, Timeout) | https://emakefun-docs.readthedocs.io/zh_CN/latest/sensors/base_modules/matrix_keyboard_module_v2.0/BS8116A-3.pdf |
| B16 | JLCPCB Part CAP1203-1-AC3-TR | https://jlcpcb.com/partdetail/C2652075 |
| B17 | JLCPCB Part CAP1188-1-CP-TR | https://jlcpcb.com/partdetail/C2652057 |
| B18 | Datenblatt AT42QT1070, 9596C–AT42–05/2013 (= Vorbericht S5) | https://www.physics.utoronto.ca/~astummer/Archives/2014%20%20DDS%20Comb/Docs/Atmel%20AT42QT1070,%20touch%20sensor,%207-channel.pdf |
| B19 | JLCPCB Part 100 nF 0805 C49678 (Basic) | https://jlcpcb.com/partdetail/YAGEO-CC0805KRX7R9BB104/C49678 |
| B20 | JLCPCB Part 10 kΩ 0805 C17414 (Basic) | https://jlcpcb.com/partdetail/0805W8F1002T5E/C17414 |
| B21 | LCSC 10 kΩ 0805 C17414 (ab 0,0015 $) | https://www.lcsc.com/product-detail/Chip-Resistor-Surface-Mount_UNI-ROYAL-Uniroyal-Elec-0805W8F1002T5E_C17414.html |
| B22 | PCBWay „How to Get $29 PCB Assembly“ (21.10.2026) | https://www.pcbway.com/blog/PCB_Assembly/How_to_Get_29_PCB_Assembly_and_Meet_the_Requirements_e334dbde.html |
| B23 | PCBWay Assembly FAQ (keine Listenpreise) | https://pcbway.com/assembly-faq.html |
| B24 | Aisler „Our Simple Pricing“ (27.08.2023) | https://community.aisler.net/t/our-simple-pricing/102 |
| B25 | Aisler Startseite DE („Innerhalb von 6 Werktagen“) | https://aisler.net/de |
| B26 | Eurocircuits PCB Proto Assembly | https://www.eurocircuits.com/pcb-assembly-proto/ |
| B27 | Eurocircuits Prototypes 3+3 | https://www.eurocircuits.com/?p=8922 |
| B28 | Multi-CB EMS | https://multi-circuit-boards.eu/en/ems-provider-electronics-manufacturing.html |
| B29 | Multi-CB SMD-Schablonen (ab 9,90 €) | https://www.multi-circuit-boards.eu/en/pricing/smd-stencils.html |
| B30 | mikrocontroller.net „Platine bestücken lassen“ (Sept. 2023) | https://www.mikrocontroller.net/topic/559339 |
| B31 | mikrocontroller.net Artikel „SMD Löten“ | https://www.mikrocontroller.net/articles/SMD_L%C3%B6ten |
| B32 | SparkFun „SMD How To – 7“ | https://www.sparkfun.com/tutorials/101 |
| B33 | KiCad-Forum „SOIC-8 handsolder“ (Sept. 2025) | https://forum.kicad.info/t/soic-8-handsolder/64100 |
| B34 | Kunkune SMD Practice Kit (NE555/CD4017 SOIC) | https://kunkune.co.uk/shop/soldering-kits/soldering-practice-kit-smd-smt-training-for-beginners/ |
| B35 | openelab SMD-Lötübungsbrett (SO-8/SO-16) | https://openelab.io/de/products/smd-components-soldering-practice-board-kit |
| B36 | Electrokit Lödövning ytmonterad | https://www.electrokit.com/en/lodovning-ytmonterad |
| B37 | Tindie SMD Star (nur 0805) | https://www.tindie.com/products/TomKeddie/smd-star-learn-to-smd-solder-kits |
| B38 | Adafruit 1362 AT42QT1070 Standalone 5-Pad | https://www.adafruit.com/product/1362 |
| B39 | exp-tech.de Adafruit 1362 | https://exp-tech.de/en/products/adafruit-standalone-5-pad-capacitive-touch-sensor-breakout-at42qt1070 |
| B40 | Adafruit 1982 MPR121 Breakout | https://www.adafruit.com/product/1982 |
| B41 | RobotDyn TTP229 16-Key Modul | https://www.robotdyn.com/16-keys-capacitive-touch-ttp229-i2c-module |
| B42 | Sigmanortec TTP226 8CH Modul | https://sigmanortec.ro/en/8ch-ttp226-capacitive-touch-sensor-module |
| B43 | microchipusa QT113H-D (Obsolete, 8-DIP) | https://www.microchipusa.com/product/microchip-technology/sensor-capacitive-touch/QT113H-D |
| B44 | DigiKey QT110-DG (8-PDIP, sonst nicht lesbar) | https://www.digikey.de/en/products/detail/microchip-technology/QT110-DG/813723 |
| B45 | RS UK PIC16F1829-I/P (20-PDIP, mTouch 12 Kanäle, 2 × MSSP) | https://uk.rs-online.com/web/p/microcontrollers/7985282 |
| B46 | GitHub martin2250/ADCTouch @9d32d7d (README) | git clone https://github.com/martin2250/ADCTouch |

GitHub (per `git clone`, für den grep in 4.1): NaejEL/flipperzero-i2ctools @1840c30 · Tristus1er/flipperzero-i2c-tools-cli @b53daec · hleserg/flipper-fake-chip-detector @89ee443 · coolshrimp/flipperzero-xbox-post-code-reader @c50c2b4. Vorbericht-Quellen S1–S21: siehe `MACHBARKEIT_CHAOS.md`.
