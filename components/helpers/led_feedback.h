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
// File:        led_feedback.h
// Description: Visual system status feedback via physical LEDs.
// Author:      Thomas Engeroff
// Created:     2026-03-29
// Modified:    2026-12-31
// ==========================================================================
#pragma once
#include "globals.h"

namespace led_guard {

  /**
   * @brief   Turns off an LED if it is not a nullptr.
   * @param[in] led  Pointer to the LightState component.
   */
  inline void turn_off_safe(esphome::light::LightState *led) {
      if (led != nullptr) led->turn_off().perform();
  }

  /**
   * @brief   Turns on an LED with specified brightness if it is not a nullptr.
   * @param[in] led         Pointer to the LightState component.
   * @param[in] brightness  Target brightness (0.0 to 1.0).
   */
  inline void turn_on_safe(esphome::light::LightState *led, float brightness) {
      if (led != nullptr) led->turn_on().set_brightness(brightness).perform();
  }

  /**
   * @brief   Turns on an LED with a specific effect and optional brightness.
   * @param[in] led         Pointer to the LightState component.
   * @param[in] effect      Name of the effect to start.
   * @param[in] brightness  Optional brightness override.
   */
  inline void turn_on_effect_safe(esphome::light::LightState *led, const char *effect, float brightness = -1.0f) {
      if (led == nullptr) return;
      auto call = led->turn_on();
      call.set_effect(effect);
      if (brightness >= 0.0f) call.set_brightness(brightness);
      call.perform();
  }

  /**
   * @brief   Turns off all 8 physical UI LEDs.
   */
  inline void turn_off_all_leds() {
      turn_off_safe(status_led_power);
      turn_off_safe(status_led_mode_wrg);
      turn_off_safe(status_led_mode_vent);
      turn_off_safe(status_led_l1);
      turn_off_safe(status_led_l2);
      turn_off_safe(status_led_l3);
      turn_off_safe(status_led_l4);
      turn_off_safe(status_led_l5);
  }

  /**
   * @brief   Turns off only the 5 level indicator LEDs.
   */
  inline void turn_off_level_leds() {
      turn_off_safe(status_led_l1);
      turn_off_safe(status_led_l2);
      turn_off_safe(status_led_l3);
      turn_off_safe(status_led_l4);
      turn_off_safe(status_led_l5);
  }

} // namespace led_guard

/// Brightness of the "Window Lock" and "Error Device" effects (ui_lights.yaml).
/// Repeated here so that starting an effect does not flash brighter.
constexpr float WINDOW_LED_BRIGHTNESS = 0.03f;
constexpr float DEVICE_LED_BRIGHTNESS = 0.10f;
/// A failed sensor or fan blinks by itself for this long (it may be a bedroom).
constexpr uint32_t DEVICE_ERROR_BLINK_MS = 60u * 60u * 1000u;

/// Sensor or fan of this device failed.
inline bool is_device_hardware_failed() {
  return auto_status_state::failed_sensor != nullptr || climate_alarm_state::climate_sensor_failed ||
         fan_monitor_detector.fault() != ventosync::fan_monitor::Fault::NONE;
}

/// @return true while the failure is shown on the Master LED.
inline bool is_device_error_shown(uint32_t now) {
  auto &since = led_state::device_error_since_ms;
  auto &hour_over = led_state::device_error_hour_over;
  if (!is_device_hardware_failed()) {
    since = now;
    hour_over = false;
    return false;
  }
  if (now - since >= DEVICE_ERROR_BLINK_MS) hour_over = true;  // latched (millis() wrap)
  return !hour_over || (ui_active != nullptr && ui_active->value());
}

/**
 * @brief   Checks for system error conditions and signals them via the Master LED.
 *
 * @details Implements a priority ladder for visual alerts:
 *          1. Thermal Warning (4 Pulses) - Highest priority.
 *          2. Own hardware: air sensor or fan failed (1 Pulse), for one hour,
 *             then only while the panel is awake after a key press.
 *          3. Peer Sync Error (2 Pulses).
 *          4. WiFi/API Disconnected (3 Pulses).
 *          5. Window open (slow and very dim, for 30 s).
 *
 *          The blink effects (ui_lights.yaml) set their own brightness.
 *
 *          To prevent "ghost" alerts during brief network drops (roaming),
 *          a 30s hysteresis is applied before the WiFi error is triggered.
 */
