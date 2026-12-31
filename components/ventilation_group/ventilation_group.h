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
// File:        ventilation_group.h
// Description: Definitions for the ventilation group component.
// Author:      Thomas Engeroff
// Created:     2026-01-28
// Modified:    2026-12-31
// ==========================================================================
#pragma once

/// @file ventilation_group.h
/// @brief ESPHome component that wraps VentilationStateMachine and adds
/// hardware I/O (fan, direction switch) and ESP-NOW group synchronization.

#include "esphome.h"
#include "ventilation_state_machine.h"
#include "ventilation_packet.h"
#include "esphome/components/ventilation_logic/room_fusion.h"
#include "esphome/components/ventilation_logic/level_override.h"
#include "esphome/components/ventilation_logic/defaults.h"
#include "esphome/components/ventilation_logic/hvac_coordinator.h"
#include "esphome/components/ventilation_logic/summer_bypass.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <vector>
#include <esp_task_wdt.h>

// --- Constants ---
/** @brief Threshold for stale peer detection. 15 minutes is used to allow for
 * temporary WiFi drops without losing sync. */
static constexpr uint32_t PEER_TIMEOUT_MS = 900000;
static_assert(2ull * ventosync::room::SYNC_INTERVAL_MAX_MIN * 60000ull + 30000ull <= PEER_TIMEOUT_MS,
              "Two heartbeats (plus jitter) must fit into the peer timeout");

/** @brief Hardware ACK failure limit before a peer is considered dead. */
static constexpr uint8_t MAX_PEER_SEND_FAILURES = 10;

/** @brief Maximum number of peers, shared by the LRU list
 * VentilationController::peers and the ESP-NOW peer_cache (network_sync.h). */
static constexpr size_t MAX_PEERS = 10;

/** @brief Device ID of the room's Master (drives timing, config and the
 * Smart-Automatik level for the whole room). */
static constexpr uint8_t MASTER_DEVICE_ID = 1;

// Forward declaration of the global fan update function (defined in
// automation_helpers.h)
void update_fan_logic();
float get_current_target_speed();
extern float current_smoothed_speed;
extern bool fan_output_ramping;

// Forward declaration of the ESP-NOW queue drain function (defined in
// network_sync.h). Must be declared here because this component header
// is compiled before the helper headers are included.
void process_queued_packets();

namespace esphome {
  namespace binary_sensor {
    class BinarySensor;
  }
}

namespace esphome {

// ---------------------------------------------------------
// ENUMS & STRUCTS
// ---------------------------------------------------------

// MessageType, PROTOCOL_VERSION, ROOM_FLAG_*, VentilationPacket and PeerState
// live in ventilation_packet.h (pure, unit-tested).

// ---------------------------------------------------------
// CONTROLLER CLASS
// ---------------------------------------------------------

/**
 * @class   VentilationController
 * @brief   Main controller for the VentoSync ventilation system.
 *
 * @details Manages sensor polling intervals, fan speed calculation,
 *          and communication with the ESPHome framework. This component
 *          implements a decentralized room-group logic where multiple
 *          units coordinate via ESP-NOW to maintain a unified airflow
 *          direction and shared sensor demand.
 *
 * @note    The device with ID=1 is automatically designated as the Master,
 *          responsible for driving global timing synchronization.
 */
class VentilationController : public Component {
public:
  // --- CONFIGURATION ---
  uint8_t floor_id = 1;   ///< Floor group for ESP-NOW filtering.
  uint8_t room_id = 1;    ///< Room group for ESP-NOW filtering.
  uint8_t device_id = 0;  ///< Unique device ID within the room (default 0 until sync).
  bool is_phase_a = true; ///< Phase group: A starts IN, B starts OUT.

  // --- STATE ---
  VentilationStateMachine
      state_machine; ///< Pure-logic state machine (no HW deps).

  uint32_t sync_interval_ms =
      60000; ///< Auto-sync broadcast interval (default 1 min for dashboard).
  uint8_t current_fan_intensity = 5; ///< Cached fan intensity (1–10).
  uint32_t last_loop_ms{0};           ///< Activity timestamp for health monitoring.
  bool was_ramping = false;           ///< Tracking for 'ramping complete' log.

  // --- TEMPERATURE SENSOR SHARING ---
  float local_t_in =
      NAN; ///< Local valid indoor temperature (from SCD41 or NTC logic).
  float local_t_out =
      NAN; ///< Local valid outdoor temperature (from NTC logic).

  float last_peer_t_in =
      NAN; ///< Last valid indoor temperature received from a peer.
  uint32_t last_peer_t_in_time = 0; ///< millis() when peer T_in was received.

  float last_peer_t_out =
      NAN; ///< Last valid outdoor temperature received from a peer.
  uint32_t last_peer_t_out_time = 0; ///< millis() when peer T_out was received.

  // --- PID CONTROL SHARING ---

  /**
   * @brief   Local sensor PID demand (0.0 to 1.0, NaN = no local sensor data).
   *
   * @details Derived ONLY from this device's own CO2 / humidity sensors and
   *          broadcast as `pid_demand`. It must never contain a value adopted
   *          from a peer: re-broadcasting fused demand lets two devices latch
   *          each other at a high level (feedback loop). Peers fuse the
   *          room-wide maximum themselves from `peers[].pid_demand`.
   */
  float local_pid_demand = NAN;

  /**
   * @brief   Room-wide CO2 (ppm) and humidity (%) of the last evaluate_auto_mode() cycle.
   * @details The values the automatic itself uses (Smart Climate Control, mold guard,
   *          Automatik-Status), kept here for the dashboard so it never computes its own.
   *          NaN while the automatic is not regulating. Fused values: never broadcast them.
   */
  float auto_room_co2 = NAN;
  float auto_room_rh = NAN;

  bool co2_is_controlling =
      false; ///< Hysteresis state for CO2 priority (runtime only).

  /// AC state Home Assistant pushed to THIS device (fresh, API connected).
  /// Broadcast as ROOM_FLAG_AC_ACTIVE; set by auto_mode.h. Never fused.
  bool hvac_local_ac_active = false;
  /// Window state Home Assistant pushed to THIS device (fresh, API connected).
  /// Broadcast as ROOM_FLAG_WINDOW_OPEN; set by auto_mode.h. Never fused.
  bool window_local_open = false;
  /// Radar presence of THIS device (held 30 s, see PresenceHold). Broadcast
  /// as ROOM_FLAG_PRESENCE; set by auto_mode.h. Never fused.
  bool presence_local = false;
  /// NOx boost of THIS device's own SGP41 (nox_boost.h). Broadcast as
  /// ROOM_FLAG_NOX_ACTIVE / ROOM_FLAG_NOX_STRONG; set by auto_mode.h. Never fused.
  bool nox_local_active = false;
  bool nox_local_strong = false;
  /// CO2 intensive ventilation decided by THIS device's own sensor
  /// (co2_boost.h). Broadcast as ROOM_FLAG2_CO2_BOOST; set by auto_mode.h. Never fused.
  bool co2_boost_local = false;

