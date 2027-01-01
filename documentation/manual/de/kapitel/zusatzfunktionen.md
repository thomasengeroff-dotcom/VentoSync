# Zusatzfunktionen {: #zusatzfunktionen }

| Funktion | Ab Werk | Braucht |
|---|---|---|
| [Kindersicherung](#kindersicherung) | aus | nichts |
| [NOx-Stoßlüftung](#nox) | aus | Sensorplatine SGP41 + SHT45 |
| [Fenstersperre](#fenstersperre) | aktiv, sobald ein Fenster gemeldet wird | Fensterkontakt und Home Assistant |
| [Klima-Koordination](#klima) | aus | Klimaanlage und Home Assistant |
| [Urlaubsmodus](#urlaubsmodus) | aus | Home Assistant |
| [Frostschutz](#frostschutz) | immer aktiv | Außentemperatur aus Home Assistant oder Temperaturfühler |
| [Abgleich der Außentemperatur](#aussentemperatur) | aus | Temperaturfühler; Home Assistant empfohlen |
| [Alarme und Meldungen](#alarme) | immer aktiv | je nach Meldung, für Push-Nachrichten Home Assistant |
| [Schutz vor Überhitzung](#hitze) | immer aktiv | nichts |

## Kindersicherung {: #kindersicherung }

Die Kindersicherung sperrt die Tasten **dieses Geräts**. Web-Dashboard und Home Assistant funktionieren weiter.

- **Ein- und ausschalten:** Modus-Taste etwa 5 Sekunden halten. Zur Bestätigung blinken die LEDs zweimal.
- Ein Tastendruck bei aktiver Sperre wird mit dreimaligem schnellen Blinken abgelehnt.
- Die Sperre bleibt nach einem Stromausfall erhalten.

## NOx-Stoßlüftung {: #nox }

Beim Kochen mit Gas oder bei Kerzen entstehen Stickoxide (NOx). Die Funktion lüftet dann in der Smart-Automatik den ganzen
Raum mit der Maximalstufe. {{raumweit}}

- **Start:** Der NOx-Index liegt 60 Sekunden lang über der *Schwelle* (ab Werk 20, einstellbar von 20 bis 100, je Gerät).
- **Ende:** Der Index liegt 10 Minuten lang unter der halben Schwelle, spätestens nach 60 Minuten.
- **Abbruch:** Sinkt der Index nicht, wenn Außenluft einströmt, ist die Außenluft selbst belastet. VentoSync bricht dann ab.

!!! gefahr "GEFAHR: Kein Gas- oder Rauchmelder"
    VentoSync warnt nicht vor Kohlenmonoxid, Gas oder Rauch und ersetzt keinen Melder.

## Fenstersperre {: #fenstersperre }

Meldet Home Assistant ein offenes Fenster, stoppen nach 5 Sekunden alle Lüfter des Raums. Sind alle Fenster geschlossen, läuft
die eingestellte Betriebsart weiter. Kommt 15 Minuten lang keine Meldung, gilt das Fenster als geschlossen. Die Lüftung kann
dadurch nie dauerhaft stehen bleiben.

Einzelne Geräte lassen sich mit *Fenstersperre ignorieren* ausnehmen. Einrichtung: [Fenster melden](#ha-fenster).

## Klima-Koordination {: #klima }

Läuft im Raum eine Klimaanlage, lüftet VentoSync in der Smart-Automatik weniger, damit gekühlte oder geheizte Luft im Raum
bleibt. Es regelt dann nur nach CO₂, begrenzt die Stufe und bleibt in der Wärmerückgewinnung. {{raumweit}}

| Einstellung | Werk | Bereich |
|---|---|---|
| Klima-Koordination | aus | ein, aus |
| CO₂ Grenzwert | 1200 ppm | 800 bis 1500 |
| Max Lüfterstufe | 3 | 1 bis 5 |
| CO₂ Notfallgrenze | 1500 ppm | 1200 bis 2000 |

Über der Notfallgrenze lüftet die Automatik normal, auch wenn die Klimaanlage läuft. Das gilt ebenso bei zu hoher Luftfeuchte
(ab 70 %, bis sie unter 65 % sinkt), sofern die Außenluft trockener ist. Etwa 2 Minuten nach dem Ausschalten der Klimaanlage
gilt wieder die normale Regelung. Einrichtung: [Klimaanlage melden](#ha-klima).

## Urlaubsmodus {: #urlaubsmodus }

Ein Schalter in Home Assistant versetzt alle Räume in den Urlaubsmodus. Ab Werk läuft dann die **Stoßlüftung auf Stufe 1**.
Betriebsart und Stufe sind unter *Urlaubsmodus* einstellbar. {{raumweit}} Nach dem Ausschalten stellt VentoSync die
vorherige Betriebsart und Stufe wieder her. Einrichtung: [Eingänge aus Home Assistant](#ha-eingaenge).

## Frostschutz {: #frostschutz }

Strömt kalte Luft lange in dieselbe Richtung, kühlt der Keramikspeicher aus, und Feuchte kann darin gefrieren. VentoSync greift
deshalb bei Kälte von selbst ein. In der Wärmerückgewinnung ist das nicht nötig, der ständige Richtungswechsel wärmt den Speicher.

| Außentemperatur | Durchlüften | Stoßlüftung |
|---|---|---|
| unter 2 °C | Geräte tauschen alle **15 Minuten** die Richtung | unverändert, 15 Minuten |
| unter −10 °C | Geräte tauschen alle **8 Minuten** die Richtung | verkürzt auf **5 Minuten** |

- Alle Geräte des Raums tauschen gleichzeitig. Ein Gerät ohne Partner wechselt allein zwischen Zuluft und Abluft.
- Die Sommerkühlung der Smart-Automatik läuft unter 2 °C nicht. Bei der [CO₂-Intensivlüftung](#co2-intensiv) tauschen die Geräte
  die Richtung wie beim Durchlüften.
- Es zählt die niedrigste Außentemperatur, die ein Gerät des Raums kennt.
- *Automatik-Status* und Web-Dashboard zeigen den Eingriff an. In Home Assistant löst zusätzlich das Ereignis *Lüftung Ereignis*
  mit dem Typ `frostschutz` aus.

!!! vorsicht "VORSICHT: Nur mit Außentemperatur"
    Kennt kein Gerät des Raums die Außentemperatur, gibt es **keinen Frostschutz**. Bei Frost dann die Wärmerückgewinnung oder die
    Smart-Automatik verwenden. Ohne [Abgleich](#aussentemperatur) misst der Fühler zu warm, und der Schutz greift später. Die Funktion ist in der Simulation geprüft, aber noch nicht bei echtem Frost.

## Außentemperatur abgleichen {: #aussentemperatur }

In der Wärmerückgewinnung misst der äußere Fühler **zu warm**, weil jede Abluftphase das Gerät aufheizt. An einem Gerät waren es
etwa 1 °C bei 12 °C Außentemperatur und etwa 8 °C bei 0 °C. Der Wert *Außentemperatur* gleicht das aus:

- **Mit Home Assistant (empfohlen):** Den Sensor `sensor.outdoor_temperature` anlegen, zum Beispiel aus dem Außenfühler der Heizung,
  siehe [Eingänge aus Home Assistant](#ha-eingaenge). Das Gerät verwendet diesen Wert und lernt dabei die Abweichung seines
  Fühlers. Fällt Home Assistant aus, korrigiert es den Fühler selbst.
- **Ohne Home Assistant:** An einem kalten Tag *Außenfühler Wärmeeinfluss* unter *Gerätekonfiguration* verstellen, bis die
  *Außentemperatur* zu einem Thermometer passt. Üblich sind 10 bis 45 %, der Wert 0 schaltet die Korrektur ab.

Woher der Wert kommt, zeigt *Quelle Außentemperatur* im Web-Dashboard. Frostschutz, Sommerkühlung, Entfeuchtung und Feuchte-Warnung
rechnen damit.

## Alarme und Meldungen {: #alarme .neue-seite }

| Meldung | Wann | Voraussetzung |
|---|---|---|
| **Lüfter-Störung** | Lüfter steht (nach etwa 2 bis 3 Minuten) oder läuft mit weniger als 60 % der Solldrehzahl | Lüfter [AxiRev 126](#axirev) |
| **Sensorausfall** | seit mindestens 5 Minuten keine Werte | Sensorplatine |
| **Hohe Luftfeuchtigkeit** | 2 Stunden lang ab 70 %, unter 5 °C Außentemperatur schon ab 65 % | Sensorplatine |
| **Überhitzung** | Platine ab 50 °C, oder ihr Temperatursensor ist ausgefallen, siehe [Schutz vor Überhitzung](#hitze) | keine |

- **Web-Dashboard:** Hinweis ganz oben. Lüfter, Sensoren und Feuchte stehen auch im [Ereignisprotokoll](#ereignisprotokoll).
- **Smartphone:** Home Assistant schickt eine Push-Nachricht und meldet auch die Entwarnung, siehe
  [Push-Nachrichten einrichten](#ha-push). Die Feuchte-Warnung kommt höchstens einmal in 24 Stunden.
- **Am Gerät:** Bei Lüfter und Sensor blinkt die Master-LED **1× lang**, bei Überhitzung **4× schnell**. Hohe Feuchte blinkt nicht.

Die Schwelle der Feuchte-Warnung heißt *Feuchte-Warnung ab* und ist je Gerät von 60 bis 85 % einstellbar. Die Meldungen zu Lüfter,
Sensor und Feuchte ändern nichts an der Lüftung und verschwinden von selbst, sobald alles in Ordnung ist.

**Lüfter-Störung beheben:** Gerät ausschalten und den Leitungsschutzschalter ausschalten. Blendendeckel abnehmen und nachsehen, ob
etwas im Lüfter steckt. Dahinterliegende Abdeckungen darf nur eine Elektrofachkraft öffnen. Dreht der Lüfter trotz der Meldung, die
weiße Ader am Anschluss TACHO prüfen lassen.

!!! hinweis "HINWEIS"
    Der Original-Lüfter meldet keine Drehzahl und wird **nicht überwacht**. Die Meldungen zu Lüfter, Sensor und Feuchte sind in der
    Simulation geprüft, aber noch nicht an echten Störungen.

## Schutz vor Überhitzung {: #hitze .neue-seite }

| Temperatur an der Platine | Verhalten |
|---|---|
| ab 50 °C | Warnung: Master-LED blinkt 4× schnell, bis die Temperatur unter 48 °C sinkt |
| ab 60 °C | Der Lüfter steht für mindestens 60 Minuten, bis die Temperatur unter 48 °C liegt; die Warnung blinkt weiter |

Liefert der Temperatursensor der Platine 5 Minuten lang keine Werte, wirkt dieser Schutz nicht. Dann kommt eine
[Push-Nachricht](#ha-push).

!!! vorsicht "VORSICHT"
    Stoppt ein Gerät wegen Hitze, die Ursache suchen: verdeckte Luftwege, direkte Sonne, eine Heizquelle oder ein Defekt.
    Tritt es erneut auf, Gerät stromlos machen und von einer Elektrofachkraft prüfen lassen.
