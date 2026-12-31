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
// File:        simple_test_runner.cpp
// Description: Unit test runner for core ventilation logic.
// Author:      Thomas Engeroff
// Created:     2026-02-15
// Modified:    2026-12-31
// ==========================================================================

#include "../components/ventilation_logic/ventilation_logic.h"
#include "../components/ventilation_logic/hvac_coordinator.h"
#include "../components/ventilation_logic/room_fusion.h"
#include "../components/ventilation_logic/level_override.h"
#include "../components/ventilation_logic/nox_boost.h"
#include "../components/ventilation_logic/co2_boost.h"
#include "../components/ventilation_logic/auto_status.h"
#include "../components/ventilation_logic/frost_guard.h"
#include "../components/ventilation_logic/outdoor_temp.h"
#include "../components/ventilation_logic/espnow_auth.h"
#include "../components/ventilation_logic/room_key.h"
#include "../components/ventilation_logic/auto_level.h"
#include "../components/ventilation_logic/summer_bypass.h"
#include "../components/ventilation_logic/event_log.h"
#include "../components/ventilation_logic/fan_monitor.h"
#include "../components/ventilation_logic/humidity_alarm.h"
#include "../components/ventilation_logic/history.h"
#include "../components/ventilation_logic/hrv_efficiency.h"
#include "../components/ventilation_logic/fan_profile.h"
#include "../components/ventilation_logic/room_settings.h"
#include "../components/ventilation_group/ventilation_packet.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>


// ============================================================
// Simple Test Framework
// ============================================================
#define TEST_ASSERT(cond)                                                      \
  if (!(cond)) {                                                               \
    std::cerr << "FAILED: " << #cond << " at line " << __LINE__ << std::endl;  \
    return false;                                                              \
  }

/// Runs heat recovery with 70 s per direction and a reading every 5 s.
/// ntc(second of the 140 s cycle, supply phase first) = indoor NTC [°C].
template<typename Ntc>
int run_heat_recovery(ventosync::hrv::Calculator &calc, uint32_t &now, int cycles, Ntc ntc,
                      float room = 21.75f, float outside = 10.0f, float flow = 17.0f) {
  int results = 0;
  for (int second = 0; second < cycles * 140; second += 5, now += 5000) {
    ventosync::hrv::Sample s;
    s.now_ms = now;
    s.supply = second % 140 < 70;
    s.heat_recovery = true;
    s.phase_ms = 70000;
    s.t_indoor_ntc = ntc(second % 140);
    s.t_room = room;
    s.t_outside = outside;
    s.flow_m3h = flow;
    results += calc.update(s);
  }
  return results;
}

// T-1: Heat recovery efficiency (hrv_efficiency.h)
bool test_heat_recovery() {
  using namespace ventosync::hrv;
  const auto near = [](float a, float b, float tol) { return std::abs(a - b) <= tol; };

  // Area method: the window ends before the curve has settled.
  for (const float tau : {5.0f, 12.5f, 25.0f}) {
    const float rest = std::exp(-60.0f / tau);
    const float area = tau * (1.0f - rest) - 60.0f * rest;
    TEST_ASSERT(near(settling_time_constant(area, 1.0f - rest, 60.0f), tau, 0.2f));
  }

  // Readings of a V-WRG at level 1 (2026-12-27, 10 °C outdoors, 21.75 °C room).
  // Uncorrected they give 92.8 %, 1.5.0 showed 95 to 97 % and up to 100 % live.
  static constexpr float MEASURED[] = {21.83f, 21.50f, 21.17f, 20.91f, 20.63f, 20.44f, 20.20f,
                                       20.11f, 20.92f, 21.40f, 21.60f, 21.68f, 21.74f, 21.76f};
  const auto measured = [](int second) {  // readings at 3, 13, ... 133 s
    const float x = (static_cast<float>(second) + 137.0f) / 10.0f;
    const int i = static_cast<int>(x);
    const float f = x - static_cast<float>(i);
    return MEASURED[i % 14] * (1.0f - f) + MEASURED[(i + 1) % 14] * f;
  };
  uint32_t now = UINT32_MAX - 200000u;  // millis() wraps during the run
  {
    Calculator calc;
    TEST_ASSERT(std::isnan(calc.values().mean_pct));
    TEST_ASSERT(run_heat_recovery(calc, now, 10, measured) == 10);
    TEST_ASSERT(near(calc.values().phase_pct, 90.0f, 1.0f));
    TEST_ASSERT(near(calc.values().mean_pct, 90.0f, 1.0f));
    TEST_ASSERT(near(calc.values().supply_temp, 20.6f, 0.15f));
    // 12.5 s; joining the few readings by straight lines makes it a bit longer.
    TEST_ASSERT(near(calc.ntc_lag_s(), 12.5f, 3.0f));

    // Leaving heat recovery clears the values once.
    Sample off;
    off.now_ms = now;
    TEST_ASSERT(calc.update(off));
    TEST_ASSERT(std::isnan(calc.values().mean_pct) && std::isnan(calc.values().supply_temp));
    TEST_ASSERT(!calc.update(off));
  }

  // Known air temperature behind a lagging NTC: the supply air cools down from
  // 95 % to 75 % within the phase (mean 85 %), also with heat outdoors.
  for (const float outside : {0.0f, 35.0f}) {
    for (const float lag : {5.0f, 12.5f, 20.0f}) {
      Calculator calc;
      const float room = 21.0f;
      float ntc = room;
      const auto lagging = [&](int second) {
        const float reading = ntc;
        for (int i = 0; i < 50; i++) {
          const float t = static_cast<float>(second) + static_cast<float>(i) * 0.1f;
          const float air = t < 70.0f ? outside + (0.95f - 0.20f * t / 70.0f) * (room - outside) : room;
          ntc += (air - ntc) * 0.1f / lag;
        }
        return reading;
      };
      run_heat_recovery(calc, now, 30, lagging, room, outside);
      TEST_ASSERT(near(calc.ntc_lag_s(), lag, 1.0f));
      TEST_ASSERT(near(calc.values().mean_pct, 85.0f, 1.0f));
      // Energy of the evaluated 65 s: rho * cp * V * dT * t
      const float wh = 1.2f * 1005.0f * 17.0f / 3600.0f * 0.85f * (room - outside) * 65.0f / 3600.0f;
      TEST_ASSERT(near(calc.values().energy_wh, wh, std::abs(wh) * 0.03f));
    }
  }

  {  // The mean covers the last phases, the phase value only the last one.
    Calculator calc;
    const auto constant = [](float pct) { return [=](int) { return 20.0f * pct / 100.0f; }; };
    run_heat_recovery(calc, now, 6, constant(60.0f), 20.0f, 0.0f);
    run_heat_recovery(calc, now, 1, constant(80.0f), 20.0f, 0.0f);
    TEST_ASSERT(near(calc.values().phase_pct, 80.0f, 0.1f));
    TEST_ASSERT(near(calc.values().mean_pct, 64.0f, 0.1f));

    // Implausible phase: supply temperature yes, efficiency no, the mean stays.
    run_heat_recovery(calc, now, 1, constant(130.0f), 20.0f, 0.0f);
    TEST_ASSERT(std::isnan(calc.values().phase_pct) && near(calc.values().mean_pct, 64.0f, 0.1f));
    TEST_ASSERT(near(calc.values().supply_temp, 26.0f, 0.1f));

    // Less than 2 K between indoors and outdoors: no efficiency, no old mean.
    run_heat_recovery(calc, now, 1, constant(95.0f), 20.0f, 18.5f);
    TEST_ASSERT(std::isnan(calc.values().phase_pct) && std::isnan(calc.values().mean_pct));
    TEST_ASSERT(near(calc.values().supply_temp, 19.0f, 0.1f));

    // A missing sensor clears the values.
    run_heat_recovery(calc, now, 1, constant(80.0f), 20.0f, 0.0f);
    TEST_ASSERT(near(calc.values().mean_pct, 80.0f, 0.1f));
    TEST_ASSERT(run_heat_recovery(calc, now, 1, constant(80.0f), 20.0f, NAN) == 1);
    TEST_ASSERT(std::isnan(calc.values().mean_pct) && std::isnan(calc.values().supply_temp));
  }

  {  // Phases with a gap or entered halfway are dropped.
    Calculator calc;
    int results = 0;
    const auto phase = [&](int from, int to, int skip_from, int skip_to) {
      for (int second = from; second <= to; second += 5, now += 5000) {
        if (second >= skip_from && second < skip_to) continue;
        results += calc.update({now, second < 70, true, 70000, 16.0f, 20.0f, 0.0f, 17.0f});
      }
    };
    phase(40, 70, 0, 0);
    TEST_ASSERT(results == 0);
    phase(0, 70, 20, 45);
    TEST_ASSERT(results == 0);
    phase(0, 70, 0, 0);
    TEST_ASSERT(results == 1 && near(calc.values().phase_pct, 80.0f, 0.1f));
  }
  return true;
}

bool test_ebmpapst_pwm_mapping() {
  // Stopp: speed=0 (< 0.05) → exakt 50 % egal welche Richtung
  TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_pwm(0.0f, 0) - 0.5f) <
              0.001f);
  TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_pwm(0.0f, 1) - 0.5f) <
              0.001f);

  // Soft-Stop-Grenze: speed=0.04 → 50 % (noch in Zone)
  TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_pwm(0.04f, 1) - 0.5f) <
              0.001f);

  // Richtung A (Abluft): Min Speed (0.1) -> 30% PWM
  TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_pwm(0.1f, 0) - 0.30f) <
              0.001f);
  // Richtung A (Abluft): Max Speed (1.0) -> 5% PWM
  TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_pwm(1.0f, 0) - 0.05f) <
              0.001f);
  // Richtung A: speed=0.55 (Mitte 0.1..1.0) -> 0.30 - 0.5 * 0.25 = 0.175
  TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_pwm(0.55f, 0) - 0.175f) <
              0.001f);

  // Richtung B (Zuluft): Min Speed (0.1) -> 70% PWM
  TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_pwm(0.1f, 1) - 0.70f) <
              0.001f);
  // Richtung B (Zuluft): Max Speed (1.0) -> 95% PWM
  TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_pwm(1.0f, 1) - 0.95f) <
              0.001f);

  return true;
}

bool test_min_speed_mapping() {
  // Stufe 1: Mindestdrehzahl 10 %
  TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_speed_from_intensity(1) -
                       0.10f) < 0.001f);

  // Stufe 10: 100 %
  TEST_ASSERT(
      std::abs(VentilationLogic::calculate_fan_speed_from_intensity(10) -
               1.00f) < 0.001f);

  // Stufe 5: Mittelwert = 0.005*(4^2) + 0.055*4 + 0.1 = 0.08 + 0.22 + 0.1 = 0.40
  TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_speed_from_intensity(5) -
                        0.40f) < 0.001f);

  return true;
}

bool test_dynamic_cycle_duration() {
  TEST_ASSERT(VentilationLogic::calculate_dynamic_cycle_duration(1) == 70000);
  TEST_ASSERT(VentilationLogic::calculate_dynamic_cycle_duration(10) == 50000);
  // Level 5 (ca. Mitte) = 70000 - (4 * 2222) = 70000 - 8888 = 61111 (rounded to
  // 61000)
  TEST_ASSERT(VentilationLogic::calculate_dynamic_cycle_duration(5) == 61000);
  return true;
}

bool test_virtual_rpm_calculation() {
  // 100% speed, Zuluft, no ramp -> 4200 RPM
  TEST_ASSERT(
      std::abs(VentilationLogic::calculate_virtual_fan_rpm(1.0f, true, 1.0f) -
               4200.0f) < 0.1f);
  // 50% speed, Abluft, no ramp -> -2100 RPM
  TEST_ASSERT(
      std::abs(VentilationLogic::calculate_virtual_fan_rpm(0.5f, false, 1.0f) -
               (-2100.0f)) < 0.1f);
  // 100% speed, Zuluft, 50% ramp -> 2100 RPM
  TEST_ASSERT(
      std::abs(VentilationLogic::calculate_virtual_fan_rpm(1.0f, true, 0.5f) -
               2100.0f) < 0.1f);
  // Low speed (< 0.05) -> 0 RPM
  TEST_ASSERT(VentilationLogic::calculate_virtual_fan_rpm(0.04f, true, 1.0f) ==
              0.0f);

  return true;
}

bool test_tacho_plausibility() {
  // No signal (3-pin fan) and noise on an open input -> virtual model
  TEST_ASSERT(!VentilationLogic::is_plausible_tacho_rpm(0.0f));
  TEST_ASSERT(!VentilationLogic::is_plausible_tacho_rpm(10.0f));
  TEST_ASSERT(!VentilationLogic::is_plausible_tacho_rpm(19000.0f));
  TEST_ASSERT(!VentilationLogic::is_plausible_tacho_rpm(NAN));
  // Real 4-pin fan speeds, up to the upper bound
  TEST_ASSERT(VentilationLogic::is_plausible_tacho_rpm(420.0f));
  TEST_ASSERT(VentilationLogic::is_plausible_tacho_rpm(4200.0f));
  TEST_ASSERT(VentilationLogic::is_plausible_tacho_rpm(6000.0f));
  TEST_ASSERT(!VentilationLogic::is_plausible_tacho_rpm(6000.5f));
  return true;
}

bool test_fan_logic() {
  TEST_ASSERT(VentilationLogic::is_fan_slider_off(0.5f) == true);
  TEST_ASSERT(VentilationLogic::is_fan_slider_off(1.5f) == false);
  // Exakte Grenze (< 1.0)
  TEST_ASSERT(VentilationLogic::is_fan_slider_off(1.0f) == false);
  TEST_ASSERT(VentilationLogic::is_fan_slider_off(0.99f) == true);

  // Cycle check
  TEST_ASSERT(VentilationLogic::get_next_fan_level(1) == 2);
  TEST_ASSERT(VentilationLogic::get_next_fan_level(9) == 10);
  TEST_ASSERT(VentilationLogic::get_next_fan_level(10) == 1);
  return true;
}

// ============================================================
// [Unreleased] Ramp-Up / Ramp-Down Randfälle
// ============================================================
bool test_ramp_functions() {
  // Ramp Up: iteration 0 → 0.0, iteration 100 → 1.0
  TEST_ASSERT(std::abs(VentilationLogic::calculate_ramp_up(0) - 0.0f) < 0.001f);
  TEST_ASSERT(std::abs(VentilationLogic::calculate_ramp_up(50) - 0.5f) <
              0.001f);
  TEST_ASSERT(std::abs(VentilationLogic::calculate_ramp_up(100) - 1.0f) <
              0.001f);

  // Ramp Down: iteration 0 → 1.0, iteration 100 → 0.0
  TEST_ASSERT(std::abs(VentilationLogic::calculate_ramp_down(0) - 1.0f) <
              0.001f);
  TEST_ASSERT(std::abs(VentilationLogic::calculate_ramp_down(50) - 0.5f) <
              0.001f);
  TEST_ASSERT(std::abs(VentilationLogic::calculate_ramp_down(100) - 0.0f) <
              0.001f);

  // Symmetrie: ramp_up(i) + ramp_down(i) == 1.0
  for (int i = 0; i <= 100; i += 25) {
    float sum = VentilationLogic::calculate_ramp_up(i) +
                VentilationLogic::calculate_ramp_down(i);
    TEST_ASSERT(std::abs(sum - 1.0f) < 0.001f);
  }

  return true;
}

bool test_co2_logic() {
  // Classification
  TEST_ASSERT(VentilationLogic::get_co2_classification(400) == "Ausgezeichnet");
  TEST_ASSERT(VentilationLogic::get_co2_classification(700) == "Gut");
  TEST_ASSERT(VentilationLogic::get_co2_classification(900) == "Mäßig");
  TEST_ASSERT(VentilationLogic::get_co2_classification(1100) == "Erhöht");
  TEST_ASSERT(VentilationLogic::get_co2_classification(1300) == "Schlecht");
  TEST_ASSERT(VentilationLogic::get_co2_classification(1500) == "Inakzeptabel");

  // NaN-Klassifikation → "Unbekannt"
  TEST_ASSERT(VentilationLogic::get_co2_classification(
                  std::numeric_limits<float>::quiet_NaN()) == "Unbekannt");
  TEST_ASSERT(VentilationLogic::get_co2_classification(0.0f) == "Unbekannt");

  // SGP41 VOC index → CO2 equivalent (ventosync_v2_sgp41)
  const float nan = std::numeric_limits<float>::quiet_NaN();
  TEST_ASSERT(std::isnan(VentilationLogic::voc_index_to_co2eq(nan)));
  TEST_ASSERT(std::isnan(VentilationLogic::voc_index_to_co2eq(0.0f)));
  TEST_ASSERT(VentilationLogic::voc_index_to_co2eq(1.0f) == 400.0f);
  TEST_ASSERT(VentilationLogic::voc_index_to_co2eq(50.0f) == 400.0f);
  TEST_ASSERT(VentilationLogic::voc_index_to_co2eq(100.0f) == 600.0f);
  TEST_ASSERT(VentilationLogic::voc_index_to_co2eq(200.0f) == 1000.0f);
  TEST_ASSERT(VentilationLogic::voc_index_to_co2eq(325.0f) == 1500.0f);
  TEST_ASSERT(VentilationLogic::voc_index_to_co2eq(500.0f) == 2200.0f);
  TEST_ASSERT(VentilationLogic::voc_index_to_co2eq(800.0f) == 2200.0f);
  // Monotonic over the full index range
  float prev = VentilationLogic::voc_index_to_co2eq(1.0f);
  for (int i = 2; i <= 500; ++i) {
    const float cur = VentilationLogic::voc_index_to_co2eq(static_cast<float>(i));
    TEST_ASSERT(cur >= prev);
    prev = cur;
  }

  return true;
}

#include "../components/ventilation_group/ventilation_state_machine.h"
#include <limits>

// ============================================================
// [0.10.37] NOx boost (SGP41) — trigger, hold, outdoor test, caps
// ============================================================
bool test_nox_boost() {
  using namespace ventosync::nox;
  const uint32_t S = 1000u;
  auto in = [](uint32_t t, float idx, bool intake, bool enabled = true, float thr = 20.0f) {
    Inputs i;
    i.now_ms = t;
    i.nox_index = idx;
    i.intake = intake;
    i.enabled = enabled;
    i.threshold = thr;
    return i;
  };

  // Threshold clamp + release level
  TEST_ASSERT(clamp_threshold(5.0f) == 20.0f);
  TEST_ASSERT(clamp_threshold(500.0f) == 100.0f);
  TEST_ASSERT(clamp_threshold(std::numeric_limits<float>::quiet_NaN()) == 20.0f);
  TEST_ASSERT(release_level(40.0f) == 20.0f);

  // Trigger only after TRIGGER_MS above threshold
  {
    Detector d;
    TEST_ASSERT(d.update(in(0, 25, false)) == Event::NONE);
    TEST_ASSERT(d.state == State::ARMING);
    TEST_ASSERT(d.update(in(30 * S, 25, false)) == Event::NONE);
    TEST_ASSERT(!d.active());
    // dips below threshold -> back to IDLE, timer restarts
    TEST_ASSERT(d.update(in(40 * S, 15, false)) == Event::NONE);
    TEST_ASSERT(d.state == State::IDLE);
    d.update(in(50 * S, 30, false));
    TEST_ASSERT(d.update(in(50 * S + TRIGGER_MS, 30, false)) == Event::STARTED);
    TEST_ASSERT(d.active());
  }

  // Hold: below release (10) for HOLD_MS ends normally; rising again keeps it
  {
    Detector d;
    d.update(in(0, 40, false));
    TEST_ASSERT(d.update(in(TRIGGER_MS, 40, false)) == Event::STARTED);
    uint32_t t = TRIGGER_MS + 10 * S;
    d.update(in(t, 8, false));
    TEST_ASSERT(d.state == State::HOLD && d.active());
    d.update(in(t + 60 * S, 12, false));      // above release again
    TEST_ASSERT(d.state == State::ACTIVE);
    d.update(in(t + 70 * S, 5, false));
    TEST_ASSERT(d.state == State::HOLD);
    TEST_ASSERT(d.update(in(t + 70 * S + HOLD_MS - 1, 5, false)) == Event::NONE);
    TEST_ASSERT(d.update(in(t + 70 * S + HOLD_MS, 5, false)) == Event::ENDED);
    TEST_ASSERT(!d.active() && d.state == State::IDLE);
  }

  // Outdoor test: index falls during intake -> boost continues
  {
    Detector d;
    d.update(in(0, 60, false));
    d.update(in(TRIGGER_MS, 60, false));
    uint32_t t = TRIGGER_MS;
    d.update(in(t + 10 * S, 60, true));       // intake window starts
    d.update(in(t + 40 * S, 55, true));
    TEST_ASSERT(d.update(in(t + 60 * S, 50, false)) == Event::NONE);  // closed, fell
    TEST_ASSERT(d.active());
    // Next intake window: index does NOT fall -> abort immediately
    d.update(in(t + 120 * S, 50, true));
    d.update(in(t + 150 * S, 52, true));
    TEST_ASSERT(d.update(in(t + 175 * S, 50, false)) == Event::ABORTED_OUTDOOR);  // equal = not sinking
    TEST_ASSERT(!d.active() && d.state == State::LOCKOUT);
    // Locked until the index is below release (10), no re-trigger meanwhile
    d.update(in(t + 300 * S, 60, false));
    TEST_ASSERT(d.state == State::LOCKOUT);
    d.update(in(t + 400 * S, 9, false));
    TEST_ASSERT(d.state == State::IDLE);
  }

  // Short intake windows (< INTAKE_TEST_MIN_MS) are not judged
  {
    Detector d;
    d.update(in(0, 60, false));
    d.update(in(TRIGGER_MS, 60, false));
    const uint32_t t = TRIGGER_MS;
    d.update(in(t + 10 * S, 60, true));
    TEST_ASSERT(d.update(in(t + 20 * S, 70, false)) == Event::NONE);  // only 10 s
    TEST_ASSERT(d.active());
  }

  // Continuous intake (summer bypass): judged every INTAKE_TEST_MAX_MS
  {
    Detector d;
    d.update(in(0, 60, true));
    d.update(in(TRIGGER_MS, 60, true));       // started while blowing in -> window starts
    const uint32_t t = TRIGGER_MS;
    TEST_ASSERT(d.update(in(t + INTAKE_TEST_MAX_MS, 40, true)) == Event::NONE);  // fell
    TEST_ASSERT(d.update(in(t + 2 * INTAKE_TEST_MAX_MS, 45, true)) == Event::ABORTED_OUTDOOR);
  }

  // Max duration cap -> lockout
  {
    Detector d;
    d.update(in(0, 60, false));
    d.update(in(TRIGGER_MS, 60, false));
    TEST_ASSERT(d.remaining_max_ms(TRIGGER_MS) == MAX_DURATION_MS);
    TEST_ASSERT(d.update(in(TRIGGER_MS + MAX_DURATION_MS, 60, false)) == Event::ABORTED_MAX_DURATION);
    TEST_ASSERT(d.state == State::LOCKOUT);
  }

  // Strong event, disable and sensor loss end the boost
  {
    Detector d;
    d.update(in(0, 200, false));
    d.update(in(TRIGGER_MS, 200, false));
    TEST_ASSERT(d.strong());
    d.update(in(TRIGGER_MS + 10 * S, 100, false));
    TEST_ASSERT(d.active() && !d.strong());
    TEST_ASSERT(d.update(in(TRIGGER_MS + 20 * S, 100, false, false)) == Event::ENDED);
    TEST_ASSERT(!d.active());
    d.update(in(0, 60, false));
    d.update(in(TRIGGER_MS, 60, false));
    TEST_ASSERT(d.update(in(TRIGGER_MS + 10 * S, std::numeric_limits<float>::quiet_NaN(), false)) ==
                Event::ENDED);
  }

  // Configurable threshold (e.g. 80)
  {
    Detector d;
    d.update(in(0, 60, false, true, 80.0f));
    TEST_ASSERT(d.state == State::IDLE);
    d.update(in(10 * S, 85, false, true, 80.0f));
    TEST_ASSERT(d.state == State::ARMING);
  }

  // Wrap-safe timing across the millis() overflow
  {
    Detector d;
    const uint32_t base = 0xFFFFFFFFu - 20 * S;
    d.update(in(base, 60, false));
    TEST_ASSERT(d.update(in(base + TRIGGER_MS, 60, false)) == Event::STARTED);
  }
  return true;
}

// ============================================================
// [0.10.37] Automatik-Status text + reason debounce
// ============================================================
bool test_auto_status() {
  using namespace ventosync::auto_status;
  const float nan = std::numeric_limits<float>::quiet_NaN();
  Inputs base;
  base.auto_mode = true;
  base.level = 3;
  base.demand = 0.0f;
  base.co2_setpoint = 1000.0f;
  base.rh_setpoint = 60.0f;

  // Base ventilation
  TEST_ASSERT(describe(base).reason == Reason::BASE);
  TEST_ASSERT(describe(base).text == "Grundlüftung: kein Bedarf → Stufe 3");

  // CO2 demand
  Inputs c = base;
  c.demand = 0.3f;
  c.room_co2 = 1150.0f;
  c.co2_controlling = true;
  c.level = 5;
  TEST_ASSERT(describe(c).reason == Reason::CO2);
  TEST_ASSERT(describe(c).text == "CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5");
  TEST_ASSERT(std::string(reason_key(Reason::CO2)) == "co2");

  // Humidity demand
  Inputs h = base;
  h.demand = 0.2f;
  h.room_co2 = 700.0f;
  h.room_rh = 68.0f;
  TEST_ASSERT(describe(h).reason == Reason::HUMIDITY);
  TEST_ASSERT(describe(h).text == "Feuchte erhöht: 68 % (Soll 60 %) → Stufe 3");

  // NOx beats everything in the automatic, AC cap note unless strong
  Inputs n = c;
  n.nox_active = true;
  n.nox_index = 85.0f;
  n.override_active = true;
  n.emergency_co2 = true;
  n.ac_cap = true;
  n.ac_max_level = 3;
  n.level = 7;
  TEST_ASSERT(describe(n).reason == Reason::NOX);
  TEST_ASSERT(describe(n).text == "NOx-Stoßlüftung: Index 85 → Stufe 7 (Klimaanlage: max. Stufe 3)");
  n.nox_strong = true;
  n.nox_index = 180.0f;
  TEST_ASSERT(describe(n).text == "NOx-Stoßlüftung: Index 180, stark → Stufe 7");
  n.nox_from_peer = true;
  n.nox_index = nan;
  TEST_ASSERT(describe(n).text == "NOx-Stoßlüftung (anderes Gerät im Raum), stark → Stufe 7");

  // Emergency / override / no data
  Inputs e = c;
  e.emergency_co2 = true;
  e.room_co2 = 1600.0f;
  TEST_ASSERT(describe(e).text == "CO2-Notfall: 1600 ppm → Stufe 5");
  Inputs o = base;
  o.override_active = true;
  o.override_remaining_min = 35;
  o.level = 4;
  TEST_ASSERT(describe(o).text == "Übersteuerung: noch 35 min → Stufe 4");
  Inputs d = base;
  d.demand = nan;
  TEST_ASSERT(describe(d).reason == Reason::NO_DATA);

  // Failed sensor: shown only without demand and without a CO2 value in the room
  Inputs f = base;
  f.level = 2;
  TEST_ASSERT(describe(f).reason == Reason::BASE);  // no sensor board: base ventilation
  f.failed_sensor = "CO2-Sensor";
  TEST_ASSERT(describe(f).reason == Reason::NO_DATA);
  TEST_ASSERT(describe(f).text == "CO2-Sensor ausgefallen → Stufe 2");
  TEST_ASSERT(std::string(reason_key(describe(f).reason)) == "keine_daten");
  f.room_co2 = 700.0f;  // another device still measures
  TEST_ASSERT(describe(f).reason == Reason::BASE);
  f.room_co2 = nan;
  f.room_rh = 68.0f;  // SGP41 failed, SHT45 still regulates the humidity
  f.demand = 0.2f;
  TEST_ASSERT(describe(f).reason == Reason::HUMIDITY);
  f.demand = 0.0f;
  f.override_active = true;
  TEST_ASSERT(describe(f).reason == Reason::OVERRIDE);
  f.override_active = false;
  f.auto_mode = false;
  TEST_ASSERT(describe(f).reason == Reason::MANUAL);

  // SensorFault: warm-up after boot, delay, instant recovery, millis() wrap
  {
    constexpr uint32_t DELAY = SENSOR_FAULT_DELAY_MS;
    SensorFault sf;
    uint32_t t = 0xFFFFFFFFu - 60000u;  // wraps during the warm-up
    TEST_ASSERT(!sf.update(false, t));
    TEST_ASSERT(!sf.update(false, t + DELAY - 1));
    TEST_ASSERT(sf.update(false, t + DELAY));    // missing since boot
    TEST_ASSERT(sf.update(false, t - 1));        // stays latched a full wrap later
    t += DELAY + 10000;
    TEST_ASSERT(!sf.update(true, t));            // recovers at once
    TEST_ASSERT(!sf.update(false, t + DELAY - 1));
    TEST_ASSERT(sf.update(false, t + DELAY));    // lost during operation
  }

  // Outside the automatic
  Inputs m = base;
  m.auto_mode = false;
  m.mode_label = "Wärmerückgewinnung";
  TEST_ASSERT(describe(m).text == "Manuell: Wärmerückgewinnung → Stufe 3");
  Inputs w = c;
  w.window_paused = true;
  TEST_ASSERT(describe(w).text == "Pausiert: Fenster offen");
  Inputs off = base;
  off.mode_off = true;
  TEST_ASSERT(describe(off).reason == Reason::OFF);

  // Summer bypass suffix
  Inputs sc = base;
  sc.summer_cooling = true;
  TEST_ASSERT(describe(sc).text == "Grundlüftung: kein Bedarf → Stufe 3 · Sommer-Kühlung");

  // Debounce: first reason silent, a flip shorter than 30 s does not fire
  ReasonTracker tr;
  Reason out = Reason::BASE;
  TEST_ASSERT(!tr.update(Reason::BASE, 0, out));
  TEST_ASSERT(!tr.update(Reason::CO2, 10000, out));
  TEST_ASSERT(!tr.update(Reason::BASE, 20000, out));
  TEST_ASSERT(!tr.update(Reason::BASE, 60000, out));
  TEST_ASSERT(!tr.update(Reason::NOX, 70000, out));
  TEST_ASSERT(!tr.update(Reason::NOX, 70000 + EVENT_DEBOUNCE_MS - 1, out));
  TEST_ASSERT(tr.update(Reason::NOX, 70000 + EVENT_DEBOUNCE_MS, out) && out == Reason::NOX);
  TEST_ASSERT(!tr.update(Reason::NOX, 200000, out));
  return true;
}

