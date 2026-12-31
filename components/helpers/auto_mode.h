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
// File:        auto_mode.h
// Description: Logic for the Ventilation Auto Mode Controller.
//              Final refactored version addressing all safety and maintainability concerns.
// Author:      Thomas Engeroff
// Created:     2026-03-29
// Modified:    2026-12-31
// ==========================================================================
#pragma once
#include "globals.h"

/**
 * @brief   Calculates absolute humidity (g/m³) from relative humidity and temperature.
 *
 * @details Uses the Magnus formula to derive the saturation vapor pressure, then
 *          converts to absolute humidity. This is critical for determining whether
 *          ventilation will actually reduce indoor moisture — comparing relative
 *          humidity alone is misleading because cold air at high %rH holds far
 *          less water than warm air at moderate %rH.
 *
 * @param[in] rh_percent  Relative humidity (0–100%).
 * @param[in] temp_c      Temperature in °C.
 *
 * @return  Absolute humidity in g/m³.
 */
inline float calculate_absolute_humidity(float rh_percent, float temp_c) {
    if (std::isnan(rh_percent) || std::isnan(temp_c)) return NAN;
    
    // Physikalische Plausibilitätsgrenzen
    if (temp_c <= -243.0f || temp_c > 100.0f) {
        ESP_LOGW("auto_mode", "Temperature out of physical range: %.1f°C", temp_c);
        return NAN;
    }
    if (rh_percent < 0.0f || rh_percent > 100.0f) {
        ESP_LOGW("auto_mode", "RH out of range: %.1f%%", rh_percent);
        return NAN;
    }
    
    // Magnus formula: e_s(T) = 6.112 * exp(17.67 * T / (T + 243.5)) [hPa]
    const float e_s = 6.112f * std::exp(17.67f * temp_c / (temp_c + 243.5f));
    const float denominator = 273.15f + temp_c;
    
    if (std::abs(denominator) < 0.001f) return NAN;
    
    // Absolute humidity: AH = 216.7 * (rH/100 * e_s) / (273.15 + T) [g/m³]
    const float result = 216.7f * (rh_percent / 100.0f * e_s) / denominator;
    
    // Physikalisch unmögliche Ausgabe abfangen
    if (result < 0.0f || result > 100.0f) {
        ESP_LOGW("auto_mode", "AH result out of range: %.3f g/m³", result);
        return NAN;
    }
    
    return result;
}

/**
 * @brief   Runtime state of the Smart-Automatik evaluation.
 *
 * @details Formerly function-local `static`s inside the helpers below. They are
 *          shared by the whole firmware (one device = one instance) and persist
 *          across mode switches; keeping them in one place makes that visible.
 *          The decisions themselves are pure and unit-tested
 *          (summer_bypass.h, auto_level.h, room_fusion.h).
 */
namespace auto_mode_state {
  /// Last valid local NTC / room readings (stand-in for max. 30 min).
  inline ventosync::room::HeldReading held_in, held_out;
  /// Summer bypass re-measure block (summer_bypass.h).
  inline ventosync::summer::RemeasureGuard summer_guard;
  /// Summer bypass as decided last; the current mode does not show it while
  /// the CO2 intensive ventilation runs one-way as well.
  inline bool summer_bypass = false;
  /// millis() of the last evaluation (2 s rate limit).
  inline uint32_t last_eval_ms = 0;
  /// Hold-off after switching into Smart-Automatik (stale PID outputs).
  inline ventosync::room::Holdoff mode_switch_holdoff;
  /// Soft ramp of the fan level (auto_level.h).
  inline ventosync::auto_level::RampState ramp;
  /// A PID input that returns after an outage (reset_pid_after_sensor_gap()).
  struct PidInput { bool had_value = false, valid = false; };
  inline PidInput pid_co2_input, pid_humidity_input;
  /// Home Assistant's values count as current (ha_inputs_fresh()).
  inline bool ha_fresh = false;
  inline uint32_t ha_last_ok_ms = 0;
  /// Edge detection for log messages.
  inline bool last_nox_active = false;
  inline bool last_override_emergency = false;
  inline bool last_night = false;
  /// Very high CO2 lifts the night limit (night_mode.h).
  inline ventosync::auto_override::Co2Guard night_co2_guard;
}

