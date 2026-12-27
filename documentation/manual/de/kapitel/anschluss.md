# Elektrischer Anschluss {: #anschluss }

!!! gefahr "GEFAHR"
    Alle Arbeiten in diesem Kapitel nur im spannungsfreien Zustand und nur durch eine Elektrofachkraft.

## Anschlüsse der Platine {: #platine }

{{figur:platine|Platine PCB v2.0. Netzteil und Sicherung sind in dieser Ansicht nicht eingesetzt.}}

<div class="legende" markdown="1">

[[1]] Sicherungshalter **FH1**, 1,6 A träge

[[2]] Netzteil Traco TMPS 10-112, 230 V auf 12 V

[[3]] Lüfter **CN1**

[[4]] Erweiterung **U36**

[[5]] USB-C, zum Aufspielen der Firmware

[[6]] Funkmodul ESP32-C6 mit Antennenanschluss

[[7]] Radar **CN5**, von den Firmware-Varianten für PCB v2.0 nicht genutzt

[[8]] Netzklemme **AC_N** und **AC_L**

[[9]] Sensorplatine **H2**

[[10]] Temperaturfühler innen **U17**

[[11]] Temperaturfühler außen **U18**

[[12]] Bedienfeld **U8**, 14-poliges Flachbandkabel

[[13]] Erweiterung I²C **CN4**

</div>

## Netzanschluss {: #netzanschluss }

| Ader | Farbe | Anschluss |
|---|---|---|
| Außenleiter L | Schwarz oder Braun | Klemme **AC_L** |
| Neutralleiter N | Blau | Klemme **AC_N** |
| Schutzleiter PE | Grün-Gelb | nicht an die Platine anschließen; in einer eigenen Klemme isoliert ablegen |

Die Platine hat keinen Schutzleiteranschluss, das Netzteil ist nach Schutzklasse II aufgebaut.

!!! vorsicht "VORSICHT: Richtige Sicherung einsetzen"
    In den Halter FH1 gehört eine Feinsicherung 5 × 20 mm, **1,6 A träge**, 250 V. Die Angabe „10 A“ in der Stückliste
    ist der Nennwert des Halters, nicht der Sicherung.

## Lüfter {: #luefter }

<div class="zwei" markdown="1">
<div markdown="1">

{{figur:luefterklemme|Original-Lüfter an der Klemme. Das Foto zeigt die Platine v1.0, die Belegung ist bei v2.0 gleich.}}

</div>
<div markdown="1">

Maßgeblich ist der Aufdruck auf der Platine. Beim Original-Lüfter bleibt der Anschluss TACHO [[3]] frei.

Der Lüfter läuft nur mit Netzanschluss. Über USB arbeitet die Elektronik, der Lüfter steht.

Den eingebauten Lüfter später als **Lüftertyp** einstellen, siehe [Einrichtungs-Assistent](#assistent).
Einbau des AxiRev 126: [Lüfter AxiRev 126 mit Adapter](#axirev).

</div>
</div>

| Nr. | Aufdruck | Original-Lüfter (ebm-papst 4412) | ebm-papst AxiRev 126 | Funktion |
|---|---|---|---|---|
| [[1]] | GND | Grün | Blau | Masse |
| [[2]] | VCC | Braun | Rot | Versorgung 12 V |
| [[3]] | TACHO | nicht belegt | Weiß | Drehzahlsignal |
| [[4]] | PWM | Weiß | Violett | Drehzahl und Richtung |

!!! hinweis "HINWEIS"
    Die weiße Ader hat je nach Lüfter eine andere Funktion: beim Original-Lüfter PWM, beim AxiRev 126 TACHO.
