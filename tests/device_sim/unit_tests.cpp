// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        unit_tests.cpp
// Description: Tests of one unit: fan, temperature filter, heat recovery, LEDs, buttons, setup, health.
// Author:      Thomas Engeroff
// Created:     2026-12-25
// Modified:    2026-12-31
// ==========================================================================

#include "room.h"

/// The expected values come from the guides in documentation/en (hardware-and-wiring,
/// heat-recovery-and-efficiency, control-panel-operation, operating-modes).
namespace {

constexpr const char *ORIGINAL = "VentoMaxx Original (ebm-papst 4412)";
constexpr const char *AXIREV = "ebm-papst AxiRev 126";

/// One row of the table in en_hardware-and-wiring.md: PWM in percent and rpm.
struct FanLevel { float extract, supply, rpm; };
constexpr FanLevel ORIGINAL_LEVELS[] = {{30.0, 70.0, 0}, {28.3, 71.7, 0}, {26.4, 73.6, 0}, {24.2, 75.8, 0}, {21.7, 78.3, 0},
                                        {18.9, 81.1, 0}, {15.8, 84.2, 0}, {12.5, 87.5, 0}, {8.9, 91.1, 0},  {5.0, 95.0, 0}};
constexpr FanLevel AXIREV_LEVELS[] = {{38.9, 65.2, 893},  {38.0, 66.1, 998},  {37.2, 66.9, 1103}, {36.1, 68.0, 1234},
                                      {35.0, 69.1, 1365}, {33.8, 70.3, 1523}, {32.5, 71.6, 1680}, {31.0, 73.1, 1864},
                                      {29.3, 74.8, 2074}, {27.4, 76.7, 2310}};

/// Runs to the middle of the next phase in this direction (ramps and level change finished).
void middle_of_phase(Room &r, bool supply) {
  Node &n = r.master();
  CHECK(r.run_until(5 * MINUTE, [&] {
    const auto s = n.state();
    const uint32_t pos = s.cycle_pos_ms % s.cycle_ms;
    return s.direction_in == supply && pos > 30 * SECOND && pos < 32 * SECOND;
  }));
}
void sense(Node &n, const std::function<void(Sensors &)> &change) {
  change(n.sensors);
  n->set_sensors(n.sensors);
}
/// Winter day with a manual heat recovery room.
void winter(Sensors &s) {
  s.ntc_out = -5;
  s.ntc_in = 21;
}
std::string lit(const Snapshot &s) {
  std::string out;
  for (const char *name : {"power", "wrg", "vent", "l1", "l2", "l3", "l4", "l5"}) {
    if (s.leds.at(name).brightness > 0) out += std::string(name) + " ";
  }
  return out;
}
bool close(float a, float b, float tolerance) { return std::abs(a - b) <= tolerance; }
#define CHECK_NEAR(a, b, tolerance)                                                        \
  do {                                                                                     \
    const float va_ = (a), vb_ = (b);                                                      \
    CHECK_MSG(close(va_, vb_, tolerance), show(va_) + " vs " + show(vb_));                 \
  } while (0)

}  // namespace

// === Fan =====================================================================

SIM_TEST(fan_pwm_of_every_level_direction_and_fan_type) {
  Room r(1);
  r.master()->select_mode(MODES[WRG]);
  for (const auto &[type, table] : {std::pair{ORIGINAL, ORIGINAL_LEVELS}, {AXIREV, AXIREV_LEVELS}}) {
    r.master()->select_fan_type(type);
    for (int level = 1; level <= 10; level++) {
      r.master()->set_number("fan_intensity_display", static_cast<float>(level));
      for (const bool supply : {true, false}) {
        middle_of_phase(r, supply);
        const float want = supply ? table[level - 1].supply : table[level - 1].extract;
        const float pwm = r.master().state().pwm * 100;
        CHECK_MSG(close(pwm, want, 0.08f), std::string(type) + ", level " + show(level) + ": " + show(pwm) + " / " + show(want));
      }
    }
  }
  CHECK(shows(r.master().state().pwm_hz, 2000));
}

SIM_TEST(fan_type_belongs_to_the_unit_and_survives_a_reboot) {
  Room r(2);
  r.master()->select_mode(MODES[WRG]);
  r.master()->set_number("fan_intensity_display", 10);
  r.slave()->select_fan_type(AXIREV);
  r.slave()->select_fan_type("Unknown fan");  // ignored
  r.run(2 * SECOND);
  r.slave().reboot();
  r.run(MINUTE);
  middle_of_phase(r, true);  // master supplies, slave extracts
  CHECK(close(r.master().state().pwm, 0.95f, 0.001f));
  CHECK_MSG(close(r.slave().state().pwm, 0.274f, 0.001f), show(r.slave().state().pwm));
}

SIM_TEST(fan_level_changes_are_smooth) {
  // One-way airflow: 10 % of the full speed per second = 2.8 % PWM, up and down.
  Room r(1);
  Node &n = r.master();
  n->set_number("vent_timer", 0);  // continuous
  n->select_mode(MODES[VENT]);
  r.run(20 * SECOND);
  std::mt19937 rng(3);
  float before = n.state().pwm;
  for (int second = 0; second < 1800; second++) {
    if (rng() % 10 == 0) n->set_number("fan_intensity_display", static_cast<float>(1 + rng() % 10));
    r.run(SECOND);
    const float pwm = n.state().pwm;
    CHECK_MSG(std::abs(pwm - before) < 0.06f, show(before) + " -> " + show(pwm));
    before = pwm;
  }
}

