# 🎛️ Platine & Sensorboards

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_pcb-and-sensor-boards.md)

Die VentoSync-Platine (PCB v2.0 / v1.0), ihre Anschlüsse und die beiden Sensorboards, mit Entscheidungshilfe je Raum. Stückliste und Pinbelegung: [Hardware, BOM & Verdrahtung](de_hardware-and-wiring.md).

## 📑 Inhalt

- [🛠️ Maßgefertigte Leiterplatte (PCB)](#️-maßgefertigte-leiterplatte-pcb)
- [🎛️ Eigene Platine - PCB](#️-eigene-platine---pcb)
  - [Passgenaues SCD43 Sensor Board](#passgenaues-scd43-sensor-board)
  - [🌿 Modulares Sensor-Ökosystem: Die passende Messgröße pro Raum](#-modulares-sensor-ökosystem-die-passende-messgröße-pro-raum)

---

## 🛠️ Maßgefertigte Leiterplatte (PCB)

Das Herzstück des Projekts ist eine eigens entwickelte Platine, die exakt in das vorhandene Gehäuse der VentoMaxx-Geräte passt.

![VentoSync Platine v2.0 – 3D-Ansicht](../../EasyEDA-Pro/PCB%20Prototype%20Images/3D_PCB_VentoSync-v2_2026-10-10.webp)

> [!TIP]
> Die Platine ist ein privater Prototyp und wird derzeit **nicht verkauft**. Dein **[Interesse an der Platine](https://github.com/thomasengeroff-dotcom/VentoSync/issues/new?template=pcb_interest.yml)** kannst du mir auf GitHub mitteilen. Das ist keine Bestellung; du brauchst ein kostenloses GitHub-Konto, und das Issue ist öffentlich, also bitte keine privaten Daten eintragen.
> Bitte beachte, dass ich noch nicht entschieden habe, ob ich die PCB-Produktionsdaten als Open Source zur Verfügung stellen werde.

![PCB in Gehäuse mit Antenne](../../EasyEDA-Pro/PCB%20mounting/PCB-FAN-ANT-in-Gehäuse.jpg)

> [!CAUTION]
> **LEBENSGEFAHR (230V Netzspannung):** Der Einbau des PCB in das Lüftungsgerät erfordert Arbeiten an der **230V Netzspannung**. Installation und elektrischer Anschluss dürfen **ausnahmslos nur von einer qualifizierten Elektrofachkraft** unter Beachtung der geltenden Sicherheitsvorschriften durchgeführt werden!

---

## 🎛️ Eigene Platine - PCB

Eine eigens entwickelte Platine (PCB) vereint alle Kernkomponenten in einer kompakten, robusten Einheit, die in das vorhandene VentoMaxx-Gehäuse passt. Die aktuelle **PCB v2.0** trägt ein **ESP32-C6-MINI-1U-H4**-Modul direkt auf der Platine (externe Antenne über MHF III / W.FL), Traco TMPS10-112 (12 V) sowie die Abwärtswandler AP63205 (5 V) und AP63203 (3,3 V) und **USB-C** zum Flashen (mit ESD-Schutz); der MCP23017-Portexpander der v1.0 entfällt — Tasten und Erweiterungs-Header liegen an nativen GPIOs. PCB v2.0 ist fertig und seit VentoSync 1.0 im Einsatz — die Platine für jedes Gerät im Haus; die Vorgängerin **PCB v1.0** (Seeed XIAO ESP32-C6) wird mit eigenen Firmware-Varianten weiterhin voll unterstützt.

**Wichtige Design-Prinzipien:**

- **Hohe Zuverlässigkeit & Langlebigkeit**: Komponenten wurden gezielt für eine prognostizierte Lebensdauer von >10 Jahren im 24/7-Dauerbetrieb ausgewählt.
- **Sicherheit an erster Stelle**: Trotz des geringen Stromverbrauchs folgt das Layout strengen Sicherheitsstandards, um Brandschutz und Spannungsstabilität zu gewährleisten.
- **Zukunftssichere Erweiterbarkeit** (v2.0):
  - **H2 (I²C)**: Sensorboard (SCD43 oder SGP41 + SHT45). H2 selbst ist nicht bestückt — die gewinkelten Stifte des Sensorboards werden direkt in die H2-Bohrungen gelötet (keine Steckverbindung). **Auf die Ausrichtung achten:** Pin 1 (GND, eckiges Pad) des Sensorboards muss auf Pin 1 von H2 sitzen; andersherum sind GND und VDD vertauscht.
  - **CN5 (UART, JST SH 4-polig)**: mmWave-Radar — zugleich der [Rettungsweg zum Flashen über UART0](de_installation-and-setup.md#rettungs-flashen-über-cn5-pcb-v20).
  - **CN4 (I²C, JST SH 4-polig)** (GND / 3V3 / SCL / SDA), am rechten Platinenrand direkt unter CN5: zusätzliche Umgebungssensoren.
  - **Erweiterungs-Header U36 (JST SH 8-polig)**: 4 freie GPIOs (GPB0–GPB3 = IO4, IO5, IO14, IO15) plus I²C, 3V3 und GND für eigene DIY-Erweiterungen — über I²C lässt sich hier auch ein weiterer externer I²C-Sensor anschließen. IO4, IO5 und IO15 sind Strapping-Pins des ESP32-C6 — externe Beschaltung darf beim Reset keinen festen Pegel erzwingen. Gegenstecker, Kabel und freie I²C-Adressen: [Hardware-Anleitung – Erweiterungsanschlüsse PCB v2.0](de_hardware-and-wiring.md#-erweiterungsanschlüsse-pcb-v20-jst-sh).
  - **Status-LEDs** für USB-5V, 5V und 3V3; ein Dioden-ODER versorgt die 3,3-V-Domäne wahlweise über USB, mit oder ohne Netzspannung.

![VentoSync Platine v2.0 – 3D-Ansicht](../../EasyEDA-Pro/PCB%20Prototype%20Images/3D_PCB_VentoSync-v2_2026-10-15.png)

<p align="center">
  <img src="../../EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43.jpg" width="48%" alt="Bestückte VentoSync Platine v2.0 mit Traco-Netzteil, ESP32-C6-Modul und SCD43-Sensorboard" />
  <img src="../../EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43-Detail.jpg" width="48%" alt="SCD43-Sensorboard, eingelötet in den Anschluss H2 der VentoSync Platine v2.0" />
</p>
<p align="center">
  <em><strong>Die echte Platine (VentoSync 1.0):</strong> die bestückte PCB v2.0 mit Traco-Netzteil, ESP32-C6-MINI-Modul und USB-C (links) und das in den Anschluss H2 eingelötete SCD43-Sensorboard (rechts).</em>
</p>

### Passgenaues SCD43 Sensor Board

Um die höchstmögliche Genauigkeit zu erzielen, wurde eine separate Platine speziell für den **Sensirion SCD43** entwickelt. Im Gegensatz zu generischen Breakout-Boards implementiert dieses Design die Referenzspezifikationen des Herstellers zur Entkopplung und hat genau die Dimensionen, so dass der Sensor an der exakten Zuluftöffnung positioniert werden kann:

- **Thermische Entkopplung**: Ein spezieller Frässchlitz und kupferfreie Zonen "entkoppeln" den Sensor thermisch von der Wärmekapazität der Hauptplatine.
- **Präzisionsfilterung**: Korrekte Entkopplungskondensatoren sind in unmittelbarer Nähe des Sensors platziert.
- **Perfekte Passform**: Entwickelt mit einer 1,27-mm-Winkel-Stiftleiste, die direkt in den Anschluss H2 gelötet wird und perfekt mit der Zuluftöffnung des VentoMaxx-Gehäuses ausgerichtet ist.

<img src="../../EasyEDA-Pro/PCB%20Prototype%20Images/2D_PCB_SCD43_Sensor_2026-10-12.png" alt="SCD43-Sensorboard v1.0 – Layout" width="25%" />
<img src="../../EasyEDA-Pro/PCB%20v2%20Images/SCD43-Sensorboard-v1.jpg" alt="Bestücktes SCD43-Sensorboard v1.0" width="25%" />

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

**NOx kurz erklärt:** Stickoxide (NO, NO₂) aus Verbrennung – drinnen Gasherd, Kamin, Kerzen, draußen der Straßenverkehr. Der SGP41 liefert einen **NOx-Index von 1–500**: **1** = Normalzustand (kein Ereignis), ~2–20 leichte Erhöhung, ~20–150 deutliches Ereignis (typisch beim Kochen mit Gas), > 150 starke Belastung. Es ist ein relativer Index, keine Konzentration in ppb. Details: [Hardware & Verkabelung – SGP41 + SHT45](de_hardware-and-wiring.md#-sgp41--sht45-sensorboard-voc--nox).

**Firmware-Unterstützung (SGP41 + SHT45 Board):** `ventosync_sgp41.yaml` (PCB v1.0) / `ventosync_v2_sgp41.yaml` (PCB v2.0). Der SHT45 liefert Raumtemperatur und -feuchte (Feuchte-PID, Enthalpie- und Schimmelschutz, raumweite Fusion) und kompensiert den SGP41. Da der SGP41 kein CO₂ misst, wird sein VOC-Index auf ein CO₂-Äquivalent abgebildet (`400 + 4 × (Index − 50)`, 400–2200 ppm: Index 100 → 600 ppm, 200 → 1000 ppm = Standard-CO₂-Sollwert), das `Effektiver CO2 Wert` und den CO₂-PID der Smart-Automatik speist. Der VOC-Index ist relativ zu den letzten 24 h (Sensirion-Algorithmus) und reagiert daher auf *Ereignisse* wie Kochen oder Duschen, nicht auf eine konstante Belastung. Der NOx-Index steuert die optionale **NOx-Stoßlüftung** (siehe Smart-Automatik-Funktionen).

<p align="center">
  <img src="../../EasyEDA-Pro/PCB%20Prototype%20Images/3D_PCB_SGP41_SHT45_Sensor_2026-10-12.png" width="25%" alt="3D PCB SGP41 + SHT4x Sensor Board" />
</p>
<p align="center"><em>SGP41 + SHT45-Board (VOC, NOx, Temperatur, Feuchte)</em></p>

> 👉 *Detaillierte Komponentenspezifikationen, die vollständige Stückliste (BOM), Lüfter-Verdrahtung, GPIO-Pinbelegung des XIAO ESP32-C6 und schematische Blockschaltbilder siehe [📄 Hardware, BOM & Verdrahtung Guide](de_hardware-and-wiring.md).*
