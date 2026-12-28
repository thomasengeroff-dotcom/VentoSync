// ==========================================================================
// VentoSync HRV – Outdoor Temperature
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
// File:        outdoor_temp.h
// Description: Outdoor temperature from a Home Assistant reference or from the
//              outdoor NTC, corrected for the heat it picks up in the unit.
// Author:      Thomas Engeroff
// Created:     2026-12-28
// Modified:    2026-12-28
// ==========================================================================
#pragma once

/// @file outdoor_temp.h
/// @brief Outdoor temperature of one device (pure logic).
///
/// In heat recovery the outdoor NTC reads too warm: every exhaust phase heats
/// the ceramic, the housing and the air in front of the wall. The error is not
/// a constant offset, it grows with the difference to the room:
///   T_ntc = T_out + share * (T_room - T_out)
/// Measured on a V-WRG over 41 days (2026-11/12) against the outdoor sensor of
/// a heat pump: about +1 K at 12 °C, +4.5 K at 6 °C, +8 K at 0 °C; the daily
/// share was 0.1 to 0.45 (mean 0.31). The NTC never showed less than 4.9 °C
/// although it was below 3 °C outdoors for about 250 hours.
///
/// With one-way airflow no exhaust air heats the unit, so the correction fades
/// out (WEIGHT_TAU_MS) and comes back in heat recovery.
///
/// The indoor NTC has the same problem in the supply phase (supply_air()): over
/// three hours it claimed 1.1 to 1.7 K more warming of the supply air than the
/// extract air had lost in the same ceramic, which is impossible with equal air
/// flows. The share of the outdoor NTC removes 0.4 to 0.8 K of it. In the
/// exhaust phase it needs no correction: it reads the room temperature, however
/// cold it is outdoors.
///
/// A reference from Home Assistant replaces the NTC and teaches the share, so
/// the corrected NTC can stand in whenever the reference is missing.

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ventosync {
namespace outdoor {

constexpr int SHARE_MIN_PCT = 0;                          ///< Range of the HA slider "Außenfühler Wärmeeinfluss"
constexpr int SHARE_MAX_PCT = 60;
constexpr float SHARE_MAX = SHARE_MAX_PCT / 100.0f;
constexpr float REFERENCE_MIN_C = -40.0f;                 ///< Plausible range of the reference
constexpr float REFERENCE_MAX_C = 50.0f;
constexpr float NTC_TOLERANCE_K = 0.5f;                   ///< Accuracy of the NTC in the plausibility check
constexpr uint32_t HOLD_MS = 30u * 60u * 1000u;           ///< Last NTC value stays good for the plausibility check
constexpr uint32_t REFERENCE_HOLD_MS = 15u * 60u * 1000u; ///< Bridges a restart of Home Assistant
constexpr uint32_t WEIGHT_TAU_MS = 10u * 60u * 1000u;     ///< Cooling / warming of the unit after a mode change (estimate)
constexpr uint32_t LEARN_TAU_MS = 24u * 3600u * 1000u;    ///< Averaging time of the learned share
constexpr float LEARN_MIN_DELTA_K = 5.0f;                 ///< Smaller differences to the room say nothing about the share
constexpr float LEARN_MIN_WEIGHT = 0.95f;                 ///< Learn only once the unit has settled in heat recovery
constexpr uint32_t MAX_STEP_MS = 60000;                   ///< Longest time step that is counted

/// Where value() comes from.
enum class Source : uint8_t { NONE, REFERENCE, NTC_CORRECTED, NTC };

/// German label (HA text sensor "Außentemperatur Quelle").
inline const char *source_label(Source s) {
  switch (s) {
    case Source::REFERENCE: return "Home Assistant";
    case Source::NTC_CORRECTED: return "Außenfühler, korrigiert";
    case Source::NTC: return "Außenfühler";
    default: return "Kein Messwert";
  }
}

/// Outdoor temperature behind an NTC reading that contains `share` of the room heat.
inline float remove_room_heat(float t_ntc, float t_room, float share) {
  return (t_ntc - share * t_room) / (1.0f - share);
}

struct Inputs {
  uint32_t now_ms = 0;
  bool heat_recovery = false;  ///< Alternating heat recovery is running
  bool one_way = false;        ///< The fan blows in one direction only
  float ntc = NAN;             ///< Outdoor NTC, NaN while it cannot measure outdoor air
  float room = NAN;            ///< Room temperature
  float reference = NAN;       ///< Value from Home Assistant, NaN while unavailable
};

/// Call every few seconds; the instance keeps the learned share.
class Estimator {
 public:
  void update(const Inputs &in) {
    const uint32_t dt = started_ ? std::min(in.now_ms - last_ms_, MAX_STEP_MS) : 0;
    started_ = true;
    last_ms_ = in.now_ms;

    if (in.heat_recovery || in.one_way) {
      const float target = in.heat_recovery ? 1.0f : 0.0f;
      weight_ += (target - weight_) * (1.0f - std::exp(-static_cast<float>(dt) / WEIGHT_TAU_MS));
    }
    if (!std::isnan(in.room)) room_ = in.room;
    if (!std::isnan(in.ntc)) {
      ntc_ = in.ntc;
      ntc_ms_ = in.now_ms;
    } else if (in.now_ms - ntc_ms_ >= HOLD_MS) {
      ntc_ = NAN;
    }
    if (in.reference >= REFERENCE_MIN_C && in.reference <= REFERENCE_MAX_C) {
      reference_ = in.reference;
      reference_ms_ = in.now_ms;
    } else if (in.now_ms - reference_ms_ >= REFERENCE_HOLD_MS) {
      reference_ = NAN;
    }

    if (!std::isnan(reference_)) {
      if (in.heat_recovery) learn_(in, dt);
      value_ = plausible_(reference_);
      source_ = Source::REFERENCE;
    } else if (std::isnan(in.ntc)) {
      value_ = NAN;
      source_ = Source::NONE;
    } else {
      const float share = share_ * weight_;
      const bool corrected = share >= 0.005f && !std::isnan(room_);
      value_ = corrected ? remove_room_heat(in.ntc, room_, share) : in.ntc;
      source_ = corrected ? Source::NTC_CORRECTED : Source::NTC;
    }
  }

  float value() const { return value_; }  ///< Outdoor temperature [°C], NaN = unknown
  Source source() const { return source_; }

  /// Supply air behind the ceramic: reading of the indoor NTC without the same
  /// share of the room heat. The efficiency needs no correction, because the
  /// share cancels out when it is removed from both temperatures.
  float supply_air(float t_ntc, float t_room) const {
    return std::isnan(t_room) ? t_ntc : remove_room_heat(t_ntc, t_room, share_ * weight_);
  }

  /// Takes over the stored setting. A change by the user also restarts the
  /// average; at 0 the first readings then count fully.
  void set_share_pct(int pct) {
    if (pct == share_pct_) return;
    share_pct_ = std::clamp(pct, SHARE_MIN_PCT, SHARE_MAX_PCT);
    share_ = static_cast<float>(share_pct_) / 100.0f;
    learned_ms_ = share_pct_ == 0 ? 0 : LEARN_TAU_MS;
  }
  /// Share in whole percent; follows the learned value in steps of at least
  /// one point, so the flash is written a few times a day at most.
  int share_pct() const { return share_pct_; }

 private:
  void learn_(const Inputs &in, uint32_t dt) {
    if (weight_ < LEARN_MIN_WEIGHT || std::isnan(in.ntc) || std::isnan(in.room) || std::isnan(in.reference)) return;
    const float delta = in.room - in.reference;
    if (dt == 0 || std::fabs(delta) < LEARN_MIN_DELTA_K) return;
    const float now = std::clamp((in.ntc - in.reference) / delta, 0.0f, SHARE_MAX);
    learned_ms_ = std::min(learned_ms_ + dt, LEARN_TAU_MS);
    share_ += (now - share_) * static_cast<float>(dt) / static_cast<float>(learned_ms_);
    if (std::fabs(share_ * 100.0f - static_cast<float>(share_pct_)) >= 1.0f)
      share_pct_ = static_cast<int>(std::lround(share_ * 100.0f));
  }

  /// The NTC lies between outdoor air and room, so the outdoor temperature is
  /// on the far side of the NTC and at most SHARE_MAX away. This cuts the peaks
  /// of a heat pump sensor (defrosting) and limits a broken reference.
  float plausible_(float reference) const {
    if (std::isnan(ntc_) || std::isnan(room_)) return reference;
    const float farthest = remove_room_heat(ntc_, room_, SHARE_MAX);
    return std::clamp(reference, std::min(ntc_, farthest) - NTC_TOLERANCE_K, std::max(ntc_, farthest) + NTC_TOLERANCE_K);
  }

  float value_ = NAN;
  Source source_ = Source::NONE;
  float share_ = 0.0f;
  int share_pct_ = 0;
  float weight_ = 1.0f;
  uint32_t learned_ms_ = 0;
  float room_ = NAN, ntc_ = NAN, reference_ = NAN;
  uint32_t ntc_ms_ = 0, reference_ms_ = 0;
  uint32_t last_ms_ = 0;
  bool started_ = false;
};

}  // namespace outdoor
}  // namespace ventosync
