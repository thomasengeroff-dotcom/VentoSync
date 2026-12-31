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
// File:        automation_helpers.h
// Description: Hardware fan speed and direction management.
// Author:      Thomas Engeroff
// Created:     2026-03-29
// Modified:    2026-12-31
// ==========================================================================
#pragma once
#include "globals.h"

// --- Constants ---
constexpr float RAMPING_UPPER_BOUND = 0.99f; // Upper bound for active ramping phase
constexpr float RAMPING_LOWER_BOUND = 0.01f; // Lower bound for active ramping phase

// --- Fan type (HA select "Lüftertyp", per device, NVS: fan_type_val) ---

/**
 * @brief   Fan installed in this device (profile for PWM, levels, volume flow).
 * @see     ventosync::fan (fan_profile.h)
 */
inline ventosync::fan::FanType current_fan_type() {
  return ventosync::fan::from_index(id(fan_type_val));
}

/** @brief Option of the `config_fan_type` select (lambda of the template select). */
inline std::string fan_type_name() {
  return ventosync::fan::name_of(current_fan_type());
}

/**
 * @brief   Sets the PWM frequency of the installed fan type
 *          (ventosync::fan::pwm_frequency_hz(), both 2 kHz) on the LEDC output.
 * @details Called at boot and when the fan type changes. Before the LEDC
 *          output is set up, update_frequency() only stores the value, which
 *          setup() then uses.
 */
inline void apply_fan_pwm_frequency() {
  if (fan_pwm_primary == nullptr) return;
  const float hz = ventosync::fan::pwm_frequency_hz(current_fan_type());
  fan_pwm_primary->update_frequency(hz);
  ESP_LOGI("fan", "PWM frequency: %.0f Hz", hz);
}

/**
 * @brief   Sets the fan type from Home Assistant or the web dashboard.
 *
 * @details Per device (every unit has its own fan), stored in NVS, not sent
 *          to the room. Takes effect at once: the next update_fan_logic()
 *          tick uses the new profile; the slew limiter smooths the change.
 *
 * @param[in] option  One of ventosync::fan::FAN_TYPE_NAMES (select option).
 */
inline void set_fan_type(const std::string &option) {
  const int idx = ventosync::fan::index_from_name(option.c_str());
  if (idx < 0) {
    ESP_LOGW("fan", "Unknown fan type '%s' — ignored", option.c_str());
    return;
  }
  const bool changed = id(fan_type_val) != idx;
  id(fan_type_val) = idx;
  id(config_fan_type).publish_state(option);
  ESP_LOGI("fan", "Lüftertyp set to: %s", option.c_str());
  if (changed) apply_fan_pwm_frequency();
}

/// Board temperature that stops the fan, and the one below which it may run again.
constexpr float THERMAL_SHUTDOWN_C = 60.0f;
constexpr float THERMAL_RELEASE_C = 48.0f;
/// Minimum duration of the emergency stop.
constexpr uint32_t THERMAL_SHUTDOWN_MIN_MS = 60u * 60u * 1000u;

/**
 * @brief   Emergency stop on overheating: starts it, ends it after 60 min once cooled down.
 *
 * @details The fan is held at exactly 50 % PWM (motor stop), whatever mode or
 *          level is set. The ESP32 stays awake on purpose: in deep sleep the PWM
 *          output is dead and its idle level means full speed for the motor.
 *          Without a temperature the stop stays active.
 *
 * @param[in] board_temp  BMP390 temperature (°C, NaN = unknown).
 */
inline void update_thermal_shutdown(float board_temp) {
  const uint32_t now = millis();
  auto &active = thermal_shutdown::active;
  if (!active && board_temp >= THERMAL_SHUTDOWN_C) {
    active = true;
    thermal_shutdown::since_ms = now;
    ESP_LOGE("safety", "Board temperature %.1f °C: fan stopped for at least 60 min", board_temp);
  } else if (active && board_temp < THERMAL_RELEASE_C && now - thermal_shutdown::since_ms >= THERMAL_SHUTDOWN_MIN_MS) {
    active = false;
    ESP_LOGI("safety", "Board temperature %.1f °C: fan released", board_temp);
  } else {
    return;
  }
  if (fan_speed_update != nullptr) fan_speed_update->execute();
  if (update_leds != nullptr) update_leds->execute();
}

