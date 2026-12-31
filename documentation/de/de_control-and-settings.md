# 🎮 Bedienung & Einstellungen

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_control-and-settings.md)

Bedienpanel, Betriebsmodi, die Steuerungen in Home Assistant und die Lüfterstufen mit PWM und Drehzahl. Die Steuerung erfolgt intuitiv über das integrierte Bedienpanel oder vollautomatisch via Home Assistant.

## 📑 Inhalt

- [🖐️ Bedienpanel (VentoMaxx Style)](#️-bedienpanel-ventomaxx-style)
- [🔄 Betriebsmodi (Programme)](#-betriebsmodi-programme)
- [📱 Steuerung über Home Assistant](#-steuerung-über-home-assistant)
  - [Verfügbare Steuerungen](#verfügbare-steuerungen)
  - [📊 Lüftergeschwindigkeit pro Stufe (VentoMaxx V-Kennlinie)](#-lüftergeschwindigkeit-pro-stufe-ventomaxx-v-kennlinie)
  - [Automatische Funktionen](#automatische-funktionen)

---

## 🖐️ Bedienpanel (VentoMaxx Style)

Das Gerät verfügt über ein 3-Tasten-Bedienpanel mit 9 Status-LEDs (dimmbar, mit Auto-Dimming nach 30 Sekunden Inaktivität und Diagnose-Blinkcodes).

- **Power (I/O)**: Ein Druck schaltet den Raum zwischen `Aus` und dem zuletzt aktiven Modus um; sehr langer Druck (>10s) startet das Gerät neu.
- **Modus (M)**: Zykliert durch `Automatik` → `Wärmerückgewinnung` → `Durchlüften` → `Stoßlüftung` → `Aus`.
- **Stufe (+)**: Zykliert durch 10 Lüfterstufen (kurzer Druck) oder läuft die Stufen fortlaufend durch (gedrückt halten) — raumweit. In der Smart-Automatik **übersteuert die gewählte Stufe die Automatik 60 Minuten lang raumweit** (einstellbar 30–300 min: `Smart-Automatik: Übersteuerung Dauer`; HA-Stufen-Slider / Fan-Geschwindigkeit und Web-Dashboard starten dieselbe Übersteuerung) (linke Modus-LED pulsiert schnell); ein Moduswechsel beendet sie vorzeitig. CO2-Notfall und die Begrenzung der Klima-Koordination gelten weiter.
- **Feedback**: 5 Intensitäts-LEDs (Balkenanzeige: gedimmt (20 %) bei ungerader, voll bei gerader Stufe), 2 Modus-LEDs (`LED_WRG` / `LED_VEN`), Power-LED und Master-Diagnose-LED.

> 📖 **Vollständige Bedienungsanleitung:**  
> Alle Details zu Tastenfunktionen, der 10-stufigen LED-Balkenlogik, den Diagnose-Blinkmustern (Master-LED) und dem Gruppen-Wake-Up findest du in der **[📄 Bedienungsanleitung Lüftungsgerät](de_control-panel-operation.md)**.
>
> 📘 **Anleitung für Bewohner:** Die **[📄 Geräte-Bedienungsanleitung (User Guide)](de_device-user-guide.md)** enthält alles für die Bedienung am Gerät selbst — Tasten, Modus- und Stufen-LEDs, Fehlercodes der Master-LED, Kindersicherung und Fehlerbehebung.

---

## 🔄 Betriebsmodi (Programme)

Die Lüftungsanlage unterstützt 5 Betriebsmodi, die über die physische **Modus-Taste (M)** am Gerät, die lokale Weboberfläche oder Home Assistant gewählt werden können.

> **Tastenreihenfolge:** **Automatik → Wärmerückgewinnung → Durchlüften → Stoßlüftung → Aus → Automatik...** *(Bei der ersten Inbetriebnahme ist **Modus 1 (Smart-Automatik)** aktiv; danach startet das Gerät im zuletzt gewählten Modus).*

| # | Modus | Panel-LEDs (`WRG` / `VEN`) | Betrieb & Kernfunktion | HA-Entität / Auswahl |
| :-: | :--- | :---: | :--- | :--- |
| **1** | **🤖 Smart-Automatik** *(Standard)* | 🟢 *(pulsiert)* / ⚫ | Vollautonome PID-Regelung auf Basis von CO2, Feuchte und Außenluftbedingungen | `select.luftermodus` → `Smart-Automatik` |
| **2** | **❄️ Wärmerückgewinnung** *(Eco)* | 🟢 / ⚫ | Manueller Push-Pull-Betrieb (50s–70s pro Richtung, stufenabhängig), bis zu 85% Wärmerückgewinnung (Herstellerangabe) | `select.luftermodus` → `Wärmerückgewinnung` |
| **3** | **🌬️ Durchlüften** *(Sommer)* | 🟢 / 🟢 | Konstante Querlüftung in eine Richtung (Phase A rein, Phase B raus) für schnellen Luftaustausch und passive Kühlung; optionaler Timer | `select.luftermodus` → `Durchlüften` |
| **4** | **💨 Stoßlüftung** | ⚫ / 🟢 | 15 min Lüften in eine Richtung, danach 105 min Regenerationspause des Keramikkerns | `select.luftermodus` → `Stoßlüftung` |
| **5** | **⭕ Aus** *(Monitoring)* | ⚫ / ⚫ | Lüfter des Raums gestoppt (0 RPM); alle Klimasensoren & Web-UI bleiben für die Datenaufzeichnung online | `select.luftermodus` → `Aus` |

> 📖 **Ausführlicher Betriebsmodi-Guide:**  
> Alle technischen Details zur PID-Regellogik, Praxisbeispiele mit Zeitverlauf, enthalpiebasierte Entfeuchtung, Sommerkühlungs-Hysterese und der raumweite Aus-Modus stehen im **[📄 Betriebsmodi & Programmlogik](de_operating-modes.md)**.

---

## 📱 Steuerung über Home Assistant

Alle Funktionen sind vollständig in Home Assistant integriert. Änderungen am Panel werden sofort synchronisiert.

### Verfügbare Steuerungen

> Entitäts-IDs sind ohne Geräte-Präfix angegeben — Home Assistant stellt den Gerätenamen voran (z. B. `select.wohnzimmer_luftermodus`).

- **Lüfter**: `fan.ventosync_hrv` — 10-Stufen-Slider (10 % … 100 %, 0 % = aus), entspricht den 10 Stufen des Bedienpanels
- **Modus**: `select.luftermodus` — `Smart-Automatik` / `Wärmerückgewinnung` / `Durchlüften` / `Stoßlüftung` / `Aus` (dieselben Werte stehen als Presets an der Fan-Entität bereit)
- **Timer**: `number.durchluften_dauer_min` — Dauer für `Durchlüften` in Minuten (0–120, Standard: 30; **0 = Dauerbetrieb** ohne Zeitbegrenzung); danach kehrt der Raum in den vorherigen Modus zurück (seit 1.8.0)
- **LED-Helligkeit**: `number.maximale_led_helligkeit` ("Maximale LED Helligkeit", 5–100 %, Standard: 80 %) zur Begrenzung der maximalen Panel-Helligkeit.
- **CO2-Grenzwert**: `number.smart_automatik_co2_grenzwert` (400–2000 ppm, Standard: 1000; im Smart-Automatik-Modus immer aktiv)
- **Sommerkühlung-Schwelle**: `number.smart_automatik_sommerkuhlung_schwelle` (18–30 °C, Standard: 22) — Raumtemperatur, ab der die Smart-Automatik in den Sommer-Bypass wechseln darf; **raumweit** (ESP-NOW-Protokoll v15)
- **CO2-Intensivlüftung** *(Konfiguration, 1.4.0)*, alle drei **raumweit**:
  - `number.co2_intensivluftung_startwert` — CO2-Wert, ab dem ohne Wärmerückgewinnung durchgelüftet wird, 1000–2000 ppm (Standard: `1200`)
  - `number.co2_intensivluftung_zielwert` — CO2-Wert, bei dem das endet, 600–950 ppm (Standard: `800`)
  - `number.co2_intensivluftung_hochstdauer` — längste Dauer, 30–120 min (Standard: `60`)
- **Nachtbetrieb** *(Konfiguration, 1.8.0)*, alle vier **raumweit**: hält die Smart-Automatik nachts leise. *→ [Details](de_smart-automatic-logic.md#11-nachtbetrieb-seit-180)*
  - `switch.nachtbetrieb` — einschalten (Standard: aus)
  - `number.nacht_stufe` — höchste Stufe der Automatik in der Nacht, 1–5 (Standard: `3`)
  - `time.nacht_beginn` / `time.nacht_ende` — Uhrzeiten (Standard: 22:00 bis 06:00)
- **Klima-Koordination** *(Konfiguration)*:
  - `switch.klima_koordination` — HVAC-Koordination aktivieren, **raumweit** (Standard: aus)
  - `number.klima_koordination_co2_grenzwert` — Gelockerter CO2-Sollwert bei aktiver Klimaanlage, 800–1500 ppm (Standard: `1200`)
  - `number.klima_koordination_max_lufterstufe` — Lüfter-Obergrenze bei aktiver Klimaanlage, 1–5 (Standard: `3`)
  - `number.klima_koordination_co2_notfallgrenze` — CO2-Notfallgrenze, 1200–2000 ppm (Standard: `1500`)
  - `sensor.klima_koordination_status` — Aktueller Koordinator-Zustand (Diagnose)
  - `binary_sensor.klima_aktiv_ha_signal` — Zuletzt von Home Assistant gesendeter Klima-Status (Diagnose)
  > Der Schalter und die drei Grenzwert-Slider gelten **raumweit**: Eine Änderung an einem beliebigen Gerät wird per ESP-NOW an alle Geräte des Raums übertragen und muss daher nur einmal pro Raum gesetzt werden. Home Assistant sendet den Klima-Status mit der API-Action `set_ac_active` an mindestens ein Gerät pro Raum; auch er wird raumweit geteilt. *→ [Einrichtung in 📄 Klima-Koordination](de_smart-climate-control.md#️-home-assistant-einrichtung)*
- **NOx-Stoßlüftung** *(Konfiguration, SGP41 + SHT45 Board)*:
  - `switch.nox_stossluftung` — NOx-Stoßlüftung in der Smart-Automatik aktivieren, **raumweit** (Standard: aus)
  - `number.nox_stossluftung_schwelle` — NOx-Index, der die Stoßlüftung startet, 20–100 (Standard: `20`, nur auf Geräten mit SGP41-Board)
- **Automatik-Status**: `sensor.automatik_status` (was der Lüfter macht und warum), `sensor.automatik_grund` (Grund-Schlüssel), `event.luftung_ereignis` (Grundwechsel, NOx-Abbrüche)
- **Sensorausfall** *(1.1.9, Varianten mit Sensorboard)*: `binary_sensor.co2_sensor_storung` (SCD43) / `binary_sensor.voc_sensor_storung` (SGP41)
- **Feuchte-Warnung** *(1.6.0, Varianten mit Sensorplatine)*: `binary_sensor.hohe_luftfeuchtigkeit`, Schwelle `number.feuchte_warnung_ab` (60–85 %, Standard: `70`, je Gerät) *→ [Details](de_comfort-and-safety-features.md#-sensorausfall--feuchte-warnung)*
- **Urlaubsmodus** *(Konfiguration)*:
  - `select.urlaubsmodus_betriebsmodus` — Betriebsmodus bei aktivem Urlaubsmodus (Standard: `Stoßlüftung`)
  - `number.urlaubsmodus_intensitat` — Lüfterstufe bei aktivem Urlaubsmodus, 1–10 (Standard: `1`)
  > Beide gelten **raumweit** (ESP-NOW-Protokoll v14) — eine Änderung an einem beliebigen Gerät übernimmt der ganze Raum. Der **Master** (Geräte-ID 1) schaltet und stellt den Urlaubsmodus für den Raum wieder her, die übrigen Geräte übernehmen Modus und Stufe. Wird der Helper umgeschaltet, während ein Gerät aus ist, wirkt das nach dessen Neustart (seit 1.1.8).
- **Diagnose**: Anzeige von RPM, Temperatur, Feuchte und **CO2-Gehalt (ppm)**

👉 **Tipp:** Eine detaillierte Übersicht aller verfügbaren Home Assistant Entitäten inklusive ihrer technischen Namen (`ID`) und Funktion findest du im Dokument **[Entities_Documentation.md](de_home-assistant-entities.md)**. Eine ausführliche Home-Assistant-Dokumentation im Stil von developers.home-assistant.io — alle Entitäten mit Wertebereichen und Gültigkeit (Raum / Gerät), API-Actions, Events sowie Beispiel-Automationen und Dashboard-Karten — liegt unter **[documentation/ha-docs](../ha-docs/docs/intro.md)** (Docusaurus-Site, auf Deutsch).

### 📊 Lüftergeschwindigkeit pro Stufe (VentoMaxx V-Kennlinie)

Der original VentoMaxx Lüfter (**ebm-papst 4412 F/2 GLL**) wird über ein **einzelnes PWM-Signal** gesteuert. Die Kennlinie folgt einer V-Form (gemessen via Oszilloskop), wobei 50% PWM den Stillstand markiert:

| | **50 % PWM** | **30 % → 5 % PWM** | **70 % → 95 % PWM** |
| --- | --- | --- | --- |
| **Funktion** | Lüfter **STOPP** | Richtung A (Abluft / Raus) | Richtung B (Zuluft / Rein) |
| **Drehzahl** | 0 RPM | steigt mit dem Abstand von 50 % | steigt mit dem Abstand von 50 % |

| Stufe | Leistung | PWM Richtung A (Abluft) | PWM Richtung B (Zuluft) | RPM (ca.) |
| :---: | :---: | :---: | :---: | :---: |
| **OFF** | 0 % | 50.0 % | 50.0 % | 0 |
| **1** | 10 % | 30.0 % | 70.0 % | 420 |
| **2** | 16 % | 28.3 % | 71.7 % | 672 |
| **3** | 23 % | 26.4 % | 73.6 % | 966 |
| **4** | 31 % | 24.2 % | 75.8 % | 1302 |
| **5** | 40 % | 21.7 % | 78.3 % | 1680 |
| **6** | 50 % | 18.9 % | 81.1 % | 2100 |
| **7** | 61 % | 15.8 % | 84.2 % | 2562 |
| **8** | 73 % | 12.5 % | 87.5 % | 3066 |
| **9** | 86 % | 8.9 % | 91.1 % | 3612 |
| **10** | 100 % | 5.0 % | 95.0 % | 4200 |

Das Drehzahlband ist so optimiert, dass es in den niedrigen Stufen (Stufe 1-6) eine feinere Abstufung ermöglicht, um akustisch noch dezenter zu bleiben, während in den höheren Stufen die Leistung schneller ansteigt.
> 🌀 **ebm-papst AxiRev 126** (*Lüftertyp*, 1.1.0): eigenes Profil nach Datenblatt (500–4200 U/min, Stopp bei 45–55 %). Stufe 1 = 38,9 % / 65,2 % (≈ 890 U/min, 17 m³/h), Stufe 10 = 27,4 % / 76,7 % (2310 U/min, ≈ 44 m³/h), dazwischen gleichmäßig verteilt (≈ +11 % je Stufe, 1.1.4); die lauteren Drehzahlen des AxiRev über 2310 U/min werden nicht genutzt. Die Werte enthalten die Platinen-Kalibrierung (1.1.3): Auf der VentoSync-Platine ist die Datenblatt-Kennlinie um etwa +2 Punkte verschoben. Vollständige Tabelle: [Lüftertypen](de_hardware-and-wiring.md#lüftertypen-lüftertyp).
> ⚙️ **Mindestdrehzahl:** Stufe 1 entspricht 10 % Drehzahl (PWM nie auf 50 % = Stopp). Im Automatik-Modus (PID) wird die Drehzahl in **10 Stufen** zwischen „Smart-Automatik Min Lüfterstufe“ und „Smart-Automatik Max Lüfterstufe“ (`number.smart_automatik_min_lufterstufe` / `…_max_lufterstufe`) geregelt.
> 🔄 **Software-Fan-Ramping:** Bei jedem Richtungswechsel (WRG) sowie zu Beginn und am Ende jedes Stoßlüftungs-Durchgangs führt das System eine **5-sekündige sanfte Abbrems- und Anlauframpe** durch. Dies schont den Motor und minimiert Umschaltgeräusche. Die Intensitäts-LEDs zeigen währenddessen bereits den Zielwert an.

### Automatische Funktionen

- **Unauffälligkeitsmodus (Stealth Mode)**: 30 s nach der letzten Bedienung gehen Modus- und Stufen-LEDs aus, die Power-LED wird auf 10 % gedimmt — das verhindert insbesondere störendes Licht in Schlaf- und Wohnräumen bei Nacht.
- **Filterwechsel-Alarm**: Intelligente vorausschauende Wartung auf Basis aktiver Lüfterlaufzeit (**>365 Betriebstage / 8.760h**) und kalendarischer Alterung (**>3 Jahre**), um Hardware und Lufthygiene zu schützen. Inklusive Push-Erinnerung 14 Tage vorher und Ein-Klick-Reset nach dem Filtertausch.

> 👉 *Ausführliche Entitäten-Übersicht, Automations-Beispiele und Push-Benachrichtigungen in Home Assistant siehe [📄 Filterwechsel-Alarm Setup Guide](de_filter-change-alarm-ha-setup.md).*
