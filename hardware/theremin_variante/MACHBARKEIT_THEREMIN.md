# Machbarkeit „Music Studio Shield THEREMIN“ (Variante 3 neben Rev 2.3 und CHAOS)

Stand: 2026-11-05. Rev 2.3 bleibt unverändert. Dieses Dokument bewertet nur die zusätzliche Variante THEREMIN:
Ein Sensor erkennt die Hand berührungslos und steuert Tonhöhe und/oder Lautstärke des Synths der App 2.0.

## Quellenbasis und Kennzeichnung

| Kürzel | Quelle | Stand |
|---|---|---|
| **FW** | Offizielle Flipper-Firmware, lokal geklont (`fwsrc/fw`, Commit `9981d9d4aa5e`, 2026-10-30). `Datei:Zeile` bezieht sich darauf. `api_symbols.csv` = `targets/f7/api_symbols.csv` (`+` = für Apps exportiert, `-` = gesperrt). `furi_hal/…` = `targets/f7/furi_hal/…` | 2026-10-30 |
| **PIN** | ST „STM32_open_pin_data“, `mcu/IP/GPIO-STM32WB55x_gpio_v1_0_Modes.xml` (GitHub STMicroelectronics/STM32_open_pin_data, Commit `7d1f151`). Maschinenlesbare Alternate-Function-Tabelle von ST, ersetzt hier das Datenblatt (st.com-PDF nicht abrufbar) | 2026-06-29 |
| **OT3** | Open Theremin V3, GitHub GaudiLabs/OpenTheremin_V3, lokal geklont, Commit `b1c1282` | 2020-04-30 |
| **ATP** | GitHub xMasterX/all-the-plugins, lokal geklont (sparse), Commit `4b71869` | 2026-11-04 |
| **CAT** | Offizieller App-Katalog flipperdevices/flipper-application-catalog, lokal, Commit `b18e8c4` | 2026-11-01 |
| **KICAD** | KiCad-Symbolbibliothek (GitHub KiCad/kicad-symbols, Commit `4e17d75`), `74xx.lib` / `4xxx.lib`, nur für Pinbelegungen | 2020-10-02 |
| **APP** | Eigene App `/mnt/user-data/outputs/flipper_music_app_v2/` | – |
| [Sx] | Web-Quellen, siehe Quellenverzeichnis am Ende. Per WebFetch geöffnet, sofern nicht „nur Suchtreffer“ vermerkt ist | Abruf 2026-11-05 |
| **[R]** | Eigene Rechnung aus den genannten Quellwerten (Rechenweg steht dabei) | – |

**„nicht verifiziert“** = plausibel bzw. Schätzung, nicht durch eine der obigen Quellen belegt.
Ampel: 🟢 machbar, geringes Risiko · 🟡 machbar mit Einschränkungen/Prüfbedarf · 🔴 nicht empfohlen.

Hinweis: Während der Recherche lief das WebFetch-Kontingent aus. Einige Händlerseiten (Pololu, SparkFun, Botland) konnten
deshalb nicht mehr geöffnet werden; die zugehörigen Preise sind als „nicht verifiziert“ markiert.

---

## 0. Kurzfazit

1. **Empfehlung: echtes Theremin-Prinzip, digital gemessen.** Je Antenne ein RC-Oszillator mit einem Schmitt-Trigger
   **SN74HC14N** (DIP-14). Danach folgt ein Teiler **74HC4040** (DIP-16, Ausgang Q7 = ÷256). Gemessen wird die Frequenz im
   Flipper per Reziprokzählung. Alles ist THT, alle drei ICs laufen an 3,3 V (Header-Pin 9), es gibt keinen Pegelwandler
   und kein SMD.
2. **Pinplan ohne Poti-Verlust:** Die **Tonhöhen-Antenne geht auf PB3 (Pin 5)**, denn PB3 ist der einzige Header-Pin mit
   echtem Timer-Capture-Eingang (**TIM2_CH2**, PIN). **PLAY zieht von PB3 auf PA13 (Pin 12)** um. Die
   **Lautstärke-Antenne geht auf PA14 (Pin 10)** und wird per EXTI-Interrupt mit DWT-Zeitstempel gemessen. Die vier Potis,
   SHIFT, REC und die LED bleiben wie in Rev 2.3. PB6/PB7 (Log-UART) bleiben frei; `expansion_disable` ist nicht nötig.
3. **Messauflösung reicht deutlich:** TIM2 zählt mit 64 MHz. Bei 20 ms Messfenster ergibt das eine Auflösung von
   7,8·10⁻⁷ relativ [R]. Eine Hand ändert die Antennenkapazität um bis zu ~1–2 pF bei 7–30 pF Grundkapazität [S1][S3],
   also um einige Prozent nah an der Antenne. Am fernen Ende sind es geschätzt 10⁻⁴…10⁻³ (nicht verifiziert).
4. **Hauptrisiken:** Erdbezug im Akkubetrieb (Empfindlichkeit sinkt [S1]), Einkopplung des 250-kHz-Audio-PWM
   (nicht verifiziert) und Temperaturdrift. Gegenmittel: GND-Kontaktfläche, Layout-Abstand, Auto-Kalibrierung.
   **Ein Prototyp mit Messungen ist vor der Kit-Freigabe nötig.**
5. Optische (Sharp, ToF), Ultraschall- und Kapazitäts-IC-Lösungen sind machbar, aber langsamer (≥ 16–50 ms je Messung),
   nicht THT oder brauchen I2C per Bit-Bang. → 🟡/🔴

---

## 1. Physik: Wie stark verändert die Hand die Kapazität?

| Aussage | Wert | Quelle |
|---|---|---|
| Antennenkapazität gegen Erde (C64-Theremin, Drahtantenne) | „about 30 pF“; die Hand fügt „an extra pF or so“ hinzu, das sind „3% variation“. Zähler je 20-ms-Frame: 10 000 (Hand fern) → 9 700 (Hand nah) | [S1] |
| Körper gegen Erde | „of the order of 100 pF“ | [S1] |
| Akkubetrieb | laut Autor möglich, aber „harder to control“, weil der Erdbezug die Empfindlichkeit für die Hand mitbestimmt. Mit Netzteil koppeln Klasse-Y-Kondensatoren (≥ 1000 pF) an Erde | [S1] |
| Digitales Theremin (FPGA/Teensy) | Antennen-C „changed in range 7..9pF for different hand distances“ | [S3] |
| Studentenprojekt (UCF) | Antenne ≈ 15,87 pF; Hand: „change in capacitance of only 0.43 pF“ (Abstandsangabe dort unklar) | [S2] |
| RC-Oszillator: Frequenz ∝ 1/(R·C) | Δf/f ≈ −ΔC/C | [R] (aus f = 1/(k·R·C), Abschnitt 4.2) |
| LC-Oszillator: f = 1/(2π√(LC)) | Δf/f ≈ −ΔC/(2C), also halbe Empfindlichkeit | [R] |
| Beispiele (RC, C_ges = 20 pF) | ΔC = 1 pF → 5·10⁻²; 0,1 pF → 5·10⁻³; 0,02 pF → 1·10⁻³; 0,01 pF → 5·10⁻⁴ | [R] |
| ΔC bei 5 cm / 30 cm für eine Antenne auf dem Shield | **nicht verifiziert.** Keine Quelle nennt Werte für diese Geometrie. Muss am Prototyp gemessen werden (Abschnitt 8) | – |

