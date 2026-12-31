# 🎮 Operation & Settings

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_control-and-settings.md)

Control panel, operating modes, the controls in Home Assistant and the fan levels with PWM and speed. The system is controlled intuitively via the integrated control panel or fully automatically via Home Assistant.

## 📑 Contents

- [🖥️ On-Device Control Panel (VentoMaxx Style)](#️-on-device-control-panel-ventomaxx-style)
- [🔄 Operating Modes (Programs)](#-operating-modes-programs)
- [📱 Control via Home Assistant](#-control-via-home-assistant)
  - [Available Controls](#available-controls)
  - [📊 Fan Speed per Level (VentoMaxx V-Curve)](#-fan-speed-per-level-ventomaxx-v-curve)
  - [Automatic Functions](#automatic-functions)

---

## 🖥️ On-Device Control Panel (VentoMaxx Style)

The unit features an intuitive 3-button control panel with 9 status LEDs (dimmable, with auto-dimming after 30 seconds of inactivity and diagnostic blink codes).

- **Power (I/O)**: Press toggles the room between `Aus` and the last active mode; very long press (>10s) triggers reboot.
- **Mode (M)**: Cycles through `Auto` → `Heat Recovery` → `Ventilation` → `Boost Ventilation` → `Off`.
- **Level (+)**: Cycles through 10 fan speed levels (press) or continuous level cycling (hold) — room-wide. In Smart-Automatik the chosen level **overrides the automatic room-wide for 60 minutes** (adjustable 30–300 min: `Smart-Automatik: Übersteuerung Dauer`; the HA level slider / fan speed and the web dashboard start the same override) (left mode LED pulses fast); a mode change ends it early. CO2 emergency and the Smart Climate Control cap still apply.
- **Feedback**: Visualized via 5 Intensity LEDs (fill-bar, dimmed (20 %) for odd and full for even levels), 2 Mode LEDs (`LED_WRG` / `LED_VEN`), Power LED, and Master diagnostic LED.

> 📖 **Complete Control Panel Guide:**  
> For full details on button operations, the 10-level LED fill-bar logic, diagnostic blink patterns (Master LED), and group wake-up behavior, see the **[📄 Control Panel Operation Guide](en_control-panel-operation.md)**.
>
> 📘 **User guide for residents:** The **[📄 On-Device User Guide](en_device-user-guide.md)** covers everything needed to operate the unit itself — buttons, mode and level LEDs, Master LED error codes, child lock and troubleshooting.

---

## 🔄 Operating Modes (Programs)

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
> For full technical details on the PID control logic, real-world timing examples, enthalpy-based dehumidification, summer cooling hysteresis, and the room-wide Off mode, see the **[📄 Operating Modes & Logic Guide](en_operating-modes.md)**.

---

## 📱 Control via Home Assistant

All functions are fully integrated into Home Assistant. Changes on the panel are synchronized immediately.

### Available Controls

> Entity IDs are shown without the device prefix — Home Assistant prepends the device name (e.g. `select.wohnzimmer_luftermodus`).

- **Fan**: `fan.ventosync_hrv` — 10-step slider (10 % … 100 %, 0 % = off) matching the 10 levels of the control panel
- **Mode**: `select.luftermodus` — `Smart-Automatik` / `Wärmerückgewinnung` / `Durchlüften` / `Stoßlüftung` / `Aus` (the same values are available as presets on the fan entity)
- **Timer**: `number.durchluften_dauer_min` — duration of `Durchlüften` in minutes (0–120, default: 30; **0 = continuous**, no time limit); afterwards the room returns to the previous mode (since 1.8.0)
- **LED Brightness**: `number.maximale_led_helligkeit` ("Maximale LED Helligkeit", 5–100 %, default: 80 %) to limit the maximum panel brightness.
- **CO2 Limit**: `number.smart_automatik_co2_grenzwert` (400–2000 ppm, default: 1000; always active in Smart-Automatik mode)
- **Summer Cooling Threshold**: `number.smart_automatik_sommerkuhlung_schwelle` (18–30 °C, default: 22) — indoor temperature above which Smart-Automatik may switch to the summer bypass; **room-wide** (ESP-NOW protocol v15)
- **CO2 Intensive Ventilation** *(Configuration, 1.4.0)*, all three **room-wide**:
  - `number.co2_intensivluftung_startwert` — CO2 value that starts one-way ventilation without heat recovery, 1000–2000 ppm (default: `1200`)
  - `number.co2_intensivluftung_zielwert` — CO2 value that ends it, 600–950 ppm (default: `800`)
  - `number.co2_intensivluftung_hochstdauer` — longest duration, 30–120 min (default: `60`)
- **Night mode** (`Nachtbetrieb`) *(Configuration, 1.8.0)*, all four **room-wide**: keeps Smart-Automatik quiet at night. *→ [Details](en_smart-automatic-logic.md#11-night-mode-nachtbetrieb-since-180)*
  - `switch.nachtbetrieb` — enable it (default: off)
  - `number.nacht_stufe` — highest level of the automatic at night, 1–5 (default: `3`)
  - `time.nacht_beginn` / `time.nacht_ende` — start and end (default: 22:00 to 06:00)
- **Smart Climate Control** *(Configuration)*:
  - `switch.klima_koordination` — Enable HVAC coordination, **room-wide** (default: off)
  - `number.klima_koordination_co2_grenzwert` — Relaxed CO2 target while the AC is active, 800–1500 ppm (default: `1200`)
  - `number.klima_koordination_max_lufterstufe` — Fan level cap while the AC is active, 1–5 (default: `3`)
  - `number.klima_koordination_co2_notfallgrenze` — CO2 emergency override, 1200–2000 ppm (default: `1500`)
  - `sensor.klima_koordination_status` — Current coordinator state (diagnostic)
  - `binary_sensor.klima_aktiv_ha_signal` — AC state last pushed by Home Assistant (diagnostic)
  > The switch and the three threshold sliders are **room-wide**: changing one on any unit is synchronized to all devices of the room via ESP-NOW, so they only have to be set once per room. Home Assistant pushes the AC state with the API action `set_ac_active` to at least one device per room; it is shared room-wide as well. *→ [Setup in 📄 Smart Climate Control](en_smart-climate-control.md#️-home-assistant-setup)*
- **NOx Boost** *(Configuration, SGP41 + SHT45 board)*:
  - `switch.nox_stossluftung` — Enable the NOx boost in Smart-Automatik, **room-wide** (default: off)
  - `number.nox_stossluftung_schwelle` — NOx index that starts the boost, 20–100 (default: `20`, only on devices with the SGP41 board)
- **Automatik-Status**: `sensor.automatik_status` (what the fan does and why), `sensor.automatik_grund` (reason key), `event.luftung_ereignis` (reason changes, NOx aborts)
- **Sensor failure** *(1.1.9, variants with a sensor board)*: `binary_sensor.co2_sensor_storung` (SCD43) / `binary_sensor.voc_sensor_storung` (SGP41)
- **Humidity warning** *(1.6.0, variants with a sensor board)*: `binary_sensor.hohe_luftfeuchtigkeit`, threshold `number.feuchte_warnung_ab` (60–85 %, default: `70`, per device) *→ [Details](en_comfort-and-safety-features.md#-sensor-failure--humidity-warning)*
- **Diagnostics**: Display of RPM, temperature, humidity, and **CO2 content (ppm)**
- **Vacation Mode** *(Configuration)*:
  - `select.urlaubsmodus_betriebsmodus` — Operating mode when vacation is active (default: `Stoßlüftung`)
  - `number.urlaubsmodus_intensitat` — Fan intensity when vacation is active, 1–10 (default: `1`)
  > Both are **room-wide** (ESP-NOW protocol v14) — a change on any device is taken over by the whole room. The **Master** (device ID 1) applies and restores the vacation mode for the room, the other devices take over its mode and level. A helper switched while a device was off takes effect after its restart (since 1.1.8).

👉 **Tip:** A detailed overview of all available Home Assistant entities, including their technical names (`ID`) and functions, can be found in the document **[Entities_Documentation.md](en_home-assistant-entities.md)**. A detailed Home Assistant guide in the style of developers.home-assistant.io — every entity with ranges and scope (room / device), API actions, events, example automations and dashboard cards — is available in **[documentation/ha-docs](../ha-docs/docs/intro.md)** (Docusaurus site, German only).

### 📊 Fan Speed per Level (VentoMaxx V-Curve)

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

> 🌀 **ebm-papst AxiRev 126** (*Lüftertyp*, 1.1.0): own profile from its data sheet (500–4200 rpm, stop at 45–55 %). Level 1 = 38.9 % / 65.2 % (≈ 890 rpm, 17 m³/h), level 10 = 27.4 % / 76.7 % (2310 rpm, ≈ 44 m³/h), evenly spread in between (≈ +11 % per level, 1.1.4); the AxiRev's louder speeds above 2310 rpm are not used. These values include the board calibration (1.1.3): on the VentoSync board the data-sheet characteristic is shifted by about +2 points. Full table: [Fan types](en_hardware-and-wiring.md#fan-types-lüftertyp).
> ⚙️ **Minimum Speed:** Level 1 corresponds to 10% speed (PWM at 50% = stop). In Smart automatic mode (PID), the speed is regulated in discrete steps (Levels 1-10) between "Smart-Automatik Min Lüfterstufe" and "Smart-Automatik Max Lüfterstufe" (`number.smart_automatik_min_lufterstufe` / `…_max_lufterstufe`).
> 🔄 **Software Fan Ramping:** With every change of direction (Heat Recovery) and at the start / end of each Boost Ventilation burst, the system performs a **5-second gentle braking and soft-start ramp**. This protects the motor and minimizes switching noise. The intensity LEDs show the target value in the meantime.

### Automatic Functions

- **Stealth Mode**: 30 s after the last interaction the mode and level LEDs switch off and the power LED dims to 10 % — this especially prevents disturbing light in bedrooms at night.
- **Filter Change Alarm**: Intelligent predictive maintenance tracking active fan runtime (**>365 operating days / 8,760h**) and calendar aging (**>3 years**) to protect hardware and ensure air hygiene. Includes a push reminder 14 days in advance and a one-click reset entity once cleaned or replaced.

> 👉 *For entity details, automation blueprints, and push notification setup in Home Assistant, see [📄 Filter Change Alarm Setup Guide](en_filter-change-alarm-ha-setup.md).*