namespace auto_mode {

/**
 * @brief   Validates that all required components for auto mode are initialized.
 *
 * @details Ensures that sensors, controllers, and UI entities are non-null
 *          before the evaluation logic starts to prevent segmentation faults.
 *
 * @return  true if the system is safe to evaluate.
 */
inline bool is_system_ready() {
  if (auto_mode_active == nullptr || !auto_mode_active->value()) return false;
  if (ventilation_enabled == nullptr || !ventilation_enabled->value()) return false;
  
  return (ventilation_ctrl != nullptr && 
          automatik_min_fan_level != nullptr && 
          automatik_max_fan_level != nullptr &&
          fan_intensity_level != nullptr &&
          fan_intensity_display != nullptr &&
          fan_speed_update != nullptr &&
          update_leds != nullptr);
}

/// @brief True while the Home Assistant API connection is up.
inline bool ha_api_connected() {
#ifdef USE_API
  return (esphome::api::global_api_server != nullptr) && esphome::api::global_api_server->is_connected();
#else
  return false;
#endif
}

/// How long the values of Home Assistant are used after its connection was lost.
constexpr uint32_t HA_INPUT_HOLD_MS = 15u * 60u * 1000u;

/**
 * @brief   True while values read from Home Assistant ("Sommerbetrieb",
 *          outdoor humidity) may be used.
 *
 * @details The homeassistant platform keeps its last value while the connection
 *          is down. A restart of Home Assistant is bridged, after 15 min the
 *          value counts as missing. Called in every evaluation.
 */
inline bool ha_inputs_fresh(uint32_t now_ms) {
  auto &fresh = auto_mode_state::ha_fresh;
  if (ha_api_connected()) {
    auto_mode_state::ha_last_ok_ms = now_ms;
    fresh = true;
  } else if (fresh && now_ms - auto_mode_state::ha_last_ok_ms >= HA_INPUT_HOLD_MS) {
    fresh = false;
    ESP_LOGW("auto_mode", "Home Assistant offline for 15 min: Sommerbetrieb and outdoor humidity ignored");
  }
  return fresh;
}

/// Outdoor humidity from Home Assistant (%), NaN while missing or outdated.
inline float current_outdoor_humidity(uint32_t now_ms) {
  return outdoor_humidity != nullptr && ha_inputs_fresh(now_ms) ? outdoor_humidity->state : NAN;
}

/**
 * @brief   Keeps the integral of a PID from winding up during an outage.
 *
 * @details Sensor missing: the controller integrates over the whole gap with
 *          the first new value — after hours that alone is full demand. The
 *          integral is cleared then, and the demand continues from 0 (its value
 *          during the outage) until the next sensor update.
 *          Result not usable (humidity without the outdoor humidity): the
 *          controller keeps running without effect, so its integral is held at 0.
 *
 * @param[in] used  The result of the controller can be used at the moment.
 */
inline void reset_pid_after_sensor_gap(const esphome::sensor::Sensor *input, bool used, esphome::pid::PIDClimate *pid,
                                       esphome::globals::GlobalsComponent<float> *result,
                                       auto_mode_state::PidInput &state) {
  const bool valid = input != nullptr && !std::isnan(input->state);
  if (valid && pid != nullptr) {
    if (!state.valid && state.had_value) {
      pid->reset_integral_term();
      if (result != nullptr) result->value() = 0.0f;
      ESP_LOGI("auto_mode", "Sensor back after an outage: PID integral reset");
    } else if (!used) {
      pid->reset_integral_term();
    }
  }
  state.valid = valid;
  state.had_value |= valid;
}

/**
 * @brief   Combines local and peer sensor data to determine room temperatures.
 *
 * @details This function implements "Sensor Fusion". If a local sensor is
 *          offline or NaN, it attempts to use data shared by peers over ESP-NOW.
 *          It also dynamically maps NTC sensors based on the active airflow
 *          direction to differentiate between Indoor and Outdoor ambient temps.
 *          Indoor: sensor board (SCD43 / SHT45) → indoor NTC → peer → held
 *          reading (≤ 30 min).
 *
 * @param[in]  now      Current system time.
 * @param[out] eff_in   Effective indoor temperature calculation result.
 * @param[out] eff_out  Effective outdoor temperature calculation result.
 * @param[in]  current_mode  Current operation mode for direction mapping.
 */
inline void get_effective_temperatures(uint32_t now, float &eff_in, float &eff_out, esphome::VentilationMode current_mode) {
  auto *v = ventilation_ctrl;
  if (v == nullptr) return;

  float local_in = NAN;
  float local_out = NAN;

  // 1. Local indoor temperature: sensor board at H2 (SCD43 or SHT45), else the
  //    indoor NTC below. Never the BMP390 — it measures the board / power supply.
  if (scd41_temperature != nullptr && !std::isnan(scd41_temperature->state)) {
    local_in = scd41_temperature->state;
  }

  // 2. Map NTC sensors based on current ventilation direction
  // Safe by-value return structure (no null pointer risk possible here in C++)
  const esphome::HardwareState hw_state = v->state_machine.get_target_state(now);
  const bool is_intake = hw_state.direction_in;
  const int internal_mode = static_cast<int>(current_mode);

  auto read_sensor = [](esphome::sensor::Sensor *s) -> float {
      if (s == nullptr) return NAN;
      float val = s->state;
      return (val > -50.0f && val < 100.0f) ? val : NAN;
  };

  if (internal_mode == esphome::MODE_VENTILATION) {
    // Continuous one-directional airflow: the phase-locked NTC filter
    // (climate.h) only ever publishes the NTC facing its own air stream, the
    // other one freezes at its last value. Use only the measurable one:
    // intake device -> outdoor NTC, exhaust device -> indoor NTC. The frozen
    // value is neither used nor broadcast; peers / the held reading fill in.
    if (!is_intake && std::isnan(local_in)) local_in = read_sensor(temp_abluft);
  } else if (internal_mode == esphome::MODE_ECO_RECOVERY) {
    if (std::isnan(local_in)) local_in = read_sensor(temp_abluft);
  }

  // Outdoor: HA reference or the corrected outdoor NTC, NaN while this device
  // cannot measure (update_outdoor_temperature(), frost_helpers.h)
  local_out = outdoor_state::estimator.value();

  // Update controller state for networking (only currently measurable values)
  v->local_t_in = local_in;
  v->local_t_out = local_out;

  // Remember the last valid local readings (stand-in for max. 30 min)
  auto &held_in = auto_mode_state::held_in;
  auto &held_out = auto_mode_state::held_out;
  held_in.store(local_in, now);
  held_out.store(local_out, now);

  // 3. Sensor Fusion: local -> fresh peer -> own held reading (<= 30 min)
  eff_in = local_in;
  eff_out = local_out;

  if (std::isnan(eff_in) && !std::isnan(v->last_peer_t_in) &&
      (now - v->last_peer_t_in_time < PEER_TIMEOUT_MS)) {
    eff_in = v->last_peer_t_in;
  }
  if (std::isnan(eff_out) && !std::isnan(v->last_peer_t_out) &&
      (now - v->last_peer_t_out_time < PEER_TIMEOUT_MS)) {
    eff_out = v->last_peer_t_out;
  }
  if (std::isnan(eff_in)) eff_in = held_in.get(now);
  if (std::isnan(eff_out)) eff_out = held_out.get(now);
}

/**
 * @brief   Logic for Summer Cooling / Bypass mode.
 *
 * @details Switches from Heat Recovery (MODE_ECO_RECOVERY) to Ventilation
 *          (MODE_VENTILATION) if the HA "Sommerbetrieb" binary sensor confirms
 *          the warm season, the indoor temperature exceeds the threshold
 *          (HA number, default 22 °C) and the outdoor air is at least 1.5 °C
 *          cooler, with a deactivation hysteresis. While HA is offline for more
 *          than 15 min, sommerbetrieb counts as false (safe: heat recovery).
 *          Decision: ventosync::summer::decide() (pure, unit-tested).
 */
inline esphome::VentilationMode determine_auto_operating_mode(float eff_in, float eff_out, esphome::VentilationMode current_mode,
                                                             bool lock_eco_mode = false) {
  namespace sb = ventosync::summer;
  const bool is_summer = sommerbetrieb != nullptr && sommerbetrieb->has_state() && sommerbetrieb->state &&
                         ha_inputs_fresh(millis());
  const float threshold = (summer_cooling_threshold != nullptr)
      ? static_cast<float>(summer_cooling_threshold->value())
      : sb::DEFAULT_THRESHOLD_C;
  const bool bypass_active = (current_mode == esphome::MODE_VENTILATION);

  const sb::Decision d = sb::decide(bypass_active, eff_in, eff_out, is_summer, threshold, lock_eco_mode);
  switch (d.reason) {
    case sb::Reason::AC_LOCK:
      if (bypass_active) ESP_LOGI("auto_mode", "Sommer-Kühlung DEAKTIVIERT (Klima-Koordination aktiv: WRG erzwungen)");
      break;
    case sb::Reason::ACTIVATED:
      ESP_LOGI("auto_mode", "Sommer-Kühlung AKTIVIERT: Innen=%.1f°C, Außen=%.1f°C (Schwelle=%.1f°C)", eff_in, eff_out,
               threshold);
      break;
    case sb::Reason::DEACTIVATED_SEASON:
    case sb::Reason::DEACTIVATED_HYSTERESIS:
      ESP_LOGI("auto_mode", "Sommer-Kühlung DEAKTIVIERT%s: Innen=%.1f°C, Außen=%.1f°C",
               d.reason == sb::Reason::DEACTIVATED_SEASON ? " (Sommerbetrieb OFF)" : " (Hysterese)", eff_in, eff_out);
      break;
    default:
      break;
  }
  return d.bypass ? esphome::MODE_VENTILATION : esphome::MODE_ECO_RECOVERY;
}

/**
 * @brief   Summer bypass re-measure guard (ventosync::summer::RemeasureGuard).
 *
 * @details In continuous ventilation an exhaust-only device cannot measure
 *          the outdoor temperature (and an intake-only one the indoor NTC).
 *          If neither a peer nor the held reading (<= 30 min) can provide it,
 *          the bypass returns to heat recovery — where both NTCs are measured
 *          again — and re-entering the bypass is blocked for
 *          ventosync::summer::REMEASURE_MS so the NTCs publish fresh values first.
 */
inline esphome::VentilationMode guard_summer_bypass(esphome::VentilationMode current,
                                                    esphome::VentilationMode target,
                                                    float eff_in, float eff_out, uint32_t now) {
  bool ended = false;
  const bool bypass = auto_mode_state::summer_guard.apply(current == esphome::MODE_VENTILATION,
                                                         target == esphome::MODE_VENTILATION, eff_in, eff_out,
                                                         now, ended);
  if (ended) ESP_LOGI("auto_mode", "Sommer-Kühlung beendet: Temperatur nicht messbar -> WRG zum Nachmessen");
  return bypass ? esphome::MODE_VENTILATION : esphome::MODE_ECO_RECOVERY;
}

/**
 * @brief   Freshness window for room-wide fusion of peer data.
 * @details At least 5 min, extended to two heartbeats when the user configured
 *          a longer ESP-NOW sync interval, capped at the peer timeout.
 */
inline uint32_t fusion_max_age_ms() {
  auto *v = ventilation_ctrl;
  const uint32_t sync_ms = (v != nullptr) ? v->sync_interval_ms : 60000u;
  return ventosync::room::fusion_max_age_ms(sync_ms, PEER_TIMEOUT_MS);
}

/**
 * @brief   Determines the highest CO2 value in the room from all sources.
 *
 * @details Combines the local effective CO2 sensor with the CO2 readings
 *          every peer shares over ESP-NOW (`room_co2`, always the sender's
 *          OWN sensor — never re-broadcast). Peer values older than
 *          `ventosync::room::PEER_DATA_MAX_AGE_MS` (5 min) are ignored.
 *          Used by the Smart Climate Control coordinator so the worst air
 *          quality anywhere in the room decides about throttling/emergency.
 *
 * @param[in] now  Current millis() timestamp for peer staleness checks.
 *
 * @return  Highest CO2 in ppm, or NAN if no source is available.
 */
inline float get_room_max_co2(uint32_t now) {
  const float local = (effective_co2 != nullptr) ? effective_co2->state : NAN;
  auto *v = ventilation_ctrl;
  if (v == nullptr) return (!std::isnan(local) && local > 0.0f) ? local : NAN;
  return ventosync::room::room_max_co2(local, v->peers, now, fusion_max_age_ms());
}

/**
 * @brief   Aggregates PID demands with CO2 priority and room-wide CO2 fusion.
 *
 * @details CO2 demand always takes priority over humidity to ensure air quality.
 *          Hysteresis (Grab at 0.01 / Release at 0.005) ensures stable behavior
 *          near setpoints. Room-wide fusion: the result is the maximum of
 *          the local demand and the highest LOCAL-SENSOR demand broadcast by
 *          any fresh peer (CO2 and humidity, full PID incl. integral term).
 *          Only the local-sensor demand is broadcast (`local_pid_demand`),
 *          so a fused value can never be echoed back and latch the room at
 *          a high level (feedback loop fixed in 0.10.21).
 *
 * @param[in] now         Current millis() timestamp.
 * @param[in] eff_in_temp Effective indoor temperature (for absolute humidity).
 * @param[in] eff_out_temp Effective outdoor temperature (for absolute humidity).
 * @param[in] suppress_humidity  Smart Climate Control: ignore the humidity PID
 *                               (the AC dehumidifies; ventilation would import
 *                               humid outdoor air). CO2-only regulation.
 */
inline float calculate_combined_demand(uint32_t now, float eff_in_temp, float eff_out_temp,
                                       bool suppress_humidity = false) {
  auto *v = ventilation_ctrl;
  if (v == nullptr) return 0.0f;

  // Thresholds for hysteresis
  constexpr float CO2_GRAB_THRESHOLD   = 0.01f;  // CO2 takes exclusive control
  constexpr float CO2_RELEASE_THRESHOLD = 0.005f; // CO2 releases control to humidity

  float local_demand = NAN;

  // 1. CO2 Demand (always evaluated)
  float co2_demand = 0.0f;
  bool has_co2_data = false;
  if (co2_pid_result != nullptr) {
    const float co2_val = co2_pid_result->value();
    if (!std::isnan(co2_val)) {
      co2_demand = std::max(0.0f, co2_val);
      has_co2_data = true;
    }
  }

  // 2. Humidity Demand (always evaluated, but only used when CO2 is satisfied)
  //    Skipped entirely while Smart Climate Control throttles (CO2-only loop).
  float hum_demand = 0.0f;
  bool has_hum_data = false;
  if (!suppress_humidity && scd41_humidity != nullptr && outdoor_humidity != nullptr && humidity_pid_result != nullptr) {
    const float in_hum = scd41_humidity->state;
    const float out_hum = current_outdoor_humidity(now);
    const float hum_pid_val = humidity_pid_result->value();
    if (!std::isnan(in_hum) && !std::isnan(out_hum) && !std::isnan(hum_pid_val)) {
      has_hum_data = true;
      // Use absolute humidity (g/m³) for scientifically correct comparison.
      // Relative humidity alone is misleading: cold air at 90% rH holds far
      // less water than warm air at 50% rH.
      const float abs_in = calculate_absolute_humidity(in_hum, eff_in_temp);
      const float abs_out = calculate_absolute_humidity(out_hum, eff_out_temp);
      if (!std::isnan(abs_in) && !std::isnan(abs_out) && abs_out < abs_in) {
        hum_demand = std::max(0.0f, hum_pid_val);
      } else if (std::isnan(abs_in) || std::isnan(abs_out)) {
        // Temperature data unavailable — fall back to relative humidity comparison
        if (out_hum < in_hum) {
          hum_demand = std::max(0.0f, hum_pid_val);
        }
      }
    }
  }

  // 3. CO2 Priority Logic with Hysteresis
  if (v->co2_is_controlling) {
    // CO2 is currently in control — only release when demand drops below lower threshold
    if (co2_demand < CO2_RELEASE_THRESHOLD && has_co2_data) {
      v->co2_is_controlling = false;
      // Reset CO2 PID integral to prevent windup carryover after long high-CO2 periods
      if (pid_co2 != nullptr) pid_co2->reset_integral_term();
      ESP_LOGD("auto_mode", "CO2 demand released (%.3f < %.3f), humidity PID enabled (integral reset)", co2_demand, CO2_RELEASE_THRESHOLD);
    }
  } else {
    // CO2 is not in control — grab if demand exceeds upper threshold
    if (co2_demand >= CO2_GRAB_THRESHOLD) {
      v->co2_is_controlling = true;
      // Reset humidity PID integral so it starts fresh — its integral will
      // accumulate accurately from this point during CO2 control.
      if (pid_humidity != nullptr) pid_humidity->reset_integral_term();
      ESP_LOGD("auto_mode", "CO2 demand grabbed control (%.3f >= %.3f), humidity PID integral reset", co2_demand, CO2_GRAB_THRESHOLD);
    }
  }

  // 4. Select demand based on priority
  //    CO2 has priority for the hysteresis state machine (grab/release),
  //    but we always take the HIGHER of both demands to ensure humidity
  //    is never under-served while CO2 is controlling. Since max() can
  //    only increase demand, it cannot cause oscillation.
  if (v->co2_is_controlling) {
    // CO2 is the primary signal; humidity can boost above it if needed
    local_demand = has_hum_data ? std::max(co2_demand, hum_demand) : co2_demand;
  } else if (has_hum_data) {
    // CO2 is satisfied, use humidity demand
    local_demand = hum_demand;
  } else if (has_co2_data) {
    // Have CO2 data but no humidity data — use CO2 (even if near zero)
    local_demand = co2_demand;
  }
  // else: local_demand stays NAN → triggers "hold state" guard

  // 5. Broadcast ONLY the local-sensor demand (feedback-loop guard).
  //    Devices without their own sensors (nosensor / radar_only / NTConly)
  //    still get co2_pid_result == 0.0 from the PID (NaN input -> output 0),
  //    so gate on a real CO2 reading or valid humidity data and advertise
  //    NaN otherwise ("no data" instead of a misleading 0 %).
  const bool local_co2_valid = (effective_co2 != nullptr) && !std::isnan(effective_co2->state) &&
                               effective_co2->state > 0.0f;
  const bool has_local_sensor_data = local_co2_valid || has_hum_data;
  v->local_pid_demand = has_local_sensor_data ? local_demand : NAN;

  // 6. Room-wide demand fusion: adopt the highest local-sensor demand of any
  //    fresh peer (max age 5 min). Peers compute it with their full CO2 and
  //    humidity PIDs (integral term, hysteresis, enthalpy guard), so a Master
  //    without sensors regulates the room exactly like the sensor device.
  //    Smart Climate Control is consistent room-wide (switch + AC state are
  //    shared), so throttled peers broadcast a CO2-only demand as well.
  float effective_demand = local_demand;
  const float peer_demand = ventosync::room::room_max_peer_demand(v->peers, now, fusion_max_age_ms());
  if (!std::isnan(peer_demand)) {
    // Only meaningful when both sides measure — a device without sensors
    // naturally deviates from the room demand.
    if (has_local_sensor_data && !std::isnan(effective_demand) && peer_demand > effective_demand + 0.5f) {
      ESP_LOGW("auto_mode", "Large peer demand deviation: peer=%.2f local=%.2f — check peer sensor health",
               peer_demand, effective_demand);
    }
    if (std::isnan(effective_demand) || peer_demand > effective_demand + 0.05f) {
      ESP_LOGI("auto_mode", "Adopting higher peer demand: %.2f (Local: %.2f)", peer_demand, effective_demand);
    }
    effective_demand = ventosync::room::max_valid(effective_demand, peer_demand);
  }

  if (!std::isnan(effective_demand)) {
    return std::clamp(effective_demand, 0.0f, 1.0f);
  }

  return NAN;
}

// =========================================================
// SECTION: Smart Climate Control (HVAC Coordination) glue
// Decision logic lives in components/ventilation_logic/hvac_coordinator.h.
// =========================================================

/**
 * @brief   Determines whether ventilation can physically dry the room.
 *
 * @details Uses the room-wide wettest spot (highest rH of the local SCD41 and
 *          all fresh peers' `room_humidity`), so the mold guard also works on
 *          devices without a humidity sensor. Compares absolute humidity
 *          (g/m³) indoors vs. outdoors using the same Magnus-based conversion
 *          as the humidity PID path, with the temperature measured at the
 *          same spot. Falls back to a relative comparison when temperatures
 *          are unavailable.
 *
 * @param[in]  now           Current millis() for peer staleness checks.
 * @param[in]  eff_in_temp   Effective indoor temperature (local source).
 * @param[in]  eff_out_temp  Effective outdoor temperature.
 * @param[out] indoor_rh     Room-wide indoor relative humidity (NaN if unavailable).
 * @param[out] rh_from_peer  True if `indoor_rh` was reported by a peer.
 *
 * @return  true if outdoor air is drier than indoor air.
 */
inline bool ventilation_can_dry(uint32_t now, float eff_in_temp, float eff_out_temp,
                                float &indoor_rh, bool &rh_from_peer) {
  indoor_rh = NAN;
  rh_from_peer = false;
  const float local_rh = (scd41_humidity != nullptr) ? scd41_humidity->state : NAN;
  auto *v = ventilation_ctrl;
  ventosync::room::HumiditySource src;
  if (v != nullptr) {
    src = ventosync::room::room_max_humidity(local_rh, eff_in_temp, v->peers, now, fusion_max_age_ms());
  } else if (!std::isnan(local_rh)) {
    src.rh_percent = local_rh;
    src.temp_c = eff_in_temp;
  }
  if (std::isnan(src.rh_percent)) return false;
  indoor_rh = src.rh_percent;
  rh_from_peer = src.from_peer;

  const float out_hum = current_outdoor_humidity(now);
  if (std::isnan(out_hum)) return false;

  const float in_temp = std::isnan(src.temp_c) ? eff_in_temp : src.temp_c;
  const float abs_in = calculate_absolute_humidity(src.rh_percent, in_temp);
  const float abs_out = calculate_absolute_humidity(out_hum, eff_out_temp);
  if (!std::isnan(abs_in) && !std::isnan(abs_out)) return abs_out < abs_in;
  return out_hum < src.rh_percent; // Temperature unavailable — relative fallback
}

/**
 * @brief   Fills the AC-state part of the coordinator inputs.
 *
 * @details Local: the state Home Assistant pushed to this device via the API
 *          action `set_ac_active` (with age for expiry). Peers: any fresh peer
 *          that reports its own HA AC state as active (ESP-NOW v10 flag).
 */
inline void fill_ac_inputs(ventosync::hvac::Inputs &in, uint32_t now) {
  in.ha_connected = ha_api_connected();
  in.ac_has_state = hvac_state::ac_has_state;
  in.ac_reported_active = hvac_state::ac_reported;
  in.ac_state_age_ms = hvac_state::ac_has_state ? (now - hvac_state::ac_update_ms) : UINT32_MAX;
  auto *v = ventilation_ctrl;
  in.peer_ac_active = (v != nullptr) &&
                      ventosync::room::any_fresh_peer_ac_active(v->peers, now, fusion_max_age_ms());
}

/// @brief True while the room-wide switch "NOx-Stoßlüftung" is on.
inline bool nox_boost_switch_on() {
  return nox_boost_enabled_val != nullptr && nox_boost_enabled_val->value();
}

/**
 * @brief   Room-wide NOx boost: own detector OR any fresh peer reporting its own.
 *
 * @param[in]  now        Current millis().
 * @param[out] strong     A boosting device reports a strong event (index >= 150).
 * @param[out] from_peer  The boost comes only from other devices of the room.
 * @return  true while the room boosts (switch on; Smart-Automatik is checked by the caller).
 */
inline bool room_nox_active(uint32_t now, bool &strong, bool &from_peer) {
  strong = false;
  from_peer = false;
  auto *v = ventilation_ctrl;
  if (v == nullptr || !nox_boost_switch_on()) return false;
  const uint32_t age = fusion_max_age_ms();
  const bool peer = ventosync::room::any_fresh_peer(v->peers, now, [](const auto &p) { return p.nox_active; }, age);
  const bool peer_strong =
      ventosync::room::any_fresh_peer(v->peers, now, [](const auto &p) { return p.nox_active && p.nox_strong; }, age);
  strong = v->nox_local_strong || peer_strong;
  from_peer = peer && !v->nox_local_active;
  return v->nox_local_active || peer;
}

/// @brief Fires the HA event "Lüftung Ereignis" (no-op without the entity).
inline void fire_ventilation_event(const char *event_type) {
  if (lueftung_ereignis == nullptr) return;
  lueftung_ereignis->trigger(event_type);
  ESP_LOGI("auto_status", "HA event: %s", event_type);
}

/**
 * @brief   Runs this device's own NOx boost detector (nox_boost.h).
 *
 * @details Only the sgp41 variants register a NOx index (nox_state); on all
 *          others the input stays NaN and the detector never triggers. The
 *          outdoor-source test needs to know when THIS device blows outdoor
 *          air in: fan running, direction intake, ramp mostly done, not paused
 *          by the window guard. Aborts fire an HA event; the own flags are
 *          broadcast right away on change (never the room-wide OR).
 */
inline void update_nox_detector(uint32_t now) {
  auto *v = ventilation_ctrl;
  if (v == nullptr) return;
  ventosync::nox::Inputs in;
  in.now_ms = now;
  in.enabled = nox_boost_switch_on() && auto_mode_active != nullptr && auto_mode_active->value();
  in.nox_index = (nox_state::nox_index != nullptr)
      ? sensor_value_or_nan(nox_state::sensor_component, nox_state::nox_index->state, nox_state::last_ok_ms)
      : NAN;
  const esphome::HardwareState hw = v->state_machine.get_target_state(now);
  in.intake = hw.fan_enabled && hw.direction_in && hw.ramp_factor > 0.5f && !v->is_window_guard_pausing();
  in.threshold = nox_state::threshold;

  const ventosync::nox::Event ev = nox_state::detector.update(in);
  if (ev != ventosync::nox::Event::NONE) {
    ESP_LOGI("nox", "%s (Index %.0f, Schwelle %.0f)", ventosync::nox::event_label(ev), in.nox_index,
             ventosync::nox::clamp_threshold(in.threshold));
  }
  if (ev == ventosync::nox::Event::ABORTED_OUTDOOR) fire_ventilation_event("nox_abbruch_aussenluft");
  if (ev == ventosync::nox::Event::ABORTED_MAX_DURATION) fire_ventilation_event("nox_abbruch_max_dauer");

  const bool active = nox_state::detector.active();
  const bool strong = nox_state::detector.strong();
  if (active != v->nox_local_active || strong != v->nox_local_strong) {
    v->nox_local_active = active;
    v->nox_local_strong = strong;
    v->pending_broadcast = true; // MSG_SYNC: peers only refresh their PeerState
  }
}

/// @brief Value of a CO2 intensive ventilation setting (its default before the global is bound).
inline int co2_boost_setting(esphome::globals::RestoringGlobalsComponent<int> *g, int fallback) {
  return g != nullptr ? g->value() : fallback;
}

/// @brief True if another device of the room reports its own CO2 intensive ventilation.
inline bool peer_co2_boost(uint32_t now) {
  auto *v = ventilation_ctrl;
  return v != nullptr && ventosync::room::any_fresh_peer(
      v->peers, now, [](const auto &p) { return p.co2_boost; }, fusion_max_age_ms());
}

/**
 * @brief   Runs this device's own CO2 intensive ventilation detector (co2_boost.h).
 *
 * @details Fed with this device's OWN CO2 reading, so a device without a
 *          sensor never starts it. The result is broadcast at once on a
 *          change; evaluate_auto_mode() applies the room-wide OR.
 */
inline void update_co2_boost_detector(uint32_t now) {
  auto *v = ventilation_ctrl;
  if (v == nullptr) return;
  namespace cb = ventosync::co2_boost;
  cb::Inputs in;
  in.now_ms = now;
  in.automatic = is_system_ready();
  in.level_override = v->level_override.active(now);
  in.heat_recovery_locked = hvac_state::last_decision.lock_eco_mode;
  in.window_paused = v->is_window_guard_pausing();
  if (in.automatic) {
    in.high_level = cb::is_high_level(fan_intensity_level->value(), automatik_min_fan_level->value(),
                                      automatik_max_fan_level->value());
  }
  in.peer_active = peer_co2_boost(now);
  const float co2 = (effective_co2 != nullptr) ? effective_co2->state : NAN;
  in.co2_ppm = co2 > 0.0f ? co2 : NAN;
  in.start_ppm = co2_boost_setting(co2_boost_start_val, cb::DEFAULT_START_PPM);
  in.target_ppm = co2_boost_setting(co2_boost_target_val, cb::DEFAULT_TARGET_PPM);
  in.max_duration_min = co2_boost_setting(co2_boost_duration_val, cb::DEFAULT_MAX_DURATION_MIN);

  const cb::Event ev = co2_boost_state::detector.update(in);
  if (ev == cb::Event::NONE) return;
  ESP_LOGI("co2_boost", "CO2-Intensivlüftung %s (CO2 %.0f ppm)", cb::event_label(ev), co2);
  v->co2_boost_local = co2_boost_state::detector.active();
  // The integral of the bad air before would keep a high level for hours.
  if (ev == cb::Event::TARGET_REACHED && pid_co2 != nullptr) pid_co2->reset_integral_term();
  v->pending_broadcast = true;  // MSG_SYNC: peers only refresh their PeerState
}

/**
 * @brief   Refreshes the room flags this device broadcasts to its peers.
 *
 * @details AC state (`set_ac_active`) and window state (`set_window_open`)
 *          as pushed by Home Assistant to THIS device, plus the own radar
 *          presence (held 30 s) — only local inputs are broadcast (never the
 *          room-wide OR), so the flags cannot latch
 *          between devices. Both expire (HA re-sends every 5 min) and read
 *          as false while the API link is down. Called every 10 s regardless
 *          of the operating mode and on every HA push; a change triggers an
 *          immediate ESP-NOW broadcast so peers react without waiting for the
 *          next heartbeat.
 */
inline void refresh_local_room_flags(uint32_t now) {
  auto *v = ventilation_ctrl;
  if (v == nullptr) return;
  ventosync::hvac::Inputs in;
  fill_ac_inputs(in, now);
  const bool ac = ventosync::hvac::local_ac_active(in);
  const bool window = window_state::pushed.active(now, in.ha_connected);
  // Own radar presence (LD2450; mock = false), held 30 s against flicker.
  const bool raw_presence = (radar_presence != nullptr) && radar_presence->has_state() && radar_presence->state;
  const bool presence = presence_state::hold.update(raw_presence, now);
  if (ac != v->hvac_local_ac_active || window != v->window_local_open || presence != v->presence_local) {
    v->hvac_local_ac_active = ac;
    v->window_local_open = window;
    v->presence_local = presence;
    v->pending_broadcast = true; // MSG_SYNC: peers only refresh their PeerState
  }
  update_nox_detector(now);
  update_co2_boost_detector(now);
}

/**
 * @brief   Collects all HVAC coordination inputs and runs the coordinator.
 *
 * @param[in] now       Current millis().
 * @param[in] eff_in    Effective indoor temperature (for the mold guard).
 * @param[in] eff_out   Effective outdoor temperature (for the mold guard).
 *
 * @return  Decision to apply in evaluate_auto_mode().
 */
inline ventosync::hvac::Decision evaluate_hvac_coordination(uint32_t now, float eff_in, float eff_out) {
  ventosync::hvac::Inputs in;
  in.now_ms = now;
  in.enabled = (hvac_enabled_val != nullptr) && hvac_enabled_val->value(); // room-wide switch
  fill_ac_inputs(in, now);

  // CO2: room-wide maximum (local sensor + all fresh peers, max age 5 min),
  // so the coordinator sees the worst-case air quality in the room.
  const float local_co2 = (effective_co2 != nullptr) ? effective_co2->state : NAN;
  in.co2_ppm = get_room_max_co2(now);
  const bool co2_from_peer = !std::isnan(in.co2_ppm) && (std::isnan(local_co2) || in.co2_ppm > local_co2);

  // Humidity (mold guard): room-wide wettest spot, local or peer.
  float indoor_rh = NAN;
  bool rh_from_peer = false;
  in.ventilation_can_dry = ventilation_can_dry(now, eff_in, eff_out, indoor_rh, rh_from_peer);
  in.indoor_rh_percent = indoor_rh;

  // Room-wide thresholds (globals mirrored by the sliders and synced over ESP-NOW)
  in.co2_threshold_ppm = (hvac_co2_threshold_val != nullptr)
      ? static_cast<float>(hvac_co2_threshold_val->value()) : ventosync::hvac::DEFAULT_CO2_THRESHOLD_PPM;
  in.emergency_co2_ppm = (hvac_emergency_co2_val != nullptr)
      ? static_cast<float>(hvac_emergency_co2_val->value()) : ventosync::hvac::DEFAULT_EMERGENCY_CO2_PPM;
  in.max_fan_level = (hvac_max_fan_level_val != nullptr)
      ? hvac_max_fan_level_val->value() : ventosync::hvac::DEFAULT_MAX_FAN_LEVEL;

  ventosync::hvac::Decision d = hvac_state::coordinator.evaluate(in);

  if (d.state != hvac_state::last_decision.state) {
    ESP_LOGI("hvac", "Klima-Koordination: %s -> %s (AC=%d, CO2=%.0f ppm%s, rH=%.0f%%%s)",
             ventosync::hvac::state_label(hvac_state::last_decision.state),
             ventosync::hvac::state_label(d.state),
             d.ac_active ? 1 : 0, in.co2_ppm, co2_from_peer ? " via Peer" : "",
             in.indoor_rh_percent, rh_from_peer ? " via Peer" : "");
  }
  hvac_state::last_decision = d;
  return d;
}

/**
 * @brief   Re-asserts the CO2 PID setpoint (idempotent).
 *
 * @details The HA slider, ESP-NOW config sync and Smart Climate Control all
 *          write the PID target. This helper makes the coordinator's choice
 *          win on every evaluation cycle and resets the integral term on a
 *          real setpoint change to avoid windup carry-over.
 *
 * @param[in] desired  Target CO2 concentration in ppm.
 */
inline void apply_co2_setpoint(float desired) {
  if (pid_co2 == nullptr || std::isnan(desired)) return;
  if (pid_co2->target_temperature == desired) return;
  ESP_LOGI("hvac", "CO2 PID setpoint %.0f -> %.0f ppm", pid_co2->target_temperature, desired);
  auto call = pid_co2->make_call();
  call.set_target_temperature(desired);
  call.perform();
  pid_co2->reset_integral_term();
}

/**
 * @brief   Health emergency that lets the automatic raise the level above a
 *          user override.
 *
 * @details Updates the override's own CO2 guard (room-wide max CO2, latched at
 *          the `hvac_emergency_co2` slider, released at the normal CO2
 *          setpoint) — so it also works without Smart Climate Control — and
 *          ORs the coordinator's CO2 emergency and mold guard.
 *
 * @param[in] now   Current millis().
 * @param[in] hvac  Decision of the current evaluation cycle.
 */
inline bool override_emergency(uint32_t now, const ventosync::hvac::Decision &hvac) {
  const float on_ppm = (hvac_emergency_co2_val != nullptr)
      ? static_cast<float>(hvac_emergency_co2_val->value()) : ventosync::hvac::DEFAULT_EMERGENCY_CO2_PPM;
  const float off_ppm = (auto_co2_threshold_val != nullptr)
      ? static_cast<float>(auto_co2_threshold_val->value())
                                        : static_cast<float>(ventosync::defaults::AUTO_CO2_THRESHOLD_PPM);
  const bool co2 = override_state::co2_guard.update(get_room_max_co2(now), on_ppm, off_ppm);
  return co2 || hvac.state == ventosync::hvac::State::EMERGENCY_CO2 ||
         hvac.state == ventosync::hvac::State::EMERGENCY_HUMIDITY;
}

/**
 * @brief   Maximum level of the "Nachtbetrieb" right now.
 *
 * @details Local time of the device clock (Home Assistant or internet). A
 *          clock that was never set means no night.
 * @param[in]  now     Current millis().
 * @param[out] lifted  Very high CO2 in the room lifts the limit.
 * @return  The level, 0 = switched off or not night.
 */
inline int night_max_level(uint32_t now, bool &lifted) {
  lifted = false;
  bool night = false;
  if (night_enabled_val != nullptr && night_enabled_val->value() && night_level_val != nullptr &&
      night_start_val != nullptr && night_end_val != nullptr && sntp_time != nullptr) {
    const auto clock = sntp_time->now();
    night = clock.is_valid() && ventosync::night::is_night(clock.hour * 60 + clock.minute, night_start_val->value(),
                                                           night_end_val->value());
  }
  if (night != auto_mode_state::last_night) {
    ESP_LOGI("auto_mode", "Nachtbetrieb %s", night ? "aktiv" : "beendet");
    auto_mode_state::last_night = night;
  }
  if (!night) {
    auto_mode_state::night_co2_guard.latched = false;
    return 0;
  }
  lifted = auto_mode_state::night_co2_guard.update(get_room_max_co2(now), ventosync::night::CO2_LIFT_PPM,
                                                   ventosync::night::CO2_RELEASE_PPM);
  return ventosync::settings::NIGHT_LEVEL.clamp(night_level_val->value());
}

/**
 * @brief   Publishes the override remaining time now (HA, web dashboard)
 *          instead of waiting for the sensor's 30 s update interval.
 */
inline void publish_override_remaining() {
  if (auto_override_remaining != nullptr) auto_override_remaining->update();
}

/**
 * @brief   Applies the active level override to the fan right away.
 *
 * @details Used when the override starts (button) or is adopted from a peer,
 *          so the fan reacts without waiting for the next 10 s evaluation.
 *          Uses the last coordinator decision and CO2 guard state; the next
 *          evaluate_auto_mode() re-checks both.
 */
inline void apply_override_level(uint32_t now) {
  auto *v = ventilation_ctrl;
  if (v == nullptr || !v->level_override.active(now) || fan_intensity_level == nullptr ||
      fan_intensity_display == nullptr || fan_speed_update == nullptr) return;
  const auto &d = hvac_state::last_decision;
  bool nox_strong = false, nox_from_peer = false;
  const bool nox = room_nox_active(now, nox_strong, nox_from_peer);
  const bool emergency = override_state::co2_guard.latched || nox ||
                         d.state == ventosync::hvac::State::EMERGENCY_CO2 ||
                         d.state == ventosync::hvac::State::EMERGENCY_HUMIDITY;
  const int current = static_cast<int>(fan_intensity_level->value());
  const int level = ventosync::auto_override::resolve_level(
      v->level_override.level, current, d.restrict_levels, d.min_level, d.max_level, emergency);
  if (level == current) return;
  fan_intensity_level->value() = level;
  fan_intensity_display->publish_state(level);
  v->set_fan_intensity(static_cast<uint8_t>(level), false);
  fan_speed_update->execute();
}

/**
 * @brief   Ends an elapsed override, or any override outside Smart-Automatik.
 *
 * @details Every device counts down on its own clock (re-aligned by the
 *          Master heartbeat), so the room expires together without a packet.
 *          The automatic then ramps from the override level (±1 per cycle).
 */
inline void tick_level_override(uint32_t now) {
  auto *v = ventilation_ctrl;
  if (v == nullptr || v->level_override.level == 0) return;
  if (auto_mode_active == nullptr || !auto_mode_active->value()) {
    auto_override_clear("Smart-Automatik verlassen");
    return;
  }
  if (v->level_override.expire(now)) {
    override_state::co2_guard.latched = false;
    ESP_LOGI("auto_mode", "Level override expired -> Smart-Automatik regelt wieder");
    if (update_leds != nullptr) update_leds->execute();
    publish_override_remaining();
  }
}

} // namespace auto_mode