/**
 * @brief   Sets the physical fan motor PWM level and direction.
 *
 * @details Translates the target speed and direction into a hardware-specific
 *          PWM duty cycle. Uses VentilationLogic to handle the complexities
 *          of bidirectional motor drivers.
 *
 * @param[in] speed      Speed fraction of the fan profile (0.0 to 1.0)
 * @param[in] direction  0 = Exhaust (Raus), 1 = Intake (Rein)
 *
 * @see     VentilationLogic::calculate_fan_pwm()
 */
inline void set_fan_logic(float speed, int direction) {
  // Calculation is always safe (pure function, no pointers)
  const float pwm = thermal_shutdown::active
      ? 0.5f : VentilationLogic::calculate_fan_pwm(speed, direction, current_fan_type());

  // Hardware output only if component exists
  if (fan_pwm_primary != nullptr) {
    fan_pwm_primary->set_level(pwm);
  } else {
    ESP_LOGW("fan", "fan_pwm_primary is null — PWM output suppressed");
  }

  // Always update state (even in simulation/test mode without hardware)
  // so that calculate_virtual_fan_rpm() returns correct values.
  last_fan_pwm_level = pwm;
}

/**
 * @brief Converts a user-facing intensity level (1-10) to a hardware speed fraction.
 * @details Profile of the installed fan (current_fan_type()).
 * @param level User-facing fan level (1.0 to 10.0)
 * @return Target speed fraction (0.1 to 1.0)
 */
inline float level_to_speed(float level) {
  int clamped = std::clamp(static_cast<int>(std::round(level)), 1, 10);
  return VentilationLogic::calculate_fan_speed_from_intensity(clamped, current_fan_type());
}

/**
 * @brief   True if radar presence is detected anywhere in the room.
 *
 * @details Own radar (held 30 s, `presence_local`, refreshed by
 *          refresh_local_room_flags()) OR any fresh peer reporting its own
 *          presence (ROOM_FLAG_PRESENCE). Room-wide so every device of a
 *          push-pull pair applies the same offset — a per-device offset
 *          would unbalance supply vs. exhaust airflow.
 */
inline bool room_presence_detected(uint32_t now) {
  auto *v = ventilation_ctrl;
  if (v == nullptr) {
    return radar_presence != nullptr && radar_presence->has_state() && radar_presence->state;
  }
  return v->presence_local ||
         ventosync::room::any_fresh_peer_presence(
             v->peers, now, ventosync::room::fusion_max_age_ms(v->sync_interval_ms, PEER_TIMEOUT_MS));
}

/**
 * @brief   Applies the presence offset (manual modes only).
 *
 * @details While presence is detected anywhere in the room, the room-wide
 *          slider `auto_presence_val` (-5…+5, 0 = off) is added to the base
 *          level. Nothing is applied without presence. The base level shown
 *          on the panel LEDs / HA stays unchanged; only the fan speed changes.
 *
 * @param base_intensity Current base level (1-10)
 */
inline float calculate_manual_demand(float base_intensity) {
  float intensity = base_intensity;
  float comp = 0.0f;
  
  if (room_presence_detected(millis())) {
    if (auto_presence_val != nullptr) {
      comp = static_cast<float>(auto_presence_val->value());
      if (comp != 0.0f) {
        intensity += comp;
      }
    }
  }
  
  float clamped = std::clamp(intensity, 1.0f, 10.0f);
  if (comp != 0.0f) {
    if (clamped != intensity) {
        ESP_LOGD("fan", "Presence compensation clamped: %.1f -> %.1f (Base: %.1f, Comp: %.1f)",
                 intensity, clamped, base_intensity, comp);
    } else {
        ESP_LOGD("fan", "Presence compensation applied: %.1f -> %.1f (Comp: %.1f)",
                 base_intensity, clamped, comp);
    }
  }
  return clamped;
}