SIM_TEST(fan_reverses_only_after_a_stop_in_heat_recovery) {
  Room r(1);
  Node &n = r.master();
  n->select_mode(MODES[WRG]);
  n->set_number("fan_intensity_display", 10);
  r.run(20 * SECOND);
  float before = n.state().pwm;
  int reversals = 0;
  for (int i = 0; i < 12000; i++) {
    r.run(50);
    const float pwm = n.state().pwm;
    CHECK_MSG((before - 0.5f) * (pwm - 0.5f) >= 0, show(before) + " -> " + show(pwm));
    CHECK(std::abs(pwm - before) < 0.27f);  // the step between standstill and the lowest speed
    reversals += pwm != 0.5f && before == 0.5f;
    before = pwm;
  }
  CHECK(reversals >= 11 && reversals <= 13);  // every 50 s
}

SIM_TEST(fan_mode_change_does_not_reverse_at_full_speed) {
  Room r(1);
  Node &n = r.master();
  n->select_mode(MODES[WRG]);
  n->set_number("fan_intensity_display", 10);
  middle_of_phase(r, false);
  CHECK(n.state().pwm < 0.06f);
  float before = n.state().pwm;
  n->select_mode(MODES[VENT]);
  for (int i = 0; i < 400; i++) {
    r.run(50);
    const float pwm = n.state().pwm;
    // Through standstill (PWM 50 %, dead band 30-50-70 %), at most 5 s per direction
    CHECK_MSG((before - 0.5f) * (pwm - 0.5f) >= 0 || std::abs(before - pwm) < 0.45f,
              "PWM " + show(before) + " -> " + show(pwm));
    if (std::abs(before - 0.5f) > 0.21f && std::abs(pwm - 0.5f) > 0.21f) {
      CHECK_MSG(std::abs(before - pwm) < 0.01f, "PWM " + show(before) + " -> " + show(pwm));
    }
    before = pwm;
    if (i == 60) CHECK_MSG(pwm < 0.5f, show(pwm));  // after 3 s still slowing down
  }
  CHECK(close(before, 0.95f, 0.001f));
}

SIM_TEST(fan_return_to_the_same_direction_is_ramped_too) {
  // Off stops at once; switching on again in the middle of a phase must not jump to the old speed.
  Room r(1);
  Node &n = r.master();
  n->select_mode(MODES[WRG]);
  n->set_number("fan_intensity_display", 10);
  middle_of_phase(r, true);
  CHECK(n.state().pwm > 0.94f);
  n->select_mode(MODES[AUS]);
  r.run(SECOND);
  CHECK(close(n.state().pwm, 0.5f, 0.001f));
  n->select_mode(MODES[VENT]);
  r.run(200);
  CHECK_MSG(n.state().pwm < 0.75f, show(n.state().pwm));
  r.run(12 * SECOND);
  CHECK(close(n.state().pwm, 0.95f, 0.001f));
}

SIM_TEST(fan_after_a_blocked_main_loop) {
  // An OTA update blocks the loop for a minute: no jump to full speed afterwards.
  Room r(1);
  r.master()->select_mode(MODES[VENT]);
  r.master()->set_number("fan_intensity_display", 1);
  r.run(MINUTE);
  r.master()->set_number("fan_intensity_display", 10);
  r.step_ms = MINUTE;
  r.step();
  r.step_ms = 50;
  CHECK(r.master().logged("Long pause detected"));
  CHECK(r.master().state().pwm < 0.95f);
  r.run(20 * SECOND);
  CHECK(close(r.master().state().pwm, 0.95f, 0.001f));
}

SIM_TEST(fan_speed_display_with_and_without_tacho) {
  Room r(1);
  Node &n = r.master();
  n->select_mode(MODES[WRG]);
  n->set_number("fan_intensity_display", 10);
  auto rpm = [&](bool supply, float tacho) {
    sense(n, [&](Sensors &s) { s.tacho_rpm = tacho; });
    middle_of_phase(r, supply);
    r.run(6 * SECOND);
    return n.state().rpm;
  };
  // Original fan: calculated (maximum 4200 rpm), extract air is negative; noise on the open input is ignored.
  CHECK(shows(rpm(true, 0), 4200));
  CHECK(shows(rpm(false, 0), -4200));
  CHECK(shows(rpm(true, 9000), 4200));
  CHECK(shows(rpm(false, 1500), -1500));  // a 4-pin fan behind the original setting
  // AxiRev: always measured, also a blocked rotor.
  n->select_fan_type(AXIREV);
  CHECK(shows(rpm(true, 2310), 2310));
  CHECK(shows(rpm(false, 2310), -2310));
  CHECK_EQ(rpm(true, 0), 0.0f);
  CHECK(std::isnan(rpm(true, 9000)));
  CHECK(std::isnan(rpm(true, NAN)));
}

