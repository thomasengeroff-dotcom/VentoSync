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
// Modified:    2026-12-05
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
///   50 %). Free-air flow 130 / 135 m³/h, 98–102 Pa. Its profile spreads the
///   10 levels evenly (≈ +11 % per level) from 893 rpm (17 m³/h, as the
///   original's level 1) to 2310 rpm (≈ 44 m³/h, the original's maximum).
///   Its speeds above that are not used — too loud in the unit (since 1.1.4).
///
/// The speed fraction (0–1) handed through the slew limiter and the software
/// ramps is profile-specific: for the AxiRev it is rpm / 4200 (and therefore
/// also volume flow / AXIREV_INSTALLED_MAX_FLOW_M3H).
///
/// The AxiRev runs at 2 kHz PWM. On the VentoSync board its characteristic
/// is shifted by about +2 percentage points (the open-drain driver shortens
/// the high time the fan sees: slow rising edge via the fan's internal
/// pull-up), so axirev_pwm() adds a fixed calibration shift per direction
/// (AXIREV_PWM_SHIFT_*), measured on PCB v2.0: 900 rpm at 65.3 % intake /
/// 38.8 % exhaust instead of the data sheet's 63.2 % / 36.8 %.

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

/// Data-sheet duty offset (distance from 0 % on the exhaust side) for a speed
/// on the ramp, 500–4200 rpm.
constexpr float axirev_datasheet_offset(float rpm) {
  return AXIREV_PWM_AT_MIN_RPM - (rpm - AXIREV_MIN_RPM) / (AXIREV_MAX_RPM - AXIREV_MIN_RPM) *
                                     (AXIREV_PWM_AT_MIN_RPM - AXIREV_PWM_AT_MAX_RPM);
}
/// @}

/// @name AxiRev calibration on the VentoSync board (PCB v2.0, 2 kHz)
/// Measured duty cycles for 900 rpm (level 1). The whole characteristic is
/// shifted by the same amount (the driver error is a time, i.e. the same
/// duty at every speed), so the shift of this point applies to every level.
/// Positive shift = higher duty: intake further from 50 %, exhaust closer.
/// The stop command stays at exactly 50 % (the fan sees ~48 %, inside its
/// 45–55 % stop band).
/// @{
constexpr float AXIREV_CAL_RPM = 900.0f;
constexpr float AXIREV_CAL_PWM_INTAKE = 0.653f;   ///< Zuluft, 900 rpm.
constexpr float AXIREV_CAL_PWM_EXHAUST = 0.388f;  ///< Abluft, 900 rpm.
/// Shift of the exhaust side (+2.04 points).
constexpr float AXIREV_PWM_SHIFT_EXHAUST =
    AXIREV_CAL_PWM_EXHAUST - axirev_datasheet_offset(AXIREV_CAL_RPM);
/// Shift of the intake side (+2.06 points).
constexpr float AXIREV_PWM_SHIFT_INTAKE =
    AXIREV_CAL_PWM_INTAKE - (1.0f - axirev_datasheet_offset(AXIREV_CAL_RPM));
static_assert(AXIREV_PWM_SHIFT_EXHAUST > -0.04f && AXIREV_PWM_SHIFT_EXHAUST < 0.04f,
              "AxiRev exhaust calibration out of range");
static_assert(AXIREV_PWM_SHIFT_INTAKE > -0.04f && AXIREV_PWM_SHIFT_INTAKE < 0.04f,
              "AxiRev intake calibration out of range");
/// @}

/// @name PWM frequency per fan type [Hz]
/// The original fan was characterised at 2 kHz (its controller). The AxiRev
/// accepts 1–5 kHz (typical 2 kHz). 1 kHz (1.1.1) halved the edge error of the
/// open-drain driver, but the fan ran less smoothly; since 1.1.2 it is back at
/// 2 kHz. The calibration AXIREV_PWM_SHIFT_* was measured at 2 kHz.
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
/// AxiRev profile (since 1.1.4): 10 geometric levels (× ~1.11 each, rounded to
/// 0.5 m³/h) between 17 m³/h (level 1 = the original's level 1) and 44 m³/h
/// (level 10 ≈ the original's maximum, 2310 rpm). The range above 2310 rpm
/// (1.1.0–1.1.3: levels 9 and 10, up to 4200 rpm) is not used — too loud.
/// Resulting speeds: 893, 998, 1103, 1234, 1365, 1523, 1680, 1864, 2074, 2310 rpm.
constexpr std::array<float, 10> AXIREV_FLOW_M3H = {17.0f, 19.0f, 21.0f, 23.5f, 26.0f,
                                                   29.0f, 32.0f, 35.5f, 39.5f, 44.0f};
/// Highest speed a level commands [rpm] (level 10).
constexpr float AXIREV_TOP_LEVEL_RPM = 2310.0f;
/// @}

static_assert(AXIREV_FLOW_M3H[9] * AXIREV_MAX_RPM / AXIREV_INSTALLED_MAX_FLOW_M3H == AXIREV_TOP_LEVEL_RPM,
              "AxiRev level 10 must be the top level speed");
static_assert(AXIREV_TOP_LEVEL_RPM <= AXIREV_MAX_RPM, "AxiRev level 10 above the full speed");
static_assert(AXIREV_FLOW_M3H[0] / AXIREV_INSTALLED_MAX_FLOW_M3H * AXIREV_MAX_RPM >= AXIREV_MIN_RPM,
              "AxiRev level 1 must not be below the minimum speed");

/// Clamps a level to 1..10 and returns its table index.
constexpr int level_index(int level) { return std::clamp(level, 1, 10) - 1; }

/**
 * @brief   AxiRev: speed fraction (rpm / 4200) of a level (1–10).
 * @details Strictly increasing, level 1 ≈ 0.21, level 10 = 0.55 (2310 rpm).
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
 * @brief   AxiRev: PWM duty cycle for a speed and direction on the VentoSync board.
 * @details speed < STOP_SPEED (or NaN) → 50 % (stop, active brake). Otherwise
 *          the speed is clamped to 500–4200 rpm (soft ramps pass through the
 *          500 rpm plateau) and mapped linearly onto the data sheet's 40 % → 10 %
 *          (exhaust) / 60 % → 90 % (intake). Full speed (1.0) is sent as 5 % /
 *          95 %, inside the saturated band, so tolerances of the fan cannot cost
 *          speed. The board calibration AXIREV_PWM_SHIFT_* is added to every
 *          value except the stop.
 * @param[in] speed      Speed fraction rpm / 4200 (0–1).
 * @param[in] direction  0 = exhaust (Abluft), 1 = intake (Zuluft).
 * @return  Duty cycle (~0.07–0.97, 0.5 = stop; the levels use 27–39 % / 65–77 %).
 */
inline float axirev_pwm(float speed, int direction) {
  if (!(speed >= STOP_SPEED)) return PWM_STOP;  // also NaN
  const float offset =
      speed < FULL_SPEED ? axirev_datasheet_offset(axirev_target_rpm(speed)) : AXIREV_PWM_FULL;
  return direction == 0 ? offset + AXIREV_PWM_SHIFT_EXHAUST
                        : 1.0f - offset + AXIREV_PWM_SHIFT_INTAKE;
}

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