/**
 * @brief   Starts the room-wide level override (Level button in Smart-Automatik).
 *
 * @details Holds `level` for the configured duration (room-wide setting
 *          `auto_override_duration_val`, 30–300 min, default 60) instead of
 *          letting the automatic pull the fan back. A new press restarts the
 *          countdown. The caller sends MSG_STATE (sync_settings_to_peers()),
 *          which carries the override to the room. The applied level may be
 *          lower than `level` while Smart Climate Control caps the room.
 *
 * @param[in] level  Requested fan level (1–10).
 */
inline void auto_override_start(int level) {
  auto *v = ventilation_ctrl;
  if (v == nullptr || auto_mode_active == nullptr || !auto_mode_active->value()) return;
  const uint32_t now = millis();
  const int minutes = (auto_override_duration_val != nullptr)
      ? auto_override_duration_val->value() : ventosync::auto_override::DEFAULT_DURATION_MIN;
  const uint32_t duration_ms = ventosync::auto_override::duration_ms_from_min(minutes);
  if (!v->level_override.start(level, now, duration_ms)) return;
  ESP_LOGI("auto_mode", "Level override: Stufe %d fuer %u min (raumweit)", level,
           static_cast<unsigned>(duration_ms / 60000u));
  auto_mode::apply_override_level(now);
  if (update_leds != nullptr) update_leds->execute();
  auto_mode::publish_override_remaining();
}

