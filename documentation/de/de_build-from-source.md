# 💻 Firmware selbst bauen & Entwicklung

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_build-from-source.md)

Für alle, die die Firmware selbst kompilieren, anpassen oder mitentwickeln möchten. Zum reinen Benutzen ist das nicht nötig, dafür gibt es den [Web-Installer](https://thomasengeroff-dotcom.github.io/VentoSync/install/) (siehe [Installation & Einrichtung](de_installation-and-setup.md)).

## 📑 Inhalt

- [💻 Entwicklungsumgebung (Linux `venv` & ESPHome-CLI)](#-entwicklungsumgebung-linux-venv--esphome-cli)
  - [🔄 Umgebung aktualisieren](#-umgebung-aktualisieren)
- [⚙️ Konfiguration & Kompilierung](#️-konfiguration--kompilierung)
- [📁 Projektstruktur](#-projektstruktur)
- [🏗️ Code-Architektur & Wartbarkeit](#️-code-architektur--wartbarkeit)
  - [Mehrstufige modulare Architektur](#mehrstufige-modulare-architektur)
- [🔧 Technische Details & Optimierungen](#-technische-details--optimierungen)
- [🚀 Automatisierte Release & Versionierung](#-automatisierte-release--versionierung)

---

## 💻 Entwicklungsumgebung (Linux `venv` & ESPHome-CLI)

Für eine stabile Entwicklungsumgebung wird dringend empfohlen, ESPHome in einer **virtuellen Python-Umgebung** (`venv`) zu installieren. Dies vermeidet Konflikte mit systemweiten Paketen und ist die einzige offiziell unterstützte manuelle Installationsmethode unter Linux.

```bash
# 1. Virtuelle Umgebung erstellen (ESPHome 2026.12 benötigt Python 3.12–3.15)
python3 -m venv venv

# 2. Umgebung aktivieren
source venv/bin/activate

# 3. ESPHome installieren (dieselbe Version wie die CI-/Release-Builds)
pip install esphome==2026.12.2
```

*(Hinweis: Denke immer daran, `source venv/bin/activate` auszuführen, bevor du den Befehl `esphome` in einer neuen Terminal-Sitzung verwendest.)*

### 🔄 Umgebung aktualisieren

Um deine Entwicklungsumgebung auf dem neuesten Stand zu halten, verwende die folgenden Befehle:

**ESPHome aktualisieren (innerhalb der venv):**

```bash
# Sicherstellen, dass venv aktiv ist
source venv/bin/activate
# Auf die von der CI gepinnte Version aktualisieren (ESPHOME_VERSION in .github/workflows/build.yaml)
pip install esphome==2026.12.2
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

---

## ⚙️ Konfiguration & Kompilierung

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
- **`ventosync_nosensor_btproxy.yaml`**: *Experimentell* – wie `ventosync_nosensor.yaml` plus Bluetooth-Proxy für Home Assistant; eigene Partitionstabelle, **Erstinstallation nur per USB** ([Leitfaden](de_bluetooth-proxy.md))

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

---

## 📁 Projektstruktur

```text
VentoSync/
├── 3D-Print/                  # 3D-Druckteile (Adapter für den AxiRev 126: STL, STEP, Ansichten)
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
├── website/                   # Startseite für neue Nutzer (GitHub Pages)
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

> 👉 *Ausführliche Paket-Strukturen, C++ Architekturdetails, Vorher-Nachher-Codebeispiele, Stabilitätsmaßnahmen und das Boot-Ablaufdiagramm siehe [📄 Code-Architektur & Wartbarkeit Guide](de_code-architecture-and-maintainability.md).*

---

## 🔧 Technische Details & Optimierungen

Detaillierte technische Informationen zu Sensor-Optimierungen, ESPHome YAML Syntax, I²C-Konfiguration und weiteren technischen Aspekten findest du in der separaten Dokumentation:

📄 **[Technical-Details.md](../../EasyEDA-Pro/documentation/Technical-Details.md)** / **[Smart-Automatik Modus (Auto-Logik)](de_smart-automatic-logic.md)**

Diese Dokumentation enthält:

- ESPHome YAML Syntax Best Practices
- I²C Bus Konfiguration
- ESP-NOW Kommunikation
- Lüftersteuerung (PWM)

> Das Dokument stammt aus der Entwicklungsphase und behandelt auch nicht mehr verwendete Komponenten (APDS9960, BME680, OLED-Display); Pins und Pakettypen darin sind veraltet. Den aktuellen Stand beschreiben der [Hardware, BOM & Verdrahtung Guide](de_hardware-and-wiring.md) und der [ESP-NOW Kommunikation Guide](de_esp-now-communication.md).

---

## 🚀 Automatisierte Release & Versionierung

Jeder Merge in `master` veröffentlicht ein Firmware-Release; die Version wird pro Pull Request gepflegt:

- **Eine Version pro PR**: `version.json` ist die einzige Quelle der Wahrheit. Jeder Firmware-PR erhöht sie einmal und ergänzt den passenden obersten Eintrag in `CHANGELOG.md`; reine Doku-/Tooling-PRs tragen stattdessen das Label `no-release`.
- **Version Guard**: Ein verpflichtender PR-Check (`.github/scripts/check_version.py`) prüft, dass die Version höher als auf `master` ist, zum obersten CHANGELOG-Eintrag passt und ihr Tag noch nicht existiert.
- **CI-Builds**: Die Firmware-Varianten stehen an einer Stelle in `.github/variants.json`. Pull Requests führen die Unit-Tests, die Gerätesimulation, die Dashboard- und Skript-Tests, eine Konsistenzprüfung (Variantenliste, Werkseinstellungen YAML ↔ C++), die YAML-Validierung aller Varianten und die Firmware-Builds von `ventosync-full` und `ventosync-v2-sgp41` aus; nach dem Merge werden alle 11 Varianten (inkl. der generierten MQTT-Variante) gebaut.
- **Release**: Der Merge erzeugt das GitHub-Release `v<version>` mit `.ota.bin` / `.factory.bin` und einem OTA-Manifest pro Variante; die Release-Notes sind der oberste CHANGELOG-Abschnitt. Ein bestehender Tag wird nie überschrieben.
- **OTA & Transparenz**: Die Geräte finden Updates über ihr Varianten-Manifest (`update.firmware_update`); die Version wird in Home Assistant (`sensor.projektversion`) und im lokalen Web-Dashboard angezeigt.
- **Lokale Builds**: `version_bump.py` erhöht die Version nur bei lokalen Builds (`esphome compile`, `upload_all.sh`) — solche Erhöhungen werden nie committet.
