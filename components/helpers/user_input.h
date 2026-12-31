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
// File:        user_input.h
// Description: Processing of physical button and slider interactions.
// Author:      Thomas Engeroff
// Created:     2026-03-29
// Modified:    2026-12-31
// ==========================================================================
#pragma once
#include "globals.h"
#include "esphome.h"

// =========================================================
// SECTION: UI Slider & Number Handlers
// =========================================================

/**
 * @brief   Updates the countdown timer for timed ventilation modes.
 *
 * @details Converts the input value from minutes to milliseconds and updates
 *          the state machine. To prevent system crashes, the value is clamped
 *          against UINT32 overflow.
 *
 * @param[in] value  Timer duration in decimal minutes (e.g., 30.0)
 *
 * @note    Triggers an immediate network sync to ensure all devices in the
 *          room group stop/start at the same time.
 */
inline void set_ventilation_timer(float value) {
  if (std::isnan(value) || ventilation_ctrl == nullptr) return;
  auto *v = ventilation_ctrl;

  // 0 (or less) = continuous operation (no timer). Otherwise the slider range in
  // slider steps: the room can only share these (vent_setting_flags()).
  constexpr float STEP = static_cast<float>(esphome::VENT_SETTING_STEP_MIN);
  constexpr float MAX = static_cast<float>(esphome::VENT_SETTING_MAX_MIN);
  const int minutes = value > 0.0f ? static_cast<int>(std::clamp(std::round(value / STEP) * STEP, STEP, MAX)) : 0;
  const uint32_t ms = static_cast<uint32_t>(minutes) * 60000u;
  // A running timer can differ from the setting: Durchlüften joined from a peer.
  const bool running = current_mode_index->value() == MODE_INDEX_VENT;
  if (vent_timer_val->value() == minutes && (!running || v->state_machine.ventilation_duration_ms == ms))
    return;

  // Stored before the packet is built. Only the manual Durchlüften runs on this
  // timer; the one-way phases of Smart-Automatik have none.
  vent_timer_val->value() = minutes;
  vent_timer->publish_state(static_cast<float>(minutes));
  if (running) v->state_machine.ventilation_duration_ms = ms;
  v->trigger_sync();
  sync_settings_to_peers(); // Emit MSG_STATE explicitly to force peers
}

/**
 * @brief   Sets the periodic state synchronization interval.
 *
 * @details Adjusts how often the device broadcasts its status (heartbeat).
 *          Increasing this value reduces RF traffic but may lead to
 *          longer latencies in the WRG dashboard status updates. Limited to
 *          1–5 min (`ventosync::room::clamp_sync_interval_min()`).
 *
 * @param[in] value  Interval duration in minutes.
 *
 * @see     sync_settings_to_peers()
 */
inline void set_sync_interval_handler(float value) {
  if (std::isnan(value) || ventilation_ctrl == nullptr) return;
  auto *v = ventilation_ctrl;

  // FIXED K-1: Clamp float to safe domain boundaries before cast
  const int minutes = ventosync::room::clamp_sync_interval_min(value);
  if (static_cast<float>(minutes) != value) {
      ESP_LOGW("input", "Sync interval out of range: %.1f min (valid: %d-%d)",
               value, ventosync::room::SYNC_INTERVAL_MIN_MIN, ventosync::room::SYNC_INTERVAL_MAX_MIN);
  }

  sync_interval_val->value() = minutes;
  sync_interval_config->publish_state(static_cast<float>(minutes));
  v->set_sync_interval(static_cast<uint32_t>(minutes) * 60u * 1000u);
  sync_settings_to_peers(); // Emit MSG_STATE explicitly to force peers
}

/**
 * @brief   Handles manual fan intensity adjustments from the Home Assistant slider.
 *
 * @details Processes input from 1 to 10. This handler is the bridge between
 *          the virtual UI sensor and the physical PWM control. It triggers
 *          LED updates and resets the UI timeout timer to keep the display bright.
 *
 * @param[in] value  Target intensity level (1.0 to 10.0)
 */
