// ==========================================================================
// VentoSync HRV – Heat Recovery Efficiency
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2025 Thomas Engeroff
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
// File:        hrv_efficiency.h
// Description: Energy-based heat recovery efficiency per supply air phase,
//              corrected for the thermal lag of the indoor NTC.
// Author:      Thomas Engeroff
// Modified:    2026-12-27
// ==========================================================================
#pragma once

/// @file hrv_efficiency.h
/// @brief Heat recovery efficiency of the ceramic regenerator (pure logic).
///
/// η = ∫(T_supply − T_outside) dt / ∫(T_extract − T_outside) dt over one
/// complete supply air phase (sensible heat only, cf. DIN EN 13141-8).
///
/// The indoor NTC follows the air with a first-order lag:
///   T_air = T_ntc + τ · dT_ntc/dt
/// so the integral of the air temperature needs only the two end values:
///   ∫T_air dt = ∫T_ntc dt + τ · (T_ntc(end) − T_ntc(start))
///
/// τ depends on the air speed and is therefore measured on the device: in the
/// exhaust phase the NTC settles towards the (constant) room temperature.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace ventosync {
namespace hrv {

constexpr float MIN_DELTA_T_K = 2.0f;           ///< Below this mean indoor/outdoor ΔT the ratio is noise
constexpr float MAX_PLAUSIBLE_PCT = 105.0f;     ///< Upper plausibility bound of one phase
constexpr float MIN_PLAUSIBLE_PCT = -10.0f;     ///< Lower plausibility bound of one phase
constexpr uint32_t MAX_SAMPLE_GAP_MS = 20000;   ///< A longer gap makes the phase incomplete
constexpr uint32_t PHASE_TOLERANCE_MS = 15000;  ///< Allowed difference to the nominal phase duration
constexpr size_t MEAN_PHASES = 5;               ///< Supply phases in the displayed mean (~10 min)

constexpr float NTC_LAG_DEFAULT_S = 12.5f;      ///< Measured on a V-WRG at level 1 (2026-12)
constexpr float NTC_LAG_MIN_S = 3.0f;           ///< Plausible range of a measured lag
constexpr float NTC_LAG_MAX_S = 30.0f;
constexpr float NTC_LAG_SMOOTHING = 0.2f;       ///< Weight of a new measurement
constexpr uint32_t NTC_LAG_START_MS = 5000;     ///< Skips the standstill at the change of direction
constexpr float NTC_LAG_MIN_STEP_K = 0.3f;      ///< Smaller temperature steps are noise

constexpr float AIR_DENSITY_KG_M3 = 1.2f;       ///< Air density at ~20 °C
constexpr float AIR_CP_J_KGK = 1005.0f;         ///< Specific heat capacity of air

/// One reading, taken every 5 s.
struct Sample {
  uint32_t now_ms{0};
  bool supply{false};          ///< Air currently flows into the room
  bool heat_recovery{false};   ///< Alternating heat recovery mode is running
  uint32_t phase_ms{0};        ///< Nominal duration of one direction
  float t_indoor_ntc{NAN};     ///< Unfiltered indoor NTC (behind the ceramic during supply) [°C]
  float t_room{NAN};           ///< Extract air temperature, held during supply [°C]
  float t_outside{NAN};        ///< Outdoor temperature [°C]
  float flow_m3h{0.0f};        ///< Volume flow of the current level
};

/// Published values; NaN = unknown.
struct Values {
  float supply_temp{NAN};      ///< Mean supply air temperature of the last phase [°C]
  float phase_pct{NAN};        ///< Efficiency of the last phase [%]
  float energy_wh{NAN};        ///< Heat recovered in the last phase [Wh]
  float mean_pct{NAN};         ///< Efficiency over the last MEAN_PHASES phases [%]
};

/**
 * @brief   Time constant of an exponential settling curve from its area [s].
 * @param[in] area_ks     ∫(T_end − T) dt over the window [K·s]
 * @param[in] step_k      T_end − T_start of the window [K]
 * @param[in] duration_s  Length of the window [s]
 * @details The curve has not fully settled at the end of the window, hence
 *          the correction term, solved by iteration.
 */
inline float settling_time_constant(float area_ks, float step_k, float duration_s) {
  const float first = area_ks / step_k;
  float tau = first;
  for (int i = 0; i < 10 && tau > 0.0f; i++) {
    const float rest = std::exp(-duration_s / tau);
    tau = first + duration_s * rest / (1.0f - rest);
  }
  return tau;
}

/// Collects the samples and evaluates every completed supply air phase.
class Calculator {
 public:
  /// @return true if values() changed (a phase was evaluated or heat recovery ended).
  bool update(const Sample &s) {
    if (!s.heat_recovery) {
      phase_known_ = false;
      return clear_();
    }
    bool changed = false;
    if (!phase_known_ || s.supply != supply_) {
      if (phase_known_) changed = finish_phase_(s);
      // The first phase after a start is usually entered halfway: its duration
      // is then too short and finish_phase_() drops it.
      phase_known_ = true;
      supply_ = s.supply;
      phase_ = {};
      phase_.start_ms = s.now_ms;
    }
    add_(s);
    return changed;
  }

  const Values &values() const { return values_; }
  /// Thermal lag of the indoor NTC [s].
  float ntc_lag_s() const { return ntc_lag_s_; }