  /// Room-wide Smart-Automatik level override (Level button in
  /// Smart-Automatik). Shared in every packet; adopted in network_sync.h.
  ventosync::auto_override::LevelOverride level_override;

  // --- ESP-NOW AUTHENTICATION (protocol v13, see espnow_auth.h) ---
  ventosync::espnow_auth::Key espnow_auth_key{}; ///< Room key (set by codegen).
  bool espnow_auth_key_set = false;              ///< False -> no ESP-NOW traffic at all (fail closed).

  // --- PEER TRACKING (dashboard + room-wide sensor/demand fusion) ---
  std::vector<PeerState> peers; ///< List of recently seen peers
  bool is_state_synced =
      false; ///< tracks if state has been synced from peer after boot

  // --- INTERNAL ---
  uint32_t last_sync_tx = 0;     ///< millis() of last sync broadcast.
  uint32_t last_hw_log_ms = 0;   ///< millis() of last hardware status log.
  uint32_t last_ramp_log_ms = 0; ///< millis() of last ramp log.
  bool pending_broadcast =
      false; ///< True = YAML should send a packet next loop.

  /// The boot sequence asks the room until 7 s after the start, the Wi-Fi
  /// connect script 2 s after the connection.
  static constexpr uint32_t STATE_HOLD_MS = 15000;
  uint32_t state_hold_start_ms_{0};
  bool state_hold_{false};

  bool window_guard_active_{false};
  bool ignore_window_guard_{false};
  uint32_t window_sensor_on_start_ms_{0};
  uint32_t window_lock_activation_ms_{0};

  // --- HARDWARE REFS (set by codegen) ---
  fan::Fan *main_fan{nullptr};                ///< ESPHome fan component.
  switch_::Switch *direction_switch{nullptr}; ///< ON = intake, OFF = exhaust.
  sensor::Sensor *fan_rpm_sensor_{nullptr};   ///< Local RPM sensor.
  sensor::Sensor *board_temp_sensor_{nullptr}; ///< Local board temp (BMP390).
  sensor::Sensor *scd41_temp_sensor_{nullptr}; ///< Local room temp (SCD43 / SHT45).
  sensor::Sensor *co2_sensor_{nullptr};         ///< Effective CO2 (SCD43 / SGP41 VOC CO2 equivalent).
  sensor::Sensor *scd41_humidity_sensor_{nullptr};  ///< Room humidity (SCD43 / SHT45).
  esphome::globals::RestoringGlobalsComponent<int> *mode_index_global_{nullptr}; ///< Global UI mode index.
  esphome::globals::RestoringGlobalsComponent<int> *automatik_min_fan_level_global_{nullptr}; 
  esphome::globals::RestoringGlobalsComponent<int> *automatik_max_fan_level_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *auto_co2_threshold_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *auto_humidity_threshold_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *auto_presence_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<float> *max_led_brightness_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *hvac_co2_threshold_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *hvac_emergency_co2_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *hvac_max_fan_level_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *vacation_state_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *pre_vacation_mode_index_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *pre_vacation_intensity_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *vacation_preset_mode_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *vacation_preset_level_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *summer_cooling_threshold_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<bool> *hvac_enabled_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<bool> *nox_boost_enabled_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *auto_override_duration_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *co2_boost_start_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *co2_boost_target_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *co2_boost_duration_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<bool> *night_enabled_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *night_level_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *night_start_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *night_end_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *vent_return_mode_global_{nullptr};
  esphome::globals::RestoringGlobalsComponent<int> *vent_timer_global_{nullptr};
#ifdef USE_TEXT
  text::Text *device_name_text_{nullptr}; ///< HA text "Gerätename" (sent to the peers, v16).
#endif

