# Music Studio – Firmware-Review, Klang-Emulation und Emulationsoptionen

Stand: 04.11.2026. Geprüft wurden `flipper_music_app/` (unverändert) und das Hardware-Datenmodell `music_shield_v2_2/generate_layout.py` (Rev 2.2).
Quellen stehen am Ende als [Qn]. Annahmen sind als **ANNAHME** gekennzeichnet.

---

## 1. Zusammenfassung

1. Der Code lässt sich in dieser Form nicht kompilieren: In `main.c` werden Typen und Funktionen benutzt, die nur in anderen `.c`-Dateien stehen. Dazu kommen drei ADC-Aufrufe, die es in der aktuellen Firmware nicht gibt, und sechs Aufrufe von `view_commit_model` mit 3 statt 2 Argumenten. Ein gcc-Syntaxcheck gegen die verifizierten API-Signaturen meldet 16 Fehler.
2. Der Code erzeugt **keinen** Ton an PC0. Alle Klänge gehen über `furi_hal_speaker_*` an den internen Coin-Buzzer an PB8 (TIM16 CH1). PC0 hat laut Pinout ohnehin keinen Timer-PWM-Ausgang. Auch die REC-LED an PB14 wird nie angesteuert.
3. `furi_hal_speaker_start()` erzeugt ein Rechteck mit höchstens 50 % Tastgrad, die Lautstärke wird kubisch in den Tastgrad umgerechnet. Die Einstellungen Sinus/Säge/Dreieck werden ignoriert, „Filter“ und „Resonanz“ sind nur Lautstärkefaktoren. Jeder `start()`-Aufruf setzt außerdem den Timerzähler zurück. Deshalb ist die Kick ein einzelner 5,5-ms-Rechteckpuls (ein Klick), die Snare eine 2,5-kHz-Pulsfolge, und Attack und Decay des Synths „zirpen“ mit der Schrittrate statt mit der Notenfrequenz.
4. Die Hardware Rev 2.2 hat zwei echte Pinfehler. PB3 (Release-Poti) hat keinen ADC-Kanal, und PC0 (Audio) kann keine Hardware-PWM. Empfohlen wird **PA6 = TIM16_CH1** für Audio (gleicher Timer wie der interne Lautsprecher, von Flizzer Tracker genau so genutzt). Das Resonance-Poti zieht dann nach PC0 (ADC-Kanal 1), das Release-Poti nach PC3 (ADC-Kanal 4) und der PLAY-Taster nach PB3.
5. Laut Emulation übersteuert das 3,3-V-Rechteck den PAM8403 (24 dB Verstärkung, also rechnerisch 52 V statt ±5 V) um rund 20 dB. Vor dem Koppelkondensator fehlt ein Spannungsteiler bzw. Lautstärkeregler. Einen Emulator, der Speaker/TIM16 und GPIO-ADC einer FAP realistisch nachbildet, gibt es nicht. Realistisch sind ein Mock-HAL auf dem PC (Startpunkt liegt bei) und SPICE/Falstad für den Analogpfad.

---

## 2. Pin-Nutzung: Soll (Hardware Rev 2.2) und Ist (Code)

ADC-Kanäle laut `gpio_pins[]` in `furi_hal_resources.c` [Q5], Timer laut Firmware-PWM-HAL [Q6] bzw. Pinout-Tabelle [Q7].

| Header-Pin | MCU-Pin | Soll (Hardware) | Ist (Code) | ADC-Kanal | Timer/PWM | Bewertung |
|---|---|---|---|---|---|---|
| 1 | 5V | Versorgung PAM8403 | nicht angesprochen | – | – | Im Akkubetrieb ist 5 V standardmäßig **aus** und muss unter „GPIO → 5V on GPIO“ eingeschaltet werden [Q8]. Die App tut das nicht. |
| 2 | PA7 | Poti FILTER | `GpioModeAnalog` nur nach Aktivierung im GPIO-Menü (gpio_handler.c:32-34), Lesen über nicht existierende ADC-API (:90-91) | **12** | TIM1_CH1N (`FuriHalPwmOutputIdTim1PA7`) [Q6][Q9] | Pin passt, Code kompiliert nicht |
| 3 | PA6 | Poti RESONANCE | wie PA7 (:35-37, :118) | **11** | TIM16_CH1 (Flizzer Tracker gibt dort Audio aus) [Q10] | Pin passt. **Bester Kandidat für Audio** |
| 4 | PA4 | Poti ATTACK | wie PA7 (:38-40, :124) | **9** | LPTIM2 (`FuriHalPwmOutputIdLptim2PA4`) [Q6] | Pin passt |
| 5 | PB3 | Poti RELEASE | `GpioModeAnalog` (:41-43), Lesen (:130) | **keiner** (`FuriHalAdcChannelNone`) | – (SWO) | **Hardwarefehler**: Das Poti ist nie lesbar |
| 6 | PB2 | Taster REC | Input mit Pull-up (:46-48), Flanke toggelt `is_recording` (:173-182) | keiner | TIM2_CH2 [Q7] | Funktioniert elektrisch, `is_recording` wird aber nirgends benutzt (es gibt keine Aufnahmefunktion) |
| 7 | PC3 | Taster PLAY | Input mit Pull-up (:49-51), startet/stoppt den Drum-Timer (:152-170) | 4 | – | funktioniert (nach Aktivierung) |
| 15 | PC1 | Taster SHIFT | Input (:52-54), Wert in `last_btn_shift` (:186) | 2 | – | Wert wird **nie ausgewertet** |
| 16 | PC0 | **Audio-PWM** → C4 470 nF → PAM8403 INL | **nie angesprochen** (kein `gpio_ext_pc0` im Code) | 1 | **keine** Timer-PWM [Q7], nicht in `furi_hal_pwm` [Q6] | **Fehler**: Der externe Lautsprecher bleibt stumm. Der Pin wäre ein guter ADC-Pin |
| 17 | PB14 | LED REC (220 R) | **nie angesprochen**. Der Code nutzt stattdessen die interne RGB-LED (drum_machine.c:153, synthesizer.c:113, gpio_handler.c:163/178) | keiner (`debug=true`, iButton) | TIM1_CH2 [Q7] | LED bleibt dunkel |
| 9 | 3V3 | Potis, Pull-ups, PWR-LED | – | – | – | ok (max. 1,2 A [Q8]) |
| intern | PB8 | – | **einziger Klangausgang**: `furi_hal_speaker_*` → TIM16 CH1, AF14 [Q3][Q5] | – | TIM16_CH1 | Coin-Buzzer 100–2500 Hz, 87 dB [Q11] |

