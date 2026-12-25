# 🌬️ VentoSync — Intelligente WRG-Wohnraumlüftungssteuerung auf Basis von ESPHome für VentoMaxx V-WRG Serie (ESP32-C6)

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](Readme.md)

## ⚖️ Disclaimer

> ⚠️ **VentoSync ist ein unabhängiges Community-Projekt und steht in keiner Verbindung zur Ventomaxx GmbH.**

## 🚀 Zusammenfassung & Überblick

Dieses Open-Source-Projekt bietet eine professionelle, dezentrale Lüftungssteuerung basierend auf ESPHome. Es ersetzt die Steuerung der VentoMaxx V-WRG Serie mittels einer eigens dafür entwickelten Platine (PCB) und steuert damit den reversierbaren 12V Lüfter zur Wärmerückgewinnung, überwacht optional die Luftqualität mit einem von zwei steckbaren Sensirion-Sensorboards: Das **SCD43-Board** misst echtes CO2, Feuchte und Temperatur – ideal für Wohn-, Schlaf- und Arbeitszimmer, in denen vor allem Menschen die Quelle sind –, das **SGP41 + SHT45-Board** misst VOC und NOx (Stickoxide), Feuchte und Temperatur – gedacht für Küchen und Räume mit Kamin oder anderen Verbrennungsgeräten, in denen Kochdünste und Verbrennungsgase die Luft verschlechtern, während der CO2-Wert niedrig bleibt; ein NOx-Ereignis (z. B. Gasherd) kann eine raumweite Stoßlüftung auslösen. VentoSync berechnet die effektive Wärmerückgewinnung, zeigt in Home Assistant an, was die Lüftung gerade macht und warum, und nutzt das **originale VentoMaxx Bedienpanel** für eine nahtlose Integration und intuitive Steuerung. Darüber hinaus kann optional ein Radar-Sensor zur Anwesenheitserkennung integriert werden, der unsichtbar hinter der Blende des Lüftungsgerätes montiert werden kann.
Die Kommunikation zwischen den einzelnen Lüftungsgeräten erfolgt über das ESP-NOW Protokoll, sodass kein WLAN oder eine zentrale Steuereinheit erforderlich sind (die Kommunikation über die Stromleitungen, welche Ventomaxx nutzt, wird nicht verwendet).

> 🎉 **VentoSync 1.0 — bereit für das ganze Haus.** Mit Version 1.0.0 (November 2026) ist die Hardware fertig: Die
> **PCB v2.0** läuft im VentoMaxx V-WRG zusammen mit den übrigen Geräten ihres Raums, und das **SCD43-Sensorboard**
> misst CO2, Temperatur und Feuchte wie geplant. Ab jetzt bekommt jedes Lüftungsgerät im Haus eine VentoSync-Platine —
> offene Hardware und offene Firmware statt der proprietären Steuerung. Was 1.0 umfasst:
> [Release Notes](CHANGELOG.md).

<p align="center">
  <img src="EasyEDA-Pro/PCB%20mounting/Ventomaxx-WRG-mit-VentoSync-PCB.jpg" width="48%" alt="VentoSync Platine im VentoMaxx V-WRG Gehäuse" />
  <img src="EasyEDA-Pro/PCB%20mounting/Ventomaxx-WRG-mit-VentoSync-PCB_Radarsensor.jpg" width="48%" alt="VentoSync Platine mit Radar-Sensor im VentoMaxx V-WRG Gehäuse" />
</p>
<p align="center">
  <em><strong>Drop-in Hardware-Upgrade:</strong> Maßgefertigte VentoSync ESP32-C6 Platine montiert im originalen VentoMaxx V-WRG Lüftergehäuse — Standard-Installation mit externer Antenne (links) und mit optional integriertem mmWave-Radar-Sensor zur unsichtbaren Raumpräsenzerkennung (rechts).</em>
</p>

> 💡 **Kompatibilität:** Die Steuerung funktioniert prinzipiell für jede dezentrale Wohnraumlüftung mit einem reversierbaren 12V Lüfter (3-PIN oder 4-PIN PWM). Sie wurde jedoch **speziell als Ersatz für die VentoMaxx V-WRG Serie** entwickelt. Die Hardware (PCB-Layout/Größe und Bedienpanel) ist damit explizit für die VentoMaxx V-WRG Serie optimiert und muss für andere Hersteller ggf. angepasst werden. Das PCB ist so konzipiert, dass es exakt in das Gehäuse der VentoMaxx V-WRG Serie passt und die vorhandenen Befestigungspunkte nutzt.
Achtung: Diese Lösung ist nicht kompatibel mit der VentoMaxx ZR-WRG Serie, da diese eine zentrale Steuereinheit nutzt! Eine Anpassung an die ZR-WRG Serie ist möglich, aber derzeit nicht umgesetzt.

