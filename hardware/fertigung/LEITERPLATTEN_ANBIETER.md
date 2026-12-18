# Leiterplatten-Anbieter für Music Studio Shield Rev 2.5 und Theremin-Add-on

Stand der Recherche: **05./06.11.2026**, Kalkulatorpreise JLCPCB und PCBWay vom **12.11.2026** (Abschnitt 0b). Alle Preise sind als netto oder brutto gekennzeichnet. Jede Angabe hat eine Quellennummer [n] (Liste am Ende). Alle Seiten wurden am 05. oder 06.11.2026 per WebFetch oder WebSearch geöffnet.
**„nicht verifiziert“** heißt: Die Angabe ließ sich auf keiner geöffneten Seite belegen. Das betrifft vor allem Online-Kalkulatoren, die JavaScript oder einen Login brauchen und sich deshalb nicht abrufen ließen.

## 0. Anforderungsprofil (zum Abgleich)

| Merkmal | Shield Rev 2.5 | Theremin-Add-on |
|---|---|---|
| Größe | 70 × 56 mm (39,2 cm²) | 70 × 38 mm (26,6 cm²) |
| Lagen / Material | 2 Lagen, FR4 1,6 mm, 35 µm Cu | gleich |
| Kleinste Bahn / Abstand | 0,30 mm / 0,25 mm | gleich |
| Via | 0,8 mm Pad / 0,4 mm Bohrung (Restring 0,2 mm) | gleich |
| Größte Bohrung | ca. 1,3 mm, dazu 2 × 2,2 mm Befestigung | gleich |
| Lötstopp / Druck | beidseitig / oben | gleich |
| Stückzahl | 5 (Prototyp), 50 / 100 (Kleinserie) | gleich |

Die Spezifikation ist **sehr unkritisch**. Alle Anbieter, deren Design-Regeln sich abrufen ließen, schaffen sie mit Reserve (siehe Spalte „Fähigkeiten“).

## 0b. Kalkulatorpreise vom 12.11.2026 (kleinste Menge)

Die Preise stammen aus den Online-Kalkulatoren mit manueller Eingabe der Maße (Upload war aus dem Browserfenster nicht möglich). Einstellungen: 2 Lagen, FR-4, 1,6 mm, 1 oz Cu, Lötstopp grün, Druck weiß, **HASL bleifrei**, Vias abgedeckt. Alle Angaben ohne Gewähr. Den endgültigen Preis zeigt der Anbieter erst nach dem Gerber-Upload bzw. nach seiner Prüfung.

| Anbieter | Kleinste Menge | Shield 70 × 56 mm | Theremin 70 × 38 mm | Fertigung | Versand nach DE | Quelle |
|---|---|---|---|---|---|---|
| **AISLER** (HASL Budget, Formel) | 3 Stk. (nur 3er-Sets) | **19,88 € netto** (≈ 23,66 € brutto) | **17,35 € netto** (≈ 20,65 € brutto) | Budget 10 AT, Blitz 2 AT [8] | kostenlos (Post/Warenpost, ohne Tracking) [10] | Formel [6], kein Kalkulatorwert |
| **JLCPCB** | 5 Stk. | **$5.20** (Sonderangebot $4.00 + bleifreies HASL $1.20) | **$5.20** (gleich, beide unter 102 × 102 mm) | 2 Tage (24 h gegen $7.60 Aufpreis) | Global Standard Direct Line **$6.58** (9–11 WT), EuroPacket **$9.65** (4–7 WT), FedEx $22.40, DHL Express $23.52 | [65], abgelesen 12.11.2026 |
| **PCBWay** | 5 Stk. | **$5.00** | nicht abgelesen | 24 h | nicht abgelesen: Der Kalkulator rechnete mit USA als Ziel (DHL $26.55). Deutschland ließ sich nicht mehr auswählen | [66], abgelesen 12.11.2026 |

Hinweise:
- **AISLER:** Ob jedes Design eine eigene Job Fee kostet, ist **nicht verifiziert**. Die Formel ergibt für beide Platinen zusammen (je 3 Stk.) 37,23 € netto ≈ 44,30 € brutto.
- **JLCPCB:** Der Kalkulatorpreis ist ohne MwSt. Bei Privatkunden kommen 19 % MwSt. über IOSS dazu, außerdem für B2C bis 150 € 3 € Pauschalzoll und 2 € Handling Fee je Positionszeile [63]. Wie viele Positionszeilen zwei Platinen ergeben, ist **nicht verifiziert**. Der Kalkulator zeigt außerdem einen „Web Price“ ($5.20) und einen niedrigeren „Desktop Price“ ($3.20). Der Desktop-Preis gilt nur bei Bestellung über die Desktop-Anwendung (**nicht verifiziert**, welche Bedingungen gelten).
- **PCBWay:** „Final price is subject to our review“, Zoll und MwSt. sind laut Kalkulator nicht enthalten [66]. Voreingestellte Parameter: 6/6 mil, kleinste Bohrung 0,3 mm, TG 150–160, Tenting Vias. Das Design (0,30 mm Bahn, ≥ 0,25 mm Abstand, 0,4 mm Via-Bohrung) liegt darüber.


---

## 1. Anbieter mit (angegebener) Fertigung in Deutschland