Zusätzlich sind alle GPIO-Funktionen beim Start deaktiviert (main.c:40). Potis und Taster wirken erst, wenn man sie im Menü „GPIO Einstellungen“ einschaltet. Dieses Menü zeigt seine Häkchen allerdings nie an (siehe C6).

---

## 3. Fehlerliste nach Schwere

Die Kompilierfehler wurden mit `gcc -fsyntax-only -Wall -Wextra` gegen Mock-Header bestätigt, die nur die verifizierten Signaturen enthalten (`mock_sdk_compile_check/`). Die Ausgabe des Checks ist unten zitiert.

### A. Build-Blocker (die FAP entsteht nicht)

| # | Datei:Zeile | Fehler | Beleg |
|---|---|---|---|
| A1 | main.c:44, 55/57/59/61, 129, 137 | `drum_beat_timer_callback`, `music_studio_submenu_callback`, `music_studio_back_event_callback` und `gpio_thread_func` werden als Funktionszeiger benutzt, sind an dieser Stelle aber nicht deklariert (Definitionen in drum_machine.c:161, main.c:147/157, gpio_handler.c:194; keine Prototypen in music_studio.h) | gcc: `'drum_beat_timer_callback' undeclared` usw. |
| A2 | main.c:71, 77, 91, 96, 109, 114 und 99 | `DrumViewModel`, `SynthViewModel`, `GpioViewModel` und `SynthParamOctave` sind nur in den jeweiligen `.c`-Dateien definiert (drum_machine.c:191, synthesizer.c:204/219, gpio_handler.c:233) | gcc: `'DrumViewModel' undeclared` |
| A3 | drum_machine.c:169, 332; synthesizer.c:404; gpio_handler.c:209, 210, 348 | `view_commit_model(view, NULL, false)` hat 3 Argumente. Die echte Signatur lautet `void view_commit_model(View* view, bool update)` | [Q12]. gcc: `too many arguments` |
| A4 | gpio_handler.c:90 | `furi_hal_adc_get_channel()` existiert nicht | furi_hal_adc.h [Q4] |
| A5 | gpio_handler.c:91 | `FuriHalAdcHandle1` existiert nicht. `furi_hal_adc_read()` erwartet `FuriHalAdcHandle*` aus `furi_hal_adc_acquire()` | [Q4] |
| A6 | gpio_handler.c:136 | `furi_hal_adc_deinit()` existiert nicht. Richtig wäre `furi_hal_adc_release(handle)` | [Q4] |
| A7 | gpio_handler.c:106 | `furi_hal_adc_init()` gibt es zwar, sie ist aber die System-Initialisierung. Apps nutzen `acquire` → `configure` → `read` → `release` [Q4]. Ob das Symbol für FAPs exportiert ist, wurde **nicht geprüft** | [Q4] |
| A8 | application.fam:12 | `fap_icon="music_studio_icon.png"`: Die Datei fehlt im Projekt, obwohl sie in README.md:197 aufgeführt ist. Verlangt wird ein 1-Bit-PNG mit 10×10 px [Q13]. Dass fbt dann abbricht, ist sehr wahrscheinlich, aber nicht dokumentiert | Dateiliste |
| A9 | main.c:194 | `gpio_teardown()` wird implizit deklariert (Fehler ab GCC 14 bzw. mit `-Werror`) | gcc-Warnung |
| A10 | main.c:43, drum_machine.c:216 | Variablen `period_ms` und `track_colors` werden nicht benutzt. Das ist nur mit `-Werror` ein Fehler; ob fbt `-Werror` setzt, wurde **nicht verifiziert** | gcc-Warnung |

### B. Kritisch zur Laufzeit / Hardware

| # | Datei:Zeile | Fehler |
|---|---|---|
| B1 | gpio_handler.c:200-212, main.c:189-190 | Der GPIO-Thread läuft in `while(true)` und prüft nie ein Thread-Flag. `furi_thread_join()` wartet daher endlos, und **die App hängt beim Beenden**. |
| B2 | synthesizer.c:386-394 | Ein kurzer Druck auf Back wird im Synth konsumiert („Parameter −“). Der Navigation-Callback wird aber nur bei einem **nicht konsumierten Short-Back** aufgerufen [Q14]. Ein langer Druck auf Back löst keine Navigation aus. **Aus der Synth-Ansicht kommt man nicht mehr heraus.** |
| B3 | Hardware Rev 2.2 / music_studio.h:40 | PB3 hat keinen ADC-Kanal [Q5]. Das Release-Poti kann nie gelesen werden. |
| B4 | gesamter Code / Hardware | PC0 wird nie angesteuert und hat keinen Timer-Ausgang [Q6][Q7]. Der PAM8403 und der externe Lautsprecher bleiben stumm. |
| B5 | Hardware | Ein 3,3-V-Rechteck direkt in den PAM8403 (24 dB, ×15,85 [Q15]) ergibt rechnerisch 52 V statt ±5 V und damit **etwa 20 dB Übersteuerung**. Mit ±5 V Rechteck an 8 Ω entstehen rechnerisch ~3,1 W, die Spezifikation nennt 1,8 W an 8 Ω bei 10 % THD [Q15]. Das Datenblatt warnt ausdrücklich vor zu großen Eingangssignalen [Q15]. Außerdem ist der PAM8403 bei Diodes als **NRND** (Not Recommended for New Design) gelistet [Q16], was für ein kommerzielles Kit relevant ist. |
| B6 | gpio_handler.c:152-168 + synthesizer.c:78 | Der externe PLAY-Taster kann die Drums auch in der Synth-Ansicht starten. Hält der Synth gerade den Speaker (Sustain), wartet jedes `furi_hal_speaker_acquire(50)` im Timer-Callback 50 ms, also bis zu 200 ms pro Step bei 125 ms Step-Länge. Der Timer-Dienst staut sich, und die Drums bleiben stumm. |

