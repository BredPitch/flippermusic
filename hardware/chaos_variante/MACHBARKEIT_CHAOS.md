# Machbarkeit „Music Studio Shield CHAOS“ (Variante 2 neben Rev 2.3)

Stand: 2026-11-05. Rev 2.3 bleibt unverändert. Dieses Dokument bewertet nur die zusätzliche Variante CHAOS.

## Quellenbasis und Kennzeichnung

| Kürzel | Quelle | Stand |
|---|---|---|
| **FW** | Offizielle Flipper-Firmware, lokal geklont (`fwsrc/fw`, Branch `dev`, Commit `9981d9d4aa5e`, 2026-10-30). Pfadangaben `Datei:Zeile` beziehen sich darauf. `api_symbols.csv` = `targets/f7/api_symbols.csv` (`+` = für Apps exportiert, `-` = nicht exportiert) | 2026-10-30 |
| **PIN** | ST „STM32_open_pin_data“, `mcu/STM32WB55RGVx.xml` (GitHub STMicroelectronics/STM32_open_pin_data, Commit `7d1f1514ed55`) – maschinenlesbare Pin-/Signalliste von ST, ersetzt hier das Datenblatt (st.com-PDF war für mich nicht abrufbar) | 2026-06-29 |
| **CAT** | Offizieller App-Katalog (GitHub flipperdevices/flipper-application-catalog, Commit `b18e8c4bae9e`) | 2026-11-01 |
| **APP** | Eigene App `flipper_music_app_v2` (Rev 2.3), `/mnt/user-data/outputs/flipper_music_app_v2/` | – |
| [Sx] | Web-Quellen, siehe Quellenverzeichnis am Ende (alle per WebFetch geöffnet, sofern nicht anders vermerkt) | Abruf 2026-11-05 |

**„nicht verifiziert“** = Aussage ist plausibel bzw. eine Schätzung, aber nicht mit einer der obigen Quellen belegt.
Ampel: 🟢 machbar mit geringem Risiko · 🟡 machbar mit Einschränkungen/Aufwand/Prüfbedarf · 🔴 nicht empfohlen.

---

## 0. Kurzfazit

1. **Touch:** Der eingebaute TSC des STM32WB55 ist für eine Tastatur **unbrauchbar** (am Header nur PB6/PB7 und PB14 als TSC-IOs, ergibt höchstens 1 Kanal). Empfohlen wird **Microchip AT42QT2120** (12 Kanäle, davon 3 als Slider nutzbar, 1,8–5,5 V, I2C, fest 0x1C) an **I2C3 = PC0 (SCL) / PC1 (SDA)**. Das IC gibt es nur als SOIC-20/TSSOP-20/VQFN, also kein THT. Deshalb Vorschlag: ein kleiner **„Touch-Block“ ab Werk vorbestückt**, der Rest der Platine bleibt THT.
2. **Pins:** Durch I2C auf PC0/PC1 fällt ein Poti weg (3 statt 4). SHIFT zieht auf PB6 (Pin 13) um, der **CHAOS-Taster kommt auf PB7 (Pin 14)**. Beide brauchen einen 1-kΩ-Serienwiderstand, weil der Flipper diese Pins standardmäßig für Log-UART und Expansion-Erkennung nutzt.
3. **Kernproblem der Chaos-Quellen ist TIM1:** Das Audio-PWM von Rev 2.3 (PA7) benutzt TIM1. Genau diesen Timer belegen auch IR-Senden, LF-RFID, iButton-Emulation und NFC. Ohne Umbau sind deshalb vor allem **Empfangs-/Sensor-Quellen** gleichzeitig mit Audio möglich: IR-Empfang, Sub-GHz-Empfang, Vibro, LED, Sensoren und RNG. Eine Option B (Audio auf PA4/LPTIM2) würde TIM1 freimachen, kostet aber eine neue Audio-Engine.
4. **Sub-GHz-Senden als Audio-Stream ist 🔴.** Kurze Sync-Bursts innerhalb der Regionssperre sind 🟡 und rechtlich zu prüfen.

---

## 1. Kapazitive Bedienung

### 1a) STM32WB55 Touch Sensing Controller (TSC)

| Prüfpunkt | Befund | Beleg |
|---|---|---|
| TSC im Chip vorhanden? | Ja. Peripherie `TSC` ist im Pin-Modell aufgeführt. Die Registerstruktur `TSC_TypeDef` und `TSC_BASE` existieren in CMSIS | PIN Z.51 (`<IP InstanceName="TSC" …>`); `lib/stm32wb_cmsis/Include/stm32wb55xx.h:730, 994, 1156` |
| TSC-IOs gesamt (Gehäuse RGVx) | G1: PB12, PB13, PB14, PB15 · G2: PB4, PB5, PB6, PB7 · G3: PA15, PC10, PC11, PC12 · SYNC: PB10 | PIN Z.332–369, 422–457, 479–525, 286 |
| Davon am Flipper-Header | **PB6 = TSC_G2_IO3 (Pin 13)**, **PB7 = TSC_G2_IO4 (Pin 14)**, **PB14 = TSC_G1_IO3 (Pin 17)** | PIN Z.505–525, 353–359; Header-Nummern: FW `targets/f7/furi_hal/furi_hal_resources.c:122, 127, 142` |
| Restliche IOs derselben Gruppen | G1: PB12 = Taste RECHTS, PB13 = RFID_OUT, PB15 = SPI_D_MOSI (Display). G2: PB4 = SPI_R_MISO, PB5 = SPI_R_MOSI (Funk-SPI). Alle intern belegt | FW `furi_hal_resources.h:123-124, 170-171, 203-204, 208-211` |
| Folge | Eine TSC-Gruppe braucht 1 IO für den Abtastkondensator plus ≥ 1 Sensor-IO in **derselben** Gruppe. Mit G2 (PB6+PB7) ergibt das **genau 1 Touch-Kanal**. G1 ist nicht nutzbar, weil kein zweiter freier IO existiert | Ableitung aus obigen Zeilen. Gruppen-/Cs-Prinzip: ST AN4312 [S15] |
| Aus App nutzbar? | Teilweise. Takt über `furi_hal_bus_enable(FuriHalBusTSC)` (`furi_hal_bus.h:16`, Export `api_symbols.csv:1364`), Alternativfunktion `GpioAltFn9TSC` (`furi_hal_gpio.h:135`), Registerzugriff per CMSIS. **Keine** `FuriHalInterruptId` für TSC (`furi_hal_interrupt.h:13-63`), also nur Polling. ST-HAL-TSC (`lib/stm32wb_hal/Src/stm32wbxx_hal_tsc.c`) ist nicht exportiert (kein Treffer in `api_symbols.csv`) | wie angegeben |
| Zusatzkonflikt | PB6/PB7 sind USART1 (Log-Ausgabe standardmäßig aktiv, Expansion-Erkennung). Siehe Abschnitt 3 | FW `furi_hal_rtc.h:75`, `expansion_settings.c:24-27` |
| **Bewertung** | 🔴 für Tastatur/Slider. Ein einzelnes Chaos-Pad wäre möglich, verbraucht aber beide UART-Pins | – |

