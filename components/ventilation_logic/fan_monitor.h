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
// File:        fan_monitor.h
// Description: Speed monitoring of a fan with tacho (blocked, broken or too slow).
// Author:      Thomas Engeroff
// Created:     2026-12-27
// Modified:    2026-12-27
// ==========================================================================
#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

/// @file fan_monitor.h
/// @brief Compares the measured with the commanded fan speed ("Lüfter Störung").
///
/// Only for fan types with a tacho (AxiRev 126, see fan_profile.h). The fan
/// controls its speed itself and restarts a blocked rotor on its own, so the
/// firmware only reports: it keeps driving the fan and the fault clears once
/// the rotor turns again.
namespace ventosync {
namespace fan_monitor {

/// The speed is judged only after the command has been steady for this long
/// (start of the rotor, change of direction, soft ramp).
constexpr uint32_t SETTLE_MS = 8u * 1000u;
/// A command that moves by more than this fraction restarts the settling time.
constexpr float STEADY_TOLERANCE = 0.02f;
/// Below: the rotor stands still (level 1 is 893 rpm, the fan's minimum 500 rpm).
constexpr float STANDSTILL_RPM = 150.0f;
/// Below this fraction of the commanded speed the fan is too slow. Generous,
/// because a tolerance of two PWM points already costs 28 % at level 1.
constexpr float SLOW_FRACTION = 0.60f;
/// Judged time until the alarm. Ramps and settling do not count: in heat
/// recovery a standstill is reported after two to three minutes.
constexpr uint32_t STALL_DELAY_MS = 60u * 1000u;
constexpr uint32_t SLOW_DELAY_MS = 3u * 60u * 1000u;
/// Judged time at a good speed, without a bad reading in between, until the
/// all-clear. Longer than one phase, so a fan that fails in only one
/// direction does not flap.
constexpr uint32_t CLEAR_DELAY_MS = 2u * 60u * 1000u;
/// Longer gaps between two updates count as this much (blocked main loop).
constexpr uint32_t MAX_STEP_MS = 2000;

enum class Fault : uint8_t {
  NONE,
  SLOW,     ///< Turns, but far below the commanded speed.
  STALLED,  ///< Stands still, or the tacho signal is missing.
};

/**
 * @brief   Detects a fan that stands still or runs far too slowly.
 * @details Fed about once per second. Bad time is counted in total and per
 *          direction, so a fan that fails in only one direction is found too.
 */
class Detector {
 public:
  /**
   * @param[in] target_rpm  Commanded speed, signed (+ supply, - extract air); 0 = stop.
   * @param[in] rpm         Tacho reading (>= 0), NaN = no usable reading.
   * @param[in] now         millis()
   * @return  Current fault. It is kept while the fan is stopped.
   */
  Fault update(float target_rpm, float rpm, uint32_t now) {
    uint32_t dt = initialized_ ? now - last_ms_ : 0;
    if (dt > MAX_STEP_MS) dt = MAX_STEP_MS;
    last_ms_ = now;
    if (!initialized_ || std::fabs(target_rpm - steady_rpm_) > STEADY_TOLERANCE * std::fabs(steady_rpm_)) {
      initialized_ = true;
      steady_rpm_ = target_rpm;
      steady_ms_ = 0;
      return fault_;
    }
    if (steady_ms_ < SETTLE_MS) {
      steady_ms_ += dt;
      return fault_;
    }
    if (target_rpm == 0.0f || std::isnan(rpm)) return fault_;

    const float wanted = std::fabs(target_rpm);
    Bad &direction = target_rpm > 0.0f ? supply_ : extract_;
    if (rpm >= SLOW_FRACTION * wanted) {
      total_ = direction = {};
      good_ms_ += dt;
      if (fault_ != Fault::NONE && good_ms_ >= CLEAR_DELAY_MS) reset_counters_();
      return fault_;
    }
    good_ms_ = 0;
    const bool still = rpm < STANDSTILL_RPM;
    const bool stalled = total_.add(still, dt, STALL_DELAY_MS) | direction.add(still, dt, STALL_DELAY_MS);
    if (stalled) {
      set_(Fault::STALLED, rpm, wanted);
    } else if (fault_ == Fault::NONE && (total_.bad_ms >= SLOW_DELAY_MS || direction.bad_ms >= SLOW_DELAY_MS)) {
      set_(Fault::SLOW, rpm, wanted);
    }
    return fault_;
  }

  Fault fault() const { return fault_; }
  /// Measured / commanded speed when the fault was found.
  float fault_rpm() const { return fault_rpm_; }
  float fault_target_rpm() const { return fault_target_rpm_; }

 private:
  struct Bad {
    uint32_t bad_ms = 0;    ///< Too slow or standing still.
    uint32_t still_ms = 0;  ///< Standing still.
    /// @return true once the standstill lasted `limit`.
    bool add(bool still, uint32_t dt, uint32_t limit) {
      bad_ms += dt;
      still_ms = still ? still_ms + dt : 0;
      return still_ms >= limit;
    }
  };
  void set_(Fault f, float rpm, float target) {
    if (fault_ == f) return;
    fault_ = f;
    fault_rpm_ = rpm;
    fault_target_rpm_ = target;
  }
  void reset_counters_() {
    total_ = supply_ = extract_ = {};
    fault_ = Fault::NONE;
  }

  bool initialized_ = false;
  uint32_t last_ms_ = 0;
  float steady_rpm_ = 0.0f;
  uint32_t steady_ms_ = 0;
  uint32_t good_ms_ = 0;
  Bad total_, supply_, extract_;
  Fault fault_ = Fault::NONE;
  float fault_rpm_ = 0.0f;
  float fault_target_rpm_ = 0.0f;
};

/// Text of the HA sensor "Lüfter Status", also used in the push message.
inline std::string status_text(const Detector &d, bool has_tacho) {
  if (!has_tacho) return "Nicht überwacht (Lüfter ohne Drehzahlsignal)";
  if (d.fault() == Fault::STALLED) return "Steht still oder kein Drehzahlsignal";
  if (d.fault() == Fault::SLOW) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Zu langsam: %.0f statt %.0f U/min", static_cast<double>(d.fault_rpm()),
                  static_cast<double>(d.fault_target_rpm()));
    return buf;
  }
  return "In Ordnung";
}

}  // namespace fan_monitor
}  // namespace ventosync
