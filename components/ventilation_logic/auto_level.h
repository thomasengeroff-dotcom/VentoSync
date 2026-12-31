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
// File:        auto_level.h
// Description: Pure Smart-Automatik level decision: level window (Smart
//              Climate Control cap, NOx boost), following the Master's level,
//              level override, soft ramp. No ESPHome dependencies — unit-tested.
// Author:      Thomas Engeroff
// Created:     2026-10-18
// Modified:    2026-12-31
// ==========================================================================
#pragma once

#include "level_override.h"
#include "ventilation_logic.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

/// @file auto_level.h
/// @brief Steps 4b-6 of evaluate_auto_mode() (auto_mode.h) as pure functions:
///        from the fused demand to the level applied in this evaluation.
///        `decide()` chains them; auto_mode.h only collects the inputs and
///        applies the result.
namespace ventosync {
namespace auto_level {

/**
 * @brief   State of the soft ramp, kept across evaluation cycles.
 *
 * @details Lives in auto_mode_state (auto_mode.h) — one instance for the
 *          whole firmware, it persists across mode switches.
 */
struct RampState {
  bool initialized = false;  ///< False until the first evaluation.
  uint8_t last_mode = 0;     ///< VentilationMode of the previous evaluation.
};

/**
 * @brief   Limits a level change to ±1 per evaluation (±2 in the first
 *          evaluation after the operating mode changed, e.g. summer bypass).
 *
 * @param[in]     current  Current fan level.
 * @param[in]     target   Level the automatic wants.
 * @param[in]     mode     Current VentilationMode (as integer).
 * @param[in,out] state    Ramp state (updated).
 * @return  The level to apply in this evaluation.
 */
inline int ramp_level(int current, int target, uint8_t mode, RampState &state) {
  int max_step = 1;
  if (!state.initialized) {
    state.initialized = true;
    state.last_mode = mode;
  } else if (mode != state.last_mode) {
    max_step = 2;
    state.last_mode = mode;
  }
  if (target > current) return std::min(target, current + max_step);
  if (target < current) return std::max(target, current - max_step);
  return current;
}

/**
 * @brief   The fan level of the room's Master, if a fresh packet from it exists.
 *
 * @details Slaves follow the Master's discrete level in Smart-Automatik so the
 *          devices of a room never fight over level boundaries. Templated over
 *          the peer container (PeerState: device_id, last_seen_ms,
 *          fan_intensity). Wrap-safe freshness check.
 *
 * @return  The Master's level, or std::nullopt if no fresh Master is known.
 */
template <typename Peers>
inline std::optional<int> master_level(const Peers &peers, uint32_t now_ms, uint32_t timeout_ms,
                                       uint8_t master_id) {
  for (const auto &peer : peers) {
    if (peer.device_id == master_id && now_ms - peer.last_seen_ms < timeout_ms) {
      return static_cast<int>(peer.fan_intensity);
    }
  }
  return std::nullopt;
}

/**
 * @brief   The VentilationMode a fresh Master runs in Smart-Automatik (heat
 *          recovery or summer bypass).
 *
 * @details Slaves take it over instead of deciding about the summer bypass
 *          themselves: slightly different temperatures or a missing HA season
 *          at one device would otherwise split the room (one device blows in
 *          one direction while the other one alternates). Templated over the
 *          peer container (PeerState: + current_mode, current_mode_index).
 *
 * @param[in] auto_index  UI mode index of Smart-Automatik.
 * @return  The mode, or std::nullopt without a fresh Master in Smart-Automatik.
 */
template <typename Peers>
inline std::optional<uint8_t> master_mode(const Peers &peers, uint32_t now_ms, uint32_t timeout_ms,
                                          uint8_t master_id, uint8_t auto_index) {
  for (const auto &peer : peers) {
    if (peer.device_id == master_id && now_ms - peer.last_seen_ms < timeout_ms) {
      if (peer.current_mode_index != auto_index) return std::nullopt;
      return peer.current_mode;
    }
  }
  return std::nullopt;
}

/**
 * @brief   True if the Master runs above this device's Smart Climate Control
 *          cap, i.e. it has lifted the cap (CO2 / humidity emergency).
 *
 * @details The emergencies are latched per device. After a lost packet one
 *          device can miss a short peak; the Master decides for the room, so
 *          a slave never holds its own cap against the Master's level.
 */
inline bool master_lifts_cap(std::optional<int> master, bool ac_cap, int cap_max) {
  return master.has_value() && ac_cap && *master > cap_max;
}

/**
 * @brief   True if a fresh Master reports the level override this device runs.
 *
 * @details Its level then already contains the override and any emergency on
 *          top of it. False right after the button was pressed on a slave,
 *          until the Master's next packet.
 */
template <typename Peers>
inline bool master_has_override(const Peers &peers, uint32_t now_ms, uint32_t timeout_ms, uint8_t master_id,
                                int override_level) {
  for (const auto &peer : peers) {
    if (peer.device_id == master_id && now_ms - peer.last_seen_ms < timeout_ms)
      return override_level > 0 && peer.auto_override_level == override_level;
  }
  return false;
}

/// Level window of the automatic in this evaluation.
struct Window {
  int min_level;
  int max_level;
  bool ac_cap;  ///< Smart Climate Control cap applied (AC running, not lifted).
};

/**
 * @brief   The level window: the user's Smart-Automatik min/max, replaced by
 *          the Smart Climate Control window while the AC runs.
 *
 * @details A strong NOx event lifts the AC cap (like the CO2 emergency inside
 *          the coordinator). The window is always ordered (min <= max).
 *
 * @param[in] user_min, user_max   Smart-Automatik min / max level settings.
 * @param[in] hvac_restrict        Coordinator decision: restrict the levels.
 * @param[in] hvac_min, hvac_max   Coordinator window while restricted.
 * @param[in] nox_active           Room-wide NOx boost running.
 * @param[in] nox_strong           ... with a strong event (index >= 150).
 */
inline Window level_window(int user_min, int user_max, bool hvac_restrict, int hvac_min, int hvac_max,
                           bool nox_active, bool nox_strong) {
  const bool ac_cap = hvac_restrict && !(nox_active && nox_strong);
  Window w{ac_cap ? hvac_min : user_min, ac_cap ? hvac_max : user_max, ac_cap};
  if (w.min_level > w.max_level) std::swap(w.min_level, w.max_level);
  return w;
}

/// Inputs of one Smart-Automatik level decision (snapshot of evaluate_auto_mode()).
struct Inputs {
  float demand = NAN;          ///< Fused room demand 0..1 (NaN = no data; 0 during the mode-switch hold-off).
  bool nox_active = false;     ///< Room-wide NOx boost running (demand forced to 1.0).
  bool nox_strong = false;     ///< Strong NOx event (lifts the AC cap).
  bool co2_boost = false;      ///< Room-wide CO2 intensive ventilation running (demand forced to 1.0).
  bool hvac_restrict = false;  ///< Smart Climate Control restricts the levels.
  int hvac_min = 1;            ///< Coordinator window while restricted.
  int hvac_max = 10;
  int user_min = 1;            ///< Smart-Automatik min / max level settings.
  int user_max = 10;
  int night_max = 0;           ///< "Nachtbetrieb" maximum level, 0 = not night or lifted by bad air.
  int current_level = 1;       ///< Level the fan runs at now.
  uint8_t mode = 0;            ///< Current VentilationMode (for the ramp).
  std::optional<int> master_level;  ///< Fresh Master level — slaves only (std::nullopt on the Master).
  bool override_active = false;     ///< Room-wide level override running.
  int override_level = 0;
  bool master_has_override = false; ///< The Master's level already contains this override (slaves only).
  bool health_emergency = false;    ///< CO2 / humidity emergency (coordinator, override CO2 guard).
};

/// Result of one Smart-Automatik level decision.
struct Decision {
  bool hold = false;          ///< No demand data: keep the current level, change nothing.
  float demand = NAN;         ///< Demand used (1.0 while the NOx or CO2 boost runs).
  Window window{1, 10, false};
  bool following_master = false;     ///< Level taken from the Master (slave).
  bool master_lifted_cap = false;    ///< The Master runs above the AC cap: cap lifted here too.
  bool override_emergency = false;   ///< Override active and an emergency lets the automatic go higher.
  int target_level = 1;              ///< Level to apply now (after the ramp).
};

/**
 * @brief   One Smart-Automatik level decision (steps 4b-5 of evaluate_auto_mode()).
 *
 * @details Order — each step is unit-tested on its own, the chain here:
 *          1. NOx boost / CO2 intensive ventilation force the demand to 1.0; no demand data (NaN) holds
 *             the level (the ramp state is not touched), at night at most the night's maximum.
 *          2. Level window (level_window()). At night the automatic's own level is cut off
 *             at the night's maximum; a strong NOx event lifts that. The user's override is not limited by it.
 *          3. Slave with a fresh Master: the Master's level as it is — the
 *             Master has already applied the room's window; a level above the
 *             AC cap means it has lifted the cap (master_lifts_cap()).
 *             Otherwise the level from the demand
 *             (VentilationLogic::calculate_auto_target_level(), hysteresis).
 *          4. Level override: the user's level replaces it — the AC cap clamps
 *             it, a health emergency or the NOx boost lets the automatic go
 *             higher (auto_override::resolve_level()). A slave takes the level
 *             of a Master that runs the same override as it is.
 *          5. Soft ramp (ramp_level()).
 *
 * @param[in]     in    Snapshot of the inputs.
 * @param[in,out] ramp  Ramp state (kept across evaluations).
 */
inline Decision decide(const Inputs &in, RampState &ramp) {
  Decision d;
  d.demand = (in.nox_active || in.co2_boost) ? 1.0f : in.demand;
  d.window = level_window(in.user_min, in.user_max, in.hvac_restrict, in.hvac_min, in.hvac_max,
                          in.nox_active, in.nox_strong);
  const int night_max = (in.nox_active && in.nox_strong) ? 0 : in.night_max;
  if (std::isnan(d.demand)) {
    if (night_max > 0 && in.current_level > night_max && !in.override_active) {
      d.target_level = ramp_level(in.current_level, night_max, in.mode, ramp);
      return d;
    }
    d.hold = true;
    d.target_level = in.current_level;
    return d;
  }

  int target;
  if (in.master_level.has_value()) {
    d.master_lifted_cap = master_lifts_cap(in.master_level, d.window.ac_cap, d.window.max_level);
    if (d.master_lifted_cap) d.window = level_window(in.user_min, in.user_max, false, 0, 0, false, false);
    target = std::clamp(*in.master_level, 1, 10);
    d.following_master = true;
  } else {
    target = VentilationLogic::calculate_auto_target_level(d.demand, in.current_level, d.window.min_level,
                                                           d.window.max_level);
    // Cut off instead of a narrower window: below the limit the night regulates like the day.
    if (night_max > 0) target = std::min(target, night_max);
  }

  if (d.master_lifted_cap) {
    // The Master's level already contains the room's override, raised by the
    // emergency: applying the override again could only leave that level.
    d.override_emergency = in.override_active;
  } else if (in.override_active && in.master_level.has_value() && in.master_has_override && !in.health_emergency &&
             !in.nox_active) {
    // The emergency latches per device: only the Master may have seen the peak
    // (e.g. this slave rebooted since). Its level counts for the room.
    d.override_emergency = target > in.override_level;
  } else if (in.override_active) {
    d.override_emergency = in.health_emergency || in.nox_active;
    target = auto_override::resolve_level(in.override_level, target, d.window.ac_cap, d.window.min_level,
                                          d.window.max_level, d.override_emergency);
  }

  d.target_level = ramp_level(in.current_level, target, in.mode, ramp);
  return d;
}

}  // namespace auto_level
}  // namespace ventosync
