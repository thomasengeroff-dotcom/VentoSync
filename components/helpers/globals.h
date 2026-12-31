// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.
//
// File:        globals.h
// Description: Global component pointers and constants.
// Author:      Thomas Engeroff
// Created:     2026-03-29
// Modified:    2026-12-31
// ==========================================================================
#pragma once

/// @file globals.h
/// @brief Central extern registry of the ESPHome entities, shared runtime state
/// and forward declarations for the helper headers included by the YAML lambdas.
///
/// NOTE (Bug #8 FIXED): All component pointers below use `extern` so this
/// header can be compiled standalone. The actual definitions live in the
/// ESPHome-generated main.cpp as `static` variables; because this file is
/// #included directly from main.cpp, they are visible without linkage issues.

#include "esp_mac.h"
#include "esp_now.h"
#include "esp_wifi.h"
#include "esphome.h"
#include <algorithm>
#include <array>
#include <deque>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <utility>
#include <vector>


// Core and Component Headers
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/globals/globals_component.h"
#include "esphome/components/homeassistant/sensor/homeassistant_sensor.h"
#include "esphome/components/homeassistant/binary_sensor/homeassistant_binary_sensor.h"
#include "esphome/components/light/light_state.h"
#include "esphome/components/ntc/ntc.h"
#include "esphome/components/output/float_output.h"
#include "esphome/components/script/script.h"
#include "esphome/components/sntp/sntp_component.h"
#include "esphome/components/template/datetime/template_time.h"
#include "esphome/components/template/number/template_number.h"
#include "esphome/components/template/select/template_select.h"
#include "esphome/components/template/sensor/template_sensor.h"
#include "esphome/components/template/switch/template_switch.h"
#include "esphome/components/template/text_sensor/template_text_sensor.h"

// Custom Component Header
#include "esphome/components/pid/pid_climate.h"
#include "esphome/components/ventilation_group/ventilation_group.h"
#include "esphome/components/ventilation_logic/ventilation_logic.h"
#include "esphome/components/ventilation_logic/hvac_coordinator.h"
#include "esphome/components/ventilation_logic/room_fusion.h"
#include "esphome/components/ventilation_logic/co2_boost.h"
#include "esphome/components/ventilation_logic/mode_return.h"
#include "esphome/components/ventilation_logic/night_mode.h"
#include "esphome/components/ventilation_logic/nox_boost.h"
#include "esphome/components/ventilation_logic/auto_status.h"
#include "esphome/components/ventilation_logic/fan_monitor.h"
#include "esphome/components/ventilation_logic/humidity_alarm.h"
#include "esphome/components/ventilation_logic/auto_level.h"
#include "esphome/components/ventilation_logic/summer_bypass.h"
#include "esphome/components/ventilation_logic/frost_guard.h"
#include "esphome/components/ventilation_logic/outdoor_temp.h"
#include "esphome/components/ventilation_logic/hrv_efficiency.h"

// --- Constants ---------------------------------------------------------
// Summer bypass thresholds: ventosync::summer (summer_bypass.h).

/// After switching into Smart-Automatik the CO2/humidity PID outputs are still
/// stale for a few cycles. Hold the fan at the minimum level for this long
/// (~1.5 CO2 PID cycles at the SCD4x's 5-30 s update rate).
static constexpr uint32_t MODE_SWITCH_HOLDOFF_MS = 15000u;



// --- Operating Mode Name Constants -------------------------------------
// Single source of truth for mode name strings.
// IMPORTANT: Must match `luefter_modus` select options in ui_controls.yaml EXACTLY.
// Index order: 0=Smart-Automatik, 1=WRG, 2=Durchlüften, 3=Stoßlüftung, 4=Aus
static constexpr const char *MODE_NAME_AUTO       = "Smart-Automatik";
static constexpr const char *MODE_NAME_WRG        = "Wärmerückgewinnung";
static constexpr const char *MODE_NAME_VENT       = "Durchlüften";
static constexpr const char *MODE_NAME_BOOST      = "Stoßlüftung";
static constexpr const char *MODE_NAME_OFF        = "Aus";

/// @brief All mode names indexed by mode index (0–4), for array-based lookup.
static constexpr const char *MODE_NAMES[] = {
    MODE_NAME_AUTO,   // 0
    MODE_NAME_WRG,    // 1
    MODE_NAME_VENT,   // 2
    MODE_NAME_BOOST,  // 3
    MODE_NAME_OFF,    // 4
};
static_assert(sizeof(MODE_NAMES) / sizeof(MODE_NAMES[0]) == 5,
              "MODE_NAMES array size must match number of operating modes");
