# 🤖 Smart automatic Mode (Auto Logic)

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_smart-automatic-logic.md)


The **Smart automatic Mode** is the "brain" of VentoSync. It provides fully autonomous, sensor-driven ventilation control optimized for air quality, energy efficiency, and comfort. This document describes the technical implementation and the decision-making logic behind this mode.

---

## 🏗️ Architecture & File Structure

The logic is distributed across several layers to ensure maintainability and high performance on the ESP32-C6.

| Component | File | Responsibility |
| :--- | :--- | :--- |
| **Main Loop** | [`logic_automation.yaml`](../../packages/actuators/logic_automation.yaml) | Triggers the evaluation cycle every 10 seconds. Calls `evaluate_auto_mode()`. |
| **Core Logic (C++)** | [`auto_mode.h`](../../components/helpers/auto_mode.h) | The "Engine". Implements math, sensor fusion, and mode switching logic. |
| **PID Controllers** | [`logic_pid.yaml`](../../packages/actuators/logic_pid.yaml) | Defines the internal CO2 and Humidity PID climate controllers and their dummy outputs. |
| **Climate Sensors** | [`sensors_climate.yaml`](../../packages/sensors/sensors_climate.yaml) | Defines the effective CO2 (SCD43 → SGP41 VOC CO2 equivalent) and the CO2 rating. |
| **UI & Thresholds** | [`ui_controls.yaml`](../../packages/ui/ui_controls.yaml) | Provides Home Assistant entities for runtime configuration (limits, targets). |
| **Global State** | [`globals.h`](../../components/helpers/globals.h) | Shared pointers and variables accessible by both YAML and C++. |

---

## 🔄 Logic Flow: The 10-Second Decision Cycle

Every 10 seconds, the `evaluate_auto_mode()` function runs the following process:

```mermaid
graph TD
    Start([10s Interval Trigger]) --> Flags[Refresh room flags: AC / window / presence]
    Flags --> Sync[Sensor Fusion: local -. peer -. held reading]
    Sync --> HVAC{Smart Climate Control:<br/>AC active?}

    subgraph Mode_Management [Mode Decision]
    HVAC -- Yes --> ModeRec[Target Mode: ECO RECOVERY forced]
    HVAC -- No --> Season{Summer Mode active?}
    Season -- No --> ModeRec
    Season -- Yes --> Cooling{Indoor > Threshold & Outdoor Cooler?}
    Cooling -- No --> ModeRec
    Cooling -- Yes --> Guard{Both temperatures<br/>still measurable?}
    Guard -- No --> ModeRec
    Guard -- Yes --> ModeVent[Target Mode: VENTILATION]
    end

    ModeVent --> Demand[Calculate Combined PID Demand]
    ModeRec --> Demand

    subgraph Demand_Logic [Demand Calculation]
    Demand --> CO2[Evaluate CO2 PID]
    Demand --> Hum[Evaluate Humidity PID]
    CO2 -- "Demand >= 0.01" --> Priority[CO2 Priority: Grab Control]
    CO2 -- "Demand < 0.005" --> Balanced[Release: Balance CO2 & Humidity]
    CO2 -- "0.005 to 0.01" --> Hold[Hysteresis Hold: Keep Current State]
    Priority --> Fuse
    Balanced --> Fuse
    Hold --> Fuse[Room fusion: max of local and fresh peer demands]
    end

    Fuse --> Holdoff{Mode-switch<br/>hold-off active?}
    Holdoff -- Yes --> Zero[Demand = 0, broadcast NaN]
    Holdoff -- No --> NaNChk{Demand is NaN?}
    NaNChk -- Yes --> HoldState([Hold last state and abort])
    Zero --> Master{I am Master?}
    NaNChk -- No --> Master

    subgraph Level_Commit [Intensity Commitment]
    Master -- Yes --> CalcLevel[Calc Level from Demand + Hysteresis]
    Master -- No --> Follow[Follow Master's Discrete Level]
    CalcLevel --> Clamp[Clamp into the local level window]
    Clamp --> Ramp
    Follow --> Ramp[Soft Ramp: Max +/- 1 per 10s]
    end

    Ramp --> Final([Apply PWM & Notify Peers])
```

