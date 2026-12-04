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
// File:        fan_profile.h
// Description: Fan types and their control profiles (PWM characteristic,
//              level -> speed, estimated volume flow). Pure, unit-tested.
// Author:      Thomas Engeroff
// Created:     2026-12-04
// Modified:    2026-12-04
// ==========================================================================
#pragma once

/// @file fan_profile.h
/// @brief Selectable fan types (HA select "Lüftertyp", per device).
///
/// Both supported fans take ONE PWM signal (2 kHz) for speed and direction:
/// 50 % = stop, below 50 % = exhaust (Abluft), above 50 % = intake (Zuluft).
/// They differ in the characteristic and in the air they move, so each type
/// has its own level profile:
///
/// - **VentoMaxx original** (ebm-papst 4412 F/2 GLL VarioPro): level 1 = 30 % /
///   70 %, level 10 = 5 % / 95 % (oscilloscope measurement of the original
///   controller, see VentilationLogic::calculate_fan_pwm()). Installed volume
///   flow 17–43 m³/h (VentoMaxx V-WRG data).
/// - **ebm-papst AxiRev 126** (AR126-00253 12V P/2, part no. 8315100253), data
///   sheet §3.1: 0–10 % / 90–100 % = 4200 rpm, linear down to 500 rpm at
///   40 % / 60 %, 500 rpm up to 45 % / 55 %, stop in between (active brake at
///   50 %). Free-air flow 130 / 135 m³/h, 98–102 Pa. Its profile gives the same
///   air as the original fan at levels 1–6 and opens up its extra capacity at
///   levels 7–10 (level 8 ≈ the original's maximum, level 10 = full speed).
///
/// The speed fraction (0–1) handed through the slew limiter and the software
/// ramps is profile-specific: for the AxiRev it is rpm / 4200 (and therefore
/// also volume flow / AXIREV_INSTALLED_MAX_FLOW_M3H).
///
/// The AxiRev runs at 2 kHz PWM and its duty cycle is corrected from the tacho
/// (SpeedTrim): the open-drain driver shortens the high time the fan sees
/// (slow rising edge via the fan's internal pull-up), which shifts the
/// characteristic by a few percent — the intake side slower, the exhaust side
/// faster. The trim brings the measured speed of both directions to the
/// target of the level.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace ventosync {
namespace fan {

/// Fan type; the value is the option index of the HA select / dashboard.
enum class FanType : uint8_t {
  VENTOMAXX = 0,   ///< Original VentoMaxx fan (ebm-papst 4412 F/2 GLL VarioPro).
  AXIREV_126 = 1,  ///< ebm-papst AxiRev 126 (AR126-00253 12V P/2).
};

constexpr int FAN_TYPE_COUNT = 2;
/// Factory default (= `default_fan_type` substitution, checked by ci_config.py).
constexpr int DEFAULT_FAN_TYPE_INDEX = 0;
static_assert(DEFAULT_FAN_TYPE_INDEX >= 0 && DEFAULT_FAN_TYPE_INDEX < FAN_TYPE_COUNT,
              "default fan type out of range");

/// Option labels in FanType order — keep in sync with the `config_fan_type`
/// select options in packages/base/device_config.yaml.
constexpr const char *FAN_TYPE_NAMES[FAN_TYPE_COUNT] = {
    "VentoMaxx Original (ebm-papst 4412)",
    "ebm-papst AxiRev 126",
};

/// Fan type of an option index; anything unknown falls back to the original fan.
constexpr FanType from_index(int index) {
  return (index >= 0 && index < FAN_TYPE_COUNT) ? static_cast<FanType>(index)
                                                : FanType::VENTOMAXX;
}

/// Option index of a select label, -1 if unknown.
inline int index_from_name(const char *name) {
  if (name == nullptr) return -1;
  for (int i = 0; i < FAN_TYPE_COUNT; ++i) {
    if (std::strcmp(name, FAN_TYPE_NAMES[i]) == 0) return i;
  }
  return -1;
}

/// Select label of a fan type.
constexpr const char *name_of(FanType type) {
  return FAN_TYPE_NAMES[static_cast<int>(type)];
}

/// @name Shared PWM conventions
/// @{
constexpr float PWM_STOP = 0.50f;    ///< Both fans stop at 50 % (dead band).
constexpr float STOP_SPEED = 0.05f;  ///< Speed fractions below are sent as stop.
/// @}

/// @name AxiRev 126 control characteristic (data sheet 8315100253, §3.1)
/// Duty cycles are given for the exhaust side (distance from 0 %); the intake
/// side mirrors them (1 − value).
/// @{
constexpr float AXIREV_MAX_RPM = 4200.0f;
constexpr float AXIREV_MIN_RPM = 500.0f;
constexpr float AXIREV_PWM_AT_MAX_RPM = 0.10f;  ///< 10 % / 90 %: 4200 rpm (end of the ramp).
constexpr float AXIREV_PWM_AT_MIN_RPM = 0.40f;  ///< 40 % / 60 %: 500 rpm (start of the ramp).
/// Level 10: middle of the saturated band (0–10 %), the data sheet's test point.
constexpr float AXIREV_PWM_FULL = 0.05f;
/// Tacho: 2 pulses per revolution, open collector (data sheet §3.3).
constexpr int AXIREV_TACHO_PULSES_PER_REV = 2;
/// Largest duty offset the trim may command: stays clear of the stop band
/// (45–55 %) even if the fan sees a little more than commanded.
constexpr float AXIREV_PWM_TRIM_LIMIT = 0.43f;
/// @}

/// @name PWM frequency per fan type [Hz]
/// The original fan was characterised at 2 kHz (its controller). The AxiRev
/// accepts 1–5 kHz (typical 2 kHz). 1 kHz (1.1.1) halved the edge error of the
/// open-drain driver, but the fan ran less smoothly; since 1.1.2 it is back at
/// 2 kHz and SpeedTrim corrects the larger error (≈ 2.3 points, MAX_TRIM 6).
/// @{
constexpr float VENTOMAXX_PWM_FREQUENCY_HZ = 2000.0f;
constexpr float AXIREV_PWM_FREQUENCY_HZ = 2000.0f;
constexpr float pwm_frequency_hz(FanType type) {
  return type == FanType::AXIREV_126 ? AXIREV_PWM_FREQUENCY_HZ : VENTOMAXX_PWM_FREQUENCY_HZ;
}
/// True if the fan type has a tacho output (the displayed speed is measured).
constexpr bool has_tacho(FanType type) { return type == FanType::AXIREV_126; }
/// @}

/// @name Volume flow per level, installed in the VentoMaxx V-WRG [m³/h]
/// @{
/// Original fan: VentoMaxx V-WRG stages 17 / 21 / 24 / 34 / 43 m³/h mapped
/// onto the 10 levels.
constexpr std::array<float, 10> VENTOMAXX_FLOW_M3H = {17.0f, 18.0f, 20.0f, 21.0f, 22.5f,
                                                      24.0f, 29.0f, 34.0f, 38.5f, 43.0f};
/// AxiRev at 4200 rpm in the unit — ESTIMATE, not measured: the original
/// fan's operating point (43 m³/h) gives the system resistance; with the
/// AxiRev's fan curve (135 m³/h free air, ~100 Pa) that resistance yields
/// 75–90 m³/h. Volume flow scales with the speed (fan laws), so
/// rpm = 4200 × flow / AXIREV_INSTALLED_MAX_FLOW_M3H.
constexpr float AXIREV_INSTALLED_MAX_FLOW_M3H = 80.0f;
/// AxiRev profile: levels 1–6 as the original fan, 7–10 rise geometrically
/// (× ~1.35 per level) to the full speed — level 8 ≈ the original maximum.
/// Resulting speeds: 893, 945, 1050, 1103, 1181, 1260, 1706, 2310, 3098, 4200 rpm.
constexpr std::array<float, 10> AXIREV_FLOW_M3H = {17.0f, 18.0f, 20.0f, 21.0f, 22.5f,
                                                   24.0f, 32.5f, 44.0f, 59.0f, 80.0f};
/// @}

static_assert(AXIREV_FLOW_M3H[9] == AXIREV_INSTALLED_MAX_FLOW_M3H,
              "AxiRev level 10 must be the full speed");
static_assert(AXIREV_FLOW_M3H[0] / AXIREV_INSTALLED_MAX_FLOW_M3H * AXIREV_MAX_RPM >= AXIREV_MIN_RPM,
              "AxiRev level 1 must not be below the minimum speed");

/// Clamps a level to 1..10 and returns its table index.
constexpr int level_index(int level) { return std::clamp(level, 1, 10) - 1; }

/**
 * @brief   AxiRev: speed fraction (rpm / 4200) of a level (1–10).
 * @details Strictly increasing, level 10 = 1.0.
 */
inline float axirev_speed_for_level(int level) {
  return AXIREV_FLOW_M3H[level_index(level)] / AXIREV_INSTALLED_MAX_FLOW_M3H;
}

/// AxiRev: nominal speed of a level in rpm.
inline float axirev_rpm_for_level(int level) {
  return axirev_speed_for_level(level) * AXIREV_MAX_RPM;
}

/// Full speed: speed fractions at or above are sent as AXIREV_PWM_FULL.
constexpr float FULL_SPEED = 0.999f;

/// AxiRev: target speed of a speed fraction in rpm (500–4200), 0 below STOP_SPEED.
inline float axirev_target_rpm(float speed) {
  if (!(speed >= STOP_SPEED)) return 0.0f;
  return std::clamp(speed * AXIREV_MAX_RPM, AXIREV_MIN_RPM, AXIREV_MAX_RPM);
}

/**
 * @brief   AxiRev: PWM duty cycle the fan must see for a speed and direction.
 * @details speed < STOP_SPEED (or NaN) → 50 % (stop, active brake). Otherwise
 *          the speed is clamped to 500–4200 rpm (soft ramps pass through the
 *          500 rpm plateau) and mapped linearly onto 40 % → 10 % (exhaust) /
 *          60 % → 90 % (intake). Full speed (1.0) is sent as 5 % / 95 %, inside
 *          the saturated band, so tolerances of the fan cannot cost speed.
 *          `trim` (SpeedTrim) is added to the distance from the stop edge
 *          (positive = slower) below full speed, limited to
 *          AXIREV_PWM_FULL…AXIREV_PWM_TRIM_LIMIT.
 * @param[in] speed      Speed fraction rpm / 4200 (0–1).
 * @param[in] direction  0 = exhaust (Abluft), 1 = intake (Zuluft).
 * @param[in] trim       Duty correction from the tacho (0 = data sheet).
 * @return  Duty cycle 0.05–0.95.
 */
inline float axirev_pwm(float speed, int direction, float trim = 0.0f) {
  if (!(speed >= STOP_SPEED)) return PWM_STOP;  // also NaN
  float offset = AXIREV_PWM_FULL;
  if (speed < FULL_SPEED) {
    const float rpm = axirev_target_rpm(speed);
    offset = AXIREV_PWM_AT_MIN_RPM - (rpm - AXIREV_MIN_RPM) / (AXIREV_MAX_RPM - AXIREV_MIN_RPM) *
                                         (AXIREV_PWM_AT_MIN_RPM - AXIREV_PWM_AT_MAX_RPM);
    if (std::isfinite(trim)) {
      offset = std::clamp(offset + trim, AXIREV_PWM_FULL, AXIREV_PWM_TRIM_LIMIT);
    }
  }
  return direction == 0 ? offset : 1.0f - offset;
}

/**
 * @brief   Closed-loop duty correction of the AxiRev from its tacho.
 * @details The fan regulates its speed itself, but to the duty cycle it SEES.
 *          The open-drain driver shortens every high phase (slow rising edge
 *          through the fan's internal pull-up), so the fan sees less than
 *          commanded: the exhaust side (< 50 %) runs faster, the intake side
 *          (> 50 %) slower — measured on PCB v2 at 2 kHz: 1200 vs. 630 rpm for
 *          a target of 893 rpm. The error is a time, so it is the same duty
 *          offset at every level; one trim per direction is learned.
 *
 *          command() is called with every PWM update, on_tacho() with every
 *          tacho reading (1 s). A step is taken only in steady state: speed
 *          below full speed, unchanged for SETTLE_MS, and the tacho must have
 *          shown the fan running once (no runaway without a tacho wire).
 *          Integral step: GAIN × (measured − target) × duty per rpm, limited
 *          to MAX_STEP per reading and MAX_TRIM in total; DEADBAND_RPM is one
 *          tacho pulse per 1 s window. A fan that stands still while commanded
 *          (tacho < STALL_RPM, e.g. no start at a low duty) counts as 0 rpm, so
 *          the trim drives it harder until it starts and then settles again.
 *
 *          This holds the SPEED of the level. It does not hold the airflow
 *          against wind or stack pressure: at a constant speed the flow still
 *          follows the fan curve (less flow against back pressure).
 */
class SpeedTrim {
 public:
  static constexpr float MAX_TRIM = 0.06f;       ///< ±6 percentage points.
  static constexpr float MAX_STEP = 0.01f;       ///< Per tacho reading.
  static constexpr float GAIN = 0.4f;            ///< Share of the model correction per step.
  static constexpr float DEADBAND_RPM = 30.0f;   ///< One pulse in the 1 s window.
  static constexpr float STALL_RPM = 200.0f;     ///< Below: the rotor stands still.
  static constexpr uint32_t SETTLE_MS = 3000;    ///< Fan acceleration + one tacho window.
  /// Duty change per rpm on the ramp of the characteristic.
  static constexpr float DUTY_PER_RPM =
      (AXIREV_PWM_AT_MIN_RPM - AXIREV_PWM_AT_MAX_RPM) / (AXIREV_MAX_RPM - AXIREV_MIN_RPM);