SIM_TEST(fan_presence_offset_in_manual_modes) {
  // Room-wide, limited to 1-10, held for 30 s, never in Smart-Automatik; the shown level stays.
  Room r(2);
  r.master()->select_mode(MODES[WRG]);
  auto pwm_with = [&](int level, int offset) {
    r.master()->set_number("auto_presence_slider", static_cast<float>(offset));
    r.master()->set_number("fan_intensity_display", static_cast<float>(level));
    r.run(15 * SECOND);  // level change finished
    middle_of_phase(r, true);
    CHECK_LEVEL(r, level);
    // The slave extracts at the same moment with the same level.
    CHECK_MSG(close(r.master().state().pwm - 0.5f, 0.5f - r.slave().state().pwm, 0.003f),
              show(level) + show(offset) + ": " + show(r.master().state().pwm) + " / " + show(r.slave().state().pwm));
    return r.master().state().pwm * 100;
  };
  CHECK_NEAR(pwm_with(4, 3), ORIGINAL_LEVELS[3].supply, 0.08f);  // nobody there
  sense(r.slave(), [](Sensors &s) { s.presence = true; });
  r.run(MINUTE);
  CHECK_NEAR(pwm_with(4, 3), ORIGINAL_LEVELS[6].supply, 0.08f);
  CHECK_NEAR(pwm_with(5, -2), ORIGINAL_LEVELS[2].supply, 0.08f);
  CHECK_NEAR(pwm_with(9, 5), ORIGINAL_LEVELS[9].supply, 0.08f);
  CHECK_NEAR(pwm_with(2, -5), ORIGINAL_LEVELS[0].supply, 0.08f);
  sense(r.slave(), [](Sensors &s) { s.presence = false; });
  r.run(2 * MINUTE);
  CHECK_NEAR(pwm_with(2, -5), ORIGINAL_LEVELS[1].supply, 0.08f);
  sense(r.slave(), [](Sensors &s) { s.presence = true; });
  r.master()->set_number("auto_presence_slider", 5);
  r.master()->select_mode(MODES[AUTO]);
  r.run(2 * MINUTE);
  middle_of_phase(r, true);
  CHECK(close(r.master().state().pwm * 100, ORIGINAL_LEVELS[1].supply, 0.08f));
}

// === Temperatures and heat recovery ==========================================

SIM_TEST(ntc_shows_the_true_air_temperatures_in_push_pull_operation) {
  // The sensor on the far side of the ceramic reads 0.2 °C / 15.8 °C half of the time: never shown.
  for (const auto &[out, in] : {std::pair{-5.f, 21.f}, {33.f, 25.f}, {20.f, 21.f}}) {
    Room r(1);
    r.master()->select_mode(MODES[WRG]);
    sense(r.master(), [&](Sensors &s) { s.ntc_out = out; s.ntc_in = in; });
    r.run(4 * MINUTE);
    for (int i = 0; i < 120; i++) {
      r.run(5 * SECOND);
      const auto s = r.master().state();
      CHECK_MSG(close(s.temp_out, out, 0.05f) && close(s.temp_in, in, 0.05f), show(s.temp_out) + " / " + show(s.temp_in));
    }
  }
}

SIM_TEST(ntc_one_way_airflow_measures_only_its_own_side) {
  Room r(2);
  for (auto &n : r.nodes) sense(*n, winter);
  r.master()->select_mode(MODES[WRG]);
  r.run(5 * MINUTE);
  r.master()->select_mode(MODES[VENT]);  // master supplies, slave extracts
  r.run(MINUTE);
  for (auto &n : r.nodes) sense(*n, [](Sensors &s) { s.ntc_out = 2; s.ntc_in = 17; });
  r.run(100 * SECOND);
  const auto a = r.master().state(), b = r.slave().state();
  CHECK_MSG(close(a.temp_out, 2, 0.05f), show(a.temp_out));
  CHECK_MSG(close(b.temp_in, 17, 0.05f), show(b.temp_in));
  CHECK(!(close(a.temp_in, 17, 1)));  // old value or unknown, never invented
  CHECK(!(close(b.temp_out, 2, 1)));
}

SIM_TEST(ntc_noise_and_failures) {
  Room r(1);
  Node &n = r.master();
  sense(n, winter);
  n->select_mode(MODES[WRG]);
  std::mt19937 rng(1);
  std::uniform_real_distribution<float> small(-0.1f, 0.1f);
  for (int i = 0; i < 100; i++) {
    sense(n, [&](Sensors &s) { s.ntc_out = -5 + small(rng); });
    r.run(5 * SECOND);
  }
  CHECK(close(n.state().temp_out, -5, 0.11f));
  // Broken wire (far below the range) and a loose contact (jumping values): unknown after 2 min, never shown.
  sense(n, [](Sensors &s) { s.ntc_out = -200; });
  r.run(5 * MINUTE);
  CHECK(std::isnan(n.state().temp_out));
  CHECK(close(n.state().temp_in, 21, 0.05f));
  bool high = false;
  for (int i = 0; i < 100; i++) {
    sense(n, [&](Sensors &s) { s.ntc_out = (high = !high) ? 10 : -5; });
    r.run(5 * SECOND);
    CHECK(std::isnan(n.state().temp_out));
  }
  sense(n, winter);
  r.run(4 * MINUTE);
  CHECK(close(n.state().temp_out, -5, 0.05f));
}

SIM_TEST(ntc_single_sensor_works_without_the_other) {
  Room r(1);
  sense(r.master(), [](Sensors &s) { s.ntc_out = 7; });
  r.master()->select_mode(MODES[WRG]);
  r.run(5 * MINUTE);
  const auto s = r.master().state();
  CHECK(close(s.temp_out, 7, 0.05f));
  CHECK(std::isnan(s.temp_in));
  CHECK(std::isnan(s.efficiency));
}