| Anbieter | Sitz / Fertigungsort (belegt) | KiCad direkt? | Fähigkeiten vs. Spezifikation | Preis 5 Stk. 70×56 mm | 50/100 Stk. | Standard-Lieferzeit | Versand nach DE | Besonderheiten |
|---|---|---|---|---|---|---|---|---|
| **AISLER** | Firma: AISLER B.V., Lemiers (NL) [4]. Laut mikrocontroller.net gibt es eine AISLER Germany GmbH in Aachen [9]. Fertigung laut AISLER „Gefertigt und geliefert aus Deutschland“ [1] bzw. „Germany / Europe“ [3]. Den Fertigungspartner wählt AISLER je nach Menge automatisch [2]. Ab Bestellmenge X könnte also anderswo gefertigt werden: **nicht verifiziert** | **Ja**: „we support KiCad natively“, außerdem das Plugin „AISLER Push“ [7]. Unter KiCad 7/8 werden eigene Schriften beim .kicad_pcb-Upload nicht verarbeitet [7] | HASL 35 µm: Bahn 200 µm / Abstand 150 µm, PTH ≥ 0,3 mm; ENIG: 125/125 µm, ≥ 0,25 mm [5] → **passt** | Mindestmenge 3, nur in **3er-Sets** [6]. 5 Stück heißt also **6 Stück**. Formel [6]: Job Fee + Fläche × €/cm² × Menge. HASL Budget: 12 € + 39,2 × 0,067 × 6 = **27,76 € netto (≈ 33,03 € brutto)**. HASL Blitz: 22 € + 39,2 × 0,129 × 6 = **52,34 € netto (≈ 62,29 € brutto)**. ENIG Budget: **34,81 € netto**. ⚠ Die Preistabelle stammt vom 27.08.2023, ihr eigenes Rechenbeispiel ist widersprüchlich (0,051 statt 0,067 €/cm²) [6]. Ein aktuellerer Datenpunkt (mikrocontroller.net, 18.08.2026): 3 Stk. 2-lagig 160 × 100 mm für **18,27 € inkl. MwSt.** (9 AT) bzw. 33,21 € (1 AT) [9]. Das liegt deutlich unter der Formel. Ein Nutzerbeitrag auf mikrocontroller.net vom 28.02.2026 passt dagegen zur Formel: AISLER, 100 × 120 mm, 5 Stk. bestellt, 6 berechnet, **71,48 €** [54]. Nach der Formel wären das 60,24 € netto ≈ 71,69 € brutto. Der heutige Preis lässt sich nur per Upload in den Kalkulator klären, der erst nach dem Hochladen einen Preis zeigt [53] (**nicht verifiziert**) | Laut Formel 2023 (HASL Budget, netto): 51 Stk. ≈ 145,95 € (≈ 2,86 €/Stk.), 102 Stk. ≈ 279,89 € (≈ 2,74 €/Stk.). Lineare Preiskurve, kaum Mengenrabatt [6] | 2L HASL Budget: Ziel 10 AT, aktuell 10 AT; **2L HASL Blitz: 2 AT**; 2L ENIG Budget 10 AT, ENIG Blitz 5 AT (Service-Status-Seite, Stand 14.09.2026) [8]. Die AT sind Fertigungstage ohne Versand [2] | Standardversand (Deutsche Post Großbrief oder DHL Warenpost) **immer kostenlos**, ohne Tracking und ohne Versicherung. Express gegen Aufpreis [10]. DE: Post ca. 2 WT, UPS Express 1 WT [10] | Privat- und Geschäftskunden möglich [9]. Netto-Preise, MwSt. kommt für Verbraucher dazu [6]. Oberflächen HASL oder ENIG [3] (ob HASL bleifrei ist, steht auf den geöffneten Seiten nicht: **nicht verifiziert**). FR4 TG140 [3]. Mit „Beautiful Boards+“ (seit 17.11.2025): Lötstopp grün, weiß, schwarz, rot oder blau, Druck schwarz oder weiß, 35/70 µm, „100% Made in Europe“. Lieferzeit Budget 11 AT / Blitz 7 AT [11][8]. **RoHS/REACH** laut Spezifikationstabelle erfüllt [3]. Die Compliance-Seite (21.12.2021) sagt: PCB-Fertigung und Bestückung finden „entirely within Europe“ statt [51]. Eine Erklärung „Made in Germany“ gibt es dort nicht. Den Nutzen legt AISLER automatisch fest. Ein Wunschformat ist per E-Mail möglich, kann aber Aufpreis kosten [52] |
| **LeitOn GmbH** (Berlin) | Laut LeitOn fertigt das Hauptwerk in Deutschland „Prototypen, Kleinserien und mittlere Serien“, Serien kommen aus Asien (Tochter in Zhongshan) [12]. Auf der Über-uns-Seite heißt es, Prototypen und mittlere Serien würden an eine „partner factory in Western Germany“ ausgelagert, die Serienfertigung übernimmt die Tochter in China [13]. Laut Kalkulatorseite wählt LeitOn den Fertiger aus einem Netzwerk in DE, Europa und Asien [14]. **Teils Broker** | Ja, das Format „KiCad“ wird angenommen [14] (ob gemeint ist: .kicad_pcb direkt, ist **nicht verifiziert**) | Konkrete Design-Regeln: **nicht verifiziert** | Beispielpreise 2L FR4, 10 AT, **netto pro Stück**, inkl. Rüstkosten: 1 Stk. 52,98 €, 3 Stk. 29,51 €, **5 Stk. 22,45 €/Stk. (= 112,25 € netto)**, 10 Stk. 15,12 €, 25 Stk. 9,62 € [14]. ⚠ Für welche Platinengröße das gilt, steht nicht dabei: **nicht verifiziert** | Für 50/100 Stück fehlt ein Preis (**nicht verifiziert**). Bei 25 Stück liegt das Beispiel bei 9,62 €/Stk. [14] | Prototypen 2–14 AT, ab 0,4 m² 4–25 AT [15]. Express-Kleinserien 2 AT [12] | UPS Standard DE **8,00 €**, DHL Paket 16,00 € [14] | HAL, ENIG, ENEPIG, chem. Zinn, Hartgold. Mehrere Lötstoppfarben [14]. Ob Privatkunden bestellen dürfen, ist **nicht verifiziert** |
| **Beta LAYOUT / PCB-POOL** (Aarbergen) | „PCBs produced on site in Aarbergen“, Fertigungsort Deutschland [16][17]. Konfiguratoroptionen außerhalb des Pools laufen über „PCB-OVERSEAS“ („Europe and overseas“, ab 10 AT) [16][18] | **Ja**: Für KiCad werden „*.brd/kicad_pcb“ angenommen [55] | Bahn/Abstand 0,15/0,15 mm, Bohrung ≥ 0,3 mm, Restring Pad > 0,2 mm, Via > 0,15 mm [19] → **passt** | **nicht verifiziert**. Preis richtet sich nach Fläche, Filme und Werkzeug sind enthalten [20]. Sofortpreis gibt es nur nach Upload im Konfigurator | **nicht verifiziert**. Kalkulator bis 1000 Stück [20]. Bonus erst ab 5.000 € Jahresumsatz (3 %). 50 % Rabatt auf Werkzeugkosten bei Serien-Nachbestellung [58] | Optionen 8 h, 1 AT, 2 AT, 3 AT und länger. Annahmeschluss z. B. 8:30 Uhr für 2 AT, ohne Versandzeit [57]. Bis 6 AT [20] | **nicht verifiziert**. Laut AGB „freight collect basis“, Verpackung wird berechnet [56] | **Laut AGB nur für Unternehmer** („orders from enterprisers“) [56]. Oberflächen ENIG oder **HAL bleifrei**. Lötstopp im Pool **nur grün** [19]. 1–6 Lagen, Pool-Material FR4 Tg135 [17] |
| **Würth Elektronik – WEdirekt** | Fertigung „in einem unserer Werke in Deutschland“: ca. 90 % in Rot am See, größere Mengen in Niedernhall oder Schopfheim [21][22]. Eine Pressemitteilung von 2020 nennt zusätzlich „qualifizierte Partner in Asien“ [23]. Die Datenprüfung erfolgt in der indischen Niederlassung [22] | **Nein**: Data Reader nimmt Gerber 274X (gezippt) oder ODB++ [22] | Strukturen ≥ 150 / ≥ 100 µm, Via ≥ 0,25 mm (Pad ≥ 0,60 mm) [24] → **passt** | **nicht verifiziert** („All-Inclusive Preise“, nur im Konfigurator) [22] | **nicht verifiziert**. Lieferung ab 1 Stück [22] | Starr **ab 5 AT**, Express ab 3 AT [22] | **nicht verifiziert** | **Nur Geschäftskunden** (nicht an Verbraucher nach § 13 BGB) [21][22]. Preise zzgl. MwSt. [21]. Oberflächen ENIG, **HAL bleifrei**, chem. Zinn. Lötstopp nur grün [24] |
| **Multi-CB** (Multi Circuit Boards Ltd. / Multi Leiterplatten GmbH) | Gruppe „mit Sitz im Vereinigten Königreich“, Logistik- und Supportzentrum in Brunnthal bei München [25][26]. Wo gefertigt wird, steht auf keiner geöffneten Seite: **nicht verifiziert**. Laut mikrocontroller.net (Sekundärquelle): „Versand erfolgt aus Deutschland, Herstellung in GB“ [9] | Import aus KiCad genannt, bevorzugt ODB++ oder Extended Gerber [27] | Bahn/Abstand 100/100 µm, Restring 100 µm [28] → **passt** | Referenz 80 × 100 mm, 1 Stk., 2L: **35,00 € netto (4 AT)** bzw. 14,80 € netto (Sparoption 8 AT) [27]. Für 5 Stk. 70 × 56 mm: **nicht verifiziert** | **nicht verifiziert** | 2L Standard 4 AT, Sparoption 8 AT, Express ab 1 AT [27] | **ab 6,95 €** (DE) [27]. Inland per UPS [29] | **Nur Geschäftskunden** und öffentliche Einrichtungen [27]. Preise zzgl. MwSt. [30]. Lötstopp grün Standard, weitere Farben auf Anfrage [28] |
| **Contag AG** (Berlin) | Päwesiner Weg 30, 13581 Berlin. Unternehmenszweck laut Register: „Herstellung, Handel und Vertrieb von technischen Leiterplatten“ [31]. „Fertigung in Berlin“ steht nur bei mikrocontroller.net [9]. Die eigene Website war nicht abrufbar: **nicht verifiziert** | **nicht verifiziert** | **nicht verifiziert** | „auf Anfrage“ [9] | **nicht verifiziert** | **nicht verifiziert** | **nicht verifiziert** | Kundschaft überwiegend B2B [31] |
| **Fischer Leiterplatten** (Witten) | Laut mikrocontroller.net „Produktion in Deutschland“ (Eintrag von 2014) [9]. Die eigene Website war nicht abrufbar: **nicht verifiziert** | Gerber, Eagle, Protel, Target (Stand 2014) [9] | Abstand ≥ 0,15 mm, Bohrung ≥ 0,3 mm (Stand 2014) [9] | Nur alte Preise (2019): 1 Europlatine mit Bestückungsdruck 58,31 € inkl. MwSt., 10 Tage [9]. Aktuell **nicht verifiziert** | **nicht verifiziert** | ca. 10 Tage (2019) [9] | **nicht verifiziert** | Nur Gewerbetreibende. Mehrere Layouts können auf einer Europakarte zusammengefasst werden [9] |
| **Q-print electronic GmbH (ALBA PCB Group)** | Robert-Bosch-Str. 29, 68542 Heddesheim [32]. Fertigungsort **nicht verifiziert**, mikrocontroller.net markiert die Fertigung in DE als „nein?“ [9] | **nicht verifiziert** | **nicht verifiziert** | **nicht verifiziert** | **nicht verifiziert** | **nicht verifiziert** | **nicht verifiziert** | Vermutlich eher Broker (**nicht verifiziert**) |
| **„Jakob“** | Nicht gefunden. Gefunden wurde nur die **Jenaer Leiterplatten GmbH (JLP)** in Jena: „Platinen für den Muster- und Prototypenbereich, sowie Klein- und Mittelserien“ (Stellenanzeige 2021) [33]. Ob das der gemeinte Anbieter ist: **nicht verifiziert** | – | – | – | – | – | – | – |
| **„Micro-Pcb“** | Kein Anbieter dieses Namens gefunden (**nicht verifiziert**) | – | – | – | – | – | – | – |

