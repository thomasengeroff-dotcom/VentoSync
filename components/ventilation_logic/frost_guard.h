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
// File:        frost_guard.h
// Description: Pure frost protection decision for the one-way modes
//              (Durchlüften, Stoßlüftung). Unit-tested.
// Author:      Thomas Engeroff
// Created:     2026-12-27
// Modified:    2026-12-27
// ==========================================================================
#pragma once

#include <cmath>
#include <cstdint>

/// @file frost_guard.h
/// @brief In heat recovery the reversing airflow keeps warming the ceramic
/// block. In a one-way mode the block of an intake device only cools down, so
/// moisture can freeze in it. Below FROST_C outdoors the devices of a room
/// therefore swap their direction in Durchlüften at regular intervals (pairs
/// stay balanced): room air warms the cold block while its partner blows in.
/// Below SEVERE_C they swap more often and the Stoßlüftung burst is shortened
/// too. The timing is in VentilationStateMachine (set_vent_swap_interval(),
/// limit_stoss_burst()), the glue is frost_helpers.h.
namespace ventosync {
namespace frost {

constexpr float FROST_C = 2.0f;        ///< Below: Durchlüften swaps the direction.
constexpr float SEVERE_C = -10.0f;     ///< Below: shorter intervals.
constexpr float HYSTERESIS_C = 1.0f;   ///< A stage ends this far above its threshold.
constexpr uint32_t VENT_SWAP_MS = 15u * 60u * 1000u;        ///< Time per direction below FROST_C.
constexpr uint32_t VENT_SWAP_SEVERE_MS = 8u * 60u * 1000u;  ///< Time per direction below SEVERE_C.
/// The last outdoor temperature stays valid this long without a new reading.
constexpr uint32_t HOLD_MS = 30u * 60u * 1000u;
static_assert(HOLD_MS > VENT_SWAP_MS, "A device on its own cannot measure while it blows out");

/// Lowest of two temperatures, ignoring NaN.
inline float min_valid(float a, float b) {
  if (std::isnan(a)) return b;
  if (std::isnan(b)) return a;
  return a < b ? a : b;
}

/**
 * @brief   Time per direction in Durchlüften (0 = the direction stays).
 * @param[in] cold, severe  Frost stages.
 * @param[in] has_intake    A device of the room currently blows outdoor air in;
 *                          without one no block gets cold.
 * @param[in] swapped       The directions are swapped: always due to swap back,
 *                          also when it is no longer cold.
 */
constexpr uint32_t vent_swap_interval_ms(bool cold, bool severe, bool has_intake, bool swapped) {
  if (!swapped && !(cold && has_intake)) return 0;
  return severe ? VENT_SWAP_SEVERE_MS : VENT_SWAP_MS;
}

/// @brief Frost stages with hysteresis; holds the last reading for HOLD_MS.
class Guard {
 public:
  /// @param[in] t_out  Lowest outdoor temperature measured in the room (NaN = none).
  void update(uint32_t now_ms, float t_out) {
    if (!std::isnan(t_out)) {
      t_out_ = t_out;
      valid_ms_ = now_ms;
      cold_ = t_out_ < FROST_C + (cold_ ? HYSTERESIS_C : 0.0f);
      severe_ = t_out_ < SEVERE_C + (severe_ ? HYSTERESIS_C : 0.0f);
    } else if (!std::isnan(t_out_) && now_ms - valid_ms_ >= HOLD_MS) {
      t_out_ = NAN;  // unknown: no protection rather than a guess
      cold_ = severe_ = false;
    }
  }

  bool cold() const { return cold_; }      ///< Below FROST_C.
  bool severe() const { return severe_; }  ///< Below SEVERE_C.
  float t_out() const { return t_out_; }   ///< Last valid temperature (NaN = none).

 private:
  float t_out_ = NAN;
  uint32_t valid_ms_ = 0;
  bool cold_ = false;
  bool severe_ = false;
};

}  // namespace frost
}  // namespace ventosync