**Folgerung:** Das System muss relative Frequenzänderungen von etwa 10⁻⁴ sicher auflösen, damit der ferne Spielbereich
(20–30 cm) nutzbar ist. Wie viele Stufen das ergibt, steht in Abschnitt 2.5.

---

## 2. Flipper-Seite: Pins, Timer, Interrupts

### 2.1 Freie Header-Pins und ihre Timer-Funktionen (Alternate Functions)

| Header-Pin | Port | Belegung Rev 2.3 | Timer-/Sonderfunktionen laut PIN | Nutzbar zur Frequenzmessung? | FW-Beleg Pin-Nr. |
|---|---|---|---|---|---|
| 10 | PA14 (SWCLK) | frei | LPTIM1_OUT (AF1), I2C1_SMBA, SAI1_FS_B, LCD | **nur EXTI** (LPTIM1_OUT ist ein Ausgang) | `furi_hal/furi_hal_resources.c:108-112` |
| 12 | PA13 (SWDIO) | frei | IR_OUT (AF8), USB_NOE, SAI1_SD_B | **nein** (EXTI-Leitung 13 ist belegt, siehe 2.3) → als Taster-Eingang mit Polling geeignet | `:114-118` |
| 13 | PB6 (USART1_TX) | frei, Log-TX | **LPTIM1_ETR**, **TIM16_CH1N**, I2C1_SCL, **TSC_G2_IO3** | nein: TIM16_CH1N ist ein Komplementär-*Ausgang*, LPTIM1 belegt (2.2), EXTI6 belegt (2.3) | `:119-123` |
| 14 | PB7 (USART1_RX) | frei, Expansion-Erkennung | **LPTIM1_IN2**, **TIM17_CH1N**, TIM1_BKIN, I2C1_SDA, **TSC_G2_IO4** | **nur EXTI** (nach `expansion_disable`) | `:124-128` |
| 5 | PB3 | PLAY-Taster | **TIM2_CH2 (AF1)**, SPI1_SCK, SWO | **ja, echtes Input-Capture** | `:90-94` |
| 7 | PC3 | SHIFT-Taster | LPTIM1_ETR, LPTIM2_ETR, **ADC-Kanal 4** | ADC (für analoge Sensoren, Abschnitt 3c) | `:100-104` |

Das GPIO-AF-Enum der Firmware nennt nur die AF-Nummern (`GpioAltFn1TIM2` = 1, `furi_hal/furi_hal_gpio.h:88`;
`GpioAltFn9TSC` = 9, `:135`). Welche Funktion an welchem Pin liegt, stammt aus PIN.

**Ergebnis:** An keinem der vier freien Pins liegt ein Timer-*Eingang*. Hardware-genaues Input-Capture gibt es nur auf
**PB3 = TIM2_CH2**. Die freien Pins können Frequenzen nur per EXTI-Interrupt messen.

### 2.2 Welche Timer sind frei?

| Timer | Nutzung in Firmware/App | Für Theremin frei? | Beleg |
|---|---|---|---|
| TIM1 | Audio-PWM PA7, Abtast-Interrupt der App | nein | APP `audio_engine.c:539-545` |
| TIM16 | interner Lautsprecher (App-Ausgabe „Flipper“); teilt den IRQ mit TIM1 | nein | APP `audio_engine.c:554-563`; FW `furi_hal/furi_hal_interrupt.c:42` |
| TIM17 | NFC (laut Auftrag) | nicht geprüft, nicht nötig | – |
| **TIM2** | IR-Empfang, LF-RFID, Sub-GHz-Async. Diese laufen nicht gleichzeitig mit der App | **ja, solange die App läuft** | `furi_hal/furi_hal_infrared.c:31-38`, `furi_hal_rfid.c:19-33`, `furi_hal_subghz.c:472, 729` |
| LPTIM1 | Idle-Timer des Betriebssystems | **nein** | `furi_hal/furi_hal_idle_timer.h:11-19` |
| LPTIM2 | PWM-Ausgang PA4 (`FuriHalPwmOutputIdLptim2PA4`). PA4 ist Poti RV2, deshalb von der App ungenutzt | frei, aber ohne Eingang an freien Pins (LPTIM2_IN1 nur PC0 = Poti, PIN) | `furi_hal/furi_hal_pwm.c:56-71` |
| DWT-Zykluszähler | 64-MHz-Zähler der CPU, von der Firmware eingeschaltet | ja (nur lesen) | `furi_hal/furi_hal_cortex.c:10`; `furi_hal_clock.c:19` (64 MHz) |

TIM2 ist ein 32-Bit-Timer an APB1 mit Vorteiler 1 (`furi_hal/furi_hal_clock.c:100`), läuft also mit 64 MHz.
Die Firmware selbst nutzt TIM2 für Input-Capture: Der IR-Empfang (`furi_hal/furi_hal_infrared.c:155-199`) ist eine fertige
Vorlage mit `LL_TIM_IC_*`-Aufrufen.

### 2.3 EXTI-Leitungen und Konflikte

Die Firmware verwaltet je Pin-*Nummer* genau einen Callback. Ist die Leitung schon belegt, stürzt der Flipper ab:
`furi_check(gpio_interrupt[pin_num].callback == NULL)` (`furi_hal/furi_hal_gpio.c:203`). Der Input-Dienst registriert
alle 6 Flipper-Tasten (`applications/services/input/input.c:106`). Deren Pins: OK = PH3, Down = PC6, Back = PC13, Up = PB10,
Left = PB11, Right = PB12 (`furi_hal/furi_hal_resources.c:27-32`).

| Pin | EXTI-Leitung | Konflikt | Ergebnis |
|---|---|---|---|
| PA14 | 14 | PB14 = iButton/REC-LED. EXTI nutzt PB14 nur bei der iButton-Emulation (`lib/one_wire/one_wire_slave.c:232`), die nicht gleichzeitig läuft. In der App ist PB14 ein Ausgang | **frei** |
| PB7 | 7 | Expansion-Erkennung legt einen Callback auf RX (`furi_hal/furi_hal_serial_control.c:77`). Abschalten mit `expansion_disable` (`applications/services/expansion/expansion.h:51`) und `furi_hal_serial_control_acquire` (entfernt den Log, `furi_hal_serial_control.c:129-130`) | frei nach Abschalten |
| PB6 | 6 | **Down-Taste PC6** | **nicht nutzbar** (Absturz) |
| PA13 | 13 | **Back-Taste PC13** | **nicht nutzbar** (Absturz); Polling geht |
| PB3 | 3 | **OK-Taste PH3** | EXTI nicht nutzbar, **TIM2-Capture braucht aber kein EXTI** |

EXTI-Interrupts laufen mit NVIC-Priorität 5 (`furi_hal/furi_hal_resources.c:276, 279`). Das ist die höchste Stufe, die
FreeRTOS noch maskieren darf (`targets/f7/inc/FreeRTOSConfig.h:124`). Interrupts über `furi_hal_interrupt_set_isr` laufen
mit Priorität 10 − Stufe (`furi_hal/furi_hal_interrupt.c:14, 161`; Stufen in `furi_hal_interrupt.h:65-81`). Der
EXTI-Zeitstempel unterbricht also die Audio-ISR. Er wartet aber auf kritische Abschnitte des Betriebssystems und auf
Funk-Interrupts. Der Jitter daraus ist **nicht verifiziert**; die Schätzung liegt bei 1–3 µs.

