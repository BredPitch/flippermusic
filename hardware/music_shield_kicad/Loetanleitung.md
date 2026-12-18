# Music Studio Shield – Lötanleitung

**Flipper Zero Expansion Board · REV 1.2 · 56 × 35 mm**

---

## Lieferumfang des Löt-Kits

| Ref | Bauteil | Wert | Menge | Typ |
|-----|---------|------|-------|-----|
| J1  | 90°-Winkelstecker | 1×18, 2.54mm RA | 1 | THT |
| U1  | PAM8403 Verstärker | SOP-16, 3W | 1 | SMD |
| RV1–RV4 | Potentiometer | 10kΩ B-Kurve | 4 | THT |
| SW2 | Taster Record | 6×6mm, h=4.3mm | 1 | THT |
| SW3 | Taster Shift | 6×6mm, h=4.3mm | 1 | THT |
| J2  | Klinkenbuchse | 3.5mm Stereo PJ-307 | 1 | THT |
| C1,C3,C4 | Keramik-Kondensator | 100nF 0805 | 3 | SMD |
| C2  | Elko | 10µF 16V | 1 | THT |
| C5  | Elko | 10µF 16V (Kopplung) | 1 | THT |
| R1,R2 | Widerstand | 10kΩ 0805 | 2 | SMD |
| R3,R4 | Widerstand | 220Ω 0805 | 2 | SMD |
| LED1 | LED 3mm | Grün (PWR) | 1 | THT |
| LED2 | LED 3mm | Rot (REC) | 1 | THT |
| PCB | Platine | 56×35mm, 2L, grün | 1 | – |

---

## Werkzeuge

- Lötkolben (empfohlen: 350°C Arbeitstemperatur)
- Lötzinn 0.5–0.8mm (Sn60Pb40 oder bleifreies Sn99 SnCu)
- Entlötlitze oder Entlötsaugpumpe
- Flussmittel-Pen (hilfreich für SMD)
- Pinzette (für SMD)
- Seitenschneider
- Multimeter für Durchgangsmessung

---

## Lötreihenfolge (Wichtig!)

```
1. SMD zuerst  →  2. ICs  →  3. Passive THT  →  4. Stecker J1 zuletzt
```

**Warum diese Reihenfolge?** SMD-Bauteile liegen flach auf der Platine –
wenn du THT-Bauteile zuerst einlötest, kommst du mit dem Lötkolben nicht
mehr gut an die SMD-Pads.

---

## Schritt 1 – SMD Widerstände (R1–R4)

**Bauteile:** 4× Widerstand 0805

**So gehst du vor:**
1. Etwas Lötzinn auf ein Pad geben (nur eines der beiden)
2. Bauteil mit Pinzette halten, Pad wieder aufschmelzen, Bauteil aufschieben
3. Zweites Pad löten
4. Überprüfen: Bauteil plan und zentriert?

```
Platine (Aufsicht):

  ┌──┐     ┌──┐
  │R3│     │R4│   ← 220Ω LED-Vorwiderstände
  └──┘     └──┘
  
  ┌──┐     ┌──┐
  │R1│     │R2│   ← 10kΩ Pull-Ups (Taster)
  └──┘     └──┘
```

**Wert prüfen:** Mit Multimeter im Widerstandsmodus: R1/R2 → 10kΩ, R3/R4 → 220Ω

---

## Schritt 2 – SMD Kondensatoren (C1, C3, C4)

**Bauteile:** 3× 100nF Keramik 0805 (unpolar, beliebige Richtung!)

Gleiche Technik wie bei den Widerständen. Keramik-Kondensatoren haben
**keine Polarität** – können in beide Richtungen eingebaut werden.

---

## Schritt 3 – SMD IC (U1 PAM8403)

⚠️ **Vorsicht: Schwierigster Schritt!**

**SOP-16 Gehäuse, Pin-Pitch 1.27mm**