/// @brief Mode index of "Smart-Automatik".
static constexpr int MODE_INDEX_AUTO = 0;
/// @brief Mode index of "Wärmerückgewinnung" (fallback for invalid indices).
static constexpr int MODE_INDEX_WRG = 1;
/** @brief Index of "Durchlüften" in MODE_NAMES. */
static constexpr int MODE_INDEX_VENT = 2;
/// @brief Mode index of "Aus" (fan stopped, room-wide like every other mode).
static constexpr int MODE_INDEX_AUS = 4;
/// @brief Number of operating modes (valid indices: 0 … MODE_INDEX_COUNT - 1).
static constexpr int MODE_INDEX_COUNT = static_cast<int>(sizeof(MODE_NAMES) / sizeof(MODE_NAMES[0]));
static_assert(MODE_INDEX_AUS == MODE_INDEX_COUNT - 1, "\"Aus\" must be the last mode index");
static_assert(MODE_INDEX_COUNT == ventosync::packet::MODE_INDEX_COUNT,
              "MODE_NAMES must match the mode indices accepted on the wire (ventilation_packet.h)");
static_assert(MODE_INDEX_AUTO == ventosync::packet::MODE_INDEX_AUTO,
              "Smart-Automatik must use the same mode index on the wire (ventilation_packet.h)");

// --- Binary Peer Cache (Runtime) ----------------------------------------
/// @brief Runtime peer entry for fast MAC lookup during send operations.
/// Uses linear scan over std::vector (O(n), negligible for typical 2-4 peers).
/// The NVS-backed espnow_peers string remains the persistent source of truth.
struct PeerEntry {
  std::array<uint8_t, 6> mac;
  uint32_t last_seen;   ///< millis() timestamp of last successful interaction
  uint8_t fail_count;   ///< consecutive unicast send failures
};

inline std::vector<PeerEntry> peer_cache;
/// True if peer_cache changed since the last successful NVS write and the
/// write is still waiting for the throttle window to elapse.
inline bool peer_nvs_write_pending = false;

// --- Thread-Safe ESP-NOW Receive Queue ------------------------------------
/// @brief Incoming packet captured from the WiFi task for deferred processing.
/// The WiFi/ESP-NOW callback must not perform heavy operations (flash writes,
/// memory allocation, peer registration) because it runs in a high-priority
/// interrupt-like context. Instead we copy the raw data here and process it
/// in the main ESPHome loop.
struct IncomingPacket {
  std::vector<uint8_t> data;       ///< Raw payload bytes.
  std::array<uint8_t, 6> src_mac;  ///< Sender MAC address.
};

/// Maximum number of queued packets before dropping (prevents OOM under flood).
inline constexpr size_t RX_QUEUE_MAX_DEPTH = 32;

/// Mutex protecting rx_queue. Acquired briefly by WiFi task (push) and main loop (drain).
inline std::mutex rx_queue_mutex;
/// FIFO queue of packets waiting for main-loop processing.
inline std::queue<IncomingPacket> rx_queue;

// --- Thread-Safe ESP-NOW Send-ACK Event Queue (K-1 Fix) -------------------
/// @brief ACK result event enqueued by the WiFi-task send callback.
/// The callback MUST NOT mutate peer_cache directly (Data Race risk) — it
/// only pushes a PeerEvent here; the main loop drains and applies mutations.
struct PeerEvent {
  std::array<uint8_t, 6> mac;
  enum class Type : uint8_t { SEND_OK, SEND_FAIL } type;
};

/// Mutex protecting peer_event_queue (write: WiFi task, read: main loop).
inline std::mutex peer_event_mutex;
/// FIFO queue of send-ACK results waiting for main-loop processing.
inline std::queue<PeerEvent> peer_event_queue;

// --- Component pointer declarations (extern) ---------------------------
// FIXED #8: All pointers are declared `extern` so this header can be compiled
// independently. The definitions are the `static` variables in
// ESPHome-generated main.cpp, visible here because we are #included from
// main.cpp.

/// @name Global variables
/// @{
extern esphome::globals::GlobalsComponent<bool>
    *const ventilation_enabled; ///< Ventilation enabled flag.
extern esphome::globals::RestoringGlobalsComponent<int>
    *const current_mode_index; ///< Active mode index (0–4, 4 = "Aus").
extern esphome::globals::RestoringGlobalsComponent<int>
    *const last_active_mode_index; ///< Last non-"Aus" mode index (0–3).
extern esphome::globals::RestoringGlobalsComponent<int>
    *const vent_return_mode_index; ///< Mode after the Durchlüften timer (mode_return.h).
extern esphome::globals::RestoringGlobalsComponent<int> *const vacation_state;
extern esphome::globals::RestoringGlobalsComponent<int>
    *const fan_intensity_level; ///< Fan intensity (1–10).
extern esphome::globals::RestoringGlobalsComponent<int>
    *const automatik_min_fan_level; ///< Min fan level for auto control (moisture
                              ///< protection).
