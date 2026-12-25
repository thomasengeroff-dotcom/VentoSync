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
// File:        ventilation_logic.cpp
// Description: Core ventilation math and logic implementation.
// Author:      Thomas Engeroff
// Created:     2026-02-15
// Modified:    2026-12-26
// ==========================================================================
#include "ventilation_logic.h"

#ifdef ESPHOME
#include "esphome/core/log.h"
#endif

/**
 * @brief   Calculates Wärmerückgewinnung (heat recovery) efficiency.
 * @details η = (T_supply − T_outside) / (T_indoor − T_outside) × 100.
 * @return  Efficiency in [0, 100] %, or 0 if inputs are invalid.
 */
float VentilationLogic::calculate_heat_recovery_efficiency(float t_raum, float t_zuluft, float t_aussen) {
  // Guard against NaN from sensor read failures
  if (std::isnan(t_raum) || std::isnan(t_zuluft) || std::isnan(t_aussen)) {
#ifdef ESPHOME
    ESP_LOGD("ventilation_logic", "WRG Math: NaN in (Room:%.1f, Zuluft:%.1f, Out:%.1f)", t_raum, t_zuluft, t_aussen);
#endif
    return 0.0f;
  }

  // Below this ΔT, sensor noise dominates → result is meaningless
  static constexpr float kMinDeltaT = 2.0f;

  const float delta_t = t_raum - t_aussen;
  if (std::abs(delta_t) < kMinDeltaT) {
#ifdef ESPHOME
    ESP_LOGD("ventilation_logic", "WRG Math: DeltaT too small: %.2f (min: %.1f)", delta_t, kMinDeltaT);
#endif
    return 0.0f;
  }

  // η = (T_supply - T_outside) / (T_indoor - T_outside) × 100
  const float efficiency = (t_zuluft - t_aussen) / delta_t * 100.0f;
  const float result = std::clamp(efficiency, 0.0f, 100.0f);

#ifdef ESPHOME
  ESP_LOGD("ventilation_logic", "WRG Math: Calculated %.1f%% (raw: %.1f%%)", result, efficiency);
#endif

  return result;
}

/**
 * @brief   Determines if the manual speed slider is below the "off" threshold.
 * @param[in] value  Slider intensity (1 to 10).
 * @return  true if value < 1.0.
 */
bool VentilationLogic::is_fan_slider_off(float value) {
    return value < 1.0; 
}

/**
 * @brief   Linear ramp-up over 100 iterations.
 * @param[in] iteration  Step index (0-100).
 * @return  Ramp factor (0.0 to 1.0).
 */
float VentilationLogic::calculate_ramp_up(int iteration) {
    if (iteration < 0) return 0.0f;
    if (iteration > 100) return 1.0f;
    // 0 to 100 in 100 steps
    return (float)iteration / 100.0f;
}

/**
 * @brief   Linear ramp-down over 100 iterations.
 * @param[in] iteration  Step index (0-100).
 * @return  Ramp factor (1.0 to 0.0).
 */
float VentilationLogic::calculate_ramp_down(int iteration) {
    if (iteration < 0) return 1.0f;
    if (iteration > 100) return 0.0f;
    // 100 to 0 in 100 steps
    return (100.0f - (float)iteration) / 100.0f;
}

/**
 * @brief   Moves a value towards its target by at most `max_step`.
 * @param[in] current   Current value.
 * @param[in] target    Wanted value (reached exactly).
 * @param[in] max_step  Largest change in this call (>= 0).
 * @return  The new value.
 */
float VentilationLogic::approach(float current, float target, float max_step) {
    if (std::abs(target - current) <= max_step) return target;
    return target > current ? current + max_step : current - max_step;
}

/**
 * @brief   Cycles fan intensity: 1→2→…→10→1.
 * @param[in] current_level  Current level (1-10).
 * @return  Next level.
 */
int VentilationLogic::get_next_fan_level(int current_level) {
    return (current_level % 10) + 1;  // 1->2->...->10->1
}

