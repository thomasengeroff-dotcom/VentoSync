# 🛠️ Installation & Einrichtung

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_installation-and-setup.md)

Vom Einbau der Platine über die Firmware-Installation im Browser bis zu Home Assistant, Updates und Sicherheit. Lieber geführt, mit Bildern und zum Abhaken? Dann nimm die [Startseite für neue Nutzer](https://thomasengeroff-dotcom.github.io/VentoSync/). Wer die Firmware selbst kompilieren möchte, liest zusätzlich [Firmware selbst bauen & Entwicklung](de_build-from-source.md).

## 📑 Inhalt

- [🧰 PCB-Montage & Lüfter-Verdrahtung](#-pcb-montage--lüfter-verdrahtung)
  - [Gehäuse-Einbau & Kabelführung](#gehäuse-einbau--kabelführung)
  - [Lüfter-Kabelanschluss (Original 3-Pin / 4-Pin)](#lüfter-kabelanschluss-original-3-pin--4-pin)
  - [Adapter für den AxiRev 126 (3D-Druck)](#adapter-für-den-axirev-126-3d-druck)
- [⚡ Erstmaliges Flashen & Inbetriebnahme](#-erstmaliges-flashen--inbetriebnahme)
- [🔄 OTA-Updates & Home Assistant Integration](#-ota-updates--home-assistant-integration)
  - [🔐 OTA-Sicherheit & API-Schlüssel](#-ota-sicherheit--api-schlüssel)
  - [🌐 Zugriff auf das Web-Dashboard (standardmäßig ohne Login)](#-zugriff-auf-das-web-dashboard-standardmäßig-ohne-login)
  - [📡 ESP-NOW-Sicherheit (authentifiziert, nicht verschlüsselt)](#-esp-now-sicherheit-authentifiziert-nicht-verschlüsselt)
- [🌡️ Kalibrierung der NTC-Sensoren](#️-kalibrierung-der-ntc-sensoren)

---

## 🧰 PCB-Montage & Lüfter-Verdrahtung

Das maßgefertigte VentoSync-PCB wird als Drop-in-Replacement direkt in das Originalgehäuse der **VentoMaxx V-WRG** Serie eingesetzt und nutzt die vorhandenen Montagepunkte sowie die Originalblende.

> [!CAUTION]
> **NETZSPANNUNG (230V):** Arbeiten im Lüftungsgerät erfordern den Umgang mit gefährlicher 230V-Netzspannung. Schalte vor dem Öffnen des Gehäuses oder dem Berühren von Kabeln unbedingt den Leitungsschutzschalter am Sicherungskasten aus und prüfe die Spannungsfreiheit. Elektrische Arbeiten dürfen ausschließlich von einer qualifizierten Elektrofachkraft durchgeführt werden.

### Gehäuse-Einbau & Kabelführung

- **Passform**: Die Platine wird passgenau in die Führungsschienen des Originalgehäuses geschoben.
- **Netzsicherung**: In den Halter FH1 gehört eine Feinsicherung 5×20 mm, **1,6 A träge** (250 V).
- **Antennen-Ausrichtung**: Richte die externe Antenne (die Firmware nutzt keine Antenne auf der Platine) frei in den Raum aus, um maximale Reichweite für WLAN und ESP-NOW zu erzielen.
- **Sensorkabel verlegen**: Das 14-polige FFC-Flachbandkabel zum Front-Bedienpanel führen und das optionale Sensorboard (SCD43 oder SGP41 + SHT45) an Header **H2** anbringen (optimal im Zuluftkanal positioniert). Bei PCB v2.0 werden seine Stifte direkt in die H2-Bohrungen gelötet — auf die Ausrichtung achten, siehe [Eigene Platine](de_pcb-and-sensor-boards.md#️-eigene-platine---pcb).

![PCB und Lüfter im Gehäuse montiert](../../EasyEDA-Pro/PCB%20mounting/PCB-FAN-ANT-in-Gehäuse.jpg)
*VentoSync PCB im VentoMaxx-Gehäuse montiert mit angeschlossenem Lüfter und verlegter Antenne.*

### Lüfter-Kabelanschluss (Original 3-Pin / 4-Pin)

Schließe das Lüfterkabel an die dedizierte **FAN**-Buchse auf dem PCB an. Das PCB unterstützt sowohl den originalen 3-Pin EBM-Papst Lüfter (4412 F/2 GLL VarioPro) als auch moderne 4-Pin PWM-Lüfter (z. B. AxiRev mit Tachosignal). Den eingebauten Lüfter stellst du unter **Lüftertyp** ein (HA *Konfiguration*, Web-Dashboard oder Einrichtungs-Assistent) — davon hängen PWM-Kennlinie und Luftmenge je Stufe ab ([Lüftertypen](de_hardware-and-wiring.md#lüftertypen-lüftertyp)). Der Lüfter läuft nur mit den 12 V des Traco-Netzteils, nicht wenn die Platine nur über USB versorgt wird.

![Lüfter Anschluss](../../EasyEDA-Pro/PCB%20mounting/PCB-Anschluss-FAN2.jpg)
*Lüfter-Anschlussbelegung mit Originalkabel.*

| Pin / Ader | Original Kabelfarbe | Aderfarbe AxiRev 126 | Funktion | Beschreibung |
| :--- | :--- | :--- | :--- | :--- |
| **GND** | Grün | Blau | Masse (0V) | Lüfter-Masse (GND) |
| **+12V** | Braun | Rot | 12V DC Versorgung | Konstante 12V-Versorgung vom Traco-Netzteil (geschaltet wird nur die PWM-Leitung) |
| **PWM** | Weiß | Violett | PWM Steuersignal | Geschwindigkeits- & Richtungssignal vom ESP32-C6 (GPIO19) |
| **TACH** | - | Weiß | Tacho-Impuls | *(Optional bei 4-Pin-Lüftern)* RPM-Drehzahlrückmeldung (GPIO20) |

### Adapter für den AxiRev 126 (3D-Druck)

Der runde **ebm-papst AxiRev 126** (Ø 126 mm) passt nicht auf die Schraublöcher des Original-Lüfters (119 mm). Ein
3D-gedruckter Adapter hält ihn an den vier Original-Schraublöchern auf der Schale des Keramikkerns. Er besteht aus einem
Grundteil (125 × 125 mm) und einem Klemmring (126 × 126 mm), der den Lüfter über acht federnde Druckpunkte hält.
Flachwände und zwei Nasen in den seitlichen Kerben verhindern, dass er sich beim Richtungswechsel verdreht. Der Lüfter passt
in beiden Lagen, die Kabelschlitze sind dafür gespiegelt vorhanden. Der Adapter sitzt zur Schwingungsentkopplung auf
Schaumgummi. Die Original-Lüfterschrauben sind zu kurz — vier **M4 × 75 mm Zylinderschrauben mit Innensechskant** und
Unterlegscheiben verwenden. Noch offen: ein professionelles 4-adriges Kabel mit Steckverbinder zur **FAN**-Buchse (der
Lüfter hat lose Einzellitzen), damit sich der Einschub mit dem Keramikkern zur Reinigung aus dem Wandgehäuse ziehen lässt.

![AxiRev 126, Klemmring und Grundteil auseinandergezogen](../../3D-Print/AxiRev126-Adapter/views/explosion.png)
*Klemmring, AxiRev 126 und Grundteil auf der Schale des Keramikkerns (Adapter Version 6, CAD-Darstellung).*

STLs und STEP-Datei: [`3D-Print/AxiRev126-Adapter/`](../../3D-Print/AxiRev126-Adapter/) — Maße, Lüfterdaten, Einbaulage
und Montage: [Adapter AxiRev 126](de_axirev126-adapter.md).

---

## ⚡ Erstmaliges Flashen & Inbetriebnahme

### Im Browser installieren (empfohlen)

Der **[VentoSync Web-Installer](https://thomasengeroff-dotcom.github.io/VentoSync/install/)** spielt die fertige Firmware per USB auf, ohne Kompilieren und ohne Zusatzprogramm.

> [!CAUTION]
> **Netzspannung abschalten.** Die Platine darf nicht am 230-V-Netz hängen, während sie mit dem Computer verbunden ist. Der Strom aus dem USB-Anschluss reicht zum Installieren.

**Du brauchst:** einen Computer mit Chrome oder Edge, ein USB-C-Kabel, das auch Daten überträgt, und dein WLAN-Passwort.

**Läuft auf dem Gerät schon VentoSync?** Dann nimm das [Update](#-ota-updates--home-assistant-integration) über Home Assistant oder das Web-Dashboard. Der Web-Installer ist für die Erstinstallation gedacht, dabei gehen alle Einstellungen des Geräts verloren.

1. Verbinde die Platine per USB-C mit dem Computer und öffne den [Web-Installer](https://thomasengeroff-dotcom.github.io/VentoSync/install/).
2. Wähle deine Platine und die angeschlossenen Sensoren und klicke auf *Verbinden und installieren*.

<p align="center">
  <img src="../screenshots/web-installer-page-de.png" alt="Web-Installer: Platine und Sensoren auswählen, dann installieren" width="55%" />
</p>

3. Wähle im Fenster des Browsers den Anschluss *USB JTAG/serial debug unit* und bestätige. Ab hier ist der Dialog englisch.
4. Klicke auf *Install VentoSync*, setze bei der Erstinstallation den Haken bei *Erase device*, dann *Next* und *Install*. Das Aufspielen dauert etwa zwei Minuten. Lass die Seite dabei sichtbar und das Kabel eingesteckt.

<p align="center">
  <img src="../screenshots/web-installer-dialog-1-install.png" alt="Installationsdialog: Install VentoSync" width="32%" />
  <img src="../screenshots/web-installer-dialog-2-erase.png" alt="Installationsdialog: Haken bei Erase device" width="32%" />
  <img src="../screenshots/web-installer-dialog-3-progress.png" alt="Installationsdialog: Fortschritt beim Aufspielen" width="32%" />
</p>

5. Klicke nach *Installation complete!* auf *Next*, wähle dein WLAN, gib das Passwort ein und klicke auf *Connect*. Erscheint stattdessen das Menü, wähle dort *Connect to Wi-Fi*.
6. *Visit Device* öffnet das Web-Dashboard. Dort führt dich der [Einrichtungs-Assistent](de_local-web-dashboard.md) durch Raum, Geräte-ID, Richtung und Automatik. *Add to Home Assistant* ist optional, Home Assistant findet das Gerät auch von selbst.

<p align="center">
  <img src="../screenshots/web-installer-dialog-4-wifi.png" alt="Installationsdialog: WLAN auswählen und Passwort eingeben" width="40%" />
  <img src="../screenshots/web-installer-dialog-5-connected.png" alt="Installationsdialog: Gerät verbunden, Visit Device öffnet das Dashboard" width="40%" />
</p>

*Die Bilder zeigen die Bedienoberfläche mit Beispieldaten.*

**Wenn etwas nicht klappt:**

| Problem | Lösung |
| :--- | :--- |
| Es wird kein Anschluss angezeigt | Anderes USB-C-Kabel probieren, viele Kabel laden nur. Bei PCB v1.0 hilft auch: Taste **BOOT** auf dem XIAO-Modul gedrückt halten, Kabel einstecken, loslassen. Bei PCB v2.0: **BOOT** gedrückt halten, **RESET** kurz drücken, **BOOT** loslassen. Bleibt der Anschluss unsichtbar, siehe [Rettungs-Flashen über CN5](#rettungs-flashen-über-cn5-pcb-v20). |
| „Dieser Browser kann nicht auf USB-Geräte zugreifen“ | Die Seite am Computer in Chrome oder Edge öffnen. |
| Fehlermeldung, dass der Anschluss nicht bereit ist | Andere Programme schließen, die den Anschluss benutzen (z. B. ESPHome-Logs oder ein serielles Terminal), und neu verbinden. |
| Das WLAN ließ sich im Dialog nicht eintragen | Das Gerät öffnet einen eigenen Hotspot „ventosync Hotspot“ (Passwort `ventosync`), siehe *Initiale Einrichtung (Captive Portal)* unten. |

### Rettungs-Flashen über CN5 (PCB v2.0)

Nur nötig, wenn die Platine über USB-C gar nicht mehr erreichbar ist, zum Beispiel bei defektem USB-Anschluss. Die Firmware kommt dann über den Radar-Anschluss **CN5** (JST SH, 4-polig: 5V · GND · TX · RX) auf den ESP32. Die Netzspannung bleibt dabei abgeschaltet.

**Du brauchst:** einen USB-UART-Adapter mit **3,3-V-Pegel**, ein Kabel von JST SH (4-polig) auf den Adapter und [esptool](https://docs.espressif.com/projects/esptool/) (`pip install esptool`).

1. **Radar abstecken**, sonst stört es die Übertragung.
2. Adapter anschließen. CN5 ist aus Sicht des Radars beschriftet, der Adapter nimmt dessen Platz ein: **TX an TX, RX an RX, GND an GND**. **5V nicht verbinden.**
3. Platine mit Strom versorgen: über USB-C (das geht auch, wenn nur die Datenleitungen defekt sind) oder mit 12 V vom Labornetzteil.
4. Taste **BOOT** gedrückt halten, **RESET** kurz drücken, **BOOT** loslassen.
5. Die passende Datei `ventosync-v2-….factory.bin` aus dem [neuesten Release](https://github.com/thomasengeroff-dotcom/VentoSync/releases/latest) laden und aufspielen (Anschluss anpassen, z. B. `/dev/ttyUSB0` unter Linux):

   ```bash
   esptool --chip esp32c6 --port COM5 write-flash 0x0 ventosync-v2-nosensor.factory.bin
   ```

6. **RESET** drücken, den Adapter abziehen und das Radar wieder anstecken.

### Mit eigenem Build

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

---

## 🔄 OTA-Updates & Home Assistant Integration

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
   ![OTA Update in Home Assistant](../screenshots/OTA-Update.png)

### 🔐 OTA-Sicherheit & API-Schlüssel

Seit 1.2.0 enthält die Firmware **keinen API-Schlüssel** mehr. Home Assistant erzeugt beim ersten Verbinden einen eigenen je Gerät, das Gerät speichert ihn; danach ist die Verbindung verschlüsselt und nur dieses Home Assistant kommt hinein. Nach einem Schlüssel wirst du nie gefragt.

- **Umstieg von ≤ 1.1.x:** Installiere 1.2.0 über die **Update-Entität in Home Assistant** (die alte Firmware lehnt Uploads ohne ihren Schlüssel ab). Danach erscheint das Gerät unter *Einstellungen → Geräte & Dienste* mit der Bitte, **einmal zu bestätigen, dass die Verschlüsselung entfernt wurde**; den neuen Schlüssel legt Home Assistant dann selbst fest. Entitäten, Verlauf und Automationen bleiben unverändert. Bis zur Bestätigung ist das Gerät in Home Assistant *nicht verfügbar*, die Lüftung selbst läuft weiter.
- **Ohne Home Assistant:** Das Web-Dashboard zeigt neue Versionen unter *Gerät & System* und installiert sie (*Update installieren*).
- **Home Assistant verloren, kein Backup?** *Gerätekonfiguration → Home-Assistant-Schlüssel zurücksetzen* im Web-Dashboard löscht den gespeicherten Schlüssel; das nächste Home Assistant, das sich verbindet, legt einen neuen fest.
- **⚠️ Das LAN ist die Vertrauensgrenze:** Bis Home Assistant sich das erste Mal verbindet, kann jedes Home Assistant im Netz das Gerät übernehmen. Direkte Uploads (`esphome run`, `upload_all.sh`) nimmt das Gerät ohne Schlüssel an, weil ESPHome die Verschlüsselung nicht mit einem Schlüssel erzwingen kann, den es beim Bauen nicht kennt. Der Endpunkt `http://<geräte-ip>/update` bleibt geschlossen (das Captive Portal behält seine Upload-Seite, solange der Fallback-Hotspot aktiv ist).
- **Eigener Build mit festem Schlüssel:** `key: !secret api_encryption_key` unter `api: encryption:` in `packages/base/esp32c6_common.yaml` eintragen und `encryption:` unter `ota: - platform: esphome`; Uploads gehen dann nur noch mit diesem Schlüssel. Auf so einem Gerät keine GitHub-Releases installieren, sie entfernen den Schlüssel.
- **Komprimierte Uploads** (seit 0.10.50, ESPHome 2026.10): Direkte Uploads werden automatisch komprimiert, wenn beide Seiten es unterstützen.

### 🌐 Zugriff auf das Web-Dashboard (standardmäßig ohne Login)

Das Web-Dashboard (`http://<geräte-ip>/`) hat **keinen Login**: Jeder im selben Netzwerk kann die Werte lesen und Modus, Lüfterstufe und raumweite Einstellungen ändern. Das LAN ist die Vertrauensgrenze, wie bei der API (siehe oben). Raumweite Werte von anderen Geräten werden nur innerhalb der HA-Slider-Bereiche übernommen (seit 1.1.6 für alle raumweiten Zahlen).

- **Login aktivieren** im eigenen Build: den `auth:`-Block unter `web_server:` in `packages/base/esp32c6_common.yaml` einkommentieren und `webuser` / `webpw` in `secrets.yaml` eintragen. Er schützt das Dashboard und alle seine Endpunkte (`/`, `/ui`, `/state`, `/stream`, `/history`, `/log`, `/meta`, `/set`). Die Release-Binaries lassen ihn aus, weil sie ohne Secrets gebaut werden.
- **Schutz gegen Überflutung** (seit 0.10.42): Das Dashboard hält höchstens 16 offene Änderungen vor; weitere `/set`-Anfragen bekommen HTTP 503, bis die Warteschlange abgearbeitet ist (alle 100 ms), und Werte über 64 Byte werden abgelehnt.
- **Keine Änderungen von fremden Seiten** (seit 0.10.48): `/set` nimmt nur `POST` mit dem Header `X-VentoSync` von der Seite des Geräts selbst an; Anfragen mit fremdem `Origin` bekommen HTTP 403. Eine andere Webseite im selben Netz kann die Lüftung also nicht mehr über einen versteckten Link oder ein Formular umschalten.

### 📡 ESP-NOW-Sicherheit (authentifiziert, nicht verschlüsselt)

Seit 0.10.43 (Protokoll v13) ist jeder ESP-NOW-Frame zwischen den Geräten eines Raums mit einem Raum-Schlüssel **authentifiziert** (HMAC-SHA256, Replay-Schutz): Geräte ohne Schlüssel können weder den Modus umschalten noch Stufen und Einstellungen ändern. Die Frames sind **nicht verschlüsselt** — jeder in Funkreichweite kann die Werte weiterhin lesen.

- **Eigener Raumschlüssel** (seit 1.2.0): im Einrichtungs-Assistenten oder im Web-Dashboard unter *Gerätekonfiguration → Raumschlüssel* eintragen (12–32 Zeichen, *Erzeugen* schlägt einen vor). Er muss auf allen Geräten eines Raums gleich sein; Geräte mit anderem Schlüssel ignorieren sich gegenseitig. Er bleibt auf dem Gerät gespeichert, übersteht Updates und wird nicht wieder angezeigt, also notieren.
- **Ohne eigenen Schlüssel** gilt der in die Firmware kompilierte Standard (`espnow_key` in der `secrets.yaml`, 16–128 Zeichen; Releases: Repository-Secret `ESPNOW_KEY`). In den öffentlichen Release-Binaries ist er für alle gleich und auslesbar, ein VentoSync des Nachbarn mit gleicher Stockwerk- und Raum-ID würde sich also deinem Raum anschließen. Bestehende Räume funktionieren ohne Änderung weiter.

Details: [ESP-NOW-Kommunikation → Sicherheit](de_esp-now-communication.md).

---

## 🌡️ Kalibrierung der NTC-Sensoren

Die Konfiguration ist optimiert für den NTC-Thermistor **[ENTC-EI-10K9777-02](https://www.reichelt.de/de/de/shop/produkt/thermistor_ntc_-40_bis_125_c-350474)** (10 kΩ, B25/85 = 3976 K). Falls du andere Sensoren verwendest, müssen die Werte für `b_constant` und `reference_resistance` im YAML-Code entsprechend angepasst werden.