extern esphome::globals::RestoringGlobalsComponent<int>
    *const automatik_max_fan_level; ///< Max fan level for auto control (noise limit).

extern esphome::globals::RestoringGlobalsComponent<bool> *const auto_mode_active;
extern esphome::globals::RestoringGlobalsComponent<int> *const auto_co2_threshold_val;
extern esphome::globals::RestoringGlobalsComponent<int>
    *const auto_humidity_threshold_val;
extern esphome::globals::RestoringGlobalsComponent<int>
    *const auto_presence_val; ///< Presence offset (-5…+5, room-wide, manual modes only).
extern esphome::globals::RestoringGlobalsComponent<int>
    *const summer_cooling_threshold; ///< Indoor temp threshold for summer cooling (°C, room-wide, ESP-NOW synced).
extern esphome::template_::TemplateNumber
    *const auto_summer_cooling_threshold; ///< HA number "Smart-Automatik: Sommerkühlung Schwelle".
extern esphome::globals::RestoringGlobalsComponent<int>
    *const auto_override_duration_val; ///< Level override duration (30-300 min, room-wide, ESP-NOW synced).
extern esphome::template_::TemplateNumber
    *const auto_override_duration; ///< HA number "Smart-Automatik: Übersteuerung Dauer".
extern esphome::template_::TemplateSensor
    *const auto_override_remaining; ///< HA sensor "Automatik-Übersteuerung Restzeit" (min).
/// CO2 intensive ventilation ("CO2-Intensivlüftung", room-wide, ESP-NOW synced):
/// start value (ppm), target value (ppm), maximum duration (min) and their HA numbers.
extern esphome::globals::RestoringGlobalsComponent<int> *const co2_boost_start_val;
extern esphome::globals::RestoringGlobalsComponent<int> *const co2_boost_target_val;
extern esphome::globals::RestoringGlobalsComponent<int> *const co2_boost_duration_val;
extern esphome::template_::TemplateNumber *const co2_boost_start;
extern esphome::template_::TemplateNumber *const co2_boost_target;
extern esphome::template_::TemplateNumber *const co2_boost_duration;
/// "Nachtbetrieb" (room-wide, ESP-NOW synced): switch, maximum level, start / end
/// (minutes since midnight) and their HA entities. See night_mode.h.
extern esphome::globals::RestoringGlobalsComponent<bool> *const night_enabled_val;
extern esphome::globals::RestoringGlobalsComponent<int> *const night_level_val;
extern esphome::globals::RestoringGlobalsComponent<int> *const night_start_val;
extern esphome::globals::RestoringGlobalsComponent<int> *const night_end_val;
extern esphome::template_::TemplateSwitch *const night_switch;
extern esphome::template_::TemplateNumber *const night_level;
extern esphome::template_::TemplateTime *const night_start;
extern esphome::template_::TemplateTime *const night_end;
extern esphome::globals::GlobalsComponent<float> *const co2_pid_result;
extern esphome::globals::GlobalsComponent<float> *const humidity_pid_result;
extern esphome::globals::RestoringGlobalsComponent<float>
    *const filter_operating_hours;
extern esphome::globals::RestoringGlobalsComponent<int> *const filter_last_change_ts;
extern esphome::globals::RestoringGlobalsComponent<bool> *const filter_reminder_sent;
extern esphome::globals::RestoringGlobalsComponent<int> *const watchdog_restarts_count;
/// @}

/// @name Template UI components
/// @{
extern esphome::template_::TemplateSelectWithSetAction<false, false, false, 0>
    *const luefter_modus; ///< Mode selector (MODE_NAMES).
extern esphome::template_::TemplateNumber
    *const vent_timer; ///< Ventilation timer (minutes).
extern esphome::globals::RestoringGlobalsComponent<int>
    *const vent_timer_val; ///< Durchlüften duration (min, 0 = continuous, room-wide, ESP-NOW synced).
extern esphome::template_::TemplateNumber
    *const fan_intensity_display; ///< Fan intensity display number.
extern esphome::template_::TemplateNumber
    *const automatik_min_luefterstufe; ///< Min fan level for automated modes.
extern esphome::template_::TemplateNumber
    *const automatik_max_luefterstufe; ///< Max fan level for automated modes.
extern esphome::template_::TemplateNumber
    *const auto_presence_slider; ///< Presence compensation slider.
extern esphome::template_::TemplateNumber
    *const auto_co2_threshold; ///< CO2 automated threshold.
extern esphome::template_::TemplateNumber
    *const auto_humidity_threshold; ///< Humidity automated threshold.
extern esphome::template_::TemplateNumber
    *const sync_interval_config; ///< Time between auto-sync packets in minutes.
extern esphome::globals::RestoringGlobalsComponent<int>
    *const sync_interval_val; ///< Sync interval (min, room-wide, ESP-NOW synced).
extern esphome::template_::TemplateNumber
    *const config_floor_id; ///< Persistent Floor ID number.
