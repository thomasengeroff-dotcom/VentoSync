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
// File:        ventilation_logic.h
// Description: Core ventilation math and logic utilities.
// Author:      Thomas Engeroff
// Created:     2026-02-15
// Modified:    2026-12-26
// ==========================================================================
#pragma once

/// @file ventilation_logic.h
/// @brief Pure utility functions for IAQ classification, fan control math,
/// and heat recovery calculation.  No ESPHome or hardware dependencies —
/// all methods are static and unit-testable.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "fan_profile.h"


/// @class VentilationLogic
/// @brief Static helper library — pure functions with no side effects.
/// Used by automation_helpers.h (YAML lambdas) and by the native C++ unit
/// tests.
class VentilationLogic {
public:
  /**
   * @brief   Calculates heat-recovery efficiency (WRG) as a percentage.
   * @details Formula: (T_supply − T_outside) / (T_indoor − T_outside) × 100.
   *          Returns 0 if ΔT < 2 °C (avoids division by zero and noise).
   * @param[in] t_raum    Indoor room temperature.
   * @param[in] t_zuluft  Supply air temperature (after the exchanger).
   * @param[in] t_aussen  Outside ambient air temperature.
   * @return  Efficiency in percent (0.0 to 100.0).
   */
  static float calculate_heat_recovery_efficiency(float t_raum, float t_zuluft,
                                                  float t_aussen);

  /**
   * @brief   Checks if the manual fan slider is in the "Off" position.
   * @param[in] value  Slider intensity (1 to 10).
   * @return  true if value < 1.0.
   */
  static bool is_fan_slider_off(float value);

  /**
   * @brief   Linear ramp-up: maps iteration (0–100) to duty cycle (0.0–1.0).
   * @param[in] iteration  Step index.
   * @return  Ramp factor (0.0 to 1.0).
   */
  static float calculate_ramp_up(int iteration);
  /**
   * @brief   Linear ramp-down: maps iteration (0–100) to duty cycle (1.0–0.0).
   * @param[in] iteration  Step index.
   * @return  Ramp factor (0.0 to 1.0).
   */
  static float calculate_ramp_down(int iteration);
  /**
   * @brief   Moves a value towards its target by at most `max_step`.
   * @details Used on the signed fan speed (+ supply, - extract air), so a
   *          change of direction passes through standstill.
   */
  static float approach(float current, float target, float max_step);

  /**
   * @brief   Cycles fan intensity level 1→2→…→10→1.
   * @param[in] current_level  Current level (1–10).
   * @return  Next level.
   */
  static int get_next_fan_level(int current_level);

  /**
   * @brief   Smart-Automatik: maps a demand (0–1) to a discrete fan level.
   * @details Linear mapping onto [min_level, max_level] with a ±25 % hysteresis
   *          band around the current level. The result always lies inside
   *          the window — also when the window just shrank below the current
   *          level (e.g. Smart Climate Control cap, user lowered the max).
   *          The ±1 soft ramp is applied by the caller.
   * @param[in] demand         Combined demand 0.0–1.0 (clamped).
   * @param[in] current_level  Current fan level (any value, clamped internally).
   * @param[in] min_level      Window minimum (1–10).
   * @param[in] max_level      Window maximum (1–10, swapped if < min).
   * @return  Target level within [min_level, max_level].
   */
  static int calculate_auto_target_level(float demand, int current_level, int min_level,
                                         int max_level);

  /**
   * @brief   Maps a user-facing level (1-10) to hardware speed (0.1–1.0).
   * @param[in] intensity  Fan intensity level (1–10).
   * @return  Target speed fraction (0.1–1.0).
   */
  static float calculate_fan_speed_from_intensity(int intensity);

  /**
   * @brief   Maps a level (1-10) to the speed fraction of the given fan type.
   * @details VENTOMAXX: calculate_fan_speed_from_intensity(int). AXIREV_126:
   *          rpm / 4200 of the AxiRev profile (ventosync::fan, fan_profile.h).
   * @param[in] intensity  Fan intensity level (1–10).
   * @param[in] type       Installed fan (HA select "Lüftertyp").
   * @return  Target speed fraction (0.1–1.0 resp. 0.21–0.55).
   */
  static float calculate_fan_speed_from_intensity(int intensity, ventosync::fan::FanType type);

