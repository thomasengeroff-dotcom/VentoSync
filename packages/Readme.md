# 📦 VentoSync Packages

This directory contains the modularized ESPHome configuration files (packages). By splitting the configuration into smaller, functional blocks, maintainability, hardware flexibility, and build clarity are significantly improved.

## 📂 File Overview

### 🏗️ Base (`base/`)
| File | Description |
| :--- | :--- |
| **`ventosync_core.yaml`** | Board-independent core: links globals, platform, ESP-NOW, sensors, UI, logic and HA integration. Never included directly by a variant. |
| **`ventosync_base.yaml`** | Board base **PCB v1.0** = `ventosync_core.yaml` + `board/pcb_v1.yaml`. Used by all variants without `_v2`. |
| **`ventosync_base_v2.yaml`** | Board base **PCB v2.0** = `ventosync_core.yaml` + `board/pcb_v2.yaml`. Used by `ventosync_v2_*.yaml`. |
| **`esp32c6_common.yaml`** | Shared base configuration for the ESP32-C6 platform, common substitutions, versioning, and framework settings. |
| **`device_config.yaml`** | Dynamic device-specific configuration (IDs, Room IDs, Phases) persisted in NVS. |
| **`wifi_ota.yaml`** | WiFi and Safe-Mode OTA configuration without hardcoded secrets (CI/GitHub Actions compatible). Currently not included by any variant or workflow. |

### 🧩 Board (`board/`)
| File | Description |
| :--- | :--- |
| **`pcb_v1.yaml`** | PCB v1.0 (Seeed XIAO ESP32-C6): shared I/O + MCP23017, buttons re-mapped to MCP23017 GPA0–GPA2 via `!extend`, XIAO RF switch init (`init_external_antenna()`, boot priority 900). |
| **`pcb_v2.yaml`** | PCB v2.0 (ESP32-C6-MINI-1U-H4): shared I/O, buttons on native GPIO2/GPIO3/GPIO6, U.FL antenna directly on the module (no RF switch). Full GPIO map in the file header. |
| **`partitions_4mb_btproxy.csv`** | 4 MB partition table for the Bluetooth proxy (2 × 1.94 MB app, 64 KB NVS) — used by `integration/bluetooth_proxy.yaml`. Switching to it requires a USB flash. |

### 🧠 Actuators & Logic (`actuators/`)
| File | Description |
| :--- | :--- |
| **`logic_automation.yaml`** | The automation brain. Cyclic 10s decision loops, Auto Mode PID evaluation, and summer cooling bypass. |
| **`logic_pid.yaml`** | Configuration for internal PID climate controllers (CO2 & humidity). |
| **`logic_safety.yaml`** | Safety-critical automation and emergency shutdown logic (board temperature: warning from 50 °C, fan stop for at least 60 min from 60 °C). |
| **`logic_maintenance.yaml`** | Predictive filter operating hours tracker and maintenance reset triggers. |

### 🌐 Global State & NVS (`globals/`)
| File | Description |
| :--- | :--- |
| **`globals_ventilation.yaml`** | Core ventilation state (fan intensity, operating mode index, vacation snapshot and preset, fan type). |
| **`globals_automation.yaml`** | Runtime setpoints, PID demand variables, and climate guard thresholds. |
| **`globals_network.yaml`** | Persisted ESP-NOW peer list, peer check setting, and watchdog restart counter. |
| **`globals_ui.yaml`** | Maximum LED brightness, UI activity state, Level button hold direction, and child lock. |

### 🔌 Hardware I/O (`io/`)
| File | Description |
| :--- | :--- |
| **`hardware_io.yaml`** | Hardware I/O shared by PCB v1.0 and v2.0: I2C bus, PCA9685 LED driver + OE, LD2450 UART. |
| **`hardware_io_mcp23017.yaml`** | PCB v1.0 only: MCP23017 button expander and its reset line (GPIO2). |
| **`hardware_fan.yaml`** | Central fan actuator configuration, PWM frequency/parameters, and tachometer RPM inputs. |
| **`logic_buttons.yaml`** | Physical button input debouncing, click handlers, and long-press overrides (e.g. Child Protection Mode). Pins default to PCB v2.0 native GPIOs; `board/pcb_v1.yaml` re-maps them to the MCP23017. |