extern esphome::template_::TemplateNumber
    *const config_room_id; ///< Persistent Room ID number.
extern esphome::template_::TemplateNumber
    *const config_device_id;
extern esphome::template_::TemplateSelectWithSetAction<false, true, true, 0>
    *const config_phase;
extern esphome::template_::TemplateSensor *const watchdog_restarts;
extern esphome::template_::TemplateTextSensor *const espnow_peers_display; ///< Peer list display.

namespace led_state {
  inline std::string last_master_effect = "__none__";
  /// Failure of the own sensor / fan: last time without one, first hour over.
  inline uint32_t device_error_since_ms = 0;
  inline bool device_error_hour_over = false;
  inline float last_master_brightness = -1.0f;
}
/// @}

extern esphome::globals::RestoringGlobalsComponent<bool>
    *const peer_check_enabled; ///< ESP-NOW peer check on/off.
extern esphome::template_::TemplateSwitch
    *const peer_check_switch; ///< HA switch for peer check.
extern esphome::template_::TemplateSwitch
    *const fan_direction; ///< Hardware fan direction switch.
extern esphome::globals::GlobalsComponent<bool>
    *const ui_active; ///< Flag if UI should be active / bright.
extern esphome::globals::RestoringGlobalsComponent<float>
    *const max_led_brightness; ///< Max brightness for LEDs.
extern esphome::globals::GlobalsComponent<bool>
    *const intensity_bounce_up; ///< True if we are cycling UP, false if DOWN.
extern esphome::globals::GlobalsComponent<bool>
    *const thermal_warning_active; ///< True if BMP390 detects >50°C.
/// Emergency stop of the fan on overheating (update_thermal_shutdown()).
namespace thermal_shutdown {
  inline bool active = false;
  inline uint32_t since_ms = 0;
}
extern esphome::globals::RestoringGlobalsComponent<bool>
    *const child_lock_active; ///< Child protection mode (Kindersicherung).
extern esphome::template_::TemplateSwitch
    *const child_lock_switch; ///< HA switch for child protection mode.

/// @name Scripts
/// @{
extern esphome::script::RestartScript<>
    *const update_leds; ///< Refreshes all status LEDs.
extern esphome::script::RestartScript<>
    *const ui_timeout_script; ///< UI 30s timeout script.
extern esphome::script::RestartScript<>
    *const fan_speed_update; ///< Re-applies fan speed.
extern esphome::script::SingleScript<float, int>
    *const set_fan_speed_and_direction;               ///< Sets PWM + direction.
extern esphome::pid::PIDClimate *const pid_co2;       ///< CO2 PID controller.
extern esphome::pid::PIDClimate *const pid_humidity;  ///< Humidity PID controller.
extern esphome::sntp::SNTPComponent *const sntp_time; ///< SNTP Time component.
extern esphome::script::RestartScript<>
    *const flash_leds_child_lock_3x; ///< 3x LED flash for child lock reject.
extern esphome::script::RestartScript<>
    *const flash_leds_child_lock_2x; ///< 2x LED flash for child lock toggle ack.
/// @}

/// @name Fan hardware
/// @{
extern esphome::speed::SpeedFan *const lueftung_fan; ///< Main fan (speed platform).
extern esphome::ledc::LEDCOutput
    *const fan_pwm_primary; ///< Primary PWM output (GPIO19).
/// @}

/// @name Sensors
/// @{
// scd41_temperature / scd41_humidity: SCD43 board, or the SHT45 on the SGP41
// board (template sensors extending the mock, VENTOSYNC_NO_SCD41).
#ifdef VENTOSYNC_NO_SCD41
extern esphome::template_::TemplateSensor *const scd41_co2; ///< SCD41 CO2 sensor.
extern esphome::template_::TemplateSensor *const scd41_temperature; ///< Room temperature (sensor board)
extern esphome::template_::TemplateSensor *const scd41_humidity; ///< Indoor Humidity
#else
extern esphome::sensor::Sensor *const scd41_co2; ///< SCD41 CO2 sensor.
extern esphome::sensor::Sensor *const scd41_temperature; ///< Room temperature (sensor board)
extern esphome::sensor::Sensor *const scd41_humidity; ///< Indoor Humidity
#endif

#ifdef VENTOSYNC_NO_RADAR
extern esphome::template_::TemplateBinarySensor *const radar_presence; ///< Presence Sensor (Radar)
#else
extern esphome::binary_sensor::BinarySensor *const radar_presence; ///< Presence Sensor (Radar)
#endif

extern esphome::template_::TemplateSensor
    *const effective_co2; ///< Unified CO2 sensor (SCD43 or SGP41 VOC CO2 equivalent).
