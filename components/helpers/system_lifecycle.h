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
// File:        system_lifecycle.h
// Description: System-wide mode orchestration and lifecycle hooks.
// Author:      Thomas Engeroff
// Created:     2026-03-29
// Modified:    2026-12-31
// ==========================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <esp_system.h>
#include "globals.h"

/// Running time not yet added to filter_operating_hours (written every 8 h).
namespace filter_state {
  inline uint32_t accumulator_ms = 0;
}

/// Time stamps before 2019 come from a clock that was not set yet (ESPTime::is_valid()).
constexpr int MIN_VALID_TIMESTAMP = 1546300800;

/// Filter changed: both counters start over. Without a valid time the date
/// follows with the first time synchronisation.
inline void reset_filter_counters() {
  const auto now = sntp_time->now();
  filter_state::accumulator_ms = 0;
  filter_operating_hours->value() = 0.0f;
  filter_reminder_sent->value() = false;
  filter_last_change_ts->value() = now.is_valid() ? static_cast<int>(now.timestamp) : 0;
  ESP_LOGI("filter", "Filter counters reset. Timestamp: %d", filter_last_change_ts->value());
}

constexpr float FILTER_LIFE_DAYS = 365.0f;       ///< Days of operation.
constexpr float FILTER_MAX_AGE_DAYS = 1095.0f;   ///< 3 years since the last change.
constexpr float FILTER_REMINDER_DAYS = 14.0f;    ///< Reminder this long before the change is due.

/// Days until the filter change is due, whichever limit comes first (negative = overdue).
/// Without a valid time only the days of operation count.
inline float filter_days_left() {
  float left = FILTER_LIFE_DAYS - filter_operating_hours->value() / 24.0f;
  const auto now = sntp_time->now();
  const int changed = filter_last_change_ts->value();
  if (changed >= MIN_VALID_TIMESTAMP && now.is_valid()) {
    left = std::min(left, FILTER_MAX_AGE_DAYS - static_cast<float>(now.timestamp - changed) / 86400.0f);
  }
  return left;
}

/// True after 365 days of operation or 3 years since the last filter change.
inline bool is_filter_change_due() { return filter_days_left() < 0.0f; }

/// True in the last 14 days before the filter change is due.
inline bool is_filter_change_soon() {
  const float left = filter_days_left();
  return left >= 0.0f && left <= FILTER_REMINDER_DAYS;
}

/// The push message of the reminder is still to be sent (once per filter).
inline bool is_filter_reminder_pending() { return !filter_reminder_sent->value() && is_filter_change_soon(); }

/// Text of the push message.
inline std::string filter_reminder_text() {
  const int days = std::max(1, static_cast<int>(std::ceil(filter_days_left())));
  return "Der Filter ist in etwa " + std::to_string(days) + (days == 1 ? " Tag" : " Tagen") +
         " fällig. Bitte rechtzeitig Ersatz besorgen.";
}

/**
 * @brief   Tracks operating hours for the ventilation filter.
 *
 * @details Increments the counter whenever the ventilation runs (any mode but "Aus").
 *          This data is used to trigger maintenance alarms in Home Assistant.
 */
inline void update_filter_analytics() {
  if (ventilation_enabled == nullptr || filter_operating_hours == nullptr) return;

  static uint32_t last_update_ms = 0;
  const uint32_t now_ms = millis();

  if (last_update_ms == 0) {
    last_update_ms = now_ms;
    return;
  }

  if (ventilation_enabled->value()) {
    const uint32_t elapsed_ms = now_ms - last_update_ms;
    // FIXED H-1: Accumulate in uint32_t to avoid float precision loss
    uint32_t &filter_ms_accumulator = filter_state::accumulator_ms;
    filter_ms_accumulator += elapsed_ms;

    // Accumulate time. We only add to the float and trigger an NVS save every 8 hours
    // to prevent NVS Wear-Out (max 3 writes/day).
    if (filter_ms_accumulator >= 28800000) { // 8 hours
      filter_operating_hours->value() += static_cast<float>(filter_ms_accumulator) / 3600000.0f;
      filter_ms_accumulator = 0;
      ESP_LOGD("filter", "Filter operating hours updated and NVS save triggered: %.2f", filter_operating_hours->value());
    }
  }
  last_update_ms = now_ms;

  if (sntp_time == nullptr || filter_last_change_ts == nullptr) return;
  auto now = sntp_time->now();
  if (filter_last_change_ts->value() < MIN_VALID_TIMESTAMP && now.is_valid()) {
    filter_last_change_ts->value() = now.timestamp;
    ESP_LOGI("filter", "Initial filter timestamp set: %d", filter_last_change_ts->value());
  }
}