// ============================================================
// [0.10.13] Smart Climate Control — HVAC Coordinator
// Pure state machine from components/ventilation_logic/hvac_coordinator.h
// ============================================================
namespace {
ventosync::hvac::Inputs hvac_inputs(bool enabled, bool ac_on, float co2, uint32_t now) {
  ventosync::hvac::Inputs in;
  in.enabled = enabled;
  in.ha_connected = true;
  in.ac_has_state = true;
  in.ac_reported_active = ac_on;
  in.co2_ppm = co2;
  in.indoor_rh_percent = 50.0f;
  in.ventilation_can_dry = true;
  in.now_ms = now;
  return in;
}
} // namespace

// T-7a: Disabled switch → Smart-Automatik untouched, even with AC on
bool test_hvac_disabled_is_transparent() {
  using namespace ventosync::hvac;
  Coordinator c;
  Decision d = c.evaluate(hvac_inputs(false, true, 1800.0f, 0));
  TEST_ASSERT(d.state == State::DISABLED);
  TEST_ASSERT(!d.restrict_levels);
  TEST_ASSERT(!d.relaxed_co2_setpoint);
  TEST_ASSERT(!d.suppress_humidity);
  TEST_ASSERT(!d.lock_eco_mode);
  TEST_ASSERT(!d.ac_active);
  return true;
}

// T-7b: Enabled, AC off → STANDBY, no restrictions
bool test_hvac_standby_when_ac_off() {
  using namespace ventosync::hvac;
  Coordinator c;
  Decision d = c.evaluate(hvac_inputs(true, false, 900.0f, 0));
  TEST_ASSERT(d.state == State::STANDBY);
  TEST_ASSERT(!d.restrict_levels);
  TEST_ASSERT(!d.lock_eco_mode);
  TEST_ASSERT(!d.suppress_humidity);
  return true;
}

// T-7c: AC on → THROTTLED: CO2-only, relaxed setpoint, level cap [1..3], ECO lock
bool test_hvac_throttled_profile() {
  using namespace ventosync::hvac;
  Coordinator c;
  Decision d = c.evaluate(hvac_inputs(true, true, 900.0f, 0));
  TEST_ASSERT(d.state == State::THROTTLED);
  TEST_ASSERT(d.ac_active);
  TEST_ASSERT(d.restrict_levels);
  TEST_ASSERT(d.min_level == MIN_FAN_LEVEL);
  TEST_ASSERT(d.max_level == DEFAULT_MAX_FAN_LEVEL);
  TEST_ASSERT(d.relaxed_co2_setpoint);
  TEST_ASSERT(std::abs(d.co2_setpoint - DEFAULT_CO2_THRESHOLD_PPM) < 0.01f);
  TEST_ASSERT(d.suppress_humidity);
  TEST_ASSERT(d.lock_eco_mode);

  // Configurable cap is honoured and clamped to hardware range
  ventosync::hvac::Inputs in = hvac_inputs(true, true, 900.0f, 0);
  in.max_fan_level = 5;
  in.co2_threshold_ppm = 1100.0f;
  d = c.evaluate(in);
  TEST_ASSERT(d.max_level == 5);
  TEST_ASSERT(std::abs(d.co2_setpoint - 1100.0f) < 0.01f);
  in.max_fan_level = 42;
  d = c.evaluate(in);
  TEST_ASSERT(d.max_level == MAX_FAN_LEVEL_CONFIG_MAX); // clamped to the slider range (1-5)
  in.max_fan_level = 0;
  d = c.evaluate(in);
  TEST_ASSERT(d.max_level == MIN_FAN_LEVEL);
  return true;
}

// T-7d: CO2 emergency with hysteresis (enter ≥ 1500, release ≤ 1200)
bool test_hvac_co2_emergency_hysteresis() {
  using namespace ventosync::hvac;
  Coordinator c;
  Decision d = c.evaluate(hvac_inputs(true, true, 1400.0f, 0));
  TEST_ASSERT(d.state == State::THROTTLED);

  d = c.evaluate(hvac_inputs(true, true, 1500.0f, 10));
  TEST_ASSERT(d.state == State::EMERGENCY_CO2);
  TEST_ASSERT(!d.restrict_levels);        // Level cap lifted
  TEST_ASSERT(!d.relaxed_co2_setpoint);   // Normal user setpoint again
  TEST_ASSERT(!d.suppress_humidity);      // Full dual-PID again
  TEST_ASSERT(d.lock_eco_mode);           // Still no summer bypass while AC runs

  // Between 1200 and 1500 the emergency latch holds
  d = c.evaluate(hvac_inputs(true, true, 1350.0f, 20));
  TEST_ASSERT(d.state == State::EMERGENCY_CO2);

  // Released once back at/below the relaxed setpoint
  d = c.evaluate(hvac_inputs(true, true, 1200.0f, 30));
  TEST_ASSERT(d.state == State::THROTTLED);
  return true;
}

// T-7e: Emergency threshold is forced ≥ setpoint + 100 ppm
bool test_hvac_emergency_margin_guard() {
  using namespace ventosync::hvac;
  Coordinator c;
  ventosync::hvac::Inputs in = hvac_inputs(true, true, 1450.0f, 0);
  in.co2_threshold_ppm = 1400.0f;
  in.emergency_co2_ppm = 1200.0f; // Misconfigured: below the setpoint
  Decision d = c.evaluate(in);
  TEST_ASSERT(d.state == State::THROTTLED); // 1450 < 1400 + 100 → not yet emergency
  in.co2_ppm = 1500.0f;
  d = c.evaluate(in);
  TEST_ASSERT(d.state == State::EMERGENCY_CO2);
  return true;
}

// T-7f: AC "off" is debounced (compressor cycling must not toggle the fan)
bool test_hvac_ac_release_delay() {
  using namespace ventosync::hvac;
  Coordinator c;
  Decision d = c.evaluate(hvac_inputs(true, true, 900.0f, 1000));
  TEST_ASSERT(d.state == State::THROTTLED);

  // AC reports off → still throttled until the release delay elapsed
  d = c.evaluate(hvac_inputs(true, false, 900.0f, 2000));
  TEST_ASSERT(d.state == State::THROTTLED);
  TEST_ASSERT(d.ac_active);
  d = c.evaluate(hvac_inputs(true, false, 900.0f, 2000 + AC_RELEASE_DELAY_MS - 1));
  TEST_ASSERT(d.state == State::THROTTLED);

  // Short compressor pause followed by "on" resets the timer
  d = c.evaluate(hvac_inputs(true, true, 900.0f, 2000 + AC_RELEASE_DELAY_MS));
  TEST_ASSERT(d.state == State::THROTTLED);
  d = c.evaluate(hvac_inputs(true, false, 900.0f, 3000 + AC_RELEASE_DELAY_MS));
  TEST_ASSERT(d.state == State::THROTTLED);

  // Continuous "off" for the full delay → STANDBY
  d = c.evaluate(hvac_inputs(true, false, 900.0f, 3000 + 2 * AC_RELEASE_DELAY_MS));
  TEST_ASSERT(d.state == State::STANDBY);
  TEST_ASSERT(!d.ac_active);
  return true;
}

// T-7g: Unknown AC state (HA offline / entity unavailable) is fail-safe = inactive
bool test_hvac_unknown_ac_state_is_inactive() {
  using namespace ventosync::hvac;
  Coordinator c;
  ventosync::hvac::Inputs in = hvac_inputs(true, true, 900.0f, 0);
  in.ac_has_state = false;
  Decision d = c.evaluate(in);
  TEST_ASSERT(d.state == State::STANDBY);

  in = hvac_inputs(true, true, 900.0f, 0);
  in.ha_connected = false;
  d = c.evaluate(in);
  TEST_ASSERT(d.state == State::STANDBY);
  return true;
}

// T-7h: No CO2 reading → health cannot be guaranteed → no throttling
bool test_hvac_suspended_without_co2() {
  using namespace ventosync::hvac;
  Coordinator c;
  Decision d = c.evaluate(hvac_inputs(true, true, std::numeric_limits<float>::quiet_NaN(), 0));
  TEST_ASSERT(d.state == State::SUSPENDED_NO_CO2);
  TEST_ASSERT(!d.restrict_levels);
  TEST_ASSERT(!d.suppress_humidity);
  TEST_ASSERT(d.lock_eco_mode); // AC still active → no summer bypass
  return true;
}

// T-7i: Mold guard — high indoor rH lifts the restrictions only when ventilation can dry
bool test_hvac_mold_guard() {
  using namespace ventosync::hvac;
  Coordinator c;
  ventosync::hvac::Inputs in = hvac_inputs(true, true, 900.0f, 0);
  in.indoor_rh_percent = 72.0f;
  in.ventilation_can_dry = false; // Outdoor air muggier → ventilating would not help
  Decision d = c.evaluate(in);
  TEST_ASSERT(d.state == State::THROTTLED);

  in.ventilation_can_dry = true;
  d = c.evaluate(in);
  TEST_ASSERT(d.state == State::EMERGENCY_HUMIDITY);
  TEST_ASSERT(!d.restrict_levels);
  TEST_ASSERT(!d.suppress_humidity);

  // Hysteresis: 67 % keeps the latch, 65 % releases it
  in.indoor_rh_percent = 67.0f;
  d = c.evaluate(in);
  TEST_ASSERT(d.state == State::EMERGENCY_HUMIDITY);
  in.indoor_rh_percent = 65.0f;
  d = c.evaluate(in);
  TEST_ASSERT(d.state == State::THROTTLED);

  // CO2 emergency has priority over the mold guard in the reported state
  in.indoor_rh_percent = 80.0f;
  in.co2_ppm = 1600.0f;
  d = c.evaluate(in);
  TEST_ASSERT(d.state == State::EMERGENCY_CO2);
  return true;
}

// Minimal stand-in for esphome::PeerState (only the fields the fusion reads)
struct TestPeer {
  uint32_t last_seen_ms;
  float pid_demand;
  float room_co2;
  float room_humidity;
  float room_temp;
  bool hvac_ac_active = false;
  bool window_open = false;
  bool presence = false;
  uint8_t device_id = 2;
  uint8_t vacation_pre_mode_index = ventosync::room::VACATION_SNAPSHOT_NONE;
  uint8_t vacation_pre_intensity = 0;
};

// T-7k: Room-wide CO2 fusion — max of local + fresh peers, stale/mock values rejected
bool test_room_co2_fusion() {
  using namespace ventosync::room;
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const uint32_t now = 1000000u;
  std::vector<TestPeer> peers = {
    {now - 1000u, nan, 1400.0f, nan, nan},                        // fresh, high
    {now - PEER_DATA_MAX_AGE_MS - 1u, nan, 2500.0f, nan, nan},    // stale → ignored
    {now - 500u, nan, 0.0f, nan, nan},                            // mock sensor → ignored
  };
  // Peer higher than local → peer wins
  TEST_ASSERT(std::abs(room_max_co2(900.0f, peers, now) - 1400.0f) < 0.01f);
  // Local higher than peer → local wins
  TEST_ASSERT(std::abs(room_max_co2(1600.0f, peers, now) - 1600.0f) < 0.01f);
  // No local sensor → fresh peer
  TEST_ASSERT(std::abs(room_max_co2(nan, peers, now) - 1400.0f) < 0.01f);
  // Only stale / invalid peers and no local → NaN
  peers.erase(peers.begin());
  TEST_ASSERT(std::isnan(room_max_co2(nan, peers, now)));
  TEST_ASSERT(std::isnan(room_max_co2(0.0f, peers, now)));
  // millis() wrap-around: peer seen just before the overflow is still fresh
  std::vector<TestPeer> wrap = {{0xFFFFFF00u, nan, 1200.0f, nan, nan}};
  TEST_ASSERT(std::abs(room_max_co2(nan, wrap, 0x00000100u) - 1200.0f) < 0.01f);

  // Room CO2 feeds the coordinator: device without sensor still throttles / escalates
  using namespace ventosync::hvac;
  std::vector<TestPeer> room = {{now - 1000u, nan, 1000.0f, nan, nan}};
  Coordinator c;
  ventosync::hvac::Inputs in = hvac_inputs(true, true, room_max_co2(nan, room, now), 0);
  TEST_ASSERT(c.evaluate(in).state == State::THROTTLED);
  room[0].room_co2 = 1600.0f;
  in.co2_ppm = room_max_co2(nan, room, now);
  TEST_ASSERT(c.evaluate(in).state == State::EMERGENCY_CO2);
  in.co2_ppm = room_max_co2(nan, room, now + PEER_DATA_MAX_AGE_MS * 2);
  TEST_ASSERT(c.evaluate(in).state == State::SUSPENDED_NO_CO2);
  return true;
}

// T-7l: Room-wide demand fusion — no feedback loop, stale demand expires
bool test_room_demand_fusion() {
  using namespace ventosync::room;
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const uint32_t now = 1000000u;

  // max_valid ignores NaN operands
  TEST_ASSERT(std::abs(max_valid(nan, 0.3f) - 0.3f) < 1e-6f);
  TEST_ASSERT(std::abs(max_valid(0.7f, nan) - 0.7f) < 1e-6f);
  TEST_ASSERT(std::isnan(max_valid(nan, nan)));

  // Highest fresh peer demand wins; NaN (no sensor) and stale peers ignored; clamped to 1.0
  std::vector<TestPeer> peers = {
    {now - 1000u, 0.2f, nan, nan, nan},
    {now - 2000u, nan, nan, nan, nan},                          // sensorless peer
    {now - PEER_DATA_MAX_AGE_MS - 1u, 0.9f, nan, nan, nan},     // stale
  };
  TEST_ASSERT(std::abs(room_max_peer_demand(peers, now) - 0.2f) < 1e-6f);
  peers[0].pid_demand = 1.7f;
  TEST_ASSERT(std::abs(room_max_peer_demand(peers, now) - 1.0f) < 1e-6f);
  peers[0].pid_demand = -0.1f;
  TEST_ASSERT(std::isnan(room_max_peer_demand(peers, now)));

  // Feedback-loop regression (0.10.20 bug): sensor device S and sensorless
  // master M. Each device broadcasts only its LOCAL demand, so once S's CO2
  // drops, M follows within one heartbeat and nothing latches at 1.0.
  float s_local = 1.0f;          // S: CO2 spike
  const float m_local = nan;     // M: no sensors → broadcasts NaN
  for (int round = 0; round < 3; ++round) {
    std::vector<TestPeer> seen_by_m = {{now, s_local, nan, nan, nan}};
    std::vector<TestPeer> seen_by_s = {{now, m_local, nan, nan, nan}};
    const float m_eff = max_valid(m_local, room_max_peer_demand(seen_by_m, now));
    const float s_eff = max_valid(s_local, room_max_peer_demand(seen_by_s, now));
    if (round == 0) {
      TEST_ASSERT(std::abs(m_eff - 1.0f) < 1e-6f);  // M adopts the spike
    } else {
      TEST_ASSERT(std::abs(m_eff - 0.1f) < 1e-6f);  // M follows the drop
      TEST_ASSERT(std::abs(s_eff - 0.1f) < 1e-6f);  // S is not pulled back up
    }
    s_local = 0.1f;              // CO2 back to normal after the first round
  }
  return true;
}

// T-7m: Room-wide humidity for the mold guard — wettest spot with matching temperature
bool test_room_humidity_fusion() {
  using namespace ventosync::room;
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const uint32_t now = 1000000u;
  std::vector<TestPeer> peers = {
    {now - 1000u, nan, nan, 72.0f, 19.5f},
    {now - PEER_DATA_MAX_AGE_MS - 1u, nan, nan, 95.0f, 18.0f},  // stale
    {now - 1000u, nan, nan, 120.0f, 20.0f},                     // implausible
  };
  // Device without humidity sensor uses the peer value and the peer's temperature
  HumiditySource h = room_max_humidity(nan, 22.0f, peers, now);
  TEST_ASSERT(std::abs(h.rh_percent - 72.0f) < 0.01f);
  TEST_ASSERT(std::abs(h.temp_c - 19.5f) < 0.01f);
  TEST_ASSERT(h.from_peer);
  // Wetter local sensor wins and keeps the local temperature
  h = room_max_humidity(80.0f, 22.0f, peers, now);
  TEST_ASSERT(std::abs(h.rh_percent - 80.0f) < 0.01f);
  TEST_ASSERT(std::abs(h.temp_c - 22.0f) < 0.01f);
  TEST_ASSERT(!h.from_peer);
  // Nothing usable → NaN
  peers.erase(peers.begin());
  h = room_max_humidity(nan, 22.0f, peers, now);
  TEST_ASSERT(std::isnan(h.rh_percent));
  return true;
}

// T-7n: AC state pushed by HA — expiry, API link and room-wide peer flag
bool test_hvac_ac_state_sources() {
  using namespace ventosync::hvac;
  Coordinator c;
  // Fresh local push → throttled
  Inputs in = hvac_inputs(true, true, 900.0f, 0);
  in.ac_state_age_ms = AC_STATE_MAX_AGE_MS;
  TEST_ASSERT(local_ac_active(in));
  TEST_ASSERT(c.evaluate(in).state == State::THROTTLED);
  // Expired push → treated as inactive (release after the debounce delay)
  in.ac_state_age_ms = AC_STATE_MAX_AGE_MS + 1;
  TEST_ASSERT(!local_ac_active(in));
  in.now_ms = 1000;
  TEST_ASSERT(c.evaluate(in).state == State::THROTTLED); // debounce running
  in.now_ms = 1000 + AC_RELEASE_DELAY_MS;
  TEST_ASSERT(c.evaluate(in).state == State::STANDBY);
  // API link down → local state ignored
  in = hvac_inputs(true, true, 900.0f, 0);
  in.ha_connected = false;
  TEST_ASSERT(!local_ac_active(in));
  // ...but a fresh peer reporting its own HA AC state keeps the room throttled
  in.peer_ac_active = true;
  Coordinator c2;
  TEST_ASSERT(c2.evaluate(in).state == State::THROTTLED);
  // Never pushed → inactive
  in = hvac_inputs(true, false, 900.0f, 0);
  in.ac_has_state = false;
  Coordinator c3;
  TEST_ASSERT(c3.evaluate(in).state == State::STANDBY);

  // Peer AC flag fusion: only fresh peers count
  const uint32_t now = 1000000u;
  std::vector<TestPeer> peers = {{now - 1000u, 0.0f, 0.0f, 0.0f, 0.0f, false}};
  TEST_ASSERT(!ventosync::room::any_fresh_peer_ac_active(peers, now));
  peers.push_back({now - ventosync::room::PEER_DATA_MAX_AGE_MS - 1u, 0.0f, 0.0f, 0.0f, 0.0f, true});
  TEST_ASSERT(!ventosync::room::any_fresh_peer_ac_active(peers, now)); // stale
  peers.push_back({now - 2000u, 0.0f, 0.0f, 0.0f, 0.0f, true});
  TEST_ASSERT(ventosync::room::any_fresh_peer_ac_active(peers, now));
  return true;
}

// T-7o: Config values are clamped to the HA slider ranges
bool test_hvac_config_ranges() {
  using namespace ventosync::hvac;
  Coordinator c;
  Inputs in = hvac_inputs(true, true, 900.0f, 0);
  in.co2_threshold_ppm = 5000.0f;   // e.g. from an old peer / NVS leftover
  in.emergency_co2_ppm = 400.0f;
  Decision d = c.evaluate(in);
  TEST_ASSERT(std::abs(d.co2_setpoint - static_cast<float>(CO2_THRESHOLD_MAX_PPM)) < 0.01f);
  in.co2_threshold_ppm = 100.0f;
  d = c.evaluate(in);
  TEST_ASSERT(std::abs(d.co2_setpoint - static_cast<float>(CO2_THRESHOLD_MIN_PPM)) < 0.01f);
  TEST_ASSERT(in_range(1200, CO2_THRESHOLD_MIN_PPM, CO2_THRESHOLD_MAX_PPM));
  TEST_ASSERT(!in_range(5000, CO2_THRESHOLD_MIN_PPM, CO2_THRESHOLD_MAX_PPM));
  TEST_ASSERT(!in_range(6, MAX_FAN_LEVEL_CONFIG_MIN, MAX_FAN_LEVEL_CONFIG_MAX));
  // Emergency below the minimum is lifted to EMERGENCY_CO2_MIN_PPM (and the margin)
  in.co2_threshold_ppm = 1000.0f;
  in.emergency_co2_ppm = 400.0f;
  in.co2_ppm = static_cast<float>(EMERGENCY_CO2_MIN_PPM) - 1.0f;
  Coordinator c2;
  TEST_ASSERT(c2.evaluate(in).state == State::THROTTLED);
  in.co2_ppm = static_cast<float>(EMERGENCY_CO2_MIN_PPM);
  TEST_ASSERT(c2.evaluate(in).state == State::EMERGENCY_CO2);

  // Fusion window follows the ESP-NOW heartbeat interval
  using ventosync::room::fusion_max_age_ms;
  TEST_ASSERT(fusion_max_age_ms(60000u, 900000u) == ventosync::room::PEER_DATA_MAX_AGE_MS);
  TEST_ASSERT(fusion_max_age_ms(300000u, 900000u) == 630000u);
  TEST_ASSERT(fusion_max_age_ms(21600000u, 900000u) == 900000u); // capped at the peer timeout

  // Heartbeat interval: slider range 1-5 min, older firmware sent up to 360 min
  using ventosync::room::clamp_sync_interval_min;
  TEST_ASSERT(clamp_sync_interval_min(1.0f) == 1);
  TEST_ASSERT(clamp_sync_interval_min(5.0f) == 5);
  TEST_ASSERT(clamp_sync_interval_min(100.0f) == 5);
  TEST_ASSERT(clamp_sync_interval_min(0.0f) == 1);
  TEST_ASSERT(clamp_sync_interval_min(NAN) == 1);
  return true;
}

// T-7p: Auto level mapping — window always enforced (HVAC cap regression)
bool test_auto_target_level() {
  // Normal mapping 2..7
  TEST_ASSERT(VentilationLogic::calculate_auto_target_level(0.0f, 2, 2, 7) == 2);
  TEST_ASSERT(VentilationLogic::calculate_auto_target_level(1.0f, 2, 2, 7) == 7);
  // Hysteresis: small demand change around level 4 (center 0.4) holds
  TEST_ASSERT(VentilationLogic::calculate_auto_target_level(0.45f, 4, 2, 7) == 4);
  TEST_ASSERT(VentilationLogic::calculate_auto_target_level(0.70f, 4, 2, 7) == 6);
  // Regression: running at 6, AC cap shrinks the window to 1..3 — the hold
  // path used to return the unclamped level 6 for any demand >= 0.625
  for (float demand : {0.0f, 0.3f, 0.63f, 0.8f, 1.0f}) {
    const int t = VentilationLogic::calculate_auto_target_level(demand, 6, 1, 3);
    TEST_ASSERT(t >= 1 && t <= 3);
  }
  TEST_ASSERT(VentilationLogic::calculate_auto_target_level(0.8f, 6, 1, 3) == 3);
  // Window grows back (AC off: min 1 -> 2): level 1 is lifted into the window
  TEST_ASSERT(VentilationLogic::calculate_auto_target_level(0.0f, 1, 2, 7) == 2);
  // Degenerate / invalid inputs
  TEST_ASSERT(VentilationLogic::calculate_auto_target_level(0.5f, 5, 3, 3) == 3);
  TEST_ASSERT(VentilationLogic::calculate_auto_target_level(0.5f, 5, 7, 2) >= 2);  // swapped window
  TEST_ASSERT(VentilationLogic::calculate_auto_target_level(std::numeric_limits<float>::quiet_NaN(), 5, 2, 7) >= 2);
  TEST_ASSERT(VentilationLogic::calculate_auto_target_level(5.0f, 2, 2, 7) == 7); // demand clamped
  return true;
}

