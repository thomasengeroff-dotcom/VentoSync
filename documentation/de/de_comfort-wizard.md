# 🛋️ Komfort-Assistent: alle Funktionen einfach einstellen

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_comfort-wizard.md)

**VentoSync kann viel. Der Komfort-Assistent sorgt dafür, dass du davon nur das Einfache siehst:** eine Funktion nach der anderen, kurz erklärt, mit einem Bild und den passenden Reglern darunter. Vorwissen brauchst du nicht. Es gibt ihn seit Version 1.9.0 auf dem Web-Dashboard jedes Geräts.

<p align="center">
  <img src="../screenshots/comfort-wizard-overview.png" alt="Übersicht aller Funktionen" width="32%" />
  <img src="../screenshots/comfort-wizard-night.png" alt="Nachtbetrieb mit Tagesverlauf" width="32%" />
  <img src="../screenshots/comfort-wizard-summer.png" alt="Sommerkühlung als Ablauf" width="32%" />
</p>

## So einfach geht es

1. Im Browser `http://<geräte-ip>/` öffnen und auf der Kachel **Komfort-Assistent** auf **Assistent starten** tippen.
2. Lesen, was die Funktion bringt, und die Regler verschieben. **Das Bild ändert sich sofort mit**, so siehst du die Wirkung, bevor du etwas speicherst.
3. **Speichern & weiter** übernimmt die Werte. Was dir egal ist, überspringst du mit **Weiter**.

Falsch machen kannst du wenig: Alles hat sinnvolle Standardwerte, ein Tipp auf *Standard* holt sie zurück, und vor dem Verwerfen von Änderungen fragt der Assistent nach.

**So ist jede Maske aufgebaut**

| Teil | Was du siehst |
| :--- | :--- |
| Ein Satz | wofür die Funktion gut ist |
| Erklärung | wie sie arbeitet, ohne Fachbegriffe |
| Bild | Diagramm oder Ablauf mit deinen Werten, oft auch mit dem aktuellen Messwert |
| Einstellungen | Regler und Schalter mit Empfehlung und Standardwert |
| Hinweis | erscheint nur, wenn die Funktion gerade nicht wirkt, zum Beispiel weil ein Sensor fehlt |

**RAUMWEIT** gilt für alle Geräte des Raums, du stellst es nur einmal ein. **NUR DIESES GERÄT** stellst du auf jedem Gerät einzeln ein.

Die Bilder auf dieser Seite zeigen ein simuliertes Gerät mit SGP41-Board. Einige Funktionen sind dort zur Anschauung eingeschaltet.

## Alle Funktionen