**So gehst du vor:**
1. Pin-1-Markierung beachten! (Punkt auf dem IC = Pin 1, Dreieck auf Platine)
2. Flussmittel auf alle Pads auftragen
3. IC vorsichtig positionieren (alle Pins müssen auf den Pads sitzen)
4. Gegenüberliegende Eck-Pins erst fixieren (Pin 1 und Pin 9)
5. Alle Pins der linken Seite löten, dann rechte Seite
6. Mit Lupe oder Handy-Kamera auf Lötbrücken prüfen

```
        U1 PAM8403 (Aufsicht)
        
    IN  ─┤1  ⬝  16├─ VCC
   GND  ─┤2     15├─ VCC  
   GND  ─┤3     14├─ GND
   VCC  ─┤4     13├─ (NC)
  +3V3  ─┤5     12├─ OUT_R-
   GND  ─┤6     11├─ OUT_R+
   (NC) ─┤7     10├─ OUT_L-
   (NC) ─┤8      9├─ OUT_L+
```

**Lötbrücken reparieren:** Entlötlitze auf die Brücke, Lötkolben drauf –
das Zinn zieht in die Litze.

---

## Schritt 4 – Elkos (C2, C5)

⚠️ **Polarität beachten!** Langer Pin = (+) = Plusseite

```
      +  │
      ── ┤   ← langer Pin = (+)
      ── ┤   ← kurzer Pin = (−) → GND
```

Die (+)-Markierung auf der Platine zeigt einen weißen Halbkreis.
**C2:** (+) zu +5V  
**C5:** (+) zu AUDIO_OUT (Richtung Verstärkerausgang)

---

## Schritt 5 – LEDs (LED1, LED2)

⚠️ **Polarität beachten!**
- **Langer Pin = Anode (+)**
- **Kurzer Pin = Kathode (−)**
- Auf der Platine: quadratisches Pad = Kathode (−)

```
LED1 (grün)  →  PWR-Anzeige (leuchtet wenn Flipper läuft)
LED2 (rot)   →  REC-Anzeige (leuchtet bei Record aktiv)
```

**Höhe:** LEDs bündig mit Platine einlöten (nicht zu weit rausstehen),
sonst könnten sie am Flipper-Gehäuse anstoßen.

---

## Schritt 6 – Taster (SW2, SW3)

6×6mm Taster haben 4 Beine, die durch Federspannung einschnappen.
Einfach einstecken und verlöten.

```
SW2 (rot)    →  Record  (PB2, Pin 15 am GPIO)
SW3 (gelb)   →  Shift   (PC1, Pin 11 am GPIO)
```

---

## Schritt 7 – Klinkenbuchse J2

PJ-307 hat 4 Lötpins + 2 mechanische Haltestifte.
**Alle 6 Punkte löten** (auch die mechanischen – sie tragen zum Halt bei).

```
J2 Pinout PJ-307:
  Pin 1: L+  →  AUDIO_OUT_L (linker Kanal / mono)
  Pin 2: R+  →  AUDIO_OUT_R (rechter Kanal)
  Pin 3: GND →  Abschirmung / Masse
  Pin 4: GND →  Masse
```

---

## Schritt 8 – Potentiometer (RV1–RV4)

Potentiometer haben 3 Anschlüsse + 2 mechanische Befestigungspins.

```
        3V3
         │
    1 ───┤
    2 ───┼─── → GPIO (ADC-Signal)
    3 ───┤
         │
        GND

  RV1: PA7 → Filter Cutoff
  RV2: PA6 → Resonance
  RV3: PA4 → Attack
  RV4: PB3 → Release
```

Von links nach rechts auf der Platine einlöten (Silkscreen beschriftet).

---

## Schritt 9 – GPIO-Winkelstecker J1 (ZULETZT!)

⚠️ **Wichtigster Schritt – sorgfältig arbeiten!**

**Bauteil:** 1×18 90°-Winkelstecker (Right Angle), 2.54mm Pitch

```
Seitenansicht Einbau:

  ┌────────────────────────────────────────┐  ← Platine
  │                 PCB                    │
  └──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┘
     │  │  │  │  │  │  │  │  │  │  │  │
     ▼  ▼  ▼  ▼  ▼  ▼  ▼  ▼  ▼  ▼  ▼  ▼
  ┌──────────────────────────────────────────┐
  │           FLIPPER ZERO GPIO              │
```