/**
 * @brief   Calculates the exact target speed based on active mode logic.
 *
 * @details This is the central decision point for speed. In manual modes,
 *          it applies presence compensation; in Smart-Automatik, it
 *          delegates to the PID results.
 *
 * @return  float  Target hardware speed fraction (0.0 to 1.0).
 */
inline float get_current_target_speed() {
  if (thermal_shutdown::active) return 0.0f;
  // If the fan component is logically OFF (e.g. Window Guard active or manual OFF),
  // we must return 0.0 to allow the slew-rate limiter to ramp it down.
  if (lueftung_fan != nullptr && !lueftung_fan->state) {
    return 0.0f;
  }
  if (fan_intensity_level == nullptr) return 0.0f;

  float intensity = static_cast<float>(fan_intensity_level->value());

  // Only apply presence compensation in manual modes.
  // In Automatic mode, evaluate_auto_mode() already handles all factors.
  if (auto_mode_active == nullptr || !auto_mode_active->value()) {
    intensity = calculate_manual_demand(intensity);
  }

  // Final safety clamp to valid 1.0-10.0 level domain
  intensity = std::clamp(intensity, 1.00f, 10.00f);
  return level_to_speed(intensity);
}

/**
 * @brief   Calculates the virtual fan RPM.
 *
 * @details Prioritizes physical tacho signals (4-pin fans) if available.
 *          If no physical signal is present, it uses a software model
 *          based on current PWM and ramping state to simulate the RPM
 *          for the WRG dashboard.
 *
 * @param[in] raw_rpm  The physical RPM reading from the tacho pulse counter.
 *
 * @return  float  Signed virtual RPM (negative for exhaust/raus).
 */
inline float calculate_virtual_fan_rpm(float raw_rpm) {
  const auto target_direction_in = []() {
    if (ventilation_ctrl != nullptr) {
      return ventilation_ctrl->state_machine.get_target_state(millis()).direction_in;
    }
    return fan_direction == nullptr || fan_direction->state;
  };

  // 0. Fan type with a tacho (AxiRev): always the measured speed — also 0
  //    while the rotor stands still, never the model (it would hide a fan
  //    that does not start). Readings above TACHO_MAX_RPM are noise → NaN.
  if (ventosync::fan::has_tacho(current_fan_type())) {
    if (!(raw_rpm >= 0.0f) || raw_rpm > VentilationLogic::TACHO_MAX_RPM) return NAN;
    const float rpm = raw_rpm > VentilationLogic::TACHO_MIN_RPM ? raw_rpm : 0.0f;
    return target_direction_in() ? rpm : -rpm;
  }

  // 1. If physical tacho signal is valid (4-pin fan), use it immediately.
  //    Readings above TACHO_MAX_RPM are noise on an open tacho input.
  if (VentilationLogic::is_plausible_tacho_rpm(raw_rpm)) {
    return target_direction_in() ? raw_rpm : -raw_rpm;
  }

  // 2. Fallback for 3-pin fans (virtual RPM calculation)
  const uint32_t now = millis();
  float ramp_factor = 1.0f;
  bool direction_in = true;

  if (ventilation_ctrl != nullptr) {
    const esphome::HardwareState state =
        ventilation_ctrl->state_machine.get_target_state(now);
    ramp_factor = state.ramp_factor;
    direction_in = state.direction_in;
  } else if (fan_direction != nullptr) {
    direction_in = fan_direction->state;
  }

  const float speed = get_current_target_speed();
  return VentilationLogic::calculate_virtual_fan_rpm(speed, direction_in,
                                                     ramp_factor);
}

/**
 * @brief   Speed monitoring of a fan with tacho ("Lüfter Störung"), once per second.
 * @details Compares the tacho with the speed at the motor output. A fan without a
 *          tacho (VentoMaxx original) is never judged; changing the fan type starts over.
 * @param[in] raw_rpm  RPM reading of the pulse counter.
 * @return  true while the fan stands still or runs far too slowly.
 */