### 🌐 Communication (`communication/`)
| File | Description |
| :--- | :--- |
| **`esp_now.yaml`** | Low-latency ESP-NOW v18 mesh protocol setup and wireless peer synchronization. |

### 🔗 Integration (`integration/`)
| File | Description |
| :--- | :--- |
| **`homeassistant.yaml`** | External data points imported from Home Assistant (outdoor humidity, summer mode, vacation switch) and the API actions `set_ac_active` (Smart Climate Control AC state) and `set_window_open` (Window Guard). |
| **`ha_fan_entity.yaml`** | Native Home Assistant `fan` platform integration exposing preset modes and speed (10 levels) for `ventosync-card`. |
| **`mqtt.yaml`** | Optional MQTT integration for external consumers (discovery disabled); CI generates the variant `ventosync_nosensor_mqtt.yaml` from it. |
| **`bluetooth_proxy.yaml`** | *Experimental* Home Assistant Bluetooth proxy, off by default (switch "Bluetooth Proxy" in HA and the web dashboard). Brings its own partition table and size optimisations; only used by `ventosync_nosensor_btproxy.yaml`. See [Bluetooth Proxy](../documentation/en/en_bluetooth-proxy.md). |

### 🎛️ User Interface (`ui/`)
| File | Description |
| :--- | :--- |
| **`ui_controls.yaml`** | Entities exposed to Home Assistant for manual control (Sliders, Dropdowns, Setpoints, and Timers). |
| **`ui_lights.yaml`** | LED indicator channels, brightness curves, fill-bar mappings, and diagnostic flash sequences. |
| **`ui_diagnostics.yaml`** | ESP-NOW diagnostics (peer list, peer check switch). System diagnostics (heap, uptime, Wi-Fi) are in `base/esp32c6_common.yaml`. |

### 🌡️ Sensors (`sensors/`)
| File | Description |
| :--- | :--- |
| **`sensors_climate.yaml`** | Effective CO2 (`effective_co2`: SCD43 → SGP41 VOC CO2 equivalent `voc_co2eq` → 5 min hold), CO2 rating and WRG reference text. |
| **`sensor_hrv_efficiency.yaml`** | Real-time heat recovery efficiency per cycle, sensible heat only (DIN EN 13141-8). |
| **`sensor_SCD41.yaml`** | High-precision Sensirion SCD43 (ESPHome `scd4x`, IDs historically `scd41_*`) photoacoustic CO2, temperature, and relative humidity sensor — used by `ventosync.yaml` and the SCD43-only variants `ventosync_scd43_only.yaml` / `ventosync_v2_scd43_only.yaml`. |
| **`sensor_BMP390.yaml`** | Bosch BMP390 (PCB v1) / BMP388 (PCB v2, pin- and driver-compatible, same address) barometric pressure and board temperature sensor. |
| **`sensor_SGP41_SHT45.yaml`** | Plug-in sensor board (H2, PCB v1 and v2): Sensirion SGP41 VOC/NOx index + SHT45 temperature/humidity. Extends `mock_scd41` (room temperature/humidity) and `voc_co2eq` (VOC CO2 equivalent, `sensors_climate.yaml`) — used by `ventosync_sgp41.yaml` / `ventosync_v2_sgp41.yaml`. |
| **`sensor_LD2450.yaml`** | HLK-LD2450 24 GHz mmWave radar sensor for invisible human presence detection. |
| **`sensor_NTC.yaml`** | Analog NTC temperature thermistors for supply air and room air measurement. |
| **`mock_*.yaml`** | Mock sensor definitions (`mock_scd41`, `mock_radar`) allowing modular firmware builds without physical sensors. |

---

## 🛠️ Modifying Packages

- **Naming Convention**: Use consistent IDs (`id: ...`) across packages to ensure logical cross-linking.
- **Hardware Modularity**: Only include the hardware sensor packages that match the physical board assembly (e.g. `sensor_SCD41.yaml` vs `mock_scd41.yaml`) to prevent compilation overhead and boot errors.
- **Platform Base**: Platform settings and global substitutions are maintained in `esp32c6_common.yaml`.