**Schritte:**
1. Stecker von oben in die Pad-Reihe an der Unterkante stecken
2. **Ausrichten:** Stecker muss 90° zur Platine stehen, parallel zur Platinenkante
3. 2 Eck-Pins zuerst löten und Ausrichtung prüfen (noch korrekt?)
4. Alle 18 Pins verlöten
5. **Probe-Stecken:** Auf den Flipper stecken und prüfen ob alle Pins einrasten

**Pin-1-Markierung beachten!** Das quadratische Pad auf der Platine = Pin 1 = 5V

---

## Qualitätskontrolle vor dem ersten Einstecken

### Durchgangsmessungen (Multimeter im Piep-Modus):

```
✓ GND-Verbindungen:  J1 Pin2 ↔ J1 Pin3 ↔ J1 Pin8 ↔ J1 Pin12 ↔ J1 Pin16 ↔ J1 Pin18
✓ 5V-Verbindung:     J1 Pin1 ↔ U1 VCC-Pins
✓ 3V3-Verbindung:    J1 Pin4 ↔ RV1/RV2/RV3/RV4 Pin1
✓ ADC-Leitungen:     J1 Pin5(PA7) ↔ RV1 Wiper  (keine Verbindung zu GND!)
                     J1 Pin6(PA6) ↔ RV2 Wiper
                     J1 Pin7(PA4) ↔ RV3 Wiper
                     J1 Pin17(PB3) ↔ RV4 Wiper
✓ Taster:            J1 Pin15(PB2) ↔ SW2 Pin1/2
                     J1 Pin11(PC1) ↔ SW3 Pin1/2
✓ Audio:             J1 Pin10(PC0) ↔ C5(+) ↔ U1 IN
```

### Kurzschluss-Check (WICHTIG vor Inbetriebnahme!):
```
✗ J1 Pin1(5V) ↔ J1 Pin2(GND)  →  KEIN Piep (kein Kurzschluss!)
✗ J1 Pin4(3V3) ↔ GND          →  KEIN Piep
✗ U1 VCC ↔ U1 GND             →  KEIN Piep
```

---

## Inbetriebnahme

1. Flipper Zero **ausschalten**
2. Music Studio Shield vorsichtig aufstecken (Pins gerade halten)
3. Gleichmäßig andrücken bis alle 18 Pins eingerastet sind
4. Flipper einschalten
5. **LED1 (grün)** muss leuchten → Versorgung OK
6. Music Studio App öffnen → GPIO aktivieren
7. Potis drehen → Synth-Parameter ändern sich
8. Kopfhörer/Lautsprecher an J2 anschließen

---

## Fehlerbehebung

| Problem | Mögliche Ursache | Lösung |
|---------|-----------------|--------|
| LED1 leuchtet nicht | Verpolt / Kurzschluss | Polarität prüfen, Multimeter |
| Poti reagiert nicht | ADC-Verbindung offen | Durchgang J1 Pin5–7/17 → Wiper |
| Kein Sound | C5 verpolt / U1 Lötbrücke | C5 Polarität, U1 unter Lupe prüfen |
| Taster funktioniert nicht | Pull-Up offen | R1/R2 Durchgang prüfen |
| Flipper startet nicht | Kurzschluss 5V/GND | Sofort abstecken! Messen! |

---

## Tipps für gute Lötstellen

✅ **Gute Lötstelle:** Glänzend, konisch kegelförmig, Pad vollständig benetzt  
❌ **Kalte Lötstelle:** Matt, klumpig, eventuell gerissen → nochmal aufschmelzen  
❌ **Lötbrücke:** Ungewollte Verbindung zwischen zwei Pads → Entlötlitze!

**Temperatur:** 350°C für bleihaltiges Lot, 380°C für bleifreies Lot  
**Haltezeit:** Max. 3 Sekunden pro Pad – zu lang schadet dem Bauteil

---

*Viel Erfolg beim Löten! 🎵*