### 1b) Touch-Controller-ICs über I2C am Header

**Firmware-Seite (belegt):**
- `furi_hal_i2c_handle_external` ist exportiert (`api_symbols.csv:3923`), ebenso `furi_hal_i2c_acquire/release/read_mem/write_mem/is_device_ready/trx` (`api_symbols.csv:1453-1469`).
- Pins: **PC0 = I2C3_SCL**, **PC1 = I2C3_SDA**, AF4, Open-Drain, **ohne interne Pull-ups** (`targets/f7/furi_hal/furi_hal_i2c_config.c:132-135`). Das bestätigt auch ST: PC0 → `I2C3_SCL`, PC1 → `I2C3_SDA` (PIN Z.105-116). Also sind **externe Pull-ups nötig**.
- Bustakt fest **100 kHz** (`furi_hal_i2c_config.c:144`). Beim Freigeben werden PC0/PC1 wieder analog geschaltet (`furi_hal_i2c_config.c:151-159`).
- PC0/PC1 sind zugleich LPUART-RX/TX (`furi_hal_serial.c:71-72`). Das ist nur relevant, wenn ein Nutzer in den Einstellungen „Log Device = LPUART“ wählt (Standard ist USART: `furi_hal_rtc.h:75`).

**Bauteilvergleich:**

| IC | Kanäle / Slider | Versorgung | Bauform (lötbar?) | Lieferstatus / Preis | Quelle |
|---|---|---|---|---|---|
| **Microchip AT42QT2120** | 1–12 Tasten. „Three of the keys can be used … for a slider or wheel“ (nur Kanäle 0–2), dann ≤ 9 Tasten. I2C **fest 0x1C**, ≤ 400 kHz, CHANGE-Pin (Open-Drain, 47 k Pull-up). Keine Cs-Kondensatoren nötig, Rs 4,7–20 kΩ je Kanal | 1,8–5,5 V | SOIC-20 / TSSOP-20 / VQFN-20. **Kein THT**. SOIC ist mit Flussmittel von Hand lötbar (nicht verifiziert für Anfänger) | Farnell NL: **948 Stück lagernd, 1+ = 1,43 €, 100+ = 1,26 €** (Lebenszyklus dort nicht angegeben). LCSC C1522282: „Out of Stock“, ab 2,0561 $. DigiKey führt -SU/-SUR (20-SOIC) | Datenblatt 9634E–AT42–06/12 [S2]; [S1]; [S3]; [S4] |
| **Microchip AT42QT1070** | 1–7 Tasten (I2C-Modus), kein Slider im Datenblatt. I2C **fest 0x1B**, kollidiert also nicht mit QT2120 | 1,8–5,5 V | **SOIC-14** / VQFN-20. Kein THT | Farnell BE: **16.715 lagernd, 1+ = 1,10 €** | Datenblatt 9596C–AT42–05/2013 [S5]; [S6] |
| **Microchip CAP1188** | 8 Kanäle + 8 LED-Treiber. Slider im Datenblatt nicht erwähnt. I2C/SMBus oder SPI, Adresse per Widerstand an ADDR_COMM | **3,0–3,6 V** | **nur QFN-24 4×4 mm**, für Anfänger nicht lötbar | Preis/Status: nicht verifiziert (DigiKey-Seite ohne Preis gerendert) | Datenblatt DS00001620C [S7]; [S8] |
| **NXP MPR121** | 12 Elektroden (+1 simuliert), I2C | – | – | **Abgekündigt.** NXP-Seite: „no longer manufactured (discontinued)“. Laut Forum endete die „Longevity“ 2019 | [S9]; [S10] |
| **Azoteq IQS7222A** | 8 Self-Cap / 9 Mutual / 4 induktiv, I2C | nicht verifiziert | QFN20 / WLCSP18, nicht anfängertauglich | nicht verifiziert | [S11] |
| **Tontek TTP229(-BSF)** | 8 oder 16 Tasten. **„2-wires serial output“**, also kein Standard-I2C (I2C-Modus nur bei manchen Gehäusevarianten, Adressschema im Datenblatt nicht beschrieben) | 2,4–5,5 V (LCSC) | SSOP-28 (0,635-mm-Raster nicht verifiziert), schwieriger als SOIC | LCSC C82529: „Out of Stock“, ab 0,3697 $. Datenblatt Ver 1.3 von 2010 | [S12]; [S13] |

**Bewertung 1b:** 🟢 technisch, 🟡 wegen Bestückung. **AT42QT2120** ist die beste Wahl: lieferbar (Farnell), 3,3 V-tauglich, Slider-Unterstützung, wenige Bauteile, gängiges SOIC.

### 1c) Reine Software-Kapazitätsmessung (GPIO + Widerstand)

- **Prinzip** (Referenz: Arduino-Bibliothek CapacitiveSensor, GitHub PaulStoffregen/CapacitiveSensor @aa01848, `CapacitiveSensor.cpp:156-191`): Ein Sende-Pin geht auf HIGH. Gezählt wird, bis der Empfangs-Pin (Pad + hochohmiger Widerstand) umschaltet. Die Bibliothek sperrt dafür kurz die Interrupts (`noInterrupts()`, Z.156, 177).
- **Flipper-Werkzeuge vorhanden:** `furi_hal_gpio_init` (`api_symbols.csv:1432`), `furi_hal_gpio_read/write` als Inline (`furi_hal_gpio.h:232, 262`), Zyklenzähler-Timer `furi_hal_cortex_timer_get` (`api_symbols.csv:1389`, nutzt `DWT->CYCCNT`: `furi_hal_cortex.c:11-23`).
- **Grenzen:**
  - Je Pad 1 GPIO. Frei wären nur PB6, PB7, PA13, PA14 (PA13/PA14 = SWD, `furi_hal_resources.c:108-118` mit `.debug = true`). Das reicht für **maximal ca. 3 Pads**, nicht für eine Tastatur.
  - Messjitter durch den Audio-Interrupt mit 15,625 kHz (APP `music_studio.h:15`). Sperrt man die IRQs, gibt es Audio-Aussetzer (nicht verifiziert, aber naheliegend).
  - Interne Pull-up-Werte des STM32WB als Ladewiderstand: nicht verifiziert.
