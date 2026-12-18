# Verifikation vor der Bestellung – Rev 2.5 / App 2.1 (25.11.2026)

## 1. Firmware-Build mit dem offiziellen Werkzeug

- Werkzeug: `ufbt` (aktuelle Version von PyPI, installiert per `uv tool run --from ufbt`). SDK aus dem Release-Kanal: Firmware **1.5.1**, Target f7, **API 88.2**. Toolchain: offizielle ARM-GCC von Flipper.
- Ergebnis: `audio_engine.c`, `chaos.c`, `main.c` und `shield.c` kompilieren und linken **ohne Fehler und ohne Warnungen**.
- `APPCHK` ist bestanden. Damit existiert jedes Firmware-Symbol, das die App verwendet, in Firmware 1.5.1.
- Die fertige App liegt unter `firmware/build/music_studio_v2_1_fw1.5.1.fap`, 31 KB. Sie läuft nur auf Firmware 1.5.1 bzw. auf Firmware mit kompatibler API 88.x.
- **Nicht geprüft:** Verhalten auf dem Gerät, also Pufferunterläufe, CPU-Last, ADC-Rauschen, IR- und Funkempfang, die USART-Übernahme für den CHAOS-Taster und 5 V per OTG.

## 2. SPICE-Simulation des Audio-Pfads

- Simulator: **ngspice 46** (die von KiCad 10.0.8 mitgelieferte Bibliothek). Skript: `simulation/audio_sim.py`.
- Bauteile 1:1 aus `generate_layout.py`:
  - Eingang: C1 1 µF, R6 47 kΩ, R7 2,2 kΩ, C2 10 nF
  - Ausgang: C6 220 µF, Zobel R8 10 Ω + C7 47 nF
  - Lautsprecher: 8 Ω (rein ohmsch)
- Eingangssignal: das echte Signal der App. TIM1-PWM mit 250 kHz, 0/3,3 V, 8 Bit. Alle 16 Perioden (15,625 kHz) kommt ein neuer Wert `(uint8_t)(128 + s·127)` (wie `audio_engine.c`).
- LM386N-1 als Verhaltensmodell nach TI-Datenblattwerten:
  - Eingangswiderstand 50 kΩ, Verstärkung 20
  - Ruhepunkt VS/2, Bandbreite 300 kHz
  - Aussteuergrenze je 0,7 V von den Schienen. **[R]** abgeleitet aus 325 mW an 8 Ω bei 6 V und 10 % THD; für 5 V nennt das Datenblatt keinen Wert.

| Prüfung | Ergebnis | Bewertung |
|---|---|---|
| Pegel am LM386-Eingang (Pin 3), Vollaussteuerung | Sinus 1 kHz: ±70 mV; Rechteck 100 Hz: −76 … +72 mV | OK: Grenze laut Datenblatt ±400 mV, Reserve etwa Faktor 5 |
| LM386-Ausgang (Pin 5) | 1,04 … 3,87 V | Im Modell keine Begrenzung; 0,3 V Abstand zur angenommenen Grenze |
| Leistung am Lautsprecher | 113 mW (Sinus 1 kHz), 147 mW (Rechteck), 2,7 Vss | OK |
| Frequenzgang PA7 → Lautsprecher | −3 dB bei 87 Hz und 7,94 kHz; Gesamtverstärkung −1,6 dB | entspricht der Auslegung |
| Spiegelfrequenz der Abtastrate (15,625 kHz − 1 kHz) | −29,7 dB unter dem Nutzsignal | Gering. Der Lautsprecher dämpft zusätzlich (nicht modelliert). Am Muster anhören (Review-Punkt G6). |
| 250-kHz-Träger am Lautsprecher | −39 dB unter dem Nutzsignal, in Ruhe 42 mV Spitze (≈ 0,1 mW) | unhörbar, unkritisch |

**Restrisiko Aussteuerung:** Ob der echte LM386 an 5 V bis 1,04 / 3,87 V aussteuert, steht nicht im Datenblatt. Ist der Spielraum kleiner, wird der Klang bei voller Lautstärke verzerrt. Kaputt geht dabei nichts. Abhilfe ohne neue Platine: R7 von 2,2 kΩ auf 1,5 kΩ (Bestückungsvariante) oder die Lautstärke in der App begrenzen.

**Nicht modelliert:** die echte Lautsprecherimpedanz, Einbrüche der 5-V-Versorgung des Flipper und die interne Schaltung des LM386, etwa seine Stabilität mit dem Zobel-Glied. Die Ausgangsbeschaltung ist die Standardschaltung aus dem TI-Datenblatt.

## 3. Was danach noch offen ist (nur mit Hardware prüfbar)

- App auf einem echten Flipper Zero mit Firmware 1.5.1: Bedienung, Klang, Knacken, CPU-Last, CHAOS-Quellen
- Haptik und Passung: Potis, Taster, Stecker am Flipper, Höhe der Abstandsbolzen
- Theremin: Oszillatorfrequenzen und Kennlinie
