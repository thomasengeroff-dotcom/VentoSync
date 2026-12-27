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
// File:        room_fusion.h
// Description: Pure room-wide sensor/demand fusion helpers (ESP-NOW peers).
// Author:      Thomas Engeroff
// Created:     2026-09-23
// Modified:    2026-12-27
// ==========================================================================
#pragma once

#include <cmath>
#include <cstdint>

/// @file room_fusion.h
/// @brief Hardware-agnostic helpers that fuse local and peer values room-wide.
///
/// Rules that keep the fusion free of feedback loops:
///  - Every device broadcasts only values derived from its OWN sensors
///    (`room_co2`, `room_humidity`, `pid_demand`). Fused values are never
///    re-broadcast, so a high value cannot latch between two devices.
///  - Peer values are only trusted for `PEER_DATA_MAX_AGE_MS`.
///
/// The helpers are templates over the peer container so the native unit-test
/// runner can use a minimal struct instead of the ESPHome `PeerState`.

namespace ventosync {
namespace room {

/// A value shared by a peer is trusted for at most this long. Matches the
/// 5-minute staleness hold of the local `effective_co2` sensor; with the
/// default 60 s heartbeat this tolerates several lost packets.
constexpr uint32_t PEER_DATA_MAX_AGE_MS = 300000u;

/// Range of the ESP-NOW heartbeat interval (`sync_interval_config`, minutes).
/// Longer intervals let peers time out between two heartbeats (15 min peer
/// timeout), so a single lost packet dropped a device from the room
/// (static_assert next to `PEER_TIMEOUT_MS` in ventilation_group.h).
constexpr int SYNC_INTERVAL_MIN_MIN = 1;
constexpr int SYNC_INTERVAL_MAX_MIN = 5;

/// @brief Heartbeat interval in minutes, clamped to the slider range.
///
/// Used for local input, the value restored at boot and the room-wide value
/// adopted from a peer (older firmware allowed up to 360 min).
inline int clamp_sync_interval_min(float minutes) {
  if (std::isnan(minutes)) return SYNC_INTERVAL_MIN_MIN;
  if (minutes < static_cast<float>(SYNC_INTERVAL_MIN_MIN)) return SYNC_INTERVAL_MIN_MIN;
  if (minutes > static_cast<float>(SYNC_INTERVAL_MAX_MIN)) return SYNC_INTERVAL_MAX_MIN;
  return static_cast<int>(minutes);
}

/// @brief Effective freshness window for a given ESP-NOW heartbeat interval.
///
/// Every device announces itself once per `sync_interval_ms` (1–5 min,
/// default 1 min). The window covers two heartbeats plus jitter so a single
/// lost packet does not drop a peer, but never exceeds `peer_timeout_ms`
/// (peers are removed from the cache after that anyway).
inline uint32_t fusion_max_age_ms(uint32_t sync_interval_ms, uint32_t peer_timeout_ms) {
  const uint64_t two_beats = 2ull * sync_interval_ms + 30000ull;
  uint64_t age = two_beats > PEER_DATA_MAX_AGE_MS ? two_beats : PEER_DATA_MAX_AGE_MS;
  if (age > peer_timeout_ms) age = peer_timeout_ms;
  return static_cast<uint32_t>(age);
}

/// @brief True if a peer seen at `last_seen_ms` is still fresh (wrap-safe).
inline bool is_fresh(uint32_t now_ms, uint32_t last_seen_ms,
                     uint32_t max_age_ms = PEER_DATA_MAX_AGE_MS) {
  return static_cast<uint32_t>(now_ms - last_seen_ms) <= max_age_ms;
}

/// @brief NaN-aware maximum: NaN operands are ignored, NaN only if both are NaN.
inline float max_valid(float a, float b) {
  if (std::isnan(a)) return b;
  if (std::isnan(b)) return a;
  return (a > b) ? a : b;
}

/**
 * @brief   Highest valid value of one field across all fresh peers.
 *
 * @param[in] peers       Container of peer records exposing `last_seen_ms`.
 * @param[in] now_ms      Current millis().
 * @param[in] get         Accessor returning the field (float) of one peer.
 * @param[in] min_valid   Values below this are treated as "no data"
 *                        (e.g. mock sensors reporting 0 ppm).
 * @param[in] max_age_ms  Freshness window.
 *
 * @return  Maximum value, or NaN if no fresh peer carries a valid value.
 */
template <typename Peers, typename Getter>
inline float max_fresh_peer_value(const Peers &peers, uint32_t now_ms, Getter get,
                                  float min_valid = 0.0f,
                                  uint32_t max_age_ms = PEER_DATA_MAX_AGE_MS) {
  float best = NAN;
  for (const auto &peer : peers) {
    if (!is_fresh(now_ms, peer.last_seen_ms, max_age_ms)) continue;
    const float val = get(peer);
    if (std::isnan(val) || val < min_valid) continue;
    best = max_valid(best, val);
  }
  return best;
}

/**
 * @brief   Room-wide worst-case CO2: local sensor vs. all fresh peers.
 *
 * @param[in] local_ppm  Local effective CO2 (NaN = no sensor / stale).
 * @param[in] peers      Peer records exposing `last_seen_ms` and `room_co2`.
 * @param[in] now_ms     Current millis().
 *
 * @return  Highest CO2 in ppm, or NaN if no source is available.
 */
template <typename Peers>
inline float room_max_co2(float local_ppm, const Peers &peers, uint32_t now_ms,
                          uint32_t max_age_ms = PEER_DATA_MAX_AGE_MS) {
  const float local = (!std::isnan(local_ppm) && local_ppm > 0.0f) ? local_ppm : NAN;
  // 0 ppm is physically impossible — strictly positive values only.
  const float peer = max_fresh_peer_value(
      peers, now_ms, [](const auto &p) { return p.room_co2; }, 1.0f, max_age_ms);
  return max_valid(local, peer);
}

/**
 * @brief   Highest ventilation demand broadcast by any fresh peer.
 *
 * @details Peers broadcast only their LOCAL sensor demand (NaN without
 *          sensors), so adopting the maximum cannot create a feedback loop.
 *          Values are clamped to the valid 0.0–1.0 range.
 *
 * @return  Peer demand in 0.0–1.0, or NaN if no fresh peer reports one.
 */
template <typename Peers>
inline float room_max_peer_demand(const Peers &peers, uint32_t now_ms,
                                  uint32_t max_age_ms = PEER_DATA_MAX_AGE_MS) {
  const float d = max_fresh_peer_value(
      peers, now_ms, [](const auto &p) { return p.pid_demand; }, 0.0f, max_age_ms);
  if (std::isnan(d)) return NAN;
  return (d > 1.0f) ? 1.0f : d;
}

/// @brief Humidity reading used by the mold guard, with its source temperature.
struct HumiditySource {
  float rh_percent = NAN; ///< Relative humidity (NaN = unavailable).
  float temp_c = NAN;     ///< Temperature at the same spot (NaN = unknown).
  bool from_peer = false; ///< True if the value came from a peer.
};

/**
 * @brief   Room-wide worst-case humidity for the mold guard.
 *
 * @details Picks the highest relative humidity among the local sensor and all
 *          fresh peers (mold risk is driven by rH at the wettest spot). The
 *          temperature of the same source is returned so the caller can
 *          compute absolute humidity for the "can ventilation dry?" check.
 *
 * @param[in] local_rh    Local indoor rH (NaN = no sensor).
 * @param[in] local_temp  Local indoor temperature matching `local_rh`.
 * @param[in] peers       Peer records exposing `last_seen_ms`,
 *                        `room_humidity` and `room_temp`.
 * @param[in] now_ms      Current millis().
 */
template <typename Peers>
inline HumiditySource room_max_humidity(float local_rh, float local_temp,
                                        const Peers &peers, uint32_t now_ms,
                                        uint32_t max_age_ms = PEER_DATA_MAX_AGE_MS) {
  HumiditySource out;
  if (!std::isnan(local_rh) && local_rh > 0.0f && local_rh <= 100.0f) {
    out.rh_percent = local_rh;
    out.temp_c = local_temp;
  }
  for (const auto &peer : peers) {
    if (!is_fresh(now_ms, peer.last_seen_ms, max_age_ms)) continue;
    const float rh = peer.room_humidity;
    if (std::isnan(rh) || rh <= 0.0f || rh > 100.0f) continue;
    if (std::isnan(out.rh_percent) || rh > out.rh_percent) {
      out.rh_percent = rh;
      out.temp_c = peer.room_temp;
      out.from_peer = true;
    }
  }
  return out;
}

/**
 * @brief   True if any fresh peer satisfies `pred` (room-wide OR of a flag).
 *
 * @details Only safe for flags peers derive from their OWN inputs (e.g. the
 *          state Home Assistant pushed to them) — never for fused values.
 */
template <typename Peers, typename Pred>
inline bool any_fresh_peer(const Peers &peers, uint32_t now_ms, Pred pred,
                           uint32_t max_age_ms = PEER_DATA_MAX_AGE_MS) {
  for (const auto &peer : peers) {
    if (is_fresh(now_ms, peer.last_seen_ms, max_age_ms) && pred(peer)) return true;
  }
  return false;
}

/// @brief Lowest device ID among this device and all fresh peers.
template <typename Peers>
inline int lowest_fresh_device_id(int own_id, const Peers &peers, uint32_t now_ms,
                                  uint32_t max_age_ms = PEER_DATA_MAX_AGE_MS) {
  int lowest = own_id;
  for (const auto &peer : peers) {
    if (is_fresh(now_ms, peer.last_seen_ms, max_age_ms) && peer.device_id < lowest) lowest = peer.device_id;
  }
  return lowest;
}

/// @brief True if any fresh peer reports its own HA AC state as active.
template <typename Peers>
inline bool any_fresh_peer_ac_active(const Peers &peers, uint32_t now_ms,
                                     uint32_t max_age_ms = PEER_DATA_MAX_AGE_MS) {
  return any_fresh_peer(peers, now_ms, [](const auto &p) { return p.hvac_ac_active; }, max_age_ms);
}

/// @brief True if any fresh peer reports its own HA window state as open.
template <typename Peers>
inline bool any_fresh_peer_window_open(const Peers &peers, uint32_t now_ms,
                                       uint32_t max_age_ms = PEER_DATA_MAX_AGE_MS) {
  return any_fresh_peer(peers, now_ms, [](const auto &p) { return p.window_open; }, max_age_ms);
}

/// @brief True if any fresh peer reports radar presence (its own sensor, held).
template <typename Peers>
inline bool any_fresh_peer_presence(const Peers &peers, uint32_t now_ms,
                                    uint32_t max_age_ms = PEER_DATA_MAX_AGE_MS) {
  return any_fresh_peer(peers, now_ms, [](const auto &p) { return p.presence; }, max_age_ms);
}

/// Radar presence is held this long after the last detection before it is
/// cleared (local use and broadcast). Absorbs flicker of the LD2450 target
/// flag so the room does not toggle the fan level / flood ESP-NOW.
constexpr uint32_t PRESENCE_HOLD_MS = 30000u;

/**
 * @brief   Radar presence with an off-delay (hold).
 *
 * @details Rising edge is immediate; the flag drops only after
 *          PRESENCE_HOLD_MS without a detection. Wrap-safe.
 */
struct PresenceHold {
  bool seen = false;
  uint32_t last_ms = 0;

