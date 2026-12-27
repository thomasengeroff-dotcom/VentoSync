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
// File:        humidity_alarm.h
// Description: Warning of permanently high room humidity ("Hohe Luftfeuchtigkeit").
// Author:      Thomas Engeroff
// Created:     2026-12-27
// Modified:    2026-12-27
// ==========================================================================
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

/// @file humidity_alarm.h
/// @brief Tells the user that the room stays humid although the automatic dries.
///
/// Per device, from its own sensor board. Display and message only: the level
/// is still decided by the humidity PID and the mold guard.
namespace ventosync {
namespace humidity_alarm {

/// Range and default of the HA slider "Feuchte-Warnung ab" (climate_alarms.yaml).
constexpr int THRESHOLD_MIN = 60;
constexpr int THRESHOLD_MAX = 85;
constexpr int DEFAULT_THRESHOLD_PCT = 70;  ///< default_humidity_alarm
/// In the cold the walls are colder, so the warning starts earlier.
constexpr float COLD_BELOW_C = 5.0f;
constexpr float COLD_HYSTERESIS_C = 1.0f;
constexpr float COLD_OFFSET_PCT = 5.0f;
/// Longer than a shower or cooking.
constexpr uint32_t DELAY_MS = 2u * 60u * 60u * 1000u;
/// Noise of the reading that does not restart the delay.
constexpr float TOLERANCE_PCT = 1.0f;
/// The warning ends this far below its threshold.
constexpr float RELEASE_PCT = 3.0f;
/// A longer gap without readings restarts the delay.
constexpr uint32_t MAX_GAP_MS = 5u * 60u * 1000u;
/// At most one push message in this time.
constexpr uint32_t MESSAGE_INTERVAL_MS = 24u * 60u * 60u * 1000u;

/// Fed about every 10 s.
class Detector {
 public:
  /**
   * @param[in] rh         Relative room humidity in % (NaN = no reading: a warning is kept).
   * @param[in] t_out      Outdoor temperature in °C (NaN = unknown: the last season is kept).
   * @param[in] threshold  Setting in %, before the offset for cold weather.
   * @param[in] now        millis()
   * @return  true while the warning is on.
   */
  bool update(float rh, float t_out, float threshold, uint32_t now) {
    if (sent_ && now - sent_ms_ >= MESSAGE_INTERVAL_MS) sent_ = false;
    if (!std::isnan(t_out)) cold_ = t_out < COLD_BELOW_C + (cold_ ? COLD_HYSTERESIS_C : 0.0f);
    if (std::isnan(rh)) {
      if (pending_ && now - reading_ms_ > MAX_GAP_MS) pending_ = false;
      return active_;
    }
    reading_ms_ = now;
    const float limit = threshold - (cold_ ? COLD_OFFSET_PCT : 0.0f);
    if (active_) {
      active_ = rh > limit - RELEASE_PCT;
      return active_;
    }
    if (rh < limit - (pending_ ? TOLERANCE_PCT : 0.0f)) {
      pending_ = false;
    } else if (!pending_) {
      pending_ = true;
      since_ms_ = now;
    } else if (now - since_ms_ >= DELAY_MS) {
      pending_ = false;
      active_ = true;
      limit_ = limit;
    }
    return active_;
  }

  /// Call when the warning starts. @return true if a push message is due.
  bool take_start_message(uint32_t now) {
    announced_ = !sent_;
    if (announced_) {
      sent_ = true;
      sent_ms_ = now;
    }
    return announced_;
  }
  /// Call when the warning ends. @return true if its start was announced.
  bool take_end_message() {
    const bool announced = announced_;
    announced_ = false;
    return announced;
  }

  bool active() const { return active_; }
  /// Threshold in % that started the warning (with the offset).
  float limit() const { return limit_; }

 private:
  bool cold_ = false, pending_ = false, active_ = false;
  bool sent_ = false, announced_ = false;
  uint32_t since_ms_ = 0, reading_ms_ = 0, sent_ms_ = 0;
  float limit_ = DEFAULT_THRESHOLD_PCT;
};

/// Absolute humidity outdoors compared with the room.
enum class Outdoor : uint8_t { UNKNOWN, DRIER, WETTER };

inline Outdoor compare_outdoor(float abs_in, float abs_out) {
  if (std::isnan(abs_in) || std::isnan(abs_out)) return Outdoor::UNKNOWN;
  return abs_out < abs_in ? Outdoor::DRIER : Outdoor::WETTER;
}

/// Text of the push message, without the device name.
inline std::string message(float rh, float limit, Outdoor outdoor, bool automatic) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "seit 2 Stunden über %.0f %% (jetzt %.0f %%).", static_cast<double>(limit),
                static_cast<double>(rh));
  std::string text = buf;
  if (outdoor == Outdoor::WETTER) {
    text += " Draußen ist es feuchter, Lüften hilft gerade nicht. Tipp: Entfeuchter nutzen.";
  } else if (outdoor == Outdoor::DRIER) {
    text += " Draußen ist es trockener, Lüften hilft. Tipp: ";
    text += automatic ? "Türen und nasse Wäsche prüfen, eventuell die Max. Stufe der Smart-Automatik anheben."
                      : "Smart-Automatik einschalten.";
  }
  return text;
}

/// Setting from HA, the dashboard or the flash, limited to the slider range.
inline float clamp_threshold(float percent) {
  if (std::isnan(percent)) return DEFAULT_THRESHOLD_PCT;
  return std::clamp(percent, static_cast<float>(THRESHOLD_MIN), static_cast<float>(THRESHOLD_MAX));
}

static_assert(DEFAULT_THRESHOLD_PCT >= THRESHOLD_MIN && DEFAULT_THRESHOLD_PCT <= THRESHOLD_MAX, "HA slider range");

}  // namespace humidity_alarm
}  // namespace ventosync