// The BMP390 (`temperature`) is the board / power supply temperature, never the
// room temperature — it reads 10–15 K above the room.
extern esphome::ntc::NTC *const temp_zuluft; ///< Outside Air Temperature (NTC Outside)
extern esphome::ntc::NTC *const temp_abluft; ///< Inside Air Temperature (NTC Inside)
extern esphome::homeassistant::HomeassistantSensor
    *const outdoor_humidity; ///< Outdoor Humidity (HA)
extern esphome::homeassistant::HomeassistantSensor
    *const outdoor_temp_reference; ///< Outdoor temperature reference (HA, optional)
extern esphome::globals::RestoringGlobalsComponent<int>
    *const outdoor_sensor_share_val; ///< Room heat in the outdoor NTC reading (%, per device, outdoor_temp.h).
extern esphome::homeassistant::HomeassistantBinarySensor
    *const sommerbetrieb; ///< Summer mode gate (HA: season + outdoor temp > 18°C)
extern esphome::homeassistant::HomeassistantBinarySensor
    *const vacation_mode_ha; ///< Vacation helper (HA toggle), read by vacation_sync_with_ha()
extern esphome::template_::TemplateBinarySensor
    *const window_locked; ///< Diagnostic: window state last pushed by HA (API action set_window_open)
/// @}

/// @name Smart Climate Control (HVAC Coordination)
/// @{
extern esphome::template_::TemplateSwitch
    *const smart_climate_control; ///< Enable switch for HVAC coordination (mirrors hvac_enabled_val).
extern esphome::globals::RestoringGlobalsComponent<bool>
    *const hvac_enabled_val; ///< Room-wide enable flag (NVS persisted, ESP-NOW synced).
extern esphome::template_::TemplateBinarySensor
    *const hvac_ac_active; ///< Diagnostic: AC state last pushed by HA (API action set_ac_active).
extern esphome::template_::TemplateNumber
    *const hvac_co2_threshold; ///< Relaxed CO2 setpoint while the AC is active (ppm).
extern esphome::template_::TemplateNumber
    *const hvac_max_fan_level; ///< Fan level cap while the AC is active (1-10).
extern esphome::template_::TemplateNumber
    *const hvac_emergency_co2; ///< CO2 level that lifts the restrictions (ppm).
extern esphome::globals::RestoringGlobalsComponent<int>
    *const hvac_co2_threshold_val; ///< Room-wide relaxed CO2 setpoint (ppm, ESP-NOW synced).
extern esphome::globals::RestoringGlobalsComponent<int>
    *const hvac_emergency_co2_val; ///< Room-wide CO2 emergency threshold (ppm, ESP-NOW synced).
extern esphome::globals::RestoringGlobalsComponent<int>
    *const hvac_max_fan_level_val; ///< Room-wide fan level cap (1-10, ESP-NOW synced).

namespace hvac_state {
  /// Stateful coordinator (debounce timer + emergency latches).
  inline ventosync::hvac::Coordinator coordinator;
  /// Last decision applied by evaluate_auto_mode() — read by the status text sensor.
  inline ventosync::hvac::Decision last_decision;
  /// Previous suppress_humidity flag — used to reset the humidity PID on release.
  inline bool prev_suppress_humidity = false;
  /// AC state pushed by Home Assistant (API action `set_ac_active`), runtime only.
  inline bool ac_has_state = false;
  inline bool ac_reported = false;
  inline uint32_t ac_update_ms = 0; ///< millis() of the last push (expiry: AC_STATE_MAX_AGE_MS).
}

namespace window_state {
  /// Window state pushed by Home Assistant (API action `set_window_open`), runtime only.
  inline ventosync::room::HaPushedFlag pushed;
}

namespace outdoor_state {
/// Outdoor temperature of this device (outdoor_temp.h), updated every 10 s.
inline ventosync::outdoor::Estimator estimator;
}  // namespace outdoor_state

namespace frost_state {
  /// Frost protection of the one-way modes, runtime only (frost_helpers.h).
  inline ventosync::frost::Guard guard;
  /// Notice: the last Stoßlüftung burst was shortened.
  inline bool stoss_notice = false;
}

namespace presence_state {
  /// Own radar presence with 30 s off-delay (broadcast as ROOM_FLAG_PRESENCE).
  inline ventosync::room::PresenceHold hold;
}

/// @name NOx boost (SGP41) & Automatik-Status
/// @{
extern esphome::globals::RestoringGlobalsComponent<bool>
    *const nox_boost_enabled_val; ///< Room-wide "NOx-Stoßlüftung" switch (NVS, ESP-NOW synced).
extern esphome::template_::TemplateSwitch
    *const nox_boost_switch; ///< HA switch "NOx-Stoßlüftung" (mirrors nox_boost_enabled_val).
extern esphome::template_::TemplateTextSensor
    *const automatik_status; ///< HA text "Automatik-Status" — what the fan does and why.