SIM_TEST(recovery_efficiency_and_energy_in_winter_and_summer) {
  // The simulated ceramic recovers 80 %. Energy = 1.2 kg/m³ * flow * 1005 J/kgK * 0.8 * dT * time.
  for (const auto &[out, in] : {std::pair{-5.f, 21.f}, {33.f, 25.f}}) {
    Room r(1);
    sense(r.master(), [&](Sensors &s) { s.ntc_out = out; s.ntc_in = in; });
    r.master()->select_mode(MODES[WRG]);
    r.master()->set_number("fan_intensity_display", 10);
    r.run(20 * MINUTE);  // the unit first learns the lag of its NTC
    const auto s = r.master().state();
    CHECK_MSG(close(s.efficiency, 80, 1), show(s.efficiency));
    CHECK_MSG(close(s.supply_temp, out + 0.8f * (in - out), 0.3f), show(s.supply_temp));
    const float wh = 1.2f * 43 / 3600 * 1005 * 0.8f * (in - out) * 50 / 3600;
    CHECK_MSG(close(s.energy_wh, wh, std::abs(wh) * 0.15f), show(s.energy_wh) + " / " + show(wh));
    // The mean of the last phases does not depend on the point in the phase.
    for (const bool supply : {true, false}) {
      middle_of_phase(r, supply);
      CHECK_MSG(close(r.master().state().mean_efficiency, 80, 1), show(r.master().state().mean_efficiency));
    }
  }
}

SIM_TEST(recovery_learns_the_lag_of_the_ntc) {
  for (const float lag : {5.0f, 12.0f, 18.0f}) {
    Room r(1);
    sense(r.master(), [&](Sensors &s) { s.ntc_out = 0; s.ntc_in = 21; s.ntc_lag_s = lag; });
    r.master()->select_mode(MODES[WRG]);
    r.run(40 * MINUTE);
    const auto s = r.master().state();
    CHECK_MSG(close(s.ntc_lag_s, lag, 1), show(lag) + " / " + show(s.ntc_lag_s));
    CHECK_MSG(close(s.mean_efficiency, 80, 1.5f), show(lag) + " / " + show(s.mean_efficiency));
  }
}

SIM_TEST(recovery_is_not_calculated_without_a_temperature_difference) {
  Room r(1);
  sense(r.master(), [](Sensors &s) { s.ntc_out = 20; s.ntc_in = 21.5f; });
  r.master()->select_mode(MODES[WRG]);
  r.run(6 * MINUTE);
  CHECK(std::isnan(r.master().state().efficiency));
  sense(r.master(), [](Sensors &s) { s.ntc_in = 20.8f; });
  r.run(6 * MINUTE);
  middle_of_phase(r, true);
  CHECK(std::isnan(r.master().state().mean_efficiency));
}

SIM_TEST(recovery_supply_temperature_only_in_heat_recovery) {
  Room r(1);
  sense(r.master(), winter);
  r.master()->select_mode(MODES[WRG]);
  r.run(6 * MINUTE);
  CHECK(!std::isnan(r.master().state().supply_temp));
  CHECK(!std::isnan(r.master().state().mean_efficiency));
  for (const int mode : {VENT, STOSS, AUS}) {
    r.master()->select_mode(MODES[mode]);
    r.run(20 * MINUTE);
    CHECK_MSG(std::isnan(r.master().state().supply_temp), std::string(MODES[mode]));
    CHECK_MSG(std::isnan(r.master().state().mean_efficiency), std::string(MODES[mode]));
  }
}

SIM_TEST(recovery_supply_temperature_loses_the_share_of_the_outdoor_ntc) {
  Room r(1);
  Node &n = r.master();
  sense(n, winter);
  n->select_mode(MODES[WRG]);
  r.run(20 * MINUTE);
  const auto before = n.state();
  n->set_number("outdoor_sensor_share", 30);
  r.run(10 * MINUTE);
  const auto after = n.state();
  const float expected = (before.supply_temp - 0.3f * before.temp_in) / 0.7f;
  CHECK_MSG(before.supply_temp - expected > 0.3f && close(after.supply_temp, expected, 0.2f), show(after.supply_temp));
  CHECK_MSG(close(after.efficiency, before.efficiency, 0.5f), show(after.efficiency));
  CHECK_MSG(close(after.energy_wh, before.energy_wh, 0.05f), show(after.energy_wh));
}

// === LEDs ====================================================================

SIM_TEST(led_panel_of_every_mode) {
  Room r(1);
  Node &n = r.master();
  n->set_number("led_max_brightness_config", 100);
  n->set_number("automatik_min_luefterstufe", 2);
  const std::pair<int, const char *> want[] = {
      {AUTO, "power wrg l1 "}, {WRG, "power wrg l1 "}, {VENT, "power wrg vent l1 "}, {STOSS, "power vent l1 "}, {AUS, "power "}};
  for (const auto &[mode, leds] : want) {
    n->select_mode(MODES[mode]);
    r.run(SECOND);
    const auto s = n.state();
    CHECK_MSG(lit(s) == leds, std::string(MODES[mode]) + ": " + lit(s));
    if (mode == AUTO) CHECK_EQ(s.leds.at("wrg").effect, "Automatik Pulse");
    if (mode == WRG || mode == VENT) CHECK_EQ(s.leds.at("wrg").effect, "None");
  }
  n->select_mode(MODES[AUTO]);
  n->press_level();
  r.run(SECOND);
  CHECK_EQ(n.state().leds.at("wrg").effect, "Automatik Override");
}

SIM_TEST(led_level_bar_and_brightness_setting) {
  Room r(1);
  Node &n = r.master();
  n->select_mode(MODES[WRG]);
  for (const int percent : {100, 40}) {
    n->set_number("led_max_brightness_config", static_cast<float>(percent));
    for (int level = 1; level <= 10; level++) {
      n->set_number("fan_intensity_display", static_cast<float>(level));
      r.run(SECOND);
      const auto s = n.state();
      for (int led = 1; led <= 5; led++) {
        // Each LED is two levels: 20 % for the odd one, full for the even one.
        const float want = (level >= 2 * led ? 1.0f : level == 2 * led - 1 ? 0.2f : 0.0f) * static_cast<float>(percent) / 100;
        CHECK_MSG(close(s.leds.at("l" + show(led)).brightness, want, 0.001f),
                  "level " + show(level) + ", LED " + show(led) + ": " + show(s.leds.at("l" + show(led)).brightness));
      }
      CHECK(close(s.leds.at("power").brightness, static_cast<float>(percent) / 100, 0.001f));
    }
  }
}

