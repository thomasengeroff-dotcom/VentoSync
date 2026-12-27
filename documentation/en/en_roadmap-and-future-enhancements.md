# 🗺️ Roadmap & Future Enhancements

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_roadmap-and-future-enhancements.md)


This document outlines planned features, architectural concepts, and upcoming hardware/software enhancements for **VentoSync**. It lists only what is still open; finished features are described in [Features in Detail](en_features-in-detail.md).

---

## 📑 Planned Enhancements Overview

- [🎛️ Intuitive Group Control & Visual Single-Tile Management](#️-intuitive-group-control--visual-single-tile-management)
- [🌙 Intelligent Night & Silent Sleep Mode](#-intelligent-night--silent-sleep-mode)
- [🏠 Reduction in Empty Rooms](#-reduction-in-empty-rooms)
- [❄️ Frost Protection Automation](#️-frost-protection-automation)
- [💨 CO2 Rescue: Cross-Ventilation Instead of Maximum Level](#-co2-rescue-cross-ventilation-instead-of-maximum-level)
- [📅 Self-Sufficient On-Device Weekly Schedules](#-self-sufficient-on-device-weekly-schedules)
- [🔔 Advanced Alarms](#-advanced-alarms)
- [🔄 Closed-Loop Speed Control](#-closed-loop-speed-control)
- [🌬️ Aerodynamic Reverse Compensation](#️-aerodynamic-reverse-compensation)
- [🧠 AI-Powered Predictive Ventilation Control](#-ai-powered-predictive-ventilation-control)
- [🔌 Hardware Expansion & Industrial Smart Home Gateways](#-hardware-expansion--industrial-smart-home-gateways)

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

## 🏠 Reduction in Empty Rooms

* **Radar-Based Short-Term Absence Reduction**: Automatic down-throttling when a room is temporarily unoccupied, ramping back up instantly upon entry. For longer absences there is the [vacation mode](en_vacation-mode-ha-setup.md).

---

## ❄️ Frost Protection Automation

Open additions to the existing [Frost Protection](en_comfort-and-safety-features.md#️-frost-protection):

* **Heat recovery in severe frost**: there the constant reversal protects the unit, as in the original. Whether very low temperatures need longer extract phases has to be measured in real frost.
* **Units without NTCs** (`nosensor` variants): they would only know the outdoor temperature if Home Assistant provided it.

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

## 🔔 Advanced Alarms

* **High humidity**: alert for critical indoor humidity (e.g. > 75 % rH) as a Master LED blink code and a Home Assistant push notification.
* **Sensor failure**: ready-made push notification and blink code, in addition to the existing [problem sensors](en_home-assistant-entities.md).

---

## 🔄 Closed-Loop Speed Control

* **Constant Volume Flow**: Automatic compensation when filters become dirty or backpressure increases due to strong outdoor wind gusts, controlled by the measured speed. It requires a fan with a tacho signal (e.g. [AxiRev 126](en_axirev126-adapter.md)).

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

* **Mixed-Air IAQ Logic (CO2 + VOC)**: Combining Sensirion SGP41 VOC/NOx measurements with SCD4x CO2 data in one device for an all-encompassing Indoor Air Quality control loop. So far each device supports one of the two [sensor boards](en_pcb-and-sensor-boards.md).
* **Building Automation Gateways (Modbus / KNX)**: Standardized interfaces to bridge VentoSync units into professional commercial BMS (Building Management Systems) for HVAC and heating coordination.
