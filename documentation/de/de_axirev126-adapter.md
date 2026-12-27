# 🌀 3D-gedruckter Adapter für den ebm-papst AxiRev 126

[![Language: EN](https://img.shields.io/badge/Language-EN-blue.svg)](../en/en_axirev126-adapter.md)

Der **ebm-papst AxiRev 126** (Typ AR126-00253, 12 V, 4-Pin-PWM mit Tacho) kann den Original-Lüfter des VentoMaxx
(ebm-papst VarioPro 4412 F/2 GLL, 119 × 119 × 25 mm) ersetzen. Er ist rund (Ø 126 mm) und passt nicht auf die vier
Schraublöcher des Original-Lüfters, deshalb hält ihn ein 3D-gedruckter Adapter. Der Adapter wird an den vier
Schraubpunkten des alten Lüfters auf die Schale des Keramikkerns geschraubt — mit längeren Schrauben
(**M4 × 75 mm, Innensechskant**).

In der Firmware den Lüfter mit **Lüftertyp** = *ebm-papst AxiRev 126* auswählen — Stufenprofil und PWM-Kalibrierung
siehe [Lüftertypen](de_hardware-and-wiring.md#lüftertypen-lüftertyp).

<p align="center">
  <img src="../../3D-Print/AxiRev126-Adapter/views/montiert.png" width="38%" alt="CAD-Darstellung: AxiRev 126 im Adapter auf der Schale des Keramikkerns" />
  <img src="../../3D-Print/AxiRev126-Adapter/views/explosion.png" width="60%" alt="CAD-Darstellung: Klemmring mit Schrauben, AxiRev 126 und Grundteil auseinandergezogen" />
</p>
<p align="center">
  <em>Adapter Version 6 (CAD-Darstellung): montiert (links) und auseinandergezogen (rechts).</em>
</p>

---

## 📁 Dateien

Alle Dateien liegen in [`3D-Print/AxiRev126-Adapter/`](../../3D-Print/AxiRev126-Adapter/):

| Datei | Inhalt |
| :--- | :--- |
| `axirev126_base_v6.stl` | Grundteil: Bodenplatte, Lüfteraufnahme, Schraubdome, Kabelschlitze |
| `axirev126_retainer_v6.stl` | Klemmring mit acht Druckpunkten und zwei Nasen |
| `axirev126_pad_v6.stl` | Optionale TPU-Platte unter dem Grundteil (bei Schaumgummi nicht nötig) |
| `axirev126_adapter_v6.step` | CAD-Modell der ganzen Baugruppe zum Ändern, mit vereinfachtem Lüfter, Schrauben und Schale |
| `axirev126_adapter_v6_plans.pdf` | Übersicht mit Gesamtmaßen, Einkaufsliste und Teilen |
| `views/` | Bilder dieser Seite |

Die STLs liegen schon in Druckrichtung. Zum Ändern die STEP-Datei in einem CAD-Programm öffnen (z. B. FreeCAD oder
Fusion). Die Schale ist darin nur angenähert, ihr Außenmaß und ihre Öffnung sind geschätzt.

---

## 🧱 Aufbau

Von der Schale des Keramikkerns aus:

1. **Schaumgummi** (weich, isolierend und geräuschdämmend) — *oder* die optionale TPU-Platte
2. **Grundteil** — Bodenplatte mit Luftöffnung, Lüfteraufnahme, vier Schraubdome mit Rippen, Flachwände
3. **AxiRev 126** — liegt direkt auf der Bodenplatte (keine Dichtringe)
4. **Klemmring** — liegt auf den Schraubdomen auf und drückt den Lüfter mit acht Druckpunkten auf die Bodenplatte

Alle Teile halten dieselben vier Schrauben.

![AxiRev 126 im Adapter, CAD-Ansicht](../../3D-Print/AxiRev126-Adapter/views/zusammenbau.png)
*Zusammenbau in der Schale des Keramikkerns: Klemmring und Grundteil (blau), Lüfter (schwarz), TPU-Platte (orange).*

### Klemmung

Die Aufnahme ist **0,6 mm höher als der Lüfter** (26,8 mm, Lüfter gemessen 26,2 mm). Die Schraubenkraft tragen deshalb die
Schraubdome und nicht das Lüftergehäuse. Den Lüfter hält der Klemmring über acht 0,9 mm hohe Druckpunkte neben den
Schrauben: Die Platte federt dabei um **0,3 mm** und gleicht so die Höhentoleranz des Lüfters aus (Datenblatt:
26,4 ±0,3 mm). Die Schwingungsentkopplung übernimmt der Schaumgummi, auf dem der Adapter sitzt.

### Verdrehschutz

Im Wärmerückgewinnungsbetrieb wechselt der Lüfter alle 50–70 s die Drehrichtung. Zwei Dinge halten ihn gegen das
Gegenmoment:

- **Abflachungen (oben / unten):** Das Gehäuse des AxiRev ist auf 123 mm abgeflacht. Das Grundteil hat an jeder
  Abflachung eine Wand (0,25 mm Spiel je Seite), die ihrer leichten Giebelform folgt.
- **Kerben (links / rechts):** Das Gehäuse hat seitlich je eine 5 mm breite Kerbe (am Lüfter gemessen). In jede greift
  von oben eine Nase am **Klemmring**.

Damit liegt auch die Position der Lüfterkabel fest (siehe [Einbaulage & Kabelschlitze](#-einbaulage--kabelschlitze)).

![Beschriftete Draufsicht von Grundteil und Klemmring](../../3D-Print/AxiRev126-Adapter/views/draufsicht_de.png)
*Grundteil (dunkel: Schnitt 17 mm über dem Boden) und Klemmring von der Lüfterseite.*

---

## 📐 Spezifikation — Adapter (Version 6)

| Merkmal | Wert |
| :--- | :--- |
| Grundteil außen | **125 × 125 mm** in der Vertiefung, ab 12,5 mm Höhe bis **126 mm**, Eckenradius 1,5 mm |
| Grundteil Höhe | **29,8 mm** (3,0 mm Boden + 26,8 mm Aufnahme) |
| Lüfteraufnahme | Ø 127 mm (Lüfter Ø 126 + 1 mm), Einführfase oben |
| Klemmung | 0,3 mm Federweg über acht Druckpunkte (2,4 × 4 mm, 0,9 mm hoch) am Klemmring |
| Aufnahmering | 2,4 mm, an den Kerbenseiten offen |
| Flachwände (oben / unten) | bei 123,5 mm, **0,75 mm** dick, ab 12,5 mm Höhe **1,25 mm** |
| Nasen (links / rechts) | am Klemmring, 4,6 mm breit × 0,9 mm radial × 5 mm lang |
| Kabelschlitze | **±26°** (7 mm, zum Fenster offen) und **±51°** (9 mm), 0° = 3 Uhr, volle Höhe, oben offen |
| Luftöffnung | Ø 119 mm in Grundteil und Klemmring, nach außen angefast (Ø 122 / 121 mm) |
| Schraublöcher | Ø 4,5 mm, Lochabstand 104,8 mm (4400er Serie), Dome Ø 10 mm |
| Klemmring | **126 × 126 × 4 mm**, Eckenradius 3 mm (9 mm hoch mit Nasen) |
| TPU-Platte (optional) | 125 × 125 × 1,5 mm, Öffnung Ø 122 mm |
| Grundteil + Klemmring | 33,8 mm, mit TPU-Platte **35,3 mm** (+ Schaumgummi) |
| Schrauben | 4 × **M4 × 75 mm**, Zylinderkopf mit Innensechskant (ISO 4762), mit Scheibe M4 (ISO 7089) |

**Schale des Keramikkerns:** quadratische Vertiefung 130 × 130 mm, 12 mm tief.

**Schrauben:** Der Aufbau ist höher als der alte Lüfter (25 mm), die Original-Lüfterschrauben sind deshalb zu kurz. Vier
**M4 × 75 mm Zylinderschrauben mit Innensechskant** (ISO 4762 / DIN 912) mit Unterlegscheiben verwenden, verzinkt oder
Edelstahl.

### Druckeinstellungen

| Teil | Material | Wandlinien | Füllung | Lage auf dem Druckbett |
| :--- | :--- | :--- | :--- | :--- |
| Grundteil | PETG oder ASA | 3 | 30 % | Bodenplatte unten |
| Klemmring | PETG oder ASA | 4 | 50 % | glatte Außenseite unten, Nasen oben |
| TPU-Platte (optional) | TPU 95A | 3 | 20 % | flach |

Stützen sind nicht nötig, der Übergang auf 126 mm im Grundteil ist als 45°-Schräge ausgeführt. Die Flachwände sind unten
nur 0,75 mm dick, der Slicer muss dort zwei Linien legen können (0,4-mm-Düse).

---

## 🌀 Spezifikation — Lüfter ebm-papst AxiRev 126

Aus dem [Produktdatenblatt 8315100253](../datasheets/ebm-papst_AxiRev126_AR126-00253_8315100253.pdf) (Rev. 4.200), dem
Typenschild und eigenen Messungen:

| Merkmal | Wert |
| :--- | :--- |
| Typ | AR126-00253, Sachnummer 8315100253 (*AxiRev 126*, vollständig reversierbar) |
| Versorgung | 12 V DC nominal, 10,8–13,2 V, Typenschild: 0,21 A / 2,5 W |
| Durchmesser | Ø 126 ±0,5 mm |
| Über die Abflachungen | 123 ±0,3 mm (oben / unten) |
| Tiefe | 26,4 ±0,3 mm |
| Seitliche Kerben | 5 mm breit (gemessen), ≈ 1,4 mm tief (aus der Zeichnung — nachmessen!), über die volle Höhe |
| Masse | 0,17 kg |
| Gehäuse / Laufrad | Kunststoff |
| Steuereingang | PWM, Open Collector, 1–5 kHz (typisch 2 kHz); **50 % = Stopp** (aktive Bremse ≤ 2600 U/min) |
| Anschluss | 4 Einzellitzen AWG 26, 310 ±10 mm, Enden 6 mm verzinnt |
| Litzenfarben | rot = +12 V, blau = GND, weiß = Tacho, violett = PWM |

Die Verdrahtung zur VentoSync-Platine steht unter [Installation & Einrichtung](de_installation-and-setup.md#lüfter-kabelanschluss-original-3-pin--4-pin).

---

## 🔌 Einbaulage & Kabelschlitze

Die vier Litzen verlassen das Gehäuse des AxiRev in zwei Kanälen auf der **Strebenseite** (der Seite mit dem
Typenschild), bei etwa −26° und −52°, wenn man auf die **Rotorseite** (Magnetring mit den Ziffern 1–22) schaut —
zwischen 3 und 5 Uhr, mit den Abflachungen oben und unten.

Das Grundteil hat die Kabelschlitze gespiegelt oberhalb und unterhalb der Mitte. Der Lüfter passt deshalb **in beiden
Lagen**, ein eigenes Grundteil für den umgedrehten Lüfter ist nicht mehr nötig:

- **Rotorseite zum Klemmring:** Die Kabel laufen durch die Schlitze bei −26° / −51° hinaus.
- **Strebenseite (Typenschild) zum Klemmring:** Die Kabel laufen durch die Schlitze bei +26° / +51° hinaus.

In beiden Lagen gehören die Abflachungen nach oben und unten und die Kabel auf die Seite mit den vier Kabelschlitzen.
Zum Umdrehen den Lüfter also um seine waagerechte Achse wenden.

<img src="../../3D-Print/AxiRev126-Adapter/AxiRev126-Adapter-montiert.jpg" width="45%" alt="Foto: AxiRev 126 im gedruckten Adapter, Typenschild außen" />

*Gedruckter Prototyp einer früheren Version, hier mit dem Typenschild zum Klemmring.*

---

## 🔧 Montage

1. Schaumgummi (oder die TPU-Platte) auf die Schale des Keramikkerns legen bzw. kleben.
2. Grundteil auflegen, Bodenplatte nach unten.
3. Lüfter einlegen: Abflachungen an die Flachwände, Kabel in die Kabelschlitze (siehe
   [Einbaulage](#-einbaulage--kabelschlitze)).
4. Klemmring mit den Nasen nach unten auflegen, die Nasen greifen in die beiden seitlichen Kerben des Lüfters.
5. Vier Schrauben M4 × 75 mm mit Unterlegscheiben über Kreuz gleichmäßig anziehen, bis der Klemmring auf den
   Schraubdomen aufliegt. Nicht weiter anziehen, die Klemmung stellt sich von selbst ein.
6. Laufrad von Hand drehen: Es muss frei laufen.
7. **Lüftertyp** = *ebm-papst AxiRev 126* wählen. Bläst das Gerät in seiner Zuluftphase hinaus, den Lüfter umdrehen —
   nicht die Phase tauschen (siehe [Lüftertypen](de_hardware-and-wiring.md#lüftertypen-lüftertyp)). Das Grundteil passt
   auch dann.

---

## ⚠️ Vor dem Druck prüfen

Diese Werte stammen aus der Zeichnung oder von einem einzelnen Lüfter — bitte nachmessen:

| Maß | Wert im Modell | Warum |
| :--- | :--- | :--- |
| Höhe des Lüfters | 26,2 mm | Bestimmt die Höhe der Druckpunkte. Bei 26,1–26,7 mm federt der Klemmring um 0,2–0,8 mm |
| Tiefe der seitlichen Kerben | 1,4 mm | Die Nasen greifen 0,9 mm ein |
| Lochabstand der Schrauben in der Schale | 104,8 mm | Muss zu den Schraublöchern der Schale passen |
| Vertiefung der Schale | 130 × 130 × 12 mm, Eckenradius 4 mm | Das Grundteil wird erst oberhalb von 12,5 mm breiter |

An den Kerbenseiten ist der Lüfter (Ø 126 mm) unten 0,5 mm breiter als das Grundteil. Dort gibt es deshalb keinen
Aufnahmering.

---

## 🚧 Offene Punkte

- **Kabel und Steckverbinder:** Der AxiRev hat vier lose Einzellitzen (AWG 26, 310 mm, verzinnte Enden). Eine
  professionelle Lösung fehlt noch — ein 4-adriges Kabel mit einem richtigen Steckverbinder zwischen Lüfter und der
  **FAN**-Buchse der Platine. Die Verbindung muss sich trennen lassen, damit man den Einschub mit dem Keramikkern zur
  Reinigung aus dem Wandgehäuse ziehen kann.

---

## 📝 Versionen

| Version | Änderungen |
| :--- | :--- |
| 4 | Lüfter sitzt abgesenkt in der Vertiefung; Grundteil 128 × 128 mm; TPU-Dichtringe über und unter dem Lüfter; ein Kabelschlitz bei −25° |
| 5 | Grundteil 125 × 125 mm; Aufnahme 26,2 mm (klemmt den Lüfter um 0,2 mm); Dichtringe entfallen; Flachwände und Nasen als Verdrehschutz; zwei Kabelschlitze bei −26° / −52° |
| 5.1 | Schmaler Ringrest zwischen Fenster und Kabelschlitz −26° entfernt |
| 6 | Lüfter passt in beiden Lagen (Kabelschlitze gespiegelt, ±26° / ±51°); Klemmring 126 × 126 × 4 mm mit acht federnden Druckpunkten; Schraubenkraft auf den Domen statt auf dem Lüfter; Nasen am Klemmring statt am Grundteil; Flachwände oben 1,25 mm; Luftöffnung Ø 119 mm mit Fasen; Quelle ist eine STEP-Datei |

Die Dateien der Version 5.1 (OpenSCAD-Quelle, STLs, Ansichten) liegen im [Stand vor Version 6](https://github.com/thomasengeroff-dotcom/VentoSync/tree/695929387f536b96d95fe79a571cf234a7307e8f/3D-Print/AxiRev126-Adapter).