---

## 2. Vergleich: EU-Anbieter und China

| Anbieter | Fertigungsort (belegt) | KiCad direkt? | Fähigkeiten | Preis 5 Stk. 70×56 mm | 50/100 Stk. | Lieferzeit | Versand nach DE | Besonderheiten |
|---|---|---|---|---|---|---|---|---|
| **Eurocircuits** | „in-house European manufacturing facilities“ [34]. Zwei Werke in **Ungarn und Deutschland** (Elektor, 10.05.2021) [35]. Eger (HU): Bestückung sowie gemeinsames Team für PCB und Bestückung [36] | Laut KiCad-Forum (Nutzerbeitrag, 28.12.2024) ja: „Eurocircuits accept native KiCad files“ [59]. Auf Herstellerseite **nicht verifiziert** | *PCB proto*: Bahn/Abstand 0,15 mm, PTH ≥ 0,25 mm [37]. *STANDARD pool*: 0,10 mm, PTH ≥ 0,10 mm [34] → **passt** | **nicht verifiziert** (nur über den Online-Kalkulator). Keine Werkzeugkosten, kein Mindestbestellwert [34][37] | **nicht verifiziert**. Standard-Lieferzeit bis 50 dm²: 7 AT, bis 300 dm²: 10 AT [38] | PCB proto: 2–3 AT. STANDARD pool: 5 AT [37][34] | Hängt vom Lieferland ab und erscheint im Visualizer. Konkreter Betrag **nicht verifiziert** [61] | Pool-Oberflächen: bleifrei, ENIG, LF HAL, chem. Silber [34]. Deutsche Lieferungen laufen über die Eurocircuits GmbH (Kettenhausen) mit deutscher MwSt. auf der Rechnung [60]. Ob Privatkunden ausdrücklich zugelassen sind: **nicht verifiziert** |
| **Olimex** (Bulgarien) | Fertigung in Bulgarien („the labor in Bulgaria is inexpensive“) [39] | **nicht verifiziert** | Standardbohrungen 0,7 / 0,9 / 1,0 / 1,1 / 1,3 / 1,5 / 2,1 / 3,3 mm. Andere Größen kosten Aufpreis [39]. ⚠ Die Vias mit 0,4 mm und die Befestigungslöcher mit 2,2 mm sind keine Standardgrößen | Kein Preis pro Fläche, Angebot je Fall [39] | Rabatt nur bei Mehrfachbestellung **desselben** Panels [39] | **nicht verifiziert** | **nicht verifiziert** | Netto-Exportpreise. EU-Kunden ohne USt-ID zahlen 20 % bulgarische MwSt. [39] |
| **JLCPCB** | Fertigungsland auf der geöffneten Seite nicht genannt („in-house factory“) [40]. China: **nicht verifiziert** auf Primärquelle | Gerber (ob .kicad_pcb direkt geht: **nicht verifiziert**) | 2L: Bahn/Abstand 0,10/0,10 mm, Via-Bohrung ≥ 0,15 mm, PTH-Restring min. 0,18 mm (empfohlen 0,25 mm), Bohrung max. 6,3 mm [41] → **passt** | **„From $2.00 / 5 pcs“** [40]. Einzelplatinen bis 102 × 102 mm bekommen einen Sonderpreis [62]. 70 × 56 mm fällt darunter, ein Nutzen aus Shield und Theremin aber nicht mehr [62]. Nutzerangaben (Feb./März 2026): bis 102 × 102 mm 1,69 €, **bleifreies HASL ab 1,10 € Aufpreis**, Versand per Europaket 8,57 € [54]. Kalkulator 12.11.2026: **$5.20** für 5 Stk. 70 × 56 mm bzw. 70 × 38 mm, bleifreies HASL (Abschnitt 0b) [65] | **nicht verifiziert** (sehr wahrscheinlich deutlich günstiger als DE, Einschätzung). Mehrere Designs in einer Datei kosten extra [62] | Fertigung 24 h [40], Versand meist 2–7 Werktage (DHL, FedEx, UPS) [40] | Kosten werden nach Gewicht, Land und Versandart berechnet [42]. Ein Nutzer nennt 8,57 € für Europaket [54] | Oberflächen HASL bleifrei, ENIG, OSP. Sieben Lötstoppfarben [41]. **EUSt/Zoll:** siehe Abschnitt 3 |
| **PCBWay** | „Affordable Prototype PCB Manufacturer in China“ [43] | Gerber (.kicad_pcb direkt: **nicht verifiziert**) | Bahn/Abstand 0,1 mm, Bohrung ≥ 0,15 mm, Restring 0,15 mm, Bohrung max. 6,0 mm [44] → **passt** | **„From $5/10pcs“** (2L, bis 100 × 100 mm) [43]. Kalkulator 12.11.2026: **$5.00** für 5 Stk. 70 × 56 mm, bleifreies HASL (Abschnitt 0b) [66] | **nicht verifiziert** | Fertigung 24 h [43] | **nicht verifiziert** | HASL bleifrei. Grün, Rot, Gelb, Blau ohne Aufpreis [44]. IOSS/DHL DDP seit 2021 [45] |