inline void set_fan_intensity_slider(float value) {
  if (std::isnan(value) || fan_intensity_level == nullptr || ventilation_ctrl == nullptr ||
      fan_speed_update == nullptr || ui_active == nullptr || 
      update_leds == nullptr || ui_timeout_script == nullptr) return;

  // FIXED H-1: Use std::round before cast to prevent integer truncation off-by-one errors
  int val = static_cast<int>(std::round(value));
  if (val < 1 || val > 10) {
    ESP_LOGW("input", "Invalid fan intensity after rounding: %d (raw: %.2f)", val, value);
    return;
  }

  fan_intensity_level->value() = val;
  // Internal callers (vacation mode) do not go through the HA number's
  // set_action — without this HA shows the old level until the next poll.
  if (fan_intensity_display != nullptr) fan_intensity_display->publish_state(val);
  ventilation_ctrl->set_fan_intensity(val);
  sync_settings_to_peers(); // Emit MSG_STATE explicitly to force peers
  fan_speed_update->execute();
  ui_active->value() = true;
  update_leds->execute();
  ui_timeout_script->execute();
}

/**
 * @brief   Level chosen by a user in Home Assistant or the web dashboard.
 *
 * @details Entry point for the HA number "Lüfter Intensität" (also used by the
 *          web dashboard via make_call()) and the HA fan entity speed.
 *          Manual modes: same as set_fan_intensity_slider(). Smart-Automatik:
 *          starts the room-wide level override like the Level button, so the
 *          automatic does not pull the level back.
 *
 * @note    Internal callers (vacation restore) use set_fan_intensity_slider()
 *          directly — they must never start an override.
 *
 * @param[in] value  Requested level (1.0 to 10.0)
 */
inline void set_fan_intensity_user(float value) {
  if (std::isnan(value)) return;
  const int val = static_cast<int>(std::round(value));
  if (val < 1 || val > 10) {
    ESP_LOGW("input", "Invalid fan intensity from UI: %d (raw: %.2f)", val, value);
    return;
  }
  if (auto_mode_active == nullptr || !auto_mode_active->value()) {
    set_fan_intensity_slider(value);
    return;
  }
  if (ui_active == nullptr || update_leds == nullptr || ui_timeout_script == nullptr) return;
  auto_override_start(val);
  sync_settings_to_peers(); // MSG_STATE carries the override to the room
  ui_active->value() = true;
  update_leds->execute();
  ui_timeout_script->execute();
}

/**
 * @brief   Maps Home Assistant mode selection strings to internal enum indices.
 *
 * @details This unified entry point ensures that mode changes from the cloud/app
 *          are treated identical to physical button presses, maintaining
 *          synchronicity across the room group.
 *
 * @param[in] x  Selected mode string (e.g., "Wärmerückgewinnung")
 *
 * @note    Unknown strings are logged as warnings and ignored to prevent
 *          invalid state machine transitions.
 */
inline void set_operating_mode_select(const std::string &x) {
  if (ventilation_ctrl == nullptr || current_mode_index == nullptr || ui_active == nullptr || 
      update_leds == nullptr || ui_timeout_script == nullptr) return;

  // FIXED M-1: Normalize HA strings to strip accidental whitespace
  auto trim = [](const std::string &s) -> std::string {
      size_t start = s.find_first_not_of(" \t\r\n");
      size_t end = s.find_last_not_of(" \t\r\n");
      return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
  };
  const std::string x_norm = trim(x);

  int mode_index = -1;
  if (x_norm == "Smart-Automatik") // FIXED: Must match YAML exactly
    mode_index = 0;
  else if (x_norm == "Wärmerückgewinnung")
    mode_index = 1;
  else if (x_norm == "Durchlüften")
    mode_index = 2;
  else if (x_norm == "Stoßlüftung")
    mode_index = 3;
  else if (x_norm == "Aus")
    mode_index = 4;
  else {
    ESP_LOGW("input", "Unknown operating mode string: '%s' — ignoring", x_norm.c_str());
    return; // Do NOT apply unknown mode
  }

  current_mode_index->value() = mode_index;
  cycle_operating_mode(mode_index);
  sync_settings_to_peers(); // Emit MSG_STATE explicitly to force peers
  ui_active->value() = true;
  update_leds->execute();
  ui_timeout_script->execute();
}

