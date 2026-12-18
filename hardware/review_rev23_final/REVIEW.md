# Unabhängiges Review – Music Studio Shield Rev 2.3 + App v2

Stand 05.11.2026. Geprüft wurden `music_shield_v2_3.kicad_pcb` und `flipper_music_app_v2/*`. Grundlage ist die offizielle Firmware, Commit `9981d9d4` vom 30.10.2026. Die Prüfskripte des Projekts habe ich nicht benutzt. Alle Ergebnisse stammen aus eigenem Code in diesem Ordner. Es wurde nichts in den Projektordnern geändert.

Dateien in diesem Ordner:

| Datei | Inhalt |
|---|---|
| `rv_pcb.py` | eigener S-Expression-Parser, analytische DRC, Netzliste aus der Geometrie, GND-Zonen-Näherung auf 0,02-mm-Raster |
| `rv_pcb_result.json` | Rohergebnisse der Platinenprüfung |
| `pruef_01_gesamt.png`, `pruef_02_details.png` | Prüfbilder |
| `rv_calc.py`, `rv_calc_ausgabe.txt` | Rechnungen zu R9, LM386, Filter und Aufnahme-Latenz |
| `app_pruefung/rv_compile.sh` | eigener Syntax- und Objekt-Check |
| `app_pruefung/undef_symbole.txt` | Symbolliste |
| `app_pruefung/dsp2.c`, `dsp_o2.s`, `mca_ergebnis.txt` | Zyklen-Schätzung mit clang und llvm-mca für Cortex-M4 |

---

## 0. Kurzfazit

* **Platine elektrisch in Ordnung.**
  * Die Ist-Netzliste aus der Kupfergeometrie stimmt in allen 21 Netzen mit der Soll-Schaltung überein. Alle offen vorgesehenen Pads sind wirklich offen.
  * Die analytische DRC findet keinen Verstoß.
  * R9/VPOT, die LM386-Beschaltung (TI SNAS545D), die Taster-Diagonalen und die Polaritäten sind korrekt.
  * Zwei Risiken betreffen die Fertigung: Die GND-Zone hat keine gespeicherte Füllung. Für den B3F-4050 fehlen vermutlich die Bohrungen für die Positionierzapfen.
* **Die App nutzt die Flipper-API korrekt.**
  * Alle externen Symbole sind mit `+` exportiert.
  * TIM1 ergibt PSC=0, ARR=255, CCR=128 und mit RCR=15 genau 15.625 Hz bei 64 MHz.
  * Kritisch ist die Aufnahme: Durch die nicht kompensierte Pufferlatenz (61–65 ms) landen Anschläge ab etwa 120 BPM systematisch einen Schritt zu spät.
  * Dazu kommen ein Use-after-free beim Beenden und ein Prüfskript, das falsch „fehlerfrei“ meldet.

---

## 1. Platine

### 1.1 Verfahren

| Schritt | Vorgehen |
|---|---|
| Parser | Eigener Parser (`rv_pcb.py`): 29 Footprints, 96 Kupfer-Pads, 4 NPTH-Bohrungen, 110 Segmente, 9 Vias, 1 Zone. Pad-Lagen werden aus Footprint-Position und -Drehung berechnet. |
| DRC | Exakt statt Rasterung. Kupfer wird als Kapsel (Kreis, Bahn, Oval) oder Rechteck-Polygon modelliert. Abstand = Abstand der Kern-Geometrien (Strecke–Strecke, Strecke–Polygon) minus Radien. Alle Paare auf gemeinsamer Lage werden geprüft. |
| Netzliste | Aus der Berührung von Kupfer gebildet (Union-Find), nicht aus den `(net …)`-Attributen. Danach Vergleich je Pad (`Ref.Pin`) mit der Soll-Schaltung aus der Aufgabenstellung. |
| GND-Zone (B.Cu) | Eigene Füllungs-Näherung auf 0,02-mm-Raster mit analytischen Abstandsfeldern. Abzug von 0,5 mm Abstand zu Fremdkupfer und NPTH, Öffnung mit `min_thickness` 0,25, Thermal-Stege 0,5/0,5 (Lage 0°/45°, bessere Variante gewählt). Danach Inselanalyse. Das ist grob: KiCad füllt nicht identisch. |

### 1.2 Ergebnisse