### C. Hoch (Funktion deutlich anders als beschrieben)

| # | Datei:Zeile | Fehler |
|---|---|---|
| C1 | synthesizer.c:63-114 | `wave_type` wird nie gelesen. SINE, SQR, SAW und TRI klingen **identisch** (Rechteck). |
| C2 | synthesizer.c:72-76, 97 | „Filter“ multipliziert nur die Lautstärke, „Resonanz“ hebt die Sustain-Lautstärke um bis zu 50 % an. Ein Filter ist das nicht. |
| C3 | synthesizer.c:83, 92, 137; drum_machine.c:86, 99 | Jeder `furi_hal_speaker_start()` ruft `LL_TIM_Init()` auf [Q3], und das erzeugt ein Update-Event [Q17], das den Zähler neu startet [Q18]. Ist ein Schritt kürzer als eine Tonperiode, hört man die Schrittrate statt der Tonhöhe. Bei Default-Werten: Attack 750 µs → ~1333 Hz, Decay 1,5 ms → ~667 Hz, Release 3,2 ms → ~312 Hz. Die Kick (11 × 500 µs) erreicht nie das erste Umschalten und ist ein **einziger 5,5-ms-Gleichspannungspuls**. Die Snare (20 × 400 µs) ist eine **2,5-kHz-Pulsfolge**. *Einschränkung: Das LL-Verhalten wurde am Quelltext des STM32WL-LL-Treibers und an der UG-Bit-Beschreibung (STM32U5-SVD) belegt, nicht direkt am STM32WB-Treiber. ANNAHME: identisches Verhalten.* |
| C4 | furi_hal_speaker (Firmware) ↔ alle Lautstärken | Der Tastgrad ist volume³ · 50 %. Velocity 100 ergibt 24 %, HiHat (×0,4) theoretisch 1,6 %. Wegen der Ganzzahl-Abrundung kommt dort compare = 0 heraus, das auf 1 gesetzt wird, also 6,25 % bei 8 kHz. Die Synth-Sustain (0,452) liegt bei 4,6 %, das Release-Ende bei compare = 1 (wenige µs Puls, praktisch unhörbar). Lautstärke und ADSR lassen sich so nur sehr grob abbilden [Q3]. |
| C5 | synthesizer.c:326-327, 353-371, 374-383 | Für **alle** Tasten werden auch `InputTypeRelease`-Events akzeptiert. Links/Rechts/Hoch/Runter springen deshalb pro Druck **zwei** Schritte. Bei OK kommt `Short` **nach** `Release` [Q19]: Release stoppt die alte Note, Short startet die neue, und die neue Note **klingt endlos weiter**, bis OK erneut gedrückt wird. Die Release-Phase läuft dabei schon mit der Frequenz der *neuen* Note (stop_note liest die aktuelle `synth->note`, Zeile 126). |
| C6 | main.c:75-119; drum_machine.c:198-263, 282-296; synthesizer.c:350; gpio_handler.c:313 | Die View-Modelle werden nur einmal beim Start kopiert. Die Input-Handler ändern `app->drum` / `app->synth` / `app->gpio` bzw. `static`-Variablen, nie das Modell. **Die Anzeige ändert sich nicht**: Cursor, gesetzte Steps, Playhead, gewählter Parameter, Werte und GPIO-Häkchen bleiben stehen. |
| C7 | drum_machine.c:292-296, 307, 168 | `current_step` ist gleichzeitig Edit-Cursor und Abspielposition. Läuft das Pattern, springt der Cursor mit. |
| C8 | drum_machine.c:161-171, 140-143; synthesizer.c:334→376, 80-110, 132-139 | Blockierende Busy-Waits (`furi_delay_us`, laut Doku blockierend über den DWT-Zähler [Q20]) laufen, während der `state_mutex` gehalten wird. Im Timer-Callback dauert das bis ~28,4 ms pro Step (alle 4 Sounds), Swing kommt mit bis zu 20 ms (Swing = 100) hinzu. Im GUI-Thread blockieren Attack (bis 190,5 ms) + Decay (bis 127 ms) + LFO-Periode (bis 1,67 s) bzw. Release (bis 152,4 ms). Solange friert die GUI ein, und GPIO-Thread und Timer-Dienst warten auf den Mutex. |
| C9 | synthesizer.c:101-110 | Der LFO läuft genau **eine** Periode und bleibt dann auf `freq − lfo_amp` stehen. Die Note ist danach dauerhaft verstimmt. Bei `lfo_amp > freq` gibt es einen uint16-Unterlauf (Zeile 108), z. B. 131 − 254, und daraus wird ein unhörbarer Ton von ~42 kHz, weil ARR auf 2 begrenzt wird. |
| C10 | synthesizer.c:153-183 | `synth_arp_step()` wird nirgends aufgerufen, der Arpeggiator ist also tot. Bei ArpUpDown gibt es einen uint8-Unterlauf (168-169) mit Indexüberlauf in `note_freqs` (175). Außerdem enthält die Funktion einen Busy-Wait von 80 ms (179). |
| C11 | drum_machine.c:61 | Die Firmware definiert `CLAMP(x, upper, lower)` [Q21]. `CLAMP(bpm, MIN_BPM, MAX_BPM)` liefert deshalb **immer 60**. Zurzeit ohne Wirkung, weil sich BPM nirgends einstellen lassen. |

### D. Mittel

| # | Datei:Zeile | Fehler |
|---|---|---|
| D1 | main.c:48 | `view_dispatcher_enable_queue()` ist `FURI_DEPRECATED` („remove all calls“) [Q14]. |
| D2 | gpio_handler.c:106/136 | Die ADC wird alle 20 ms neu initialisiert bzw. deinitialisiert (nach der Korrektur: acquire/release pro Zyklus ist ok, configure genügt einmal). |
| D3 | gpio_handler.c:337 | `gpio_setup()` läuft im GUI-Thread ohne Lock, parallel zum GPIO-Thread. Ein abgewählter Pin wird nicht zurückgesetzt. |
| D4 | synthesizer.c:338, 341 | `(uint8_t*)&synth->wave_type` / `arp_mode`: Enum (int) wird als uint8 beschrieben. Das funktioniert nur zufällig (Little Endian). |
| D5 | drum_machine.c:177 / gpio_handler.c:184 | Es gibt keine Aufnahmefunktion für REC und keine Funktion für SHIFT. |
| D6 | synthesizer.c:377-380 | Ein langer OK-Druck erhöht den Parameter nur um 1, Repeat wird nicht ausgewertet. Bei 0-127 ist das kaum bedienbar. |
| D7 | gpio_handler.c:113 ff. | Die Integer-Glättung `x*3/4 + v/4` erreicht maximal 124 statt 127. |