  /// Commanded speed fraction and direction (0 = exhaust, 1 = intake).
  void command(float speed, int direction, uint32_t now_ms) {
    const int dir = direction == 0 ? 0 : 1;
    if (!has_command_ || dir != direction_ || !(std::fabs(speed - speed_) <= 0.005f)) {
      steady_since_ms_ = now_ms;
    }
    has_command_ = true;
    speed_ = speed;
    direction_ = dir;
  }

  /**
   * @brief   One control step with a tacho reading.
   * @param[in] rpm     Measured speed (unsigned, NaN = no reading).
   * @param[in] now_ms  millis().
   * @return  True if the trim of the current direction changed.
   */
  bool on_tacho(float rpm, uint32_t now_ms) {
    const float measured = (rpm >= STALL_RPM) ? rpm : 0.0f;  // also NaN
    if (measured > 0.0f) tacho_seen_ = true;
    stalled_ = false;
    if (!regulating(now_ms)) return false;
    stalled_ = measured == 0.0f;
    const float error = measured - axirev_target_rpm(speed_);  // > 0: too fast
    if (std::fabs(error) <= DEADBAND_RPM) return false;
    const float step = std::clamp(GAIN * error * DUTY_PER_RPM, -MAX_STEP, MAX_STEP);
    trim_[direction_] = std::clamp(trim_[direction_] + step, -MAX_TRIM, MAX_TRIM);
    return true;
  }

