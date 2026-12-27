# 🗺️ Roadmap & Zukünftige Erweiterungen

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_roadmap-and-future-enhancements.md)


Dieses Dokument beschreibt geplante Funktionen, Architekturkonzepte und zukünftige Hardware- und Software-Erweiterungen für **VentoSync**.

---

## 📑 Übersicht der geplanten Erweiterungen

- [🎛️ Intuitive Gruppensteuerung & Single-Tile UI](#️-intuitive-gruppensteuerung--single-tile-ui)
- [🌙 Intelligenter Nacht- & Flüster-Schlafmodus](#-intelligenter-nacht---flüster-schlafmodus)
- [🏠 Abwesenheits- & Außer-Haus-Logik](#-abwesenheits---außer-haus-logik)
- [❄️ Frostschutz-Automatik](#️-frostschutz-automatik)
- [💨 CO2-Rettung: Durchlüften statt Höchststufe](#-co2-rettung-durchlüften-statt-höchststufe)
- [📅 Autarker Wochenzeitplan](#-autarker-wochenzeitplan)
- [🔔 Erweiterte Alarm- & Filterüberwachung](#-erweiterte-alarm---filterüberwachung)
- [🔄 Closed-Loop Drehzahlüberwachung](#-closed-loop-drehzahlüberwachung)
- [🌬️ Aerodynamische Rückwärts-Kompensation](#️-aerodynamische-rückwärts-kompensation)
- [🧠 KI-gestützte vorausschauende Lüftungssteuerung](#-ki-gestützte-vorausschauende-lüftungssteuerung)
- [🔌 Erweiterungen & Gebäudeautomations-Gateways](#-erweiterungen--gebäudeautomations-gateways)
- [❄️🔥 Intelligente Klimaanlagen-Koordination (Smart Climate Control)](#️-intelligente-klimaanlagen-koordination-smart-climate-control)

---

## 🎛️ Intuitive Gruppensteuerung & Single-Tile UI

* **Group-Controller Konzept**: Über ESP-NOW können mehrere synchronisierte Geräte in einem Raum als eine einzige visuelle Einheit im Home Assistant Dashboard (z. B. via Mushroom Cards) gesteuert werden.
* **Vorteile**: Reduziert den WLAN-Traffic drastisch, erhöht die Stabilität und vereinfacht die Bedienung für die ganze Familie (hoher WAF).
* *Ausführliche Konzepte und YAML-Beispiele findest du im Ordner [ha_integration_example/](../../ha_integration_example/).*

---

## 🌙 Intelligenter Nacht- & Flüster-Schlafmodus

* **Lichtsensor-Integration**: Automatische Aktivierung eines "Whisper-Quiet" Flüsterprofils bei Dunkelheit über einen Hardware-Dämmerungssensor (LDR oder BH1750 I2C-Sensor).
* **Flüster-Schlafmodus via mmWave**: Nutzung der Mikrobewegungserkennung des mmWave-Radars (Atmungserkennung im Bett), um im Schlafzimmer auf die unhörbarste Minimalstufe zu drosseln und Richtungswechselzyklen zu verlängern (Minimierung mechanischer Umschaltgeräusche).
* **CO2-Sicherheitsnetz**: Garantiert frische Luft, ohne die Nachtruhe zu stören.

---

## 🏠 Abwesenheits- & Außer-Haus-Logik

> 🔶 **Teilweise umgesetzt:** Der raumweite [Urlaubsmodus](de_vacation-mode-ha-setup.md) schaltet alle Geräte über einen Home-Assistant-Helfer auf einen voreingestellten Modus und eine voreingestellte Stufe; eine Geofencing- oder Alarmanlagen-Automatisierung kann ihn setzen. Die radarbasierte Absenkung ist noch offen.

* **HA-Geofencing & Alarmanlagen-Kopplung**: Erkennt Home Assistant die Abwesenheit aller Bewohner (GPS-Geofencing oder Scharfschaltung der Alarmanlage), wechseln alle Geräte auf eine hygienische Grundlüftungsstufe für maximale Energieersparnis.
* **Kurzzeit-Abwesenheitsreduzierung**: Automatische Absenkung auf ein hygienisches Minimum bei leerem Raum (erkannt über den On-Board-Radarsensor).

---

## ❄️ Frostschutz-Automatik

> 🔶 **Teilweise umgesetzt (1.3.0):** Der [Frostschutz](de_comfort-and-safety-features.md#️-frostschutz) schützt den Betrieb in einer Richtung: Beim `Durchlüften` tauschen die Geräte unter 2 °C paarweise die Richtung, die `Stoßlüftung` wird unter −10 °C verkürzt. Home Assistant und das Web-Dashboard zeigen eine Meldung.

* **Noch offen – Wärmerückgewinnung bei strengem Frost**: Dort schützt wie beim Original der ständige Richtungswechsel. Ob bei sehr niedrigen Temperaturen längere Abluftphasen nötig sind, muss eine Messung bei echtem Frost zeigen.
* **Noch offen – Geräte ohne NTC** (Varianten `nosensor`): Sie kennen die Außentemperatur nur, wenn Home Assistant sie liefert.

---

## 💨 CO2-Rettung: Durchlüften statt Höchststufe

> 💡 **Idee — noch nicht umgesetzt.**

* **Problem**: In der `Smart-Automatik` erhöht der CO2-PID die Lüfterstufe schrittweise. Sinkt der CO2-Wert trotzdem nicht (viele Personen, kleiner Raum, nur ein Gerätepaar), laufen die Lüfter am Ende lange laut auf der höchsten Stufe, ohne einen gesunden Wert zu erreichen.
* **Idee**: Schafft es die CO2-Regelung in der `Smart-Automatik` nicht, den CO2-Wert ausreichend zu senken, wird die alternierende Wärmerückgewinnung ausgesetzt und der Raum wird stattdessen **durchgelüftet** (`Durchlüften`, durchgehender Luftstrom in eine Richtung: ein Gerät bläst hinein, sein Partner hinaus). Den CO2-Wert wieder auf einen gesunden Wert zu senken hat dann Vorrang vor der Wärmerückgewinnung — der Energieverlust wird für diese begrenzte Zeit in Kauf genommen, und die Lüfter müssen nicht ewig laut auf der höchsten Stufe brummen.
* **Mögliche Auslösung**: CO2 über dem Sollwert, während die Automatik bereits für eine einstellbare Zeit (z. B. 15–20 min) auf ihrer Höchststufe (`automatik_max_luefterstufe`) läuft **und** der CO2-Trend nicht spürbar fällt.
* **Mögliches Ende**: zurück zur Wärmerückgewinnung, sobald CO2 deutlich unter den Sollwert gefallen ist (Hysterese, z. B. nach dem Muster des Klima-Notfalls 1500 → 1200 ppm) oder nach einer Höchstdauer; die Lüfterstufe fährt danach wie gewohnt wieder herunter.
* **Offene Punkte**:
  * Raumweite Entscheidung durch den Master (wie beim Sommer-Bypass, der die `Smart-Automatik` bereits auf `MODE_VENTILATION` laufen lässt), damit Push-Pull-Paare immer gegenläufig blasen.
  * Ob Durchlüften tatsächlich einen höheren Luftwechsel erreicht — oder denselben Luftwechsel auf einer niedrigeren, leiseren Stufe — als der Wechselbetrieb (keine Umkehr-Rampen, keine Pendelluft im Regenerator); per Messung zu prüfen.
  * Grenze bei Kälte: keine oder nur zeitlich begrenzte Rettung bei sehr niedrigen Außentemperaturen (Zugluft, Frost auf der Zuluftseite), Zusammenspiel mit dem Frostschutz (seit 1.3.0).
  * Zusammenspiel mit der Klima-Koordination (erzwungene Wärmerückgewinnung bei laufender Klimaanlage), dem Sommer-Bypass und der Stufen-Übersteuerung.
  * Eigener Grund im Automatik-Status / in der Event-Entität, damit der Wechsel in Home Assistant sichtbar ist.


---

## 📅 Autarker Wochenzeitplan

* **Autonome ESP32-Zeitschaltuhr**: Native Ausführung von Zeitplänen direkt auf dem Mikrocontroller (via SNTP-Zeitsynchronisation), um Komfortfunktionen auch bei Ausfall der zentralen Smart-Home-Zentrale oder des WLANs sicherzustellen.
* **Kollisionsschutz**: Intelligente Priorisierung stellt sicher, dass On-Device-Pläne nahtlos mit Home Assistant Automatisierungen harmonieren.

---

## 🔔 Erweiterte Alarm- & Filterüberwachung

> 🔶 **Teilweise umgesetzt:** der Filteralarm (> 365 Betriebstage oder > 3 Jahre, [Push-Nachricht über HA](de_filter-change-alarm-ha-setup.md)), die Übertemperatur-Meldung und Blinkcodes der Master-LED für Peer-Ausfall, WLAN-Ausfall, Übertemperatur und Fenstersperre. Einen Sensorausfall zeigen seit 1.1.9 der Automatik-Status und die Störungssensoren `binary_sensor.co2_sensor_storung` / `binary_sensor.voc_sensor_storung` in HA; eine fertige Push-Nachricht oder ein Blinkcode dafür fehlt noch. Den Frostschutz melden seit 1.3.0 der Automatik-Status und `event.luftung_ereignis` (`frostschutz`). Eine Meldung zu hoher Luftfeuchtigkeit ist noch offen.

* **Multi-Kanal-Benachrichtigung**: Optische Blinkcodes auf der Master-LED kombiniert mit Home Assistant Push-Nachrichten bei kritischen Zuständen (z. B. extreme Luftfeuchtigkeit >75% rH, Frostgefahr, Sensorausfall oder filterbetriebsstundenbasierte Reinigungserinnerungen).

---

## 🔄 Closed-Loop Drehzahlüberwachung

> 🔶 **Teilweise umgesetzt:** Die Tachomessung funktioniert seit 1.1.1 mit dem Lüftertyp AxiRev 126 (`Lüfter Drehzahl`). Eine Regelung darauf gibt es derzeit nicht: Die Tacho-Korrektur aus 1.1.1 / 1.1.2 wurde in 1.1.3 durch eine feste Board-Kalibrierung ersetzt.

* **Echtzeit-Tachomessung**: Kontinuierliches Monitoring der tatsächlichen Drehzahl über den GPIO20 Pulse-Counter bei 4-PIN PWM-Lüftern (z. B. AxiRev).
* **Konstanter Volumenstrom**: Automatischer Ausgleich von Gegendruck bei starkem Wind oder zunehmender Filterverschmutzung.

---

## 🌬️ Aerodynamische Rückwärts-Kompensation

* **Asymmetrische Lüftereffizienz**: Standard-Axiallüfter (wie der ebm-papst 4412 F/2 GLL) sind aerodynamisch stark auf eine Strömungsrichtung optimiert. Bei Drehrichtungsumkehr für die Abluftphase bricht das Fördervolumen durch das asymmetrische Schaufelprofil und die Statorstege signifikant ein (oft 30–50 % Verlust).
* **Softwarebasierter Volumenstrom-Ausgleich**: Einführung eines konfigurierbaren `REVERSE_COMPENSATION_FACTOR` in der PWM-Berechnung. Der Lüfter wird in der ineffizienten Richtung automatisch mit einem berechneten Drehzahl-Offset (höheres PWM-Delta) angesteuert, um absolut identische Fördervolumina ($V_{Zuluft} \approx V_{Abluft}$) zu garantieren. Dies ist essenziell für die maximale Rückwärmezahl des Keramik-Wärmetauschers und verhindert unerwünschte Druckdifferenzen im Raum.

---

## 🧠 KI-gestützte vorausschauende Lüftungssteuerung

* **Proaktive Regelung**: Machine-Learning-Modelle und Wetterprognosen zur vorausschauenden Lüftung (z. B. vor heranziehenden Hitzewellen oder feuchtem Wetter).
* **Personenzählung**: Abschätzung der Belegungsdichte über mmWave-Mehrziel-Tracking zur bedarfsgerechten Anpassung des Luftvolumenstroms (CFM/m³).
* *Details siehe [📄 KI-gestützte Lüftungssteuerung](de_ai-powered-ventilation-control.md).*

---

## 🔌 Erweiterungen & Gebäudeautomations-Gateways

> 🔶 **Teilweise umgesetzt:** Das SGP41 + SHT45-Board wird seit 0.10.36 als Alternative zum SCD43-Board unterstützt (VOC als CO2-Äquivalent, NOx-Stoßlüftung seit 0.10.38). Die Kombination beider Boards in einem Gerät ist noch offen.

* **Mixed-Air VOC+CO2-Regelung**: Kombination von Sensirion SGP41 VOC/NOx-Messwerten mit SCD4x CO2-Daten für eine ganzheitliche Luftqualitätsregelung.
* **Gebäudeleittechnik-Brücke (Modbus / KNX)**: Schnittstellen zur Einbindung von VentoSync in professionelle Gebäudeautomationssysteme zur gewerkeübergreifenden Abstimmung mit Heizung und Klimatechnik.

---

## ❄️🔥 Intelligente Klimaanlagen-Koordination (Smart Climate Control)

> ✅ **Implementiert in Version 0.10.13.** Zur Referenz hier belassen; das Konzept wurde bei der Umsetzung geprüft und verfeinert.

* **Intelligente Klima-Koordination**: Wenn eine Raumklimaanlage aktiv ist, drosselt VentoSync die Lüftung automatisch auf das Minimum, das für gesunde Raumluft (CO2-basiert) erforderlich ist — und verhindert so Energieverschwendung durch den Import heißer Außenluft. Wirkt ausschließlich als Modifikator der `Smart-Automatik`; manuelle Modi bleiben unberührt.
* **Dedizierter Aktivierungsschalter**: Der Schalter `smart_climate_control` („Klima-Koordination") aktiviert das HVAC-Koordinations-Feature für den ganzen Raum (seit 0.10.22 per ESP-NOW synchronisiert).
* **Reiner CO2-Luftqualitäts-Schutz**: Wechselt von Dual-PID (CO2 + Feuchte) auf eine gelockerte CO2-only-Regelschleife (Zielwert: 1200 ppm / DIN EN 13779 IDA 3) mit harter Lüfterstufen-Obergrenze (Standard: Stufe 3) und erzwungener Wärmerückgewinnung (kein Sommer-Bypass).
* **Gesundheitsschutz**: Ein CO2-Notfall-Override (Standard 1500 ppm, Hysterese zurück auf 1200 ppm) und ein Schimmelschutz (≥ 70 % rH, solange die Außenluft trockener ist) heben die Einschränkungen automatisch auf. Ohne CO2-Messwert wird nie gedrosselt.
* **Robuste Klima-Erkennung**: 120 s Freigabeverzögerung und Fail-Safe „Klima inaktiv" bei getrenntem Home Assistant; das HA-Mapping nutzt den gewählten `hvac_mode`, nicht die taktende Kompressor-`hvac_action`.
* *Die vollständige technische Spezifikation, den Zustandsautomaten und die Konfigurations-Entitäten findest du in [📄 Intelligente Klimaanlagen-Koordination](de_smart-climate-control.md).*