inline bool update_fan_monitor(float raw_rpm) {
  using namespace ventosync::fan_monitor;
  if (!ventosync::fan::has_tacho(current_fan_type())) {
    fan_monitor_detector = {};
    return false;
  }
  const float target = std::copysign(ventosync::fan::axirev_target_rpm(std::abs(fan_output_speed)), fan_output_speed);
  const bool usable = raw_rpm >= 0.0f && raw_rpm <= VentilationLogic::TACHO_MAX_RPM;
  const Fault before = fan_monitor_detector.fault();
  const Fault fault = fan_monitor_detector.update(target, usable ? raw_rpm : NAN, millis());
  if (fault != before) {
    if (fault == Fault::NONE) {
      ESP_LOGI("fan", "Fan runs at the commanded speed again");
    } else {
      ESP_LOGW("fan", "Fan fault: %.0f rpm instead of %.0f rpm", fan_monitor_detector.fault_rpm(),
               fan_monitor_detector.fault_target_rpm());
    }
  }
  return fault != Fault::NONE;
}

/// Text of the HA sensor "Lüfter Status" and of the push message.
inline std::string fan_status_text() {
  if (thermal_shutdown::active) return "Not-Abschaltung (Überhitzung)";
  return ventosync::fan_monitor::status_text(fan_monitor_detector, ventosync::fan::has_tacho(current_fan_type()));
}

/**
 * @brief   Main periodic tick for physical fan management.
 *
 * @details Dispatches calculated cycle timings and ramping speeds to hardware.
 *          Implements "Soft-start" (Sanftanlauf) via a slew-rate limiter
 *          (~10% per second) to reduce mechanical stress on the motor and
 *          minimize audible noise transitions. The signed output never turns
 *          the direction at speed (see step 4).
 */
inline void update_fan_logic() {
  if (fan_intensity_level == nullptr) return;
  
  const uint32_t now = millis();
  if (thermal_shutdown::active) {  // starts from standstill again afterwards
    current_smoothed_speed = 0.0f;
    fan_output_speed = 0.0f;
    fan_output_ramping = false;
    last_slew_update_ms = now;
    set_fan_logic(0.0f, 0);
    return;
  }
  const int intensity = static_cast<int>(fan_intensity_level->value());

  // 1. Handle Dynamic Cycle duration scaling
  if (ventilation_ctrl != nullptr) {
    const uint32_t dynamic_cycle_ms = VentilationLogic::calculate_dynamic_cycle_duration(intensity);
    if (ventilation_ctrl->state_machine.cycle_duration_ms != dynamic_cycle_ms) {
      // W7: Pass false to skip redundant update_hardware() call since we are already in one.
      ventilation_ctrl->set_cycle_duration(dynamic_cycle_ms, false);
    }
  }

  // 2. Base Speed Calculation with Smooth Slew-Rate (Soft-start)
  const float base_speed = get_current_target_speed();
  
  // Start from 0.0f instead of jumping to base_speed
  if (last_slew_update_ms == 0) {
    current_smoothed_speed = 0.0f;
    last_slew_update_ms = now;
  }
  
  uint32_t dt = now - last_slew_update_ms;
  last_slew_update_ms = now;
  
  // Recovery after long pauses (e.g. OTA update)
  if (dt > 5000) {
      ESP_LOGW("fan", "Long pause detected (%lums) — resetting slew state", static_cast<unsigned long>(dt));
      current_smoothed_speed = (current_smoothed_speed + base_speed) * 0.5f;
      dt = 100;
  }
  if (dt > 1000) dt = 1000;
  
  // Slew rate: ~10% (0.10) per second
  const float slew_rate = 0.10f * static_cast<float>(dt) / 1000.0f;
  
  if (std::abs(base_speed - current_smoothed_speed) <= slew_rate) {
    current_smoothed_speed = base_speed;
  } else if (base_speed > current_smoothed_speed) {
    current_smoothed_speed += slew_rate;
  } else {
    current_smoothed_speed -= slew_rate;
  }

  float speed = current_smoothed_speed;
  int direction = (fan_direction != nullptr && fan_direction->state) ? 1 : 0;
  bool stopped = false;

  // 3. Hardware Ramping Application
  if (ventilation_ctrl != nullptr) {
    const esphome::HardwareState state = ventilation_ctrl->state_machine.get_target_state(now);
    speed *= state.ramp_factor;
    // Read direction consistently from calculated state, not just stale pseudo-state
    direction = state.direction_in ? 1 : 0;
    stopped = !state.fan_enabled;

    // Simplification of ramping logs
    const bool is_actively_ramping = state.ramp_factor > RAMPING_LOWER_BOUND && state.ramp_factor < RAMPING_UPPER_BOUND;
    
    // Rate-limited log during transition phases
    if (is_actively_ramping && (now - ventilation_ctrl->last_ramp_log_ms > 1000)) {
      ESP_LOGD("fan_ramp", "Ramping speed: %.2f (Base: %.2f, Factor: %.2f)",
               speed, base_speed, state.ramp_factor);
      ventilation_ctrl->last_ramp_log_ms = now;
      ventilation_ctrl->was_ramping = true;
    } else if (ventilation_ctrl->was_ramping && !is_actively_ramping) {
      ESP_LOGD("fan_ramp", "Ramping complete. Target speed reached: %.2f (Factor: %.2f)",
               speed, state.ramp_factor);
      ventilation_ctrl->was_ramping = false;
    }
  }

  // 4. Signed output limiter: a mode change (or phase correction) in the middle
  //    of a phase can turn the wanted direction or ramp factor at once. The motor
  //    then ramps through standstill, at the rate of the normal direction change
  //    (full speed in RAMP_DURATION_MS), which therefore passes unchanged.
  //    A stop by the state machine (Aus, Stoßlüftung pause) acts at once.
  const float wanted = direction == 1 ? speed : -speed;
  // Without a ramp this function runs only now and then: the first step of a
  // ramp must not make up for the time since the last call.
  if (!fan_output_ramping) dt = std::min<uint32_t>(dt, 100);
  if (stopped) {
    fan_output_speed = 0.0f;
  } else {
    fan_output_speed = VentilationLogic::approach(
        fan_output_speed, wanted,
        static_cast<float>(dt) / static_cast<float>(esphome::VentilationStateMachine::RAMP_DURATION_MS));
  }
  fan_output_ramping = !stopped && fan_output_speed != wanted;
  if (fan_output_speed != 0.0f) direction = fan_output_speed > 0.0f ? 1 : 0;

  // 5. Dispatch Physical Update
  set_fan_logic(std::abs(fan_output_speed), direction);
}