| Prüfung | Ergebnis |
|---|---|
| Ist-Netzliste vs. Soll (21 Netze) | **alle OK**, kein Netz zerfällt, keine Fremd-Pads (`rv_pcb_result.json` → `soll_vs_ist`) |
| Soll-offene Pads (U1.1/8, J1B.10/12/13/14, SWx.2/3) | wirklich offen |
| Deklarierte Netze vs. Geometrie | keine Abweichung |
| Bahn–Bahn (Fremdnetz, gleiche Lage), Soll ≥ 0,25 | min **0,35 mm** (LED2_A ↔ +3V3) |
| Bahn–Via, Soll ≥ 0,25 | min **0,35 mm** (PC1 ↔ +3V3-Via) |
| Bahn–Pad, Soll ≥ 0,5 | min **0,55 mm** (R1.2 +3V3 ↔ PB2-Bahn) |
| Via–Pad, Soll ≥ 0,5 | min **0,65 mm** (C6.2 ↔ PA6-Via) |
| Pad–Pad zwischen Bauteilen ≥ 0,5 / im Bauteil ≥ 0,4 | min 1,05 / **0,50 mm** (C4.1 ↔ C4.2) |
| Kupfer–Rand (Regel 0,3) | min 0,37 mm (J1A.2) |
| Bohrung–Bohrung | min 1,25 mm; NPTH–Kupfer min 2,36 mm |
| Bahnbreiten (Signal 0,3 / 3V3+VPOT 0,4 / +5V, AOUT, SPK 0,8) | alle wie gefordert |
| Offene Bahnenden | keine |
| GND-Zone zusammenhängend | 1 Zusammenhangsgebiet; alle 21 GND-Pads angebunden. Thermal-Stege: J1A.8, J1B.11, J1B.18, U1.2 und C5.2 nur mit **2** Stegen (KiCad-Minimum), alle übrigen mit 3–4 |

**Bauteilprüfung:**

* **R9 / VPOT:** R9.1 = +3V3, R9.2 = VPOT = RVx.3. Die Potis liegen mit Pin 1 an GND und Pin 2 an PA6/PA4/PC1/PC0.
* **LM386 (Pinout laut TI SNAS545D, Tabelle 5-1):**
  * Pin 3 (+IN) liegt an AIN.
  * Pin 2 (−IN) und Pin 4 liegen an GND. Das ist laut TI 9.2.1.2.2 richtig, weil die DC-Quellimpedanz < 10 kΩ ist (C1 sperrt DC, R7 = 2,2 kΩ).
  * Pin 6 = +5V mit C3 und C4.
  * Pin 7 = C5 10 µF, wie im TI-Beispiel Bild 9-3.
  * Pin 5 → C6+ → J2.1, Zobel R8 10 Ω + C7 47 nF nach GND. TI zeigt 10 Ω + 0,05 µF.
  * Pin 1 und Pin 8 sind offen (Verstärkung 20, TI 6.5).
* **Elko-Polarität:** C4+ an +5V, C5+ an BYP, C6+ an AOUT (DC ≈ Vs/2). Pad 1 ist jeweils das Rechteck-Pad, das „+“ im Druck steht daneben (`pruef_02_details.png`).
* **LED:** K ist jeweils das Rechteck-Pad und liegt an GND. Ein „K“ ist im Druck markiert.
* **Taster:** Belegt sind Pad 1 (−2,5/−6,25) und Pad 4 (+2,5/+6,25). Das ist die Diagonale im Raster 5,0 × 12,5 mm. Intern verbundene Pin-Paare liegen bei 4-Pin-Tastern immer an einer gemeinsamen Gehäusekante, eine Diagonale also immer über dem Kontakt. Die unbelegten Pads 2 und 3 halten zu fremdem Kupfer ≥ 0,5 mm ein. **Empfehlung:** In der Bauanleitung einen Durchgangstest vor dem Einlöten vorsehen.

### 1.3 Nachrechnung R9 und Eingangspegel (`rv_calc_ausgabe.txt`)

**VPOT mit R9 = 1 kΩ und 4 Potis à 10 kΩ parallel (2,5 kΩ):**