PA13/PA14 sind SWD-Pins. Ist im Flipper „Debug“ aus (Standard), schaltet die Firmware sie analog
(`furi_hal/furi_hal_rtc.c:196-200` → `furi_hal_debug.c:28-37`). Bei „Debug an“ sind sie SWD-AF (`furi_hal_debug.c:11-26`)
und die App konfiguriert sie um. Bei einem Absturz schaltet `furi_hal_debug_enable()` sie wieder auf SWD
(`furi/core/check.c:170`). Das ist unkritisch, weil SWCLK ein Eingang ist; ein Taster gegen GND an SWDIO ebenso (Ableitung).

### 2.4 Für Apps exportierte Symbole (Auszug)

| Zweck | Symbol | `api_symbols.csv` |
|---|---|---|
| Pin-Objekte | `gpio_ext_pb3` (3952), `gpio_ext_pc3` (3955), `gpio_ibutton` (3958), `gpio_swclk` (3980), `gpio_swdio` (3981), `gpio_usart_rx` (3982), `gpio_usart_tx` (3983) | `+` |
| Alternate Function setzen | `furi_hal_gpio_init_ex` | 1433 `+` |
| EXTI-Callback | `furi_hal_gpio_add_int_callback` / `remove_int_callback` | 1429 / 1435 `+` |
| Timer-Interrupt | `furi_hal_interrupt_set_isr` / `_ex` (ID `FuriHalInterruptIdTIM2`, `furi_hal_interrupt.h:19`) | 1497 / 1498 `+` |
| Takt TIM2 | `furi_hal_bus_enable` / `disable` / `is_enabled` (`FuriHalBusTIM2`, `furi_hal_bus.h:40`) | 1364 / 1363 / 1366 `+` |
| LL-Timer | Header `stm32wbxx_ll_tim.h` (217 `+`). Die `LL_TIM_IC_Set*`-Funktionen sind `static inline`; `LL_TIM_Init` 417 `+`, `LL_TIM_DeInit` 410 `+`, **`LL_TIM_IC_Init` 415 `-`** (also nicht benutzen) | wie angegeben |
| Zeitbasis | `furi_hal_cortex_instructions_per_microsecond` 1388 `+`; `DWT->CYCCNT` direkt (CMSIS-Register) | 1388 |
| Optional PB6/PB7 | `expansion_disable`/`enable` 1063/1064, `furi_hal_serial_control_acquire`/`release` 1683/1687 | `+` |

**Wichtig:** `furi_hal_bus_enable` für APB1-Peripherie bricht mit `furi_check` ab, wenn der Takt schon an ist
(`furi_hal/furi_hal_bus.c:194`). Die App prüft deshalb vorher `furi_hal_bus_is_enabled(FuriHalBusTIM2)` und meldet
„TIM2 belegt“, statt abzustürzen.

Die Kombination DWT-Zeitstempel in einer App ist erprobt: Die Flipper-Apps `hc_sr04` und `usping` messen Echo-Pulse mit
`DWT->CYCCNT` (ATP `base_pack/hc_sr04/hc_sr04.c:188-192`, `apps_source_code/usping/usping.c:164-173`).

### 2.5 Messgenauigkeit [R]

Reziprokzählung: Die Zeit für N ganze Teiler-Perioden wird gemessen; es gilt f = N·256 / Δt.

| Verfahren | Zeitauflösung | relativ bei 10 ms Fenster | relativ bei 20 ms Fenster | Stufen über 10⁻⁴ (fernes Spielende) |
|---|---|---|---|---|
| **TIM2-Capture PB3** | 1/64 MHz = 15,6 ns, Hardware-Latch, kein Interrupt-Jitter | 1,6·10⁻⁶ | **7,8·10⁻⁷** | ≈ 128 |
| EXTI + DWT (PA14/PB7) | 15,6 ns, aber Interrupt-Jitter ~1–3 µs (nicht verifiziert) | 1·10⁻⁴ … 3·10⁻⁴ | **5·10⁻⁵ … 1,5·10⁻⁴** | ≈ 1–2 |

→ **Tonhöhe auf TIM2** (braucht die Feinauflösung im fernen Bereich). **Lautstärke auf EXTI** (grober, dort reicht es;
nah an der Antenne liegt die Änderung bei 10⁻³…10⁻²).

---

## 3. Sensorprinzipien im Vergleich

### 3a) Echtes Theremin-Prinzip (Oszillator + Frequenzmessung)

| Variante | Messbereich | Auflösung/Glätte | Latenz | Störempfindlichkeit | Versorgung | Ausgang | THT | Preis/Lieferbarkeit | Quellen |
|---|---|---|---|---|---|---|---|---|---|
| **(a1) 74HC14-RC-Oszillator + 74HC4040 ÷256** | Hand ~0–30 cm (Fernbereich nicht verifiziert) | sehr fein (2.5), kontinuierlich | Messfenster 10–20 ms (wählbar) | Erdbezug, Netzbrumm, PWM-Einkopplung, Temperatur | 2–6 V → 3,3 V von Pin 9 | Rechteck 3,3 V, ~1–4 kHz nach Teiler | **ja, DIP-14/DIP-16** | SN74HC14N: LCSC C2907 ab 0,5575 $, 3 180 Stück am Lager [S8]; Electrokit 10,80 SEK, 84 Stück [S9]. CD74HC4040E: LCSC C2879060 ab 1,1647 $, **nur 35 Stück** [S11]; DigiKey 16-PDIP [S12] | [S6][S7][S10][S11] |
| (a2) LC-Oszillator (z. B. 4,1 MHz, NP0-C, Spule) | wie a1 | halbe Empfindlichkeit, stabiler | wie a1 | Drift laut KHM vorhanden, per Software kompensiert | 3,3 V | Rechteck | ja (axiale Spule) | Spule: nicht verifiziert | [S4] |
| (a3) Heterodyn (2 Oszillatoren + Mischer, z. B. D-Flipflop), wie im klassischen Theremin | wie a1 | sehr fein (Schwebung 0 … kHz) | wie a1 | **Lock-in** nahe Schwebung 0, Abgleich-Trimmer nötig | 3,3 V | Schwebungsfrequenz | ja | nicht verifiziert (74HC74 nicht geprüft) | Prinzip: OT3 `README.md` |

**74HC14-Daten (TI SCLS085F):** Versorgung 2–6 V [S6]. VT+ typ 1,2 V (2 V) bzw. 2,5 V (4,5 V); VT− typ 0,6 V bzw. 1,6 V.
Eingangskapazität Ci typ 3 pF, max 10 pF. ICC max 20 µA statisch. PDIP-14 „SN74HC14N“ aktiv [S7].
**74HC4040:** 12 Stufen Q0…Q11; fmax bei 2 V min. ca. 6 MHz, typ. 30 MHz (Lesart der Tabelle unsicher) [S10]. Das reicht
für ≤ 1,1 MHz an 3,3 V.

**Zwei Antennen (Tonhöhe + Lautstärke) wie beim echten Theremin:** möglich mit einem 74HC14 (6 Gatter: 2 Oszillatoren,
2 Puffer, 2 Reserve) und zwei 74HC4040. Die beiden Oszillatoren sollen sich in der Frequenz deutlich unterscheiden, damit
sie sich nicht gegenseitig mitziehen. Im FPGA-Theremin ist der Lautstärke-Oszillator „~1.5 times“ langsamer, die
Induktivitäten unterscheiden sich um „1.5..2 times“ [S3]. Hier: R_Pitch = 150 kΩ, R_Vol = 220 kΩ (Verhältnis 1,47).