---

## 3. Zoll und Einfuhrumsatzsteuer bei Bestellung in China (JLCPCB, PCBWay)

- **Zollsatz:** Leiterplatten (Position 8534) haben einen Drittlandszollsatz von **0,000 %**, gültig seit 01.01.2000 [46].
- **Einfuhrumsatzsteuer/MwSt. bis 150 €:** JLCPCB ist seit 09.07.2021 im IOSS registriert. Bei Privatkunden-Bestellungen bis **170 USD** (wegen Wechselkursschwankungen) kassiert JLCPCB die MwSt. schon an der Kasse [47]. Geschäftskunden müssen ihre USt-ID angeben [47]. PCBWay verfährt genauso (IOSS bis 150 €, DHL DDP) [45]. Über 150 € gilt die normale Einfuhrabfertigung [47][45].
- **Neu seit 01.07.2026:** Die 150-€-Zollfreigrenze ist weggefallen. Für E-Commerce-Sendungen unter 150 € gilt „ein pauschaler Zollsatz von **3 Euro je Warenposition**“, zunächst für Waren, die per IOSS (Datensatz H7) angemeldet werden [48]. Laut NextPCB gilt die Regel befristet bis 01.07.2028 [49].
- **So setzt JLCPCB das um** (Mitteilung vom 27.06.2026 und FAQ) [63][64]:
  - Privatsendungen (B2C) bis 150 €: 3,00 € „temporary customs duty“ pro Positionszeile bzw. HS-Code. Platinen allein ergeben also voraussichtlich 3 € (bei nur einem HS-Code, **nicht verifiziert**).
  - Wer **DDP** wählt, zahlt Steuern und Gebühren an der Kasse. Bei IOSS ohne DDP kassiert JLCPCB nur die MwSt., den Pauschalzoll zahlt der Empfänger bei der Einfuhr.
  - Zusätzlich gibt es eine „Union Handling Fee“ von **2 € pro Positionszeile** für B2C-Sendungen, laut Tabelle ab **01.11.2026** (für DDP und Global Standard Direct Line im Voraus kassiert). Dazu kommt eine Auslagepauschale des Paketdienstes [63].
  - **B2B-Sendungen** (Empfänger ist eine Firma) laufen unabhängig vom Wert über die reguläre Zollabfertigung, mit Zollsatz nach HS-Code (bei 8534: 0 % [46]). Global Standard Direct Line gilt immer als B2C [63].
  - Die 3 € fallen also auch bei 0 % Regelzollsatz an, sofern es sich um eine B2C-Sendung bis 150 € handelt. Das ist aus [63] abgeleitet, eine ausdrückliche Aussage zu 0-%-Waren fehlt.
