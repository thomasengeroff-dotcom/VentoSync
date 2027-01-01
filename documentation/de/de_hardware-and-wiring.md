# 🛠️ Hardware, Stückliste (BOM) & Verdrahtung

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_hardware-and-wiring.md)


Dieses Dokument bietet detaillierte Spezifikationen der zentralen Hardware-Komponenten, Aktoren, Umgebungssensoren, der Bedienpanel-Anbindung, der GPIO-Pinbelegung sowie der schematischen Schaltungsarchitektur von VentoSync.

---

## 🛠️ Hardware & Bill of Materials (BOM)

### Zentrale Einheit

| Komponente | Beschreibung |
| :--- | :--- |
| **MCU** | **PCB v2.0:** Modul ESP32-C6-MINI-1U-H4 direkt auf der Platine. **PCB v1.0:** [Seeed Studio XIAO ESP32C6](https://wiki.seeedstudio.com/xiao_esp32c6_getting_started/) (beide RISC-V, WiFi 6, Zigbee/Matter ready) |
| **Power** | TRACO POWER TMPS 10-112 (230V AC zu 12V DC, 10W) <br>– **Premium-Wahl:** Zertifiziert nach **EN 60335-1** (Haushaltsgeräte) und **EN 62368-1** (IT/Industrie). Die Wahl fiel auf dieses High-End-Modul von Traco Power (Schweiz), da es durch seine doppelte Isolierung (**Schutzklasse II**) und hohe Isolationsspannung (4kV) maximale Sicherheit bietet. Im Gegensatz zu günstigen Netzteilen erfüllt es die strengen EMV-Anforderungen der **Klasse B** ohne externe Filter und ist für den wartungsfreien Dauerbetrieb (>10 Jahre) in Wohnräumen ausgelegt. |
| **Netzsicherung** | Feinsicherung 5×20 mm, **1,6 A träge**, 250 V, im Halter FH1. Die „10 A“ in der BOM sind nur der Nennwert des **Halters** — keine 10-A-Sicherung einsetzen. |
| **DC/DC** | Diodes Inc. AP63205 (12V->5V) & AP63203 (12V->3.3V) <br>– **Eigenentwicklung:** Diese zwei professionellen Abwärtswandler (Buck Converter) wurden für eine hocheffiziente Energiewandlung (bis zu 94% Effizienz) direkt auf dem PCB implementiert. Sie gewährleisten eine extrem stabile Spannungsversorgung für MCU und Sensorik bei minimaler Wärmeentwicklung – ein wesentlicher Faktor für die Langzeitstabilität des Systems im Dauerbetrieb. |

### Aktoren & Sensoren

| Komponente | Beschreibung | Dokumentation |
| :--- | :--- | :--- |
| **Lüfter** | Original Ventomaxx V-WRG (EBM-PAPST 4412 F/2 GLL) 3-Pin PWM oder **ebm-papst AxiRev 126** (4-Pin PWM mit Tacho) — Auswahl über *Lüftertyp*, siehe [Lüftertypen](#lüftertypen-lüftertyp). Der AxiRev wird mit einem 3D-gedruckten Adapter eingebaut ([Adapter AxiRev 126](de_axirev126-adapter.md)). | [Fan Component](https://esphome.io/components/fan/speed.html) |
| **SCD43** | Sensirion CO2-Sensor (Echtes CO2 400-5000ppm, Temp, Hum) via I²C. Steck-Sensorboard für H2 (PCB v1 und v2). Firmware mit dem SCD43-Board als einzigem Klimasensor: `ventosync_scd43_only.yaml` (PCB v1) / `ventosync_v2_scd43_only.yaml` (PCB v2); `ventosync.yaml` erwartet zusätzlich den LD2450 | [SCD4X Component](https://esphome.io/components/sensor/scd4x.html) |
| **SGP41 + SHT45** | Alternatives Steck-Sensorboard für H2 (PCB v1 und v2, statt des SCD43-Boards): Sensirion SGP41 VOC-/NOx-Index + SHT45 Temperatur/Feuchte via I²C (0x59 / 0x44, **nur 3,3 V**). Firmware `ventosync_sgp41.yaml` (PCB v1) / `ventosync_v2_sgp41.yaml` (PCB v2) — der SHT45 liefert Raumtemperatur/-feuchte, der VOC-Index wird für die Smart-Automatik auf ein CO2-Äquivalent abgebildet. | [SGP4x](https://esphome.io/components/sensor/sgp4x.html), [SHT4x](https://esphome.io/components/sensor/sht4x.html) |
| **BMP390** / **BMP388** | Bosch Hochpräziser Barometrischer Drucksensor via I²C — BMP390 auf PCB v1, BMP388 auf PCB v2 (pin- und treiberkompatibel, gleiche Adresse 0x76; der BMP390 war bei JLCPCB nicht lieferbar) | [BMP3XX Component](https://esphome.io/components/sensor/bmp3xx.html) |
| **NTCs** | 2x NTC 10k (Zuluft/Abluft) für Effizienzmessung | [NTC Sensor](https://esphome.io/components/sensor/ntc.html) |
| **I/O Expander** | **MCP23017** (I2C) für die Taster des VentoMaxx-Panels — nur PCB v1.0; auf PCB v2.0 hängen die Taster direkt an GPIOs | [MCP23017](https://esphome.io/components/mcp23017.html) |
| **LED Driver** | **PCA9685** (I2C) für dimmbare LEDs im VentoMaxx Panel | [PCA9685](https://esphome.io/components/output/pca9685.html) |

![Lüfter Anschluss](../../EasyEDA-Pro/PCB%20mounting/PCB-Anschluss-FAN2.jpg)
*Lüfter-Anschlussbelegung mit Originalkabel.*

Die vollständige Stückliste (Bill of Materials) der PCB v1.0 befindet sich im Unterordner [../../EasyEDA-Pro](../../EasyEDA-Pro) in der [BOM](../../EasyEDA-Pro/BOM_VentoSync_PWM_PCB_VentoSync-WRG_ESP32_PWM_2026-03-01.csv) .

### Lüftertypen (Lüftertyp)

Seit *1.1.0* werden zwei Lüfter unterstützt. Beide nutzen **ein PWM-Signal für Drehzahl und Richtung** (2 kHz) — 50 % =
Stillstand, unter 50 % Abluft, über 50 % Zuluft — und kommen an dieselbe Lüfterklemme. Den in jedem Gerät eingebauten Lüfter
wählst du mit **Lüftertyp** (`select.luftertyp`): Home Assistant → *Konfiguration*, Web-Dashboard → *Einstellungen →
Gerätekonfiguration* oder Schritt 2 des Einrichtungs-Assistenten. Standard: der Original-Lüfter. Die Einstellung gilt pro
Gerät und wird im NVS gespeichert.

| | VentoMaxx Original | ebm-papst AxiRev 126 |
| :--- | :--- | :--- |
| **Typ** | ebm-papst 4412 F/2 GLL (VarioPro), 119 mm | AR126-00253 12V P/2 (Art.-Nr. 8315100253), Ø 126 mm, 26,4 mm tief |
| **Adern** | 3: +12 V, GND, PWM — kein Tacho | 4: **rot** +12 V, **blau** GND, **violett** PWM, **weiß** Tacho |
| **PWM-Kennlinie** | Stufe 1 = 30 % / 70 %, Stufe 10 = 5 % / 95 % (an der Originalsteuerung gemessen) | Datenblatt: 4200 U/min bei ≤ 10 % / ≥ 90 %, linear bis 500 U/min bei 40 % / 60 %, 500 U/min bis 45 % / 55 %, dazwischen Stopp (aktive Bremse bei 50 %), 1–5 kHz |
| **Tacho** | — (Drehzahl wird geschätzt) | Open Collector, 2 Impulse/Umdrehung → gemessene `Lüfter Drehzahl` (GPIO20), auch 0 im Stillstand |
| **PWM-Frequenz** | 2 kHz | 2 kHz (1 kHz in *1.1.1* lief unruhiger) |
| **Platinen-Kalibrierung** | — | Kennlinie um +2,0 Punkte verschoben (seit *1.1.3*), siehe unten |
| **Freiblasender Volumenstrom** | — | 130 m³/h (über Stege blasend) / 135 m³/h, max. 98–102 Pa, 2,5 W |
| **Volumenstrom eingebaut, Stufe 1–10** | 17–43 m³/h (VentoMaxx-Angaben) | 17–44 m³/h (Schätzung, siehe unten) |
| **Datenblatt** | — | [PDF](../datasheets/ebm-papst_AxiRev126_AR126-00253_8315100253.pdf) (Produktdatenblatt 8315100253, Rev. 4.200) |

**AxiRev-Profil (seit *1.1.4*):** Die 10 Stufen sind gleichmäßig verteilt — jede etwa 11 % schneller als die darunter —
von 893 U/min (Stufe 1, 17 m³/h, so viel Luft wie Stufe 1 des Original-Lüfters) bis 2310 U/min (Stufe 10, ≈ 44 m³/h, etwa
das Maximum des Original-Lüfters). Drehzahlen über 2310 U/min nutzt das Profil nicht: Im Gerät sind sie zu laut.
(*1.1.0*–*1.1.3*: Stufen 1–6 wie der Original-Lüfter, Stufen 7–10 bis 4200 U/min — die heutige Stufe 10 war damals Stufe 8.)

| Stufe | Original (m³/h) | AxiRev (m³/h, geschätzt) | AxiRev U/min | AxiRev PWM Abluft / Zuluft (kalibriert) | Original PWM Abluft / Zuluft |
| :---: | :---: | :---: | :---: | :---: | :---: |
| 1 | 17 | 17 | 893 | 38,9 % / 65,2 % | 30,0 % / 70,0 % |
| 2 | 18 | 19 | 998 | 38,0 % / 66,1 % | 28,3 % / 71,7 % |
| 3 | 20 | 21 | 1103 | 37,2 % / 66,9 % | 26,4 % / 73,6 % |
| 4 | 21 | 23,5 | 1234 | 36,1 % / 68,0 % | 24,2 % / 75,8 % |
| 5 | 22,5 | 26 | 1365 | 35,0 % / 69,1 % | 21,7 % / 78,3 % |
| 6 | 24 | 29 | 1523 | 33,8 % / 70,3 % | 18,9 % / 81,1 % |
| 7 | 29 | 32 | 1680 | 32,5 % / 71,6 % | 15,8 % / 84,2 % |
| 8 | 34 | 35,5 | 1864 | 31,0 % / 73,1 % | 12,5 % / 87,5 % |
| 9 | 38,5 | 39,5 | 2074 | 29,3 % / 74,8 % | 8,9 % / 91,1 % |
| 10 | 43 | 44 | 2310 | 27,4 % / 76,7 % | 5,0 % / 95,0 % |

- **Die AxiRev-Volumenströme sind geschätzt, nicht gemessen.** Aus dem Betriebspunkt des Original-Lüfters (43 m³/h) ergibt
  sich der Widerstand des Geräts (Keramikspeicher, Filter, Haube); mit der Kennlinie des AxiRev folgen daraus 75–90 m³/h bei
  4200 U/min — angenommen sind 80 m³/h, der Volumenstrom skaliert mit der Drehzahl (2310 U/min → 44 m³/h). Die Werte fließen nur in die Schätzung der
  zurückgewonnenen Energie (Wh) ein; die Konstanten stehen in `components/ventilation_logic/fan_profile.h`.
- **Geräusch:** Bei voller Drehzahl ist der AxiRev deutlich lauter (Datenblatt: 52–55 dB(A) freiblasend bei 4200 U/min),
  deshalb endet das Profil bei 2310 U/min. Das Standard-Maximum der Smart-Automatik (Stufe 7) liegt bei etwa 1680 U/min.
- **Gemischte Räume:** In Stufe 1 fördern beide Lüfter gleich viel Luft, in Stufe 10 fast gleich viel (44 / 43 m³/h);
  dazwischen fördert der AxiRev bis zu etwa 5 m³/h mehr (Stufe 6: 29 / 24 m³/h). Ein Push-Pull-Paar mit je einem Lüftertyp
  ist in den mittleren Stufen also leicht unausgeglichen — am besten in allen Geräten eines Raums denselben Lüfter verwenden.
- **12-V-Versorgung:** Der Lüfter läuft nur mit den 12 V des Traco-Netzteils. Wird die Platine nur über USB versorgt, läuft
  die Firmware, der Lüfter steht aber.
- **Richtung:** Bläst das Gerät in seiner Zuluft-Phase hinaus, den Lüfter im Gehäuse umdrehen — nicht die Phase tauschen.
  Der 3D-gedruckte Adapter (ab Version 6) passt in beiden Lagen.
- **Einbau:** Der AxiRev (Ø 126 mm) braucht im VentoMaxx-Gehäuse einen Adapter — ein 3D-druckbarer liegt in
  [`3D-Print/AxiRev126-Adapter/`](../../3D-Print/AxiRev126-Adapter/), siehe [Adapter AxiRev 126](de_axirev126-adapter.md).

**Platinen-Kalibrierung des AxiRev (seit *1.1.3*).** Der AxiRev regelt seine Drehzahl selbst — aber auf das
Tastverhältnis, das er *sieht*. Die Platine zieht die PWM-Leitung über einen MOSFET auf Masse; hochgezogen wird sie vom
internen Pull-up des Lüfters, und das dauert. Jede High-Phase ist dadurch einige Mikrosekunden kürzer, auf der
VentoSync-Platine ist die Datenblatt-Kennlinie deshalb insgesamt zu höheren Tastverhältnissen verschoben. Gemessen auf einer
PCB v2.0 bei 2 kHz: 900 U/min brauchen **65,3 % Zuluft / 38,8 % Abluft** statt 63,2 % / 36,8 % laut Datenblatt. Die
Firmware addiert diese Verschiebung (+2,06 Punkte Zuluft, +2,04 Punkte Abluft) auf jede Stufe (die PWM-Spalte oben enthält
sie bereits); der Stopp bleibt bei genau 50 %. Die Konstanten heißen `AXIREV_CAL_*` in
`components/ventilation_logic/fan_profile.h`.

`Lüfter Drehzahl` zeigt die **gemessene** Tacho-Drehzahl — nie eine Schätzung, 0 im Stillstand. Die Firmware regelt danach
nicht nach: Die Drehzahlregelung aus *1.1.1* / *1.1.2* wurde in *1.1.3* durch diese feste Kalibrierung ersetzt. Gegendruck
durch Wind oder Kamineffekt senkt deshalb den Volumenstrom entlang der Lüfterkennlinie. Einen blockierten, defekten oder viel zu
langsamen Lüfter meldet das Gerät seit *1.6.0*: [Lüfterüberwachung](de_comfort-and-safety-features.md#-lüfterüberwachung-axirev-126).

### 🌿 SGP41 + SHT45 Sensorboard: VOC & NOx

**Welches Board für welchen Raum?**

- **SCD43-Board** – für alle Räume, in denen die Luftqualität vor allem durch das **von Menschen ausgeatmete CO₂** bestimmt wird: Wohnzimmer, Schlafzimmer, Kinderzimmer, Büro.
- **SGP41 + SHT45-Board** – vor allem für die **Küche** und Räume mit **offenem Kamin, Holzofen oder anderen Verbrennungsgeräten**. Dort verschlechtern Kochdünste, Gerüche und Verbrennungsgase (NOx) die Luft, während der CO₂-Wert oft niedrig bleibt. Auch für Bäder geeignet (Feuchte + Gerüche).

Firmware: SCD43-Board `ventosync_scd43_only.yaml` (PCB v1) / `ventosync_v2_scd43_only.yaml` (PCB v2); SGP41 + SHT45-Board `ventosync_sgp41.yaml` (PCB v1) / `ventosync_v2_sgp41.yaml` (PCB v2).

**Was ist NOx?** NOx steht für **Stickoxide**, vor allem Stickstoffmonoxid (NO) und Stickstoffdioxid (NO₂). Sie entstehen bei Verbrennung mit hoher Temperatur:

- **Drinnen:** Gasherd und Gasbackofen (die wichtigste Quelle), Gastherme mit Abgasproblem, Kerzen, offener Kamin / Holzofen, Zigaretten.
- **Draußen:** vor allem Straßenverkehr (Dieselabgase) – gelangt über offene Fenster oder die Lüftung nach innen.

NO₂ reizt die Atemwege und ist besonders für Asthmatiker und Kinder relevant, deshalb gibt es dafür Grenzwerte für die Außenluft.

**Was der SGP41 liefert:** keine Konzentration (kein ppb oder µg/m³), sondern einen **Index von 1–500**. Der Sensirion-Algorithmus vergleicht das aktuelle Signal mit dem, was er in den letzten Stunden gelernt hat:

| NOx-Index | Bedeutung (grobe Orientierung) |
|---|---|
| **1** | Normalzustand, kein NOx-Ereignis – diesen Wert siehst du die meiste Zeit |
| **~2–20** | Leichte Erhöhung, z. B. eine Kerze oder etwas Verkehrsluft |
| **~20–150** | Deutliches Ereignis – typisch beim Kochen auf dem Gasherd |
| **> 150** | Starke Belastung, z. B. mehrere Gasflammen über längere Zeit oder Rauch |

Die Abstufungen sind Faustwerte, keine offiziellen Grenzwerte: Ein Index von 50 bedeutet nicht „50 ppb“, sondern nur „deutlich mehr als der gelernte Normalzustand“.

**VOC-Index vs. NOx-Index:**

- **VOC-Index:** Normalzustand = **100**; darunter besser als üblich, darüber schlechter. Reagiert auf Gerüche, Kochdünste, Reinigungsmittel, Ausdünstungen und Menschen. Firmware: wird auf ein CO₂-Äquivalent abgebildet (`400 + 4 × (Index − 50)`, 400–2200 ppm), das die CO₂-Regelung der Smart-Automatik steuert.
- **NOx-Index:** Normalzustand = **1**, weil es in der Regel gar kein NOx gibt. Schlägt nur bei Verbrennungsereignissen aus. Firmware: wird in Home Assistant angezeigt (`sensor.sgp41_nox_index`) und steuert die optionale **NOx-Stoßlüftung** (Schalter `NOx-Stoßlüftung`, Standard aus).

Nach dem Einschalten braucht der Algorithmus ein paar Minuten, bis überhaupt Werte kommen (NOx etwas länger als VOC), und mehrere Stunden, bis er die Raumluft gelernt hat – die ersten Werte nach dem Flashen also nicht überbewerten.

**NOx-Stoßlüftung (seit 0.10.38):** In der Smart-Automatik erhöht ein NOx-Index über der Schwelle (HA-Zahl `NOx-Stoßlüftung: Schwelle`, 20–100) für 60 s die Lüftung des Raums auf die Automatik-Maximalstufe; sie endet 10 min, nachdem der Index unter die halbe Schwelle gefallen ist (max. 60 min). Weil NOx auch von **draußen** kommen kann (Straßenverkehr), wird die Stoßlüftung **sofort abgebrochen**, wenn der Index nicht sinkt, während das Gerät Außenluft hineinbläst. Der raumweite Schalter `NOx-Stoßlüftung` ist **standardmäßig aus** — in Räumen mit Gasherd oder Kamin einschalten. Details: [Smart-Automatik Logik – NOx-Stoßlüftung](de_smart-automatic-logic.md#8-nox-stoßlüftung-sgp41--sht45-board-seit-01038).

### 🔌 Erweiterungsanschlüsse PCB v2.0 (JST SH)

Alle Erweiterungsanschlüsse der PCB v2.0 sind **JST SH** (1,0 mm Rastermaß, stehend, SMD). Die I²C-Leitungen an U36 und CN4 sind **derselbe 3,3-V-Bus** wie das Sensorboard an H2 (4,7-kΩ-Pull-ups auf der Hauptplatine) — an beiden kann also ein weiterer externer I²C-Sensor angeschlossen werden.

| Anschluss | Position | Belegung (Bestückungsdruck) | Bauteil auf der Platine | Gegenstecker (Kabelseite) |
| :--- | :--- | :--- | :--- | :--- |
| **U36** – Erweiterung | – | GND · 3V · GPB0 · GPB1 · GPB2 · GPB3 · SCL · SDA (8-polig) | JST BM08B-SRSS-TB | JST-Gehäuse **SHR-08V-S-B** + Crimpkontakte **SSH-003T-P0.2** (AWG 28–32) |
| **CN4** – I²C | rechter Platinenrand, unter CN5 | GND · 3V3 · SCL · SDA (4-polig) | JST BM04B-SRSS-TB | JST-Gehäuse **SHR-04V-S-B** + Crimpkontakte **SSH-003T-P0.2** |
| **CN5** – Radar (UART0) | rechter Platinenrand, über CN4 | 5V · GND · TX · RX (4-polig) | JST BM04B-SRSS-TB | JST-Gehäuse **SHR-04V-S-B** + Crimpkontakte **SSH-003T-P0.2** |

- **Kabel:** Die winzigen SH-Kontakte lassen sich nur mit Spezialzange crimpen — praktischer sind fertig gecrimpte JST-SH-1,0-mm-Kabel (Einzellitzen oder 4-/8-polige Kabel mit Gehäuse an einem oder beiden Enden).
- **Qwiic / STEMMA QT:** Diese Kabel nutzen ebenfalls 4-polige JST-SH-Stecker, aber mit der Reihenfolge GND · 3V3 · **SDA · SCL**. Vor dem Einstecken mit dem Bestückungsdruck von CN4 vergleichen — vertauschte SDA/SCL beschädigen nichts, aber der Sensor antwortet nicht.
- **Belegte I²C-Adressen:** 0x40 (PCA9685), 0x76 (BMP390 / BMP388) und das Sensorboard an H2 (SCD43 0x62 bzw. SGP41 0x59 + SHT45 0x44). Ein externer Sensor braucht eine freie Adresse und eine eigene ESPHome-Konfiguration — die Firmware-Varianten enthalten keine.
- **GPB0–GPB3** (U36) sind IO4, IO5, IO14 und IO15. IO4, IO5 und IO15 sind Strapping-Pins des ESP32-C6: Externe Beschaltung darf beim Reset keinen festen Pegel erzwingen.

### 🔍 Testpunkte & erste Inbetriebnahme (PCB v2.0)

Für eine neu gefertigte, noch nie eingeschaltete Platine. Eine Platine, die schon läuft, braucht diese Schritte nicht.

> [!CAUTION]
> **Auf der Platine liegen 230 V an.** Alle ersten Prüfungen **ohne Netzspannung** machen, nur mit USB oder einem strombegrenzten 12-V-Labornetzteil. Die Messwerte mit Netzspannung darf nur eine Elektrofachkraft aufnehmen.

| Testpunkt | Zweck | Sollwert |
| :--- | :--- | :--- |
| **GND** | Bezugspunkt | – |
| **12V** | Ausgang des Traco-Netzteils | ≈ 12 V (nicht bei reiner USB-Versorgung) |
| **5V** | Versorgung des Radars | ≈ 5,0 V (nicht bei reiner USB-Versorgung) |
| **3V** | Versorgung von ESP32 und Sensoren | ≈ 3,3 V |
| **VIN_3V3** | Eingang des 3,3-V-Reglers | ≈ 11,5 V mit Netzspannung, ≈ 4,5 V nur mit USB |
| **USBV5** | 5 V vom USB-C-Anschluss | ≈ 5 V bei eingestecktem USB-Kabel |
| **EN** | Reset des ESP32 | 3,3 V im Betrieb, 0 V bei gedrückter Taste **RESET** |
| **BOOT** | Download-Modus (IO9) | 3,3 V, 0 V bei gedrückter Taste **BOOT** |
| **SDA / SCL** | I²C-Bus | 3,3 V im Ruhezustand |
| **FAN_PWM / FAN_TACHO** | Lüftersteuerung | PWM-Signal bzw. Drehzahlimpulse |

**Reihenfolge:**

1. **Sichtprüfung:** Polung der Dioden und Elkos, Lage von ESP32-Modul, USB-Schutzbaustein und Spannungsreglern.
2. **Kurzschlussprüfung ohne Strom:** 12V, 5V, 3V und USBV5 dürfen keinen Kurzschluss gegen GND haben.
3. **Nur USB-C anschließen:** USBV5 ≈ 5 V, VIN_3V3 ≈ 4,5 V, 3V ≈ 3,3 V. Lüfter und Radar bleiben dabei aus, das ist richtig so.
4. **Firmware aufspielen** mit dem [Web-Installer](de_installation-and-setup.md#im-browser-installieren-empfohlen). Ist kein USB-Anschluss zu sehen, hilft das [Rettungs-Flashen über CN5](de_installation-and-setup.md#rettungs-flashen-über-cn5-pcb-v20).
5. **I²C-Geräte prüfen:** Im ESPHome-Log müssen 0x40 (PCA9685) und 0x76 (BMP388) erscheinen, dazu das Sensorboard, falls vorhanden (SCD43 0x62 bzw. SGP41 0x59 + SHT45 0x44).
6. **12 V vom Labornetzteil** (Strombegrenzung etwa 500 mA) auf der Niederspannungsseite: 5V prüfen, dann PWM und Drehzahlsignal des Lüfters.
7. **Netzspannung zuletzt** und nur, wenn die Platine eingebaut ist und auf der Netzseite nichts berührt werden kann, am besten über einen Trenntransformator oder FI-Schutzschalter.

### 🖱️ Bedienpanel am Gerät

| Komponente | Beschreibung | Dokumentation |
| :--- | :--- | :--- |
| **VentoMaxx Panel** | Original Panel (14-Pin FFC). 3 Taster, 9 LEDs (via PCA9685 dimmbar). | Die PIN-Belegung des Original-Panels wurde von mir vollständig durchgemessen und dokumentiert, um die exakte Ansteuerung über das eigene PCB und die Port-Expander (MCP23017/PCA9685) zu ermöglichen. |

![Control-Panel Adapter](../../images/Ventomax%20V-WRG-1/Control-Panel%20Adapter.jpg)

---

## 🔌 Pinbelegung & Verkabelung

Die Tabelle gilt für die **PCB v1.0** mit dem [Seeed XIAO ESP32C6](https://wiki.seeedstudio.com/xiao_esp32c6_getting_started/). Die **PCB v2.0** nutzt dieselben GPIOs, außer: Die Panel-Taster liegen auf GPIO2 (Power), GPIO3 (Modus) und GPIO6 (Stufe) — einen MCP23017 gibt es nicht —, und der Drucksensor ist ein BMP388.

⚠️ **WICHTIG:** Der Lüfter läuft mit 12V, die Logik mit 3.3V oder auch 5V (radar sensor). Entsprechende Spannungsteiler und Schutzbeschaltungen sind vorhanden.

| XIAO Pin | GPIO | Funktion | Bemerkung |
| :--- | :--- | :--- | :--- |
| **D0** | GPIO0 | [ADC Input](https://esphome.io/components/sensor/adc.html) | NTC Außen (`temp_zuluft`, „Temp. Zuluft (Außen)“) |
| **D1** | GPIO1 | [ADC Input](https://esphome.io/components/sensor/adc.html) | NTC Innen (`temp_abluft`, „Temp. Abluft (Innen)“) |
| **D2** | GPIO2 | Output | **MCP23017 Reset** |
| **D3** | GPIO21 | Output | **PCA9685 OE** (Output Enable) |
| **D4** | GPIO22 | [I2C SDA](https://esphome.io/components/i2c.html) | SCD43, BMP390, PCA9685, MCP23017 |
| **D5** | GPIO23 | [I2C SCL](https://esphome.io/components/i2c.html) | SCD43, BMP390, PCA9685, MCP23017 |
| **D6** | GPIO16 | [UART TX](https://esphome.io/components/uart.html) | → **HLK-LD2450 Radar RX** |
| **D7** | GPIO17 | [UART RX](https://esphome.io/components/uart.html) | ← **HLK-LD2450 Radar TX** |
| **D8** | GPIO19 | [PWM Output](https://esphome.io/components/output/ledc.html) | **Fan PWM Primary** |
| **D9** | GPIO20 | [Pulse Counter](https://esphome.io/components/sensor/pulse_counter.html) | **Fan Tacho** (Pullup via 3V3) |
| **D10** | GPIO18 | - | Unbelegt (NC) |

### 📊 Schematische Darstellung (Konzept, PCB v2.0)

Blockschaltbild der aktuellen **PCB v2.0** (ESP32-C6-MINI-1U-H4, GPIO-Nummern des Moduls). Die Pin-Tabelle oben und das eingeklappte Diagramm unten beschreiben die Vorgängerin **PCB v1.0** (Seeed XIAO ESP32-C6 + MCP23017).

```mermaid
graph TD
    MAINS["230V AC"] -->|"Sicherung FH1 (1,6 A träge)"| TRACO["Traco TMPS10-112 (230V→12V)"]
    TRACO --> AP5V["AP63205 (12V→5V)"]
    TRACO -->|"Dioden-ODER"| AP3V["AP63203 (→3.3V)"]
    USBC["USB-C"] -->|"Dioden-ODER"| AP3V
    AP3V --> ESP["ESP32-C6-MINI-1U-H4<br/>Antenne MHF III / W.FL"]
    USBC -->|"USB D-/D+ IO12/IO13 (USBLC6)"| ESP

    subgraph Digital_Bus_I2C ["I2C Bus (IO22 SDA / IO23 SCL)"]
    ESP --> PCA9685["PCA9685 LED-Treiber"]
    ESP --> BMP388["BMP388 Drucksensor"]
    ESP --> H2["H2: Sensorboard<br/>SCD43 oder SGP41 + SHT45"]
    ESP --> EXT_I2C["CN4 / U36: externer I2C-Sensor"]
    end

    subgraph Panel ["VentoMaxx Bedienpanel (14-pol. FPC, U8)"]
    PCA9685 -->|"OE IO21"| LEDS["Panel-LEDs"]
    BTNS["Tasten Power / Modus / Stufe"] -->|"IO2 / IO3 / IO6"| ESP
    end

    subgraph Power_Fan ["Lüfter-Steuerung"]
    ESP -->|"PWM IO19"| FAN_CTRL["Lüfter-Interface"]
    FAN_CTRL -->|"CN1 4-polig"| FAN["Lüfter 12V"]
    FAN -->|"Tacho IO20"| ESP
    end
    TRACO -->|12V| FAN

    subgraph Sensors ["Sensoren"]
    NTCS["NTC-Sensoren (U17 / U18)"] -->|"ADC IO0 / IO1"| ESP
    end

    subgraph UART_EXT ["CN5: UART0 (auch Rettungs-Flashen)"]
    ESP <-->|"TXD0 IO16 / RXD0 IO17"| RADAR["HLK-LD2450 Radar"]
    end
    AP5V -->|5V| RADAR

    ESP -->|"IO4 / IO5 / IO14 / IO15"| GPB["U36: GPB0–GPB3"]
```

<details>
<summary>PCB v1.0 (Seeed XIAO ESP32-C6 + MCP23017)</summary>

```mermaid
graph TD
    PSU[12V Netzteil] --> FAN[Lüfter Motor]
    PSU --> AP5V["AP63205 (12V→5V)"]
    PSU --> AP3V["AP63203 (12V→3.3V)"]
    AP5V --> XIAO[ESP32C6 XIAO]
    AP3V --> MCP
    AP3V --> SCD43
    AP3V --> BMP390
    AP3V --> PCA9685

    subgraph Digital_Bus_I2C ["I2C Bus (D4/D5)"]
    XIAO -->|D4/D5| MCP[MCP23017 GPIO-Expander]
    XIAO -->|D4/D5| SCD43[SCD43 CO2-Sensor]
    XIAO -->|D4/D5| BMP390[BMP390 Drucksensor]
    XIAO -->|D4/D5| PCA9685[PCA9685 PWM-Expander]
    MCP -->|14-Pin FFC| PANEL[VentoMaxx Bedienpanel]
    end

    subgraph Power_Fan ["Lüfter-Steuerung"]
    XIAO -->|D8 PWM| FAN_CTRL[Universal Fan Interface]
    FAN_CTRL -->|4-Pin PWM| FAN[Lüfter 12V]
    FAN -->|Tacho D9| XIAO
    end

    subgraph Sensors ["Sensoren"]
    XIAO -->|ADC D0/D1| NTCS[NTC Sensoren]
    end

    subgraph UART_EXT ["UART Erweiterung"]
    XIAO -->|TX D6 / RX D7| UART_CON[UART-Anschluss / HLK-LD2450]
    end
```

</details>
