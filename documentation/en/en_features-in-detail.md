# ✨ Features in Detail

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_features-in-detail.md)

Every VentoSync feature at length: operating modes, sensors, regulation, power consumption, integration and heat recovery. For the quick overview see the [README](../../Readme.md).

## 📑 Contents

- [🚀 Summary & Overview](#-summary--overview)
- [⚙️ Intelligent Operating Modes](#️-intelligent-operating-modes)
- [🛡️ Precision Sensors & Monitoring](#️-precision-sensors--monitoring)
- [⚡ Extremely Low Power Consumption](#-extremely-low-power-consumption)
- [🖥️ Native On-Device Control](#️-native-on-device-control)
- [🏠 Home Assistant Integration](#-home-assistant-integration)
- [📊 VentoSync Dashboard - Local Web Dashboard](#-ventosync-dashboard---local-web-dashboard)
- [📡 ESP-NOW: Wireless Autonomy](#-esp-now-wireless-autonomy)
- [🧠 Heat Recovery - How it works](#-heat-recovery---how-it-works)
  - [Fundamental Principle & Overview](#fundamental-principle--overview)
- [Motivation](#motivation)

---

## 🚀 Summary & Overview

This open-source project offers a professional, decentralized heat recovery ventilation (HRV) control system based on ESPHome. It replaces the control system of the VentoMaxx V-WRG series using a custom developed printed circuit board (PCB) based on an ESP32-C6 microcontroller, controlling the reversible 12V fan for heat recovery.
It optionally monitors air quality with one of two plug-in Sensirion sensor boards: the **SCD43 board** measures real CO2, humidity and temperature – ideal for living rooms, bedrooms and offices, where people are the main source – while the **SGP41 + SHT45 board** measures VOC and NOx (nitrogen oxides), humidity and temperature – made for kitchens and rooms with a fireplace or other combustion appliances, where cooking fumes and combustion gases spoil the air while CO2 stays low; a NOx event (e.g. a gas hob) can trigger a room-wide boost. VentoSync calculates the effective heat recovery, explains in Home Assistant what the ventilation is doing and why, and uses the **original VentoMaxx control panel** for seamless integration and intuitive operation.
Furthermore, a mmWave radar sensor for presence detection can be optionally integrated and mounted invisibly behind the front cover of the ventilation unit.
Communication between individual ventilation units takes place via the stable ESP-NOW protocol, so no Wi-Fi or power line communication is required.

> 💡 **Compatibility:** The control system works in principle for any decentralized residential ventilation which works with a reversible 12V fan (3-PIN or 4-PIN PWM). However, it was **specifically developed as a replacement for the VentoMaxx V-WRG series**. The hardware (PCB layout/size and control panel) is therefore explicitly optimized for the VentoMaxx V-WRG series and needs to be adapted for other manufacturers. The PCB is designed to fit exactly into the housing of the VentoMaxx V-WRG series and uses the existing mounting points.
>
> Attention: This solution is not compatible with the VentoMaxx ZR-WRG series, as it uses a central control unit! Adaption to the ZR-WRG series is possible, but currently not implemented.

---

## ⚙️ Intelligent Operating Modes

All devices in a room find each other automatically upon startup or room change via **dynamic ESP-NOW discovery** and subsequently communicate efficiently via unicast. After a restart every device, including the Master, takes over the state of the running room (Master since 1.1.7).

- 🤖 **Smart automatic**: Fully automatic control for maximum comfort and efficiency. Standard operation in heat recovery (push-pull) with dynamic PID-based adjustment to CO2 (SCD43 board) or the VOC index (SGP41 + SHT45 board, as CO2 equivalent) and humidity, taking outdoor air conditions into account. With the SGP41 board an optional **NOx boost** reacts to gas hobs and fireplaces (and aborts itself if the NOx comes from outside). In summer, cross-ventilation for passive nightly cooling is automatically activated when it is at least 1.5 °C cooler outside than inside and the room is above the threshold (default 22 °C; needs `binary_sensor.sommerbetrieb` from Home Assistant). CO2 and humidity regulation work **room-wide**: every unit shares the demand of its own sensors, and the room follows the **highest demand** (Room-wide Demand Fusion). This means even devices without local sensors adjust their ventilation intensity correctly when another unit in the room detects high CO2 or humidity. The Level button (or the HA slider) temporarily **overrides** the automatic room-wide (30–300 min), and `Automatik-Status` in Home Assistant always shows what the automatic is doing and why. *→ [Full details and timing examples in 📄 Operating-Modes.md](en_operating-modes.md)*
- 🔄 **Efficient Heat Recovery**: Cyclic, bidirectional operation (push-pull) to maximize energy efficiency. While automatic CO2 and humidity control are inactive in manual mode, radar presence detected anywhere in the room can shift the fan level of all devices by a configurable offset (-5 … +5).
- 💨 **Cross-Ventilation (Summer Mode)**: Constant airflow without changing direction (Phase-A units blow in, Phase-B units blow out simultaneously to create an effective cross-draft for passive night cooling). With a timer (then back to the previous mode) or as continuous operation (duration `0`).
- 🚀 **Boost Ventilation**: Burst ventilation for quick air exchange. The device ventilates for 15 minutes **in one direction** (Phase A in, Phase B out) with the **manually selected intensity** and then pauses for 105 minutes to effectively remove moisture and regenerate the ceramic heat exchanger. The cycle then repeats; every second burst inverts the direction. All devices of a room follow the Master's schedule.
- ❄️ **Frost protection** *(1.3.0)*: below 2 °C outdoors the units swap their direction in pairs every 15 minutes during cross-ventilation (every 8 minutes below −10 °C), so that the ceramic core does not freeze; boost ventilation is shortened to 5 minutes below −10 °C. Home Assistant and the web dashboard show a notice. *→ [Details](en_comfort-and-safety-features.md#️-frost-protection)*
- 🌡️ **Off (Monitoring Mode)**: The fans of the whole room are switched off (0 RPM) but all sensors (CO2 / VOC / NOx, temperature, humidity, radar), Wi-Fi and the web dashboard remain fully active to ensure gap-less measurement data in Home Assistant. Switching on again on any device (Power button, HA, dashboard) restores the last active mode for the whole room.

---

## 🛡️ Precision Sensors & Monitoring

- 🌡️ **Air Quality & Climate Data — modular sensor boards**: Two plug-in Sensirion boards fit the same header (H2) of the main board; each room gets the one that matches its air:
  - ✅ **SCD43 board** (living room, bedroom, office): [Sensirion SCD43](https://sensirion.com/de/produkte/katalog/SCD43) with **photoacoustic sensing** for real CO2 (400–5000 ppm) instead of calculated equivalents, plus temperature and humidity. Datasheet of the SCD4x family (v1.7): `EasyEDA-Pro/components/SCD4x-Sensirion.pdf`
  - ✅ **SGP41 + SHT45 board** (kitchen, rooms with fireplace / combustion appliances): Sensirion **SGP41** VOC and **NOx** index (cooking fumes, odours, gas hob, fireplace) and **SHT45** temperature/humidity (±1 % rH / ±0.1 °C, thermally decoupled from the SGP41 and used for its humidity compensation). The VOC index drives the automatic as a CO2 equivalent; the NOx index drives the optional NOx boost.
  - 🛡️ **Sensor failure detection**: if a board stops answering, its values turn "unavailable" after 2 minutes, so the regulation never runs on frozen values. Since 1.1.9 a failed CO2 or VOC sensor is also reported in the Automatik-Status and as a problem sensor in Home Assistant.
  - ⚠️ **Note:** The SCD43 board (v1.0) is in operation since VentoSync 1.0; the SGP41 + SHT45 board (v1.0) is supported by the firmware. Flash the firmware variant that matches the fitted sensors — `ventosync_scd43_only.yaml` / `ventosync_v2_scd43_only.yaml` for the SCD43 board, `ventosync_sgp41.yaml` / `ventosync_v2_sgp41.yaml` for the SGP41 + SHT45 board (see [Configuration & Compilation](en_build-from-source.md#️-configuration--compilation)).
  - 🏔️ **Air Pressure Measurement & Hardware Protection via BMP390 / BMP388**: The high-precision barometer sensor [Bosch BMP390](https://www.bosch-sensortec.com/en/products/environmental-sensors/pressure-sensors/pressure-sensors-bmp390.html) (PCB v1; PCB v2 carries the pin- and driver-compatible BMP388, because the BMP390 was not available at JLCPCB) not only provides local weather data and barometric compensation for the SCD43 but also acts as a **safety guard for the Traco power supply**:
    - **Automatic Derating Management**: Monitoring the internal temperature in the housing of the ventilation unit to comply with Traco specifications.
    - **Emergency Shutdown**: At critical temperatures (>60°C), a safety protocol starts (fan stop for at least 60 min, until the board has cooled below 48°C) to protect the hardware from overheating and sends a corresponding warning to Home Assistant.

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

    > **Requirement:** the outdoor humidity comes from Home Assistant (`sensor.outdoor_humidity`, [setup](en_humidity-management.md)). Without a valid value the humidity demand stays inactive.

    If the indoor or outdoor temperature is unavailable, the system falls back to a simple relative humidity comparison as a safety net. See [📄 Automatic-Mode-Logic.md](en_smart-automatic-logic.md) for full technical details.

- 📊 **Optimized VentoMaxx Ventilation Curve**: Based on the physical parameters of the original hardware (50% PWM = stop zone), the curve has been optimized with finer granularity in the lower levels (Levels 1-6) to ensure even more discreet acoustic operation.
- 🌀 **Selectable fan type** *(1.1.0)*: besides the original fan, the fully reversible **ebm-papst AxiRev 126** is supported (setting *Lüftertyp* in HA, the web dashboard and the setup wizard). Its own level profile spreads the 10 levels evenly from 893 rpm (17 m³/h, as the original's level 1) to 2310 rpm (≈ 44 m³/h, about the original's maximum); its louder speeds above are not used (1.1.4). Its PWM values are calibrated to the VentoSync board (1.1.3), so supply and extract run at the same speed; *Lüfter Drehzahl* always shows the measured value. See [Fan types](en_hardware-and-wiring.md#fan-types-lüftertyp).
- 🪟 **Window Guard**: Automatic room-wide ventilation pause with 5s delay, auto-resume, visual Master LED feedback, and individual bypass switches. Home Assistant pushes the window state with the API action `set_window_open` to any device of the room; it is shared room-wide via ESP-NOW.
  > 👉 *Setup guide & behavior details: [📄 Window Guard Setup Guide](en_window-guard-ha-setup.md).*
- ❄️🔥 **Smart Climate Control (HVAC Coordination)**: While the room air conditioner is active, `Smart-Automatik` throttles to a CO2-only loop (relaxed 1200 ppm target, fan cap Level 3, enforced heat recovery) so the ventilation stops importing hot outdoor air. CO2 emergency (1500 ppm) and mold guard (70 % rH) restore full regulation automatically; AC release is debounced (120 s).
  > 👉 *Concept, state machine & HA template sensor: [📄 Smart Climate Control](en_smart-climate-control.md).*
- 🔥 **NOx Boost (SGP41 + SHT45 board)**: in Smart-Automatik a NOx event (gas hob, fireplace) raises the room's fan to the automatic maximum for a limited time (threshold 20–100 adjustable in HA, 10 min hold, max. 60 min). If the NOx does not fall while outdoor air is blown in, it comes from outside and the boost is aborted immediately. Room-wide switch `NOx-Stoßlüftung`, off by default.
- 💨 **CO2 Intensive Ventilation** *(1.4.0)*: if the CO2 stays above the start value (default 1200 ppm) for 15 minutes in Smart-Automatik despite a high fan level, the whole room ventilates in one direction without heat recovery until the target (800 ppm) or the maximum duration (60 min) is reached. All three values can be set in Home Assistant and on the web dashboard. *→ [Details](en_smart-automatic-logic.md#10-co2-intensive-ventilation-since-140)*
- 🌙 **Night Mode** (`Nachtbetrieb`, *1.8.0*): between two adjustable times Smart-Automatik runs at most at a chosen level (default 3, off by default), so that it stays quiet at night. From 2000 ppm CO2 it may ventilate more again. *→ [Details](en_smart-automatic-logic.md#11-night-mode-nachtbetrieb-since-180)*
- 💬 **Automatik-Status & HA event**: `sensor.automatik_status` explains what the fan does and why (e.g. `CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5`, `NOx-Stoßlüftung: Index 85 → Stufe 7`); `sensor.automatik_grund` gives the reason as a key and the event entity `Lüftung Ereignis` fires on every (stable) reason change and on NOx aborts — ready for HA automations.
  > 👉 *Details: [📄 Smart automatic Mode – sections 8 and 9](en_smart-automatic-logic.md#8-nox-boost-sgp41--sht45-board-since-01038).*

- 🌟 **Advanced Comfort & Protection Features**:
  - 📈 **Phase Continuity & Soft Start**: Proportional cycle scaling during speed changes and smooth speed transitions (~10 % of full speed per second, direction changes always through standstill) for minimal wear and quiet operation.
  - 🔄 **Real-Time Diagnostics**: Plain-text airflow direction (*Supply Air*, *Exhaust Air*, *Standstill*) and fan speed (original fan: calculated, 4200 RPM @ 100%; AxiRev 126: measured by the tacho).
  - 🚨 **Fan Monitoring** *(1.6.0, AxiRev 126)*: reports a blocked, broken or far too slow fan by push message, in Home Assistant and on the web dashboard. *→ [Details](en_comfort-and-safety-features.md#-fan-monitoring-axirev-126)*
  - 🔔 **Sensor Failure & Humidity Warning** *(1.6.0, with a sensor board)*: push message with a tip when a sensor stops delivering values or the air is too humid for more than 2 hours. *→ [Details](en_comfort-and-safety-features.md#-sensor-failure--humidity-warning)*
  - 🌴 **Vacation Mode**: Automated energy-saving mode with configurable presets during extended absences.
  - 🔒 **Child Protection Mode**: Locks physical panel buttons via Home Assistant or holding the Mode button for 5s with LED feedback.
  > 👉 *For complete details, entities & configuration, see [📄 Comfort & Safety Features](en_comfort-and-safety-features.md).*  

---

## ⚡ Extremely Low Power Consumption

The VentoMaxx system with this ESPHome control works outstandingly efficiently. By using a high-quality Traco power supply and precision PWM control of the ebm-papst motor, the real power (measured at 230V) is in a range that is significantly lower than many commercial systems:

- **Level 1 (Base Ventilation):** ~2.7 - 2.9 Watts *(approx. €7.36 / year)*
- **Level 5 (Increased Load):** ~3.2 - 3.7 Watts *(approx. €9.10 / year)*
- **Level 10 (Maximum Power):** ~5.0 - 6.0 Watts *(approx. €15.75 / year, calculated at the upper 6.0 W bound)*

Even with 24/7 continuous operation at the *absolute maximum level (10)*, the nominal electricity costs (at €0.30/kWh) amount to only around 15 euros per year. In the most frequently used Smart automatic mode (values fluctuate between level 1 and 3 most of the time), the real operating costs are extremely economical at **approx. 7 to 8.50 euros per year** for the entire unit.

> **Note**: This is not a 100% accurate laboratory measurement. I determined these values using a Shelly 1PM mini.

*Particularly noteworthy: These measurements include the continuous operation of all installed components – including the ESP32 control (Wi-Fi/ESP-NOW), the climate and CO2 sensors, as well as the continuously measuring mmWave radar presence sensor!*

---

## 🖥️ Native On-Device Control

The original 9-LED / 3-button control panel of the VentoMaxx V-WRG-1 is fully preserved and upgraded with 10 ventilation levels, real-time group wake-up synchronization, and ambient auto-dimming.

![Operation at the Ventilation Device](../../images/Ventomax%20V-WRG-1/PXL_20260128_232625674.jpg)

> 👉 *For quick button actions, see [On-Device Control Panel](en_control-and-settings.md#️-on-device-control-panel-ventomaxx-style) or read the full [📄 Control Panel Operation Guide](en_control-panel-operation.md).*
>
> 📘 *For end users: the [📄 On-Device User Guide](en_device-user-guide.md) explains buttons, LEDs and all blink/error codes without any technical background.*

---

## 🏠 Home Assistant Integration

**Full Home Assistant Integration**: Native **ESPHome Native API** support for high-performance, real-time monitoring and control. Unlike traditional MQTT, the Native API uses highly optimized protocol buffers for minimal latency and footprint.

- **Instant Synchronization**: State changes are pushed instantly with up to 10x smaller message sizes than MQTT.
- **Zero-Configuration**: Automatic discovery in Home Assistant—no manual entity setup or MQTT broker required.
- **Encrypted & Secure**: End-to-end encrypted communication with Home Assistant (ESPHome Native API encryption based on the Noise Protocol); Home Assistant sets an own key per device, nothing to type in (since 1.2.0).

**Hybrid Integration Philosophy**: While the **primary focus** of VentoSync is a deep and seamless integration into **Home Assistant**, the project also offers a powerful alternative. Through the built-in **Local Web Dashboard**, the system can be used as a **fully functional standalone solution**. This allows users to enjoy automated CO2/VOC ventilation, all manual modes, the settings (except the LED brightness) and the sensor diagnostics without ever needing to set up or maintain a Home Assistant instance. Only functions that need data from Home Assistant stay inactive without it: humidity control (outdoor humidity `sensor.outdoor_humidity`), summer cooling (`binary_sensor.sommerbetrieb`), Window Guard, Smart Climate Control and the vacation mode trigger.

> 🔌 **MQTT for external systems**: VentoSync optionally supports MQTT publishing for integration with Node-RED, openHAB, ioBroker, and other MQTT-based platforms — without affecting the native Home Assistant integration. See the [📄 MQTT Integration Guide](en_mqtt-integration.md) for setup instructions.

> 📶 **Bluetooth proxy (experimental)**: The variant `ventosync_nosensor_btproxy.yaml` turns the unit into a Home Assistant [Bluetooth proxy](https://esphome.io/components/bluetooth_proxy/) for BLE devices in the room. It is off by default and switched per device in Home Assistant or the web dashboard. Because the Bluetooth stack adds ~610 KB and the 4 MB flash is otherwise too small, the variant uses its own partition table — the first installation needs a **USB flash** and the device configuration is reset. Background, measurements and limits: [📄 Bluetooth Proxy Guide](en_bluetooth-proxy.md).

---

## 📊 VentoSync Dashboard - Local Web Dashboard

You do not need a smart home server to use VentoSync: Each ventilation unit hosts its own built-in web page that you can open directly in any web browser on your smartphone, tablet, or PC — allowing you to monitor air quality live, change ventilation modes, and adjust settings without installing any apps or extra software. Since 0.10.49 the device keeps a **24 h history** (5-minute averages of CO2, climate, fan level, demand and heat recovery, with min / mean / max), pushes live values via Server-Sent Events, shows when the connection is lost, confirms every change and links to the dashboards of the other devices in the room. The *Einstellungen* card is collapsed by default (since 1.0.0), so the status is what you see first. Since 1.0.3 air quality has two tiles: what this device measures and the room values the Smart-Automatik works with. Since 1.5.0 the page shows the room with an **animated air flow**, keeps an **event log** and downloads the readings of the last 24 hours as an **Excel file**.

<p align="center">
  <img src="../screenshots/wrg-dashboard1.png" alt="WRG Dashboard: room view with air flow and key figures" width="48%" />
  &nbsp;
  <img src="../screenshots/wrg-dashboard2.png" alt="WRG Dashboard: devices in the room, event log and 24 h history" width="48%" />
</p>

Since 1.9.0 the **[comfort wizard](en_comfort-wizard.md)** explains all extended settings step by step, with pictures that follow the chosen values. Since 1.10.0 the settings of a device can be saved as a file, and since 1.11.0 they can be [transferred directly to other devices and whole rooms](en_local-web-dashboard.md#-transferring-the-settings-1100).

> 👉 *The dashboard is the device's web page at `http://<device-ip>/` (since 0.10.55 it replaces the native ESPHome page; the "Visit" link in Home Assistant opens it). The page is fully styled without internet access, e.g. in the fallback hotspot (since 0.10.57); only the charts need internet (Chart.js, a fixed version checked by its integrity hash since 1.1.6). For all dashboard features and the ESP-NOW live visualization, see [📄 Local Web Dashboard Guide](en_local-web-dashboard.md).*

---

## 📡 ESP-NOW: Wireless Autonomy

VentoSync devices communicate directly with each other using [ESP-NOW](https://esphome.io/components/espnow.html) — a fast, connectionless 2.4 GHz radio protocol developed by Espressif.

I deliberately chose **not** to use powerline communication (PLC / data transmission over the 230V mains) as used in the original VentoMaxx systems: Powerline communication in residential environments is often prone to electrical noise and phase-coupling issues, while standard Wi-Fi depends heavily on external router availability. **ESP-NOW** represents the ideal, modern solution — an extremely reliable, ultra-fast, and direct device-to-device radio link that operates completely independently of your home Wi-Fi network and requires zero physical control cables.

<p align="center">
  <img src="../../EasyEDA-Pro/PCB%20mounting/PCB-ANT-in-Gehäuse.jpg" alt="External Antenna in Housing" width="500" />
</p>

> 👉 *For complete protocol details (v19, authenticated frames), dynamic room discovery, unicast architecture, and antenna optimization, see [📄 ESP-NOW Communication Guide](en_esp-now-communication.md).*

---

## 🧠 Heat Recovery - How it works

### Fundamental Principle & Overview

VentoSync uses a high-capacity **ceramic regenerator** (regenerative heat accumulator) to retain indoor thermal energy during ventilation:

- **Cyclic Push-Pull Operation**: The fan alternates between exhaust mode (storing thermal energy from outgoing room air into the ceramic core) and supply mode (pre-heating incoming fresh outdoor air) in adaptive **50 s to 70 s per direction** (level-dependent).
- **Synchronized Pair Operation**: Units operating in the same room pair up via **ESP-NOW unicast**. One unit supplies fresh air while the partner unit exhausts stale air, ensuring continuous air exchange without pressure differentials or draft effects.
- **Phase-Aware NTC Temperature Stabilization**: Dedicated indoor and outdoor NTC thermistors employ a C++ phase-lock filter pipeline (`filter_ntc_combined`) with thermal settling delays and seasonal min/max selection to provide accurate room and outdoor temperatures.
- **DIN EN 13141-8 Energy-Based Efficiency**: Unlike basic systems that evaluate instantaneous points in time, VentoSync uses numerical **trapezoidal integration** over full cycles to compute the true thermodynamic heat recovery efficiency ($\eta_{WRG}$ up to ~85%) and calculates the actual **recovered thermal energy in Watt-hours (Wh)** based on calibrated volumetric airflow curves.
- **Supply Air Temperature after Heat Recovery** *(since 0.10.51)*: during the supply phase the indoor NTC measures the air that has just been warmed by the ceramic. Its mean over each phase is published as `sensor.temp_zuluft_nach_wrg` ("Temp. Zuluft (nach WRG)") and shown in the web dashboard next to the outdoor and extract air, including the gain in °C — e.g. 2 °C outside → 18 °C supply air at 21 °C room temperature.

> 👉 *For in-depth mathematical integration models, physical formulas, NTC filter algorithms and multi-unit synchronization diagrams, see [📄 Heat Recovery & Efficiency Guide](en_heat-recovery-and-efficiency.md).*

---

## Motivation

Many years ago, as part of a house renovation, I installed the V-WRG decentralized residential ventilation from Ventomaxx (10 units) and was very satisfied with it. However, the proprietary control and the lack of integration into my smart home system always bothered me. Therefore, I decided to develop my own circuit board (PCB) including control software based on ESPHome, as there was no ready-made solution. This solution is open source and is intended to help other users who are in the same situation as I was.
For air-quality control I developed two small plug-in sensor boards that fit the same header (H2) of the main board, so every room gets the sensor that matches its air (both v1.0; the SCD43 board is in operation since VentoSync 1.0). In living rooms, bedrooms and offices the **SCD43 board** (Sensirion SCD43) measures the real CO2 concentration exhaled by people and controls the ventilation intensity according to the presets (using modern PID control). In the kitchen and in rooms with a fireplace or other combustion appliances the **SGP41 + SHT45 board** takes over: it detects cooking fumes and odours (VOC) as well as combustion gases (NOx, e.g. from a gas hob) — pollution that CO2 alone does not show — and can start a room-wide NOx boost that aborts itself if the NOx turns out to come from outside. All code comments and internal documentation have been switched to English for better international maintainability, while the user interface remains in German (at least for now).
Since the ventilation units in the various rooms are usually in a very central position, I also use them directly for presence detection via a radar sensor, which can be mounted invisibly hidden behind the cover of the ventilation unit. The presence detection adjusts the ventilation intensity in the manual modes (room-wide offset) and can also be used in Home Assistant for any other automation. Home Assistant also always shows what the ventilation is doing and why (`Automatik-Status`), and fires events for automations.
According to my research, the range of functionality of this project goes beyond everything currently found on the ventilation unit market!
If you own a VentoMaxx V-WRG system, you are in luck: you can easily upgrade your system and boost it with advanced, 21st-century smart features!