- **Kleinserie (> 150 €):** Hier gilt der reguläre Zollsatz (bei Leiterplatten 0 % [46]) plus EUSt 19 %, dazu meist eine Auslagepauschale des Paketdienstes. Die Höhe der Pauschale ist **nicht verifiziert**. JLCPCB schreibt allgemein: „These fees are your responsibility“ [42b]. Die EUSt können Unternehmer als Vorsteuer abziehen.

---

## 4. Empfehlung

### Prototyp (je 5 Stück Shield und Theremin, schnell, aus Deutschland): **AISLER**
- **Fertigung in Deutschland/Europa** laut Anbieter [1][3]. Einziger Anbieter, der **.kicad_pcb direkt** annimmt, außerdem das KiCad-Plugin AISLER Push [7]. Gerber-Export und CAM-Fehlerquellen fallen damit weg.
- **Schnell:** 2L HASL Blitz in **2 Arbeitstagen** Fertigung [8], dazu 1–2 WT Versand innerhalb DE [10]. Budget dauert 10 AT [8].
- **Günstig, ohne Nebenkosten:** Standardversand kostenlos [10]. Bestellbar für Privat- und Geschäftskunden [9]. Bestellt wird in 3er-Sets, für „5 Stück“ also **6 Stück je Platine** [6]. Grobe Kosten nach der Formel von 2023 (netto): Shield 27,76 € (Budget) bzw. 52,34 € (Blitz), Theremin 22,69 € (Budget) [6]. Laut einem Datenpunkt vom August 2026 sind die aktuellen Preise eher niedriger [9]. Den echten Preis zeigt der Kalkulator nach dem Upload.
- **Design-Regeln** (HASL: 0,2/0,15 mm, PTH ≥ 0,3 mm) liegen mit Reserve unter der Spezifikation [5].
- Einschränkung: AISLER verspricht nachweislich nur „Made in Europe“ [51][11], „aus Deutschland“ steht nur im Marketingtext [1]. Für eine harte „Made in Germany“-Aussage muss man nachfragen.
- **Alternative**, wenn ein Gewerbe vorhanden ist und schnell geliefert werden muss: **Beta LAYOUT PCB-POOL**. Es fertigt in Aarbergen [16], nimmt ebenfalls **.kicad_pcb direkt** an [55], liefert ab 8 h [57] und hat eine bleifreie HAL-Oberfläche [19], verkauft aber laut AGB nur an Unternehmer [56]. Weitere Option: WEdirekt (Rot am See, ab 5 AT, Express ab 3 AT [21][22], nur Gerber/ODB++). Bei beiden ließen sich keine Preise abrufen.

