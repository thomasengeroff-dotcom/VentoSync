# Produktbeschreibung {: #produkt }

VentoSync ist eine Steuerung zum Nachrüsten für dezentrale Lüftungsgeräte mit Wärmerückgewinnung. Sie ersetzt die
Originalplatine. Gehäuse, Keramikspeicher, Lüfter, Filter und Bedienfeld bleiben erhalten.

## Funktionsprinzip {: #prinzip }

Der Lüfter wechselt regelmäßig die Richtung. Warme Abluft heizt den Keramikspeicher auf. Danach strömt frische Außenluft
durch den warmen Speicher in den Raum. Zwei Geräte arbeiten im Gegentakt, damit gleich viel Luft hinein- wie hinausströmt.

{{figur:gegentakt|Zwei Geräte im Gegentakt. Nach etwa einer Minute wechseln beide gleichzeitig die Richtung.}}

## Was VentoSync kann {: #funktionen }

| Funktion | Voraussetzung |
|---|---|
| Fünf Betriebsarten, zehn Lüfterstufen, Nachtbetrieb | keine |
| Regelung nach CO₂, CO₂-Intensivlüftung | Sensorplatine SCD43 oder SGP41 + SHT45 in einem Gerät des Raums |
| Regelung nach Luftfeuchte | Sensorplatine und Außenfeuchte aus Home Assistant |
| Sommerkühlung | Temperaturwerte und Freigabe aus Home Assistant |
| Abstimmung mehrerer Geräte per Funk | gleiche Stockwerk-ID und Raum-ID |
| Web-Dashboard mit Komfort-Assistent, Excel-Download und Updates, Einstellungen auf andere Geräte übertragen | WLAN |
| Messung der Wärmerückgewinnung | zwei Temperaturfühler |
| Frostschutz | Temperaturfühler oder Home Assistant |
| Alarme für Lüfter, Sensoren und Feuchte | Lüfter AxiRev 126, Sensorplatine |
| NOx-Stoßlüftung | Sensorplatine SGP41 + SHT45 |
| Fenstersperre, Klima-Koordination, Urlaubsmodus | Home Assistant |

Ohne WLAN funktionieren Bedienfeld, Betriebsarten und die Abstimmung der Geräte weiter. Fällt das WLAN aus,
verbindet sich das Gerät von selbst wieder, sobald es zurück ist.

## Sensorplatinen im Vergleich {: #sensorplatinen }

| | SCD43 | SGP41 + SHT45 |
|---|---|---|
| Misst | CO₂, Temperatur, Feuchte | VOC-Index, NOx-Index, Temperatur, Feuchte |
| Geeignet für | Schlaf-, Wohn- und Arbeitszimmer | Küche, Bad, Räume mit Gerüchen |
| Reagiert auf | anwesende Personen | Kochen, Gerüche, Reinigungsmittel, Verbrennung |
| Besonderheit | echter CO₂-Wert in ppm | Bezug sind die letzten 24 Stunden; an gleichbleibende Belastung gewöhnt sich der Index |

![Sensorplatine SCD43 am Rand der Platine v2.0.](EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43.jpg){: style="width:105mm" }
