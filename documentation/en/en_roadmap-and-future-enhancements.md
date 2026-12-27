# 🗺️ Roadmap & Future Enhancements

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_roadmap-and-future-enhancements.md)


This document outlines planned features, architectural concepts, and upcoming hardware/software enhancements for **VentoSync**. It lists only what is still open; finished features are described in [Features in Detail](en_features-in-detail.md).

---

## 📑 Planned Enhancements Overview

- [🎛️ Intuitive Group Control & Visual Single-Tile Management](#️-intuitive-group-control--visual-single-tile-management)
- [🌙 Intelligent Night & Silent Sleep Mode](#-intelligent-night--silent-sleep-mode)
- [🏠 Reduction in Empty Rooms](#-reduction-in-empty-rooms)
- [❄️ Frost Protection Automation](#️-frost-protection-automation)
- [📅 Self-Sufficient On-Device Weekly Schedules](#-self-sufficient-on-device-weekly-schedules)
- [🔔 Filter Cleaning Reminder](#-filter-cleaning-reminder)
- [🔄 Constant Volume Flow](#-constant-volume-flow)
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

## 📅 Self-Sufficient On-Device Weekly Schedules

* **Autonomous ESP32 Time Engine**: Native schedule execution running directly on the ESP32 (via SNTP time sync) to maintain time-based profiles even if the central smart home server or Wi-Fi network is offline.
* **Collision Protection**: Smart priority logic to ensure native on-device schedules harmonize with Home Assistant automations.

---

## 🔔 Filter Cleaning Reminder

* **Intermediate reminder**: a message based on fan runtime hours that the filter should be cleaned, in addition to the existing [filter change alarm](en_filter-change-alarm-ha-setup.md).

---

## 🔄 Constant Volume Flow

* **Back Pressure Compensation**: Automatic adjustment when filters become dirty or backpressure increases due to strong outdoor wind gusts. The measured speed of the AxiRev 126 is not enough for that on its own, because the fan holds it by itself even against back pressure.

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
