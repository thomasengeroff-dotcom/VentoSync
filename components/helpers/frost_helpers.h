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
// File:        frost_helpers.h
// Description: Frost protection of the one-way modes: collects the room's
//              outdoor temperature and applies ventosync::frost::Guard.
// Author:      Thomas Engeroff
// Created:     2026-12-27
// Modified:    2026-12-28
//
// Dependencies: globals.h, auto_mode.h (fusion_max_age_ms)
// ==========================================================================
#pragma once
#include "globals.h"

/**
 * @brief   Reading of the outdoor NTC while it can measure outdoor air (else NaN).
 *
 * @details The outdoor NTC measures only while this device blows outdoor air
 *          in. With a standing fan it reads the warm housing, so the pause of
 *          the Stoßlüftung and the window guard count as "not measurable".
 *          In heat recovery the filter holds the value between two intake
 *          phases (sensor_NTC.yaml).
 */
inline float measurable_outdoor_ntc(uint32_t now) {
  auto *v = ventilation_ctrl;
  const esphome::HardwareState hw = v->state_machine.get_target_state(now);
  if (temp_zuluft == nullptr || !hw.fan_enabled || v->is_window_guard_pausing()) return NAN;
  const bool one_way = v->state_machine.current_mode != esphome::MODE_ECO_RECOVERY;
  if (one_way && !hw.direction_in) return NAN;
  const float t = temp_zuluft->state;
  return (t > -50.0f && t < 100.0f) ? t : NAN;
}

/**
 * @brief   Updates the outdoor temperature of this device (outdoor_temp.h).
 *
 * @details Reference from Home Assistant, else the outdoor NTC without the heat
 *          it picks up in the unit. The learned share is written back to the
 *          setting "Außenfühler Wärmeeinfluss" (NVS).
 */
inline void update_outdoor_temperature(uint32_t now) {
  auto *v = ventilation_ctrl;
  auto &estimator = outdoor_state::estimator;
  const esphome::HardwareState hw = v->state_machine.get_target_state(now);
  const bool blowing = hw.fan_enabled && !v->is_window_guard_pausing();
  auto read = [](const esphome::sensor::Sensor *s) { return s != nullptr ? s->state : NAN; };

  ventosync::outdoor::Inputs in;
  in.now_ms = now;
  in.heat_recovery = blowing && v->state_machine.current_mode == esphome::MODE_ECO_RECOVERY;
  in.one_way = blowing && !in.heat_recovery;
  in.ntc = measurable_outdoor_ntc(now);
  in.room = read(scd41_temperature);
  if (std::isnan(in.room)) in.room = read(temp_abluft);
  // The homeassistant platform keeps its last value while the connection is down.
  if (esphome::api::global_api_server != nullptr && esphome::api::global_api_server->is_connected())
    in.reference = read(outdoor_temp_reference);

  estimator.set_share_pct(outdoor_sensor_share_val->value());
  const auto source = estimator.source();
  estimator.update(in);
  if (estimator.share_pct() != outdoor_sensor_share_val->value()) outdoor_sensor_share_val->value() = estimator.share_pct();
  if (estimator.source() != source) {
    ESP_LOGD("outdoor", "Outdoor temperature %.1f °C (%s), NTC %.1f °C, share %d %%", estimator.value(),
             ventosync::outdoor::source_label(estimator.source()), in.ntc, estimator.share_pct());
  }
}

/**
 * @brief   Frost protection tick, every 10 s in every mode.
 *
 * @details Every device shares its own outdoor temperature (`t_out`, never a
 *          fused value) and uses the lowest one of the room, so all devices
 *          shorten a Stoßlüftung burst together. In Durchlüften one device sets
 *          the swap interval (is_vent_swap_leader()), the others follow its
 *          packets. Crossing a stage is broadcast at once, because an exhaust
 *          device cannot measure it.
 */
inline void frost_protection_tick() {
  auto *v = ventilation_ctrl;
  if (v == nullptr) return;
  auto &guard = frost_state::guard;
  auto &sm = v->state_machine;
  const uint32_t now = millis();
  const bool automatic = auto_mode_active != nullptr && auto_mode_active->value();

  update_outdoor_temperature(now);

  // Smart-Automatik shares its temperatures itself (auto_mode.h).
  if (!automatic) {
    const float measured = outdoor_state::estimator.value();
    // After a shortened burst keep sharing the value that ended it: a device
    // that missed the broadcast must not blow alone for the rest of the burst.
    const bool burst_cut = sm.stoss_shortened && !sm.stoss_active_phase;
    if (!burst_cut || !std::isnan(measured)) v->local_t_out = measured;
    v->local_t_in = NAN;
  }

  const uint32_t max_age = auto_mode::fusion_max_age_ms();
  float t_out = v->local_t_out;
  for (const auto &peer : v->peers) {
    if (ventosync::room::is_fresh(now, peer.last_seen_ms, max_age))
      t_out = ventosync::frost::min_valid(t_out, peer.t_out);
  }

  const bool was_cold = guard.cold(), was_severe = guard.severe();
  guard.update(now, t_out);
  if (guard.cold() != was_cold || guard.severe() != was_severe) {
    ESP_LOGI("frost", "Outdoor %.1f °C: %s", guard.t_out(),
             guard.severe() ? "severe frost" : guard.cold() ? "frost" : "no frost");
    v->pending_broadcast = true;  // MSG_SYNC: peers only refresh their PeerState
  }

  // In Smart-Automatik only the CO2 intensive ventilation runs one-way in the
  // cold; the summer bypass is ended instead (auto_mode.h).
  if (sm.current_mode == esphome::MODE_VENTILATION && v->is_vent_swap_leader(now)) {
    const bool has_intake = sm.direction_in_for(sm.is_phase_a) ||
        ventosync::room::any_fresh_peer(
            v->peers, now, [&sm](const auto &p) { return sm.direction_in_for(!p.phase_b); }, max_age);
    const uint32_t interval =
        automatic && !co2_boost_state::room_active ? 0 : ventosync::frost::vent_swap_interval_ms(guard.cold(), guard.severe(), has_intake, sm.vent_swapped);
    if (sm.set_vent_swap_interval(interval)) {
      ESP_LOGI("frost", "Durchlüften: direction swap every %u min", static_cast<unsigned>(interval / 60000u));
      v->pending_broadcast = true;
    }
  }

  sm.limit_stoss_burst(now, guard.severe());
  if (sm.current_mode != esphome::MODE_STOSSLUEFTUNG) {
    frost_state::stoss_notice = false;
  } else {
    const uint32_t burst = sm.get_stoss_pos(now) % esphome::VentilationStateMachine::STOSS_CYCLE_MS;
    if (burst >= esphome::VentilationStateMachine::STOSS_ACTIVE_FROST_MS) frost_state::stoss_notice = sm.stoss_shortened;
  }
}
