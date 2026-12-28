# 🧠 Heat Recovery, Sensor Physics & Efficiency Calculation

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_heat-recovery-and-efficiency.md)


This document provides in-depth technical details on the regenerative ceramic heat recovery cycle, phase-locked NTC temperature filtering, energy-based efficiency integration (DIN EN 13141-8), and multi-unit ESP-NOW push-pull synchronization.

---

### Operating Cycle (50s to 70s per phase)

```mermaid
graph LR
    A[Phase 1: EXHAUST 70s] -->|Ceramic heats up| B[Phase 2: SUPPLY 70s]
    B -->|Ceramic gives off heat| A
    
    style A fill:#ff6b6b
    style B fill:#4ecdc4
```

### Phase 1: Exhaust Air (Blowing Out) - 70 Seconds

```text
Interior (warm) → Ceramic heat exchanger → Exterior
    21°C              ↓ Store          5°C
                    heat
```

**What happens:**

- 🔥 Warm room air (21°C) flows through the ceramic heat exchanger
- 📈 Ceramic heats up and stores energy
- 🌡️ **Indoor NTC** measures the true room temperature at the end
- 💨 Cooled air (~10°C) is blown to the outside

### Phase 2: Supply Air (Blowing In) - 70 Seconds

```text
Exterior → Ceramic heat exchanger → Interior (pre-heated)
 5°C     ↑ Give off         ~16°C
        heat
```

**What happens:**

- ❄️ Cold outside air (5°C) flows through the warm ceramic heat exchanger
- 🔄 Ceramic gives off stored heat
- 🌡️ **Outdoor NTC** measures outside temperature
- 🌡️ **Indoor NTC** measures pre-heated supply air (~16°C)
- 🏠 Pre-heated air flows into the room

### NTC Sensors (Temperature Stabilization)

The NTC sensors measure the temperature at the ceramic heat exchanger outside and inside (`temp_zuluft` and `temp_abluft`). Since the fan direction in heat recovery mode changes cyclically (e.g., every 70 seconds), the sensors require a certain amount of time due to their thermal mass to adapt to the new air temperature. To make the measurement as accurate as possible, very small NTC sensors are used with the lowest possible mass and high accuracy. This makes the adaptation to the changing temperature, depending on the ventilation direction, as fast and precise as possible.
To avoid incorrect intermediate values in Home Assistant and to accurately capture the true thermal limits, both sensors use **intelligent, unified, and phase-aware temperature stabilization**:

- **Phase-Lock:** The system explicitly discards measurement values during the "wrong" airflow direction (e.g., indoor sensor during supply phase). This prevents the sliding window from being contaminated with recovered heat instead of true room air.
- **Thermal Wait:** After each change of direction (Push/Pull), measurement value transmission is paused for **40% of the phase duration (one direction, min. 15s)** to allow the NTC to adapt to the new air stream.
- **Combined Filter Logic:** All stages (Phase-Lock, History Invalidation, Stability Check, and Seasonal Selection) are merged into a single, high-performance C++ function (`filter_ntc_combined`).
- **Dynamic Seasonal Selection:**
  - **Winter/Transition:** The outdoor sensor takes the minimum value (true cold outside air), and the indoor sensor takes the maximum value (true warm room air).
  - **Summer Cooling:** When outside air is hotter than inside air, the logic automatically reverses (outdoor takes max, indoor takes min).
- **Median Fallback:** If the reference sensor is temporarily unavailable, the system uses the median of the last 3 values as a safe compromise.
- **120s Failsafe Timeout:** A generous watchdog ensures the sensors stay "online" in Home Assistant while the Phase-Lock legitimately blocks values during the opposite phase. Without a direction change (e.g. *Durchlüften*) the NTC outside its own air stream turns *unknown* after about 2–3 minutes.

