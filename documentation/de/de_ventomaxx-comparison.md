# Funktionsvergleich: VentoSync vs. VentoMaxx Original

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_ventomaxx-comparison.md)


Dieser Vergleich basiert auf der Analyse der VentoMaxx Bedienungsanleitung (`MA-BA_Endmontage_V1_V3-WRG_DE_2502.pdf`) und dem aktuellen Funktionsumfang der VentoSync ESPHome-Firmware (Stand: Dezember 2026).

## 👀 Auf einen Blick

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

---

## 🏆 Zusammenfassung

Die **VentoSync-Steuerung** bietet **die Original-Funktionalität** und erweitert diese massiv um:

- **Smart-Home-Integration** (WiFi 6, Home Assistant Native API, OTA-Updates)
- **Komfort & Automatik** (Feuchtigkeitsmanagement, Fenstersperre, LED-Auto-Dimming, Sanftanlauf)
- **Präzisions-Sensorik** (Steck-Sensorboards: SCD43 CO2 **oder** SGP41 + SHT45 VOC/NOx; BMP390 Luftdruck, HLK-LD2450 Radar, NTC-Temperaturen)
- **Intelligente Regelalgorithmen** (PID-gesteuerte CO2/Feuchte-Regelung, adaptive Zykluszeiten)
- **Prädiktive Wartung** (Filterwechsel-Alarm basierend auf Betriebsstunden + Kalenderzeit)
- **Kabelloses Mesh-Netzwerk** (ESP-NOW Discovery für autonomen / routerunabhängigen Gruppenbetrieb)
- **Kindersicherung** (Sperren der physischen Tasten via HA oder 5s Mode-Hold am Gerät)
- **Urlaubsmodus** (Zentraler Wechsel auf vorkonfigurierten Modus je Raum bei Abwesenheit mit automatischer Wiederherstellung des vorherigen Modus bei Wiederkehr)
- **Hardware-Exzellenz** (Custom PCB, Traco-Power Safety, hocheffiziente DC/DC Wandler)

---

## ⚙️ Betriebsmodi & Logik

