# Web-Dashboard {: #dashboard }

Jedes Gerät hat eine eigene Bedienseite. Sie braucht nur einen Browser im selben Netzwerk, keine App und keine Cloud.

## Dashboard öffnen {: #dashboard-oeffnen }

- `http://<IP-Adresse des Geräts>/`, die Adresse steht in der Geräteliste des Routers
- `http://ventosync-xxxxxx.local/`, wobei `xxxxxx` die letzten sechs Stellen der MAC-Adresse sind
- in Home Assistant auf der Geräteseite über den Link *Besuchen*

![Startansicht auf dem Computer, mit Beispielwerten.](documentation/screenshots/wrg-dashboard1.png){: style="width:135mm" }

## Raumansicht {: #raumansicht }

Oben steht im Klartext, was die Lüftung gerade tut und warum. Das Bild darunter zeigt den Raum im Schnitt: links draußen, in der
Mitte die Wand mit bis zu sechs Geräten, rechts das Zimmer.

- Der Luftstrom folgt den echten Werten jedes Geräts: Richtung, Temperatur (blau kalt, orange warm) und Lüfterstufe.
- *Wechsel in* zählt die Sekunden bis zum nächsten Richtungswechsel.
- Darunter stehen CO₂ im Raum, Wärmerückgewinnung, Temperatur der ankommenden Zuluft und Lüfterstufe. Kennzahlen ohne passenden
  Sensor entfallen.

## Aufbau {: #dashboard-aufbau .neue-seite }

| Bereich | Inhalt |
|---|---|
| Automatik-Status | was die Lüftung gerade tut und warum; darunter Hinweise wie Fenster offen, Urlaub oder [Alarme](#alarme) |
| [Raumansicht](#raumansicht) | animierter Luftstrom der Geräte im Raum und die wichtigsten Kennzahlen |
| Gerät & System | Name, Raum, Phase, Firmware und Updates, WLAN-Signal, letzter Neustart, Filter |
| Aktuelle Sensordaten | Außentemperatur und ihre Quelle, weitere Temperaturen, Drehzahl, Luftrichtung, Wirkungsgrad |
| Luftqualität | *Dieses Gerät*: eigene Messung. *Raum*: Werte, mit denen die Automatik rechnet |
| Verbundene Geräte | alle anderen Geräte des Raums, mit Link auf deren Dashboard |
| [Ereignisprotokoll](#ereignisprotokoll) | was zuletzt passiert ist, mit Uhrzeit |
| Verlauf | Diagramme live, über 6 oder 24 Stunden; [Download für Excel](#excel) |
| [Komfort-Assistent](#komfort-assistent) | erklärt alle erweiterten Einstellungen Schritt für Schritt |
| [Einstellungen übertragen](#einstellungen-uebertragen) | andere Geräte oder ganze Räume genauso einstellen |
| Einstellungen | zugeklappt; ein Klick auf die Überschrift öffnet sie |

Nur für die Diagramme braucht der Browser Internetzugang.

<div class="zwei" markdown="1">
<div markdown="1">

![Verbundene Geräte, Ereignisprotokoll und Verlauf.](documentation/screenshots/wrg-dashboard2.png){: style="width:84mm" }

</div>
<div markdown="1">

![Ansicht auf dem Smartphone.](documentation/screenshots/dashboard-phone.png){: style="width:41mm" }

</div>
</div>

## Ereignisprotokoll {: #ereignisprotokoll }

Das Protokoll zeigt die letzten **100 Ereignisse**: Gerätestart, Wechsel der Betriebsart, Grund der Automatik, Fenster, Urlaubsmodus,
Filterwechsel, Alarme, WLAN-Ausfall und Geräte des Raums, die ausfallen oder zurückkommen. Nach einem Neustart beginnt es neu.

## Messwerte für Excel herunterladen {: #excel }

*Excel herunterladen* bei *Graphen & Verlauf* speichert die Messwerte der letzten **24 Stunden** als `.xlsx`-Datei, mit einem Wert je
5 Minuten. Sie enthält auch Statistik, Ereignisse und Gerätedaten. Der Verlauf beginnt nach einem Neustart neu. Für längere Zeiträume
eignet sich Home Assistant.

## Komfort-Assistent {: #komfort-assistent .neue-seite }

*Assistent starten* führt durch alle erweiterten Einstellungen, zum Beispiel Lüfterstufen, Nachtbetrieb, Sommerkühlung und Urlaub. Jeder
Schritt erklärt eine Funktion, zeigt sie in einem Bild und enthält darunter die Einstellungen. *Speichern & weiter* übernimmt die Werte,
*Weiter* überspringt den Schritt. Über die Übersicht lässt sich jede Funktion direkt öffnen.

![Komfort-Assistent: Nachtbetrieb.](documentation/screenshots/comfort-wizard-night.png){: style="width:60mm" }

## Einstellungen übertragen {: #einstellungen-uebertragen .neue-seite }

*Andere Geräte* sucht alle VentoSync-Geräte im selben WLAN. Danach gibt es zwei Richtungen:

- **Übernehmen:** die Einstellungen eines anderen Geräts holen. Vorher zeigt eine Liste alte und neue Werte, einzelne lassen sich abwählen.
- **Übertragen:** die eigenen Einstellungen auf einzelne Geräte oder ganze Räume schicken. Der Haken bedeutet: gespeichert und geprüft.

*Erneut versuchen* wiederholt nicht erreichbare Geräte. *Rückgängig* stellt die alten Werte wieder her, solange das Fenster offen ist.
Die anderen Geräte sollten mindestens Firmware 1.10.0 haben. Betriebsart, Name, Raum, Geräte-ID, Phase, Lüftertyp und Schlüssel werden nie übertragen.
Die Übertragung ist in der Simulation geprüft, aber noch nicht zwischen echten Geräten.

![Einstellungen auf andere Räume übertragen.](documentation/screenshots/settings-transfer-6-progress.png){: style="width:84mm" }

## Einstellungen ändern {: #dashboard-einstellungen }

Eine Änderung ist erst gültig, wenn unten rechts **„Gespeichert“** erscheint. Bei „Nicht übernommen“ den Wert
prüfen und wiederholen. Einstellungen mit {{raumweit}} gelten sofort für alle Geräte des Raums.

Stockwerk, Raum, Geräte-ID, Phase und Lüftertyp stehen unter *Gerätekonfiguration*. Dort lässt sich auch der
[Einrichtungs-Assistent](#assistent) erneut starten, zum Beispiel nach dem Umzug in einen anderen Raum.

!!! vorsicht "VORSICHT: Zugriff im Netzwerk"
    Das Dashboard hat ab Werk **keine Anmeldung**. Jeder im selben Netzwerk kann die Lüftung bedienen. Die Geräte nicht aus dem
    Internet erreichbar machen und Gästen ein getrenntes Gäste-WLAN geben. In einer selbst gebauten Firmware lässt sich ein
    Login einschalten.
