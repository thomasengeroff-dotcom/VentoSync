# 🌬️ VentoSync

**Smarte Steuerung für dezentrale Lüftungsgeräte der VentoMaxx V-WRG Serie: neue Platine rein, Original-Gehäuse, Lüfter und Bedienpanel bleiben.**

**Viel Technik, einfach bedient:** Ein Assistent erklärt jede Funktion in klaren Worten und mit Bildern. Du stellst nur ein, was du brauchst.

### 👉 [Neu hier? Die Startseite führt dich Schritt für Schritt](https://thomasengeroff-dotcom.github.io/VentoSync/)

Vom Raumplan über Firmware, Einbau und Einrichtung bis zur Bedienung, mit Erklärvideos und allen Anleitungen.

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](Readme.md)
[![Build Status](https://github.com/thomasengeroff-dotcom/VentoSync/actions/workflows/build.yaml/badge.svg)](https://github.com/thomasengeroff-dotcom/VentoSync/actions/workflows/build.yaml)
[![GitHub Release](https://img.shields.io/github/v/release/thomasengeroff-dotcom/VentoSync?color=blue&logo=github)](https://github.com/thomasengeroff-dotcom/VentoSync/releases)
[![ESPHome](https://img.shields.io/badge/ESPHome-Compatible-blue?logo=esphome)](https://esphome.io/)
[![Home Assistant](https://img.shields.io/badge/Home%20Assistant-Integration-green?logo=home-assistant)](https://www.home-assistant.io/)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

[Passt das zu mir?](#passt-das-zu-meiner-lüftung) · [Einfach bedient](#viele-funktionen-einfach-bedient) · [Funktionen](#was-kann-ventosync) · [Sensoren](#welcher-sensor-für-welchen-raum) · [Loslegen](#so-gehts-los) · [Häufige Fragen](#häufige-fragen) · [Alle Anleitungen](#alle-anleitungen)

<p align="center">
  <a href="documentation/video/VentoSync-Erklaervideo.mp4"><img src="documentation/video/VentoSync-Erklaervideo.jpg" width="48%" alt="Erklärvideo abspielen: VentoSync in gut zwei Minuten" /></a>
  <a href="documentation/video/VentoSync-Erklaervideo-Erweitert.mp4"><img src="documentation/video/VentoSync-Erklaervideo-Erweitert.jpg" width="48%" alt="Erweitertes Erklärvideo abspielen: alle wichtigen Funktionen und die Sensorplatinen in gut fünf Minuten" /></a>
</p>
<p align="center">
  <em>▶️ <a href="documentation/video/VentoSync-Erklaervideo.mp4">Erklärvideo</a>: VentoSync in gut zwei Minuten (links) · <a href="documentation/video/VentoSync-Erklaervideo-Erweitert.mp4">Erweitertes Erklärvideo</a>: alle wichtigen Funktionen und die beiden Sensorplatinen in gut fünf Minuten (rechts). Sprache: Deutsch.</em>
</p>

<p align="center">
  <img src="EasyEDA-Pro/PCB%20mounting/Ventomaxx-WRG-mit-VentoSync-PCB.jpg" width="48%" alt="VentoSync Platine im VentoMaxx V-WRG Gehäuse" />
  <img src="EasyEDA-Pro/PCB%20mounting/Ventomaxx-WRG-mit-VentoSync-PCB_Radarsensor.jpg" width="48%" alt="VentoSync Platine mit Radar-Sensor im VentoMaxx V-WRG Gehäuse" />
</p>
<p align="center">
  <em>Die VentoSync-Platine im originalen V-WRG-Gehäuse: Standard-Einbau mit externer Antenne (links) und mit optionalem Radar-Sensor, der unsichtbar hinter der Blende sitzt (rechts).</em>
</p>

## Was ist VentoSync?

VentoSync ersetzt die Steuerung der VentoMaxx V-WRG Lüftungsgeräte durch eine eigens entwickelte Platine mit ESP32-C6 und eine Open-Source-Firmware auf Basis von [ESPHome](https://esphome.io/). Die Lüftung regelt sich damit nach der tatsächlichen Luftqualität, die Geräte eines Raums stimmen sich per Funk ab, und du bedienst alles am Gerät, im Browser oder in Home Assistant.

> ⚠️ **VentoSync ist ein unabhängiges Community-Projekt und steht in keiner Verbindung zur VentoMaxx GmbH.**

## Viele Funktionen, einfach bedient

Gute Lüftung ist kompliziert: CO2, Feuchte, Wärmerückgewinnung, Nachtruhe, Sommerhitze. **Die Bedienung ist es nicht.** VentoSync regelt ab Werk selbst, und wer mehr will, wird vom **Komfort-Assistenten** im Browser durch alle erweiterten Einstellungen geführt:

- **Eine Funktion je Schritt**, erklärt in einem Satz und dann etwas genauer, ohne Fachbegriffe.
- **Ein Bild zeigt die Wirkung** und ändert sich sofort mit, wenn du einen Regler verschiebst.
- **Sinnvolle Standardwerte überall.** Was dir egal ist, überspringst du mit „Weiter“.

<p align="center">
  <a href="documentation/de/de_comfort-wizard.md"><img src="documentation/screenshots/comfort-wizard-levels.png" alt="Komfort-Assistent: Lüfterstufen der Automatik festlegen" width="32%" /></a>
  <a href="documentation/de/de_comfort-wizard.md"><img src="documentation/screenshots/comfort-wizard-night.png" alt="Komfort-Assistent: Nachtbetrieb mit Tagesverlauf" width="32%" /></a>
  <a href="documentation/de/de_comfort-wizard.md"><img src="documentation/screenshots/comfort-wizard-summer.png" alt="Komfort-Assistent: Sommerkühlung als Ablauf" width="32%" /></a>
</p>
<p align="center">
  <em>Drei der 15 Funktionen: Lüfterstufen (links), Nachtbetrieb (Mitte) und Sommerkühlung (rechts).</em>
</p>

👉 Alle Masken im Bild: **[Komfort-Assistent](documentation/de/de_comfort-wizard.md)**

## Passt das zu meiner Lüftung?

| Deine Lüftung | Passt VentoSync? |
| :--- | :--- |
| **VentoMaxx V-WRG** | ✅ Ja. Platine und Firmware sind dafür entwickelt, die Platine passt in das Gehäuse und nutzt die vorhandenen Befestigungspunkte. |
| **VentoMaxx ZR-WRG** | ❌ Nein. Diese Serie nutzt eine zentrale Steuereinheit; eine Anpassung wäre möglich, ist aber derzeit nicht umgesetzt. |
| **Andere dezentrale Geräte** mit reversierbarem 12-V-Lüfter (3-Pin oder 4-Pin PWM) | ⚠️ Prinzipiell ja, aber Platinenmaße und Bedienpanel müssen angepasst werden. |

**Du brauchst:** eine VentoSync-Platine je Lüftungsgerät, WLAN für die Einrichtung sowie für Dashboard und Home Assistant, und eine **Elektrofachkraft** für den Einbau (230 V). Optional sind ein Sensorboard, ein Radar-Sensor und Home Assistant.

### Alternativer Lüfter: ebm-papst AxiRev 126

Der Original-Lüfter kann bleiben. Der **ebm-papst AxiRev 126** ist aber der deutlich bessere und modernere Lüfter:

- **In beiden Richtungen fast gleich:** Durch die nahezu symmetrischen Flügel sind die Kennlinien für Zuluft und Abluft fast identisch (frei blasend 130 und 135 m³/h).
- **Angenehmer im Raum:** Der Richtungswechsel fällt akustisch weniger auf. Laut [Hersteller](https://www.ebmpapst.com/content/dam/ebm-papst/news/2022/axirev-126/2022_06_Pressemitteilung_AxiRev126_ebm-papst_DE.pdf) ist er bis zu 5 dB(A) leiser als sein Vorgänger.
- **Mehr Luftleistung:** Er hat mehr Reserven als der Vorgänger. VentoSync begrenzt ihn zugunsten der Lautstärke auf etwa die Luftmenge des Originals.
- **Gemessene Drehzahl** per Tachosignal.

Er ist rund und passt nicht auf die vorhandenen Schraublöcher, deshalb gibt es dafür einen Adapter aus dem 3D-Drucker.

<p align="center">
  <img src="3D-Print/AxiRev126-Adapter/views/montiert.png" width="24%" alt="AxiRev 126 im 3D-gedruckten Adapter auf der Schale des Keramikkerns" />
  <img src="3D-Print/AxiRev126-Adapter/views/explosion.png" width="40%" alt="Klemmring mit vier Schrauben, AxiRev 126 und Grundteil auseinandergezogen" />
  <img src="3D-Print/AxiRev126-Adapter/views/zusammenbau.png" width="34%" alt="CAD-Ansicht des zusammengebauten Adapters" />
</p>
<p align="center">
  <em>Der Adapter in Version 6 als CAD-Darstellung: montiert (links), auseinandergezogen (Mitte) und als CAD-Ansicht (rechts).</em>
</p>

👉 Druckdateien, Maße und Montage: **[Adapter AxiRev 126](documentation/de/de_axirev126-adapter.md)**

## Was kann VentoSync?

- 🤖 **Lüftet nach Bedarf:** Die Smart-Automatik regelt nach CO2 oder VOC und nach Feuchte. Der ganze Raum folgt dem höchsten Bedarf, auch Geräte ohne eigenen Sensor.
- 💧 **Holt keine Feuchte ins Haus:** Vor dem Entfeuchten wird geprüft, ob die Außenluft wirklich trockener ist (absolute Feuchte).
- 🔥 **Gewinnt Wärme zurück:** Der Lüfter wechselt alle 50 bis 70 Sekunden die Richtung, bis zu 85 % Wärmerückgewinnung (Herstellerangabe). Der tatsächliche Wirkungsgrad wird laufend berechnet.
- 📡 **Geräte finden sich selbst:** Alle Geräte eines Raums laufen per Funk (ESP-NOW) synchron, ohne Steuerleitung, Zentrale oder WLAN-Router dazwischen.
- 📊 **Eigenes Web-Dashboard:** animierter Luftstrom mit Live-Werten, 24-h-Verlauf mit Excel-Download, Ereignisprotokoll, Einstellungen (auf andere Geräte [übertragbar](documentation/de/de_local-web-dashboard.md#-einstellungen-übertragen-1110)) und Updates im Browser, ohne App und ohne Smart-Home-Server.
- 🏠 **Home Assistant:** wird automatisch erkannt und zeigt an, was die Lüftung gerade macht und warum. Optional gibt es [MQTT](documentation/de/de_mqtt-integration.md) und experimentell einen [Bluetooth-Proxy](documentation/de/de_bluetooth-proxy.md).
- 🪟 **Denkt mit:** [Fenstersperre](documentation/de/de_window-guard-ha-setup.md), [Abstimmung mit der Klimaanlage](documentation/de/de_smart-climate-control.md), Nachtkühlung im Sommer, [Urlaubsmodus](documentation/de/de_vacation-mode-ha-setup.md), [Filterwechsel-Alarm](documentation/de/de_filter-change-alarm-ha-setup.md) und Kindersicherung.
- 🌙 **Leise und sparsam:** 10 fein abgestufte Lüfterstufen, sanfte Richtungswechsel, LEDs dimmen nachts von selbst. Gemessen ca. 2,7 bis 6 W je Gerät, im Automatik-Betrieb etwa 7 bis 8,50 € Strom im Jahr (0,30 €/kWh).

👉 Alles ausführlich: **[Funktionen im Detail](documentation/de/de_features-in-detail.md)**

### Im Vergleich zur Original-Steuerung

| | VentoMaxx (Original) | VentoSync |
| :--- | :--- | :--- |
| Betriebsmodi | 3 | 5, inkl. Smart-Automatik |
| Lüfterstufen | 5 | 10 |
| Luftqualität | feste Feuchte-Schwellen, optional VOC | CO2 oder VOC / NOx je Raum, Feuchte mit Außenluft-Prüfung |
| Abstimmung der Geräte | über die Stromleitung | per Funk (ESP-NOW) |
| Einrichtung | DIP-Schalter auf der Platine | Assistenten im Browser, für die Einrichtung und für alle [Komfortfunktionen](documentation/de/de_comfort-wizard.md) |
| Smart Home und Dashboard | ❌ | ✅ |
| Updates | Gerät einschicken | über WLAN (OTA) |
| Frostschutz | durch den Richtungswechsel, laut Hersteller bis −20 °C | gleiches Prinzip, dazu [Frostschutz](documentation/de/de_comfort-and-safety-features.md#️-frostschutz) für Durchlüften und Stoßlüftung |
| Lizenz | proprietär | Open Source (GPL v3) |

👉 Punkt für Punkt: **[Funktionsvergleich mit VentoMaxx](documentation/de/de_ventomaxx-comparison.md)**

### So sieht es aus

<p align="center">
  <img src="documentation/screenshots/dashboard-room-view.png" alt="Web-Dashboard: Schnitt durch den Raum mit zwei Geräten, animiertem Luftstrom und Kennzahlen" width="97%" />
</p>
<p align="center">
  <img src="documentation/screenshots/dashboard-phone.png" alt="Web-Dashboard auf dem Handy" width="22%" />
  <img src="documentation/screenshots/wrg-dashboard2.png" alt="Web-Dashboard: Geräte im Raum, Ereignisprotokoll und 24-h-Verlauf mit Excel-Download" width="42%" />
  <img src="documentation/screenshots/setup-wizard-1-room.png" alt="Einrichtungs-Assistent: Raum zuordnen" width="32%" />
</p>
<p align="center">
  <em>Das Web-Dashboard jedes Geräts zeigt animiert, wie die Luft gerade durch den Raum strömt (oben). Darunter: auf dem Handy (links), Geräte, Ereignisprotokoll und 24-h-Verlauf (Mitte) und der Einrichtungs-Assistent (rechts).</em>
</p>

Das originale Bedienpanel mit 3 Tasten und 9 LEDs funktioniert weiter:

![Bedienpanel am Lüftungsgerät](images/Ventomax%20V-WRG-1/PXL_20260128_232625674.jpg)

### Die fünf Betriebsmodi

| Modus | Was passiert? |
| :--- | :--- |
| 🤖 **Smart-Automatik** *(Standard)* | Regelt sich selbst nach CO2 bzw. VOC, Feuchte und Außenluft, normalerweise mit Wärmerückgewinnung. |
| ❄️ **Wärmerückgewinnung** | Wechselt laufend zwischen Zu- und Abluft, die Stufe wählst du. |
| 🌬️ **Durchlüften** | Dauerhafter Luftstrom in eine Richtung, z. B. für kühle Sommernächte, mit Timer oder dauerhaft. |
| 💨 **Stoßlüftung** | 15 Minuten kräftig lüften, dann 105 Minuten Pause. |
| ⭕ **Aus** | Lüfter des Raums stehen, Sensoren und Dashboard laufen weiter. |

👉 Tasten, LEDs und alle Einstellungen: **[Bedienungsanleitung für Bewohner](documentation/de/de_device-user-guide.md)** · **[Bedienung & Einstellungen](documentation/de/de_control-and-settings.md)**

## Welcher Sensor für welchen Raum?

VentoSync läuft auch ganz ohne Sensoren. Für die Regelung nach Luftqualität bekommt jeder Raum das Board, das zu seiner Luft passt. Es genügt ein Gerät mit Sensorboard je Raum.

| Sensor | Misst | Ideal für |
| :--- | :--- | :--- |
| **SCD43-Board** | echtes CO2, Temperatur, Feuchte | Wohn-, Schlaf-, Kinder- und Arbeitszimmer |
| **SGP41 + SHT45-Board** | VOC, NOx (Verbrennungsgase), Temperatur, Feuchte | Küche, Bad, Räume mit Kamin oder Ofen |
| **Radar HLK-LD2450** *(optional)* | Anwesenheit | Räume, in denen die Stufe bei Anwesenheit angepasst werden soll. Fertige Firmware gibt es derzeit nur für PCB v1.0. |

<p align="center">
  <img src="EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43.jpg" width="48%" alt="Bestückte VentoSync Platine v2.0 mit Traco-Netzteil, ESP32-C6-Modul und SCD43-Sensorboard" />
  <img src="EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43-Detail.jpg" width="48%" alt="SCD43-Sensorboard, eingelötet in den Anschluss H2 der VentoSync Platine v2.0" />
</p>
<p align="center">
  <em>Die aktuelle PCB v2.0 mit Traco-Netzteil, ESP32-C6 und USB-C (links) und das eingelötete SCD43-Sensorboard (rechts).</em>
</p>

👉 Aufbau, Anschlüsse und Entscheidungshilfe: **[Platine & Sensorboards](documentation/de/de_pcb-and-sensor-boards.md)**

## So geht's los

> [!CAUTION]
> **LEBENSGEFAHR (230 V Netzspannung):** Einbau und elektrischer Anschluss dürfen **ausnahmslos nur von einer qualifizierten Elektrofachkraft** durchgeführt werden. Vor dem Öffnen des Gehäuses den Leitungsschutzschalter ausschalten und die Spannungsfreiheit prüfen.

1. **Die Platine.** Meine Platine ist ein privater Prototyp und wird derzeit **nicht verkauft**. Dein **[Interesse an der Platine](https://github.com/thomasengeroff-dotcom/VentoSync/issues/new?template=pcb_interest.yml)** kannst du mir auf GitHub mitteilen (öffentlich, keine Bestellung). Ob die Produktionsdaten der Platine offengelegt werden, ist noch nicht entschieden; Layout-PDF und Stückliste der PCB v1.0 liegen in [`EasyEDA-Pro/`](EasyEDA-Pro/).
2. **Firmware installieren.** Bei abgeschalteter Netzspannung die Platine per USB-C an den Computer anschließen, den **[VentoSync Web-Installer](https://thomasengeroff-dotcom.github.io/VentoSync/install/)** in Chrome oder Edge öffnen, Platine und Sensoren auswählen und das WLAN eintragen. Kompilieren ist nicht nötig.
3. **Einbauen lassen.** Die Elektrofachkraft setzt die Platine in das Originalgehäuse und schließt Lüfter, Bedienpanel und Netz an.
4. **Einrichten.** Im Browser `http://<geräte-ip>/` öffnen. Der Einrichtungs-Assistent führt durch Raum, Geräte-ID, Richtung und Automatik. Die übrigen Funktionen erklärt danach der [Komfort-Assistent](documentation/de/de_comfort-wizard.md).
5. **Optional: Home Assistant.** Das Gerät wird automatisch erkannt, einen Schlüssel musst du nicht eintippen.

<p align="center">
  <img src="documentation/screenshots/web-installer-page-de.png" alt="Web-Installer: Platine und Sensoren auswählen" width="32%" />
  <img src="documentation/screenshots/web-installer-dialog-4-wifi.png" alt="Installationsdialog: WLAN auswählen und Passwort eingeben" width="32%" />
  <img src="documentation/screenshots/web-installer-dialog-5-connected.png" alt="Installationsdialog: Gerät ist mit dem WLAN verbunden" width="32%" />
</p>
<p align="center">
  <em>Firmware im Browser installieren: Platine und Sensoren wählen, WLAN eintragen, mit „Visit Device“ das Dashboard öffnen. <a href="documentation/de/de_installation-and-setup.md#im-browser-installieren-empfohlen">Alle Schritte mit Bildern</a></em>
</p>

👉 Schritt für Schritt, mit Verdrahtung, Updates und Sicherheit: **[Installation & Einrichtung](documentation/de/de_installation-and-setup.md)**

## Häufige Fragen

<details>
<summary><strong>Brauche ich Home Assistant?</strong></summary>

Nein. Über das Web-Dashboard funktionieren die CO2-/VOC-Automatik, alle manuellen Modi, Updates und alle Einstellungen außer der LED-Helligkeit. Inaktiv bleiben ohne Home Assistant nur Funktionen, die Daten von dort brauchen: Feuchteregelung (Außenluftfeuchte), Sommerkühlung, Fenstersperre, Klima-Koordination und der Auslöser des Urlaubsmodus.

</details>

<details>
<summary><strong>Was passiert, wenn WLAN oder Router ausfallen?</strong></summary>

Die Lüftung läuft weiter. Die Geräte eines Raums sprechen direkt miteinander, und das Bedienpanel funktioniert unabhängig vom WLAN. Sobald das WLAN wieder da ist, verbindet sich jedes Gerät von selbst. Nur Home Assistant, Web-Dashboard und Updates sind in der Zwischenzeit nicht erreichbar. (Die Versionen 1.1.5 bis 1.2.1 starten bei einem Ausfall etwa alle 5 Minuten neu; behoben in 1.2.2.) [Mehr zu ESP-NOW](documentation/de/de_esp-now-communication.md)

</details>

<details>
<summary><strong>Muss ich alle Geräte umrüsten?</strong></summary>

VentoSync-Geräte stimmen sich nur mit anderen VentoSync-Geräten ab, denn das Original kommuniziert über die Stromleitung und VentoSync per Funk. Rüste deshalb am besten alle Geräte eines Raums gemeinsam um. Einzelne Räume nacheinander sind kein Problem.

</details>

<details>
<summary><strong>Welche Lüfter werden unterstützt?</strong></summary>

Der originale ebm-papst 4412 F/2 GLL und der ebm-papst AxiRev 126, für den es einen [3D-gedruckten Adapter](documentation/de/de_axirev126-adapter.md) gibt. Den eingebauten Lüfter wählst du in den Einstellungen unter *Lüftertyp*.

</details>

<details>
<summary><strong>Wie sicher ist das im Netzwerk?</strong></summary>

Die Verbindung zu Home Assistant ist verschlüsselt, die Funkbefehle zwischen den Geräten sind authentifiziert. Das Web-Dashboard hat standardmäßig keinen Login: Wer in deinem Netzwerk ist, kann es bedienen. Vergib außerdem einen eigenen Raumschlüssel, weil der Standardschlüssel in der Firmware öffentlich ist. [Details](documentation/de/de_installation-and-setup.md#-ota-sicherheit--api-schlüssel)

</details>

<details>
<summary><strong>Kann ich die Firmware selbst anpassen?</strong></summary>

Ja, sie ist Open Source und basiert auf ESPHome. [Firmware selbst bauen & Entwicklung](documentation/de/de_build-from-source.md)

</details>

<details>
<summary><strong>Verliere ich die Garantie?</strong></summary>

Der Umbau kann zum Erlöschen der Garantie des Lüftungsgeräts führen, siehe [Haftungsausschluss](#rechtlicher-haftungsausschluss).

</details>

## Alle Anleitungen

**Einbauen und einrichten**

| Anleitung | Inhalt |
| :--- | :--- |
| 🧭 [Startseite für neue Nutzer](https://thomasengeroff-dotcom.github.io/VentoSync/) | Geführt in sechs Schritten, mit Raumplaner, Platinen-Erklärer und Videos |
| 📕 [Kurzanleitung (PDF)](documentation/manual/VentoSync-Kurzanleitung.pdf) | Anschluss, Montage und Inbetriebnahme der PCB v2.0, bebildert zum Ausdrucken (Entwurf) |
| [Installation & Einrichtung](documentation/de/de_installation-and-setup.md) | Einbau, Lüfteranschluss, Web-Installer, WLAN, Updates, Sicherheit |
| [Dynamische Geräte-Konfiguration](documentation/de/de_dynamic-configuration.md) | Stockwerk, Raum, Geräte-ID und Phase, mit Beispielhaus |
| [Platine & Sensorboards](documentation/de/de_pcb-and-sensor-boards.md) | PCB v2.0 / v1.0, Anschlüsse, Sensorwahl je Raum |
| [Hardware, BOM & Verdrahtung](documentation/de/de_hardware-and-wiring.md) | Stückliste, Pinbelegung, Lüftertypen, Schaltbilder |
| [Adapter AxiRev 126](documentation/de/de_axirev126-adapter.md) | 3D-Druck-Adapter für den alternativen Lüfter |

**Bedienen und verstehen**

| Anleitung | Inhalt |
| :--- | :--- |
| 📕 [Benutzerhandbuch (PDF)](documentation/manual/VentoSync-Benutzerhandbuch.pdf) | Alle Funktionen in einem Dokument, für die PCB v2.0 (Entwurf) |
| [Bedienungsanleitung für Bewohner](documentation/de/de_device-user-guide.md) | Tasten, LEDs und Fehlercodes ohne Vorwissen |
| [Bedienung am Lüftungsgerät](documentation/de/de_control-panel-operation.md) | LED-Logik und Tastenfunktionen im Detail |
| [Bedienung & Einstellungen](documentation/de/de_control-and-settings.md) | Modi, Steuerungen in Home Assistant, Lüfterstufen mit PWM und Drehzahl |
| [Lokales Web-Dashboard](documentation/de/de_local-web-dashboard.md) | Dashboard und Einrichtungs-Assistent |
| [Komfort-Assistent](documentation/de/de_comfort-wizard.md) | Alle erweiterten Einstellungen einfach erklärt, mit Bildern aller Masken |
| [Funktionen im Detail](documentation/de/de_features-in-detail.md) | Alle Funktionen ausführlich, Stromverbrauch, Motivation |
| [Betriebsmodi & Programmlogik](documentation/de/de_operating-modes.md) | Ablauf der Modi mit Zeitbeispielen |
| [Komfort- & Sicherheitsfunktionen](documentation/de/de_comfort-and-safety-features.md) | Sanftanlauf, Kindersicherung, Urlaubsmodus |
| [Kindersicherung](documentation/de/de_child-lock-implementation.md) | Umsetzung und Verhalten der Tastensperre |
| [Funktionsvergleich mit VentoMaxx](documentation/de/de_ventomaxx-comparison.md) | Original und VentoSync Punkt für Punkt |

**Home Assistant und andere Systeme**

| Anleitung | Inhalt |
| :--- | :--- |
| [Home-Assistant-Dokumentation](documentation/ha-docs/docs/intro.md) | Entitäten, Actions, Events, Beispiel-Automationen |
| [Alle Entitäten](documentation/de/de_home-assistant-entities.md) | Nachschlageliste mit IDs und Wertebereichen |
| [Home Assistant Dashboard](documentation/de/de_ha-lovelace-dashboard.md) | Fertige Dashboard-Vorlage |
| [Fenstersperre](documentation/de/de_window-guard-ha-setup.md) · [Urlaubsmodus](documentation/de/de_vacation-mode-ha-setup.md) · [Filterwechsel-Alarm](documentation/de/de_filter-change-alarm-ha-setup.md) | Einrichtung in Home Assistant |
| [Klima-Koordination](documentation/de/de_smart-climate-control.md) | Zusammenspiel mit der Klimaanlage |
| [MQTT](documentation/de/de_mqtt-integration.md) · [Bluetooth-Proxy](documentation/de/de_bluetooth-proxy.md) | Node-RED, openHAB, ioBroker; BLE-Geräte (experimentell) |

**Technik und Entwicklung**

| Anleitung | Inhalt |
| :--- | :--- |
| [Smart-Automatik (Auto-Logik)](documentation/de/de_smart-automatic-logic.md) | Regelung, CO2-Intensivlüftung, NOx-Stoßlüftung, Automatik-Status |
| [CO2-Regelung](documentation/de/de_co2-control.md) · [Feuchtemanagement](documentation/de/de_humidity-management.md) | PID-Regler, absolute Feuchte, Außenluftsensor |
| [Wärmerückgewinnung & Effizienz](documentation/de/de_heat-recovery-and-efficiency.md) | Physik, Formeln, NTC-Filter |
| [ESP-NOW Kommunikation](documentation/de/de_esp-now-communication.md) | Funkprotokoll, Raum-Erkennung, Sicherheit |
| [Firmware selbst bauen & Entwicklung](documentation/de/de_build-from-source.md) | ESPHome-Umgebung, Varianten, Projektstruktur, Releases |
| [Systemarchitektur](documentation/de/de_system-architecture.md) · [Code-Architektur](documentation/de/de_code-architecture-and-maintainability.md) · [Architektur-Review](documentation/de/de_architecture-review.md) | Aufbau von System und Code |
| [Roadmap](documentation/de/de_roadmap-and-future-enhancements.md) · [KI-gestützte Lüftung](documentation/de/de_ai-powered-ventilation-control.md) | Geplante Erweiterungen und Ideen |
| [CHANGELOG](CHANGELOG.md) | Alle Änderungen je Version |

## Über das Projekt

Ich habe vor vielen Jahren bei der Haussanierung zehn VentoMaxx V-WRG installiert und war damit sehr zufrieden, nur die proprietäre Steuerung und die fehlende Smart-Home-Anbindung haben mich immer gestört. Da es keine fertige Lösung gab, habe ich eine eigene entwickelt. Sie soll allen helfen, denen es genauso geht. Die ganze Geschichte steht unter [Motivation](documentation/de/de_features-in-detail.md#motivation).

> 🎉 **VentoSync 1.0 — bereit für das ganze Haus.** Mit Version 1.0.0 (November 2026) ist die Hardware fertig: Die
> **PCB v2.0** läuft im VentoMaxx V-WRG zusammen mit den übrigen Geräten ihres Raums, und das **SCD43-Sensorboard**
> misst CO2, Temperatur und Feuchte wie geplant. Ab jetzt bekommt jedes Lüftungsgerät im Haus eine VentoSync-Platine —
> offene Hardware und offene Firmware statt der proprietären Steuerung. Was 1.0 umfasst:
> [Release Notes](CHANGELOG.md).

VentoSync wird aktiv gepflegt und weiterentwickelt, mit Fokus auf tiefere Sensorfusion, akustische Optimierung und moderne Gebäudeautomation: [Roadmap](documentation/de/de_roadmap-and-future-enhancements.md).

## Mitmachen & Sicherheit

Fehlerberichte, Messwerte von echten Geräten und Pull Requests sind willkommen — bitte die Issue-Formulare nutzen und vorher [CONTRIBUTING.md](CONTRIBUTING.md) lesen (Englisch; Issues dürfen auf Deutsch sein). Sicherheitslücken bitte vertraulich melden, wie in [SECURITY.md](SECURITY.md) beschrieben, nie als öffentliches Issue.

## Sicherheitshinweise

> [!CAUTION]
> **230V-Netzspannungsgefahr:** Während die VentoSync Steuerlogik und der Lüfterkreis im sicheren Kleinspannungsbereich (12V / 3,3V DC) arbeiten, ist das interne Netzteil direkt an die **230V-Netzspannung** angeschlossen.
>
> Schalte vor dem Öffnen des Gehäuses unbedingt den Leitungsschutzschalter am Sicherungskasten spannungsfrei. Installation und 230V-Netzanschluss **MÜSSEN zwingend durch eine qualifizierte Elektrofachkraft** gemäß den geltenden VDE- und Sicherheitsvorschriften ausgeführt werden!
>
> *Bitte beachte die spezifischen Installations- und Sicherheitsrichtlinien im Abschnitt [PCB-Montage](documentation/de/de_installation-and-setup.md#-pcb-montage--lüfter-verdrahtung) sowie im [Hardware- & Verdrahtungs-Guide](documentation/de/de_hardware-and-wiring.md).*

## Rechtlicher Haftungsausschluss

Dieses Projekt ist eine unabhängige Open-Source-Entwicklung. Es steht in **keiner** Verbindung zu der **VentoMaxx GmbH** und wird von dieser weder unterstützt noch empfohlen. Die Verwendung des Markennamens „VentoMaxx“ dient ausschließlich Identifikations- und Kompatibilitätszwecken.

Obwohl alle Anstrengungen unternommen wurden, um die Sicherheit und Funktionalität dieser Firmware und des zugehörigen PCB-Designs zu gewährleisten, übernimmt der Endbenutzer die volle Verantwortung für die Installation, Verkabelung und Nutzung. Modifikationen an Ihrem Lüftungsgerät können zum Erlöschen der Garantie führen und sollten nur von qualifiziertem Fachpersonal durchgeführt werden.

## Danksagungen / Credits

Ein besonderer Dank gilt **[patrickcollins12](https://github.com/patrickcollins12)** für sein hervorragendes Projekt **[ESPHome Fan Controller](https://github.com/patrickcollins12/esphome-fan-controller)**. Seine Implementierung und Erläuterungen zur Nutzung des [ESPHome PID Climate](https://esphome.io/components/climate/pid/) Moduls für geräuschlose (lautlose) stufenlose PWM-Lüftersteuerungen dienten als maßgebliche Inspiration und Grundlage für die CO2- und Feuchtigkeitsautomatik in diesem Projekt.

## Lizenz

Dieses Projekt steht unter der [GNU General Public License v3.0 (GPLv3)](LICENSE).
Feel free to fork & improve!

---

**Made with ❤️ and ESPHome**