### E. Niedrig / Kosmetik

- drum_machine.c:207/209: Die Glyphen `\x0E`, `\x10`, `\x11` sind im Font vermutlich nicht vorhanden (nicht geprüft).
- drum_machine.c:262, gpio_handler.c:300: Die Fußzeilen sind für 128 px in FontSecondary vermutlich zu lang (nicht gemessen).
- synthesizer.c:288/308: Das Parameterraster reicht bis y = 60 und überlappt Fußlinie und Text (60/63).
- application.fam:17: `fap_weburl` ist ein Platzhalter. Das Feld `drum_thread` (music_studio.h:153) wird nie benutzt.

---

## 4. Empfehlung: Pin für externes Audio-PWM

**Empfehlung: PA6 (Header-Pin 3) mit TIM16_CH1.**

- Belege: Flizzer Tracker gibt seinen externen Ausgang an PA6 aus und erzeugt dort mit TIM16 eine 10-bit-PWM bei 60 kHz. TIM1 triggert DMA mit 44,1 kHz [Q10]. Der interne Lautsprecher hängt am **selben Timer** TIM16 CH1 (PB8, `GpioAltFn14TIM16`) [Q3][Q5].
- Vorteil: Der bestehende `furi_hal_speaker_*`-Code kann unverändert bleiben. Das Rechteck erscheint zusätzlich an PA6, sobald PA6 auf die TIM16-Alternativfunktion geschaltet ist. Der Pin eignet sich später auch für einen echten PWM-DAC (Wavetable, Filter), wie Flizzer zeigt.
- Offener Punkt: Die AF-Nummer für PA6/TIM16 ließ sich hier nicht direkt im STM32WB55-Datenblatt (Table 18) belegen. Vor der Umsetzung im Datenblatt oder im Flizzer-Quellcode nachsehen.

**Alternative: PA7 mit TIM1_CH1N über die offizielle API** `furi_hal_pwm_start(FuriHalPwmOutputIdTim1PA7, freq, duty)` bzw. `furi_hal_pwm_set_params()` [Q6][Q22]. Vorteil: ARR- und CCR-Preload sind dort aktiv [Q6], Frequenzwechsel erfolgen also ohne Phasen-Reset. Nachteil: Frequenz und Duty sind ganzzahlig (Duty in %), und es bleibt ein reines Rechteck. Ob `furi_hal_pwm_*` für FAPs exportiert ist, wurde nicht geprüft.

**Nötige Hardware-Umbelegung (Vorschlag):**

| Funktion | bisher | neu | Begründung |
|---|---|---|---|
| Audio-PWM | PC0 | **PA6** | TIM16_CH1 |
| Poti RESONANCE | PA6 | **PC0** | ADC-Kanal 1 |
| Poti RELEASE | PB3 | **PC3** | ADC-Kanal 4 (PB3 hat keinen ADC) |
| Taster PLAY | PC3 | **PB3** | reiner Digitaleingang genügt |

Zusätzlich vor C4 einen Teiler bzw. Trimmer einbauen, damit der PAM8403 nicht übersteuert. Beispiel (nicht simuliert): 22 kΩ in Reihe, 1 kΩ nach GND, ergibt ×0,043 → ~0,14 V → ×15,85 ≈ 2,3 V Spitze. Für einen späteren PWM-DAC mit 60 kHz zusätzlich ~10 nF parallel zum 1 kΩ (fc ≈ 1/(2π·(22k‖1k)·10 nF) ≈ 17 kHz).

**Was am Code zu ändern wäre (nur beschrieben, nicht umgesetzt):**

1. Header: Prototypen für alle Callbacks/Threads und `gpio_teardown` ergänzen, die View-Model-Typen und das `SynthParam`-Enum in `music_studio.h` verschieben, `GPIO_AUDIO_OUT = &gpio_ext_pa6` definieren und die Poti/Taster-Pins neu belegen.
2. Audio-Ausgabe: Nach jedem erfolgreichen `furi_hal_speaker_acquire()` PA6 mit `furi_hal_gpio_init_ex(…, GpioModeAltFunctionPushPull, GpioPullNo, GpioSpeedLow, <TIM16-AF für PA6>)` initialisieren. Optional PB8 auf Analog setzen, um den internen Buzzer stummzuschalten (Menüoption „intern/extern“ wie bei Flizzer). Vor `furi_hal_speaker_release()` PA6 wieder auf `GpioModeAnalog` setzen.
3. 5-V-Versorgung für den PAM8403 per Firmware einschalten bzw. den Nutzer darauf hinweisen (im Akkubetrieb standardmäßig aus [Q8]). Die passende HAL-Funktion wurde nicht verifiziert.
4. Klangerzeugung: kein `start()` mehr in engen Schleifen. Frequenzwechsel erst an Periodengrenzen, oder besser ein PWM-DAC (TIM16 mit ~60 kHz Träger, Samples per DMA/ISR, Software-Oszillatoren für Sinus/Säge/Dreieck, echter Filter und ADSR in Software).
5. Sound und Timing aus GUI- und Timer-Callbacks in einen eigenen Audio-Thread verlegen. Kein Busy-Wait unter Mutex.
6. ADC: `handle = furi_hal_adc_acquire(); furi_hal_adc_configure(handle); furi_hal_adc_read(handle, FuriHalAdcChannelX); furi_hal_adc_release(handle);` mit Kanal 12/1/9/4 für PA7/PC0/PA4/PC3 [Q4][Q5].
7. LED REC an PB14 als Ausgang treiben (`GpioModeOutputPushPull`). PB14 ist der iButton-/1-Wire-Pin (`debug=true`) [Q5].
8. Input-Handler: Event-Typen pro Taste filtern (nur Short/Repeat). Back-Short im Synth nicht konsumieren (oder Navigation anders lösen). Note-Off auf Release, Note-On auf Press.
9. View-Modelle über `with_view_model(view, Model* m, {...}, true)` aktualisieren. `view_commit_model(view, true)` mit 2 Argumenten.
10. GPIO-Thread: in der Schleife `furi_thread_flags_get()`/`wait` auf das Stop-Flag prüfen. `CLAMP`-Reihenfolge korrigieren. Icon-PNG 10×10 1-bit beilegen.