### Kleinserie (50–100 Stück je Platine, kommerzieller Bausatz): **zuerst AISLER, dazu Vergleichsangebote von LeitOn und WEdirekt (bzw. Beta LAYOUT); JLCPCB als Preisuntergrenze**
- **AISLER** bleibt bei dieser Menge plausibel. Nach der Formel von 2023 kostet ein Shield etwa **2,7–2,9 € netto pro Stück** (51 bzw. 102 Stk., HASL Budget), der Preis wächst linear und ohne große Rüstkosten [6]. Die Fertigung bleibt in DE/EU, und „Made in Germany/Europe“ ist ein Verkaufsargument für den Bausatz. Einschränkung: Ab einer gewissen Menge wählt AISLER den Fertigungspartner automatisch [2]. Vor einer Serienbestellung sollte man deshalb nachfragen, wo gefertigt wird.
- **LeitOn** fertigt Prototypen und mittlere Serien laut eigener Angabe in Deutschland, größere Serien in China [12][13]. Die Preise im Kalkulator (Beispiel: 25 Stk. 9,62 €/Stk. netto bei unbekannter Größe [14]) wirken bei kleinen Stückzahlen teurer als AISLER. Für 100 Stück lohnt sich trotzdem ein Angebot.
- **WEdirekt** (nur B2B, Fertigung DE [21][22]) und **Beta LAYOUT** (Aarbergen [16]) sind für Kleinserien „Made in Germany“ ebenfalls geeignet. Preise gibt es nur im Konfigurator.
- **JLCPCB/PCBWay** sind sehr wahrscheinlich am billigsten (ab 2 $ für 5 Stk. [40], Nutzerangabe 1,69 € bis 102 × 102 mm [54]). Bei Lieferung an eine Firma gilt B2B, also reguläre Abfertigung mit 0 % Zoll [46], 19 % EUSt (Vorsteuer) und Auslagepauschale. Bei B2C bis 150 € kommen 3 € Pauschalzoll und 2 € Handling Fee je Position dazu [63]. Hinzu kommen längere Transportwege. Sinnvoll als Preisuntergrenze und Fallback.
- **Tipp (Einschätzung):** Shield und Theremin werden immer zusammen verkauft. Fragt man beide als **einen Nutzen** an (z. B. 70 × 94 mm mit Ritzung/Stegen), fällt die Job Fee nur einmal an und die Kitting-Logistik wird einfacher. Ob das wirklich günstiger ist, hängt vom Anbieter ab:
  - Bei JLCPCB entfällt dann der Sonderpreis bis 102 × 102 mm, und für mehrere Designs gibt es einen Aufschlag [62].
  - Bei AISLER ist ein eigenes Nutzenformat nach Absprache möglich, eventuell gegen Aufpreis [52].
  - Bei anderen Anbietern: **nicht verifiziert**.
- **Oberfläche:** Für einen Lötbausatz zum Handlöten genügt HASL. AISLER rechnet ENIG mit einem höheren Flächenpreis ab (Budget 0,097 statt 0,067 €/cm² [6]). Ob AISLER-HASL bleifrei ist, ist **nicht verifiziert**. Für ein RoHS-konformes Bausatz-Produkt sollte man das beim Anbieter nachfragen oder ENIG wählen. Beta LAYOUT, WEdirekt, JLCPCB und PCBWay bieten ausdrücklich HAL/HASL bleifrei an [19][24][41][44].

---

## 5. Offene Punkte

