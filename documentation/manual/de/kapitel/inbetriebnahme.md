# Inbetriebnahme {: #inbetriebnahme }

## WLAN verbinden {: #wlan }

Dieser Abschnitt entfällt, wenn das WLAN schon bei der Installation eingetragen wurde. Ein Gerät ohne WLAN-Daten öffnet
ein eigenes WLAN.

1. Etwa zwei Minuten nach dem Einschalten am Smartphone das WLAN **`ventosync Hotspot`** wählen.
2. Passwort: **`ventosync`**. Bei selbst gebauter Firmware gilt der Wert `appw` aus der `secrets.yaml`.
3. Es öffnet sich eine Seite. Falls nicht, im Browser `192.168.4.1` aufrufen.
4. Das eigene WLAN wählen und das Passwort eingeben.

Sobald das Gerät verbunden ist, leuchten alle LEDs etwa 3 Sekunden hell. Die WLAN-Daten bleiben gespeichert, auch
nach Updates. Danach dem Gerät im Router eine **feste IP-Adresse** geben.

!!! hinweis "HINWEIS"
    Bei mehreren Geräten nacheinander vorgehen, weil alle denselben Hotspot-Namen verwenden. Das WLAN muss WPA2
    unterstützen und im 2,4-GHz-Band senden.

## Räume planen {: #raeume }

Geräte mit gleicher **Stockwerk-ID** und **Raum-ID** bilden einen Raum. Sie laufen im selben Modus und Takt und teilen ihre
Sensorwerte direkt per Funk, ohne Router. Vor der Einrichtung am besten eine Liste anlegen:

| Raum | Stockwerk-ID | Raum-ID | Geräte-ID | Phase |
|---|---|---|---|---|
| Wohnzimmer, Gerät 1 | 1 | 2 | 1 (Master) | A |
| Wohnzimmer, Gerät 2 | 1 | 2 | 2 | B |
| Schlafzimmer, Gerät 1 | 2 | 1 | 1 (Master) | A |
| Schlafzimmer, Gerät 2 | 2 | 1 | 2 | B |

- Die Nummern beginnen bei **1**. Mit Stockwerk oder Raum 0 findet ein Gerät die anderen nicht.
- **Jeder Raum braucht genau ein Gerät mit der Geräte-ID 1.** Dieses Gerät ist der Master und gibt den Takt vor.
- Jede Geräte-ID darf im Raum nur einmal vorkommen.
- **Phase A** beginnt mit Zuluft (hinein), **Phase B** mit Abluft (hinaus). Ein Paar braucht je ein Gerät A und B. Bei
  mehr Geräten möglichst gleich viele A und B wählen. Bei einem Einzelgerät ist die Phase beliebig.

## Einrichtungs-Assistent {: #assistent }

Im Browser `http://<IP-Adresse des Geräts>/` öffnen. Auf einem neuen Gerät startet der Assistent von selbst. Mit dem Gerät
beginnen, das Master werden soll.

<div class="zwei" markdown="1">
<div markdown="1">

1. **Raum zuordnen:** Stockwerk-ID und Raum-ID eintragen, auf Wunsch einen [Raumschlüssel](#raumschluessel).
2. **Gerät im Raum:** Der Assistent sucht 8 Sekunden lang nach anderen Geräten und schlägt Geräte-ID und Phase vor.
   Hier auch den **Lüftertyp** wählen und auf Wunsch einen Namen vergeben.
3. **Betrieb und Smart-Automatik:** Betriebsart, Lüfterstufen und Grenzwerte. Die Werkseinstellungen passen für den Anfang.
   Ist ein anderes Gerät schon eingestellt, übernimmt *Von anderem Gerät übernehmen* dessen Werte.
4. **Weitere Funktionen:** Nachtbetrieb, Klima-Koordination, NOx-Stoßlüftung, Urlaubsmodus, Kindersicherung.
5. **Fertig:** Die Zusammenfassung prüfen.

Werte mit **RAUMWEIT** gelten für alle Geräte des Raums. Werte mit **PRÜFEN** gelten nur für dieses Gerät.

</div>
<div markdown="1">

![Schritt 2 des Assistenten: Geräte-ID und Phase.](documentation/screenshots/setup-wizard-2-device.png)

</div>
</div>

## Raumschlüssel {: #raumschluessel }

Der Raumschlüssel verhindert, dass sich ein fremdes VentoSync in der Nähe mit gleicher Stockwerk- und Raum-ID dem Raum
anschließt, zum Beispiel in der Nachbarwohnung. Er ist freiwillig, in Mehrfamilienhäusern aber zu empfehlen.

1. Am ersten Gerät im Assistenten auf *Erzeugen* klicken oder einen eigenen Schlüssel mit 12 bis 32 Zeichen eintragen.
2. Den Schlüssel **notieren**. Er wird später nicht mehr angezeigt.
3. An allen weiteren Geräten des Raums **denselben** Schlüssel eintragen. Bis dahin ignorieren sich die Geräte.

Nachträglich geht das unter *Gerätekonfiguration* im Web-Dashboard. Der Schlüssel bleibt bei Updates erhalten.

## Funktion prüfen {: #pruefen .neue-seite }

1. In der Smart-Automatik **pulsiert** die linke Modus-LED langsam.
2. Ein Blatt Papier vor den Luftauslass halten: Die Luftrichtung wechselt etwa jede Minute, dazwischen läuft der Lüfter kurz aus.
3. Bei einem Paar bläst ein Gerät hinein, während das andere hinaus bläst.
4. Im Web-Dashboard erscheinen unter *Verbundene Geräte* alle Geräte des Raums.
5. An einem Gerät die Stufe ändern. Alle Geräte des Raums leuchten auf und übernehmen sie.

!!! hinweis "Luftrichtung stimmt nicht mit der Anzeige überein"
    Bläst ein Gerät hinaus, obwohl das Dashboard *Zuluft (Rein)* anzeigt, ist der Lüfter verkehrt herum eingebaut. Den
    Lüfter umdrehen und nicht die Phase ändern, sonst stimmen Anzeige und Temperaturmessung nicht. Gerät vorher spannungsfrei schalten.