  // --- SETTERS (called by ESPHome codegen from YAML config) ---
  /** @brief Sets the global mode index reference. */
  void set_mode_index_global(esphome::globals::RestoringGlobalsComponent<int> *g) { mode_index_global_ = g; }
  /** @brief Sets the global minimum fan level reference. */
  void set_automatik_min_fan_level_global(esphome::globals::RestoringGlobalsComponent<int> *g) { automatik_min_fan_level_global_ = g; }
  /** @brief Sets the global maximum fan level reference. */
  void set_automatik_max_fan_level_global(esphome::globals::RestoringGlobalsComponent<int> *g) { automatik_max_fan_level_global_ = g; }
  /** @brief Sets the global CO2 threshold reference. */
  void set_auto_co2_threshold_global(esphome::globals::RestoringGlobalsComponent<int> *g) { auto_co2_threshold_global_ = g; }
  /** @brief Sets the global humidity threshold reference. */
  void set_auto_humidity_threshold_global(esphome::globals::RestoringGlobalsComponent<int> *g) { auto_humidity_threshold_global_ = g; }
  /** @brief Sets the global presence preference reference. */
  void set_auto_presence_global(esphome::globals::RestoringGlobalsComponent<int> *g) { auto_presence_global_ = g; }
  /** @brief Sets the global max LED brightness reference. */
  void set_max_led_brightness_global(esphome::globals::RestoringGlobalsComponent<float> *g) { max_led_brightness_global_ = g; }
  /** @brief Sets the effective CO2 sensor shared with peers. */
  void set_co2_sensor(sensor::Sensor *s) { co2_sensor_ = s; }
  /** @brief Sets the room humidity sensor (SCD43 / SHT45) shared with peers. */
  void set_scd41_humidity_sensor(sensor::Sensor *s) { scd41_humidity_sensor_ = s; }
  /** @brief Sets the global Smart Climate Control CO2 setpoint reference. */
  void set_hvac_co2_threshold_global(esphome::globals::RestoringGlobalsComponent<int> *g) { hvac_co2_threshold_global_ = g; }
  /** @brief Sets the global Smart Climate Control emergency CO2 reference. */
  void set_hvac_emergency_co2_global(esphome::globals::RestoringGlobalsComponent<int> *g) { hvac_emergency_co2_global_ = g; }
  /** @brief Sets the global Smart Climate Control fan level cap reference. */
  void set_hvac_max_fan_level_global(esphome::globals::RestoringGlobalsComponent<int> *g) { hvac_max_fan_level_global_ = g; }
  /** @brief Sets the persistent vacation state reference (see ventosync::vacation::VACATION_*). */
  void set_vacation_state_global(esphome::globals::RestoringGlobalsComponent<int> *g) { vacation_state_global_ = g; }
  /** @brief Sets the pre-vacation mode index reference (shared while leading). */
  void set_pre_vacation_mode_index_global(esphome::globals::RestoringGlobalsComponent<int> *g) { pre_vacation_mode_index_global_ = g; }
  /** @brief Sets the pre-vacation fan level reference (shared while leading). */
  void set_pre_vacation_intensity_global(esphome::globals::RestoringGlobalsComponent<int> *g) { pre_vacation_intensity_global_ = g; }
  /** @brief Sets the vacation preset mode index reference (room-wide setting). */
  void set_vacation_preset_mode_global(esphome::globals::RestoringGlobalsComponent<int> *g) { vacation_preset_mode_global_ = g; }
  /** @brief Sets the vacation preset fan level reference (room-wide setting). */
  void set_vacation_preset_level_global(esphome::globals::RestoringGlobalsComponent<int> *g) { vacation_preset_level_global_ = g; }
  /** @brief Sets the summer cooling threshold reference (room-wide setting, °C). */
  void set_summer_cooling_threshold_global(esphome::globals::RestoringGlobalsComponent<int> *g) { summer_cooling_threshold_global_ = g; }
  /** @brief Sets the global Smart Climate Control enable flag reference (room-wide switch). */
  void set_hvac_enabled_global(esphome::globals::RestoringGlobalsComponent<bool> *g) { hvac_enabled_global_ = g; }
  /** @brief Sets the room-wide NOx boost switch reference ("NOx-Stoßlüftung"). */
  void set_nox_boost_enabled_global(esphome::globals::RestoringGlobalsComponent<bool> *g) { nox_boost_enabled_global_ = g; }
  /** @brief Sets the level override duration reference (room-wide setting, minutes). */
  void set_auto_override_duration_global(esphome::globals::RestoringGlobalsComponent<int> *g) { auto_override_duration_global_ = g; }
  /** @brief Sets the CO2 intensive ventilation start value (ppm) reference (room-wide setting). */
  void set_co2_boost_start_global(esphome::globals::RestoringGlobalsComponent<int> *g) { co2_boost_start_global_ = g; }
  /** @brief Sets the CO2 intensive ventilation target value (ppm) reference (room-wide setting). */
  void set_co2_boost_target_global(esphome::globals::RestoringGlobalsComponent<int> *g) { co2_boost_target_global_ = g; }
  /** @brief Sets the CO2 intensive ventilation maximum duration (min) reference (room-wide setting). */
  void set_co2_boost_duration_global(esphome::globals::RestoringGlobalsComponent<int> *g) { co2_boost_duration_global_ = g; }
  /** @brief Room-wide "Nachtbetrieb": switch, maximum level, start / end (minutes since midnight). */
  void set_night_enabled_global(esphome::globals::RestoringGlobalsComponent<bool> *g) { night_enabled_global_ = g; }
  void set_night_level_global(esphome::globals::RestoringGlobalsComponent<int> *g) { night_level_global_ = g; }
  void set_night_start_global(esphome::globals::RestoringGlobalsComponent<int> *g) { night_start_global_ = g; }
  void set_night_end_global(esphome::globals::RestoringGlobalsComponent<int> *g) { night_end_global_ = g; }
  /** @brief Mode after the Durchlüften timer (mode_return.h). */
  void set_vent_return_mode_global(esphome::globals::RestoringGlobalsComponent<int> *g) { vent_return_mode_global_ = g; }
  /** @brief Room-wide "Durchlüften Dauer" (min, 0 = continuous). */
  void set_vent_timer_global(esphome::globals::RestoringGlobalsComponent<int> *g) { vent_timer_global_ = g; }
#ifdef USE_TEXT
  /** @brief Sets the device name text entity ("Gerätename", shown on the peers' dashboards). */
  void set_device_name_text(text::Text *t) { device_name_text_ = t; }
#endif

  /** @return true while vacation mode is active (vacation_state != 0, leading or following). */
  bool is_vacation_active() const {
    return vacation_state_global_ != nullptr && vacation_state_global_->value() != 0;
  }

  /** @return true if the window guard safety lock is active. */
  bool is_window_guard_active() const { return window_guard_active_; }
  /** @return true if the window guard is being bypassed. */
  bool is_ignoring_window_guard() const { return ignore_window_guard_; }
  /** @return true if the window guard actually stops this device's fan
   *          (lock active and not bypassed by "Fenstersperre ignorieren"). */
  bool is_window_guard_pausing() const { return window_guard_active_ && !ignore_window_guard_; }
  /** @return timestamp when the window guard was activated. */
  uint32_t get_window_lock_activation_ms() const { return window_lock_activation_ms_; }
  /** @brief Bypasses or restores the window guard safety lock. */
  void set_ignore_window_guard(bool ignore) { 
    ignore_window_guard_ = ignore;
    update_hardware();
  }
  /**
   * @brief Sets the ESP-NOW room key (64 hex chars, derived from the
   *        `espnow_key` secret by __init__.py at compile time).
   */
  void set_espnow_auth_key_hex(const char *hex) {
    espnow_auth_key_set = hex != nullptr &&
                          esphome::parse_hex(hex, espnow_auth_key.data(), espnow_auth_key.size());
    if (!espnow_auth_key_set) ESP_LOGE("espnow_auth", "Invalid ESP-NOW room key (expected 64 hex characters)");
  }
  /** @brief Sets the floor group for ESP-NOW filtering. */
  void set_floor_id(uint8_t id) { floor_id = id; }
  /** @brief Sets the room group for ESP-NOW filtering. */
  void set_room_id(uint8_t id) { room_id = id; }
  /** @brief Sets the unique device ID (Master is 1). */
  void set_device_id(uint8_t id) {
    if (device_id == id) return;
    device_id = id;
    ESP_LOGI("vent", "Controller Device ID updated to: %d", id);
  }
  /** @brief Sets the phase group (A or B). */
  void set_is_phase_a(bool phase_a) {
    state_machine.is_phase_a = phase_a;
    update_hardware();
  }
  /** @brief Binds the main fan component. */
  void set_main_fan(fan::Fan *fan) {
    main_fan = fan;
  }
  /** @brief Binds the direction switch component. */
  void set_direction_switch(switch_::Switch *sw) {
    direction_switch = sw;
  }
  /** @brief Binds the local RPM sensor. */
  void set_fan_rpm_sensor(sensor::Sensor *s) { fan_rpm_sensor_ = s; }
  /** @brief Binds the local board temperature sensor. */
  void set_board_temp_sensor(sensor::Sensor *s) { board_temp_sensor_ = s; }
  /** @brief Binds the local room temperature sensor (SCD43 / SHT45). */
  void set_scd41_temp_sensor(sensor::Sensor *s) { scd41_temp_sensor_ = s; }

  VentilationController() {}