// T-7q: Window Guard inputs — HA push expiry / API link and room-wide peer flag
bool test_window_guard_inputs() {
  using namespace ventosync::room;
  HaPushedFlag w;
  // Never pushed -> closed
  TEST_ASSERT(!w.active(1000u, true));
  TEST_ASSERT(w.age_ms(1000u) == UINT32_MAX);
  // Push "open": change reported, active while fresh and connected
  TEST_ASSERT(w.set(true, 1000u));
  TEST_ASSERT(!w.set(true, 2000u)); // same value -> no change
  TEST_ASSERT(w.active(2000u + HA_PUSH_MAX_AGE_MS, true));
  // Expired or API down -> reads as closed (fan never stays stopped forever)
  TEST_ASSERT(!w.active(2001u + HA_PUSH_MAX_AGE_MS, true));
  TEST_ASSERT(!w.active(3000u, false));
  // Wrap-around of millis()
  HaPushedFlag wrap;
  wrap.set(true, 0xFFFFFF00u);
  TEST_ASSERT(wrap.active(0x00000100u, true));
  // Push "closed"
  TEST_ASSERT(w.set(false, 5000u));
  TEST_ASSERT(!w.active(5000u, true));

  // Room-wide: any fresh peer reporting its own "open" counts, stale ones not
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const uint32_t now = 1000000u;
  std::vector<TestPeer> peers = {{now - 1000u, nan, nan, nan, nan, false, false}};
  TEST_ASSERT(!any_fresh_peer_window_open(peers, now));
  peers.push_back({now - PEER_DATA_MAX_AGE_MS - 1u, nan, nan, nan, nan, false, true});
  TEST_ASSERT(!any_fresh_peer_window_open(peers, now));
  peers.push_back({now - 500u, nan, nan, nan, nan, true, true});
  TEST_ASSERT(any_fresh_peer_window_open(peers, now));
  TEST_ASSERT(any_fresh_peer_ac_active(peers, now));
  return true;
}

// T-7r: Room-wide radar presence — off-delay hold and peer flag
bool test_room_presence() {
  using namespace ventosync::room;
  PresenceHold h;
  TEST_ASSERT(!h.update(false, 1000u));                 // never seen
  TEST_ASSERT(h.update(true, 2000u));                   // rising edge immediate
  TEST_ASSERT(h.update(false, 2000u + PRESENCE_HOLD_MS - 1u)); // still held
  TEST_ASSERT(!h.update(false, 2000u + PRESENCE_HOLD_MS));     // released
  PresenceHold wrap;
  wrap.update(true, 0xFFFFFF00u);
  TEST_ASSERT(wrap.update(false, 0x00000100u));         // millis() wrap-safe

  const float nan = std::numeric_limits<float>::quiet_NaN();
  const uint32_t now = 1000000u;
  std::vector<TestPeer> peers = {{now - 1000u, nan, nan, nan, nan, false, false, false}};
  TEST_ASSERT(!any_fresh_peer_presence(peers, now));
  peers.push_back({now - PEER_DATA_MAX_AGE_MS - 1u, nan, nan, nan, nan, false, false, true});
  TEST_ASSERT(!any_fresh_peer_presence(peers, now));    // stale peer
  peers.push_back({now - 500u, nan, nan, nan, nan, false, false, true});
  TEST_ASSERT(any_fresh_peer_presence(peers, now));
  return true;
}

// T-7s: Held reading — stand-in for a temporarily unmeasurable temperature
bool test_held_reading() {
  using namespace ventosync::room;
  const float nan = std::numeric_limits<float>::quiet_NaN();
  HeldReading r;
  TEST_ASSERT(std::isnan(r.get(1000u)));            // nothing stored
  r.store(18.5f, 1000u);
  r.store(nan, 5000u);                              // NaN is ignored
  TEST_ASSERT(std::abs(r.get(1000u + HELD_READING_MAX_AGE_MS) - 18.5f) < 1e-6f);
  TEST_ASSERT(std::isnan(r.get(1001u + HELD_READING_MAX_AGE_MS)));  // expired
  r.store(21.0f, 0xFFFFFF00u);
  TEST_ASSERT(std::abs(r.get(0x00000100u) - 21.0f) < 1e-6f);        // wrap-safe
  return true;
}

// ============================================================
// T-7v: Vacation snapshot shared by the room leader — a follower may snapshot
// the vacation state itself (the leader's MSG_STATE can beat its own HA push),
// so it adopts the leader's snapshot for the "Master gone" restore fallback.
// ============================================================
bool test_vacation_snapshot() {
  using namespace ventosync::room;
  const uint32_t now = 1000000u;

  // Field validation: only mode 0-4 and level 1-10 count as a snapshot
  VacationSnapshot v;
  TEST_ASSERT(!v.valid());                       // sentinel default
  v.mode_index = 0; v.intensity = 1;  TEST_ASSERT(v.valid());
  v.mode_index = 4; v.intensity = 10; TEST_ASSERT(v.valid());
  v.mode_index = 5; v.intensity = 3;  TEST_ASSERT(!v.valid());   // mode out of range
  v.mode_index = 2; v.intensity = 0;  TEST_ASSERT(!v.valid());   // level out of range
  v.mode_index = 2; v.intensity = 11; TEST_ASSERT(!v.valid());

  // No peers / only followers (sentinel) -> nothing to adopt
  std::vector<TestPeer> peers;
  TEST_ASSERT(!leader_vacation_snapshot(peers, now).valid());
  peers.push_back({now - 1000u, 0.0f, 0.0f, 0.0f, 0.0f});        // follower, sentinel
  TEST_ASSERT(!leader_vacation_snapshot(peers, now).valid());

  // One fresh leader -> its snapshot is adopted
  TestPeer master{now - 1000u, 0.0f, 0.0f, 0.0f, 0.0f};
  master.device_id = 1; master.vacation_pre_mode_index = 0; master.vacation_pre_intensity = 5;
  peers.push_back(master);
  auto got = leader_vacation_snapshot(peers, now);
  TEST_ASSERT(got.valid() && got.mode_index == 0 && got.intensity == 5);

  // Stale leader is ignored
  peers.back().last_seen_ms = now - PEER_DATA_MAX_AGE_MS - 1u;
  TEST_ASSERT(!leader_vacation_snapshot(peers, now).valid());
  peers.back().last_seen_ms = now - 1000u;                        // fresh again

  // Split brain: two devices claim to lead -> the Master (lowest ID) wins
  TestPeer other{now - 500u, 0.0f, 0.0f, 0.0f, 0.0f};
  other.device_id = 3; other.vacation_pre_mode_index = 3; other.vacation_pre_intensity = 9;
  peers.push_back(other);
  got = leader_vacation_snapshot(peers, now);
  TEST_ASSERT(got.valid() && got.mode_index == 0 && got.intensity == 5);

  // A leader broadcasting an out-of-range snapshot is rejected, the other wins
  peers[1].vacation_pre_mode_index = 7;                           // corrupt master value
  got = leader_vacation_snapshot(peers, now);
  TEST_ASSERT(got.valid() && got.mode_index == 3 && got.intensity == 9);

  return true;
}

// ============================================================
// T-7u: Mode-switch hold-off — the window after switching into Smart-Automatik
// during which the stale PID output must not drive the fan (and must not be
// broadcast to the room either). Wrap-safe across the millis() rollover.
// ============================================================
bool test_mode_switch_holdoff() {
  using ventosync::room::Holdoff;
  constexpr uint32_t DUR = 15000u;

  // Never armed -> never active
  Holdoff h;
  TEST_ASSERT(!h.active(0u, DUR));
  TEST_ASSERT(!h.active(999999u, DUR));

  // Armed -> active for exactly the configured duration
  h.arm(100000u);
  TEST_ASSERT(h.active(100000u, DUR));            // same millisecond
  TEST_ASSERT(h.active(100000u + DUR - 1u, DUR)); // last ms inside the window
  TEST_ASSERT(!h.active(100000u + DUR, DUR));     // boundary is exclusive
  TEST_ASSERT(!h.active(100000u + DUR + 5000u, DUR)); // stays disarmed

  // Re-arming restarts the window (every mode switch re-triggers it)
  h.arm(200000u);
  TEST_ASSERT(h.active(200000u + 1000u, DUR));
  h.arm(205000u);
  TEST_ASSERT(h.active(205000u + DUR - 1u, DUR)); // counted from the re-arm
  TEST_ASSERT(!h.active(205000u + DUR, DUR));

  // Wrap-safe: armed just before the millis() rollover
  Holdoff w;
  const uint32_t near_wrap = 0xFFFFFF00u; // 256 ms before the wrap
  w.arm(near_wrap);
  TEST_ASSERT(w.active(near_wrap + 100u, DUR));        // still before the wrap
  TEST_ASSERT(w.active(static_cast<uint32_t>(near_wrap + 1000u), DUR));  // wrapped, inside
  TEST_ASSERT(!w.active(static_cast<uint32_t>(near_wrap + DUR), DUR));   // wrapped, expired

  return true;
}

// ============================================================
// T-7t: Stoßlüftung — one-way bursts, direction inverted every second burst,
// schedule alignment via the remaining super-cycle time (Master sync).
// ============================================================
bool test_stoss_one_way_and_sync() {
  using SM = esphome::VentilationStateMachine;
  constexpr uint32_t MIN = 60u * 1000u;
  const uint32_t t0 = 500000u;

  SM a; a.setup(); a.is_phase_a = true;  a.cycle_duration_ms = 60000;
  SM b; b.setup(); b.is_phase_a = false; b.cycle_duration_ms = 60000;
  a.set_mode(esphome::MODE_STOSSLUEFTUNG, t0);
  b.set_mode(esphome::MODE_STOSSLUEFTUNG, t0);

  // 1. First burst: one direction for the whole 15 min (no push-pull), A in / B out
  for (uint32_t t = t0 + 10000u; t < t0 + 15u * MIN - 10000u; t += 7000u) {
    a.update(t); b.update(t);
    esphome::HardwareState sa = a.get_target_state(t), sb = b.get_target_state(t);
    TEST_ASSERT(sa.fan_enabled && sb.fan_enabled);
    TEST_ASSERT(sa.direction_in == true);
    TEST_ASSERT(sb.direction_in == false);
    TEST_ASSERT(sa.ramp_factor > 0.99f);  // no direction ramps inside the burst
  }
  // Soft start / soft stop of the burst remain
  TEST_ASSERT(a.get_target_state(t0 + 1000u).ramp_factor < 0.5f);
  TEST_ASSERT(a.get_target_state(t0 + 15u * MIN - 1000u).ramp_factor < 0.5f);

  // 2. Pause
  a.update(t0 + 60u * MIN);
  TEST_ASSERT(a.get_target_state(t0 + 60u * MIN).fan_enabled == false);

  // 3. Second burst: inverted (A out / B in), third burst back to A in
  a.update(t0 + 125u * MIN); b.update(t0 + 125u * MIN);
  TEST_ASSERT(a.stoss_active_phase && a.stoss_direction_flip);
  TEST_ASSERT(a.get_target_state(t0 + 125u * MIN).direction_in == false);
  TEST_ASSERT(b.get_target_state(t0 + 125u * MIN).direction_in == true);
  a.update(t0 + 245u * MIN);
  TEST_ASSERT(a.stoss_active_phase && !a.stoss_direction_flip);
  TEST_ASSERT(a.get_target_state(t0 + 245u * MIN).direction_in == true);

  // 4. Remaining time encodes the super-cycle position
  TEST_ASSERT(a.get_remaining_duration(t0 + 245u * MIN) == SM::STOSS_SUPER_CYCLE_MS - 5u * MIN);
  TEST_ASSERT(a.get_remaining_duration(t0 + 245u * MIN) <= SM::STOSS_SUPER_CYCLE_MS);

  // 5. Rebooted slave (fresh schedule) aligns with the running schedule (second burst);
  //    b was not advanced past t1, so its anchor is still valid for these timestamps
  const uint32_t t1 = t0 + 125u * MIN;
  SM c; c.setup(); c.is_phase_a = false; c.cycle_duration_ms = 60000;
  c.set_mode(esphome::MODE_STOSSLUEFTUNG, t1);          // restored after reboot
  TEST_ASSERT(c.stoss_direction_flip == false);           // unsynced: B out, same as A
  c.set_mode(esphome::MODE_STOSSLUEFTUNG, t1, b.get_remaining_duration(t1));
  TEST_ASSERT(c.stoss_active_phase && c.stoss_direction_flip);
  TEST_ASSERT(c.get_target_state(t1).direction_in == true);  // B in while A out
  TEST_ASSERT(c.get_remaining_duration(t1) == b.get_remaining_duration(t1));

  // 6. Sync into the Master's pause
  const uint32_t t2 = t0 + 60u * MIN;
  c.set_mode(esphome::MODE_STOSSLUEFTUNG, t2, b.get_remaining_duration(t2));
  TEST_ASSERT(!c.stoss_active_phase);
  TEST_ASSERT(c.get_target_state(t2).fan_enabled == false);

  // 7. Re-selecting Stoßlüftung without a position keeps the running schedule
  const uint32_t before = c.stoss_cycle_start;
  c.set_mode(esphome::MODE_STOSSLUEFTUNG, t2 + 1000u);
  TEST_ASSERT(c.stoss_cycle_start == before);
  TEST_ASSERT(c.ventilation_duration_ms == 0);

  // 8. Invalid positions are ignored
  c.sync_stoss(t2, 0);
  c.sync_stoss(t2, SM::STOSS_SUPER_CYCLE_MS + 1u);
  TEST_ASSERT(c.stoss_cycle_start == before);

  // 9. millis() wrap: long-running schedule stays continuous
  SM w; w.setup(); w.is_phase_a = true; w.cycle_duration_ms = 60000;
  const uint32_t tw = UINT32_MAX - 10u * MIN;
  w.set_mode(esphome::MODE_STOSSLUEFTUNG, tw);
  for (uint32_t k = 1; k <= 30; ++k) w.update(tw + k * MIN);   // crosses the wrap
  TEST_ASSERT(!w.stoss_active_phase);                             // 30 min in → pause
  TEST_ASSERT(w.get_remaining_duration(tw + 30u * MIN) == SM::STOSS_SUPER_CYCLE_MS - 30u * MIN);

  return true;
}

// T-7j: Disabling the switch clears all latches; AC off clears emergencies
bool test_hvac_latch_reset() {
  using namespace ventosync::hvac;
  Coordinator c;
  Decision d = c.evaluate(hvac_inputs(true, true, 1600.0f, 0));
  TEST_ASSERT(d.state == State::EMERGENCY_CO2);
  TEST_ASSERT(c.is_co2_emergency());

  d = c.evaluate(hvac_inputs(false, true, 1600.0f, 10));
  TEST_ASSERT(d.state == State::DISABLED);
  TEST_ASSERT(!c.is_co2_emergency());
  TEST_ASSERT(!c.is_ac_active());

  // Re-enable at moderate CO2 → throttled again (no stale latch)
  d = c.evaluate(hvac_inputs(true, true, 1300.0f, 20));
  TEST_ASSERT(d.state == State::THROTTLED);
  return true;
}

// ============================================================
// [Unreleased] MODE_OFF — Lüfter gestoppt
// ============================================================
bool test_mode_off() {
  esphome::VentilationStateMachine sm;
  sm.setup();
  sm.set_mode(esphome::MODE_OFF, 0);

  esphome::HardwareState state = sm.get_target_state(0);
  TEST_ASSERT(state.fan_enabled == false);

  // Auch nach mehreren Updates bleibt der Lüfter aus
  sm.update(60000);
  state = sm.get_target_state(60000);
  TEST_ASSERT(state.fan_enabled == false);

  return true;
}

// ============================================================
// [Unreleased] MODE_VENTILATION mit Timer (get_remaining_duration)
// ============================================================
bool test_ventilation_timer() {
  esphome::VentilationStateMachine sm;
  sm.setup();

  uint32_t start = 1000;
  uint32_t duration_ms = 5 * 60 * 1000; // 5 Minuten
  sm.set_mode(esphome::MODE_VENTILATION, start, duration_ms);

  // Lüfter läuft direkt nach Start
  esphome::HardwareState state = sm.get_target_state(start);
  TEST_ASSERT(state.fan_enabled == true);

  // Verbleibende Zeit kurz nach Start ≈ 5 min
  uint32_t remaining = sm.get_remaining_duration(start + 1000);
  TEST_ASSERT(remaining > 0);
  TEST_ASSERT(remaining <= duration_ms);

  // Nach Timer-Ablauf: keine verbleibende Zeit mehr
  remaining = sm.get_remaining_duration(start + duration_ms + 1000);
  TEST_ASSERT(remaining == 0);

  // Infinite Timer (duration=0): get_remaining_duration gibt 0 zurück
  sm.set_mode(esphome::MODE_VENTILATION, start, 0);
  remaining = sm.get_remaining_duration(start + 10000);
  TEST_ASSERT(remaining == 0);

  // Infinite timer never expires and raises no expiry event
  sm.ventilation_timer_expired = false;
  sm.update(start + 48u * 3600u * 1000u);
  TEST_ASSERT(sm.current_mode == esphome::MODE_VENTILATION);
  TEST_ASSERT(!sm.ventilation_timer_expired);

  // Timer expiry: falls back to heat recovery and raises the UI event once
  esphome::VentilationStateMachine sm2;
  sm2.setup();
  sm2.set_mode(esphome::MODE_VENTILATION, start, duration_ms);
  sm2.update(start + duration_ms / 2);
  TEST_ASSERT(!sm2.ventilation_timer_expired);
  sm2.update(start + duration_ms + 1u);
  TEST_ASSERT(sm2.current_mode == esphome::MODE_ECO_RECOVERY);
  TEST_ASSERT(sm2.ventilation_timer_expired);

  return true;
}

// ============================================================
// [Unreleased] sync_time: Phasen-Offset aus ESP-NOW
// ============================================================
bool test_sync_time() {
  esphome::VentilationStateMachine sm;
  sm.setup();
  sm.cycle_duration_ms = 10000; // 10 s Halbzyklus für leichte Berechnung
  sm.is_phase_a = true;

  uint32_t now = 50000;

  // Sync auf Zielposition = 0 ms → Offset so setzen, dass Zyklus neu beginnt
  // get_cycle_pos(now + offset) soll ≈ 0 ergeben
  sm.sync_time(now, 0);
  uint32_t pos_after_sync = sm.get_cycle_pos(now);
  TEST_ASSERT(pos_after_sync < 10000); // muss innerhalb eines Halbzyklus liegen

  // Sync auf halbe Zyklusposition → Offset verschiebt Phase
  sm.sync_time(now, 5000);
  pos_after_sync = sm.get_cycle_pos(now);
  TEST_ASSERT(pos_after_sync <
              sm.cycle_duration_ms * 2); // innerhalb eines vollen Zyklus

  return true;
}

bool test_stosslueftung_cycle() {
  esphome::VentilationStateMachine sm;
  sm.setup();

  uint32_t start_time = 100000;
  sm.set_mode(esphome::MODE_STOSSLUEFTUNG, start_time);

  // 1. Initial State: Active (Fan ON)
  esphome::HardwareState state = sm.get_target_state(start_time);
  TEST_ASSERT(state.fan_enabled == true);
  TEST_ASSERT(sm.stoss_active_phase == true);

  // 2. Advance 14 minutes -> Still Active
  sm.update(start_time + 14 * 60 * 1000);
  state = sm.get_target_state(start_time + 14 * 60 * 1000);
  TEST_ASSERT(state.fan_enabled == true);

  // 3. Advance 16 minutes -> Pause (Fan OFF)
  sm.update(start_time + 16 * 60 * 1000);
  state = sm.get_target_state(start_time + 16 * 60 * 1000);
  TEST_ASSERT(state.fan_enabled == false);
  TEST_ASSERT(sm.stoss_active_phase == false);

  // 4. Advance 119 minutes (Total) -> Still Pause
  sm.update(start_time + 119 * 60 * 1000);
  state = sm.get_target_state(start_time + 119 * 60 * 1000);
  TEST_ASSERT(state.fan_enabled == false);

  // 5. Advance 121 minutes (Total) -> New Cycle (Fan ON, Direction Flipped)
  sm.update(start_time + 121 * 60 * 1000);
  state = sm.get_target_state(start_time + 121 * 60 * 1000);
  TEST_ASSERT(state.fan_enabled == true);
  TEST_ASSERT(sm.stoss_active_phase == true);
  TEST_ASSERT(sm.stoss_direction_flip == true);

  return true;
}

bool test_phase_logic() {
  esphome::VentilationStateMachine sm;
  sm.setup();
  sm.cycle_duration_ms = 1000; // 1 second for easy math
  sm.is_phase_a = true;

  // t=0 -> Phase A Active (0-1000)
  // Group A (is_phase_a=true) should be IN
  sm.update(0);
  esphome::HardwareState state = sm.get_target_state(0);
  TEST_ASSERT(sm.global_phase == true);
  TEST_ASSERT(state.direction_in == true);

  // t=1100 -> Phase B Active (1000-2000)
  // Group A should be OUT
  sm.update(1100);
  state = sm.get_target_state(1100);
  TEST_ASSERT(sm.global_phase == false);
  TEST_ASSERT(state.direction_in == false);

  return true;
}

// Dashboard peer cards: a peer's direction follows our synced cycle and its
// own phase group — opposite to ours in WRG for the other group, never the
// packet's phase_state (same for both groups, up to a heartbeat old).
bool test_peer_direction() {
  esphome::VentilationStateMachine sm;
  sm.setup();
  sm.cycle_duration_ms = 1000;
  sm.is_phase_a = true;
  bool in = false;

  // WRG, global phase A: group A in, group B out — and inverted after the flip
  sm.set_mode(esphome::MODE_ECO_RECOVERY, 0, 0);
  sm.update(0);
  TEST_ASSERT(sm.peer_direction_in(esphome::MODE_ECO_RECOVERY, true, 0, in) && in);
  TEST_ASSERT(sm.peer_direction_in(esphome::MODE_ECO_RECOVERY, false, 0, in) && !in);
  sm.update(1100);
  TEST_ASSERT(sm.peer_direction_in(esphome::MODE_ECO_RECOVERY, true, 1100, in) && !in);
  TEST_ASSERT(sm.peer_direction_in(esphome::MODE_ECO_RECOVERY, false, 1100, in) && in);
  // Our own direction uses the same rule
  TEST_ASSERT(sm.get_target_state(1100).direction_in == sm.direction_in_for(true));

  // A cyclic mode that differs from ours: unknown; Durchlüften only depends on the phase
  TEST_ASSERT(!sm.peer_direction_in(esphome::MODE_STOSSLUEFTUNG, true, 1100, in));
  TEST_ASSERT(!sm.peer_direction_in(esphome::MODE_OFF, true, 1100, in));
  TEST_ASSERT(sm.peer_direction_in(esphome::MODE_VENTILATION, true, 1100, in) && in);
  TEST_ASSERT(sm.peer_direction_in(esphome::MODE_VENTILATION, false, 1100, in) && !in);

  // Aus: the fan stands
  sm.set_mode(esphome::MODE_OFF, 2000, 0);
  TEST_ASSERT(!sm.peer_direction_in(esphome::MODE_OFF, true, 2000, in));

  // Stoßlüftung: first burst A in / B out, nothing during the pause
  sm.set_mode(esphome::MODE_STOSSLUEFTUNG, 3000, 0);
  sm.update(3000);
  TEST_ASSERT(sm.peer_direction_in(esphome::MODE_STOSSLUEFTUNG, true, 3000, in) && in);
  TEST_ASSERT(sm.peer_direction_in(esphome::MODE_STOSSLUEFTUNG, false, 3000, in) && !in);
  const uint32_t pause = 3000 + esphome::VentilationStateMachine::STOSS_ACTIVE_MS + 1000;
  sm.update(pause);
  TEST_ASSERT(!sm.peer_direction_in(esphome::MODE_STOSSLUEFTUNG, true, pause, in));

  return true;
}

// ============================================================
// T-1: set_mode() — K-3 Fix Regression (Early-Return Logic)
// Validates that the removed 'changed' variable doesn't alter
// behavior, and that ventilation_start_time is correctly reset
// when duration changes within the same mode.
// ============================================================
bool test_set_mode_early_return() {
  esphome::VentilationStateMachine sm;
  sm.setup();

  // --- Fall 1: Gleicher Mode, gleiche Duration → no-op (Early-Return) ---
  uint32_t now = 10000;
  sm.set_mode(esphome::MODE_ECO_RECOVERY, now, 0);
  uint32_t saved_start = sm.ventilation_start_time;

  sm.set_mode(esphome::MODE_ECO_RECOVERY, now + 5000, 0);
  // Must be a no-op: ventilation_start_time must NOT change
  TEST_ASSERT(sm.ventilation_start_time == saved_start);
  TEST_ASSERT(sm.current_mode == esphome::MODE_ECO_RECOVERY);

  // --- Fall 2: Gleicher Mode (VENTILATION), andere Duration → Update ---
  // This is the key regression test for K-3:
  // ventilation_start_time MUST be reset when duration changes.
  now = 20000;
  sm.set_mode(esphome::MODE_VENTILATION, now, 30000);
  TEST_ASSERT(sm.ventilation_start_time == now);
  TEST_ASSERT(sm.ventilation_duration_ms == 30000);

  uint32_t now2 = now + 5000; // 5s later
  sm.set_mode(esphome::MODE_VENTILATION, now2, 60000);
  // Duration changed → must NOT early-return
  TEST_ASSERT(sm.ventilation_duration_ms == 60000);
  // ventilation_start_time must be refreshed to now2
  TEST_ASSERT(sm.ventilation_start_time == now2);

  // --- Joining a peer's running timer keeps the configured duration ---
  esphome::VentilationStateMachine joined;
  joined.sync_ventilation(100, 600000, 1800000);  // start lies before millis() 0
  TEST_ASSERT(joined.ventilation_duration_ms == 1800000);
  TEST_ASSERT(joined.get_remaining_duration(100) == 600000);
  joined.update(600100);
  TEST_ASSERT(joined.current_mode == esphome::MODE_VENTILATION);
  joined.update(600101);
  TEST_ASSERT(joined.current_mode == esphome::MODE_ECO_RECOVERY);
  TEST_ASSERT(joined.ventilation_timer_expired);
  // Firmware < 1.1.7: truncated duration below the remaining time
  joined.sync_ventilation(700000, 90000, 60000);
  TEST_ASSERT(joined.get_remaining_duration(700000) == 90000);
  // Continuous operation
  joined.sync_ventilation(700000, 0, 0);
  joined.update(80000000);
  TEST_ASSERT(joined.current_mode == esphome::MODE_VENTILATION);

  // --- Fall 3: Anderer Mode, gleiche Duration → Update ---
  now = 30000;
  sm.set_mode(esphome::MODE_ECO_RECOVERY, now, 0);
  TEST_ASSERT(sm.current_mode == esphome::MODE_ECO_RECOVERY);

  sm.set_mode(esphome::MODE_VENTILATION, now + 1000, 0);
  TEST_ASSERT(sm.current_mode == esphome::MODE_VENTILATION);
  TEST_ASSERT(sm.ventilation_start_time == now + 1000);

  // --- Fall 4: MODE_OFF → kein Stoßlüftungs-Timer-Reset ---
  sm.stoss_cycle_start = 99999; // Arbitrary value
  sm.set_mode(esphome::MODE_OFF, 40000, 0);
  TEST_ASSERT(sm.current_mode == esphome::MODE_OFF);
  TEST_ASSERT(sm.stoss_cycle_start == 99999); // Must not be touched

  // --- Fall 5: MODE_STOSSLUEFTUNG → Timer und Flags korrekt ---
  sm.set_mode(esphome::MODE_STOSSLUEFTUNG, 50000, 0);
  TEST_ASSERT(sm.stoss_cycle_start == 50000);
  TEST_ASSERT(sm.stoss_active_phase == true);
  TEST_ASSERT(sm.stoss_direction_flip == false);

  return true;
}