---

## 🧪 Detailed Logic Components

### 1. Sensor Fusion & Fallbacks
The system ensures stability even if a local sensor fails.
- **CO2 Fallback Chain** (in `effective_co2` template sensor): Local SCD43 → local SGP41 VOC CO2 equivalent (`sgp41` variants) → Hold last value (up to 5 min) → NaN.
- **Temperature Fallback Chain** (in `auto_mode.h`, `get_effective_temperatures()`): Local sensor board (SCD43 / SHT45) → NTC Phase-Locked Values → **fresh peer data via ESP-NOW** → **own last valid reading** (`HeldReading`, up to 30 min) → NaN.
- **Phase-Locked NTC Sensors**: The NTC sensors are physically fixed in the air duct, so the assignment never changes: `temp_zuluft` is the outdoor sensor, `temp_abluft` the indoor one. A phase-lock filter in `climate.h` lets each NTC publish only during the ventilation phase in which it actually faces its own air stream (indoor NTC during exhaust, outdoor NTC during intake) and freezes it at its last value otherwise.
  - In **heat recovery** the direction alternates every 50–70 s, so both sensors are refreshed within one cycle and both values are used.
  - In **continuous ventilation** (summer bypass) the direction no longer alternates, so one NTC gets no new value: it stays frozen and turns `unknown` after about 2–3 min (`ntc_timeout`, 120 s). The frozen value is deliberately **not used and not broadcast** — the fusion chain above fills the gap, and `guard_summer_bypass()` (see section 4) returns to heat recovery if it cannot.
- **Room-wide CO2 and humidity**: For the Smart Climate Control guards the logic does not use the local sensor alone but the **room-wide worst case** — the highest CO2 (`get_room_max_co2()`) and the highest relative humidity (wettest spot) among the local sensor and all fresh peers.

### 2. Humidity Management (Enthalpy Logic)
VentoSync prevents "moisture intake" during humid summer days or rainy weather.
- **Scientific Foundation**: The logic uses the **Magnus Formula** to calculate **Absolute Humidity ($g/m^3$)**.
- **Guard Condition**: Dehumidification via PID is only allowed if:
  $$Absolute\_Humidity_{Outdoor} < Absolute\_Humidity_{Indoor}$$
  This ensures that ventilation actually removes water from the building rather than bringing it in.
- **Requirement**: `sensor.outdoor_humidity` from Home Assistant. Without it the humidity demand is ignored — see [📄 Humidity Management](en_humidity-management.md).

### 3. Dual-PID Priority Control
Two independent PID controllers run in the background (defined in [`logic_pid.yaml`](../../packages/actuators/logic_pid.yaml)):
1. **PID CO2**: Target: 1000 ppm (configurable).
2. **PID Humidity**: Target: 60% rH (configurable).

**Conflict Resolution (Hysteresis)**:
- **CO2 Grab**: If CO2 demand exceeds **1%**, CO2 takes priority control of the hysteresis state machine.
- **CO2 Release**: Only when CO2 demand falls below **0.5%**, control is handed over to the Humidity PID.
- **Hold**: Between 0.5% and 1%, the current state is maintained (no switching) to prevent oscillation.
- **Priority with Boost**: Even while CO2 has priority, the effective demand is `max(CO2, Humidity)` — humidity can boost the fan speed above CO2's request, but cannot reduce it. This ensures both air quality and moisture safety.

**Room-wide Demand Fusion**:
The result above is the demand of the **local** sensors. On top of that, every device adopts the highest demand any fresh peer reports: `effective demand = max(local, highest fresh peer demand)` (`ventosync::room::room_max_peer_demand()`, freshness `max(5 min, two heartbeats)`).