*Note on redundancy:* `temp_zuluft` (Outdoor NTC) measures the outdoor air when the airflow is directed inward, but reads too warm in heat recovery (see [Outdoor Temperature](#outdoor-temperature-since-170)). `temp_abluft` (Indoor NTC) provides the room temperature when the airflow is directed outward and serves as redundancy for the more precise sensor board. Smart-Automatik takes the indoor temperature from the sensor board at H2 (SCD43 or SHT45), then from the indoor NTC; the BMP390 on the main board measures the board / power supply (10–15 K above the room) and is never used as room temperature.

Specifically, the following sensor is used:

| Manufacturer | Part Number | Source | Accuracy | Data Sheet |
| :--- | :--- | :--- | :--- | :--- |
| **VARIOHM** | `ENTC-EI-10K9777-02` | [Reichelt Elektronik](https://www.reichelt.de/de/de/shop/produkt/thermistor_NTC_-40_bis_125_c-350474) | ± 0.2 °C | [PDF](../datasheets/ENTC_EI-10K9777-02E.pdf) |

### Outdoor Temperature (since 1.7.0)

In heat recovery the outdoor NTC reads **too warm**: every exhaust phase heats the ceramic, the housing and the air in front of the wall, and the
70 s of supply air that follow are too short to cool them. The error is not a fixed value, it grows with the difference to the room temperature.
Measured on a V-WRG over 41 days against the outdoor sensor of a heat pump:

| Outdoors (heat pump) | Error of the NTC |
| :--- | :--- |
| around 0 °C | about +8 K |
| around 6 °C | about +4.5 K |
| around 12 °C | about +1 K |

The frost protection (2 °C) could never have triggered in heat recovery: it was colder than 3 °C for about 250 hours, but the lowest hourly
mean of the NTC was 4.9 °C. There is now a separate value **`Außentemperatur`**:

1. **With a reference from Home Assistant** (`sensor.outdoor_temperature`): the device uses the reference. At the same time it learns how much of
   the room heat is in its own reading and stores it as `Außenfühler Wärmeeinfluss`, averaged over about 24 hours of operation.
2. **Without a reference** (Home Assistant gone for more than 15 min or not used): the device removes this share from the NTC reading:
   $T_{outdoor} = (T_{NTC} - a \cdot T_{room}) / (1 - a)$. In the same data this reduced the typical error from a good 5 K to about 2 K.
3. **By hand**: without Home Assistant, move `Außenfühler Wärmeeinfluss` in the device configuration until `Außentemperatur` matches a
   thermometer, best on a cold day. 0 % (default) switches the correction off; 10–45 % were typical.

Setting up the reference, e.g. with the outdoor sensor of the heating (`configuration.yaml` or *Settings → Helpers → Template*):

```yaml
template:
  - sensor:
      - name: "Outdoor Temperature"
        unique_id: outdoor_temperature
        unit_of_measurement: "°C"
        device_class: temperature
        state_class: measurement
        state: "{{ states('sensor.heating_outdoor_temperature') }}"
        availability: "{{ has_value('sensor.heating_outdoor_temperature') }}"
```

- **Plausibility check**: the NTC always lies between outdoor air and room. A reference warmer than the NTC (in winter) is therefore limited to the
  NTC reading. This cuts peaks, e.g. when a heat pump defrosts next to its sensor.
- **Durchlüften and Stoßlüftung**: without exhaust phases the unit cools down. The correction fades out with a time constant of about 10 min (an
  estimate) and returns in heat recovery.
- **Used by**: frost protection, summer cooling, dehumidification, humidity warning, device page and history. As before, the device shares the value
  with the room.
- **Supply air after heat recovery** (since 1.7.1): the indoor NTC reads too warm in the supply phase as well. The same share is removed from
  `Temp. Zuluft (nach WRG)`, see [Supply Air Temperature after Heat Recovery](#supply-air-temperature-after-heat-recovery).
- **Extract air (room)**: needs no correction. Over 1000 hours the indoor NTC always read about 22 °C in the exhaust phase, at −2 to 12 °C
  outdoors.
- **Efficiency**: it still uses the readings. Removing the same share from the supply and the outdoor air cancels out, so the result is the same.
- `Außentemperatur Quelle` shows where the value comes from: `Home Assistant`, `Außenfühler, korrigiert` (corrected NTC), `Außenfühler` (NTC) or
  `Kein Messwert` (none).

### Efficiency Calculation (Energy-Based)

The true heat recovery efficiency of a ceramic regenerator over a complete cycle is energy-based, not based on instantaneous temperatures (according to DIN EN 13141-8).

At the end of the supply air phase, the system calculates the efficiency using **numerical trapezoidal integration** over the entire phase duration:

$$
 \eta_{WRG} = \frac{\int (\text{T}_{Supply} - \text{T}_{Outside}) dt}{\int (\text{T}_{Room} - \text{T}_{Outside}) dt}
$$

**How it is measured (since 1.5.1):**

- **Supply air temperature:** indoor NTC, unfiltered every 5 s from the start of the supply air phase. Up to 1.5.0 this value was up to
  30 s old. At the start of a phase the warm room air of the exhaust phase was still counted and the efficiency was too high.
- **Outdoor and room temperature:** the filtered NTC values, i.e. with the settling time of 40 % of the phase after a change of direction.
- **Lag of the sensor:** the NTC follows the air with a delay and reads the cooling supply air too warm. The device removes this
  error: $\int T_{air}\,dt = \int T_{NTC}\,dt + \tau \cdot (T_{NTC,end} - T_{NTC,start})$. It measures the time constant $\tau$ itself
  in every exhaust phase, when evenly warm room air passes the sensor (initial value 12.5 s, allowed 3–30 s). There is no settling time
  for the supply air on purpose: it really is warmest at the start of the phase.
- **Only complete supply air phases** in heat recovery mode count, with at least 2 K between indoors and outdoors.
- **Display:** `WRG Effizienz` is the mean of the last 5 supply air phases (a good 10 minutes, also on the device page),
  `WRG Effizienz (Zyklus)` the value of the last phase. Outside heat recovery both are *unknown*.

Example from a measurement (V-WRG, level 1, 10 °C outdoors): 1.5.0 showed 95–97 % per cycle and at times 100 %, the same readings give
about 90 % with the new calculation.

**Limit of the measurement:** if the housing and the ceramic warm the indoor NTC as well, the value is still too high. Only a
reference thermometer in the air stream can tell. The value is good for comparisons, it does not replace a test bench.

**Why this is mathematically superior:**
If the efficiency was calculated as a simple average of instantaneous point-in-time efficiencies, it would become highly inaccurate and numerically unstable (exploding values) when the temperature difference ($\Delta T$) is very small (e.g., during the transition seasons). By integrating the temperature deltas over time, the calculation remains physically accurate, stable, and provides a true representation of the thermal energy recovered during the cycle.

**Recovered Thermal Energy (Wh):**
In addition to the percentage efficiency, the system calculates the actual recovered thermal energy in **Watt-hours (Wh)**. This is achieved by a non-linear mapping of the 10 fan levels to the volumetric flow rates of the installed fan (*Lüftertyp*, since 1.1.0): the real flow rates of the Ventomaxx v-wrg-1 with the original fan (approx. 17 m³/h at level 1 up to 43 m³/h at level 10), or the estimated flow rates of the ebm-papst AxiRev 126 profile (17 m³/h at level 1 up to approx. 44 m³/h at level 10, see [Hardware & Wiring → Fan types](en_hardware-and-wiring.md#fan-types-lüftertyp)) — and integrating the actual temperature difference ($T_{supply} - T_{outside}$) over time. This allows you to track exactly how much heating energy (or cooling energy in summer) the system has "saved" during each cycle.

#### Supply Air Temperature after Heat Recovery

During the supply air phase the indoor NTC sits in the air that has just passed the ceramic and is blown into the room
— the phase-lock discards these readings for the extract air value, but the efficiency integration uses them as
$T_{Supply}$. Since 0.10.51 their **mean over each supply air phase** is published as `sensor.temp_zuluft_nach_wrg`
("Temp. Zuluft (nach WRG)") and shown in the web dashboard (card, *Wärmerückgewinnung* chart, statistics, plus the gain
over the outdoor air in K). The three temperatures make the heat recovery tangible, e.g. in winter:

| Outdoor air | Supply air after heat recovery | Extract air (room) | Efficiency |
|---|---|---|---|
| 2.0 °C | 18.4 °C | 21.0 °C | ≈ 86 % |

Since 1.5.1 the mean is corrected for the lag of the sensor. It covers the whole phase — at its start the ceramic is still warm, towards the end the supply air gets cooler —
so it matches the energy-based efficiency ($\eta \approx (T_{Supply} - T_{Outside}) / (T_{Room} - T_{Outside})$).
It is only published in heat recovery mode (incl. Smart-Automatik); in *Durchlüften*, *Stoßlüftung* and *Aus* there is
no recovery and the sensor is *unknown*. A phase longer than one half-cycle (e.g. left over from a mode change) is
discarded. The value needs all three NTC readings (supply, extract and outdoor air) — without NTCs (`nosensor`) the
entity stays hidden.

**Room heat at the sensor (since 1.7.1):** the indoor NTC sits in the warm housing and reads the supply air a little too warm. The heat balance of a
V-WRG shows this (level 1, three hours, about 9 °C outdoors): the supply air would have warmed up by 1.1 to 1.7 K more than the extract air
cooled down in the same ceramic, which is impossible with equal air flows. The share `Außenfühler Wärmeeinfluss` is therefore removed here too:
$T_{Supply} = (T_{NTC} - a \cdot T_{Room}) / (1 - a)$. With 19 to 31 % the value drops by 0.4 to 0.8 K in this example. At 0 % nothing changes.

- `WRG Effizienz` does not change, because the share cancels out.
- `WRG Energie (Zyklus)` still uses the readings. With the corrected temperatures it would be higher, but the heat balance does not suggest that
  more heat is recovered.
- From the extract air side the same balance gives an efficiency of only 67 to 75 % instead of 80 to 88 %. The true value is probably in between;
  unequal air flows (wind) can explain part of the difference.

**Interpretation:**

- **> 70%:** Excellent heat recovery
- **50-70%:** Good heat recovery
- **< 50%:** Ceramic too cold, cycle too short, or temperature difference too small

### Optimizing Efficiency

| Parameter | Impact | Recommendation |
| :--- | :--- | :--- |
| **Cycle Duration** | Follows the fan level automatically (not adjustable) | 70 s per direction at level 1 → 50 s at level 10 |
| **Fan Speed** | Slower = more heat transfer | Lowest level that keeps the air quality good |
| **Ceramic Volume** | More mass = more storage | Larger is better |
| **Outside Temperature** | Colder = higher efficiency possible | - |

### Synchronization of Multiple Devices

When using several devices in the same room:

**Pair Operation (2 devices):**

```text
Device A: Phase A (Supply)  ←→  Device B: Phase B (Exhaust)
         ↓ switch after 50–70s ↓
Device A: Phase B (Exhaust) ←→  Device B: Phase A (Supply)
```

**Advantages:**

- ✅ Continuous air exchange
- ✅ No pressure fluctuations
- ✅ Optimal heat recovery
- ✅ Synchronized via ESP-NOW