/**
 * @brief   Adopts the room's level override from a peer packet.
 *
 * @details Called for MSG_STATE (any device), the Master heartbeat and the
 *          boot status response, after the mode has been synced. Only
 *          MSG_STATE (an explicit interaction) can end an override; a
 *          heartbeat or status response only starts / re-aligns it, so a
 *          rebooted device cannot cancel the room's override. Outside
 *          Smart-Automatik the override is dropped. The countdown is never
 *          restarted by an adoption.
 */
inline void auto_override_adopt(const esphome::VentilationPacket *pkt) {
  auto *v = ventilation_ctrl;
  if (v == nullptr || pkt == nullptr) return;
  if (auto_mode_active == nullptr || !auto_mode_active->value()) {
    auto_override_clear("Smart-Automatik verlassen");
    return;
  }
  const uint32_t now = millis();
  const bool allow_cancel = (pkt->msg_type == esphome::MSG_STATE);
  if (!v->level_override.adopt(pkt->auto_override_level, pkt->auto_override_remaining_s, now,
                               allow_cancel)) return;
  if (v->level_override.active(now)) {
    ESP_LOGI("auto_mode", "Level override from device %d: Stufe %d, %u min left", pkt->device_id,
             v->level_override.level, static_cast<unsigned>((v->level_override.remaining_ms(now) + 59999u) / 60000u));
    auto_mode::apply_override_level(now);
  } else {
    override_state::co2_guard.latched = false;
    ESP_LOGI("auto_mode", "Level override ended by device %d", pkt->device_id);
  }
  if (update_leds != nullptr) update_leds->execute();
  auto_mode::publish_override_remaining();
}