  /// @brief Component setup — logs config and schedules initial discovery
  /// broadcast.
  void setup() override {
    ESP_LOGCONFIG(
        "vent",
        "Ventilation Group Setup: Floor %d, Room %d, Device %d, Phase %s",
        floor_id, room_id, device_id, is_phase_a ? "A" : "B");
        
    // Register the current task (ESPHome main loop) with the ESP-IDF Task Watchdog (TWDT)
    // FIXED M-1: Handle return value for idempotent WDT registration
    esp_err_t wdt_err = esp_task_wdt_add(NULL);
    if (wdt_err == ESP_ERR_INVALID_ARG) {
      ESP_LOGD("vent", "WDT: Task already registered (e.g. after soft-reset)");
    } else if (wdt_err != ESP_OK) {
      ESP_LOGW("vent", "WDT registration failed: %s", esp_err_to_name(wdt_err));
    }
    
    restart_state_hold();

    // Announce presence on boot with random jitter (0-2s) to prevent "Boot Storm"
    // collisions when multiple units power up simultaneously.
    this->set_timeout(esphome::random_uint32() % 2000, [this]() {
      this->pending_broadcast = true;
    });
  }

  /// @brief Main loop — ticks the state machine, refreshes hardware, and
  /// schedules periodic sync broadcasts.
  void loop() override {
    // 0. Drain ESP-NOW receive queue (thread-safe, main-loop processing)
    // This must run FIRST so that incoming state/discovery packets are
    // available before we make any state machine decisions this iteration.
    process_queued_packets();

    // FIXED H-3: Single consistent timestamp for the rest of the iteration.
    // Taken AFTER the drain: packet handlers start timers with their own,
    // later millis(); an older `now` made `now - start` wrap and a received
    // "Durchlüften" expired at once (GitHub issue #54).
    const uint32_t now = millis();

    // 1. Update State Machine (returns true on discrete state flip)
    bool dirty = state_machine.update(now);

    // 1.1 Window Guard (Room-wide safety lock with 5s delay).
    //     Open if HA pushed "open" to this device or to any fresh peer
    //     (API action set_window_open; each device shares only its own push).
    const bool sensor_on = window_local_open ||
        ventosync::room::any_fresh_peer_window_open(
            peers, now, ventosync::room::fusion_max_age_ms(sync_interval_ms, PEER_TIMEOUT_MS));
    if (sensor_on) {
        if (window_sensor_on_start_ms_ == 0) window_sensor_on_start_ms_ = now;
        
        if (!window_guard_active_ && (now - window_sensor_on_start_ms_ > 5000)) {
            window_guard_active_ = true;
            window_lock_activation_ms_ = now;
            dirty = true;
            ESP_LOGI("vent", "Window Guard: LOCKED (engaged after 5s delay)");
        }
    } else {
        if (window_guard_active_) {
            window_guard_active_ = false;
            dirty = true;
            ESP_LOGI("vent", "Window Guard: UNLOCKED");
        }
        window_sensor_on_start_ms_ = 0;
    }

    // 2. Hardware Update (always update during ramping phases)
    HardwareState state = state_machine.get_target_state(now);

    // Check if we need to actively update fan slew-rate target
    bool is_slewing = fan_output_ramping;
    float current_target = get_current_target_speed();
    if (std::abs(current_target - current_smoothed_speed) > 0.01f) {
      is_slewing = true;
    }

    // We update hardware if:
    // a) The state machine reported a discrete change (e.g. direction flip)
    // b) We are currently in a ramping phase (ramp_factor != 1.0)
    // c) System is off (to ensure it stays off/ramps down)
    // d) We are slewing the speed via Sanftanlauf
    if (dirty || (1.0f - state.ramp_factor) > 0.01f || !state.fan_enabled || is_slewing) {
      if (dirty) {
        // Log details about what caused the dirty flag if possible (handled in state machine)
        ESP_LOGD("vent", "State transition detected (flip/mode timer).");
        // FIX: Prevent simultaneous transmission collisions on predictable timer flips
        if (device_id == MASTER_DEVICE_ID) {
          ESP_LOGD("vent", "Triggering sync broadcast as Master.");
          trigger_sync();
        } else {
          ESP_LOGD("vent", "Slave skipping automatic sync broadcast to prevent RF collision. Relying on local timer/Master sync.");
        }
      }
      update_hardware(state, dirty);
    }

    // 3. Auto Sync Broadcast (Dashboard Heartbeat)
    // Ensures all peers regularly announce their presence even if they don't
    // flip directions (like in 'Aus' or 'Durchlüften' modes). This prevents the
    // dashboard from dropping peers after the 15-minute timeout.
    // FIXED: Stagger broadcasts using a combination of device_id and random jitter
    // to prevent RF collisions even if multiple devices have the same ID.
    static uint32_t jitter = esphome::random_uint32() % 5000;
    if (now - last_sync_tx > (sync_interval_ms + (device_id * 1500) + jitter)) {
      ESP_LOGI("vent", "Triggering periodic sync broadcast (heartbeat)");
      pending_broadcast = true; // Let YAML trigger the send
      last_sync_tx = now;
      jitter = esphome::random_uint32() % 5000; // New jitter for next cycle
    }

    // 4. Cleanup old peers (15 minutes timeout). last_seen_ms can be a few ms
    //    newer than `now` (stamped by on_packet_received() via
    //    process_queued_packets() above), so compare the signed difference —
    //    wrap-safe, unlike a `now >= last_seen_ms` guard, which kept a stale
    //    peer for ~49 days after the millis() overflow.
    auto it = peers.begin();
    while (it != peers.end()) {
      if (static_cast<int32_t>(now - it->last_seen_ms) > static_cast<int32_t>(PEER_TIMEOUT_MS)) {
        ESP_LOGD("vent", "Removing stale peer %d due to timeout",
                 it->device_id);
        it = peers.erase(it);
      } else {
        ++it;
      }
    }

    // 6. Watchdog Feed
    // FIXED H-2: Renumbered from duplicate "5" to "6".
    // This ensures that the ESP reboots if the main loop hangs for longer 
    // than the configured CONFIG_ESP_TASK_WDT_TIMEOUT_S (15s).
    esp_task_wdt_reset();
    
    last_loop_ms = now;
  }

  // --- ACTIONS ---

  /**
   * @brief   Updates the half-cycle duration and refreshes hardware.
   * @param[in] ms          Half-cycle duration in milliseconds.
   * @param[in] refresh_hw  If true, hardware is refreshed immediately.
   * @param[in] notify      If true, a broadcast is scheduled.
   */
  void set_cycle_duration(uint32_t ms, bool refresh_hw = true, bool notify = true) {
    if (ms == state_machine.cycle_duration_ms)
      return;
    state_machine.set_cycle_duration(millis(), ms);
    ESP_LOGI("vent", "Cycle duration updated to %lu ms", static_cast<unsigned long>(ms));
    if (refresh_hw) {
      update_hardware();
    }
    if (notify) pending_broadcast = true;
  }

  /**
   * @brief   Changes the auto-sync broadcast interval.
   * @param[in] ms  New interval in milliseconds.
   */
  void set_sync_interval(uint32_t ms) {
    sync_interval_ms = ms;
    ESP_LOGI("vent", "Sync interval updated to %lu ms", static_cast<unsigned long>(sync_interval_ms));
    trigger_sync();
  }

