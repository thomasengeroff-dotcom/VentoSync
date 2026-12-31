# Feature Comparison: VentoSync vs. VentoMaxx Original

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_ventomaxx-comparison.md)


This comparison is based on the analysis of the VentoMaxx manual (`MA-BA_Endmontage_V1_V3-WRG_DE_2502.pdf`) and the current functionality of the ESPHome firmware (as of December 2026).

## 👀 At a Glance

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

---

## 🏆 Summary

The **VentoSync** offers **the original functionality** and massively extends it by:

- **Smart Home Integration** (WiFi, Home Assistant, OTA updates)
- **Precision Sensors** (plug-in sensor boards: SCD43 CO2 **or** SGP41 + SHT45 VOC/NOx; BMP390 air pressure, HLK-LD2450 radar, NTC temperatures)
- **Intelligent Control Algorithms** (PID-controlled CO2/humidity regulation, adaptive cycle times)
- **Predictive Maintenance** (Filter change alarm based on operating hours + calendar time)
- **Wireless Mesh Network** (ESP-NOW for autonomous group operation)

---

## ⚙️ Operating Modes & Logic

| Feature | VentoMaxx V-WRG (Original) | ESPHome Smart WRG (This Project) | ESPHome Advantage |
| :--- | :--- | :--- | :--- |
| **Heat Recovery (HRV)** | Static cycle: **70 sec.** (fixed) | **Dynamic cycle**: 70 s (level 1) … 50 s (level 10) per direction | ✅ **Higher efficiency** through adjusted cycle times |
| **Cross Ventilation (Summer)** | Only possible in paired configuration | ✅ Yes (via App/Panel/Automation) | ⚖️ Equivalent |
| **Auto Summer Mode** | ❌ No (manual switch required) | ✅ **Automatic cross ventilation** in Smart-Automatik when Home Assistant reports summer (`Sommerbetrieb`), it is warmer indoors than the threshold (default 22 °C) and at least 1.5 °C cooler outdoors (NTC + ESP-NOW group data) | ✅ **No manual switching necessary** |
| **Boost Ventilation** | 15 min. one-way, then 105 min pause | ✅ Yes (same 15/105 min cycle, one-way bursts; level freely selectable 1–10, synchronized room-wide) | ✅ **More flexible** |
| **Fan Control** | 5 fixed levels | **10 levels (discrete PID control)** (levels 1–6 are spaced more finely than the higher levels to keep the lower levels quiet) | ✅ **Fine-grained** |
| **Automation (CO2)** | ❌ No (only optional VOC estimation) | ✅ **SCD43 (Real CO2)**: PID control over the 10 levels with deadband hysteresis, configurable min/max levels | ✅ **Precise & quiet** |
| **Automation (VOC / NOx)** | ❌ No | ✅ **SGP41 + SHT45 board**: VOC index as CO2 equivalent for the PID; **NOx boost** (gas hob, fireplace) with outdoor-air check that aborts if the NOx comes from outside | ✅ **Kitchen & combustion appliances** covered |
| **Automation (Humidity)** | Fixed thresholds: 55%, 65%, 75% rH | ✅ **PID controller** with configurable limit (40-100%), outdoor humidity comparison, deadband (±1%) | ✅ **Customizable** + Outdoor check |
| **Presence** | ❌ No | ✅ **mmWave Radar (HLK-LD2450)**: room-wide level offset (-5 … +5) while occupied (manual modes) | ✅ **Demand-based** per room |
| **Window Guard** | ❌ No | ✅ **Window Guard**: ventilation stops 5 s after a window opens (room-wide via ESP-NOW) and resumes the previous mode automatically once the windows are closed | ✅ **Energy saving & less noise** |
| **Soft Start** | ✅ Built in | ✅ **Slew-rate limiter**: smooth transitions (~10 % of full speed per second) on speed changes, 5 s ramp on direction changes | ⚖️ Equivalent |
| **Phase Continuity** | ✅ Built in | ✅ **Intelligent scaling**: seamless continuation on intensity changes | ⚖️ Equivalent, but configurable in Home Assistant |
| **Child Lock** | ❌ No | ✅ **Child Lock**: buttons lockable via HA, local override by holding the Mode button for 5 s | ✅ **Safety**, also suitable for rented flats |
| **Vacation Mode** | ❌ No | ✅ **Vacation Mode**: central energy-saving mode with automatic restore | ✅ **Comfort** |
| **Night Mode** | ❌ No (manual shutdown) | ✅ Yes: highest level of the automatic between two times (`Nachtbetrieb`, 1.8.0) | ✅ **Comfort** |

---

## 🛡️ Sensors & Monitoring

| Feature | VentoMaxx V-WRG (Original) | ESPHome Smart WRG (This Project) | ESPHome Advantage |
| :--- | :--- | :--- | :--- |
| **CO2 Measurement** | ❌ No (only optional VOC module) | ✅ **SCD43**: Photoacoustic sensing, 400-5000 ppm | ✅ **Real CO2 values** instead of estimation |
| **VOC / NOx** | Optional VOC module | ✅ **SGP41** (VOC + NOx index, humidity-compensated by the SHT45 on the same board) | ✅ **Combustion gases detected** |
| **Temperature** | ❌ No display | ✅ **NTC sensors** (Supply/Extract air) + HA weather data | ✅ **Visualization & Automation** |
| **Air Humidity** | Rudimentary (fixed thresholds) | ✅ **SCD43** or **SHT45** (Internal) + **Outdoor humidity** (HA weather service/sensor) | ✅ **PID-controlled + Outdoor check** |
| **Air Pressure** | ❌ No | ✅ **BMP390**: Air pressure in HA, pressure compensation of the SCD43 | ✅ **Additional environmental data** |
| **Presence** | ❌ No | ✅ **HLK-LD2450 mmWave Radar**: Presence, Moving/Still Targets, Target Count | ✅ **Room-accurate detection** |
| **Direction Display** | ❌ No | ✅ **Plain-text sensor**: "Zuluft (Rein)", "Abluft (Raus)", "Stillstand" in HA | ✅ **Instant clarity** |

