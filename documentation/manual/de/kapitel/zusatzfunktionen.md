# Zusatzfunktionen {: #zusatzfunktionen }

| Funktion | Ab Werk | Braucht |
|---|---|---|
| [Kindersicherung](#kindersicherung) | aus | nichts |
| [NOx-Stoßlüftung](#nox) | aus | Sensorplatine SGP41 + SHT45 |
| [Fenstersperre](#fenstersperre) | aktiv, sobald ein Fenster gemeldet wird | Fensterkontakt und Home Assistant |
| [Klima-Koordination](#klima) | aus | Klimaanlage und Home Assistant |
| [Urlaubsmodus](#urlaubsmodus) | aus | Home Assistant |
| [Frostschutz](#frostschutz) | immer aktiv | Temperaturfühler an mindestens einem Gerät des Raums |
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
- Es zählt die niedrigste Außentemperatur, die ein Gerät des Raums misst.
- *Automatik-Status* und Web-Dashboard zeigen den Eingriff an. In Home Assistant löst zusätzlich das Ereignis *Lüftung Ereignis*
  mit dem Typ `frostschutz` aus.

!!! vorsicht "VORSICHT: Nur mit Temperaturfühlern"
    Hat kein Gerät des Raums Temperaturfühler, gibt es **keinen Frostschutz**. Bei Frost dann die Wärmerückgewinnung oder die
    Smart-Automatik verwenden. Die Funktion ist in der Simulation geprüft, aber noch nicht bei echtem Frost.

## Schutz vor Überhitzung {: #hitze }

| Temperatur an der Platine | Verhalten |
|---|---|
| ab 50 °C | Warnung: Master-LED blinkt 4× schnell, bis die Temperatur unter 48 °C sinkt |
| ab 60 °C | Lüfter und Anzeigen schalten für 60 Minuten ab |

!!! vorsicht "VORSICHT"
    Schaltet ein Gerät wegen Hitze ab, die Ursache suchen: verdeckte Luftwege, direkte Sonne, eine Heizquelle oder ein Defekt.
    Tritt es erneut auf, Gerät stromlos machen und von einer Elektrofachkraft prüfen lassen.
