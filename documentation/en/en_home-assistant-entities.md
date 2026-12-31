# Home Assistant Entities: VentoSync

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_home-assistant-entities.md)


This file lists the Home Assistant entities provided by the VentoSync firmware (`ventosync.yaml` and its packages), grouped by topic.

> [!IMPORTANT]
> **Entity IDs:** Home Assistant builds the entity ID from the **device name + entity name** (umlauts become plain letters: `ü` → `u`). The IDs below are shown **without the device prefix** — on a device named "Wohnzimmer" the mode select is `select.wohnzimmer_luftermodus`, not `select.luftermodus`. The German names in quotes are the entity names as shown in HA; the YAML ID is only needed when editing the firmware. ESPHome text sensors (`text_sensor` in the YAML) are created by Home Assistant in the **`sensor`** domain — hence `sensor.automatik_status`, not `text_sensor.automatik_status`.
>
> Entities depending on missing hardware are hidden in the reduced variants (`internal: true`): the CO2 values in all variants without a sensor board (SCD43 / SGP41 + SHT45), i.e. `radar_only`, `NTConly` and the `nosensor` variants; NTC and efficiency sensors in the `nosensor` variants (`nosensor`, `v2_nosensor`, `nosensor_btproxy`). The radar entities only exist in `ventosync.yaml` and `ventosync_radar_only.yaml`.

> [!NOTE]
> **Room-wide** settings are shared by all devices of the room over ESP-NOW. A device takes over a value from another device only inside the range listed here (the HA slider range); since *1.1.6* this applies to every room-wide number, before that the CO2 setpoint was taken over up to 5000 ppm and the humidity setpoint from 0 %. The list of room-wide settings and their ranges is `components/ventilation_logic/room_settings.h`.

## 1. Control & Operating Mode

* **`fan.ventosync_hrv`** ("VentoSync HRV", YAML ID `ventosync_hrv_fan`)
  * *Type:* Fan (10 speed steps, presets = operating modes)
  * *Documentation:* Standard HA fan entity for dashboards and voice assistants: on/off (room-wide, *on* restores the last active mode), 10 speed steps (10 % … 100 % = level 1 … 10; in Smart-Automatik a speed change starts the level override), preset = operating mode (the four active modes; `Aus` = fan turned off).
* **`select.luftermodus`** ("Lüftermodus", YAML ID `luefter_modus`)
  * *Type:* Select
  * *Documentation:* Operating mode: `Smart-Automatik`, `Wärmerückgewinnung`, `Durchlüften`, `Stoßlüftung`, `Aus` — room-wide. Details: [Operating Modes](en_operating-modes.md).
* **`number.lufter_intensitat`** ("Lüfter Intensität", YAML ID `fan_intensity_display`)
  * *Type:* Number (1–10)
  * *Documentation:* Manual fan level. In Smart-Automatik it shows the automatic's level; changing it (here or in the web dashboard) starts the room-wide **level override** like the Level button (see `number.smart_automatik_ubersteuerung_dauer`).
* **`sensor.lufter_drehzahl`** ("Lüfter Drehzahl", YAML ID `fan_rpm`)
  * *Type:* Sensor (RPM, negative while extracting)
  * *Documentation:* With *Lüftertyp* AxiRev always the measured tacho speed (0 while the rotor stands still, unknown for
    readings above 6000 RPM). With the original fan: a plausible tacho reading,
    otherwise estimated as speed fraction × 4200 RPM (also for readings above 6000 RPM, noise on an open tacho input).