---

## 🔧 Safety & Maintenance

| Feature | VentoMaxx V-WRG (Original) | ESPHome Smart WRG (This Project) | ESPHome Advantage |
| :--- | :--- | :--- | :--- |
| **Frost Protection** | By reversing the airflow, frost-proof down to −20 °C according to an [older V-WRG Plus manual](https://visionair.eu/wp-content/uploads/2024/08/visionair_ba_v-wrg-rondo_plus_1601_ver5_0_kurz-3122.pdf) (p. 11, German); the manuals describe no temperature-dependent shutdown | Same principle in heat recovery; plus [frost protection](en_comfort-and-safety-features.md#️-frost-protection) by outdoor temperature for cross and boost ventilation with a notice in HA (since 1.3.0, with NTC probes; not yet tested in real frost) | ✅ **Extra protection** |
| **Filter Replacement** | Timer-based (LED flashes) | ✅ **Predictive Alarm**: Operating hours (>365d) + calendar time (>3 years) + HA push notification + reset button | ✅ **More precise & proactive** |
| **Error Detection** | LED flashes on tacho error | ✅ **Master LED Strobe**: WiFi outage, ESP-NOW timeout (3 min), heat warning; failed CO2 / VOC sensor as a problem in HA | ✅ **More comprehensive** |
| **Thermal Guard** | ❌ No | ✅ **Hardware self-protection**: fan stop for at least 60 min from 60 °C board temperature | ✅ **Fire / hardware protection** |
| **Power Supply** | VentoMaxx power supply | ✅ **Traco Power**: EN 60335-1 certified (household), highly efficient standby | ✅ **Industrial quality** |
| **Communication** | Wired (control line) | **ESP-NOW wireless** (fail-safe, no router required) | ✅ **No phase couplers needed** |
| **Synchronization** | Master/Slave (DIP switch) | **Mesh network** (Auto group discovery, PID demand sync) | ✅ **Automatic + identical fan power** |
| **Power Consumption** | Standby < 1W | Standby **~0.5W** / level 1: **2.7–2.9 W** / level 10: **5.0–6.0 W** | ✅ **Extremely economical** despite the extended feature set |

---

## 📱 Operation & Interfaces

| Feature | VentoMaxx V-WRG (Original) | ESPHome Smart WRG (This Project) | ESPHome Advantage |
| :--- | :--- | :--- | :--- |
| **Control Panel** | Buttons + LEDs | ✅ **Supports Original Panel** (full functionality) | ⚖️ **Identical look & feel** |
| **LED Feedback** | Static / bright | ✅ **Auto-dimming**: smooth fade-out after 30 s, configurable brightness | ✅ **Bedroom-friendly** |
| **Remote Control** | IR remote (optional) | **Any smartphone / tablet / PC** | ✅ **No additional costs** |
| **Smart Home** | ❌ No (proprietary) | ✅ **Native Home Assistant API** | ✅ **Full integration** |
| **Dashboard** | ❌ No | ✅ **Local (async web server)**: high-end UI with **Tailwind CSS** | ✅ **Premium UX** |
| **Group Control** | Master/Slave via cable | ✅ **ESP-NOW Group Controller**: All devices as one unit in HA dashboard | ✅ **Intuitive + wireless** |
| **Data Transparency** | ❌ None (Black box) | ✅ **Full history** (Temp, CO2, Humidity, Pressure, RPM, Op-hours) + **`Automatik-Status`** (what the fan does and why) + HA events | ✅ **Data-driven optimization** |
| **Config Sync** | ❌ No (each device individually) | ✅ **Automatic via ESP-NOW**: all room-wide settings synchronized across the room | ✅ **Set once, active everywhere** |
| **Updates** | ❌ No (hardware swap needed) | ✅ **OTA Updates** (Over-the-Air), from Home Assistant or the device's web dashboard | ✅ **Future-proof** |
| **Configuration** | DIP switches on PCB (group assignment and direction) | **Setup wizard in the web dashboard** (room, device ID with duplicate check, phase suggestion, basic settings with explanations), plus web interface / YAML / HA slider | ✅ **Convenient, no tools** |
| **System & License** | Closed (proprietary) | ✅ **100% Open Source (GPL v3)** | ✅ **No vendor lock-in** |

---

## 💡 Conclusion

The ESPHome solution is a **"drop-in replacement"** for the original VentoMaxx control. It maintains the proven operation via the original panel but eliminates the limitations of the original and extends the functional range many times over:

| Category | VentoMaxx (Original) | ESPHome Smart WRG |
| :--- | :---: | :---: |
| Operating Modes | 3 | **5+** (incl. automation) |
| Sensors | 0-1 (opt. VOC) | **Modular**: SCD43 (CO2) or SGP41 + SHT45 (VOC, NOx), pressure, NTCs, radar |
| Fan Levels | 5 | **10 (discrete PID control)** |
| Smart Home | ❌ | ✅ Home Assistant |
| Maintenance Alarm | Timer LED | ✅ **Predictive + Push** |
| Cable for Sync | Yes | ❌ **Wireless (ESP-NOW)** |
| Open Source | ❌ | ✅ GPL v3 License |

**Recommendation:** Those looking for **full smart home integration** and wanting to avoid **pulling new cables** will find a massively extended feature set with the ESPHome solution while maintaining the same mechanical compatibility — including precision sensors, predictive maintenance, and intelligent automation.