---

## 5. Klang-Emulation: Methode

Skript: `emulate_music_studio.py`, Laufzeit ~4 s, numpy/scipy/matplotlib.

- **Code-Portierung 1:1**: `drum_play_sound`, `drum_machine_play_step` (Default-Pattern = Demo-Pattern), `synth_play_note`, `synth_stop_note` mit denselben Frequenzen, Lautstärken, `furi_delay_us`-Zeiten und Ganzzahl-Arithmetik.
- **Modell `furi_hal_speaker`** nach Firmware-Quelltext [Q3]: Zähltakt 64 MHz/500 = 128 kHz, `ARR = int(128000/f − 1)` (2…65535), `CCR = int(clamp(vol)³ · ARR / 2)` (min. 1), PWM1-Modus, Zähler-Reset bei jedem `start()` (siehe C3), Pin-Simulation mit 1,4112 MHz, danach Anti-Alias-Dezimierung auf 44,1 kHz.
- **Input-Reihenfolge Synth**: Press → Release (`stop_note`) → Short (`play_note`) [Q19]. Die Note klingt bis zum nächsten OK, am Ende Back → `stop_note`.
- **Kette a) „wie der Code es tut“**: Pin PB8 → Coin-Buzzer. **ANNAHME**: Hochpass 2. Ordnung 800 Hz, +8 dB Resonanz bei 2 kHz (Q 1,5) und Tiefpass 2. Ordnung 4 kHz. Grundlage ist die Spezifikation „Coin, 100–2500 Hz, 87 dB“ [Q11].
- **Kette b) „extern“**: gleiches TIM16-Signal (0/3,3 V) an einem geeigneten Pin → 470 nF in Ri → PAM8403 → Lautsprecher.
  - Ri = **20 kΩ (ANNAHME)**. Das Datenblatt nennt keinen festen Wert, sondern nur Grenzen (min. 15–18 kΩ, max. 85 kΩ); das Referenzdesign des User Guide verwendet 20 kΩ [Q15][Q23]. Das ergibt fc = 1/(2π·Ri·Ci) ≈ 16,9 Hz [Q23].
  - Verstärkung 24 dB (×15,85) [Q15].
  - Hartes Clipping bei ±5 V Differenzspannung (BTL, filterlos, VDD = 5 V [Q15]).
  - 40-mm-8-Ω-Lautsprecher, **ANNAHME**: Hochpass 2. Ordnung 150 Hz und Tiefpass 2. Ordnung 8 kHz.
  - Die Schaltfrequenz des PAM8403 (250–450 kHz [Q24]) liegt weit über dem Hörbereich und wird nicht modelliert.
- Normierung: je Kette gemeinsam (−1 dBFS auf das lauteste Signal der Kette). Pegel sind **innerhalb** einer Kette vergleichbar, zwischen a) und b) nicht absolut.
- Nicht modelliert: Laufzeit der HAL-Aufrufe (μs-Bereich), Speaker-Ruhezustand nach `stop()` (als 0 V angenommen), Raumakustik.

**Gemessene Timer-Werte** (aus `emulation_info.json`): 1976 Hz → ARR 63 → **2000 Hz** (+21 Cent zu hoch), 523 Hz → 524,6 Hz, 1047 Hz → 1049,2 Hz, 1200 Hz → 1207,5 Hz, 262 Hz → 262,3 Hz. Theoretischer Tastgrad: Velocity 100 → 24,4 %, Snare 8,4 %, Clap 5,3 %, HiHat 1,6 % (real 6,25 % wegen Mindest-compare 1), Synth-Spitze 11,9 %, Sustain 4,6 %.

---

## 6. Wie es klingt (in Worten)

Die Pegelangaben stammen aus den WAVs (max. RMS in 20-ms-Fenstern, dBFS, je Kette normiert).

### a) Wie der Code es jetzt tut (interner Coin-Buzzer)

- **Kick** (−22,8 dBFS): ein trockener, kurzer **„Tick“**. Das Glissando 150→50 Hz existiert nur auf dem Papier. Am Pin liegt ein einziger 5,5-ms-Puls (siehe `pin_signal_drums.png`), und der Buzzer überträgt davon nur die Flanken. Kein Bass.
- **Snare** (−11,3 dBFS): das lauteste Element. Ein hohes, hartes **„Bzzt“** von 8 ms mit 2,5 kHz, genau an der Resonanz bzw. Obergrenze des Buzzers. Klingt tonal, nicht nach Rauschen.
- **HiHat** (−40,5 dBFS): ein kaum hörbares, sehr feines **„tsk“** bei 8 kHz, etwa 29 dB leiser als die Snare. Der Buzzer überträgt 8 kHz kaum, und der Tastgrad beträgt nur 6,25 %.
- **Clap** (−25,1 dBFS): drei winzige Klicks im Abstand von 2,3 ms. Wirkt wie **ein** etwas raues Knacksen. Der 1,2-kHz-Ton ist kaum zu erkennen (nur ~1,8 Perioden je Burst bei 4,7 % Tastgrad).
- **Demo-Pattern 120 BPM**: klingt wie ein **Metronom oder Uhrwerk**. Klick-Bzzt-Klick, alles im Bereich 2–3 kHz (Spektral-Schwerpunkt 2,46 kHz), keine Tiefe. Die HiHats auf den Zwischenzählzeiten gehen fast unter.
- **Synth-Note C4**: zuerst ~45 ms **Zirpen** (Attack mit ~1,3 kHz, Decay mit ~667 Hz Schrittrate), dann ein **dünner, näselnder Pulston** mit der richtigen Tonhöhe (4,6 % Tastgrad, sehr obertonreich). Die Note hält bis zum nächsten Tastendruck. Die Release-Phase ist praktisch nicht hörbar, weil compare auf 1 fällt, und deshalb entsteht zwischen den Noten eine ~50-ms-Lücke (sichtbar im Spektrogramm). Wellenform-Einstellungen ändern nichts.
- **Melodie C D E F G A G E C**: jede Note beginnt mit demselben hohen „Zirp“-Vorschlag und klingt dann quäkig-nasal, ähnlich einem alten Piepser-Klingelton.