/**
 * @brief Call this when fan direction (switch) changes to reset thermal stabilization.
 */
inline void notify_fan_direction_changed() {
  last_direction_change_time = millis();
  // NOTE: NTC history invalidation is handled automatically by
  // filter_ntc_stable() via last_direction_change_time comparison.
  // Do NOT clear ntc_history here to avoid dual-invalidation logic paths.
  ESP_LOGD("ntc_filter", "Fan direction changed at t=%lu", static_cast<unsigned long>(last_direction_change_time));
}

/**
 * @brief Checks if the given manual slider intensity falls below the active threshold.
 * @param value Slider intensity position.
 */
inline bool is_fan_slider_off(float value) {
  return VentilationLogic::is_fan_slider_off(value);
}

/**
 * @brief Supplies a linear ramp-up curve for soft motor starts.
 * @param iteration Cycle step (0-99).
 */
inline float calculate_ramp_up(int iteration) {
  if (iteration < 0 || iteration > 99) {
      ESP_LOGW("fan", "calculate_ramp_up: iteration %d out of [0,99]", iteration);
      iteration = std::clamp(iteration, 0, 99);
  }
  return VentilationLogic::calculate_ramp_up(iteration);
}

/**
 * @brief Supplies a linear ramp-down curve for soft motor stops.
 * @param iteration Cycle step (0-99).
 */
inline float calculate_ramp_down(int iteration) {
  if (iteration < 0 || iteration > 99) {
      ESP_LOGW("fan", "calculate_ramp_down: iteration %d out of [0,99]", iteration);
      iteration = std::clamp(iteration, 0, 99);
  }
  return VentilationLogic::calculate_ramp_down(iteration);
}