  /// @brief Feeds the raw sensor value; returns the held presence.
  bool update(bool raw, uint32_t now_ms) {
    if (raw) {
      seen = true;
      last_ms = now_ms;
      return true;
    }
    return seen && static_cast<uint32_t>(now_ms - last_ms) < PRESENCE_HOLD_MS;
  }
};

/// Sentinel for "this device is not leading a vacation, no snapshot to share".
constexpr uint8_t VACATION_SNAPSHOT_NONE = 0xFFu;

/// Value of the persistent `vacation_state` global while this device leads the
/// room's vacation (only then it broadcasts its snapshot). Single source for
/// ventosync::vacation::VACATION_LEADING (vacation_helpers.h).
constexpr int VACATION_STATE_LEADING = 2;

/**
 * @brief   Pre-vacation room state shared by the device leading the vacation.
 *
 * @details Every device snapshots its own state when Home Assistant switches
 *          the vacation toggle on. A follower can snapshot the *vacation*
 *          state instead, because the leader's MSG_STATE may reach it before
 *          its own HA push (both arrive within milliseconds). The leader
 *          therefore shares its snapshot, and followers adopt it — so the
 *          fallback "restore locally because the Master is gone" uses the
 *          state the room actually had before the holiday.
 */
struct VacationSnapshot {
  uint8_t mode_index = VACATION_SNAPSHOT_NONE; ///< Operating mode index 0-4.
  uint8_t intensity = 0;                       ///< Fan level 1-10.