// =========================================================
// SECTION: Physical Button Callbacks
// =========================================================

/**
 * @brief   Cycles through operating modes on a physical button click.
 *
 * @details Increments the mode index (0->1->2->3->4->0).
 *          0: Auto, 1: WRG, 2: Vent, 3: Boost, 4: Off.
 *          The UI is activated immediately to provide visual feedback via LEDs.
 */
inline void handle_button_mode_click() {
  if (ventilation_ctrl == nullptr || current_mode_index == nullptr || ui_active == nullptr || 
      update_leds == nullptr || ui_timeout_script == nullptr) return;

  // Child Protection Mode: Block physical button input when locked.
  // Suppress stale on_click events that fire after a combo toggle (500ms cooldown).
  if (child_lock_active != nullptr && child_lock_active->value()) {
    if (millis() - child_lock_combo_triggered_ms > 500) {
      if (flash_leds_child_lock_3x != nullptr) flash_leds_child_lock_3x->execute();
      ESP_LOGI("button", "Mode button BLOCKED by child lock");
    }
    return;
  }
  if (millis() - child_lock_combo_triggered_ms < 500) return; // Combo cooldown

  // FIXED H-2: Clamp modulo operand to guard against NVS value corruption
  int current = static_cast<int>(current_mode_index->value());
  current = std::clamp(current, 0, 4);
  current_mode_index->value() = (current + 1) % 5;
  cycle_operating_mode(current_mode_index->value());
  sync_settings_to_peers(); // Emit MSG_STATE explicitly to force peers
  ui_active->value() = true;    // Activate UI immediately so LEDs render
  update_leds->execute();       // Show new mode LEDs now
  ui_timeout_script->execute(); // Start 30s auto-dim timer
  ESP_LOGI("button", "Mode button pressed, new index: %d",
           current_mode_index->value());
}

/**
 * @brief   Handles short-press logic for the power button.
 *
 * @details Toggles between "Aus" and the last active mode (last_active_mode_index,
 *          default Smart-Automatik). Goes through set_operating_mode_select(), so
 *          the change is room-wide exactly like a mode selected in HA or with
 *          the Mode button (MSG_STATE to all peers).
 *
 * @see     set_operating_mode_select()
 */
inline void handle_button_power_short_click() {
  if (current_mode_index == nullptr) return;

  // Child Protection Mode: Block physical button input when locked.
  if (child_lock_active != nullptr && child_lock_active->value()) {
    if (flash_leds_child_lock_3x != nullptr) flash_leds_child_lock_3x->execute();
    ESP_LOGI("button", "Power button BLOCKED by child lock");
    return;
  }

  if (current_mode_index->value() == MODE_INDEX_AUS) {
    int target = (last_active_mode_index != nullptr) ? last_active_mode_index->value() : 0;
    if (target < 0 || target >= MODE_INDEX_AUS) target = 0; // Smart-Automatik
    ESP_LOGI("power", "Power button: ON -> %s (room-wide)", MODE_NAMES[target]);
    set_operating_mode_select(MODE_NAMES[target]);
  } else {
    ESP_LOGI("power", "Power button: OFF (room-wide)");
    set_operating_mode_select(MODE_NAME_OFF);
  }
}

/**
 * @brief   Base level for the Level button cycle.
 *
 * @details In Smart-Automatik with an active level override the cycle
 *          continues from the override level: the applied level can be lower
 *          (Smart Climate Control cap), and cycling from it would get stuck.
 */
inline int level_button_base() {
  int level = static_cast<int>(fan_intensity_level->value());
  if (auto_mode_active != nullptr && auto_mode_active->value() &&
      ventilation_ctrl->level_override.active(millis())) {
    level = ventilation_ctrl->level_override.level;
  }
  return std::clamp(level, 1, 10);
}

/**
 * @brief   Applies a level chosen with the Level button (click or hold).
 *
 * @details Manual modes: sets the level directly. Smart-Automatik: starts the
 *          room-wide level override (30–300 min) instead, so the automatic does not
 *          pull the fan back (see ventosync::auto_override).
 */