### b) Über die externe Hardware (gleiches PWM-Signal → 470 nF → PAM8403 → 40-mm-Lautsprecher)

- **Generell**: alles **deutlich lauter, härter und heller**. Jeder Puls wird auf ±5 V geclippt (rund 20 dB zu viel Eingangspegel). Der Tastgrad wirkt nur noch über die Pulsbreite, Lautstärke und ADSR sind kaum noch zu hören. Geclippt wird während 0,1–12 % der *gesamten* Laufzeit inklusive Pausen (Pattern 4,9 %, Melodie 12,4 %), während der Töne also fast durchgehend.
- **Kick** (−17,4 dBFS, Schwerpunkt 546 Hz): ein dumpfes **„Tock/Plopp“**. Nach dem +5-V-Puls (5,5 ms) folgt durch die Entladung des Koppel-Cs ein ~14 ms langer −5-V-Ausschlag. So entsteht ein tieffrequenter Impuls mit hörbar mehr Körper als bei a), aber keine tonale Bassdrum.
- **Snare** (−12,7 dBFS): lauteres, kratziges 2,5-kHz-„Bzzt“ mit Obertönen bis ~10 kHz.
- **HiHat** (−32,7 dBFS): jetzt gut hörbar, ein scharfes, metallisches „tsk“, weil der Lautsprecher 8 kHz überträgt.
- **Clap** (−28,2 dBFS): drei harte Klicks, „knackig-metallisch“.
- **Demo-Pattern**: ein knackiger, aggressiver Chiptune-Beat mit klar hörbarer HiHat-Ebene. Unten fehlt weiterhin jede echte Kick.
- **Synth/Melodie**: stark verzerrte, schnarrende Rechteck-Pulse mit vielen Obertönen. Das Zirpen am Notenanfang ist sehr präsent, und die Tonhöhen sind klar. Wegen des Clippings wirkt der Klang „angezerrt“.

**Fazit Klang:** Mit dem heutigen Code klingen weder der Buzzer noch der externe Verstärker wie eine Drum-Machine oder ein Synthesizer mit Sinus/Säge/Filter. Für die beworbenen Funktionen sind ein PWM-DAC (z. B. TIM16-PWM mit 60 kHz, Samples per DMA wie bei Flizzer [Q10]), ein Teiler vor dem PAM8403 und eine Klangsynthese in Software nötig.

---

## 7. Erzeugte Dateien (`/mnt/user-data/outputs/sound_emulation/`)

Alle WAVs sind Mono, 44,1 kHz, 16 bit. Suffix `_a_code_buzzer` = Kette a), Suffix `_b_extern_pam8403` = Kette b).

| Datei (a / b) | Inhalt |
|---|---|
| `drum_kick_a_code_buzzer.wav` / `drum_kick_b_extern_pam8403.wav` | Kick, Velocity 100, 0,4 s |
| `drum_snare_a_code_buzzer.wav` / `drum_snare_b_extern_pam8403.wav` | Snare |
| `drum_hihat_a_code_buzzer.wav` / `drum_hihat_b_extern_pam8403.wav` | HiHat |
| `drum_clap_a_code_buzzer.wav` / `drum_clap_b_extern_pam8403.wav` | Clap |
| `synth_note_C4_a_code_buzzer.wav` / `synth_note_C4_b_extern_pam8403.wav` | eine Note C4 mit Default-Parametern, 0,6 s gehalten, dann Release |
| `synth_melodie_a_code_buzzer.wav` / `synth_melodie_b_extern_pam8403.wav` | C D E F G A G E C, OK-Drücke im Abstand von 300 ms |
| `demo_pattern_120bpm_a_code_buzzer.wav` / `demo_pattern_120bpm_b_extern_pam8403.wav` | 2 Takte, 16 Steps, 120 BPM; Kick 1/5/9/13, Snare 5/13, HiHat jeder 2. Step (identisch mit dem Default-Pattern des Codes) |

Weitere Dateien:

- `spektrogramm_demo_pattern_a_code_buzzer.png` und `spektrogramm_demo_pattern_b_extern_pam8403.png`
- `spektrogramm_synth_melodie_a_code_buzzer.png` und `spektrogramm_synth_melodie_b_extern_pam8403.png`
- `pin_signal_drums.png`: Pin-Spannung der vier Drum-Sounds, zeigt den Zähler-Reset-Effekt
- `emulation_info.json`: Timer-Aufrufe, ARR/CCR-Tabellen, Clipping-Anteile
- `emulate_music_studio.py`: das Emulationsskript
- `mock_sdk_compile_check/`: Mock-Header mit den verifizierten API-Signaturen und `check.sh` (gcc-Syntaxcheck der App-Quellen). Aufruf: `bash check.sh`

---

## 8. Emulationsmöglichkeiten

### 8.1 Flipper-Emulatoren (Stand der Recherche)

| Projekt | Ansatz | Status | Eignung für diese App |
|---|---|---|---|
| **Flippulator** [Q25] | kein Emulator: kompiliert FAP-Quellcode für den PC mit SDL2 und eigenem `flipper_hal` | **archiviert seit 18.08.2024**, MIT | GUI/Canvas, Timer, Threads und Mutex vorhanden. Input nur Press/Release, Speaker/GPIO nicht erwähnt. Als Basis für einen Mock brauchbar |
| **fap-sim** [Q26] | baut die App gegen eine Host-Implementierung der Firmware-API, Screens als Bilder, skriptgesteuerte Tasten | 1 Commit, 0 Stars, GPL-3.0 | gut für UI-Logik-Tests. Speaker/GPIO/ADC nicht erwähnt |
| **Flipper-Zero-Emulator (d4rks1d33)** [Q27] | Renode emuliert STM32WB55, echte unveränderte Firmware, SDL-Fenster | 14 Commits, 20 Stars | FAP-Ausführung nicht belegt, Funk nur gestubbt. Speaker/TIM16 nicht dokumentiert |
| **flipper-emu (tITAZ314)** [Q28] | Renode, bootet Firmware 1.4.3 bis zum Home-Screen | 1 Commit, 0 Stars, nur Windows verifiziert, SD-Emulation noch offen | aktuell keine FAPs |
| **dryflash-FZ** [Q29] | Rust/WebAssembly-Befehlssatz-Modell des STM32WB55 im Browser, bootet echte Releases, **FAPs von virtueller SD** | Pre-Alpha, GPL-3.0 | Smoke-Test (Abstürze, Hänger, UI). „Exakte Timings“ werden ausdrücklich nicht modelliert, Speaker/GPIO nicht belegt |