// ============================================================
// T-2: get_cycle_pos() — K-4 Fix Regression (Div-by-Zero Guard)
// Validates that cycle_duration_ms == 0 returns 0 instead of
// crashing, and that the overflow guard for period = ms*2 works.
// ============================================================
bool test_get_cycle_pos_guards() {
  esphome::VentilationStateMachine sm;
  sm.setup();

  // --- Fall 1: cycle_duration_ms == 0 → return 0, no crash ---
  sm.cycle_duration_ms = 0;
  TEST_ASSERT(sm.get_cycle_pos(0) == 0);
  TEST_ASSERT(sm.get_cycle_pos(50000) == 0);
  TEST_ASSERT(sm.get_cycle_pos(UINT32_MAX) == 0);

  // --- Fall 2: Normalbetrieb → korrekte Position ---
  sm.cycle_duration_ms = 10000; // 10s half-cycle, 20s full period
  sm.time_offset_ms = 0;
  // pos = now % (10000 * 2) = now % 20000
  TEST_ASSERT(sm.get_cycle_pos(0) == 0);
  TEST_ASSERT(sm.get_cycle_pos(5000) == 5000);
  TEST_ASSERT(sm.get_cycle_pos(15000) == 15000);
  TEST_ASSERT(sm.get_cycle_pos(20000) == 0); // Wrap at period boundary
  TEST_ASSERT(sm.get_cycle_pos(25000) == 5000); // After one full period

  // --- Fall 3: Mit negativem time_offset ---
  sm.time_offset_ms = -3000;
  // raw_pos = 5000 + (-3000) = 2000, mod 20000 = 2000
  TEST_ASSERT(sm.get_cycle_pos(5000) == 2000);
  // raw_pos = 1000 + (-3000) = -2000, mod 20000 → -2000 + 20000 = 18000
  TEST_ASSERT(sm.get_cycle_pos(1000) == 18000);

  // --- Fall 4: Overflow guard (cycle_duration_ms nahe UINT32_MAX/2) ---
  // period = ms * 2 would overflow if ms > UINT32_MAX/2
  sm.cycle_duration_ms = (UINT32_MAX / 2) + 1; // 2147483648
  // period = 2147483648 * 2 = 4294967296 → overflows to 0
  // Guard: period < cycle_duration_ms → return 0
  TEST_ASSERT(sm.get_cycle_pos(50000) == 0);

  return true;
}

// ============================================================
// T-5: set_cycle_duration() — K-1 + H-3 Fix Regression
// Validates proportional position preservation, ms=0 guard,
// and the int64→int32 clamp for time_offset_ms.
// ============================================================
bool test_set_cycle_duration_guards() {
  esphome::VentilationStateMachine sm;
  sm.setup();

  // --- Fall 1: ms == 0 → Early-Return, no change ---
  sm.cycle_duration_ms = 70000;
  sm.set_cycle_duration(10000, 0);
  TEST_ASSERT(sm.cycle_duration_ms == 70000); // Unchanged

  // --- Fall 2: Same value → Early-Return ---
  sm.set_cycle_duration(10000, 70000);
  TEST_ASSERT(sm.cycle_duration_ms == 70000); // Still unchanged

  // --- Fall 3: First-time init (cycle_duration_ms == 0) ---
  sm.cycle_duration_ms = 0;
  sm.set_cycle_duration(10000, 50000);
  TEST_ASSERT(sm.cycle_duration_ms == 50000);

  // --- Fall 4: Proportional position — Phase A midpoint ---
  // Start with 70s cycle, position at midpoint of phase A
  sm.cycle_duration_ms = 70000;
  sm.time_offset_ms = 0;
  // At now=35000: get_cycle_pos(35000) = 35000 (midpoint of phase A)
  // Change to 50000ms cycle
  // Expected: old_pos=35000, old_half=70000, in phase A
  // new_pos = 35000 * 50000 / 70000 = 25000
  sm.set_cycle_duration(35000, 50000);
  uint32_t new_pos = sm.get_cycle_pos(35000);
  TEST_ASSERT(sm.cycle_duration_ms == 50000);
  // Position should be proportionally mapped (~25000)
  TEST_ASSERT(new_pos >= 24000 && new_pos <= 26000);

  // --- Fall 5: Proportional position — Phase B midpoint ---
  sm.cycle_duration_ms = 70000;
  sm.time_offset_ms = 0;
  // At now=105000: cycle_pos = 105000 % 140000 = 105000
  // progress_in_b = 105000 - 70000 = 35000 (midpoint of phase B)
  // new_pos = 50000 + (35000 * 50000 / 70000) = 50000 + 25000 = 75000
  sm.set_cycle_duration(105000, 50000);
  new_pos = sm.get_cycle_pos(105000);
  TEST_ASSERT(sm.cycle_duration_ms == 50000);
  // Should be ~75000 (midpoint of phase B in new cycle)
  TEST_ASSERT(new_pos >= 74000 && new_pos <= 76000);

  // --- Fall 6: Overflow guard — ms so large that ms*2 overflows ---
  sm.cycle_duration_ms = 50000; // Normal starting value
  uint32_t huge_ms = (UINT32_MAX / 2) + 100; // ms*2 would overflow
  sm.set_cycle_duration(10000, huge_ms);
  // Must be rejected by overflow guard → cycle_duration_ms unchanged
  TEST_ASSERT(sm.cycle_duration_ms == 50000);

  return true;
}

// ============================================================
// T-3: get_target_state() — K-2 Fix Regression (Ramp Overlap Guard)
// Validates that ramp_factor behaves correctly for normal cycles,
// is disabled (1.0f) for too-short cycles, and handles the
// boundary case (half == 2 × RAMP_DURATION_MS) correctly.
// ============================================================
bool test_ramp_factor_overlap_guard() {
  esphome::VentilationStateMachine sm;
  sm.setup();
  sm.set_mode(esphome::MODE_ECO_RECOVERY, 0);
  sm.is_phase_a = true;

  // --- Fall 1: Normal cycle (70s) — ramp active ---
  sm.cycle_duration_ms = 70000;
  sm.time_offset_ms = 0;

  // At very start of half-cycle (pos=0): ramp_factor should be 0.0
  esphome::HardwareState state = sm.get_target_state(0);
  TEST_ASSERT(state.fan_enabled == true);
  TEST_ASSERT(std::abs(state.ramp_factor - 0.0f) < 0.01f);

  // At 2.5s into half-cycle: ramp_factor = 2500/5000 = 0.5
  state = sm.get_target_state(2500);
  TEST_ASSERT(std::abs(state.ramp_factor - 0.5f) < 0.01f);

  // At 5s into half-cycle: ramp_factor should be ~1.0 (plateau)
  state = sm.get_target_state(5000);
  TEST_ASSERT(std::abs(state.ramp_factor - 1.0f) < 0.01f);

  // At mid-cycle (35s): should be full speed (plateau)
  state = sm.get_target_state(35000);
  TEST_ASSERT(std::abs(state.ramp_factor - 1.0f) < 0.01f);

  // At 5s before half-cycle end (65s): start ramp-down
  // phase_pos = 65000, half - RAMP = 65000, remaining = 5000
  // At exactly the boundary: phase_pos > 65000 triggers ramp-down
  state = sm.get_target_state(67500); // 2.5s before flip
  TEST_ASSERT(state.ramp_factor < 1.0f);
  TEST_ASSERT(state.ramp_factor > 0.0f);
  // Specifically: remaining = 70000 - 67500 = 2500, factor = 2500/5000 = 0.5
  TEST_ASSERT(std::abs(state.ramp_factor - 0.5f) < 0.01f);

  // --- Fall 2: Short cycle (8s < 2×5s) — ramp DISABLED ---
  sm.cycle_duration_ms = 8000; // 8s < 10s = 2 * RAMP_DURATION_MS
  sm.time_offset_ms = 0;

  // At any position: ramp_factor must be 1.0f (no ramping)
  state = sm.get_target_state(0);
  TEST_ASSERT(std::abs(state.ramp_factor - 1.0f) < 0.001f);

  state = sm.get_target_state(4000); // Midpoint
  TEST_ASSERT(std::abs(state.ramp_factor - 1.0f) < 0.001f);

  state = sm.get_target_state(7999); // Just before flip
  TEST_ASSERT(std::abs(state.ramp_factor - 1.0f) < 0.001f);

  // --- Fall 3: Exact boundary (10s == 2×5s) — ramp ACTIVE ---
  sm.cycle_duration_ms = 10000; // Exactly 2 * RAMP_DURATION_MS
  sm.time_offset_ms = 0;

  // pos=0: ramp-up start
  state = sm.get_target_state(0);
  TEST_ASSERT(std::abs(state.ramp_factor - 0.0f) < 0.01f);

  // pos=5000: ramp-up complete, but also ramp-down starts
  // (edge-to-edge, no plateau)
  state = sm.get_target_state(5000);
  // At pos=5000: 5000 < RAMP(5000) is false, and 5000 > (10000-5000=5000) is false
  // So neither ramp applies → stays at default 1.0f
  TEST_ASSERT(std::abs(state.ramp_factor - 1.0f) < 0.01f);

  // --- Fall 4: MODE_OFF — no ramp logic at all ---
  sm.cycle_duration_ms = 70000;
  sm.set_mode(esphome::MODE_OFF, 0);
  state = sm.get_target_state(2500);
  TEST_ASSERT(state.fan_enabled == false);
  TEST_ASSERT(std::abs(state.ramp_factor - 0.0f) < 0.001f);

  // --- Fall 5: MODE_VENTILATION — no ramp (continuous, no direction switching) ---
  sm.cycle_duration_ms = 70000;
  sm.set_mode(esphome::MODE_VENTILATION, 0);
  state = sm.get_target_state(2500);
  TEST_ASSERT(state.fan_enabled == true);
  TEST_ASSERT(std::abs(state.ramp_factor - 1.0f) < 0.001f);

  return true;
}

// ============================================================
// T-4: sync_time() — H-2 Fix Regression (Zero Guard + Jitter)
// Validates that sync_time() is a no-op when cycle_duration_ms=0,
// suppresses jitter below 500ms, and correctly applies corrections.
// ============================================================
bool test_sync_time_guards() {
  esphome::VentilationStateMachine sm;
  sm.setup();

  // --- Fall 1: cycle_duration_ms == 0 → no-op, no crash ---
  sm.cycle_duration_ms = 0;
  sm.time_offset_ms = 42; // Sentinel
  sm.sync_time(10000, 5000);
  TEST_ASSERT(sm.time_offset_ms == 42); // Must be unchanged

  // --- Fall 2: Small diff (≤ 500ms) → jitter suppression ---
  sm.cycle_duration_ms = 70000;
  sm.time_offset_ms = 0;
  uint32_t now = 50000;
  uint32_t my_pos = sm.get_cycle_pos(now); // = 50000
  // Peer reports pos 200ms ahead
  sm.sync_time(now, my_pos + 200);
  TEST_ASSERT(sm.time_offset_ms == 0); // Not corrected (|200| < 500)

  // Peer reports pos 499ms behind
  sm.sync_time(now, my_pos - 499);
  TEST_ASSERT(sm.time_offset_ms == 0); // Still not corrected

  // --- Fall 3: Larger diff (> 500ms) → correction applied ---
  sm.time_offset_ms = 0;
  my_pos = sm.get_cycle_pos(now);
  sm.sync_time(now, my_pos + 1000); // 1s ahead
  TEST_ASSERT(sm.time_offset_ms == 1000);

  // --- Fall 4: Verify corrected position matches target ---
  sm.time_offset_ms = 0;
  sm.cycle_duration_ms = 10000; // Simple period for calculation
  now = 50000;
  my_pos = sm.get_cycle_pos(now); // 50000 % 20000 = 10000
  uint32_t target_pos = 12000;
  sm.sync_time(now, target_pos);
  // After sync, our position should now match the target
  uint32_t synced_pos = sm.get_cycle_pos(now);
  TEST_ASSERT(synced_pos == target_pos);

  // --- Fall 5: Negative diff (we're ahead of peer) ---
  sm.time_offset_ms = 0;
  sm.cycle_duration_ms = 10000;
  now = 50000;
  my_pos = sm.get_cycle_pos(now); // 10000
  sm.sync_time(now, 8000); // Peer is 2s behind us
  // diff = 8000 - 10000 = -2000, |diff| > 500 → applied
  TEST_ASSERT(sm.time_offset_ms == -2000);

  return true;
}

// ============================================================
// T-6: Type Layout Verification — H-2/H-3 Header Fixes
// Validates enum underlying type and struct size after removing
// the dead needs_update field.
// ============================================================
bool test_type_layout_verification() {
  // --- H-2: VentilationMode must be uint8_t for packet compat ---
  TEST_ASSERT(sizeof(esphome::VentilationMode) == sizeof(uint8_t));
  TEST_ASSERT(sizeof(esphome::VentilationMode) == 1);

  // Spot-check that enum values fit in uint8_t
  TEST_ASSERT(esphome::MODE_OFF == 0);
  TEST_ASSERT(esphome::MODE_ECO_RECOVERY == 1);
  TEST_ASSERT(esphome::MODE_VENTILATION == 2);
  TEST_ASSERT(esphome::MODE_STOSSLUEFTUNG == 3);

  // --- H-3: HardwareState no longer contains needs_update ---
  // Expected layout: bool + bool + float (+padding) = typically 8 bytes
  // With needs_update it was 12 bytes (bool+bool+float+bool+padding)
  // This just checks it doesn't contain the old extra field
  esphome::HardwareState hs;
  hs.fan_enabled = true;
  hs.direction_in = false;
  hs.ramp_factor = 0.75f;
  // If this compiles, needs_update field is successfully removed
  TEST_ASSERT(hs.fan_enabled && !hs.direction_in && hs.ramp_factor == 0.75f);
  // Verify struct is smaller than it was with the bool field
  TEST_ASSERT(sizeof(esphome::HardwareState) <= 8);

  // --- Verify DEFAULT_CYCLE_DURATION_MS is accessible and correct ---
  TEST_ASSERT(esphome::VentilationStateMachine::DEFAULT_CYCLE_DURATION_MS == 70000);
  TEST_ASSERT(esphome::VentilationStateMachine::RAMP_DURATION_MS == 5000);
  TEST_ASSERT(esphome::VentilationStateMachine::DEFAULT_CYCLE_DURATION_MS >=
              2 * esphome::VentilationStateMachine::RAMP_DURATION_MS);

  return true;
}

bool test_level_override() {
  using namespace ventosync::auto_override;
  const uint32_t t0 = 5000000u;

  // Start / active / remaining / wire format
  LevelOverride o;
  TEST_ASSERT(!o.active(t0));
  TEST_ASSERT(o.wire_level(t0) == 0 && o.wire_remaining_s(t0) == 0);
  TEST_ASSERT(!o.start(0, t0));  // invalid levels are rejected
  TEST_ASSERT(!o.start(11, t0));
  TEST_ASSERT(o.start(8, t0));
  TEST_ASSERT(o.active(t0) && o.level == 8);
  TEST_ASSERT(o.remaining_ms(t0) == DEFAULT_DURATION_MS);
  TEST_ASSERT(o.wire_level(t0) == 8 && o.wire_remaining_s(t0) == 3600);
  TEST_ASSERT(o.wire_remaining_s(t0 + 500u) == 3600); // rounded up
  TEST_ASSERT(o.remaining_ms(t0 + 600000u) == DEFAULT_DURATION_MS - 600000u);

  // Expiry: exactly at DEFAULT_DURATION_MS, edge reported once
  TEST_ASSERT(!o.expire(t0 + DEFAULT_DURATION_MS - 1u));
  TEST_ASSERT(o.active(t0 + DEFAULT_DURATION_MS - 1u));
  TEST_ASSERT(!o.active(t0 + DEFAULT_DURATION_MS));
  TEST_ASSERT(o.wire_level(t0 + DEFAULT_DURATION_MS) == 0);
  TEST_ASSERT(o.expire(t0 + DEFAULT_DURATION_MS));
  TEST_ASSERT(o.level == 0 && !o.expire(t0 + DEFAULT_DURATION_MS + 1u));

  // Configurable duration (HA setting 30-300 min, room-wide)
  TEST_ASSERT(valid_duration_min(30) && valid_duration_min(300) && valid_duration_min(60));
  TEST_ASSERT(!valid_duration_min(29) && !valid_duration_min(301));
  TEST_ASSERT(duration_ms_from_min(10) == 30u * 60000u);   // clamped up
  TEST_ASSERT(duration_ms_from_min(999) == MAX_DURATION_MS); // clamped down
  LevelOverride lg;
  TEST_ASSERT(lg.start(2, t0, duration_ms_from_min(300)));
  TEST_ASSERT(lg.wire_remaining_s(t0) == 18000);  // fits the uint16_t field
  TEST_ASSERT(lg.active(t0 + 299u * 60000u) && !lg.active(t0 + 300u * 60000u));
  LevelOverride sh;
  TEST_ASSERT(sh.start(2, t0, duration_ms_from_min(30)));
  TEST_ASSERT(!sh.active(t0 + 30u * 60000u));
  // A long override is adopted with its full remaining time (> 60 min)
  LevelOverride al;
  TEST_ASSERT(al.adopt(7, 15000, t0));
  TEST_ASSERT(al.remaining_ms(t0) == 15000000u);

  // Wrap-safe across the millis() overflow
  const uint32_t near_wrap = 0xFFFFFFFFu - 1000u;
  LevelOverride w;
  TEST_ASSERT(w.start(3, near_wrap));
  TEST_ASSERT(w.active(near_wrap + 2000u)); // wrapped
  TEST_ASSERT(w.remaining_ms(near_wrap + 2000u) == DEFAULT_DURATION_MS - 2000u);
  TEST_ASSERT(!w.active(near_wrap + DEFAULT_DURATION_MS));

  // Adopt: unknown override is taken over with the sender's remaining time
  LevelOverride a;
  TEST_ASSERT(a.adopt(6, 1800, t0));
  TEST_ASSERT(a.active(t0) && a.level == 6 && a.remaining_ms(t0) == 1800000u);
  // Same level, small deviation: no visible change, countdown untouched
  TEST_ASSERT(!a.adopt(6, 1797, t0));
  TEST_ASSERT(a.remaining_ms(t0) == 1800000u);
  // Same level, large deviation: silent re-alignment (never a restart to 60 min)
  TEST_ASSERT(!a.adopt(6, 1200, t0));
  TEST_ASSERT(a.remaining_ms(t0) == 1200000u);
  // Re-sending the state later cannot extend it
  TEST_ASSERT(!a.adopt(6, a.wire_remaining_s(t0 + 60000u), t0 + 60000u));
  TEST_ASSERT(a.remaining_ms(t0 + 60000u) == 1140000u);
  // Different level: visible change
  TEST_ASSERT(a.adopt(9, 3600, t0));
  TEST_ASSERT(a.level == 9 && a.remaining_ms(t0) == DEFAULT_DURATION_MS);
  // Out-of-range level or remaining time is ignored / clamped
  TEST_ASSERT(!a.adopt(12, 3600, t0));
  TEST_ASSERT(a.level == 9);
  LevelOverride c;
  TEST_ASSERT(c.adopt(4, 0xFFFF, t0));
  TEST_ASSERT(c.remaining_ms(t0) == MAX_DURATION_MS); // clamped to 300 min
  // A heartbeat (no cancel right) never ends a running override
  TEST_ASSERT(!a.adopt(0, 0, t0, false));
  TEST_ASSERT(a.active(t0) && a.level == 9);
  // ...but still starts / re-aligns one
  LevelOverride hb;
  TEST_ASSERT(hb.adopt(5, 600, t0, false));
  TEST_ASSERT(hb.active(t0) && hb.remaining_ms(t0) == 600000u);
  // "No override" via MSG_STATE ends a running one (visible), no-op otherwise
  TEST_ASSERT(a.adopt(0, 0, t0));
  // ... and a heartbeat sent before that cannot start it again (5 s), a new start can
  TEST_ASSERT(!a.adopt(9, 3600, t0 + 1000u, false) && !a.active(t0 + 1000u));
  {
    LevelOverride again = a;
    TEST_ASSERT(again.adopt(9, 3600, t0 + 1000u));
    again = a;
    TEST_ASSERT(again.adopt(9, 3600, t0 + RESTART_BLOCK_MS, false));
    again.end(0xFFFFFF00u);  // wrap-safe
    TEST_ASSERT(!again.adopt(9, 3600, 0x00000100u, false));
    TEST_ASSERT(again.adopt(9, 3600, 0x00000100u + RESTART_BLOCK_MS, false));
  }
  TEST_ASSERT(!a.active(t0) && a.level == 0);
  TEST_ASSERT(!a.adopt(0, 0, t0));
  TEST_ASSERT(c.adopt(4, 0, t0)); // level without time = none
  TEST_ASSERT(!c.active(t0));

  // CO2 guard: latch at the emergency threshold, release at the setpoint
  Co2Guard g;
  TEST_ASSERT(!g.update(1400.0f, 1500.0f, 1000.0f));
  TEST_ASSERT(g.update(1500.0f, 1500.0f, 1000.0f));
  TEST_ASSERT(g.update(1100.0f, 1500.0f, 1000.0f)); // hysteresis
  TEST_ASSERT(!g.update(1000.0f, 1500.0f, 1000.0f));
  TEST_ASSERT(g.update(1600.0f, 1500.0f, 1000.0f));
  TEST_ASSERT(!g.update(NAN, 1500.0f, 1000.0f)); // no CO2 -> released
  // Misconfigured band (setpoint above the emergency) keeps a hysteresis
  Co2Guard g2;
  TEST_ASSERT(g2.update(1500.0f, 1500.0f, 1800.0f));
  TEST_ASSERT(g2.update(1499.5f, 1500.0f, 1800.0f));
  TEST_ASSERT(!g2.update(1499.0f, 1500.0f, 1800.0f));

  // resolve_level: the user's level wins, also outside the automatic window
  TEST_ASSERT(resolve_level(10, 4, false, 2, 7, false) == 10);
  TEST_ASSERT(resolve_level(1, 4, false, 2, 7, false) == 1);
  // Smart Climate Control cap clamps it
  TEST_ASSERT(resolve_level(8, 2, true, 1, 3, false) == 3);
  TEST_ASSERT(resolve_level(2, 2, true, 1, 3, false) == 2);
  // Health emergency: the automatic may go higher, never lower
  TEST_ASSERT(resolve_level(2, 7, false, 2, 7, true) == 7);
  TEST_ASSERT(resolve_level(9, 5, false, 2, 7, true) == 9);
  // Out-of-range inputs are clamped
  TEST_ASSERT(resolve_level(0, 0, false, 1, 10, false) == 1);
  TEST_ASSERT(resolve_level(15, 3, true, 5, 3, false) == 5); // swapped window
  return true;
}

// ============================================================
// T-7z: ESP-NOW authentication (protocol v13)
// ============================================================
static std::string to_hex(const uint8_t *d, size_t n) {
  static const char *hex = "0123456789abcdef";
  std::string s;
  for (size_t i = 0; i < n; i++) {
    s += hex[d[i] >> 4];
    s += hex[d[i] & 0xF];
  }
  return s;
}

bool test_room_key() {
  namespace rk = ventosync::room_key;
  // Same value as espnow_auth_key_hex() of ventilation_group/__init__.py (hashlib)
  const auto key = rk::derive("K7QM-3XFP-9TRW-2HND");
  TEST_ASSERT(to_hex(key.data(), key.size()) == "a69466aca611f52248cbca43826daa3c0a8ff3ba4eabab2eccc0d30562344628");
  TEST_ASSERT(rk::derive("k7qm-3xfp-9trw-2hnd") != key);
  TEST_ASSERT(!rk::is_valid(""));
  TEST_ASSERT(!rk::is_valid(std::string(rk::MIN_LENGTH - 1, 'x')));
  TEST_ASSERT(rk::is_valid(std::string(rk::MIN_LENGTH, 'x')));
  TEST_ASSERT(rk::is_valid(std::string(rk::MAX_LENGTH, 'x')));
  TEST_ASSERT(!rk::is_valid(std::string(rk::MAX_LENGTH + 1, 'x')));
  TEST_ASSERT(rk::Stored{}.active == 0); // an empty record must not replace the firmware's key
  return true;
}

