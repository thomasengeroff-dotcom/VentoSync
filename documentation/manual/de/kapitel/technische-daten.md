# Technische Daten {: #technische-daten }

## Steuerung {: #td-steuerung }

| Merkmal | Wert |
|---|---|
| Eingangsspannung | 100 bis 240 V AC, 50/60 Hz |
| Sicherung | 5 × 20 mm, 1,6 A träge, 250 V |
| Netzteil | Traco TMPS 10-112, 12 V, 10 W |
| Lüfterausgang | 12 V DC, PWM, Tachoeingang |
| Funkmodul | ESP32-C6, externe Antenne |
| WLAN | 2,4 GHz, mindestens WPA2 |
| Verbindung der Geräte | ESP-NOW, authentifiziert, bis zu 10 weitere Geräte je Raum |
| Sensoren auf der Platine | Luftdruck und Platinentemperatur (BMP390) |
| Sensorplatinen | SCD43 oder SGP41 + SHT45 |
| Temperaturfühler | 2 × NTC 10 kΩ |
| Schutzabschaltung | 60 °C an der Platine, mindestens 60 Minuten |
| Lizenz | GPL v3 |

## Leistungsaufnahme {: #td-leistung }

Gemessen am Netzanschluss mit einem Shelly-Messgerät, Original-Lüfter, gerundet:

| Stufe | 1 | 5 | 10 |
|---|---|---|---|
| Leistung | 2,7 bis 2,9 W | 3,2 bis 3,7 W | 5 bis 6 W |

## Luftmenge {: #td-luftmenge }

| Stufe | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|---|
| Original-Lüfter, m³/h | 17 | 18 | 20 | 21 | 22,5 | 24 | 29 | 34 | 38,5 | 43 |
| AxiRev 126, m³/h (geschätzt) | 17 | 19 | 21 | 23,5 | 26 | 29 | 32 | 35,5 | 39,5 | 44 |

Die Werte sind Rechenwerte der Firmware, keine Messung am eingebauten Gerät. Der Wirkungsgrad der Wärmerückgewinnung hängt vom Lüftungsgerät
ab; der Gerätehersteller nennt bis zu 85 %.