* **`binary_sensor.lufter_storung`** ("Lüfter Störung", YAML ID `fan_fault`, since 1.6.0)
  * *Type:* Binary sensor (problem)
  * *Documentation:* On while the AxiRev 126 stands still or runs far too slowly although it is commanded to run; the device also sends a push message. *Unknown* with the original fan. Details: [fan monitoring](en_comfort-and-safety-features.md#-fan-monitoring-axirev-126).
* **`sensor.lufter_status`** ("Lüfter Status", YAML ID `fan_status`, since 1.6.0)
  * *Type:* Text sensor (diagnostic)
  * *Documentation:* Finding of the fan monitoring in plain text (German), e.g. `In Ordnung` (OK) or `Steht still oder kein Drehzahlsignal` (stands still or no speed signal).
* **`sensor.lufter_pwm`** ("Lüfter PWM", YAML ID `fan_pwm_percent`)
  * *Type:* Sensor (%)
  * *Documentation:* Current PWM duty cycle (50 % = standstill, < 50 % extract, > 50 % supply). The values per level depend
    on `select.luftertyp`.
* **`sensor.lufter_richtung`** ("Lüfter Richtung", YAML ID `direction_display`)
  * *Type:* Text Sensor
  * *Documentation:* Current airflow direction: `Zuluft (Rein)`, `Abluft (Raus)` or `Stillstand`.
* **`number.durchluften_dauer_min`** ("Durchlüften Dauer (min)", YAML ID `vent_timer`)
  * *Type:* Number (0–120 min, step 5, default 30), room-wide
  * *Documentation:* Duration of the manual `Durchlüften` mode; afterwards the room returns to the previous mode (since 1.8.0, before that always `Wärmerückgewinnung`). **0 = continuous operation** without a time limit. Not used by `Stoßlüftung` (fixed 15/105 min cycle) or by the automatic summer bypass.

## 2. Smart-Automatik (Sensor-driven Regulation)

* **`number.smart_automatik_co2_grenzwert`** ("Smart-Automatik: CO2 Grenzwert", YAML ID `auto_co2_threshold`)
  * *Type:* Number (400–2000 ppm, step 50, default 1000), room-wide
  * *Documentation:* CO2 setpoint of the PID controller. CO2 regulation is always active in Smart-Automatik and has priority over humidity.
* **`number.smart_automatik_feuchte_grenzwert`** ("Smart-Automatik: Feuchte Grenzwert", YAML ID `auto_humidity_threshold`)
  * *Type:* Number (40–100 %, step 5, default 60), room-wide
  * *Documentation:* Relative humidity above which the ventilation increases (suppressed when the outdoor air is more humid, enthalpy guard).
* **`number.smart_automatik_min_lufterstufe`** ("Smart-Automatik Min Lüfterstufe", YAML ID `automatik_min_luefterstufe`)
  * *Type:* Number (1–3, default 2), room-wide
  * *Documentation:* Basic ventilation (mold protection) — the automatic never goes below this level.
* **`number.smart_automatik_max_lufterstufe`** ("Smart-Automatik Max Lüfterstufe", YAML ID `automatik_max_luefterstufe`)
  * *Type:* Number (5–10, default 7), room-wide
  * *Documentation:* Upper limit (e.g. noise protection) for the automatic. Does not limit a level override (Level button).
* **`sensor.automatik_ubersteuerung_restzeit`** ("Automatik-Übersteuerung Restzeit", YAML ID `auto_override_remaining`)
  * *Type:* Sensor (min, updated every 30 s), room-wide state
  * *Documentation:* Remaining time of the level override started in Smart-Automatik with the Level button, the `Lüfter Intensität` slider, the fan entity speed or the web dashboard (room-wide). `0` = the automatic regulates. Ended early by a mode change. See [📄 Smart Automatic Logic](en_smart-automatic-logic.md#7-level-override-level-button).
* **`number.smart_automatik_sommerkuhlung_schwelle`** ("Smart-Automatik: Sommerkühlung Schwelle", YAML ID `auto_summer_cooling_threshold`)
  * *Type:* Number (18–30 °C, default 22), config, room-wide (since 0.10.54)
  * *Documentation:* Indoor temperature above which the summer bypass (free cooling via `Durchlüften`) may start. Synced over ESP-NOW like the other Smart-Automatik sliders, so all devices of a room start the bypass at the same temperature. Details: [Smart-Automatik Logic](en_smart-automatic-logic.md).
* **`number.smart_automatik_ubersteuerung_dauer`** ("Smart-Automatik: Übersteuerung Dauer", YAML ID `auto_override_duration`)
  * *Type:* Number (30–300 min, step 5, default 60), config, room-wide
  * *Documentation:* How long a level chosen in Smart-Automatik (Level button, HA slider / fan speed, web dashboard) overrides the automatic. Applies to the next override; a running one keeps its remaining time. See [📄 Smart Automatic Logic](en_smart-automatic-logic.md#7-level-override-level-button).
* **`switch.nachtbetrieb`** ("Nachtbetrieb", YAML ID `night_switch`, since 1.8.0)
  * *Type:* Switch (default off), configuration, room-wide
  * *Documentation:* Limits Smart-Automatik to `Nacht Stufe` between `Nacht Beginn` and `Nacht Ende`. See [📄 Smart-Automatik Logic](en_smart-automatic-logic.md#11-night-mode-nachtbetrieb-since-180).
* **`number.nacht_stufe`** ("Nacht Stufe", YAML ID `night_level`, since 1.8.0)
  * *Type:* Number (1–5, default 3), configuration, room-wide
  * *Documentation:* Highest level of the automatic at night. If it is below the minimum level, it applies at night instead.
* **`time.nacht_beginn`** / **`time.nacht_ende`** ("Nacht Beginn" / "Nacht Ende", YAML IDs `night_start` / `night_end`, since 1.8.0)
  * *Type:* Time (default 22:00 / 06:00), configuration, room-wide
  * *Documentation:* Period of the night mode in local time, may cross midnight. Equal times = no limit.
* **`number.radar_lufter_anpassung`** ("Radar Lüfter-Anpassung", YAML ID `auto_presence_slider`)
  * *Type:* Number (-5 … +5, `0` = off), config, room-wide
  * *Documentation:* Levels added to the base level in the **manual** modes while radar presence is detected anywhere in the room (any device's LD2450, shared via ESP-NOW). Not applied without presence and never in Smart-Automatik.

**Inputs from Home Assistant** (must exist in HA; read by the firmware, not created by it): `sensor.outdoor_humidity` (outdoor relative humidity for the enthalpy guard), optionally `sensor.outdoor_temperature` (reference for the [outdoor temperature](en_heat-recovery-and-efficiency.md#outdoor-temperature-since-170), since 1.7.0) and `binary_sensor.sommerbetrieb` (summer mode switch for the summer bypass; since 1.1.10 it must reach the Master of the room).

### Smart Climate Control (HVAC Coordination)

Modifier for `Smart-Automatik` while the room air conditioner is active. Full description: [📄 Smart Climate Control — HVAC Coordination](en_smart-climate-control.md).

* **`switch.klima_koordination`** ("Klima-Koordination", YAML ID `smart_climate_control`)
  * *Type:* Switch (config, persisted), room-wide
  * *Documentation:* Enables the HVAC coordination for the whole room. While Home Assistant reports the AC as active (API action `set_ac_active`, pushed to any device of the room), the automatic switches to a CO2-only loop with a relaxed setpoint, a fan level cap and enforced heat recovery. Default: off.
* **`number.klima_koordination_co2_grenzwert`** ("Klima-Koordination: CO2 Grenzwert", YAML ID `hvac_co2_threshold`)
  * *Type:* Number (800–1500 ppm, default 1200), config, room-wide
  * *Documentation:* Relaxed CO2 setpoint while the AC is active; also the release threshold of the CO2 emergency.
* **`number.klima_koordination_max_lufterstufe`** ("Klima-Koordination: Max Lüfterstufe", YAML ID `hvac_max_fan_level`)
  * *Type:* Number (1–5, default 3), config, room-wide
  * *Documentation:* Hard fan level cap while the AC is active.
* **`number.klima_koordination_co2_notfallgrenze`** ("Klima-Koordination: CO2 Notfallgrenze", YAML ID `hvac_emergency_co2`)
  * *Type:* Number (1200–2000 ppm, default 1500), config, room-wide
  * *Documentation:* CO2 level at which the normal automatic regulation resumes regardless of the AC state (kept at least 100 ppm above the relaxed setpoint).
* **`sensor.klima_koordination_status`** ("Klima-Koordination Status", YAML ID `hvac_status`)
  * *Type:* Text Sensor (diagnostic)
  * *Documentation:* `Deaktiviert`, `Inaktiv (kein Smart-Automatik)`, `Bereit (Klima aus)`, `Aktiv (gedrosselt)`, `Notfall (CO2)`, `Notfall (Feuchte)`, `Ausgesetzt (kein CO2-Wert im Raum)`.
* **`binary_sensor.klima_aktiv_ha_signal`** ("Klima aktiv (HA-Signal)", YAML ID `hvac_ac_active`)
  * *Type:* Binary Sensor (diagnostic)
  * *Documentation:* AC state last pushed by HA to this device (expires after 15 min without a new push). The coordinator also honours the AC state a peer of the room received.

### Window Guard

Room-wide ventilation pause while a window is open. Setup: [📄 Window Guard Setup](en_window-guard-ha-setup.md).

* **`binary_sensor.fenster_offen_ha_signal`** ("Fenster offen (HA-Signal)", YAML ID `window_locked`)
  * *Type:* Binary Sensor (diagnostic)
  * *Documentation:* Window state last pushed by HA via the API action `set_window_open` (expires after 15 min → treated as closed). Peers' window states are honoured as well.
* **`sensor.fenstersperre_aktiv`** ("Fenstersperre Aktiv", YAML ID `window_guard_status`)
  * *Type:* Text Sensor (`Ja` / `Nein`)
  * *Documentation:* Resulting room-wide lock (engaged after 5 s of "open").
* **`switch.fenstersperre_ignorieren`** ("Fenstersperre ignorieren", YAML ID `ignore_window_guard_switch`)
  * *Type:* Switch (config, persisted, per device)
  * *Documentation:* Excludes this device from the window lock.

## 3. Sensor Data & Climate

### Combined & Calculated Values
* **`sensor.effektiver_co2_wert`** ("Effektiver CO2 Wert", YAML ID `effective_co2`) — CO2 used by the regulation: SCD43 (NDIR); in the `sgp41` variants the CO2 equivalent of the SGP41 VOC index.
* **`sensor.co2_bewertung`** ("CO2 Bewertung", YAML ID `effective_co2_bewertung`) — qualitative rating of the CO2 value.
* **`sensor.wrg_effizienz`** ("WRG Effizienz", YAML ID `heat_recovery_efficiency`) — measured heat recovery efficiency (%), mean of the last 5 supply air phases (since 1.5.1), *unknown* outside heat recovery, see [Heat Recovery & Efficiency](en_heat-recovery-and-efficiency.md).
* **`sensor.wrg_effizienz_zyklus`** ("WRG Effizienz (Zyklus)") / **`sensor.wrg_energie_zyklus`** ("WRG Energie (Zyklus)") — efficiency and recovered energy (Wh) of the last push-pull cycle.
* **`sensor.temp_zuluft_nach_wrg`** ("Temp. Zuluft (nach WRG)", YAML ID `temp_zuluft_wrg`, since 0.10.51) — temperature of the air blown into the room after the ceramic exchanger: mean of the indoor NTC over the last intake phase, updated at the end of every intake phase in heat recovery mode (incl. Smart-Automatik), *unknown* in the other modes. Since 1.7.1 corrected by the share `Außenfühler Wärmeeinfluss`. Together with the outdoor and extract air it shows what the heat recovery gains, see [Heat Recovery & Efficiency](en_heat-recovery-and-efficiency.md#supply-air-temperature-after-heat-recovery).
* **`sensor.wrg_referenz_messpunkt`** ("WRG Referenz-Messpunkt", YAML ID `wrg_reference_sensor`) — reference of the efficiency measurement; always reports `NTC Sensoren` (diagnostic, no other source is used).

### Automatik-Status & Event (since 0.10.38)
* **`sensor.automatik_status`** ("Automatik-Status", YAML ID `automatik_status`) — what the fan is doing and why, e.g. `CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5`, `NOx-Stoßlüftung: Index 85 → Stufe 7`, `CO2-Intensivlüftung: 1250 ppm (Ziel 800) → Stufe 7` (1.4.0), `Pausiert: Fenster offen`, `Manuell: Wärmerückgewinnung → Stufe 5`, `Frostschutz (-12,0 °C außen): Stoßlüftung auf 5 min verkürzt → Stufe 1` (1.3.0). See [Smart Automatic Logic §9](en_smart-automatic-logic.md#9-automatik-status-automatik-grund--ha-event-since-01038).
* **`sensor.automatik_grund`** ("Automatik-Grund", YAML ID `automatik_grund`) — reason as a stable key: `aus`, `urlaub`, `fenster`, `frostschutz` (1.3.0), `manuell`, `nox`, `co2_intensivlueftung` (1.4.0), `co2_notfall`, `schimmelschutz`, `uebersteuerung`, `keine_daten`, `co2`, `feuchte`, `grundlueftung`.
* **`event.luftung_ereignis`** ("Lüftung Ereignis", YAML ID `lueftung_ereignis`) — HA event entity: fires the new reason key once it has persisted 30 s, and `nox_abbruch_aussenluft` / `nox_abbruch_max_dauer` immediately when a NOx boost is aborted.

### CO2 Intensive Ventilation (since 1.4.0)
Three **room-wide** settings (config, persisted) of Smart-Automatik: if the CO2 stays too high despite a high fan level, the room ventilates in one direction without heat recovery. Sequence and interplay: [Smart Automatic Logic §10](en_smart-automatic-logic.md#10-co2-intensive-ventilation-since-140).
* **`number.co2_intensivluftung_startwert`** ("CO2-Intensivlüftung: Startwert", YAML ID `co2_boost_start`) — CO2 value that starts it once it has been exceeded for 15 min despite a high level, 1000–2000 ppm, step 50, default 1200.
* **`number.co2_intensivluftung_zielwert`** ("CO2-Intensivlüftung: Zielwert", YAML ID `co2_boost_target`) — CO2 value that ends it, 600–950 ppm, step 50, default 800.
* **`number.co2_intensivluftung_hochstdauer`** ("CO2-Intensivlüftung: Höchstdauer", YAML ID `co2_boost_duration`) — latest end, 30–120 min, step 5, default 60; followed by at least 30 min of heat recovery.

### NOx Boost (since 0.10.38)
* **`switch.nox_stossluftung`** ("NOx-Stoßlüftung", YAML ID `nox_boost_switch`) — enables the NOx boost in Smart-Automatik, **room-wide** (config, persisted, default off). All variants carry it so the room's Master follows the boost.
* **`number.nox_stossluftung_schwelle`** ("NOx-Stoßlüftung: Schwelle", YAML ID `nox_boost_threshold`) — NOx index that starts the boost, 20–100, step 5, default 20 (config, per device, `sgp41` variants only).

### Hardware Sensors
* **SCD43** (precision CO2, `ventosync` / `ventosync_scd43_only` / `ventosync_v2_scd43_only`): `sensor.scd41_co2`, `sensor.scd41_temperatur`, `sensor.scd41_luftfeuchtigkeit`
* **SGP41 + SHT45 board** (`ventosync_sgp41` / `ventosync_v2_sgp41` only): `sensor.sht45_temperatur`, `sensor.sht45_luftfeuchtigkeit` (room temperature / humidity for the regulation), `sensor.sgp41_voc_index`, `sensor.sgp41_nox_index` (Sensirion index 1–500, 100 / 1 = normal; the VOC index feeds the CO2 equivalent, the NOx index the [NOx boost](#nox-boost-since-01038)), `sensor.sgp41_voc_co2_aquivalent` ("SGP41 VOC CO2-Äquivalent", VOC index mapped to 400–2200 ppm, feeds `Effektiver CO2 Wert`)
* **`binary_sensor.co2_sensor_storung`** ("CO2-Sensor Störung", SCD43 variants) / **`binary_sensor.voc_sensor_storung`** ("VOC-Sensor Störung", `sgp41` variants), YAML ID `air_sensor_fault`, since 1.1.9 — on when this device's sensor delivers no valid value for 5 minutes (about 7 minutes after a failure in operation). Variants without a sensor board do not have the entity. A sensor variant running without a board attached keeps it on permanently.
* **`binary_sensor.temperatur_feuchtesensor_storung`** ("Temperatur-/Feuchtesensor Störung", YAML ID `climate_sensor_fault`, `sgp41` variants only, since 1.6.0) — the same for the SHT45. Since 1.6.0 the device also sends a [push message](en_comfort-and-safety-features.md#-sensor-failure--humidity-warning) for every sensor failure.
* **`binary_sensor.hohe_luftfeuchtigkeit`** ("Hohe Luftfeuchtigkeit", YAML ID `humidity_alarm`, variants with a sensor board, since 1.6.0) — [humidity warning](en_comfort-and-safety-features.md#-sensor-failure--humidity-warning): on when the room humidity has been too high for 2 hours.
* **`number.feuchte_warnung_ab`** ("Feuchte-Warnung ab", YAML ID `humidity_alarm_threshold`, since 1.6.0) — its threshold, 60–85 %, default 70 % (config, per device). Below 5 °C outdoors it applies 5 points lower.
* **BMP390** (precision pressure): `sensor.bmp390_luftdruck`, `sensor.bmp390_temperatur` (board temperature next to the power supply, well above the room temperature — not a room sensor)
* **NTC thermistors** (air in the tube): `sensor.temp_abluft_innen` ("Temp. Abluft (Innen)"), `sensor.temp_zuluft_aussen` ("Temp. Zuluft (Außen)"), plus the diagnostic `…_raw` values
* **`sensor.aussentemperatur`** ("Außentemperatur", YAML ID `outdoor_temp`, since 1.7.0) — reference from Home Assistant or the outdoor NTC corrected for the room heat, see [Outdoor Temperature](en_heat-recovery-and-efficiency.md#outdoor-temperature-since-170). `sensor.temp_zuluft_aussen` stays the uncorrected reading. Hidden in the `nosensor` variants.
* **`sensor.aussentemperatur_quelle`** ("Außentemperatur Quelle", YAML ID `outdoor_temp_source`, since 1.7.0, diagnostic) — `Home Assistant`, `Außenfühler, korrigiert`, `Außenfühler` or `Kein Messwert`.
* **`number.aussenfuhler_warmeeinfluss`** ("Außenfühler Wärmeeinfluss", YAML ID `outdoor_sensor_share`, since 1.7.0) — share of the room heat in the reading of the outdoor NTC, 0–60 %, default 0 = no correction (config, per device). With a reference the device learns the value itself.

## 4. Radar / Presence (HLK-LD2450)

Only in the variants with the radar (`ventosync` / `ventosync_radar_only`).

* **`binary_sensor.radar_anwesenheit`** ("Radar Anwesenheit") — presence detected
* `binary_sensor.radar_bewegung` ("Radar Bewegung"), `binary_sensor.radar_stillstand` ("Radar Stillstand"), `sensor.radar_anzahl_ziele` ("Radar Anzahl Ziele")

## 5. Maintenance & Hardware

* **`binary_sensor.filterwechsel_alarm`** ("Filterwechsel Alarm", YAML ID `filter_change_alarm`) — on after 8,760 fan operating hours or 3 years since the last filter change. Setup: [Filter Change Alarm](en_filter-change-alarm-ha-setup.md).
* **`binary_sensor.filter_bald_faellig`** ("Filter bald fällig", YAML ID `filter_change_soon`) *(1.8.0)* — on during the last 14 days before the filter change; a push message is sent once.
* **`sensor.filter_betriebstage`** ("Filter Betriebstage", YAML ID `filter_operating_days_sensor`) — operating days since the last filter change (diagnostic).
* **`button.filterwechsel_reset`** ("Filterwechsel (Reset)", YAML ID `filter_reset_btn`) — resets the counter after a filter change (config).
* **`button.esp_neustart_erzwingen`** ("ESP Neustart erzwingen", YAML ID `force_restart_button`) — restarts the ESP32 (config).
* **`number.maximale_led_helligkeit`** ("Maximale LED Helligkeit", YAML ID `led_max_brightness_config`) — maximum panel LED brightness, 5–100 % (default 80 %), room-wide.
* **`switch.kindersicherung`** ("Kindersicherung", YAML ID `child_lock_switch`) — locks the panel buttons of this device (config, persisted). See [Comfort & Safety](en_comfort-and-safety-features.md#-child-protection-mode).

The panel LEDs themselves are driven by the firmware and are **not** exposed as light entities.

**Bluetooth proxy (experimental, only `ventosync_nosensor_btproxy.yaml`):**

* **`switch.bluetooth_proxy`** ("Bluetooth Proxy", YAML ID `bt_proxy_switch`) — turns the Home Assistant Bluetooth proxy of this device on/off (config, persisted, default off, per device). Off releases the BLE stack (RAM, airtime). See [Bluetooth Proxy](en_bluetooth-proxy.md).

## 6. Vacation Mode

* **`select.urlaubsmodus_betriebsmodus`** ("Urlaubsmodus Betriebsmodus") — mode during vacation (default `Stoßlüftung`), config, room-wide.
* **`number.urlaubsmodus_intensitat`** ("Urlaubsmodus Intensität") — level during vacation (1–10, default 1), config, room-wide.
* Switched by the HA helper `input_boolean.ventosync_vacation_mode` (substitution `vacation_sensor_id`); the Master applies it for the room. Setup: [Vacation Mode](en_vacation-mode-ha-setup.md).

## 7. Setup, Network & Diagnostics

(Mainly needed for the initial configuration after installing the hardware.)

* **`number.id_stockwerk`**, **`number.id_raum`**, **`number.id_gerat`** ("ID Stockwerk" / "ID Raum" / "ID Gerät", config) — floor (0–9), room (0–10) and device ID (1–25), each default 1; do not use floor or room 0 (no peer discovery). Devices with the same floor + room form a room group; device ID 1 is the Master.
* **`text.geratename`** ("Gerätename", config, *0.10.60*) — readable device name, e.g. `VentoSync - DG Büro` (max. 31 bytes, empty = none, stored in NVS). The web dashboard shows it as its title and on the device cards, and the device sends it to its room's peers over ESP-NOW (protocol v16), so their dashboards show it too. The device cannot read the name from HA's device registry — set it here or in the web dashboard (*Gerätekonfiguration*).
* **`select.gerate_phase_a_b`** ("Geräte-Phase (A|B)", YAML ID `config_phase`) — Phase A starts with supply air, Phase B with extract air (push-pull pairs need one of each).
* **`select.luftertyp`** ("Lüftertyp", YAML ID `config_fan_type`, config, *1.1.0*) — the fan installed in this device:
  `VentoMaxx Original (ebm-papst 4412)` (default) or `ebm-papst AxiRev 126`. Selects the PWM characteristic, the airflow
  per level and the volume flow used for the recovered energy. Per device (stored in NVS, not synced to the room) and not
  reset by *Auf Standardwerte zurücksetzen*. Profiles: [Hardware & Wiring → Fan types](en_hardware-and-wiring.md#fan-types-lüftertyp).
* **`button.auf_standardwerte_zurucksetzen`** ("Auf Standardwerte zurücksetzen", config) — resets floor, room and device ID and the phase; the web dashboard then offers its setup wizard again (0.10.56).
* **`update.firmware_update`** ("Firmware Update") — new GitHub releases; installing from here keeps all settings. The web dashboard offers the same update since *1.2.0*. After the update from ≤ 1.1.x to 1.2.0 Home Assistant asks once per device to confirm that the encryption key was removed (README *OTA Security*).
* **`button.force_espnow_discovery`** ("Force ESPNOW Discovery", diagnostic) — searches for peers of the room.
* **`number.sync_intervall`** ("Sync Intervall", YAML ID `sync_interval_config`) — Master heartbeat interval over ESP-NOW, room-wide (1–5 min, default 1; up to *0.11.2* 1–360 min — longer intervals let peers time out between two heartbeats, larger stored or received values are lowered to 5 min).
* **`sensor.gerate_konfiguration`** ("Geräte-Konfiguration"), **`sensor.id_stockwerk`**, **`sensor.id_raum`**, **`sensor.id_gerat`** — active IDs and phase (diagnostic).
* **`sensor.esp_now_peers`** ("ESP-NOW Peers") and **`switch.esp_now_peerprufung`** ("ESP-NOW Peerprüfung") — known peers of the room; the peer check survives a reboot since *1.0.0*.
* System: `sensor.wlan_signal`, `sensor.wlan_kanal`, `sensor.laufzeit`, `sensor.freier_speicher_ram`, `sensor.watchdog_restarts`, `sensor.internal_esp32_c6_temperature`, `sensor.ip_adresse`, `sensor.wlan_ssid`, `sensor.esphome_version`, `sensor.projektversion`, `update.firmware_update`.
  `sensor.watchdog_restarts` ("Watchdog Restarts") counts the restarts forced by the brain-freeze watchdog (main loop
  silent for 10 min); stored in NVS, published every 60 s.

## 8. Flash Memory & Lifetime (NVS)

To protect the ESP32 flash from premature wear, high-frequency data is buffered in RAM:

* **Filter operating hours:** written to NVS at most every **8 hours** (after a sudden power loss at most the last 8 h of runtime are lost).
* **Settings** (mode, sliders, switches): stored when they change.