bool test_espnow_auth() {
  namespace ea = ventosync::espnow_auth;
  ea::Digest out;

  // --- SHA-256 (FIPS 180-4 examples) ---
  {
    ea::Sha256 h;
    h.update(reinterpret_cast<const uint8_t *>("abc"), 3);
    h.finish(out);
    TEST_ASSERT(to_hex(out.data(), out.size()) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  }
  {
    ea::Sha256 h;
    h.finish(out);
    TEST_ASSERT(to_hex(out.data(), out.size()) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
  }
  {
    // 56 bytes: padding spills into a second block
    const char *m = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    ea::Sha256 h;
    h.update(reinterpret_cast<const uint8_t *>(m), 56);
    h.finish(out);
    TEST_ASSERT(to_hex(out.data(), out.size()) == "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
  }

  // --- HMAC-SHA256 (RFC 4231 test cases 1, 2 and 6) ---
  {
    uint8_t key[20];
    std::memset(key, 0x0b, sizeof(key));
    ea::HmacSha256 m(key, sizeof(key));
    m.update(reinterpret_cast<const uint8_t *>("Hi There"), 8);
    m.finish(out);
    TEST_ASSERT(to_hex(out.data(), out.size()) == "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");
  }
  {
    ea::HmacSha256 m(reinterpret_cast<const uint8_t *>("Jefe"), 4);
    const char *msg = "what do ya want for nothing?";
    m.update(reinterpret_cast<const uint8_t *>(msg), std::strlen(msg));
    m.finish(out);
    TEST_ASSERT(to_hex(out.data(), out.size()) == "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
  }
  {
    uint8_t key[131];
    std::memset(key, 0xaa, sizeof(key)); // key longer than the block size
    ea::HmacSha256 m(key, sizeof(key));
    const char *msg = "Test Using Larger Than Block-Size Key - Hash Key First";
    m.update(reinterpret_cast<const uint8_t *>(msg), std::strlen(msg));
    m.finish(out);
    TEST_ASSERT(to_hex(out.data(), out.size()) == "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54");
  }

  // --- seal / verify ---
  ea::Key key{};
  for (size_t i = 0; i < key.size(); i++) key[i] = static_cast<uint8_t>(i * 7 + 1);
  const uint8_t mac_a[6] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60};
  const uint8_t mac_b[6] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x61};
  const std::string text = "ROOM_DISC:1:2";
  std::vector<uint8_t> frame(text.begin(), text.end());
  ea::Counter ctr;
  ctr.epoch = 3;
  ctr.seq = 41;
  ea::seal(key, mac_a, frame, ctr);
  TEST_ASSERT(frame.size() == text.size() + ea::TRAILER_SIZE);

  size_t plen = 0;
  ea::Counter got;
  TEST_ASSERT(ea::verify(key, mac_a, frame.data(), frame.size(), plen, got) == ea::Verdict::OK);
  TEST_ASSERT(plen == text.size());
  TEST_ASSERT(got.epoch == 3 && got.seq == 41);
  TEST_ASSERT(std::string(frame.begin(), frame.begin() + static_cast<long>(plen)) == text);

  // Another sender address -> tag mismatch (no replay under a spoofed MAC)
  TEST_ASSERT(ea::verify(key, mac_b, frame.data(), frame.size(), plen, got) == ea::Verdict::BAD_TAG);
  // Another key -> tag mismatch
  ea::Key other = key;
  other[0] ^= 0x01;
  TEST_ASSERT(ea::verify(other, mac_a, frame.data(), frame.size(), plen, got) == ea::Verdict::BAD_TAG);
  // Every single flipped bit (payload, counter, tag) is detected
  for (size_t i = 0; i < frame.size(); i++) {
    std::vector<uint8_t> t = frame;
    t[i] ^= 0x04;
    TEST_ASSERT(ea::verify(key, mac_a, t.data(), t.size(), plen, got) == ea::Verdict::BAD_TAG);
  }
  // Too short for a trailer (e.g. a v12 discovery string) / unsigned v12 VentilationPacket
  std::vector<uint8_t> raw(text.begin(), text.end());
  TEST_ASSERT(ea::verify(key, mac_a, raw.data(), raw.size(), plen, got) == ea::Verdict::TOO_SHORT);
  std::vector<uint8_t> v12(100, 0x42);
  TEST_ASSERT(ea::verify(key, mac_a, v12.data(), v12.size(), plen, got) == ea::Verdict::BAD_TAG);

  // --- Replay guard ---
  ea::ReplayGuard guard; // 15 min idle expiry
  ea::Counter c1{5, 10}, c2{5, 11}, old_boot{4, 999}, new_boot{6, 0};
  uint32_t t = 1000;
  TEST_ASSERT(guard.accept(mac_a, c1, t));        // first frame of a sender
  TEST_ASSERT(!guard.accept(mac_a, c1, t += 10));  // exact replay
  TEST_ASSERT(guard.accept(mac_a, c2, t += 10));  // next frame
  TEST_ASSERT(!guard.accept(mac_a, c1, t += 10));  // older frame
  TEST_ASSERT(!guard.accept(mac_a, old_boot, t += 10)); // frame of an earlier boot
  TEST_ASSERT(guard.accept(mac_a, new_boot, t += 10)); // sender rebooted (epoch + 1, seq restarts)
  const uint32_t last_a = t;                       // last ACCEPTED frame of mac_a
  TEST_ASSERT(guard.accept(mac_b, c1, t += 10));  // other senders are independent

  // Idle expiry: a sender whose NVS was erased (epoch restarts at 1) is
  // rejected until it was silent for the expiry (rejected frames do not
  // count as activity), then accepted again.
  const ea::Counter erased{1, 0};
  constexpr uint32_t EXP = ea::ReplayGuard::DEFAULT_IDLE_EXPIRY_MS;
  TEST_ASSERT(!guard.accept(mac_a, erased, last_a + 60000u));
  TEST_ASSERT(!guard.accept(mac_a, erased, last_a + EXP - 1u));
  TEST_ASSERT(guard.accept(mac_a, erased, last_a + EXP));
  TEST_ASSERT(!guard.accept(mac_a, erased, last_a + EXP + 1u)); // now a replay again

  // Wrap-safe across the millis() overflow
  ea::ReplayGuard wrap;
  TEST_ASSERT(wrap.accept(mac_a, ea::Counter{2, 1}, 0xFFFFFF00u));
  TEST_ASSERT(!wrap.accept(mac_a, ea::Counter{2, 1}, 0x00000100u)); // 512 ms later, not expired
  TEST_ASSERT(wrap.accept(mac_a, ea::Counter{2, 2}, 0x00000200u));

  // Capacity: the least recently accepted sender is evicted, others keep their state
  ea::ReplayGuard small;
  uint8_t m[6] = {0xAA, 0, 0, 0, 0, 0};
  uint32_t ts = 0xFFFFF000u; // also crosses the overflow
  for (size_t i = 0; i < ea::ReplayGuard::CAPACITY; i++) {
    m[5] = static_cast<uint8_t>(i);
    TEST_ASSERT(small.accept(m, ea::Counter{1, 1}, ts += 1000u));
  }
  m[5] = 0;
  TEST_ASSERT(small.accept(m, ea::Counter{1, 2}, ts += 1000u)); // refresh sender 0 -> sender 1 is oldest
  m[5] = 0xFE;
  TEST_ASSERT(small.accept(m, ea::Counter{1, 1}, ts += 1000u)); // evicts sender 1
  m[5] = 0;
  TEST_ASSERT(!small.accept(m, ea::Counter{1, 2}, ts += 1000u)); // sender 0 still remembered
  m[5] = 2;
  TEST_ASSERT(!small.accept(m, ea::Counter{1, 1}, ts += 1000u)); // sender 2 still remembered
  m[5] = 1;
  TEST_ASSERT(small.accept(m, ea::Counter{1, 1}, ts += 1000u)); // sender 1 was evicted -> accepted again

  // Known-answer self-test (run on the device before the first frame)
  TEST_ASSERT(ea::self_test());

  // Idle expiry follows the heartbeat interval: >= 15 min, > 2 heartbeats
  TEST_ASSERT(ea::replay_expiry_ms(60000u) == ea::ReplayGuard::DEFAULT_IDLE_EXPIRY_MS);        // 1 min
  TEST_ASSERT(ea::replay_expiry_ms(7u * 60000u) == ea::ReplayGuard::DEFAULT_IDLE_EXPIRY_MS);   // 7 min
  TEST_ASSERT(ea::replay_expiry_ms(30u * 60000u) == 60u * 60000u);                             // 30 min -> 1 h
  TEST_ASSERT(ea::replay_expiry_ms(360u * 60000u) == 720u * 60000u);                           // 6 h -> 12 h
  TEST_ASSERT(ea::replay_expiry_ms(0xFFFFFFFFu) == 2u * ea::MAX_SYNC_INTERVAL_MS);              // capped, no overflow
  // With a 30 min heartbeat an entry survives the silent gap: a replay of an
  // older frame is still rejected 31 min after the last accepted frame.
  ea::ReplayGuard slow;
  slow.set_idle_expiry_ms(ea::replay_expiry_ms(30u * 60000u));
  TEST_ASSERT(slow.accept(mac_a, ea::Counter{7, 5}, 1000u));
  TEST_ASSERT(!slow.accept(mac_a, ea::Counter{7, 4}, 1000u + 31u * 60000u));
  TEST_ASSERT(slow.accept(mac_a, ea::Counter{7, 6}, 1000u + 31u * 60000u));

  return true;
}

// ============================================================
// T-8a: ESP-NOW packet parsing (ventilation_packet.h)
// ============================================================
static esphome::VentilationPacket valid_packet() {
  esphome::VentilationPacket pkt;
  std::memset(&pkt, 0, sizeof(pkt));
  pkt.magic_header = PACKET_MAGIC;
  pkt.protocol_version = esphome::PROTOCOL_VERSION;
  pkt.floor_id = 1;
  pkt.room_id = 2;
  pkt.device_id = 1;
  pkt.msg_type = esphome::MSG_STATE;
  pkt.current_mode = esphome::MODE_ECO_RECOVERY;
  pkt.current_mode_index = 1;
  pkt.fan_intensity = 5;
  pkt.automatik_min_fan_level = 2;
  pkt.automatik_max_fan_level = 7;
  pkt.hvac_max_fan_level = 3;
  pkt.sync_interval_min = 1;
  pkt.vent_timer_min = 0;
  pkt.vacation_preset_mode_index = 3; // Stoßlüftung
  pkt.vacation_preset_level = 1;
  pkt.summer_cooling_threshold = 22;
  pkt.co2_boost_start = 1200;
  pkt.co2_boost_target = 800;
  pkt.co2_boost_duration_min = 60;
  pkt.night_level = 3;
  pkt.night_start_min = 1320;
  pkt.night_end_min = 360;
  pkt.vent_return_mode_index = 0;
  return pkt;
}

static std::vector<uint8_t> to_bytes(const esphome::VentilationPacket &pkt) {
  std::vector<uint8_t> v(sizeof(pkt));
  std::memcpy(v.data(), &pkt, sizeof(pkt));
  return v;
}

bool test_packet_parse() {
  namespace vp = ventosync::packet;
  vp::ParseResult res;

  // Valid packet round-trips
  auto bytes = to_bytes(valid_packet());
  auto pkt = vp::parse(bytes.data(), bytes.size(), res);
  TEST_ASSERT(pkt.has_value() && res.error == vp::ParseError::NONE);
  TEST_ASSERT(pkt->room_id == 2 && pkt->fan_intensity == 5 && pkt->current_mode_index == 1);

  // Header / version / size
  TEST_ASSERT(!vp::parse(bytes.data(), 1, res) && res.error == vp::ParseError::TOO_SMALL);
  TEST_ASSERT(!vp::parse(nullptr, 0, res) && res.error == vp::ParseError::TOO_SMALL);
  auto bad = bytes;
  bad[0] = 0x41;
  TEST_ASSERT(!vp::parse(bad.data(), bad.size(), res) && res.error == vp::ParseError::BAD_MAGIC);
  bad = bytes;
  bad[1] = static_cast<uint8_t>(esphome::PROTOCOL_VERSION - 1);
  TEST_ASSERT(!vp::parse(bad.data(), bad.size(), res) && res.error == vp::ParseError::VERSION_MISMATCH);
  TEST_ASSERT(res.value == esphome::PROTOCOL_VERSION - 1);
  TEST_ASSERT(!vp::parse(bytes.data(), bytes.size() - 1, res) && res.error == vp::ParseError::BAD_SIZE);
  bad = bytes;
  bad.push_back(0);
  TEST_ASSERT(!vp::parse(bad.data(), bad.size(), res) && res.error == vp::ParseError::BAD_SIZE);

  // Field ranges: each mutation must be rejected with the right field name
  struct Case {
    const char *field;
    void (*mutate)(esphome::VentilationPacket &);
  };
  const Case cases[] = {
      {"fan_intensity", [](esphome::VentilationPacket &p) { p.fan_intensity = 11; }},
      {"automatik_min_fan_level", [](esphome::VentilationPacket &p) { p.automatik_min_fan_level = 0; }},
      {"automatik_max_fan_level", [](esphome::VentilationPacket &p) { p.automatik_max_fan_level = 11; }},
      {"hvac_max_fan_level", [](esphome::VentilationPacket &p) { p.hvac_max_fan_level = 0; }},
      {"sync_interval_min", [](esphome::VentilationPacket &p) { p.sync_interval_min = 1441; }},
      {"current_mode_index", [](esphome::VentilationPacket &p) { p.current_mode_index = 5; }},
      {"current_mode", [](esphome::VentilationPacket &p) { p.current_mode = 4; }},
      {"vent_timer_min", [](esphome::VentilationPacket &p) { p.vent_timer_min = 1441; }},
      {"vacation_preset_mode_index", [](esphome::VentilationPacket &p) { p.vacation_preset_mode_index = 5; }},
      {"vacation_preset_level", [](esphome::VentilationPacket &p) { p.vacation_preset_level = 0; }},
      {"vacation_preset_level", [](esphome::VentilationPacket &p) { p.vacation_preset_level = 11; }},
      {"summer_cooling_threshold", [](esphome::VentilationPacket &p) { p.summer_cooling_threshold = 17; }},
      {"summer_cooling_threshold", [](esphome::VentilationPacket &p) { p.summer_cooling_threshold = 31; }},
      {"co2_boost_start", [](esphome::VentilationPacket &p) { p.co2_boost_start = 999; }},
      {"co2_boost_start", [](esphome::VentilationPacket &p) { p.co2_boost_start = 2001; }},
      {"co2_boost_target", [](esphome::VentilationPacket &p) { p.co2_boost_target = 599; }},
      {"co2_boost_target", [](esphome::VentilationPacket &p) { p.co2_boost_target = 951; }},
      {"co2_boost_duration_min", [](esphome::VentilationPacket &p) { p.co2_boost_duration_min = 29; }},
      {"co2_boost_duration_min", [](esphome::VentilationPacket &p) { p.co2_boost_duration_min = 121; }},
      {"night_level", [](esphome::VentilationPacket &p) { p.night_level = 0; }},
      {"night_level", [](esphome::VentilationPacket &p) { p.night_level = 6; }},
      {"night_start_min", [](esphome::VentilationPacket &p) { p.night_start_min = 1440; }},
      {"night_end_min", [](esphome::VentilationPacket &p) { p.night_end_min = 1440; }},
      {"vent_return_mode_index", [](esphome::VentilationPacket &p) { p.vent_return_mode_index = 2; }},
      {"vent_return_mode_index", [](esphome::VentilationPacket &p) { p.vent_return_mode_index = 5; }},
      {"vent_swapped", [](esphome::VentilationPacket &p) { p.vent_swapped = 2; }},
      {"vent_direction_elapsed_s", [](esphome::VentilationPacket &p) { p.vent_direction_elapsed_s = 3601; }},
      {"vent_swap_interval_min", [](esphome::VentilationPacket &p) { p.vent_swap_interval_min = 61; }},
  };
  for (const auto &c : cases) {
    auto p = valid_packet();
    c.mutate(p);
    auto b = to_bytes(p);
    TEST_ASSERT(!vp::parse(b.data(), b.size(), res));
    TEST_ASSERT(res.error == vp::ParseError::OUT_OF_RANGE);
    TEST_ASSERT(std::string(res.field) == c.field);
  }

  // Boundaries that are valid
  auto edge = valid_packet();
  edge.fan_intensity = 0; // 0 = not set (followers ignore it)
  edge.current_mode = esphome::MODE_STOSSLUEFTUNG;
  edge.current_mode_index = 4;
  edge.sync_interval_min = 1440;
  edge.vent_timer_min = 1440;
  edge.vacation_preset_mode_index = 4; // Aus
  edge.vacation_preset_level = 10;
  edge.summer_cooling_threshold = 30;
  auto eb = to_bytes(edge);
  TEST_ASSERT(vp::parse(eb.data(), eb.size(), res).has_value());

  // Device name (v16): an unterminated name is terminated, not rejected
  auto named = valid_packet();
  std::memset(named.device_name, 'x', sizeof(named.device_name));
  auto nb = to_bytes(named);
  auto np = vp::parse(nb.data(), nb.size(), res);
  TEST_ASSERT(np.has_value());
  TEST_ASSERT(std::strlen(np->device_name) == vp::DEVICE_NAME_SIZE - 1);

  // Wire size incl. the authentication trailer fits into one ESP-NOW frame
  TEST_ASSERT(sizeof(esphome::VentilationPacket) + ventosync::espnow_auth::TRAILER_SIZE <= 250);
  return true;
}

// ============================================================
// T-8b: Packet -> PeerState (room flags decoding, device name)
// ============================================================
bool test_peer_state_from_packet() {
  auto pkt = valid_packet();
  pkt.device_id = 3;
  pkt.fan_intensity = 6;
  pkt.current_mode_index = 0; // Smart-Automatik (shown by the dashboard peer cards)
  pkt.room_co2 = 850.0f;
  pkt.room_flags = esphome::ROOM_FLAG_HVAC_ENABLED | esphome::ROOM_FLAG_WINDOW_OPEN | esphome::ROOM_FLAG_NOX_ACTIVE;
  pkt.vacation_pre_mode_index = 0xFF;
  const uint8_t mac[6] = {1, 2, 3, 4, 5, 6};
  esphome::PeerState peer{};
  ventosync::packet::update_peer_state(peer, pkt, mac, 12345u);
  TEST_ASSERT(peer.mac[0] == 1 && peer.mac[5] == 6);
  TEST_ASSERT(peer.last_seen_ms == 12345u && peer.device_id == 3 && peer.fan_intensity == 6);
  TEST_ASSERT(peer.current_mode_index == 0);
  TEST_ASSERT(peer.room_co2 == 850.0f);
  TEST_ASSERT(peer.window_open && peer.nox_active && !peer.co2_boost);
  pkt.room_flags2 = esphome::ROOM_FLAG2_CO2_BOOST;
  ventosync::packet::update_peer_state(peer, pkt, mac, 12345u);
  TEST_ASSERT(peer.co2_boost && peer.nox_active);

  // "Durchlüften Dauer" in room_flags2 (1.7.2)
  for (int minutes = 0; minutes <= 120; minutes += 5) {
    pkt.room_flags2 = esphome::ROOM_FLAG2_CO2_BOOST | ventosync::packet::vent_setting_flags(minutes);
    TEST_ASSERT(ventosync::packet::vent_setting_of(pkt) == minutes);
    TEST_ASSERT(pkt.room_flags2 & esphome::ROOM_FLAG2_CO2_BOOST);
  }
  pkt.room_flags2 = ventosync::packet::vent_setting_flags(1000);
  TEST_ASSERT(ventosync::packet::vent_setting_of(pkt) == 120);
  pkt.room_flags2 = esphome::ROOM_FLAG2_VENT_SETTING_MASK;  // not a valid code
  TEST_ASSERT(ventosync::packet::vent_setting_of(pkt) == -1);
  pkt.room_flags2 = 0;  // older firmware: the running timer
  pkt.vent_timer_min = 0;
  TEST_ASSERT(ventosync::packet::vent_setting_of(pkt) == -1);
  pkt.vent_timer_min = 30;
  TEST_ASSERT(ventosync::packet::vent_setting_of(pkt) == 30);
  pkt.vent_timer_min = 0;
  pkt.current_mode_index = ventosync::packet::MODE_INDEX_VENT;
  TEST_ASSERT(ventosync::packet::vent_setting_of(pkt) == 0);
  TEST_ASSERT(!peer.hvac_ac_active && !peer.presence && !peer.nox_strong && !peer.phase_b);
  TEST_ASSERT(peer.vacation_pre_mode_index == 0xFF);

  pkt.room_flags = esphome::ROOM_FLAG_AC_ACTIVE | esphome::ROOM_FLAG_PRESENCE | esphome::ROOM_FLAG_NOX_STRONG |
                   esphome::ROOM_FLAG_PHASE_B;
  ventosync::packet::update_peer_state(peer, pkt, mac, 20000u);
  TEST_ASSERT(peer.hvac_ac_active && peer.presence && peer.nox_strong && peer.phase_b);
  TEST_ASSERT(!peer.window_open && !peer.nox_active);
  TEST_ASSERT(peer.last_seen_ms == 20000u);
  TEST_ASSERT(peer.name[0] == '\0');  // no name

  // Device name (v16)
  namespace vp = ventosync::packet;
  const std::string office = "VentoSync - DG B\xC3\xBCro";  // "Büro"
  vp::copy_device_name(pkt.device_name, sizeof(pkt.device_name), office.data(), office.size());
  ventosync::packet::update_peer_state(peer, pkt, mac, 21000u);
  TEST_ASSERT(std::string(peer.name.data()) == office);

  // copy_device_name(): NUL-padded, cut at the size limit on a UTF-8 boundary
  // and before control characters
  char buf[vp::DEVICE_NAME_SIZE];
  const std::string ascii(40, 'a');
  vp::copy_device_name(buf, sizeof(buf), ascii.data(), ascii.size());
  TEST_ASSERT(std::strlen(buf) == vp::DEVICE_NAME_SIZE - 1);
  std::string umlaut(vp::DEVICE_NAME_SIZE - 2, 'a');
  umlaut += "\xC3\xBC";  // "ü" would need bytes 30 + 31: dropped as a whole
  vp::copy_device_name(buf, sizeof(buf), umlaut.data(), umlaut.size());
  TEST_ASSERT(std::string(buf) == std::string(vp::DEVICE_NAME_SIZE - 2, 'a'));
  std::string fits(vp::DEVICE_NAME_SIZE - 3, 'a');
  fits += "\xC3\xBC";  // ends exactly at byte 31: kept
  vp::copy_device_name(buf, sizeof(buf), fits.data(), fits.size());
  TEST_ASSERT(std::string(buf) == fits);
  const std::string ctrl = "Bad\nName";
  vp::copy_device_name(buf, sizeof(buf), ctrl.data(), ctrl.size());
  TEST_ASSERT(std::string(buf) == "Bad");
  vp::copy_device_name(buf, sizeof(buf), nullptr, 5);
  TEST_ASSERT(buf[0] == '\0' && buf[vp::DEVICE_NAME_SIZE - 1] == '\0');
  return true;
}

// ============================================================
// T-8c: Smart-Automatik level ramp + Master following (auto_level.h)
// ============================================================
bool test_auto_level() {
  namespace al = ventosync::auto_level;
  const uint8_t ECO = esphome::MODE_ECO_RECOVERY, VENT = esphome::MODE_VENTILATION;

  al::RampState st;
  TEST_ASSERT(al::ramp_level(3, 8, ECO, st) == 4);  // first evaluation: ±1
  TEST_ASSERT(al::ramp_level(4, 8, ECO, st) == 5);
  TEST_ASSERT(al::ramp_level(5, 8, VENT, st) == 7); // mode changed (summer bypass): ±2 once
  TEST_ASSERT(al::ramp_level(7, 1, VENT, st) == 6); // back to ±1, downwards too
  TEST_ASSERT(al::ramp_level(6, 6, VENT, st) == 6); // on target
  TEST_ASSERT(al::ramp_level(6, 5, ECO, st) == 5);  // ±2 allowed but target is only 1 away
  TEST_ASSERT(al::ramp_level(5, 1, ECO, st) == 4);

  al::RampState fresh;
  TEST_ASSERT(al::ramp_level(5, 1, VENT, fresh) == 4); // first evaluation never boosts

  struct P {
    uint8_t device_id;
    uint32_t last_seen_ms;
    uint8_t fan_intensity;
  };
  std::vector<P> peers = {{2, 1000u, 9}, {1, 1000u, 4}};
  constexpr uint32_t TIMEOUT = 900000u;
  auto m = al::master_level(peers, 2000u, TIMEOUT, 1);
  TEST_ASSERT(m.has_value() && *m == 4);
  TEST_ASSERT(!al::master_level(peers, 1000u + TIMEOUT, TIMEOUT, 1).has_value()); // stale
  TEST_ASSERT(!al::master_level(std::vector<P>{{2, 1000u, 9}}, 2000u, TIMEOUT, 1).has_value());
  // Wrap-safe across the millis() overflow
  std::vector<P> wrap = {{1, 0xFFFFFF00u, 6}};
  auto w = al::master_level(wrap, 0x00000100u, TIMEOUT, 1);
  TEST_ASSERT(w.has_value() && *w == 6);

  // Summer bypass: slaves take the Master's mode over while it runs Smart-Automatik
  struct M {
    uint8_t device_id;
    uint32_t last_seen_ms;
    uint8_t current_mode;
    uint8_t current_mode_index;
  };
  std::vector<M> room = {{2, 1000u, ECO, 0}, {1, 1000u, VENT, 0}};
  auto mode = al::master_mode(room, 2000u, TIMEOUT, 1, 0);
  TEST_ASSERT(mode.has_value() && *mode == VENT);
  TEST_ASSERT(!al::master_mode(room, 1000u + TIMEOUT, TIMEOUT, 1, 0).has_value());  // stale
  room[1].current_mode_index = 2;  // manual Durchlüften is not a summer bypass
  TEST_ASSERT(!al::master_mode(room, 2000u, TIMEOUT, 1, 0).has_value());
  TEST_ASSERT(!al::master_mode(std::vector<M>{{2, 1000u, VENT, 0}}, 2000u, TIMEOUT, 1, 0).has_value());
  return true;
}

// ============================================================
// T-8d: Summer bypass decision + re-measure guard (summer_bypass.h)
// ============================================================
bool test_summer_bypass() {
  namespace sb = ventosync::summer;
  const float NaN = std::nanf("");

  // Activation needs summer, indoor > threshold and outdoor >= 1.5 °C cooler
  auto d = sb::decide(false, 24.0f, 20.0f, true, 22.0f, false);
  TEST_ASSERT(d.bypass && d.reason == sb::Reason::ACTIVATED);
  TEST_ASSERT(!sb::decide(false, 24.0f, 22.6f, true, 22.0f, false).bypass); // only 1.4 °C cooler
  TEST_ASSERT(!sb::decide(false, 22.0f, 15.0f, true, 22.0f, false).bypass); // not above threshold
  TEST_ASSERT(!sb::decide(false, 24.0f, 20.0f, false, 22.0f, false).bypass); // not summer

  // Hysteresis while active
  d = sb::decide(true, 23.0f, 22.0f, true, 22.0f, false); // 1.0 °C cooler: keep
  TEST_ASSERT(d.bypass && d.reason == sb::Reason::HOLD);
  d = sb::decide(true, 23.0f, 22.5f, true, 22.0f, false); // only 0.5 °C cooler: stop
  TEST_ASSERT(!d.bypass && d.reason == sb::Reason::DEACTIVATED_HYSTERESIS);
  TEST_ASSERT(sb::decide(true, 21.6f, 15.0f, true, 22.0f, false).bypass);  // within indoor hysteresis
  d = sb::decide(true, 21.4f, 15.0f, true, 22.0f, false);                  // indoor cooled down
  TEST_ASSERT(!d.bypass && d.reason == sb::Reason::DEACTIVATED_HYSTERESIS);
  d = sb::decide(true, 25.0f, 15.0f, false, 22.0f, false);                 // season over
  TEST_ASSERT(!d.bypass && d.reason == sb::Reason::DEACTIVATED_SEASON);

  // Smart Climate Control lock and missing data
  d = sb::decide(true, 25.0f, 15.0f, true, 22.0f, true);
  TEST_ASSERT(!d.bypass && d.reason == sb::Reason::AC_LOCK);
  TEST_ASSERT(sb::decide(true, NaN, 15.0f, true, 22.0f, false).bypass);   // hold (guard decides)
  TEST_ASSERT(!sb::decide(false, 25.0f, NaN, true, 22.0f, false).bypass);

  // Re-measure guard
  sb::RemeasureGuard g;
  bool ended = false;
  TEST_ASSERT(g.apply(true, true, 24.0f, 20.0f, 1000u, ended) && !ended); // measurable: pass through
  TEST_ASSERT(!g.apply(true, true, 24.0f, NaN, 2000u, ended) && ended);   // unmeasurable: end + block
  TEST_ASSERT(g.blocked());
  TEST_ASSERT(!g.apply(false, true, 24.0f, 20.0f, 2000u + sb::REMEASURE_MS - 1u, ended) && !ended);
  TEST_ASSERT(g.apply(false, true, 24.0f, 20.0f, 2000u + sb::REMEASURE_MS, ended)); // block over
  TEST_ASSERT(!g.blocked());
  TEST_ASSERT(!g.apply(false, false, 24.0f, NaN, 9000000u, ended) && !ended); // not active: no block
  // Wrap-safe block window
  sb::RemeasureGuard w;
  TEST_ASSERT(!w.apply(true, true, NaN, 20.0f, 0xFFFFFF00u, ended) && ended);
  TEST_ASSERT(!w.apply(false, true, 24.0f, 20.0f, 0x00010000u, ended)); // ~65 s later: still blocked
  return true;
}

// ============================================================
// T-8e: Timer started after the loop timestamp (GitHub issue #54)
// A packet handler starts MODE_VENTILATION / the Stoß schedule with a later
// millis() than the loop's `now`; `now - start` must not wrap.
// ============================================================
bool test_timer_start_after_now() {
  using SM = esphome::VentilationStateMachine;
  TEST_ASSERT(SM::elapsed_ms(1000, 400) == 600);
  TEST_ASSERT(SM::elapsed_ms(1000, 1000) == 0);
  TEST_ASSERT(SM::elapsed_ms(1000, 1005) == 0);             // start in the future
  TEST_ASSERT(SM::elapsed_ms(0x00000100u, 0xFFFFFF00u) == 0x200u); // millis() wrap

  // Durchlüften adopted from a peer at t=10'005, loop timestamp t=10'000
  const uint32_t loop_now = 10000;
  const uint32_t duration = 30u * 60u * 1000u;
  SM sm;
  sm.setup();
  sm.set_mode(esphome::MODE_OFF, 0);
  sm.set_mode(esphome::MODE_VENTILATION, loop_now + 5, duration);
  sm.update(loop_now);
  TEST_ASSERT(sm.current_mode == esphome::MODE_VENTILATION);
  TEST_ASSERT(!sm.ventilation_timer_expired);
  TEST_ASSERT(sm.get_remaining_duration(loop_now) == duration);
  sm.update(loop_now + 5 + duration / 2);
  TEST_ASSERT(sm.current_mode == esphome::MODE_VENTILATION);
  sm.update(loop_now + 5 + duration + 1);
  TEST_ASSERT(sm.current_mode == esphome::MODE_ECO_RECOVERY);
  TEST_ASSERT(sm.ventilation_timer_expired);

  // Stoßlüftung anchor in the future: schedule starts with the burst, the
  // anchor is not shifted by a wrapped super-cycle count
  SM st;
  st.setup();
  st.set_mode(esphome::MODE_STOSSLUEFTUNG, loop_now + 5);
  st.update(loop_now);
  TEST_ASSERT(st.stoss_cycle_start == loop_now + 5);
  TEST_ASSERT(st.stoss_active_phase);
  TEST_ASSERT(!st.stoss_direction_flip);
  TEST_ASSERT(st.get_remaining_duration(loop_now) == SM::STOSS_SUPER_CYCLE_MS);
  return true;
}

// ============================================================
// T-8f: Dashboard history ring buffer (history.h)
// ============================================================
bool test_dashboard_history() {
  namespace h = ventosync::history;
  const float NaN = std::nanf("");

  // Fixed point: rounding, NaN, clamping
  TEST_ASSERT(h::encode(21.46f, 10) == 215);
  TEST_ASSERT(h::encode(-3.04f, 10) == -30);
  TEST_ASSERT(h::encode(NaN, 10) == h::NO_DATA);
  TEST_ASSERT(h::encode(1e9f, 1) == 32767);
  TEST_ASSERT(h::encode(-1e9f, 1) == -32767);  // never NO_DATA

  // One bucket: mean of the valid samples, NaN samples skipped
  h::Recorder r;
  h::Values v;
  v.fill(NaN);
  uint32_t t = 1000;
  for (uint32_t i = 0; i < h::BUCKET_MS / h::SAMPLE_MS; i++, t += h::SAMPLE_MS) {
    v[h::CO2] = (i % 2 == 0) ? 600.0f : 700.0f;
    v[h::ROOM_T] = (i == 3) ? NaN : 21.0f;
    TEST_ASSERT(!r.add(v, t));
  }
  TEST_ASSERT(r.size() == 0);
  TEST_ASSERT(r.add(v, t));  // 300 s after the first sample: bucket closed
  TEST_ASSERT(r.size() == 1);
  TEST_ASSERT(r.at(0)[h::CO2] == 652);  // 31 samples: 15 × 600 + 16 × 700
  TEST_ASSERT(r.at(0)[h::ROOM_T] == 210);
  TEST_ASSERT(r.at(0)[h::EFFICIENCY] == h::NO_DATA);  // never sampled
  TEST_ASSERT(r.age_ms(t) == 0);
  TEST_ASSERT(r.age_ms(t + 42000) == 42000);

  // JSON: oldest first, null for missing values
  std::string json;
  r.append_json(json, t + 42000);
  TEST_ASSERT(json.find("\"interval_s\":300,\"age_s\":42,") != std::string::npos);
  TEST_ASSERT(json.find("\"scale\":{\"co2\":1,\"t\":10,") != std::string::npos);
  TEST_ASSERT(json.find("\"t\":[210]") != std::string::npos);
  TEST_ASSERT(json.find("\"eff\":[null]") != std::string::npos);
  TEST_ASSERT(json.find("\"t_sup\":10}") != std::string::npos);
  TEST_ASSERT(json.find("\"t_sup\":[null]}") != std::string::npos);
  TEST_ASSERT(json.back() == '}');

  // Stalled caller: missed buckets are appended empty, grid kept
  v.fill(5.0f);
  TEST_ASSERT(r.add(v, t + 3 * h::BUCKET_MS + 1000));
  TEST_ASSERT(r.size() == 4);
  TEST_ASSERT(r.at(1)[h::LEVEL] == 50);  // the running bucket got the sample
  TEST_ASSERT(r.at(2)[h::LEVEL] == h::NO_DATA && r.at(3)[h::LEVEL] == h::NO_DATA);
  TEST_ASSERT(r.age_ms(t + 3 * h::BUCKET_MS + 1000) == 1000);

  // Ring: capped at 24 h, oldest dropped
  h::Recorder ring;
  uint32_t w = 0xFFFF0000u;  // across the millis() wrap
  for (size_t i = 0; i <= h::CAPACITY + 5; i++, w += h::BUCKET_MS) {
    v.fill(static_cast<float>(i));
    ring.add(v, w);
  }
  TEST_ASSERT(ring.size() == h::CAPACITY);
  TEST_ASSERT(ring.at(h::CAPACITY - 1)[h::CO2] == static_cast<int16_t>(h::CAPACITY + 5));
  TEST_ASSERT(ring.at(0)[h::CO2] == 6);
  return true;
}

// ============================================================
// T-8q: Dashboard event log (event_log.h)
// ============================================================
bool test_event_log() {
  namespace e = ventosync::events;
  using ventosync::auto_status::Reason;
  auto reason = [](Reason r) { return static_cast<int>(r); };

  // Keys: every reason can be found again, unknown ones are ignored
  for (int r = 0; r <= reason(Reason::BASE); r++) {
    TEST_ASSERT(e::reason_from_key(ventosync::auto_status::reason_key(static_cast<Reason>(r))) == r);
  }
  TEST_ASSERT(e::reason_from_key("") == -1);
  TEST_ASSERT(e::reason_from_key("irgendwas") == -1);

  e::Log log;
  e::Watcher w;
  e::Inputs in;
  std::string json;
  log.append_json(json, 3);
  TEST_ASSERT(json == "{\"now_s\":3,\"total\":0,\"events\":[]}");

  // The state after the boot is taken over silently
  w.update(in, 1, log);  // nothing known yet
  in.mode = 0;
  in.reason = reason(Reason::BASE);
  in.window = in.vacation = in.filter = in.fan = 0;
  in.wifi = 1;
  w.update(in, 2, log);
  TEST_ASSERT(log.size() == 1);
  TEST_ASSERT(log.at(0).kind == e::Kind::BOOT && log.at(0).t_s == 0);

  // CO2 demand: logged after 30 s with level and room value; a short flip is not
  in.reason = reason(Reason::HUMIDITY);
  w.update(in, 10, log);
  in.reason = reason(Reason::CO2);
  in.level = 5;
  in.co2 = 1149.6f;
  w.update(in, 20, log);
  w.update(in, 49, log);
  TEST_ASSERT(log.size() == 1);
  w.update(in, 50, log);
  w.update(in, 51, log);
  TEST_ASSERT(log.size() == 2);
  TEST_ASSERT(log.at(1).kind == e::Kind::REASON && log.at(1).value == reason(Reason::CO2));
  TEST_ASSERT(log.at(1).measured == 1150 && log.at(1).level == 5);

  // Mode button clicked through: only the mode it stays in
  in.mode = 1;
  w.update(in, 60, log);
  in.mode = 2;
  w.update(in, 63, log);
  in.reason = reason(Reason::MANUAL);  // told by the mode already
  w.update(in, 68, log);
  w.update(in, 120, log);
  TEST_ASSERT(log.size() == 3);
  TEST_ASSERT(log.at(2).kind == e::Kind::MODE && log.at(2).value == 2);

  // Humidity value; without a value none is reported
  in.reason = reason(Reason::EMERGENCY_HUMIDITY);
  in.humidity = NAN;
  w.update(in, 130, log);
  w.update(in, 160, log);
  TEST_ASSERT(log.at(3).measured == e::NO_VALUE);
  in.reason = reason(Reason::HUMIDITY);
  in.humidity = 64.4f;
  w.update(in, 170, log);
  w.update(in, 200, log);
  TEST_ASSERT(log.at(4).measured == 64);
  in.reason = reason(Reason::BASE);  // the CO2 value would explain nothing
  w.update(in, 210, log);
  w.update(in, 240, log);
  TEST_ASSERT(log.at(5).measured == e::NO_VALUE);

  // Unknown values change nothing; Wi-Fi waits 30 s
  in.window = 1;
  in.mode = -1;
  in.wifi = 0;
  w.update(in, 300, log);
  w.update(in, 305, log);
  TEST_ASSERT(log.size() == 7 && log.at(6).kind == e::Kind::WINDOW && log.at(6).value == 1);
  in.wifi = 1;
  w.update(in, 320, log);
  w.update(in, 400, log);
  TEST_ASSERT(log.size() == 7);

  // Devices of the room
  in.peers = (1u << 2) | (1u << 25);
  w.update(in, 401, log);
  in.peers = 1u << 25;
  w.update(in, 402, log);
  TEST_ASSERT(log.size() == 10);
  TEST_ASSERT(log.at(7).value == 2 && log.at(8).value == 25 && log.at(9).value == -2);

  json.clear();
  log.append_json(json, 500);
  TEST_ASSERT(json.rfind("{\"now_s\":500,\"total\":10,\"events\":[{\"t\":0,\"k\":\"boot\",\"v\":0},", 0) == 0);
  TEST_ASSERT(json.find("{\"t\":50,\"k\":\"reason\",\"v\":\"co2\",\"l\":5,\"m\":1150},") != std::string::npos);
  TEST_ASSERT(json.find("{\"t\":240,\"k\":\"reason\",\"v\":\"grundlueftung\",\"l\":5},") != std::string::npos);
  TEST_ASSERT(json.find("{\"t\":402,\"k\":\"peer\",\"v\":-2}]}") != std::string::npos);

  // Fan fault and all-clear
  e::Log fan_log;
  for (const int fault : {1, 0}) {
    in.fan = fault;
    w.update(in, 510 + 10u * static_cast<uint32_t>(1 - fault), fan_log);
    w.update(in, 516 + 10u * static_cast<uint32_t>(1 - fault), fan_log);
  }
  json.clear();
  fan_log.append_json(json, 600);
  TEST_ASSERT(json.find("{\"t\":516,\"k\":\"fan\",\"v\":1},{\"t\":526,\"k\":\"fan\",\"v\":0}") != std::string::npos);

  // Ring: the oldest entries are dropped, the total keeps counting
  for (uint32_t i = 0; i < e::CAPACITY; i++) log.add({1000 + i, e::Kind::MODE, 0, 1, e::NO_VALUE});
  TEST_ASSERT(log.size() == e::CAPACITY && log.total() == e::CAPACITY + 10);
  TEST_ASSERT(log.at(0).t_s == 1000 && log.at(e::CAPACITY - 1).t_s == 1000 + e::CAPACITY - 1);
  return true;
}

// ============================================================
// T-8s: Humidity warning (humidity_alarm.h)
// ---------------------------------------------------------
bool test_humidity_alarm() {
  using namespace ventosync::humidity_alarm;
  constexpr uint32_t STEP = 10000u;
  // Starts close to the millis() wrap
  uint32_t now = 0xFFFFFFFFu - 30u * 60u * 1000u;
  Detector d;
  auto run = [&](float rh, float t_out, uint32_t minutes) {
    for (uint32_t i = 0; i < minutes * 6u; i++) d.update(rh, t_out, 70.0f, now += STEP);
    return d.active();
  };
  TEST_ASSERT(!run(90.0f, 15.0f, 119));   // shorter than two hours
  TEST_ASSERT(!run(60.0f, 15.0f, 1));     // starts over
  TEST_ASSERT(!run(71.0f, 15.0f, 60));
  TEST_ASSERT(!run(69.5f, 15.0f, 5));     // noise does not start over
  TEST_ASSERT(!run(NAN, 15.0f, 4));       // nor a short gap
  TEST_ASSERT(run(71.0f, 15.0f, 53));
  TEST_ASSERT(std::abs(d.limit() - 70.0f) < 0.01f);
  TEST_ASSERT(d.take_start_message(now));
  TEST_ASSERT(run(67.5f, 15.0f, 60));
  TEST_ASSERT(run(NAN, NAN, 60));         // failed sensor: no all-clear
  TEST_ASSERT(!run(67.0f, 15.0f, 1));
  TEST_ASSERT(d.take_end_message());
  // A long gap starts over
  TEST_ASSERT(!run(75.0f, 15.0f, 100));
  TEST_ASSERT(!run(NAN, 15.0f, 10));
  TEST_ASSERT(!run(75.0f, 15.0f, 100));
  TEST_ASSERT(run(75.0f, 15.0f, 21));
  TEST_ASSERT(!d.take_start_message(now));  // one message per day
  TEST_ASSERT(!run(50.0f, 15.0f, 1));
  TEST_ASSERT(!d.take_end_message());       // and no all-clear for a silent one
  // Cold: 5 points earlier, with hysteresis, kept while the temperature is unknown
  TEST_ASSERT(!run(66.0f, 5.5f, 150));
  TEST_ASSERT(run(66.0f, 4.0f, 121));
  TEST_ASSERT(std::abs(d.limit() - 65.0f) < 0.01f);
  TEST_ASSERT(run(66.0f, 5.5f, 1));
  TEST_ASSERT(run(66.0f, NAN, 60));
  TEST_ASSERT(!run(66.0f, 7.0f, 1));        // milder: 70 % again
  run(50.0f, 7.0f, 24u * 60u);
  TEST_ASSERT(run(80.0f, 7.0f, 121));
  TEST_ASSERT(d.take_start_message(now));   // the next day

  auto has = [](const std::string &t, const char *part) { return t.find(part) != std::string::npos; };
  TEST_ASSERT(compare_outdoor(10.0f, 6.0f) == Outdoor::DRIER && compare_outdoor(10.0f, 11.0f) == Outdoor::WETTER);
  TEST_ASSERT(compare_outdoor(10.0f, NAN) == Outdoor::UNKNOWN && compare_outdoor(NAN, 6.0f) == Outdoor::UNKNOWN);
  TEST_ASSERT(message(74.0f, 70.0f, Outdoor::UNKNOWN, true) == "seit 2 Stunden über 70 % (jetzt 74 %).");
  TEST_ASSERT(has(message(74.0f, 70.0f, Outdoor::DRIER, false), "Smart-Automatik einschalten"));
  TEST_ASSERT(has(message(74.0f, 70.0f, Outdoor::DRIER, true), "Max. Stufe"));
  TEST_ASSERT(has(message(74.0f, 70.0f, Outdoor::WETTER, false), "Entfeuchter"));
  TEST_ASSERT(clamp_threshold(10.0f) == 60.0f && clamp_threshold(99.0f) == 85.0f && clamp_threshold(NAN) == 70.0f);
  return true;
}

// ============================================================
// T-8r: Fan speed monitoring (fan_monitor.h)
// ============================================================
bool test_fan_monitor() {
  using namespace ventosync::fan_monitor;
  uint32_t now = 0xFFFFF000u;  // wraps during the test
  Detector d;
  // Feeds `seconds` of one command; returns the seconds until the fault changed (0 = no change).
  auto run = [&](Detector &det, float target, float rpm, int seconds) {
    const Fault before = det.fault();
    int changed = 0;
    for (int s = 1; s <= seconds; s++) {
      now += 1000;
      if (det.update(target, rpm, now) != before && changed == 0) changed = s;
    }
    return changed;
  };
  // Heat recovery: 50 s per direction with 5 s of ramp at both ends
  auto cycles = [&](Detector &det, float supply_rpm, float extract_rpm, int count) {
    const Fault before = det.fault();
    int changed = 0, s = 0;
    for (int half = 0; half < 2 * count; half++) {
      const float sign = half % 2 == 0 ? 1.0f : -1.0f, rpm = half % 2 == 0 ? supply_rpm : extract_rpm;
      for (int i = 0; i < 50; i++) {
        const float ramp = std::min({1.0f, static_cast<float>(i) / 5.0f, static_cast<float>(50 - i) / 5.0f});
        now += 1000;
        s++;
        if (det.update(sign * 893.0f * ramp, rpm, now) != before && changed == 0) changed = s;
      }
    }
    return changed;
  };

  // Normal operation, tolerance at level 1, stop
  TEST_ASSERT(cycles(d, 890, 880, 20) == 0);
  TEST_ASSERT(run(d, 893, 640, 1000) == 0);
  TEST_ASSERT(run(d, 0, 0, 1000) == 0);
  TEST_ASSERT(status_text(d, true) == "In Ordnung");
  TEST_ASSERT(status_text(d, false) == "Nicht überwacht (Lüfter ohne Drehzahlsignal)");

  // Standstill in a steady direction: 60 s after settling; kept while the fan is off
  int s = run(d, 893, 0, 120);
  TEST_ASSERT(s >= 65 && s <= 75);
  TEST_ASSERT(d.fault() == Fault::STALLED);
  TEST_ASSERT(status_text(d, true) == "Steht still oder kein Drehzahlsignal");
  TEST_ASSERT(run(d, 0, 0, 600) == 0);
  // All-clear after two minutes at speed
  s = run(d, 893, 890, 200);
  TEST_ASSERT(s >= 120 && s <= 135);
  TEST_ASSERT(d.fault() == Fault::NONE);

  // Standstill in heat recovery: found within three minutes
  s = cycles(d, 0, 0, 5);
  TEST_ASSERT(s > 60 && s <= 180);
  // Unusable readings neither confirm nor clear
  TEST_ASSERT(run(d, 893, NAN, 1000) == 0);
  TEST_ASSERT(cycles(d, 890, 890, 10) > 0);

  // Fails in one direction only: found, and does not flap
  s = cycles(d, 890, 0, 6);
  TEST_ASSERT(s > 0 && d.fault() == Fault::STALLED);
  TEST_ASSERT(cycles(d, 890, 0, 20) == 0);

  // Too slow: after three judged minutes, then stalled for good
  Detector slow;
  s = run(slow, -2310, 1000, 400);
  TEST_ASSERT(s >= 180 && s <= 200);
  TEST_ASSERT(slow.fault() == Fault::SLOW);
  TEST_ASSERT(status_text(slow, true) == "Zu langsam: 1000 statt 2310 U/min");
  TEST_ASSERT(run(slow, -2310, 100, 70) > 0 && slow.fault() == Fault::STALLED);

  // A short standstill (the fan restarts itself) and a blocked main loop are no fault
  Detector brief;
  TEST_ASSERT(run(brief, 893, 890, 30) == 0);
  TEST_ASSERT(run(brief, 893, 0, 50) == 0);
  TEST_ASSERT(run(brief, 893, 890, 5) == 0);
  TEST_ASSERT(run(brief, 893, 0, 50) == 0);
  now += 600000;
  TEST_ASSERT(brief.update(893, 0, now) == Fault::NONE);
  return true;
}

// ============================================================
// T-8g: Level taken over from a peer's state packet (vacation mode)
// ============================================================
bool test_level_to_adopt() {
  using ventosync::packet::level_to_adopt;
  auto pkt = valid_packet();

  // Room switches from Smart-Automatik to the vacation preset (Stoßlüftung 3):
  // the receiver still runs the automatic while the packet is processed.
  pkt.current_mode_index = 3;
  pkt.fan_intensity = 3;
  TEST_ASSERT(level_to_adopt(pkt, 1, true) == 3);
  TEST_ASSERT(level_to_adopt(pkt, 1, false) == 3);
  // Compared with the level the fan runs on, not with a cache that already
  // holds the packet's level: the fan still on 1 takes over 3.
  TEST_ASSERT(level_to_adopt(pkt, 3, false) == 0);

  // Smart-Automatik keeps the local level while the receiver runs it …
  pkt.current_mode_index = 0;
  pkt.fan_intensity = 5;
  TEST_ASSERT(level_to_adopt(pkt, 2, true) == 0);
  // … but a packet that switches a manual receiver into it brings the level.
  TEST_ASSERT(level_to_adopt(pkt, 3, false) == 5);

  // Invalid levels are never applied.
  pkt.current_mode_index = 1;
  pkt.fan_intensity = 0;
  TEST_ASSERT(level_to_adopt(pkt, 4, false) == 0);
  pkt.fan_intensity = 11;
  TEST_ASSERT(level_to_adopt(pkt, 4, false) == 0);
  return true;
}

// ============================================================
// T-8h: Packets of another room are not adopted
// ============================================================
bool test_is_same_room() {
  using ventosync::packet::is_same_room;
  const auto pkt = valid_packet(); // floor 1, room 2

  TEST_ASSERT(is_same_room(pkt, 1, 2));
  TEST_ASSERT(!is_same_room(pkt, 1, 3)); // other room, same floor
  TEST_ASSERT(!is_same_room(pkt, 2, 2)); // same room ID, other floor
  TEST_ASSERT(!is_same_room(pkt, 2, 1)); // floor and room swapped
  return true;
}

// ============================================================
// T-8i: Fan types — VentoMaxx original vs. ebm-papst AxiRev 126 (fan_profile.h)
// ============================================================
bool test_fan_profiles() {
  using namespace ventosync::fan;
  constexpr float EPS = 0.0005f;

  // Option index <-> type <-> label; unknown indices fall back to the original fan
  TEST_ASSERT(DEFAULT_FAN_TYPE_INDEX == 0);
  TEST_ASSERT(from_index(0) == FanType::VENTOMAXX);
  TEST_ASSERT(from_index(1) == FanType::AXIREV_126);
  TEST_ASSERT(from_index(-1) == FanType::VENTOMAXX);
  TEST_ASSERT(from_index(FAN_TYPE_COUNT) == FanType::VENTOMAXX);
  TEST_ASSERT(index_from_name("VentoMaxx Original (ebm-papst 4412)") == 0);
  TEST_ASSERT(index_from_name("ebm-papst AxiRev 126") == 1);
  TEST_ASSERT(index_from_name("AxiRev") == -1);
  TEST_ASSERT(index_from_name(nullptr) == -1);
  for (int i = 0; i < FAN_TYPE_COUNT; ++i) TEST_ASSERT(index_from_name(name_of(from_index(i))) == i);

  // Original fan: the typed overloads are the unchanged legacy mapping
  for (int level = 1; level <= 10; ++level) {
    const float v = VentilationLogic::calculate_fan_speed_from_intensity(level, FanType::VENTOMAXX);
    TEST_ASSERT(std::abs(v - VentilationLogic::calculate_fan_speed_from_intensity(level)) < EPS);
    for (int dir = 0; dir <= 1; ++dir) {
      TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_pwm(v, dir, FanType::VENTOMAXX) -
                           VentilationLogic::calculate_fan_pwm(v, dir)) < EPS);
    }
  }

  // AxiRev levels: strictly increasing, level 1 above the 500 rpm minimum, level 10 = 2310 rpm
  // (the old level 8 — the range above is too loud), evenly spread (each step +10–12 %)
  float prev = 0.0f;
  for (int level = 1; level <= 10; ++level) {
    const float v = VentilationLogic::calculate_fan_speed_from_intensity(level, FanType::AXIREV_126);
    TEST_ASSERT(v > prev);
    TEST_ASSERT(axirev_rpm_for_level(level) >= AXIREV_MIN_RPM);
    // speed fraction = flow / installed maximum (fan laws: flow ~ rpm)
    TEST_ASSERT(std::abs(v * AXIREV_INSTALLED_MAX_FLOW_M3H - volume_flow_m3h(level, FanType::AXIREV_126)) < 0.01f);
    if (level > 1) TEST_ASSERT(v / prev > 1.10f && v / prev < 1.12f);
    prev = v;
  }
  TEST_ASSERT(std::abs(axirev_speed_for_level(10) - 0.55f) < EPS);
  TEST_ASSERT(std::abs(axirev_rpm_for_level(1) - 892.5f) < 0.5f);
  TEST_ASSERT(std::abs(axirev_rpm_for_level(10) - AXIREV_TOP_LEVEL_RPM) < 0.5f);
  TEST_ASSERT(std::abs(AXIREV_TOP_LEVEL_RPM - 2310.0f) < 0.5f);
  TEST_ASSERT(std::abs(axirev_speed_for_level(0) - axirev_speed_for_level(1)) < EPS);    // clamped
  TEST_ASSERT(std::abs(axirev_speed_for_level(11) - axirev_speed_for_level(10)) < EPS);  // clamped

  // AxiRev PWM (data sheet §3.1 + board shift): stop, plateau, linear ramp, saturated full speed
  constexpr float SX = AXIREV_PWM_SHIFT_EXHAUST;
  constexpr float SI = AXIREV_PWM_SHIFT_INTAKE;
  TEST_ASSERT(std::abs(axirev_pwm(0.0f, 0) - 0.50f) < EPS);  // stop is never shifted
  TEST_ASSERT(std::abs(axirev_pwm(0.04f, 1) - 0.50f) < EPS);
  TEST_ASSERT(std::abs(axirev_pwm(NAN, 1) - 0.50f) < EPS);
  TEST_ASSERT(std::abs(axirev_pwm(1.0f, 0) - (0.05f + SX)) < EPS);
  TEST_ASSERT(std::abs(axirev_pwm(1.0f, 1) - (0.95f + SI)) < EPS);
  TEST_ASSERT(std::abs(axirev_pwm(1.5f, 1) - (0.95f + SI)) < EPS);
  TEST_ASSERT(std::abs(axirev_pwm(500.0f / 4200.0f, 0) - (0.40f + SX)) < EPS);  // 500 rpm
  TEST_ASSERT(std::abs(axirev_pwm(500.0f / 4200.0f, 1) - (0.60f + SI)) < EPS);
  TEST_ASSERT(std::abs(axirev_pwm(0.06f, 0) - (0.40f + SX)) < EPS);  // 252 rpm -> 500 rpm plateau
  TEST_ASSERT(std::abs(axirev_pwm(2350.0f / 4200.0f, 0) - (0.25f + SX)) < EPS);  // middle of the ramp
  TEST_ASSERT(std::abs(axirev_pwm(0.99f, 0) - (0.40f - (0.99f * 4200.0f - 500.0f) / 3700.0f * 0.30f + SX)) < EPS);
  // Every level stays outside the stop band even as the fan sees it (command − shift),
  // both directions mirror each other around the shifted centre, more level = further from it
  float prev_ex = 0.5f;
  for (int level = 1; level <= 10; ++level) {
    const float v = axirev_speed_for_level(level);
    const float ex = VentilationLogic::calculate_fan_pwm(v, 0, FanType::AXIREV_126);
    const float in = VentilationLogic::calculate_fan_pwm(v, 1, FanType::AXIREV_126);
    TEST_ASSERT(ex - SX < 0.45f && in - SI > 0.55f);
    TEST_ASSERT(ex > 0.0f && in < 1.0f);
    TEST_ASSERT(std::abs((ex - SX) + (in - SI) - 1.0f) < EPS);
    TEST_ASSERT(ex < prev_ex);
    prev_ex = ex;
  }
  TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_pwm(axirev_speed_for_level(1), 0, FanType::AXIREV_126) -
                       (0.3682f + SX)) < 0.001f);
  // Level 10 (2310 rpm): 27.4 % / 76.7 % — far from the saturated full-speed band
  TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_pwm(axirev_speed_for_level(10), 0, FanType::AXIREV_126) -
                       0.2737f) < 0.001f);
  TEST_ASSERT(std::abs(VentilationLogic::calculate_fan_pwm(axirev_speed_for_level(10), 1, FanType::AXIREV_126) -
                       0.7674f) < 0.001f);

  // Volume flow: original 17–43 m³/h; AxiRev 17–44 m³/h, level 1 as the original, never less
  auto flow_is = [](int level, FanType type, float expected) {
    return std::abs(volume_flow_m3h(level, type) - expected) < 0.001f;
  };
  TEST_ASSERT(flow_is(0, FanType::VENTOMAXX, 0.0f));
  TEST_ASSERT(flow_is(0, FanType::AXIREV_126, 0.0f));
  TEST_ASSERT(flow_is(1, FanType::VENTOMAXX, 17.0f));
  TEST_ASSERT(flow_is(10, FanType::VENTOMAXX, 43.0f));
  TEST_ASSERT(flow_is(12, FanType::VENTOMAXX, 43.0f));
  TEST_ASSERT(flow_is(1, FanType::AXIREV_126, 17.0f));
  TEST_ASSERT(flow_is(10, FanType::AXIREV_126, 44.0f));
  for (int level = 1; level <= 10; ++level) {
    const float orig = volume_flow_m3h(level, FanType::VENTOMAXX);
    const float axi = volume_flow_m3h(level, FanType::AXIREV_126);
    TEST_ASSERT(level == 1 ? std::abs(axi - orig) < 0.001f : axi > orig);
    if (level > 1) {
      TEST_ASSERT(axi > volume_flow_m3h(level - 1, FanType::AXIREV_126));
      TEST_ASSERT(orig > volume_flow_m3h(level - 1, FanType::VENTOMAXX));
    }
  }
  return true;
}

