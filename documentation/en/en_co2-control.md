# 🤖 CO2-Driven Adaptive Fan Control

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_co2-control.md)

## Overview

CO2 control is part of the **Smart-Automatik** operating mode: it automatically adjusts the ventilation intensity based on the current carbon dioxide level in the room.
As CO2 rises above the setpoint, the fan speed increases step by step — when the level decreases, the fan gently scales back down.
A configurable **Minimum Fan Level** ensures that base ventilation for moisture protection remains active even during periods of absence (low CO2), adhering to DIN 1946-6.

**Requirement:** An SCD43 CO2 sensor on the I2C bus (Header H2) of at least one device in the room — devices without a sensor take over the demand of the sensor device via ESP-NOW.
Without any CO2 source in the room, no CO2 demand arises; Smart-Automatik then runs at the minimum level unless another demand (e.g. humidity) is higher.

> **SGP41 + SHT45 board (`ventosync_sgp41` / `ventosync_v2_sgp41`):** instead of real CO2, the SGP41 VOC index is mapped to a CO2 equivalent (`400 + 4 × (index − 50)`, 400–2200 ppm; index 200 ≙ 1000 ppm) and drives the same CO2 regulation. The VOC index is relative to the last 24 h — it reacts to events (cooking, showering, cleaning agents), not to a constant pollution level.

---

## CO2 Rating (DIN EN 13779 / Federal Environment Agency)

The text sensor `sensor.co2_bewertung` ("CO2 Bewertung") rates the effective CO2 value. The limits are aligned with DIN EN 13779 and the recommendations of the German Federal Environment Agency (UBA) for indoor air quality. The rating is for display only — the fan level is set by the PID controller (next section).

| CO2 (ppm) | Rating (HA value) | Meaning |
| ---------:| :---------------- | :------ |
|    ≤ 600  | `Ausgezeichnet` | Excellent |
|    ≤ 800  | `Gut` | Good |
|   ≤ 1000  | `Mäßig` | Moderate — Pettenkofer threshold |
|   ≤ 1200  | `Erhöht` | Elevated |
|   ≤ 1400  | `Schlecht` | Poor |
|   > 1400  | `Inakzeptabel` | Unacceptable |

> **Note:** Outdoor ambient air typically has 400–420 ppm CO2.
> The Pettenkofer threshold (1000 ppm) has been a recognized benchmark for acceptable indoor air for over 150 years.

---

## Regulation (PID Controller)

A PID controller compares the effective CO2 value with the setpoint **`Smart-Automatik: CO2 Grenzwert`** (default 1000 ppm) and calculates a demand from 0 to 100 %:

- **Proportional part** (`kp = 0.001`): about **10 % demand per 100 ppm** above the setpoint; ±10 ppm around the setpoint are ignored (deadband).
- **Integral part** (`ki = 0.0000005`): grows slowly while the value stays above the setpoint — 100 ppm too much for one hour adds about 18 % demand. A persistent excess is therefore ventilated harder over time.

The demand is spread evenly over the levels between the minimum and maximum level. The level only changes when the demand leaves the band of the current level by more than **25 % of one level step** (hysteresis, prevents hunting), and by at most ±1 level per 10 s. With the default window 2–7:

| Level | Reached at demand ≥ | Drops back below |
| :---: | :-----------------: | :--------------: |
| 2 | — | — |
| 3 | 15 % | 5 % |
| 4 | 35 % | 25 % |
| 5 | 55 % | 45 % |
| 6 | 75 % | 65 % |
| 7 | 95 % | 85 % |

Interaction with the humidity control, room-wide demand and the Master's level: [📄 Smart automatic Mode](en_smart-automatic-logic.md). While an air conditioner runs, [📄 Smart Climate Control](en_smart-climate-control.md) relaxes the setpoint and caps the level.

---

## CO2 Intensive Ventilation *(since 1.4.0)*

If the control is not enough and the CO2 stays above **`CO2-Intensivlüftung: Startwert`** (default 1200 ppm) for 15 minutes despite a high level, the room ventilates in one direction without heat recovery, at the automatic's maximum level. At **`CO2-Intensivlüftung: Zielwert`** (800 ppm), after **`CO2-Intensivlüftung: Höchstdauer`** (60 min) at the latest, heat recovery resumes. Sequence and interplay with air conditioning, frost protection and window guard: [Smart Automatic Logic §10](en_smart-automatic-logic.md#10-co2-intensive-ventilation-since-140).

---

## Noise Control (Max-Level Limiter)

The **`Smart-Automatik Max Lüfterstufe`** slider (5–10) caps the maximum speed the automatic is permitted to request.

| Setting | Purpose |
| :-----: | :------ |
|   10    | Full power permitted (no noise limit) |
|    7    | **Standard** — optimal compromise between acoustic comfort and airflow |
|    5    | Moderate ventilation, very quiet (lowest possible setting) |