/**
 * @brief   Central orchestrator for mode transitions.
 *
 * @details This function is the "brain" for all mode changes, whether from
 *          buttons or the UI. It handles the specific requirements of each
 *          mode (e.g., auto-timers for Ventilation, motor-stop for Off).
 *
 * @param[in] mode_index  Target mode (0: Auto, 1: WRG, 2: Vent, 3: Boost, 4: Off).
 *
 * @note    In the "Aus" (Off) mode, the system remains active to stay reachable
 *          via WiFi, but the motor is commanded to 50% PWM (neutral stop).
 */
inline void cycle_operating_mode(int mode_index) {
  auto *v = ventilation_ctrl;
  if (v == nullptr) return;

  // Bounds check for mode_index
  if (mode_index < 0 || mode_index >= MODE_INDEX_COUNT) {
      ESP_LOGE("mode", "Invalid mode_index %d — defaulting to WRG (%d). Possible NVS corruption.",
               mode_index, MODE_INDEX_WRG);
      mode_index = MODE_INDEX_WRG;
  }

  if (auto_mode_active != nullptr) {
    auto_mode_active->value() = false; // Reset by default
  }
  // A mode change (including re-selecting Smart-Automatik) ends the level
  // override; the following MSG_STATE carries "no override" to the room.
  auto_override_clear("Moduswechsel");
  co2_boost_abort();

  // Mode names for HA select sync — defined centrally in globals.h as MODE_NAMES[].
  // Must match `luefter_modus` select options in ui_controls.yaml EXACTLY.

  switch (mode_index) {
  case 0: // Automatik
    if (ventilation_enabled != nullptr) ventilation_enabled->value() = true;
    if (auto_mode_active != nullptr) auto_mode_active->value() = true;
    
    // ── Clean PID state for gentle ramp-up from scratch ──
    // Step 1: Reset PID controller internal integral accumulators
    if (pid_co2 != nullptr) pid_co2->reset_integral_term();
    if (pid_humidity != nullptr) pid_humidity->reset_integral_term();
    
    // Step 2: Zero the demand OUTPUT globals. Without this, the stale
    // high value from the previous PID cycle persists for up to 30s
    // (until the PID controller recalculates on the next sensor update).
    // evaluate_auto_mode() reads these globals, so stale values cause
    // an immediate fan jump even though the integral was just reset.
    if (co2_pid_result != nullptr) co2_pid_result->value() = 0.0f;
    if (humidity_pid_result != nullptr) humidity_pid_result->value() = 0.0f;
    
    // Step 3: Reset CO2 priority flag so demand logic reassesses cleanly
    v->co2_is_controlling = false;
    
    // Proper ESPHome state management interaction
    v->set_mode(esphome::MODE_ECO_RECOVERY);
    evaluate_auto_mode(true); // Force immediate PID evaluation — starts at min level
    break;

  case 1: // Heat Recovery (manual)
    if (ventilation_enabled != nullptr) ventilation_enabled->value() = true;
    
    v->set_mode(esphome::MODE_ECO_RECOVERY);
    break;

  case 2: // Ventilation — "Durchlüften Dauer" (minutes, 0 = continuous)
    if (ventilation_enabled != nullptr) ventilation_enabled->value() = true;
    v->set_mode(esphome::MODE_VENTILATION,
                static_cast<uint32_t>(std::clamp(vent_timer_val->value(), 0, esphome::VENT_SETTING_MAX_MIN)) * 60000u);
    break;

  case 3: // Boost ventilation
    if (ventilation_enabled != nullptr) ventilation_enabled->value() = true;
    
    v->set_mode(esphome::MODE_STOSSLUEFTUNG);
    break;

  case 4: // Aus — room-wide like every other mode
    // Ventilation disabled, motor stopped at 50% PWM. Wi-Fi, API, sensors and
    // ESP-NOW stay active (there is no separate sleep state).
    if (ventilation_enabled != nullptr) ventilation_enabled->value() = false;
    
    // set_mode() -> update_hardware() also publishes the HA fan entity
    // (lueftung_fan = main_fan) as off.
    v->set_mode(esphome::MODE_OFF);

    // Hardware: VarioPro motor controller requires 50% PWM as "stop" signal.
    if (fan_pwm_primary != nullptr) fan_pwm_primary->set_level(0.5f);
    break;
  }

  // Update state trackers for networking and UI persistence
  if (current_mode_index != nullptr) {
    current_mode_index->value() = mode_index;
  }
  remember_active_mode(mode_index);

  // Sync HA select dropdown (mode_index is range-checked above)
  const std::string mode_str = MODE_NAMES[mode_index];
  if (luefter_modus != nullptr && std::string(luefter_modus->current_option()) != mode_str) {
    luefter_modus->publish_state(mode_str);
  }

  if (mode_index != MODE_INDEX_AUS) {
    if (fan_speed_update != nullptr) fan_speed_update->execute();
  }

  ESP_LOGI("mode", "Mode changed to index %d", mode_index);
}

