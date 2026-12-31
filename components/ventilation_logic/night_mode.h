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
// File:        night_mode.h
// Description: "Nachtbetrieb": quiet hours of the Smart-Automatik.
// Author:      Thomas Engeroff
// Created:     2026-12-31
// Modified:    2026-12-31
// ==========================================================================
#pragma once

#include <cstdint>
#include <cstdio>
#include <string>

/// @file night_mode.h
/// @brief Between two times of day the Smart-Automatik never runs above a
/// room-wide maximum level, even if the CO2 is above its setpoint. The level
/// decision itself is in auto_level.h; this file holds the time window, the
/// ranges and the CO2 value that lifts the limit.
///
/// Times are minutes since midnight (local time). Without a valid clock there
/// is no night: the automatic then regulates as usual.
namespace ventosync {
namespace night {

constexpr int MINUTES_PER_DAY = 24 * 60;

/// Ranges and factory defaults of the room-wide settings.
constexpr int TIME_MIN_MIN = 0;
constexpr int TIME_MAX_MIN = MINUTES_PER_DAY - 1;
constexpr int DEFAULT_START_MIN = 1320;  ///< 22:00
constexpr int DEFAULT_END_MIN = 360;     ///< 06:00
constexpr int LEVEL_MIN = 1;
constexpr int LEVEL_MAX = 5;
constexpr int DEFAULT_MAX_LEVEL = 3;

/// Very bad air matters more than silence: from here on the limit is lifted
/// until the CO2 has fallen to the release value (auto_override::Co2Guard).
constexpr float CO2_LIFT_PPM = 2000.0f;
constexpr float CO2_RELEASE_PPM = 1700.0f;
static_assert(CO2_RELEASE_PPM < CO2_LIFT_PPM, "The CO2 guard needs a hysteresis");

/// True if `now_min` lies in [start, end). The window may span midnight; equal
/// times mean no night at all.
constexpr bool is_night(int now_min, int start_min, int end_min) {
  if (start_min == end_min) return false;
  if (start_min < end_min) return now_min >= start_min && now_min < end_min;
  return now_min >= start_min || now_min < end_min;
}

/// "HH:MM" of a minute of the day.
inline std::string format_time(int minute) {
  char buf[16];
  std::snprintf(buf, sizeof(buf), "%02d:%02d", minute / 60, minute % 60);
  return std::string(buf);
}

/// Minute of the day of exactly "HH:MM" (what an HTML time input sends), -1 = invalid.
inline int parse_time(const std::string &text) {
  if (text.size() != 5 || text[2] != ':') return -1;
  for (const size_t i : {0u, 1u, 3u, 4u}) {
    if (text[i] < '0' || text[i] > '9') return -1;
  }
  const int hour = (text[0] - '0') * 10 + (text[1] - '0');
  const int minute = (text[3] - '0') * 10 + (text[4] - '0');
  return hour < 24 && minute < 60 ? hour * 60 + minute : -1;
}

}  // namespace night
}  // namespace ventosync
