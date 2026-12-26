# 🌀 3D-gedruckter Adapter für den ebm-papst AxiRev 126

[![Language: EN](https://img.shields.io/badge/Language-EN-blue.svg)](../en/en_axirev126-adapter.md)

Der **ebm-papst AxiRev 126** (Typ AR126-00253, 12 V, 4-Pin-PWM mit Tacho) kann den Original-Lüfter des VentoMaxx
(ebm-papst VarioPro 4412 F/2 GLL, 119 × 119 × 25 mm) ersetzen. Er ist rund (Ø 126 mm) und passt nicht auf die vier
Schraublöcher des Original-Lüfters, deshalb hält ihn ein 3D-gedruckter Adapter. Der Adapter wird an den vier
Schraubpunkten des alten Lüfters auf die Schale des Keramikkerns geschraubt — mit längeren Schrauben
(**M4 × 75 mm, Innensechskant**).

In der Firmware den Lüfter mit **Lüftertyp** = *ebm-papst AxiRev 126* auswählen — Stufenprofil und PWM-Kalibrierung
siehe [Lüftertypen](de_hardware-and-wiring.md#lüftertypen-lüftertyp).

![AxiRev 126 im 3D-gedruckten Adapter auf dem Keramikkern](../../3D-Print/AxiRev126-Adapter/AxiRev126-Adapter-montiert.jpg)
*AxiRev 126 im Adapter auf dem Keramikkern (Prototyp-Druck).*

---

## 📁 Dateien

Alle Dateien liegen in [`3D-Print/AxiRev126-Adapter/`](../../3D-Print/AxiRev126-Adapter/):

| Datei | Inhalt |
| :--- | :--- |
| `axirev126_adapter.scad` | Parametrische OpenSCAD-Quelle (Version 5.1) — alle Maße unten sind Parameter |
| `axirev126_base.stl` | Grundteil: Bodenplatte, Lüfteraufnahme, Schraubdome, Verdrehschutz |
| `axirev126_retainer.stl` | Klemmring (Klemmplatte) |
| `axirev126_pad.stl` | Optionale TPU-Entkopplungsplatte unter dem Grundteil (bei Schaumgummi nicht nötig) |
| `views/` | Gerenderte Ansichten (beschriftete Draufsicht, Details, Explosionsansicht) |

STLs selbst erzeugen: die `.scad` in OpenSCAD öffnen, `part` auf `"base"`, `"retainer"` oder `"pad"` setzen, rendern
(F6) und als STL exportieren. `part = "assembly"` zeigt eine Vorschau des ganzen Aufbaus mit Lüfter-Attrappe.

---

## 🧱 Aufbau

Von der Schale des Keramikkerns aus:

1. **Schaumgummi** (weich, isolierend und geräuschdämmend) — *oder* die optionale TPU-Platte `pad`
2. **Grundteil** — Bodenplatte mit Luftöffnung, Lüfteraufnahme, vier Schraubdome mit Rippen, Flachwände und Nasen
3. **AxiRev 126** — liegt direkt auf der Bodenplatte (keine Dichtringe)
4. **Klemmring** — flache Platte, die den Lüfter auf die Bodenplatte drückt

Alle Teile halten dieselben vier Schrauben. Die Aufnahme ist **0,2 mm niedriger als der Lüfter** (26,2 mm statt 26,4 mm),
der Klemmring klemmt den Lüfter also immer fest ein. Die Schwingungsentkopplung übernimmt der Schaumgummi, auf dem der
Adapter sitzt — deshalb sind die TPU-Dichtringe früherer Versionen entfallen.

![Explosionsansicht](../../3D-Print/AxiRev126-Adapter/views/12_explosion.png)

### Verdrehschutz

Im Wärmerückgewinnungsbetrieb wechselt der Lüfter alle 50–70 s die Drehrichtung. Damit ihn das Gegenmoment nicht in der
Aufnahme verdreht, bildet das Grundteil die Form seines Gehäuses nach:

- **Abflachungen (oben / unten):** Das Gehäuse des AxiRev ist auf 123 mm abgeflacht. Das Grundteil hat an jeder
  Abflachung eine gerade Wand (0,2 mm Spiel je Seite).
- **Kerben (links / rechts):** Das Gehäuse hat seitlich je eine 5 mm breite Kerbe (am Lüfter gemessen). In jede greift
  eine Nase auf der Bodenplatte.

Damit liegt auch die Position der Lüfterkabel fest (siehe [Einbaulage & Kabelschlitze](#-einbaulage--kabelschlitze)).

![Beschriftete Draufsicht des Grundteils](../../3D-Print/AxiRev126-Adapter/views/01_draufsicht.png)
*Draufsicht Grundteil — hell: Bodenplatte, dunkel: Schnitt 5 mm über dem Boden.*

---

## 📐 Spezifikation — Adapter (Version 5.1)

| Merkmal | Wert | Parameter |
| :--- | :--- | :--- |
| Grundteil außen | **125 × 125 mm**, Eckenradius 1,5 mm | `recess_w`, `side_buffer`, `base_shrink` |
| Grundteil Höhe | **29,2 mm** (3,0 mm Boden + 26,2 mm Aufnahme) | `floor_t`, `fan_h`, `clamp` |
| Lüfteraufnahme | Ø 127 mm (Lüfter Ø 126 + 1 mm), Höhe 26,2 mm | `fit_clear`, `clamp` |
| Klemmung | 0,2 mm (Lüfter 26,4 mm, Aufnahme 26,2 mm) | `clamp` |
| Aufnahmering | 2,4 mm, an den Kerbenseiten offen (Fenster ±15,9°) | `wall`, `min_wall` |
| Flachwände (oben / unten) | bei 123,4 mm, **0,8 mm** dick | `fan_flat`, `flat_clear` |
| Nasen (links / rechts) | 4,6 mm breit × 0,7 mm radial × 12 mm hoch | `notch_w`, `key_clear`, `notch_depth`, `key_gap`, `key_h` |
| Kabelschlitze | **−26° und −52°** (0° = 3 Uhr), 7 mm breit, volle Höhe, oben offen | `cable_angles`, `cable_w`, `fan_flipped` |
| Schlitz −26° | bis zum Fenster offen (kein schmaler Ringrest) | `slot_merge` |
| Luftöffnung (Bodenplatte) | Ø 116 mm — der Außenring des Lüfters (innen Ø ≈ 118 mm) liegt auf der Bodenplatte auf, die 1 mm weiter nach innen reicht | `bore_d` |
| Schraublöcher | Ø 4,5 mm, Lochabstand 104,8 mm (4400er Serie), Dome Ø 10 mm | `hole_d`, `hole_pitch`, `boss_d` |
| Klemmring | **128 × 128 × 3 mm**, Öffnung Ø 118 mm | `retainer_t`, `airflow_d` |
| TPU-Platte (optional) | 125 × 125 × 1,5 mm | `decouple_t` (0 = ohne) |
| Grundteil + Klemmring | 32,2 mm (+ Schaumgummi oder TPU-Platte) | — |
| Schrauben | 4 × **M4 × 75 mm**, Zylinderkopf mit Innensechskant (ISO 4762 / DIN 912) | — |

**Schale des Keramikkerns:** quadratische Vertiefung 130 × 130 mm, 12 mm tief.

**Schrauben:** Der Aufbau ist höher als der alte Lüfter (25 mm), die Original-Lüfterschrauben sind deshalb zu kurz. Vier
**M4 × 75 mm Zylinderschrauben mit Innensechskant** verwenden (z. B. ISO 4762 / DIN 912), verzinkt oder Edelstahl.

**Material:** Grundteil und Klemmring aus ASA oder PETG (warme Luft, ausreichend UV-stabil), die optionale Platte aus
TPU 95A. **Druckorientierung:** alle Teile flach, das Grundteil mit der Bodenplatte nach unten. Die Flachwände sind
0,8 mm dick — mit mindestens zwei Perimetern drucken (0,4-mm-Düse).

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

Der Adapter ist für diese Lage ausgelegt:

- **Rotorseite oben**, zum Klemmring; die Strebenseite mit dem Typenschild liegt auf der Bodenplatte.
- Abflachungen oben und unten, Kerben links und rechts (auf den Nasen).
- Die Kabel laufen durch die Schlitze bei −26° / −52° hinaus.

Soll der Lüfter andersherum sitzen (Typenschild zum Klemmring), `fan_flipped = true` setzen — die Kabelschlitze liegen
dann gespiegelt bei +26° / +52° — und das Grundteil neu rendern.

![Kabelschlitze mit Lüfter](../../3D-Print/AxiRev126-Adapter/views/06_detail_kabelschlitze.png)

---

## 🔧 Montage

1. Schaumgummi (oder die TPU-Platte) auf die Schale des Keramikkerns legen bzw. kleben.
2. Grundteil auflegen, Bodenplatte nach unten.
3. Lüfter mit der Rotorseite nach oben einlegen: Abflachungen an die Flachwände, Kerben auf die Nasen, Kabel in die
   Kabelschlitze.
4. Klemmring auflegen und die vier Schrauben M4 × 75 mm gleichmäßig anziehen, bis der Klemmring auf dem Lüfter aufliegt — nicht
   überdrehen, die Klemmung beträgt nur 0,2 mm.
5. **Lüftertyp** = *ebm-papst AxiRev 126* wählen. Bläst das Gerät in seiner Zuluftphase hinaus, muss der Lüfter
   umgedreht werden — nicht die Phase tauschen (siehe [Lüftertypen](de_hardware-and-wiring.md#lüftertypen-lüftertyp)).
   Mit diesem Adapter heißt das: ein mit `fan_flipped = true` gerendertes Grundteil, sonst treffen die Kabel die
   Kabelschlitze nicht mehr.

---

## ⚠️ Vor dem Druck prüfen

Die in der `.scad` mit `(!)` markierten Werte stammen aus der Zeichnung oder sind geschätzt — bitte nachmessen:

| Parameter | Wert | Warum |
| :--- | :--- | :--- |
| `notch_depth` | 1,4 mm | Tiefe der seitlichen Kerben; die Nasen greifen nur 0,7 mm ein |
| `fan_ring_id` | 118 mm | Innenkante des Lüfter-Außenrings (nur für die Vorschau) |
| `hole_pitch` | 104,8 mm | Lochabstand der Schrauben in der Schale |
| `recess_r` | 4 mm | Eckenradius der Vertiefung in der Schale |

**Grenzen des 125-mm-Grundteils:**

- An den Abflachungen liegen zwischen Lüfter (61,5 mm von der Mitte) und Außenkante (62,5 mm) nur 1 mm — dicker als
  0,8 mm können die Flachwände nicht werden.
- An den Kerbenseiten ist der Lüfter (Ø 126) 0,5 mm breiter als das Grundteil; dort gibt es keinen Aufnahmering, nur die
  Nasen.
- Der Klemmring behält seine 128 mm: Er liegt oberhalb der Vertiefung der Schale.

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