// ---------------------------------------------------------------------------
// T-8j: AxiRev board calibration and PWM frequency
// ---------------------------------------------------------------------------
bool test_fan_calibration() {
  using namespace ventosync::fan;

  // PWM frequency and tacho per type
  TEST_ASSERT(std::abs(pwm_frequency_hz(FanType::AXIREV_126) - 2000.0f) < 0.1f);  // 1 kHz ran less smoothly
  TEST_ASSERT(std::abs(pwm_frequency_hz(FanType::VENTOMAXX) - 2000.0f) < 0.1f);
  TEST_ASSERT(has_tacho(FanType::AXIREV_126));
  TEST_ASSERT(!has_tacho(FanType::VENTOMAXX));

  // Calibration point (PCB v2.0, 2 kHz): 900 rpm at 65.3 % intake / 38.8 % exhaust
  const float s900 = 900.0f / AXIREV_MAX_RPM;
  TEST_ASSERT(std::abs(axirev_pwm(s900, 1) - 0.653f) < 1e-4f);
  TEST_ASSERT(std::abs(axirev_pwm(s900, 0) - 0.388f) < 1e-4f);
  // The whole curve is shifted by ~+2 points (the same in both directions)
  TEST_ASSERT(std::abs(AXIREV_PWM_SHIFT_INTAKE - 0.02057f) < 1e-4f);
  TEST_ASSERT(std::abs(AXIREV_PWM_SHIFT_EXHAUST - 0.02043f) < 1e-4f);
  // Level 1 (892.5 rpm) lies next to the calibration point
  TEST_ASSERT(std::abs(axirev_pwm(axirev_speed_for_level(1), 1) - 0.6524f) < 2e-4f);
  TEST_ASSERT(std::abs(axirev_pwm(axirev_speed_for_level(1), 0) - 0.3886f) < 2e-4f);
  // Shifted characteristic: same slope as the data sheet, 500 rpm at 62.1 % / 42.0 %,
  // full speed still inside the saturated band (≤ 10 % / ≥ 90 % as the fan sees it)
  TEST_ASSERT(std::abs(axirev_pwm(AXIREV_MIN_RPM / AXIREV_MAX_RPM, 1) - 0.6206f) < 2e-4f);
  TEST_ASSERT(std::abs(axirev_pwm(AXIREV_MIN_RPM / AXIREV_MAX_RPM, 0) - 0.4204f) < 2e-4f);
  TEST_ASSERT(axirev_pwm(1.0f, 1) - AXIREV_PWM_SHIFT_INTAKE >= 0.90f);
  TEST_ASSERT(axirev_pwm(1.0f, 0) - AXIREV_PWM_SHIFT_EXHAUST <= 0.10f);
  TEST_ASSERT(axirev_pwm(1.0f, 1) < 1.0f);
  return true;
}