SIM_TEST(led_panel_dims_after_30_seconds_and_wakes_in_the_whole_room) {
  Room r(2);
  r.master()->set_number("led_max_brightness_config", 100);
  r.run(5 * SECOND);
  r.master()->select_mode(MODES[WRG]);
  r.run(25 * SECOND);
  for (auto &n : r.nodes) CHECK_EQ(lit(n->state()), "power wrg l1 ");
  r.run(10 * SECOND);
  for (auto &n : r.nodes) {
    CHECK_EQ(lit(n->state()), "power ");
    CHECK(close(n->state().leds.at("power").brightness, 0.1f, 0.001f));
  }
  r.slave()->press_level();
  r.run(SECOND);
  for (auto &n : r.nodes) CHECK(lit(n->state()).find("wrg l1") != std::string::npos);
}

SIM_TEST(led_master_shows_the_role_and_errors) {
  Room r(2);
  auto effect = [&](int i) { return r.nodes[static_cast<size_t>(i)]->state().leds.at("master").effect; };
  auto on = [&](int i) { return r.nodes[static_cast<size_t>(i)]->state().leds.at("master").brightness > 0; };
  r.run(5 * MINUTE);
  CHECK(on(0) && !on(1));
  // Wi-Fi: a short roaming gap shows nothing, a real outage three blinks, Home Assistant alone is enough.
  r.slave()->set_wifi(false);
  r.run(MINUTE);
  CHECK(!on(1));  // API still connected
  r.slave()->set_api(false);
  r.run(20 * SECOND);
  r.slave()->set_wifi(true);
  r.run(MINUTE);
  CHECK(!on(1));
  r.slave()->set_wifi(false);
  r.run(2 * MINUTE);
  CHECK(on(1));
  CHECK_EQ(effect(1), "Error WiFi");
  r.slave()->set_wifi(true);
  r.slave()->set_api(true);
  r.run(MINUTE);
  CHECK(!on(1));
  // Overheated power supply: warning from 50 °C, all-clear below 48 °C.
  sense(r.slave(), [](Sensors &s) { s.board_temp = 52; });
  r.run(MINUTE);
  CHECK_EQ(effect(1), "Warning Safety");
  sense(r.slave(), [](Sensors &s) { s.board_temp = 49; });
  r.run(MINUTE);
  CHECK_EQ(effect(1), "Warning Safety");
  sense(r.slave(), [](Sensors &s) { s.board_temp = 45; });
  r.run(MINUTE);
  CHECK(!on(1));
  // Lost partner: two blinks after more than 3 min; only an overheated or failed device comes first.
  r.slave().power_off();
  r.run(2 * MINUTE);
  CHECK(effect(0) != "Error Peer");
  r.run(3 * MINUTE);
  CHECK_EQ(effect(0), "Error Peer");
  sense(r.master(), [](Sensors &s) { s.board_temp = 52; });
  r.run(MINUTE);
  CHECK_EQ(effect(0), "Warning Safety");
}

SIM_TEST(led_master_follows_the_brightness_setting_and_the_device_id) {
  Room r(2);
  auto led = [&](int i) { return r.nodes[static_cast<size_t>(i)]->state().leds.at("master"); };
  for (const float percent : {100.0f, 20.0f, 15.0f, 80.0f}) {
    r.master()->set_number("led_max_brightness_config", percent);
    r.run(MINUTE);
    CHECK_MSG(close(led(0).brightness, 0.003f * percent, 0.002f), show(led(0).brightness));
    CHECK_EQ(led(1).brightness, 0.0f);
  }
  r.master()->set_number("config_device_id", 3);
  r.run(MINUTE);
  CHECK_EQ(led(0).brightness, 0.0f);
}

SIM_TEST(led_no_peer_error_with_a_long_sync_interval) {
  Room r(2);
  r.master()->set_number("sync_interval_config", 5);
  r.run(MINUTE);
  for (int i = 0; i < 60; i++) {
    r.run(30 * SECOND);
    CHECK_EQ(r.master().state().leds.at("master").effect, "None");
  }
  r.slave().power_off();
  r.run(8 * MINUTE);
  CHECK_EQ(r.master().state().leds.at("master").effect, "Error Peer");
}

SIM_TEST(safety_overheating_stops_the_fan_in_every_mode) {
  Room r(1);
  Node &n = r.master();
  auto stopped = [&] { return n.state().pwm == 0.5f; };
  n->select_mode(MODES[WRG]);
  r.run(MINUTE);
  sense(n, [](Sensors &s) { s.board_temp = 61; });
  r.run(11 * SECOND);
  CHECK(stopped());
  CHECK(n.state().auto_status.find("überhitzt") != std::string::npos);
  for (const int mode : {VENT, STOSS, AUTO, WRG}) {  // no operation starts it again
    n->select_mode(MODES[mode]);
    n->set_number("fan_intensity_display", 9);
    r.run(20 * SECOND);
    CHECK(stopped());
  }
  sense(n, [](Sensors &s) { s.board_temp = 40; });
  r.run(50 * MINUTE);
  CHECK(stopped());  // at least 60 min
  CHECK_EQ(n.state().leds.at("master").effect, "Warning Safety");
  sense(n, [](Sensors &s) { s.board_temp = 52; });
  r.run(20 * MINUTE);
  CHECK(stopped());  // still too warm
  sense(n, [](Sensors &s) { s.board_temp = NAN; });
  r.run(10 * MINUTE);
  CHECK(stopped());  // unknown temperature
  sense(n, [](Sensors &s) { s.board_temp = 47; });
  r.run(30 * SECOND);
  CHECK(!stopped());
}

