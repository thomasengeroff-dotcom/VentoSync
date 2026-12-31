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
// File:        room_settings.h
// Description: Registry of the room-wide settings: dashboard key, HA entity,
//              HA slider range. Single source for the peer adoption ranges
//              (network_sync.h), the dashboard's RAUMWEIT badges (/meta) and
//              the CI check against the YAML sliders. No ESPHome dependencies.
// Author:      Thomas Engeroff
// Created:     2026-12-20
// Modified:    2026-12-27
// ==========================================================================
#pragma once

#include "co2_boost.h"
#include "defaults.h"
#include "hvac_coordinator.h"
#include "level_override.h"
#include "night_mode.h"
#include "room_fusion.h"
#include "summer_bypass.h"

#include <algorithm>
#include <cstddef>
#include <string_view>

/// @file room_settings.h
/// @brief Which settings are shared by all devices of a room, and their ranges.
///
/// A room-wide setting is sent in every `VentilationPacket` and adopted by the
/// peers in `handle_config_sync()` (network_sync.h) — but only inside the range
/// of its HA slider, so a peer can never push a value the UI cannot show.
/// `.github/scripts/ci_config.py check` compares every NUMBER entry with the
/// `min_value` / `max_value` of the YAML entity named in `yaml_id`, and the
/// dashboard reads the keys from `/meta` (`room_wide`) for its RAUMWEIT badges.
///
/// Adding a room-wide setting: packet field (protocol bump, see CLAUDE.md),
/// an entry here, its adoption in `handle_config_sync()` and its HA entity's
/// `set_action` via `set_room_number()` (or `sync_settings_to_peers()`).
namespace ventosync {
namespace settings {

/// Kind of HA entity behind a setting. Only NUMBER and TIME entries carry a
/// range (TIME: minutes since midnight).
enum class Kind : uint8_t { NUMBER, SWITCH, SELECT, TIME };

/// Inclusive integer range of an HA number (its slider limits).
struct Range {
  int min;
  int max;
  /// True if `value` lies inside the range.
  constexpr bool contains(long value) const { return value >= min && value <= max; }
  /// `value` clamped into the range.
  constexpr int clamp(long value) const {
    return static_cast<int>(std::clamp<long>(value, min, max));
  }
};

/// One room-wide setting.
struct RoomSetting {
  std::string_view key;      ///< JSON key of the web dashboard (/state, /set).
  std::string_view yaml_id;  ///< ID of the HA entity in packages/ (CI check).
  Kind kind;
  Range range;               ///< HA slider range (NUMBER only, else {0, 0}).
};

/// All room-wide settings. Keep in the order of the dashboard's settings card.
/// The ranges are literals so ci_config.py can read them; static_asserts
/// below tie them to the constants of the logic modules.
inline constexpr RoomSetting ROOM_SETTINGS[] = {
    {"luefter_modus", "luefter_modus", Kind::SELECT, {0, 0}},
    {"vent_timer", "vent_timer", Kind::NUMBER, {0, 120}},
    {"automatik_min_luefterstufe", "automatik_min_luefterstufe", Kind::NUMBER, {1, 3}},
    {"automatik_max_luefterstufe", "automatik_max_luefterstufe", Kind::NUMBER, {5, 10}},
    {"auto_co2_threshold", "auto_co2_threshold", Kind::NUMBER, {400, 2000}},
    {"auto_humidity_threshold", "auto_humidity_threshold", Kind::NUMBER, {40, 100}},
    {"auto_presence_slider", "auto_presence_slider", Kind::NUMBER, {-5, 5}},
    {"auto_override_duration", "auto_override_duration", Kind::NUMBER, {30, 300}},
    {"auto_summer_cooling_threshold", "auto_summer_cooling_threshold", Kind::NUMBER, {18, 30}},
    {"co2_boost_start", "co2_boost_start", Kind::NUMBER, {1000, 2000}},
    {"co2_boost_target", "co2_boost_target", Kind::NUMBER, {600, 950}},
    {"co2_boost_duration", "co2_boost_duration", Kind::NUMBER, {30, 120}},
    {"night_enabled", "night_switch", Kind::SWITCH, {0, 0}},
    {"night_level", "night_level", Kind::NUMBER, {1, 5}},
    {"night_start", "night_start", Kind::TIME, {0, 1439}},
    {"night_end", "night_end", Kind::TIME, {0, 1439}},
    {"hvac_enabled", "smart_climate_control", Kind::SWITCH, {0, 0}},
    {"hvac_co2_threshold", "hvac_co2_threshold", Kind::NUMBER, {800, 1500}},
    {"hvac_max_fan_level", "hvac_max_fan_level", Kind::NUMBER, {1, 5}},
    {"hvac_emergency_co2", "hvac_emergency_co2", Kind::NUMBER, {1200, 2000}},
    {"nox_boost", "nox_boost_switch", Kind::SWITCH, {0, 0}},
    {"vacation_mode", "vacation_mode_select", Kind::SELECT, {0, 0}},
    {"vacation_intensity", "vacation_intensity_number", Kind::NUMBER, {1, 10}},
    {"sync_interval_config", "sync_interval_config", Kind::NUMBER, {1, 5}},
    // Not on the dashboard (HA only): percent of full brightness.
    {"led_max_brightness", "led_max_brightness_config", Kind::NUMBER, {5, 100}},
};

/// Number of entries.
inline constexpr size_t COUNT = sizeof(ROOM_SETTINGS) / sizeof(ROOM_SETTINGS[0]);

/// Index of the entry for `key`, or COUNT. (An index, not a pointer: GCC
/// rejects pointer comparisons into the array in constant expressions.)
constexpr size_t index_of(std::string_view key) {
  for (size_t i = 0; i < COUNT; i++) {
    if (ROOM_SETTINGS[i].key == key) return i;
  }
  return COUNT;
}

/// True if `key` is a room-wide setting.
constexpr bool is_room_wide(std::string_view key) { return index_of(key) < COUNT; }

/// Range of the NUMBER or TIME setting `key`; an empty range ({1, 0}) for an unknown
/// key or a non-number (the static_asserts below catch that at compile time).
constexpr Range range_of(std::string_view key) {
  const size_t i = index_of(key);
  const bool ranged = i < COUNT && (ROOM_SETTINGS[i].kind == Kind::NUMBER || ROOM_SETTINGS[i].kind == Kind::TIME);
  return ranged ? ROOM_SETTINGS[i].range : Range{1, 0};
}

/// @name Ranges used by the C++ code
/// @{
inline constexpr Range AUTO_MIN_FAN_LEVEL = range_of("automatik_min_luefterstufe");
inline constexpr Range AUTO_MAX_FAN_LEVEL = range_of("automatik_max_luefterstufe");
inline constexpr Range AUTO_CO2_THRESHOLD = range_of("auto_co2_threshold");
inline constexpr Range AUTO_HUMIDITY_THRESHOLD = range_of("auto_humidity_threshold");
inline constexpr Range AUTO_PRESENCE = range_of("auto_presence_slider");
inline constexpr Range AUTO_OVERRIDE_DURATION = range_of("auto_override_duration");
inline constexpr Range SUMMER_COOLING_THRESHOLD = range_of("auto_summer_cooling_threshold");
inline constexpr Range CO2_BOOST_START = range_of("co2_boost_start");
inline constexpr Range CO2_BOOST_TARGET = range_of("co2_boost_target");
inline constexpr Range CO2_BOOST_DURATION = range_of("co2_boost_duration");
inline constexpr Range NIGHT_LEVEL = range_of("night_level");
inline constexpr Range NIGHT_TIME = range_of("night_start");
inline constexpr Range HVAC_CO2_THRESHOLD = range_of("hvac_co2_threshold");
inline constexpr Range HVAC_MAX_FAN_LEVEL = range_of("hvac_max_fan_level");
inline constexpr Range HVAC_EMERGENCY_CO2 = range_of("hvac_emergency_co2");
inline constexpr Range VACATION_LEVEL = range_of("vacation_intensity");
inline constexpr Range VENT_TIMER = range_of("vent_timer");
inline constexpr Range SYNC_INTERVAL = range_of("sync_interval_config");
inline constexpr Range LED_MAX_BRIGHTNESS = range_of("led_max_brightness");
/// @}

/**
 * @brief   Whether a value received from a peer replaces the local one.
 *
 * @param[in] received  Value from the packet.
 * @param[in] current   Local value.
 * @param[in] range     HA slider range of the setting.
 * @return  True if it lies inside the slider range and differs.
 */
constexpr bool should_adopt(long received, long current, Range range) {
  return range.contains(received) && received != current;
}

// --- Consistency with the logic modules (one source per range) ---
constexpr bool same(Range a, int min, int max) { return a.min == min && a.max == max; }
constexpr bool valid(Range r) { return r.min <= r.max; }

static_assert(valid(AUTO_MIN_FAN_LEVEL) && valid(AUTO_MAX_FAN_LEVEL) && valid(AUTO_CO2_THRESHOLD) &&
                  valid(AUTO_HUMIDITY_THRESHOLD) && valid(AUTO_PRESENCE) && valid(AUTO_OVERRIDE_DURATION) &&
                  valid(SUMMER_COOLING_THRESHOLD) && valid(HVAC_CO2_THRESHOLD) && valid(HVAC_MAX_FAN_LEVEL) &&
                  valid(HVAC_EMERGENCY_CO2) && valid(VACATION_LEVEL) && valid(VENT_TIMER) &&
                  valid(SYNC_INTERVAL) && valid(LED_MAX_BRIGHTNESS) && valid(CO2_BOOST_START) &&
                  valid(CO2_BOOST_TARGET) && valid(CO2_BOOST_DURATION) && valid(NIGHT_LEVEL) &&
                  valid(NIGHT_TIME),
              "range_of(): unknown key or not a NUMBER setting");

static_assert(same(HVAC_CO2_THRESHOLD, hvac::CO2_THRESHOLD_MIN_PPM, hvac::CO2_THRESHOLD_MAX_PPM),
              "hvac_co2_threshold range != hvac_coordinator.h");
static_assert(same(HVAC_EMERGENCY_CO2, hvac::EMERGENCY_CO2_MIN_PPM, hvac::EMERGENCY_CO2_MAX_PPM),
              "hvac_emergency_co2 range != hvac_coordinator.h");
static_assert(same(HVAC_MAX_FAN_LEVEL, hvac::MAX_FAN_LEVEL_CONFIG_MIN, hvac::MAX_FAN_LEVEL_CONFIG_MAX),
              "hvac_max_fan_level range != hvac_coordinator.h");
static_assert(same(AUTO_OVERRIDE_DURATION, auto_override::MIN_DURATION_MIN, auto_override::MAX_DURATION_MIN),
              "auto_override_duration range != level_override.h");
static_assert(same(SUMMER_COOLING_THRESHOLD, summer::THRESHOLD_MIN_C, summer::THRESHOLD_MAX_C),
              "auto_summer_cooling_threshold range != summer_bypass.h");
static_assert(same(CO2_BOOST_START, co2_boost::START_MIN_PPM, co2_boost::START_MAX_PPM) &&
                  same(CO2_BOOST_TARGET, co2_boost::TARGET_MIN_PPM, co2_boost::TARGET_MAX_PPM) &&
                  same(CO2_BOOST_DURATION, co2_boost::DURATION_MIN_MIN, co2_boost::DURATION_MAX_MIN),
              "co2_boost_* ranges != co2_boost.h");
static_assert(CO2_BOOST_START.contains(co2_boost::DEFAULT_START_PPM) &&
                  CO2_BOOST_TARGET.contains(co2_boost::DEFAULT_TARGET_PPM) &&
                  CO2_BOOST_DURATION.contains(co2_boost::DEFAULT_MAX_DURATION_MIN),
              "default outside the slider range");
static_assert(same(NIGHT_LEVEL, night::LEVEL_MIN, night::LEVEL_MAX) &&
                  same(NIGHT_TIME, night::TIME_MIN_MIN, night::TIME_MAX_MIN) &&
                  same(range_of("night_end"), night::TIME_MIN_MIN, night::TIME_MAX_MIN),
              "night_* ranges != night_mode.h");
static_assert(NIGHT_LEVEL.contains(night::DEFAULT_MAX_LEVEL) && NIGHT_TIME.contains(night::DEFAULT_START_MIN) &&
                  NIGHT_TIME.contains(night::DEFAULT_END_MIN),
              "default outside the range");
static_assert(same(SYNC_INTERVAL, room::SYNC_INTERVAL_MIN_MIN, room::SYNC_INTERVAL_MAX_MIN),
              "sync_interval_config range != room_fusion.h");
static_assert(AUTO_MIN_FAN_LEVEL.contains(defaults::AUTO_MIN_FAN_LEVEL), "default outside the slider range");
static_assert(AUTO_MAX_FAN_LEVEL.contains(defaults::AUTO_MAX_FAN_LEVEL), "default outside the slider range");
static_assert(AUTO_CO2_THRESHOLD.contains(defaults::AUTO_CO2_THRESHOLD_PPM), "default outside the slider range");
static_assert(AUTO_HUMIDITY_THRESHOLD.contains(defaults::AUTO_HUMIDITY_THRESHOLD_PCT),
              "default outside the slider range");
static_assert(LED_MAX_BRIGHTNESS.contains(defaults::LED_MAX_BRIGHTNESS_PCT), "default outside the slider range");
static_assert(VACATION_LEVEL.contains(defaults::VACATION_LEVEL), "default outside the slider range");

}  // namespace settings
}  // namespace ventosync