**Temperaturdrift/Kalibrierung:** Die Oszillatorfrequenz driftet mit der Umgebungstemperatur. KHM kompensiert das per
Software: Referenz beim Start, Autokalibrierung nur bei Abweichung unterhalb einer Schwelle [S4]. Open Theremin kalibriert
Tonhöhe und Lautstärke beim Start und speichert die Basis im EEPROM (OT3 `application.cpp:301-308`, `:58-59`).
Linus' C64-Theremin kalibriert mit „Hand nah“ und dann „Hand fern“ [S1].

### 3b) Kapazitive Proximity-ICs

| IC | Prinzip/Auflösung | Rate | Versorgung | Schnittstelle | Bauform | Theremin-tauglich? | Quelle |
|---|---|---|---|---|---|---|---|
| **TI FDC2214** | LC-Resonanz, bis 28 Bit, 4 Kanäle, Sensor 10 kHz–10 MHz | bis 4,08 kSPS (1 Kanal) | 2,7–3,6 V | I2C | **WQFN-16, 4×4 mm** | Prinzip ja (misst wie a2 die LC-Frequenz, sehr fein). Ein Proximity-Abstand steht **nicht** auf der TI-Seite. Externer Schwingkreis je Kanal nötig. Nicht anfängerlötbar | [S14]; LCSC FDC2214RGHT nur Suchtreffer [S15] |
| TI FDC1004 | ±15 pF, Offset bis 100 pF, 0,5 fF Auflösung, aktive Schirmtreiber | 100/200/400 S/s | 3–3,6 V | I2C | VSSOP-10 / WSON-10 | eingeschränkt: 400 S/s, gut für Lautstärke; SMD | [S16] |
| Microchip MTCH112 | 2 Kanäle bzw. 1 + Guard, Proximity/Touch | Reaktion ab 10 ms | 1,8–3,6 V | digitaler Ausgang + I2C; ein kontinuierlicher Wert ist **nicht dokumentiert** | SOIC-8 / DFN | **nein** (Schaltschwelle) | [S17] |
| Azoteq IQS231B | Self-Cap, Filterwert 0–2000 Counts über I2C | 4/8/30/100 Hz | 1,8–3,6 V | I2C oder Schaltausgang | TSOT23-6 / WLCSP-8 | grob und langsam → nein | [S18] |
| Semtech SX9310 | Proximity | nicht geprüft | nicht geprüft | I2C | **WLCSP-9** | nein (Bauform) | [S19] |
| STM32-TSC (intern) | Ladungstransfer, 1 Kanal an PB6+PB7 (G2_IO3/IO4, PIN) | Polling (keine IRQ-ID in `furi_hal_interrupt.h:13-63`) | – | intern | nur 2 Bauteile (Cs, R) | Reichweite **nicht verifiziert**; höchstens Lautstärke im Nahbereich | PIN; FW `furi_hal_bus.h:16`, `furi_hal_gpio.h:135` |

**I2C:** I2C3 liegt auf PC0/PC1 (Potis); I2C1 ist der interne Power-Bus auf PA9/PA10
(`furi_hal/furi_hal_i2c_config.c:44, 81-85`). Für ein I2C-IC bleibt nur Software-I2C auf zwei freien Pins, z. B. PB6/PB7
(PB6 mit 1-kΩ-Serienwiderstand, weil Log-TX). PA13/PA14 sind in der CHAOS-Variante dafür vorgesehen.

### 3c) Optisch

| Sensor | Messbereich | Rate/Latenz | Versorgung | Ausgang | Bauform | Konflikt Potis | Quelle |
|---|---|---|---|---|---|---|---|
| Sharp GP2Y0A21YK0F | 10–80 cm | Reaktionszeit 38 ± 10 ms | 4,5–5,5 V, 30 mA typ. | analog, Hub 1,9 V typ. | Modul mit JST-Kabel | braucht einen ADC-Pin; alle 4 Poti-ADCs belegt. **PC3 hat ADC4** (`furi_hal_resources.c:100-104`), wenn SHIFT nach PA13 umzieht | [S20] |
| Sharp GP2Y0A41SK0F | 4–30 cm | Messzyklus 16,5 ± 3,7 ms | 4,5–5,5 V, 12 mA typ. (bei 30 cm) | analog: 0,4 V typ. (30 cm), Hub 1,95–2,55 V → bis ca. 3,1 V; **Teiler nötig** (z. B. 10 k/22 k → max. ≈ 2,1 V [R]) | Modul | wie oben (PC3) | [S21] |
| ST VL53L1X (ToF) | bis 400 cm, FoV 27° | bis 50 Hz | 2,8 V (Modul mit Regler) | I2C bis 400 kHz | SMD-Chip; Modul mit Stiftleiste z. B. Pololu 3415 (nur Suchtreffer, Preis nicht verifiziert) | Software-I2C auf 2 freien Pins | [S22][S23] |
| VL53L0X | nicht geprüft | – | – | I2C | – | wie VL53L1X | – |
| Vishay VCNL4040 | 0–200 mm (weiße Karte) | Rate im Datenblatt nicht als Hz angegeben; Force-Mode möglich | 2,5–3,6 V | I2C 0x60, 12/16 Bit | SMD 4×2 mm; Breakouts (SparkFun 14690, Preis nicht verifiziert) | Software-I2C | [S24] |

Bewertung: Die IR-Reflexion hängt von Hautfarbe, Ärmel und Winkel ab (nicht verifiziert). 16–50 ms je Messwert ergibt
ein hörbar „treppiges“ Glissando, das nur durch Interpolation glatt wird.

### 3d) Ultraschall

| Sensor | Messbereich | Rate | Versorgung | Ausgang | Quelle |
|---|---|---|---|---|---|
| HC-SR04 | 2–400 cm, 30° | Messzyklus im Handbuch nicht angegeben | 5 V (4,5–5,5 V), 15 mA typ. | Trigger ≥ 10 µs, **Echo 5 V** → Teiler/Pegelanpassung | [S25] |
| RCWL-1601 (Adafruit 4007) | 2–450 cm (empfohlen 10–250 cm) | 50 ms Messzyklus | 3–5,5 V, Logikpegel unabhängig von der Versorgung | HC-SR04-kompatibel; 3,95 $ (1–9 Stück) | [S26] |

Flipper-Apps gibt es bereits: `hc_sr04` (Trig Pin 13, Echo Pin 14, mit `expansion_disable`) [ATP
`base_pack/hc_sr04/hc_sr04.c:167-173, 207-209`]. 20 Messungen/s und ein breiter Schallkegel passen schlecht zu einem
Theremin-Gefühl.

### 3e) Bewertung aller Optionen