 private:
  struct Phase {
    uint32_t start_ms{0};
    uint32_t first_ms{0}, last_ms{0};
    bool started{false}, gap{false};
    float first_ntc{NAN}, last_ntc{NAN}, last_room{NAN}, last_outside{NAN};
    float ntc_area{0.0f}, room_area{0.0f}, outside_area{0.0f};  ///< Trapezoidal integrals [°C·s]
  };

  void add_(const Sample &s) {
    // Exhaust: only the settling of the NTC after the standstill counts.
    if (!s.supply && s.now_ms - phase_.start_ms < NTC_LAG_START_MS) return;
    // Room and outdoor temperature are needed for the supply phase only.
    const float room = s.supply ? s.t_room : 0.0f, outside = s.supply ? s.t_outside : 0.0f;
    if (std::isnan(s.t_indoor_ntc) || std::isnan(room) || std::isnan(outside)) return;
    if (!phase_.started) {
      phase_.started = true;
      phase_.first_ms = s.now_ms;
      phase_.first_ntc = s.t_indoor_ntc;
    } else {
      const uint32_t gap_ms = s.now_ms - phase_.last_ms;
      if (gap_ms > MAX_SAMPLE_GAP_MS) phase_.gap = true;
      const float half_dt = static_cast<float>(gap_ms) / 2000.0f;
      phase_.ntc_area += (phase_.last_ntc + s.t_indoor_ntc) * half_dt;
      phase_.room_area += (phase_.last_room + room) * half_dt;
      phase_.outside_area += (phase_.last_outside + outside) * half_dt;
    }
    phase_.last_ms = s.now_ms;
    phase_.last_ntc = s.t_indoor_ntc;
    phase_.last_room = room;
    phase_.last_outside = outside;
  }

  bool finish_phase_(const Sample &s) {
    // Not a single reading in a whole supply phase: a sensor is missing.
    if (supply_ && !phase_.started && s.now_ms - phase_.start_ms + PHASE_TOLERANCE_MS >= s.phase_ms) return clear_();
    if (!phase_.started || phase_.gap) return false;
    const uint32_t length_ms = phase_.last_ms - phase_.start_ms;
    if (length_ms + PHASE_TOLERANCE_MS < s.phase_ms || length_ms > s.phase_ms + PHASE_TOLERANCE_MS) return false;
    const float duration_s = static_cast<float>(phase_.last_ms - phase_.first_ms) / 1000.0f;
    if (!supply_) {
      learn_lag_(duration_s);
      return false;
    }
    if (duration_s * 1000.0f + PHASE_TOLERANCE_MS < s.phase_ms) return false;

    const float air_area = phase_.ntc_area + ntc_lag_s_ * (phase_.last_ntc - phase_.first_ntc);
    const float recovered = air_area - phase_.outside_area;
    const float possible = phase_.room_area - phase_.outside_area;
    values_ = {};
    values_.supply_temp = air_area / duration_s;
    if (std::fabs(possible) < MIN_DELTA_T_K * duration_s) {
      mean_count_ = 0;  // the older phases no longer describe the present
      return true;
    }
    const float pct = recovered / possible * 100.0f;
    if (pct >= MIN_PLAUSIBLE_PCT && pct <= MAX_PLAUSIBLE_PCT) {
      values_.phase_pct = std::clamp(pct, 0.0f, 100.0f);
      values_.energy_wh = AIR_DENSITY_KG_M3 * AIR_CP_J_KGK * (s.flow_m3h / 3600.0f) * recovered / 3600.0f;
      const size_t slot = mean_count_ % MEAN_PHASES;
      recovered_[slot] = recovered;
      possible_[slot] = possible;
      mean_count_++;
    }
    values_.mean_pct = mean_();
    return true;
  }

  /// Forget all results. @return true if there were any.
  bool clear_() {
    const bool had_values = !std::isnan(values_.supply_temp);
    values_ = {};
    mean_count_ = 0;
    return had_values;
  }

  void learn_lag_(float duration_s) {
    const float step = phase_.last_ntc - phase_.first_ntc;
    if (std::fabs(step) < NTC_LAG_MIN_STEP_K) return;
    const float tau = settling_time_constant(phase_.last_ntc * duration_s - phase_.ntc_area, step, duration_s);
    if (!(tau >= NTC_LAG_MIN_S && tau <= NTC_LAG_MAX_S)) return;
    ntc_lag_s_ += NTC_LAG_SMOOTHING * (tau - ntc_lag_s_);
  }

  /// Mean weighted by the energy, so phases with a small ΔT count less.
  float mean_() const {
    const size_t count = std::min(mean_count_, MEAN_PHASES);
    float recovered = 0.0f, possible = 0.0f;
    for (size_t i = 0; i < count; i++) {
      recovered += recovered_[i];
      possible += possible_[i];
    }
    return possible == 0.0f ? NAN : std::clamp(recovered / possible * 100.0f, 0.0f, 100.0f);
  }

  Values values_;
  Phase phase_;
  bool phase_known_{false}, supply_{false};
  float ntc_lag_s_{NTC_LAG_DEFAULT_S};
  std::array<float, MEAN_PHASES> recovered_{}, possible_{};
  size_t mean_count_{0};
};

/// Instance of the firmware, used only from the main loop.
inline Calculator &get_calculator() {
  static Calculator instance;
  return instance;
}

}  // namespace hrv
}  // namespace ventosync