1. **AISLER:** Aktuellen Preis per Upload von `music_shield.kicad_pcb` bzw. dem Theremin-Board prüfen. Die Formel von 2023 passt zu einem Nutzerpreis vom Februar 2026 [54], aber nicht zur Wiki-Tabelle vom August 2026 [9]. Außerdem klären: Ist HASL bleifrei (bisher nur „RoHS/REACH compliant“ [3])? Kostet jedes Design eine eigene Job Fee? Wird bei 100 Stück in Deutschland gefertigt oder nur in Europa [51]?
2. **Fehlende Preise** bei Beta LAYOUT, WEdirekt, Multi-CB und Eurocircuits (JLCPCB und PCBWay: siehe Abschnitt 0b; bei PCBWay fehlen noch Theremin-Preis und Versand nach DE): Die Kalkulatoren zeigen erst nach Upload oder Login einen Preis und ließen sich per WebFetch nicht abrufen. Am besten mit der .kicad_pcb (AISLER, Beta LAYOUT) bzw. dem Gerber-ZIP direkt rechnen.
3. **Geschäftskundenstatus:** WEdirekt, Multi-CB, Beta LAYOUT (laut AGB) und Fischer liefern nur an Gewerbe [21][27][56][9]. Für den kommerziellen Bausatzverkauf ist ein Gewerbe ohnehin nötig, die USt-ID sollte man bereithalten.
4. **Multi-CB, Contag, Fischer, Q-print:** Der tatsächliche Fertigungsort ist **nicht verifiziert**. Die Websites von Contag und Fischer waren nicht abrufbar. Die Anbieter „Jakob“ und „Micro-Pcb“ wurden nicht gefunden.
5. **JLCPCB-Gebühren:** Wie viele Positionszeilen bzw. HS-Codes eine reine Platinenbestellung ergibt und wie hoch die Auslagepauschale des Paketdienstes ist: **nicht verifiziert**. Die PCBWay-Umsetzung der Reform 2026 wurde nicht geprüft.
6. Die Lieferzeiten-Seite von AISLER stammt vom 14.09.2026 und kann sich inzwischen geändert haben [8].

---

## 6. Quellen (1–50 am 05.11.2026, 51–64 am 06.11.2026, 65–66 am 12.11.2026 geöffnet)