* Nennwert: VPOT = 3,3 V · 2,5/3,5 = **2,357 V**. Querstrom 0,94 mA.
* RK09L1140A2U hat ±20 % Toleranz ([RS](https://th.rs-online.com/web/p/potentiometers/1728073)).
* Bandbreite: **2,17 V** (−20 %, 3,25 V) bis **2,51 V** (+20 %, 3,35 V).
* Im obersten Fall begrenzt das ADC knapp; das ist unkritisch. Der ADC-Bereich endet bei 2,5 V wegen VREFBUF-Skala 1 (`furi_hal_adc.c:150-153`). Der Pin selbst verträgt VDDA.

**Folge für die App:** `shield.c:14` setzt `POT_FULL_MV 2300`. Bei Potis unter etwa −10 % Toleranz endet der Rechtsanschlag bei 120–126 statt 127 (Befund G1).

**LM386-Eingang:**

* Teiler R6 47k zu (R7 2k2 ∥ Rin 50 kΩ laut TI 6.5) = 0,0429.
* PWM-Vollaussteuerung ±1,65 V ergibt **±71 mV** an Pin 3. Eine Schaltflanke 0 → 3,3 V an PA7 ergibt im ungünstigsten Fall 142 mV.
* Grenze laut TI 6.1: ±0,4 V. **Reserve Faktor 5,6, also OK.**
* Ausgang: 1,42 Vpk, an 8 Ω etwa 125 mW.

**Filter:**

* Tiefpass R6∥R7∥Rin ∥ C2: f_g = **7,89 kHz**. Der Kommentar in `audio_engine.c:8` stimmt.
* Der 250-kHz-Träger wird um 30 dB gedämpft. Restträger am Ausgang etwa 57 mV.
* Hochpass C6 an 8 Ω liegt bei 90 Hz. Der Kick (50–160 Hz) verliert dadurch Tiefe. TI verwendet 250 µF. Ein kleiner Lautsprecher kann das ohnehin nicht wiedergeben; nur Hinweis.
* Spiegelfrequenzen der 15,625-kHz-Abtastung (z. B. 5 kHz → 10,6 kHz) werden nur um etwa 4,5 dB (RC) plus 8 dB (Halteglied) gedämpft. Siehe G6.

---

## 2. App v2

### 2.1 Syntax-Check

**`check_app.sh` meldet „sauber“, prüft die App aber nie.**

* In der Firmware-Kopie fehlen die Submodule `lib/libusb_stm32` und `lib/stm32wb_copro` (`git submodule status`: „-“).
* Deshalb bricht gcc in jeder Datei mit `furi_hal_usb.h:3: fatal error: usb.h: No such file or directory` ab.
* Die Meldung wird durch `| head -40` (check_app.sh:8) hinter 40 Zeilen Header-Warnungen abgeschnitten.

**Eigene Prüfung (`app_pruefung/rv_compile.sh`):**

* Die beiden Submodule wurden auf den gepinnten Commits `6ca2857` und `133182d` geklont.
* Ergebnis mit `-Wall -Wextra`: **0 Diagnosen in App-Dateien, exit 0** für audio_engine.c, shield.c und main.c.

### 2.2 Exportierte Symbole

Methode: Host-Objektdateien erzeugt (`-S`, ARM-Barrieren entfernt, assembliert), dann `nm -u` gegen `targets/f7/api_symbols.csv` abgeglichen.

* **Alle 67 externen Firmware- und libc-Symbole sind mit `+` exportiert.**
* Die LL_TIM-Funktionen, `__DMB` und `NVIC_*` sind static inline in den Headern; TIM1 und TIM16 sind Makros.
* Mit den echten FAP-Flags (`-Os -fno-math-errno`, `site_scons/cc.scons:35-36`, `extapps.scons:27`) erzeugt der Compiler aus `powf(2.718…, x)` kein `expf`. `expf`, `sinf`, `cosf` und `tanf` wären mit „-“ markiert und nicht exportiert.
* `malloc` + `memset` wird zu `calloc` zusammengefasst; `calloc` ist exportiert.
* Einschränkung: Es wurde mit x86-gcc und clang geprüft, nicht mit arm-none-eabi-gcc. Diese Kombination ist nur im echten fbt-Build endgültig belegt.

### 2.3 Timer, Takt und Interrupt (gegen den Firmware-Quelltext)

| Frage | Befund | Beleg |
|---|---|---|
| `furi_hal_pwm_start(Tim1PA7, 250000, 50)` | freq_div = 256, PSC = 256/65536 = **0**, period 256 → **ARR = 255**, CCR = 128 | `furi_hal_pwm.c:101-110` |
| TIM1-Takt | PLL: HSE 32 MHz /2 ×8 /2 = 64 MHz, AHB /1, **APB2 /1** → Timertakt = 64 MHz | `furi_hal_clock.c:64,82,103,111` |
| RCR = 15 | Ein UEV und UIF entsteht nur, wenn REP_CNT 0 erreicht, also alle 16 Perioden: 64 MHz/256/16 = **15.625 Hz**. CCR1-Preload ist an (`furi_hal_pwm.c:39`), dadurch wird CCR1 synchron zum UEV übernommen und ist 64 µs gegen ISR-Jitter tolerant. `UG` lädt RCR sofort, das UIF aus UG wird gelöscht (`audio_engine.c:537-539`). | [RM0434 §27.3.3](https://docs.dirba.io/rm0434-stm32wb55-35/27-advanced-control-timer-tim1/) |
| PA7 = TIM1_CH1N | PA7 läuft auf AF1 TIM1. Aktiviert wird nur CC1NE (nicht CC1E), Polarität HIGH, MOE = 1. OC1N folgt OC1REF ohne Totzeit (DTG = 0), CCR1 wirkt also mit richtigem Tastgrad. Die zugehörige RM-Tabelle konnte ich online nicht abrufen; die offizielle App *signal_generator* nutzt denselben Weg. | `furi_hal_pwm.c:24-29,39-45` |
| `FuriHalInterruptIdTim1UpTim16` | Wird sonst nur von `furi_hal_ibutton.c:14` (Emulation) und `furi_hal_nfc_timer.c:44` benutzt. Beide laufen nicht gleichzeitig mit einer App. | grep |
| `set_isr`, wenn schon eine ISR gesetzt ist | **`furi_check(isr_descr->isr == NULL)` → Absturz.** Ein IRQ ohne ISR stürzt ebenfalls ab (`:89-90`). `set_isr(NULL)` sperrt den IRQ im NVIC und löscht pending; die Reihenfolge in `ms_engine_stop` (UIE aus → ISR NULL → pwm_stop) ist korrekt. | `furi_hal_interrupt.c:164-177` |
| TIM1-Bus schon an | `furi_hal_bus_enable` prüft, dass APB2-TIM1 aus ist, und stürzt sonst ab. Das trifft nur zu, wenn ein anderer TIM1-Nutzer aktiv ist (IR, RFID, iButton, NFC) – im App-Kontext praktisch nie. | `furi_hal_bus.c:200` |
| Weg TIM16 (intern) | `speaker_acquire` schaltet Bus und PB8-AF ein und setzt Insomnia (`furi_hal_speaker.c:33-41`). `speaker_start` macht LL_TIM_Init mit PSC 499, MOE und Zähler an (`:98-119`). Danach setzt die App PSC=0, ARR=255, RCR=15 und UG. TIM16 hat ein 8-Bit-RCR, also **plausibel**. **Aber:** Der CCR1-Preload ist bei TIM16 nicht aktiv (LL_TIM_OC_Init setzt OC1PE nicht), dazu Befund G4. Freigabe über `speaker_release` aus demselben Thread (Owner-Check `:49`): in Ordnung, weil `apply_output` und `ms_engine_free` beide im App-Thread laufen. | |
| Schlaf | STOP2 würde TIM1 anhalten. Tickless Idle erst ab 4 Ticks (`FreeRTOSConfig.h:59`); der Render-Thread wacht jeden Tick auf (`audio_engine.c:466`). Praktisch kein Problem, aber nur implizit abgesichert (G5). | `furi_hal_power.c:166-167` |

### 2.4 Echtzeit, Threads und Ressourcen

* **Ringpuffer:**
  * Single-Producer/Single-Consumer mit 32-Bit-Laufindizes. Die Differenz `rb_w - rb_r` ist auch beim Überlauf korrekt.
  * `__DMB()` vor dem Veröffentlichen von `rb_w` (`audio_engine.c:475`). Die ISR schreibt nur `rb_r`.
  * Das Vorfüllen in `ms_engine_start` geschieht, bevor die ISR aktiv ist. **Korrekt.**
* **Parameter:** `MsParams` und `MsPattern` sind einzelne volatile Bytes, gelesen im Render-Thread. Unkritisch.
* **Inkonsistent liest nur `ms_engine_record_step`:** Es liest `step`, `countdown` und `step_len` nicht atomar, und vor allem den *Render*-Stand statt des hörbaren Stands (K1).
* **CPU-Last** (Budget 64 MHz / 15.625 Hz = **4096 Zyklen je Sample**). Zyklen aus llvm-mca für Cortex-M4 (`mca_ergebnis.txt`):

  | Stimme | Zyklen je Sample |
  |---|---|
  | Kick | 63 |
  | Snare | 78 |
  | HiHat | 47 |
  | Clap | 180, plus **1 × `powf` je Sample** in den ersten 30 ms (`audio_engine.c:238`) |
  | Sinus | 34 |
  | Säge | 74 |
  | Rechteck | 133 |
  | Dreieck | 141 |
  | Summe/Filter/Clip | etwa 80 |

  Mit etwa 20 % Zuschlag für Sprünge:
  * **Typisch** (Demo-Pattern + 1–2 Synth-Stimmen): etwa 450–550 Zyklen ≈ **11–13 %**.
  * **Worst Case** (6 Claps + 4 Dreiecke) ohne `powf`: etwa 2.100 Zyklen ≈ 50 %.
  * Dazu 6 × `powf` während der Clap-Bursts. Die Kosten von `powf` auf dem M4F hängen von der newlib-Variante ab (bei doppelter Genauigkeit soft-float) und sind **nicht ermittelt**. Bei mehr als etwa 330 Zyklen je Aufruf kann das Budget kurz überschritten werden. Der 65-ms-Puffer überbrückt das, aber der Render-Thread mit `FuriThreadPriorityHigh` (17 > Normal 16, `thread.h:38-39`, gesetzt in `audio_engine.c:511`) verdrängt dann App- und GUI-Thread (M3).
  * **ISR:** etwa 80–120 Zyklen (Eintritt, furi-Wrapper mit `furi_check` und DWT-Zählung `furi_hal_interrupt.c:87-94`, Rumpf) × 15.625/s ≈ **2–3 %**.
* **Stacks:**
  * clang `-fstack-usage`: render_block mit allen Inlines 144 B, plus `block[64]`, Queue-Aufruf und FPU-Kontext. Unter 700 B gegenüber **2048 B** Thread-Stack (`audio_engine.c:510`). OK.
  * App-Stack 4 KB (`application.fam:7`): Der Zustand liegt per `malloc` auf dem Heap; die Zeichenroutinen laufen im GUI-Thread. OK.
* **Aufräumen:**
  * Engine: UIE aus → ISR NULL → PWM bzw. Speaker frei → Thread join → free.
  * Shield: ADC frei, Pins analog, OTG nur ab, wenn die App es eingeschaltet hat.
  * Fehler: Reihenfolge gegenüber dem ViewPort (M1).
* **Thread-Neustart:** `furi_thread_start` verlangt den Zustand `Stopped` (`thread.c:396`). Das ist nach `join` gegeben, also ist ein mehrfaches Umschalten der Ausgabe OK.
* **ADC:**
  * `furi_hal_adc_acquire` wartet mit `FuriWaitForever` (`furi_hal_adc.c:96`). Es wird für die ganze Laufzeit gehalten; andere Nutzer sind nur Beispiel- und JS-Apps. OK.
  * Kanäle: PA6 = 11, PA4 = 9, PC1 = 2, PC0 = 1 (`furi_hal_resources.c:81,86,131,136`). Stimmt.
  * Pro Wert 260 µs (`furi_hal_adc.h`, Doku zu Oversample64), also etwa 1 ms pro Abfrage alle 20 ms unter dem App-Mutex. OK.
* **PB14 = `gpio_ibutton`** ist exportiert und wird als Push-Pull betrieben (`shield.c:45`). OK.
* **5 V über `furi_hal_power_enable_otg`:** BQ25896-Boost, 30 ms Wartezeit, Rückgabe des Ist-Zustands (`furi_hal_power.c:344-353`). OK.

### 2.5 Bedienlogik

Eingabe-Ereignisse laut `input.h` und `input.c:13-14`:

* `Press` und `Release` kommen sofort nach dem Entprellen.
* `Short` kommt erst **nach dem Loslassen** innerhalb von 300 ms.
* `Long` kommt nach 300 ms.
* `Repeat` kommt danach alle 150 ms.

Befunde: M2 (Live-Einspielen über `Short`), G2 (Umschalter reagieren auf `Repeat`), G3 (5 V lässt sich nicht abschalten).

---

## 3. Befundliste

### Kritisch

**K1 – Aufnahme quantisiert systematisch einen Schritt zu spät**

* Stellen: `audio_engine.c:599-604` (`ms_engine_record_step`), `music_studio.h:18` (`MS_RB_SIZE 1024`).
* `step` und `countdown` beschreiben den Render-Stand. Dieser liegt um den Pufferfüllstand vor dem Hörbaren: 960–1024 Samples, also **61–65 ms** (`render_thread` füllt nach, sobald 64 Samples frei sind, `audio_engine.c:465`).
* Das sind 0,49 Schritte bei 120 BPM und 1,0 Schritt bei 240 BPM.
* Simulation (`rv_calc.py`): falsch gerundet werden 39 % der Anschläge bei 90 BPM, 51 % bei 120 BPM und 76 % bei 180 BPM. Ein Anschlag genau auf dem Schlag landet ab 120 BPM immer auf dem Folgeschritt.
* Die Schrittanzeige (`ms_engine_current_step`, `main.c:354`) läuft ebenfalls 65 ms voraus.
* **Fix:** Die hörbare Position berechnen, z. B.:

  ```c
  uint32_t lag = e->rb_w - e->rb_r;
  int32_t abs = e->step * len + (len - left) - lag;  /* modulo 16*len, negativ korrigieren */
  step = abs / len; pos = abs % len;
  ```

  Den Puffer zusätzlich auf 256 Samples (16 ms) verkleinern. Die CPU-Reserve reicht dafür (2.4). Das verringert auch die Klang-Latenz bei Live-Anschlägen.

**K2 – Prüfskript meldet fälschlich „keine Fehler“** (Prozess)

* Stelle: `scratchpad/check_app.sh:8` (`| head -40`) zusammen mit den fehlenden Submodulen.
* gcc bricht an `usb.h` ab, bevor es eine App-Zeile prüft (2.1). Alle bisherigen „Syntax OK“-Aussagen auf dieser Basis sind ungültig.
* **Fix:**
  * Submodule nachziehen: `git submodule update --init lib/libusb_stm32 lib/stm32wb_copro`.
  * Den Exit-Code von gcc auswerten statt `head`.
  * Oder `app_pruefung/rv_compile.sh` verwenden (eigene Prüfung: 0 Befunde).
  * Endgültig nur mit `ufbt build` und arm-none-eabi-gcc.

### Mittel

**M1 – Use-after-free beim Beenden**

* Stelle: `main.c:600-605`.
* `ms_engine_free` und `ms_shield_free` laufen (Z. 601-602), **bevor** der ViewPort entfernt ist (Z. 603-604).
* Der GUI-Thread kann in dieser Zeit `draw_callback` → `ms_engine_current_step` / `ms_engine_is_playing` auf freigegebenem Speicher aufrufen. Der Mutex schützt nicht, weil `free` ihn nicht hält.
* **Fix:** Zuerst `view_port_enabled_set(false)` und `gui_remove_view_port`, danach Engine und Shield freigeben.

**M2 – Live-Einspielen auf der DRUMS-Seite reagiert auf `InputTypeShort`**

* Stellen: `main.c:142-153`.
* `Short` kommt erst beim Loslassen und gar nicht, wenn die Taste länger als 300 ms gehalten wird. Damit wird die Loslass-Zeit aufgenommen; sie liegt typisch 80–150 ms nach dem Druck.
* **Fix:** Bei `rec && playing` auf `InputTypePress` reagieren, wie es die SYNTH-Seite schon tut (`main.c:168-171`). `Short` nur für das Schritt-Umschalten verwenden.

**M3 – `powf` je Sample im Clap-Burst und Render-Thread mit hoher Priorität**

* Stellen: `audio_engine.c:238` (`ms_expf` → `powf`, `ms_math.h:31`) und `audio_engine.c:511`.
* Die Kosten von `powf` auf dem M4F sind unbekannt und bei der neuen newlib-Implementierung möglicherweise hoch (2.4). Bei 6 gleichzeitigen Claps steigt die Last stark an, und der Thread mit Priorität 17 verdrängt App und GUI.
* **Fix:**
  * Burst-Hüllkurve rekursiv berechnen: `env *= kburst`, am Burst-Anfang `env = 1`, `kburst = ms_expf(-1/(0.004*SR))` einmal in `drum_trigger`.
  * Auf dem Gerät mit `DWT->CYCCNT` messen.
  * Priorität auf `FuriThreadPriorityNormal` setzen oder den Thread nach jedem Block kurz abgeben lassen.

**M4 – GND-Netz hängt vollständig an einer Zone ohne gespeicherte Füllung**

* Stelle: `music_shield_v2_3.kicad_pcb:999`. Die Zone steht auf `(fill yes …)`, enthält aber kein `filled_polygon` (`rv_pcb_result.json: zone_has_stored_fill=false`).
* Ohne Zone zerfällt GND in 21 Einzel-Pads; es gibt keine einzige GND-Bahn.
* Gerber direkt aus der Datei, ohne vorheriges Füllen (z. B. Skript- oder CLI-Export ohne Zonen-Check oder ein Fertiger, der die .kicad_pcb importiert), ergeben eine Platine **ganz ohne Masse**.
* **Fix:**
  * In KiCad „Alle Zonen füllen“ (Taste B), KiCad-DRC laufen lassen und gefüllt speichern.
  * Im Gerber-Viewer prüfen, dass B.Cu mit Fläche vorhanden ist.
  * Optional F.Cu-GND-Stichbahnen zu U1.4 und J2.2 ergänzen.

**M5 – B3F-4050: Bohrungen für die Positionierzapfen fehlen vermutlich**

* Stelle: Footprint `SW_Omron_B3F-40xx_12x12` (`.kicad_pcb:102-130`). Er hat nur 4 Pads Ø 1,2.
* Omron gibt für die 12×12-Typen mit vorstehendem Stößel (B3F-4050/4055) „Two, 1.8 dia. (for positioning boss)“ an ([Omron-Datenblatt S. 6, manualslib](https://www.manualslib.com/manual/497136/Omron-B3f.html?page=6)). Die Zuordnung zum Modell ist dort nur aus der Textreihenfolge abgeleitet.
* Der Händler-Datensatz nennt „Mounting Hole Size: 1.2, 1.8 mm“ ([elcodis](https://cn.elcodis.com/parts/3785383/B3F-4050_dt235999_p8.html)). Auch die Projektrecherche hat das als offen markiert (`bauteile/BAUTEILE_RECHERCHE.md:201`).
* Ohne diese Bohrungen sitzt der Taster nicht plan auf.
* **Fix:** Muster vermessen und 2 NPTH Ø 1,8 an den Datenblatt-Positionen ergänzen. Danach Abstand zu PB3/PB2/PC3-Bahnen und Pull-up-Pads neu prüfen.

### Gering

**G1 – Poti-Endwert bei Toleranz-Untergrenze**

* Stelle: `shield.c:14` (`POT_FULL_MV 2300`).
* Mit RK09L −20 % (2,17–2,23 V) endet der Wert bei 120–123, nie bei 127. Die Hysterese-Ausnahme `v == 127` (`shield.c:76`) greift dann nicht.
* **Fix:** Pro Poti das Maximum mitlernen (Auto-Kalibrierung) oder `POT_FULL_MV` auf 2100 setzen.

**G2 – Umschalter auf der SOUND-Seite reagieren auf `Repeat`**

* Stellen: `main.c:120-122` (`is_step` enthält `Repeat`) mit `main.c:249-255`.
* Gehaltenes OK, ← oder → schaltet „Potis“ bzw. „Ausgabe“ alle 150 ms um. `apply_output` erwirbt und gibt dabei jedes Mal den Lautsprecher bzw. TIM1 frei.
* **Fix:** Für `ItemPots`, `ItemOutput`, `ItemPower` und `ItemWave` nur `InputTypeShort` zulassen.

**G3 – 5 V lässt sich in der App nicht abschalten**

* Stellen: `main.c:256-259`, `shield.c:101-106`.
* Der Eintrag „5V Pin 1 an/aus“ kann nur einschalten.
* **Fix:** Umschalten und `furi_hal_power_disable_otg()` aufrufen, wenn `otg_by_app` gesetzt ist.

**G4 – TIM16 ohne CCR-Preload**

* Stelle: `audio_engine.c:549-559`.
* `LL_TIM_OC_Init` (`furi_hal_speaker.c:111-115`) setzt OC1PE nicht. Die ISR schreibt CCR1 mitten in die laufende Periode; bei einer Latenz von etwa 80–100 Takten ist CNT schon größer als ein kleiner neuer Wert. Das ergibt Einzelperioden-Glitches.
* **Fix:** Nach `furi_hal_speaker_start` `LL_TIM_OC_EnablePreload(TIM16, LL_TIM_CHANNEL_CH1)` aufrufen.

**G5 – Kein Insomnia im Shield-Modus**

* Stelle: `audio_engine.c:535-541`.
* Der Speaker-Weg setzt Insomnia (`furi_hal_speaker.c:37`), der TIM1-Weg nicht. STOP2 würde PWM und Takt anhalten (`furi_hal_power.c:166-194`). Heute verhindert das nur der 1-Tick-Polling-Takt.
* **Fix:** `furi_hal_power_insomnia_enter()` bzw. `_exit()` symmetrisch in Start und Stopp. Optional `furi_hal_pwm_is_running()` vor dem Start abfragen, um den furi_check-Absturz zu vermeiden.

**G6 – Spiegelfrequenzen**

* Die Abtastung bei 15,625 kHz mit RC-Tiefpass 1. Ordnung bei 7,9 kHz dämpft Spiegel um 8–12 kHz nur um etwa 10–18 dB. HiHat und Rechteck klingen dadurch metallisch.
* **Fix:** In der ISR linear auf 31,25 kHz interpolieren (RCR = 7) oder auf der Platine einen 2. RC-Pol vorsehen (z. B. 2,2 kΩ / 10 nF vor Pin 3).

**G7 – Masseführung im Audio-Teil**

* Lautsprecher-Rückstrom (J2.2 → U1.4) und Eingangs-GND (R7.2, C2.2) teilen sich die einzige B.Cu-Fläche. Diese wird im Audio-Bereich von den B.Cu-Bahnen +5V (17,1/42,8 → 6,3/53,9) und SPK_P (y = 42,7) zerschnitten (`pruef_01_gesamt.png`).
* Bei 125 mW unkritisch, Brummen und Pfeifen aber nicht ausgeschlossen.
* **Fix:** SPK_P und +5V auf F.Cu verlegen oder eine F.Cu-GND-Bahn J2.2 → C4.2/U1.4 ziehen.

**G8 – Thermal-Anbindung nur mit 2 Stegen**

* J1A.8, J1B.11, J1B.18, U1.2 und C5.2 erreichen in meiner Näherung nur 2 Stege, das ist das KiCad-Minimum.
* **Fix:** Nach dem Füllen den KiCad-DRC „thermal relief incomplete“ prüfen, ggf. Abstände lokal vergrößern.

**G9 – Hochpass am Lautsprecher**

* C6 = 220 µF ergibt an 8 Ω eine Grenze von 90 Hz. TI verwendet 250 µF.
* Nur Hinweis: Mit einem kleinen Lautsprecher ohne Wirkung.

---

## 4. Was ausdrücklich in Ordnung ist

* Netzliste, Bahnbreiten und Abstände.
* Polaritäten (Elkos, LEDs, DIP-Kerbe/Pin 1 als Rechteck-Pad).
* R9-Begrenzung und LM386-Pegel (Faktor 5,6 Reserve zu ±0,4 V).
* TIM1-Konfiguration (ARR 255, PSC 0, RCR 15 → 15.625 Hz bei 64 MHz).
* CH1N-Ausgabe, ISR-Belegung und Aufräumreihenfolge der Timer.
* SPSC-Ringpuffer, Stack-Größen, ADC-Kanäle und Skala, GPIO und OTG.
* API-Exporte.

## 5. Quellen

* TI LM386 Datenblatt SNAS545D: https://www.ti.com/lit/gpn/lm386 (§3, §5 Tabelle 5-1, §6.1, §6.5, §9.2)
* STM32WB RM0434 §27.3 (TIM1, Wiederholzähler): https://docs.dirba.io/rm0434-stm32wb55-35/27-advanced-control-timer-tim1/
* Omron B3F, 12×12-Modelle: https://www.manualslib.com/manual/497136/Omron-B3f.html?page=6 und https://cn.elcodis.com/parts/3785383/B3F-4050_dt235999_p8.html
* Alps RK09L1140A2U Toleranz ±20 %: https://th.rs-online.com/web/p/potentiometers/1728073
* Flipper-Firmware, Commit `9981d9d4` (lokal), Submodule libusb_stm32 `6ca2857`, stm32wb_copro `133182d` (GitHub)
* Offizielle Vergleichs-Apps (flipperzero-good-faps `55328b4`): `signal_generator/scenes/signal_gen_scene_pwm.c:38` (pwm_start aus einer FAP), `flip_tdi/helpers/ftdi_bitbang.c:269-288` (bus_enable und set_isr aus einer FAP)