/**
 * @brief   Smart-Automatik: maps a demand (0–1) to a discrete fan level.
 * @details See header. Hysteresis: the level only changes when the demand
 *          leaves the current level's band by more than 25 % of one step.
 *          Holding keeps the level CLAMPED into the window, so a shrinking
 *          window (e.g. HVAC cap 3 while running at 6) is always enforced.
 */
int VentilationLogic::calculate_auto_target_level(float demand, int current_level, int min_level,
                                                  int max_level) {
    constexpr float LEVEL_HYSTERESIS = 0.25f; // 25 % of one level step
    min_level = std::clamp(min_level, 1, 10);
    max_level = std::clamp(max_level, 1, 10);
    if (min_level > max_level) std::swap(min_level, max_level);
    demand = std::isnan(demand) ? 0.0f : std::clamp(demand, 0.0f, 1.0f);

    const int span = max_level - min_level;
    const int safe_current = std::clamp(current_level, min_level, max_level);
    if (span == 0) return min_level;

    const float step_size = 1.0f / static_cast<float>(span);
    const float hysteresis_band = step_size * LEVEL_HYSTERESIS;
    const float current_center = static_cast<float>(safe_current - min_level) * step_size;
    const int raw_target = std::clamp(
        static_cast<int>(std::round(static_cast<float>(min_level) + demand * static_cast<float>(span))),
        min_level, max_level);

    if (demand > current_center + step_size * 0.5f + hysteresis_band ||
        demand < current_center - step_size * 0.5f - hysteresis_band) {
        return raw_target; // Clearly outside the current level's band
    }
    return safe_current; // Within the band -> hold (inside the window)
}

/**
 * @brief   Maps fan intensity to actual hardware motor speed.
 * @details Quadratic mapping for finer control at low levels.
 * @param[in] intensity  Fan level (1-10).
 * @return  Target speed fraction (0.1 to 1.0).
 */
float VentilationLogic::calculate_fan_speed_from_intensity(int intensity) {
    // Quadratic mapping for finer control at low levels.
    // Formula: v(x) = 0.005 * (x-1)^2 + 0.055 * (x-1) + 0.1
    // Matches: L1=10%, L6=50%, L10=100%
    float x = (float)std::max(1, std::min(10, intensity)) - 1.0f;
    return 0.005f * x * x + 0.055f * x + 0.10f;
}

/**
 * @brief   Calculates the PWM duty cycle for the VentoMaxx fan.
 * @details 50% = STOP, < 50% = Direction A, > 50% = Direction B.
 * @param[in] speed      Target speed fraction (0.1 to 1.0).
 * @param[in] direction  Target direction (0 = Exhaust, 1 = Intake).
 * @return  PWM duty cycle (0.02 to 0.98).
 */
float VentilationLogic::calculate_fan_pwm(float speed, int direction) {
    // Clamp speed to valid range
    speed = std::max(0.0f, std::min(1.0f, speed));

    // Stop zone: below 5% speed
    if (speed < 0.05f) {
        return 0.50f;
    }

    float pwm;
    if (direction == 0) {
        // Direction Abluft (Raus): Min Speed (0.1) -> 30% PWM, Max Speed (1.0) -> 5% PWM
        pwm = 0.30f - ((speed - 0.1f) / 0.9f) * 0.25f;
    } else {
        // Direction Zuluft (Rein): Min Speed (0.1) -> 70% PWM, Max Speed (1.0) -> 95% PWM
        pwm = 0.70f + ((speed - 0.1f) / 0.9f) * 0.25f;
    }

    // Clamp to absolute hardware safety limits
    return std::max(0.02f, std::min(0.98f, pwm));
}

/**
 * @brief   Level -> speed fraction of the given fan type.
 * @param[in] intensity  Fan level (1-10).
 * @param[in] type       Installed fan.
 * @return  Target speed fraction.
 */
float VentilationLogic::calculate_fan_speed_from_intensity(int intensity, ventosync::fan::FanType type) {
    if (type == ventosync::fan::FanType::AXIREV_126) {
        return ventosync::fan::axirev_speed_for_level(intensity);
    }
    return calculate_fan_speed_from_intensity(intensity);
}