extern esphome::template_::TemplateTextSensor
    *const automatik_grund; ///< HA text "Automatik-Grund" — stable reason key.
extern esphome::template_::TemplateEvent
    *const lueftung_ereignis; ///< HA event "Lüftung Ereignis" (reason changes, NOx aborts).

namespace nox_state {
  /// Own NOx boost detector (only fed on the sgp41 variants).
  inline ventosync::nox::Detector detector;
  /// SGP41 driver + NOx index, registered by sensor_SGP41_SHT45.yaml at boot
  /// (nullptr on every other variant — the detector then never triggers).
  inline esphome::Component *sensor_component = nullptr;
  inline esphome::sensor::Sensor *nox_index = nullptr;
  /// Threshold (HA number "NOx-Stoßlüftung: Schwelle", 20–100, per device).
  inline float threshold = static_cast<float>(ventosync::nox::THRESHOLD_DEFAULT);
  /// Grace for read errors of the SGP41 (see sensor_value_or_nan()).
  inline uint32_t last_ok_ms = 0;
}

namespace co2_boost_state {
  /// Own detector, fed with this device's own CO2 reading (co2_boost.h).
  inline ventosync::co2_boost::Detector detector;
  /// Room-wide result applied by the last evaluate_auto_mode().
  inline bool room_active = false;
}

namespace auto_status_state {
  /// Snapshot filled by evaluate_auto_mode(), completed live by update_auto_status().
  inline ventosync::auto_status::Inputs last;
  inline bool has_demand_snapshot = false;
  inline ventosync::auto_status::ReasonTracker tracker;
  /// Own CO2 / VOC sensor, fed by the sensor board packages only
  /// (update_air_sensor_fault()); failed_sensor stays nullptr without a board.
  inline ventosync::auto_status::SensorFault sensor_fault;
  inline const char *failed_sensor = nullptr;
}

namespace climate_alarm_state {
  /// Temperature / humidity chip of the SGP41 board (SHT45), see climate.h.
  inline ventosync::auto_status::SensorFault climate_sensor;
  inline bool climate_sensor_failed = false;
  /// Humidity warning of this device (climate_alarms.yaml).
  inline ventosync::humidity_alarm::Detector humidity;
}
/// @}

namespace override_state {
  /// CO2 health guard of the Smart-Automatik level override (runtime only).
  /// The override itself lives in VentilationController::level_override.
  inline ventosync::auto_override::Co2Guard co2_guard;
}
/// @}

/// @name Status LEDs (monochromatic light components)
/// @{
extern esphome::light::LightState *const status_led_l1;    ///< Level indicator LED 1.
extern esphome::light::LightState *const status_led_l2;    ///< Level indicator LED 2.
extern esphome::light::LightState *const status_led_l3;    ///< Level indicator LED 3.
extern esphome::light::LightState *const status_led_l4;    ///< Level indicator LED 4.
extern esphome::light::LightState *const status_led_l5;    ///< Level indicator LED 5.
extern esphome::light::LightState *const status_led_power; ///< Power status LED.
extern esphome::light::LightState
    *const status_led_master; ///< Master status LED (error indicator).
extern esphome::light::LightState
    *const status_led_mode_wrg; ///< Mode LED: Wärmerückgewinnung.
extern esphome::light::LightState
    *const status_led_mode_vent; ///< Mode LED: Ventilation.
/// @}

/**
 * @brief   Global pointer to the central Ventilation Controller.
 *
 * @details This is the primary bridge between the helper functions and the
 *          custom component logic.
 */
extern esphome::VentilationController *const ventilation_ctrl;

/**
 * @brief Type-safe accessor for the VentilationController instance.
 * @return Pointer to the VentilationController (never null after boot).
 *
 * Adapts to ESPHome's id() return type (reference for external_components).
 * Single point of change if the access pattern ever changes.
 */
inline esphome::VentilationController *get_controller() {
    return &id(ventilation_ctrl);
}

// --- ESP-NOW Dynamic Discovery & Persistence -------------------------
inline std::vector<uint8_t>
build_and_populate_packet(esphome::MessageType type);

// Helper to parse MAC address strings (e.g., "AA:BB:CC:DD:EE:FF")
// HIGH PERFORMANCE: Avoids sscanf for embedded efficiency.
inline esphome::optional<std::array<uint8_t, 6>>
parse_mac_local(const std::string &str) {
  if (str.length() != 17)
    return {};
  std::array<uint8_t, 6> res;
  for (int i = 0; i < 6; i++) {
    char high = str[i * 3];
    char low = str[i * 3 + 1];
    auto parse_hex = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'a' && c <= 'f') return c - 'a' + 10;
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    int h = parse_hex(high);
    int l = parse_hex(low);
    if (h == -1 || l == -1) return {};
    res[i] = (h << 4) | l;
    if (i < 5 && str[i * 3 + 2] != ':') return {};
  }
  return res;
}