inline void check_master_led_error() {
  if (status_led_master == nullptr) return;

  // Robust Connection Check (Network + API Fallback)
  // Use ESPHome native network abstraction + API state to prevent false positives.
  bool network_up = esphome::network::is_connected();
  bool api_up = (esphome::api::global_api_server != nullptr) && 
                esphome::api::global_api_server->is_connected();
  
  bool is_functionally_connected = network_up || api_up;
  
  uint32_t now = millis();
  
  // Implement 30s Hysteresis to suppress "phantom" errors during brief signal drops (roaming)
  static uint32_t last_connected_ms = 0;
  static bool first_call = true;

  if (first_call) {
    // Starte den Hysterese-Timer erst ab dem ersten Aufruf
    last_connected_ms = now;
    first_call = false;
  }

  if (is_functionally_connected) {
    last_connected_ms = now;
  }
  
  // LED Error only triggers if offline for more than 30 seconds
  bool wifi_error_triggered = (now - last_connected_ms > 30000);
  
  bool peer_sync_error = false;
  bool peer_check_active = (peer_check_enabled != nullptr) && peer_check_enabled->value();
  
  // Silent for two heartbeats, or for 3 min while our packets stay unanswered
  // (a dead peer is dropped after MAX_PEER_SEND_FAILURES, possibly earlier).
  constexpr uint32_t MIN_SILENCE_MS = 180000;
  if (peer_check_active && now > MIN_SILENCE_MS) {
    const uint32_t two_beats = ventilation_ctrl != nullptr ? 2u * ventilation_ctrl->sync_interval_ms + 30000u : 0u;
    for (const auto &peer : peer_cache) {
      const uint32_t silence = now - peer.last_seen;
      peer_sync_error |= silence > std::max(MIN_SILENCE_MS, two_beats) ||
                         (silence > MIN_SILENCE_MS && peer.fail_count >= MAX_PEER_SEND_FAILURES / 2);
    }
  }

  const bool thermal_warning =
      thermal_shutdown::active || (thermal_warning_active != nullptr && thermal_warning_active->value());

  const bool device_error = is_device_error_shown(now);

  std::string target_effect = "None";
  const float max_b = (max_led_brightness != nullptr) ? max_led_brightness->value() : 1.0f;
  // No error: the Master's LED is dimly lit, a slave's off.
  float target_brightness = is_master() ? 0.3f * max_b : 0.0f;

  if (thermal_warning) {
    target_effect = "Warning Safety";
    target_brightness = 0.3f;
  } else if (device_error) {
    target_effect = "Error Device";
    target_brightness = DEVICE_LED_BRIGHTNESS;
  } else if (peer_sync_error) {
    target_effect = "Error Peer";
    target_brightness = 0.3f * max_b;
  } else if (wifi_error_triggered) {
    target_effect = "Error WiFi";
    target_brightness = 0.3f * max_b;
  } else if (ventilation_ctrl != nullptr && ventilation_ctrl->is_window_guard_pausing()) {
    // K2: Pulse the LED starting after 5s and until 35s to avoid disturbance at night.
    uint32_t lock_age = now - ventilation_ctrl->get_window_lock_activation_ms();
    if (lock_age >= 5000 && lock_age < 35000) {
        target_effect = "Window Lock";
        target_brightness = WINDOW_LED_BRIGHTNESS;
    }
  }

  if (target_effect != led_state::last_master_effect || std::abs(target_brightness - led_state::last_master_brightness) > 0.005f) {
    auto call = status_led_master->make_call();
    
    if (target_brightness > 0) {
      call.set_state(true);
      call.set_effect(target_effect);
      call.set_brightness(target_brightness);
    } else {
      // Slave Device / No Error: Turn off entirely.
      // NOTE: We do NOT call set_effect("None") here while turning off,
      // as this triggers a "cannot start effect when turning off" warning.
      call.set_state(false);
    }
    call.perform();
    
    ESP_LOGD("led", "Updating Master LED: effect='%s', brightness=%.2f (is_master=%s)", 
             target_effect.c_str(), target_brightness, is_master() ? "YES" : "NO");
             
    led_state::last_master_effect = target_effect;
    led_state::last_master_brightness = target_brightness;
  }
}

/**
 * @brief   Primary logic for updating the physical UI LEDs.
 *
 * @details This function maps the complex internal state (Auto Mode, Intensity, 
 *          Night Mode) to the 8 physical LEDs. It uses state-tracking to
 *          minimize I2C traffic to the PCA9685 driver, preventing bus
 *          congestion.
 *
 * @note    When @p ui_active is false, the display enters "Night Mode" where
 *          only the power LED remains dimly lit.
 */