/**
 * @brief   Reflects an expired Durchlüften timer in the UI and the room.
 *
 * @details The pure state machine falls back to MODE_ECO_RECOVERY when the
 *          MODE_VENTILATION timer expires but cannot reach the UI. Without this
 *          the HA select / fan preset kept showing "Durchlüften", the mode
 *          button continued from the wrong index and the Master heartbeat
 *          distributed a stale mode index. The room returns to the mode it had
 *          before (mode_return.h), during the vacation to heat recovery. Called every second
 *          (logic_automation.yaml).
 */
inline void handle_ventilation_timer_expiry() {
  auto *v = ventilation_ctrl;
  if (v == nullptr || !v->state_machine.ventilation_timer_expired) return;
  v->state_machine.ventilation_timer_expired = false;

  // Only the manual Durchlüften mode uses a timer (the Smart-Automatik summer
  // bypass runs without one) — never touch the UI while the automatic runs.
  if (auto_mode_active != nullptr && auto_mode_active->value()) return;

  const int target = ventosync::mode_return::target(
      vent_return_mode_index != nullptr ? vent_return_mode_index->value() : MODE_INDEX_WRG,
      vacation_state != nullptr && vacation_state->value() != 0);
  ESP_LOGI("mode", "Durchlüften timer expired -> %s", MODE_NAMES[target]);
  cycle_operating_mode(target);
  // Back to "Aus": the Power button must not start Durchlüften again
  if (target == MODE_INDEX_AUS && last_active_mode_index != nullptr) last_active_mode_index->value() = MODE_INDEX_AUTO;
  ha_fan_sync_state();
  if (update_leds != nullptr) update_leds->execute();
  v->pending_broadcast = true; // peers get the new mode index with the next MSG_SYNC
}


/**
 * @brief   Syncs persistent configuration from HA entities to the C++ core.
 *
 * @details Ensures that the VentilationController has the correct Floor, Room,
 *          and Device IDs before starting any synchronization. This prevents
 *          network collisions during the early boot phase.
 */
inline void sync_config_to_controller() {
  auto *v = ventilation_ctrl;
  if (v == nullptr) return;

  // FIXED H-2: Explicit range check before uint8_t fallback cast
  auto safe_to_uint8 = [](float val, const char* name) -> uint8_t {
      if (val < 0.0f || val > 255.0f) {
          ESP_LOGW("boot", "%s out of uint8 range: %.1f — using 0", name, val);
          return 0;
      }
      return static_cast<uint8_t>(val);
  };

  uint8_t floor = (config_floor_id != nullptr && !std::isnan(config_floor_id->state)) ? safe_to_uint8(config_floor_id->state, "floor_id") : 0;
  uint8_t room = (config_room_id != nullptr && !std::isnan(config_room_id->state)) ? safe_to_uint8(config_room_id->state, "room_id") : 0;
  uint8_t dev = (config_device_id != nullptr && !std::isnan(config_device_id->state)) ? safe_to_uint8(config_device_id->state, "device_id") : 0;

  // Abort if NVS has not yet restored valid non-zero IDs
  if (floor == 0 || room == 0 || dev == 0) {
    ESP_LOGW("boot", "Config IDs not yet restored (F:%d R:%d D:%d) — skipping controller sync.", 
             floor, room, dev);
    return;
  }

  v->set_floor_id(floor);
  v->set_room_id(room);
  v->set_device_id(dev);

  if (config_phase != nullptr) {
    bool is_phase_a = (std::string(config_phase->current_option()) == "Phase A (Startet mit Zuluft)");
    v->set_is_phase_a(is_phase_a);
  }

  ESP_LOGI("boot", "Status Sync: Floor %d, Room %d, Device %d", 
           v->floor_id, v->room_id, v->device_id);
}

/**
 * @brief   Shows the active room-wide settings in HA after a reboot.
 *
 * @details The restoring globals are the source of truth for the room-wide
 *          Smart-Automatik settings (synced via ESP-NOW). Their HA numbers
 *          only persist values set on this device: handle_config_sync()
 *          mirrors a peer's change with publish_state(), which a template
 *          number does not save. After a reboot such a number showed its old
 *          own value while the device regulated with the room's value — the
 *          setting looked ignored (GitHub issue #55).
 */