> **Tip:** In **bedrooms**, a max level of **5** is recommended.
> In **living rooms** or **offices**, levels **7–8** provide a great balance.

---

## Base Ventilation (Min-Level) — Moisture Protection

The **`Smart-Automatik Min Lüfterstufe`** slider (1–3) guarantees a **minimum continuous ventilation baseline**, even when CO2 levels are very low (e.g. unoccupied room, night). This is essential for:

- **Moisture Protection** — Mold prevention during absences (DIN 1946-6: "Ventilation for moisture protection")
- **VOC Dissipation** — Off-gassing from furniture, building materials, and paints
- **Air Hygiene** — Baseline air exchange against stale air buildup

| Setting | Recommendation |
| :-----: | :------------- |
|    1    | Absolute minimum (only for well-ventilated rooms) |
|    2    | **Standard** — quiet baseline for moisture protection |
|    3    | For rooms with elevated moisture loads (bathrooms, kitchens) and new builds with residual construction moisture |

> **Note:** In Smart-Automatik, the automatic **never regulates below this minimum level** — even when CO2 drops to 400 ppm. This preserves building fabric integrity. Exceptions: Smart Climate Control may go down to level 1 while the air conditioner runs, a manual level override may be lower, and the window guard stops the fan.

---

## Activation

### Home Assistant and Web Dashboard

1. **Operating mode:** `Lüftermodus` (`select.luftermodus`) → `Smart-Automatik` (factory default)
2. **Setpoint:** `Smart-Automatik: CO2 Grenzwert` → 400–2000 ppm (Default: 1000)
3. **Slider:** `Smart-Automatik Min Lüfterstufe` → 1–3 (Default: 2, Moisture Protection)
4. **Slider:** `Smart-Automatik Max Lüfterstufe` → 5–10 (Default: 7, Noise Control)

There is no separate switch for CO2 control. All of these settings are **room-wide**: a change on one device applies to every device of the room.

### On-Device Control Panel

The **Mode** button selects Smart-Automatik; setpoint and level limits can only be changed in Home Assistant or the web dashboard.

---

## Architecture

```text
SCD43 (or SGP41 VOC equivalent) @ H2
      │  effective_co2 (every 30 s)
      ▼
PID controller pid_co2 ──▶ demand 0–100 %
      │
      ▼  evaluate_auto_mode() (every 10 s)
Combine with humidity demand and room demand (peers)
      │
      ▼
Level: window min…max, hysteresis, ramp ±1 per cycle
      │
      ▼
Fan PWM, panel LEDs, Home Assistant
```

### Files & Responsibilities

| File | Content |
| :--- | :--- |
| `packages/sensors/sensor_SCD41.yaml` | SCD43 driver incl. median filter and stale guard |
| `packages/sensors/sensors_climate.yaml` | `effective_co2` (fallback chain) and `CO2 Bewertung` |
| `packages/actuators/logic_pid.yaml` | PID controllers and dummy output bindings |
| `components/helpers/auto_mode.h` | Core evaluation engine: `evaluate_auto_mode()`, `calculate_combined_demand()` |
| `components/ventilation_logic/ventilation_logic.h/.cpp` | Pure C++ logic: `calculate_auto_target_level()`, `get_co2_classification()`, `voc_index_to_co2eq()` |
| `packages/ui/ui_controls.yaml` | Operating mode, setpoint and level sliders |

---

## Troubleshooting

| Issue | Solution |
| :--- | :--- |
| Fan does not react to CO2 increase | Check that `Lüftermodus` is set to `Smart-Automatik`; `sensor.automatik_status` ("Automatik-Status") shows what the fan is doing and why. The control is deliberately slow |
| `SCD41 CO2` has no value | SCD43 not detected → check the sensor board at header H2 (SDA/SCL, cable continuity) and that the firmware variant supports the SCD43 |
| Fan speed is too loud | Lower the `Smart-Automatik Max Lüfterstufe` slider |
| Fan never turns off completely | Check `Smart-Automatik Min Lüfterstufe` — this is intended behavior (moisture protection) |
| CO2 readings fluctuate sharply | Median filtering is built into the SCD43 sensor configuration (`window_size: 5`) |
| CO2 / temperature / humidity of the SCD43 become `unknown` | The SCD43 has not answered for > 2 min. The firmware then sets its values to NaN instead of freezing the last reading — `Effektiver CO2 Wert` turns NaN after 5 more minutes and the room temperature falls back to the indoor NTC. Check the sensor board at H2 (log: `Sensor '…' stale`). Since 1.1.9 `binary_sensor.co2_sensor_storung` reports the failure, and the Automatik-Status shows `CO2-Sensor ausgefallen` if no other device in the room measures CO2 |
