# Lüfter AxiRev 126 mit Adapter {: #axirev }

VentoSync läuft mit dem Original-Lüfter. Der **ebm-papst AxiRev 126** ist aber der deutlich bessere und modernere Lüfter.
Er wurde für dezentrale Lüftungsgeräte mit wechselnder Luftrichtung entwickelt. Er ist rund und passt nicht auf die Schraublöcher des Original-Lüfters. Ein Adapter aus dem
3D-Drucker hält ihn an denselben vier Schraubpunkten.

<div class="zwei" markdown="1">
<div markdown="1" style="flex: 4">

![Adapter Version 6, montiert (Computerdarstellung).](3D-Print/AxiRev126-Adapter/views/montiert.png){: style="width:64mm" }

</div>
<div markdown="1" style="flex: 6">

![Von links: Schrauben, Klemmring, Lüfter, Grundteil in der Schale des Keramikspeichers (Computerdarstellung).](3D-Print/AxiRev126-Adapter/views/explosion.png){: style="width:95mm" }

</div>
</div>

## Vorteile des AxiRev 126 {: #axirev-vorteile }

- **In beiden Richtungen fast gleich:** Die Flügel sind nahezu symmetrisch. Bei voller Drehzahl fördert er frei blasend 130 m³/h in die
  eine und 135 m³/h in die andere Richtung.
- **Angenehmer im Raum:** Zuluft und Abluft sind gleichmäßiger, der Richtungswechsel fällt weniger auf. Laut Hersteller ist er bis zu
  5 dB(A) leiser als das Vorgängermodell der Baureihe 4412 F.