  /// @brief True if both fields are inside their valid ranges.
  bool valid() const {
    return mode_index <= 4u && intensity >= 1u && intensity <= 10u;
  }
};

/**
 * @brief   The vacation snapshot of the room's leader, from all fresh peers.
 *
 * @details Only a device that is actually leading a vacation broadcasts a
 *          valid snapshot; every other device sends `VACATION_SNAPSHOT_NONE`.
 *          A follower never re-broadcasts an adopted snapshot, so the value
 *          cannot circulate between devices. If more than one device claims
 *          to lead (split brain after a Master outage), the Master (device
 *          ID 1) wins, otherwise the lowest device ID — deterministic on
 *          every device of the room.
 *
 * @param[in] peers       Peer records exposing `last_seen_ms`, `device_id`,
 *                        `vacation_pre_mode_index` and `vacation_pre_intensity`.
 * @param[in] now_ms      Current millis().
 * @param[in] max_age_ms  Freshness window.
 *
 * @return  The leader's snapshot, or an invalid one if no fresh peer leads.
 */
template <typename Peers>
inline VacationSnapshot leader_vacation_snapshot(const Peers &peers, uint32_t now_ms,
                                                 uint32_t max_age_ms = PEER_DATA_MAX_AGE_MS) {
  VacationSnapshot best;
  uint8_t best_device = 0xFFu;
  for (const auto &peer : peers) {
    if (!is_fresh(now_ms, peer.last_seen_ms, max_age_ms)) continue;
    VacationSnapshot cand;
    cand.mode_index = peer.vacation_pre_mode_index;
    cand.intensity = peer.vacation_pre_intensity;
    if (!cand.valid()) continue;
    if (!best.valid() || peer.device_id < best_device) {
      best = cand;
      best_device = peer.device_id;
    }
  }
  return best;
}

/**
 * @brief   One-shot hold-off window (wrap-safe).
 *
 * @details Used after a mode switch into Smart-Automatik, where the PID
 *          outputs are still stale for a few cycles. `active()` disarms
 *          itself once the window has elapsed, so no separate reset is
 *          needed. Comparison is `now - start >= duration`, which stays
 *          correct across the ~49.7 day millis() wrap.
 */
struct Holdoff {
  uint32_t start_ms = 0;
  bool armed = false;

