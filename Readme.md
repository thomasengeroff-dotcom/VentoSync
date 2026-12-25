# 🌬️ VentoSync — ESPHome Smart HRV Control for VentoMaxx V-WRG

[![Sprache: DE](https://img.shields.io/badge/Sprache-DE-red.svg)](Readme_de.md)

## ⚖️ Disclaimer

> ⚠️ **VentoSync is an independent community project and NOT affiliated with Ventomaxx GmbH.**

## 🚀 Summary & Overview

This open-source project offers a professional, decentralized heat recovery ventilation (HRV) control system based on ESPHome. It replaces the control system of the VentoMaxx V-WRG series using a custom developed printed circuit board (PCB) based on an ESP32-C6 microcontroller, controlling the reversible 12V fan for heat recovery.
It optionally monitors air quality with one of two plug-in Sensirion sensor boards: the **SCD43 board** measures real CO2, humidity and temperature – ideal for living rooms, bedrooms and offices, where people are the main source – while the **SGP41 + SHT45 board** measures VOC and NOx (nitrogen oxides), humidity and temperature – made for kitchens and rooms with a fireplace or other combustion appliances, where cooking fumes and combustion gases spoil the air while CO2 stays low; a NOx event (e.g. a gas hob) can trigger a room-wide boost. VentoSync calculates the effective heat recovery, explains in Home Assistant what the ventilation is doing and why, and uses the **original VentoMaxx control panel** for seamless integration and intuitive operation.
Furthermore, a mmWave radar sensor for presence detection can be optionally integrated and mounted invisibly behind the front cover of the ventilation unit.
Communication between individual ventilation units takes place via the stable ESP-NOW protocol, so no Wi-Fi or power line communication is required.

> 🎉 **VentoSync 1.0 — ready for the whole house.** With version 1.0.0 (November 2026) the hardware is finished: the
> **PCB v2.0** runs in the VentoMaxx V-WRG together with the other units of its room, and the **SCD43 sensor board**
> measures CO2, temperature and humidity as planned. From here on, every ventilation unit in the house gets a VentoSync
> board — open hardware and open firmware instead of the proprietary control. What 1.0 includes:
> [Release notes](CHANGELOG.md).

<p align="center">
  <img src="EasyEDA-Pro/PCB%20mounting/Ventomaxx-WRG-mit-VentoSync-PCB.jpg" width="48%" alt="VentoSync PCB in VentoMaxx V-WRG housing" />
  <img src="EasyEDA-Pro/PCB%20mounting/Ventomaxx-WRG-mit-VentoSync-PCB_Radarsensor.jpg" width="48%" alt="VentoSync PCB with mmWave radar sensor in VentoMaxx V-WRG housing" />
</p>
<p align="center">
  <em><strong>Drop-in Hardware Replacement:</strong> Custom VentoSync ESP32-C6 PCB installed in the original VentoMaxx V-WRG ventilation unit housing — standard setup with external antenna (left) and upgraded with optional mmWave radar sensor for invisible room presence detection (right).</em>
</p>

> 💡 **Compatibility:** The control system works in principle for any decentralized residential ventilation which works with a reversible 12V fan (3-PIN or 4-PIN PWM). However, it was **specifically developed as a replacement for the VentoMaxx V-WRG series**. The hardware (PCB layout/size and control panel) is therefore explicitly optimized for the VentoMaxx V-WRG series and needs to be adapted for other manufacturers. The PCB is designed to fit exactly into the housing of the VentoMaxx V-WRG series and uses the existing mounting points.
Attention: This solution is not compatible with the VentoMaxx ZR-WRG series, as it uses a central control unit! Adaption to the ZR-WRG series is possible, but currently not implemented.

[![Build Status](https://github.com/thomasengeroff-dotcom/VentoSync/actions/workflows/build.yaml/badge.svg)](https://github.com/thomasengeroff-dotcom/VentoSync/actions/workflows/build.yaml)
[![GitHub Release](https://img.shields.io/github/v/release/thomasengeroff-dotcom/VentoSync?color=blue&logo=github)](https://github.com/thomasengeroff-dotcom/VentoSync/releases)
[![ESPHome](https://img.shields.io/badge/ESPHome-Compatible-blue?logo=esphome)](https://esphome.io/)
[![Home Assistant](https://img.shields.io/badge/Home%20Assistant-Integration-green?logo=home-assistant)](https://www.home-assistant.io/)
[![MQTT](https://img.shields.io/badge/MQTT-Optional-blue?logo=mqtt&logoColor=white)](documentation/en/en_mqtt-integration.md)
[![Bluetooth Proxy](https://img.shields.io/badge/Bluetooth%20Proxy-Experimental-orange?logo=bluetooth&logoColor=white)](documentation/en/en_bluetooth-proxy.md)
[![Platform](https://img.shields.io/badge/Platform-ESP32--C6-red?logo=espressif)](https://esphome.io/components/esp32.html)
![Sensor: SCD43](https://img.shields.io/badge/Sensor-SCD43-lightgrey)
![Sensor: BMP390](https://img.shields.io/badge/Sensor-BMP390-lightgrey)
![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)

---

## 📑 Table of Contents

- [⚖️ Disclaimer](#️-disclaimer)
- [🚀 Summary & Overview](#-summary--overview)
- [Motivation](#motivation)
- [🛠️ Custom made PCB](#️-custom-made-pcb)
- [🔄 Comparison with VentoMaxx V-WRG](#-comparison-with-ventomaxx-v-wrg)
- [✨ Features](#-features)
  - [⚙️ Intelligent Operating Modes](#️-intelligent-operating-modes)
  - [🛡️ Precision Sensors & Monitoring](#️-precision-sensors--monitoring)
  - [⚡ Extremely Low Power Consumption](#-extremely-low-power-consumption)
  - [🖥️ Native On-Device Control](#️-native-on-device-control)
  - [🏠 Home Assistant Integration](#-home-assistant-integration)
  - [📊 VentoSync Dashboard - Local Web Dashboard](#-ventosync-dashboard---local-web-dashboard)
- [📡 ESP-NOW: Wireless Autonomy](#-esp-now-wireless-autonomy)
- [🗺️ Roadmap & Future Enhancements](#️-roadmap--future-enhancements)
- [🎛️ Custom Circuit Board - PCB](#️-custom-circuit-board---pcb)
  - [Specialized SCD43 Sensor Board](#specialized-scd43-sensor-board)
  - [🌿 Modular Sensor Ecosystem: The Right Metric for Every Room](#-modular-sensor-ecosystem-the-right-metric-for-every-room)
- [🛠️ Setup & Installation](#️-setup--installation)
  - [🧰 PCB Mounting & Fan Wiring](#-pcb-mounting--fan-wiring)
  - [💻 Development Environment (Linux `venv` & ESPHome CLI)](#-development-environment-linux-venv--esphome-cli)
  - [⚙️ Configuration & Compilation](#️-configuration--compilation)
  - [⚡ Initial Flashing & Provisioning](#-initial-flashing--provisioning)
  - [🔄 OTA Updates & Home Assistant Integration](#-ota-updates--home-assistant-integration)
  - [🌡️ Calibration of NTC Sensors](#️-calibration-of-ntc-sensors)
- [🎮 Operation & Control](#-operation--control)
  - [🖥️ On-Device Control Panel (VentoMaxx Style)](#️-on-device-control-panel-ventomaxx-style)
  - [🔄 Operating Modes (Programs)](#-operating-modes-programs)
  - [📱 Control via Home Assistant](#-control-via-home-assistant)
- [🧠 Heat Recovery - How it works](#-heat-recovery---how-it-works)
- [🔧 Technical Details & Optimizations](#-technical-details--optimizations)
- [📁 Project Structure](#-project-structure)
- [🏗️ Code Architecture & Maintainability](#️-code-architecture--maintainability)
- [🚀 Automated Release & Versioning](#-automated-release--versioning)
- [🙏 Acknowledgements / Credits](#-acknowledgements--credits)
- [⚠️ Safety Instructions](#️-safety-instructions)
- [⚖️ Legal Disclaimer](#️-legal-disclaimer)
- [🤝 Contributing & Security](#-contributing--security)
- [📜 License](#-license)

---

## Motivation

Many years ago, as part of a house renovation, I installed the V-WRG decentralized residential ventilation from Ventomaxx (10 units) and was very satisfied with it. However, the proprietary control and the lack of integration into my smart home system always bothered me. Therefore, I decided to develop my own circuit board (PCB) including control software based on ESPHome, as there was no ready-made solution. This solution is open source and is intended to help other users who are in the same situation as I was.
For air-quality control I developed two small plug-in sensor boards that fit the same header (H2) of the main board, so every room gets the sensor that matches its air (both v1.0; the SCD43 board is in operation since VentoSync 1.0). In living rooms, bedrooms and offices the **SCD43 board** (Sensirion SCD43) measures the real CO2 concentration exhaled by people and controls the ventilation intensity according to the presets (using modern PID control). In the kitchen and in rooms with a fireplace or other combustion appliances the **SGP41 + SHT45 board** takes over: it detects cooking fumes and odours (VOC) as well as combustion gases (NOx, e.g. from a gas hob) — pollution that CO2 alone does not show — and can start a room-wide NOx boost that aborts itself if the NOx turns out to come from outside. All code comments and internal documentation have been switched to English for better international maintainability, while the user interface remains in German (at least for now).
Since the ventilation units in the various rooms are usually in a very central position, I also use them directly for presence detection via a radar sensor, which can be mounted invisibly hidden behind the cover of the ventilation unit. The presence detection adjusts the ventilation intensity in the manual modes (room-wide offset) and can also be used in Home Assistant for any other automation. Home Assistant also always shows what the ventilation is doing and why (`Automatik-Status`), and fires events for automations.
According to my research, the range of functionality of this project goes beyond everything currently found on the ventilation unit market!
If you own a VentoMaxx V-WRG system, you are in luck: you can easily upgrade your system and boost it with advanced, 21st-century smart features!

---

## 🛠️ Custom made PCB

The heart of the project is a custom developed circuit board that fits perfectly into the existing housing of the VentoMaxx units.

![VentoSync PCB v2.0 – 3D render](EasyEDA-Pro/PCB%20Prototype%20Images/3D_PCB_VentoSync-v2_2026-10-10.webp)

> [!TIP]
> If you are interested in obtaining a PCB for your own devices, please feel free to contact me at **<thomas@engeroff.net>**.
> Please note that I have not yet decided whether the PCB production files will be made open source.

![PCB in Housing with Antenna](EasyEDA-Pro/PCB%20mounting/PCB-FAN-ANT-in-Gehäuse.jpg)

> [!CAUTION]
> **DANGER TO LIFE (230V Mains Voltage):** Working on and installing the PCB into the ventilation unit involves **230V mains voltage**. Installation and electrical connection **MUST only be performed by a qualified electrician** in accordance with applicable safety regulations!

---

## 🔄 Comparison with VentoMaxx V-WRG

This solution is a **drop-in replacement** for the [VentoMaxx V-WRG / WRG PLUS](https://www.ventomaxx.de/dezentrale-lueftung-produktuebersicht/aktive-luefter-mit-waermerueckgewinnung/) control — mechanically compatible, functionally massively expanded:

| | VentoMaxx (Original) | ESPHome Smart WRG |
| :--- | :---: | :---: |
| Operating Modes | 3 | **5+** (incl. smart automation) |
| Sensors | 0-1 (opt. VOC) | **Modular per room**: SCD43 board (real CO2) **or** SGP41 + SHT45 board (VOC, NOx), plus temperature/humidity, pressure, NTC supply/extract air, mmWave radar |
| Air-Quality Control | Fixed humidity thresholds | ✅ CO2 + humidity PID (enthalpy guard), **NOx boost** for gas hobs / fireplaces with outdoor-air check |
| Fan Control | 5 fixed levels | **10 levels (discrete PID)** |
| Transparency | ❌ | ✅ `Automatik-Status` in HA (what the ventilation does and why) + HA events |
| Smart Home | ❌ | ✅ Home Assistant (native) |
| Web Dashboard | ❌ | ✅ Built-in dashboard on every unit (browser, no app, Home Assistant or internet needed): live values, 24 h history, settings, devices in the room |
| Setup | DIP switches on the PCB (group assignment and direction) | ✅ **Setup wizard** in the web dashboard: room, device ID with duplicate check, phase suggested from the devices in the room, basic settings – all explained |
| Maintenance Alarm | Timer-LED | ✅ Predictive + Push |
| Synchronization | Power line | ✅ Wireless (**ESP-NOW Protocol**) & Real-time Sync |
| Updates | Service technician (must be sent in) | ✅ Over-the-Air (OTA) |
| Versioning | Manual | ✅ Automatic release per change, OTA manifest per hardware variant |
| Extendability | ❌ | ✅ System can be extended with additional sensors and actuators or individual functions |
| License | Proprietary | ✅ Open Source (GPL v3) |

 **You can find the full feature-for-feature comparison with all technical details in [📄 Comparison-VentoMaxx.md](documentation/en/en_ventomaxx-comparison.md).**

---

## ✨ Features

### ⚙️ Intelligent Operating Modes

All devices in a room find each other automatically upon startup or room change via **dynamic ESP-NOW discovery** and subsequently communicate efficiently via unicast. After a restart every device, including the Master, takes over the state of the running room (Master since 1.1.7).

- 🤖 **Smart automatic**: Fully automatic control for maximum comfort and efficiency. Standard operation in heat recovery (push-pull) with dynamic PID-based adjustment to CO2 (SCD43 board) or the VOC index (SGP41 + SHT45 board, as CO2 equivalent) and humidity, taking outdoor air conditions into account. With the SGP41 board an optional **NOx boost** reacts to gas hobs and fireplaces (and aborts itself if the NOx comes from outside). In summer, cross-ventilation for passive nightly cooling is automatically activated when it is at least 1.5 °C cooler outside than inside and the room is above the threshold (default 22 °C; needs `binary_sensor.sommerbetrieb` from Home Assistant). CO2 and humidity regulation work **room-wide**: every unit shares the demand of its own sensors, and the room follows the **highest demand** (Room-wide Demand Fusion). This means even devices without local sensors adjust their ventilation intensity correctly when another unit in the room detects high CO2 or humidity. The Level button (or the HA slider) temporarily **overrides** the automatic room-wide (30–300 min), and `Automatik-Status` in Home Assistant always shows what the automatic is doing and why. *→ [Full details and timing examples in 📄 Operating-Modes.md](documentation/en/en_operating-modes.md)*
- 🔄 **Efficient Heat Recovery**: Cyclic, bidirectional operation (push-pull) to maximize energy efficiency. While automatic CO2 and humidity control are inactive in manual mode, radar presence detected anywhere in the room can shift the fan level of all devices by a configurable offset (-5 … +5).
- 💨 **Cross-Ventilation (Summer Mode)**: Constant airflow without changing direction (Phase-A units blow in, Phase-B units blow out simultaneously to create an effective cross-draft for passive night cooling). Flexibly configurable via timer or as continuous operation.
- 🚀 **Boost Ventilation**: Burst ventilation for quick air exchange. The device ventilates for 15 minutes **in one direction** (Phase A in, Phase B out) with the **manually selected intensity** and then pauses for 105 minutes to effectively remove moisture and regenerate the ceramic heat exchanger. The cycle then repeats; every second burst inverts the direction. All devices of a room follow the Master's schedule.
- 🌡️ **Off (Monitoring Mode)**: The fans of the whole room are switched off (0 RPM) but all sensors (CO2 / VOC / NOx, temperature, humidity, radar), Wi-Fi and the web dashboard remain fully active to ensure gap-less measurement data in Home Assistant. Switching on again on any device (Power button, HA, dashboard) restores the last active mode for the whole room.

### 🛡️ Precision Sensors & Monitoring

- 🌡️ **Air Quality & Climate Data — modular sensor boards**: Two plug-in Sensirion boards fit the same header (H2) of the main board; each room gets the one that matches its air:
  - ✅ **SCD43 board** (living room, bedroom, office): [Sensirion SCD43](https://sensirion.com/de/produkte/katalog/SCD43) with **photoacoustic sensing** for real CO2 (400–5000 ppm) instead of calculated equivalents, plus temperature and humidity. Datasheet of the SCD4x family (v1.7): `EasyEDA-Pro/components/SCD4x-Sensirion.pdf`
  - ✅ **SGP41 + SHT45 board** (kitchen, rooms with fireplace / combustion appliances): Sensirion **SGP41** VOC and **NOx** index (cooking fumes, odours, gas hob, fireplace) and **SHT45** temperature/humidity (±1 % rH / ±0.1 °C, thermally decoupled from the SGP41 and used for its humidity compensation). The VOC index drives the automatic as a CO2 equivalent; the NOx index drives the optional NOx boost.
  - 🛡️ **Sensor failure detection**: if a board stops answering, its values turn "unavailable" after 2 minutes, so the regulation never runs on frozen values. Since 1.1.9 a failed CO2 or VOC sensor is also reported in the Automatik-Status and as a problem sensor in Home Assistant.
  - ⚠️ **Note:** The SCD43 board (v1.0) is in operation since VentoSync 1.0; the SGP41 + SHT45 board (v1.0) is supported by the firmware. Flash the firmware variant that matches the fitted sensors — `ventosync_scd43_only.yaml` / `ventosync_v2_scd43_only.yaml` for the SCD43 board, `ventosync_sgp41.yaml` / `ventosync_v2_sgp41.yaml` for the SGP41 + SHT45 board (see [Configuration & Compilation](#️-configuration--compilation)).
  - 🏔️ **Air Pressure Measurement & Hardware Protection via BMP390 / BMP388**: The high-precision barometer sensor [Bosch BMP390](https://www.bosch-sensortec.com/en/products/environmental-sensors/pressure-sensors/pressure-sensors-bmp390.html) (PCB v1; PCB v2 carries the pin- and driver-compatible BMP388, because the BMP390 was not available at JLCPCB) not only provides local weather data and barometric compensation for the SCD43 but also acts as a **safety guard for the Traco power supply**:
    - **Automatic Derating Management**: Monitoring the internal temperature in the housing of the ventilation unit to comply with Traco specifications.
    - **Emergency Shutdown**: At critical temperatures (>60°C), a safety protocol starts (fan stop and 60min deep sleep) to protect the hardware from overheating and sends a corresponding warning to Home Assistant.

- **💨 Enthalpy-Balance / Absolute Humidity Guard**: To prevent importing moisture from outside, humidity-driven ventilation operates in **two coordinated stages**:
  1. **Stage 1 (Threshold Trigger)**: The internal PID controller (`pid_humidity`) monitors indoor relative humidity against the configurable setpoint (default: 60% rH via `auto_humidity_threshold`). As long as indoor humidity is below this setpoint, the demand is `0.0` (0%) — the system will **not** ventilate simply because outdoor air is dry.
  2. **Stage 2 (Enthalpy Guard / Veto Filter)**: When indoor humidity exceeds the setpoint and the PID controller requests ventilation, the system checks whether outdoor air is actually drier in **absolute terms** (g/m³, calculated via the [Magnus formula](https://en.wikipedia.org/wiki/Clausius%E2%80%93Clapeyron_relation)). If outdoor air holds more moisture (e.g., during rain or muggy summer days), the humidity demand is overridden to **zero** — preventing moisture intake.

    | Scenario | Indoor | Outdoor | Absolute Humidity | Result |
    | --- | --- | --- | --- | --- |
    | ☀️ **Normal summer day** | 23°C / 55% rH | 20°C / 45% rH | Indoor: 11.3 g/m³ **>** Outdoor: 7.8 g/m³ | ✅ Ventilation helps → humidity demand active |
    | 🌧️ **Rainy / muggy day** | 23°C / 55% rH | 18°C / 90% rH | Indoor: 11.3 g/m³ **<** Outdoor: 13.8 g/m³ | 🛑 Outdoor air more humid → humidity demand = 0 |
    | ❄️ **Winter night** | 21°C / 45% rH | −5°C / 80% rH | Indoor: 8.3 g/m³ **>** Outdoor: 2.6 g/m³ | ✅ Cold air is very dry → ventilation helps |

    > [!TIP]
    > This 2-stage approach sets VentoSync apart from most commercial HRV units, which blindly ventilate based on relative humidity alone and can actually **increase** indoor moisture during rainy or muggy weather.

    > **Requirement:** the outdoor humidity comes from Home Assistant (`sensor.outdoor_humidity`, [setup](documentation/en/en_humidity-management.md)). Without a valid value the humidity demand stays inactive.

    If the indoor or outdoor temperature is unavailable, the system falls back to a simple relative humidity comparison as a safety net. See [📄 Automatic-Mode-Logic.md](documentation/en/en_smart-automatic-logic.md) for full technical details.

- 📊 **Optimized VentoMaxx Ventilation Curve**: Based on the physical parameters of the original hardware (50% PWM = stop zone), the curve has been optimized with finer granularity in the lower levels (Levels 1-6) to ensure even more discreet acoustic operation.
- 🌀 **Selectable fan type** *(1.1.0)*: besides the original fan, the fully reversible **ebm-papst AxiRev 126** is supported (setting *Lüftertyp* in HA, the web dashboard and the setup wizard). Its own level profile spreads the 10 levels evenly from 893 rpm (17 m³/h, as the original's level 1) to 2310 rpm (≈ 44 m³/h, about the original's maximum); its louder speeds above are not used (1.1.4). Its PWM values are calibrated to the VentoSync board (1.1.3), so supply and extract run at the same speed; *Lüfter Drehzahl* always shows the measured value. See [Fan types](documentation/en/en_hardware-and-wiring.md#fan-types-lüftertyp).
- 🪟 **Window Guard**: Automatic room-wide ventilation pause with 5s delay, auto-resume, visual Master LED feedback, and individual bypass switches. Home Assistant pushes the window state with the API action `set_window_open` to any device of the room; it is shared room-wide via ESP-NOW.
  > 👉 *Setup guide & behavior details: [📄 Window Guard Setup Guide](documentation/en/en_window-guard-ha-setup.md).*
- ❄️🔥 **Smart Climate Control (HVAC Coordination)**: While the room air conditioner is active, `Smart-Automatik` throttles to a CO2-only loop (relaxed 1200 ppm target, fan cap Level 3, enforced heat recovery) so the ventilation stops importing hot outdoor air. CO2 emergency (1500 ppm) and mold guard (70 % rH) restore full regulation automatically; AC release is debounced (120 s).
  > 👉 *Concept, state machine & HA template sensor: [📄 Smart Climate Control](documentation/en/en_smart-climate-control.md).*
- 🔥 **NOx Boost (SGP41 + SHT45 board)**: in Smart-Automatik a NOx event (gas hob, fireplace) raises the room's fan to the automatic maximum for a limited time (threshold 20–100 adjustable in HA, 10 min hold, max. 60 min). If the NOx does not fall while outdoor air is blown in, it comes from outside and the boost is aborted immediately. Room-wide switch `NOx-Stoßlüftung`, off by default.
- 💬 **Automatik-Status & HA event**: `sensor.automatik_status` explains what the fan does and why (e.g. `CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5`, `NOx-Stoßlüftung: Index 85 → Stufe 7`); `sensor.automatik_grund` gives the reason as a key and the event entity `Lüftung Ereignis` fires on every (stable) reason change and on NOx aborts — ready for HA automations.
  > 👉 *Details: [📄 Smart automatic Mode – sections 8 and 9](documentation/en/en_smart-automatic-logic.md#8-nox-boost-sgp41--sht45-board-since-01038).*

- 🌟 **Advanced Comfort & Protection Features**:
  - 📈 **Phase Continuity & Soft Start**: Proportional cycle scaling during speed changes and smooth speed transitions (~10 % of full speed per second, direction changes always through standstill) for minimal wear and quiet operation.
  - 🔄 **Real-Time Diagnostics**: Plain-text airflow direction (*Supply Air*, *Exhaust Air*, *Standstill*) and fan speed (original fan: calculated, 4200 RPM @ 100%; AxiRev 126: measured by the tacho).
  - 🌴 **Vacation Mode**: Automated energy-saving mode with configurable presets during extended absences.
  - 🔒 **Child Protection Mode**: Locks physical panel buttons via Home Assistant or holding the Mode button for 5s with LED feedback.
  > 👉 *For complete details, entities & configuration, see [📄 Comfort & Safety Features](documentation/en/en_comfort-and-safety-features.md).*  

### ⚡ Extremely Low Power Consumption

The VentoMaxx system with this ESPHome control works outstandingly efficiently. By using a high-quality Traco power supply and precision PWM control of the ebm-papst motor, the real power (measured at 230V) is in a range that is significantly lower than many commercial systems:

- **Level 1 (Base Ventilation):** ~2.7 - 2.9 Watts *(approx. €7.36 / year)*
- **Level 5 (Increased Load):** ~3.2 - 3.7 Watts *(approx. €9.10 / year)*
- **Level 10 (Maximum Power):** ~5.0 - 6.0 Watts *(approx. €15.75 / year, calculated at the upper 6.0 W bound)*

Even with 24/7 continuous operation at the *absolute maximum level (10)*, the nominal electricity costs (at €0.30/kWh) amount to only around 15 euros per year. In the most frequently used Smart automatic mode (values fluctuate between level 1 and 3 most of the time), the real operating costs are extremely economical at **approx. 7 to 8.50 euros per year** for the entire unit.

> **Note**: This is not a 100% accurate laboratory measurement. I determined these values using a Shelly 1PM mini.

*Particularly noteworthy: These measurements include the continuous operation of all installed components – including the ESP32 control (Wi-Fi/ESP-NOW), the climate and CO2 sensors, as well as the continuously measuring mmWave radar presence sensor!*

### 🖥️ Native On-Device Control

The original 9-LED / 3-button control panel of the VentoMaxx V-WRG-1 is fully preserved and upgraded with 10 ventilation levels, real-time group wake-up synchronization, and ambient auto-dimming.

![Operation at the Ventilation Device](images/Ventomax%20V-WRG-1/PXL_20260128_232625674.jpg)

> 👉 *For quick button actions, see [On-Device Control Panel](#️-on-device-control-panel-ventomaxx-style) below, or read the full [📄 Control Panel Operation Guide](documentation/en/en_control-panel-operation.md).*
>
> 📘 *For end users: the [📄 On-Device User Guide](documentation/en/en_device-user-guide.md) explains buttons, LEDs and all blink/error codes without any technical background.*

### 🏠 Home Assistant Integration

**Full Home Assistant Integration**: Native **ESPHome Native API** support for high-performance, real-time monitoring and control. Unlike traditional MQTT, the Native API uses highly optimized protocol buffers for minimal latency and footprint.

- **Instant Synchronization**: State changes are pushed instantly with up to 10x smaller message sizes than MQTT.
- **Zero-Configuration**: Automatic discovery in Home Assistant—no manual entity setup or MQTT broker required.
- **Encrypted & Secure**: End-to-end encrypted communication with Home Assistant (ESPHome Native API encryption based on the Noise Protocol); Home Assistant sets an own key per device, nothing to type in (since 1.2.0).

**Hybrid Integration Philosophy**: While the **primary focus** of VentoSync is a deep and seamless integration into **Home Assistant**, the project also offers a powerful alternative. Through the built-in **Local Web Dashboard**, the system can be used as a **fully functional standalone solution**. This allows users to enjoy automated CO2/VOC ventilation, all manual modes, the settings (except the LED brightness) and the sensor diagnostics without ever needing to set up or maintain a Home Assistant instance. Only functions that need data from Home Assistant stay inactive without it: humidity control (outdoor humidity `sensor.outdoor_humidity`), summer cooling (`binary_sensor.sommerbetrieb`), Window Guard, Smart Climate Control and the vacation mode trigger.

> 🔌 **MQTT for external systems**: VentoSync optionally supports MQTT publishing for integration with Node-RED, openHAB, ioBroker, and other MQTT-based platforms — without affecting the native Home Assistant integration. See the [📄 MQTT Integration Guide](documentation/en/en_mqtt-integration.md) for setup instructions.

> 📶 **Bluetooth proxy (experimental)**: The variant `ventosync_nosensor_btproxy.yaml` turns the unit into a Home Assistant [Bluetooth proxy](https://esphome.io/components/bluetooth_proxy/) for BLE devices in the room. It is off by default and switched per device in Home Assistant or the web dashboard. Because the Bluetooth stack adds ~610 KB and the 4 MB flash is otherwise too small, the variant uses its own partition table — the first installation needs a **USB flash** and the device configuration is reset. Background, measurements and limits: [📄 Bluetooth Proxy Guide](documentation/en/en_bluetooth-proxy.md).

### 📊 VentoSync Dashboard - Local Web Dashboard

You do not need a smart home server to use VentoSync: Each ventilation unit hosts its own built-in web page that you can open directly in any web browser on your smartphone, tablet, or PC — allowing you to monitor air quality live, change ventilation modes, and adjust settings without installing any apps or extra software. Since 0.10.49 the device keeps a **24 h history** (5-minute averages of CO2, climate, fan level, demand and heat recovery, with min / mean / max), pushes live values via Server-Sent Events, shows when the connection is lost, confirms every change and links to the dashboards of the other devices in the room. The *Einstellungen* card is collapsed by default (since 1.0.0), so the status is what you see first. Since 1.0.3 air quality has two tiles: what this device measures and the room values the Smart-Automatik works with.

<p align="center">
  <img src="documentation/screenshots/wrg-dashboard1.png" alt="WRG Dashboard: status, sensors and settings" width="48%" />
  &nbsp;
  <img src="documentation/screenshots/wrg-dashboard2.png" alt="WRG Dashboard: devices in the room, 24 h history and statistics" width="48%" />
</p>

> 👉 *The dashboard is the device's web page at `http://<device-ip>/` (since 0.10.55 it replaces the native ESPHome page; the "Visit" link in Home Assistant opens it). The page is fully styled without internet access, e.g. in the fallback hotspot (since 0.10.57); only the charts need internet (Chart.js, a fixed version checked by its integrity hash since 1.1.6). For all dashboard features and the ESP-NOW live visualization, see [📄 Local Web Dashboard Guide](documentation/en/en_local-web-dashboard.md).*

## 📡 ESP-NOW: Wireless Autonomy

VentoSync devices communicate directly with each other using [ESP-NOW](https://esphome.io/components/espnow.html) — a fast, connectionless 2.4 GHz radio protocol developed by Espressif.

I deliberately chose **not** to use powerline communication (PLC / data transmission over the 230V mains) as used in the original VentoMaxx systems: Powerline communication in residential environments is often prone to electrical noise and phase-coupling issues, while standard Wi-Fi depends heavily on external router availability. **ESP-NOW** represents the ideal, modern solution — an extremely reliable, ultra-fast, and direct device-to-device radio link that operates completely independently of your home Wi-Fi network and requires zero physical control cables.

<p align="center">
  <img src="EasyEDA-Pro/PCB%20mounting/PCB-ANT-in-Gehäuse.jpg" alt="External Antenna in Housing" width="500" />
</p>

> 👉 *For complete protocol details (v16, authenticated frames), dynamic room discovery, unicast architecture, and antenna optimization, see [📄 ESP-NOW Communication Guide](documentation/en/en_esp-now-communication.md).*

---

## 🗺️ Roadmap & Future Enhancements

VentoSync is actively maintained and continuously evolving with a focus on deeper sensor fusion, acoustic optimization, and next-generation smart automations.

> 👉 *For complete descriptions and concepts of upcoming features and roadmap milestones, see [📄 Roadmap & Future Enhancements](documentation/en/en_roadmap-and-future-enhancements.md).*

## 🎛️ Custom Circuit Board - PCB

A custom-engineered PCB integrates all core components into a compact, robust unit that fits the existing VentoMaxx housing. The current **PCB v2.0** carries an **ESP32-C6-MINI-1U-H4** module directly on the board (external antenna via MHF III / W.FL), Traco TMPS10-112 (12 V) plus AP63205 (5 V) and AP63203 (3.3 V) buck converters, and **USB-C** for flashing (with ESD protection); the MCP23017 port expander of v1.0 is gone — buttons and the expansion header use native GPIOs. PCB v2.0 is finished and in operation since VentoSync 1.0 — the board for every unit in the house; the predecessor **PCB v1.0** (Seeed XIAO ESP32-C6) is still fully supported by its own firmware variants.

**Key Design Principles:**

- **Long-Term Reliability**: Components were deliberately selected for a projected service life of >10 years under 24/7 continuous operation.
- **Safety First**: Despite the low power consumption, the layout follows strict safety standards to ensure fire safety and voltage stability.
- **Future-Proof Expansion** (v2.0):
  - **H2 (I²C)**: Sensor board (SCD43 or SGP41 + SHT45). H2 itself is not populated — the right-angle pins of the sensor board are soldered directly into the H2 holes (no plug connection). **Mind the orientation:** pin 1 (GND, square pad) of the sensor board must land on pin 1 of H2; turned the other way, GND and VDD are swapped.
  - **CN5 (UART, JST SH 4-pin)**: mmWave radar — also the rescue path for flashing via UART0.
  - **CN4 (I²C, JST SH 4-pin)** (GND / 3V3 / SCL / SDA), at the right edge of the board directly below CN5: additional environmental sensors.
  - **Expansion header U36 (JST SH 8-pin)**: 4 free GPIOs (GPB0–GPB3 = IO4, IO5, IO14, IO15) plus I²C, 3V3 and GND for custom DIY expansions — the I²C lines also take another external I²C sensor. IO4, IO5 and IO15 are ESP32-C6 strapping pins — external circuitry must not force a fixed level on them during reset. Mating connectors, cables and free I²C addresses: [Hardware Guide – PCB v2.0 Expansion Connectors](documentation/en/en_hardware-and-wiring.md#-pcb-v20-expansion-connectors-jst-sh).
  - **Status LEDs** for USB 5V, 5V and 3V3; a diode-OR lets the 3.3 V domain run from USB with or without mains.

![VentoSync PCB v2.0 – 3D render](EasyEDA-Pro/PCB%20Prototype%20Images/3D_PCB_VentoSync-v2_2026-10-15.png)

<p align="center">
  <img src="EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43.jpg" width="48%" alt="Assembled VentoSync PCB v2.0 with Traco power supply, ESP32-C6 module and SCD43 sensor board" />
  <img src="EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43-Detail.jpg" width="48%" alt="SCD43 sensor board soldered into header H2 of the VentoSync PCB v2.0" />
</p>
<p align="center">
  <em><strong>The real thing (VentoSync 1.0):</strong> the assembled PCB v2.0 with Traco power supply, ESP32-C6-MINI module and USB-C (left), and the SCD43 sensor board soldered into header H2 (right).</em>
</p>

### Specialized SCD43 Sensor Board

To achieve the highest possible accuracy, I developed a secondary PCB specifically for the **Sensirion SCD43**. Unlike generic breakout boards, this design implements the manufacturer's reference specifications for decoupling:

- **Thermal Isolation**: A specialized milling slot and copper-free zones "thermally decouple" the sensor from the PCB's heat mass.
- **Precision Filtering**: Proper decoupling capacitors are placed in immediate proximity to the sensor.
- **Perfect Fit**: Designed with a 1.27 mm pitch right-angle header, soldered directly into connector H2, to align perfectly with the VentoMaxx housing's ventilation intake.

<img src="EasyEDA-Pro/PCB%20Prototype%20Images/2D_PCB_SCD43_Sensor_2026-10-12.png" alt="SCD43 sensor board v1.0 – layout" width="25%" />
<img src="EasyEDA-Pro/PCB%20v2%20Images/SCD43-Sensorboard-v1.jpg" alt="Assembled SCD43 sensor board v1.0" width="25%" />

### 🌿 Modular Sensor Ecosystem: The Right Metric for Every Room

In addition to the SCD43 CO₂ sensor board, the **SGP41 + SHT45 board** is designed for rooms where CO₂ alone does not adequately reflect air quality. Both boards (v1.0) are supported by the firmware; the SCD43 board is in operation since VentoSync 1.0:

- **Living & Sleeping Areas (Human Occupancy)**: CO₂ is directly proportional to human presence. In living rooms and bedrooms, human respiration is the primary source — the **SCD43** accurately tracks occupancy and controls ventilation accordingly.
- **Kitchen (Cooking Fumes, Odors & Combustion Gases)**: Indoor pollution is generated through cooking: aerosolized fats, strong odors, solvent fumes from cleaning agents, and nitrogen oxides (NOx) from gas stoves. CO₂ levels often remain low while air quality deteriorates significantly — a CO₂-only controller would fail to respond.
- **Bathroom (Moisture & Volatile Compounds)**: Requires fast dehumidification combined with VOC odor removal.

Both sensor boards share the exact same **4-pin I²C interface (1.27 mm pitch header, H2)**. This enables a **modular hardware architecture: One unified controller firmware across all units, but each room gets the sensor board perfectly tailored to its environment**:

- **Sensirion SGP41**: Provides separate **VOC Index** and **NOx Index** signals — two dedicated metrics for volatile organic compounds and combustion gases.
- **Sensirion SHT4x (e.g. SHT45)**: Delivers high-precision temperature and relative humidity for absolute humidity (enthalpy) calculation, crucial in kitchens and bathrooms.

| Sensor Board | Integrated Sensors | Measured Parameters | Ideal Application |
| :--- | :--- | :--- | :--- |
| **SCD43 Board** | Sensirion SCD43 | CO₂, Temperature, Rel. Humidity | Living Room, Bedroom, Home Office |
| **SGP41 + SHT4x Board** | Sensirion SGP41 + SHT45 | VOC Index, NOx Index, Temperature, Humidity (Absolute Humidity) | Kitchen, rooms with fireplace / combustion appliances, Bathroom |

**Which board for which room?** The **SCD43 board** is meant for all rooms where the air quality is mainly about the **CO₂ concentration caused by people** (living room, bedroom, children's room, home office). The **SGP41 + SHT45 board** is meant above all for the **kitchen** and rooms with an **open fireplace, wood stove or other combustion appliances**, where cooking fumes, odours and nitrogen oxides spoil the air while CO₂ often stays low.

**NOx in short:** nitrogen oxides (NO, NO₂) from combustion – gas hob, fireplace, candles indoors, road traffic outdoors. The SGP41 reports a **NOx index of 1–500**: **1** = normal (no event), ~2–20 slight increase, ~20–150 clear event (typical for cooking on gas), > 150 heavy load. It is a relative index, not a concentration in ppb. Details: [Hardware & Wiring – SGP41 + SHT45](documentation/en/en_hardware-and-wiring.md#-sgp41--sht45-sensor-board-voc--nox).

**Firmware support (SGP41 + SHT45 board):** `ventosync_sgp41.yaml` (PCB v1.0) / `ventosync_v2_sgp41.yaml` (PCB v2.0). The SHT45 provides room temperature and humidity (humidity PID, enthalpy and mold guard, room-wide fusion) and compensates the SGP41. Because the SGP41 measures no CO₂, its VOC index is mapped to a CO₂ equivalent (`400 + 4 × (index − 50)`, 400–2200 ppm: index 100 → 600 ppm, 200 → 1000 ppm = default CO₂ setpoint) that feeds `Effektiver CO2 Wert` and the CO₂ PID of Smart-Automatik. The VOC index is relative to the last 24 h (Sensirion algorithm), so it reacts to *events* like cooking or showering rather than to a constant pollution level. The NOx index drives the optional **NOx boost** (see Smart-Automatik features).

<p align="center">
  <img src="EasyEDA-Pro/PCB%20Prototype%20Images/3D_PCB_SGP41_SHT45_Sensor_2026-10-12.png" width="25%" alt="3D PCB SGP41 + SHT4x Sensor Board" />
</p>
<p align="center"><em>SGP41 + SHT45 board (VOC, NOx, temperature, humidity)</em></p>

> 👉 *For complete component specifications, the full Bill of Materials (BOM), fan wiring details, XIAO ESP32-C6 GPIO pin assignments, and schematic block diagrams, see [📄 Hardware, BOM & Wiring Guide](documentation/en/en_hardware-and-wiring.md).*

---

## 🛠️ Setup & Installation

### 🧰 PCB Mounting & Fan Wiring

The custom VentoSync PCB is designed to drop directly into the original **VentoMaxx V-WRG** housing using the factory mounting points and retaining the stock front panel.

> [!CAUTION]
> **MAINS VOLTAGE (230V):** Working inside the ventilation unit involves 230V AC mains electricity. Always disconnect power at the main circuit breaker and verify that the system is de-energized before opening the housing or touching any wires. Electrical work must only be carried out by a qualified electrician.

#### Housing Installation & Cable Routing

- **Form Factor**: The board slides directly into the original housing guide rails.
- **Mains Fuse**: Holder FH1 takes a 5×20 mm fuse, **1.6 A slow-blow** (250 V).
- **Antenna Placement**: Ensure the external antenna (the firmware uses no on-board PCB antenna) is oriented freely towards the room for optimal Wi-Fi and ESP-NOW range.
- **Sensor Cable Routing**: Route the 14-pin FFC cable to the front control panel and attach the optional sensor board (SCD43 or SGP41 + SHT45) at header **H2** (facing the intake air path). On PCB v2.0 its pins are soldered directly into the H2 holes — mind the orientation, see [Custom Circuit Board](#️-custom-circuit-board---pcb).

![PCB and Fan Installed in Housing](EasyEDA-Pro/PCB%20mounting/PCB-FAN-ANT-in-Gehäuse.jpg)
*VentoSync PCB mounted inside the VentoMaxx housing with fan connector and antenna routed.*

#### Fan Connector Wiring (Original 3-Pin / 4-Pin)

Connect the fan cable to the dedicated **FAN** header on the PCB. The PCB supports both the original 3-pin EBM-Papst fan (4412 F/2 GLL VarioPro) and modern 4-pin PWM fans (e.g. AxiRev with tachometer). Set the installed fan with **Lüftertyp** (HA *Configuration*, web dashboard or setup wizard) — the PWM characteristic and the airflow per level depend on it ([Fan types](documentation/en/en_hardware-and-wiring.md#fan-types-lüftertyp)). The fan runs only on the 12 V of the Traco power supply, not with the board powered over USB alone.

![Fan Connection](EasyEDA-Pro/PCB%20mounting/PCB-Anschluss-FAN2.jpg)
*Fan connector wiring, with original cable.*

| Pin / Wire | Original cable color | AxiRev 126 wire color | Function | Description |
| :--- | :--- | :--- | :--- | :--- |
| **GND** | Green | Blue | Ground (0V) | Fan Ground (0V) |
| **+12V** | Brown | Red | 12V DC Supply | Constant 12V supply from the Traco Power module (only the PWM line is switched) |
| **PWM** | White | Violet | PWM Control | Speed & direction control signal from ESP32-C6 (GPIO19) |
| **TACH** | - | White | Tachometer Pulse | *(Optional for 4-pin fans)* RPM feedback pulse counter (GPIO20) |

#### AxiRev 126 Fan Adapter (3D Print)

The round **ebm-papst AxiRev 126** (Ø 126 mm) does not fit the screw holes of the original 119 mm fan. A 3D-printed adapter
holds it on the shell of the ceramic core, using the four original screw holes: base (125 × 125 mm) and retainer clamp the fan
by 0.2 mm, flat walls and two keys in its side notches keep it from turning when it reverses, and two cable slots match
its wire exits. The adapter sits on foam rubber for vibration decoupling. The original fan screws are too short — use four
**M4 × 75 mm hexagon socket head screws**. Still open: a professional 4-core cable with a plug-in connector to the
**FAN** header (the fan has loose single wires), so the insert with the ceramic core can be pulled out of the wall
housing for cleaning.

![AxiRev 126 in the 3D-printed adapter](3D-Print/AxiRev126-Adapter/AxiRev126-Adapter-montiert.jpg)
*AxiRev 126 in the 3D-printed adapter on the ceramic core (prototype print).*

OpenSCAD source and STLs: [`3D-Print/AxiRev126-Adapter/`](3D-Print/AxiRev126-Adapter/) — dimensions, fan data,
orientation and assembly: [AxiRev 126 adapter](documentation/en/en_axirev126-adapter.md).

---

### 💻 Development Environment (Linux `venv` & ESPHome CLI)

For a stable development environment, it is strongly recommended to install ESPHome within a **Python virtual environment** (`venv`). This avoids conflicts with system-wide packages and is the only officially supported manual installation method on Linux.

```bash
# 1. Create a virtual environment (ESPHome 2026.11 requires Python 3.12–3.15)
python3 -m venv venv

# 2. Activate the environment
source venv/bin/activate

# 3. Install ESPHome (same version as the CI / release builds)
pip install esphome==2026.11.2
```

*(Note: Always remember to run `source venv/bin/activate` before using the `esphome` command in a new terminal session.)*

#### 🔄 Updating the Environment

To keep your development environment up to date, use the following commands:

**Update ESPHome (inside venv):**

```bash
# Ensure venv is active
source venv/bin/activate
# Update to the version pinned by CI (ESPHOME_VERSION in .github/workflows/build.yaml)
pip install esphome==2026.11.2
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

### ⚙️ Configuration & Compilation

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
- **`ventosync_nosensor_btproxy.yaml`**: *Experimental* – as `ventosync_nosensor.yaml` plus Home Assistant Bluetooth proxy; own partition table, **first flash over USB only** ([guide](documentation/en/en_bluetooth-proxy.md))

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

### ⚡ Initial Flashing & Provisioning

**The easy way — in the browser, nothing to compile:** open the [VentoSync web installer](https://thomasengeroff-dotcom.github.io/VentoSync/install/) in Chrome or Edge on a computer, **switch off the mains**, connect the board with a USB-C cable, choose board and sensors, *Connect and install*, then enter your Wi-Fi in the same dialog. *Visit Device* opens the web dashboard with the setup wizard. Existing devices do not need this page (it deletes their settings).

**With your own build:**

1. **Prepare Firmware**: Compile the firmware with your own Wi-Fi settings (using `secrets.yaml`, template `secrets_example.yaml`). Since 0.10.43 it also needs `espnow_key` — the same room key on every device of a room (see *ESP-NOW Security* below).
2. **Initial Flash**: Flash the ESP32-C6 initially via USB with the VentoSync firmware using the ESPHome dashboard or ESPHome CLI command (example: full variant for PCB v1.0 — use the YAML file that matches your board and sensors):

   ```bash
   esphome run ventosync.yaml --device /dev/ttyACM0
   ```

3. **Initial Provisioning (Captive Portal)**:
   VentoSync firmware binary releases on GitHub are "secret-free" and do not contain any hardcoded Wi-Fi credentials. When performing an OTA update using these official release binaries, or if your device loses its Wi-Fi connection, follow these steps to restore connectivity:
   1. Search for the Wi-Fi network **"ventosync Hotspot"** on your smartphone or PC.
   2. Connect to it using the password `ventosync` (release firmware; in your own build it is the value of `appw` in `secrets.yaml`).
   3. A Captive Portal window should automatically open (if not, browse to `192.168.4.1`).
   4. Select your home Wi-Fi network from the list and enter your password.
   **Done!** ESPHome has now permanently saved your credentials to the ESP32's internal non-volatile storage (NVS). **All future OTA updates will automatically use these stored credentials and connect seamlessly.**
4. **Network Configuration**: Locate the device in your router and assign a **static IP address** to ensure reliable communication.

### 🔄 OTA Updates & Home Assistant Integration

1. **Home Assistant Integration**: Add the device to Home Assistant under the ESPHome integration (it should be automatically discovered immediately).
2. **Configure Device Settings**: Once integrated, adjust the following parameters in the Home Assistant UI or the local Dashboard:
   - **Device ID** (Unique number for this device)
   - **Room ID** (Devices with the same Room ID will synchronize)
   - **Floor ID** (use 1 or higher for all three IDs — with a 0 the device does not take over its IDs after a restart)
   - **Device name** (`Gerätename`, optional, e.g. "VentoSync - DG Büro" — the web dashboards of all devices in the room show it; the device cannot read the name from HA's device registry, so enter it here)
3. **Alternative - Web Dashboard**: If you don't use Home Assistant, you can configure all settings except the LED brightness — including floor, room and device ID, the phase and the device name — via the local web dashboard at `http://<device-ip>/`. Since 0.10.56 a **setup wizard** opens there on a device that was never set up: floor and room, device ID (checked against the IDs already used in the room) and phase (with a suggestion), then — grouped and explained — the operating mode, the Smart-Automatik basics, Klima-Koordination, NOx-Stoßlüftung (SGP41 board only), vacation preset and child lock (since 0.10.58). **RAUMWEIT** marks values that come from the room's Master, an orange **PRÜFEN** the ones that apply to this device only. It can be reopened under *Gerätekonfiguration → Einrichtungs-Assistent*.
4. **Enjoy**: Sit back and enjoy your smart HRV system!
5. **OTA Updates**:
   Example of Update process in Home Assistant:
   ![OTA Update in Home Assistant](documentation/screenshots/OTA-Update.png)

#### 🔐 OTA Security & API Key

Since 1.2.0 the firmware contains **no API key**. Home Assistant generates one per device on the first connection and the device stores it; from then on the connection is encrypted and only this Home Assistant gets in. You are never asked for a key.

- **Updating from ≤ 1.1.x:** install 1.2.0 with the **update entity in Home Assistant** (the old firmware rejects uploads without its key). Afterwards the device shows up under *Settings → Devices & services* with a request to **confirm once that the encryption key was removed**; Home Assistant then sets a new one by itself. Entities, history and automations stay as they are. Until you confirm, the device is *unavailable* in Home Assistant; the ventilation itself keeps running.
- **Without Home Assistant:** the web dashboard shows new versions under *Gerät & System* and installs them (*Update installieren*).
- **Home Assistant lost, no backup?** *Gerätekonfiguration → Home-Assistant-Schlüssel zurücksetzen* in the web dashboard deletes the stored key; the next Home Assistant that connects sets a new one.
- **⚠️ The LAN is the trust boundary:** until Home Assistant connects for the first time, any Home Assistant in the network can take the device over. Direct uploads (`esphome run`, `upload_all.sh`) are accepted without a key, because ESPHome cannot make encryption mandatory for a key it does not know at build time. The endpoint `http://<device-ip>/update` stays closed (the captive portal keeps its upload page while the fallback hotspot is active).
- **Own build with a fixed key:** put `key: !secret api_encryption_key` below `api: encryption:` in `packages/base/esp32c6_common.yaml` and `encryption:` below `ota: - platform: esphome`; uploads are then only accepted with this key. Do not install GitHub releases on such a device, they remove the key.
- **Compressed uploads** (since 0.10.50, ESPHome 2026.10): direct uploads are compressed automatically when both sides support it.

#### 🌐 Web Dashboard Access (no login by default)

The web dashboard (`http://<device-ip>/`) has **no login**: anyone in the same network can read the values and change the mode, fan level and room-wide settings. The LAN is the trust boundary, as for the API (see above). Room-wide values received from another device are only taken over inside the HA slider ranges (all room-wide numbers since 1.1.6).

- **Enable a login** in your own build: uncomment the `auth:` block under `web_server:` in `packages/base/esp32c6_common.yaml` and add `webuser` / `webpw` to `secrets.yaml`. It protects the dashboard and all its endpoints (`/`, `/ui`, `/state`, `/stream`, `/history`, `/meta`, `/set`). The release binaries keep it off, because they are built without secrets.
- **Flood protection** (since 0.10.42): the dashboard queues at most 16 pending changes; further `/set` requests get HTTP 503 until the queue is drained (every 100 ms), and values longer than 64 bytes are rejected.
- **No cross-site changes** (since 0.10.48): `/set` only accepts `POST` with the header `X-VentoSync` from the device's own page; requests with a foreign `Origin` get HTTP 403. Another web page opened in the same network can no longer switch the ventilation through a hidden link or form.

#### 📡 ESP-NOW Security (authenticated, not encrypted)

Since 0.10.43 (protocol v13) every ESP-NOW frame between the devices of a room is **authenticated** with a room key (HMAC-SHA256, replay protection): devices without the key can no longer switch the mode or change levels and settings. The frames are **not encrypted** — anyone within radio range can still read the values.

- **Own room key** (since 1.2.0): enter it in the setup wizard or under *Gerätekonfiguration → Raumschlüssel* in the web dashboard (12–32 characters, *Erzeugen* creates one). It must be identical on all devices of a room; devices with another key ignore each other. It is stored on the device, survives updates and is never shown again, so write it down.
- **Without an own key** the default compiled into the firmware applies (`espnow_key` in `secrets.yaml`, 16–128 characters; releases: repository secret `ESPNOW_KEY`). In the public release binaries it is the same for everyone and extractable, so a neighbour's VentoSync with the same floor and room ID would join your room. Existing rooms keep working without any change.

Details: [ESP-NOW Communication → Security](documentation/en/en_esp-now-communication.md).

### 🌡️ Calibration of NTC Sensors

The configuration is optimized for the **[ENTC-EI-10K9777-02](https://www.reichelt.de/de/de/shop/produkt/thermistor_ntc_-40_bis_125_c-350474)** NTC thermistor (10 kΩ, B25/85 = 3976 K). If you use other sensors, you must adapt the `b_constant` and `reference_resistance` values in the YAML code accordingly.

---

## 🎮 Operation & Control

The system is controlled intuitively via the integrated control panel or fully automatically via Home Assistant.

### 🖥️ On-Device Control Panel (VentoMaxx Style)

The unit features an intuitive 3-button control panel with 9 status LEDs (dimmable, with auto-dimming after 30 seconds of inactivity and diagnostic blink codes).

- **Power (I/O)**: Press toggles the room between `Aus` and the last active mode; very long press (>10s) triggers reboot.
- **Mode (M)**: Cycles through `Auto` → `Heat Recovery` → `Ventilation` → `Boost Ventilation` → `Off`.
- **Level (+)**: Cycles through 10 fan speed levels (press) or continuous level cycling (hold) — room-wide. In Smart-Automatik the chosen level **overrides the automatic room-wide for 60 minutes** (adjustable 30–300 min: `Smart-Automatik: Übersteuerung Dauer`; the HA level slider / fan speed and the web dashboard start the same override) (left mode LED pulses fast); a mode change ends it early. CO2 emergency and the Smart Climate Control cap still apply.
- **Feedback**: Visualized via 5 Intensity LEDs (fill-bar, dimmed (20 %) for odd and full for even levels), 2 Mode LEDs (`LED_WRG` / `LED_VEN`), Power LED, and Master diagnostic LED.

> 📖 **Complete Control Panel Guide:**  
> For full details on button operations, the 10-level LED fill-bar logic, diagnostic blink patterns (Master LED), and group wake-up behavior, see the **[📄 Control Panel Operation Guide](documentation/en/en_control-panel-operation.md)**.
>
> 📘 **User guide for residents:** The **[📄 On-Device User Guide](documentation/en/en_device-user-guide.md)** covers everything needed to operate the unit itself — buttons, mode and level LEDs, Master LED error codes, child lock and troubleshooting.

---

### 🔄 Operating Modes (Programs)

The ventilation system supports 5 operating modes, which can be selected via the physical **Mode button (M)** on the unit, the local web interface, or Home Assistant.

> **Button Sequence:** **Auto → Heat Recovery → Ventilation → Boost Ventilation → Off → Auto...** *(On first commissioning, **Mode 1 (Smart Automatic)** is active; afterwards the device starts in the last selected mode).*

| # | Mode | Panel LEDs (`WRG` / `VEN`) | Operation & Core Function | HA Entity / Selection |
| :-: | :--- | :---: | :--- | :--- |
| **1** | **🤖 Smart Automatic** *(Default)* | 🟢 *(pulses)* / ⚫ | Fully autonomous PID control based on CO2, humidity, and outdoor air conditions | `select.luftermodus` → `Smart-Automatik` |
| **2** | **❄️ Heat Recovery** *(Eco)* | 🟢 / ⚫ | Manual push-pull heat recovery (50s–70s per direction, level-dependent), up to 85% heat recovery (manufacturer figure) | `select.luftermodus` → `Wärmerückgewinnung` |
| **3** | **🌬️ Cross-Ventilation** *(Summer)* | 🟢 / 🟢 | Continuous unidirectional cross-ventilation (Phase A in, Phase B out) for fast air exchange and passive cooling; optional timer | `select.luftermodus` → `Durchlüften` |
| **4** | **💨 Boost Ventilation** | ⚫ / 🟢 | 15 min one-way air renewal followed by a 105 min core regeneration pause | `select.luftermodus` → `Stoßlüftung` |
| **5** | **⭕ Off** *(Monitoring)* | ⚫ / ⚫ | Fans of the room stopped (0 RPM); all climate sensors & web UI remain online for data logging | `select.luftermodus` → `Aus` |

> 📖 **Comprehensive Operating Modes Guide:**  
> For full technical details on the PID control logic, real-world timing examples, enthalpy-based dehumidification, summer cooling hysteresis, and the room-wide Off mode, see the **[📄 Operating Modes & Logic Guide](documentation/en/en_operating-modes.md)**.

---

### 📱 Control via Home Assistant

All functions are fully integrated into Home Assistant. Changes on the panel are synchronized immediately.

#### Available Controls

> Entity IDs are shown without the device prefix — Home Assistant prepends the device name (e.g. `select.wohnzimmer_luftermodus`).

- **Fan**: `fan.ventosync_hrv` — 10-step slider (10 % … 100 %, 0 % = off) matching the 10 levels of the control panel
- **Mode**: `select.luftermodus` — `Smart-Automatik` / `Wärmerückgewinnung` / `Durchlüften` / `Stoßlüftung` / `Aus` (the same values are available as presets on the fan entity)
- **Timer**: `number.durchluften_dauer_min` — duration of `Durchlüften` in minutes (0–120, default: 30; 0 = continuous); afterwards the room returns to `Wärmerückgewinnung`
- **LED Brightness**: `number.maximale_led_helligkeit` ("Maximale LED Helligkeit", 5–100 %, default: 80 %) to limit the maximum panel brightness.
- **CO2 Limit**: `number.smart_automatik_co2_grenzwert` (400–2000 ppm, default: 1000; always active in Smart-Automatik mode)
- **Summer Cooling Threshold**: `number.smart_automatik_sommerkuhlung_schwelle` (18–30 °C, default: 22) — indoor temperature above which Smart-Automatik may switch to the summer bypass; **room-wide** (ESP-NOW protocol v15)
- **Smart Climate Control** *(Configuration)*:
  - `switch.klima_koordination` — Enable HVAC coordination, **room-wide** (default: off)
  - `number.klima_koordination_co2_grenzwert` — Relaxed CO2 target while the AC is active, 800–1500 ppm (default: `1200`)
  - `number.klima_koordination_max_lufterstufe` — Fan level cap while the AC is active, 1–5 (default: `3`)
  - `number.klima_koordination_co2_notfallgrenze` — CO2 emergency override, 1200–2000 ppm (default: `1500`)
  - `sensor.klima_koordination_status` — Current coordinator state (diagnostic)
  - `binary_sensor.klima_aktiv_ha_signal` — AC state last pushed by Home Assistant (diagnostic)
  > The switch and the three threshold sliders are **room-wide**: changing one on any unit is synchronized to all devices of the room via ESP-NOW, so they only have to be set once per room. Home Assistant pushes the AC state with the API action `set_ac_active` to at least one device per room; it is shared room-wide as well. *→ [Setup in 📄 Smart Climate Control](documentation/en/en_smart-climate-control.md#️-home-assistant-setup)*
- **NOx Boost** *(Configuration, SGP41 + SHT45 board)*:
  - `switch.nox_stossluftung` — Enable the NOx boost in Smart-Automatik, **room-wide** (default: off)
  - `number.nox_stossluftung_schwelle` — NOx index that starts the boost, 20–100 (default: `20`, only on devices with the SGP41 board)
- **Automatik-Status**: `sensor.automatik_status` (what the fan does and why), `sensor.automatik_grund` (reason key), `event.luftung_ereignis` (reason changes, NOx aborts)
- **Sensor failure** *(1.1.9, variants with a sensor board)*: `binary_sensor.co2_sensor_storung` (SCD43) / `binary_sensor.voc_sensor_storung` (SGP41)
- **Diagnostics**: Display of RPM, temperature, humidity, and **CO2 content (ppm)**
- **Vacation Mode** *(Configuration)*:
  - `select.urlaubsmodus_betriebsmodus` — Operating mode when vacation is active (default: `Stoßlüftung`)
  - `number.urlaubsmodus_intensitat` — Fan intensity when vacation is active, 1–10 (default: `1`)
  > Both are **room-wide** (ESP-NOW protocol v14) — a change on any device is taken over by the whole room. The **Master** (device ID 1) applies and restores the vacation mode for the room, the other devices take over its mode and level. A helper switched while a device was off takes effect after its restart (since 1.1.8).

👉 **Tip:** A detailed overview of all available Home Assistant entities, including their technical names (`ID`) and functions, can be found in the document **[Entities_Documentation.md](documentation/en/en_home-assistant-entities.md)**. A detailed Home Assistant guide in the style of developers.home-assistant.io — every entity with ranges and scope (room / device), API actions, events, example automations and dashboard cards — is available in **[documentation/ha-docs](documentation/ha-docs/docs/intro.md)** (Docusaurus site, German only).

#### 📊 Fan Speed per Level (VentoMaxx V-Curve)

The original VentoMaxx fan (**ebm-papst 4412 F/2 GLL**) is controlled via a **single PWM signal**. The characteristic curve follows a V-shape (measured via oscilloscope), with 50% PWM marking the standstill:

| | **50 % PWM** | **30 % → 5 % PWM** | **70 % → 95 % PWM** |
| --- | --- | --- | --- |
| **Function** | Fan **STOP** | Direction A (Exhaust / Out) | Direction B (Supply / In) |
| **Speed** | 0 RPM | increases with distance from 50% | increases with distance from 50% |

| Level | Performance | PWM Direction A (Exhaust) | PWM Direction B (Supply) | RPM (approx.) |
| :---: | :---: | :---: | :---: | :---: |
| **OFF** | 0 % | 50.0 % | 50.0 % | 0 |
| **1** | 10 % | 30.0 % | 70.0 % | 420 |
| **2** | 16 % | 28.3 % | 71.7 % | 672 |
| **3** | 23 % | 26.4 % | 73.6 % | 966 |
| **4** | 31 % | 24.2 % | 75.8 % | 1302 |
| **5** | 40 % | 21.7 % | 78.3 % | 1680 |
| **6** | 50 % | 18.9 % | 81.1 % | 2100 |
| **7** | 61 % | 15.8 % | 84.2 % | 2562 |
| **8** | 73 % | 12.5 % | 87.5 % | 3066 |
| **9** | 86 % | 8.9 % | 91.1 % | 3612 |
| **10** | 100 % | 5.0 % | 95.0 % | 4200 |

The RPM range is optimized to allow for finer steps at low levels (Levels 1-6) for even quieter operation, while the power increases more rapidly at higher levels.

> 🌀 **ebm-papst AxiRev 126** (*Lüftertyp*, 1.1.0): own profile from its data sheet (500–4200 rpm, stop at 45–55 %). Level 1 = 38.9 % / 65.2 % (≈ 890 rpm, 17 m³/h), level 10 = 27.4 % / 76.7 % (2310 rpm, ≈ 44 m³/h), evenly spread in between (≈ +11 % per level, 1.1.4); the AxiRev's louder speeds above 2310 rpm are not used. These values include the board calibration (1.1.3): on the VentoSync board the data-sheet characteristic is shifted by about +2 points. Full table: [Fan types](documentation/en/en_hardware-and-wiring.md#fan-types-lüftertyp).
> ⚙️ **Minimum Speed:** Level 1 corresponds to 10% speed (PWM at 50% = stop). In Smart automatic mode (PID), the speed is regulated in discrete steps (Levels 1-10) between "Smart-Automatik Min Lüfterstufe" and "Smart-Automatik Max Lüfterstufe" (`number.smart_automatik_min_lufterstufe` / `…_max_lufterstufe`).
> 🔄 **Software Fan Ramping:** With every change of direction (Heat Recovery) and at the start / end of each Boost Ventilation burst, the system performs a **5-second gentle braking and soft-start ramp**. This protects the motor and minimizes switching noise. The intensity LEDs show the target value in the meantime.

#### Automatic Functions

- **Stealth Mode**: 30 s after the last interaction the mode and level LEDs switch off and the power LED dims to 10 % — this especially prevents disturbing light in bedrooms at night.
- **Filter Change Alarm**: Intelligent predictive maintenance tracking active fan runtime (**>365 operating days / 8,760h**) and calendar aging (**>3 years**) to protect hardware and ensure air hygiene. Includes a one-click reset entity once cleaned or replaced.

> 👉 *For entity details, automation blueprints, and push notification setup in Home Assistant, see [📄 Filter Change Alarm Setup Guide](documentation/en/en_filter-change-alarm-ha-setup.md).*

---

## 🧠 Heat Recovery - How it works

### Fundamental Principle & Overview

VentoSync uses a high-capacity **ceramic regenerator** (regenerative heat accumulator) to retain indoor thermal energy during ventilation:

- **Cyclic Push-Pull Operation**: The fan alternates between exhaust mode (storing thermal energy from outgoing room air into the ceramic core) and supply mode (pre-heating incoming fresh outdoor air) in adaptive **50 s to 70 s per direction** (level-dependent).
- **Synchronized Pair Operation**: Units operating in the same room pair up via **ESP-NOW unicast**. One unit supplies fresh air while the partner unit exhausts stale air, ensuring continuous air exchange without pressure differentials or draft effects.
- **Phase-Aware NTC Temperature Stabilization**: Dedicated indoor and outdoor NTC thermistors employ a C++ phase-lock filter pipeline (`filter_ntc_combined`) with thermal settling delays and seasonal min/max selection to provide accurate room and outdoor temperatures.
- **DIN EN 13141-8 Energy-Based Efficiency**: Unlike basic systems that evaluate instantaneous points in time, VentoSync uses numerical **trapezoidal integration** over full cycles to compute the true thermodynamic heat recovery efficiency ($\eta_{WRG}$ up to ~85%) and calculates the actual **recovered thermal energy in Watt-hours (Wh)** based on calibrated volumetric airflow curves.
- **Supply Air Temperature after Heat Recovery** *(since 0.10.51)*: during the supply phase the indoor NTC measures the air that has just been warmed by the ceramic. Its mean over each phase is published as `sensor.temp_zuluft_nach_wrg` ("Temp. Zuluft (nach WRG)") and shown in the web dashboard next to the outdoor and extract air, including the gain in °C — e.g. 2 °C outside → 18 °C supply air at 21 °C room temperature.

> 👉 *For in-depth mathematical integration models, physical formulas, NTC filter algorithms and multi-unit synchronization diagrams, see [📄 Heat Recovery & Efficiency Guide](documentation/en/en_heat-recovery-and-efficiency.md).*

---

## 🔧 Technical Details & Optimizations

Detailed technical information about sensor optimizations, ESPHome YAML syntax, I²C configuration, and other technical aspects can be found in the separate documentation:

📄 **[Technical-Details-Optimizations_en.md](EasyEDA-Pro/documentation/Technical-Details-Optimizations_en.md)** / **[Smart-Automatik Logic](documentation/en/en_smart-automatic-logic.md)**

This documentation contains:

- ESPHome YAML Syntax Best Practices
- I²C Bus Configuration
- ESP-NOW Communication
- Fan Control (PWM)

> The document dates from the development phase and also covers components that are no longer used (APDS9960, BME680, OLED display); its pins and packet types are outdated. For the current state see the [Hardware, BOM & Wiring Guide](documentation/en/en_hardware-and-wiring.md) and the [ESP-NOW Communication Guide](documentation/en/en_esp-now-communication.md).

---

## 📁 Project Structure

```text
VentoSync/
├── 3D-Print/                  # 3D-printable parts (AxiRev 126 fan adapter: OpenSCAD, STL, views)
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

> 👉 *For complete package breakdowns, C++ helper architectures, code refactoring examples, stability measures, and the system boot diagram, see [📄 Code Architecture & Maintainability Guide](documentation/en/en_code-architecture-and-maintainability.md).*

---

## 🚀 Automated Release & Versioning

Every merge into `master` publishes a firmware release; the version is managed per pull request:

- **One version per PR**: `version.json` is the single source of truth. Each firmware PR bumps it once and adds the matching top entry to `CHANGELOG.md`; pure documentation/tooling PRs carry the label `no-release` instead.
- **Version Guard**: A required PR check (`.github/scripts/check_version.py`) verifies that the version is higher than on `master`, matches the top CHANGELOG entry and that its tag does not exist yet.
- **CI builds**: The firmware variants are listed once in `.github/variants.json`. Pull requests run the unit tests, the device simulation, the dashboard and script tests, a consistency check (variant list, YAML ↔ C++ factory defaults), the YAML validation of all variants and the firmware builds of `ventosync-full` and `ventosync-v2-sgp41`; after the merge all 11 variants (incl. the generated MQTT variant) are built.
- **Release**: The merge creates the GitHub release `v<version>` with `.ota.bin` / `.factory.bin` and an OTA manifest per variant; the release notes are the top CHANGELOG section. An existing tag is never overwritten.
- **OTA & transparency**: Devices find updates via their variant manifest (`update.firmware_update`); the version is shown in Home Assistant (`sensor.projektversion`) and on the local web dashboard.
- **Local builds**: `version_bump.py` only bumps the version for local builds (`esphome compile`, `upload_all.sh`) — such bumps are never committed.

---

## 🙏 Acknowledgements / Credits

A special thank you goes to **[patrickcollins12](https://github.com/patrickcollins12)** for his excellent project **[ESPHome Fan Controller](https://github.com/patrickcollins12/esphome-fan-controller)**. His implementation and explanations for using the [ESPHome PID Climate](https://esphome.io/components/climate/pid/) module for quiet, stepless PWM fan controls served as significant inspiration and basis for the CO2 and humidity automation in this project.

---

## ⚠️ Safety Instructions

> [!CAUTION]
> **230V AC Mains Hazard:** While the VentoSync control logic and fan circuit operate in the safe low-voltage range (12V / 3.3V DC), the internal power supply connects directly to **230V AC mains electricity**.
>
> Always isolate and de-energize the circuit breaker before opening the unit housing. Installation and mains wiring **MUST strictly be carried out by a qualified electrician** in accordance with local safety standards and national electrical regulations.
>
> *Please review the specific installation warnings in the [PCB Mounting Section](#-pcb-mounting--fan-wiring) and the [Hardware & Wiring Guide](documentation/en/en_hardware-and-wiring.md).*

---

## ⚖️ Legal Disclaimer

This project is an independent open-source development. It is **not** affiliated with, endorsed by, or associated with **VentoMaxx GmbH**. The use of the trade name "VentoMaxx" is for identification and compatibility description purposes only.

While every effort has been made to ensure the safety and functionality of this firmware and the corresponding PCB design, the end-user assumes all responsibility for installation, wiring, and usage. Modifying your ventilation unit may void your warranty and should only be performed by qualified individuals.

---

## 🤝 Contributing & Security

Bug reports, measurements from real devices and pull requests are welcome — please use the issue forms and read [CONTRIBUTING.md](CONTRIBUTING.md) first. Report security issues privately as described in [SECURITY.md](SECURITY.md), never as a public issue.

---

## 📜 License

This project is licensed under the [GNU General Public License v3.0 (GPLv3)](LICENSE).
Feel free to fork & improve!

---

**Made with ❤️ and ESPHome**