  /**
   * @brief   (Re)starts the time in which a Master without room state asks the
   *          room before it broadcasts (boot, Wi-Fi connect, room change).
   */
  void restart_state_hold() {
    state_hold_start_ms_ = millis();
    state_hold_ = true;
  }

  /**
   * @brief   True while the Master must not send its heartbeat yet.
   * @details Slaves adopt every Master heartbeat. After a boot the Master only
   *          knows its own old mode and level, so it first waits for a status
   *          response. No answer within STATE_HOLD_MS: it is alone or the whole
   *          room was off — its own state applies. User changes (MSG_STATE) are
   *          never held back.
   */
  bool is_holding_state() { return is_asking_room() && device_id == MASTER_DEVICE_ID; }

  /**
   * @brief   True after a boot (any device) until the room answered the status
   *          request or STATE_HOLD_MS passed without an answer.
   */
  bool is_asking_room() {
    if (state_hold_ && (is_state_synced || millis() - state_hold_start_ms_ >= STATE_HOLD_MS)) state_hold_ = false;
    return state_hold_;
  }

  /**
   * @brief   Manually schedules a sync broadcast for the next loop.
   */
  void trigger_sync() { pending_broadcast = true; }

  /**
   * @brief   Sets the fan intensity level (1–10) and notifies peers.
   * @param[in] intensity  Target level (1 to 10).
   * @param[in] notify     If true, a broadcast is scheduled.
   */
  void set_fan_intensity(uint8_t intensity, bool notify = true) {
    if (current_fan_intensity == intensity)
      return;
    current_fan_intensity = intensity;
    ESP_LOGI("vent", "Fan Intensity updated to %d. Refreshing hardware.",
             intensity);
    update_hardware();
    if (notify) pending_broadcast = true;
  }

  /**
   * @brief   Switches operating mode and notifies peers.
   * @param[in] mode      Target VentilationMode.
   * @param[in] duration  Optional timer for MODE_VENTILATION.
   * @param[in] notify    If true, a broadcast is scheduled.
   */
  void set_mode(VentilationMode mode, uint32_t duration = 0, bool notify = true) {
    if (state_machine.current_mode == mode &&
        duration == state_machine.ventilation_duration_ms)
      return;
 
    ESP_LOGI("vent", "Mode change: %d -> %d (Duration: %lu ms, Notify: %s)",
             static_cast<int>(state_machine.current_mode), static_cast<int>(mode),
             static_cast<unsigned long>(duration), notify ? "YES" : "NO");
    state_machine.set_mode(mode, millis(), duration);
 
    update_hardware();
    if (notify) pending_broadcast = true;
  }

  /**
   * @brief   Processes an already-validated, already-parsed ESP-NOW packet.
   *
   * @details Validates the group IDs (Floor/Room) — the only check that
   *          belongs here, since it depends on this controller's own
   *          configuration and cannot be done generically at the protocol
   *          layer. Incoming packets can trigger mode changes, sync timing,
   *          or update peer sensor data in the local cache.
   *
   * @param[in] pkt      Already-parsed and protocol-validated packet (magic
   *                     header, protocol version, size — see
   *                     espnow_handler::validate_and_parse_packet() in
   *                     network_sync.h, which is the single deserialization
   *                     point; this function must not re-parse raw bytes).
   * @param[in] src_mac  Sender MAC address.
   *
   * @return  true if a local state change occurred (triggers UI refresh).
   *
   * @note    Mismatched group IDs are rejected to prevent cross-room
   *          interference.
   */
  bool on_packet_received(const VentilationPacket &pkt_val, const uint8_t *src_mac) {
    // FIXED CR-1: Single consistent timestamp for entire method (mirrors loop() pattern)
    const uint32_t now = millis();
    const VentilationPacket *pkt = &pkt_val;

    if (pkt->floor_id != floor_id || pkt->room_id != room_id) {
      ESP_LOGI("vent_sync",
               "Group mismatch! Received: Floor %d, Room %d | Local: Floor %d, "
               "Room %d. Peer ignored.",
               pkt->floor_id, pkt->room_id, floor_id, room_id);
      return false;
    }

    ESP_LOGD("vent_sync", "Valid packet received from device %d (Type: %d)",
             pkt->device_id, pkt->msg_type);

    // FIXED CR-1: Helper lambda to populate peer state from packet (DRY)
    auto populate_peer = [&](PeerState &peer) {
      ventosync::packet::update_peer_state(peer, pkt_val, src_mac, now);
    };

    bool found_peer = false;
    for (auto &peer : peers) {
      if (std::memcmp(peer.mac.data(), src_mac, 6) == 0) {
        populate_peer(peer);
        found_peer = true;
        break;
      }
    }
    if (!found_peer) {
      // FIXED H-5: Evict oldest peer if at capacity (LRU)
      if (peers.size() >= MAX_PEERS) {
        auto oldest = std::min_element(peers.begin(), peers.end(),
            [](const PeerState &a, const PeerState &b) {
              return a.last_seen_ms < b.last_seen_ms;
            });
        ESP_LOGW("vent_sync",
            "Peer list full (%zu). Evicting oldest peer (device %d).",
            MAX_PEERS, oldest->device_id);
        peers.erase(oldest);
      }
      PeerState new_peer;
      populate_peer(new_peer);
      peers.push_back(new_peer);
    }

    bool changed = false;

    // Determine if we should adopt this packet's mode/intensity/timing
    bool should_sync = false;
    if (pkt->msg_type == MSG_STATE) {
      should_sync = true; // Always adopt explicit group interactions from any device
    } else if (pkt->msg_type == MSG_SYNC && device_id != pkt->device_id) {
      // Only the Master drives cycle timing and config sync
      if (pkt->device_id == MASTER_DEVICE_ID) {
        should_sync = true;
      } else {
        ESP_LOGD("vent_sync",
                 "Ignored sync heartbeat from non-master device %d",
                 pkt->device_id);
      }
    }

    // "Aus" is a room-wide mode like every other: a device in MODE_OFF follows
    // the room (MSG_STATE from any device, Master heartbeat) — switching on is
    // as room-wide as switching off.

    if (should_sync) {
      // 1. Time sync (aligns direction cycle phase) — Master only for MSG_SYNC
      if (pkt->msg_type == MSG_SYNC && pkt->device_id == MASTER_DEVICE_ID) {
        state_machine.sync_time(now, pkt->cycle_pos_ms);
      }
      const int32_t time_diff =
          static_cast<int32_t>(pkt->remaining_duration_ms) -
          static_cast<int32_t>(state_machine.get_remaining_duration(now));
      // Stoßlüftung: align the burst schedule with the Master only (a rebooted
      // slave must not restart the room's cycle). Circular distance in the
      // super-cycle, since the remaining time wraps around.
      bool stoss_misaligned = false;
      if (pkt->current_mode == MODE_STOSSLUEFTUNG &&
          state_machine.current_mode == MODE_STOSSLUEFTUNG &&
          pkt->device_id == MASTER_DEVICE_ID && pkt->remaining_duration_ms > 0 &&
          pkt->remaining_duration_ms <= VentilationStateMachine::STOSS_SUPER_CYCLE_MS) {
        constexpr uint32_t super = VentilationStateMachine::STOSS_SUPER_CYCLE_MS;
        const uint32_t d = (pkt->remaining_duration_ms + super -
                            state_machine.get_remaining_duration(now) % super) % super;
        stoss_misaligned = std::min(d, super - d) > 2000;
      }
      if (pkt->current_mode != state_machine.current_mode ||
          (mode_index_global_ != nullptr && pkt->current_mode_index != mode_index_global_->value()) ||
          (pkt->current_mode == MODE_VENTILATION &&
           std::abs(time_diff) > 2000) ||
          stoss_misaligned) {

        ESP_LOGI("vent", "Syncing mode from peer %d (Type: %d): mode=%d idx=%d",
                 pkt->device_id, pkt->msg_type, pkt->current_mode, pkt->current_mode_index);

        // Set logical state without triggering an echo broadcast
        // current_mode is range-checked in validate_and_parse_packet()
        if (pkt->current_mode == MODE_VENTILATION) {
          // Only the manual Durchlüften runs on the timer; in Smart-Automatik
          // (summer bypass, CO2 boost) none applies, whatever the peer sends.
          const bool timed = pkt->current_mode_index == ventosync::packet::MODE_INDEX_VENT;
          state_machine.sync_ventilation(now, pkt->remaining_duration_ms, timed ? pkt->vent_timer_min * 60000u : 0u);
        } else {
          state_machine.set_mode(static_cast<VentilationMode>(pkt->current_mode), now,
                                 pkt->remaining_duration_ms);
        }
        update_hardware();
        changed = true;
      }

      // 3. Fan intensity sync
      if (pkt->fan_intensity > 0 && pkt->fan_intensity <= 10 &&
          pkt->fan_intensity != current_fan_intensity) {
        ESP_LOGI("vent", "Syncing fan intensity from peer %d: %d",
                 pkt->device_id, pkt->fan_intensity);
        // FIXED: Use set_fan_intensity with notify=false to avoid echo loops
        set_fan_intensity(pkt->fan_intensity, false);
        changed = true;
      }
    }

    // 4. Durchlüften direction swap (frost protection): mirror the leading
    //    device, so all devices of the room swap at the same time
    if (pkt->current_mode == MODE_VENTILATION && vent_swap_leader_id(now) == pkt->device_id) {
      if (adopt_vent_swap(*pkt)) update_hardware();
    }

    // 5. Temperature sync
    if (!std::isnan(pkt->t_in)) {
      last_peer_t_in = pkt->t_in;
      last_peer_t_in_time = now;
    }
    if (!std::isnan(pkt->t_out)) {
      last_peer_t_out = pkt->t_out;
      last_peer_t_out_time = now;
    }

    // 6. PID demand, CO2 and humidity are stored per peer in `peers` (see
    //    populate_peer above) and fused room-wide in auto_mode.h
    //    (ventosync::room helpers) — no single "last peer" value here.

    return changed;
  }