/**
 * @brief   Ends the level override (mode change or leaving Smart-Automatik).
 *
 * @param[in] reason  Log text.
 */
inline void auto_override_clear(const char *reason) {
  auto *v = ventilation_ctrl;
  if (v == nullptr || v->level_override.level == 0) return;
  v->level_override.end(millis());
  override_state::co2_guard.latched = false;
  ESP_LOGI("auto_mode", "Level override ended (%s)", reason);
  if (update_leds != nullptr) update_leds->execute();
  auto_mode::publish_override_remaining();
}

/**
 * @brief   Ends this device's own CO2 intensive ventilation (mode change by the user).
 *
 * @details Called at the change itself: the detector runs every 10 s and would
 *          miss a mode that was left and selected again in between.
 */
inline void co2_boost_abort() {
  if (!co2_boost_state::detector.abort(millis())) return;
  ESP_LOGI("co2_boost", "CO2-Intensivlüftung beendet: Moduswechsel");
  if (ventilation_ctrl != nullptr) ventilation_ctrl->co2_boost_local = false;
}

/**
 * @brief   Main entry point for the Smart-Automatik logic.
 *
 * @details Periodically evaluates climate state, syncs with peers, and updates 
 *          the local fan intensity. Implements the "Master Authority" rule:
 *          Slaves follow the Master's (ID=1) discrete intensity level to 
 *          ensure perfectly synchronized across the room.
 *
 * @param[in] force  If true, bypasses the 2s evaluation rate-limit.
 */
