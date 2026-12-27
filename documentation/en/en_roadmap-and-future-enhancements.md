# 🗺️ Roadmap & Future Enhancements

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_roadmap-and-future-enhancements.md)


This document outlines planned features, architectural concepts, and upcoming hardware/software enhancements for **VentoSync**.

---

## 📑 Planned Enhancements Overview

- [🎛️ Intuitive Group Control & Visual Single-Tile Management](#️-intuitive-group-control--visual-single-tile-management)
- [🌙 Intelligent Night & Silent Sleep Mode](#-intelligent-night--silent-sleep-mode)
- [🏠 Away-From-Home Mode & Short-Term Absence Logic](#-away-from-home-mode--short-term-absence-logic)
- [❄️ Frost Protection Automation](#️-frost-protection-automation)
- [💨 CO2 Rescue: Cross-Ventilation Instead of Maximum Level](#-co2-rescue-cross-ventilation-instead-of-maximum-level)
- [📅 Self-Sufficient On-Device Weekly Schedules](#-self-sufficient-on-device-weekly-schedules)
- [🔔 Advanced Alarm & Filter Notification System](#-advanced-alarm--filter-notification-system)
- [🔄 Closed-Loop Speed & RPM Monitoring](#-closed-loop-speed--rpm-monitoring)
- [🌬️ Aerodynamic Reverse Compensation](#️-aerodynamic-reverse-compensation)
- [🧠 AI-Powered Predictive Ventilation Control](#-ai-powered-predictive-ventilation-control)
- [🔌 Hardware Expansion & Industrial Smart Home Gateways](#-hardware-expansion--industrial-smart-home-gateways)
- [❄️🔥 Smart Climate Control — HVAC Coordination](#️-smart-climate-control--hvac-coordination)

---

## 🎛️ Intuitive Group Control & Visual Single-Tile Management

* **Group-Controller Concept**: Using ESP-NOW, multiple paired ventilation units in the same room can be combined into a single unified entity in Home Assistant (e.g., using Mushroom Cards or custom Lovelace cards).
* **Benefits**: Massive reduction in Wi-Fi traffic, simplified UI for family members (high WAF - wife acceptance factor), and synchronized state feedback.
* *Detailed YAML examples and concepts can be explored in the [ha_integration_example/](../../ha_integration_example/) directory.*

---

## 🌙 Intelligent Night & Silent Sleep Mode

* **Ambient Light Sensor Integration**: Automatic activation of a "Whisper-Quiet" low-RPM profile when room darkness is detected via an external hardware twilight sensor (LDR or BH1750 I2C sensor).
* **Silent Sleep Mode via mmWave**: Utilizing mmWave radar micro-movement tracking (breathing detection) to switch to the lowest speed level and extend direction-reversal intervals, virtually eliminating mechanical commutation and airflow sounds during sleep.
* **CO2 Safeguard**: Ensures air quality stays within healthy boundaries even in ultra-quiet night mode.

---

## 🏠 Away-From-Home Mode & Short-Term Absence Logic

> 🔶 **Partly implemented:** the room-wide [vacation mode](en_vacation-mode-ha-setup.md) switches all units to a preset mode and level through a Home Assistant helper, which a geofencing or alarm automation can set. The radar-based reduction is still open.

* **Home Assistant Geofencing / Alarm Integration**: When Home Assistant signals that all residents have left (via GPS geofencing or alarm arming), all units switch to a minimal hygienic base-ventilation level to conserve maximum energy.
* **Radar-Based Short-Term Absence Reduction**: Automatic down-throttling when a room is temporarily unoccupied, ramping back up instantly upon entry.

---

## ❄️ Frost Protection Automation

> 🔶 **Partly implemented (1.3.0):** the [Frost Protection](en_comfort-and-safety-features.md#️-frost-protection) covers one-way operation: in `Durchlüften` the units swap their direction in pairs below 2 °C, and `Stoßlüftung` is shortened below −10 °C. Home Assistant and the web dashboard show a notice.

* **Still open – heat recovery in severe frost**: there the constant reversal protects the unit, as in the original. Whether very low temperatures need longer extract phases has to be measured in real frost.
* **Still open – units without NTCs** (`nosensor` variants): they would only know the outdoor temperature if Home Assistant provided it.

---

## 💨 CO2 Rescue: Cross-Ventilation Instead of Maximum Level

> 💡 **Idea — not implemented yet.**

* **Problem**: In `Smart-Automatik` the CO2 PID raises the fan level step by step. If the CO2 value still does not fall (many people in the room, small room, only one pair of units), the fans end up running loud at the maximum level for a long time without reaching a healthy value.
* **Idea**: If CO2 regulation in `Smart-Automatik` cannot lower the CO2 value sufficiently, the alternating heat recovery is suspended and the room switches to **cross-ventilation** (`Durchlüften`, continuous one-way airflow: one unit blows in, its partner blows out). Lowering CO2 to a healthy value takes priority over heat recovery — the energy loss is accepted for this limited time, and the fans no longer have to hum at the highest level forever.
* **Possible trigger**: CO2 above the setpoint while the automatic already runs at its maximum level (`automatik_max_luefterstufe`) for a configurable time (e.g. 15–20 min) **and** the CO2 trend does not fall noticeably.
* **Possible exit**: back to heat recovery once CO2 has dropped clearly below the setpoint (hysteresis, e.g. the HVAC emergency pattern 1500 → 1200 ppm) or after a maximum duration; the fan level then ramps down again as usual.
* **Points to clarify**:
  * Room-wide decision by the Master (like the summer bypass, which already runs `Smart-Automatik` on top of `MODE_VENTILATION`), so push-pull pairs always blow in opposite directions.
  * Whether cross-ventilation actually achieves a higher air exchange — or the same exchange at a lower, quieter level — than alternating operation (no reversal ramps, no pendulum air in the regenerator); to be verified by measurement.
  * Cold-weather limit: no or a time-limited rescue at very low outdoor temperatures (cold draught, frost on the incoming side), interplay with the frost protection (since 1.3.0).
  * Interplay with the HVAC coordination (enforced heat recovery while the AC runs), the summer bypass and the level override.
  * Its own reason in the Automatik-Status / event entity, so the switch is visible in Home Assistant.


---

## 📅 Self-Sufficient On-Device Weekly Schedules

* **Autonomous ESP32 Time Engine**: Native schedule execution running directly on the ESP32 (via SNTP time sync) to maintain time-based profiles even if the central smart home server or Wi-Fi network is offline.
* **Collision Protection**: Smart priority logic to ensure native on-device schedules harmonize with Home Assistant automations.

---

## 🔔 Advanced Alarm & Filter Notification System

> 🔶 **Partly implemented:** the filter alarm (> 365 operating days or > 3 years, [push notification via HA](en_filter-change-alarm-ha-setup.md)), the over-temperature notification, and Master LED blink codes for peer loss, Wi-Fi loss, over-temperature and window lock. A sensor failure is shown since 1.1.9 in the Automatik-Status and by the problem sensors `binary_sensor.co2_sensor_storung` / `binary_sensor.voc_sensor_storung` in HA; a ready-made push notification or blink code for it is still missing. Since 1.3.0 the frost protection is reported by the Automatik-Status and `event.luftung_ereignis` (`frostschutz`). A humidity alert is still open.

* **Multi-Channel Alerts**: Visual blink codes on the Master LED combined with Home Assistant push notifications for events such as critical indoor humidity (>75% rH), frost alerts, sensor failures, or filter cleaning maintenance cycles (based on fan runtime hours).

---

## 🔄 Closed-Loop Speed & RPM Monitoring

> 🔶 **Partly implemented:** the tacho measurement works since 1.1.1 with the fan type AxiRev 126 (`Lüfter Drehzahl`). There is currently no closed loop: the tacho correction of 1.1.1 / 1.1.2 was replaced by a fixed board calibration in 1.1.3.

* **Tachometer Pulse Feedback**: Continuous real-time measurement of actual motor RPM via GPIO20 pulse counter on 4-PIN PWM fans (e.g. AxiRev).
* **Constant Volume Flow**: Automatic PWM trim compensation when filters become dirty or backpressure increases due to strong outdoor wind gusts.

---

## 🌬️ Aerodynamic Reverse Compensation

* **Asymmetric Fan Efficiency**: Standard axial fans (like the ebm-papst 4412 F/2 GLL) are aerodynamically optimized for a single direction of airflow. When reversing the rotation for heat recovery exhaust, volumetric efficiency drops significantly (typically 30-50% loss) due to blade profile camber and strut blockages.
* **Software-Based Flow Balancing**: Introduction of a configurable `REVERSE_COMPENSATION_FACTOR` in the PWM calculation to automatically run the fan at a proportionally higher speed during the reverse cycle. This guarantees balanced airflow ($V_{in} \approx V_{out}$), which is critical for maximizing the thermal efficiency of the ceramic regenerator core and preventing room over/underpressure.

---

## 🧠 AI-Powered Predictive Ventilation Control

* **Proactive Adaptation**: Machine learning models and weather forecast integrations to pre-ventilate spaces before high humidity or heatwaves set in.
* **Occupancy Estimation & Person Counting**: Estimating the number of occupants via mmWave multi-target tracking to dynamically calculate required CFM / m³ airflow rates.
* *For technical architecture, see [📄 AI-Powered Ventilation Control](en_ai-powered-ventilation-control.md).*

---

## 🔌 Hardware Expansion & Industrial Smart Home Gateways

> 🔶 **Partly implemented:** the SGP41 + SHT45 board is supported since 0.10.36 as an alternative to the SCD43 board (VOC as CO2 equivalent, NOx boost since 0.10.38). Combining both boards in one device is still open.

* **Mixed-Air IAQ Logic (CO2 + VOC)**: Combining Sensirion SGP41 VOC/NOx measurements with SCD4x CO2 data for an all-encompassing Indoor Air Quality control loop.
* **Building Automation Gateways (Modbus / KNX)**: Standardized interfaces to bridge VentoSync units into professional commercial BMS (Building Management Systems) for HVAC and heating coordination.

---

## ❄️🔥 Smart Climate Control — HVAC Coordination

> ✅ **Implemented in version 0.10.13.** Kept here for reference; the concept below was reviewed and refined during implementation.

* **Intelligent AC Coordination**: When a room air conditioner is active, VentoSync automatically throttles ventilation to the minimum level required for healthy indoor air quality (CO2-based), preventing energy waste from importing hot outdoor air. Acts as a modifier of `Smart-Automatik` only; manual modes are untouched.
* **Dedicated Enable/Disable Switch**: The `smart_climate_control` switch ("Klima-Koordination") enables the HVAC coordination feature for the whole room (synchronized via ESP-NOW since 0.10.22).
* **CO2-Only Air Quality Guard**: Switches from dual-PID (CO2 + Humidity) to a relaxed CO2-only control loop (target: 1200 ppm / DIN EN 13779 IDA 3) with a hard fan level cap (default: Level 3) and enforced heat recovery (no summer bypass).
* **Health Guards**: A CO2 emergency override (default 1500 ppm, hysteresis back to 1200 ppm) and a mold guard (≥ 70 % rH while outdoor air is drier) lift the restrictions automatically. Without a CO2 reading the feature never throttles.
* **Robust AC Detection**: 120 s release debounce and a fail-safe "AC inactive" fallback when Home Assistant is offline; the HA mapping uses the selected `hvac_mode`, not the cycling compressor `hvac_action`.
* *For the complete technical specification, state machine, and configuration entities, see [📄 Smart Climate Control — HVAC Coordination](en_smart-climate-control.md).*