- Ein QEMU-Port für Flipper Zero wurde bei der Suche nicht gefunden. Ein offizieller Emulator von Flipper Devices ist ebenfalls nicht bekannt; das GitHub-Issue #22 „Emulator for app developers“ konnte nicht geladen werden.
- **Realistisch** sind damit Renode bzw. dryflash für „bootet und stürzt nicht ab“. Für die **Klang- und GPIO-Wahrheit** taugt keiner der Emulatoren.

### 8.2 Empfohlen: App-Logik auf dem PC testen (Mock-HAL + SDL)

1. Die Logik (Sequencer, Step-Timing, ADSR, Parameter-Mapping, Input-Zustandsmaschine) in HAL-freie Module trennen und mit Unit-Tests auf dem PC prüfen (gcc, z. B. mit Unity oder Criterion).
2. Mock-HAL: Die Header in `mock_sdk_compile_check/inc/` sind ein Startpunkt (bereits mit den echten Signaturen). Für die Implementierung kommen hinzu:
   - `furi_hal_speaker_*` mit dem **TIM16-Modell aus `emulate_music_studio.py`** (ARR/CCR/Zähler-Reset), über SDL2-Audio ausgegeben. So hört man auf dem PC genau, was der Buzzer bzw. PA6 liefert.
   - `furi_hal_adc_read()` liefert Werte von Slidern bzw. Tastatur.
   - `furi_hal_gpio_read()` für Taster.
   - Canvas → SDL-Fenster 128×64 (z. B. Code aus Flippulator [Q25] übernehmen, MIT).
3. Auf dem Gerät anschließend mit Flippers Logging plus Oszilloskop/Logic-Analyzer an PA6/PB8 prüfen.

### 8.3 Schaltungssimulation des Audiopfads

- **LTspice** (Analog Devices, kostenlos) [Q30], **ngspice** (Open Source, in KiCad integriert) und **Falstad CircuitJS** (Browser, GPL-2, Quellcode auf GitHub pfalstad/sharpie7) [Q31].
- ngspice mit WAV-Ein-/Ausgabe: experimentell, mit einer Spezialversion von ngspice-43, vorgesehen für ngspice-44 [Q32].
- **PAM8403-Modell**: Ein Herstellermodell von Diodes wurde nicht gefunden; das Bauteil ist NRND [Q16]. Praktikabel ist ein **Verhaltensmodell**: Ci mit Ri = 20 kΩ als Hochpass, gesteuerte Quelle ×15,85 (24 dB) mit Begrenzung auf ±VDD, Last 8 Ω mit Induktivität. Der Class-D-Schaltvorgang (250–450 kHz [Q24]) muss für Audio-Fragen nicht modelliert werden.

  Skizze, **ungetestet** (ngspice/LTspice-Syntax kann abweichen):
  ```
  Vpwm in 0 PULSE(0 3.3 0 10n 10n 0.95m 3.81m)   ; Bsp. 262 Hz, 25 % Duty
  Ci  in inp 470n
  Ri  inp 0 20k
  Bamp out 0 V = 5*tanh(15.85*V(inp)/5)          ; 24 dB + weiche Begrenzung auf ±5 V
  Rspk out spk 8
  Lspk spk 0 0.3m
  .tran 1u 50m
  ```
- **LM386** (Alternative): Laut TI gibt es **kein offizielles PSpice-Modell** („legacy part“), nur Drittmodelle aus Foren (Electro-Tech-Online, sci.electronics) [Q33]. Für ein kommerzielles Kit ist der LM386 wegen seiner 5-V-Single-Ended-Ausgangsleistung zudem eine andere Klasse; das wurde hier nicht vertieft.

---

## 9. Quellen