inline void evaluate_auto_mode(bool force) {
  // Room flags for peers (AC, window) must stay current in every mode.
  auto_mode::refresh_local_room_flags(millis());
  // Level override: expiry, and dropped outside Smart-Automatik.
  auto_mode::tick_level_override(millis());
  auto_mode::ha_inputs_fresh(millis());
  auto_mode::reset_pid_after_sensor_gap(effective_co2, true, pid_co2, co2_pid_result, auto_mode_state::pid_co2_input);
  auto_mode::reset_pid_after_sensor_gap(scd41_humidity, !std::isnan(auto_mode::current_outdoor_humidity(millis())), pid_humidity,
                                        humidity_pid_result, auto_mode_state::pid_humidity_input);

  if (!auto_mode::is_system_ready()) {
    // Not regulating: never advertise a frozen demand to the room.
    if (ventilation_ctrl != nullptr) {
      ventilation_ctrl->local_pid_demand = NAN;
      ventilation_ctrl->auto_room_co2 = NAN;
      ventilation_ctrl->auto_room_rh = NAN;
    }
    co2_boost_state::room_active = false;
    return;
  }

  auto *v = ventilation_ctrl;
  // v is guaranteed non-null by is_system_ready()
  const uint32_t now = millis();

  // Rate-limiting: Prevent multiple calls (e.g., from timer + network handler) 
  // from bypassing ramping limits.
  if (!force && now - auto_mode_state::last_eval_ms < 2000) return; // Allow max once per 2 seconds
  auto_mode_state::last_eval_ms = now;

  // 1. Snapshot common states to avoid race conditions during evaluation
  esphome::VentilationMode current_mode = v->state_machine.current_mode;
  int current_level = static_cast<int>(fan_intensity_level->value());

  // 2. Climate Sensor Fusion
  float eff_in = NAN, eff_out = NAN;
  auto_mode::get_effective_temperatures(now, eff_in, eff_out, current_mode);

  // 2b. Smart Climate Control (HVAC Coordination) — modifier on the auto logic
  const ventosync::hvac::Decision hvac = auto_mode::evaluate_hvac_coordination(now, eff_in, eff_out);

  // Re-assert the CO2 PID setpoint: relaxed target while throttled, otherwise
  // the user's normal threshold (also repairs slider / peer-sync overwrites).
  {
    const float normal_setpoint = (auto_co2_threshold_val != nullptr)
        ? static_cast<float>(auto_co2_threshold_val->value())
                                        : static_cast<float>(ventosync::defaults::AUTO_CO2_THRESHOLD_PPM);
    auto_mode::apply_co2_setpoint(hvac.relaxed_co2_setpoint ? hvac.co2_setpoint : normal_setpoint);
  }

  // Humidity PID kept running while suppressed — clear its integral on release
  if (hvac_state::prev_suppress_humidity && !hvac.suppress_humidity && pid_humidity != nullptr) {
    pid_humidity->reset_integral_term();
    ESP_LOGD("hvac", "Humidity PID re-enabled (integral reset)");
  }
  hvac_state::prev_suppress_humidity = hvac.suppress_humidity;

  // 3. Mode Management (Summer Cooling) — heat recovery enforced while AC active
  //    The Master decides for the room; a slave takes its mode over (auto_level.h
  //    master_mode()) and only decides itself without a reachable Master.
  //    CO2 intensive ventilation: one-way like the bypass, with priority over
  //    heat recovery. A level override or a running AC ends it on every device
  //    at once, before the sensor device has reported the end.
  const bool was_boosting = co2_boost_state::room_active;
  const bool co2_boost = !v->level_override.active(now) && !hvac.lock_eco_mode &&
                         (v->co2_boost_local || auto_mode::peer_co2_boost(now));
  co2_boost_state::room_active = co2_boost;
  if (co2_boost != was_boosting) {
    ESP_LOGI("auto_mode", "CO2-Intensivlüftung %s", co2_boost ? "aktiv -> Durchlüften" : "beendet");
  }
  esphome::VentilationMode target_mode;
  const std::optional<uint8_t> master_mode = is_master() ? std::nullopt : ventosync::auto_level::master_mode(
      v->peers, now, PEER_TIMEOUT_MS, MASTER_DEVICE_ID, MODE_INDEX_AUTO);
  if (master_mode.has_value()) {
    target_mode = (*master_mode == esphome::MODE_VENTILATION) ? esphome::MODE_VENTILATION : esphome::MODE_ECO_RECOVERY;
  } else {
    // The bypass keeps its own state (hysteresis) while the CO2 boost runs.
    const bool bypass = was_boosting ? auto_mode_state::summer_bypass : current_mode == esphome::MODE_VENTILATION;
    const esphome::VentilationMode bypass_mode = bypass ? esphome::MODE_VENTILATION : esphome::MODE_ECO_RECOVERY;
    target_mode = auto_mode::determine_auto_operating_mode(eff_in, eff_out, bypass_mode, hvac.lock_eco_mode);
    target_mode = auto_mode::guard_summer_bypass(bypass_mode, target_mode, eff_in, eff_out, now);
  }

  // Frost protection: never cool with frosty outdoor air (one-way operation).
  if (target_mode == esphome::MODE_VENTILATION && !master_mode.has_value() && frost_state::guard.cold()) {
    if (current_mode == target_mode) ESP_LOGI("auto_mode", "Sommer-Kühlung beendet: Frostschutz");
    target_mode = esphome::MODE_ECO_RECOVERY;
  }
  if (!master_mode.has_value()) {
    auto_mode_state::summer_bypass = target_mode == esphome::MODE_VENTILATION;
    // In the cold the frost protection swaps the directions (frost_helpers.h).
    if (co2_boost) target_mode = esphome::MODE_VENTILATION;
  }

  if (current_mode != target_mode) {
    v->set_mode(target_mode);
    current_mode = target_mode; // Update local snapshot for correct demand mapping
  }

  // 4. Air Quality Power Management
  //    (Radar presence only offsets the manual modes, see room_presence_detected().)
  float demand = auto_mode::calculate_combined_demand(now, eff_in, eff_out, hvac.suppress_humidity);

  // Guard: After switching into Smart-Automatik the PID outputs are stale for
  // a few cycles (the PID controller's proportional term immediately overwrites
  // the reset-to-zero values set in system_lifecycle.h). Hold the fan at
  // min_level until the first genuine sensor cycle has completed
  // (MODE_SWITCH_HOLDOFF_MS = 1.5 CO2 PID cycles at the SCD4x's ~5-30 s rate).
  auto &mode_switch_holdoff = auto_mode_state::mode_switch_holdoff;
  if (force) {
    // evaluate_auto_mode(true) is called from system_lifecycle on mode switch
    mode_switch_holdoff.arm(now);
    ESP_LOGD("auto_mode", "Mode-switch holdoff armed for %u ms", static_cast<unsigned>(MODE_SWITCH_HOLDOFF_MS));
  }
  if (mode_switch_holdoff.active(now, MODE_SWITCH_HOLDOFF_MS)) {
    demand = 0.0f;
    // The room fuses the MAXIMUM of all peer demands, so the distrusted PID
    // output must not be broadcast either: otherwise this device holds at the
    // minimum while every peer ramps up on its transient spike. NaN = "no
    // data", which room_max_peer_demand() skips (peers keep their own value).
    v->local_pid_demand = NAN;
  }

  // 4b. NOx boost (gas hob, fireplace; room-wide switch, SGP41 devices):
  //     full demand -> the automatic ramps to its maximum level. A strong
  //     event (index >= 150) also lifts the Smart Climate Control cap.
  bool nox_strong = false, nox_from_peer = false;
  const bool nox_active = auto_mode::room_nox_active(now, nox_strong, nox_from_peer);
  const ventosync::auto_level::Window window = ventosync::auto_level::level_window(
      automatik_min_fan_level->value(), automatik_max_fan_level->value(), hvac.restrict_levels, hvac.min_level,
      hvac.max_level, nox_active, nox_strong);

  // 4c. Nachtbetrieb: quiet hours, lifted by very high CO2
  bool night_lifted = false;
  const int night_max = auto_mode::night_max_level(now, night_lifted);

  // Fresh Master level (slaves only, maximum staleness PEER_TIMEOUT_MS)
  std::optional<int> master_level;
  if (!is_master()) {
    master_level = ventosync::auto_level::master_level(v->peers, now, PEER_TIMEOUT_MS, MASTER_DEVICE_ID);
  }

  // Snapshot for the "Automatik-Status" text (completed live in update_auto_status()).
  {
    auto &st = auto_status_state::last;
    st.demand = demand;
    st.co2_controlling = v->co2_is_controlling;
    st.room_co2 = auto_mode::get_room_max_co2(now);
    st.co2_setpoint = hvac.relaxed_co2_setpoint ? hvac.co2_setpoint
        : (auto_co2_threshold_val != nullptr ? static_cast<float>(auto_co2_threshold_val->value()) : NAN);
    const float local_rh = (scd41_humidity != nullptr) ? scd41_humidity->state : NAN;
    st.room_rh = ventosync::room::room_max_humidity(local_rh, eff_in, v->peers, now,
                                                    auto_mode::fusion_max_age_ms()).rh_percent;
    st.rh_setpoint = (auto_humidity_threshold_val != nullptr)
        ? static_cast<float>(auto_humidity_threshold_val->value()) : NAN;
    v->auto_room_co2 = st.room_co2;  // for the dashboard
    v->auto_room_rh = st.room_rh;
    st.nox_active = nox_active;
    st.nox_strong = nox_strong;
    st.nox_from_peer = nox_from_peer;
    st.co2_boost = co2_boost;
    st.co2_boost_target = auto_mode::co2_boost_setting(co2_boost_target_val, ventosync::co2_boost::DEFAULT_TARGET_PPM);
    st.emergency_humidity = hvac.state == ventosync::hvac::State::EMERGENCY_HUMIDITY;
    st.emergency_co2 = hvac.state == ventosync::hvac::State::EMERGENCY_CO2 ||
                       (v->level_override.active(now) && override_state::co2_guard.latched);
    st.ac_cap = window.ac_cap &&
                !ventosync::auto_level::master_lifts_cap(master_level, window.ac_cap, window.max_level);
    st.ac_max_level = hvac.max_level;
    st.night_max_level = night_max;
    st.night_lifted = night_lifted;
    auto_status_state::has_demand_snapshot = true;
  }

  if (nox_active != auto_mode_state::last_nox_active) {
    ESP_LOGI("auto_mode", "NOx-Stoßlüftung %s%s", nox_active ? "aktiv -> Bedarf 100 %" : "beendet",
             (nox_active && nox_from_peer) ? " (anderes Gerät)" : "");
    auto_mode_state::last_nox_active = nox_active;
  }

  // No demand data (all sensors offline / unstable, no NOx or CO2 boost): hold the
  // last level (at night it is still lowered to the night's maximum). Checked before
  // override_emergency(), which updates the override's CO2 guard only in a
  // regulating evaluation.
  if (!nox_active && !co2_boost && std::isnan(demand) && (night_max == 0 || v->level_override.active(now))) {
    ESP_LOGV("auto_mode", "Demand is NAN, skipping update to hold last state.");
    return;
  }

  // 5. Level decision (auto_level.h, pure + unit-tested): window, Master
  //    following (slaves only — maximum staleness PEER_TIMEOUT_MS), demand
  //    mapping with hysteresis, level override (Level button, room-wide,
  //    30-300 min; the AC cap clamps it, a health emergency lets the
  //    automatic go higher), soft ramp (±1 per 10 s, ±2 after a mode change).
  ventosync::auto_level::Inputs in;
  in.demand = demand;
  in.nox_active = nox_active;
  in.nox_strong = nox_strong;
  in.co2_boost = co2_boost;
  in.hvac_restrict = hvac.restrict_levels;
  in.hvac_min = hvac.min_level;
  in.hvac_max = hvac.max_level;
  in.user_min = automatik_min_fan_level->value();
  in.user_max = automatik_max_fan_level->value();
  in.night_max = night_lifted ? 0 : night_max;
  in.current_level = current_level;
  in.mode = static_cast<uint8_t>(current_mode);
  in.master_level = master_level;
  in.override_active = v->level_override.active(now);
  in.override_level = v->level_override.level;
  in.master_has_override = in.override_active && !is_master() &&
      ventosync::auto_level::master_has_override(v->peers, now, PEER_TIMEOUT_MS, MASTER_DEVICE_ID, in.override_level);
  in.health_emergency = auto_mode::override_emergency(now, hvac);
  const ventosync::auto_level::Decision d = ventosync::auto_level::decide(in, auto_mode_state::ramp);
  if (d.hold) return;

  if (in.override_active && d.override_emergency != auto_mode_state::last_override_emergency) {
    ESP_LOGI("auto_mode", "Level override %s (emergency)", d.override_emergency ? "lifted: automatic may go higher"
                                                                                 : "restored");
    auto_mode_state::last_override_emergency = d.override_emergency;
  }

  // 6. Commit State Updates
  const int target_level = d.target_level;
  // The level this device broadcasts: also corrected when the fan keeps its
  // level but a received packet has changed the cache (e.g. an override that
  // an emergency overrules) — otherwise the room would follow the wrong value.
  v->current_fan_intensity = target_level;
  if (current_level != target_level) {
    if (d.following_master) {
       ESP_LOGD("auto_mode", "Slave following Master level: %d (Local demand: %.2f)", target_level, d.demand);
    }

    fan_intensity_level->value() = target_level;
    fan_intensity_display->publish_state(target_level);
    // Slaves follow the Master's level: send it now, not with the next heartbeat.
    if (is_master()) v->trigger_sync();

    fan_speed_update->execute();
    update_leds->execute();

    ESP_LOGI("auto_mode", "Automatic level %s %d -> %d (demand=%.2f)",
             d.following_master ? "synced" : "ramped", current_level, target_level, d.demand);
  }
}