extern esphome::globals::RestoringGlobalStringComponent<std::string, 255>
    *const espnow_peers; ///< ESP-NOW dynamic peer list (comma-separated MACs, NVS).

// NOTE: We use esphome::espnow::global_esp_now which is properly declared
// as extern in espnow_component.h.

/// @name Fan PWM / slew-rate state (automation_helpers.h)
/// @{
inline float last_fan_pwm_level = 0.5f; // Default: Stop
inline float current_smoothed_speed = 0.0f; // Track active slew-rate mapped speed
inline uint32_t last_slew_update_ms = 0;    // Timestamp of last slew step
inline float fan_output_speed = 0.0f;       // Signed speed at the motor (+ supply, - extract air)
inline bool fan_output_ramping = false;     // Motor output still on its way to the wanted speed / direction
inline ventosync::fan_monitor::Detector fan_monitor_detector;  // Speed monitoring (AxiRev), see update_fan_monitor()
/// @}

/// @name NTC Stabilization State
/// @{
// FIXED #9: Changed static→inline for mutable state (C++17, safe for single TU)
inline std::deque<float> ntc_history[2];
inline uint32_t last_direction_change_time = 0;
/// @}

/// @name Child Protection Mode (Kindersicherung) State
/// @{
/// Timestamp of last combo trigger (Mode+Level held 5s) to suppress stale on_click events.
inline uint32_t child_lock_combo_triggered_ms = 0;
/// @}

// --- FORWARD DECLARATIONS ---
/** @brief Resets thermal stabilization timers after a direction flip. */
inline void notify_fan_direction_changed();

/** @brief Combined NTC filter: Phase-Lock + Seasonal Selection + Stability.
 *  Replaces the previous separate filter_ntc_stable() + YAML seasonal lambda.
 *  @see climate.h for full documentation. */
inline esphome::optional<float> filter_ntc_combined(int sensor_idx,
                                                     float new_value,
                                                     float ref_temp);

/** @brief Calculates dynamic thermal wait time from cycle duration.
 *  Used by filter_ntc_combined(). */
inline uint32_t calc_ntc_wait_ms(uint32_t cycle_ms);

/** @brief Checks if a MAC matches this device. */
inline bool is_local_mac(const uint8_t *mac);
/** @brief Registers a new peer in the dynamic discovery list. */
inline void register_peer_dynamic(const uint8_t *mac);
/** @brief Loads saved peers from NVS into runtime cache. */
inline void load_peers_from_runtime_cache();
/** @brief Broadcasts a discovery packet to find other units. */
inline void send_discovery_broadcast(std::optional<std::pair<int, int>> new_ids = std::nullopt);
/** @brief Requests status from a specific peer. */
inline void request_peer_status();
/** @brief Acknowledges a discovery request from a peer. */
inline void send_discovery_confirmation(const uint8_t *target_mac);
/** @brief Sends a packet to all registered peers. */
inline void send_sync_to_all_peers(const std::vector<uint8_t> &data);
/** @brief Broadcasts current settings to all peers. */
inline void sync_settings_to_peers();
/**
 * @brief   Combines all sync_settings_to_peers() calls of a scope into one
 *          MSG_STATE at its end.
 *
 * @details For changes of mode AND level: a packet sent between the two would
 *          carry the new mode with the old level, which the room adopts.
 */
class SettingsSyncBatch {
 public:
  SettingsSyncBatch() { depth_++; }
  ~SettingsSyncBatch() {
    if (--depth_ > 0 || !requested_) return;
    requested_ = false;
    sync_settings_to_peers();
  }
  SettingsSyncBatch(const SettingsSyncBatch &) = delete;
  SettingsSyncBatch &operator=(const SettingsSyncBatch &) = delete;

  /// @return true if a batch is open; the packet is then sent at its end.
  static bool request() {
    if (depth_ == 0) return false;
    requested_ = true;
    return true;
  }