inline void publish_room_settings_from_globals() {
  auto show = [](esphome::number::Number *n, float value) {
    if (n == nullptr) return;
    if (std::isnan(n->state) || std::abs(n->state - value) > 0.01f) {
      ESP_LOGI("boot", "%s: %.0f -> %.0f (room setting)", LOG_STR_ARG(n->get_log_name()), n->state, value);
      n->publish_state(value);
    }
  };
  if (automatik_min_fan_level != nullptr) show(automatik_min_luefterstufe, automatik_min_fan_level->value());
  if (automatik_max_fan_level != nullptr) show(automatik_max_luefterstufe, automatik_max_fan_level->value());
  if (auto_co2_threshold_val != nullptr) show(auto_co2_threshold, auto_co2_threshold_val->value());
  if (auto_humidity_threshold_val != nullptr) show(auto_humidity_threshold, auto_humidity_threshold_val->value());
  if (auto_presence_val != nullptr) show(auto_presence_slider, auto_presence_val->value());
  if (hvac_co2_threshold_val != nullptr) show(hvac_co2_threshold, hvac_co2_threshold_val->value());
  if (hvac_emergency_co2_val != nullptr) show(hvac_emergency_co2, hvac_emergency_co2_val->value());
  if (hvac_max_fan_level_val != nullptr) show(hvac_max_fan_level, hvac_max_fan_level_val->value());
  if (auto_override_duration_val != nullptr) show(auto_override_duration, auto_override_duration_val->value());
  if (summer_cooling_threshold != nullptr) show(auto_summer_cooling_threshold, summer_cooling_threshold->value());
  if (co2_boost_start_val != nullptr) show(co2_boost_start, co2_boost_start_val->value());
  if (co2_boost_target_val != nullptr) show(co2_boost_target, co2_boost_target_val->value());
  if (co2_boost_duration_val != nullptr) show(co2_boost_duration, co2_boost_duration_val->value());
  if (night_level_val != nullptr) show(night_level, night_level_val->value());
  if (night_start != nullptr) night_start->update();  // reads its global
  if (night_end != nullptr) night_end->update();
  if (vent_timer_val != nullptr) show(vent_timer, vent_timer_val->value());
  if (sync_interval_val != nullptr) show(sync_interval_config, sync_interval_val->value());
  if (max_led_brightness != nullptr) show(led_max_brightness_config, max_led_brightness->value() * 100.0f);
}

/**
 * @brief   Main system initialization after NVS and WiFi are ready.
 * 
 * @details Detects watchdog resets for stability tracking, initializes
 *          the C++ controller from persistent HA state, and boots
 *          the PID controllers for automated modes.
 *
 * @note    Moved from YAML to C++ for better maintainability.
 */