/**
 * @brief   "Automatik-Status": what the ventilation is doing and why.
 *
 * @details Called by the HA text sensor `automatik_status` every 10 s. Live
 *          state (mode, window guard, vacation, level, override) is read here;
 *          the regulation details (demand, room CO2 / humidity, NOx, AC cap)
 *          come from the snapshot of the last evaluate_auto_mode() cycle.
 *          Also publishes the stable reason key ("Automatik-Grund") and fires
 *          the HA event "Lüftung Ereignis" once a new reason has persisted
 *          30 s (auto_status.h ReasonTracker).
 *
 * @return  German status text (see ventosync::auto_status::describe()).
 */
inline std::string update_auto_status() {
  namespace as = ventosync::auto_status;
  auto *v = ventilation_ctrl;
  const uint32_t now = millis();
  as::Inputs in = auto_status_state::last;
  in.auto_mode = auto_mode_active != nullptr && auto_mode_active->value();
  if (!in.auto_mode) auto_status_state::has_demand_snapshot = false;
  if (!auto_status_state::has_demand_snapshot) in.demand = NAN;
  in.mode_off = (v != nullptr && v->state_machine.current_mode == esphome::MODE_OFF);
  in.vacation = id(vacation_state) != ventosync::vacation::VACATION_INACTIVE;
  // Only a guard that really stops the fan pauses the automatic — with
  // "Fenstersperre ignorieren" the fan keeps running and the regular reason applies.
  in.window_paused = (v != nullptr && v->is_window_guard_pausing());
  in.mode_label = (luefter_modus != nullptr) ? luefter_modus->current_option().c_str() : "";
  in.level = (fan_intensity_level != nullptr) ? static_cast<int>(fan_intensity_level->value()) : 0;
  in.summer_cooling = in.auto_mode && !in.co2_boost && v != nullptr &&
                      v->state_machine.current_mode == esphome::MODE_VENTILATION;
  if ((!in.auto_mode || in.co2_boost) && v != nullptr && v->state_machine.current_mode == esphome::MODE_VENTILATION)
    in.frost_vent_swap_min = static_cast<int>(v->state_machine.vent_swap_interval_ms / 60000u);
  in.frost_stoss_shortened = frost_state::stoss_notice;
  in.frost_t_out = frost_state::guard.t_out();
  in.nox_index = nox_state::detector.last_index;
  in.failed_sensor = auto_status_state::failed_sensor;
  in.override_active = in.auto_mode && v != nullptr && v->level_override.active(now);
  in.override_remaining_min = in.override_active
      ? static_cast<int>((v->level_override.remaining_ms(now) + 59999u) / 60000u) : 0;
  if (!in.auto_mode) {
    in.nox_active = false;
    in.co2_boost = false;
    in.emergency_co2 = false;
    in.emergency_humidity = false;
  }

  const as::Status status = as::describe(in);
  if (automatik_grund != nullptr) {
    const std::string key = as::reason_key(status.reason);
    if (!automatik_grund->has_state() || automatik_grund->state != key) automatik_grund->publish_state(key);
  }
  as::Reason changed = as::Reason::BASE;
  if (auto_status_state::tracker.update(status.reason, now, changed)) {
    auto_mode::fire_ventilation_event(as::reason_key(changed));
  }
  if (thermal_shutdown::active) return "Not-Abschaltung: Gerät überhitzt, Lüfter gestoppt";
  return status.text;
}

