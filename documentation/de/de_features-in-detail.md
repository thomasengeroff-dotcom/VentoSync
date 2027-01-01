# ✨ Funktionen im Detail

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_features-in-detail.md)

Alle Funktionen von VentoSync ausführlich: Betriebsmodi, Sensorik, Regelung, Stromverbrauch, Integration und Wärmerückgewinnung. Den schnellen Überblick gibt die [README](../../Readme_de.md).

## 📑 Inhalt

- [🚀 Zusammenfassung & Überblick](#-zusammenfassung--überblick)
- [⚙️ Intelligente Betriebsmodi](#️-intelligente-betriebsmodi)
- [🛡️ Präzisions-Sensorik & Monitoring](#️-präzisions-sensorik--monitoring)
- [⚡ Extrem niedriger Stromverbrauch](#-extrem-niedriger-stromverbrauch)
- [🖥️ Native Bedienung am Gerät](#️-native-bedienung-am-gerät)
- [🏠 Home Assistant Integration](#-home-assistant-integration)
- [📊 VentoSync Dashboard - Lokales Web-Dashboard](#-ventosync-dashboard---lokales-web-dashboard)
- [📡 ESP-NOW: Kabellose Autonomie](#-esp-now-kabellose-autonomie)
- [🧠 Wärmerückgewinnung - So funktioniert's](#-wärmerückgewinnung---so-funktionierts)
  - [Grundprinzip & Übersicht](#grundprinzip--übersicht)
- [Motivation](#motivation)

---

## 🚀 Zusammenfassung & Überblick

Dieses Open-Source-Projekt bietet eine professionelle, dezentrale Lüftungssteuerung basierend auf ESPHome. Es ersetzt die Steuerung der VentoMaxx V-WRG Serie mittels einer eigens dafür entwickelten Platine (PCB) und steuert damit den reversierbaren 12V Lüfter zur Wärmerückgewinnung, überwacht optional die Luftqualität mit einem von zwei steckbaren Sensirion-Sensorboards: Das **SCD43-Board** misst echtes CO2, Feuchte und Temperatur – ideal für Wohn-, Schlaf- und Arbeitszimmer, in denen vor allem Menschen die Quelle sind –, das **SGP41 + SHT45-Board** misst VOC und NOx (Stickoxide), Feuchte und Temperatur – gedacht für Küchen und Räume mit Kamin oder anderen Verbrennungsgeräten, in denen Kochdünste und Verbrennungsgase die Luft verschlechtern, während der CO2-Wert niedrig bleibt; ein NOx-Ereignis (z. B. Gasherd) kann eine raumweite Stoßlüftung auslösen. VentoSync berechnet die effektive Wärmerückgewinnung, zeigt in Home Assistant an, was die Lüftung gerade macht und warum, und nutzt das **originale VentoMaxx Bedienpanel** für eine nahtlose Integration und intuitive Steuerung. Darüber hinaus kann optional ein Radar-Sensor zur Anwesenheitserkennung integriert werden, der unsichtbar hinter der Blende des Lüftungsgerätes montiert werden kann.
Die Kommunikation zwischen den einzelnen Lüftungsgeräten erfolgt über das ESP-NOW Protokoll, sodass kein WLAN oder eine zentrale Steuereinheit erforderlich sind (die Kommunikation über die Stromleitungen, welche Ventomaxx nutzt, wird nicht verwendet).

> 💡 **Kompatibilität:** Die Steuerung funktioniert prinzipiell für jede dezentrale Wohnraumlüftung mit einem reversierbaren 12V Lüfter (3-PIN oder 4-PIN PWM). Sie wurde jedoch **speziell als Ersatz für die VentoMaxx V-WRG Serie** entwickelt. Die Hardware (PCB-Layout/Größe und Bedienpanel) ist damit explizit für die VentoMaxx V-WRG Serie optimiert und muss für andere Hersteller ggf. angepasst werden. Das PCB ist so konzipiert, dass es exakt in das Gehäuse der VentoMaxx V-WRG Serie passt und die vorhandenen Befestigungspunkte nutzt.
>
> Achtung: Diese Lösung ist nicht kompatibel mit der VentoMaxx ZR-WRG Serie, da diese eine zentrale Steuereinheit nutzt! Eine Anpassung an die ZR-WRG Serie ist möglich, aber derzeit nicht umgesetzt.

---

## ⚙️ Intelligente Betriebsmodi

Alle Geräte in einem Raum finden sich beim Start oder Raumwechsel vollautomatisch über eine **dynamische ESP-NOW Discovery** und kommunizieren anschließend effizient via Unicast. Nach einem Neustart übernimmt jedes Gerät, auch der Master, den Zustand des laufenden Raums (Master seit 1.1.7).

- 🤖 **Smart-Automatik**: Vollautomatische Steuerung für maximalen Komfort und Effizienz. Standardbetrieb in Wärmerückgewinnung (Push-Pull) mit dynamischer PID-Regelung für CO2 (SCD43-Board) bzw. den VOC-Index (SGP41 + SHT45-Board, als CO2-Äquivalent) und Luftfeuchtigkeit unter Einbezug aktueller Außenluftbedingungen. Mit dem SGP41-Board reagiert eine optionale **NOx-Stoßlüftung** auf Gasherd und Kamin (und bricht sich selbst ab, wenn das NOx von draußen kommt). Im Sommer wird Querlüftung zur passiven nächtlichen Kühlung automatisch aktiviert, wenn es außen mindestens 1,5 °C kühler ist als innen und der Raum über der Schwelle liegt (Standard 22 °C; benötigt `binary_sensor.sommerbetrieb` aus Home Assistant). CO2- und Feuchteregelung arbeiten dabei **raumweit**: Jedes Gerät teilt den Bedarf seiner eigenen Sensoren, und der Raum folgt dem **höchsten Bedarf** (Raumweite Bedarfsfusion). Dadurch regeln auch Geräte ohne eigene Sensoren ihre Lüftungsintensität korrekt hoch, wenn ein anderes Gerät im Raum hohe CO2- oder Feuchtewerte erkennt. Die Stufen-Taste (oder der HA-Slider) **übersteuert** die Automatik vorübergehend raumweit (30–300 min), und `Automatik-Status` zeigt in Home Assistant jederzeit an, was die Automatik gerade macht und warum. *→ [Vollständige Details und Zeitbeispiele in 📄 Betriebsmodi & Programmlogik](de_operating-modes.md)*
- 🔄 **Effiziente Wärmerückgewinnung**: Zyklischer, bidirektionaler Betrieb (Push-Pull) zur Maximierung der Energieeffizienz. Während die automatische CO2- und Feuchteregelung inaktiv ist, kann eine irgendwo im Raum erkannte Radar-Anwesenheit die Lüfterstufe aller Geräte um einen einstellbaren Versatz (-5 … +5) verschieben.
- 💨 **Querlüftung (Sommerbetrieb)**: Konstanter Luftstrom ohne Richtungswechsel (Phase-A-Geräte saugen an, Phase-B-Geräte blasen gleichzeitig ab für einen spürbaren Durchzug zur passiven Nachtkühlung). Mit Timer (danach zurück in den vorherigen Modus) oder als Dauerbetrieb (Dauer `0`).
- 🚀 **Stoßlüftung**: Intervalllüftung für schnellen Luftaustausch. Das Gerät lüftet für 15 Minuten **in eine Richtung** (Phase A rein, Phase B raus) mit der **manuell gewählten Intensität** und pausiert anschließend für 105 Minuten, um Feuchtigkeit effektiv abzuführen und den Keramikspeicher zu regenerieren. Danach wiederholt sich der Zyklus; jeder zweite Durchgang tauscht die Richtung. Alle Geräte eines Raums folgen dem Ablauf des Masters.
- ❄️ **Frostschutz** *(1.3.0)*: Unter 2 °C Außentemperatur tauschen die Geräte beim Durchlüften alle 15 Minuten paarweise die Richtung (unter −10 °C alle 8 Minuten), damit der Keramikspeicher nicht einfriert; die Stoßlüftung verkürzt sich unter −10 °C auf 5 Minuten. Home Assistant und das Web-Dashboard zeigen eine Meldung. *→ [Details](de_comfort-and-safety-features.md#️-frostschutz)*
- 🌡️ **Aus (Monitoring-Modus)**: Die Lüfter des ganzen Raums werden gestoppt (0 RPM), aber alle Sensoren (CO2 / VOC / NOx, Temperatur, Feuchte, Radar), WLAN und das Web-Dashboard bleiben für lückenlose Messdaten in Home Assistant aktiv. Einschalten an einem beliebigen Gerät (Power-Taste, HA, Dashboard) stellt für den ganzen Raum den zuletzt aktiven Modus wieder her.

---

## 🛡️ Präzisions-Sensorik & Monitoring

- 🌡️ **Luftqualität & Klimadaten — modulare Sensorboards**: Zwei steckbare Sensirion-Boards passen auf denselben Anschluss (H2) der Hauptplatine; jeder Raum bekommt das, das zu seiner Luft passt:
  - ✅ **SCD43-Board** (Wohn-, Schlaf-, Arbeitszimmer): [Sensirion SCD43](https://sensirion.com/de/produkte/katalog/SCD43) mit **photoakustischer Messung** für echtes CO2 (400–5000 ppm) statt berechneter Äquivalente, dazu Temperatur und Feuchte. Datenblatt der SCD4x-Familie (v1.7): `EasyEDA-Pro/components/SCD4x-Sensirion.pdf`
  - ✅ **SGP41 + SHT45-Board** (Küche, Räume mit Kamin / Verbrennungsgeräten): Sensirion **SGP41** VOC- und **NOx**-Index (Kochdünste, Gerüche, Gasherd, Kamin) und **SHT45** Temperatur/Feuchte (±1 % r.F. / ±0,1 °C, thermisch vom SGP41 entkoppelt und für dessen Feuchtekompensation genutzt). Der VOC-Index steuert die Automatik als CO2-Äquivalent, der NOx-Index die optionale NOx-Stoßlüftung.
  - 🛡️ **Sensorausfall-Erkennung**: Antwortet ein Board nicht mehr, werden seine Werte nach 2 Minuten „nicht verfügbar“ – die Regelung läuft nie auf eingefrorenen Werten. Seit 1.1.9 meldet das Gerät einen ausgefallenen CO2- oder VOC-Sensor außerdem im Automatik-Status und als Störungssensor in Home Assistant.
  - ⚠️ **Hinweis:** Das SCD43-Board (v1.0) ist seit VentoSync 1.0 im Einsatz; das SGP41 + SHT45-Board (v1.0) wird von der Firmware unterstützt. Es wird die Firmware-Variante geflasht, die zu den bestückten Sensoren passt — `ventosync_scd43_only.yaml` / `ventosync_v2_scd43_only.yaml` für das SCD43-Board, `ventosync_sgp41.yaml` / `ventosync_v2_sgp41.yaml` für das SGP41 + SHT45-Board (siehe [Konfiguration & Kompilierung](de_build-from-source.md#️-konfiguration--kompilierung)).
  - 🏔️ **Luftdruckmessung & Hardware-Schutz via BMP390 / BMP388**: Der hochpräzise Barometer-Sensor [Bosch BMP390](https://www.bosch-sensortec.com/en/products/environmental-sensors/pressure-sensors/pressure-sensors-bmp390.html) (PCB v1; PCB v2 trägt den pin- und treiberkompatiblen BMP388, da der BMP390 bei JLCPCB nicht lieferbar war) liefert nicht nur lokale Wetterdaten und barometrische Kompensation für den SCD43, sondern fungiert auch als **Sicherheitswächter für das Traco-Netzteil**:
    - **Automatisches Derating-Management**: Überwachung der Innentemperatur im Gehäuse des Lüftungsgerätes zur Einhaltung der Traco-Spezifikationen.
    - **Not-Abschaltung**: Bei kritischen Temperaturen (>60°C) startet ein Sicherheits-Protokoll (Lüfterstopp für mindestens 60 min, bis die Platine unter 48°C abgekühlt ist), um die Hardware vor Überhitzung zu schützen und eine entsprechende Warnung an Home Assistant zu senden.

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

    > **Voraussetzung:** Die Außenluftfeuchte kommt aus Home Assistant (`sensor.outdoor_humidity`, [Einrichtung](de_humidity-management.md)). Ohne gültigen Wert bleibt der Feuchte-Bedarf inaktiv.

    Falls die Innen- oder die Außentemperatur fehlt, greift ein Fallback, der die relative Feuchtigkeit direkt vergleicht. Details im [📄 Smart-Automatik Modus (Auto-Logik)](de_smart-automatic-logic.md).
- 📊 **Echte VentoMaxx V-Kennlinie**: Basierend auf den physikalischen Parametern der Original-Hardware (50% PWM = Stopp-Zone), wurde die Kennlinie jedoch in den niedrigeren Stufen (Stufe 1-6) feiner abgestimmt, um akustisch noch dezenter zu bleiben.
- 🌀 **Wählbarer Lüftertyp** *(1.1.0)*: Neben dem Original-Lüfter wird der vollständig reversierbare **ebm-papst AxiRev 126** unterstützt (Einstellung *Lüftertyp* in HA, im Web-Dashboard und im Einrichtungs-Assistenten). Sein eigenes Stufenprofil verteilt die 10 Stufen gleichmäßig von 893 U/min (17 m³/h, wie Stufe 1 des Original-Lüfters) bis 2310 U/min (≈ 44 m³/h, etwa das Maximum des Original-Lüfters); seine lauteren Drehzahlen darüber werden nicht genutzt (1.1.4). Seine PWM-Werte sind auf die VentoSync-Platine kalibriert (1.1.3), sodass Zu- und Abluft gleich schnell laufen; *Lüfter Drehzahl* zeigt immer den gemessenen Wert. Siehe [Lüftertypen](de_hardware-and-wiring.md#lüftertypen-lüftertyp).
- 🪟 **Fenstersperre (Window Guard)**: Automatischer raumweiter Lüftungsstopp bei offenen Fenstern mit 5s Verzögerung, automatischem Fortsetzen, Master-LED-Feedback und Schaltern zum Ignorieren je Gerät. Home Assistant sendet den Fensterstatus mit der API-Action `set_window_open` an ein beliebiges Gerät des Raums; er wird per ESP-NOW raumweit geteilt.
  > 👉 *Einrichtungsanleitung & Details: [📄 Fenstersperre Setup Guide](de_window-guard-ha-setup.md).*
- ❄️🔥 **Klima-Koordination (Smart Climate Control)**: Solange die Raumklimaanlage aktiv ist, drosselt die `Smart-Automatik` auf eine reine CO2-Regelung (gelockertes Ziel 1200 ppm, Lüfter-Obergrenze Stufe 3, erzwungene Wärmerückgewinnung), damit die Lüftung keine heiße Außenluft importiert. CO2-Notfall (1500 ppm) und Schimmelschutz (70 % rH) stellen die volle Regelung automatisch wieder her; die Freigabe ist entprellt (120 s).
  > 👉 *Konzept, Zustandsautomat & HA-Template-Sensor: [📄 Intelligente Klimaanlagen-Koordination](de_smart-climate-control.md).*
- 🔥 **NOx-Stoßlüftung (SGP41 + SHT45 Board)**: In der Smart-Automatik erhöht ein NOx-Ereignis (Gasherd, Kamin) die Lüftung des Raums für begrenzte Zeit auf die Automatik-Maximalstufe (Schwelle 20–100 in HA einstellbar, 10 min Nachlauf, max. 60 min). Sinkt das NOx nicht, während Außenluft hereingeblasen wird, kommt es von draußen, und die Stoßlüftung wird sofort abgebrochen. Raumweiter Schalter `NOx-Stoßlüftung`, standardmäßig aus.
- 💨 **CO2-Intensivlüftung** *(1.4.0)*: Bleibt der CO2-Wert in der Smart-Automatik trotz hoher Lüfterstufe 15 Minuten über dem Startwert (Standard 1200 ppm), lüftet der ganze Raum ohne Wärmerückgewinnung in eine Richtung, bis der Zielwert (800 ppm) oder die Höchstdauer (60 min) erreicht ist. Alle drei Werte sind in Home Assistant und im Web-Dashboard einstellbar. *→ [Details](de_smart-automatic-logic.md#10-co2-intensivlüftung-seit-140)*
- 🌙 **Nachtbetrieb** *(1.8.0)*: Zwischen zwei einstellbaren Uhrzeiten läuft die Smart-Automatik höchstens auf einer gewählten Stufe (Standard 3, ab Werk aus), damit es nachts leise bleibt. Ab 2000 ppm CO2 darf sie wieder stärker lüften. *→ [Details](de_smart-automatic-logic.md#11-nachtbetrieb-seit-180)*
- 💬 **Automatik-Status & HA-Ereignis**: `sensor.automatik_status` erklärt, was der Lüfter macht und warum (z. B. `CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5`, `NOx-Stoßlüftung: Index 85 → Stufe 7`); `sensor.automatik_grund` liefert den Grund als Schlüssel, und die Ereignis-Entität `Lüftung Ereignis` löst bei jedem (stabilen) Grundwechsel und bei NOx-Abbrüchen aus — bereit für HA-Automationen.
  > 👉 *Details: [📄 Smart-Automatik Logik – Abschnitte 8 und 9](de_smart-automatic-logic.md#8-nox-stoßlüftung-sgp41--sht45-board-seit-01038).*

- 🌟 **Erweiterte Komfort- & Schutzfunktionen**:
  - 📈 **Phasen-Kontinuität & Sanftanlauf**: Proportionalskalierung bei Stufenwechseln und sanfte Geschwindigkeitsübergänge (~10 % der vollen Geschwindigkeit pro Sekunde, Richtungswechsel immer über den Stillstand) für minimalen Verschleiß und leisen Betrieb.
  - 🔄 **Echtzeit-Diagnose**: Klartext-Richtungsanzeige (*Zuluft*, *Abluft*, *Stillstand*) und Drehzahl (Original-Lüfter: berechnet, 4200 RPM @ 100%; AxiRev 126: per Tacho gemessen).
  - 🚨 **Lüfterüberwachung** *(1.6.0, AxiRev 126)*: meldet einen blockierten, defekten oder viel zu langsamen Lüfter per Push-Nachricht, in Home Assistant und im Web-Dashboard. *→ [Details](de_comfort-and-safety-features.md#-lüfterüberwachung-axirev-126)*
  - 🔔 **Sensorausfall & Feuchte-Warnung** *(1.6.0, mit Sensorplatine)*: Push-Nachricht mit Tipp, wenn ein Sensor keine Werte mehr liefert oder die Luft länger als 2 Stunden zu feucht ist. *→ [Details](de_comfort-and-safety-features.md#-sensorausfall--feuchte-warnung)*
  - 🌴 **Urlaubsmodus**: Automatischer Energiesparbetrieb mit konfigurierbarem Modus/Stufe bei längerer Abwesenheit.
  - 🔒 **Kindersicherung**: Sperrung der Gerätetasten über Home Assistant oder per Tastendruck (Modus-Taste 5s halten) mit LED-Feedback.
  > 👉 *Ausführliche Dokumentation, Parameter & Funktionsweise siehe [📄 Komfort- und Sicherheitsfunktionen](de_comfort-and-safety-features.md).*

---

## ⚡ Extrem niedriger Stromverbrauch

Das VentoMaxx System mit dieser ESPHome Steuerung arbeitet überragend effizient. Durch die Nutzung eines hochwertigen Traco-Netzteils und der präzisen PWM-Steuerung des ebm-papst Motors liegt die reine Wirkleistung (gemessen an 230V) in einem Bereich, der viele kommerzielle Anlagen deutlich unterbietet:

- **Stufe 1 (Grundlüftung):** ~2,7 - 2,9 Watt *(ca. 7,36 € / Jahr)*
- **Stufe 5 (Erhöhte Last):** ~3,2 - 3,7 Watt *(ca. 9,10 € / Jahr)*
- **Stufe 10 (Maximalleistung):** ~5,0 - 6,0 Watt *(ca. 15,75 € / Jahr, gerechnet mit dem oberen Wert von 6,0 W)*

Selbst bei ganzjährigem 24/7-Dauerbetrieb auf der *absoluten Maximalstufe (10)* belaufen sich die nominellen Stromkosten (bei 0,30 €/kWh) auf lediglich rund 15 Euro im Jahr. Im meist genutzten Automatik-Modus (Werte pendeln nachts oder bei Abwesenheit auf Stufe 1 bis 3) liegen die realen Betriebskosten bei extrem sparsamen **ca. 7 bis 8,50 Euro pro Jahr** für die gesamte Einheit.

> **Hinweis**: Es handelt sich hierbei um keine 100% akkurate Labormessung. Ich habe diese Werte mittels eines Shelly 1PM mini ermittelt.

*Besonders bemerkenswert: In diese Messwerte ist der durchgängige Betrieb aller verbauten Komponenten eingeflossen – inklusive der ESP32-Steuerung (WLAN/ESP-NOW), der Klima- und CO2-Sensoren sowie dem kontinuierlich messenden mmWave-Radar-Anwesenheitssensor!*

---

## 🖥️ Native Bedienung am Gerät

Das originale Bedienpanel des VentoMaxx V-WRG-1 (9 LEDs, 3 Taster) bleibt vollständig erhalten und wird um 10 Lüftungsstufen, synchrone Gruppen-Aktivierung in Echtzeit sowie automatisches Dimmen aufgewertet.

![Bedienung am Lüftungsgerät](../../images/Ventomax%20V-WRG-1/PXL_20260128_232625674.jpg)

> 👉 *Für eine schnelle Tastenübersicht siehe [Bedienpanel am Gerät](de_control-and-settings.md#️-bedienpanel-ventomaxx-style) oder die ausführliche [📄 Bedienungsanleitung Lüftungsgerät](de_control-panel-operation.md).*
>
> 📘 *Für Bewohner: Die [📄 Geräte-Bedienungsanleitung (User Guide)](de_device-user-guide.md) erklärt Tasten, LEDs und alle Blink-/Fehlercodes ohne technisches Vorwissen.*

---

## 🏠 Home Assistant Integration

**Vollständige Home Assistant Integration**: Native Unterstützung der **ESPHome Native API** für hochperformantes Echtzeit-Monitoring und Steuerung. Im Gegensatz zum herkömmlichen MQTT nutzt die Native API hochoptimierte Protocol Buffers für minimale Latenz und geringsten Ressourcenverbrauch.

- **Sofortige Synchronisierung**: Zustandsänderungen werden sofort übertragen, mit bis zu 10-mal kleineren Nachrichtengrößen als bei MQTT.
- **Zero-Configuration**: Automatische Erkennung in Home Assistant – keine manuelle Einrichtung von Entitäten oder ein MQTT-Broker erforderlich.
- **Verschlüsselt & Sicher**: Ende-zu-Ende verschlüsselte Kommunikation mit Home Assistant (ESPHome Native API Verschlüsselung auf Basis des Noise-Protokolls); Home Assistant legt je Gerät einen eigenen Schlüssel fest, einzutippen ist nichts (seit 1.2.0).

**Hybride Integrations-Philosophie**: Während der **Hauptfokus** von VentoSync auf einer tiefen und nahtlosen Integration in **Home Assistant** liegt, bietet das Projekt auch eine leistungsstarke Alternative. Durch das integrierte **lokale Web-Dashboard** kann das System als **voll funktionsfähige Standalone-Lösung** genutzt werden. Dies ermöglicht es Anwendern, die automatische CO2-/VOC-Lüftung, alle manuellen Modi, die Einstellungen (außer der LED-Helligkeit) und die Sensordiagnose zu nutzen, ohne jemals eine Home Assistant-Instanz einrichten oder warten zu müssen. Nur Funktionen, die Daten aus Home Assistant brauchen, bleiben ohne sie inaktiv: Feuchteregelung (Außenluftfeuchte `sensor.outdoor_humidity`), Sommerkühlung (`binary_sensor.sommerbetrieb`), Fenstersperre, Klima-Koordination und der Auslöser des Urlaubsmodus.

> 🔌 **MQTT für externe Systeme**: VentoSync unterstützt optional die MQTT-Veröffentlichung zur Integration mit Node-RED, openHAB, ioBroker und anderen MQTT-basierten Plattformen — ohne die native Home Assistant-Integration zu beeinflussen. Siehe [📄 MQTT-Integrations-Leitfaden](de_mqtt-integration.md) für die Einrichtung.

> 📶 **Bluetooth-Proxy (experimentell)**: Die Variante `ventosync_nosensor_btproxy.yaml` macht das Gerät zum [Bluetooth-Proxy](https://esphome.io/components/bluetooth_proxy/) für Home Assistant und empfängt BLE-Geräte im Raum. Er ist standardmäßig aus und wird pro Gerät in Home Assistant oder im Web-Dashboard eingeschaltet. Weil der Bluetooth-Stack ~610 KB belegt und der 4-MB-Flash sonst zu klein ist, nutzt die Variante eine eigene Partitionstabelle – die Erstinstallation braucht einen **USB-Flash**, und die Gerätekonfiguration wird zurückgesetzt. Hintergründe, Messwerte und Grenzen: [📄 Bluetooth-Proxy-Leitfaden](de_bluetooth-proxy.md).

---

## 📊 VentoSync Dashboard - Lokales Web-Dashboard

Für VentoSync ist kein Home Assistant oder Smart-Home-Server zwingend erforderlich: Jedes Lüftungsgerät stellt eine eigene, direkt im Webbrowser (auf Smartphone, Tablet oder PC) aufrufbare Benutzeroberfläche bereit — so kannst du Raumluftwerte live überwachen, Betriebsmodi steuern und Einstellungen vornehmen, ganz ohne App- oder Software-Installation. Seit 0.10.49 speichert das Gerät einen **24-h-Verlauf** (5-Minuten-Mittel von CO2, Raumklima, Lüfterstufe, Bedarf und Wärmerückgewinnung, mit Min / Mittel / Max), schickt Live-Werte per Server-Sent Events, zeigt einen Verbindungsabbruch an, bestätigt jede Änderung und verlinkt die Dashboards der anderen Geräte im Raum. Die Kachel *Einstellungen* ist standardmäßig zugeklappt (seit 1.0.0), damit zuerst der Status zu sehen ist. Seit 1.0.3 hat die Luftqualität zwei Kacheln: was dieses Gerät misst und die Raumwerte, mit denen die Smart-Automatik arbeitet. Seit 1.5.0 zeigt die Seite den Raum mit **animiertem Luftstrom**, führt ein **Ereignisprotokoll** und lädt die Messwerte der letzten 24 Stunden als **Excel-Datei** herunter.

<p align="center">
  <img src="../screenshots/wrg-dashboard1.png" alt="WRG Dashboard: Raumansicht mit Luftstrom und Kennzahlen" width="48%" />
  &nbsp;
  <img src="../screenshots/wrg-dashboard2.png" alt="WRG Dashboard: Geräte im Raum, Ereignisprotokoll und 24-h-Verlauf" width="48%" />
</p>

Seit 1.9.0 erklärt der **[Komfort-Assistent](de_comfort-wizard.md)** alle erweiterten Einstellungen Schritt für Schritt, mit Bildern, die den eingestellten Werten folgen. Seit 1.10.0 lassen sich die Einstellungen eines Geräts als Datei sichern, seit 1.11.0 auch direkt über das WLAN auf andere Geräte und ganze Räume [übertragen](de_local-web-dashboard.md#-einstellungen-übertragen-1100).

> 👉 *Das Dashboard ist die Webseite des Geräts unter `http://<geräte-ip>/` (seit 0.10.55 anstelle der nativen ESPHome-Seite; der „Besuchen“-Link in Home Assistant öffnet es). Die Seite ist auch ohne Internetzugang vollständig gestaltet, z. B. im Fallback-Hotspot (seit 0.10.57); nur die Diagramme brauchen Internet (Chart.js, seit 1.1.6 eine feste Version, per Integritäts-Hash geprüft). Vollständige Funktionsübersicht und ESP-NOW Live-Visualisierung siehe [📄 Lokales Web-Dashboard Guide](de_local-web-dashboard.md).*

---

## 📡 ESP-NOW: Kabellose Autonomie

Die VentoSync-Geräte kommunizieren direkt untereinander über [ESP-NOW](https://esphome.io/components/espnow.html) — ein schnelles, verbindungsloses 2,4-GHz-Funkprotokoll von Espressif.

Ich habe mich hier bewusst **gegen die fehleranfällige Kommunikation über die Stromleitung (Powerline / PLC)** wie beim originalen VentoMaxx-System entschieden: Die Datenübertragung über das 230V-Stromnetz leidet im Alltag oft unter Phasenproblemen und Störsignalen, während herkömmliches WLAN von einem funktionierenden Router abhängt. **ESP-NOW** bietet den idealen, modernen Mittelweg — eine extrem zuverlässige, blitzschnelle und direkte Funkverbindung, die vollkommen autonom und unabhängig vom normalen WLAN-Netzwerk arbeitet und keinerlei Steuerleitungen erfordert.

<p align="center">
  <img src="../../EasyEDA-Pro/PCB%20mounting/PCB-ANT-in-Gehäuse.jpg" alt="Externe Antenne im Gehäuse" width="500" />
</p>

> 👉 *Ausführliche Details zu Protokoll v19 (authentifizierte Frames), dynamischer Raum-Discovery, Unicast-Architektur und Antennen-Optimierung siehe [📄 ESP-NOW Kommunikation Guide](de_esp-now-communication.md).*

---

## 🧠 Wärmerückgewinnung - So funktioniert's

### Grundprinzip & Übersicht

VentoSync nutzt einen hocheffizienten **Keramik-Wärmespeicher** (regenerativer Rekuperator), um wertvolle Heizenergie beim Lüften im Raum zu halten:

- **Zyklischer Push-Pull-Betrieb**: Der Lüfter wechselt zyklisch in adaptiven **50 s bis 70 s pro Richtung** (stufenabhängig) zwischen Abluft (Wärmespeicherung im Keramikkern) und Zuluft (Erwärmung der frischen Außenluft).
- **Synchronisierter Paarbetrieb**: Geräte im selben Raum synchronisieren sich über **ESP-NOW Unicast**. Während ein Gerät frische Luft zuführt, führt das Partnergerät verbrauchte Luft ab – für einen kontinuierlichen, zugfreien Luftaustausch ohne Druckschwankungen.
- **Phasen-synchrone NTC-Temperaturstabilisierung**: Innen- und Außen-NTC-Thermistoren nutzen eine optimierte C++ Filter-Pipeline (`filter_ntc_combined`) mit thermischer Einschwingzeit und saisonaler Min/Max-Selektion für verlässliche Temperaturwerte.
- **Energiebasierte Effizienzberechnung (DIN EN 13141-8)**: Anstelle ungenauer Momentanwerte berechnet das System den thermodynamischen Wirkungsgrad ($\eta_{WRG}$ bis zu ~85%) über eine **numerische Trapez-Integration** über den gesamten Zyklus und ermittelt die tatsächlich **rückgewonnene Wärmeenergie in Wattstunden (Wh)** anhand kalibrierter Volumenstrom-Kennlinien.
- **Zulufttemperatur nach WRG** *(seit 0.10.51)*: In der Zuluft-Phase misst der Innen-NTC die gerade von der Keramik erwärmte Luft. Ihr Mittelwert je Phase wird als `sensor.temp_zuluft_nach_wrg` („Temp. Zuluft (nach WRG)“) veröffentlicht und im Web-Dashboard neben Außen- und Abluft angezeigt, inklusive Gewinn in °C — z. B. 2 °C draußen → 18 °C Zuluft bei 21 °C Raumtemperatur.

> 👉 *Ausführliche mathematische Integrationsmodelle, Formeln, NTC-Filteralgorithmen und Synchronisationsdiagramme siehe [📄 Wärmerückgewinnung & Effizienz Guide](de_heat-recovery-and-efficiency.md).*

---

## Motivation

Ich habe vor vielen Jahren im Rahmen der Haussanierung die dezentrale Wohnraumlüftung V-WRG von Ventomaxx installiert (10 Geräte) und war damit auch sehr zufrieden. Allerdings hat mich die proprietäre Steuerung und die fehlende Integration in mein Smart Home System immer gestört. Daher habe ich mich entschlossen, eine eigene Platine (PCB) inkl. der Steuerungssoftware auf Basis von ESPHome zu entwickeln, da es keine fertige Lösung gab. Diese Lösung ist Open Source und soll anderen Nutzern helfen, die in der gleichen Situation wie ich sind.
Für die Regelung nach Luftqualität habe ich zwei kleine Steck-Sensorboards entwickelt, die auf denselben Anschluss (H2) der Hauptplatine passen, sodass jeder Raum den Sensor bekommt, der zu seiner Luft passt (beide v1.0; das SCD43-Board ist seit VentoSync 1.0 im Einsatz). In Wohn-, Schlaf- und Arbeitszimmern misst das **SCD43-Board** (Sensirion SCD43) die echte, von Menschen ausgeatmete CO2-Konzentration und steuert die Lüftungsintensität entsprechend der Voreinstellungen (mittels einer modernen PID-Regelung). In der Küche und in Räumen mit Kamin oder anderen Verbrennungsgeräten übernimmt das **SGP41 + SHT45-Board**: Es erkennt Kochdünste und Gerüche (VOC) sowie Verbrennungsgase (NOx, z. B. vom Gasherd) — Belastungen, die CO2 allein nicht zeigt — und kann eine raumweite NOx-Stoßlüftung starten, die sich selbst abbricht, wenn das NOx von draußen kommt. Sämtliche Code-Kommentare und die interne Dokumentation wurden zur besseren internationalen Wartbarkeit auf Englisch umgestellt, während das User-Interface weiterhin auf Deutsch bleibt.
Da die Lüftungsgeräte in den verschiedenen Räumen meistens eine sehr zentrale Position haben, nutze ich diese auch direkt zur Anwesenheitserkennung mittels Radar-Sensor, der unsichtbar hinter der Blende des Lüftungsgerätes versteckt montiert werden kann. Die Anwesenheitserkennung passt die Lüftungsintensität in den manuellen Modi an (raumweiter Offset) und kann darüber hinaus in Home Assistant für jegliche weitere Automatisierungen genutzt werden. Home Assistant zeigt außerdem jederzeit an, was die Lüftung gerade macht und warum (`Automatik-Status`), und löst Ereignisse für Automationen aus.
Der Funktionsumfang dieser Eigenentwicklung geht nach meinen Recherchen über alles hinaus, was aktuell am Markt der Lüftungsgeräte zu finden ist!