inline void run_system_boot_initialization() {
  // 1. Watchdog Reset Detection
  esp_reset_reason_t reason = esp_reset_reason();
  bool is_critical_reset = false;
  const char* reset_reason_str = "Unknown";
  
  switch (reason) {
      case ESP_RST_WDT:       reset_reason_str = "WDT"; is_critical_reset = true; break;
      case ESP_RST_TASK_WDT:  reset_reason_str = "TASK_WDT"; is_critical_reset = true; break;
      case ESP_RST_INT_WDT:   reset_reason_str = "INT_WDT (ISR blocked!)"; is_critical_reset = true; break;
      case ESP_RST_PANIC:     reset_reason_str = "PANIC (crash/stack overflow)"; is_critical_reset = true; break;
      case ESP_RST_BROWNOUT:  reset_reason_str = "BROWNOUT (power issue!)"; is_critical_reset = true; break;
      case ESP_RST_SW:        reset_reason_str = "Software reset (OTA/reboot cmd)"; break;
      case ESP_RST_POWERON:   reset_reason_str = "Power-on"; break;
      default:                break;
  }
  
  ESP_LOGI("boot", "Reset reason: %s", reset_reason_str);
  
  if (is_critical_reset && watchdog_restarts_count != nullptr) {
      watchdog_restarts_count->value()++;
      if (watchdog_restarts != nullptr) {
          watchdog_restarts->publish_state(watchdog_restarts_count->value());
      }
      ESP_LOGW("system", "Critical reset #%d: %s",
               static_cast<int>(watchdog_restarts_count->value()), reset_reason_str);
  }

  // 2. Controller & Mode Init
  sync_config_to_controller();
  // First boot with these globals: take over the values stored by the HA
  // numbers (sync intervals above the 5 min maximum of older firmware are clamped).
  if (vent_timer_val->value() < 0) {
    vent_timer_val->value() = ventosync::settings::VENT_TIMER.clamp(
        std::isnan(vent_timer->state) ? 0 : std::lround(vent_timer->state));
  }
  if (sync_interval_val->value() < 0) {
    sync_interval_val->value() = ventosync::room::clamp_sync_interval_min(sync_interval_config->state);
  }
  publish_room_settings_from_globals();
  // "Lüftertyp" is a template select with a lambda: show the stored fan type
  // now instead of after its first poll (HA, dashboard /state, setup wizard).
  id(config_fan_type).publish_state(fan_type_name());
  ESP_LOGI("boot", "Lüftertyp: %s", fan_type_name().c_str());
  apply_fan_pwm_frequency();  // per fan type (both 2 kHz)
  if (ventilation_ctrl != nullptr) {
    ventilation_ctrl->set_sync_interval(
        static_cast<uint32_t>(ventosync::room::clamp_sync_interval_min(sync_interval_val->value())) * 60000u);
  }
  // The controller starts with its default level (5) and only learns the
  // level on a change — until then every packet carried 5, so after a Master
  // reboot the slaves followed level 5 in Smart-Automatik instead of the
  // automatic / its minimum (GitHub issue #55).
  if (fan_intensity_level != nullptr && ventilation_ctrl != nullptr) {
    ventilation_ctrl->set_fan_intensity(
        static_cast<uint8_t>(std::clamp(static_cast<int>(fan_intensity_level->value()), 1, 10)), false);
  }
  if (current_mode_index != nullptr) {
    int saved_mode = current_mode_index->value();
    if (saved_mode < 0 || saved_mode > 4) {
        ESP_LOGW("boot", "Saved mode %d invalid — resetting to WRG", saved_mode);
        saved_mode = 1;
        current_mode_index->value() = saved_mode;
    }
    cycle_operating_mode(saved_mode);
  }

  // 3. PID Controllers
  if (pid_co2 != nullptr) {
    auto call = pid_co2->make_call();
    call.set_mode(esphome::climate::CLIMATE_MODE_COOL);
    if (auto_co2_threshold_val != nullptr) {
      call.set_target_temperature(auto_co2_threshold_val->value());
    }
    call.perform();
  }
  if (pid_humidity != nullptr) {
    auto call = pid_humidity->make_call();
    call.set_mode(esphome::climate::CLIMATE_MODE_COOL);
    if (auto_humidity_threshold_val != nullptr) {
      call.set_target_temperature(auto_humidity_threshold_val->value());
    }
    call.perform();
  }

  // 4. Load saved peers from NVS
  load_peers_from_runtime_cache();

  ESP_LOGI("boot", "Phase 1 complete: Controller, PID, Peers loaded");
}

/**
 * @brief   Flashes all status LEDs for a bootstrap self-test.
 *
 * @details Provides visual confirmation that the PCA9685 LED driver is
 *          functioning and that all 8 LEDs are wired correctly.
 */
inline void run_led_self_test() {
  // FIXED H-4: Critical LEDs: System cannot perform a meaningful self-test without them
  if (status_led_power == nullptr) {
      ESP_LOGW("boot", "Power LED not ready — self-test skipped");
      return;
  }

  auto safe_turn_on = [](esphome::light::LightState *led) {
      if (led != nullptr) {
          auto call = led->turn_on();
          call.set_brightness(1.0f);
          call.perform();
      }
  };

  // 1. Turn on all mode and status LEDs
  if (status_led_mode_wrg) {
      auto call_wrg = status_led_mode_wrg->turn_on();
      call_wrg.set_effect("None");
      call_wrg.set_brightness(1.0f);
      call_wrg.perform();
  }

  safe_turn_on(status_led_mode_vent);
  safe_turn_on(status_led_power);

  // 2. Turn on all level indicator LEDs
  safe_turn_on(status_led_l1);
  safe_turn_on(status_led_l2);
  safe_turn_on(status_led_l3);
  safe_turn_on(status_led_l4);
  safe_turn_on(status_led_l5);

  // 3. Turn on Master LED for test
  if (status_led_master) {
      auto call_master = status_led_master->turn_on();
      call_master.set_effect("None");
      call_master.set_brightness(1.0f);
      call_master.perform();
  }
  
  // Force state tracking to 1.0/None so the control logic realizes it's ON
  // and needs to be turned OFF if this is not a Master device.
  led_state::last_master_effect = "None";
  led_state::last_master_brightness = 1.0f;

  ESP_LOGI("boot", "LED self-test: all LEDs on");
}