| Bereich | Funktionen |
| :--- | :--- |
| Luft nach Bedarf | [Lüfterstufen](#lüfterstufen) · [Frische Luft nach CO2](#frische-luft-nach-co2) · [Schutz vor Feuchte](#schutz-vor-feuchte) · [CO2-Intensivlüftung](#co2-intensivlüftung) · [NOx-Stoßlüftung](#nox-stoßlüftung) |
| Ruhe und Bedienung | [Nachtbetrieb](#nachtbetrieb) · [Stufe von Hand wählen](#stufe-von-hand-wählen) · [Mehr Luft bei Anwesenheit](#mehr-luft-bei-anwesenheit) · [Durchlüften mit Timer](#durchlüften-mit-timer) · [Kindersicherung](#kindersicherung) · [Helligkeit der Anzeigen](#helligkeit-der-anzeigen) |
| Sommer, Klima und Fenster | [Sommerkühlung](#sommerkühlung) · [Klima-Koordination](#klima-koordination) · [Fenstersperre](#fenstersperre) |
| Abwesenheit | [Urlaubsmodus](#urlaubsmodus) |

## Luft nach Bedarf

### Lüfterstufen

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-levels.png" alt="Maske Lüfterstufen" width="100%" /></td>
<td valign="top">

**Lege fest, wie leise und wie kräftig die Smart-Automatik lüften darf.**

Die Automatik wählt die Stufe selbst und bleibt immer zwischen den beiden Grenzen. Im Bild siehst du, welche Stufen sie nutzen darf und welche gerade läuft.

**Einstellungen**

- **Min. Stufe:** 1 bis 3, Standard 2
- **Max. Stufe:** 5 bis 10, Standard 7

Mehr dazu: [Smart-Automatik](de_smart-automatic-logic.md)

</td>
</tr>
</table>

### Frische Luft nach CO2

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-co2.png" alt="Maske Frische Luft nach CO2" width="100%" /></td>
<td valign="top">

**Ab diesem CO2-Wert lüftet die Automatik stärker.**

Je höher der Wert und je länger er zu hoch ist, desto stärker wird gelüftet. Danach regelt die Automatik wieder herunter. Die Kurve zeigt, bei welchem Wert welche Stufe läuft.

**Einstellungen**

- **CO2-Grenzwert:** 400 bis 2000 ppm, Standard 1000 ppm

**Dafür nötig:** Ein Sensorboard im Raum (SCD43 oder SGP41).

Mehr dazu: [CO2-Regelung](de_co2-control.md)

</td>
</tr>
</table>

### Schutz vor Feuchte

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-humidity.png" alt="Maske Schutz vor Feuchte" width="100%" /></td>
<td valign="top">

**Wird die Luft zu feucht, lüftet die Automatik stärker und beugt so Schimmel vor.**

Sie prüft vorher, ob die Außenluft trockener ist, denn an schwülen Tagen würde Lüften den Raum nur feuchter machen. Bleibt es 2 Stunden lang sehr feucht, bekommst du eine Warnung.

**Einstellungen**

- **Feuchte-Grenzwert:** 40 bis 100 %, Standard 60 %
- **Warnung ab:** 60 bis 85 %, Standard 70 % (nur dieses Gerät)

**Dafür nötig:** Ein Sensorboard; für den Vergleich mit draußen die Außenluftfeuchte aus Home Assistant.

Mehr dazu: [Feuchtemanagement](de_humidity-management.md)

</td>
</tr>
</table>

### CO2-Intensivlüftung

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-co2-boost.png" alt="Maske CO2-Intensivlüftung" width="100%" /></td>
<td valign="top">

**Hilft, wenn viele Menschen im Raum sind und normales Lüften nicht reicht.**

Bleibt der CO2-Wert 15 Minuten über dem Startwert, obwohl der Lüfter schon kräftig läuft, strömt die Luft in eine Richtung durch den Raum. Beim Zielwert oder nach der Höchstdauer läuft wieder die Wärmerückgewinnung.

**Einstellungen**

- **Startwert:** 1000 bis 2000 ppm, Standard 1200 ppm
- **Zielwert:** 600 bis 950 ppm, Standard 800 ppm
- **Höchstdauer:** 30 bis 120 min, Standard 60 min

**Dafür nötig:** Ein Sensorboard im Raum.

Mehr dazu: [CO2-Intensivlüftung](de_smart-automatic-logic.md#10-co2-intensivlüftung-seit-140)

</td>
</tr>
</table>

### NOx-Stoßlüftung

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-nox-boost.png" alt="Maske NOx-Stoßlüftung" width="100%" /></td>
<td valign="top">

**Lüftet kurz und kräftig, wenn Verbrennungsgase in der Luft sind.**

Gasherd, Kamin und Kerzen erzeugen Stickoxide. Erkennt der Sensor sie, lüftet der ganze Raum mit der Max. Stufe, höchstens 60 Minuten. Kommen die Gase von draußen, bricht die Lüftung ab.

**Einstellungen**

- **NOx-Stoßlüftung:** an oder aus, Standard aus
- **Schwelle:** Index 20 bis 100, Standard 20 (nur dieses Gerät)

**Dafür nötig:** Das SGP41 + SHT45-Board. Ohne dieses Board fehlt der Schritt.

Mehr dazu: [NOx-Stoßlüftung](de_smart-automatic-logic.md#8-nox-stoßlüftung-sgp41--sht45-board-seit-01038)

</td>
</tr>
</table>

## Ruhe und Bedienung

### Nachtbetrieb

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-night.png" alt="Maske Nachtbetrieb" width="100%" /></td>
<td valign="top">

**Nachts bleibt die Lüftung leise, auch wenn die Automatik mehr lüften möchte.**

Zwischen Beginn und Ende läuft sie höchstens mit der eingestellten Stufe. Nur ab 2000 ppm CO2 darf sie stärker lüften, bis der Wert auf 1700 ppm gefallen ist. Im Bild siehst du den Verlauf von Mittag bis Mittag, mit und ohne Nachtbetrieb.

**Einstellungen**

- **Nachtbetrieb:** an oder aus, Standard aus
- **Beginn und Ende:** Standard 22:00 bis 06:00 Uhr
- **Höchste Stufe in der Nacht:** 1 bis 5, Standard 3

Mehr dazu: [Nachtbetrieb](de_smart-automatic-logic.md#11-nachtbetrieb-seit-180)

</td>
</tr>
</table>

### Stufe von Hand wählen

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-manual-level.png" alt="Maske Stufe von Hand wählen" width="100%" /></td>
<td valign="top">

**Wie lange deine eigene Stufe gilt, bevor die Automatik wieder übernimmt.**

Wählst du am Gerät, im Browser oder in Home Assistant eine Stufe, richtet sich der ganze Raum danach. Nach dieser Zeit regelt die Automatik von selbst weiter, du musst nichts zurückstellen.

**Einstellungen**

- **Dauer:** 30 bis 300 min, Standard 60 min

Mehr dazu: [Stufen-Übersteuerung](de_smart-automatic-logic.md#7-stufen-übersteuerung-stufen-taste)

</td>
</tr>
</table>

### Mehr Luft bei Anwesenheit

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-presence.png" alt="Maske Mehr Luft bei Anwesenheit" width="100%" /></td>
<td valign="top">

**In den Betriebsarten ohne Automatik lüftet der Raum stärker oder leiser, solange jemand da ist.**

Ein Pluswert bringt mehr frische Luft, ein Minuswert mehr Ruhe. Die Smart-Automatik nutzt die Anpassung nicht, sie erkennt Menschen schon am CO2-Wert.

**Einstellungen**

- **Anpassung:** −5 bis +5 Stufen, Standard 0 (aus)

**Dafür nötig:** Mindestens ein Gerät im Raum mit Radar-Sensor.

Mehr dazu: [Bedienung & Einstellungen](de_control-and-settings.md)

</td>
</tr>
</table>

### Durchlüften mit Timer

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-cross-ventilation.png" alt="Maske Durchlüften mit Timer" width="100%" /></td>
<td valign="top">

**Wie lange ein Durchlüften läuft, das du von Hand startest.**

Die Luft strömt in eine Richtung durch den Raum. Nach Ablauf kehrt der Raum von selbst in die Betriebsart zurück, die vorher lief.

**Einstellungen**

- **Dauer:** 0 bis 120 min, Standard 30 min, 0 = ohne Zeitbegrenzung

Mehr dazu: [Betriebsmodi](de_operating-modes.md)

</td>
</tr>
</table>

### Kindersicherung

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-child-lock.png" alt="Maske Kindersicherung" width="100%" /></td>
<td valign="top">

**Sperrt die Tasten am Gerät, damit niemand die Lüftung aus Versehen verstellt.**

Browser und Home Assistant bedienen das Gerät weiterhin. Am Gerät schaltest du die Sperre um, indem du die Modus-Taste 5 Sekunden gedrückt hältst.

**Einstellungen**

- **Tasten sperren:** an oder aus, Standard aus (nur dieses Gerät)

Mehr dazu: [Kindersicherung](de_child-lock-implementation.md)

</td>
</tr>
</table>

### Helligkeit der Anzeigen

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-led-brightness.png" alt="Maske Helligkeit der Anzeigen" width="100%" /></td>
<td valign="top">

**Wie hell die Anzeigen am Gerät höchstens leuchten.**

Die Leuchten am Bedienfeld zeigen Stufe und Betriebsart. Im Schlafzimmer stört das Licht schnell, im Flur darf es heller sein. Der Schritt ist seit Version 1.10.0 dabei.

**Einstellungen**

- **Helligkeit:** 5 bis 100 %, Standard 80 % (raumweit)

</td>
</tr>
</table>

## Sommer, Klima und Fenster

### Sommerkühlung

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-summer.png" alt="Maske Sommerkühlung" width="100%" /></td>
<td valign="top">

**Holt an warmen Tagen kühle Nachtluft in den Raum.**

Ist es innen zu warm und draußen mindestens 1,5 °C kühler, lässt die Automatik die Wärmerückgewinnung weg. Der Ablauf zeigt live, welche Bedingungen gerade erfüllt sind.

**Einstellungen**

- **Kühlen ab einer Raumtemperatur von:** 18 bis 30 °C, Standard 22 °C

**Dafür nötig:** Home Assistant mit `binary_sensor.sommerbetrieb`.

Mehr dazu: [Sommerkühlung](de_smart-automatic-logic.md#4-sommerkühlung-bypass-simulation)

</td>
</tr>
</table>

### Klima-Koordination

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-climate.png" alt="Maske Klima-Koordination" width="100%" /></td>
<td valign="top">

**Läuft die Klimaanlage, lüftet die Automatik sparsamer, damit die kühle Luft im Raum bleibt.**

Dann gelten ein höherer CO2-Grenzwert und eine niedrigere Max. Stufe. Bei sehr schlechter Luft oder Schimmelgefahr hebt die Automatik diese Grenzen auf.

**Einstellungen**

- **Klima-Koordination:** an oder aus, Standard aus
- **CO2-Grenzwert:** 800 bis 1500 ppm, Standard 1200 ppm
- **Max. Stufe:** 1 bis 5, Standard 3
- **Volle Lüftung wieder ab:** 1200 bis 2000 ppm, Standard 1500 ppm

**Dafür nötig:** Home Assistant mit der Aktion `set_ac_active`.

Mehr dazu: [Klima-Koordination](de_smart-climate-control.md)

</td>
</tr>
</table>

### Fenstersperre

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-window.png" alt="Maske Fenstersperre" width="100%" /></td>
<td valign="top">

**Ist ein Fenster offen, macht die Lüftung Pause.**

Nach 5 Sekunden stoppen die Lüfter und laufen weiter, sobald das Fenster geschlossen ist. Einzelne Geräte kannst du davon ausnehmen.

**Einstellungen**

- **Bei diesem Gerät ignorieren:** an oder aus, Standard aus (nur dieses Gerät)

**Dafür nötig:** Home Assistant mit Fensterkontakt und der Aktion `set_window_open`.

Mehr dazu: [Fenstersperre einrichten](de_window-guard-ha-setup.md)

</td>
</tr>
</table>

## Abwesenheit

### Urlaubsmodus

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-vacation.png" alt="Maske Urlaubsmodus" width="100%" /></td>
<td valign="top">

**Im Urlaub läuft die Lüftung sparsam und schützt trotzdem vor Feuchte.**

Der ganze Raum wechselt in die gewählte Betriebsart. Nach dem Urlaub laufen Betriebsart und Stufe wieder wie vorher.

**Einstellungen**

- **Betriebsart im Urlaub:** Standard Stoßlüftung
- **Lüfterstufe im Urlaub:** 1 bis 10, Standard 1

**Dafür nötig:** Home Assistant mit `input_boolean.ventosync_vacation_mode`.

Mehr dazu: [Urlaubsmodus einrichten](de_vacation-mode-ha-setup.md)

</td>
</tr>
</table>

## Zum Schluss: alles auf einen Blick

<p align="center">
  <img src="../screenshots/comfort-wizard-summary.png" alt="Zusammenfassung mit allen Funktionen" width="42%" />
</p>

Die letzte Maske zeigt, was jetzt eingestellt ist. Ein Tipp auf eine Funktion führt direkt dorthin zurück. Diese Übersicht erreichst du auch in jedem Schritt über **Übersicht**.

## Gut zu wissen

- Der Assistent startet nie von selbst und ändert nichts, was du nicht speicherst.
- Er zeigt nur Funktionen, die dein Gerät hat.
- Die Funktionen von *Luft nach Bedarf*, der Nachtbetrieb, die eigene Stufe, die Sommerkühlung und die Klima-Koordination wirken in der **Smart-Automatik**. Läuft der Raum anders, kannst du im Assistenten mit einem Tipp umschalten.
- Dieselben Werte findest du weiterhin unter *Einstellungen* auf dem Dashboard und in Home Assistant.
- Raum, Geräte-ID und Phase gehören zur Ersteinrichtung und stehen im [Einrichtungs-Assistenten](de_local-web-dashboard.md#-einrichtungs-assistent-01056).