- **Mehr Luftleistung:** Er hat mehr Reserven als der Vorgänger. Wind auf der Fassade bremst ihn weniger.
- **Überwachte Drehzahl:** Er meldet seine Drehzahl zurück. Steht er oder läuft er zu langsam, gibt es einen [Alarm](#alarme).

VentoSync nutzt die Reserve bewusst nicht aus und begrenzt ihn auf etwa 2300 von 4200 Umdrehungen pro Minute. Die Luftmenge in
Stufe 10 entspricht damit etwa der des Original-Lüfters. Schneller wäre er deutlich lauter.

## Original-Lüfter und AxiRev 126 {: #axirev-vergleich .neue-seite }

| Merkmal | Original-Lüfter | AxiRev 126 |
|---|---|---|
| Typ | ebm-papst 4412 F/2 GLL | ebm-papst AR126-00253, Nr. 8315100253 |
| Bauform | quadratisch, 119 × 119 × 25 mm | rund, Ø 126 mm, 26,4 mm tief |
| Versorgung | 12 V DC | 12 V DC, 2,5 W bei voller Drehzahl (frei blasend) |
| Anschluss | 3 Adern | 4 einzelne Adern, 310 mm lang |
| Drehzahlanzeige | nicht möglich | gemessen, im Dashboard sichtbar |
| Luftmenge Stufe 1 bis 10 | 17 bis 43 m³/h | 17 bis 44 m³/h (geschätzt) |
| Einbau | ohne Adapter | mit Adapter und längeren Schrauben |

!!! hinweis "HINWEIS: Gleicher Lüfter im ganzen Raum"
    In den mittleren Stufen fördert der AxiRev 126 bis zu 5 m³/h mehr als der Original-Lüfter. Am besten bekommen alle Geräte
    eines Raums denselben Lüfter, damit Zuluft und Abluft gleich groß sind.

## Benötigte Teile {: #axirev-teile }

| Teil | Hinweis |
|---|---|
| Lüfter ebm-papst AxiRev 126 | AR126-00253, 12 V |
| Grundteil | `axirev126_base_v6.stl`, PETG oder ASA |
| Klemmring | `axirev126_retainer_v6.stl`, PETG oder ASA |
| Unterlage | weicher Schaumgummi, oder die TPU-Platte `axirev126_pad_v6.stl` |
| 4 Zylinderschrauben **M4 × 75 mm** mit Unterlegscheiben | Innensechskant (ISO 4762), verzinkt oder Edelstahl |

Die Schrauben des Original-Lüfters sind zu kurz. Für einen späteren Rückbau zusammen mit dem Lüfter aufbewahren. Die Druckdateien
liegen im Projekt im Ordner `3D-Print/AxiRev126-Adapter`.

## Adapter drucken {: #axirev-druck .neue-seite }

| Teil | Material | Wandlinien | Füllung | Lage auf dem Druckbett |
|---|---|---|---|---|
| Grundteil | PETG oder ASA | 3 | 30 % | Bodenplatte unten |
| Klemmring | PETG oder ASA | 4 | 50 % | glatte Außenseite unten, Nasen oben |
| TPU-Platte | TPU 95A | 3 | 20 % | flach |

Alle Teile werden ohne Stützen mit einer 0,4-mm-Düse gedruckt. Die Dateien liegen schon in Druckrichtung.

!!! vorsicht "VORSICHT: Vor dem Drucken nachmessen"
    Einige Maße stammen aus Zeichnungen oder von einem einzelnen Gerät. Am eigenen Gerät prüfen: Lochabstand der Schrauben in
    der Schale **104,8 mm**, Vertiefung der Schale **130 × 130 mm** und 12 mm tief, Höhe des Lüfters **26,1 bis 26,7 mm**,
    Tiefe der seitlichen Kerben am Lüfter etwa **1,4 mm**.

![Grundteil und Klemmring mit Kabelschlitzen, Druckpunkten und Nasen.](3D-Print/AxiRev126-Adapter/views/draufsicht_de.png){: style="width:145mm" }

## Lüfter einbauen {: #axirev-einbau .neue-seite }

!!! gefahr "GEFAHR"
    Lüftertausch nur durch eine Elektrofachkraft. Leitungsschutzschalter ausschalten, gegen Wiedereinschalten sichern und
    Spannungsfreiheit prüfen.

<div class="zwei" markdown="1">
<div markdown="1">

1. Das Kabel des alten Lüfters von der Platine lösen, den Einschub mit dem Keramikspeicher herausnehmen und den alten Lüfter
   abschrauben.
2. Schaumgummi oder TPU-Platte auf die Schale des Keramikspeichers legen.
3. Das Grundteil mit der Bodenplatte nach unten auflegen.
4. Den Lüfter einlegen: die beiden flachen Seiten an die Flachwände, die Adern in die Kabelschlitze.
5. Den Klemmring auflegen. Die beiden Nasen greifen in die seitlichen Kerben des Lüfters.
6. Vier Schrauben M4 × 75 mm mit Unterlegscheiben über Kreuz gleichmäßig anziehen, bis der Klemmring auf den
   Schraubdomen aufliegt. **Nicht weiter anziehen.**
7. Das Laufrad von Hand drehen. Es muss frei laufen.
8. Einschub einsetzen und die vier Adern anschließen, siehe [Lüfter](#luefter).

</div>
<div markdown="1">

![AxiRev 126 im gedruckten Adapter. Das Foto zeigt eine frühere Version des Adapters.](3D-Print/AxiRev126-Adapter/AxiRev126-Adapter-montiert.jpg)

</div>
</div>

Der Lüfter passt in beiden Lagen in den Adapter. Zum Umdrehen um die waagerechte Achse wenden, sodass die Adern auf der Seite mit den
Kabelschlitzen bleiben.

!!! hinweis "HINWEIS: Trennbare Verbindung vorsehen"
    Der AxiRev 126 hat lose Adern ohne Stecker. Damit sich der Einschub zur Reinigung herausziehen lässt, sollte die Verbindung
    zur Platine trennbar sein. Ein fertiges Kabel gibt es dafür noch nicht.

## Einstellen und prüfen {: #axirev-einstellen .neue-seite }

1. Im Web-Dashboard unter *Einstellungen → Gerätekonfiguration* den **Lüftertyp** *ebm-papst AxiRev 126* wählen. Das geht auch in
   Schritt 2 des [Einrichtungs-Assistenten](#assistent) und in Home Assistant. Die Einstellung gilt nur für dieses Gerät.
2. Den Raum einschalten und die Betriebsart *Wärmerückgewinnung* wählen.
3. Die Luftrichtung prüfen: Zeigt das Dashboard Zuluft, muss Luft in den Raum strömen.
4. Die *Lüfter Drehzahl* ansehen. In Stufe 1 sind es etwa 900, in Stufe 10 etwa 2300 Umdrehungen pro Minute.

| Problem | Abhilfe |
|---|---|
| Luft strömt in die falsche Richtung | Lüfter im Adapter umdrehen. Nicht die Phase ändern. |
| Drehzahl weicht stark ab | *Lüftertyp* prüfen. Etwas weniger ist bei Wind normal. |
| *Lüfter-Störung*, Lüfter läuft aber | Weiße Ader am Anschluss TACHO prüfen lassen. |
| *Lüfter-Störung*, Lüfter steht | Nachsehen lassen, ob etwas im Lüfter steckt. Über USB läuft er nicht, er braucht den Netzanschluss. Sonst rote, blaue und violette Ader prüfen lassen. |
| Schleifen oder Brummen | Strom ausschalten. Prüfen lassen, ob das Laufrad frei läuft und die Schrauben gleichmäßig angezogen sind. |