SIM_TEST(led_failed_sensor_blinks_for_an_hour_then_after_a_key_press) {
  Room r(1);
  Node &n = r.master();
  auto effect = [&] { return n.state().leds.at("master").effect; };
  sense(n, [](Sensors &s) { s.co2 = 700; s.humidity = 50; s.room_temp = 21; });
  r.run(20 * MINUTE);
  CHECK_EQ(effect(), "None");
  sense(n, [](Sensors &s) { s.board_error = true; });
  r.run(5 * MINUTE);
  CHECK_EQ(effect(), "None");
  r.run(4 * MINUTE);
  CHECK_EQ(effect(), "Error Device");
  CHECK(n.state().leds.at("master").brightness <= 0.101f);
  r.run(50 * MINUTE);
  CHECK_EQ(effect(), "Error Device");
  r.run(15 * MINUTE);
  CHECK_EQ(effect(), "None");
  n->press_level();
  r.run(5 * SECOND);
  CHECK_EQ(effect(), "Error Device");
  r.run(2 * MINUTE);
  CHECK_EQ(effect(), "None");
  sense(n, [](Sensors &s) { s.board_error = false; });
  r.run(MINUTE);
  n->press_level();
  r.run(5 * SECOND);
  CHECK_EQ(effect(), "None");
}

SIM_TEST(led_open_window_is_shown_only_for_half_a_minute) {
  Room r(1);
  r.run(MINUTE);
  r.master()->push_window(true);
  int seconds = 0;
  for (int i = 0; i < 180; i++) {
    r.run(SECOND);
    const Led led = r.master().state().leds.at("master");
    if (led.effect != "Window Lock") continue;
    seconds++;
    CHECK_MSG(led.brightness <= 0.031f, show(led.brightness));  // opened in a dark room
  }
  CHECK_MSG(seconds >= 1 && seconds <= 60, show(seconds) + " s");
  CHECK_EQ(r.master().state().leds.at("master").effect, "None");
}

SIM_TEST(led_child_lock_blinks_and_restores_the_display) {
  Room r(1);
  Node &n = r.master();
  n->set_number("led_max_brightness_config", 100);
  n->select_mode(MODES[WRG]);
  r.run(MINUTE);
  auto blinks = [&] {
    int count = 0;
    bool was_on = false;
    for (int i = 0; i < 60; i++) {
      r.run(50);
      const bool all_on = lit(n.state()) == "power wrg vent l1 l2 l3 l4 l5 ";
      count += all_on && !was_on;
      was_on = all_on;
    }
    return count;
  };
  n->toggle_child_lock_combo();
  CHECK_EQ(blinks(), 2);  // confirmed
  for (const auto press : {&Device::press_mode, &Device::press_power, &Device::press_level}) {
    (&*n.operator->()->*press)();
    CHECK_EQ(blinks(), 3);  // refused
    CHECK_EQ(lit(n.state()), "power wrg l1 ");
  }
  n->hold_level_step();
  CHECK_EQ(blinks(), 0);
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 2);
}

// === Buttons and inputs ======================================================

SIM_TEST(button_level_cycles_and_bounces) {
  Room r(2);
  r.master()->select_mode(MODES[WRG]);
  r.master()->set_number("fan_intensity_display", 9);
  r.run(2 * SECOND);
  std::string pressed, held;
  for (int i = 0; i < 4; i++) {
    r.master()->press_level();
    r.run(2 * SECOND);
    pressed += show(r.slave().state().level) + " ";
  }
  CHECK_EQ(pressed, "10 1 2 3 ");
  for (int i = 0; i < 18; i++) {
    r.master()->hold_level_step();
    held += show(r.master().state().level) + " ";
    r.run(SECOND);
  }
  CHECK_EQ(held, "4 5 6 7 8 9 10 9 8 7 6 5 4 3 2 1 2 3 ");
}

SIM_TEST(button_level_ignored_while_booting_and_when_off) {
  Room r(1);
  Node &n = r.master();
  n->select_mode(MODES[WRG]);
  r.run(5 * SECOND);
  n.reboot();
  r.run(5 * SECOND);
  n->press_level();  // floating inputs of the port expander
  n->hold_level_step();
  r.run(20 * SECOND);
  CHECK_LEVEL(r, 2);
  n->select_mode(MODES[AUS]);
  n->press_level();
  n->hold_level_step();
  r.run(5 * SECOND);
  CHECK_MODE(r, AUS);
  CHECK_LEVEL(r, 2);
}

