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
// File:        mode_return.h
// Description: The mode the room returns to when the Durchlüften timer ends.
// Author:      Thomas Engeroff
// Created:     2026-12-31
// Modified:    2026-12-31
// ==========================================================================
#pragma once

#include <cstdint>

/// @file mode_return.h
/// @brief Remembers the mode before "Durchlüften".
///
/// The Mode button steps through the modes one by one, so a mode only counts
/// as chosen after SETTLE_MS: Smart-Automatik -> (Wärmerückgewinnung) ->
/// Durchlüften returns to Smart-Automatik.
namespace ventosync {
namespace mode_return {

/// UI mode indices (globals.h asserts that they match).
constexpr int INDEX_AUTO = 0;
constexpr int INDEX_RECOVERY = 1;
constexpr int INDEX_VENT = 2;
constexpr int INDEX_COUNT = 5;

/// A mode that was left earlier was only passed through.
constexpr uint32_t SETTLE_MS = 10000;

/// True for a mode the room can return to.
constexpr bool valid(int index) { return index >= 0 && index < INDEX_COUNT && index != INDEX_VENT; }

/// Follows the operating mode. The result is stored by the caller (NVS).
class Tracker {
 public:
  /**
   * @brief   Reports the current mode; call it on every change (repeated calls are harmless).
   * @param[in]     index     UI mode index now.
   * @param[in]     now_ms    Current millis().
   * @param[in]     vacation  The vacation mode is active: modes it sets are not the user's choice.
   * @param[in,out] stored    The mode to return to.
   */
  void update(int index, uint32_t now_ms, bool vacation, int &stored) {
    if (index == index_) return;
    if (chosen_ && valid(index_) && now_ms - since_ms_ >= SETTLE_MS) stored = index_;
    index_ = index;
    since_ms_ = now_ms;
    chosen_ = !vacation;
  }

 private:
  int index_ = -1;  ///< -1 = nothing reported yet (boot).
  bool chosen_ = false;
  uint32_t since_ms_ = 0;
};

/// Mode after the timer: the stored one, heat recovery during the vacation or for an invalid value.
constexpr int target(int stored, bool vacation) { return !vacation && valid(stored) ? stored : INDEX_RECOVERY; }

}  // namespace mode_return
}  // namespace ventosync