 private:
  inline static int depth_ = 0;
  inline static bool requested_ = false;
};
/** @brief High-level ESP-NOW receive entry point. */
inline void handle_espnow_receive(const std::vector<uint8_t> &data, const uint8_t *src_mac);
/** @brief Drains the thread-safe RX queue. */
inline void process_queued_packets();
/** @brief Removes a peer from the runtime and persistent list. */
inline void remove_stale_peer(const uint8_t *mac);
/** @brief Triggers a new discovery phase. */
inline void trigger_re_discovery();
/** @brief Resets the failure counter for a specific peer. */
inline void reset_peer_fail_count(const uint8_t *mac);
/** @brief Rebuilds the peer display string (and the throttled NVS peer list). */
inline void rebuild_peers_string();
/** @brief Flushes a peer-list NVS write deferred by rebuild_peers_string(). */
inline void flush_pending_peer_nvs_save();
/** @brief Sets the ventilation timer from a UI value. */
inline void set_ventilation_timer(float value);
/** @brief Sets the sync interval from a UI value. */
inline void set_sync_interval_handler(float value);
/** @brief Sets the fan intensity from a UI slider. */
inline void set_fan_intensity_slider(float value);
/** @brief Level chosen in HA / web dashboard (starts the override in Smart-Automatik). */
inline void set_fan_intensity_user(float value);
/** @brief Sets the operating mode from a UI select. */
inline void set_operating_mode_select(const std::string &x);
/** @brief Cycles mode on button click. */
inline void handle_button_mode_click();
/** @brief Toggles power on button short-click. */
inline void handle_button_power_short_click();
/** @brief Cycles intensity on button click. */
inline void handle_button_level_click();
/** @brief Cycles intensity on button hold. */
inline void handle_intensity_bounce();
/** @brief Evaluates Smart-Automatik logic. */
inline void evaluate_auto_mode(bool force = false);
/** @brief Starts the room-wide Smart-Automatik level override (Level button). */
inline void auto_override_start(int level);
/** @brief Adopts the room's level override from a peer packet. */
inline void auto_override_adopt(const esphome::VentilationPacket *pkt);
/** @brief Ends the level override (mode change). */
inline void auto_override_clear(const char *reason);
/** @brief Ends this device's own CO2 intensive ventilation (mode change by the user). */
inline void co2_boost_abort();
/** @brief Updates filter wear-out analytics. */
inline void update_filter_analytics();
/** @brief Orchestrates a mode transition. */
inline void cycle_operating_mode(int mode_index);
/// Follows the mode for the return after Durchlüften (mode_return.h).
inline ventosync::mode_return::Tracker mode_return_tracker;
static_assert(ventosync::mode_return::INDEX_AUTO == MODE_INDEX_AUTO && ventosync::mode_return::INDEX_RECOVERY == MODE_INDEX_WRG &&
              ventosync::mode_return::INDEX_VENT == MODE_INDEX_VENT && ventosync::mode_return::INDEX_COUNT == MODE_INDEX_COUNT);
/**
 * @brief Remembers a non-"Aus" mode (0–3) — restored by the Power button and
 *        the HA fan turn_on when switching on from "Aus" — and the mode before
 *        Durchlüften. Called on every mode change, also from peers.
 */
inline void remember_active_mode(int mode_index) {
  if (vent_return_mode_index != nullptr && vacation_state != nullptr) {
    mode_return_tracker.update(mode_index, millis(), vacation_state->value() != 0, vent_return_mode_index->value());
  }
  if (last_active_mode_index != nullptr && mode_index >= 0 && mode_index < MODE_INDEX_AUS &&
      last_active_mode_index->value() != mode_index) {
    last_active_mode_index->value() = mode_index;
  }
}
/** @brief Syncs YAML config to C++ controller. */
inline void sync_config_to_controller();
/** @brief Main system boot sequence. */
inline void run_system_boot_initialization();
/** @brief Hardware LED self-test. */
inline void run_led_self_test();
/** @brief Periodic LED update logic. */
inline void update_leds_logic(bool force = false);
/** @brief Checks for system errors via Master LED. */
inline void check_master_led_error();

/**
 * @brief   Determines if this specific device is the Master in the group.
 *
 * @details The Master (ID=1) is responsible for driving the global timing
 *          cycle and broadcasting configuration updates.
 *
 * @return  true  if this is the Master device.
 */
inline bool is_master() {
  return ventilation_ctrl != nullptr && ventilation_ctrl->device_id == MASTER_DEVICE_ID;
}

/**
 * @brief   Checks if a received packet originated from the Master.
 *
 * @param[in] pkt  Pointer to the received VentilationPacket.
 *
 * @return  true  if the packet's device_id is MASTER_DEVICE_ID.
 */
inline bool is_from_master(const esphome::VentilationPacket *pkt) {
  return pkt->device_id == MASTER_DEVICE_ID;
}
/** @brief Dispatches PWM and direction to hardware. */
inline void set_fan_logic(float speed, int direction);
/** @brief Converts intensity level to speed fraction. */
inline float level_to_speed(float level);
/** @brief Calculates the target speed based on mode. */
inline float get_current_target_speed();
/** @brief Returns RPM (physical or virtual fallback). */
inline float calculate_virtual_fan_rpm(float raw_rpm);
/** @brief Main fan control loop tick. */
inline void update_fan_logic();
/** @brief Checks if the fan is logically OFF. */
inline bool is_fan_slider_off(float value);
/** @brief Returns ramp-up multiplier (0.0 to 1.0). */
inline float calculate_ramp_up(int iteration);
/** @brief Returns ramp-down multiplier (1.0 to 0.0). */
inline float calculate_ramp_down(int iteration);