SIM_TEST(input_invalid_values_from_home_assistant) {
  Room r(1);
  Node &n = r.master();
  n->select_mode("  Durchlüften \r\n");
  r.run(SECOND);
  CHECK_MODE(r, VENT);
  n->select_mode("Turbo");
  n->select_mode("");
  for (const float level : {0.f, 11.f, -3.f, NAN}) n->set_number("fan_intensity_display", level);
  r.run(SECOND);
  CHECK_MODE(r, VENT);
  CHECK_LEVEL(r, 2);
  n->set_number("vent_timer", 0.5f);  // at least one slider step
  CHECK(n.state().remaining_ms <= 5 * MINUTE && n.state().remaining_ms > 0);
  CHECK_EQ(n->number("vent_timer"), 5.0f);
  n->set_number("vent_timer", NAN);
  CHECK(n.state().remaining_ms > 0);
  n->set_number("vent_timer", 100000);  // at most the slider's maximum
  CHECK(n.state().remaining_ms <= 2 * HOUR && n.state().remaining_ms > HOUR);
  n->set_number("vent_timer", 12);  // shown, stored and sent alike
  CHECK_EQ(n->number("vent_timer"), 10.0f);
  CHECK_EQ(n->global("vent_timer"), 10);
  for (const auto &[minutes, want] : {std::pair{3.f, 3}, {60.f, 5}, {0.f, 1}, {NAN, 1}}) {
    n->set_number("sync_interval_config", minutes);
    CHECK_EQ(n->global("sync_interval"), want);
  }
  n->ha_fan("speed", "4");
  r.run(SECOND);
  CHECK_LEVEL(r, 4);
  n->ha_fan("off", "");  // Home Assistant turns percentage 0 into turn_off
  r.run(5 * SECOND);
  CHECK_MODE(r, AUS);
}

SIM_TEST(input_vacation_preset) {
  Room r(2);
  r.master()->select_mode(MODES[AUTO]);
  r.run(2 * SECOND);
  r.slave()->select_vacation_mode(MODES[WRG]);
  r.slave()->select_vacation_mode("Turbo");  // ignored
  r.slave()->set_number("vacation_intensity_number", 14);
  r.slave()->set_number("vacation_intensity_number", NAN);
  r.run(5 * SECOND);
  for (auto &n : r.nodes) {
    CHECK_EQ((*n)->global("vacation_mode"), static_cast<int>(WRG));
    CHECK_EQ((*n)->global("vacation_intensity_number"), 10);
  }
  for (auto &n : r.nodes) (*n)->set_vacation(true);
  r.run(MINUTE);
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 10);
  for (auto &n : r.nodes) (*n)->set_vacation(true);  // repeated: must not save the vacation state
  for (auto &n : r.nodes) (*n)->set_vacation(false);
  r.run(MINUTE);
  CHECK_MODE(r, AUTO);
  for (auto &n : r.nodes) (*n)->set_vacation(false);
  CHECK_MODE(r, AUTO);
}

// === Setup, storage and health ===============================================

SIM_TEST(setup_summary_and_new_device_id) {
  Room r(2);
  CHECK_EQ(r.slave().state().config_summary, "Floor: 1 | Room: 1 | Device: 2 | Phase: B");
  CHECK_EQ(r.slave().state().phase, "B");
  r.slave()->set_phase(true);
  r.slave()->set_number("config_device_id", 7);
  r.run(2 * MINUTE);
  CHECK_EQ(r.slave().state().config_summary, "Floor: 1 | Room: 1 | Device: 7 | Phase: A");
  CHECK_EQ(r.slave().state().peers, 1u);  // same room: the partners stay
  CHECK(r.master().state().peer_ids == std::vector<int>{7});
  r.slave().clear_log();
  r.slave()->discover();
  CHECK(r.slave().logged("Peer cache size   : 1"));
  CHECK(r.slave().logged("Discovery broadcast and status request sent"));
}

SIM_TEST(setup_missing_ids_keep_the_unit_working) {
  World w;
  Node &n = w.add(0, true);
  n.power_on();
  w.run(MINUTE);
  CHECK(n.logged("Config IDs not yet restored"));
  CHECK(n.logged("forcing config sync"));
  n->select_mode(MODES[WRG]);
  w.run(30 * SECOND);
  CHECK(n.state().fan_on);
  n->set_number("config_device_id", 1);
  w.run(15 * SECOND);
  CHECK_EQ(n.state().device_id, 1);
}

SIM_TEST(storage_damaged_values_fall_back_to_safe_ones) {
  Room r(1);
  Node &n = r.master();
  auto store = [&](const char *key, int v) {
    const auto *p = reinterpret_cast<const uint8_t *>(&v);
    n.nvs[key] = Bytes(p, p + sizeof(v));
  };
  n.power_off();
  store("current_mode_index", 99);
  store("last_active_mode_index", -4);
  store("fan_intensity_level", 200);
  store("fan_type_val", 77);
  store("vacation_preset_mode_index_val", 42);
  store("vacation_preset_level_val", 0);
  n.power_on();
  r.run(20 * SECOND);
  CHECK_MODE(r, WRG);
  middle_of_phase(r, true);
  CHECK(close(n.state().pwm, 0.95f, 0.001f));  // original fan, level limited to 10
  n->press_power();
  n->press_power();
  r.run(SECOND);
  CHECK_MODE(r, WRG);
  n->set_vacation(true);
  r.run(SECOND);
  CHECK_MODE(r, STOSS);  // factory preset
  CHECK_LEVEL(r, 1);
  n.power_off();
  store("pre_vacation_mode_index", 9);
  n.power_on();
  r.run(20 * SECOND);
  n->set_vacation(false);
  r.run(20 * SECOND);
  CHECK_MODE(r, AUTO);
}

