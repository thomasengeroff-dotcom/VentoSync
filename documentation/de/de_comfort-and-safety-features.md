# 🌟 Komfort- & Sicherheitsfunktionen

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_comfort-and-safety-features.md)


Dieses Dokument beschreibt die erweiterten Steuerungs-, Komfort- und Schutzfunktionen von **VentoSync**.

---

## 📑 Inhaltsverzeichnis

- [📈 Phasen-Kontinuität & Dynamische Zyklusanpassung](#-phasen-kontinuität--dynamische-zyklusanpassung)
- [🌊 Sanftanlauf (Slew-Rate Limiter)](#-sanftanlauf-slew-rate-limiter)
- [⚙️ Virtuelle Drehzahlberechnung & Tachometer](#️-virtuelle-drehzahlberechnung--tachometer)
- [🚨 Lüfterüberwachung (AxiRev 126)](#-lüfterüberwachung-axirev-126)
- [🔔 Sensorausfall & Feuchte-Warnung](#-sensorausfall--feuchte-warnung)
- [🔄 Klartext-Richtungsanzeige](#-klartext-richtungsanzeige)
- [❄️ Frostschutz](#️-frostschutz)
- [🌴 Urlaubsmodus (Vacation Mode)](#-urlaubsmodus-vacation-mode)
- [🔒 Kindersicherung (Child Protection Mode)](#-kindersicherung-child-protection-mode)

---

## 📈 Phasen-Kontinuität & Dynamische Zyklusanpassung

In der Wärmerückgewinnung wechselt der Lüfter nach einer festen Zeit **pro Richtung** die Drehrichtung; diese hängt von der Stufe ab (70 s bei Stufe 1 → 50 s bei Stufe 10; z. B. Stufe 2 = 68 s, Stufe 6 = 59 s). Bei einem Stufenwechsel ändert sich diese Dauer.

Um ein abruptes Zurücksetzen oder ein vorzeitiges Umschalten der Drehrichtung zu verhindern, behält VentoSync die **relative Position innerhalb der aktuellen Richtung** bei und skaliert sie auf die neue Dauer:

$$\text{Neue verbleibende Zeit} = \text{Neue Dauer pro Richtung} \times \left(1 - \frac{\text{Verstrichene Zeit}}{\text{Alte Dauer pro Richtung}}\right)$$

* **Vorteil**: Der Lüfter setzt seine aktuelle Wärmespeicherungs- bzw. Wärmeabgabephase nahtlos fort, ohne den thermischen Regenerator aus dem Takt zu bringen. Der Master hält die Phasen aller Geräte des Raums synchron.

---

## 🌊 Sanftanlauf (Slew-Rate Limiter)

Zur Schonung der Motorelektronik und zur akustischen Optimierung werden alle Drehzahländerungen über einen Software-Slew-Rate-Limiter gefiltert.

* **Rampen-Geschwindigkeit**: **10 % der vollen Geschwindigkeit pro Sekunde** — beim Original-Lüfter ≈ 2,8 % PWM pro Sekunde, von Stufe 1 auf Stufe 10 in etwa 9 s.
* **Sanfte Richtungsumkehr**: Beim Richtungswechsel (Wärmerückgewinnung) sowie zu Beginn und am Ende jedes Stoßlüftungs-Durchgangs wird der Lüfter über eine sanfte 5-Sekunden-Brems- und Anlauframpe geführt.
* **Moduswechsel mitten in einer Phase** *(seit 1.1.10)*: Kehrt ein Moduswechsel die gewünschte Richtung um, bremst der Lüfter zuerst bis zum Stillstand ab und läuft dann in der neuen Richtung an (jeweils höchstens 5 s), statt sofort von voller Abluft auf volle Zuluft umzuschalten. Der Wechsel auf `Aus` stoppt den Lüfter sofort.
* **Vorteil**: Verhindert Stromspitzen auf der 12V-Schiene und eliminiert störende Lastwechselgeräusche im Wohnraum.

---

## ⚙️ Virtuelle Drehzahlberechnung & Tachometer

Nicht alle verbauten Lüfter verfügen über ein physisches Tachosignal (z. B. der 3-PIN ebm-papst 4412 F/2 GLL).

* **Virtuelle Berechnung**: Ohne Tachosignal (*Lüftertyp* `VentoMaxx Original`) schätzt VentoSync die Drehzahl als *Geschwindigkeitsanteil × 4200 RPM* (der Geschwindigkeitsanteil folgt der nichtlinearen Stufenkurve: Stufe 1 = 10 %, Stufe 6 = 50 %, Stufe 10 = 100 %), einschließlich der 5-s-Rampen.
* **Physisches Tachosignal**: Bei einem 4-PIN-Lüfter mit Tachoausgang werden die Impulse an GPIO20 (Hardware-Pulse-Counter) verwendet. Werte über 6000 RPM – Störimpulse an einem offenen Tacho-Eingang, z. B. ohne Lüfter oder mit 3-PIN-Lüfter – werden verworfen. Beim *Lüftertyp* `VentoMaxx Original` gilt dann die virtuelle Berechnung; beim `ebm-papst AxiRev 126` zählt **nur der Tacho**: 0 bei stehendem Rotor, *unbekannt* bei Störimpulsen, nie der virtuelle Wert. Der Wert dient der Anzeige und Diagnose — die Drehzahl wird nicht geregelt (kein Closed-Loop).
* **Entität**: `sensor.lufter_drehzahl` („Lüfter Drehzahl“), negativ bei Abluft.

---

## 🚨 Lüfterüberwachung (AxiRev 126)

*Seit 1.6.0, immer aktiv, sobald als Lüftertyp `ebm-papst AxiRev 126` gewählt ist.* Das Gerät vergleicht jede Sekunde die gemessene Drehzahl mit der Vorgabe und meldet einen Lüfter, der blockiert, defekt oder viel zu langsam ist.

| Befund | Bedingung | Meldung nach |
| :--- | :--- | :--- |
| **Steht still oder kein Drehzahlsignal** | unter 150 U/min, obwohl der Lüfter laufen soll | 60 s bewerteter Laufzeit, in der Wärmerückgewinnung also nach etwa 2 bis 3 Minuten |
| **Zu langsam** | unter 60 % der Vorgabe | 3 min bewerteter Laufzeit |
| **Wieder in Ordnung** | mindestens 60 % der Vorgabe | 2 min ohne schlechten Messwert |

* **Bewertete Laufzeit**: Rampen, die ersten 8 s nach jeder Änderung und Zeiten mit stehendem Lüfter (`Aus`, Pausen der `Stoßlüftung`, Fenstersperre) zählen nicht. Ein Lüfter, der nur in einer Richtung ausfällt, wird ebenfalls erkannt.
* **Home Assistant**: `binary_sensor.lufter_storung` („Lüfter Störung“, *Problem*) und `sensor.lufter_status` („Lüfter Status“) mit dem Befund im Klartext, z. B. `Zu langsam: 420 statt 893 U/min`.
* **Push-Nachricht**: Das Gerät meldet Störung und Entwarnung selbst über `notify.notify`, mit seinem *Gerätenamen* im Text. Dafür muss es in Home Assistant Aktionen ausführen dürfen: *Einstellungen → Geräte & Dienste → ESPHome → Gerät → Konfigurieren → „Erlaube dem Gerät, Home Assistant-Aktionen auszuführen“*. Für ein bestimmtes Handy eignet sich eine [eigene Automation](../ha-docs/docs/beispiele/automationen.md#lüfterstörung-melden).
* **Web-Dashboard**: roter Hinweis *Lüfter-Störung* ganz oben, der Befund in der Karte *Wartung* und ein Eintrag im *Ereignisprotokoll*. Das funktioniert auch ohne Home Assistant.
* **Master-LED**: blinkt [1x](de_control-panel-operation.md#-diagnose-blinkcodes-master-led), eine Stunde lang, danach nur noch nach einem Tastendruck.
* **Was das Gerät tut**: Es steuert den Lüfter weiter an. Der AxiRev schützt sich bei blockiertem Rotor selbst und versucht laufend, wieder anzulaufen. Ist das Hindernis weg, verschwindet die Meldung von allein.
* **Was tun?** Gerät ausschalten, Innenblende abnehmen, nach einem Gegenstand im Lüfterrad sehen. Dreht der Lüfter, obwohl er als stehend gemeldet wird, fehlt das Drehzahlsignal: weiße Ader an **TACH** prüfen.
* **Original-Lüfter**: Er hat kein Drehzahlsignal und kann nicht überwacht werden. `Lüfter Störung` bleibt *unbekannt*, `Lüfter Status` zeigt `Nicht überwacht (Lüfter ohne Drehzahlsignal)`.
* **Wind**: Der AxiRev regelt seine Drehzahl selbst. Wind kann den Luftstrom deshalb stark verringern, ohne dass die Drehzahl sinkt; die Überwachung erkennt das nicht. Sie meldet Wind nur, wenn er den Lüfter wirklich abbremst.

> Die Schwellen sind aus Datenblatt und Simulation abgeleitet und noch nicht an einem blockierten Lüfter geprüft. Sie stehen in `components/ventilation_logic/fan_monitor.h`.

---

## 🔔 Sensorausfall & Feuchte-Warnung

*Seit 1.6.0, nur in Varianten mit Sensorplatine (SCD43 oder SGP41 + SHT45).* Beide Meldungen gelten je Gerät. Sie ändern nichts an der Lüftung.

| Meldung | Bedingung | Ende |
| :--- | :--- | :--- |
| **CO2- bzw. VOC-Sensor ausgefallen** | seit 5 min kein gültiger Wert (im Betrieb etwa 7 min nach dem Ausfall) | sobald wieder ein Wert kommt |
| **Temperatur- und Feuchtesensor ausgefallen** | wie oben, für den SHT45 der SGP41-Platine | sobald wieder ein Wert kommt |
| **Hohe Luftfeuchtigkeit** | 2 Stunden lang ab der eingestellten Schwelle (ab Werk 70 %), unter 5 °C außen schon 5 Punkte früher | mehr als 3 Punkte unter der Schwelle |

* **Push-Nachricht**: Das Gerät schickt sie selbst über `notify.notify`, mit seinem *Gerätenamen* und einem Tipp, und meldet sich noch einmal, wenn alles wieder in Ordnung ist. Die nötige Freigabe in Home Assistant ist dieselbe wie bei der [Lüfterüberwachung](#-lüfterüberwachung-axirev-126). Die Feuchte-Warnung kommt höchstens einmal in 24 Stunden.
* **Tipp zur Feuchte**: Ist die Außenluft trockener, rät die Nachricht zur Smart-Automatik oder, wenn sie schon läuft, zu einer höheren Max. Stufe. Ist sie feuchter, rät sie zum Entfeuchter. Ohne `sensor.outdoor_humidity` oder Außentemperatur nennt sie nur den Messwert.
* **Einstellung**: `number.feuchte_warnung_ab` („Feuchte-Warnung ab“), 60–85 %, je Gerät, auch im Web-Dashboard unter *Smart-Automatik*.
* **Home Assistant**: `binary_sensor.hohe_luftfeuchtigkeit`, `binary_sensor.co2_sensor_storung` bzw. `binary_sensor.voc_sensor_storung` und `binary_sensor.temperatur_feuchtesensor_storung`.
* **Web-Dashboard**: Hinweis ganz oben und Eintrag im *Ereignisprotokoll*, auch ohne Home Assistant.
* **Master-LED**: Ein Sensorausfall blinkt [1x](de_control-panel-operation.md#-diagnose-blinkcodes-master-led). Hohe Feuchte blinkt nicht, sie ist kein Defekt.
* **Warum 2 Stunden?** Duschen und Kochen sollen keine Nachricht auslösen.
* **Grenzen**: Die Schwelle ist ein Kompromiss. Bei Kälte kann an schlecht gedämmten Wandstellen schon bei niedrigerer Raumfeuchte Schimmel entstehen.

---

## 🔄 Klartext-Richtungsanzeige

Für eine einfache Diagnose und Überwachung der ESP-NOW-Gruppensynchronisation stellt VentoSync eine Klartext-Sensor-Entität in Home Assistant bereit:

* `sensor.lufter_richtung` („Lüfter Richtung“):
  * 🟢 **„Zuluft (Rein)“**
  * 🔵 **„Abluft (Raus)“**
  * ⚫ **„Stillstand“**

---

## ❄️ Frostschutz

*Seit 1.3.0, immer aktiv, kein Schalter.* In der Wärmerückgewinnung wärmt der ständige Richtungswechsel den Keramikspeicher immer wieder auf. Läuft ein Gerät dagegen dauerhaft in eine Richtung, kühlt der Speicher auf der Zuluftseite nur noch aus, und Feuchtigkeit kann darin gefrieren. Deshalb greift die Firmware in den beiden Modi mit einer Richtung ein:

| Außentemperatur | `Durchlüften` | `Stoßlüftung` |
| :--- | :--- | :--- |
| ab 2 °C | eine Richtung, wie eingestellt | 15 min Lüften / 105 min Pause |
| **unter 2 °C** | läuft weiter, die Geräte tauschen **alle 15 min** die Richtung | unverändert (15 min) |
| **unter −10 °C** | Tausch **alle 8 min** | Durchgang auf **5 min** verkürzt, der 2-Stunden-Takt bleibt |

* **Paarweise**: Alle Geräte eines Raums tauschen gleichzeitig. Wo eben noch Außenluft hereinkam, strömt jetzt Raumluft hinaus und wärmt den Speicher auf, das Partnergerät übernimmt die Zuluft. Zu- und Abluft bleiben ausgeglichen. Der Tausch läuft über den normalen Sanftanlauf.
* **Zeitpunkt**: Gezählt wird ab der letzten Richtungsänderung. Wird es während eines langen `Durchlüften` kalt, tauschen die Geräte sofort, sobald die Zeit schon überschritten ist. Der `Durchlüften`-Timer läuft unverändert weiter.
* **Ende**: Eine Stufe endet 1 °C über ihrer Schwelle (3 °C bzw. −9 °C). Danach kehren die Geräte einmal in ihre eingestellte Richtung zurück und bleiben dort. Auch ein neu gewähltes `Durchlüften` beginnt immer in der eingestellten Richtung.
* **Einzelnes Gerät oder Partner nicht erreichbar**: Das Gerät tauscht allein zwischen Zuluft und Abluft. Ein einzelnes Gerät, das nur absaugt (Phase B), bleibt bei seiner Richtung, sein Speicher wird ohnehin von der Raumluft gewärmt.
* **Temperatur**: Es gilt die niedrigste Außentemperatur, die ein Gerät des Raums kennt. Mit `sensor.outdoor_temperature` in Home Assistant (seit 1.7.0, empfohlen) kennt sie jedes verbundene Gerät jederzeit, auch ohne NTC. Sonst misst sie der äußere NTC, aber nur in einem Gerät, das gerade Außenluft ansaugt; der letzte Wert gilt höchstens 30 min. In der Wärmerückgewinnung liest der NTC mehrere Grad zu warm. Ohne [Abgleich](de_heat-recovery-and-efficiency.md#außentemperatur-seit-170) erkennt das Gerät den Frost deshalb erst, wenn es beim `Durchlüften` ausgekühlt ist. **Ohne NTC (Varianten `nosensor`) und ohne Referenz gibt es keinen Frostschutz.**
* **Wer entscheidet**: das Gerät mit der niedrigsten ID im Raum, normalerweise der Master. Die anderen übernehmen seinen Zeitplan per ESP-NOW (seit Protokoll v17) und halten ihn auch ein, wenn einzelne Pakete verloren gehen.
* **Smart-Automatik**: Die Sommerkühlung wird unter 2 °C beendet bzw. nicht gestartet. Die [CO2-Intensivlüftung](de_smart-automatic-logic.md#10-co2-intensivlüftung-seit-140) *(1.4.0)* läuft weiter, die Geräte tauschen dabei die Richtung wie beim `Durchlüften`; `Automatik-Status` zeigt dann `CO2-Intensivlüftung … · Frostschutz: Richtungswechsel alle 15 min`. Sonst läuft die Automatik ohnehin in der Wärmerückgewinnung.
* **Meldung**: `Automatik-Status` zeigt z. B. `Frostschutz (-3,2 °C außen): Durchlüften wechselt alle 15 min die Richtung → Stufe 4` oder `Frostschutz (-12,0 °C außen): Stoßlüftung auf 5 min verkürzt → Stufe 1`, in Home Assistant und oben im Web-Dashboard (dort zusätzlich der Hinweis *Frostschutz aktiv*). `Automatik-Grund` wechselt auf `frostschutz`, und `Lüftung Ereignis` löst nach 30 s einmal mit diesem Typ aus.

> [!NOTE]
> Der Frostschutz ist mit Unit-Tests und simulierten Geräten geprüft, aber noch nicht bei echtem Frost.

---

## 🌴 Urlaubsmodus (Vacation Mode)

Der Urlaubsmodus ist ein konfigurierbarer Energiesparmodus für längere Abwesenheiten und wird über einen Home-Assistant-Toggle-Helper geschaltet (Standard `input_boolean.ventosync_vacation_mode`, Substitution `vacation_sensor_id`).

### Funktionsweise
1. **Aktivierung (raumweit)**: Der **Master** (Geräte-ID 1) jedes Raums sichert seinen aktuellen Betriebsmodus und seine Lüfterstufe und schaltet den Raum in den konfigurierten Urlaubsmodus (Standard: *Stoßlüftung auf Stufe 1*). Die übrigen Geräte übernehmen Modus und Stufe des Masters per ESP-NOW — sie schalten nicht selbst um, sodass kein Gerät versehentlich den Urlaubszustand als „vorherigen“ Zustand sichert.
2. **Wiederherstellung**: Beim Deaktivieren stellt der Master den gesicherten Modus und die Stufe für den ganzen Raum wieder her.
3. **Ohne erreichbaren Master** schaltet und stellt ein Gerät den Urlaubsmodus selbst her. Der Urlaubszustand wird dauerhaft gespeichert (`vacation_state`); ein Neustart oder ein wiederholter Auslöser während des Urlaubs überschreibt den gesicherten Zustand nie. Wird der Helper umgeschaltet, während ein Gerät aus ist, wirkt das nach dessen Neustart (seit 1.1.8).

> [!NOTE]
> Geräte, die sich beim Update auf 0.10.27 bereits im Urlaubsmodus befinden, kennen den laufenden Urlaub noch nicht: den Helper einmal aus- und wieder einschalten oder den Modus nach dem Urlaub manuell zurückstellen.

### Home Assistant Konfiguration
Die Parameter sind in den Geräteeinstellungen unter *Konfiguration* anpassbar — **raumweite** Einstellungen (seit 0.10.52): Eine Änderung an einem beliebigen Gerät wird an den ganzen Raum übertragen:

| Entität | Typ | Standard | Beschreibung |
| :--- | :--- | :--- | :--- |
| `select.urlaubsmodus_betriebsmodus` | Select | `Stoßlüftung` | Zielmodus während des Urlaubs |
| `number.urlaubsmodus_intensitat` | Number | `1` | Lüfterstufe (1–10) während des Urlaubs |

> [!TIP]
> Eine vollständige Anleitung zur raumweiten Steuerung über einen zentralen Home Assistant Toggle Helper findest du im **[Home Assistant Urlaubsmodus Setup Guide](de_vacation-mode-ha-setup.md)**.

---

## 🔒 Kindersicherung (Child Protection Mode)

Die Kindersicherung verhindert versehentliche oder unerwünschte Änderungen über die physischen Tasten am Lüftungsgerät. Sie gilt pro Gerät.

### Steuerung & Bedienung

* **Via Home Assistant**:
  * Entität: `switch.kindersicherung` (in der *Konfiguration* des Geräts).
  * Die Steuerung über Home Assistant und das Web-Dashboard bleibt **vollständig uneingeschränkt möglich**.

* **Am Gerät selbst**:
  * **Aktivieren / Deaktivieren**: Die **Modus-Taste** etwa **5 Sekunden** gedrückt halten (bestätigt nach 4,5 s durchgehendem Halten).
  * **Quittierung**: Die 8 Panel-LEDs (Power, beide Modus-LEDs, 5 Stufen-LEDs) blinken **2-mal** zur Bestätigung.

* **Feedback bei gesperrtem Tastendruck**:
  * Wird bei aktiver Sperre eine Taste gedrückt, wird die Eingabe ignoriert und die LEDs blinken **3-mal** als optischer Hinweis.

### Technische Absicherung
* Der Zustand wird im Flash-Speicher gespeichert (`child_lock_active`, `restore_value: true`) und bleibt nach Stromausfall, Neustart und OTA-Update erhalten (der HA-Schalter nutzt `restore_mode: DISABLED` und überschreibt den gespeicherten Zustand beim Booten nicht mehr — behoben in 0.10.27).
* Ein Combo-Cooldown (500 ms) unterdrückt ein veraltetes Tasten-Event direkt nach dem Umschalten.