| Option | Theremin-Gefühl (kontinuierlich, schnell) | Kit-Tauglichkeit | Pinbedarf | Konflikt mit 4 Potis | Ampel |
|---|---|---|---|---|---|
| **a1 RC + ÷256, Pitch TIM2 (PB3) + Vol EXTI (PA14)** | sehr gut, 100–200 Hz Updates, fein | sehr gut (3 DIP-ICs, ~12 Passive) | 2 (+ PLAY → PA13) | keiner | **🟢** (Funktion) / 🟡 (Empfindlichkeit, Störungen erst am Prototyp prüfbar) |
| a1' RC, Rev-2.3-Pinning unverändert (Pitch EXTI PA14, Vol EXTI PB7) | gut im Nahbereich, ferner Bereich grob (2.5) | sehr gut | 2 | keiner | 🟡 |
| a2 LC-Oszillator | sehr gut, stabiler | mittel (Spulen) | 2 | keiner | 🟡 |
| a3 Heterodyn | sehr gut, klassisch | mittel (Abgleich, Lock-in) | 2 | keiner | 🟡 |
| b FDC2214 | sehr gut (28 Bit) | **schlecht** (WQFN) | 2 (SW-I2C) | keiner | 🔴 als Kit / 🟡 mit Fertigmodul |
| b FDC1004 | mittel (400 S/s) | schlecht (SMD) | 2 | keiner | 🟡 |
| b MTCH112 / IQS231B / SX9310 | schlecht (Schalter bzw. 30–100 Hz grob) | mittel–schlecht | 2 | keiner | 🔴 |
| b STM32-TSC (PB6/PB7) | unklar, Nahbereich | sehr gut (2 Bauteile) | 2 | keiner | 🟡 (nur Lautstärke, nicht verifiziert) |
| c Sharp GP2Y0A41 an PC3 | mittel (16,5 ms, nichtlinear) | gut (fertiges Modul) | 1 ADC (+ SHIFT umziehen) | keiner, wenn PC3 genutzt wird | 🟡 |
| c VL53L1X / VCNL4040 | mittel (≤ 50 Hz) | gut als Modul | 2 (SW-I2C) | keiner | 🟡 |
| d HC-SR04 / RCWL-1601 | schlecht (≤ 20 Hz, breiter Kegel) | gut (Modul) | 2 | keiner | 🔴 |

---

## 4. Empfehlung: Schaltung

### 4.1 Blockschaltbild (je Kanal identisch, nur R_T unterscheidet sich)

```
                     R_T (Pitch 150k / Vol 220k)
              +-------/\/\/\---------+
              |                      |
 Antenne --[1k]--+---> U1A In (1)    U1A Out (2) ---> U1B In (3)   U1B Out (4) ---> U2 CLK (10)
 (Stab/Platte)   |                                                                U2 Q7  (13) --[1k]--> Header Pin 5 (PB3, TIM2_CH2)
                 = Antennen-Knoten (C_ant + Ci 3 pF + Streu-C)                     U2 Reset (11) -> GND

 Lautstärke: U1C In (5)/Out (6) Oszillator, U1D In (9)/Out (8) Puffer -> U3 CLK (10), U3 Q7 (13) --[1k]--> Header Pin 10 (PA14, EXTI14)
 U1 unbenutzte Eingänge 11, 13 -> GND.  U1 VCC 14 / GND 7.  U2/U3 VDD 16 / VSS 8.
 Versorgung: Header Pin 9 (3V3) --[47 R]--+-- 10 µF -- GND, je IC 100 nF direkt am Pin.
```

Pinbelegungen: 74HC14 Eingänge 1/3/5/9/11/13, Ausgänge 2/4/6/8/10/12, GND 7, VCC 14 (KICAD `74xx.lib` DEF 74HC14).
4040: Q0 9, Q1 7, Q2 6, Q3 5, Q4 3, Q5 2, Q6 4, **Q7 13 (÷256)**, Q8 12, Q9 14, Q10 15, Q11 1, CLK 10, Reset 11, VDD 16,
VSS 8 (KICAD `4xxx.lib` DEF 4040). Dass 74HC4040 und CD4040 pinkompatibel sind, ist **nicht verifiziert**; vor dem Layout
mit dem Datenblatt des bestellten Typs prüfen. Q0 = ÷2, also Q7 = ÷2⁸ = ÷256 (Q0…Q11-Zählweise laut [S10]).

### 4.2 Erwartete Frequenzen [R]

Schmitt-RC-Oszillator: T = R·C·[ln((V−VT−)/(V−VT+)) + ln(VT+/VT−)]. VT± für 3,3 V linear interpoliert aus den typischen
Werten bei 2 V und 4,5 V [S7]: VT+ ≈ 1,88 V, VT− ≈ 1,12 V → T ≈ 0,94·R·C. **Die Interpolation ist nicht verifiziert,
und die Min/Max-Streuung der Schwellen ist groß.**

| R_T | C_ges 10 pF | 15 pF | 20 pF | 30 pF | nach ÷256 (20 pF) |
|---|---|---|---|---|---|
| 150 kΩ (Pitch) | 708 kHz | 472 kHz | 354 kHz | 236 kHz | 1,38 kHz |
| 220 kΩ (Lautstärke) | 483 kHz | 322 kHz | 241 kHz | 161 kHz | 0,94 kHz |

Die Interrupt-Last liegt damit bei ~0,6–2,8 kHz je Kanal (unkritisch neben den 15,6 kHz der Audio-ISR).
Die Grundfrequenz hängt stark von Antenne und Aufbau ab. Deshalb zeigt die App die gemessene Oszillatorfrequenz an und
warnt, wenn sie innerhalb von ±2 % eines Vielfachen von 125 kHz liegt (Nähe zum 250-kHz-PWM, siehe Risiken). Dann wird
R_T gegen 120 k/180 k getauscht. Die Bausatz-Option mit beiliegenden Ausweichwiderständen ist nicht verifiziert.

### 4.3 Bauteilliste THEREMIN-Zusatz (alles THT)

| Pos. | Bauteil | Wert/Typ | Anz. | Quelle |
|---|---|---|---|---|
| U1 | Hex-Schmitt-Inverter | **SN74HC14N** (PDIP-14), LCSC C2907 | 1 | [S6][S7][S8] |
| U2, U3 | 12-Bit-Binärzähler | **CD74HC4040E** (PDIP-16), LCSC C2879060 (Lager knapp: 35); Alternative SN74HC4040N (DigiKey, nur Suchtreffer) | 2 | [S10][S11][S12] |
| – | IC-Fassungen | DIP-14 ×1, DIP-16 ×2 (Typ beliebig) | 3 | – |
| R_T1 | Metallschicht 1 % | 150 kΩ (Pitch) | 1 | Wert [R] |
| R_T2 | Metallschicht 1 % | 220 kΩ (Lautstärke) | 1 | Wert [R] |
| R_A1, R_A2 | ESD-/Berührschutz zur Antenne | 1 kΩ | 2 | nicht verifiziert (Standardpraxis) |
| R_S1, R_S2 | Serie zum Header (Schutz bei Fehlkonfiguration/SWD) | 1 kΩ | 2 | wie Rev 2.3 bei PB6/PB7 |
| R_F | Versorgungsfilter 3V3 | 47 Ω | 1 | nicht verifiziert |
| C | Keramik | 100 nF | 3 | – |
| C | Elko | 10 µF | 1 | – |
| C0 (optional) | NP0, **nicht bestücken**; Footprint zum Festlegen der Grundfrequenz | – | (1) | – |
| ANT1 | Tonhöhen-Antenne: Stab 15–25 cm (Messing/Kupfer ≥ 1,5 mm oder Teleskopantenne) an Lötöse/M3-Schraube, isoliert (Schrumpfschlauch) | – | 1 | Maße nicht verifiziert |
| ANT2 | Lautstärke-Antenne: Drahtschlaufe oder Kupferfläche (Platinenzunge ohne Lötstopp nicht nötig, Fläche darf isoliert sein) | – | 1 | nicht verifiziert |
| GND-Pad | freiliegende GND-Kupferfläche an der Stelle, an der die haltende Hand liegt (Erdbezug, Abschnitt 7) | – | 1 | Wirkung nicht verifiziert |
| Umbau Rev 2.3 | PLAY-Taster: Netz von Pin 5 (PB3) auf Pin 12 (PA13). Pull-up 10 kΩ zieht mit um. PB3 bekommt **keinen** Pull-up mehr | – | – | – |

