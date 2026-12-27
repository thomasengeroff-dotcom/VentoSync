# Web-Dashboard {: #dashboard }

Jedes Gerät hat eine eigene Bedienseite. Sie braucht nur einen Browser im selben Netzwerk, keine App und keine Cloud.

## Dashboard öffnen {: #dashboard-oeffnen }

- `http://<IP-Adresse des Geräts>/`, die Adresse steht in der Geräteliste des Routers
- `http://ventosync-xxxxxx.local/`, wobei `xxxxxx` die letzten sechs Stellen der MAC-Adresse sind
- in Home Assistant auf der Geräteseite über den Link *Besuchen*

<div class="zwei" markdown="1">
<div markdown="1">

![Raumansicht mit Luftstrom und Kennzahlen.](documentation/screenshots/wrg-dashboard1.png)

</div>
<div markdown="1">

![Verbundene Geräte, Ereignisprotokoll und Verlauf.](documentation/screenshots/wrg-dashboard2.png)

</div>
</div>

## Aufbau {: #dashboard-aufbau }

| Bereich | Inhalt |
|---|---|
| Automatik-Status | was die Lüftung gerade tut und warum; darunter Hinweise wie Fenster offen, Urlaub, Restzeit |
| Raumansicht | animierter Luftstrom aller Geräte des Raums, Zeit bis zum Richtungswechsel, die wichtigsten Kennzahlen |
| Gerät & System | Name, Raum, Phase, Firmware und Updates, WLAN-Signal, letzter Neustart, Filter |
| Aktuelle Sensordaten | Temperaturen, Drehzahl, Luftrichtung, Wirkungsgrad |
| Luftqualität | *Dieses Gerät*: eigene Messung. *Raum*: Werte, mit denen die Automatik rechnet |
| Verbundene Geräte | alle anderen Geräte des Raums, mit Link auf deren Dashboard |
| Ereignisprotokoll | die letzten 100 Ereignisse mit Uhrzeit, zum Beispiel Moduswechsel, Fenster offen, WLAN-Ausfall |
| Verlauf | Diagramme live, über 6 oder 24 Stunden; *Excel herunterladen* speichert die Messwerte als Datei |
| Einstellungen | zugeklappt; ein Klick auf die Überschrift öffnet sie |

Verlauf und Ereignisprotokoll beginnen nach jedem Neustart neu. Nur für die Diagramme braucht der Browser Internetzugang.

## Einstellungen ändern {: #dashboard-einstellungen }

Eine Änderung ist erst gültig, wenn unten rechts **„Gespeichert“** erscheint. Bei „Nicht übernommen“ den Wert
prüfen und wiederholen. Einstellungen mit {{raumweit}} gelten sofort für alle Geräte des Raums.

Stockwerk, Raum, Geräte-ID, Phase und Lüftertyp stehen unter *Gerätekonfiguration*. Dort lässt sich auch der
[Einrichtungs-Assistent](#assistent) erneut starten, zum Beispiel nach dem Umzug in einen anderen Raum.

!!! vorsicht "VORSICHT: Zugriff im Netzwerk"
    Das Dashboard hat ab Werk **keine Anmeldung**. Jeder im selben Netzwerk kann die Lüftung bedienen. Die Geräte nicht aus dem
    Internet erreichbar machen und Gästen ein getrenntes Gäste-WLAN geben. In einer selbst gebauten Firmware lässt sich ein
    Login einschalten.
