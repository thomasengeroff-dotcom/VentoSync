# 🌟 Comfort & Safety Features

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_comfort-and-safety-features.md)


This document describes the advanced control, comfort, and protection features of **VentoSync**.

---

## 📑 Table of Contents

- [📈 Phase Position Continuity & Dynamic Cycle Adaptation](#-phase-position-continuity--dynamic-cycle-adaptation)
- [🌊 Soft Start (Slew-Rate Limiter)](#-soft-start-slew-rate-limiter)
- [⚙️ Virtual RPM Calculation & Tachometer](#️-virtual-rpm-calculation--tachometer)
- [🚨 Fan Monitoring (AxiRev 126)](#-fan-monitoring-axirev-126)
- [🔔 Sensor Failure & Humidity Warning](#-sensor-failure--humidity-warning)
- [🔄 Plain Text Direction Display](#-plain-text-direction-display)
- [❄️ Frost Protection](#️-frost-protection)
- [🌴 Vacation Mode](#-vacation-mode)
- [🔒 Child Protection Mode](#-child-protection-mode)

---

## 📈 Phase Position Continuity & Dynamic Cycle Adaptation

In heat recovery the fan changes direction after a fixed time **per direction** that depends on the level (70 s at level 1 → 50 s at level 10; e.g. level 2 = 68 s, level 6 = 59 s). When the level changes, this duration changes too.

To prevent abrupt resets or a premature change of direction, VentoSync keeps the **relative position within the current direction** and scales it to the new duration:

$$\text{New Remaining Time} = \text{New Duration per Direction} \times \left(1 - \frac{\text{Elapsed Time}}{\text{Old Duration per Direction}}\right)$$

* **Benefit**: The fan seamlessly continues its active heat absorption/release phase without disrupting the thermal regeneration balance. The Master keeps the phases of all devices of the room aligned.

---

## 🌊 Soft Start (Slew-Rate Limiter)

To protect the motor electronics and minimize acoustic disruption, all speed transitions are regulated via a software slew-rate limiter.

* **Ramp Speed**: **10 % of full speed per second** — with the original fan ≈ 2.8 % PWM per second, from level 1 to level 10 in about 9 s.
* **Smooth Reversals**: During directional changes (Heat Recovery) and at the start / end of each Boost Ventilation burst, the fan follows a smooth 5-second deceleration and acceleration curve.
* **Mode change in the middle of a phase** *(since 1.1.10)*: If a mode change turns the wanted direction, the fan first slows down to standstill and then accelerates in the new direction (at most 5 s each) instead of switching from full extract to full supply air at once. Switching to `Aus` stops the fan immediately.
* **Benefit**: Prevents voltage dips and current spikes on the 12V rail and eliminates audible load jumps.

---

## ⚙️ Virtual RPM Calculation & Tachometer

Not all installed fans include a physical tachometer output (e.g., the 3-PIN ebm-papst 4412 F/2 GLL).

* **Virtual Calculation**: For fans without tachometer output (*Lüftertyp* `VentoMaxx Original`), VentoSync estimates the RPM as *speed fraction × 4200 RPM* (the speed fraction follows the non-linear level curve: level 1 = 10 %, level 6 = 50 %, level 10 = 100 %), including the 5 s ramps.
* **Physical Tachometer**: When a 4-PIN fan with tacho output is installed, its pulses on GPIO20 (hardware pulse counter) are used instead. Readings above 6000 RPM — noise on an open tacho input, e.g. without a fan or with a 3-pin fan — are discarded. With *Lüftertyp* `VentoMaxx Original` the virtual calculation then applies; with `ebm-papst AxiRev 126` **only the tacho** counts: 0 while the rotor stands still, *unknown* on noise, never the virtual value. The value is for display and diagnostics only — the fan speed is not closed-loop controlled.
* **Entity**: `sensor.lufter_drehzahl` ("Lüfter Drehzahl"), negative while extracting.

---

## 🚨 Fan Monitoring (AxiRev 126)

*Since 1.6.0, always active as soon as the fan type `ebm-papst AxiRev 126` is selected.* Every second the device compares the measured speed with the commanded one and reports a fan that is blocked, broken or far too slow.

| Finding | Condition | Reported after |
| :--- | :--- | :--- |
| **Stands still or no speed signal** | below 150 rpm although the fan should run | 60 s of judged running time, in heat recovery about 2 to 3 minutes |
| **Too slow** | below 60 % of the commanded speed | 3 min of judged running time |
| **Working again** | at least 60 % of the commanded speed | 2 min without a bad reading |

* **Judged running time**: ramps, the first 8 s after every change and times with a standing fan (`Aus`, pauses of `Stoßlüftung`, window guard) do not count. A fan that fails in only one direction is detected as well.
* **Home Assistant**: `binary_sensor.lufter_storung` ("Lüfter Störung", *problem*) and `sensor.lufter_status` ("Lüfter Status") with the finding in plain text, e.g. `Zu langsam: 420 statt 893 U/min`.
* **Push message**: the device itself reports fault and all-clear through `notify.notify`, with its *Gerätename* in the text. Home Assistant must allow it to perform actions: *Settings → Devices & services → ESPHome → device → Configure → "Allow the device to perform Home Assistant actions"*. To reach one particular phone, use [your own automation](../ha-docs/docs/beispiele/automationen.md#lüfterstörung-melden) (German).
* **Web dashboard**: red tag *Lüfter-Störung* at the very top, the finding in the *Wartung* card and an entry in the event log. This also works without Home Assistant.
* **Master LED**: blinks [1x](en_control-panel-operation.md#-diagnostic-blink-codes-master-led) for one hour, then only after a key press.
* **What the device does**: it keeps driving the fan. The AxiRev protects itself when its rotor is blocked and keeps trying to start again. Once the obstacle is gone, the message disappears by itself.
* **What to do?** Switch the device off, remove the inner cover and look for an object in the impeller. If the fan turns although it is reported as standing still, the speed signal is missing: check the white wire at **TACH**.
* **Original fan**: it has no speed signal and cannot be monitored. `Lüfter Störung` stays *unknown*, `Lüfter Status` shows `Nicht überwacht (Lüfter ohne Drehzahlsignal)`.
* **Wind**: the AxiRev controls its speed itself. Wind can therefore reduce the air flow considerably without lowering the speed, and the monitoring does not notice that. It reports wind only if the wind really slows the fan down.

> The thresholds are derived from the data sheet and the simulation and have not been checked with a blocked fan yet. They are in `components/ventilation_logic/fan_monitor.h`.

---

## 🔔 Sensor Failure & Humidity Warning

*Since 1.6.0, only in variants with a sensor board (SCD43 or SGP41 + SHT45).* Both messages are per device. They do not change the ventilation.

| Message | Condition | End |
| :--- | :--- | :--- |
| **CO2 or VOC sensor failed** | no valid value for 5 min (about 7 min after a failure in operation) | as soon as a value arrives |
| **Temperature and humidity sensor failed** | as above, for the SHT45 of the SGP41 board | as soon as a value arrives |
| **High humidity** (*Hohe Luftfeuchtigkeit*) | 2 hours at or above the threshold (default 70 %), 5 points earlier below 5 °C outdoors | more than 3 points below the threshold |

* **Push message**: the device sends it itself through `notify.notify`, with its *Gerätename* and a tip, and reports again when everything is fine. Home Assistant needs the same permission as for the [fan monitoring](#-fan-monitoring-axirev-126). The humidity warning is sent at most once in 24 hours.
* **Humidity tip**: if the outdoor air is drier, the message suggests Smart-Automatik or, if it already runs, a higher maximum level. If it is more humid, it suggests a dehumidifier. Without `sensor.outdoor_humidity` or an outdoor temperature it only states the reading.
* **Setting**: `number.feuchte_warnung_ab` ("Feuchte-Warnung ab"), 60–85 %, per device, also on the web dashboard under *Smart-Automatik*.
* **Home Assistant**: `binary_sensor.hohe_luftfeuchtigkeit`, `binary_sensor.co2_sensor_storung` or `binary_sensor.voc_sensor_storung`, and `binary_sensor.temperatur_feuchtesensor_storung`.
* **Web dashboard**: tag at the very top and an entry in the event log, also without Home Assistant.
* **Master LED**: a sensor failure blinks [1x](en_control-panel-operation.md#-diagnostic-blink-codes-master-led). High humidity does not blink, it is not a defect.
* **Why 2 hours?** Showers and cooking should not trigger a message.
* **Limits**: the threshold is a compromise. In cold weather, mold can form on poorly insulated walls at a lower room humidity already.

---

## 🔄 Plain Text Direction Display

To simplify diagnostics and live monitoring of ESP-NOW multi-device synchronization, VentoSync provides a plain-text status sensor in Home Assistant:

* `sensor.lufter_richtung` ("Lüfter Richtung"):
  * 🟢 **"Zuluft (Rein)"** — supply air (in)
  * 🔵 **"Abluft (Raus)"** — exhaust air (out)
  * ⚫ **"Stillstand"** — standstill

---

## ❄️ Frost Protection

*Since 1.3.0, always active, no switch.* In heat recovery the constant reversal keeps warming the ceramic core. If a unit runs in one direction all the time, the core on the supply side only cools down, and moisture can freeze in it. The firmware therefore steps in in the two one-way modes:

| Outdoor temperature | `Durchlüften` (Cross-Ventilation) | `Stoßlüftung` (Boost Ventilation) |
| :--- | :--- | :--- |
| 2 °C and above | one direction, as configured | 15 min burst / 105 min pause |
| **below 2 °C** | keeps running, the units swap their direction **every 15 min** | unchanged (15 min) |
| **below −10 °C** | swap **every 8 min** | burst shortened to **5 min**, the 2-hour schedule stays |

* **In pairs**: all units of a room swap at the same time. Where outdoor air came in, room air now flows out and warms the core, while the partner unit takes over the supply air. Supply and extract air stay balanced. The swap uses the normal soft start.
* **Timing**: the time counts from the last change of direction. If it gets cold during a long `Durchlüften`, the units swap at once if that time has already passed. The `Durchlüften` timer keeps running unchanged.
* **End**: a stage ends 1 °C above its threshold (3 °C and −9 °C). The units then return to their configured direction once and stay there. A newly selected `Durchlüften` always starts in the configured direction, too.
* **Single unit or partner out of reach**: the unit alternates between supply and extract air on its own. A single unit that only extracts (Phase B) keeps its direction, because room air warms its core anyway.
* **Temperature**: the lowest outdoor temperature known to any unit in the room. With `sensor.outdoor_temperature` in Home Assistant (since 1.7.0, recommended) every connected unit knows it at any time, even without an NTC. Otherwise the outer NTC measures it, but only in a unit that is currently drawing in outdoor air; the last value is valid for at most 30 min. In heat recovery the NTC reads several degrees too warm. Without the [calibration](en_heat-recovery-and-efficiency.md#outdoor-temperature-since-170) the unit therefore recognises frost only after it has cooled down in `Durchlüften`. **Without NTCs (`nosensor` variants) and without a reference there is no frost protection.**
* **Who decides**: the unit with the lowest ID in the room, normally the Master. The others take over its schedule over ESP-NOW (since protocol v17) and keep to it even if single packets are lost.
* **Smart-Automatik**: summer cooling is ended or not started below 2 °C. The [CO2 intensive ventilation](en_smart-automatic-logic.md#10-co2-intensive-ventilation-since-140) *(1.4.0)* keeps running, and the units swap their direction as in `Durchlüften`; `Automatik-Status` then shows `CO2-Intensivlüftung … · Frostschutz: Richtungswechsel alle 15 min`. Otherwise the automatic runs in heat recovery anyway.
* **Notice**: `Automatik-Status` shows e.g. `Frostschutz (-3,2 °C außen): Durchlüften wechselt alle 15 min die Richtung → Stufe 4` or `Frostschutz (-12,0 °C außen): Stoßlüftung auf 5 min verkürzt → Stufe 1`, in Home Assistant and at the top of the web dashboard (plus the tag *Frostschutz aktiv* there). `Automatik-Grund` changes to `frostschutz`, and `Lüftung Ereignis` fires once with this type after 30 s.

> [!NOTE]
> The frost protection is verified with unit tests and simulated units, but not yet in real frost.

---

## 🌴 Vacation Mode

An automated, energy-saving mode designed for extended absences, switched by a Home Assistant toggle helper (default `input_boolean.ventosync_vacation_mode`, substitution `vacation_sensor_id`).

### How It Works
1. **Activation (room-wide)**: The **Master** (device ID 1) of each room saves its current operating mode and fan level and switches the room to the configured vacation preset (default: *Boost Ventilation at level 1*). The other devices take over the Master's mode and level over ESP-NOW — they do not apply the preset themselves, so no device can accidentally save the vacation state as its "previous" state.
2. **Restoration**: Disabling vacation mode makes the Master restore the saved mode and level for the whole room.
3. **Without a reachable Master** a device applies and restores the vacation mode on its own. The vacation state is stored persistently (`vacation_state`), so a reboot or a repeated trigger during the vacation never overwrites the saved state. A helper switched while a device was off takes effect after its restart (since 1.1.8).

> [!NOTE]
> Devices that were already in vacation mode when updating to 0.10.27 do not know about the active vacation yet: toggle the helper off and on once, or restore the mode manually after the vacation.

### Home Assistant Entities
Configurable under the device *Configuration* section — **room-wide** settings (since 0.10.52): a change on any device is synchronized to the whole room:

| Entity | Type | Default | Description |
| :--- | :--- | :--- | :--- |
| `select.urlaubsmodus_betriebsmodus` | Select | `Stoßlüftung` | Target mode during vacation |
| `number.urlaubsmodus_intensitat` | Number | `1` | Fan intensity level (1–10) during vacation |

> [!TIP]
> For a complete setup guide using a room-wide Home Assistant Toggle Helper, refer to the **[Home Assistant Vacation Mode Setup Guide](en_vacation-mode-ha-setup.md)**.

---

## 🔒 Child Protection Mode

Child Protection Mode locks the physical buttons on the device panel to prevent accidental or unauthorized changes. It applies per device.

### Controls & Operation

* **Via Home Assistant**:
  * Entity: `switch.kindersicherung` (in device *Configuration*).
  * Control via Home Assistant and the web dashboard remains **completely unblocked**.

* **On the Physical Device**:
  * **Toggle (Lock/Unlock)**: Press and hold the **Mode** button for about **5 seconds** (confirmed after 4.5 s of continuous hold).
  * **Confirmation**: The 8 panel LEDs (power, both mode LEDs, 5 level LEDs) flash **2 times** to confirm the state change.

* **Feedback on Blocked Press**:
  * If a button is pressed while locked, the input is ignored and the LEDs flash **3 times** as a visual alert.

### Reliability & Persistence
* Lock state is persisted in non-volatile storage (`child_lock_active`, `restore_value: true`) and persists across power cycles, reboots and OTA updates (the HA switch uses `restore_mode: DISABLED`, so it never overwrites the stored state at boot — fixed in 0.10.27).
* A 500 ms combo cooldown suppresses a stale button event right after toggling.