  // --- HELPERS ---

  /// Device ID that leads the direction swap of Durchlüften: the lowest one in
  /// the room, normally the Master.
  int vent_swap_leader_id(uint32_t now) const {
    return ventosync::room::lowest_fresh_device_id(
        device_id, peers, now, ventosync::room::fusion_max_age_ms(sync_interval_ms, PEER_TIMEOUT_MS));
  }
  bool is_vent_swap_leader(uint32_t now) const { return vent_swap_leader_id(now) == device_id; }

  /// Takes over a peer's direction swap. @return true if the direction changed.
  bool adopt_vent_swap(const VentilationPacket &pkt) {
    return state_machine.sync_vent_swap(millis(), pkt.vent_swapped != 0, pkt.vent_direction_elapsed_s * 1000u,
                                        pkt.vent_swap_interval_min * 60000u);
  }

  /**
   * @brief   Returns the remaining ventilation timer duration.
   * @return  Duration in milliseconds (0 if infinite or expired).
   */
  uint32_t get_remaining_duration() {
    return state_machine.get_remaining_duration(millis());
  }

  /**
   * @brief   Applies the target state to the physical hardware.
   * @details Sets direction switch and updates fan logic.
   * @param[in] state      Target HardwareState.
   * @param[in] force_log  If true, hardware status is logged regardless of interval.
   */
  void update_hardware(const HardwareState &state, bool force_log = false) {
    bool target_in = state.direction_in;
    bool enable_fan = state.fan_enabled;

    // Apply Window Guard lock (using filtered state)
    if (is_window_guard_pausing()) {
      enable_fan = false;
    }

    // Rate-limited log during loop calls to avoid loop spam
    uint32_t now = millis();
    if (force_log || (now - last_hw_log_ms > 1000)) {
      ESP_LOGD("vent",
               "Hardware Refresh: Mode %d, Intensity %d, Phase: %s, Direction: "
               "%s, Ramp: %.2f",
               state_machine.current_mode, current_fan_intensity,
               state_machine.is_phase_a ? "A" : "B",
               target_in ? "ZULUFT (IN)" : "ABLUFT (OUT)", state.ramp_factor);
      last_hw_log_ms = now;
    }

    // 1. Direction switch (only toggle if changed)
    if (direction_switch) {
      bool current_sw = direction_switch->state;
      if (target_in != current_sw) {
        if (target_in)
          direction_switch->turn_on();
        else
          direction_switch->turn_off();
      }
    }

    // 2. Fan on/off bridging
    // Note: We turn the fan component on/off but delegating the actual
    // PWM calculation to update_fan_logic() which uses the ramp_factor.
    // FIXED K-3: Use publish_state() to keep HA in sync.
    // publish_state() notifies HA/callbacks but does NOT trigger perform(),
    // so the PWM output is not affected — that's handled by update_fan_logic().
    if (main_fan) {
      if (!enable_fan) {
        if (main_fan->state) {
          main_fan->state = false;
          main_fan->publish_state();
        }
      } else {
        if (!main_fan->state) {
          main_fan->state = true;
          main_fan->publish_state();
        }
      }
    }

    // 3. Trigger PWM update (includes ramp factor)
    // This refers to the global function in automation_helpers.h
    ::update_fan_logic();
  }

  /**
   * @brief   Calculates current target state and applies it to hardware.
   */
  void update_hardware() {
    update_hardware(state_machine.get_target_state(millis()));
  }