  /// @brief (Re)starts the hold-off window at `now_ms`.
  void arm(uint32_t now_ms) {
    start_ms = now_ms;
    armed = true;
  }

  /// @brief True while the window is still running; disarms on expiry.
  bool active(uint32_t now_ms, uint32_t duration_ms) {
    if (!armed) return false;
    if (static_cast<uint32_t>(now_ms - start_ms) >= duration_ms) {
      armed = false;
      return false;
    }
    return true;
  }
};

/// A last valid measurement may stand in for a sensor that cannot measure
/// right now (e.g. the outdoor NTC of an exhaust-only device in continuous
/// ventilation) for at most this long.
constexpr uint32_t HELD_READING_MAX_AGE_MS = 1800000u; // 30 min

/**
 * @brief   Last valid reading with its timestamp (NaN inputs are ignored).
 */
struct HeldReading {
  float value = NAN;
  uint32_t update_ms = 0;
  bool has_value = false;

  /// @brief Stores `v` if it is a valid number.
  void store(float v, uint32_t now_ms) {
    if (std::isnan(v)) return;
    value = v;
    update_ms = now_ms;
    has_value = true;
  }

  /// @brief The held value if not older than `max_age_ms`, else NaN (wrap-safe).
  float get(uint32_t now_ms, uint32_t max_age_ms = HELD_READING_MAX_AGE_MS) const {
    if (!has_value || static_cast<uint32_t>(now_ms - update_ms) > max_age_ms) return NAN;
    return value;
  }
};

/// A boolean pushed by Home Assistant via an API action is trusted for at
/// most this long; the HA automation re-sends it periodically (every 5 min).
constexpr uint32_t HA_PUSH_MAX_AGE_MS = 900000u;

/**
 * @brief   A boolean room input pushed by Home Assistant (API action).
 *
 * @details Valid only while the API link is up and the last push is not
 *          older than `max_age_ms`; otherwise it reads as `false` (fail-safe:
 *          an expired "window open" must not stop the ventilation forever,
 *          an expired "AC active" must not throttle it).
 */
struct HaPushedFlag {
  bool has_state = false;
  bool value = false;
  uint32_t update_ms = 0;

  /// @brief Stores a new push. @return true if the value changed.
  bool set(bool v, uint32_t now_ms) {
    const bool changed = !has_state || value != v;
    has_state = true;
    value = v;
    update_ms = now_ms;
    return changed;
  }

  /// @brief Age of the last push (UINT32_MAX if never pushed).
  uint32_t age_ms(uint32_t now_ms) const {
    return has_state ? static_cast<uint32_t>(now_ms - update_ms) : UINT32_MAX;
  }

  /// @brief true if pushed "true", fresh and the API link is up.
  bool active(uint32_t now_ms, bool ha_connected, uint32_t max_age_ms = HA_PUSH_MAX_AGE_MS) const {
    return ha_connected && has_state && value && age_ms(now_ms) <= max_age_ms;
  }
};

} // namespace room
} // namespace ventosync