inline void update_leds_logic(bool force) {
  // Always evaluate master LED errors first and independently
  // (It brings its own state-guard inside the function)
  check_master_led_error();

  auto *v = ventilation_ctrl;
  if (v == nullptr) return;

  // Kritische Pointer prüfen — ohne diese ist kein sinnvoller Output möglich
  if (status_led_power == nullptr) {
      ESP_LOGE("led", "status_led_power is null — LED update aborted");
      return;
  }

  const int current_mode = v->state_machine.current_mode;
  const bool is_ui_active = (ui_active != nullptr) ? ui_active->value() : true;
  const float max_b = (max_led_brightness != nullptr) ? max_led_brightness->value() : 1.0f;
  const bool is_auto = (auto_mode_active != nullptr) ? auto_mode_active->value() : false;
  const int intensity = (fan_intensity_level != nullptr) ? static_cast<int>(fan_intensity_level->value()) : 1;
  // Level override (Level button in Smart-Automatik): fast pulse instead of
  // the slow automatic pulse ("Automatik pausiert").
  const bool is_override = is_auto && v->level_override.active(millis());

  // FIXED: State tracking to prevent log spam and I2C flooding
  static bool  last_ui_active  = false;
  static int   last_mode       = -1;
  static int   last_intensity  = -1;
  static float last_max_b      = -1.0f;
  static bool  last_auto       = false;
  static bool  last_override   = false;

  static bool initialized = false;
  if (!initialized) {
      initialized = true;
      last_ui_active = !is_ui_active;
      last_auto      = !is_auto;
  }

  bool changed = force || (is_ui_active != last_ui_active) || 
                 (current_mode != last_mode) || (intensity != last_intensity) || 
                 (std::abs(max_b - last_max_b) > 0.01f) || (is_auto != last_auto) ||
                 (is_override != last_override);

  if (!changed) {
    return;
  }

  // Store new state
  last_ui_active = is_ui_active;
  last_mode = current_mode;
  last_intensity = intensity;
  last_max_b = max_b;
  last_auto = is_auto;
  last_override = is_override;

  // 1. Case: UI Inactive (Dimming/Night mode)
  if (!is_ui_active) {
    led_guard::turn_on_safe(status_led_power, 0.1f * max_b);
    led_guard::turn_off_safe(status_led_mode_wrg);
    led_guard::turn_off_safe(status_led_mode_vent);
    led_guard::turn_off_level_leds();
    return;
  }

  // 2. Case: UI Active (normal operation; in "Aus" only the power LED)
  led_guard::turn_on_safe(status_led_power, max_b);

  // Mode LEDs
  led_guard::turn_off_safe(status_led_mode_wrg);
  led_guard::turn_off_safe(status_led_mode_vent);

  if (current_mode != esphome::MODE_OFF) {
    if (is_override) {
      led_guard::turn_on_effect_safe(status_led_mode_wrg, "Automatik Override");
    } else if (is_auto) {
      led_guard::turn_on_effect_safe(status_led_mode_wrg, "Automatik Pulse");
    } else if (current_mode == esphome::MODE_ECO_RECOVERY) {
      led_guard::turn_on_effect_safe(status_led_mode_wrg, "None", max_b);
    } else if (current_mode == esphome::MODE_STOSSLUEFTUNG) {
      led_guard::turn_on_safe(status_led_mode_vent, max_b);
    } else if (current_mode == esphome::MODE_VENTILATION) {
      led_guard::turn_on_effect_safe(status_led_mode_wrg, "None", max_b);
      led_guard::turn_on_safe(status_led_mode_vent, max_b);
    }
  }

  // 3. Level LEDs (1-10 mapped to 5 LEDs)
  if (current_mode != esphome::MODE_OFF) {
    // Input-Validation mit explizitem Log
    if (intensity < 1 || intensity > 10) {
        ESP_LOGW("led", "Invalid intensity %d — clamping to [1,10]", intensity);
    }
    int idx = std::clamp(intensity, 1, 10) - 1;

    struct LedLevelConfig { float l1, l2, l3, l4, l5; };
    static constexpr LedLevelConfig LEVEL_TABLE[10] = {
        {0.2f, 0.0f, 0.0f, 0.0f, 0.0f},  // 1  (LED 1 halb)
        {1.0f, 0.0f, 0.0f, 0.0f, 0.0f},  // 2  (LED 1 voll)
        {1.0f, 0.2f, 0.0f, 0.0f, 0.0f},  // 3  (LED 2 halb)
        {1.0f, 1.0f, 0.0f, 0.0f, 0.0f},  // 4  (LED 2 voll)
        {1.0f, 1.0f, 0.2f, 0.0f, 0.0f},  // 5  (LED 3 halb)
        {1.0f, 1.0f, 1.0f, 0.0f, 0.0f},  // 6  (LED 3 voll)
        {1.0f, 1.0f, 1.0f, 0.2f, 0.0f},  // 7  (LED 4 halb)
        {1.0f, 1.0f, 1.0f, 1.0f, 0.0f},  // 8  (LED 4 voll)
        {1.0f, 1.0f, 1.0f, 1.0f, 0.2f},  // 9  (LED 5 halb)
        {1.0f, 1.0f, 1.0f, 1.0f, 1.0f},  // 10 (LED 5 voll)
    };
    const auto &cfg = LEVEL_TABLE[idx];

    esphome::light::LightState *leds[5] = {
        status_led_l1, status_led_l2, status_led_l3, 
        status_led_l4, status_led_l5
    };
    float brightnesses[5] = {cfg.l1, cfg.l2, cfg.l3, cfg.l4, cfg.l5};

    for (int i = 0; i < 5; i++) {
        if (leds[i] == nullptr) continue;
        if (brightnesses[i] > 0.0f) {
            leds[i]->turn_on().set_brightness(brightnesses[i] * max_b).perform();
        } else {
            leds[i]->turn_off().perform();
        }
    }
  } else {
      led_guard::turn_off_level_leds();
  }
}