  /**
   * @brief   Serializes the current state into a VentilationPacket.
   *
   * @details This method collects all local sensor readings, configuration
   *          pointers, and state machine positions to build a unified
   *          synchronization message.
   *
   * @param[in] type  The intent of the message (e.g., MSG_STATE or MSG_SYNC).
   *
   * @return  std::vector<uint8_t>  The packed binary payload.
   */
  std::vector<uint8_t> build_packet(MessageType type) {
    // FIXED CR-4: Single consistent timestamp for entire packet build
    const uint32_t now = millis();
    ESP_LOGD("vent_sync",
             "Building packet type %d from device %d. Clearing pending_broadcast.", type, device_id);
    VentilationPacket pkt;
    memset(&pkt, 0, sizeof(pkt));
    pkt.magic_header = PACKET_MAGIC;
    pkt.protocol_version =
        PROTOCOL_VERSION; // FIXED K2: stamp version for peer validation
    pkt.floor_id = floor_id;
    pkt.room_id = room_id;
    pkt.device_id = device_id;
    pkt.msg_type = type;
    pkt.current_mode = state_machine.current_mode;
    pkt.current_mode_index = (mode_index_global_ != nullptr) ? static_cast<uint8_t>(mode_index_global_->value()) : 0;
    pkt.remaining_duration_ms = state_machine.get_remaining_duration(now);
    pkt.fan_intensity = current_fan_intensity;
    pkt.timestamp_ms = now;
    
    // Populate Config with explicit null checks to ensure valid packets
    // Fallbacks = factory defaults (defaults.h / hvac_coordinator.h, mirrored by the YAML substitutions)
    namespace df = ventosync::defaults;
    namespace hv = ventosync::hvac;
    pkt.automatik_min_fan_level = static_cast<uint8_t>(automatik_min_fan_level_global_ != nullptr ? automatik_min_fan_level_global_->value() : df::AUTO_MIN_FAN_LEVEL);
    pkt.automatik_max_fan_level = static_cast<uint8_t>(automatik_max_fan_level_global_ != nullptr ? automatik_max_fan_level_global_->value() : df::AUTO_MAX_FAN_LEVEL);
    pkt.auto_co2_threshold_val = static_cast<uint16_t>(auto_co2_threshold_global_ != nullptr ? auto_co2_threshold_global_->value() : df::AUTO_CO2_THRESHOLD_PPM);
    pkt.auto_humidity_threshold_val = static_cast<uint8_t>(auto_humidity_threshold_global_ != nullptr ? auto_humidity_threshold_global_->value() : df::AUTO_HUMIDITY_THRESHOLD_PCT);
    pkt.auto_presence_val = auto_presence_global_ != nullptr ? static_cast<int8_t>(auto_presence_global_->value()) : 0;
    pkt.max_led_brightness = max_led_brightness_global_ != nullptr ? static_cast<float>(max_led_brightness_global_->value())
                                                                   : df::LED_MAX_BRIGHTNESS_PCT / 100.0f;

    // Smart Climate Control config (room-wide, adopted by peers via handle_config_sync)
    pkt.hvac_co2_threshold = static_cast<uint16_t>(hvac_co2_threshold_global_ != nullptr ? static_cast<float>(hvac_co2_threshold_global_->value()) : hv::DEFAULT_CO2_THRESHOLD_PPM);
    pkt.hvac_emergency_co2 = static_cast<uint16_t>(hvac_emergency_co2_global_ != nullptr ? static_cast<float>(hvac_emergency_co2_global_->value()) : hv::DEFAULT_EMERGENCY_CO2_PPM);
    pkt.hvac_max_fan_level = static_cast<uint8_t>(hvac_max_fan_level_global_ != nullptr ? hvac_max_fan_level_global_->value() : hv::DEFAULT_MAX_FAN_LEVEL);
    pkt.room_flags = 0;
    if (hvac_enabled_global_ != nullptr && hvac_enabled_global_->value()) pkt.room_flags |= ROOM_FLAG_HVAC_ENABLED;
    if (hvac_local_ac_active) pkt.room_flags |= ROOM_FLAG_AC_ACTIVE;    // own HA state only
    if (window_local_open) pkt.room_flags |= ROOM_FLAG_WINDOW_OPEN;     // own HA state only
    if (presence_local) pkt.room_flags |= ROOM_FLAG_PRESENCE;           // own radar only
    if (nox_boost_enabled_global_ != nullptr && nox_boost_enabled_global_->value())
      pkt.room_flags |= ROOM_FLAG_NOX_BOOST_ENABLED;
    if (nox_local_active) pkt.room_flags |= ROOM_FLAG_NOX_ACTIVE;       // own SGP41 only
    if (nox_local_strong) pkt.room_flags |= ROOM_FLAG_NOX_STRONG;       // own SGP41 only
    if (!state_machine.is_phase_a) pkt.room_flags |= ROOM_FLAG_PHASE_B;   // own configuration (setup wizard)

    // Vacation snapshot: only the device LEADING a vacation shares its
    // pre-vacation state (VACATION_STATE_LEADING). Followers send the sentinel,
    // so an adopted snapshot is never re-broadcast (no latching between
    // devices) and exactly one source exists per room.
    pkt.vacation_pre_mode_index = ventosync::room::VACATION_SNAPSHOT_NONE;
    pkt.vacation_pre_intensity = 0;
    if (vacation_state_global_ != nullptr &&
        vacation_state_global_->value() == ventosync::room::VACATION_STATE_LEADING &&
        pre_vacation_mode_index_global_ != nullptr && pre_vacation_intensity_global_ != nullptr) {
      const int idx = pre_vacation_mode_index_global_->value();
      const int lvl = pre_vacation_intensity_global_->value();
      // Out-of-range NVS values map to invalid sentinels (never wrap into range)
      ventosync::room::VacationSnapshot snap;
      snap.mode_index = (idx >= 0 && idx <= 255) ? static_cast<uint8_t>(idx)
                                                 : ventosync::room::VACATION_SNAPSHOT_NONE;
      snap.intensity = (lvl >= 0 && lvl <= 255) ? static_cast<uint8_t>(lvl) : 0;
      if (snap.valid()) {
        pkt.vacation_pre_mode_index = snap.mode_index;
        pkt.vacation_pre_intensity = snap.intensity;
      }
    }

    // Smart-Automatik level override (room-wide state, 0 = none)
    pkt.auto_override_level = level_override.wire_level(now);
    pkt.auto_override_remaining_s = level_override.wire_remaining_s(now);
    pkt.auto_override_duration_min = static_cast<uint16_t>(std::clamp(
        auto_override_duration_global_ != nullptr ? auto_override_duration_global_->value()
                                                  : ventosync::auto_override::DEFAULT_DURATION_MIN,
        ventosync::auto_override::MIN_DURATION_MIN, ventosync::auto_override::MAX_DURATION_MIN));

    // Vacation preset (room-wide setting, clamped into the ranges parse() accepts)
    pkt.vacation_preset_mode_index = static_cast<uint8_t>(std::clamp(
        vacation_preset_mode_global_ != nullptr ? vacation_preset_mode_global_->value() : df::VACATION_MODE_INDEX,
        0, static_cast<int>(ventosync::packet::MODE_INDEX_COUNT) - 1));
    pkt.vacation_preset_level = static_cast<uint8_t>(std::clamp(
        vacation_preset_level_global_ != nullptr ? vacation_preset_level_global_->value() : df::VACATION_LEVEL, 1, 10));

    // Summer cooling threshold (room-wide setting, clamped into the range parse() accepts)
    pkt.summer_cooling_threshold = static_cast<uint8_t>(std::clamp(
        summer_cooling_threshold_global_ != nullptr ? summer_cooling_threshold_global_->value()
                                                    : static_cast<int>(ventosync::summer::DEFAULT_THRESHOLD_C),
        ventosync::summer::THRESHOLD_MIN_C, ventosync::summer::THRESHOLD_MAX_C));

    // CO2 intensive ventilation: room-wide settings (clamped into the ranges parse() accepts) and own state
    namespace cb = ventosync::co2_boost;
    const auto setting = [](esphome::globals::RestoringGlobalsComponent<int> *g, int fallback, int min, int max) {
      return std::clamp(g != nullptr ? g->value() : fallback, min, max);
    };
    pkt.co2_boost_start = static_cast<uint16_t>(
        setting(co2_boost_start_global_, cb::DEFAULT_START_PPM, cb::START_MIN_PPM, cb::START_MAX_PPM));
    pkt.co2_boost_target = static_cast<uint16_t>(
        setting(co2_boost_target_global_, cb::DEFAULT_TARGET_PPM, cb::TARGET_MIN_PPM, cb::TARGET_MAX_PPM));
    pkt.co2_boost_duration_min = static_cast<uint8_t>(
        setting(co2_boost_duration_global_, cb::DEFAULT_MAX_DURATION_MIN, cb::DURATION_MIN_MIN, cb::DURATION_MAX_MIN));
    if (co2_boost_local) pkt.room_flags2 |= ROOM_FLAG2_CO2_BOOST;  // own CO2 sensor only

    // Nachtbetrieb: room-wide settings
    namespace nm = ventosync::night;
    if (night_enabled_global_ != nullptr && night_enabled_global_->value()) pkt.room_flags2 |= ROOM_FLAG2_NIGHT_ENABLED;
    pkt.night_level = static_cast<uint8_t>(
        setting(night_level_global_, nm::DEFAULT_MAX_LEVEL, nm::LEVEL_MIN, nm::LEVEL_MAX));
    pkt.night_start_min = static_cast<uint16_t>(
        setting(night_start_global_, nm::DEFAULT_START_MIN, nm::TIME_MIN_MIN, nm::TIME_MAX_MIN));
    pkt.night_end_min = static_cast<uint16_t>(
        setting(night_end_global_, nm::DEFAULT_END_MIN, nm::TIME_MIN_MIN, nm::TIME_MAX_MIN));

    pkt.vent_return_mode_index = static_cast<uint8_t>(ventosync::mode_return::target(
        vent_return_mode_global_ != nullptr ? vent_return_mode_global_->value() : ventosync::mode_return::INDEX_RECOVERY,
        false));

    // Own device name (display only, empty without one)
#ifdef USE_TEXT
    if (device_name_text_ != nullptr && device_name_text_->has_state()) {
      const std::string &name = device_name_text_->state;
      ventosync::packet::copy_device_name(pkt.device_name, sizeof(pkt.device_name), name.data(), name.size());
    }
#endif
    
    // Timers
    // FIXED H-4: Clamp before cast to prevent silent uint16_t truncation
    constexpr uint32_t MAX_TIMER_MS = 1440u * 60u * 1000u; // 24h
    static_assert(1440u <= std::numeric_limits<uint16_t>::max(),
        "uint16_t too small for max timer value in minutes");
    pkt.sync_interval_min = static_cast<uint16_t>(
        std::min(sync_interval_ms, MAX_TIMER_MS) / 60000u);
    // The running timer (0 = none) and, separately, the room-wide setting.
    // Firmware up to 1.7.1 reads both from vent_timer_min: it ends one-way
    // operation by it, otherwise takes it over as the setting.
    pkt.vent_timer_min = static_cast<uint16_t>(
        std::min(state_machine.ventilation_duration_ms, MAX_TIMER_MS) / 60000u);
    if (vent_timer_global_ != nullptr && vent_timer_global_->value() >= 0) {
      const int setting = std::clamp(vent_timer_global_->value(), 0, VENT_SETTING_MAX_MIN);
      pkt.room_flags2 |= ventosync::packet::vent_setting_flags(setting);
      if (state_machine.current_mode != MODE_VENTILATION) pkt.vent_timer_min = static_cast<uint16_t>(setting);
    }

    pkt.cycle_pos_ms = state_machine.get_cycle_pos(now);
    pkt.phase_state = state_machine.global_phase;
    if (state_machine.current_mode == MODE_VENTILATION) {
      pkt.vent_swapped = state_machine.vent_swapped ? 1 : 0;
      pkt.vent_direction_elapsed_s = static_cast<uint16_t>(state_machine.vent_direction_elapsed(now) / 1000u);
      pkt.vent_swap_interval_min = static_cast<uint8_t>(state_machine.vent_swap_interval_ms / 60000u);
    }

    // Fill sensor data from local components if bound
    pkt.fan_rpm = (fan_rpm_sensor_ && fan_rpm_sensor_->has_state()) ? fan_rpm_sensor_->state : static_cast<float>(NAN);
    pkt.board_temp = (board_temp_sensor_ && board_temp_sensor_->has_state()) ? board_temp_sensor_->state : static_cast<float>(NAN);

    // Room temperature / humidity of the sensor board at H2 (SCD43 or SHT45;
    // NaN without a board or while its stale guard holds NaN)
    pkt.room_temp = (scd41_temp_sensor_ && scd41_temp_sensor_->has_state())
        ? scd41_temp_sensor_->state : static_cast<float>(NAN);
    pkt.room_humidity = (scd41_humidity_sensor_ && scd41_humidity_sensor_->has_state())
        ? scd41_humidity_sensor_->state : static_cast<float>(NAN);

    // Effective CO2 (NaN when no sensor or stale) — shared for Smart Climate Control
    pkt.room_co2 = (co2_sensor_ && co2_sensor_->has_state()) ? co2_sensor_->state : static_cast<float>(NAN);

    // Sync PID demand and NTC values
    pkt.pid_demand = local_pid_demand;
    pkt.t_in = local_t_in;
    pkt.t_out = local_t_out;

    std::vector<uint8_t> data(sizeof(VentilationPacket));
    memcpy(data.data(), &pkt, sizeof(VentilationPacket));

    pending_broadcast = false;
    return data;
  }
};

} // namespace esphome