1. AISLER Startseite (DE): https://aisler.net/de/
2. AISLER Produkte/Boards: https://aisler.net/products/boards?lang=en-US
3. AISLER PCB Specifications: https://community.aisler.net/t/pcb-specifications/101
4. Liza.nl – Aisler (Firmendaten): https://www.liza.nl/en/61802107/aisler
5. AISLER PCB Design Rules: https://community.aisler.net/t/pcb-design-rules/41
6. AISLER „Our simple pricing“ (27.08.2023): https://community.aisler.net/t/our-simple-pricing/
7. AISLER KiCad: https://community.aisler.net/t/kicad/88
8. AISLER Service Status: https://community.aisler.net/t/service-status/399
9. mikrocontroller.net – Leiterplattenhersteller: https://www.mikrocontroller.net/articles/Leiterplattenhersteller
10. AISLER Shipping Methods (25.09.2024): https://community.aisler.net/t/shipping-methods/672
11. AISLER Beautiful Boards+ (17.11.2025): https://community.aisler.net/t/announcing-beautiful-boards-bringing-more-accessible-choices-for-pcbs-made-in-europe/5437
12. LeitOn PCB manufacturer: https://www.leiton.de/pcb-manufacturer.html
13. LeitOn About us: https://leiton.de/about-us.html
14. LeitOn Online-Kalkulation/PCBs: https://www.leiton.de/pcbs.html
15. LeitOn Kalkulation (EN): https://leiton.de/en-kalkulation.html
16. Beta LAYOUT PCB-POOL and OVERSEAS: https://eu.beta-layout.com/pcb/pcb-pool-and-overseas/
17. Beta LAYOUT PCB: https://eu.beta-layout.com/pcb/
18. Beta LAYOUT Update Configurator: https://eu.beta-layout.com/pcb/update-configurator/
19. Beta LAYOUT Presettings: https://eu.beta-layout.com/pcb/technology/presettings/
20. Beta LAYOUT Prototype: https://us.beta-layout.com/pcb/pcb-types/prototype/
21. WEdirekt Quality and Manufacturing: https://www.wedirekt.com/en/content/technology/quality-and-manufacturing
22. WEdirekt Startseite (DE): https://www.wedirekt.com/de/
23. Würth Pressemitteilung Lieferzeiten Online-Shop (23.07.2020): https://www.we-online.com/files/pdf1/presse-lieferzeiten-im-online-shop-cbt-de.pdf
24. WEdirekt Technical Capabilities: https://www.wedirekt.com/en/content/technology/wedirekt-technical-capabilities
25. Multi-CB About us: https://www.multi-circuit-boards.eu/en/company/about-us.html
26. Luminovo – Partner Multi-CB: https://luminovo.com/de/platform/partners/multi-cb
27. Multi-CB Startseite (EN): https://www.multi-circuit-boards.eu/en
28. Multi-CB Basic Design Rules (PDF): https://www.multi-circuit-boards.eu/fileadmin/user_upload/downloads/leiterplatten_design-hilfe/Multi-CB-Leiterplatten_Basic-Design-Rules_en.pdf
29. Multi-CB DHL delivery costs: https://multi-circuit-boards.eu/en/pricing/delivery-costs/dhl-delivery-costs.html
30. Multi-CB PCB production: https://www.multi-circuit-boards.eu/en/pcb-production.html
31. Implisense – Contag AG: https://app.implisense.com/en/companies/contag-ag-berlin--DEF9FT4LIU01
32. elektroniknet Anbieterkompass – Q-print: https://www.elektroniknet.de/anbieterkompass/q-print-electronic-gmbh-alba-pcb-group.1050271/marktuebersichten.html
33. FED Stellenanzeige JLP (2021): https://www.fed.de/fileadmin/Redaktion/PDF/Stellenmarkt/Stellen/2021-06-JLP-CAM.pdf
34. Eurocircuits STANDARD pool: https://www.eurocircuits.com/services/standard-pool/
35. Elektor – 30 years of Eurocircuits (10.05.2021): https://www.elektormagazine.com/news/30-years-of-eurocircuits-fresh-ideas-for-the-european-pcb-and-ems-markets
36. Eurocircuits Looking back at 2023: https://www.eurocircuits.com/newsletter/looking-back-at-2023/
37. Eurocircuits PCB Proto: https://www.eurocircuits.com/pcb-assembly-proto/
38. Eurocircuits – 4 Services: https://www.eurocircuits.de/?p=12450
39. Olimex PCB Pricing FAQ: https://www.olimex.com/PCB/FAQ/Pricing/
40. JLCPCB Startseite: https://jlcpcb.com/
41. JLCPCB PCB Capabilities: https://jlcpcb.com/capabilities/PCB-capabilities
42. JLCPCB How much does shipping cost: https://jlcpcb.com/help/article/76-How-much-does-shipping-cost
42b. JLCPCB Shipping Methods and Delivery Time: https://jlcpcb.com/help/article/Shipping-Methods-and-Delivery-Time
43. PCBWay Startseite: https://www.pcbway.com/
44. PCBWay Capabilities: https://www.pcbway.com/capabilities.html
45. PCBWay IOSS (07.07.2021): https://www.pcbway.com/blog/help_center/EU_e_commerce_adjustment_on_IMPORT_ONE_STOP_SHOP__IOSS_.html
46. Zolltarifnummern 8534 00 90 (2026): https://www.zolltarifnummern.de/2026/85340090
47. JLCPCB EU VAT E-commerce Rules: https://jlcpcb.com/help/article/EU-VAT-E-commerce-Rules-&-Adjustments
48. IHK Rhein-Neckar – Zölle für Kleinsendungen seit 1. Juli 2026: https://www.ihk.de/rhein-neckar/international/export-import/einfuhr/zoelle-fuer-kleinsendungen-aus-drittstaaten-seit-1-juli-2026--4882662
49. NextPCB – EU Customs Reform 2026: https://www.nextpcb.com/helpcenter/eu-customs-reform-2026-pcb
50. JLCPCB EU VAT (Variante 32): https://jlcpcb.com/help/article/32-EU-VAT-E-commerce-Rules-&-Adjustments
51. AISLER Compliance RoHS/REACH & Made in Europe (21.12.2021): https://community.aisler.net/t/clean-and-clear-compliance-rohs-reach-made-in-europe-documentation/85
52. AISLER Forum „Beautiful Boards on panel?“: https://community.aisler.net/t/beautiful-boards-on-panel/4917
53. AISLER Forum „How to use the pricing tool“: https://community.aisler.net/t/how-to-use-the-pricing-tool/3249
54. mikrocontroller.net „Wird JLCPCB immer teurer?“ (28.02.–06.03.2026, Nutzerbeiträge): https://www.mikrocontroller.net/topic/583828
55. Beta LAYOUT Supported PCB-POOL layout formats: https://eu.beta-layout.com/pcb/technology/file-formats/
56. Beta LAYOUT Conditions of sale: https://eu.beta-layout.com/conditions-of-sale/
57. Beta LAYOUT Lead times: https://eu.beta-layout.com/pcb/delivery-time/
58. Beta LAYOUT Discounts and benefits: https://eu.beta-layout.com/pcb/discounts-and-benefits/
59. KiCad-Forum „How to order PCB from Eurocircuits“ (28.12.2024): https://forum.kicad.info/t/how-to-order-pcb-from-eurocircuits/57146
60. Eurocircuits Value Added Tax (VAT): https://www.eurocircuits.com/user-guides/finance-and-administration/value-added-tax-vat/
61. Eurocircuits How transport costs are calculated: https://www.eurocircuits.com/blog/how-transport-costs-are-calculated/
62. JLCPCB In what cases will there be charged extra: https://jlcpcb.com/help/article/In-what-cases-will-there-be-charged-extra
63. JLCPCB EU Tax Reform July 2026 – Client FAQ: https://jlcpcb.com/help/article/eu-customs-reform-faq
64. JLCPCB Notice on the Implementation of the EU Tax Reform (27.06.2026): https://jlcpcb.com/news/eu-customs-reform-2026
65. JLCPCB Online-Kalkulator (manuelle Eingabe, 12.11.2026): https://cart.jlcpcb.com/quote
66. PCBWay Online-Kalkulator (manuelle Eingabe, 12.11.2026): https://www.pcbway.com/orderonline.aspx
