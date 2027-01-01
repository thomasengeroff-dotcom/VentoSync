# Störungen beheben {: #stoerungen }

Die Blinkzeichen der Master-LED erklärt der Abschnitt [Meldungen der Master-LED](#master-led). Hilft keine Maßnahme, das Gerät neu
starten: Power-Taste länger als 10 Sekunden halten und loslassen.

## Lüfter und Anzeige {: #st-luefter }

| Problem | Mögliche Ursache | Abhilfe |
|---|---|---|
| Alle LEDs dunkel, Dashboard nicht erreichbar | kein Strom | Leitungsschutzschalter prüfen; Sicherung FH1 von einer Elektrofachkraft prüfen lassen |
| Lüfter steht, Master-LED blinkt 4× schnell | Schutzabschaltung wegen Hitze | mindestens 60 Minuten warten, Ursache suchen, siehe [Schutz vor Überhitzung](#hitze) |
| Lüfter steht, Anzeige normal | *Aus*, Pause der Stoßlüftung oder Fenstersperre | *Automatik-Status* im Dashboard lesen |
| Lüfter steht, Platine nur über USB versorgt | Lüfter braucht Netzspannung | normal, kein Fehler |
| Lüfter läuft zu schnell oder zu langsam | falscher Lüftertyp eingestellt | *Lüftertyp* unter *Gerätekonfiguration* prüfen |
| Luft strömt anders als angezeigt | Lüfter verkehrt herum eingebaut | Lüfter umdrehen, nicht die Phase ändern |
| Richtung wechselt beim Durchlüften, oder Stoßlüftung endet nach 5 Minuten | Frostschutz | normal bei Kälte, siehe [Frostschutz](#frostschutz) |
| Luft strömt in der Smart-Automatik lange in eine Richtung | CO₂-Intensivlüftung oder Sommerkühlung | normal, den Grund zeigt der *Automatik-Status*; siehe [CO₂-Intensivlüftung](#co2-intensiv) |
| Beide Geräte eines Paars blasen in dieselbe Richtung | gleiche Phase | ein Gerät auf A, eines auf B stellen |
| *Lüfter-Störung*, Master-LED blinkt 1× | Lüfter blockiert, defekt oder ohne Drehzahlsignal | siehe [Alarme und Meldungen](#alarme) |
| Tasten reagieren nicht, LEDs blinken 3× | Kindersicherung | Modus-Taste 5 Sekunden halten |
| Bedienfeld ganz ohne Funktion | Flachbandkabel nicht richtig in U8 | von einer Elektrofachkraft prüfen lassen |

## WLAN und Dashboard {: #st-wlan }

| Problem | Abhilfe |
|---|---|
| Hotspot erscheint nicht | Zwei Minuten warten. Das Gerät öffnet ihn nur, wenn es kein bekanntes WLAN findet. |
| WLAN wird nicht angenommen | Passwort, 2,4-GHz-Band und WPA2 prüfen. |
| Router oder WLAN-Passwort geändert | Das Gerät öffnet wieder den Hotspot. Schritte unter [WLAN verbinden](#wlan) wiederholen. |
| Schwaches Signal, Abbrüche | Antennenstecker und Lage der Antenne prüfen lassen; sie darf nicht auf Metall liegen. |
| Dashboard nicht erreichbar | IP-Adresse im Router nachsehen. Smartphone und Gerät müssen im selben Netz sein, nicht im Gäste-WLAN. |
| Diagramme fehlen | Der Browser braucht dafür Internetzugang. Alles andere funktioniert ohne. |
| Raumansicht bewegt sich nicht | Steht der Lüfter, steht auch die Luft im Bild. Sonst im Betriebssystem „Bewegung reduzieren“ ausschalten. |
| *Andere Geräte* findet ein Gerät nicht | Beide müssen im selben WLAN sein, nicht im Gäste-WLAN. Der Router darf Geräte nicht voneinander trennen („Client-Isolation“). |
| Home Assistant ohne Backup neu eingerichtet, Gerät lehnt ab | Im Web-Dashboard unter *Gerätekonfiguration* auf *Home-Assistant-Schlüssel zurücksetzen* klicken, dann neu einbinden. |

## Mehrere Geräte {: #st-raum }

| Problem | Abhilfe |
|---|---|
| Geräte finden sich nicht | Gleiche Stockwerk-ID und Raum-ID einstellen, beide mindestens 1. |
| | Gleiche Firmware-Version und gleichen [Raumschlüssel](#raumschluessel) verwenden. |
| | *ESP-NOW Discovery starten* unter *Gerätekonfiguration* drücken. |
| | Alle Geräte müssen im selben WLAN sein, damit sie denselben Funkkanal nutzen. |
| Geräte folgen einander nicht | Genau ein Gerät braucht die Geräte-ID 1, jede andere ID nur einmal vergeben. |
| Einstellung springt nach einiger Zeit zurück | Der Master war aus, als sie geändert wurde. Seine Werte gelten für den Raum. Master einschalten und die Änderung wiederholen. |
| Dashboard meldet ein Gerät mit anderem Raumschlüssel | Gehört es zum Raum, dort denselben [Raumschlüssel](#raumschluessel) eintragen. Sonst eine andere Raum-ID wählen. |
| Master-LED blinkt nach Ausbau eines Geräts | Die anderen Geräte vergessen es normalerweise von selbst. Blinkt die LED weiter, *ESP-NOW Peerprüfung* ausschalten. |

## Automatik und Messwerte {: #st-werte }

| Problem | Abhilfe |
|---|---|
| Automatik bleibt auf der Mindeststufe | Luft ist gut, oder es gibt im Raum keinen Sensorwert. Kachel *Luftqualität* prüfen. |
| Automatik bleibt nachts auf niedriger Stufe | Der [Nachtbetrieb](#nachtbetrieb) begrenzt sie. |
| Entfeuchtung startet nicht | `sensor.outdoor_humidity` fehlt in Home Assistant, oder die Außenluft ist feuchter. |
| Sommerkühlung startet nicht | Bedingungen unter [Sommerkühlung](#sommerkuehlung) prüfen. Ist der Master mit Home Assistant verbunden? |
| „CO2-Sensor ausgefallen“ oder „VOC-Sensor ausgefallen“, Master-LED blinkt 1× | Gerät neu starten. Bleibt die Meldung, die Sensorplatine von einer Elektrofachkraft prüfen lassen. Ohne Sensorplatine passt die Firmware-Variante nicht. |
| CO₂-Wert zeigt `--` | Falsche Firmware-Variante, oder die Sensorplatine hat keinen Kontakt. |
| Wirkungsgrad fehlt | Er erscheint nach der ersten vollständigen Zuluftphase und nur in Betrieb mit Wärmerückgewinnung. |
| Wirkungsgrad unplausibel | Fühler innen und außen vertauscht. Angezeigt wird der Mittelwert der letzten 5 Zuluftphasen, er kann etwas zu hoch sein. |
| Außentemperatur zu hoch | Der Fühler wird vom Gerät erwärmt, siehe [Außentemperatur abgleichen](#aussentemperatur). |
| Keine Push-Nachricht | Freigabe in Home Assistant fehlt, siehe [Push-Nachrichten einrichten](#ha-push). |
| Platinentemperatur viel höher als im Raum | normal, der Sensor sitzt neben dem Netzteil |

## Zurücksetzen {: #zuruecksetzen }

*Auf Standardwerte zurücksetzen* in Home Assistant setzt Stockwerk-ID, Raum-ID, Geräte-ID und Phase zurück. Danach startet der
Einrichtungs-Assistent wieder. WLAN-Daten, Lüftertyp und die übrigen Einstellungen bleiben erhalten.

## Fehler melden {: #fehler-melden }

Fehler lassen sich auf der Projektseite `github.com/thomasengeroff-dotcom/VentoSync` unter *Issues* melden. Hilfreich sind
Firmware-Version und Variante, die Ursache des letzten Neustarts (beides unter *Gerät & System*) und eine kurze Beschreibung.
Keine Passwörter oder Schlüssel mitschicken.