Kosten der Zusatz-ICs: ca. 0,56 $ + 2 × 1,16 $ ≈ 2,9 $ bei LCSC [S8][S11], Stand der Abfrage; die Passiven sind
nicht beziffert.

### 4.4 Pinplan THEREMIN

| Header-Pin | Port | Rev 2.3 | **THEREMIN** | Konfiguration in der App |
|---|---|---|---|---|
| 1 | 5V | LM386 | unverändert | `furi_hal_power_enable_otg` (wie APP) |
| 2 | PA7 | Audio-PWM TIM1 | unverändert | – |
| 3, 4, 15, 16 | PA6, PA4, PC1, PC0 | Potis | **unverändert (4 Potis)** | ADC |
| **5** | **PB3** | PLAY | **Pitch-Takt ÷256 → TIM2_CH2** | `furi_hal_gpio_init_ex(&gpio_ext_pb3, GpioModeAltFunctionPushPull, GpioPullNo, GpioSpeedLow, GpioAltFn1TIM2)` |
| 6 | PB2 | REC | unverändert | Eingang Pull-up |
| 7 | PC3 | SHIFT | unverändert | Eingang Pull-up |
| 9 | 3V3 | Poti-Versorgung | + 74HC14/4040 (über 47 Ω) | – |
| **10** | **PA14** | frei | **Lautstärke-Takt ÷256 → EXTI14** | `GpioModeInterruptRise` + `furi_hal_gpio_add_int_callback(&gpio_swclk, …)` |
| **12** | **PA13** | frei | **PLAY-Taster** | Eingang Pull-up, Polling (kein EXTI) |
| 13, 14 | PB6, PB7 | frei | **frei** (Log-UART/Expansion bleiben aktiv; Reserve, z. B. später ToF per Software-I2C) | – |
| 17 | PB14 | REC-LED | unverändert | Ausgang |

Damit bleiben vier Potis, drei Taster und die LED erhalten. Gegenüber Rev 2.3 ändert sich nur das PLAY-Netz.

**Fallback a1'** (falls PLAY auf PB3 bleiben muss): Pitch → PA14 (EXTI14), Lautstärke → PB7 (EXTI7, mit
`expansion_disable` + `furi_hal_serial_control_acquire(FuriHalSerialIdUsart)`). Ferner Spielbereich nur grob (2.5). 🟡

### 4.5 Layout-Regeln

- Antennen-Knoten (R_A, R_T, U1-Eingang) kurz halten. **Keine GND-Fläche unter Antenne und Knoten**, sonst steigt die
  Grundkapazität und die relative Empfindlichkeit sinkt (Ableitung aus Δf/f ≈ ΔC/C).
- Abstand zum Audio-Pfad: PA7-Leitung, RC-Filter und LM386 möglichst weit weg. Getrennte GND-Rückführung des
  Oszillatorblocks zum Header-GND (Pin 8/11/18). Wirksamkeit nicht verifiziert.
- Pitch- und Lautstärke-Oszillator räumlich trennen. Die unterschiedlichen R_T halten auch die Frequenzen auseinander.
- Platzbedarf ca. 30 × 25 mm für 3 DIP-ICs + Passive (Schätzung, nicht verifiziert). Ob das neben 4 Potis, 3 Tastern und
  LM386 auf 70 × 56 mm passt, ist **nicht geprüft**. Eventuell braucht es eine größere Platine oder eine Antennenzunge.
- Nach KHM wirken auch Metallteile (USB-Kabel, Lautsprecher, PC) als unbeabsichtigte Antennen [S4].

---

## 5. Software-Konzept (App 2.0 + Seite „THEREMIN“)

**Erfassung**
- TIM2: Bus prüfen/einschalten (2.4), `PSC = 0`, `ARR = 0xFFFFFFFF`, CH2 als Eingang `LL_TIM_ACTIVEINPUT_DIRECTTI`,
  steigende Flanke, `ICPSC_DIV1`, Filter z. B. `FDIV1_N8` (gegen Glitches, Wert nicht verifiziert). Dann
  `LL_TIM_EnableIT_CC2` und `furi_hal_interrupt_set_isr(FuriHalInterruptIdTIM2, isr, ctx)`. Die ISR liest
  `LL_TIM_IC_GetCaptureCH2` in einen Ringpuffer und zählt `CC2OF` (Over-Capture) als Diagnose. Vorlage:
  `furi_hal/furi_hal_infrared.c:155-199`. Beim Beenden: ISR `NULL`, `LL_TIM_DeInit`, Bus aus, PB3 analog.
- PA14: EXTI-Callback schreibt `DWT->CYCCNT` in einen zweiten Ringpuffer. Beim Beenden `remove_int_callback` und PA14
  analog. Bei aktivem Debug-Flag SWD wiederherstellen (`furi_hal_debug_enable`, exportiert `api_symbols.csv:1407`).
- Mess-Thread alle **5 ms (200 Hz)**: f = (Anzahl Flanken − 1)·256 / (t_letzte − t_erste) über die Flanken der **letzten
  20 ms**. Ein 20-ms-Rechteckfenster löscht 50 Hz und Oberwellen (Netzbrumm) aus; für 60-Hz-Länder 16,7 ms (Einstellung).
  Gleiche Idee wie Linus' 20-ms-Frame [S1].

**Glättung**
- Grobfehler: Median der letzten 3 Werte. Dann einpoliger Tiefpass auf log(f), Zeitkonstante „Glide“ 0–100 ms. Die
  Engine schleift Tonhöhe und Lautstärke **pro Sample** nach (Slew), damit nichts „zippert“.
- Hysterese ist nicht nötig, weil die Tonhöhe kontinuierlich ist. Erst eine Skalen-Quantisierung braucht eine kleine
  Hysterese.

**Kalibrierung**
- Start: „Hände weg“ 2 s → Median = f0 je Antenne. Optional „Hand ganz nah“ 2 s → x_nah. Ohne diesen Schritt gilt ein
  Standardwert (z. B. 3 %, nicht verifiziert).
- Auto-Nullpunkt: Ist der Wert > 3 s stabil im Fernbereich (|x| < Schwelle, kleine Varianz), folgt f0 langsam nach
  (τ ≈ 30 s). Bei größerer Abweichung erfolgt keine Nachführung, damit eine ruhig gehaltene Hand nicht „wegkalibriert“ wird.
  Prinzip wie KHM [S4]. Die Zahlenwerte sind nicht verifiziert.
- Kalibrierwerte optional auf SD speichern (wie OT3 im EEPROM, `application.cpp:58-59`).
- Bei Berührung der Antenne springt die Frequenz stark → Wert begrenzen und „Berührung“ anzeigen.

**Abbildung**
- Verstimmung x = (f0 − f)/f0 > 0, wenn die Hand näher kommt.
- Nähe p = ln(x/x_fern)/ln(x_nah/x_fern), begrenzt auf 0…1. Die Log-Abbildung soll den steilen Nahbereich entzerren;
  ob sich das linear im Abstand anfühlt, ist **nicht verifiziert** und wird mit einer einstellbaren Kurve abgestimmt.