| Nr | Quelle |
|---|---|
| Q1 | Projektcode `/mnt/user-data/outputs/flipper_music_app/` (Zeilenangaben oben) |
| Q2 | Hardware-Datenmodell `/mnt/user-data/outputs/music_shield_v2_2/generate_layout.py` (Zeilen 21-31, 58-113), `bom.csv` |
| Q3 | furi_hal_speaker.c (TIM16, CH1, Prescaler 500, Autoreload-Formel, compare = vol³·ARR/2, Minimum 1, `LL_TIM_Init`, `GpioAltFn14TIM16`): https://code.popov.link/mirrors/unleashed-firmware/src/commit/bc309cebe610c68704d9ca3eab66c6e258da6738/targets/f7/furi_hal/furi_hal_speaker.c (Mirror; Fork der offiziellen Firmware, `FURI_HAL_SPEAKER_NEW_VOLUME` dort auskommentiert). Header-Signaturen aus dem offiziellen Mirror: https://code.popov.link/mirrors/flipperzero-firmware/src/branch/dev/targets/furi_hal_include/furi_hal_speaker.h |
| Q4 | furi_hal_adc.h (offizielle Doxygen): https://developer.flipper.net/flipperzero/doxygen/furi__hal__adc_8h.html |
| Q5 | `gpio_pins[]` mit ADC-Kanälen, `gpio_speaker = PB8` (Target f18 im unleashed-Mirror; ADC-Kanäle sind eine Eigenschaft des STM32WB55 und für f7 identisch – **ANNAHME**, f7-Datei nicht direkt abrufbar): https://code.popov.link/mirrors/unleashed-firmware/src/commit/4b9b1769f77ab4ac2da65ab8289c8daaae8219ec/targets/f18/furi_hal/furi_hal_resources.c . Struct `GpioPinRecord` f7: https://developer.flipper.net/flipperzero/doxygen/f7_2furi__hal_2furi__hal__resources_8h_source.html |
| Q6 | furi_hal_pwm.c (offizieller Mirror, f7): https://code.popov.link/mirrors/flipperzero-firmware/src/commit/bc309cebe610c68704d9ca3eab66c6e258da6738/targets/f7/furi_hal/furi_hal_pwm.c |
| Q7 | Pinout/Alternativfunktionen: https://www.spyr.ch/twiki/bin/view/MecrispCube/BoardSupportPackageFlipper?rev=15 |
| Q8 | GPIO-Doku (20 mA/Pin, 3V3/5V je 1,2 A, 5 V im Akkubetrieb standardmäßig aus): https://docs.flipper.net/zero/gpio-and-modules |
| Q9 | PA7 = TIM1 CH1N: https://github.com/jamisonderek/flipper-zero-tutorials/wiki/GPIO-Signals/c2359866fd73201c62ba3f2670b0c479e19ada9f |
| Q10 | Flizzer Tracker (PA6, TIM16 60 kHz 10-bit PWM, TIM1-DMA, 44,1 kHz): https://github.com/LTVA1/flizzer_tracker/wiki und https://github.com/LTVA1/flizzer_tracker |
| Q11 | Tech-Specs Buzzer „Coin, 87 dB, 100-2500 Hz“, MCU 64 MHz: https://docs.flipper.net/zero/development/hardware/tech-specs ; Wikipedia: https://en.wikipedia.org/wiki/Flipper_Zero |
| Q12 | view.h (`view_commit_model(View*, bool)`, `with_view_model`): https://code.popov.link/mirrors/flipperzero-firmware/src/branch/dev/applications/services/gui/view.h |
| Q13 | AppManifests.md (fap_icon 10×10 1-bit, sources, fap_category): https://github.com/ceceayo/flipperzero-firmware/blob/dev/documentation/AppManifests.md (Fork der offiziellen Doku) |
| Q14 | view_dispatcher.h (enable_queue deprecated, Navigation nur bei nicht konsumiertem Short-Back): https://code.popov.link/mirrors/flipperzero-firmware/src/branch/dev/applications/services/gui/view_dispatcher.h |
| Q15 | PAM8403-Datenblatt (24 dB, Ri min., 2,5-5,5 V, 1,8 W/8 Ω @10 %, filterlos, Warnung vor zu großem Eingang): https://www.digikey.at/htmldatasheets/production/1282044/0/0/1/pam8403dr-h.html |
| Q16 | Diodes-Produktseite (NRND, Gain 24): https://www.diodes.com/products/analog/audio/part/PAM8403 |
| Q17 | LL_TIM_Init erzeugt Update-Event (STM32WL-LL-Treiber, gleiche LL-Familie): https://pigweed.googlesource.com/third_party/github/STMicroelectronics/stm32wlxx_hal_driver/+/abf07be83a498000f9131f6220adde8266356dd0/Src/stm32wlxx_ll_tim.c |
| Q18 | UG-Bit „Re-initializes the timer counter“: https://docs.rs/stm32u5/latest/src/stm32u5/stm32u5a5/tim16/egr.rs.html |
| Q19 | input.h (Short wird nach Release emittiert): https://developer.flipper.net/flipperzero/doxygen/input_8h_source.html |
| Q20 | furi_delay_us „Implemented using Cortex DWT counter. Blocking“: https://docs.rs/flipperzero-sys/latest/flipperzero_sys/fn.furi_delay_us.html |
| Q21 | `CLAMP(x, upper, lower)`: https://developer.flipper.net/flipperzero/doxygen/core__defines_8h_source.html |
| Q22 | furi_hal_pwm.h (Signaturen, Enum): https://code.popov.link/mirrors/unleashed-firmware/src/commit/bc309cebe610c68704d9ca3eab66c6e258da6738/targets/f7/furi_hal/furi_hal_pwm.h |
| Q23 | PAM8403 User Guide (fc = 1/(2π·Ri·Ci), 20 kΩ / 0,47 µF im Referenzdesign): https://pericom.com/assets/Evaluation-Boards/PAM8403-User-Guide.pdf |
| Q24 | PAM8403-Datenblatt (fOSC 250/350/450 kHz, max. 24 dB, R 15k…85k): https://www.kyohritsu.com/eclib/OTHER/DATASHEET/pam8403.pdf |
| Q25 | Flippulator: https://github.com/Milk-Cool/flippulator |
| Q26 | fap-sim: https://github.com/tbelbek/fap-sim |
| Q27 | Flipper-Zero-Emulator (Renode): https://github.com/d4rks1d33/Flipper-Zero-Emulator |
| Q28 | flipper-emu (Renode): https://github.com/tITAZ314/flipper-emu |
| Q29 | dryflash-FZ: https://github.com/vincenzo-esposit0/dryflash-FZ |
| Q30 | LTspice: https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html |
| Q31 | Falstad Circuit Simulator: https://www.falstad.com/circuit/about.html |
| Q32 | KiCad/ngspice mit WAV: https://forum.kicad.info/t/experimental-setup-for-kicad-ngspice-supporting-wav-audio-files/52875 |
| Q33 | TI E2E zu LM386-Modell: https://e2e.ti.com/support/audio-group/audio/f/audio-forum/1100586/lm386-the-lm386-does-not-seem-to-be-included-in-the-ti-pspice-libraries-why-where |

**Nicht verifiziert**, im Text jeweils gekennzeichnet:

- AF-Nummer für PA6/TIM16
- ob fbt `-Werror` setzt
- Verhalten bei fehlendem `fap_icon`
- FAP-Export von `furi_hal_adc_init` und `furi_hal_pwm_*`
- Namen der Notification-Sequenzen. `sequence_display_backlight_on` ist im Rust-Binding gelistet (https://docs.rs/flipper0/latest/flipper0/ffi/static.sequence_display_backlight_on.html), die `sequence_blink_*_10` wurden nicht geprüft.
- f7-spezifische Datei `furi_hal_resources.c` (nur über f18 und den Header belegt)
