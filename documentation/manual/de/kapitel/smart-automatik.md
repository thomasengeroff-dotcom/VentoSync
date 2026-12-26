# Smart-Automatik {: #smart-automatik }

Die Smart-Automatik misst laufend die Raumluft und stellt die Lüfterstufe danach ein. Bei mehreren Geräten zählt der
**höchste Bedarf im Raum**. Eine Sensorplatine in einem Gerät genügt also für alle Geräte dieses Raums.

## So wird geregelt {: #regelung }

1. **Grundlüftung:** Solange die Luft gut ist, läuft die eingestellte Mindeststufe.
2. **CO₂:** Steigt der Wert über den Grenzwert, erhöht VentoSync die Stufe nach und nach. CO₂ hat Vorrang vor der Feuchte.
3. **Feuchte:** Steigt die Luftfeuchte über den Grenzwert, wird stärker gelüftet, aber nur wenn die Außenluft trockener ist.
4. **Obergrenze:** Die Automatik geht nicht über die eingestellte Maximalstufe.

Die Stufe ändert sich alle 10 Sekunden um höchstens eine Stufe. Bei schlechter Luft dauert es bewusst einige Zeit, bis eine
höhere Stufe erreicht ist. So bleibt die Lüftung unauffällig.

Ohne Sensorplatine im ganzen Raum läuft die Automatik dauerhaft auf der Mindeststufe.

## Einstellungen {: #automatik-einstellungen }

Alle Werte sind {{raumweit}} und stehen im Web-Dashboard und in Home Assistant.

| Einstellung | Werk | Bereich | Bedeutung |
|---|---|---|---|
| CO₂ Grenzwert | 1000 ppm | 400 bis 2000 | ab hier wird stärker gelüftet |
| Feuchte Grenzwert | 60 % | 40 bis 100 | ab hier wird entfeuchtet; 100 % schaltet die Funktion praktisch ab |
| Min Lüfterstufe | 2 | 1 bis 3 | Grundlüftung |
| Max Lüfterstufe | 7 | 5 bis 10 | Obergrenze, zum Beispiel wegen des Geräuschs |
| Übersteuerung Dauer | 60 min | 30 bis 300 | wie lange eine selbst gewählte Stufe gilt |
| Sommerkühlung Schwelle | 22 °C | 18 bis 30 | ab dieser Raumtemperatur wird gekühlt |

| Raum | Empfehlung für den Anfang |
|---|---|
| Schlafzimmer | Max Lüfterstufe 5 |
| Wohnzimmer, Büro | Max Lüfterstufe 7 bis 8 |

## Stufe vorübergehend selbst wählen {: #uebersteuerung .neue-seite }

Wer in der Smart-Automatik die Stufe ändert, übersteuert die Automatik für den ganzen Raum. Das geht mit der Stufen-Taste, im
Web-Dashboard und in Home Assistant. Nach **60 Minuten** regelt die Automatik wieder selbst. Ein Wechsel der Betriebsart beendet
die Übersteuerung sofort. Bei sehr schlechter Luft darf die Automatik trotzdem stärker lüften.

## Sommerkühlung {: #sommerkuehlung }

An warmen Tagen mit kühler Außenluft wechselt die Automatik von der Wärmerückgewinnung in das Durchlüften und kühlt so
den Raum. Das geschieht nur, wenn alle Bedingungen erfüllt sind:

- In Home Assistant ist der *Sommerbetrieb* eingeschaltet, siehe [Eingänge aus Home Assistant](#ha-eingaenge).
- Der Raum ist wärmer als die *Sommerkühlung Schwelle*.
- Die Außenluft ist mindestens 1,5 °C kühler als der Raum.
- Die Klimaanlage läuft nicht.

Der **Master** entscheidet für den ganzen Raum. Er muss deshalb mit Home Assistant verbunden sein.

## Luftwerte verstehen {: #luftwerte }

| CO₂-Wert | Bewertung im Dashboard |
|---|---|
| bis 600 ppm | Ausgezeichnet |
| bis 800 ppm | Gut |
| bis 1000 ppm | Mäßig |
| bis 1200 ppm | Erhöht |
| bis 1400 ppm | Schlecht |
| über 1400 ppm | Inakzeptabel |

!!! hinweis "Sensorplatine SGP41 + SHT45"
    Diese Platine misst kein CO₂. VentoSync berechnet aus dem VOC-Index ein **CO₂-Äquivalent** für die Regelung. Ein
    VOC-Index von 100 ist der Normalzustand und entspricht 600 ppm, ein Index von 200 entspricht 1000 ppm.

## Warum läuft der Lüfter gerade so {: #automatik-status }

Der *Automatik-Status* im Web-Dashboard und in Home Assistant nennt den Grund im Klartext, zum Beispiel
„CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5“, „Pausiert: Fenster offen“ oder „CO2-Sensor ausgefallen → Stufe 2“.