- Tonhöhe: Halbton n = n_unten + p·Umfang (Standard 3 Oktaven), f_Ton = 440·2^((n−69)/12) mit `powf` (exportiert laut APP-README).
- Skalen-Quantisierung optional: Aus / Chromatisch / Dur / Moll / Pentatonik, mit „Snap“ 0–100 %:
  n' = n + s·(nächster Skalenton − n). Bei s < 100 % bleibt das Theremin-Glissando erhalten.
- Lautstärke-Antenne wie beim echten Theremin: Hand nah = leiser. v = 1 − p_vol, Kurve v² (gehörgerecht, nicht
  verifiziert). Unter einer Schwelle schaltet ein Gate die Stimme stumm (Release-Hüllkurve).
- Ein-Antennen-Modus (nur Pitch bestückt oder Lautstärke-Hand frei): Gate über OK oder PLAY.

**Zusammenspiel mit App 2.0**
- Neue Seite **THEREMIN** (`Page` in `main.c:18-22` erweitern) und neue Felder `volatile float th_hz, th_gain` in
  `MsParams`. In `audio_engine.c` kommt eine eigene Mono-Stimme dazu: Wellenform (Sinus/Rechteck/Säge/Dreieck), danach
  das vorhandene Master-SVF-Filter.
- Potis auf dieser Seite: RV1 FILTER und RV2 RESONANCE wie immer. RV3 und RV4 bekommen seitenabhängig **Glide** und
  **Tonumfang**; alternativ bleiben Attack/Release und SHIFT + Poti schaltet um. Kein Poti entfällt.
- SHIFT + ▲/▼: Skala; SHIFT + ◀/▶: Grundton/Oktave; OK lang: Neukalibrierung.
- Anzeige: Notenname + Cent-Abweichung (Stimmgerät-Stil), Lautstärkebalken, Roh-f0/Δf, Diagnose (Over-Capture,
  PWM-Nähe-Warnung).
- REC: Bei laufendem Pattern wird der nächstliegende Halbton auf den nächsten Schritt der Synth-Spur geschrieben
  (wie bisher auf SYNTH).
- Ausgabe „Flipper“ (TIM16) und „Shield“ (TIM1) funktionieren beide, weil TIM2 unabhängig ist.

**Latenz [R]**
- Messfenster 20 ms → Gruppenlaufzeit 10 ms; Rechentakt 5 ms → im Mittel 2,5 ms; Audio-Ringpuffer 12–16 ms (APP-README).
  **Summe ≈ 25–29 ms.** Mit 10-ms-Fenster und kleinerem Puffer ≈ 15–20 ms, dann aber ohne 50-Hz-Auslöschung.
- Ob 25 ms beim Spielen stören, ist nicht verifiziert (Hörtest am Prototyp).

---

## 6. Bestehende Projekte

| Projekt | Was ist übertragbar? | Quelle |
|---|---|---|
| **Open Theremin V3** (Arduino-Shield, GaudiLabs) | Zwei Heterodyn-Oszillatoren. **Pitch per Timer1-Input-Capture** (OT3 `ihandlers.cpp:66-67` ICES1, `:149-151` ICR1-Differenz). **Lautstärke per INT0 + Zeitstempel TCNT1** (`:78-80`, `:179-180`). Kalibrierung beim Start (`application.cpp:301-308`). → Genau die Aufteilung TIM2-Capture/EXTI dieser Empfehlung | OT3; Arduino-Blog (nur Suchtreffer) |
| C64-Theremin (Linus Åkesson) | 555-RC-Oszillator, Pulszählung je 20-ms-Frame, ~30 pF Antenne, ~1 pF Hand, Hinweise zu Erdung/Akku | [S1] |
| KHM „Theremin as a Capacitive Sensing Device“ | 4,1-MHz-LC, Arduino-Zähler T1, 100-ms-Tor, Autokalibrierung | [S4] |
| FPGA-/Teensy-Theremin (V. Lopatin) | Antennen-C 7–9 pF, Pitch-/Vol-Frequenzen ~1,5× getrennt | [S3]; Teensy-Forum (Inhalt nicht abrufbar) |
| STM32-Frequenzmessung per Input-Capture | allgemeine Beispiele | [S29][S30] (nur Suchtreffer) |
| Flipper: `hc_sr04`, `usping` | DWT-Zeitmessung und `expansion_disable` in Apps | ATP (siehe 2.4) |
| Flipper-Theremin-App | **Kein Treffer** für „theremin“ im offiziellen Katalog (CAT, 535 Einträge durchsucht) und in der Websuche | CAT |

---

## 7. Ampel, Aufwand, Risiken

### 7.1 Ampel (Zusammenfassung)

| Option | Ampel | Begründung |
|---|---|---|
| **a1: 74HC14 + 74HC4040, Pitch TIM2 (PB3), Vol EXTI (PA14), PLAY → PA13** | **🟢 / 🟡** | Pins, Timer, Symbole und Auflösung sind belegt. Empfindlichkeit, Erdung und PWM-Störungen lassen sich nur am Prototyp klären |
| a1' gleiche Hardware, nur EXTI (Rev-2.3-Pinning) | 🟡 | ferner Bereich zu grob |
| a2 LC / a3 Heterodyn | 🟡 | mehr Bauteile/Abgleich, kein Vorteil bei TIM2-Auflösung |
| FDC2214 | 🔴 Kit / 🟡 Modul | WQFN, Software-I2C |
| FDC1004, TSC, Sharp an PC3, VL53L1X, VCNL4040 | 🟡 | langsamer/gröber oder SMD |
| MTCH112, IQS231B, SX9310, HC-SR04/RCWL-1601 | 🔴 | Schaltausgang, zu grob/langsam oder WLCSP |

### 7.2 Aufwandsschätzung (Personentage, nicht verifiziert)

| Arbeitspaket | PT |
|---|---|
| Schaltplan + Layout-Ergänzung (inkl. PLAY-Umzug, Antennenmechanik) | 2–3 |
| Prototyp aufbauen + Messplan (Abschnitt 8) | 2–3 |
| Treiber Frequenzmessung (TIM2-Capture, EXTI/DWT, Fenster, Diagnose) | 1–2 |
| Engine-Stimme + Seite THEREMIN + Abbildung/Skalen | 2 |
| Kalibrierung/Autokalibrierung + Feintuning | 2 |
| Lötanleitung + Bauteilliste | 1 |
| **Summe** | **≈ 10–13** |

### 7.3 Risiken