| Feature | VentoMaxx V-WRG (Original) | VentoSync (Dieses Projekt) | Vorteil VentoSync |
| :--- | :--- | :--- | :--- |
| **Wärmerückgewinnung (WRG)** | Statischer Zyklus: **70 Sek.** (fix) | **Dynamischer Zyklus**: 70 s (Stufe 1) … 50 s (Stufe 10) je Richtung | ✅ **Höhere Effizienz** durch angepasste Zykluszeiten |
| **Querlüftung (Sommer)** | ✅ Ja | ✅ Ja (via App/Panel/Automatik) | ⚖️ Gleichwertig |
| **Auto-Sommerbetrieb** | ❌ Nein (manuell umschalten) | ✅ **Automatische Querlüftung** in der Smart-Automatik, wenn Home Assistant Sommer meldet (`Sommerbetrieb`), es innen wärmer als die Schwelle (Standard 22 °C) und außen mindestens 1,5 °C kühler ist (NTC + ESP-NOW Gruppendaten) | ✅ **Kein manuelles Umschalten nötig** |
| **Stoßlüftung** | 15 Min. in eine Richtung, dann 105 Min. Pause | ✅ Ja (gleicher 15/105-min-Zyklus in eine Richtung; Stufe frei wählbar 1–10, raumweit synchronisiert) | ✅ **Flexibler** |
| **Lüfterregelung** | 5 feste Stufen | **10 Stufen (diskrete PID-Regelung)** (Stufen 1 - 6 sind feiner abgestimmt als die höheren Stufen, um die Lautstärke in den unteren Stufen zu optimieren) | ✅ **Feingranular** |
| **Automatik (CO2)** | ❌ Nein (nur optionale VOC-Schätzung) | ✅ **SCD43 (echtes CO2)**: PID-Regelung über die 10 Stufen mit Deadband-Hysterese, konfigurierbarem Min/Max-Level | ✅ **Präzise & leise** mit Präzisionssensor |
| **Automatik (VOC / NOx)** | ❌ Nein | ✅ **SGP41 + SHT45-Board**: VOC-Index als CO2-Äquivalent für den PID; **NOx-Stoßlüftung** (Gasherd, Kamin) mit Außenluft-Prüfung, die abbricht, wenn das NOx von draußen kommt | ✅ **Küche & Verbrennungsgeräte** abgedeckt |
| **Automatik (Feuchte)** | Schwellwerte fest: 55%, 65%, 75% r.F. | ✅ **PID-Regler** mit konfigurierbarem Grenzwert (40-100%), Outdoor-Feuchte-Vergleich, Deadband (±1%) | ✅ **Präzise & leise** mit Präzisionssensor + Outdoor-Check |
| **Anwesenheit** | ❌ Nein | ✅ **mmWave-Radar (HLK-LD2450)**: raumweiter Stufen-Versatz (-5 … +5) bei Anwesenheit (manuelle Modi) | ✅ **Bedarfsgerecht** durch Code Anpassung jeder beliebige Anwesenheitssensor integrierbar |
| **Fenstersperre** | ❌ Nein | ✅ **Window Guard**: Lüftung wird nach 5s Zeitverzögerung bei offenem Fenster angehalten (raumweit via ESP-NOW) und setzt bei geschlossenen Fenstern automatisch im vorigen Modus fort | ✅ **Energieersparnis & Geräuschreduktion** |
| **Sanftanlauf** | ✅ fest implementiert | ✅ **Slew-Rate Limiter**: Sanfte Übergänge (~10 % der vollen Geschwindigkeit pro Sekunde) bei Drehzahländerungen, 5-s-Rampe bei Richtungswechseln | ⚖️ Gleichwertig |
| **Phasen-Kontinuität** | ✅ fest implementiert | ✅ **Intelligente Skalierung**: Nahtlose Fortführung bei Intensitätswechseln | ⚖️ Gleichwertig, aber in VentoSync in Home Assistant konfigurierbar |
| **Kindersicherung** | ❌ Nein | ✅ **Child Lock**: Tasten via HA sperrbar, lokaler Override durch 5s Halten der Modus-Taste | ✅ **Sicherheit** auch für Mietwohnungen einsetzbar |
| **Urlaubsmodus** | ❌ Nein | ✅ **Vacation Mode**: Zentraler Energiesparmodus mit Auto-Wiederherstellung | ✅ **Komfort** |
| **Nachtmodus** | ❌ Nein (manuell abschalten) | ✅ Ja: höchste Stufe der Automatik zwischen zwei Uhrzeiten (`Nachtbetrieb`, 1.8.0) | ✅ **Komfort** |

---

## 🛡️ Sensorik & Monitoring

| Feature | VentoMaxx V-WRG (Original) | VentoSync (Dieses Projekt) | Vorteil VentoSync |
| :--- | :--- | :--- | :--- |
| **CO2-Messung** | ❌ Nein (nur optionales VOC-Modul) | ✅ **SCD43**: Photoacoustic sensing, 400-5000 ppm | ✅ **Echte CO2-Werte** statt Schätzung |
| **VOC / NOx** | Optionales VOC-Modul | ✅ **SGP41** (VOC- + NOx-Index, feuchtekompensiert durch den SHT45 auf demselben Board) | ✅ **Verbrennungsgase erkannt** |
| **Temperatur** | ❌ Keine Anzeige | ✅ **NTC-Sensoren** (Zuluft/Abluft) + HA Wetterdaten | ✅ **Visualisierung & Automatik** |
| **Luftfeuchtigkeit** | Rudimentär (feste Schwellen) | ✅ **SCD43** oder **SHT45** (Innen) + **Außenfeuchte** (HA Wetterdienst/Sensor) | ✅ **PID-geregelt + Outdoor-Check** |
| **Luftdruck** | ❌ Nein | ✅ **BMP390**: Luftdruck in HA, **Barometrische Kompensation** für SCD43 | ✅ **Korrekturen in Echtzeit** |
| **Anwesenheit** | ❌ Nein | ✅ **HLK-LD2450 mmWave-Radar**: Präsenz, Moving/Still Targets, Target Count | ✅ **Raumgenaue Erfassung** |
| **Richtungsanzeige** | ❌ Nein | ✅ **Klartext-Sensor**: "Zuluft (Rein)", "Abluft (Raus)", "Stillstand" in HA | ✅ **Sofortige Klarheit** |

---

## 🔧 Sicherheit & Wartung