// ============================================================
// T-8k: Room-wide settings registry (room_settings.h)
// ============================================================
bool test_room_settings() {
  namespace rs = ventosync::settings;

  // Peer adoption uses the HA slider ranges (CO2 400-2000 ppm, humidity 40-100 %)
  TEST_ASSERT(rs::AUTO_CO2_THRESHOLD.min == 400 && rs::AUTO_CO2_THRESHOLD.max == 2000);
  TEST_ASSERT(rs::AUTO_HUMIDITY_THRESHOLD.min == 40 && rs::AUTO_HUMIDITY_THRESHOLD.max == 100);
  TEST_ASSERT(!rs::should_adopt(5000, 1000, rs::AUTO_CO2_THRESHOLD));  // accepted up to 1.1.5
  TEST_ASSERT(!rs::should_adopt(2050, 1000, rs::AUTO_CO2_THRESHOLD));
  TEST_ASSERT(rs::should_adopt(2000, 1000, rs::AUTO_CO2_THRESHOLD));
  TEST_ASSERT(rs::should_adopt(400, 1000, rs::AUTO_CO2_THRESHOLD));
  TEST_ASSERT(!rs::should_adopt(399, 1000, rs::AUTO_CO2_THRESHOLD));
  TEST_ASSERT(!rs::should_adopt(1000, 1000, rs::AUTO_CO2_THRESHOLD));  // unchanged
  TEST_ASSERT(!rs::should_adopt(0, 60, rs::AUTO_HUMIDITY_THRESHOLD));   // accepted up to 1.1.5
  TEST_ASSERT(!rs::should_adopt(39, 60, rs::AUTO_HUMIDITY_THRESHOLD));
  TEST_ASSERT(rs::should_adopt(40, 60, rs::AUTO_HUMIDITY_THRESHOLD));
  TEST_ASSERT(!rs::should_adopt(101, 60, rs::AUTO_HUMIDITY_THRESHOLD));
  // Min / max level only inside their own sliders (1-3 / 5-10)
  TEST_ASSERT(!rs::should_adopt(4, 2, rs::AUTO_MIN_FAN_LEVEL));
  TEST_ASSERT(!rs::should_adopt(4, 7, rs::AUTO_MAX_FAN_LEVEL));
  TEST_ASSERT(rs::should_adopt(-5, 0, rs::AUTO_PRESENCE));
  TEST_ASSERT(!rs::should_adopt(121, 30, rs::VENT_TIMER));
  TEST_ASSERT(rs::should_adopt(0, 30, rs::VENT_TIMER));  // 0 = continuous

  // Local values (HA, dashboard) are clamped into the slider range
  TEST_ASSERT(rs::AUTO_CO2_THRESHOLD.clamp(5000) == 2000);
  TEST_ASSERT(rs::AUTO_CO2_THRESHOLD.clamp(-1) == 400);
  TEST_ASSERT(rs::AUTO_HUMIDITY_THRESHOLD.clamp(10) == 40);
  TEST_ASSERT(rs::LED_MAX_BRIGHTNESS.clamp(80) == 80);

  // Room-wide keys (dashboard RAUMWEIT badge via /meta)
  TEST_ASSERT(rs::is_room_wide("auto_co2_threshold"));
  TEST_ASSERT(rs::is_room_wide("co2_boost_start") && rs::is_room_wide("co2_boost_target"));
  TEST_ASSERT(rs::is_room_wide("hvac_enabled"));
  TEST_ASSERT(rs::is_room_wide("luefter_modus"));
  TEST_ASSERT(rs::is_room_wide("night_enabled") && rs::is_room_wide("night_start"));
  TEST_ASSERT(!rs::is_room_wide("peer_check"));  // per device (badge was wrong up to 1.1.5)
  TEST_ASSERT(!rs::is_room_wide("child_lock"));
  TEST_ASSERT(!rs::is_room_wide("nox_boost_threshold"));  // threshold per device
  TEST_ASSERT(!rs::is_room_wide("config_room_id"));

  // range_of(): empty range for switches / selects / unknown keys
  constexpr rs::Range sw = rs::range_of("hvac_enabled");
  constexpr rs::Range unknown = rs::range_of("no_such_key");
  TEST_ASSERT(sw.min > sw.max && unknown.min > unknown.max);

  // Every entry: unique key, NUMBER entries with a valid range
  constexpr size_t N = rs::COUNT;
  for (size_t i = 0; i < N; i++) {
    const auto &e = rs::ROOM_SETTINGS[i];
    TEST_ASSERT(!e.key.empty() && !e.yaml_id.empty());
    if (e.kind == rs::Kind::NUMBER) TEST_ASSERT(e.range.min < e.range.max);
    for (size_t j = i + 1; j < N; j++) TEST_ASSERT(e.key != rs::ROOM_SETTINGS[j].key);
  }
  return true;
}

// ============================================================
// T-8l: Smart-Automatik level decision chain (auto_level.h decide())
// ============================================================
// [1.7.0] T-8r: Outdoor temperature (outdoor_temp.h)
// ============================================================
bool test_outdoor_temp() {
  namespace od = ventosync::outdoor;
  constexpr uint32_t STEP = 10000, MIN = 60000, HOUR = 60 * MIN;
  const auto near = [](float a, float b, float tolerance = 0.15f) { return std::fabs(a - b) <= tolerance; };
  // What the NTC shows in heat recovery with 35 % room heat in its reading
  const auto ntc = [](float out, float room = 21.0f) { return out + 0.35f * (room - out); };
  uint32_t now = 0xFFFFFFFFu - 30 * MIN;  // millis() wraps during the test
  const auto run = [&](od::Estimator &e, uint32_t ms, od::Inputs in) {
    for (uint32_t t = 0; t < ms; t += STEP) {
      in.now_ms = now += STEP;
      e.update(in);
    }
  };
  const auto air = [](bool heat_recovery, float t_ntc, float room, float reference) {
    od::Inputs in;
    in.heat_recovery = heat_recovery;
    in.one_way = !heat_recovery;
    in.ntc = t_ntc;
    in.room = room;
    in.reference = reference;
    return in;
  };
  const auto recovery = [&](float out, float reference) {
    return air(true, ntc(out), 21.0f, reference);
  };

  // 1. Without setting and reference nothing changes
  od::Estimator plain;
  TEST_ASSERT(std::isnan(plain.value()) && plain.source() == od::Source::NONE);
  run(plain, HOUR, recovery(5, NAN));
  TEST_ASSERT(plain.value() == ntc(5) && plain.source() == od::Source::NTC && plain.share_pct() == 0);

  // 2. Setting by hand: the correction grows with the difference to the room, also in summer
  od::Estimator manual;
  manual.set_share_pct(35);
  for (const float out : {-12.0f, 0.0f, 5.0f, 14.0f, 30.0f}) {
    run(manual, STEP, recovery(out, NAN));
    TEST_ASSERT(near(manual.value(), out) && manual.source() == od::Source::NTC_CORRECTED);
  }
  // The supply air loses the same share; the efficiency does not depend on it
  const float supply = manual.supply_air(ntc(17.0f), 21.0f), outdoor = 5.0f;
  TEST_ASSERT(near(supply, 17.0f));
  TEST_ASSERT(near((supply - outdoor) / (21.0f - outdoor), (ntc(17.0f) - ntc(outdoor)) / (21.0f - ntc(outdoor)), 0.001f));
  TEST_ASSERT(manual.supply_air(19.0f, NAN) == 19.0f && std::isnan(manual.supply_air(NAN, 21.0f)));
  TEST_ASSERT(plain.supply_air(19.0f, 21.0f) == 19.0f);
  // Without a room temperature there is nothing to correct with
  od::Estimator no_room;
  no_room.set_share_pct(35);
  run(no_room, STEP, air(true, 9.0f, NAN, NAN));
  TEST_ASSERT(no_room.value() == 9.0f && no_room.source() == od::Source::NTC);

  // 3. One-way airflow: the unit cools down, the correction fades out and comes back
  run(manual, STEP, air(false, ntc(-12), 21.0f, NAN));
  TEST_ASSERT(near(manual.value(), -12, 0.6f));
  run(manual, HOUR, air(false, -12.0f, 21.0f, NAN));
  TEST_ASSERT(near(manual.value(), -12));
  run(manual, STEP, air(false, NAN, 21.0f, NAN));  // blows out: cannot measure
  TEST_ASSERT(std::isnan(manual.value()) && manual.source() == od::Source::NONE);
  run(manual, HOUR, recovery(-12, NAN));
  TEST_ASSERT(near(manual.value(), -12));

  // 4. The reference is used at once and teaches the share; without it the corrected NTC takes over
  od::Estimator learned;
  run(learned, 2 * STEP, recovery(5, 5));
  TEST_ASSERT(learned.value() == 5.0f && learned.source() == od::Source::REFERENCE && learned.share_pct() == 35);
  run(learned, 14 * MIN, recovery(0, NAN));
  TEST_ASSERT(learned.source() == od::Source::REFERENCE);  // bridges a restart of Home Assistant
  run(learned, 2 * MIN, recovery(0, NAN));
  TEST_ASSERT(near(learned.value(), 0, 0.3f) && learned.source() == od::Source::NTC_CORRECTED);
  // A stored share changes slowly: 6 h with a sensor that now sees no room heat
  od::Estimator stored;
  stored.set_share_pct(35);
  run(stored, 6 * HOUR, air(true, 5.0f, 21.0f, 5.0f));
  TEST_ASSERT(stored.share_pct() > 25 && stored.share_pct() < 29);
  stored.set_share_pct(stored.share_pct());  // the glue hands the own value back every time
  run(stored, 72 * HOUR, air(true, 5.0f, 21.0f, 5.0f));
  TEST_ASSERT(stored.share_pct() <= 2);
  // Nothing is learned in one-way operation or with a small difference to the room
  od::Estimator idle;
  run(idle, HOUR, air(false, 9.0f, 21.0f, 5.0f));
  run(idle, 10 * MIN, air(true, 9.0f, 21.0f, 5.0f));  // not settled yet
  run(idle, 2 * HOUR, air(true, 20.0f, 21.0f, 17.0f));
  TEST_ASSERT(idle.share_pct() == 0);

  // 5. Plausibility: the NTC lies between outdoors and the room
  od::Estimator peak;
  run(peak, STEP, recovery(5, 14));  // heat pump defrosting next to its sensor
  TEST_ASSERT(near(peak.value(), ntc(5) + od::NTC_TOLERANCE_K, 0.01f));
  run(peak, STEP, recovery(5, -30));  // broken reference
  TEST_ASSERT(peak.value() > -10.0f && peak.value() < 5.0f);
  run(peak, STEP, recovery(5, 200));  // not a temperature: the last good one stays for 15 min
  TEST_ASSERT(peak.value() < 5.0f);
  // A device without NTC (or one that blows out) takes the reference as it is
  od::Estimator bare;
  run(bare, STEP, air(false, NAN, NAN, -8.0f));
  TEST_ASSERT(bare.value() == -8.0f && bare.source() == od::Source::REFERENCE);

  // 6. Limits and labels
  bare.set_share_pct(90);
  TEST_ASSERT(bare.share_pct() == od::SHARE_MAX_PCT);
  TEST_ASSERT(std::string(od::source_label(od::Source::REFERENCE)) == "Home Assistant");
  TEST_ASSERT(std::string(od::source_label(od::Source::NONE)) == "Kein Messwert");
  return true;
}

// ============================================================
// T-8n: Frost protection — stages, direction swap, short burst
//       (frost_guard.h, VentilationStateMachine)
// ============================================================
bool test_frost_protection() {
  namespace fr = ventosync::frost;
  using SM = esphome::VentilationStateMachine;
  constexpr uint32_t MIN = 60u * 1000u;

  // 1. Stages with hysteresis
  fr::Guard g;
  g.update(0, NAN);
  TEST_ASSERT(!g.cold() && !g.severe() && std::isnan(g.t_out()));
  g.update(10000, 2.0f);
  TEST_ASSERT(!g.cold());
  g.update(20000, 1.9f);
  TEST_ASSERT(g.cold() && !g.severe());
  g.update(30000, 2.9f);
  TEST_ASSERT(g.cold());
  g.update(40000, 3.0f);
  TEST_ASSERT(!g.cold());
  g.update(50000, -10.0f);
  TEST_ASSERT(g.cold() && !g.severe());
  g.update(60000, -10.1f);
  TEST_ASSERT(g.severe());
  g.update(70000, -9.1f);
  TEST_ASSERT(g.severe());
  g.update(80000, -9.0f);
  TEST_ASSERT(g.cold() && !g.severe());
  // The last value is held while nothing is measured, then it is unknown
  g.update(80000 + fr::HOLD_MS - 1, NAN);
  TEST_ASSERT(g.cold() && g.t_out() == -9.0f);
  g.update(80000 + fr::HOLD_MS, NAN);
  TEST_ASSERT(!g.cold() && std::isnan(g.t_out()));
  TEST_ASSERT(fr::min_valid(NAN, 3.0f) == 3.0f && fr::min_valid(3.0f, NAN) == 3.0f && fr::min_valid(-1.0f, 3.0f) == -1.0f);
  TEST_ASSERT(std::isnan(fr::min_valid(NAN, NAN)));

  // 2. Interval: 15 / 8 min, none without a device that blows in; always swap back
  TEST_ASSERT(fr::vent_swap_interval_ms(false, false, true, false) == 0);
  TEST_ASSERT(fr::vent_swap_interval_ms(true, false, true, false) == 15u * MIN);
  TEST_ASSERT(fr::vent_swap_interval_ms(true, true, true, false) == 8u * MIN);
  TEST_ASSERT(fr::vent_swap_interval_ms(true, true, false, false) == 0);
  TEST_ASSERT(fr::vent_swap_interval_ms(true, true, false, true) == 8u * MIN);
  TEST_ASSERT(fr::vent_swap_interval_ms(false, false, true, true) == 15u * MIN);

  // 3. Swap: counted from the start of the mode, both phase groups stay opposite
  const uint32_t t0 = UINT32_MAX - 20u * MIN;  // crosses the millis() wrap
  SM a;
  a.set_mode(esphome::MODE_VENTILATION, t0);
  TEST_ASSERT(a.set_vent_swap_interval(15u * MIN) && !a.set_vent_swap_interval(15u * MIN));
  TEST_ASSERT((a.update(t0 + 15u * MIN - 1u), !a.vent_swapped));
  TEST_ASSERT(a.direction_in_for(true) && !a.direction_in_for(false));
  TEST_ASSERT(a.update(t0 + 15u * MIN));
  TEST_ASSERT(!a.direction_in_for(true) && a.direction_in_for(false));
  bool in = true;
  TEST_ASSERT(a.peer_direction_in(esphome::MODE_VENTILATION, true, t0, in) && !in);
  TEST_ASSERT(a.vent_direction_elapsed(t0 + 20u * MIN) == 5u * MIN);
  a.set_mode(esphome::MODE_VENTILATION, t0 + 20u * MIN, 60u * MIN);  // other timer: direction stays
  TEST_ASSERT(a.vent_swapped);
  a.set_vent_swap_interval(8u * MIN);  // colder: the shorter interval counts at once
  TEST_ASSERT(a.update(t0 + 23u * MIN) && !a.vent_swapped);
  a.set_vent_swap_interval(0);
  TEST_ASSERT((a.update(t0 + 50u * MIN), !a.vent_swapped));
  // A long time without a swap saturates instead of wrapping
  SM l;
  l.set_mode(esphome::MODE_VENTILATION, 0);
  uint32_t t = 0;
  for (int h = 0; h < 24 * 60; h++) l.update(t += 60u * MIN);  // 60 days
  TEST_ASSERT(l.vent_direction_elapsed(t) >= SM::VENT_DIRECTION_MAX_MS - 1u);

  // 4. Mirroring the leading device
  SM m, s;
  m.set_mode(esphome::MODE_VENTILATION, 0);
  s.set_mode(esphome::MODE_VENTILATION, 0);
  m.set_vent_swap_interval(8u * MIN);
  m.update(8u * MIN);
  TEST_ASSERT(s.sync_vent_swap(9u * MIN, m.vent_swapped, m.vent_direction_elapsed(9u * MIN), m.vent_swap_interval_ms));
  TEST_ASSERT(s.vent_swapped && s.vent_direction_elapsed(9u * MIN) == 1u * MIN);
  TEST_ASSERT((s.update(16u * MIN - 1u), s.vent_swapped));
  TEST_ASSERT(s.update(16u * MIN) && !s.vent_swapped);  // on its own, without another packet
  // A packet sent just before the leader's swap does not undo our own one ...
  TEST_ASSERT(!s.sync_vent_swap(16u * MIN + 500u, true, 8u * MIN - 1000u, 8u * MIN) && !s.vent_swapped);
  // ... an older direction does, small differences are kept, larger ones corrected
  TEST_ASSERT(!s.sync_vent_swap(17u * MIN, false, 1u * MIN - 1000u, 8u * MIN) && s.vent_direction_start == 16u * MIN);
  TEST_ASSERT(!s.sync_vent_swap(17u * MIN, false, 2u * MIN, 8u * MIN) && s.vent_direction_start == 15u * MIN);
  TEST_ASSERT(s.sync_vent_swap(17u * MIN, true, 3u * MIN, 0) && s.vent_swapped && s.vent_swap_interval_ms == 0);
  s.set_mode(esphome::MODE_ECO_RECOVERY, 18u * MIN);
  TEST_ASSERT(!s.sync_vent_swap(18u * MIN, true, 0, 8u * MIN));
  s.set_mode(esphome::MODE_VENTILATION, 19u * MIN);  // starts in the normal direction again
  TEST_ASSERT(!s.vent_swapped && s.vent_swap_interval_ms == 0);

  // 5. Stoßlüftung burst: 5 min below -10 °C, never resumed, schedule unchanged
  SM b;
  b.set_mode(esphome::MODE_STOSSLUEFTUNG, 0);
  b.limit_stoss_burst(1u * MIN, true);
  TEST_ASSERT(b.stoss_active_ms() == 5u * MIN);
  b.limit_stoss_burst(2u * MIN, false);
  TEST_ASSERT(b.stoss_active_ms() == 15u * MIN);
  b.limit_stoss_burst(4u * MIN, true);
  TEST_ASSERT(b.get_target_state(5u * MIN - 1000u).ramp_factor < 0.5f);
  TEST_ASSERT(b.update(5u * MIN) && !b.stoss_active_phase);
  b.limit_stoss_burst(6u * MIN, false);
  b.update(6u * MIN);
  TEST_ASSERT(!b.stoss_active_phase);
  b.limit_stoss_burst(121u * MIN, false);  // next burst: warm again
  b.update(121u * MIN);
  TEST_ASSERT(b.stoss_active_phase && b.stoss_direction_flip && !b.stoss_shortened);
  b.limit_stoss_burst(130u * MIN, true);  // cold in the middle of the burst
  b.update(130u * MIN);
  TEST_ASSERT(!b.stoss_active_phase);
  b.set_mode(esphome::MODE_ECO_RECOVERY, 131u * MIN);
  b.limit_stoss_burst(131u * MIN, true);
  TEST_ASSERT(!b.stoss_shortened);

  // 6. Leader of the swap: lowest device ID among the fresh peers
  std::vector<esphome::PeerState> peers(2);
  peers[0].device_id = 1; peers[0].last_seen_ms = 0;
  peers[1].device_id = 3; peers[1].last_seen_ms = 900000;
  TEST_ASSERT(ventosync::room::lowest_fresh_device_id(2, peers, 1000, 300000) == 1);
  TEST_ASSERT(ventosync::room::lowest_fresh_device_id(2, peers, 900000, 300000) == 2);

  // 7. Automatik-Status
  using namespace ventosync::auto_status;
  Inputs i;
  i.mode_label = "Durchlüften";
  i.level = 4;
  i.frost_t_out = -3.24f;
  i.frost_vent_swap_min = 15;
  TEST_ASSERT(describe(i).text == "Frostschutz (-3,2 °C außen): Durchlüften wechselt alle 15 min die Richtung → Stufe 4");
  TEST_ASSERT(std::string(reason_key(describe(i).reason)) == "frostschutz");
  i.vacation = true;  // the vacation preset can be Durchlüften
  TEST_ASSERT(describe(i).reason == Reason::FROST);
  i.window_paused = true;
  TEST_ASSERT(describe(i).reason != Reason::FROST);
  i.window_paused = i.vacation = false;
  i.frost_vent_swap_min = 0;
  i.frost_stoss_shortened = true;
  i.frost_t_out = NAN;
  TEST_ASSERT(describe(i).text == "Frostschutz: Stoßlüftung auf 5 min verkürzt → Stufe 4");
  i.auto_mode = true;
  TEST_ASSERT(describe(i).reason != Reason::FROST);
  i.auto_mode = i.frost_stoss_shortened = false;
  TEST_ASSERT(describe(i).reason == Reason::MANUAL);
  return true;
}

// ============================================================
// T-8o: CO2 intensive ventilation (co2_boost.h) and its status text
// ============================================================
bool test_co2_boost() {
  namespace cb = ventosync::co2_boost;
  constexpr uint32_t MIN = 60000u;

  TEST_ASSERT(cb::is_high_level(5, 2, 7) && !cb::is_high_level(4, 2, 7));
  TEST_ASSERT(cb::is_high_level(6, 1, 10) && !cb::is_high_level(5, 1, 10));

  const uint32_t t0 = UINT32_MAX - 20 * MIN;  // millis() wraps during the test
  const auto base = [&](float co2 = 1300.0f) {
    cb::Inputs in;
    in.now_ms = t0;
    in.automatic = in.high_level = true;
    in.co2_ppm = co2;
    return in;
  };
  const auto started = [&](cb::Detector &d) {
    cb::Inputs in = base();
    d.update(in);
    in.now_ms = t0 + cb::START_DELAY_MS;
    return d.update(in) == cb::Event::STARTED && d.active();
  };

  // 1. Starts after 15 min, not earlier; noise around the start value does not reset the delay
  {
    cb::Detector d;
    cb::Inputs in = base();
    TEST_ASSERT(d.update(in) == cb::Event::NONE);
    in.now_ms = t0 + 5 * MIN;
    in.co2_ppm = 1155.0f;
    d.update(in);
    in.now_ms = t0 + cb::START_DELAY_MS;
    TEST_ASSERT(d.update(in) == cb::Event::NONE);  // delay over, but below the start value
    in.co2_ppm = 1200.0f;
    TEST_ASSERT(d.update(in) == cb::Event::STARTED);
  }
  // 2. Everything that prevents a start also restarts the delay
  void (*const blockers[])(cb::Inputs &) = {
      [](cb::Inputs &i) { i.co2_ppm = 1140.0f; },
      [](cb::Inputs &i) { i.co2_ppm = NAN; },
      [](cb::Inputs &i) { i.high_level = false; },
      [](cb::Inputs &i) { i.automatic = false; },
      [](cb::Inputs &i) { i.level_override = true; },
      [](cb::Inputs &i) { i.heat_recovery_locked = true; },
      [](cb::Inputs &i) { i.window_paused = true; },
  };
  for (const auto block : blockers) {
    cb::Detector d;
    d.update(base());
    cb::Inputs in = base();
    in.now_ms = t0 + 10 * MIN;
    block(in);
    d.update(in);
    in = base();
    in.now_ms = t0 + 16 * MIN;
    TEST_ASSERT(d.update(in) == cb::Event::NONE);
    in.now_ms = t0 + 31 * MIN;
    TEST_ASSERT(d.update(in) == cb::Event::STARTED);
  }
  // 3. Ends: reason, and whether the 30 min pause follows
  struct End { cb::Event event; bool pause; void (*change)(cb::Inputs &); };
  const End ends[] = {
      {cb::Event::TARGET_REACHED, false, [](cb::Inputs &i) { i.co2_ppm = 800.0f; }},
      {cb::Event::AC, false, [](cb::Inputs &i) { i.heat_recovery_locked = true; }},
      {cb::Event::SENSOR_LOST, false, [](cb::Inputs &i) { i.co2_ppm = NAN; }},
      {cb::Event::USER, true, [](cb::Inputs &i) { i.level_override = true; }},
      {cb::Event::USER, true, [](cb::Inputs &i) { i.automatic = false; }},
      {cb::Event::MAX_DURATION, true, [](cb::Inputs &i) { i.now_ms += 60 * MIN; }},
  };
  for (const End &e : ends) {
    cb::Detector d;
    TEST_ASSERT(started(d));
    cb::Inputs in = base(801.0f);
    in.now_ms = t0 + 16 * MIN;
    in.high_level = false;     // neither the level nor the window end it
    in.window_paused = true;
    TEST_ASSERT(d.update(in) == cb::Event::NONE && d.active());
    e.change(in);
    TEST_ASSERT(d.update(in) == e.event && !d.active());
    TEST_ASSERT(std::string(cb::event_label(e.event)).rfind("beendet", 0) == 0);
    const uint32_t end = in.now_ms;
    in = base();
    in.now_ms = end;
    d.update(in);
    in.now_ms = end + 16 * MIN;
    TEST_ASSERT((d.update(in) == cb::Event::STARTED) != e.pause);
    in.now_ms = end + cb::PAUSE_MS;
    d.update(in);
    TEST_ASSERT(d.active());
  }
  // 4. Mode change
  {
    cb::Detector d;
    TEST_ASSERT(!d.abort(t0));
    TEST_ASSERT(started(d));
    TEST_ASSERT(d.abort(t0 + 16 * MIN) && !d.active());
  }
  // 5. A second sensor waits for the pause after the boost of a peer
  {
    cb::Detector d;
    cb::Inputs in = base();
    d.update(in);
    in.peer_active = true;
    in.now_ms = t0 + 20 * MIN;
    TEST_ASSERT(d.update(in) == cb::Event::NONE);
    in.peer_active = false;
    in.now_ms = t0 + 30 * MIN;
    d.update(in);
    in.now_ms = t0 + 59 * MIN;
    TEST_ASSERT(d.update(in) == cb::Event::NONE);
    in.now_ms = t0 + 60 * MIN;
    TEST_ASSERT(d.update(in) == cb::Event::STARTED);
  }
  TEST_ASSERT(std::string(cb::event_label(cb::Event::STARTED)) == "gestartet");
  TEST_ASSERT(std::string(cb::event_label(cb::Event::NONE)) == "keine Änderung");

  // 6. Automatik-Status
  using namespace ventosync::auto_status;
  Inputs i;
  i.auto_mode = i.co2_boost = true;
  i.co2_boost_target = 800;
  i.level = 7;
  TEST_ASSERT(describe(i).text == "CO2-Intensivlüftung (Ziel 800) → Stufe 7");
  i.room_co2 = 1250;
  i.demand = 0.3f;
  TEST_ASSERT(describe(i).text == "CO2-Intensivlüftung: 1250 ppm (Ziel 800) → Stufe 7");
  TEST_ASSERT(std::string(reason_key(describe(i).reason)) == "co2_intensivlueftung");
  i.frost_vent_swap_min = 15;
  TEST_ASSERT(describe(i).text ==
              "CO2-Intensivlüftung: 1250 ppm (Ziel 800) → Stufe 7 · Frostschutz: Richtungswechsel alle 15 min");
  i.nox_active = true;
  TEST_ASSERT(describe(i).reason == Reason::NOX);
  return true;
}