  /**
   * @brief   Calculates the PWM duty cycle for the VentoMaxx fan.
   * @details 50% = STOP, < 50% = Direction A, > 50% = Direction B.
   * @param[in] speed      Target speed fraction (0.1 to 1.0).
   * @param[in] direction  Target direction (0 = Exhaust, 1 = Intake).
   * @return  PWM duty cycle (0.02 to 0.98).
   */
  static float calculate_fan_pwm(float speed, int direction);

  /**
   * @brief   PWM duty cycle for the given fan type.
   * @details VENTOMAXX: calculate_fan_pwm(float, int). AXIREV_126: data sheet
   *          characteristic plus the board calibration
   *          (ventosync::fan::axirev_pwm()). Both: 50 % = stop.
   * @param[in] speed      Speed fraction of the type's profile (0–1).
   * @param[in] direction  Target direction (0 = Exhaust, 1 = Intake).
   * @param[in] type       Installed fan (HA select "Lüftertyp").
   * @return  PWM duty cycle.
   */
  static float calculate_fan_pwm(float speed, int direction, ventosync::fan::FanType type);

  /**
   * @brief   Calculates the dynamic WRG cycle duration based on intensity.
   * @details Linear scaling: Level 1 @ 70s, Level 10 @ 50s.
   * @param[in] intensity  Fan intensity level (1–10).
   * @return  Cycle duration in milliseconds.
   */
  static uint32_t calculate_dynamic_cycle_duration(int intensity);

  /**
   * @brief   Calculates the virtual fan RPM based on speed and direction.
   * @param[in] speed                Current target speed (0.0–1.0).
   * @param[in] direction_is_intake  True if direction is Zuluft.
   * @param[in] ramp_factor          Current software ramping factor (0.0–1.0).
   * @return  Virtual RPM (negative for Exhaust).
   */
  static float calculate_virtual_fan_rpm(float speed, bool direction_is_intake,
                                         float ramp_factor = 1.0f);

  /// @name Tacho plausibility window (pulse counter, RPM)
  /// @{
  static constexpr float TACHO_MIN_RPM = 10.0f;    ///< Below: no tacho signal (3-pin fan).
  static constexpr float TACHO_MAX_RPM = 6000.0f;  ///< Above: noise on an open tacho input.
  /// @}

  /**
   * @brief   True if a tacho reading is a real fan speed.
   * @details A 4-pin fan reaches at most about 4200 RPM (AxiRev full speed). Readings far
   *          above that come from a floating or noisy tacho input (no fan or a
   *          3-pin fan) and must fall back to the virtual RPM model.
   * @param[in] raw_rpm  RPM from the pulse counter (unsigned).
   * @return  True inside (TACHO_MIN_RPM, TACHO_MAX_RPM]; false for NaN.
   */
  static bool is_plausible_tacho_rpm(float raw_rpm);

  /**
   * @brief   Returns a human-readable German CO2 classification.
   * @param[in] co2_ppm  CO2 concentration in ppm.
   * @return  Classification string (e.g. "Gut", "Schlecht").
   */
  static std::string get_co2_classification(float co2_ppm);

  /// @name SGP41 VOC index → CO2 equivalent (ventosync_v2_sgp41 variant)
  /// @{
  static constexpr float VOC_CO2EQ_BASE_INDEX = 50.0f;  ///< Index mapped to the floor.
  static constexpr float VOC_CO2EQ_PPM_PER_INDEX = 4.0f;
  static constexpr float VOC_CO2EQ_MIN_PPM = 400.0f;    ///< Outdoor air level.
  static constexpr float VOC_CO2EQ_MAX_PPM = 2200.0f;   ///< Reached at VOC index 500.
  /// @}

  /**
   * @brief   Maps a Sensirion VOC index (1–500) to a CO2-equivalent in ppm.
   * @details The SGP41 measures no CO2. To drive the CO2 PID and the CO2 guards
   *          of Smart-Automatik, its VOC index is mapped linearly:
   *          ppm = 400 + 4 × (index − 50), clamped to 400–2200 ppm.
   *          Index 100 (the sensor's learned 24 h average) → 600 ppm,
   *          200 → 1000 ppm (default CO2 setpoint), 325 → 1500 ppm
   *          (default CO2 emergency limit), 500 → 2200 ppm.
   *          The VOC index is relative to the last 24 h — a constant pollution
   *          level drifts back towards 100.
   * @param[in] voc_index  VOC index from the ESPHome `sgp4x` platform.
   * @return  CO2 equivalent in ppm, NaN if the index is NaN or < 1 (no data).
   */
  static float voc_index_to_co2eq(float voc_index);
};