inline void apply_level_button(int level) {
  if (auto_mode_active != nullptr && auto_mode_active->value()) {
    auto_override_start(level);
    return;
  }
  fan_intensity_level->value() = level;
  fan_intensity_display->publish_state(level);
  ventilation_ctrl->set_fan_intensity(level);
  fan_speed_update->execute();
}

/**
 * @brief   Increments fan intensity via the physical "Level" button.
 *
 * @details Implements a 10s boot-guard to prevent spurious triggers while
 *          MCP23017 GPIOs are stabilizing. In Smart-Automatik the chosen level
 *          becomes a room-wide level override (30–300 min) (apply_level_button()).
 *
 * @code
 *   // Example: Level 3 -> click -> Level 4
 *   handle_button_level_click();
 * @endcode
 */
inline void handle_button_level_click() {
  if (ventilation_enabled == nullptr || fan_intensity_level == nullptr || 
      fan_intensity_display == nullptr || ventilation_ctrl == nullptr || 
      fan_speed_update == nullptr || ui_active == nullptr || 
      update_leds == nullptr || ui_timeout_script == nullptr) return;

  // MCP23017 GPIOs may float LOW during boot → inverted: true reads as pressed
  if (millis() < 10000) return;

  // Child Protection Mode: Block physical button input when locked.
  if (child_lock_active != nullptr && child_lock_active->value()) {
    if (millis() - child_lock_combo_triggered_ms > 500) {
      if (flash_leds_child_lock_3x != nullptr) flash_leds_child_lock_3x->execute();
      ESP_LOGI("button", "Level button BLOCKED by child lock");
    }
    return;
  }
  if (millis() - child_lock_combo_triggered_ms < 500) return; // Combo cooldown

  if (!ventilation_enabled->value())
    return; // Ignore if system is off
  // Delegate logic to Pure Class
  const int level = VentilationLogic::get_next_fan_level(level_button_base());

  apply_level_button(level);
  sync_settings_to_peers(); // Emit MSG_STATE explicitly to force peers
  ui_active->value() = true;    // Activate UI immediately so LEDs render
  update_leds->execute();       // Show new intensity level LEDs now
  ui_timeout_script->execute(); // Start 30s auto-dim timer
  ESP_LOGI("button", "Intensity level: %d", level);
}

/**
 * @brief   Logic for the "Hold-to-Cycle" fan intensity feature.
 *
 * @details When the level button is held, this function is called repeatedly.
 *          It "bounces" the intensity between 1 and 10 (1->10->1) to allow
 *          fast adjustment without multiple clicks.
 *
 * @note    Includes a 10s boot-guard for GPIO stability.
 */
inline void handle_intensity_bounce() {
  if (ventilation_enabled == nullptr || fan_intensity_level == nullptr || 
      intensity_bounce_up == nullptr || fan_intensity_display == nullptr || 
      ventilation_ctrl == nullptr || fan_speed_update == nullptr || 
      ui_active == nullptr || update_leds == nullptr || 
      ui_timeout_script == nullptr) return;

  // MCP23017 GPIOs may float LOW during boot → inverted: true reads as pressed
  if (millis() < 10000) return;

  // Child Protection Mode: Block hold-to-cycle when locked (no flash — click handler flashes).
  if (child_lock_active != nullptr && child_lock_active->value()) return;

  if (!ventilation_enabled->value())
    return;
  int current_level = level_button_base();
  bool up = intensity_bounce_up->value();

  if (up) {
    if (current_level < 10) {
      current_level++;
    } else {
      // Reached top, switch to down
      current_level = 9;
      intensity_bounce_up->value() = false;
    }
  } else {
    if (current_level > 1) {
      current_level--;
    } else {
      // Reached bottom, switch to up
      current_level = 2;
      intensity_bounce_up->value() = true;
    }
  }

  // Apply the new level (sync with UI, hardware, and LEDs); peers get it on
  // release (sync_settings_to_peers() in logic_buttons.yaml)
  apply_level_button(current_level);
  ui_active->value() = true;
  update_leds->execute();
  ui_timeout_script->execute();

  ESP_LOGI("button", "Intensity bounce: %d (Direction: %s)", current_level,
           up ? "UP" : "DOWN");
}