| Risiko | Wirkung | Gegenmaßnahme | Status |
|---|---|---|---|
| **Akkubetrieb ohne Erdbezug** | geringere Empfindlichkeit, unruhiger | GND-Kontaktfläche, die die haltende Hand berührt; USB an geerdetem PC/Netzteil. Spielen mit Netzteil: Y-Kondensatoren koppeln an Erde [S1] | Richtung belegt [S1], Ausmaß nicht verifiziert |
| **250-kHz-PWM (PA7) / LM386 koppelt ein** | Mitziehen (Injection-Locking) bei f_osc ≈ n·250 kHz oder 3:2, Sprünge in der Tonhöhe | Abstand im Layout, getrennte GND-Rückführung, R_T so wählen, dass f_osc nicht nahe n·125 kHz liegt, App-Warnung. Test: Messwert bei stummem vs. lautem Audio vergleichen | nicht verifiziert |
| Netzbrumm 50 Hz über den Körper | Vibrato 50/100 Hz | 20-ms-Fenster (Auslöschung) | Prinzip [R] |
| Temperaturdrift (R, Schmitt-Schwellen, Hand-Wärme) | Nullpunkt wandert | Auto-Nullpunkt, Metallschicht-R | Drift belegt [S4], Größe nicht verifiziert |
| Gegenseitiges Mitziehen Pitch/Vol (gleiches IC) | Kopplung | R_T 150 k vs. 220 k, räumliche Trennung | Empfehlung [S3] |
| Versorgung 3V3 schwankt | Frequenz schwankt | RC-Filter 47 Ω/10 µF + 100 nF. Bei Schmitt-RC hängen beide Schwellen etwa proportional an VCC, die Frequenz daher nur schwach (nicht verifiziert) | nicht verifiziert |
| TIM2 schon belegt (IR/RFID/Sub-GHz im Hintergrund) | Absturz durch `furi_check` (`furi_hal_bus.c:194`) | vorher `furi_hal_bus_is_enabled` prüfen | belegt |
| EXTI-Jitter (Lautstärke) | Rauschen | 20-ms-Fenster, Median; Pitch nutzt TIM2 | Größe nicht verifiziert |
| ESD beim Berühren der Antenne | IC-Schaden | 1 kΩ + Isolierung der Antenne | nicht verifiziert |
| Lieferbarkeit CD74HC4040E (LCSC 35 Stück) | Kit-Engpass | Zweitquelle SN74HC4040N (DigiKey) prüfen | [S11] |
| Platz auf 70 × 56 mm | größere Platine | Layoutprüfung | nicht geprüft |
| EMV (Oszillatoren strahlen über die Antenne im Bereich 0,2–1 MHz ab) | CE-Konformität des Kits | EMV-Vorprüfung | nicht verifiziert |

---

## 8. Messplan Prototyp (vor Kit-Freigabe)

1. f0 beider Kanäle mit realer Antenne ermitteln (App-Diagnose oder Oszilloskop) und mit 4.2 vergleichen.
2. Kennlinie Δf/f über dem Abstand 2…40 cm in drei Situationen: Flipper in der Hand (GND-Pad berührt) / auf dem Tisch mit
   Akku / USB am PC.
3. Rauschen (Standardabweichung über 10 s) TIM2 vs. EXTI bei gleicher Quelle → EXTI-Jitter quantifizieren.
4. PWM-Test: Messwert ohne und mit Audio (Sinus, volle Lautstärke), f0 über 200…800 kHz verstimmen (C0-Footprint) →
   Lock-in-Zonen finden.
5. Drift über 30 min nach dem Einschalten und bei Handwärme.
6. Hörtest Latenz: 10-ms- vs. 20-ms-Fenster.

---

## Quellenverzeichnis

| Nr. | Quelle | URL |
|---|---|---|
| S1 | Linus Åkesson, C64 Theremin | https://www.linusakesson.net/hardware/theremin/ |
| S2 | UCF Senior Design 2012, Antenna Capacitance | https://www.ece.ucf.edu/seniordesign/su2012fa2012/g01/tools.html |
| S3 | FPGA Theremin Project, Oscillators and Inductors | https://fpga-theremin.github.io/theremin/oscillators.html |
| S4 | KHM Lab, Theremin as a Capacitive Sensing Device | https://interface.khm.de/index.php/lab/interfaces-advanced/theremin-as-a-capacitive-sensing-device/index.html |
| S5 | Open Theremin V3 (GitHub, geklont) | https://github.com/GaudiLabs/OpenTheremin_V3 |
| S6 | TI SN74HC14 Produktseite | https://www.ti.com/product/es-mx/SN74HC14 |
| S7 | TI SN74HC14 Datenblatt SCLS085F (Kopie) | https://www.rcscomponents.kiev.ua/datasheets/scls085f.pdf |
| S8 | LCSC SN74HC14N C2907 | https://lcsc.com/product-detail/Inverters_Texas-Instruments-SN74HC14N_C2907.html |
| S9 | Electrokit SN74HC14N | https://www.electrokit.com/produkt/74hc14-dip-14-hex-inverter-with-schmitt-triggers |
| S10 | Philips 74HC4040 Datenblatt | https://pira.cz/pdf/74HC4040.pdf |
| S11 | LCSC CD74HC4040E C2879060 | https://www.lcsc.com/product-detail/C2879060.html |
| S12 | DigiKey CD74HC4040E (16-PDIP) | https://www.digikey.de/en/products/detail/texas-instruments/CD74HC4040E/1507114 |
| S13 | DigiKey CD74HC14E (14-PDIP) | https://www.digikey.de/en/products/detail/texas-instruments/CD74HC14E/475906 |
| S14 | TI FDC2214 Produktseite | https://www.ti.com/product/es-mx/FDC2214 |
| S15 | LCSC FDC2214RGHT (nur Suchtreffer) | https://lcsc.com/product-detail/Others_Texas-Instruments_FDC2214RGHT_Texas-Instruments-TI-FDC2214RGHT_C195016.html |
| S16 | TI FDC1004 Produktseite | https://www.ti.com/product/fdc1004 |
| S17 | Microchip MTCH112 Datenblatt | https://datasheet.chipsmall.com/MTCH112-I-SN/224929.pdf |
| S18 | Azoteq IQS231A/B Datenblatt | https://www.azoteq.com/images/stories/pdf/iqs231ab_datasheet.pdf |
| S19 | LCSC SX9310ICSTRT (WLCSP-9) | https://fat.lcsc.com/product-detail/C5334457.html |
| S20 | Pololu-Infoblatt Sharp GP2Y0A21YK0F | https://course.ccs.neu.edu/cs4610/docs/pololu_sharp_gp2y0a21yk0f_136.pdf |
| S21 | Sharp GP2Y0A41SK0F Datenblatt | https://cours.polymtl.ca/inf1900/materiel/capteurs/specEtDoc/gp2y0a41sk_e.pdf |
| S22 | ST VL53L1X Produktseite | https://st.com/en/product/vl53l1x.html |
| S23 | Pololu 3415 VL53L1X-Carrier (nur Suchtreffer) | https://www.pololu.com/product/3415 |
| S24 | Vishay VCNL4040 Datenblatt | https://datasheet.chipsmall.com/VCNL4040-SB/455283.pdf |
| S25 | HC-SR04 User Manual | https://web.eece.maine.edu/%7Ezhu/book/lab/HC-SR04%20User%20Manual.pdf |
| S26 | Adafruit 4007 RCWL-1601 | https://www.adafruit.com/product/4007 |
| S27 | all-the-plugins (hc_sr04, usping), geklont | https://github.com/xMasterX/all-the-plugins |
| S28 | KiCad-Symbole (74xx.lib, 4xxx.lib), geklont | https://github.com/KiCad/kicad-symbols |
| S29 | DeepBlueEmbedded, STM32 Input Capture Frequency Measurement (nur Suchtreffer) | https://deepbluembedded.com/stm32-input-capture-frequency-measurement-example-timer-input-capture-mode/ |
| S30 | mbed Frequency_Counter_for_STM32F4xx (nur Suchtreffer) | https://os.mbed.com/users/kenjiArai/code/Frequency_Counter_for_STM32F4xx//rev |
| S31 | Arduino-Blog „The real open source theremin on Arduino“ (nur Suchtreffer) | https://blog.arduino.cc/2016/01/11/the-real-open-source-theremin-on-arduino/ |