SIM_TEST(health_reset_reasons_are_counted) {
  // esp_reset_reason_t: crashes, watchdogs and brown-outs count, power-on and updates do not.
  Room r(1);
  Node &n = r.master();
  int count = 0;
  for (const auto &[reason, name, critical] :
       {std::tuple{1, "Power-on", false}, {3, "Software reset", false}, {4, "Exception/panic", true},
        {5, "Interrupt WDT", true}, {6, "Task WDT", true}, {7, "Other WDT", true}, {9, "Brownout", true},
        {10, "SDIO", false}, {8, "Unknown", false}}) {
    n.power_off();
    n.clear_log();
    n.power_on(0, reason);
    r.run(20 * SECOND);
    count += critical;
    CHECK_MSG(n.logged(name), std::string(name));
    CHECK_EQ(n->global("watchdog_restarts"), count);
  }
  CHECK(n.logged("5 watchdog restarts recorded"));
}

SIM_TEST(health_frozen_controller_restarts_the_unit) {
  Room r(1);
  Node &n = r.master();
  r.run(30 * MINUTE);
  CHECK(!n.restart_requested);
  n->freeze_controller();
  r.run(9 * MINUTE);
  CHECK(!n.restart_requested);
  CHECK(r.run_until(7 * MINUTE, [&] { return n.restart_requested; }));
  n.reboot();
  r.run(20 * SECOND);
  CHECK_EQ(n->global("watchdog_restarts"), 1);  // saved before the restart
}

SIM_TEST(health_filter_hours_only_while_ventilating) {
  Room r(1);
  Node &n = r.master();
  r.step_ms = SECOND;
  r.record = false;
  sense(n, [](Sensors &s) { s.unix_time = 0; });
  n->select_mode(MODES[WRG]);
  r.run(HOUR);
  CHECK_EQ(n.state().filter_changed, 0);  // no internet time yet
  sense(n, [](Sensors &s) { s.unix_time = 1790000000; });
  r.run(24 * HOUR);
  CHECK_EQ(n.state().filter_changed, 1790000000);
  CHECK_MSG(n.state().filter_hours >= 23.9f && n.state().filter_hours <= 25.1f, show(n.state().filter_hours));
  const float hours = n.state().filter_hours;
  n->select_mode(MODES[AUS]);
  sense(n, [](Sensors &s) { s.unix_time = 1790090000; });
  r.run(24 * HOUR);
  CHECK(close(n.state().filter_hours, hours, 0.1f));
  CHECK_EQ(n.state().filter_changed, 1790000000);
  n.reboot();
  r.run(MINUTE);
  CHECK(close(n.state().filter_hours, hours, 0.1f));
}

SIM_TEST(health_filter_reset_without_internet_time) {
  Room r(1);
  Node &n = r.master();
  r.step_ms = SECOND;
  r.record = false;
  auto reset = [&] { n->http({"POST", "/set", {{"X-VentoSync", "1"}}, {{"id", "filter_reset"}, {"val", "1"}}}); };
  sense(n, [](Sensors &s) { s.unix_time = 30; });  // clock not set yet: seconds since boot
  n->select_mode(MODES[WRG]);
  r.run(7 * HOUR);
  reset();
  r.run(2 * HOUR);  // the running time before the reset does not count any more
  CHECK_EQ(n.state().filter_hours, 0.0f);
  CHECK_EQ(n.state().filter_changed, 0);
  sense(n, [](Sensors &s) { s.unix_time = 1790000000; });
  r.run(2 * MINUTE);
  CHECK_EQ(n.state().filter_changed, 1790000000);
}

SIM_TEST(health_filter_reminder_two_weeks_before) {
  Room r(1);
  Node &n = r.master();
  r.step_ms = SECOND;
  r.record = false;
  constexpr int CHANGED = 1790000000, DAY_S = 86400;
  auto day = [&](int d) {
    sense(n, [&](Sensors &s) { s.unix_time = CHANGED + d * DAY_S; });
    r.run(2 * MINUTE);
  };
  n->set_api(true);
  day(0);
  day(1080);  // 3 years = 1095 days, reminder from day 1081
  CHECK(!n.state().filter_soon);
  n->set_api(false);
  day(1082);
  CHECK(n.state().filter_soon && !n.state().filter_due);
  CHECK_EQ(n.state().filter_messages.size(), 0u);  // Home Assistant offline: not lost
  n->set_api(true);
  r.run(HOUR);
  CHECK_EQ(n.state().filter_messages.size(), 1u);  // once only
  CHECK_EQ(n.state().filter_messages.at(0), std::string("Der Filter ist in etwa 13 Tagen fällig. Bitte rechtzeitig Ersatz besorgen."));
  n.reboot();
  n->set_api(true);
  day(1083);
  CHECK(n.state().filter_soon);
  CHECK_EQ(n.state().filter_messages.size(), 0u);  // not repeated after a reboot
  day(1096);
  CHECK(n.state().filter_due && !n.state().filter_soon);
  n->http({"POST", "/set", {{"X-VentoSync", "1"}}, {{"id", "filter_reset"}, {"val", "1"}}});
  r.run(2 * MINUTE);
  CHECK(!n.state().filter_due && !n.state().filter_soon);
  day(1096 + 1082);  // the next filter is announced again
  CHECK_EQ(n.state().filter_messages.size(), 1u);
}

SIM_TEST(health_filter_reminder_by_operating_days) {
  Room r(1);
  Node &n = r.master();
  r.step_ms = 10 * MINUTE;  // long run, only the counter matters
  r.record = false;
  n->set_api(true);
  n->select_mode(MODES[WRG]);
  r.run(350 * 24 * HOUR);
  CHECK(!n.state().filter_soon);
  r.run(2 * 24 * HOUR);
  CHECK(n.state().filter_soon && !n.state().filter_due);
  CHECK_EQ(n.state().filter_messages.size(), 1u);
}

SIM_TEST(health_board_v1_selects_the_external_antenna) {
  Room r(1);
  CHECK(r.master().state().external_antenna);
}