// ============================================================
bool test_mode_return() {
  namespace mr = ventosync::mode_return;
  const int AUTO = 0, WRG = 1, VENT = 2, STOSS = 3, OFF = 4;
  uint32_t now = 0xFFFFF000u;  // millis() wraps during the test
  mr::Tracker t;
  int stored = WRG;
  const auto change = [&](int mode, uint32_t after_ms, bool vacation = false) {
    now += after_ms;
    t.update(mode, now, vacation, stored);
  };
  change(AUTO, 0);
  TEST_ASSERT(stored == WRG);
  change(WRG, 60000);  // Mode button: Smart-Automatik -> Wärmerückgewinnung -> Durchlüften
  change(VENT, 1500);
  TEST_ASSERT(stored == AUTO);
  change(STOSS, 60000);  // once around: the modes passed through do not count
  change(OFF, 1000);
  change(AUTO, 1000);
  change(WRG, 1000);
  change(VENT, 1000);
  TEST_ASSERT(stored == AUTO);
  change(WRG, 60000);
  change(WRG, 5000);
  change(VENT, 5000);  // repeated reports do not restart the time
  TEST_ASSERT(stored == WRG);
  change(OFF, 60000);
  change(VENT, 60000);
  TEST_ASSERT(stored == OFF);
  change(AUTO, 1000);
  change(VENT, 60000);
  change(STOSS, 60000, true);  // vacation starts and ends during Durchlüften
  change(VENT, 3600000);
  TEST_ASSERT(stored == AUTO);
  TEST_ASSERT(mr::target(AUTO, false) == AUTO && mr::target(OFF, false) == OFF);
  TEST_ASSERT(mr::target(AUTO, true) == WRG && mr::target(VENT, false) == WRG && mr::target(-1, false) == WRG);
  return true;
}

bool test_night_mode() {
  namespace nm = ventosync::night;
  // Over midnight (22:00-06:00), within a day, equal times = never
  TEST_ASSERT(!nm::is_night(1319, 1320, 360) && nm::is_night(1320, 1320, 360) && nm::is_night(0, 1320, 360));
  TEST_ASSERT(nm::is_night(359, 1320, 360) && !nm::is_night(360, 1320, 360) && !nm::is_night(720, 1320, 360));
  TEST_ASSERT(!nm::is_night(59, 60, 420) && nm::is_night(60, 60, 420) && !nm::is_night(420, 60, 420));
  TEST_ASSERT(!nm::is_night(600, 600, 600) && nm::is_night(1439, 1320, 0) && !nm::is_night(0, 1320, 0));
  TEST_ASSERT(nm::format_time(1320) == "22:00" && nm::format_time(5) == "00:05");
  TEST_ASSERT(nm::parse_time("22:00") == 1320 && nm::parse_time("00:05") == 5 && nm::parse_time("23:59") == 1439);
  for (const char *bad : {"", "22", "24:00", "12:60", "1:30", "12:30:00", "ab:cd", "-1:00", "12-30"}) {
    TEST_ASSERT(nm::parse_time(bad) == -1);
  }

  // Status text: the limit that counts, none for the user's own level
  namespace as = ventosync::auto_status;
  as::Inputs in;
  in.auto_mode = true;
  in.level = 3;
  in.demand = 0.5f;
  in.co2_controlling = true;
  in.room_co2 = 1400;
  in.co2_setpoint = 1000;
  in.night_max_level = 3;
  TEST_ASSERT(as::describe(in).text == "CO2 erhöht: 1400 ppm (Soll 1000) → Stufe 3 (Nachtbetrieb: max. Stufe 3)");
  in.ac_cap = true;
  in.ac_max_level = 4;
  TEST_ASSERT(as::describe(in).text == "CO2 erhöht: 1400 ppm (Soll 1000) → Stufe 3 (Nachtbetrieb: max. Stufe 3)");
  in.ac_max_level = 2;
  TEST_ASSERT(as::describe(in).text == "CO2 erhöht: 1400 ppm (Soll 1000) → Stufe 3 (Klimaanlage: max. Stufe 2)");
  in.ac_cap = false;
  in.night_lifted = true;
  TEST_ASSERT(as::describe(in).text == "CO2 erhöht: 1400 ppm (Soll 1000) → Stufe 3 (Nachtbetrieb ausgesetzt)");
  in.night_lifted = false;
  in.override_active = true;
  in.override_remaining_min = 5;
  TEST_ASSERT(as::describe(in).text == "Übersteuerung: noch 5 min → Stufe 3");
  return true;
}

bool test_auto_level_decide() {
  namespace al = ventosync::auto_level;
  const uint8_t ECO = esphome::MODE_ECO_RECOVERY;
  const auto base = [&]() {
    al::Inputs in;
    in.demand = 0.0f;
    in.user_min = 2;
    in.user_max = 7;
    in.hvac_min = 1;
    in.hvac_max = 3;
    in.current_level = 4;
    in.mode = ECO;
    return in;
  };

  // No demand data: hold, ramp state untouched
  {
    al::RampState ramp;
    al::Inputs in = base();
    in.demand = NAN;
    const al::Decision d = al::decide(in, ramp);
    TEST_ASSERT(d.hold && d.target_level == 4 && !ramp.initialized);
  }
  // NOx boost: demand 1.0 even without sensor data -> towards the max level
  {
    al::RampState ramp;
    al::Inputs in = base();
    in.demand = NAN;
    in.nox_active = true;
    const al::Decision d = al::decide(in, ramp);
    TEST_ASSERT(!d.hold && d.demand == 1.0f && d.target_level == 5);  // ramp ±1
  }
  // CO2 intensive ventilation: maximum level, also without demand data
  for (const float demand : {NAN, 0.0f}) {
    al::RampState ramp;
    al::Inputs in = base();
    in.demand = demand;
    in.co2_boost = true;
    in.current_level = 7;
    const al::Decision d = al::decide(in, ramp);
    TEST_ASSERT(!d.hold && d.target_level == 7);
  }
  // Demand mapping inside the user's window, ramped
  {
    al::RampState ramp;
    al::Inputs in = base();
    in.demand = 1.0f;
    in.current_level = 7;
    TEST_ASSERT(al::decide(in, ramp).target_level == 7);
    in.demand = 0.0f;
    TEST_ASSERT(al::decide(in, ramp).target_level == 6);
    in.current_level = 2;
    TEST_ASSERT(al::decide(in, ramp).target_level == 2);  // never below the min level
  }
  // Smart Climate Control cap: window 1-3, running at 6 -> ramps down
  {
    al::RampState ramp;
    al::Inputs in = base();
    in.demand = 0.9f;
    in.hvac_restrict = true;
    in.current_level = 6;
    const al::Decision d = al::decide(in, ramp);
    TEST_ASSERT(d.window.ac_cap && d.window.min_level == 1 && d.window.max_level == 3);
    TEST_ASSERT(d.target_level == 5);
    // A weak NOx event keeps the cap, a strong one lifts it
    in.nox_active = true;
    TEST_ASSERT(al::decide(in, ramp).window.ac_cap);
    in.nox_strong = true;
    in.current_level = 7;
    const al::Decision lifted = al::decide(in, ramp);
    TEST_ASSERT(!lifted.window.ac_cap && lifted.window.max_level == 7 && lifted.target_level == 7);
  }
  // Nachtbetrieb: the automatic stays at the night's maximum, whatever the demand
  {
    al::RampState ramp;
    al::Inputs in = base();
    in.demand = 1.0f;
    in.night_max = 3;
    in.current_level = 6;
    TEST_ASSERT(al::decide(in, ramp).target_level == 5);  // ramps down
    in.current_level = 3;
    TEST_ASSERT(al::decide(in, ramp).target_level == 3);
    in.co2_boost = true;
    in.nox_active = true;
    TEST_ASSERT(al::decide(in, ramp).target_level == 3);
    in.nox_strong = true;  // strong NOx is more important than silence
    TEST_ASSERT(al::decide(in, ramp).target_level == 4);

    in = base();  // below the limit the same level as by day
    in.demand = 0.3f;
    const int day = al::decide(in, ramp).target_level;
    in.night_max = 5;
    TEST_ASSERT(day < 5 && al::decide(in, ramp).target_level == day);

    in = base();  // maximum below the user's minimum (2)
    in.night_max = 1;
    in.current_level = 2;
    TEST_ASSERT(al::decide(in, ramp).target_level == 1);
    in.night_max = 5;  // the lower limit counts: AC cap 3
    in.demand = 1.0f;
    in.hvac_restrict = true;
    in.current_level = 3;
    TEST_ASSERT(al::decide(in, ramp).target_level == 3);

    in = base();  // without demand data: lowered to the maximum, then held
    in.demand = NAN;
    in.night_max = 3;
    TEST_ASSERT(!al::decide(in, ramp).hold && al::decide(in, ramp).target_level == 3);
    in.current_level = 2;
    TEST_ASSERT(al::decide(in, ramp).hold);

    in = base();  // the user's level counts, an emergency raises it up to the night's maximum only
    in.night_max = 3;
    in.current_level = 6;
    in.override_active = true;
    in.override_level = 6;
    TEST_ASSERT(al::decide(in, ramp).target_level == 6);
    in.demand = 1.0f;
    in.health_emergency = true;
    in.override_level = in.current_level = 1;
    TEST_ASSERT(al::decide(in, ramp).target_level == 2);
    in.current_level = 3;
    TEST_ASSERT(al::decide(in, ramp).target_level == 3);

    in = base();  // slaves take the Master's level as it is
    in.night_max = 3;
    in.master_level = 5;
    TEST_ASSERT(al::decide(in, ramp).target_level == 5);
  }
  // Slave follows a fresh Master (not its own demand or window)
  {
    al::RampState ramp;
    al::Inputs in = base();
    in.demand = 1.0f;
    in.current_level = 6;
    in.master_level = 4;
    const al::Decision d = al::decide(in, ramp);
    TEST_ASSERT(d.following_master && d.target_level == 5);
    in.master_level = 9;
    in.current_level = 7;
    TEST_ASSERT(al::decide(in, ramp).target_level == 8);  // above the own maximum (7)
    in.master_level = 0;                                   // never outside 1-10
    in.current_level = 1;
    TEST_ASSERT(al::decide(in, ramp).target_level == 1);
  }
  // AC running: a Master above the cap has lifted it — for the override too
  {
    al::RampState ramp;
    al::Inputs in = base();
    in.hvac_restrict = true;
    in.current_level = 3;
    in.master_level = 3;
    al::Decision d = al::decide(in, ramp);
    TEST_ASSERT(d.target_level == 3 && d.window.ac_cap && !d.master_lifted_cap);
    in.master_level = 6;
    d = al::decide(in, ramp);
    TEST_ASSERT(d.target_level == 4 && !d.window.ac_cap && d.master_lifted_cap && d.window.max_level == 7);
    in.override_active = true;
    in.override_level = 1;
    d = al::decide(in, ramp);
    TEST_ASSERT(d.override_emergency && d.target_level == 4);
    in.hvac_restrict = false;  // no cap to lift: the override holds
    d = al::decide(in, ramp);
    TEST_ASSERT(!d.override_emergency && d.target_level == 2);
  }
  // Same override at the Master: its level counts, also above the override (emergency
  // latched there only); a local emergency and an unknown override keep the own rule
  {
    al::RampState ramp;
    al::Inputs in = base();
    in.current_level = 6;
    in.master_level = 7;
    in.override_active = true;
    in.override_level = 2;
    in.master_has_override = true;
    al::Decision d = al::decide(in, ramp);
    TEST_ASSERT(d.target_level == 7 && d.override_emergency);
    in.master_level = 2;
    d = al::decide(in, ramp);
    TEST_ASSERT(d.target_level == 5 && !d.override_emergency);
    in.master_level = 7;
    in.master_has_override = false;
    TEST_ASSERT(al::decide(in, ramp).target_level == 5);

    esphome::PeerState peer{};
    peer.device_id = 1;
    peer.last_seen_ms = 1000;
    peer.auto_override_level = 2;
    std::vector<esphome::PeerState> peers{peer};
    TEST_ASSERT(al::master_has_override(peers, 2000, 5000, 1, 2));
    TEST_ASSERT(!al::master_has_override(peers, 2000, 5000, 1, 3));
    TEST_ASSERT(!al::master_has_override(peers, 9000, 5000, 1, 2));
    TEST_ASSERT(!al::master_has_override(peers, 2000, 5000, 4, 2));
  }
  // Level override replaces the automatic, outside its window too
  {
    al::RampState ramp;
    al::Inputs in = base();
    in.current_level = 7;
    in.override_active = true;
    in.override_level = 8;
    const al::Decision d = al::decide(in, ramp);
    TEST_ASSERT(d.target_level == 8 && !d.override_emergency);
    // ... but the AC cap clamps it
    in.hvac_restrict = true;
    in.current_level = 3;
    TEST_ASSERT(al::decide(in, ramp).target_level == 3);
  }
  // Override + health emergency / NOx boost: the automatic may go higher
  {
    al::RampState ramp;
    al::Inputs in = base();
    in.demand = 1.0f;
    in.current_level = 2;
    in.override_active = true;
    in.override_level = 2;
    TEST_ASSERT(al::decide(in, ramp).target_level == 2);  // override holds level 2
    in.health_emergency = true;
    al::Decision d = al::decide(in, ramp);
    TEST_ASSERT(d.override_emergency && d.target_level == 3);  // towards 7, ramped
    in.health_emergency = false;
    in.nox_active = true;
    d = al::decide(in, ramp);
    TEST_ASSERT(d.override_emergency && d.target_level == 3);
  }
  // Swapped user window is ordered
  {
    const al::Window w = al::level_window(7, 2, false, 1, 3, false, false);
    TEST_ASSERT(w.min_level == 2 && w.max_level == 7 && !w.ac_cap);
  }
  return true;
}

int main() {
  std::cout << "Running VentilationLogic Tests..." << std::endl;

  bool all_passed = true;
  if (test_co2_logic()) {
    std::cout << "[PASS] CO2 Logic" << std::endl;
  } else {
    std::cout << "[FAIL] CO2 Logic" << std::endl;
    all_passed = false;
  }
  if (test_heat_recovery()) {
    std::cout << "[PASS] Heat Recovery" << std::endl;
  } else {
    std::cout << "[FAIL] Heat Recovery" << std::endl;
    all_passed = false;
  }
  if (test_fan_logic()) {
    std::cout << "[PASS] Fan Logic" << std::endl;
  } else {
    std::cout << "[FAIL] Fan Logic" << std::endl;
    all_passed = false;
  }
  if (test_ramp_functions()) {
    std::cout << "[PASS] Ramp Up/Down" << std::endl;
  } else {
    std::cout << "[FAIL] Ramp Up/Down" << std::endl;
    all_passed = false;
  }

  std::cout << "Running [Unreleased] Tests..." << std::endl;
  if (test_ebmpapst_pwm_mapping()) {
    std::cout << "[PASS] ebm-papst Single-PWM Mapping" << std::endl;
  } else {
    std::cout << "[FAIL] ebm-papst Single-PWM Mapping" << std::endl;
    all_passed = false;
  }
  if (test_min_speed_mapping()) {
    std::cout << "[PASS] Mindestdrehzahl Stufe 1 (10%)" << std::endl;
  } else {
    std::cout << "[FAIL] Mindestdrehzahl Stufe 1 (10%)" << std::endl;
    all_passed = false;
  }
  if (test_dynamic_cycle_duration()) {
    std::cout << "[PASS] Dynamic Cycle Duration" << std::endl;
  } else {
    std::cout << "[FAIL] Dynamic Cycle Duration" << std::endl;
    all_passed = false;
  }
  if (test_virtual_rpm_calculation()) {
    std::cout << "[PASS] Virtual RPM Calculation" << std::endl;
  } else {
    std::cout << "[FAIL] Virtual RPM Calculation" << std::endl;
    all_passed = false;
  }
  if (test_tacho_plausibility()) {
    std::cout << "[PASS] Tacho Plausibility" << std::endl;
  } else {
    std::cout << "[FAIL] Tacho Plausibility" << std::endl;
    all_passed = false;
  }

  if (test_fan_monitor()) {
    std::cout << "[PASS] Fan Speed Monitoring" << std::endl;
  } else {
    std::cout << "[FAIL] Fan Speed Monitoring" << std::endl;
    all_passed = false;
  }
  if (test_humidity_alarm()) {
    std::cout << "[PASS] Humidity Warning" << std::endl;
  } else {
    std::cout << "[FAIL] Humidity Warning" << std::endl;
    all_passed = false;
  }

  std::cout << "Running VentilationStateMachine Tests..." << std::endl;
  if (test_mode_off()) {
    std::cout << "[PASS] Mode OFF" << std::endl;
  } else {
    std::cout << "[FAIL] Mode OFF" << std::endl;
    all_passed = false;
  }
  if (test_ventilation_timer()) {
    std::cout << "[PASS] Ventilation Timer" << std::endl;
  } else {
    std::cout << "[FAIL] Ventilation Timer" << std::endl;
    all_passed = false;
  }
  if (test_sync_time()) {
    std::cout << "[PASS] Sync Time (ESP-NOW)" << std::endl;
  } else {
    std::cout << "[FAIL] Sync Time (ESP-NOW)" << std::endl;
    all_passed = false;
  }
  if (test_stosslueftung_cycle()) {
    std::cout << "[PASS] Stoßlüftung Cycle" << std::endl;
  } else {
    std::cout << "[FAIL] Stoßlüftung Cycle" << std::endl;
    all_passed = false;
  }
  if (test_phase_logic()) {
    std::cout << "[PASS] Phase Logic" << std::endl;
  } else {
    std::cout << "[FAIL] Phase Logic" << std::endl;
    all_passed = false;
  }
  if (test_peer_direction()) {
    std::cout << "[PASS] Peer Direction (dashboard)" << std::endl;
  } else {
    std::cout << "[FAIL] Peer Direction (dashboard)" << std::endl;
    all_passed = false;
  }

  std::cout << "Running Code Review Regression Tests..." << std::endl;
  if (test_set_mode_early_return()) {
    std::cout << "[PASS] T-1: set_mode() Early-Return (K-3 Fix)" << std::endl;
  } else {
    std::cout << "[FAIL] T-1: set_mode() Early-Return (K-3 Fix)" << std::endl;
    all_passed = false;
  }
  if (test_get_cycle_pos_guards()) {
    std::cout << "[PASS] T-2: get_cycle_pos() Div-by-Zero Guard (K-4 Fix)" << std::endl;
  } else {
    std::cout << "[FAIL] T-2: get_cycle_pos() Div-by-Zero Guard (K-4 Fix)" << std::endl;
    all_passed = false;
  }
  if (test_set_cycle_duration_guards()) {
    std::cout << "[PASS] T-5: set_cycle_duration() Overflow + Proportional (K-1/H-3 Fix)" << std::endl;
  } else {
    std::cout << "[FAIL] T-5: set_cycle_duration() Overflow + Proportional (K-1/H-3 Fix)" << std::endl;
    all_passed = false;
  }
  if (test_ramp_factor_overlap_guard()) {
    std::cout << "[PASS] T-3: get_target_state() Ramp Overlap Guard (K-2 Fix)" << std::endl;
  } else {
    std::cout << "[FAIL] T-3: get_target_state() Ramp Overlap Guard (K-2 Fix)" << std::endl;
    all_passed = false;
  }
  if (test_sync_time_guards()) {
    std::cout << "[PASS] T-4: sync_time() Zero Guard + Jitter (H-2 Fix)" << std::endl;
  } else {
    std::cout << "[FAIL] T-4: sync_time() Zero Guard + Jitter (H-2 Fix)" << std::endl;
    all_passed = false;
  }
  if (test_type_layout_verification()) {
    std::cout << "[PASS] T-6: Type Layout (enum : uint8_t + HardwareState)" << std::endl;
  } else {
    std::cout << "[FAIL] T-6: Type Layout (enum : uint8_t + HardwareState)" << std::endl;
    all_passed = false;
  }

  struct HvacCase { const char *name; bool (*fn)(); };
  const HvacCase hvac_cases[] = {
    {"T-7a: HVAC Coordinator disabled is transparent", test_hvac_disabled_is_transparent},
    {"T-7b: HVAC Coordinator standby when AC off", test_hvac_standby_when_ac_off},
    {"T-7c: HVAC Coordinator throttled profile (CO2-only, cap, ECO lock)", test_hvac_throttled_profile},
    {"T-7d: HVAC Coordinator CO2 emergency hysteresis", test_hvac_co2_emergency_hysteresis},
    {"T-7e: HVAC Coordinator emergency margin guard", test_hvac_emergency_margin_guard},
    {"T-7f: HVAC Coordinator AC release delay (debounce)", test_hvac_ac_release_delay},
    {"T-7g: HVAC Coordinator unknown AC state is fail-safe", test_hvac_unknown_ac_state_is_inactive},
    {"T-7h: HVAC Coordinator suspended without CO2", test_hvac_suspended_without_co2},
    {"T-7i: HVAC Coordinator mold guard", test_hvac_mold_guard},
    {"T-7j: HVAC Coordinator latch reset", test_hvac_latch_reset},
    {"T-7k: Room-wide CO2 fusion (local / fresh peers)", test_room_co2_fusion},
    {"T-7l: Room-wide demand fusion (no feedback loop)", test_room_demand_fusion},
    {"T-7m: Room-wide humidity fusion (mold guard)", test_room_humidity_fusion},
    {"T-7n: HVAC AC state sources (HA push, expiry, peers)", test_hvac_ac_state_sources},
    {"T-7o: HVAC config ranges + fusion window", test_hvac_config_ranges},
    {"T-7p: Auto level mapping enforces the window (HVAC cap)", test_auto_target_level},
    {"T-7q: Window Guard inputs (HA push expiry, peers)", test_window_guard_inputs},
    {"T-7r: Room-wide radar presence (hold, peers)", test_room_presence},
    {"T-7s: Held reading (unmeasurable NTC in continuous ventilation)", test_held_reading},
    {"T-7t: Stoßlüftung one-way bursts + Master schedule sync", test_stoss_one_way_and_sync},
    {"T-7u: Mode-switch hold-off (wrap-safe, re-armable)", test_mode_switch_holdoff},
    {"T-7v: Vacation snapshot from the room leader", test_vacation_snapshot},
    {"T-7w: Smart-Automatik level override (countdown, adopt, safety)", test_level_override},
    {"T-7x: NOx boost (trigger, hold, outdoor-air test, caps)", test_nox_boost},
    {"T-7y: Automatik-Status text + reason debounce", test_auto_status},
    {"T-7z: ESP-NOW authentication (HMAC trailer, replay guard)", test_espnow_auth},
    {"T-8a: ESP-NOW packet parsing (header, size, field ranges)", test_packet_parse},
    {"T-8b: Packet -> PeerState (room flags decoding, device name)", test_peer_state_from_packet},
    {"T-8c: Smart-Automatik level ramp + Master following", test_auto_level},
    {"T-8d: Summer bypass decision + re-measure guard", test_summer_bypass},
    {"T-8e: Timer started after the loop timestamp (#54)", test_timer_start_after_now},
    {"T-8f: Dashboard history ring buffer (24 h, 5 min)", test_dashboard_history},
    {"T-8g: Level taken over from a peer (vacation preset)", test_level_to_adopt},
    {"T-8h: Packets of another room are not adopted", test_is_same_room},
    {"T-8i: Fan types (VentoMaxx original, AxiRev 126 profile)", test_fan_profiles},
    {"T-8j: AxiRev board calibration and PWM frequency", test_fan_calibration},
    {"T-8k: Room-wide settings registry (slider ranges, keys)", test_room_settings},
    {"T-8t: Mode after Durchlüften (mode_return.h)", test_mode_return},
    {"T-8s: Nachtbetrieb (time window, status text)", test_night_mode},
    {"T-8l: Smart-Automatik level decision chain", test_auto_level_decide},
    {"T-8m: ESP-NOW room key (derivation, length, NVS record)", test_room_key},
    {"T-8n: Frost protection (stages, direction swap, short burst)", test_frost_protection},
    {"T-8o: CO2 intensive ventilation (start, ends, pause, status)", test_co2_boost},
    {"T-8q: Dashboard event log (debounce, values, ring buffer)", test_event_log},
    {"T-8r: Outdoor temperature (reference, learned share, fallback)", test_outdoor_temp},
  };
  for (const auto &tc : hvac_cases) {
    if (tc.fn()) {
      std::cout << "[PASS] " << tc.name << std::endl;
    } else {
      std::cout << "[FAIL] " << tc.name << std::endl;
      all_passed = false;
    }
  }

  if (all_passed) {
    std::cout << "\nALL TESTS PASSED!" << std::endl;
    return 0;
  } else {
    std::cout << "\nSOME TESTS FAILED!" << std::endl;
    return 1;
  }
}
