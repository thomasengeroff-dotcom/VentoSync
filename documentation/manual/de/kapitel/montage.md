# Montage {: #montage }

!!! gefahr "GEFAHR"
    Leitungsschutzschalter ausschalten, gegen Wiedereinschalten sichern, Spannungsfreiheit prüfen. Der Strom bleibt aus,
    bis die Abdeckung des Anschlussfachs wieder geschlossen ist.

## Alte Steuerung ausbauen {: #ausbau-alt }

<div class="zwei" markdown="1">
<div markdown="1">

1. Den Blendendeckel abnehmen: Lasche unten in der Mitte drücken und den Deckel aushängen.
2. Die Abdeckung des Anschlussfachs mit einem Schraubendreher am Schlitz lösen.
3. Die Verkabelung fotografieren.
4. Netzadern lösen und den Stecker zum Lüfter trennen.
5. Das Flachbandkabel des Bedienfelds vorsichtig aus der Buchse ziehen. Es wird wieder gebraucht.
6. Schrauben lösen und die alte Platine herausnehmen. Platine und Schrauben aufbewahren.

</div>
<div markdown="1">

![Originalsteuerung mit dem Flachbandkabel des Bedienfelds und der Befestigungsschraube unten rechts.](images/Ventomax%20V-WRG-1/PXL_20260103_233210696.jpg)

</div>
</div>

## Sensorplatine einlöten {: #sensorplatine }

1. Die gewinkelten Stifte der Sensorplatine in die Bohrungen **H2** stecken.
2. Ausrichtung prüfen: **Stift 1 (GND, eckige Lötfläche)** der Sensorplatine gehört auf Stift 1 von H2.
3. Stifte verlöten.

!!! vorsicht "VORSICHT: Ausrichtung prüfen"
    Verkehrt herum eingelötet sind Masse und Versorgung vertauscht. Vor dem Löten mit dem Aufdruck beider Platinen vergleichen.

![Sensorplatine SCD43, eingelötet in den Anschluss H2 der Platine v2.0.](EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43-Detail.jpg){: style="width:95mm" }

## Platine einsetzen {: #platine-einsetzen }

<div class="zwei" markdown="1">
<div markdown="1">

1. Sicherung **1,6 A träge** in FH1 einsetzen.
2. Die Antenne auf das Funkmodul stecken. Der kleine Stecker rastet hörbar ein; nicht verkanten.
3. Die Platine in das Anschlussfach schieben und an den vorhandenen Befestigungspunkten verschrauben.
4. Die Antenne im Gehäuse seitlich nach oben führen und frei von Metall ankleben.
5. Das Flachbandkabel des Bedienfelds gerade in **U8** stecken und die Buchse verriegeln.

</div>
<div markdown="1">

![Platine im Gehäuse mit Antenne und Lüfterkabel. Das Foto zeigt die Platine v1.0.](EasyEDA-Pro/PCB%20mounting/PCB-FAN-ANT-in-Gehäuse.jpg)

</div>
</div>

{{foto:Platine v2.0 im Gehäuse, mit Netzklemme, Antenne und Flachbandkabel}}

## Temperaturfühler anschließen {: #fuehler }

Die beiden Fühler sitzen im Luftkanal vor und hinter dem Keramikspeicher.

- Fühler auf der **Raumseite** des Keramikspeichers: Klemme **NTC INNEN** (U17)
- Fühler auf der **Außenseite** des Keramikspeichers: Klemme **NTC AUSSEN** (U18)

Die Polung ist beliebig. Sind die Fühler vertauscht, stimmen Temperaturen und Wirkungsgrad nicht.

{{foto:Lage der beiden Temperaturfühler am Keramikspeicher und Kabelführung}}

## Lüfter und Netz anschließen {: #anschliessen }

1. Lüfterkabel nach Tabelle an CN1 anschließen, siehe [Lüfter](#luefter).
2. Netzadern anschließen, siehe [Netzanschluss](#netzanschluss). Schutzleiter isoliert ablegen.
3. An jeder Ader leicht ziehen und so den festen Sitz prüfen.
4. Kabel so verlegen, dass nichts gequetscht wird und kein Niederspannungskabel an der Netzklemme anliegt.

![Eingebaute Steuerung an der Wand. Links die Klemme mit dem isoliert abgelegten Schutzleiter. Das Foto zeigt die Platine v1.0.](EasyEDA-Pro/PCB%20mounting/Ventomaxx-WRG-mit-VentoSync-PCB.jpg){: style="width:62mm" }

## Gerät schließen {: #schliessen }

1. Abdeckung des Anschlussfachs einhaken und einrasten.
2. Filter einsetzen und einrasten, Blendendeckel oben einhängen und unten einrasten.
3. Lüftungsauslass öffnen.
4. Erst jetzt den Leitungsschutzschalter einschalten.