- **Bewertung:** 🔴 für Tastatur. 🟡 für ein einzelnes Chaos-Pad (z. B. Sende-Pin PA14, Empfang PA13; dann ist kein SWD-Debugging möglich, solange die App läuft).

### 1d) Empfehlung Touch + Pad-Gestaltung

**Lösung:** AT42QT2120 im **Comms-Modus** an I2C3. Belegung: **Kanäle 0–2 = Slider (Pflicht laut Datenblatt) + Kanäle 3–10 = 8 Tasten (eine diatonische Oktave C–C')**. Kanal 11 bleibt frei/Reserve (z. B. „HOLD“-Pad).
Alternative ohne Slider: 12 Tasten = eine chromatische Oktave [S2].

**Beschaltung (aus Datenblatt [S2]):** SDA/SCL mit Pull-ups 1–10 kΩ (Vorschlag 4,7 kΩ an 3V3, Pin 9). Rs 4,7–20 kΩ je Kanal (Vorschlag 10 kΩ). CHANGE ist Open-Drain mit 47 kΩ an VDD; er wird nicht mit dem Flipper verbunden (Polling per I2C genügt). Keine Cs nötig. Die übrigen Pins (RESET, MODE usw.) werden nach Datenblatt beschaltet; die Pinbelegung im Detail ist nicht verifiziert, sie muss beim Schaltplan aus dem Datenblatt übernommen werden.

**Pad-Regeln (konsolidiert):**

| Parameter | Microchip AN2934 [S14] | ST AN4312 Rev 10 [S15] | Vorschlag CHAOS |
|---|---|---|---|
| Tastengröße | H 8/12/20 mm (min/typ/max), W 3/6/20 mm. Breite ≥ Fingergröße + 2 × Overlay-Dicke | ≥ 6 mm Ø (≥ 4 × Paneldicke) | **10 × 12 mm**, Ecken verrundet (AN2934: gegen ESD) |
| Abstand Taste–Taste | 3 min / 6 typ, „4 mm + Abdeckdicke“ | ≥ 2 × Paneldicke, 2 mm (andere Bank) bzw. 4–5 mm empfohlen | **4 mm** |
| Abstand zu Masse (gleiche Lage) | 1 / **2** / 3 mm | ≥ 2 mm, 4–5 mm empfohlen | **2–3 mm** |
| Masse-Schraffur Rückseite | passiv 25 % oder 50 % | 15 % (Sensorlage) / 10 % (Gegenseite) | **Rückseite unter den Pads ca. 25 % Gitter** (Kompromiss beider Guides, Wert ist eine Wahl, nicht verifiziert) |
| Slider | interpoliert: H 8/12/20, Pitch 8/16/30, Spalt 0,5/1/1,5 mm | linear: 20–50 mm lang, 1 ≤ h ≤ 15 mm, Spalt ≤ 0,5 mm; interlaced bis 60 mm | **ca. 55–60 × 12 mm**, 3 Elektroden mit Zahnung, Spalt 0,5–1 mm. Exakte Form nach Microchip-Slider-Vorgabe für QT2120 (nicht verifiziert) |
| Abdeckung | – | Panel bis 2 mm, dünner ist besser | **Lötstopplack über den Pads, kein offenes Kupfer.** Bestückungsdruck auf Pads: nicht verifiziert, ob unkritisch |
| Leiterbahnen | – | < 10 cm, so dünn wie möglich | dünn (z. B. 0,2 mm), kurz; **Abstand zur PA7-PWM-Leitung und zum LM386 maximieren** |
| Beispiel Microchip-Kit | 10 mm Ø, 1,5 mm Schirmring, 1 mm Abstand [S16] | – | – |

**Platzbedarf:** 8 Tasten à 10 mm + 7 × 4 mm = 108 mm in einer Reihe, das passt nicht auf 70 mm. Bei 2 × 4 Tasten: 4 × 10 + 3 × 4 = 52 mm breit, 2 × 12 + 4 = 28 mm hoch, plus Slider ca. 16 mm hoch. Auf 70 × 56 mm kollidiert das mit 3 Potis, 3 Tastern, LM386 und Klemme. **Folge:** Die CHAOS-Platine wird größer, Vorschlag ca. 100 × 56 mm. Das ist eine Schätzung (nicht verifiziert) und muss im Layout geprüft werden, inklusive Mechanik am Flipper.

---

## 2. Flipper-Schnittstellen als Klangquelle

### 2.0 Ressourcenkonflikte (zentral)

| Hardware-Ressource | Benutzt von | Beleg |
|---|---|---|
| **TIM1** | **Audio-PWM PA7 (Rev 2.3-App)** | `furi_hal_pwm.c:23-49`; APP `audio_engine.c:536-541` |
| | IR-Senden (DMA-Timer) | `furi_hal_infrared.c:32` |
| | LF-RFID Lesen und Feld-Timeout | `furi_hal_rfid.c:12, 36, 63` |
| | iButton-Emulation | `furi_hal_ibutton.c:12-14` |
| | NFC Frame-Wait-Timer | `furi_hal_nfc_timer.c:41-45` |
| **TIM2** | IR-Empfang | `furi_hal_infrared.c:31` |
| | Sub-GHz Async-RX/TX | `furi_hal_subghz.c:472, 729` |
| | LF-RFID Emulation/Capture/Feldzähler | `furi_hal_rfid.c:18, 23, 32` |
| **TIM16** | interner Lautsprecher | `furi_hal_speaker.c:12` |
| **TIM17** | NFC Block-TX-Timer | `furi_hal_nfc_timer.c:52` |
| **LPTIM2** | nur PWM-HAL auf PA4, sonst frei | `furi_hal_pwm.c:50-71`; keine weiteren Nutzer per grep |
| **SPI_R (gemeinsamer Bus)** | CC1101 (Sub-GHz) und ST25R3916 (NFC). `furi_hal_nfc_acquire()` hält den SPI-Handle | `furi_hal_spi_config.c:93-94`; `furi_hal_nfc.c:262` |

**Folge Option A (Audio bleibt auf PA7/TIM1, kompatibel mit Rev 2.3-App):** Gleichzeitig mit Audio gehen alle Quellen ohne TIM1. Quellen mit TIM1 laufen nur mit Audio-Pause.
**Option B (Audio auf PA4/LPTIM2):** LPTIM2 hat **kein Repetition-Register** (`LPTIM_TypeDef` enthält nur ISR, ICR, IER, CFGR, CR, CMP, ARR, CNT, OR: `stm32wb55xx.h:380-389`). Der Sample-Takt muss daher aus dem PWM-Takt abgeleitet werden, z. B. 64 MHz/2048 = 31,25 kHz PWM (11 bit) mit jedem 2. Interrupt als Sample (15,625 kHz). Das Interrupt-Ziel `FuriHalInterruptIdLpTim2` existiert (`furi_hal_interrupt.h:53`, `furi_hal_interrupt_set_isr` exportiert `api_symbols.csv:1497`). Nachteil: Der Träger liegt näher am Hörbereich, man braucht ein steileres RC-Filter und eine neue Audio-Engine. 🟡, Aufwand ca. 2–4 Tage (Schätzung).

### 2.1 Bewertung je Schnittstelle

| Schnittstelle | API (exportiert?) | Was wird hörbar? | Aufwand (Schätzung) | Risiken | Ampel |
|---|---|---|---|---|---|
| **IR-Empfang** | `infrared_worker_*` (`api_symbols.csv:2129-2145` +). Rohsignal `infrared_worker_get_raw_signal` (2132). Low-Level `furi_hal_infrared_async_rx_*` (1479-1483 +, nutzt **TIM2**). Pin `gpio_infrared_rx` = PA0 (`furi_hal_resources.h:140-141`, Export 3959) | Fernbedienungs-Bursts (demoduliert, Empfänger 38 kHz ±5 % [S17]) als Gate/Ringmodulator/Trigger. Einfachste Variante: PA0-Pegel direkt im Audio-ISR lesen (dann ohne Timer). Pulsdauern → Tonhöhen | 0,5–1 Tag | gering. Ohne TIM1 läuft es gleichzeitig mit Audio | 🟢 |
| **IR-Senden „Licht-Audio“** | Eigener TIM1-Kanal: PB9 = **TIM1_CH3N** (PIN Z.92-101). Die FW nutzt dafür ebenfalls CH3/CH3N + AF1 (`furi_hal_infrared.c:358-367, 663-664`). Weil die App TIM1 schon besitzt, kann CH3N **parallel zur Audio-PWM mit gleichem Compare-Wert** laufen | IR-LED strahlt das 250-kHz-PWM-Audio ab. Ein zweites Gerät mit Fotodiode + Verstärker hört mit. Ein TSOP-Empfänger (38 kHz) dekodiert das **nicht** | 1 Tag Software. Empfänger-Hardware separat | PB9 steht in der FW unter „Dangerous pins, may damage hardware“ (`furi_hal_resources.c:146-156`). TX-Leistung 300 mW [S17]. Dauerbetrieb mit hohem Tastgrad thermisch **nicht verifiziert** → Tastgrad begrenzen, nur Bursts | 🟡 |
| **IR-Senden Protokoll** (z. B. NEC an TV oder zweiten Flipper je Takt) | `infrared_send`, `infrared_send_raw(_ext)` (2110-2112 +). `furi_hal_infrared_async_tx_*` (1484-1488 +) nutzt **TIM1** | Musik steuert ein Fremdgerät, oder ein zweiter Flipper empfängt Noten-Codes | 1 Tag | In Option A nur mit Audio-Pause (z. B. Takt-Ende). Stock-IR-App wählt bei „Auto“ PA7 als TX, wenn PA7 mit Pull-up LOW gelesen wird (`furi_hal_infrared.c:710-723`, `infrared_app.c:489-500`). Shield-Schaltung daraufhin prüfen (nicht verifiziert, betrifft auch Rev 2.3) | 🟡 |
| **Sub-GHz-Empfang** | `subghz_devices_*` (3514-3543 +), Presets z. B. `subghz_device_cc1101_preset_ook_650khz_async_regs` (4203 +), `furi_hal_subghz_get_rssi` (1733 +), `subghz_devices_set_async_mirror_pin` (3534 +) | (1) **Roh-Flanken**: Async-RX-Callback (TIM2) setzt Pegel, der Audio-ISR mischt ihn → „Scanner-Rauschen“. (2) **RSSI** (dBm) als Pitch/Filter-LFO. Vorbild: offizielle Sub-GHz-App spiegelt RX auf den Lautsprecher (`applications/main/subghz/helpers/subghz_txrx.c:442`). Drittanbieter „Radio Scanner“ (CAT `Sub-GHz/radio_scanner`, Quelle RocketGod @238513c, `radio_scanner_app.c:137`) tut das ebenso | 1–2 Tage | Nicht gleichzeitig mit NFC (gemeinsamer SPI-Bus). Empfang ist regulatorisch unkritisch | 🟢 |
| **Sub-GHz-Senden** | `furi_hal_subghz_tx` (1756 +) liefert `false`, wenn die Frequenz nicht in der Region erlaubt ist (`furi_hal_subghz.c:305-306, 362-367`). Region EU: 433,05–434,79 und 868,15–868,55 MHz (`furi_hal_region.c:17-33`). `furi_hal_region_set` ist **exportiert** (1604 +) → darf nicht missbraucht werden | Audio-Streaming per OOK/FSK zu zweitem Gerät; oder nur **Tempo-Sync-Burst** pro Takt/Takt-Gruppe | 2–3 Tage | **Recht (DE):** Vfg. 91/2025 der BNetzA (Ablöse von Vfg. 133/2019): 433,05–434,79 MHz 1 mW ERP ohne Tastgrad-Grenze oder 10 mW ERP mit Arbeitszyklus ≤ 10 %; 434,04–434,79 MHz 10 mW bei ≤ 25 kHz Bandbreite bis 100 %; 868,0–868,6 MHz 25 mW, ≤ 1 % oder Zugangsverfahren. Bezugszeitraum 1 h [S19][S20] (WebFetch-Zusammenfassung des PDFs; bitte Originaltabelle prüfen). Flipper-Angabe „TX power: -20 dBm max“ [S17] widerspricht dem Feld `power_limit = 12` in `furi_hal_region.c:24` (Einheit dBm laut `region.c:43`). Das Feld wird beim Senden **nicht ausgewertet** (grep: einziger Nutzer `applications/services/region/region.c:37`). Tatsächliche ERP **nicht verifiziert**. Keine Rechtsberatung | Streaming 🔴, Sync-Burst 🟡 |
| **NFC: Feld erkannt → Trigger** | `furi_hal_nfc_acquire` (1516 +), `furi_hal_nfc_field_detect_start/stop` (1520-1521 +), `furi_hal_nfc_field_is_present` (1522 +). Implementierung nur über SPI-Register des ST25R3916 (`furi_hal_nfc.c:416-455`), kein TIM1 | Handy/Kartenleser an den Flipper halten → Fill/Breakdown/Sample-Trigger | 1 Tag | In offiziellen Apps **ungenutzt** (grep ohne Treffer), Verhalten nicht praxisgeprüft. `furi_hal_nfc_acquire` blockiert den SPI-Bus für Sub-GHz (`furi_hal_nfc.c:262`) | 🟡 |
| **NFC: Tag lesen (UID → Pattern-Seed)** | `nfc_alloc`, `nfc_scanner_*`, `nfc_poller_alloc` (2912, 2961-2964, 2950 +) | Jede Karte erzeugt ein eigenes Rhythmus-Pattern | 1–2 Tage | NFC-FWT-Timer = **TIM1** (`furi_hal_nfc_timer.c:41`), in Option A nur mit Audio-Pause | 🟡 |
| **125-kHz-RFID** | `furi_hal_rfid_field_detect_*` (1614-1616 +), `furi_hal_rfid_tim_read_*` (1625-1630 +), Komparator `furi_hal_rfid_comp_*` (1611-1613 +) | Feld eines Lesers erkennen (Trigger). Oder Tag-Modulation über Komparator als Ton („Tag-Sound“). Der hörbare Frequenzbereich ist nicht verifiziert | 2 Tage | Feld-Timeout und Leseträger nutzen **TIM1** (`furi_hal_rfid.c:12, 36`) | 🔴 in Option A, 🟡 in Option B |
| **iButton / 1-Wire** | `onewire_host_*` (3001-3006 +), `furi_hal_ibutton_*` (1470-1476 +). iButton-Pin = **PB14 = Header-Pin 17** (`furi_hal_resources.c:14, 139-143`), Emulation über **TIM1** (`furi_hal_ibutton.c:12-14`) | Schlüssel-ID als Pattern-Seed | 1 Tag | Pin 17 ist in Rev 2.3/CHAOS die **LED REC**: Die Last stört den 1-Wire-Bus (Open-Drain, `furi_hal_ibutton.c:93-96`). Dazu kommt der TIM1-Konflikt | 🔴 |
| **Vibrationsmotor** | `furi_hal_vibro_on` (1796 +) = GPIO PA8 (`furi_hal_vibro.c:12-14`, `furi_hal_resources.h:190-191`). Alternativ `notification_message` + `sequence_set_vibro_on` (2978, 4191 +) | Kurze Pulse (10–50 ms) im Takt: mechanisches „Klack“ als Percussion plus Haptik. Vorbild Haptik-Spiel „bzzbzz“ (CAT `Games/bzzbzz`) | 0,5 Tag | Direkter HAL-Aufruf ignoriert die Nutzer-Einstellung „Vibro aus“. Stromspitzen → Störgeräusche auf 5 V: nicht verifiziert. PA8 hätte auch `LPTIM2_OUT`/`TIM1_CH1` (PIN Z.229-236); PWM auf den Motortreiber ist **nicht verifiziert/nicht empfohlen** | 🟢 |
| **RGB-LED** | `furi_hal_light_set` (1504 +). LP5562 am internen Power-I2C (`furi_hal_light.c:13-33`) | Kein Klang. Lichtshow synchron zum Beat, Chaos-Modus-Anzeige | 0,5 Tag | Nicht aus ISR aufrufen (I2C-Mutex). Kollidiert mit Notification-Service | 🟢 |
| **Akku/Temperatur/RNG als LFO** | `furi_hal_power_get_battery_voltage/current/temperature` (1566-1571 +, I2C an BQ27220/BQ25896: `furi_hal_power.c:417-454`). MCU-Temperatur `FuriHalAdcChannelTEMPSENSOR` + `furi_hal_adc_convert_temp` (`furi_hal_adc.c:83`, Export 1315). Hardware-RNG `furi_hal_random_get` (1596 +) | Langsame Drift-LFOs. **Feedback-Chaos:** Vibro/LED ändern den Akkustrom, der wiederum die Tonhöhe ändert. RNG für Zufallsnoten | 1 Tag | Aktualisierungsrate der Akku-Messwerte nicht verifiziert (Strom eher träge). RNG/ADC unkritisch | 🟢 (RNG/Temp) / 🟡 (Akku) |
| **Interner Lautsprecher als 2. Stimme** | `furi_hal_speaker_acquire/start/…` (1706-1713 +), TIM16. APP unterstützt TIM16 bereits (`audio_engine.c:548-559`). Gemeinsamer IRQ `FuriHalInterruptIdTim1UpTim16` (`furi_hal_interrupt.h:16`) | Zweite Chaos-Stimme (z. B. Sub-GHz-Rauschen piezo-seitig) | 1 Tag | Lautsprecher 100–2500 Hz [S17] | 🟢 |
| **Bluetooth BLE-MIDI** | Kein MIDI in der FW (grep „midi“ ohne Treffer außer Fonts/mlib). Exportiert sind aber GATT-Bausteine `ble_gatt_service_add`, `ble_gatt_characteristic_init/update` (`api_symbols.csv:741-745`) und `furi_hal_bt_change_app` (1322). Vorbild für ein eigenes Profil: `lib/ble_profile/extra_profiles/hid_profile.c` (als `fap_libs` eingebunden: `applications/system/hid_app/application.fam:26`). BLE-MIDI-UUIDs: Service `03B80E5A-EDE8-4B33-A751-6CE34EC4C700`, Characteristic `7772E5DB-3868-4112-A1A9-F2669D106BF3` (Read, Write w/o response, Notify) [S21] | Shield als drahtloser MIDI-Controller (Touch-Tasten → DAW) | 1–2 Wochen | Keine Vorlage im Katalog (CAT: nur `Media/usb_midi`, kribesk @a79eafb). Kompatibilität iOS/macOS/Windows nicht verifiziert | 🟡 |
| **USB-MIDI (Bonus)** | bestehende App `usb_midi` (CAT) | Touch-Tasten als MIDI-Keyboard | 2–3 Tage | gering | 🟢 |

**Bestehende Apps (Belege CAT):** `Infrared/ir_scope` („App allows to see incoming IR signals“), `Sub-GHz/radio_scanner` („Sub-GHz Radio Scanner with audio output to internal speaker“), `Sub-GHz/spectrum_analyzer`, `Media/usb_midi`, `Media/flizzer_tracker`, `Games/bzzbzz` („Haptic rhythm-matching game“). Eine App, die mehrere Flipper-Schnittstellen zu einem Synth kombiniert, habe ich im Katalog **nicht gefunden** (Suche nach midi/sonif/synth/theremin/sound/vibro in allen `manifest.yml`).

---

## 3. Chaos-Knopf

**Vorschlag: mechanischer Taster an PB7 / RX (Pin 14)** gegen GND, interner Pull-up, **1 kΩ in Serie**, gleicher Typ wie SW1–3 (Omron B3F-4050) mit roter Kappe (Kappen-Farbcode nicht verifiziert). SHIFT wandert von PC3 auf **PB6 / TX (Pin 13)**, ebenfalls mit 1 kΩ in Serie.

Begründung und Risiken (belegt):
- **Expansion-Dienst:** Die Standard-Einstellung ist `uart_index = 0` = USART (`expansion_settings.c:24-27` mit `memset 0`, `furi_hal_serial_types.h:9`). Der Dienst legt auf RX (PB7) Pull-up + Falling-Edge-Interrupt (`furi_hal_serial_control.c:72-78`). Laut Doku startet ein Modul die Verbindung „by the means of shortly pulling the RX pin down“, und der Host antwortet mit einem HEARTBEAT auf TX (`documentation/ExpansionModules.md:115`). **Ein Druck auf CHAOS außerhalb der App lässt den Flipper also auf PB6 senden.**
- **Log-UART:** Standard-Log-Gerät ist USART (`furi_hal_rtc.h:75`, Init `furi_hal_rtc.c:213-215`). PB6 wird damit im Normalbetrieb als TX-Ausgang betrieben (`furi_hal_serial_control.c:98-104`). Ein Taster von PB6 nach GND würde ohne Serienwiderstand einen Push-Pull-Ausgang kurzschließen. **Daher 1 kΩ in Serie (Pflicht).** Das begrenzt auf 3,3 mA, weit unter den 20 mA/Pin aus [S17].
- **In der App abschalten** (Muster der offiziellen GPIO-App, `applications/main/gpio/gpio_app.c:28` bzw. `:107`):
  1. `expansion_disable(furi_record_open(RECORD_EXPANSION))` (Export `api_symbols.csv:1063`; Pflicht laut `expansion.h:43-47`)
  2. `furi_hal_serial_control_acquire(FuriHalSerialIdUsart)` (1683). Das nimmt das Logging von der USART (`furi_hal_serial_control.c:128-130`).
  3. PB6/PB7 per `furi_hal_gpio_init(&gpio_usart_tx/rx, GpioModeInput, GpioPullUp, …)` als Eingänge (Exporte 3982-3983).
  4. Beim Beenden: `furi_hal_serial_control_release` (1687; stellt das Logging wieder her, Z.143-152), dann `expansion_enable` (1064).
- **Kein Auto-Probing der Variante per I2C:** Auf einer Rev 2.3 hängen an PC0/PC1 Poti-Schleifer. Ein I2C-Open-Drain-LOW gegen einen am Anschlag stehenden Schleifer (3V3) ist ein Kurzschluss (Ableitung, Rev 2.3-Schaltplan dazu nicht geprüft). → Variante im App-Menü wählen.

**Bedienkonzept (Vorschlag):**
- CHAOS kurz drücken: Chaos-Modus an/aus. Die Flipper-RGB-LED pulsiert rot, das Display zeigt die Quelle.
- CHAOS halten + Slider: Quelle wählen (IR-RX, Sub-GHz-Rauschen, Sub-GHz-RSSI, NFC-Trigger, Vibro-Percussion, Feedback-LFO, Zufall).
- Poti 1–3 im Chaos-Modus: Mischanteil, Modulationstiefe, Rate.
- Touch-Tasten spielen weiter die Melodie. Die Quelle moduliert sie (Gate/Pitch/Filter) oder triggert Drums.
- SHIFT + CHAOS: „Panik“ (alle Quellen aus, Funk aus).
- Funkquellen (Sub-GHz/NFC) werden nur **auf ausdrücklichen Wunsch** aktiviert. Sub-GHz-TX ist standardmäßig gesperrt.

---

## 4. Gesamtempfehlung CHAOS

### 4.1 Pinplan CHAOS (Option A, Audio-kompatibel zu Rev 2.3)

| Pin | Signal | Rev 2.3 | **CHAOS** | Beleg Fähigkeit |
|---|---|---|---|---|
| 1 | +5V | LM386 | LM386 (unverändert) | – |
| 2 | PA7 | Audio-PWM TIM1 | **Audio-PWM TIM1 (unverändert)** | `furi_hal_resources.c:73-78` |
| 3 | PA6 | Poti | **Poti 1** (ADC11) | `:79-83` |
| 4 | PA4 | Poti | **Poti 2** (ADC9). In Option B Audio über LPTIM2 | `:84-89` |
| 5 | PB3 | PLAY | PLAY | `:90-94` |
| 6 | PB2 | REC | REC | `:95-99` |
| 7 | PC3 | SHIFT | **Poti 3** (ADC4) | `:100-104` |
| 8/11/18 | GND | GND | GND | – |
| 9 | 3V3 | – | **VDD AT42QT2120 + I2C-Pull-ups** | QT2120 1,8–5,5 V [S2] |
| 10 | PA14 SWC | frei | frei (Debug) | `:108-112` |
| 12 | PA13 SIO | frei | frei (Debug) | `:114-118` |
| 13 | PB6 TX | frei | **SHIFT** (1 kΩ Serie) | `:119-123` |
| 14 | PB7 RX | frei | **CHAOS** (1 kΩ Serie) | `:124-128` |
| 15 | PC1 | Poti | **I2C3 SDA** → QT2120 | `furi_hal_i2c_config.c:134-135` |
| 16 | PC0 | Poti | **I2C3 SCL** → QT2120 | `furi_hal_i2c_config.c:132-133` |
| 17 | PB14 | LED REC | LED REC (unverändert) | `:139-143` |

### 4.2 Zusatz-/Änderungsbauteile gegenüber Rev 2.3

| Pos. | Bauteil | Menge | Bauform | Lieferbarkeit / Preis | Quelle |
|---|---|---|---|---|---|
| U2 | Microchip **AT42QT2120-SU** | 1 | SOIC-20, **ab Werk bestückt** | Farnell NL 948 Stk., 1,43 € (1+). LCSC derzeit ausverkauft (relevant für JLC-Bestückung) | [S1] [S3] |
| R | Rs 10 kΩ (Bereich 4,7–20 kΩ) | 12 | SMD im Touch-Block **oder** THT | Standardteil, Preis nicht verifiziert | [S2] |
| R | I2C-Pull-up 4,7 kΩ (Bereich 1–10 kΩ) | 2 | THT wie R1–R3 (Yageo MFR-25) | Rev 2.3-BOM | [S2] |
| R | CHANGE-Pull-up 47 kΩ | 1 | THT | – | [S2] |
| C | Abblock 100 nF an U2 | 1 | SMD ab Werk (oder THT RM2,5 wie C3) | – | Abblockwert nicht verifiziert (Datenblatt prüfen) |
| SW4 | Omron B3F-4050 + Kappe (rot) | 1 | THT | wie SW1–3 | Rev 2.3-BOM |
| R | 1 kΩ Serie für PB6/PB7 | 2 | THT (wie R9) | Rev 2.3-BOM | Abschnitt 3 |
| – | Touch-Pads/Slider | – | Kupfer + Lötstopplack, ohne Bauteile | – | [S14] [S15] |
| entfällt | RV4 (4. Poti) | −1 | – | – | – |
| optional | AT42QT1070-SSU (0x1B) als 2. Touch-IC, falls 12 + 7 Kanäle gewünscht | 1 | SOIC-14 | Farnell BE 16.715 Stk., 1,10 € | [S5] [S6] |

Nicht empfohlen: MPR121 (abgekündigt [S9]), CAP1188 (nur QFN, 3,0–3,6 V [S7]), TTP229 (kein Standard-I2C, SSOP-28, LCSC ausverkauft [S12][S13]).

### 4.3 Machbarkeitsampel

| Idee | Ampel | Kernbegründung |
|---|---|---|
| Touch-Tastatur + Slider via AT42QT2120/I2C | 🟢 (Technik) / 🟡 (SMD ab Werk, größere Platine) | API exportiert, IC lieferbar |
| Touch über STM32-TSC | 🔴 | max. 1 Kanal am Header |
| Touch per Software (GPIO+R) | 🔴 Tastatur / 🟡 Einzel-Pad | zu wenig Pins, Audio-Jitter |
| CHAOS-Taster an PB7 | 🟢 | mit 1 kΩ + `expansion_disable` |
| IR-Empfang sonifizieren | 🟢 | TIM2/GPIO, kein Konflikt |
| IR-LED „Licht-Audio“ (TIM1_CH3N) | 🟡 | „Dangerous pin“, Thermik unbekannt |
| IR-Protokoll senden | 🟡 | TIM1 → Audio-Pause |
| Sub-GHz-Empfang (Flanken/RSSI) | 🟢 | Vorbilder in FW und Katalog |
| Sub-GHz-Senden Audio-Stream | 🔴 | Tastgrad/Leistung (Vfg. 91/2025) |
| Sub-GHz-Sync-Burst | 🟡 | rechtlich prüfen, Region-Lock aktiv |
| NFC-Feld als Trigger | 🟡 | API ungenutzt, SPI-Bus geteilt |
| NFC-Tag → Pattern | 🟡 | TIM1 → Audio-Pause |
| 125-kHz-RFID | 🔴 (A) / 🟡 (B) | TIM1 |
| iButton | 🔴 | Pin 17 = LED, TIM1 |
| Vibro-Percussion | 🟢 | einfacher GPIO |
| RGB-LED-Show | 🟢 | kein Klang, aber Feedback |
| RNG/MCU-Temp als LFO | 🟢 | ADC/RNG exportiert |
| Akku-Strom-Feedback-LFO | 🟡 | Messrate unbekannt |
| Interner Lautsprecher als 2. Stimme | 🟢 | App kann TIM16 bereits |
| BLE-MIDI | 🟡 | GATT-API da, keine Vorlage |
| Option B: Audio auf PA4/LPTIM2 | 🟡 | neue Engine, Filter |

### 4.4 Aufwandsschätzung (alles nicht verifiziert, Erfahrungswerte)

| Paket | Aufwand |
|---|---|
| Schaltplan + Layout CHAOS (Touch-Block, Pads, neue Pinbelegung, größere Platine) | 3–5 Tage |
| QT2120-Treiber (I2C, Kalibrierung, Slider) | 1–2 Tage |
| Chaos-Engine + 🟢-Quellen (IR-RX, Sub-GHz-RX, Vibro, LED, RNG/Temp, 2. Stimme) | 4–6 Tage |
| 🟡-Quellen (NFC-Feld, IR-TX, Akku-LFO) | 3–4 Tage |
| BLE-MIDI (optional) | 1–2 Wochen |
| Option B (Audio-Engine auf LPTIM2) | 2–4 Tage |
| Lötanleitung-Ergänzung + Musteraufbau + Tests | 3–5 Tage |

### 4.5 Offene Risiken / Prüfpunkte

1. **Bestückung:** QT2120 ist nicht THT. Der Kit-Charakter „alles THT“ gilt nur ohne Touch-Block. Die Lagerlage schwankt (LCSC ausverkauft, Farnell lagernd).
2. **Störungen:** 250-kHz-PWM auf PA7 und LM386 nahe den Pads können Fehlauslösungen erzeugen. Layout trennen, Muster messen (nicht verifiziert).
3. **USART-Pins:** Ohne Serienwiderstände drohen Kurzschlüsse durch Log/Expansion (Abschnitt 3). Mit Widerständen ist das gelöst.
4. **Stock-IR-App „Auto“** kann PA7 als IR-Ausgang wählen, wenn PA7 LOW gelesen wird (`furi_hal_infrared.c:710-723`). Betrifft auch Rev 2.3; Schaltung prüfen.
5. **Sub-GHz-TX:** widersprüchliche Leistungsangaben ([S17] vs. `furi_hal_region.c:24`). Rechtliche Prüfung vor jeder Sende-Funktion, keine Region-Manipulation (`furi_hal_region_set` nicht verwenden).
6. **PB9-IR-LED im Dauerbetrieb:** thermisch nicht verifiziert.
7. **Platinengröße/Mechanik** mit Flipper-Gehäuse prüfen (Schätzung ca. 100 × 56 mm).
8. **QT2120-Detailbeschaltung** (RESET/MODE-Pins, Slider-Elektrodenform) aus dem Datenblatt/Microchip-Guide übernehmen. Hier nur im Umfang von [S2] geprüft.
9. **NFC-Feld-Erkennung** ist in offiziellen Apps ungenutzt, braucht einen Praxistest.
10. **Variantenwahl in der App** manuell (kein I2C-Probing auf Rev 2.3).

---

## Quellenverzeichnis (Web, Abruf 2026-11-05)

| Nr. | Inhalt | URL |
|---|---|---|
| S1 | Farnell NL AT42QT2120-SU (Preis, Lager, SOIC-20, 1,8–5,5 V, 12 Kanäle) | https://nl.farnell.com/en-NL/microchip/at42qt2120-su/capacitive-touch-sensor-40-to/dp/3131861 |
| S2 | Datenblatt AT42QT2120, 9634E–AT42–06/12 | https://datasheet.chipsmall.com/AT42QT2120-SU/656632.pdf |
| S3 | LCSC AT42QT2120-SU C1522282 | https://www.lcsc.com/product-detail/touch-sensors_microchip-tech-at42qt2120-su_C1522282.html |
| S4 | DigiKey AT42QT2120-SUR (20-SOIC) | https://www.digikey.de/en/products/detail/microchip-technology/AT42QT2120-SUR/3678734 |
| S5 | Datenblatt AT42QT1070, 9596C–AT42–05/2013 | https://www.physics.utoronto.ca/~astummer/Archives/2014%20%20DDS%20Comb/Docs/Atmel%20AT42QT1070,%20touch%20sensor,%207-channel.pdf |
| S6 | Farnell BE AT42QT1070-SSUR | https://be.farnell.com/microchip/at42qt1070-ssur/capacitive-touch-sensor-40-to/dp/1972020 |
| S7 | Datenblatt CAP1188, DS00001620C | https://datasheet.chipsmall.com/CAP1188-1-CP-TR/445275.pdf |
| S8 | DigiKey CAP1188-1-CP-TR (24-QFN 4×4) | https://www.digikey.de/en/products/detail/microchip-technology/CAP1188-1-CP-TR/3871672 |
| S9 | NXP MPR121 (archiviert, „discontinued“) | https://www.nxp.com/pages/proximity-capacitive-touch-sensor-controller:MPR121 |
| S10 | Seeed-Forum „MPR121 End of Life“ (2022) | https://forum.seeedstudio.com/t/mpr121-end-of-life/263331 |
| S11 | Endrich IQS7222A | https://www.endrich.com/en/product-categories/sensors/touchsensors/iqs7222a |
| S12 | Datenblatt TTP229 Ver 1.3 | https://www.elecrow.com/download/TTP229.pdf |
| S13 | LCSC TTP229-BSF C82529 | https://lcsc.com/product-detail/Touch-Sensors_Tontek-Design-Tech-TTP229-BSF-16_C82529.html |
| S14 | Microchip AN2934 Capacitive Touch Sensor Design Guide (japanische Ausgabe DS00002934B_JP, 2020-07) | https://gec-tokyo.co.jp/files/components/video-library/principles-and-output-waveform-capacitive-touch-sensor/design-guide_microchip-an2934.pdf |
| S15 | ST AN4312 Rev 10 (2024-12) Surface Sensors | https://www.st.com/resource/en/application_note/dm00087990-design-with-surface-sensors-for-touch-sensing-applications-on-mcus-stmicroelectronics.pdf |
| S16 | Microchip MTCH1060 EVK „1.2 Electrode Design“ | https://onlinedocs.microchip.com/oxy/GUID-5234A2F9-525A-4FB6-B7AB-CC50782BCB25-en-US-2/GUID-F051E9D2-CEAF-4069-9F6E-C3AAD88BDABE.html |
| S17 | Flipper Zero Tech Specs | https://docs.flipper.net/zero/development/hardware/tech-specs |
| S18 | Flipper Sub-GHz Frequenzen/Regionen | https://docs.flipper.net/sub-ghz/frequencies |
| S19 | BNetzA Vfg. 91/2025 SRD-Allgemeinzuteilung (PDF) | https://bundesnetzagentur.de/DE/Fachthemen/Telekommunikation/Frequenzen/Allgemeinzuteilungen/_DL/vfg91_2025.pdf?__blob=publicationFile&v=3 |
| S20 | BNetzA Übersicht Allgemeinzuteilungen (Vfg. 133/2019 aufgehoben → 91/2025) | https://bundesnetzagentur.de/DE/Fachthemen/Telekommunikation/Frequenzen/Allgemeinzuteilungen/start.html |
| S21 | Nordic DevZone „MIDI over Bluetooth LE“ (UUIDs) | https://devzone.nordicsemi.com/guides/short-range-guides/b/bluetooth-low-energy/posts/midi-over-bluetooth-le |

GitHub-Quellen (per `git clone`): STMicroelectronics/STM32_open_pin_data @7d1f151 · flipperdevices/flipper-application-catalog @b18e8c4 · RocketGod-git/Flipper-Zero-Radio-Scanner @238513c · kribesk/flipper-zero-usb-midi @a79eafb · PaulStoffregen/CapacitiveSensor @aa01848.

Hinweis zur Methodik: Distributoren- und PDF-Inhalte wurden per WebFetch mit einem Zusammenfassungsmodell gelesen. Zahlenwerte stammen aus diesen Auszügen und sollten vor der Bestellung bzw. dem Layout im Original gegengeprüft werden. Das gilt besonders für Vfg. 91/2025 (Tabellenzuordnung) und die AN2934-Tabellen.