  /// Trim of a direction (added to the duty offset, positive = slower).
  float trim(int direction) const { return trim_[direction == 0 ? 0 : 1]; }
  /// True if the last steady reading found the fan standing still.
  bool stalled() const { return stalled_; }
  /// True once the tacho has shown the fan running.
  bool tacho_seen() const { return tacho_seen_; }
  /// Direction of the last command (0 = exhaust, 1 = intake).
  int direction() const { return direction_; }
  /// Target speed of the last command in rpm.
  float target_rpm() const { return axirev_target_rpm(speed_); }
  /// Forget everything (fan type changed).
  void reset() { *this = SpeedTrim(); }

 private:
  bool regulating(uint32_t now_ms) const {
    return has_command_ && tacho_seen_ && speed_ >= STOP_SPEED && speed_ < FULL_SPEED &&
           now_ms - steady_since_ms_ >= SETTLE_MS;
  }

  std::array<float, 2> trim_{0.0f, 0.0f};
  float speed_ = 0.0f;
  int direction_ = 0;
  uint32_t steady_since_ms_ = 0;
  bool has_command_ = false;
  bool tacho_seen_ = false;
  bool stalled_ = false;
};

/**
 * @brief   Estimated volume flow of a level for a fan type [m³/h].
 * @details Used for the recovered heat energy (hrv_efficiency.h). Original
 *          fan: VentoMaxx data; AxiRev: estimate (see AXIREV_FLOW_M3H).
 * @param[in] level  Fan level (clamped to 1–10); levels < 1 return 0.
 */
inline float volume_flow_m3h(int level, FanType type) {
  if (level < 1) return 0.0f;
  return type == FanType::AXIREV_126 ? AXIREV_FLOW_M3H[level_index(level)]
                                     : VENTOMAXX_FLOW_M3H[level_index(level)];
}

}  // namespace fan
}  // namespace ventosync