// =========================================================
// SECTION: Protocol & Data Helpers
// =========================================================

/**
 * @brief   Constructs and serializes a state packet for ESP-NOW.
 *
 * @details Fetches current runtime data, stamps it with the device ID,
 *          and prepares the binary payload.
 *
 * @param[in] type  The MessageType intent (STATE, SYNC, etc.)
 *
 * @return  std::vector<uint8_t>  Packed binary data ready for transmission.
 */
inline std::vector<uint8_t>
build_and_populate_packet(esphome::MessageType type) {
  if (ventilation_ctrl == nullptr) return std::vector<uint8_t>();
  
  // Now simply call the base method, as it handles all population autonomously
  return ventilation_ctrl->build_packet(type);
}



// ---------------------------------------------------------
// CHILD LOCK TOGGLE
// ---------------------------------------------------------

/**
 * @brief Toggles the child lock state and publishes to HA.
 *
 * Called when the 5s Mode-button hold combo is confirmed.
 * Updates the RestoringGlobalsComponent, publishes to the HA
 * TemplateSwitch entity, and sets the combo timestamp to suppress
 * the stale mode-change event that fires on button release.
 *
 * @note Uses extern pointer access (globals.h):
 *       - child_lock_active: RestoringGlobalsComponent<bool>* const
 *       - child_lock_switch:  TemplateSwitch* const
 */
inline void toggle_child_lock() {
    // Set timestamp to suppress stale mode-click on release
    child_lock_combo_triggered_ms = millis();

    const bool new_state = !child_lock_active->value();
    child_lock_active->value() = new_state;
    child_lock_switch->publish_state(new_state);

    ESP_LOGI("child_lock", "Child lock %s via Mode-hold (5s)",
             new_state ? "ENABLED" : "DISABLED");
}

// ---------------------------------------------------------
// LED FLASH FEEDBACK
// ---------------------------------------------------------

/**
 * @brief Turns all status LEDs on at the configured max brightness.
 *
 * Used for visual feedback patterns (child lock reject/acknowledge).
 * Reads max_led_brightness from the GlobalsComponent<float>* pointer;
 * falls back to 1.0f if the pointer is not yet initialized.
 *
 * @note max_led_brightness is declared as:
 *       extern GlobalsComponent<float>* const max_led_brightness;
 */
inline void flash_all_leds_on() {
    const float max_b = (max_led_brightness != nullptr)
                            ? max_led_brightness->value()
                            : 1.0f;

    led_guard::turn_on_safe(status_led_power, max_b);
    led_guard::turn_on_safe(status_led_mode_wrg, max_b);
    led_guard::turn_on_safe(status_led_mode_vent, max_b);
    led_guard::turn_on_safe(status_led_l1, max_b);
    led_guard::turn_on_safe(status_led_l2, max_b);
    led_guard::turn_on_safe(status_led_l3, max_b);
    led_guard::turn_on_safe(status_led_l4, max_b);
    led_guard::turn_on_safe(status_led_l5, max_b);
}

/**
 * @brief Restores the normal LED display state after a flash sequence.
 *
 * Activates the UI (so mode/level LEDs show the current state), redraws
 * all LEDs and starts the UI timeout timer to auto-dim after 30s.
 *
 * The redraw must be forced: the flash switched the LEDs directly, past
 * the state cache of update_leds_logic(). If the UI was already active
 * and mode/level are unchanged, a normal update_leds run sees "nothing
 * changed" and leaves every LED off — including the power LED.
 *
 * @note Uses extern pointer access with null-checks because these
 *       are declared as:
 *       - ui_active:          GlobalsComponent<bool>* const
 *       - ui_timeout_script:  RestartScript<>* const
 *       Null-checks guard against boot-time race conditions where
 *       the component may not yet be initialized.
 */
inline void restore_leds_after_flash() {
    if (ui_active != nullptr) {
        ui_active->value() = true;
    }
    update_leds_logic(true);
    if (ui_timeout_script != nullptr) {
        ui_timeout_script->execute();
    }
}