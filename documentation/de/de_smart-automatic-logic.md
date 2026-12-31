# 🤖 Smart-Automatik Modus (Auto-Logik)

[![Language: EN](https://img.shields.io/badge/Language-EN-blue.svg)](../en/en_smart-automatic-logic.md)

Der **Smart-Automatik Modus** ist das „Gehirn“ von VentoSync. Er bietet eine vollautonome, sensorgesteuerte Lüftungsregelung, die für Raumluftqualität, Energieeffizienz und Komfort optimiert ist. Dieses Dokument beschreibt die technische Implementierung und die Entscheidungslogik hinter diesem Modus.

---

## 🏗️ Architektur & Dateistruktur

Die Logik ist über mehrere Schichten verteilt, um Wartbarkeit und hohe Performance auf dem ESP32-C6 zu gewährleisten.

| Komponente | Datei | Verantwortung |
| :--- | :--- | :--- |
| **Hauptschleife** | [`logic_automation.yaml`](../../packages/actuators/logic_automation.yaml) | Stößt den Auswertezyklus alle 10 Sekunden an. Ruft `evaluate_auto_mode()` auf. |
| **Kernlogik (C++)** | [`auto_mode.h`](../../components/helpers/auto_mode.h) | Die „Engine“. Implementiert Mathematik, Sensorfusion und Modus-Umschaltlogik. |
| **PID-Regler** | [`logic_pid.yaml`](../../packages/actuators/logic_pid.yaml) | Definiert die internen CO2- und Feuchte-PID-Klimaregler und deren Dummy-Ausgänge. |
| **Klimasensoren** | [`sensors_climate.yaml`](../../packages/sensors/sensors_climate.yaml) | Definiert den effektiven CO2-Wert (SCD43 → SGP41-VOC-CO2-Äquivalent) und die CO2-Bewertung. |
| **UI & Schwellwerte** | [`ui_controls.yaml`](../../packages/ui/ui_controls.yaml) | Stellt Home Assistant Entitäten für die Laufzeitkonfiguration bereit (Grenzwerte, Sollwerte). |
| **Globaler Status** | [`globals.h`](../../components/helpers/globals.h) | Geteilte Zeiger und Variablen, auf die sowohl YAML als auch C++ zugreifen können. |

---

## 🔄 Logik-Ablauf: Der 10-Sekunden-Entscheidungszyklus

Alle 10 Sekunden führt die Funktion `evaluate_auto_mode()` folgenden Prozess aus:

```mermaid
graph TD
    Start([10s Intervall-Trigger]) --> Flags[Raum-Flags auffrischen: Klima / Fenster / Präsenz]
    Flags --> Sync[Sensorfusion: lokal -. Peer -. gehaltener Messwert]
    Sync --> HVAC{Klima-Koordination:<br/>Klimaanlage aktiv?}

    subgraph Mode_Management [Modus-Entscheidung]
    HVAC -- Ja --> ModeRec[Zielmodus: WÄRMERÜCKGEWINNUNG erzwungen]
    HVAC -- Nein --> Season{Sommerbetrieb aktiv?}
    Season -- Nein --> ModeRec
    Season -- Ja --> Cooling{Innen > Schwelle & Außen kühler?}
    Cooling -- Nein --> ModeRec
    Cooling -- Ja --> Guard{Beide Temperaturen<br/>noch messbar?}
    Guard -- Nein --> ModeRec
    Guard -- Ja --> ModeVent[Zielmodus: DURCHLÜFTEN]
    end

    ModeVent --> Demand[Kombinierten PID-Bedarf berechnen]
    ModeRec --> Demand

    subgraph Demand_Logic [Bedarfsberechnung]
    Demand --> CO2[CO2-PID evaluieren]
    Demand --> Hum[Feuchte-PID evaluieren]
    CO2 -- "Bedarf >= 0.01" --> Priority[CO2-Priorität: Kontrolle übernehmen]
    CO2 -- "Bedarf < 0.005" --> Balanced[Freigabe: CO2 und Feuchte ausgleichen]
    CO2 -- "0.005 bis 0.01" --> Hold[Hysteresis-Hold: Zustand halten]
    Priority --> Fuse
    Balanced --> Fuse
    Hold --> Fuse[Raumfusion: Maximum aus lokalem und frischem Peer-Bedarf]
    end

    Fuse --> Holdoff{Moduswechsel-<br/>Holdoff aktiv?}
    Holdoff -- Ja --> Zero[Bedarf = 0, Broadcast NaN]
    Holdoff -- Nein --> NaNChk{Bedarf ist NaN?}
    NaNChk -- Ja --> HoldState([Letzten Zustand halten, Abbruch])
    Zero --> Master{Bin ich Master?}
    NaNChk -- Nein --> Master

    subgraph Level_Commit [Stufen-Festlegung]
    Master -- Ja --> CalcLevel[Stufe aus Bedarf + Hysterese berechnen]
    Master -- Nein --> Follow[Diskrete Stufe des Masters übernehmen]
    CalcLevel --> Clamp[Auf das lokale Stufenfenster begrenzen]
    Clamp --> Ramp
    Follow --> Ramp[Sanfte Rampe: max. +/- 1 pro 10s]
    end

    Ramp --> Final([PWM anwenden & Peers benachrichtigen])
```

---

## 🧪 Detaillierte Logik-Komponenten

### 1. Sensorfusion & Fallbacks
Das System gewährleistet Stabilität, selbst wenn ein lokaler Sensor ausfällt.
- **CO2-Fallback-Kette** (im Template-Sensor `effective_co2`): Lokaler SCD43 → lokales SGP41-VOC-CO2-Äquivalent (`sgp41`-Varianten) → Letzten bekannten Wert halten (bis zu 5 min) → NaN.
- **Temperatur-Fallback-Kette** (in `auto_mode.h`, `get_effective_temperatures()`): Lokales Sensorboard (SCD43 / SHT45) → Phasengekoppelte NTC-Werte → **frische Peer-Daten über ESP-NOW** → **letzte eigene gültige Messung** (`HeldReading`, bis zu 30 min) → NaN.
- **Phasengekoppelte NTC-Sensoren**: Die NTC-Sensoren sind fest im Luftkanal verbaut, die Zuordnung ändert sich also nie: `temp_zuluft` ist der Außensensor, `temp_abluft` der Innensensor. Ein Phase-Lock-Filter in `climate.h` lässt jeden NTC nur in der Lüftungsphase publizieren, in der er tatsächlich in seinem eigenen Luftstrom liegt (Innen-NTC bei Abluft, Außen-NTC bei Zuluft), und friert ihn andernfalls auf dem letzten Wert ein.
  - Bei **Wärmerückgewinnung** wechselt die Richtung alle 50–70 s, beide Sensoren werden also innerhalb eines Zyklus aufgefrischt und beide Werte genutzt.
  - Bei **Durchlüften** (Sommer-Bypass) wechselt die Richtung nicht mehr, ein NTC erhält also keinen neuen Wert: Er bleibt eingefroren und wird nach etwa 2–3 min `unbekannt` (`ntc_timeout`, 120 s). Der eingefrorene Wert wird bewusst **weder verwendet noch gesendet** — die obige Fusionskette füllt die Lücke, und `guard_summer_bypass()` (siehe Abschnitt 4) kehrt zur Wärmerückgewinnung zurück, wenn das nicht gelingt.
- **Raumweites CO2 und Feuchte**: Für die Schutzmechanismen der Klima-Koordination wird nicht der lokale Sensor allein herangezogen, sondern der **raumweite Worst Case** — der höchste CO2-Wert (`get_room_max_co2()`) und die höchste relative Feuchte (feuchteste Stelle) aus lokalem Sensor und allen frischen Peers.

### 2. Feuchtemanagement (Enthalpie-Logik)
VentoSync verhindert Feuchteeintrag an schwülen Sommertagen oder bei Regenwetter.
- **Wissenschaftliche Grundlage**: Die Logik nutzt die **Magnus-Formel** zur Berechnung der **Absoluten Feuchte ($g/m^3$)**.
- **Schutzbedingung (Guard Condition)**: Entfeuchtung via PID ist nur zulässig, wenn:
  $$Absolute\_Feuchte_{Außen} < Absolute\_Feuchte_{Innen}$$
  Dies stellt sicher, dass die Lüftung tatsächlich Wasser aus dem Gebäude abführt, anstatt Feuchtigkeit von außen hineinzuziehen.
- **Voraussetzung**: `sensor.outdoor_humidity` aus Home Assistant. Ohne diesen Wert wird der Feuchtebedarf ignoriert — siehe [📄 Feuchte-Management](de_humidity-management.md).

### 3. Dual-PID Prioritätssteuerung
Zwei unabhängige PID-Regler laufen im Hintergrund (definiert in [`logic_pid.yaml`](../../packages/actuators/logic_pid.yaml)):
1. **PID CO2**: Zielwert: 1000 ppm (konfigurierbar).
2. **PID Feuchte**: Zielwert: 60% rH (konfigurierbar).

**Konfliktlösung (Hysterese)**:
- **CO2 Grab**: Übersteigt der CO2-Bedarf **1%**, übernimmt CO2 die Prioritätskontrolle der Hysterese-State-Machine.
- **CO2 Release**: Erst wenn der CO2-Bedarf unter **0.5%** fällt, wird die Kontrolle an den Feuchte-PID übergeben.
- **Hold**: Zwischen 0.5% und 1% wird der aktuelle Zustand gehalten (kein Umschalten), um Oszillationen zu verhindern.
- **Priorität mit Boost**: Auch während CO2 Priorität hat, gilt als effektiver Bedarf `max(CO2, Feuchte)` — die Feuchte kann die Lüfterstufe über die CO2-Anforderung anheben, sie jedoch nicht absenken. Das garantiert sowohl Luftqualität als auch Feuchteschutz.

**Raumweite Bedarfsfusion**:
Das obige Ergebnis ist der Bedarf der **lokalen** Sensoren. Darüber hinaus übernimmt jedes Gerät den höchsten Bedarf, den ein frischer Peer meldet: `effektiver Bedarf = max(lokal, höchster frischer Peer-Bedarf)` (`ventosync::room::room_max_peer_demand()`, Frische `max(5 min, zwei Heartbeats)`).

- Peers berechnen ihren Wert mit ihrem vollständigen CO2- **und** Feuchte-PID inklusive Integralanteil, Prioritätshysterese und Enthalpie-Schutz — ein Master **ohne eigene Sensoren** regelt den Raum dadurch exakt wie das Sensorgerät.
- Jedes Gerät sendet **ausschließlich seinen eigenen lokalen Sensorbedarf** (`local_pid_demand`), nie das fusionierte Ergebnis, und `NaN`, wenn es keinen eigenen Sensor hat. Würde ein fusionierter Wert erneut gesendet, könnten sich zwei Geräte gegenseitig auf einer hohen Stufe festhalten (Rückkopplung, CHANGELOG 0.10.21).
- Während des Moduswechsel-Holdoffs (siehe unten) sendet das Gerät ebenfalls `NaN`, weil sein eigener PID-Ausgang noch nicht vertrauenswürdig ist.

**Moduswechsel-Holdoff**:
Direkt nach dem Umschalten **in** die Smart-Automatik sind die PID-Ausgänge noch einige Zyklen lang veraltet (der Proportionalanteil des Reglers überschreibt die von `system_lifecycle.h` auf null gesetzten Werte). Für `MODE_SWITCH_HOLDOFF_MS` (15 s) wird der Bedarf deshalb auf `0` gezwungen, sodass die Automatik zuerst die Mindeststufe ansteuert, statt auf einen veralteten Bedarf zu springen.

**Gar keine Daten**: Liefern weder die lokalen Sensoren noch ein Peer einen Wert, läuft der Lüfter auf der **Mindeststufe** (`Smart-Automatik Min Lüfterstufe`): Der CO2-PID gibt ohne Sensorwert `0` aus, also „kein Bedarf“. Nur wenn der Bedarf selbst `NaN` wäre, bräche der Zyklus ohne Änderung der Stufe ab (Sicherheitsnetz). Hat das Gerät ein Sensorboard, dessen CO2- bzw. VOC-Sensor ausgefallen ist, zeigt der Status seit 1.1.9 `CO2-Sensor ausgefallen → Stufe 2` (Schlüssel `keine_daten`) statt `Grundlüftung`; in Räumen ohne Sensorboard bleibt es bei `Grundlüftung`.

### 4. Sommerkühlung (Bypass-Simulation)
Da dezentrale Geräte bauartbedingt keine mechanische Bypass-Klappe besitzen, simuliert die Logik einen Bypass durch Deaktivierung des Reversierzyklus.
- **Bedingung**: Raumtemperatur > Schwelle (Slider, Standard 22°C) UND Außentemperatur < (Raum - 1.5°C) UND HA „Sommerbetrieb“ ist AKTIV UND keine aktive Klimaanlage (Klima-Koordination).
- **Freigabe**: „Sommerbetrieb“ AUS, oder Außen ≥ Raum − 0,5°C, oder Raum < Schwelle − 0,5°C.
- **Aktion**: Wechsel in `MODE_VENTILATION` (Durchlüften / unidirektionaler Luftstrom, ohne Timer).
- **Raumweit** *(seit 1.1.10)*: Der Master entscheidet, Slaves übernehmen seinen Modus (`ventosync::auto_level::master_mode()`). Um ein Grad abweichende Temperaturen oder ein fehlender „Sommerbetrieb“ an einem Gerät teilen den Raum nicht mehr. Nur ein Slave ohne erreichbaren Master (15 min) entscheidet selbst. „Sommerbetrieb“ muss deshalb beim Master ankommen.
- **Innentemperatur**: Sensorboard an H2 (SCD43 oder SHT45), sonst der Innen-NTC, sonst ein Peer bzw. der letzte Messwert (≤ 30 min). Der BMP390 auf der Hauptplatine wird nie verwendet — er misst die Platine bzw. das Netzteil (10–15 K über dem Raum; bis 0.11.0 hielt er den Bypass dauerhaft an).
- **Temperaturen**: Bei unidirektionalem Luftstrom ist nur der NTC im eigenen Luftstrom messbar (ansaugend: außen, ausblasend: innen). Der andere Wert kommt von einem Peer, sonst aus der letzten eigenen Messung (≤ 30 min); fehlt er weiterhin, kehrt `guard_summer_bypass()` in die Wärmerückgewinnung zurück und sperrt den Wiedereintritt 5 min lang (`ventosync::summer::REMEASURE_MS`) zum Nachmessen.
- **Vorteil**: Zieht kühle Nachtluft effizient ein, ohne sie im Keramik-Wärmespeicher aufzuheizen.

### 5. Master/Slave-Synchronisierung (Raum-Autorität)
Um zu verhindern, dass verschiedene Lüfter im selben Raum mit unterschiedlichen Drehzahlen laufen (was Druckungleichgewichte erzeugt), nutzt das System eine **Autoritätsregel**:
- **Master (ID=1)**: Berechnet die diskrete Zielstufe (1–10) aus dem Raumbedarf (lokal + fusionierter Peer-Bedarf) über `VentilationLogic::calculate_auto_target_level()`.
- **Slaves (ID > 1)**: Übernehmen die diskrete Stufe des Masters, statt sie aus dem eigenen Bedarf zu berechnen. Der Master hat das Stufenfenster des Raums bereits angewendet und sendet jede Stufenänderung sofort. Liegt seine Stufe über der Obergrenze der Klima-Koordination, hat er diese aufgehoben (Gesundheitsnotfall), und der Slave hält seine eigene Obergrenze nicht dagegen *(seit 1.1.10)*.
- **Master offline**: Kam innerhalb von `PEER_TIMEOUT_MS` (15 min) kein Paket von Gerät ID 1, berechnet der Slave die Stufe wieder selbst aus dem Bedarf, damit der Raum weiter geregelt wird.
- **Soft-Ramping**: Alle Geräte wenden einen maximalen Übergang von **+/- 1 Stufe pro 10 Sekunden** an (±2 im Zyklus direkt nach einem Moduswechsel), für leise und motorschonende Drehzahländerungen. Ein schrumpfendes Fenster — etwa die Obergrenze der Klima-Koordination — wird deshalb mit einer Stufe pro Zyklus angefahren, nicht in einem Sprung.

---

### 6. Klima-Koordination (Smart Climate Control)
Ein optionaler Modifikator, der zu Beginn jedes 10-Sekunden-Zyklus ausgewertet wird (`auto_mode::evaluate_hvac_coordination()`). Solange der raumweite Schalter `Klima-Koordination` an ist **und** Home Assistant die Klimaanlage als aktiv meldet (API-Action `set_ac_active`, raumweit geteilt), läuft der Zyklus mit eingeschränktem Profil:
- **Reine CO2-Regelung**: Die Feuchte-PID-Anforderung wird ignoriert, der CO2-PID-Sollwert wird auf `hvac_co2_threshold` (Standard 1200 ppm) umgeschaltet und in jedem Zyklus erneut gesetzt.
- **Stufenfenster**: `[1, hvac_max_fan_level]` (Standard 1–3) ersetzt `automatik_min/max_fan_level`.
- **Modus-Sperre**: `determine_auto_operating_mode()` liefert immer Wärmerückgewinnung — kein Sommer-Bypass bei laufender Klimaanlage.
- **Gesundheitsschutz**: Ein CO2-Notfall (≥ `hvac_emergency_co2`, Freigabe ≤ `hvac_co2_threshold`) und ein Schimmelschutz (≥ 70 % rH bei trockenerer Außenluft, Freigabe ≤ 65 %) stellen die normalen Grenzen und den Dual-PID wieder her. Beide werden mit dem **raumweiten Worst Case** gespeist (höchster CO2-Wert / höchste rH aus lokalem Sensor und allen frischen Peers), sodass die schlechteste Luft im Raum entscheidet. Meldet kein Gerät im Raum einen CO2-Wert, wird gar nicht gedrosselt.
- **Entprellung**: „Klima aus" muss 120 s anhalten, bevor die Einschränkungen aufgehoben werden; die Rückkehr erfolgt mit der Standardrampe von ±1 Stufe pro Zyklus.

Details, Zustandsautomat und HA-Einrichtung: [📄 Intelligente Klimaanlagen-Koordination](de_smart-climate-control.md).

### 7. Stufen-Übersteuerung (Stufen-Taste)
Ein Druck auf die **Stufen-Taste (+)** (kurz oder gedrückt halten) in der Smart-Automatik — oder eine Stufenänderung in Home Assistant (Slider `Lüfter Intensität`, Geschwindigkeit der Fan-Entität) bzw. im Web-Dashboard (seit 0.10.35, `set_fan_intensity_user()`) — startet eine **raumweite Übersteuerung** für die eingestellte Dauer (`Smart-Automatik: Übersteuerung Dauer`, 30–300 min, Standard 60; raumweite Einstellung, per ESP-NOW synchronisiert wie die Min/Max-Stufen; wirkt ab der nächsten Übersteuerung) (`ventosync::auto_override`, `components/ventilation_logic/level_override.h`), statt dass die Automatik die Stufe sofort wieder zurückregelt:
- **Zielstufe**: Die gewählte Stufe ersetzt die berechnete — auch auf Slaves (sonst würde ein Slave bis zum nächsten Heartbeat auf die alte Master-Stufe zurückgezogen). Das Automatik-Fenster `[min, max]` gilt für die Übersteuerung **nicht**.
- **Sicherheit hat Vorrang** (`resolve_level()`): Die Obergrenze der Klima-Koordination begrenzt die Übersteuerung. Bei einem Gesundheitsnotfall darf die Automatik höher lüften (Maximum aus Übersteuerung und Automatik-Stufe): CO2-Notfall bzw. Schimmelschutz der Klima-Koordination oder der eigene CO2-Wächter der Übersteuerung (`Co2Guard`: raumweiter Max-CO2 ≥ `hvac_emergency_co2`, Freigabe ≤ `auto_co2_threshold`), der auch ohne Klima-Koordination greift.
- **Raumweit (Protokoll v12)**: `auto_override_level` + `auto_override_remaining_s` (+ Einstellung `auto_override_duration_min`) in jedem Paket. `MSG_STATE` eines beliebigen Geräts wird vollständig übernommen (inkl. „keine Übersteuerung“); der Master-Heartbeat und die Status-Antwort beim Booten starten bzw. synchronisieren eine Übersteuerung nur, beenden sie aber nie — ein neu gestartetes Gerät kann die Übersteuerung des Raums so nicht abbrechen.
- **Beenden** *(seit 1.1.10)*: Nach einem ausdrücklichen Ende können Heartbeats die Übersteuerung 5 s lang nicht wieder starten (`RESTART_BLOCK_MS`). Vorher konnte die Antwort des Masters auf den Start nach dem Ende eintreffen und sie auf einem Gerät neu starten.
- **Countdown**: Jedes Gerät zählt mit seiner eigenen Uhr herunter; eine Übernahme startet den Countdown nie neu (Abweichungen > 5 s werden nachgezogen). Nach Ablauf regelt die Automatik mit der normalen Rampe (±1 Stufe pro Zyklus) von der Übersteuerungsstufe aus weiter.
- **Ende**: Ablauf, Moduswechsel (`cycle_operating_mode()`, auch erneutes Wählen der Smart-Automatik) oder Verlassen der Smart-Automatik. Die Übersteuerung liegt nur im RAM.
- **Anzeige**: `LED_WRG` pulsiert schnell (Effekt `Automatik Override`); HA-Sensor `Automatik-Übersteuerung Restzeit` (min, 0 = Automatik regelt, bei jeder Änderung sofort veröffentlicht); Hinweis im Web-Dashboard unter dem Stufen-Slider (`/state`-Schlüssel `auto_override_min`).
- **Keine Übersteuerung**: Interne Stufenänderungen (Wiederherstellung nach dem Urlaubsmodus über `set_fan_intensity_slider()`) starten nie eine.

### 8. NOx-Stoßlüftung (SGP41 + SHT45 Board, seit 0.10.38)
In Räumen mit Gasherd, Kamin oder anderen Verbrennungsgeräten erhöht der NOx-Index des SGP41 (`sgp41`-Varianten) die Lüftung raumweit für begrenzte Zeit (`ventosync::nox`, `components/ventilation_logic/nox_boost.h`):
- **Nur in der Smart-Automatik** und nur, solange der raumweite Schalter **`NOx-Stoßlüftung`** an ist (Standard **aus**, per ESP-NOW synchronisiert wie `Klima-Koordination`).
- **Start**: NOx-Index ≥ **`NOx-Stoßlüftung: Schwelle`** (HA-Zahl, 20–100, Standard 20, pro Gerät mit SGP41) für **60 s**.
- **Stoßlüftung**: Der Raumbedarf wird auf 100 % gesetzt → die Automatik fährt (±1 Stufe pro Zyklus) bis `Smart-Automatik Max Lüfterstufe`.
- **Ende**: Index **10 min** lang unter der halben Schwelle (Nachlauf); Obergrenze **60 min**.
- **Außenluft-Test**: Während die Stoßlüftung läuft, muss jede Zuluftphase des SGP41-Geräts (es bläst Außenluft hinein) den NOx-Index **senken** (Ende der Phase < Anfang). Sinkt er nicht, kommt das NOx vermutlich von draußen (Straßenverkehr), und mehr Lüften würde es hereinholen — die Stoßlüftung wird **sofort abgebrochen**. Zuluftphasen unter 20 s werden nicht bewertet; durchgehende Zuluft (Sommer-Kühlung) wird alle 60 s bewertet. Nach einem Abbruch (Außenluft oder 60 min) ist die Erkennung gesperrt, bis der Index unter die halbe Schwelle gefallen ist.
- **Raumweit**: Jedes SGP41-Gerät sendet nur seinen **eigenen** Zustand (Raum-Flags Bit 5 `ROOM_FLAG_NOX_ACTIVE`, Bit 6 `ROOM_FLAG_NOX_STRONG`; Schalter = Bit 4); jedes Gerät verknüpft die frischen Peer-Flags per ODER, sodass Push-Pull-Paare und ein Master ohne SGP41 mitlüften. Kein Protokoll-Bump — ältere Firmware ignoriert die Bits; ein älterer **Master** hält den Raumschalter aber aus, deshalb alle Geräte des Raums aktualisieren.
- **Sicherheit**: Ein **starkes Ereignis** (Index ≥ 150) hebt die Obergrenze der Klima-Koordination auf (wie der CO2-Notfall); jede NOx-Stoßlüftung zählt für die Stufen-Übersteuerung als Gesundheitsnotfall (die Automatik darf über die Übersteuerungsstufe gehen).
- **Anzeige**: `Automatik-Status` „NOx-Stoßlüftung: Index 85 → Stufe 7“; Abbrüche lösen das HA-Ereignis `nox_abbruch_aussenluft` / `nox_abbruch_max_dauer` aus.

### 9. Automatik-Status, Automatik-Grund & HA-Ereignis (seit 0.10.38)
- **`sensor.automatik_status`** („Automatik-Status“, alle Varianten, alle 10 s): was der Lüfter gerade macht und warum, z. B. `CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5`, `Feuchte erhöht: 68 % (Soll 60 %) → Stufe 4`, `NOx-Stoßlüftung: Index 85 → Stufe 7`, `Übersteuerung: noch 35 min → Stufe 4`, `Grundlüftung: kein Bedarf → Stufe 2`, `CO2-Intensivlüftung: 1250 ppm (Ziel 800) → Stufe 7` (1.4.0), `CO2-Notfall: 1600 ppm → Stufe 7`, `Schimmelschutz: 78 % → Stufe 6`, `Pausiert: Fenster offen` (nur solange die Fenstersperre den Lüfter wirklich stoppt — mit `Fenstersperre ignorieren` erscheint der reguläre Grund), `Manuell: Wärmerückgewinnung → Stufe 5`, seit 1.3.0 im manuellen Durchlüften / in der Stoßlüftung auch `Frostschutz (-3,2 °C außen): Durchlüften wechselt alle 15 min die Richtung → Stufe 4` ([Frostschutz](de_comfort-and-safety-features.md#️-frostschutz)). Zusätze: `(Klimaanlage: max. Stufe 3)` während der Klima-Obergrenze, `· Sommer-Kühlung` im Sommer-Bypass. Priorität: Aus → Urlaub → Fenster → Frostschutz → Manuell → NOx → CO2-Intensivlüftung → CO2-Notfall → Schimmelschutz → Übersteuerung → keine Daten → CO2 → Feuchte → Grundlüftung (`components/ventilation_logic/auto_status.h`); läuft im Urlaub ein vom Frostschutz veränderter Modus, steht `frostschutz` statt `urlaub`. CO2- und Feuchtewerte sind die raumweiten Maxima (inkl. Peers); der CO2-Wert kann ein VOC-Äquivalent sein (SGP41-Varianten).
- **`sensor.automatik_grund`** („Automatik-Grund“): derselbe Grund als stabiler Schlüssel für Automationen — `aus`, `urlaub`, `fenster`, `frostschutz` (1.3.0), `manuell`, `nox`, `co2_intensivlueftung` (1.4.0), `co2_notfall`, `schimmelschutz`, `uebersteuerung`, `keine_daten`, `co2`, `feuchte`, `grundlueftung`.
- **`event.luftung_ereignis`** („Lüftung Ereignis“, HA-Ereignis-Entität): wird mit dem neuen Grund-Schlüssel ausgelöst, sobald dieser **30 s** besteht (kurzes Hin und Her wird gefiltert), und sofort mit `nox_abbruch_aussenluft` / `nox_abbruch_max_dauer`. Beispiel-Automation:

```yaml
automation:
  - alias: "Küche: NOx aus der Außenluft"
    triggers:
      - trigger: state
        entity_id: event.kuche_luftung_ereignis
    conditions:
      - condition: state
        entity_id: event.kuche_luftung_ereignis
        attribute: event_type
        state: "nox_abbruch_aussenluft"
    actions:
      - action: notify.notify
        data:
          message: "NOx-Stoßlüftung abgebrochen: NOx kommt von draußen – Fenster geschlossen halten."
```

### 10. CO2-Intensivlüftung (seit 1.4.0)
Bleibt der CO2-Wert hoch, obwohl die Automatik schon kräftig lüftet, setzt der Raum die Wärmerückgewinnung für begrenzte Zeit aus und lüftet durchgehend in eine Richtung, wie beim `Durchlüften`: ein Gerät bläst hinein, sein Partner hinaus (`ventosync::co2_boost`, `components/ventilation_logic/co2_boost.h`). Der CO2-Wert hat dann Vorrang vor der Wärme.

- **Nur in der Smart-Automatik** und nur in Räumen mit einem CO2-Wert (SCD43, bei den `sgp41`-Varianten das CO2-Äquivalent). Der Lüftermodus bleibt dabei `Smart-Automatik`.
- **Start**: CO2 ≥ **`CO2-Intensivlüftung: Startwert`** (Standard 1200 ppm) für **15 min**, während die Lüfterstufe in der **oberen Hälfte** des Automatik-Fensters liegt (bei Min 2 / Max 7 ab Stufe 5). Schwankungen bis 50 ppm unter den Startwert setzen die Wartezeit nicht zurück. Knapp über dem Startwert regelt die Automatik nur langsam hoch, deshalb kann der Start dann eine Stunde und länger dauern.
- **Währenddessen**: Der Bedarf wird auf 100 % gesetzt → die Automatik fährt (±1 Stufe pro Zyklus) auf `Smart-Automatik Max Lüfterstufe` und hält sie.
- **Ende**: CO2 ≤ **`CO2-Intensivlüftung: Zielwert`** (Standard 800 ppm), spätestens nach der **`CO2-Intensivlüftung: Höchstdauer`** (Standard 60 min). Danach läuft wieder die Wärmerückgewinnung. Beim Erreichen des Zielwerts wird das Integral des CO2-PID gelöscht, sonst bliebe die Stufe noch lange hoch.
- **Pause**: Nach der Höchstdauer und nach einem Abbruch von Hand folgen mindestens **30 min** ohne Intensivlüftung.
- **Raumweit**: Das Gerät mit dem CO2-Sensor entscheidet nach seinem **eigenen** Messwert und sendet nur seine eigene Entscheidung (`room_flags2` Bit 0 `ROOM_FLAG2_CO2_BOOST`, Protokoll v18). Alle Geräte des Raums lüften mit, solange mindestens ein Gerät sie meldet.
- **Bedienung von Hand** beendet sie: ein Moduswechsel (auch erneutes Wählen der Smart-Automatik) oder eine Stufen-Übersteuerung. Während einer Übersteuerung startet sie nicht.
- **Ausfall**: Liefert der CO2-Sensor keinen Wert mehr oder meldet sich sein Gerät nicht mehr, kehrt der Raum nach etwa 5 bis 8 min zur Wärmerückgewinnung zurück.
- **Klima-Koordination**: Bei laufender Klimaanlage gibt es keine Intensivlüftung, eine laufende endet (die Wärmerückgewinnung ist dann erzwungen). Der CO2-Notfall der Klima-Koordination bleibt davon unberührt.
- **Sommerkühlung**: Sie lüftet ohnehin in eine Richtung. Lief sie vorher, läuft sie nach der Intensivlüftung weiter.
- **Fenstersperre**: Ein offenes Fenster stoppt die Lüfter wie immer. Die Wartezeit beginnt danach neu, bei einer laufenden Intensivlüftung läuft die Höchstdauer weiter.
- **Frostschutz**: Unter 2 °C außen tauschen die Geräte auch hier alle 15 min die Richtung, unter −10 °C alle 8 min ([Frostschutz](de_comfort-and-safety-features.md#️-frostschutz)).
- **Anzeige**: `Automatik-Status` „CO2-Intensivlüftung: 1250 ppm (Ziel 800) → Stufe 7“, bei Kälte mit dem Zusatz „· Frostschutz: Richtungswechsel alle 15 min“; Schlüssel `co2_intensivlueftung` in `Automatik-Grund` und `Lüftung Ereignis`; Hinweis im Web-Dashboard.
- **Abschalten**: Einen Schalter gibt es nicht. Mit Startwert 2000 ppm greift sie praktisch nie.

> [!NOTE]
> Geprüft mit Unit-Tests und simulierten Geräten, noch nicht an echten Geräten. Ob der Luftstrom in eine Richtung das CO2 schneller senkt als die Wärmerückgewinnung auf derselben Stufe, ist noch nicht gemessen. Sicher ist nur, dass die Automatik bis zum Zielwert auf der höchsten Stufe bleibt. Im Winter geht dabei Wärme verloren. In Schlafzimmern, in denen die höchste Stufe nachts stört, den Startwert höher einstellen.

---

### 11. Nachtbetrieb (seit 1.8.0)
Der Nachtbetrieb hält die Smart-Automatik nachts leise: Zwischen **`Nacht Beginn`** und **`Nacht Ende`** läuft sie höchstens mit **`Nacht Stufe`**, auch wenn der CO2-Wert über dem Grenzwert liegt (`ventosync::night`, `components/ventilation_logic/night_mode.h`).

- **Einstellungen**, alle raumweit (Protokoll v19): Schalter `Nachtbetrieb` (Standard aus), `Nacht Stufe` 1–5 (Standard 3), `Nacht Beginn` (22:00), `Nacht Ende` (06:00). Der Zeitraum darf über Mitternacht gehen; gleiche Zeiten bedeuten keine Begrenzung.
- **Regelung**: Die Automatik rechnet wie am Tag, nur das Ergebnis wird auf `Nacht Stufe` begrenzt. Der Übergang läuft wie immer in Schritten von einer Stufe. Liegt `Nacht Stufe` unter `Smart-Automatik Min Lüfterstufe`, gilt nachts der niedrigere Wert.
- **Sicherheit**: Ab **2000 ppm** CO2 im Raum ist die Begrenzung aufgehoben, bis der Wert auf **1700 ppm** gefallen ist. Auch ein starkes NOx-Ereignis (Index ≥ 150) hebt sie auf. Diese Grenzen sind fest.
- **Von Hand gewählte Stufe**: Sie gilt auch nachts ([Stufen-Übersteuerung](#7-stufen-übersteuerung-stufen-taste)). Die manuellen Modi und der Urlaubsmodus werden nicht begrenzt.
- **CO2-Intensivlüftung**: Sie startet nur auf einer hohen Stufe, bei `Nacht Stufe` 3 und den Standardstufen 2 bis 7 also nachts nicht. Eine laufende endet wie sonst auch, höchstens auf der Nachtstufe.
- **Uhrzeit**: aus Home Assistant, sonst aus dem Internet (SNTP). Ohne Home Assistant gilt die deutsche Zeit mit Sommerzeit, bei eigenen Builds änderbar mit der Substitution `timezone`. Solange ein Gerät keine Uhrzeit kennt, begrenzt es nicht. Der Master entscheidet für den Raum.
- **Anzeige**: `Automatik-Status` mit dem Zusatz „(Nachtbetrieb: max. Stufe 3)“ bzw. „(Nachtbetrieb ausgesetzt)“.

> [!NOTE]
> Geprüft mit Unit-Tests und simulierten Geräten, noch nicht an echten Geräten.

---

## ⚙️ Konfigurations-Entitäten

| HA-Entität (deutscher UI-Name) | YAML-ID | Global (C++) | Standard | Zweck |
| :--- | :--- | :--- | :---: | :--- |
| `Smart-Automatik Min Lüfterstufe` | `automatik_min_luefterstufe` | `automatik_min_fan_level` | 2 | Mindestdrehzahl (Grundlüftung zum Feuchteschutz). |
| `Smart-Automatik Max Lüfterstufe` | `automatik_max_luefterstufe` | `automatik_max_fan_level` | 7 | Maximaldrehzahl (Geräuschbegrenzung für die Nacht). |
| `Smart-Automatik: CO2 Grenzwert` | `auto_co2_threshold` | `auto_co2_threshold_val` | 1000 ppm | Sollwert für den CO2-PID. |
| `Smart-Automatik: Feuchte Grenzwert` | `auto_humidity_threshold` | `auto_humidity_threshold_val` | 60 % | Sollwert für den Feuchte-PID. |
| `Smart-Automatik: Sommerkühlung Schwelle` | `auto_summer_cooling_threshold` | `summer_cooling_threshold` | 22 °C | Raumtemperatur, ab der der Sommer-Bypass greifen darf (Abschnitt 4), raumweit (Protokoll v15). |
| `Smart-Automatik: Übersteuerung Dauer` | `auto_override_duration` | `auto_override_duration_val` | 60 min | Dauer einer Stufen-Übersteuerung (30–300 min, Abschnitt 7). |
| `CO2-Intensivlüftung: Startwert` | `co2_boost_start` | `co2_boost_start_val` | 1200 ppm | CO2-Wert, ab dem die Intensivlüftung startet (1000–2000 ppm, Abschnitt 10). |
| `CO2-Intensivlüftung: Zielwert` | `co2_boost_target` | `co2_boost_target_val` | 800 ppm | CO2-Wert, bei dem sie endet (600–950 ppm). |
| `CO2-Intensivlüftung: Höchstdauer` | `co2_boost_duration` | `co2_boost_duration_val` | 60 min | Längste Dauer am Stück (30–120 min), danach 30 min Pause. |
| `Sommerbetrieb` | `sommerbetrieb` | — | (binär) | Jahreszeit-Freigabe aus HA; behält bei HA-Ausfall 15 min den letzten Wert, danach gilt `false`; nach einem Neustart ohne HA gilt `false` (Wärmerückgewinnung bleibt aktiv). |
| `Nachtbetrieb` | `night_switch` | `night_enabled_val` | Aus | Schalter des Nachtbetriebs, raumweit (Abschnitt 11). |
| `Nacht Stufe` | `night_level` | `night_level_val` | 3 | Höchste Stufe der Automatik in der Nacht (1–5). |
| `Nacht Beginn` / `Nacht Ende` | `night_start` / `night_end` | `night_start_val` / `night_end_val` | 22:00 / 06:00 | Zeitraum in Ortszeit. |
| `Klima-Koordination` | `smart_climate_control` | `hvac_enabled_val` | Aus | Aktiviert den HVAC-Koordinations-Modifikator, raumweit (Abschnitt 6). |
| `Klima-Koordination: CO2 Grenzwert` | `hvac_co2_threshold` | `hvac_co2_threshold_val` | 1200 ppm | Gelockerter CO2-Sollwert bei aktiver Klimaanlage. |
| `Klima-Koordination: Max Lüfterstufe` | `hvac_max_fan_level` | `hvac_max_fan_level_val` | 3 | Lüfterstufen-Obergrenze bei aktiver Klimaanlage. |
| `Klima-Koordination: CO2 Notfallgrenze` | `hvac_emergency_co2` | `hvac_emergency_co2_val` | 1500 ppm | Schwelle des CO2-Notfall-Overrides. |
| `NOx-Stoßlüftung` | `nox_boost_switch` | `nox_boost_enabled_val` | Aus | Raumweiter Schalter der NOx-Stoßlüftung (Abschnitt 8). |
| `NOx-Stoßlüftung: Schwelle` | `nox_boost_threshold` | `nox_boost_threshold_val` | 20 | NOx-Index, der die Stoßlüftung startet (20–100, pro Gerät, nur `sgp41`-Varianten). |

Die HA-Entity-IDs leiten sich aus den Anzeigenamen ab (z. B. `number.smart_automatik_min_lufterstufe`) — siehe [📄 Home Assistant Entitäten](de_home-assistant-entities.md). Alle Slider (außer der NOx-Schwelle) und alle Schalter sind raumweite Einstellungen: Eine Änderung an einem beliebigen Gerät wird als `MSG_STATE` an die Peers gesendet und vom Master-Heartbeat erneut gesetzt.

---

> [!TIP]
> **Erweitertes Tuning**: Die PID-Parameter ($K_p$, $K_i$) sind in [`logic_pid.yaml`](../../packages/actuators/logic_pid.yaml) definiert. Sie sind für sehr langsame, lautlose Übergänge abgestimmt, damit die Lüftung unbemerkt im Hintergrund arbeitet. Der Differentialanteil ($K_d$) ist explizit auf Null gesetzt — eine trendbasierte Regelung würde das Sensorrauschen des SCD43 verstärken und ist für eine Wohnraumlüftung ungeeignet.