/**
 * @brief   Home Assistant API action `set_ac_active` (Smart Climate Control).
 *
 * @details Home Assistant pushes the room's AC state to the device (see
 *          documentation/en/en_smart-climate-control.md). The state expires
 *          after `AC_STATE_MAX_AGE_MS` unless it is re-sent, and it is shared
 *          with the room over ESP-NOW, so HA only has to reach one device.
 *
 * @param[in] active  true = AC is conditioning (cool/heat/dry/auto).
 */
inline void hvac_on_ha_ac_state(bool active) {
  const uint32_t now = millis();
  const bool changed = !hvac_state::ac_has_state || hvac_state::ac_reported != active;
  hvac_state::ac_has_state = true;
  hvac_state::ac_reported = active;
  hvac_state::ac_update_ms = now;
  if (hvac_ac_active != nullptr) hvac_ac_active->publish_state(active);
  if (changed) {
    ESP_LOGI("hvac", "AC state from Home Assistant: %s", active ? "aktiv" : "inaktiv");
  }
  auto_mode::refresh_local_room_flags(now);
  if (changed) evaluate_auto_mode();
}

/**
 * @brief   Home Assistant API action `set_window_open` (Window Guard).
 *
 * @details Home Assistant pushes whether any window of the room is open (see
 *          documentation/en/en_window-guard-ha-setup.md). Shared room-wide
 *          over ESP-NOW, so HA only has to reach one device of the room. The
 *          state expires after 15 min unless re-sent — an expired "open"
 *          reads as closed so the ventilation can never stay stopped forever.
 *          The 5 s engage delay is applied by VentilationController::loop().
 *
 * @param[in] open  true = at least one window of the room is open.
 */
inline void window_on_ha_state(bool open) {
  const uint32_t now = millis();
  const bool changed = window_state::pushed.set(open, now);
  if (window_locked != nullptr) window_locked->publish_state(open);
  if (changed) {
    ESP_LOGI("window", "Window state from Home Assistant: %s", open ? "offen" : "geschlossen");
  }
  auto_mode::refresh_local_room_flags(now);
}

/// Text of the push message of a failed CO2 / VOC sensor, without the device name.
inline std::string air_sensor_fault_text() {
  std::string text = "Seit mindestens 5 Minuten keine Werte.";
  if (ventilation_ctrl != nullptr && auto_mode_active != nullptr && auto_mode_active->value()) {
    const float peers = ventosync::room::room_max_co2(NAN, ventilation_ctrl->peers, millis(), auto_mode::fusion_max_age_ms());
    text += std::isnan(peers) ? " Die Automatik lüftet ohne CO2-Wert nur auf Mindeststufe."
                              : " Die Automatik nutzt den CO2-Wert eines anderen Geräts im Raum.";
  }
  return text + " Tipp: Gerät einmal neu starten.";
}

/// Same for the temperature / humidity sensor of the SGP41 board.
inline std::string climate_sensor_fault_text() {
  return "Seit mindestens 5 Minuten keine Werte. Das Gerät misst keine Luftfeuchtigkeit, die Feuchte-Warnung pausiert. "
         "Tipp: Gerät einmal neu starten.";
}

/**
 * @brief   Humidity warning of this device, every 10 s in every mode.
 * @param[in] threshold  Setting "Feuchte-Warnung ab" in %.
 * @return  true while the warning is on.
 */
inline bool update_humidity_alarm(int threshold) {
  auto &alarm = climate_alarm_state::humidity;
  const float rh = scd41_humidity != nullptr ? scd41_humidity->state : NAN;
  const bool before = alarm.active();
  const bool active = alarm.update(rh, frost_state::guard.t_out(), static_cast<float>(threshold), millis());
  if (active != before) {
    ESP_LOGW("climate", "Humidity warning %s: %.0f %% (threshold %.0f %%)", active ? "on" : "off", rh, alarm.limit());
  }
  return active;
}

/// Text of the push message of the humidity warning, without the device name.
inline std::string humidity_alarm_text() {
  using namespace ventosync::humidity_alarm;
  const float rh = scd41_humidity != nullptr ? scd41_humidity->state : NAN;
  const float t_in = scd41_temperature != nullptr ? scd41_temperature->state : NAN;
  const float rh_out = outdoor_humidity != nullptr ? outdoor_humidity->state : NAN;
  const Outdoor outdoor = compare_outdoor(calculate_absolute_humidity(rh, t_in),
                                          calculate_absolute_humidity(rh_out, frost_state::guard.t_out()));
  return message(rh, climate_alarm_state::humidity.limit(), outdoor,
                 auto_mode_active != nullptr && auto_mode_active->value());
}