[![Build Status](https://github.com/thomasengeroff-dotcom/VentoSync/actions/workflows/build.yaml/badge.svg)](https://github.com/thomasengeroff-dotcom/VentoSync/actions/workflows/build.yaml)
[![GitHub Release](https://img.shields.io/github/v/release/thomasengeroff-dotcom/VentoSync?color=blue&logo=github)](https://github.com/thomasengeroff-dotcom/VentoSync/releases)
[![ESPHome](https://img.shields.io/badge/ESPHome-Compatible-blue?logo=esphome)](https://esphome.io/)
[![Home Assistant](https://img.shields.io/badge/Home%20Assistant-Integration-green?logo=home-assistant)](https://www.home-assistant.io/)
[![MQTT](https://img.shields.io/badge/MQTT-Optional-blue?logo=mqtt&logoColor=white)](documentation/de/de_mqtt-integration.md)
[![Bluetooth Proxy](https://img.shields.io/badge/Bluetooth%20Proxy-Experimental-orange?logo=bluetooth&logoColor=white)](documentation/de/de_bluetooth-proxy.md)
[![Platform](https://img.shields.io/badge/Platform-ESP32--C6-red?logo=espressif)](https://esphome.io/components/esp32.html)
![Sensor: SCD43](https://img.shields.io/badge/Sensor-SCD43-lightgrey)
![Sensor: BMP390](https://img.shields.io/badge/Sensor-BMP390-lightgrey)
![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)

---

## 📑 Inhaltsverzeichnis

- [⚖️ Disclaimer](#️-disclaimer)
- [🚀 Zusammenfassung & Überblick](#-zusammenfassung--überblick)
- [Motivation](#motivation)
- [🛠️ Maßgefertigte Leiterplatte (PCB)](#️-maßgefertigte-leiterplatte-pcb)
- [🔄 Vergleich mit VentoMaxx V-WRG](#-vergleich-mit-ventomaxx-v-wrg)
- [✨ Leistungsmerkmale](#-leistungsmerkmale)
  - [⚙️ Intelligente Betriebsmodi](#️-intelligente-betriebsmodi)
  - [🛡️ Präzisions-Sensorik & Monitoring](#️-präzisions-sensorik--monitoring)
  - [⚡ Extrem niedriger Stromverbrauch](#-extrem-niedriger-stromverbrauch)
  - [🖥️ Native Bedienung am Gerät](#️-native-bedienung-am-gerät)
  - [🏠 Home Assistant Integration](#-home-assistant-integration)
  - [📊 VentoSync Dashboard - Lokales Web-Dashboard](#-ventosync-dashboard---lokales-web-dashboard)
- [📡 ESP-NOW: Kabellose Autonomie](#-esp-now-kabellose-autonomie)
- [🗺️ Roadmap & Zukünftige Erweiterungen](#️-roadmap--zukünftige-erweiterungen)
- [🎛️ Eigene Platine - PCB](#️-eigene-platine---pcb)
  - [Passgenaues SCD43 Sensor Board](#passgenaues-scd43-sensor-board)
  - [🌿 Modulares Sensor-Ökosystem: Die passende Messgröße pro Raum](#-modulares-sensor-ökosystem-die-passende-messgröße-pro-raum)
- [🛠️ Einrichtung & Installation](#️-einrichtung--installation)
  - [🧰 PCB-Montage & Lüfter-Verdrahtung](#-pcb-montage--lüfter-verdrahtung)
  - [💻 Entwicklungsumgebung (Linux `venv` & ESPHome-CLI)](#-entwicklungsumgebung-linux-venv--esphome-cli)
  - [⚙️ Konfiguration & Kompilierung](#️-konfiguration--kompilierung)
  - [⚡ Erstmaliges Flashen & Inbetriebnahme](#-erstmaliges-flashen--inbetriebnahme)
  - [🔄 OTA-Updates & Home Assistant Integration](#-ota-updates--home-assistant-integration)
  - [🌡️ Kalibrierung der NTC-Sensoren](#️-kalibrierung-der-ntc-sensoren)
- [🎮 Bedienung & Steuerung](#-bedienung--steuerung)
  - [🖐️ Bedienpanel (VentoMaxx Style)](#️-bedienpanel-ventomaxx-style)
  - [🔄 Betriebsmodi (Programme)](#-betriebsmodi-programme)
  - [📱 Steuerung über Home Assistant](#-steuerung-über-home-assistant)
- [🧠 Wärmerückgewinnung - So funktioniert's](#-wärmerückgewinnung---so-funktionierts)
- [🔧 Technische Details & Optimierungen](#-technische-details--optimierungen)
- [📁 Projektstruktur](#-projektstruktur)
- [🏗️ Code-Architektur & Wartbarkeit](#️-code-architektur--wartbarkeit)
- [🚀 Automatisierte Release & Versionierung](#-automatisierte-release--versionierung)
- [🙏 Danksagungen / Credits](#-danksagungen--credits)
- [⚠️ Sicherheitshinweise](#️-sicherheitshinweise)
- [⚖️ Rechtlicher Haftungsausschluss](#️-rechtlicher-haftungsausschluss)
- [🤝 Mitmachen & Sicherheit](#-mitmachen--sicherheit)
- [📜 Lizenz](#-lizenz)

---

## Motivation

Ich habe vor vielen Jahren im Rahmen der Haussanierung die dezentrale Wohnraumlüftung V-WRG von Ventomaxx installiert (10 Geräte) und war damit auch sehr zufrieden. Allerdings hat mich die proprietäre Steuerung und die fehlende Integration in mein Smart Home System immer gestört. Daher habe ich mich entschlossen, eine eigene Platine (PCB) inkl. der Steuerungssoftware auf Basis von ESPHome zu entwickeln, da es keine fertige Lösung gab. Diese Lösung ist Open Source und soll anderen Nutzern helfen, die in der gleichen Situation wie ich sind.
Für die Regelung nach Luftqualität habe ich zwei kleine Steck-Sensorboards entwickelt, die auf denselben Anschluss (H2) der Hauptplatine passen, sodass jeder Raum den Sensor bekommt, der zu seiner Luft passt (beide v1.0; das SCD43-Board ist seit VentoSync 1.0 im Einsatz). In Wohn-, Schlaf- und Arbeitszimmern misst das **SCD43-Board** (Sensirion SCD43) die echte, von Menschen ausgeatmete CO2-Konzentration und steuert die Lüftungsintensität entsprechend der Voreinstellungen (mittels einer modernen PID-Regelung). In der Küche und in Räumen mit Kamin oder anderen Verbrennungsgeräten übernimmt das **SGP41 + SHT45-Board**: Es erkennt Kochdünste und Gerüche (VOC) sowie Verbrennungsgase (NOx, z. B. vom Gasherd) — Belastungen, die CO2 allein nicht zeigt — und kann eine raumweite NOx-Stoßlüftung starten, die sich selbst abbricht, wenn das NOx von draußen kommt. Sämtliche Code-Kommentare und die interne Dokumentation wurden zur besseren internationalen Wartbarkeit auf Englisch umgestellt, während das User-Interface weiterhin auf Deutsch bleibt.
Da die Lüftungsgeräte in den verschiedenen Räumen meistens eine sehr zentrale Position haben, nutze ich diese auch direkt zur Anwesenheitserkennung mittels Radar-Sensor, der unsichtbar hinter der Blende des Lüftungsgerätes versteckt montiert werden kann. Die Anwesenheitserkennung passt die Lüftungsintensität in den manuellen Modi an (raumweiter Offset) und kann darüber hinaus in Home Assistant für jegliche weitere Automatisierungen genutzt werden. Home Assistant zeigt außerdem jederzeit an, was die Lüftung gerade macht und warum (`Automatik-Status`), und löst Ereignisse für Automationen aus.
Der Funktionsumfang dieser Eigenentwicklung geht nach meinen Recherchen über alles hinaus, was aktuell am Markt der Lüftungsgeräte zu finden ist!

---

## 🛠️ Maßgefertigte Leiterplatte (PCB)

Das Herzstück des Projekts ist eine eigens entwickelte Platine, die exakt in das vorhandene Gehäuse der VentoMaxx-Geräte passt.

![VentoSync Platine v2.0 – 3D-Ansicht](EasyEDA-Pro/PCB%20Prototype%20Images/3D_PCB_VentoSync-v2_2026-10-10.webp)

> [!TIP]
> Wenn du Interesse an einer Platine für deine eigenen Geräte hast, kannst du mich gerne unter **<thomas@engeroff.net>** kontaktieren.
> Bitte beachte, dass ich noch nicht entschieden habe, ob ich die PCB-Produktionsdaten als Open Source zur Verfügung stellen werde.

![PCB in Gehäuse mit Antenne](EasyEDA-Pro/PCB%20mounting/PCB-FAN-ANT-in-Gehäuse.jpg)

> [!CAUTION]
> **LEBENSGEFAHR (230V Netzspannung):** Der Einbau des PCB in das Lüftungsgerät erfordert Arbeiten an der **230V Netzspannung**. Installation und elektrischer Anschluss dürfen **ausnahmslos nur von einer qualifizierten Elektrofachkraft** unter Beachtung der geltenden Sicherheitsvorschriften durchgeführt werden!

---

## 🔄 Vergleich mit VentoMaxx V-WRG

Diese Lösung ist ein **Drop-in Replacement** für die [VentoMaxx V-WRG / WRG PLUS](https://www.ventomaxx.de/dezentrale-lueftung-produktuebersicht/aktive-luefter-mit-waermerueckgewinnung/) Steuerung — mechanisch kompatibel, funktional massiv erweitert:

| | VentoMaxx (Original) | ESPHome Smart WRG |
| :--- | :---: | :---: |
| Betriebsmodi | 3 | **5+** (inkl. Automatiken) |
| Sensorik | 0-1 (opt. VOC) | **Modular pro Raum**: SCD43-Board (echtes CO2) **oder** SGP41 + SHT45-Board (VOC, NOx), dazu Temperatur/Feuchte, Luftdruck, NTC Zu-/Abluft, mmWave-Radar |
| Luftqualitätsregelung | Feste Feuchte-Schwellen | ✅ CO2- + Feuchte-PID (Enthalpie-Schutz), **NOx-Stoßlüftung** für Gasherd / Kamin mit Außenluft-Prüfung |
| Lüfterregelung | 5 feste Stufen | **10 Stufen (diskrete PID-Regelung)** |
| Transparenz | ❌ | ✅ `Automatik-Status` in HA (was die Lüftung macht und warum) + HA-Ereignisse |
| Smart Home | ❌ | ✅ Home Assistant (nativ) |
| Web-Dashboard | ❌ | ✅ Eigenes Dashboard auf jedem Gerät (Browser, ohne App, Home Assistant oder Internet): Live-Werte, 24-h-Verlauf, Einstellungen, Geräte im Raum |
| Einrichtung | DIP-Schalter auf der Platine (Gruppenzuordnung und Richtung) | ✅ **Einrichtungs-Assistent** im Web-Dashboard: Raum, Geräte-ID mit Prüfung auf Doppelvergabe, Phase mit Vorschlag anhand der Geräte im Raum, Grundeinstellungen – alles erklärt |
| Wartungsalarm | Timer-LED | ✅ Prädiktiv + Push |
| Synchronisation | Stromleitung | ✅ Kabellos (**ESP-NOW Protocol**) & Echtzeit-Sync |
| Updates | nur per Servicetechniker (muss eingeschickt werden) | ✅ Over-the-Air (OTA) |
| Versionierung | Manuell | ✅ Automatisches Release pro Änderung, OTA-Manifest pro Hardware-Variante |
| Erweiterbarkeit | ❌ | ✅ System kann mit zusätzlichen Sensoren und Aktoren oder individuellen Funktionen erweitert werden |
| Lizenz | Proprietär | ✅ Open Source (GPL v3) |

 **Den vollständigen Feature-für-Feature Vergleich mit allen technischen Details findest du in [📄 Comparison-VentoMaxx.md](documentation/de/de_ventomaxx-comparison.md).**

---

## ✨ Leistungsmerkmale

### ⚙️ Intelligente Betriebsmodi

Alle Geräte in einem Raum finden sich beim Start oder Raumwechsel vollautomatisch über eine **dynamische ESP-NOW Discovery** und kommunizieren anschließend effizient via Unicast. Nach einem Neustart übernimmt jedes Gerät, auch der Master, den Zustand des laufenden Raums (Master seit 1.1.7).

- 🤖 **Smart-Automatik**: Vollautomatische Steuerung für maximalen Komfort und Effizienz. Standardbetrieb in Wärmerückgewinnung (Push-Pull) mit dynamischer PID-Regelung für CO2 (SCD43-Board) bzw. den VOC-Index (SGP41 + SHT45-Board, als CO2-Äquivalent) und Luftfeuchtigkeit unter Einbezug aktueller Außenluftbedingungen. Mit dem SGP41-Board reagiert eine optionale **NOx-Stoßlüftung** auf Gasherd und Kamin (und bricht sich selbst ab, wenn das NOx von draußen kommt). Im Sommer wird Querlüftung zur passiven nächtlichen Kühlung automatisch aktiviert, wenn es außen mindestens 1,5 °C kühler ist als innen und der Raum über der Schwelle liegt (Standard 22 °C; benötigt `binary_sensor.sommerbetrieb` aus Home Assistant). CO2- und Feuchteregelung arbeiten dabei **raumweit**: Jedes Gerät teilt den Bedarf seiner eigenen Sensoren, und der Raum folgt dem **höchsten Bedarf** (Raumweite Bedarfsfusion). Dadurch regeln auch Geräte ohne eigene Sensoren ihre Lüftungsintensität korrekt hoch, wenn ein anderes Gerät im Raum hohe CO2- oder Feuchtewerte erkennt. Die Stufen-Taste (oder der HA-Slider) **übersteuert** die Automatik vorübergehend raumweit (30–300 min), und `Automatik-Status` zeigt in Home Assistant jederzeit an, was die Automatik gerade macht und warum. *→ [Vollständige Details und Zeitbeispiele in 📄 Betriebsmodi & Programmlogik](documentation/de/de_operating-modes.md)*
- 🔄 **Effiziente Wärmerückgewinnung**: Zyklischer, bidirektionaler Betrieb (Push-Pull) zur Maximierung der Energieeffizienz. Während die automatische CO2- und Feuchteregelung inaktiv ist, kann eine irgendwo im Raum erkannte Radar-Anwesenheit die Lüfterstufe aller Geräte um einen einstellbaren Versatz (-5 … +5) verschieben.
- 💨 **Querlüftung (Sommerbetrieb)**: Konstanter Luftstrom ohne Richtungswechsel (Phase-A-Geräte saugen an, Phase-B-Geräte blasen gleichzeitig ab für einen spürbaren Durchzug zur passiven Nachtkühlung). Flexibel konfigurierbar via Timer oder als Dauerbetrieb.
- 🚀 **Stoßlüftung**: Intervalllüftung für schnellen Luftaustausch. Das Gerät lüftet für 15 Minuten **in eine Richtung** (Phase A rein, Phase B raus) mit der **manuell gewählten Intensität** und pausiert anschließend für 105 Minuten, um Feuchtigkeit effektiv abzuführen und den Keramikspeicher zu regenerieren. Danach wiederholt sich der Zyklus; jeder zweite Durchgang tauscht die Richtung. Alle Geräte eines Raums folgen dem Ablauf des Masters.
- 🌡️ **Aus (Monitoring-Modus)**: Die Lüfter des ganzen Raums werden gestoppt (0 RPM), aber alle Sensoren (CO2 / VOC / NOx, Temperatur, Feuchte, Radar), WLAN und das Web-Dashboard bleiben für lückenlose Messdaten in Home Assistant aktiv. Einschalten an einem beliebigen Gerät (Power-Taste, HA, Dashboard) stellt für den ganzen Raum den zuletzt aktiven Modus wieder her.

### 🛡️ Präzisions-Sensorik & Monitoring

- 🌡️ **Luftqualität & Klimadaten — modulare Sensorboards**: Zwei steckbare Sensirion-Boards passen auf denselben Anschluss (H2) der Hauptplatine; jeder Raum bekommt das, das zu seiner Luft passt:
  - ✅ **SCD43-Board** (Wohn-, Schlaf-, Arbeitszimmer): [Sensirion SCD43](https://sensirion.com/de/produkte/katalog/SCD43) mit **photoakustischer Messung** für echtes CO2 (400–5000 ppm) statt berechneter Äquivalente, dazu Temperatur und Feuchte. Datenblatt der SCD4x-Familie (v1.7): `EasyEDA-Pro/components/SCD4x-Sensirion.pdf`
  - ✅ **SGP41 + SHT45-Board** (Küche, Räume mit Kamin / Verbrennungsgeräten): Sensirion **SGP41** VOC- und **NOx**-Index (Kochdünste, Gerüche, Gasherd, Kamin) und **SHT45** Temperatur/Feuchte (±1 % r.F. / ±0,1 °C, thermisch vom SGP41 entkoppelt und für dessen Feuchtekompensation genutzt). Der VOC-Index steuert die Automatik als CO2-Äquivalent, der NOx-Index die optionale NOx-Stoßlüftung.
  - 🛡️ **Sensorausfall-Erkennung**: Antwortet ein Board nicht mehr, werden seine Werte nach 2 Minuten „nicht verfügbar“ – die Regelung läuft nie auf eingefrorenen Werten. Seit 1.1.9 meldet das Gerät einen ausgefallenen CO2- oder VOC-Sensor außerdem im Automatik-Status und als Störungssensor in Home Assistant.
  - ⚠️ **Hinweis:** Das SCD43-Board (v1.0) ist seit VentoSync 1.0 im Einsatz; das SGP41 + SHT45-Board (v1.0) wird von der Firmware unterstützt. Es wird die Firmware-Variante geflasht, die zu den bestückten Sensoren passt — `ventosync_scd43_only.yaml` / `ventosync_v2_scd43_only.yaml` für das SCD43-Board, `ventosync_sgp41.yaml` / `ventosync_v2_sgp41.yaml` für das SGP41 + SHT45-Board (siehe [Konfiguration & Kompilierung](#️-konfiguration--kompilierung)).
  - 🏔️ **Luftdruckmessung & Hardware-Schutz via BMP390 / BMP388**: Der hochpräzise Barometer-Sensor [Bosch BMP390](https://www.bosch-sensortec.com/en/products/environmental-sensors/pressure-sensors/pressure-sensors-bmp390.html) (PCB v1; PCB v2 trägt den pin- und treiberkompatiblen BMP388, da der BMP390 bei JLCPCB nicht lieferbar war) liefert nicht nur lokale Wetterdaten und barometrische Kompensation für den SCD43, sondern fungiert auch als **Sicherheitswächter für das Traco-Netzteil**:
    - **Automatisches Derating-Management**: Überwachung der Innentemperatur im Gehäuse des Lüftungsgerätes zur Einhaltung der Traco-Spezifikationen.
    - **Not-Abschaltung**: Bei kritischen Temperaturen (>60°C) startet ein Sicherheits-Protokoll (Lüfterstopp und 60min Deep Sleep), um die Hardware vor Überhitzung zu schützen und eine entsprechende Warnung an Home Assistant zu senden.

- **💨 Fortgeschrittene Luftqualitäts-Logik**:
  - **Enthalpie-Schutz / Absolute Feuchtigkeits-Sperre**: Um einen Feuchtigkeitseintrag von außen zuverlässig zu verhindern, arbeitet die feuchtegeführte Lüftung in **zwei aufeinander abgestimmten Stufen**:
    1. **Stufe 1 (Sollwert-Trigger)**: Der interne Feuchte-PID-Regler (`pid_humidity`) überwacht die Raumfeuchte gegen den konfigurierbaren Sollwert (Standard: 60 % rH via `auto_humidity_threshold`). Liegt die Raumfeuchte unter diesem Schwellwert, beträgt der Bedarf `0,0` (0 %) — das System lüftet also **nicht** grundlos, nur weil es draußen trocken ist.
    2. **Stufe 2 (Enthalpie-Schutz / Veto-Filter)**: Steigt die Raumfeuchte über den Sollwert und der PID-Regler fordert Lüftung an, prüft das System anhand der **absoluten Luftfeuchtigkeit** in g/m³ ([Magnus-Formel](https://de.wikipedia.org/wiki/Clausius-Clapeyron-Gleichung)), ob die Außenluft tatsächlich trockener ist. Ist die Außenluft feuchter (z. B. an schwülen Sommertagen oder bei Regen), wird der Feuchte-Bedarf auf **null** erzwungen — kein Feuchtigkeitseintrag.

    | Szenario | Innen | Außen | Absolute Feuchtigkeit | Ergebnis |
    | --- | --- | --- | --- | --- |
    | ☀️ **Normaler Sommertag** | 23°C / 55% rH | 20°C / 45% rH | Innen: 11,3 g/m³ **>** Außen: 7,8 g/m³ | ✅ Lüften hilft → Feuchtigkeits-Demand aktiv |
    | 🌧️ **Regentag / Schwüle** | 23°C / 55% rH | 18°C / 90% rH | Innen: 11,3 g/m³ **<** Außen: 13,8 g/m³ | 🛑 Außenluft feuchter → Feuchtigkeits-Demand = 0 |
    | ❄️ **Winternacht** | 21°C / 45% rH | −5°C / 80% rH | Innen: 8,3 g/m³ **>** Außen: 2,6 g/m³ | ✅ Kalte Luft ist sehr trocken → Lüften hilft |

    > [!TIP]
    > Dieses 2-Stufen-Prinzip hebt VentoSync von den meisten kommerziellen WRG-Geräten ab, die blind auf Basis der relativen Luftfeuchtigkeit lüften und dadurch die Raumfeuchtigkeit bei Regen oder Schwüle sogar **erhöhen** können.

    > **Voraussetzung:** Die Außenluftfeuchte kommt aus Home Assistant (`sensor.outdoor_humidity`, [Einrichtung](documentation/de/de_humidity-management.md)). Ohne gültigen Wert bleibt der Feuchte-Bedarf inaktiv.

    Falls die Innen- oder die Außentemperatur fehlt, greift ein Fallback, der die relative Feuchtigkeit direkt vergleicht. Details im [📄 Smart-Automatik Modus (Auto-Logik)](documentation/de/de_smart-automatic-logic.md).
- 📊 **Echte VentoMaxx V-Kennlinie**: Basierend auf den physikalischen Parametern der Original-Hardware (50% PWM = Stopp-Zone), wurde die Kennlinie jedoch in den niedrigeren Stufen (Stufe 1-6) feiner abgestimmt, um akustisch noch dezenter zu bleiben.
- 🌀 **Wählbarer Lüftertyp** *(1.1.0)*: Neben dem Original-Lüfter wird der vollständig reversierbare **ebm-papst AxiRev 126** unterstützt (Einstellung *Lüftertyp* in HA, im Web-Dashboard und im Einrichtungs-Assistenten). Sein eigenes Stufenprofil verteilt die 10 Stufen gleichmäßig von 893 U/min (17 m³/h, wie Stufe 1 des Original-Lüfters) bis 2310 U/min (≈ 44 m³/h, etwa das Maximum des Original-Lüfters); seine lauteren Drehzahlen darüber werden nicht genutzt (1.1.4). Seine PWM-Werte sind auf die VentoSync-Platine kalibriert (1.1.3), sodass Zu- und Abluft gleich schnell laufen; *Lüfter Drehzahl* zeigt immer den gemessenen Wert. Siehe [Lüftertypen](documentation/de/de_hardware-and-wiring.md#lüftertypen-lüftertyp).
- 🪟 **Fenstersperre (Window Guard)**: Automatischer raumweiter Lüftungsstopp bei offenen Fenstern mit 5s Verzögerung, automatischem Fortsetzen, Master-LED-Feedback und Schaltern zum Ignorieren je Gerät. Home Assistant sendet den Fensterstatus mit der API-Action `set_window_open` an ein beliebiges Gerät des Raums; er wird per ESP-NOW raumweit geteilt.
  > 👉 *Einrichtungsanleitung & Details: [📄 Fenstersperre Setup Guide](documentation/de/de_window-guard-ha-setup.md).*
- ❄️🔥 **Klima-Koordination (Smart Climate Control)**: Solange die Raumklimaanlage aktiv ist, drosselt die `Smart-Automatik` auf eine reine CO2-Regelung (gelockertes Ziel 1200 ppm, Lüfter-Obergrenze Stufe 3, erzwungene Wärmerückgewinnung), damit die Lüftung keine heiße Außenluft importiert. CO2-Notfall (1500 ppm) und Schimmelschutz (70 % rH) stellen die volle Regelung automatisch wieder her; die Freigabe ist entprellt (120 s).
  > 👉 *Konzept, Zustandsautomat & HA-Template-Sensor: [📄 Intelligente Klimaanlagen-Koordination](documentation/de/de_smart-climate-control.md).*
- 🔥 **NOx-Stoßlüftung (SGP41 + SHT45 Board)**: In der Smart-Automatik erhöht ein NOx-Ereignis (Gasherd, Kamin) die Lüftung des Raums für begrenzte Zeit auf die Automatik-Maximalstufe (Schwelle 20–100 in HA einstellbar, 10 min Nachlauf, max. 60 min). Sinkt das NOx nicht, während Außenluft hereingeblasen wird, kommt es von draußen, und die Stoßlüftung wird sofort abgebrochen. Raumweiter Schalter `NOx-Stoßlüftung`, standardmäßig aus.
- 💬 **Automatik-Status & HA-Ereignis**: `sensor.automatik_status` erklärt, was der Lüfter macht und warum (z. B. `CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5`, `NOx-Stoßlüftung: Index 85 → Stufe 7`); `sensor.automatik_grund` liefert den Grund als Schlüssel, und die Ereignis-Entität `Lüftung Ereignis` löst bei jedem (stabilen) Grundwechsel und bei NOx-Abbrüchen aus — bereit für HA-Automationen.
  > 👉 *Details: [📄 Smart-Automatik Logik – Abschnitte 8 und 9](documentation/de/de_smart-automatic-logic.md#8-nox-stoßlüftung-sgp41--sht45-board-seit-01038).*

- 🌟 **Erweiterte Komfort- & Schutzfunktionen**:
  - 📈 **Phasen-Kontinuität & Sanftanlauf**: Proportionalskalierung bei Stufenwechseln und sanfte Geschwindigkeitsübergänge (~10 % der vollen Geschwindigkeit pro Sekunde, Richtungswechsel immer über den Stillstand) für minimalen Verschleiß und leisen Betrieb.
  - 🔄 **Echtzeit-Diagnose**: Klartext-Richtungsanzeige (*Zuluft*, *Abluft*, *Stillstand*) und Drehzahl (Original-Lüfter: berechnet, 4200 RPM @ 100%; AxiRev 126: per Tacho gemessen).
  - 🌴 **Urlaubsmodus**: Automatischer Energiesparbetrieb mit konfigurierbarem Modus/Stufe bei längerer Abwesenheit.
  - 🔒 **Kindersicherung**: Sperrung der Gerätetasten über Home Assistant oder per Tastendruck (Modus-Taste 5s halten) mit LED-Feedback.
  > 👉 *Ausführliche Dokumentation, Parameter & Funktionsweise siehe [📄 Komfort- und Sicherheitsfunktionen](documentation/de/de_comfort-and-safety-features.md).*

### ⚡ Extrem niedriger Stromverbrauch

Das VentoMaxx System mit dieser ESPHome Steuerung arbeitet überragend effizient. Durch die Nutzung eines hochwertigen Traco-Netzteils und der präzisen PWM-Steuerung des ebm-papst Motors liegt die reine Wirkleistung (gemessen an 230V) in einem Bereich, der viele kommerzielle Anlagen deutlich unterbietet:

- **Stufe 1 (Grundlüftung):** ~2,7 - 2,9 Watt *(ca. 7,36 € / Jahr)*
- **Stufe 5 (Erhöhte Last):** ~3,2 - 3,7 Watt *(ca. 9,10 € / Jahr)*
- **Stufe 10 (Maximalleistung):** ~5,0 - 6,0 Watt *(ca. 15,75 € / Jahr, gerechnet mit dem oberen Wert von 6,0 W)*

Selbst bei ganzjährigem 24/7-Dauerbetrieb auf der *absoluten Maximalstufe (10)* belaufen sich die nominellen Stromkosten (bei 0,30 €/kWh) auf lediglich rund 15 Euro im Jahr. Im meist genutzten Automatik-Modus (Werte pendeln nachts oder bei Abwesenheit auf Stufe 1 bis 3) liegen die realen Betriebskosten bei extrem sparsamen **ca. 7 bis 8,50 Euro pro Jahr** für die gesamte Einheit.

> **Hinweis**: Es handelt sich hierbei um keine 100% akkurate Labormessung. Ich habe diese Werte mittels eines Shelly 1PM mini ermittelt.

*Besonders bemerkenswert: In diese Messwerte ist der durchgängige Betrieb aller verbauten Komponenten eingeflossen – inklusive der ESP32-Steuerung (WLAN/ESP-NOW), der Klima- und CO2-Sensoren sowie dem kontinuierlich messenden mmWave-Radar-Anwesenheitssensor!*

### 🖥️ Native Bedienung am Gerät

Das originale Bedienpanel des VentoMaxx V-WRG-1 (9 LEDs, 3 Taster) bleibt vollständig erhalten und wird um 10 Lüftungsstufen, synchrone Gruppen-Aktivierung in Echtzeit sowie automatisches Dimmen aufgewertet.

![Bedienung am Lüftungsgerät](images/Ventomax%20V-WRG-1/PXL_20260128_232625674.jpg)

> 👉 *Für eine schnelle Tastenübersicht siehe [Bedienpanel am Gerät](#️-bedienpanel-ventomaxx-style) weiter unten oder die ausführliche [📄 Bedienungsanleitung Lüftungsgerät](documentation/de/de_control-panel-operation.md).*
>
> 📘 *Für Bewohner: Die [📄 Geräte-Bedienungsanleitung (User Guide)](documentation/de/de_device-user-guide.md) erklärt Tasten, LEDs und alle Blink-/Fehlercodes ohne technisches Vorwissen.*

### 🏠 Home Assistant Integration

**Vollständige Home Assistant Integration**: Native Unterstützung der **ESPHome Native API** für hochperformantes Echtzeit-Monitoring und Steuerung. Im Gegensatz zum herkömmlichen MQTT nutzt die Native API hochoptimierte Protocol Buffers für minimale Latenz und geringsten Ressourcenverbrauch.

- **Sofortige Synchronisierung**: Zustandsänderungen werden sofort übertragen, mit bis zu 10-mal kleineren Nachrichtengrößen als bei MQTT.
- **Zero-Configuration**: Automatische Erkennung in Home Assistant – keine manuelle Einrichtung von Entitäten oder ein MQTT-Broker erforderlich.
- **Verschlüsselt & Sicher**: Ende-zu-Ende verschlüsselte Kommunikation mit Home Assistant (ESPHome Native API Verschlüsselung auf Basis des Noise-Protokolls); Home Assistant legt je Gerät einen eigenen Schlüssel fest, einzutippen ist nichts (seit 1.2.0).

**Hybride Integrations-Philosophie**: Während der **Hauptfokus** von VentoSync auf einer tiefen und nahtlosen Integration in **Home Assistant** liegt, bietet das Projekt auch eine leistungsstarke Alternative. Durch das integrierte **lokale Web-Dashboard** kann das System als **voll funktionsfähige Standalone-Lösung** genutzt werden. Dies ermöglicht es Anwendern, die automatische CO2-/VOC-Lüftung, alle manuellen Modi, die Einstellungen (außer der LED-Helligkeit) und die Sensordiagnose zu nutzen, ohne jemals eine Home Assistant-Instanz einrichten oder warten zu müssen. Nur Funktionen, die Daten aus Home Assistant brauchen, bleiben ohne sie inaktiv: Feuchteregelung (Außenluftfeuchte `sensor.outdoor_humidity`), Sommerkühlung (`binary_sensor.sommerbetrieb`), Fenstersperre, Klima-Koordination und der Auslöser des Urlaubsmodus.

> 🔌 **MQTT für externe Systeme**: VentoSync unterstützt optional die MQTT-Veröffentlichung zur Integration mit Node-RED, openHAB, ioBroker und anderen MQTT-basierten Plattformen — ohne die native Home Assistant-Integration zu beeinflussen. Siehe [📄 MQTT-Integrations-Leitfaden](documentation/de/de_mqtt-integration.md) für die Einrichtung.

> 📶 **Bluetooth-Proxy (experimentell)**: Die Variante `ventosync_nosensor_btproxy.yaml` macht das Gerät zum [Bluetooth-Proxy](https://esphome.io/components/bluetooth_proxy/) für Home Assistant und empfängt BLE-Geräte im Raum. Er ist standardmäßig aus und wird pro Gerät in Home Assistant oder im Web-Dashboard eingeschaltet. Weil der Bluetooth-Stack ~610 KB belegt und der 4-MB-Flash sonst zu klein ist, nutzt die Variante eine eigene Partitionstabelle – die Erstinstallation braucht einen **USB-Flash**, und die Gerätekonfiguration wird zurückgesetzt. Hintergründe, Messwerte und Grenzen: [📄 Bluetooth-Proxy-Leitfaden](documentation/de/de_bluetooth-proxy.md).

### 📊 VentoSync Dashboard - Lokales Web-Dashboard

Für VentoSync ist kein Home Assistant oder Smart-Home-Server zwingend erforderlich: Jedes Lüftungsgerät stellt eine eigene, direkt im Webbrowser (auf Smartphone, Tablet oder PC) aufrufbare Benutzeroberfläche bereit — so kannst du Raumluftwerte live überwachen, Betriebsmodi steuern und Einstellungen vornehmen, ganz ohne App- oder Software-Installation. Seit 0.10.49 speichert das Gerät einen **24-h-Verlauf** (5-Minuten-Mittel von CO2, Raumklima, Lüfterstufe, Bedarf und Wärmerückgewinnung, mit Min / Mittel / Max), schickt Live-Werte per Server-Sent Events, zeigt einen Verbindungsabbruch an, bestätigt jede Änderung und verlinkt die Dashboards der anderen Geräte im Raum. Die Kachel *Einstellungen* ist standardmäßig zugeklappt (seit 1.0.0), damit zuerst der Status zu sehen ist. Seit 1.0.3 hat die Luftqualität zwei Kacheln: was dieses Gerät misst und die Raumwerte, mit denen die Smart-Automatik arbeitet.

<p align="center">
  <img src="documentation/screenshots/wrg-dashboard1.png" alt="WRG Dashboard: Status, Sensoren und Einstellungen" width="48%" />
  &nbsp;
  <img src="documentation/screenshots/wrg-dashboard2.png" alt="WRG Dashboard: Geräte im Raum, 24-h-Verlauf und Statistik" width="48%" />
</p>

> 👉 *Das Dashboard ist die Webseite des Geräts unter `http://<geräte-ip>/` (seit 0.10.55 anstelle der nativen ESPHome-Seite; der „Besuchen“-Link in Home Assistant öffnet es). Die Seite ist auch ohne Internetzugang vollständig gestaltet, z. B. im Fallback-Hotspot (seit 0.10.57); nur die Diagramme brauchen Internet (Chart.js, seit 1.1.6 eine feste Version, per Integritäts-Hash geprüft). Vollständige Funktionsübersicht und ESP-NOW Live-Visualisierung siehe [📄 Lokales Web-Dashboard Guide](documentation/de/de_local-web-dashboard.md).*

## 📡 ESP-NOW: Kabellose Autonomie

Die VentoSync-Geräte kommunizieren direkt untereinander über [ESP-NOW](https://esphome.io/components/espnow.html) — ein schnelles, verbindungsloses 2,4-GHz-Funkprotokoll von Espressif.

Ich habe mich hier bewusst **gegen die fehleranfällige Kommunikation über die Stromleitung (Powerline / PLC)** wie beim originalen VentoMaxx-System entschieden: Die Datenübertragung über das 230V-Stromnetz leidet im Alltag oft unter Phasenproblemen und Störsignalen, während herkömmliches WLAN von einem funktionierenden Router abhängt. **ESP-NOW** bietet den idealen, modernen Mittelweg — eine extrem zuverlässige, blitzschnelle und direkte Funkverbindung, die vollkommen autonom und unabhängig vom normalen WLAN-Netzwerk arbeitet und keinerlei Steuerleitungen erfordert.

<p align="center">
  <img src="EasyEDA-Pro/PCB%20mounting/PCB-ANT-in-Gehäuse.jpg" alt="Externe Antenne im Gehäuse" width="500" />
</p>

> 👉 *Ausführliche Details zu Protokoll v16 (authentifizierte Frames), dynamischer Raum-Discovery, Unicast-Architektur und Antennen-Optimierung siehe [📄 ESP-NOW Kommunikation Guide](documentation/de/de_esp-now-communication.md).*

---

## 🗺️ Roadmap & Zukünftige Erweiterungen

VentoSync wird aktiv gepflegt und kontinuierlich weiterentwickelt, mit Fokus auf tiefere Sensorfusion, akustische Optimierung und moderne Gebäudeautomation.

> 👉 *Detaillierte Beschreibungen und Konzepte aller geplanten Features und Roadmap-Meilensteine siehe [📄 Roadmap & Zukünftige Erweiterungen](documentation/de/de_roadmap-and-future-enhancements.md).*

## 🎛️ Eigene Platine - PCB

Eine eigens entwickelte Platine (PCB) vereint alle Kernkomponenten in einer kompakten, robusten Einheit, die in das vorhandene VentoMaxx-Gehäuse passt. Die aktuelle **PCB v2.0** trägt ein **ESP32-C6-MINI-1U-H4**-Modul direkt auf der Platine (externe Antenne über MHF III / W.FL), Traco TMPS10-112 (12 V) sowie die Abwärtswandler AP63205 (5 V) und AP63203 (3,3 V) und **USB-C** zum Flashen (mit ESD-Schutz); der MCP23017-Portexpander der v1.0 entfällt — Tasten und Erweiterungs-Header liegen an nativen GPIOs. PCB v2.0 ist fertig und seit VentoSync 1.0 im Einsatz — die Platine für jedes Gerät im Haus; die Vorgängerin **PCB v1.0** (Seeed XIAO ESP32-C6) wird mit eigenen Firmware-Varianten weiterhin voll unterstützt.

**Wichtige Design-Prinzipien:**

- **Hohe Zuverlässigkeit & Langlebigkeit**: Komponenten wurden gezielt für eine prognostizierte Lebensdauer von >10 Jahren im 24/7-Dauerbetrieb ausgewählt.
- **Sicherheit an erster Stelle**: Trotz des geringen Stromverbrauchs folgt das Layout strengen Sicherheitsstandards, um Brandschutz und Spannungsstabilität zu gewährleisten.
- **Zukunftssichere Erweiterbarkeit** (v2.0):
  - **H2 (I²C)**: Sensorboard (SCD43 oder SGP41 + SHT45). H2 selbst ist nicht bestückt — die gewinkelten Stifte des Sensorboards werden direkt in die H2-Bohrungen gelötet (keine Steckverbindung). **Auf die Ausrichtung achten:** Pin 1 (GND, eckiges Pad) des Sensorboards muss auf Pin 1 von H2 sitzen; andersherum sind GND und VDD vertauscht.
  - **CN5 (UART, JST SH 4-polig)**: mmWave-Radar — zugleich der Rettungsweg zum Flashen über UART0.
  - **CN4 (I²C, JST SH 4-polig)** (GND / 3V3 / SCL / SDA), am rechten Platinenrand direkt unter CN5: zusätzliche Umgebungssensoren.
  - **Erweiterungs-Header U36 (JST SH 8-polig)**: 4 freie GPIOs (GPB0–GPB3 = IO4, IO5, IO14, IO15) plus I²C, 3V3 und GND für eigene DIY-Erweiterungen — über I²C lässt sich hier auch ein weiterer externer I²C-Sensor anschließen. IO4, IO5 und IO15 sind Strapping-Pins des ESP32-C6 — externe Beschaltung darf beim Reset keinen festen Pegel erzwingen. Gegenstecker, Kabel und freie I²C-Adressen: [Hardware-Anleitung – Erweiterungsanschlüsse PCB v2.0](documentation/de/de_hardware-and-wiring.md#-erweiterungsanschlüsse-pcb-v20-jst-sh).
  - **Status-LEDs** für USB-5V, 5V und 3V3; ein Dioden-ODER versorgt die 3,3-V-Domäne wahlweise über USB, mit oder ohne Netzspannung.

![VentoSync Platine v2.0 – 3D-Ansicht](EasyEDA-Pro/PCB%20Prototype%20Images/3D_PCB_VentoSync-v2_2026-10-15.png)

<p align="center">
  <img src="EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43.jpg" width="48%" alt="Bestückte VentoSync Platine v2.0 mit Traco-Netzteil, ESP32-C6-Modul und SCD43-Sensorboard" />
  <img src="EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43-Detail.jpg" width="48%" alt="SCD43-Sensorboard, eingelötet in den Anschluss H2 der VentoSync Platine v2.0" />
</p>
<p align="center">
  <em><strong>Die echte Platine (VentoSync 1.0):</strong> die bestückte PCB v2.0 mit Traco-Netzteil, ESP32-C6-MINI-Modul und USB-C (links) und das in den Anschluss H2 eingelötete SCD43-Sensorboard (rechts).</em>
</p>

### Passgenaues SCD43 Sensor Board

Um die höchstmögliche Genauigkeit zu erzielen, wurde eine separate Platine speziell für den **Sensirion SCD43** entwickelt. Im Gegensatz zu generischen Breakout-Boards implementiert dieses Design die Referenzspezifikationen des Herstellers zur Entkopplung und hat genau die Dimensionen, so dass der Sensor an der exakten Zuluftöffnung positioniert werden kann:

- **Thermische Entkopplung**: Ein spezieller Frässchlitz und kupferfreie Zonen "entkoppeln" den Sensor thermisch von der Wärmekapazität der Hauptplatine.
- **Präzisionsfilterung**: Korrekte Entkopplungskondensatoren sind in unmittelbarer Nähe des Sensors platziert.
- **Perfekte Passform**: Entwickelt mit einer 1,27-mm-Winkel-Stiftleiste, die direkt in den Anschluss H2 gelötet wird und perfekt mit der Zuluftöffnung des VentoMaxx-Gehäuses ausgerichtet ist.

<img src="EasyEDA-Pro/PCB%20Prototype%20Images/2D_PCB_SCD43_Sensor_2026-10-12.png" alt="SCD43-Sensorboard v1.0 – Layout" width="25%" />
<img src="EasyEDA-Pro/PCB%20v2%20Images/SCD43-Sensorboard-v1.jpg" alt="Bestücktes SCD43-Sensorboard v1.0" width="25%" />

### 🌿 Modulares Sensor-Ökosystem: Die passende Messgröße pro Raum

Neben dem SCD43-Board gibt es das **SGP41 + SHT45-Board** — speziell konzipiert für Räume, in denen CO₂ die tatsächliche Luftqualität nicht ideal beschreibt. Beide Boards (v1.0) werden von der Firmware unterstützt; das SCD43-Board ist seit VentoSync 1.0 im Einsatz:

- **Wohn- und Schlafbereich (Personenbelegung)**: CO₂ ist ein direktes Maß für die Anwesenheit von Menschen. Im Wohn- und Schlafbereich ist der Mensch die Quelle — dort regelt der **SCD43** exakt richtig.
- **Küche (Bratfette, Gerüche & Verbrennungsgase)**: Beim Kochen entstehen Belastungen durch Bratfette, starke Gerüche, Lösemittel aus Reinigern und bei einer Gasflamme zusätzlich Stickoxide (NOx). Der CO₂-Wert bleibt dabei oft niedrig, während die Luft längst schlecht ist — eine reine CO₂-Regelung würde hier nicht reagieren.
- **Badezimmer & Feuchträume**: Erfordert schnelles Feuchtemanagement kombiniert mit VOC-Geruchserkennung.

Beide Sensorplatinen nutzen die identische **vierpolige I²C-Schnittstelle (1,27 mm Raster, Header H2)**. Dies ermöglicht ein modulares Konzept: **Ein Steuergerät — je Raum die perfekt passende Sensorplatine**:

- **Sensirion SGP41**: Liefert den **VOC- und NOx-Index** — zwei getrennte Kenngrößen für Gerüche und Verbrennungsgase.
- **Sensirion SHT4x (z.B. SHT45)**: Ergänzt präzise Temperatur- und Feuchtemessung zur Berechnung der absoluten Feuchte (Enthalpie), entscheidend in Küche und Bad.

| Sensorplatine | Bestückung | Messgrößen | Idealer Einsatzbereich |
| :--- | :--- | :--- | :--- |
| **SCD43 Board** | Sensirion SCD43 | CO₂, Temperatur, rel. Feuchte | Wohnzimmer, Schlafzimmer, Büro |
| **SGP41 + SHT4x Board** | Sensirion SGP41 + SHT45 | VOC-Index, NOx-Index, Temperatur, Feuchte (absolute Feuchte) | Küche, Räume mit Kamin / Verbrennungsgeräten, Badezimmer |

**Welches Board für welchen Raum?** Das **SCD43-Board** ist für alle Räume gedacht, in denen es vor allem um die **durch Menschen verursachte CO₂-Konzentration** geht (Wohnzimmer, Schlafzimmer, Kinderzimmer, Büro). Das **SGP41 + SHT45-Board** ist vor allem für die **Küche** und Räume mit **offenem Kamin, Holzofen oder anderen Verbrennungsgeräten** gedacht, in denen Kochdünste, Gerüche und Stickoxide die Luft verschlechtern, während der CO₂-Wert oft niedrig bleibt.

**NOx kurz erklärt:** Stickoxide (NO, NO₂) aus Verbrennung – drinnen Gasherd, Kamin, Kerzen, draußen der Straßenverkehr. Der SGP41 liefert einen **NOx-Index von 1–500**: **1** = Normalzustand (kein Ereignis), ~2–20 leichte Erhöhung, ~20–150 deutliches Ereignis (typisch beim Kochen mit Gas), > 150 starke Belastung. Es ist ein relativer Index, keine Konzentration in ppb. Details: [Hardware & Verkabelung – SGP41 + SHT45](documentation/de/de_hardware-and-wiring.md#-sgp41--sht45-sensorboard-voc--nox).

**Firmware-Unterstützung (SGP41 + SHT45 Board):** `ventosync_sgp41.yaml` (PCB v1.0) / `ventosync_v2_sgp41.yaml` (PCB v2.0). Der SHT45 liefert Raumtemperatur und -feuchte (Feuchte-PID, Enthalpie- und Schimmelschutz, raumweite Fusion) und kompensiert den SGP41. Da der SGP41 kein CO₂ misst, wird sein VOC-Index auf ein CO₂-Äquivalent abgebildet (`400 + 4 × (Index − 50)`, 400–2200 ppm: Index 100 → 600 ppm, 200 → 1000 ppm = Standard-CO₂-Sollwert), das `Effektiver CO2 Wert` und den CO₂-PID der Smart-Automatik speist. Der VOC-Index ist relativ zu den letzten 24 h (Sensirion-Algorithmus) und reagiert daher auf *Ereignisse* wie Kochen oder Duschen, nicht auf eine konstante Belastung. Der NOx-Index steuert die optionale **NOx-Stoßlüftung** (siehe Smart-Automatik-Funktionen).

<p align="center">
  <img src="EasyEDA-Pro/PCB%20Prototype%20Images/3D_PCB_SGP41_SHT45_Sensor_2026-10-12.png" width="25%" alt="3D PCB SGP41 + SHT4x Sensor Board" />
</p>
<p align="center"><em>SGP41 + SHT45-Board (VOC, NOx, Temperatur, Feuchte)</em></p>

> 👉 *Detaillierte Komponentenspezifikationen, die vollständige Stückliste (BOM), Lüfter-Verdrahtung, GPIO-Pinbelegung des XIAO ESP32-C6 und schematische Blockschaltbilder siehe [📄 Hardware, BOM & Verdrahtung Guide](documentation/de/de_hardware-and-wiring.md).*

---

## 🛠️ Einrichtung & Installation

### 🧰 PCB-Montage & Lüfter-Verdrahtung

Das maßgefertigte VentoSync-PCB wird als Drop-in-Replacement direkt in das Originalgehäuse der **VentoMaxx V-WRG** Serie eingesetzt und nutzt die vorhandenen Montagepunkte sowie die Originalblende.

> [!CAUTION]
> **NETZSPANNUNG (230V):** Arbeiten im Lüftungsgerät erfordern den Umgang mit gefährlicher 230V-Netzspannung. Schalte vor dem Öffnen des Gehäuses oder dem Berühren von Kabeln unbedingt den Leitungsschutzschalter am Sicherungskasten aus und prüfe die Spannungsfreiheit. Elektrische Arbeiten dürfen ausschließlich von einer qualifizierten Elektrofachkraft durchgeführt werden.

#### Gehäuse-Einbau & Kabelführung

- **Passform**: Die Platine wird passgenau in die Führungsschienen des Originalgehäuses geschoben.
- **Netzsicherung**: In den Halter FH1 gehört eine Feinsicherung 5×20 mm, **1,6 A träge** (250 V).
- **Antennen-Ausrichtung**: Richte die externe Antenne (die Firmware nutzt keine Antenne auf der Platine) frei in den Raum aus, um maximale Reichweite für WLAN und ESP-NOW zu erzielen.
- **Sensorkabel verlegen**: Das 14-polige FFC-Flachbandkabel zum Front-Bedienpanel führen und das optionale Sensorboard (SCD43 oder SGP41 + SHT45) an Header **H2** anbringen (optimal im Zuluftkanal positioniert). Bei PCB v2.0 werden seine Stifte direkt in die H2-Bohrungen gelötet — auf die Ausrichtung achten, siehe [Eigene Platine](#️-eigene-platine---pcb).

![PCB und Lüfter im Gehäuse montiert](EasyEDA-Pro/PCB%20mounting/PCB-FAN-ANT-in-Gehäuse.jpg)
*VentoSync PCB im VentoMaxx-Gehäuse montiert mit angeschlossenem Lüfter und verlegter Antenne.*

#### Lüfter-Kabelanschluss (Original 3-Pin / 4-Pin)

Schließe das Lüfterkabel an die dedizierte **FAN**-Buchse auf dem PCB an. Das PCB unterstützt sowohl den originalen 3-Pin EBM-Papst Lüfter (4412 F/2 GLL VarioPro) als auch moderne 4-Pin PWM-Lüfter (z. B. AxiRev mit Tachosignal). Den eingebauten Lüfter stellst du unter **Lüftertyp** ein (HA *Konfiguration*, Web-Dashboard oder Einrichtungs-Assistent) — davon hängen PWM-Kennlinie und Luftmenge je Stufe ab ([Lüftertypen](documentation/de/de_hardware-and-wiring.md#lüftertypen-lüftertyp)). Der Lüfter läuft nur mit den 12 V des Traco-Netzteils, nicht wenn die Platine nur über USB versorgt wird.

![Lüfter Anschluss](EasyEDA-Pro/PCB%20mounting/PCB-Anschluss-FAN2.jpg)
*Lüfter-Anschlussbelegung mit Originalkabel.*

| Pin / Ader | Original Kabelfarbe | Aderfarbe AxiRev 126 | Funktion | Beschreibung |
| :--- | :--- | :--- | :--- | :--- |
| **GND** | Grün | Blau | Masse (0V) | Lüfter-Masse (GND) |
| **+12V** | Braun | Rot | 12V DC Versorgung | Konstante 12V-Versorgung vom Traco-Netzteil (geschaltet wird nur die PWM-Leitung) |
| **PWM** | Weiß | Violett | PWM Steuersignal | Geschwindigkeits- & Richtungssignal vom ESP32-C6 (GPIO19) |
| **TACH** | - | Weiß | Tacho-Impuls | *(Optional bei 4-Pin-Lüftern)* RPM-Drehzahlrückmeldung (GPIO20) |

#### Adapter für den AxiRev 126 (3D-Druck)

Der runde **ebm-papst AxiRev 126** (Ø 126 mm) passt nicht auf die Schraublöcher des Original-Lüfters (119 mm). Ein
3D-gedruckter Adapter hält ihn an den vier Original-Schraublöchern auf der Schale des Keramikkerns: Grundteil (125 × 125 mm)
und Klemmring klemmen den Lüfter um 0,2 mm, Flachwände und zwei Nasen in seinen seitlichen Kerben verhindern, dass er sich
beim Richtungswechsel verdreht, und zwei Kabelschlitze passen zu seinen Kabelaustritten. Der Adapter sitzt zur
Schwingungsentkopplung auf Schaumgummi. Die Original-Lüfterschrauben sind zu kurz — vier **M4 × 75 mm Zylinderschrauben
mit Innensechskant** verwenden. Noch offen: ein professionelles 4-adriges Kabel mit Steckverbinder zur **FAN**-Buchse (der
Lüfter hat lose Einzellitzen), damit sich der Einschub mit dem Keramikkern zur Reinigung aus dem Wandgehäuse ziehen lässt.

![AxiRev 126 im 3D-gedruckten Adapter](3D-Print/AxiRev126-Adapter/AxiRev126-Adapter-montiert.jpg)
*AxiRev 126 im 3D-gedruckten Adapter auf dem Keramikkern (Prototyp-Druck).*

OpenSCAD-Quelle und STLs: [`3D-Print/AxiRev126-Adapter/`](3D-Print/AxiRev126-Adapter/) — Maße, Lüfterdaten, Einbaulage
und Montage: [Adapter AxiRev 126](documentation/de/de_axirev126-adapter.md).

---

### 💻 Entwicklungsumgebung (Linux `venv` & ESPHome-CLI)

Für eine stabile Entwicklungsumgebung wird dringend empfohlen, ESPHome in einer **virtuellen Python-Umgebung** (`venv`) zu installieren. Dies vermeidet Konflikte mit systemweiten Paketen und ist die einzige offiziell unterstützte manuelle Installationsmethode unter Linux.

```bash
# 1. Virtuelle Umgebung erstellen (ESPHome 2026.11 benötigt Python 3.12–3.15)
python3 -m venv venv

# 2. Umgebung aktivieren
source venv/bin/activate

# 3. ESPHome installieren (dieselbe Version wie die CI-/Release-Builds)
pip install esphome==2026.11.2
```

*(Hinweis: Denke immer daran, `source venv/bin/activate` auszuführen, bevor du den Befehl `esphome` in einer neuen Terminal-Sitzung verwendest.)*

#### 🔄 Umgebung aktualisieren

Um deine Entwicklungsumgebung auf dem neuesten Stand zu halten, verwende die folgenden Befehle:

**ESPHome aktualisieren (innerhalb der venv):**

```bash
# Sicherstellen, dass venv aktiv ist
source venv/bin/activate
# Auf die von der CI gepinnte Version aktualisieren (ESPHOME_VERSION in .github/workflows/build.yaml)
pip install esphome==2026.11.2
```

`upload_all.sh` bricht ab, wenn die installierte ESPHome-Version davon abweicht (Übersteuern: `ALLOW_ESPHOME_MISMATCH=1`).

**Vollständiges System- & Python-Update (Linux):**

```bash
# Paketliste aktualisieren und alle Systempakete upgraden
sudo apt update && sudo apt upgrade -y
```

**pip & setuptools aktualisieren (innerhalb der venv):**

```bash
pip install --upgrade pip setuptools
```

### ⚙️ Konfiguration & Kompilierung

VentoSync nutzt eine modulare Hardware-Architektur. Wähle je nach verbauter Hardware die passende Konfigurationsdatei:

- **`ventosync.yaml`**: Vollversion (SCD43-Board, LD2450)
- **`ventosync_scd43_only.yaml`**: Nur SCD43-CO2-Sensorboard an H2 (echtes CO2 + Raumtemperatur/-feuchte, ohne LD2450)
- **`ventosync_radar_only.yaml`**: Variante mit Radar (ohne Klima-Sensoren)
- **`ventosync_nosensor.yaml`**: Basis-Lüftungssteuerung ohne Sensoren
- **`ventosync_sgp41.yaml`**: SGP41 + SHT45 Sensorboard an H2 statt des SCD43-Boards (VOC-/NOx-Index, Temperatur, Feuchte; der VOC-Index steuert die Smart-Automatik als CO2-Äquivalent, ohne LD2450)
- **`ventosync_NTConly.yaml`**: Basis-Lüftungssteuerung nur mit NTC-Temperatursensoren
- **`ventosync_v2_nosensor.yaml`**: **PCB v2.0** (ESP32-C6-MINI-1U auf der Platine) – Basis-Lüftungssteuerung ohne Sensoren
- **`ventosync_v2_scd43_only.yaml`**: **PCB v2.0** – Nur-SCD43-Variante (wie `ventosync_scd43_only.yaml`)
- **`ventosync_v2_sgp41.yaml`**: **PCB v2.0** – SGP41 + SHT45 Variante (wie `ventosync_sgp41.yaml`)
- **`ventosync_nosensor_btproxy.yaml`**: *Experimentell* – wie `ventosync_nosensor.yaml` plus Bluetooth-Proxy für Home Assistant; eigene Partitionstabelle, **Erstinstallation nur per USB** ([Leitfaden](documentation/de/de_bluetooth-proxy.md))

> Alle Varianten ohne `_v2` sind für **PCB v1.0** (Seeed XIAO ESP32-C6). Flashe die Variante, die zu deiner Platine passt – die Board-Pakete unterscheiden sich bei der Tasteranbindung (MCP23017 vs. native GPIOs) und der Antennen-Initialisierung.

Nutze das Skript `upload_all.sh` für automatisches Kompilieren und Flashen lokal auf deine Geräte (es enthält die Geräte-IPs und Varianten des Maintainers — passe sie vorher an deine Geräte an):

```bash
# Kompiliert und flasht alle im Skript definierten Geräte
./upload_all.sh
```

Alternativ manuell für ein einzelnes Gerät per ESPHome CLI:

```bash
# 1. Konfiguration validieren (prüft auf YAML-Fehler)
esphome config ventosync_nosensor.yaml

# 2. Kompilieren & via OTA flashen (lädt automatisch auf die angegebene IP hoch)
esphome run ventosync_nosensor.yaml --device <IP-Adresse> --no-logs

# 3. Nur kompilieren (generiert die Binärdatei ohne Upload)
esphome compile ventosync_nosensor.yaml

# 4. Nur flashen (nützlich, wenn die Binärdatei bereits kompiliert wurde)
esphome upload ventosync_nosensor.yaml --device <IP-Adresse> --no-logs
```

### ⚡ Erstmaliges Flashen & Inbetriebnahme

**Der einfache Weg, im Browser und ohne Kompilieren:** Öffne den [VentoSync Web-Installer](https://thomasengeroff-dotcom.github.io/VentoSync/install/) in Chrome oder Edge am Computer, **schalte die Netzspannung ab**, verbinde die Platine per USB-C-Kabel, wähle Platine und Sensoren, *Verbinden und installieren*, und trage im selben Dialog dein WLAN ein. *Visit Device* öffnet das Web-Dashboard mit dem Einrichtungs-Assistenten. Bestehende Geräte brauchen diese Seite nicht (sie löscht deren Einstellungen).

**Mit eigenem Build:**

1. **Firmware vorbereiten**: Kompiliere die Firmware mit deinen eigenen WLAN-Zugangsdaten (via `secrets.yaml`, Vorlage `secrets_example.yaml`). Seit 0.10.43 braucht sie außerdem `espnow_key` — denselben Raum-Schlüssel auf allen Geräten eines Raums (siehe *ESP-NOW-Sicherheit* unten).
2. **Initiales Flashen**: Flashe den ESP32-C6 initial per USB mit der VentoSync Firmware über das ESPHome Dashboard oder per ESPHome CLI-Befehl (Beispiel: Vollversion für PCB v1.0 — nimm die YAML-Datei, die zu deiner Platine und deinen Sensoren passt):

   ```bash
   esphome run ventosync.yaml --device /dev/ttyACM0
   ```

3. **Initiale Einrichtung (Captive Portal)**:
   Die kompilierten Firmware-Binaries auf GitHub sind "secret-free" und enthalten keine fest einkompilierten WLAN-Zugangsdaten. Wenn du ein OTA-Update mit diesen offiziellen Release-Dateien durchführst oder dein Gerät die WLAN-Verbindung verliert, befolge diese Schritte, um die WLAN-Verbindung wiederherzustellen:
   1. Suche mit deinem Smartphone oder PC nach dem WLAN **"ventosync Hotspot"**.
   2. Verbinde dich mit dem Passwort `ventosync` (Release-Firmware; im eigenen Build gilt der Wert von `appw` aus der `secrets.yaml`).
   3. Es sollte sich automatisch ein Fenster (Captive Portal) öffnen. (Falls nicht, rufe im Browser `192.168.4.1` auf).
   4. Wähle dein Heim-WLAN aus der Liste aus und gib dein Passwort ein.
   **Fertig!** ESPHome hat nun deine Zugangsdaten dauerhaft im NVS-Flash gesichert. **Alle zukünftigen OTA-Updates werden diese Zugangsdaten automatisch nutzen und sich sofort verbinden.**
4. **Netzwerk-Konfiguration**: Hinterlege die IP-Adresse im Router als **feste IP (Static IP)**, um eine dauerhaft stabile Erreichbarkeit zu garantieren.

### 🔄 OTA-Updates & Home Assistant Integration

1. **Home Assistant Integration**: Füge das Gerät in Home Assistant unter der ESPHome-Integration hinzu (es wird i. d. R. sofort automatisch erkannt).
2. **Einstellungen anpassen**: Passe nach der Integration die folgenden Basis-Einstellungen in der Home Assistant UI oder dem lokalen Dashboard an:
   - **Device ID** (Eindeutige Nummer des Geräts)
   - **Room ID** (Geräte mit gleicher Room ID synchronisieren sich)
   - **Floor ID** (für alle drei IDs 1 oder höher verwenden — mit einer 0 übernimmt das Gerät seine IDs nach einem Neustart nicht)
   - **Gerätename** (optional, z. B. „VentoSync - DG Büro“ — die Web-Dashboards aller Geräte im Raum zeigen ihn; den Namen aus der Geräteverwaltung von HA kann das Gerät nicht lesen, daher hier eintragen)
3. **Alternative - Web Dashboard**: Alternativ können (auch ohne Home Assistant) alle Settings außer der LED-Helligkeit — auch Stockwerk-, Raum- und Geräte-ID, die Phase und der Gerätename — über das lokale Web-Dashboard unter `http://<device-ip>/` konfiguriert werden. Seit 0.10.56 öffnet sich dort auf einem noch nicht eingerichteten Gerät ein **Einrichtungs-Assistent**: Stockwerk und Raum, Geräte-ID (geprüft gegen die im Raum schon vergebenen IDs) und Phase (mit Vorschlag), danach — gruppiert und erklärt — Betriebsmodus, Grundeinstellungen der Smart-Automatik, Klima-Koordination, NOx-Stoßlüftung (nur mit SGP41-Board), Urlaubsvorgabe und Kindersicherung (seit 0.10.58). **RAUMWEIT** kennzeichnet Werte, die vom Master des Raums kommen, ein oranges **PRÜFEN** die Werte nur dieses Geräts. Erneut aufrufbar unter *Gerätekonfiguration → Einrichtungs-Assistent*.
4. **Spaß haben**: Genieße dein smartes, energieeffizientes Lüftungssystem!
5. **OTA-Updates**:
   Beispiel eines OTA Updates in Home Assistant:
   ![OTA Update in Home Assistant](documentation/screenshots/OTA-Update.png)

#### 🔐 OTA-Sicherheit & API-Schlüssel

Seit 1.2.0 enthält die Firmware **keinen API-Schlüssel** mehr. Home Assistant erzeugt beim ersten Verbinden einen eigenen je Gerät, das Gerät speichert ihn; danach ist die Verbindung verschlüsselt und nur dieses Home Assistant kommt hinein. Nach einem Schlüssel wirst du nie gefragt.

- **Umstieg von ≤ 1.1.x:** Installiere 1.2.0 über die **Update-Entität in Home Assistant** (die alte Firmware lehnt Uploads ohne ihren Schlüssel ab). Danach erscheint das Gerät unter *Einstellungen → Geräte & Dienste* mit der Bitte, **einmal zu bestätigen, dass die Verschlüsselung entfernt wurde**; den neuen Schlüssel legt Home Assistant dann selbst fest. Entitäten, Verlauf und Automationen bleiben unverändert. Bis zur Bestätigung ist das Gerät in Home Assistant *nicht verfügbar*, die Lüftung selbst läuft weiter.
- **Ohne Home Assistant:** Das Web-Dashboard zeigt neue Versionen unter *Gerät & System* und installiert sie (*Update installieren*).
- **Home Assistant verloren, kein Backup?** *Gerätekonfiguration → Home-Assistant-Schlüssel zurücksetzen* im Web-Dashboard löscht den gespeicherten Schlüssel; das nächste Home Assistant, das sich verbindet, legt einen neuen fest.
- **⚠️ Das LAN ist die Vertrauensgrenze:** Bis Home Assistant sich das erste Mal verbindet, kann jedes Home Assistant im Netz das Gerät übernehmen. Direkte Uploads (`esphome run`, `upload_all.sh`) nimmt das Gerät ohne Schlüssel an, weil ESPHome die Verschlüsselung nicht mit einem Schlüssel erzwingen kann, den es beim Bauen nicht kennt. Der Endpunkt `http://<geräte-ip>/update` bleibt geschlossen (das Captive Portal behält seine Upload-Seite, solange der Fallback-Hotspot aktiv ist).
- **Eigener Build mit festem Schlüssel:** `key: !secret api_encryption_key` unter `api: encryption:` in `packages/base/esp32c6_common.yaml` eintragen und `encryption:` unter `ota: - platform: esphome`; Uploads gehen dann nur noch mit diesem Schlüssel. Auf so einem Gerät keine GitHub-Releases installieren, sie entfernen den Schlüssel.
- **Komprimierte Uploads** (seit 0.10.50, ESPHome 2026.10): Direkte Uploads werden automatisch komprimiert, wenn beide Seiten es unterstützen.

#### 🌐 Zugriff auf das Web-Dashboard (standardmäßig ohne Login)

Das Web-Dashboard (`http://<geräte-ip>/`) hat **keinen Login**: Jeder im selben Netzwerk kann die Werte lesen und Modus, Lüfterstufe und raumweite Einstellungen ändern. Das LAN ist die Vertrauensgrenze, wie bei der API (siehe oben). Raumweite Werte von anderen Geräten werden nur innerhalb der HA-Slider-Bereiche übernommen (seit 1.1.6 für alle raumweiten Zahlen).

- **Login aktivieren** im eigenen Build: den `auth:`-Block unter `web_server:` in `packages/base/esp32c6_common.yaml` einkommentieren und `webuser` / `webpw` in `secrets.yaml` eintragen. Er schützt das Dashboard und alle seine Endpunkte (`/`, `/ui`, `/state`, `/stream`, `/history`, `/meta`, `/set`). Die Release-Binaries lassen ihn aus, weil sie ohne Secrets gebaut werden.
- **Schutz gegen Überflutung** (seit 0.10.42): Das Dashboard hält höchstens 16 offene Änderungen vor; weitere `/set`-Anfragen bekommen HTTP 503, bis die Warteschlange abgearbeitet ist (alle 100 ms), und Werte über 64 Byte werden abgelehnt.
- **Keine Änderungen von fremden Seiten** (seit 0.10.48): `/set` nimmt nur `POST` mit dem Header `X-VentoSync` von der Seite des Geräts selbst an; Anfragen mit fremdem `Origin` bekommen HTTP 403. Eine andere Webseite im selben Netz kann die Lüftung also nicht mehr über einen versteckten Link oder ein Formular umschalten.

#### 📡 ESP-NOW-Sicherheit (authentifiziert, nicht verschlüsselt)

Seit 0.10.43 (Protokoll v13) ist jeder ESP-NOW-Frame zwischen den Geräten eines Raums mit einem Raum-Schlüssel **authentifiziert** (HMAC-SHA256, Replay-Schutz): Geräte ohne Schlüssel können weder den Modus umschalten noch Stufen und Einstellungen ändern. Die Frames sind **nicht verschlüsselt** — jeder in Funkreichweite kann die Werte weiterhin lesen.

- **Eigener Raumschlüssel** (seit 1.2.0): im Einrichtungs-Assistenten oder im Web-Dashboard unter *Gerätekonfiguration → Raumschlüssel* eintragen (12–32 Zeichen, *Erzeugen* schlägt einen vor). Er muss auf allen Geräten eines Raums gleich sein; Geräte mit anderem Schlüssel ignorieren sich gegenseitig. Er bleibt auf dem Gerät gespeichert, übersteht Updates und wird nicht wieder angezeigt, also notieren.
- **Ohne eigenen Schlüssel** gilt der in die Firmware kompilierte Standard (`espnow_key` in der `secrets.yaml`, 16–128 Zeichen; Releases: Repository-Secret `ESPNOW_KEY`). In den öffentlichen Release-Binaries ist er für alle gleich und auslesbar, ein VentoSync des Nachbarn mit gleicher Stockwerk- und Raum-ID würde sich also deinem Raum anschließen. Bestehende Räume funktionieren ohne Änderung weiter.

Details: [ESP-NOW-Kommunikation → Sicherheit](documentation/de/de_esp-now-communication.md).

### 🌡️ Kalibrierung der NTC-Sensoren

Die Konfiguration ist optimiert für den NTC-Thermistor **[ENTC-EI-10K9777-02](https://www.reichelt.de/de/de/shop/produkt/thermistor_ntc_-40_bis_125_c-350474)** (10 kΩ, B25/85 = 3976 K). Falls du andere Sensoren verwendest, müssen die Werte für `b_constant` und `reference_resistance` im YAML-Code entsprechend angepasst werden.

---

## 🎮 Bedienung & Steuerung

Die Steuerung erfolgt intuitiv über das integrierte Bedienpanel oder vollautomatisch via Home Assistant.

### 🖐️ Bedienpanel (VentoMaxx Style)

Das Gerät verfügt über ein 3-Tasten-Bedienpanel mit 9 Status-LEDs (dimmbar, mit Auto-Dimming nach 30 Sekunden Inaktivität und Diagnose-Blinkcodes).

- **Power (I/O)**: Ein Druck schaltet den Raum zwischen `Aus` und dem zuletzt aktiven Modus um; sehr langer Druck (>10s) startet das Gerät neu.
- **Modus (M)**: Zykliert durch `Automatik` → `Wärmerückgewinnung` → `Durchlüften` → `Stoßlüftung` → `Aus`.
- **Stufe (+)**: Zykliert durch 10 Lüfterstufen (kurzer Druck) oder läuft die Stufen fortlaufend durch (gedrückt halten) — raumweit. In der Smart-Automatik **übersteuert die gewählte Stufe die Automatik 60 Minuten lang raumweit** (einstellbar 30–300 min: `Smart-Automatik: Übersteuerung Dauer`; HA-Stufen-Slider / Fan-Geschwindigkeit und Web-Dashboard starten dieselbe Übersteuerung) (linke Modus-LED pulsiert schnell); ein Moduswechsel beendet sie vorzeitig. CO2-Notfall und die Begrenzung der Klima-Koordination gelten weiter.
- **Feedback**: 5 Intensitäts-LEDs (Balkenanzeige: gedimmt (20 %) bei ungerader, voll bei gerader Stufe), 2 Modus-LEDs (`LED_WRG` / `LED_VEN`), Power-LED und Master-Diagnose-LED.

> 📖 **Vollständige Bedienungsanleitung:**  
> Alle Details zu Tastenfunktionen, der 10-stufigen LED-Balkenlogik, den Diagnose-Blinkmustern (Master-LED) und dem Gruppen-Wake-Up findest du in der **[📄 Bedienungsanleitung Lüftungsgerät](documentation/de/de_control-panel-operation.md)**.
>
> 📘 **Anleitung für Bewohner:** Die **[📄 Geräte-Bedienungsanleitung (User Guide)](documentation/de/de_device-user-guide.md)** enthält alles für die Bedienung am Gerät selbst — Tasten, Modus- und Stufen-LEDs, Fehlercodes der Master-LED, Kindersicherung und Fehlerbehebung.

---

### 🔄 Betriebsmodi (Programme)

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
> Alle technischen Details zur PID-Regellogik, Praxisbeispiele mit Zeitverlauf, enthalpiebasierte Entfeuchtung, Sommerkühlungs-Hysterese und der raumweite Aus-Modus stehen im **[📄 Betriebsmodi & Programmlogik](documentation/de/de_operating-modes.md)**.

---

### 📱 Steuerung über Home Assistant

Alle Funktionen sind vollständig in Home Assistant integriert. Änderungen am Panel werden sofort synchronisiert.

#### Verfügbare Steuerungen

> Entitäts-IDs sind ohne Geräte-Präfix angegeben — Home Assistant stellt den Gerätenamen voran (z. B. `select.wohnzimmer_luftermodus`).

- **Lüfter**: `fan.ventosync_hrv` — 10-Stufen-Slider (10 % … 100 %, 0 % = aus), entspricht den 10 Stufen des Bedienpanels
- **Modus**: `select.luftermodus` — `Smart-Automatik` / `Wärmerückgewinnung` / `Durchlüften` / `Stoßlüftung` / `Aus` (dieselben Werte stehen als Presets an der Fan-Entität bereit)
- **Timer**: `number.durchluften_dauer_min` — Dauer für `Durchlüften` in Minuten (0–120, Standard: 30; 0 = Dauerbetrieb); danach kehrt der Raum in die `Wärmerückgewinnung` zurück
- **LED-Helligkeit**: `number.maximale_led_helligkeit` ("Maximale LED Helligkeit", 5–100 %, Standard: 80 %) zur Begrenzung der maximalen Panel-Helligkeit.
- **CO2-Grenzwert**: `number.smart_automatik_co2_grenzwert` (400–2000 ppm, Standard: 1000; im Smart-Automatik-Modus immer aktiv)
- **Sommerkühlung-Schwelle**: `number.smart_automatik_sommerkuhlung_schwelle` (18–30 °C, Standard: 22) — Raumtemperatur, ab der die Smart-Automatik in den Sommer-Bypass wechseln darf; **raumweit** (ESP-NOW-Protokoll v15)
- **Klima-Koordination** *(Konfiguration)*:
  - `switch.klima_koordination` — HVAC-Koordination aktivieren, **raumweit** (Standard: aus)
  - `number.klima_koordination_co2_grenzwert` — Gelockerter CO2-Sollwert bei aktiver Klimaanlage, 800–1500 ppm (Standard: `1200`)
  - `number.klima_koordination_max_lufterstufe` — Lüfter-Obergrenze bei aktiver Klimaanlage, 1–5 (Standard: `3`)
  - `number.klima_koordination_co2_notfallgrenze` — CO2-Notfallgrenze, 1200–2000 ppm (Standard: `1500`)
  - `sensor.klima_koordination_status` — Aktueller Koordinator-Zustand (Diagnose)
  - `binary_sensor.klima_aktiv_ha_signal` — Zuletzt von Home Assistant gesendeter Klima-Status (Diagnose)
  > Der Schalter und die drei Grenzwert-Slider gelten **raumweit**: Eine Änderung an einem beliebigen Gerät wird per ESP-NOW an alle Geräte des Raums übertragen und muss daher nur einmal pro Raum gesetzt werden. Home Assistant sendet den Klima-Status mit der API-Action `set_ac_active` an mindestens ein Gerät pro Raum; auch er wird raumweit geteilt. *→ [Einrichtung in 📄 Klima-Koordination](documentation/de/de_smart-climate-control.md#️-home-assistant-einrichtung)*
- **NOx-Stoßlüftung** *(Konfiguration, SGP41 + SHT45 Board)*:
  - `switch.nox_stossluftung` — NOx-Stoßlüftung in der Smart-Automatik aktivieren, **raumweit** (Standard: aus)
  - `number.nox_stossluftung_schwelle` — NOx-Index, der die Stoßlüftung startet, 20–100 (Standard: `20`, nur auf Geräten mit SGP41-Board)
- **Automatik-Status**: `sensor.automatik_status` (was der Lüfter macht und warum), `sensor.automatik_grund` (Grund-Schlüssel), `event.luftung_ereignis` (Grundwechsel, NOx-Abbrüche)
- **Sensorausfall** *(1.1.9, Varianten mit Sensorboard)*: `binary_sensor.co2_sensor_storung` (SCD43) / `binary_sensor.voc_sensor_storung` (SGP41)
- **Urlaubsmodus** *(Konfiguration)*:
  - `select.urlaubsmodus_betriebsmodus` — Betriebsmodus bei aktivem Urlaubsmodus (Standard: `Stoßlüftung`)
  - `number.urlaubsmodus_intensitat` — Lüfterstufe bei aktivem Urlaubsmodus, 1–10 (Standard: `1`)
  > Beide gelten **raumweit** (ESP-NOW-Protokoll v14) — eine Änderung an einem beliebigen Gerät übernimmt der ganze Raum. Der **Master** (Geräte-ID 1) schaltet und stellt den Urlaubsmodus für den Raum wieder her, die übrigen Geräte übernehmen Modus und Stufe. Wird der Helper umgeschaltet, während ein Gerät aus ist, wirkt das nach dessen Neustart (seit 1.1.8).
- **Diagnose**: Anzeige von RPM, Temperatur, Feuchte und **CO2-Gehalt (ppm)**

👉 **Tipp:** Eine detaillierte Übersicht aller verfügbaren Home Assistant Entitäten inklusive ihrer technischen Namen (`ID`) und Funktion findest du im Dokument **[Entities_Documentation.md](documentation/de/de_home-assistant-entities.md)**. Eine ausführliche Home-Assistant-Dokumentation im Stil von developers.home-assistant.io — alle Entitäten mit Wertebereichen und Gültigkeit (Raum / Gerät), API-Actions, Events sowie Beispiel-Automationen und Dashboard-Karten — liegt unter **[documentation/ha-docs](documentation/ha-docs/docs/intro.md)** (Docusaurus-Site, auf Deutsch).

#### 📊 Lüftergeschwindigkeit pro Stufe (VentoMaxx V-Kennlinie)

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
> 🌀 **ebm-papst AxiRev 126** (*Lüftertyp*, 1.1.0): eigenes Profil nach Datenblatt (500–4200 U/min, Stopp bei 45–55 %). Stufe 1 = 38,9 % / 65,2 % (≈ 890 U/min, 17 m³/h), Stufe 10 = 27,4 % / 76,7 % (2310 U/min, ≈ 44 m³/h), dazwischen gleichmäßig verteilt (≈ +11 % je Stufe, 1.1.4); die lauteren Drehzahlen des AxiRev über 2310 U/min werden nicht genutzt. Die Werte enthalten die Platinen-Kalibrierung (1.1.3): Auf der VentoSync-Platine ist die Datenblatt-Kennlinie um etwa +2 Punkte verschoben. Vollständige Tabelle: [Lüftertypen](documentation/de/de_hardware-and-wiring.md#lüftertypen-lüftertyp).
> ⚙️ **Mindestdrehzahl:** Stufe 1 entspricht 10 % Drehzahl (PWM nie auf 50 % = Stopp). Im Automatik-Modus (PID) wird die Drehzahl in **10 Stufen** zwischen „Smart-Automatik Min Lüfterstufe“ und „Smart-Automatik Max Lüfterstufe“ (`number.smart_automatik_min_lufterstufe` / `…_max_lufterstufe`) geregelt.
> 🔄 **Software-Fan-Ramping:** Bei jedem Richtungswechsel (WRG) sowie zu Beginn und am Ende jedes Stoßlüftungs-Durchgangs führt das System eine **5-sekündige sanfte Abbrems- und Anlauframpe** durch. Dies schont den Motor und minimiert Umschaltgeräusche. Die Intensitäts-LEDs zeigen währenddessen bereits den Zielwert an.

#### Automatische Funktionen

- **Unauffälligkeitsmodus (Stealth Mode)**: 30 s nach der letzten Bedienung gehen Modus- und Stufen-LEDs aus, die Power-LED wird auf 10 % gedimmt — das verhindert insbesondere störendes Licht in Schlaf- und Wohnräumen bei Nacht.
- **Filterwechsel-Alarm**: Intelligente vorausschauende Wartung auf Basis aktiver Lüfterlaufzeit (**>365 Betriebstage / 8.760h**) und kalendarischer Alterung (**>3 Jahre**), um Hardware und Lufthygiene zu schützen. Inklusive Ein-Klick-Reset nach dem Filtertausch.

> 👉 *Ausführliche Entitäten-Übersicht, Automations-Beispiele und Push-Benachrichtigungen in Home Assistant siehe [📄 Filterwechsel-Alarm Setup Guide](documentation/de/de_filter-change-alarm-ha-setup.md).*

---

## 🧠 Wärmerückgewinnung - So funktioniert's

### Grundprinzip & Übersicht

VentoSync nutzt einen hocheffizienten **Keramik-Wärmespeicher** (regenerativer Rekuperator), um wertvolle Heizenergie beim Lüften im Raum zu halten:

- **Zyklischer Push-Pull-Betrieb**: Der Lüfter wechselt zyklisch in adaptiven **50 s bis 70 s pro Richtung** (stufenabhängig) zwischen Abluft (Wärmespeicherung im Keramikkern) und Zuluft (Erwärmung der frischen Außenluft).
- **Synchronisierter Paarbetrieb**: Geräte im selben Raum synchronisieren sich über **ESP-NOW Unicast**. Während ein Gerät frische Luft zuführt, führt das Partnergerät verbrauchte Luft ab – für einen kontinuierlichen, zugfreien Luftaustausch ohne Druckschwankungen.
- **Phasen-synchrone NTC-Temperaturstabilisierung**: Innen- und Außen-NTC-Thermistoren nutzen eine optimierte C++ Filter-Pipeline (`filter_ntc_combined`) mit thermischer Einschwingzeit und saisonaler Min/Max-Selektion für verlässliche Temperaturwerte.
- **Energiebasierte Effizienzberechnung (DIN EN 13141-8)**: Anstelle ungenauer Momentanwerte berechnet das System den thermodynamischen Wirkungsgrad ($\eta_{WRG}$ bis zu ~85%) über eine **numerische Trapez-Integration** über den gesamten Zyklus und ermittelt die tatsächlich **rückgewonnene Wärmeenergie in Wattstunden (Wh)** anhand kalibrierter Volumenstrom-Kennlinien.
- **Zulufttemperatur nach WRG** *(seit 0.10.51)*: In der Zuluft-Phase misst der Innen-NTC die gerade von der Keramik erwärmte Luft. Ihr Mittelwert je Phase wird als `sensor.temp_zuluft_nach_wrg` („Temp. Zuluft (nach WRG)“) veröffentlicht und im Web-Dashboard neben Außen- und Abluft angezeigt, inklusive Gewinn in °C — z. B. 2 °C draußen → 18 °C Zuluft bei 21 °C Raumtemperatur.

> 👉 *Ausführliche mathematische Integrationsmodelle, Formeln, NTC-Filteralgorithmen und Synchronisationsdiagramme siehe [📄 Wärmerückgewinnung & Effizienz Guide](documentation/de/de_heat-recovery-and-efficiency.md).*

---

## 🔧 Technische Details & Optimierungen

Detaillierte technische Informationen zu Sensor-Optimierungen, ESPHome YAML Syntax, I²C-Konfiguration und weiteren technischen Aspekten findest du in der separaten Dokumentation:

📄 **[Technical-Details.md](EasyEDA-Pro/documentation/Technical-Details.md)** / **[Smart-Automatik Modus (Auto-Logik)](documentation/de/de_smart-automatic-logic.md)**

Diese Dokumentation enthält:

- ESPHome YAML Syntax Best Practices
- I²C Bus Konfiguration
- ESP-NOW Kommunikation
- Lüftersteuerung (PWM)

> Das Dokument stammt aus der Entwicklungsphase und behandelt auch nicht mehr verwendete Komponenten (APDS9960, BME680, OLED-Display); Pins und Pakettypen darin sind veraltet. Den aktuellen Stand beschreiben der [Hardware, BOM & Verdrahtung Guide](documentation/de/de_hardware-and-wiring.md) und der [ESP-NOW Kommunikation Guide](documentation/de/de_esp-now-communication.md).

---

## 📁 Projektstruktur

```text
VentoSync/
├── 3D-Print/                  # 3D-Druckteile (Adapter für den AxiRev 126: OpenSCAD, STL, Ansichten)
├── .github/                   # CI/CD-Workflows (Build, Lint, CodeQL, Secret-Scan, Version Guard) + scripts/
├── components/                # Eigene ESPHome C++ Komponenten & Hilfsbibliotheken
│   ├── helpers/               # Modulare C++ Header (PID-Regelung, ESP-NOW Sync, NTC-Filter)
│   ├── ventilation_group/     # Zentrale Gruppen-Statemachine & Multi-Device-Koordination
│   ├── ventilation_logic/     # Reine, unit-getestete Logik: Lüfterkurve/PWM, HVAC-Koordinator, Raum-Fusion
│   └── wrg_dashboard/         # Integriertes Web-UI-Dashboard (Tailwind CSS & Chart.js)
├── documentation/             # Detaillierte technische Anleitungen, Datenblätter & Setups
│   ├── de/                    # Deutsche Dokumentation
│   ├── en/                    # Englische Dokumentation
│   ├── datasheets/            # PDF-Datenblätter
│   └── screenshots/           # UI & Dashboard Screenshots
├── EasyEDA-Pro/               # PCB-Dokumentation (Layout-PDF, BOM, Bauteil-Datenblätter, Fotos; keine Gerber-Dateien)
├── ESPHome-VentoMaxx-Analyser/# Hardware-Analyse & PWM-Oszilloskop-Messtools
├── ha_integration_example/    # Home Assistant Dashboard-Vorlagen & Master-Node-Configs
├── images/                    # Bilder für die READMEs
├── include -> components/helpers  # Symlink für IDE-/PlatformIO-Include-Pfade
├── json/                      # Deployment-Manifeste & GitHub-Release-Vorlagen
├── packages/                  # Modulare YAML-Konfigurationspakete
│   ├── actuators/             # PID-Regler, Automationen, Schutz- & Urlaubslogik
│   ├── base/                  # ESP32-C6 Basiskonfiguration, Geräteeinstellungen & WLAN/OTA
│   ├── board/                 # Board-Pakete PCB v1.0 / v2.0 (Pinbelegung, Boot-Hooks)
│   ├── communication/         # ESP-NOW Unicast- & Broadcast-Protokolle
│   ├── globals/               # Strukturierte globale Variablen (Automation, Netzwerk, UI, Lüfter)
│   ├── integration/           # Home Assistant Entitäten & Datenanbindung
│   ├── io/                    # Lüfter-PWM, Taster, PCA9685/MCP23017 Pinbelegungen
│   ├── sensors/               # Treiber & Mocks für SCD43, SGP41/SHT45, Radar, BMP390, NTCs
│   └── ui/                    # Bedienpanel-Steuerung & Diagnose-Entitäten
├── tests/                     # Unit-Tests, Gerätesimulation, Dashboard- & Skript-Tests
├── ventosync.yaml             # Hauptkonfiguration (Vollversion mit allen Sensoren)
├── ventosync_scd43_only.yaml  # Hardware-Variante: nur SCD43-CO2-Sensorboard (ohne Radar)
├── ventosync_radar_only.yaml  # Hardware-Variante: Nur Radar-Anwesenheitssensor
├── ventosync_nosensor.yaml    # Hardware-Variante: Basis-Lüftersteuerung ohne Sensoren
├── ventosync_NTConly.yaml     # Hardware-Variante: Basis-Lüftersteuerung nur mit NTCs
├── ventosync_sgp41.yaml       # Hardware-Variante: SGP41 + SHT45 VOC-Sensorboard
├── ventosync_v2_nosensor.yaml # PCB-v2.0-Variante: Basis-Lüftersteuerung ohne Sensoren
├── ventosync_v2_scd43_only.yaml # PCB-v2.0-Variante: nur SCD43-CO2-Sensorboard
├── ventosync_v2_sgp41.yaml    # PCB-v2.0-Variante: SGP41 + SHT45 VOC-Sensorboard
├── ventosync_nosensor_btproxy.yaml # Experimentell: nosensor + Bluetooth-Proxy (eigene Partitionstabelle)
├── upload_all.sh              # Batch-Kompilierungs- & OTA-Upload-Skript für alle Geräte
├── web_installer/             # Browser-Installer für GitHub Pages (ESP Web Tools)
├── version_bump.py            # Versionserhöhung bei lokalen Builds (nicht in der CI)
└── version.json               # Aktuelle semantische Firmware-Version & Release-Metadaten
```

---

## 🏗️ Code-Architektur & Wartbarkeit

### Mehrstufige modulare Architektur

Um dauerhafte 24/7-Stabilität, langfristige Wartbarkeit und saubere Codequalität zu gewährleisten, setzt VentoSync auf eine strikt entkoppelte Schichtenarchitektur:

- **Strikte YAML-Modularisierung (`packages/`)**: Aufteilung in 9 thematische Domänenpakete (`base`, `board`, `communication`, `globals`, `io`, `sensors`, `actuators`, `integration`, `ui`). Sensor-Mocks (`mock_*.yaml`) sorgen für saubere Fallbacks ohne Kompilierfehler oder Log-Spamming bei verschiedenen Hardware-Varianten.
- **Nativer C++ Hilfsbibliotheks-Kern (`components/helpers/`)**: Komplexe Lambdas wurden aus dem YAML-Code in typensichere C++ Header ausgelagert (PID-Regelung, ESP-NOW Status-Synchronisation, Taster-/LED-Handler). Hardware-unabhängige Logik liegt in `components/ventilation_logic/` und der State-Machine und wird in der CI durch native C++ Unit-Tests (ASan/UBSan) abgedeckt; die an ESPHome gebundenen Helper laufen in einer Gerätesimulation (`tests/device_sim/`: mehrere vollständige Geräte über einen simulierten ESP-NOW-Funk), und das Web-Dashboard wird in einem Browser getestet. Unter 90 % Abdeckung schlägt die CI fehl.
- **Laufzeit- & Performance-Optimierungen**: Thread-sichere Eventverarbeitung mit `std::lock_guard`, Move-Semantik, NaN-sicherer PID-Regler, Flash-Schonung (8h NVS-Pufferung) und kombinierte NTC-Filterung (`filter_ntc_combined`).
- **Deterministischer Boot-Ablauf**: Mehrstufige Initialisierungssequenz (`on_boot` Priorität -10) mit Peer-Wiederherstellung aus dem Cache, verzögertem Discovery-Broadcast und LED-Hardware-Selbsttest.

> 👉 *Ausführliche Paket-Strukturen, C++ Architekturdetails, Vorher-Nachher-Codebeispiele, Stabilitätsmaßnahmen und das Boot-Ablaufdiagramm siehe [📄 Code-Architektur & Wartbarkeit Guide](documentation/de/de_code-architecture-and-maintainability.md).*

---

## 🚀 Automatisierte Release & Versionierung

Jeder Merge in `master` veröffentlicht ein Firmware-Release; die Version wird pro Pull Request gepflegt:

- **Eine Version pro PR**: `version.json` ist die einzige Quelle der Wahrheit. Jeder Firmware-PR erhöht sie einmal und ergänzt den passenden obersten Eintrag in `CHANGELOG.md`; reine Doku-/Tooling-PRs tragen stattdessen das Label `no-release`.
- **Version Guard**: Ein verpflichtender PR-Check (`.github/scripts/check_version.py`) prüft, dass die Version höher als auf `master` ist, zum obersten CHANGELOG-Eintrag passt und ihr Tag noch nicht existiert.
- **CI-Builds**: Die Firmware-Varianten stehen an einer Stelle in `.github/variants.json`. Pull Requests führen die Unit-Tests, die Gerätesimulation, die Dashboard- und Skript-Tests, eine Konsistenzprüfung (Variantenliste, Werkseinstellungen YAML ↔ C++), die YAML-Validierung aller Varianten und die Firmware-Builds von `ventosync-full` und `ventosync-v2-sgp41` aus; nach dem Merge werden alle 11 Varianten (inkl. der generierten MQTT-Variante) gebaut.
- **Release**: Der Merge erzeugt das GitHub-Release `v<version>` mit `.ota.bin` / `.factory.bin` und einem OTA-Manifest pro Variante; die Release-Notes sind der oberste CHANGELOG-Abschnitt. Ein bestehender Tag wird nie überschrieben.
- **OTA & Transparenz**: Die Geräte finden Updates über ihr Varianten-Manifest (`update.firmware_update`); die Version wird in Home Assistant (`sensor.projektversion`) und im lokalen Web-Dashboard angezeigt.
- **Lokale Builds**: `version_bump.py` erhöht die Version nur bei lokalen Builds (`esphome compile`, `upload_all.sh`) — solche Erhöhungen werden nie committet.

---

## 🙏 Danksagungen / Credits

Ein besonderer Dank gilt **[patrickcollins12](https://github.com/patrickcollins12)** für sein hervorragendes Projekt **[ESPHome Fan Controller](https://github.com/patrickcollins12/esphome-fan-controller)**. Seine Implementierung und Erläuterungen zur Nutzung des [ESPHome PID Climate](https://esphome.io/components/climate/pid/) Moduls für geräuschlose (lautlose) stufenlose PWM-Lüftersteuerungen dienten als maßgebliche Inspiration und Grundlage für die CO2- und Feuchtigkeitsautomatik in diesem Projekt.

---

## ⚠️ Sicherheitshinweise

> [!CAUTION]
> **230V-Netzspannungsgefahr:** Während die VentoSync Steuerlogik und der Lüfterkreis im sicheren Kleinspannungsbereich (12V / 3,3V DC) arbeiten, ist das interne Netzteil direkt an die **230V-Netzspannung** angeschlossen.
> 
> Schalte vor dem Öffnen des Gehäuses unbedingt den Leitungsschutzschalter am Sicherungskasten spannungsfrei. Installation und 230V-Netzanschluss **MÜSSEN zwingend durch eine qualifizierte Elektrofachkraft** gemäß den geltenden VDE- und Sicherheitsvorschriften ausgeführt werden!
> 
> *Bitte beachte die spezifischen Installations- und Sicherheitsrichtlinien im Abschnitt [PCB-Montage](#-pcb-montage--lüfter-verdrahtung) sowie im [Hardware- & Verdrahtungs-Guide](documentation/de/de_hardware-and-wiring.md).*

---

## ⚖️ Rechtlicher Haftungsausschluss

Dieses Projekt ist eine unabhängige Open-Source-Entwicklung. Es steht in **keiner** Verbindung zu der **VentoMaxx GmbH** und wird von dieser weder unterstützt noch empfohlen. Die Verwendung des Markennamens „VentoMaxx“ dient ausschließlich Identifikations- und Kompatibilitätszwecken.

Obwohl alle Anstrengungen unternommen wurden, um die Sicherheit und Funktionalität dieser Firmware und des zugehörigen PCB-Designs zu gewährleisten, übernimmt der Endbenutzer die volle Verantwortung für die Installation, Verkabelung und Nutzung. Modifikationen an Ihrem Lüftungsgerät können zum Erlöschen der Garantie führen und sollten nur von qualifiziertem Fachpersonal durchgeführt werden.

---

## 🤝 Mitmachen & Sicherheit

Fehlerberichte, Messwerte von echten Geräten und Pull Requests sind willkommen — bitte die Issue-Formulare nutzen und vorher [CONTRIBUTING.md](CONTRIBUTING.md) lesen (Englisch; Issues dürfen auf Deutsch sein). Sicherheitslücken bitte vertraulich melden, wie in [SECURITY.md](SECURITY.md) beschrieben, nie als öffentliches Issue.

---

## 📜 Lizenz

Dieses Projekt steht unter der [GNU General Public License v3.0 (GPLv3)](LICENSE).
Feel free to fork & improve!

---

**Made with ❤️ and ESPHome**