/**
 * @brief   PWM duty cycle of the given fan type.
 * @param[in] speed      Speed fraction of the type's profile (0-1).
 * @param[in] direction  0 = Exhaust, 1 = Intake.
 * @param[in] type       Installed fan.
 * @return  PWM duty cycle.
 */
float VentilationLogic::calculate_fan_pwm(float speed, int direction, ventosync::fan::FanType type) {
    if (type == ventosync::fan::FanType::AXIREV_126) {
        return ventosync::fan::axirev_pwm(speed, direction);
    }
    return calculate_fan_pwm(speed, direction);
}

/**
 * @brief   Calculates the dynamic WRG cycle duration based on fan intensity.
 * @details Level 1: 70s, Level 10: 50s.
 * @param[in] intensity  Fan intensity level (1-10).
 * @return  Cycle duration in milliseconds.
 */
uint32_t VentilationLogic::calculate_dynamic_cycle_duration(int intensity) {
    // Level 1: 70s, Level 10: 50s
    int clamped_intensity = std::max(1, std::min(10, intensity));
    float duration_s = 70.0f - ((float)(clamped_intensity - 1) * (20.0f / 9.0f));
    return (uint32_t)(std::round(duration_s) * 1000.0f);
}

/**
 * @brief   Calculates the virtual fan RPM based on speed and direction.
 * @param[in] speed                Current target speed (0.0 to 1.0).
 * @param[in] direction_is_intake  True if direction is Zuluft.
 * @param[in] ramp_factor          Software ramping factor (0.0 to 1.0).
 * @return  Virtual RPM (negative for Exhaust).
 */
float VentilationLogic::calculate_virtual_fan_rpm(float speed, bool direction_is_intake, float ramp_factor) {
    float effective_speed = speed * ramp_factor;
    if (effective_speed < 0.05f) return 0.0f;
    
    float rpm = effective_speed * 4200.0f;
    return direction_is_intake ? rpm : -rpm;
}

/**
 * @brief   True if a tacho reading is a real fan speed.
 * @param[in] raw_rpm  RPM from the pulse counter.
 * @return  True inside (TACHO_MIN_RPM, TACHO_MAX_RPM]; false for NaN.
 */
bool VentilationLogic::is_plausible_tacho_rpm(float raw_rpm) {
    return raw_rpm > TACHO_MIN_RPM && raw_rpm <= TACHO_MAX_RPM;
}

/**
 * @brief   Maps CO2 ppm to a human-readable German air-quality label.
 * @param[in] co2_ppm  CO2 concentration in ppm.
 * @return  Classification string (e.g. "Gut", "Schlecht").
 */
std::string VentilationLogic::get_co2_classification(float co2_ppm) {
    if (std::isnan(co2_ppm) || co2_ppm <= 0) return "Unbekannt";
    int val = (int)co2_ppm;
    if (val <= 600)  return "Ausgezeichnet";
    if (val <= 800)  return "Gut";
    if (val <= 1000) return "Mäßig";
    if (val <= 1200) return "Erhöht";
    if (val <= 1400) return "Schlecht";
    return "Inakzeptabel";
}

/**
 * @brief   Maps a Sensirion VOC index (1–500) to a CO2-equivalent in ppm.
 * @param[in] voc_index  VOC index from the SGP41.
 * @return  CO2 equivalent (400–2200 ppm), NaN without valid data.
 */
float VentilationLogic::voc_index_to_co2eq(float voc_index) {
    if (std::isnan(voc_index) || voc_index < 1.0f) return NAN;
    const float ppm = VOC_CO2EQ_MIN_PPM +
                      VOC_CO2EQ_PPM_PER_INDEX * (voc_index - VOC_CO2EQ_BASE_INDEX);
    return std::clamp(ppm, VOC_CO2EQ_MIN_PPM, VOC_CO2EQ_MAX_PPM);
}
