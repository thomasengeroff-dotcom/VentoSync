# 🗺️ Roadmap & Zukünftige Erweiterungen

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_roadmap-and-future-enhancements.md)


Dieses Dokument beschreibt geplante Funktionen, Architekturkonzepte und zukünftige Hardware- und Software-Erweiterungen für **VentoSync**. Hier steht nur, was noch offen ist; fertige Funktionen beschreibt [Funktionen im Detail](de_features-in-detail.md).

---

## 📑 Übersicht der geplanten Erweiterungen

- [🎛️ Intuitive Gruppensteuerung & Single-Tile UI](#️-intuitive-gruppensteuerung--single-tile-ui)
- [🌙 Intelligenter Nacht- & Flüster-Schlafmodus](#-intelligenter-nacht---flüster-schlafmodus)
- [🏠 Absenkung bei leerem Raum](#-absenkung-bei-leerem-raum)
- [❄️ Frostschutz-Automatik](#️-frostschutz-automatik)
- [💨 CO2-Rettung: Durchlüften statt Höchststufe](#-co2-rettung-durchlüften-statt-höchststufe)
- [📅 Autarker Wochenzeitplan](#-autarker-wochenzeitplan)
- [🔔 Erweiterte Alarme](#-erweiterte-alarme)
- [🔄 Closed-Loop Drehzahlregelung](#-closed-loop-drehzahlregelung)
- [🌬️ Aerodynamische Rückwärts-Kompensation](#️-aerodynamische-rückwärts-kompensation)
- [🧠 KI-gestützte vorausschauende Lüftungssteuerung](#-ki-gestützte-vorausschauende-lüftungssteuerung)
- [🔌 Erweiterungen & Gebäudeautomations-Gateways](#-erweiterungen--gebäudeautomations-gateways)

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

## 🏠 Absenkung bei leerem Raum

* **Kurzzeit-Abwesenheitsreduzierung**: Automatische Absenkung auf ein hygienisches Minimum bei leerem Raum (erkannt über den On-Board-Radarsensor). Für längere Abwesenheit gibt es den [Urlaubsmodus](de_vacation-mode-ha-setup.md).

---

## ❄️ Frostschutz-Automatik

Offene Ergänzungen zum vorhandenen [Frostschutz](de_comfort-and-safety-features.md#️-frostschutz):

* **Wärmerückgewinnung bei strengem Frost**: Dort schützt wie beim Original der ständige Richtungswechsel. Ob bei sehr niedrigen Temperaturen längere Abluftphasen nötig sind, muss eine Messung bei echtem Frost zeigen.
* **Geräte ohne NTC** (Varianten `nosensor`): Sie kennen die Außentemperatur nur, wenn Home Assistant sie liefert.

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

## 🔔 Erweiterte Alarme

* **Hohe Luftfeuchtigkeit**: Meldung bei kritischer Raumfeuchte (z. B. > 75 % rH) als Blinkcode der Master-LED und als Home-Assistant-Push-Nachricht.
* **Sensorausfall**: Fertige Push-Nachricht und Blinkcode, zusätzlich zu den vorhandenen [Störungssensoren](de_home-assistant-entities.md).

---

## 🔄 Closed-Loop Drehzahlregelung

* **Konstanter Volumenstrom**: Automatischer Ausgleich von Gegendruck bei starkem Wind oder zunehmender Filterverschmutzung, geregelt über die gemessene Drehzahl. Voraussetzung ist ein Lüfter mit Tachosignal (z. B. [AxiRev 126](de_axirev126-adapter.md)).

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

* **Mixed-Air VOC+CO2-Regelung**: Kombination von Sensirion SGP41 VOC/NOx-Messwerten mit SCD4x CO2-Daten in einem Gerät für eine ganzheitliche Luftqualitätsregelung. Bisher wird je Gerät eines der beiden [Sensorboards](de_pcb-and-sensor-boards.md) unterstützt.
* **Gebäudeleittechnik-Brücke (Modbus / KNX)**: Schnittstellen zur Einbindung von VentoSync in professionelle Gebäudeautomationssysteme zur gewerkeübergreifenden Abstimmung mit Heizung und Klimatechnik.
