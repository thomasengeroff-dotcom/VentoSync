# 💻 Building the Firmware & Development

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_build-from-source.md)

For everyone who wants to compile, adapt or co-develop the firmware. You do not need this just to use VentoSync, the [web installer](https://thomasengeroff-dotcom.github.io/VentoSync/install/) covers that (see [Installation & Setup](en_installation-and-setup.md)).

## 📑 Contents

- [💻 Development Environment (Linux `venv` & ESPHome CLI)](#-development-environment-linux-venv--esphome-cli)
  - [🔄 Updating the Environment](#-updating-the-environment)
- [⚙️ Configuration & Compilation](#️-configuration--compilation)
- [📁 Project Structure](#-project-structure)
- [🏗️ Code Architecture & Maintainability](#️-code-architecture--maintainability)
  - [Multi-Stage Modular Architecture](#multi-stage-modular-architecture)
- [🔧 Technical Details & Optimizations](#-technical-details--optimizations)
- [🚀 Automated Release & Versioning](#-automated-release--versioning)

---

## 💻 Development Environment (Linux `venv` & ESPHome CLI)

For a stable development environment, it is strongly recommended to install ESPHome within a **Python virtual environment** (`venv`). This avoids conflicts with system-wide packages and is the only officially supported manual installation method on Linux.

```bash
# 1. Create a virtual environment (ESPHome 2026.12 requires Python 3.12–3.15)
python3 -m venv venv

# 2. Activate the environment
source venv/bin/activate

# 3. Install ESPHome (same version as the CI / release builds)
pip install esphome==2026.12.2
```

*(Note: Always remember to run `source venv/bin/activate` before using the `esphome` command in a new terminal session.)*

### 🔄 Updating the Environment

To keep your development environment up to date, use the following commands:

**Update ESPHome (inside venv):**

```bash
# Ensure venv is active
source venv/bin/activate
# Update to the version pinned by CI (ESPHOME_VERSION in .github/workflows/build.yaml)
pip install esphome==2026.12.2
```

`upload_all.sh` aborts if the installed ESPHome differs from that version (override: `ALLOW_ESPHOME_MISMATCH=1`).

**Full System & Python Update (Linux):**

```bash
# Update package list and upgrade all system packages
sudo apt update && sudo apt upgrade -y
```

**Update pip & setuptools (inside venv):**

```bash
pip install --upgrade pip setuptools
```

---

## ⚙️ Configuration & Compilation

VentoSync now uses a modular hardware architecture. Depending on your hardware setup, select the appropriate configuration file:

- **`ventosync.yaml`**: Full version (SCD43 board, LD2450)
- **`ventosync_scd43_only.yaml`**: SCD43 CO2 sensor board at H2 only (real CO2 + room temperature/humidity, no LD2450)
- **`ventosync_radar_only.yaml`**: Devices with mmWave presence detection but no climate sensors
- **`ventosync_nosensor.yaml`**: Basic ventilation control without environmental sensors
- **`ventosync_sgp41.yaml`**: SGP41 + SHT45 sensor board at H2 instead of the SCD43 board (VOC/NOx index, temperature, humidity; the VOC index drives Smart-Automatik as a CO2 equivalent, no LD2450)
- **`ventosync_NTConly.yaml`**: Core ventilation control with NTC supply/room temperature sensors only
- **`ventosync_v2_nosensor.yaml`**: **PCB v2.0** (ESP32-C6-MINI-1U on board) – basic ventilation control without environmental sensors
- **`ventosync_v2_scd43_only.yaml`**: **PCB v2.0** – SCD43-only variant (as `ventosync_scd43_only.yaml`)
- **`ventosync_v2_sgp41.yaml`**: **PCB v2.0** – SGP41 + SHT45 variant (as `ventosync_sgp41.yaml`)
- **`ventosync_nosensor_btproxy.yaml`**: *Experimental* – as `ventosync_nosensor.yaml` plus Home Assistant Bluetooth proxy; own partition table, **first flash over USB only** ([guide](en_bluetooth-proxy.md))

> All variants without `_v2` are for **PCB v1.0** (Seeed XIAO ESP32-C6). Flash the variant that matches your board — the board packages differ in the button wiring (MCP23017 vs. native GPIO) and the antenna setup.

Use the provided `upload_all.sh` script to automatically compile and upload the correct variant to all your devices locally (it contains the maintainer's device IPs and variants — adapt them to your devices first):

```bash
# Upload to all devices defined in the script
./upload_all.sh
```

Or manually for a single device using the ESPHome CLI:

```bash
# 1. Validate configuration (checks for YAML errors)
esphome config ventosync_nosensor.yaml

# 2. Compile & Upload via OTA (automatically uploads to the specified IP)
esphome run ventosync_nosensor.yaml --device <IP-Address> --no-logs

# 3. Only compile (generates the binary without uploading)
esphome compile ventosync_nosensor.yaml

# 4. Only upload (useful if you already compiled the binary)
esphome upload ventosync_nosensor.yaml --device <IP-Address> --no-logs
```

---

## 📁 Project Structure

```text
VentoSync/
├── 3D-Print/                  # 3D-printable parts (AxiRev 126 fan adapter: STL, STEP, views)
├── .github/                   # CI/CD workflows (build, lint, CodeQL, secret scan, version guard) + scripts/
├── components/                # Custom ESPHome C++ external components & helper libraries
│   ├── helpers/               # Modular C++ headers (PID logic, ESP-NOW sync, NTC filters)
│   ├── ventilation_group/     # Core group state machine & multi-device coordination
│   ├── ventilation_logic/     # Pure, unit-tested logic: fan curve/PWM, HVAC coordinator, room fusion
│   └── wrg_dashboard/         # Built-in Web UI dashboard (Tailwind CSS & Chart.js)
├── documentation/             # Technical deep-dive guides, datasheets & HA setup tutorials
│   ├── en/                    # English documentation
│   ├── de/                    # German documentation
│   ├── datasheets/            # Component PDF datasheets
│   └── screenshots/           # UI & dashboard screenshots
├── EasyEDA-Pro/               # PCB documentation (layout PDF, BOM, component datasheets, photos; no Gerber files)
├── ESPHome-VentoMaxx-Analyser/# Hardware analysis & PWM oscilloscope verification tools
├── ha_integration_example/    # Home Assistant dashboard templates & master-node configs
├── images/                    # Images used by the READMEs
├── include -> components/helpers  # Symlink for IDE / PlatformIO include paths
├── json/                      # Deployment manifests & GitHub release templates
├── packages/                  # Modular YAML configuration packages
│   ├── actuators/             # PID controllers, automations, safety & vacation logic
│   ├── base/                  # ESP32-C6 core, device base config & Wi-Fi/OTA
│   ├── board/                 # PCB v1.0 / v2.0 board packages (pin mapping, boot hooks)
│   ├── communication/         # ESP-NOW unicast & broadcast protocols
│   ├── globals/               # Separated global variables (automation, network, UI, fan)
│   ├── integration/           # Home Assistant entity exposures & data exchange
│   ├── io/                    # Fan PWM, buttons, PCA9685/MCP23017 hardware pinouts
│   ├── sensors/               # Drivers & Mocks for SCD43, SGP41/SHT45, Radar, BMP390, NTCs
│   └── ui/                    # On-device front panel controls & diagnostic entities
├── tests/                     # Unit tests, device simulation, dashboard & script tests
├── ventosync.yaml             # Main configuration entry point (Full sensor variant)
├── ventosync_scd43_only.yaml  # Hardware variant: SCD43 CO2 sensor board only (no Radar)
├── ventosync_radar_only.yaml  # Hardware variant: Radar presence only (no climate sensors)
├── ventosync_nosensor.yaml    # Hardware variant: Core HRV fan control without sensors
├── ventosync_NTConly.yaml     # Hardware variant: Core HRV with NTC temperature sensors only
├── ventosync_sgp41.yaml       # Hardware variant: SGP41 + SHT45 VOC sensor board
├── ventosync_v2_nosensor.yaml # PCB v2.0 variant: core HRV fan control without sensors
├── ventosync_v2_scd43_only.yaml # PCB v2.0 variant: SCD43 CO2 sensor board only
├── ventosync_v2_sgp41.yaml    # PCB v2.0 variant: SGP41 + SHT45 VOC sensor board
├── ventosync_nosensor_btproxy.yaml # Experimental: nosensor + Bluetooth proxy (own partition table)
├── upload_all.sh              # Multi-device batch compilation & OTA flash script
├── website/                   # Start page for new users (GitHub Pages)
├── web_installer/             # Browser installer for GitHub Pages (ESP Web Tools)
├── version_bump.py            # Local build version bump (not used by CI)
└── version.json               # Current semantic release version & metadata
```

---

## 🏗️ Code Architecture & Maintainability

### Multi-Stage Modular Architecture

To guarantee 24/7 reliability, long-term maintainability, and clean code quality, VentoSync employs a strictly decoupled, layered software architecture:

- **Strict YAML Modularization (`packages/`)**: The firmware is split into 9 specialized domain packages (`base`, `board`, `communication`, `globals`, `io`, `sensors`, `actuators`, `integration`, `ui`). Sensor mocks (`mock_*.yaml`) provide graceful compilation fallbacks and zero log noise for optional hardware variants.
- **Native C++ Helper Core (`components/helpers/`)**: All complex lambdas are moved from YAML into modular, type-safe C++ headers (PID regulation, ESP-NOW state synchronization, button/LED handlers). Hardware-independent logic lives in `components/ventilation_logic/` and the state machine, which are covered by native C++ unit tests (ASan/UBSan) in CI; the ESPHome-bound helpers run in a device simulation (`tests/device_sim/`: several complete devices over a simulated ESP-NOW radio), and the web dashboard is tested in a browser. CI fails below 90 % coverage.
- **Technical & Runtime Excellence**: Thread-safe HTTP event handling with `std::lock_guard`, move semantics, NaN-safe PID control, flash wear-leveling (8h NVS buffering), and unified NTC filtering (`filter_ntc_combined`).
- **Deterministic Boot Sequence**: Staged initialization sequence (`on_boot` priority -10) with cached peer restoration, delayed mesh discovery broadcasts, and LED hardware self-test.

> 👉 *For complete package breakdowns, C++ helper architectures, code refactoring examples, stability measures, and the system boot diagram, see [📄 Code Architecture & Maintainability Guide](en_code-architecture-and-maintainability.md).*

---

## 🔧 Technical Details & Optimizations

Detailed technical information about sensor optimizations, ESPHome YAML syntax, I²C configuration, and other technical aspects can be found in the separate documentation:

📄 **[Technical-Details-Optimizations_en.md](../../EasyEDA-Pro/documentation/Technical-Details-Optimizations_en.md)** / **[Smart-Automatik Logic](en_smart-automatic-logic.md)**

This documentation contains:

- ESPHome YAML Syntax Best Practices
- I²C Bus Configuration
- ESP-NOW Communication
- Fan Control (PWM)

> The document dates from the development phase and also covers components that are no longer used (APDS9960, BME680, OLED display); its pins and packet types are outdated. For the current state see the [Hardware, BOM & Wiring Guide](en_hardware-and-wiring.md) and the [ESP-NOW Communication Guide](en_esp-now-communication.md).

---

## 🚀 Automated Release & Versioning

Every merge into `master` publishes a firmware release; the version is managed per pull request:

- **One version per PR**: `version.json` is the single source of truth. Each firmware PR bumps it once and adds the matching top entry to `CHANGELOG.md`; pure documentation/tooling PRs carry the label `no-release` instead.
- **Version Guard**: A required PR check (`.github/scripts/check_version.py`) verifies that the version is higher than on `master`, matches the top CHANGELOG entry and that its tag does not exist yet.
- **CI builds**: The firmware variants are listed once in `.github/variants.json`. Pull requests run the unit tests, the device simulation, the dashboard and script tests, a consistency check (variant list, YAML ↔ C++ factory defaults), the YAML validation of all variants and the firmware builds of `ventosync-full` and `ventosync-v2-sgp41`; after the merge all 11 variants (incl. the generated MQTT variant) are built.
- **Release**: The merge creates the GitHub release `v<version>` with `.ota.bin` / `.factory.bin` and an OTA manifest per variant; the release notes are the top CHANGELOG section. An existing tag is never overwritten.
- **OTA & transparency**: Devices find updates via their variant manifest (`update.firmware_update`); the version is shown in Home Assistant (`sensor.projektversion`) and on the local web dashboard.
- **Local builds**: `version_bump.py` only bumps the version for local builds (`esphome compile`, `upload_all.sh`) — such bumps are never committed.
