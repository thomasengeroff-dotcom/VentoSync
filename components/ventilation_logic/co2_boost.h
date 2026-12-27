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
// File:        co2_boost.h
// Description: CO2 intensive ventilation ("CO2-Intensivlüftung"): detector that
//              replaces heat recovery by one-way ventilation while the CO2
//              stays high. No ESPHome dependencies — unit-tested.
// Author:      Thomas Engeroff
// Created:     2026-12-27
// Modified:    2026-12-27
// ==========================================================================
#pragma once

#include <cmath>
#include <cstdint>

/// @file co2_boost.h
/// @brief Smart-Automatik only. When the CO2 stays above the start value
/// although the automatic already runs at a high level, the room is ventilated
/// in one direction (like Durchlüften) at the automatic's maximum level until
/// the target value or the maximum duration is reached.
///
/// Every device with a CO2 reading runs its own detector on its OWN sensor and
/// broadcasts only its own result (ROOM_FLAG2_CO2_BOOST); the room ventilates
/// while any fresh device reports it. A sensor device that disappears
/// therefore ends the boost by itself.
namespace ventosync {
namespace co2_boost {

/// Slider ranges and factory defaults of the room-wide settings.
constexpr int START_MIN_PPM = 1000;
constexpr int START_MAX_PPM = 2000;
constexpr int DEFAULT_START_PPM = 1200;
constexpr int TARGET_MIN_PPM = 600;
constexpr int TARGET_MAX_PPM = 950;
constexpr int DEFAULT_TARGET_PPM = 800;
constexpr int DURATION_MIN_MIN = 30;
constexpr int DURATION_MAX_MIN = 120;
constexpr int DEFAULT_MAX_DURATION_MIN = 60;
static_assert(TARGET_MAX_PPM < START_MIN_PPM, "The target must always lie below the start value");

/// The CO2 must stay high this long, at a high fan level, before the boost starts.
constexpr uint32_t START_DELAY_MS = 15u * 60u * 1000u;
/// Heat recovery for at least this long after the maximum duration or a manual abort.
constexpr uint32_t PAUSE_MS = 30u * 60u * 1000u;
/// Sensor noise around the start value does not restart the delay.
constexpr float START_TOLERANCE_PPM = 50.0f;

/// "High level": upper half of the automatic's level window (default 2-7: from level 5).
constexpr bool is_high_level(int level, int min_level, int max_level) {
  return 2 * level >= min_level + max_level;
}

struct Inputs {
  uint32_t now_ms = 0;
  bool automatic = false;      ///< Smart-Automatik is regulating.
  bool level_override = false; ///< The user holds a level by hand.
  bool heat_recovery_locked = false; ///< Smart Climate Control: the AC is running.
  bool window_paused = false;  ///< The window guard stops the fan.
  bool high_level = false;     ///< See is_high_level().
  bool peer_active = false;    ///< Another device of the room reports its own boost.
  float co2_ppm = NAN;         ///< This device's OWN reading (NaN = none).
  int start_ppm = DEFAULT_START_PPM;
  int target_ppm = DEFAULT_TARGET_PPM;
  int max_duration_min = DEFAULT_MAX_DURATION_MIN;
};

/// What changed in this update (for the log).
enum class Event : uint8_t { NONE, STARTED, TARGET_REACHED, MAX_DURATION, USER, AC, SENSOR_LOST };

inline const char *event_label(Event e) {
  switch (e) {
    case Event::NONE:           return "keine Änderung";
    case Event::STARTED:        return "gestartet";
    case Event::TARGET_REACHED: return "beendet: Zielwert erreicht";
    case Event::MAX_DURATION:   return "beendet: Höchstdauer erreicht";
    case Event::USER:           return "beendet: manuelle Bedienung";
    case Event::AC:             return "beendet: Klimaanlage läuft";
    case Event::SENSOR_LOST:    return "beendet: kein CO2-Wert";
  }
  return "?";
}

/// @brief Decides on this device's own sensor when the boost runs.
class Detector {
 public:
  bool active() const { return active_; }

  Event update(const Inputs &in) {
    if (paused_ && in.now_ms - pause_since_ms_ >= PAUSE_MS) paused_ = false;

    if (active_) {
      if (!in.automatic || in.level_override) return end(Event::USER, in.now_ms);
      if (in.heat_recovery_locked) return end(Event::AC, in.now_ms);
      if (std::isnan(in.co2_ppm)) return end(Event::SENSOR_LOST, in.now_ms);
      if (in.co2_ppm <= static_cast<float>(in.target_ppm)) return end(Event::TARGET_REACHED, in.now_ms);
      if (in.now_ms - since_ms_ >= static_cast<uint32_t>(in.max_duration_min) * 60000u)
        return end(Event::MAX_DURATION, in.now_ms);
      return Event::NONE;
    }

    // The pause belongs to the room: a second sensor must not continue where
    // the first one had to stop.
    if (in.peer_active) {
      peer_was_active_ = true;
      pending_ = false;
      return Event::NONE;
    }
    if (peer_was_active_) {
      peer_was_active_ = false;
      pause(in.now_ms);
    }

    const float start = static_cast<float>(in.start_ppm);
    if (!in.automatic || in.level_override || in.heat_recovery_locked || in.window_paused || !in.high_level ||
        !(in.co2_ppm >= start - START_TOLERANCE_PPM)) {  // also NaN
      pending_ = false;
      return Event::NONE;
    }
    if (!pending_) {
      if (in.co2_ppm < start) return Event::NONE;
      pending_ = true;
      since_ms_ = in.now_ms;
      return Event::NONE;
    }
    if (paused_ || in.co2_ppm < start || in.now_ms - since_ms_ < START_DELAY_MS) return Event::NONE;
    active_ = true;
    pending_ = false;
    since_ms_ = in.now_ms;
    return Event::STARTED;
  }

  /// The user changed the operating mode. @return true if this ended a boost.
  bool abort(uint32_t now_ms) {
    pending_ = false;
    if (!active_) return false;
    end(Event::USER, now_ms);
    return true;
  }

 private:
  Event end(Event reason, uint32_t now_ms) {
    active_ = false;
    pending_ = false;
    if (reason == Event::MAX_DURATION || reason == Event::USER) pause(now_ms);
    return reason;
  }
  void pause(uint32_t now_ms) {
    paused_ = true;
    pause_since_ms_ = now_ms;
  }

  bool active_ = false;
  bool pending_ = false;         ///< CO2 high at a high level, START_DELAY_MS running.
  bool paused_ = false;
  bool peer_was_active_ = false;
  uint32_t since_ms_ = 0;        ///< Start of the delay or of the boost.
  uint32_t pause_since_ms_ = 0;
};

}  // namespace co2_boost
}  // namespace ventosync
