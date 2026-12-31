# Betriebsarten {: #betriebsarten }

| Betriebsart | Wofür | Lüfterstufe |
|---|---|---|
| **Smart-Automatik** | Alltag, empfohlen | regelt VentoSync |
| **Wärmerückgewinnung** | gleichmäßiges Lüften mit wenig Wärmeverlust | selbst gewählt |
| **Durchlüften** | schnell frische oder kühle Luft | selbst gewählt |
| **Stoßlüftung** | wenig genutzte Räume, Abwesenheit | selbst gewählt |
| **Aus** | Lüfter steht | keine |

## Smart-Automatik {: #ba-automatik }

VentoSync wählt die Stufe nach Luftqualität und Feuchte und lüftet mit Wärmerückgewinnung. Eine Mindeststufe läuft immer. Bei
anhaltend hohem CO₂-Wert lüftet sie zeitweise nur in eine Richtung, siehe [CO₂-Intensivlüftung](#co2-intensiv). Alle
Einzelheiten stehen im Kapitel [Smart-Automatik](#smart-automatik).

## Wärmerückgewinnung {: #ba-wrg }

Der Lüfter läuft auf fester Stufe und wechselt regelmäßig die Richtung. Je höher die Stufe, desto kürzer der Takt:

| Stufe | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|---|
| Sekunden je Richtung | 70 | 68 | 66 | 63 | 61 | 59 | 57 | 54 | 52 | 50 |

## Durchlüften {: #ba-durchlueften }

Jedes Gerät lüftet dauerhaft in eine Richtung: Phase A hinein, Phase B hinaus. So entsteht ein Luftzug durch den Raum.
Wärme wird dabei nicht zurückgewonnen.

Nach **30 Minuten** kehrt der Raum in die vorherige Betriebsart zurück, zum Beispiel in die Smart-Automatik. Betriebsarten, die
mit der Modus-Taste nur kurz übersprungen wurden, zählen dabei nicht. Die Dauer ist unter *Durchlüften Dauer (min)* einstellbar,
von 5 bis 120 Minuten. {{raumweit}}

**Dauerhaft durchlüften:** *Durchlüften Dauer (min)* auf **0** stellen. Der Raum lüftet dann ohne Zeitbegrenzung, bis eine andere
Betriebsart gewählt wird.

## Stoßlüftung {: #ba-stoss }

Die Geräte lüften **15 Minuten** in eine Richtung und pausieren dann **105 Minuten**. Beim nächsten Mal ist die
Richtung umgekehrt. Während der Pause steht der Lüfter, das ist keine Störung.
Bei Kälte greift beim Durchlüften und bei der Stoßlüftung der [Frostschutz](#frostschutz) ein.

## Aus {: #ba-aus }

Alle Lüfter des Raums stehen. Sensoren, WLAN und Web-Dashboard bleiben aktiv.

!!! vorsicht "VORSICHT: Feuchte und Schimmel"
    In der Betriebsart *Aus* wird nicht gelüftet. Für längere Abwesenheit besser den [Urlaubsmodus](#urlaubsmodus) oder die
    Stoßlüftung verwenden.