- Peers compute their value with their full CO2 **and** humidity PID, including the integral term, the priority hysteresis and the enthalpy guard — so a Master **without its own sensors** regulates the room exactly like the sensor device does.
- Each device broadcasts **only its own local-sensor demand** (`local_pid_demand`), never the fused result, and `NaN` when it has no sensor of its own. Re-broadcasting a fused value would let two devices latch each other at a high level (feedback loop, CHANGELOG 0.10.21).
- While the mode-switch hold-off (see below) is active, the device broadcasts `NaN` as well, because its own PID output is not yet trustworthy.

**Mode-switch Hold-off**:
Right after switching **into** Smart-Automatik the PID outputs are still stale for a few cycles (the controller's proportional term overwrites the values `system_lifecycle.h` reset to zero). For `MODE_SWITCH_HOLDOFF_MS` (15 s) the demand is therefore forced to `0`, so the automatic first heads for the minimum level instead of jumping to a stale demand.

**No data at all**: if neither the local sensors nor any peer deliver a value, the fan runs at the **minimum level** (`Smart-Automatik Min Lüfterstufe`): the CO2 PID outputs `0` without a sensor value, i.e. "no demand". Only if the demand itself were `NaN` would the cycle abort without changing the level (safety net). If the device has a sensor board whose CO2 or VOC sensor has failed, the status shows `CO2-Sensor ausgefallen → Stufe 2` (key `keine_daten`) instead of `Grundlüftung` since 1.1.9; rooms without a sensor board still show `Grundlüftung`.

### 4. Summer Cooling (Bypass Simulation)
Since decentralized units typically lack a physical bypass flap, the logic simulates a bypass by disabling the reversing cycle.
- **Condition**: Indoor Temp > threshold (slider, default 22°C) AND Outdoor Temp < (Indoor - 1.5°C) AND HA "Sommerbetrieb" is ON AND no active AC (Smart Climate Control).
- **Release**: "Sommerbetrieb" OFF, or Outdoor ≥ Indoor − 0.5°C, or Indoor < threshold − 0.5°C.
- **Action**: Switch to `MODE_VENTILATION` (one-way flow, no timer).
- **Room-wide** *(since 1.1.10)*: the Master decides, slaves take its mode over (`ventosync::auto_level::master_mode()`). Temperatures that differ by a degree or a missing "Sommerbetrieb" at one device no longer split the room. Only a slave without a reachable Master (15 min) decides itself. `Sommerbetrieb` must therefore reach the Master.
- **Indoor temperature**: sensor board at H2 (SCD43 or SHT45), else the indoor NTC, else a peer / the last reading (≤ 30 min). The BMP390 on the main board is never used — it measures the board / power supply (10–15 K above the room; until 0.11.0 it kept the bypass on).
- **Temperatures**: In one-way flow only the NTC facing its own air stream is measurable (intake: outdoor, exhaust: indoor). The other value comes from a peer, else from the device's last reading (≤ 30 min); if still unknown, `guard_summer_bypass()` returns to heat recovery and blocks re-entry for 5 min (`ventosync::summer::REMEASURE_MS`) to re-measure.
- **Benefit**: Draws in cool night air efficiently without warming it up in the ceramic heat exchanger.

### 5. Master/Slave Synchronization (Room Authority)
To avoid different fans in the same room running at different speeds (which causes pressure imbalance), the system uses an **Authority Rule**:
- **Master (ID=1)**: Calculates the target level (1–10) from the room demand (local + fused peer demand) via `VentilationLogic::calculate_auto_target_level()`.
- **Slaves (ID > 1)**: Mirror the Master's discrete level instead of computing one from their own demand. The Master has already applied the room's level window, and it sends every level change at once. If its level is above the Smart Climate Control cap, it has lifted the cap (health emergency) and the slave does not hold its own cap against it *(since 1.1.10)*.
- **Master offline**: if no packet from device ID 1 arrived within `PEER_TIMEOUT_MS` (15 min), the slave falls back to computing the level from the demand itself, so the room keeps regulating.
- **Soft Ramping**: All devices apply a max transition of **+/- 1 level per 10 seconds** (±2 in the cycle right after a mode change) for silent and motor-friendly speed changes. A shrinking window — e.g. the Smart Climate Control cap — is therefore approached one level per cycle, not in one jump.

### 6. Smart Climate Control (HVAC Coordination)
An optional modifier evaluated at the start of every 10-second cycle (`auto_mode::evaluate_hvac_coordination()`). While the room-wide `Klima-Koordination` switch is on **and** Home Assistant reports the AC as active (API action `set_ac_active`, shared room-wide), the cycle runs with a restricted profile:
- **CO2-only loop**: the humidity PID demand is ignored, the CO2 PID setpoint is switched to `hvac_co2_threshold` (default 1200 ppm) and re-asserted every cycle.
- **Level window**: `[1, hvac_max_fan_level]` (default 1–3) replaces `automatik_min/max_fan_level`.
- **Mode lock**: `determine_auto_operating_mode()` always returns heat recovery — no summer bypass while the AC runs.
- **Health guards**: a CO2 emergency (≥ `hvac_emergency_co2`, release ≤ `hvac_co2_threshold`) and a mold guard (≥ 70 % rH while outdoor air is drier, release ≤ 65 %) restore the normal limits and dual-PID. Both are fed with the **room-wide worst case** (highest CO2 / highest rH of the local sensor and all fresh peers), so the worst air anywhere in the room decides. If no device in the room reports CO2, nothing is throttled at all.
- **Debounce**: AC "off" must persist 120 s before the restrictions are released; the ramp back is the standard ±1 level per cycle.

Details, state machine and HA setup: [📄 Smart Climate Control — HVAC Coordination](en_smart-climate-control.md).

### 7. Level Override (Level button)
Pressing the **Level button (+)** (short press or hold) in Smart-Automatik — or changing the level in Home Assistant (`Lüfter Intensität` slider, fan entity speed) or in the web dashboard (since 0.10.35, `set_fan_intensity_user()`) — starts a **room-wide override** for the configured time (`Smart-Automatik: Übersteuerung Dauer`, 30–300 min, default 60; room-wide setting synced over ESP-NOW like the min/max levels; applies from the next override) (`ventosync::auto_override`, `components/ventilation_logic/level_override.h`) instead of the automatic pulling the level straight back:
- **Target level**: the chosen level replaces the computed one — on slaves too (otherwise a slave would be pulled back to the stale Master level until the next heartbeat). The automatic window `[min, max]` does **not** apply to the override.
- **Safety first** (`resolve_level()`): the Smart Climate Control cap clamps the override. During a health emergency the automatic may go higher (maximum of override and automatic level): Smart Climate Control's CO2 emergency / mold guard, or the override's own CO2 guard (`Co2Guard`: room-wide max CO2 ≥ `hvac_emergency_co2`, release ≤ `auto_co2_threshold`), which also works without Smart Climate Control.
- **Room-wide (protocol v12)**: `auto_override_level` + `auto_override_remaining_s` (+ the setting `auto_override_duration_min`) in every packet. `MSG_STATE` from any device is adopted in full (incl. "no override"); the Master heartbeat and the boot status response only start / re-align an override and never end it — so a rebooted device cannot cancel the room's override.
- **Ending it** *(since 1.1.10)*: for 5 s after an explicit end, heartbeats cannot start the override again (`RESTART_BLOCK_MS`). Before, the Master's answer to the start could arrive after the end and restart it on one device.
- **Countdown**: each device counts down on its own clock; an adoption never restarts the countdown (deviations > 5 s are re-aligned). After expiry the automatic continues from the override level with the normal ramp (±1 level per cycle).
- **End**: expiry, mode change (`cycle_operating_mode()`, including re-selecting Smart-Automatik) or leaving Smart-Automatik. The override lives in RAM only.
- **Display**: `LED_WRG` pulses fast (effect `Automatik Override`); HA sensor `Automatik-Übersteuerung Restzeit` (min, 0 = automatic regulates, published immediately on every change); web dashboard hint below the level slider (`/state` key `auto_override_min`).
- **Not an override**: internal level changes (vacation restore uses `set_fan_intensity_slider()`) never start one.

### 8. NOx Boost (SGP41 + SHT45 board, since 0.10.38)
In rooms with a gas hob, fireplace or other combustion appliances, the NOx index of the SGP41 (`sgp41` variants) raises the fan room-wide for a limited time (`ventosync::nox`, `components/ventilation_logic/nox_boost.h`):
- **Only in Smart-Automatik** and only while the room-wide switch **`NOx-Stoßlüftung`** is on (default **off**, synced over ESP-NOW like `Klima-Koordination`).
- **Start**: NOx index ≥ **`NOx-Stoßlüftung: Schwelle`** (HA number, 20–100, default 20, per device with SGP41) for **60 s**.
- **Boost**: the room demand is set to 100 % → the automatic ramps (±1 level per cycle) to `Smart-Automatik Max Lüfterstufe`.
- **End**: index below half the threshold for **10 min** (hold); hard cap **60 min**.
- **Outdoor-air test**: while the boost runs, every intake phase of the SGP41 device (it blows outdoor air in) must **lower** the NOx index (end of the phase < start). If it does not, the NOx most likely comes from outside (road traffic) and more ventilation would import it — the boost is **aborted immediately**. Intake phases shorter than 20 s are not judged; continuous intake (summer bypass) is judged every 60 s. After an abort (outdoor air or 60 min) the detector is locked until the index has fallen below half the threshold.
- **Room-wide**: each SGP41 device broadcasts only its **own** boost state (room flags bit 5 `ROOM_FLAG_NOX_ACTIVE`, bit 6 `ROOM_FLAG_NOX_STRONG`; switch = bit 4); every device ORs the fresh peers' flags, so push-pull pairs and a Master without SGP41 follow the boost. No protocol bump — older firmware ignores the bits; an older **Master** keeps the room switch off, so update all devices of the room.
- **Safety**: a **strong event** (index ≥ 150) lifts the Smart Climate Control fan cap (like the CO2 emergency); any NOx boost counts as a health emergency for the level override (the automatic may go higher than the user's override level).
- **Display**: `Automatik-Status` "NOx-Stoßlüftung: Index 85 → Stufe 7"; aborts fire the HA event `nox_abbruch_aussenluft` / `nox_abbruch_max_dauer`.

### 9. Automatik-Status, Automatik-Grund & HA event (since 0.10.38)
- **`sensor.automatik_status`** ("Automatik-Status", all variants, every 10 s): what the fan is doing and why, e.g. `CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5`, `Feuchte erhöht: 68 % (Soll 60 %) → Stufe 4`, `NOx-Stoßlüftung: Index 85 → Stufe 7`, `Übersteuerung: noch 35 min → Stufe 4`, `Grundlüftung: kein Bedarf → Stufe 2`, `CO2-Intensivlüftung: 1250 ppm (Ziel 800) → Stufe 7` (1.4.0), `CO2-Notfall: 1600 ppm → Stufe 7`, `Schimmelschutz: 78 % → Stufe 6`, `Pausiert: Fenster offen` (only while the window guard really stops the fan — with `Fenstersperre ignorieren` on, the regular reason is shown), `Manuell: Wärmerückgewinnung → Stufe 5`, and since 1.3.0 in manual Durchlüften / Stoßlüftung also `Frostschutz (-3,2 °C außen): Durchlüften wechselt alle 15 min die Richtung → Stufe 4` ([Frost Protection](en_comfort-and-safety-features.md#️-frost-protection)). Suffixes: `(Klimaanlage: max. Stufe 3)` while the AC cap applies, `· Sommer-Kühlung` in the summer bypass. Priority: Aus → Urlaub → Fenster → Frostschutz → Manuell → NOx → CO2-Intensivlüftung → CO2-Notfall → Schimmelschutz → Übersteuerung → keine Daten → CO2 → Feuchte → Grundlüftung (`components/ventilation_logic/auto_status.h`); while the frost protection changes the vacation preset mode, `frostschutz` is shown instead of `urlaub`. CO2 / humidity values are the room-wide maxima (incl. peers); the CO2 value may be a VOC equivalent (SGP41 variants).
- **`sensor.automatik_grund`** ("Automatik-Grund"): the same reason as a stable key for automations — `aus`, `urlaub`, `fenster`, `frostschutz` (1.3.0), `manuell`, `nox`, `co2_intensivlueftung` (1.4.0), `co2_notfall`, `schimmelschutz`, `uebersteuerung`, `keine_daten`, `co2`, `feuchte`, `grundlueftung`.
- **`event.luftung_ereignis`** ("Lüftung Ereignis", HA event entity): fires with the new reason key once it has persisted **30 s** (short flips are filtered), and immediately with `nox_abbruch_aussenluft` / `nox_abbruch_max_dauer`. Example automation:

```yaml
automation:
  - alias: "Küche: NOx aus der Außenluft"
    triggers:
      - trigger: state
        entity_id: event.kuche_luftung_ereignis
    conditions:
      - condition: state
        entity_id: event.kuche_luftung_ereignis
        attribute: event_type
        state: "nox_abbruch_aussenluft"
    actions:
      - action: notify.notify
        data:
          message: "NOx-Stoßlüftung abgebrochen: NOx kommt von draußen – Fenster geschlossen halten."
```

### 10. CO2 Intensive Ventilation (since 1.4.0)
If the CO2 stays high although the automatic already ventilates strongly, the room suspends heat recovery for a limited time and ventilates continuously in one direction, as in `Durchlüften`: one unit blows in, its partner out (`ventosync::co2_boost`, `components/ventilation_logic/co2_boost.h`). Lowering the CO2 then takes priority over the heat.

- **Only in Smart-Automatik** and only in rooms with a CO2 value (SCD43; the CO2 equivalent on the `sgp41` variants). The operating mode stays `Smart-Automatik`.
- **Start**: CO2 ≥ **`CO2-Intensivlüftung: Startwert`** (start value, default 1200 ppm) for **15 min** while the fan level is in the **upper half** of the automatic's window (from level 5 with min 2 / max 7). Dips of up to 50 ppm below the start value do not restart the delay. Just above the start value the automatic raises the level only slowly, so the start can then take an hour or more.
- **While active**: the demand is set to 100 % → the automatic ramps (±1 level per cycle) to `Smart-Automatik Max Lüfterstufe` and holds it.
- **End**: CO2 ≤ **`CO2-Intensivlüftung: Zielwert`** (target, default 800 ppm), at the latest after the **`CO2-Intensivlüftung: Höchstdauer`** (maximum duration, default 60 min). Heat recovery then resumes. When the target is reached, the integral of the CO2 PID is cleared, otherwise the level would stay high for a long time.
- **Pause**: at least **30 min** without intensive ventilation after the maximum duration and after a manual abort.
- **Room-wide**: the device with the CO2 sensor decides on its **own** reading and broadcasts only its own decision (`room_flags2` bit 0 `ROOM_FLAG2_CO2_BOOST`, protocol v18). All devices of the room follow while at least one device reports it.
- **Manual operation** ends it: a mode change (including re-selecting Smart-Automatik) or a level override. It does not start during an override.
- **Failure**: if the CO2 sensor delivers no value any more or its device goes silent, the room returns to heat recovery after about 5 to 8 min.
- **Smart Climate Control**: no intensive ventilation while the air conditioner runs, and a running one ends (heat recovery is enforced then). The CO2 emergency of Smart Climate Control is not affected.
- **Summer cooling**: it ventilates in one direction anyway. If it was running before, it continues after the intensive ventilation.
- **Window guard**: an open window stops the fans as always. The delay starts over afterwards; for a running intensive ventilation the maximum duration keeps counting.
- **Frost protection**: below 2 °C outdoors the units swap their direction every 15 min here as well, below −10 °C every 8 min ([Frost Protection](en_comfort-and-safety-features.md#️-frost-protection)).
- **Display**: `Automatik-Status` "CO2-Intensivlüftung: 1250 ppm (Ziel 800) → Stufe 7", in the cold with the suffix "· Frostschutz: Richtungswechsel alle 15 min"; key `co2_intensivlueftung` in `Automatik-Grund` and `Lüftung Ereignis`; tag on the web dashboard.
- **Turning it off**: there is no switch. With a start value of 2000 ppm it practically never starts.

> [!NOTE]
> Verified with unit tests and simulated devices, not yet on real units. Whether the one-way airflow lowers the CO2 faster than heat recovery at the same level has not been measured yet. The certain effect is that the automatic stays at its maximum level until the target is reached. In winter this costs heat. In bedrooms where the maximum level disturbs at night, choose a higher start value.

---

### 11. Night Mode (`Nachtbetrieb`, since 1.8.0)
The night mode keeps Smart-Automatik quiet at night: between **`Nacht Beginn`** (start) and **`Nacht Ende`** (end) it runs at most at **`Nacht Stufe`** (level), even if the CO2 is above its threshold (`ventosync::night`, `components/ventilation_logic/night_mode.h`).

- **Settings**, all room-wide (protocol v19): switch `Nachtbetrieb` (default off), `Nacht Stufe` 1–5 (default 3), `Nacht Beginn` (22:00), `Nacht Ende` (06:00). The period may cross midnight; equal times mean no limit.
- **Control**: the automatic calculates as during the day, only the result is limited to `Nacht Stufe`. The transition runs in steps of one level as always. If `Nacht Stufe` is below `Smart-Automatik Min Lüfterstufe`, the lower value applies at night.
- **Safety**: from **2000 ppm** CO2 in the room the limit is lifted until the value has dropped to **1700 ppm**. A strong NOx event (index ≥ 150) lifts it too. These thresholds are fixed.
- **Level chosen by hand**: it applies at night too ([level override](#7-level-override-level-button)). The manual modes and the vacation mode are not limited.
- **CO2 intensive ventilation**: it only starts at a high level, so with `Nacht Stufe` 3 and the default levels 2 to 7 not at night. A running one ends as usual, at the night level at most.
- **Time of day**: from Home Assistant, otherwise from the internet (SNTP). Without Home Assistant German time with daylight saving time applies; own builds change it with the substitution `timezone`. A device that does not know the time does not limit. The Master decides for the room.
- **Display**: `Automatik-Status` with the suffix "(Nachtbetrieb: max. Stufe 3)" or "(Nachtbetrieb ausgesetzt)" (suspended).

> [!NOTE]
> Checked with unit tests and simulated devices, not yet on real hardware.

---

## ⚙️ Configuration Entities

| HA Entity (German UI name) | YAML ID | Global (C++) | Default | Purpose |
| :--- | :--- | :--- | :---: | :--- |
| `Smart-Automatik Min Lüfterstufe` | `automatik_min_luefterstufe` | `automatik_min_fan_level` | 2 | Minimum speed (moisture base protection). |
| `Smart-Automatik Max Lüfterstufe` | `automatik_max_luefterstufe` | `automatik_max_fan_level` | 7 | Maximum speed (noise limiter for nights). |
| `Smart-Automatik: CO2 Grenzwert` | `auto_co2_threshold` | `auto_co2_threshold_val` | 1000 ppm | Target setpoint for the CO2 PID. |
| `Smart-Automatik: Feuchte Grenzwert` | `auto_humidity_threshold` | `auto_humidity_threshold_val` | 60 % | Target setpoint for the humidity PID. |
| `Smart-Automatik: Sommerkühlung Schwelle` | `auto_summer_cooling_threshold` | `summer_cooling_threshold` | 22 °C | Indoor temperature above which the summer bypass may engage (section 4), room-wide (protocol v15). |
| `Smart-Automatik: Übersteuerung Dauer` | `auto_override_duration` | `auto_override_duration_val` | 60 min | Duration of a level override (30–300 min, section 7). |
| `CO2-Intensivlüftung: Startwert` | `co2_boost_start` | `co2_boost_start_val` | 1200 ppm | CO2 value that starts the intensive ventilation (1000–2000 ppm, section 10). |
| `CO2-Intensivlüftung: Zielwert` | `co2_boost_target` | `co2_boost_target_val` | 800 ppm | CO2 value that ends it (600–950 ppm). |
| `CO2-Intensivlüftung: Höchstdauer` | `co2_boost_duration` | `co2_boost_duration_val` | 60 min | Longest run at a time (30–120 min), then a 30 min pause. |
| `Sommerbetrieb` | `sommerbetrieb` | — | (binary) | Season gate from HA; keeps its last value for 15 min while HA is offline, then counts as `false`; after a reboot without HA it counts as `false` (heat recovery stays active). |
| `Nachtbetrieb` | `night_switch` | `night_enabled_val` | Off | Switch of the night mode, room-wide (section 11). |
| `Nacht Stufe` | `night_level` | `night_level_val` | 3 | Highest level of the automatic at night (1–5). |
| `Nacht Beginn` / `Nacht Ende` | `night_start` / `night_end` | `night_start_val` / `night_end_val` | 22:00 / 06:00 | Period in local time. |
| `Klima-Koordination` | `smart_climate_control` | `hvac_enabled_val` | Off | Enables the HVAC coordination modifier, room-wide (section 6). |
| `Klima-Koordination: CO2 Grenzwert` | `hvac_co2_threshold` | `hvac_co2_threshold_val` | 1200 ppm | Relaxed CO2 setpoint while the AC is active. |
| `Klima-Koordination: Max Lüfterstufe` | `hvac_max_fan_level` | `hvac_max_fan_level_val` | 3 | Fan level cap while the AC is active. |
| `Klima-Koordination: CO2 Notfallgrenze` | `hvac_emergency_co2` | `hvac_emergency_co2_val` | 1500 ppm | CO2 emergency override threshold. |
| `NOx-Stoßlüftung` | `nox_boost_switch` | `nox_boost_enabled_val` | Off | Room-wide NOx boost switch (section 8). |
| `NOx-Stoßlüftung: Schwelle` | `nox_boost_threshold` | `nox_boost_threshold_val` | 20 | NOx index that starts the boost (20–100, per device, `sgp41` variants only). |

The HA entity IDs are derived from the display names (e.g. `number.smart_automatik_min_lufterstufe`) — see [📄 Home Assistant Entities](en_home-assistant-entities.md). All sliders (except the NOx threshold) and both switches are room-wide settings: a change on any device is sent to its peers as `MSG_STATE` and re-asserted by the Master's heartbeat.

---

> [!TIP]
> **Advanced Tuning**: The PID parameters ($K_p$, $K_i$) are defined in [`logic_pid.yaml`](../../packages/actuators/logic_pid.yaml). They are tuned for very slow, silent transitions to ensure the ventilation remains "forgotten" in the background. The derivative term ($K_d$) is explicitly set to zero — trend-based regulation would amplify sensor noise on the SCD43 and is unsuitable for residential ventilation.