| Feature | VentoMaxx V-WRG (Original) | ESPHome Smart WRG (Dieses Projekt) | Vorteil ESPHome |
| :--- | :--- | :--- | :--- |
| **Frostschutz** | Durch den Richtungswechsel, laut [älterer V-WRG-Plus-Anleitung](https://visionair.eu/wp-content/uploads/2024/08/visionair_ba_v-wrg-rondo_plus_1601_ver5_0_kurz-3122.pdf) (S. 11) bis −20 °C frostsicher; eine temperaturabhängige Abschaltung ist in den Anleitungen nicht beschrieben | Gleiches Prinzip in der Wärmerückgewinnung; zusätzlich [Frostschutz](de_comfort-and-safety-features.md#️-frostschutz) nach Außentemperatur für Durchlüften und Stoßlüftung mit Meldung in HA (seit 1.3.0, mit NTC-Fühlern; noch nicht bei echtem Frost geprüft) | ✅ **Zusätzlicher Schutz** |
| **Filterwechsel** | Timer-basiert (LED blinkt) | ✅ **Prädiktiver Alarm**: Betriebsstunden (>365d) + Kalenderzeit (>3 Jahre) + HA Push-Benachrichtigung + Reset-Button | ✅ **Präziser & proaktiv** |
| **Fehlererkennung** | LED blinkt bei Tachofehler | ✅ **Master LED Strobe**: WiFi-Ausfall, ESP-NOW Timeout (3 Min), Hitze-Warnung; ausgefallener CO2-/VOC-Sensor als Störung in HA | ✅ **Umfassender Schutz** |
| **Thermal Guard** | ❌ Nein | ✅ **Hardware-Self-Protection**: Lüfterstopp für mind. 60 min ab 60°C Platinen-Temperatur | ✅ **Brandschutz / HW-Schutz** |
| **Stromversorgung** | Ventomaxx Netzteil | ✅ **Traco Power**: EN 60335-1 zertifiziert (Haushalt), hocheffizienter Standby | ✅ **Industriequalität** |
| **Kommunikation** | Kabelgebunden (über Stromnetz), eventuell Phasenkoppler nötig | **ESP-NOW Funk** (Ausfallsicher, kein Router nötig, 2.4GHz Unicast) | ✅ **Keine Phasenkoppler nötig** |
| **Versionierung** | Manuell / Keine | ✅ **Firmware-Version in HA** und Update-Entität (`Firmware Update`), die neue GitHub-Releases meldet | ✅ **Zukunftssicher & Transparent & Open-Source** |
| **Synchronisierung** | Master/Slave (DIP-Schalter) | **Mesh-Netzwerk** (Auto-Discovery, PID-Demand-Sync, Settings-Mirroring), Device mit ID 1 ist Master | ✅ **Echtzeit + Drahtlos** |
| **Stromverbrauch** | Standby < 1W | Standby **~0.5W** / Stufe 1: **2,7–2,9 W** / Stufe 10: **5,0–6,0 W** | ✅ **Extrem Sparsam** trotz erhöhtem Funktionsumfang |

---

## 📱 Bedienung & Schnittstellen

| Feature | VentoMaxx V-WRG (Original) | ESPHome Smart WRG (Dieses Projekt) | Vorteil ESPHome |
| :--- | :--- | :--- | :--- |
| **Bedienpanel** | Taster + LEDs | ✅ **Unterstützt Original-Panel** (volle Funktion, 10 Stufen) | ⚖️ **Identische Optik/Haptik** |
| **LED Feedback** | Statisch / Hell | ✅ **Auto-Dimming**: Sanftes Ausfaden nach 30s, konfigurierbare Helligkeit | ✅ **Schlafzimmertauglich** |
| **Fernbedienung** | ❌ Nein | **Jedes Smartphone / Tablet / PC** | ✅ **Keine Zusatzkosten** |
| **Smart Home** | ❌ Nein (proprietär) | ✅ **Native Home Assistant API** | ✅ **Volle Integration** aber auch komplett ohne Home Assistant nutzbar |
| **Dashboard** | ❌ Nein | ✅ **Lokal (Async Webserver)**: High-End UI mit **Tailwind CSS** | ✅ **Premium UX** |
| **Daten-Visualisierung**| ❌ Nein | ✅ **Echtzeit-Graphen**: Chart.js für CO2, Temp, Feuchte, RPM | ✅ **Transparenz** |
| **Automatik-Status** | ❌ Nein | ✅ **Text in HA**: was die Lüftung macht und warum (z. B. „CO2 erhöht: 1150 ppm → Stufe 5“) + HA-Ereignisse | ✅ **Nachvollziehbar** |
| **Einstellungs-Sync** | ❌ Nein (jedes Gerät einzeln) | ✅ **Automatisch via ESP-NOW**: alle raumweiten Einstellungen werden im Raum synchronisiert | ✅ **Einmal einstellen, überall aktiv** |
| **Gruppensteuerung** | Master/Slave über Kabel | ✅ **ESP-NOW Group Controller**: Alle Geräte als eine Einheit im HA Dashboard | ✅ **Intuitiv + kabellos** |
| **Netzwerk-Visualisierung** | ❌ Nein | ✅ **ESP-NOW Live-Ansicht**: Status aller Peers im Dashboard | ✅ **Echtzeit-Monitoring** |
| **Updates** | ❌ Nein (Hardware-Tausch nötig) | ✅ **OTA-Updates** (Over-the-Air), über Home Assistant oder das Web-Dashboard des Geräts | ✅ **Zukunftssicher** |
| **Konfiguration** | DIP-Schalter auf Platine (Gruppenzuordnung und Richtung) | **Einrichtungs-Assistent im Web-Dashboard** (Raum, Geräte-ID mit Prüfung auf Doppelvergabe, Phase mit Vorschlag, Grundeinstellungen mit Erklärung), dazu Web-Oberfläche / YAML / HA Slider | ✅ **Komfortabel, ohne Werkzeug** |
| **System & Lizenz** | Geschlossen (proprietär) | ✅ **100% Open Source (GPL v3)** | ✅ **Kein Vendor-Lock-In** |

---

## 💡 Fazit

Die ESPHome-Lösung ist ein **"Drop-in Replacement"** für die originale VentoMaxx-Steuerung. Sie behält die bewährte Bedienung über das Originalpanel bei, beseitigt aber die Limitierungen des Originals und erweitert den Funktionsumfang um ein Vielfaches:

| Kategorie | VentoMaxx (Original) | VentoSync |
| :--- | :---: | :---: |
| Betriebsmodi | 3 | **5+** (inkl. Automatiken) |
| Sensorik | 0-1 (opt. VOC) | **Modular**: SCD43 (CO2) oder SGP41 + SHT45 (VOC, NOx), Luftdruck, NTCs, Radar |
| Lüfterstufen | 5 | **10 (diskrete PID-Regelung)** |
| Smart Home | ❌ | ✅ Home Assistant (Native) |
| Wartungsalarm | Timer-LED | ✅ **Prädiktiv + Push-Benachrichtigung** |
| Kommunikation | Kabel | ✅ **Drahtlos (ESP-NOW)** |
| Sicherheit | Standard | ✅ **High-End (Thermal Guard, Traco)** |
| Open Source | ❌ | ✅ GPL v3 Lizenz |

**Empfehlung:** Wer eine **vollständige Smart-Home-Integration** sucht und **keine neuen Kabel** ziehen möchte, erhält mit der ESPHome-Lösung einen massiv erweiterten Funktionsumfang bei gleicher mechanischer Kompatibilität — inklusive Präzisionssensorik, prädiktiver Wartung und intelligenter Automatik.

## ⚖️ Rechtlicher Haftungsausschluss

Dieses Projekt ist eine unabhängige Open-Source-Entwicklung. Es steht **nicht** in Verbindung mit der **VentoMaxx GmbH**, wird nicht von ihr unterstützt und ist nicht mit ihr assoziiert. Die Verwendung des Handelsnamens "VentoMaxx" dient ausschließlich der Identifizierung und der Beschreibung der Kompatibilität.

Obwohl alle Anstrengungen unternommen wurden, um die Sicherheit und Funktionalität dieser Firmware und des entsprechenden PCB-Designs zu gewährleisten, übernimmt der Endnutzer die volle Verantwortung für die Installation, Verkabelung und Nutzung. Modifikationen an Ihrem Lüftungsgerät können zum Erlöschen der Garantie führen und sollten nur von qualifizierten Personen durchgeführt werden.