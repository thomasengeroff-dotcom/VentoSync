// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        auto_tests.cpp
// Description: Smart-Automatik tests: demand, limits, AC, summer, NOx, override, whole days.
// Author:      Thomas Engeroff
// Created:     2026-12-25
// Modified:    2026-12-31
// ==========================================================================

#include "room.h"
#include "ventilation_logic/fan_profile.h"

/// The expected values come from documentation/en/en_smart-automatic-logic.md and
/// en_smart-climate-control.md, not from the code: every helper below is an independent
/// calculation, so a changed rule in the firmware shows up here.
namespace {

/// Smart-Automatik room: Home Assistant re-sends its states every 5 min, levels are recorded.
struct Auto : Room {
  explicit Auto(int devices = 1, uint32_t seed = 1) : Room(devices, seed) {
    step_ms = 200;
    record = false;
    trace.resize(nodes.size());
  }
  /// Same air for all units (sensor board and NTCs) unless changed per unit.
  void sense(Node &n, const std::function<void(Sensors &)> &change) {
    change(n.sensors);
    n->set_sensors(n.sensors);
  }
  void sense_all(const std::function<void(Sensors &)> &change) {
    for (auto &n : nodes) if (n->powered()) sense(*n, change);
  }
  void go(uint64_t ms, const std::function<void()> &every_10s = nullptr) {
    for (uint64_t t = 0; t < ms; t += 10 * SECOND) {
      if (ha_on && now >= next_push) {
        push();
        next_push = now + 5 * MINUTE;
      }
      if (every_10s) every_10s();
      run(10 * SECOND);
      for (size_t i = 0; i < nodes.size(); i++) {
        if (nodes[i]->powered()) trace[i].push_back(nodes[i]->state().level);
      }
    }
  }
  /// The HA automation "AC state / window state -> units" for the units it reaches.
  void push() {
    for (size_t i = 0; i < nodes.size(); i++) {
      if (!nodes[i]->powered() || (ha_reaches != ALL && static_cast<int>(i) != ha_reaches)) continue;
      if (ac_known) (*nodes[i])->push_ac(ac);
      (*nodes[i])->push_window(window);
    }
  }
  void set_ac(bool on) {
    ac = on;
    ac_known = true;
    push();
  }
  void set_window(bool open) {
    window = open;
    push();
  }
  int level(int i = 0) { return nodes[static_cast<size_t>(i)]->state().level; }
  void clear_trace() { for (auto &t : trace) t.clear(); }

  static constexpr int ALL = -1;
  int ha_reaches = ALL;
  bool ha_on = true, ac = false, ac_known = false, window = false;
  uint64_t next_push = 0;
  std::vector<std::vector<int>> trace;  ///< Level of every unit, every 10 s
};

/// Proportional demand of the documented controllers (deadband 10 ppm / 1 %).
double co2_demand(double ppm, double setpoint) {
  const double e = ppm - setpoint;
  return e <= 10 ? 0 : std::clamp(e * 0.001 - 0.009, 0.0, 1.0);
}
double rh_demand(double rh, double setpoint) {
  const double e = rh - setpoint;
  return e <= 1 ? 0 : std::clamp(e * 0.05 - 0.045, 0.0, 1.0);
}
/// Level fits a demand between lo and hi (the integral adds an amount that depends on the time):
/// round(min + demand * span), kept while the demand stays within 3/4 level of it.
bool level_fits(int level, double lo, double hi, int min, int max) {
  const double span = max - min;
  return level >= min && level <= max && level >= min + std::clamp(lo, 0., 1.) * span - 0.76 &&
         level <= min + std::clamp(hi, 0., 1.) * span + 0.76;
}
/// Integral after `ms` above the setpoint.
double co2_integral(double ppm, double setpoint, uint64_t ms) {
  return ppm - setpoint <= 10 ? 0 : std::min(1.0, (ppm - setpoint) * 5e-7 * static_cast<double>(ms) / 1000);
}

int changes(const std::vector<int> &trace) {
  int n = 0;
  for (size_t i = 1; i < trace.size(); i++) n += trace[i] != trace[i - 1];
  return n;
}
int max_step(const std::vector<int> &trace) {
  int step = 0;
  for (size_t i = 1; i < trace.size(); i++) step = std::max(step, std::abs(trace[i] - trace[i - 1]));
  return step;
}
bool has_event(const Snapshot &s, const char *type) {
  return std::count(s.events.begin(), s.events.end(), type) > 0;
}
bool contains(const std::string &s, const char *part) { return s.find(part) != std::string::npos; }

/// "10 °C, 80 %" etc. as water content (Magnus formula, g/m³).
double grams(double rh, double t) { return 216.7 * rh / 100 * 6.112 * std::exp(17.67 * t / (t + 243.5)) / (273.15 + t); }

#define CHECK_REASON(node, reason) \
  do { const auto s_ = (node).state(); CHECK_MSG(s_.auto_reason == (reason), s_.auto_reason + " / " + s_.auto_status); } while (0)

/// Warm season: indoor 26 °C, outdoor 19 °C, HA reports summer.
void warm_day(Sensors &s) {
  s.co2 = 600;
  s.humidity = 50;
  s.room_temp = s.ntc_in = 26;
  s.ntc_out = 19;
  s.outdoor_humidity = 60;
  s.summer = true;
}

}  // namespace

// === Demand and level ========================================================

SIM_TEST(auto_level_for_every_co2_value_and_window) {
  // Every combination of air quality and user limits gives the documented level.
  for (const auto &[lo, hi] : {std::pair{2, 7}, {1, 10}, {3, 5}}) {
    for (int ppm = 400; ppm <= 2350; ppm += 150) {
      Auto r;
      r.master()->set_number("automatik_min_luefterstufe", static_cast<float>(lo));
      r.master()->set_number("automatik_max_luefterstufe", static_cast<float>(hi));
      r.sense_all([&](Sensors &s) {
        s.co2 = static_cast<float>(ppm);
        if (hi != 5) { s.humidity = 45; s.outdoor_humidity = 60; }  // dry air must not hide the CO2 demand
      });
      r.go(5 * MINUTE);
      const double p = co2_demand(ppm, 1000);
      CHECK_MSG(level_fits(r.level(), p, p + co2_integral(ppm, 1000, 5 * MINUTE), lo, hi),
                show(ppm) + " ppm, window " + show(lo) + "-" + show(hi) + ": level " + show(r.level()));
    }
  }
}

SIM_TEST(auto_setpoint_change_takes_effect_at_once) {
  Auto r;
  r.sense_all([](Sensors &s) { s.co2 = 1300; });
  r.go(5 * MINUTE);
  const int before = r.level();
  r.master()->set_number("auto_co2_threshold", 600);
  r.go(5 * MINUTE);
  CHECK_MSG(r.level() >= before + 2, show(before) + " -> " + show(r.level()));
  CHECK(shows(r.master().state().co2_setpoint, 600));
  r.master()->set_number("auto_co2_threshold", 1600);
  r.go(5 * MINUTE);
  CHECK_EQ(r.level(), 2);
}

SIM_TEST(auto_level_moves_one_step_per_cycle) {
  Auto r;
  r.sense_all([](Sensors &s) { s.co2 = 500; });
  r.go(3 * MINUTE);
  r.clear_trace();
  r.sense_all([](Sensors &s) { s.co2 = 5000; });
  r.go(5 * MINUTE);
  CHECK_EQ(r.level(), 7);
  r.sense_all([](Sensors &s) { s.co2 = 450; });
  r.go(5 * MINUTE);
  CHECK_EQ(max_step(r.trace[0]), 1);
}

SIM_TEST(auto_noisy_sensor_does_not_make_the_fan_hunt) {
  // CO2 exactly between two levels, +-30 ppm noise: the hysteresis holds the level for hours.
  Auto r;
  std::normal_distribution<float> noise(0, 15);
  r.go(4 * HOUR, [&] { r.sense_all([&](Sensors &s) { s.co2 = 1110 + noise(r.rng); }); });
  CHECK_MSG(changes(r.trace[0]) <= 4, show(changes(r.trace[0])) + " level changes in 4 h");
}

SIM_TEST(auto_long_good_air_does_not_delay_the_next_demand) {
  // Issue #4: hours below the setpoint must not wind the controller up in the other direction.
  Auto r;
  r.sense_all([](Sensors &s) { s.co2 = 420; s.humidity = 30; s.outdoor_humidity = 50; });
  r.go(12 * HOUR);
  CHECK_EQ(r.level(), 2);
  CHECK_REASON(r.master(), "grundlueftung");
  r.sense_all([](Sensors &s) { s.co2 = 1800; });
  r.go(4 * MINUTE);
  CHECK_MSG(r.level() >= 5, show(r.level()));
}

SIM_TEST(auto_small_lasting_excess_raises_the_level_slowly) {
  Auto r;
  r.sense_all([](Sensors &s) { s.co2 = 1100; });
  r.go(10 * MINUTE);
  const int start = r.level();
  CHECK(start <= 3);
  int previous = start;
  for (int h = 0; h < 5; h++) {
    r.go(HOUR);
    CHECK_MSG(r.level() >= previous, "falling although CO2 is still too high");
    previous = r.level();
  }
  CHECK_MSG(previous >= start + 3, show(start) + " -> " + show(previous));
}

SIM_TEST(auto_returns_to_base_ventilation_after_a_party) {
  // Four hours of very bad air fill the integral. Fresh air must bring the fan down again.
  Auto r;
  r.sense_all([](Sensors &s) { s.co2 = 2200; });
  r.go(4 * HOUR);
  CHECK_EQ(r.level(), 7);
  r.sense_all([](Sensors &s) { s.co2 = 550; });
  uint64_t t = 0;
  while (r.level() > 2 && t < 6 * HOUR) {
    r.go(5 * MINUTE);
    t += 5 * MINUTE;
  }
  CHECK_MSG(t <= HOUR, show(t / MINUTE) + " min");
}

SIM_TEST(auto_co2_and_humidity_the_higher_demand_wins) {
  struct Case { float co2, rh; };
  for (const Case &c : {Case{600, 70}, {1200, 62}, {1200, 72}, {1700, 66}, {600, 50}, {1005, 60.5f}}) {
    Auto r;
    r.sense_all([&](Sensors &s) {
      s.co2 = c.co2;
      s.humidity = c.rh;
      s.room_temp = s.ntc_in = 21;
      s.ntc_out = 5;
      s.outdoor_humidity = 80;  // 5.4 g/m³ outside, more than 9 g/m³ inside
    });
    r.go(5 * MINUTE);
    const double p = std::max(co2_demand(c.co2, 1000), rh_demand(c.rh, 60));
    const double i = std::max(co2_integral(c.co2, 1000, 5 * MINUTE), c.rh > 61 ? (c.rh - 60) * 1e-5 * 300 : 0);
    CHECK_MSG(level_fits(r.level(), p, p + i, 2, 7), show(c.co2) + " ppm, " + show(c.rh) + " %: " + show(r.level()));
    CHECK_REASON(r.master(), c.co2 > 1010 ? "co2" : c.rh > 61 ? "feuchte" : "grundlueftung");
  }
}

SIM_TEST(auto_humid_air_is_only_removed_if_the_outdoor_air_is_drier) {
  // Relative humidity misleads in both directions: only the water content counts.
  struct Case { float rh_in, t_in, rh_out, t_out; };
  for (const Case &c : {Case{75, 21, 95, 3}, {75, 21, 95, 10}, {75, 21, 70, 26}, {75, 21, 60, 30}, {70, 24, 95, 17},
                        {70, 24, 95, 19.5f}, {80, 18, 50, 30}, {65, 26, 90, 20}}) {
    Auto r;
    r.sense_all([&](Sensors &s) {
      s.co2 = 600;
      s.humidity = c.rh_in;
      s.room_temp = s.ntc_in = c.t_in;
      s.ntc_out = c.t_out;
      s.outdoor_humidity = c.rh_out;
    });
    r.go(8 * MINUTE);
    const bool drier = grams(c.rh_out, c.t_out) < grams(c.rh_in, c.t_in);
    CHECK_MSG((r.level() > 2) == drier, show(c.rh_out) + " % at " + show(c.t_out) + " °C: level " + show(r.level()));
  }
}

SIM_TEST(auto_humidity_without_temperatures_compares_relative_values) {
  for (const bool drier : {true, false}) {
    Auto r;
    r.sense_all([&](Sensors &s) {
      s.co2 = 600;
      s.humidity = 75;
      s.outdoor_humidity = drier ? 60 : 90;
    });
    r.go(5 * MINUTE);
    CHECK_EQ(r.level() > 2, drier);
  }
}

SIM_TEST(auto_humidity_sensor_with_impossible_values) {
  Auto r;
  r.sense_all([](Sensors &s) {
    s.co2 = 600;
    s.room_temp = s.ntc_in = 21;
    s.ntc_out = 5;
    s.outdoor_humidity = 130;  // broken HA template
    s.humidity = 59;
  });
  r.go(5 * MINUTE);
  CHECK_EQ(r.level(), 2);
}

SIM_TEST(auto_starts_low_after_switching_into_it) {
  // A stale controller value must neither move the own fan nor the other units.
  Auto r(2);
  r.slave()->select_mode(MODES[WRG]);
  r.go(10 * SECOND);
  r.sense(r.slave(), [](Sensors &s) { s.co2 = 2500; });
  r.slave()->set_number("fan_intensity_display", 2);
  r.go(10 * MINUTE);
  CHECK_LEVEL(r, 2);  // manual mode ignores the sensors
  r.slave()->select_mode(MODES[AUTO]);
  r.clear_trace();
  r.go(5 * MINUTE);
  CHECK_MODE(r, AUTO);
  CHECK_EQ(r.trace[1].front(), 2);
  CHECK_EQ(max_step(r.trace[1]), 1);
  CHECK_LEVEL(r, 7);
}

SIM_TEST(auto_waits_for_fresh_controller_values_after_switching_into_it) {
  // The controllers still hold the values from before: for 15 s neither the own fan nor the room may follow them.
  Auto r(2);
  r.master()->select_mode(MODES[WRG]);
  r.sense(r.master(), [](Sensors &s) { s.co2 = 2500; });
  r.master()->set_number("fan_intensity_display", 2);
  r.go(10 * MINUTE);
  r.master()->select_mode(MODES[AUTO]);
  r.go(10 * SECOND);
  CHECK(std::isnan(r.master().state().local_demand));
  CHECK_LEVEL(r, 2);
  r.go(5 * MINUTE);
  CHECK(r.master().state().local_demand > 0.9f);
  CHECK_LEVEL(r, 7);
}

SIM_TEST(auto_window_changed_while_running) {
  Auto r(2);
  r.sense_all([](Sensors &s) { s.co2 = 3000; });
  r.go(5 * MINUTE);
  CHECK_LEVEL(r, 7);
  r.slave()->set_number("automatik_max_luefterstufe", 5);  // quiet at night
  r.go(MINUTE);
  CHECK_LEVEL(r, 5);
  CHECK_EQ(max_step(r.trace[0]), 1);
  r.sense_all([](Sensors &s) { s.co2 = 500; });
  r.go(90 * MINUTE);
  CHECK_LEVEL(r, 2);
  r.master()->set_number("automatik_min_luefterstufe", 3);
  r.go(MINUTE);
  CHECK_LEVEL(r, 3);
}

// === Missing and failing sensors =============================================

SIM_TEST(auto_failing_sensor_board_does_not_freeze_the_level) {
  // The driver keeps its last values on read errors: 1900 ppm must not ventilate forever.
  Auto r;
  r.sense_all([](Sensors &s) { s.co2 = 1900; s.humidity = 50; s.room_temp = 21; });
  r.go(5 * MINUTE);
  CHECK(r.level() >= 6);
  r.sense_all([](Sensors &s) { s.board_error = true; });
  r.go(5 * MINUTE);
  CHECK(!std::isnan(r.master().state().effective_co2));  // short failures are bridged
  r.go(4 * MINUTE);
  CHECK(std::isnan(r.master().state().effective_co2));
  CHECK(std::isnan(r.master().state().local_demand));
  r.sense_all([](Sensors &s) { s.board_error = false; });
  r.go(6 * MINUTE);
  CHECK(r.level() >= 6);
}

SIM_TEST(auto_short_sensor_failure_changes_nothing) {
  Auto r;
  r.sense_all([](Sensors &s) { s.co2 = 1500; });
  r.go(5 * MINUTE);
  const int level = r.level();
  r.sense_all([](Sensors &s) { s.board_error = true; });
  r.go(100 * SECOND);
  r.sense_all([](Sensors &s) { s.board_error = false; });
  r.go(5 * MINUTE);
  CHECK(std::abs(r.level() - level) <= 1);
  CHECK(max_step(r.trace[0]) <= 1);
}

SIM_TEST(auto_room_goes_on_with_the_remaining_sensor) {
  Auto r(2);
  r.sense_all([](Sensors &s) { s.co2 = 1900; });
  r.go(5 * MINUTE);
  r.sense(r.master(), [](Sensors &s) { s.board_error = true; });
  r.go(9 * MINUTE);
  CHECK(r.level() >= 6);
  CHECK_LEVEL(r, r.level());
  CHECK_REASON(r.master(), "co2");
  CHECK(std::isnan(r.master().state().local_demand));
}

// Intended: without any sensor value the room falls back to the minimum level and says so.
SIM_TEST(auto_last_sensor_lost_falls_back_to_the_minimum) {
  Auto r;
  r.sense_all([](Sensors &s) { s.co2 = 1900; });
  r.go(5 * MINUTE);
  CHECK(r.level() > 2);
  r.sense_all([](Sensors &s) { s.board_error = true; });
  r.go(15 * MINUTE);
  CHECK_REASON(r.master(), "keine_daten");
  CHECK_LEVEL(r, 2);
}

// === Air conditioner (Smart Climate Control) =================================

SIM_TEST(ac_throttles_to_the_co2_minimum) {
  Auto r(2);
  r.master()->set_switch("hvac", true);
  r.sense_all([](Sensors &s) {
    s.co2 = 1150;
    s.humidity = 66;  // would be a demand of the normal automatic
    s.room_temp = s.ntc_in = 24;
    s.ntc_out = 12;
    s.outdoor_humidity = 60;
  });
  r.go(8 * MINUTE);
  CHECK(r.level() >= 3);
  r.clear_trace();
  r.set_ac(true);
  r.go(2 * MINUTE);
  CHECK_LEVEL(r, 1);  // 1150 ppm are fine while the AC runs, the AC dries the air
  CHECK_EQ(max_step(r.trace[0]), 1);
  for (auto &n : r.nodes) {
    CHECK(shows(n->state().co2_setpoint, 1200));
    CHECK_EQ(n->state().hvac_status, "Aktiv (gedrosselt)");
  }
  r.sense_all([](Sensors &s) { s.co2 = 1450; });
  r.go(3 * HOUR);
  CHECK_LEVEL(r, 3);  // even with a full integral never above the cap
  CHECK(contains(r.master().state().auto_status, "(Klimaanlage: max. Stufe 3)"));
}

SIM_TEST(ac_humid_hours_with_the_ac_do_not_overshoot_afterwards) {
  // 62 % with a limit of 56 %: suppressed while the AC runs; its integral must not have grown meanwhile.
  Auto r;
  r.master()->set_switch("hvac", true);
  r.master()->set_number("auto_humidity_threshold", 56);
  r.sense_all([](Sensors &s) {
    s.co2 = 600;
    s.humidity = 62;
    s.room_temp = s.ntc_in = 24;
    s.ntc_out = 10;
    s.outdoor_humidity = 60;
  });
  r.set_ac(true);
  r.go(6 * HOUR);
  CHECK_EQ(r.level(), 1);
  r.set_ac(false);
  r.go(8 * MINUTE);
  CHECK_MSG(level_fits(r.level(), rh_demand(62, 56), rh_demand(62, 56) + 0.05, 2, 7), show(r.level()));
}

SIM_TEST(ac_emergency_limit_below_the_relaxed_target_keeps_a_distance) {
  // Emergency 1200 ppm with a relaxed target of 1500 ppm: it starts 100 ppm above the target, not below it.
  Auto r(2);
  r.master()->set_switch("hvac", true);
  r.master()->set_number("hvac_co2_threshold", 1500);
  r.master()->set_number("hvac_emergency_co2", 1200);
  r.sense_all([](Sensors &s) { s.co2 = 1550; });
  r.set_ac(true);
  r.go(10 * MINUTE);
  CHECK_EQ(r.master().state().hvac_status, "Aktiv (gedrosselt)");
  r.sense_all([](Sensors &s) { s.co2 = 1650; });
  r.go(2 * MINUTE);
  CHECK_EQ(r.master().state().hvac_status, "Notfall (CO2)");
}

SIM_TEST(ac_every_cap_and_user_window) {
  for (int cap = 1; cap <= 5; cap++) {
    for (const int user_min : {1, 3}) {
      Auto r(2);
      r.slave()->set_switch("hvac", true);
      r.slave()->set_number("hvac_max_fan_level", static_cast<float>(cap));
      r.slave()->set_number("hvac_emergency_co2", 2000);
      r.slave()->set_number("automatik_min_luefterstufe", static_cast<float>(user_min));
      r.go(10 * SECOND);  // the room has the settings
      r.sense_all([](Sensors &s) { s.co2 = 1900; });
      r.set_ac(true);
      r.go(40 * MINUTE);
      CHECK_LEVEL(r, cap);
      r.sense_all([](Sensors &s) { s.co2 = 700; });
      r.go(2 * HOUR);
      CHECK_LEVEL(r, 1);  // base ventilation while throttled, below the user's minimum
    }
  }
}

SIM_TEST(ac_co2_emergency_lifts_the_cap_until_the_air_is_good) {
  Auto r(2);
  r.master()->set_switch("hvac", true);
  r.set_ac(true);
  r.sense_all([](Sensors &s) { s.co2 = 1450; });
  r.go(20 * MINUTE);
  CHECK(r.level() <= 3);
  r.sense(r.slave(), [](Sensors &s) { s.co2 = 1550; });  // one bad corner is enough
  r.go(4 * MINUTE);
  CHECK_LEVEL(r, r.level());
  CHECK_MSG(r.level() >= 4, show(r.level()));
  CHECK_REASON(r.master(), "co2_notfall");
  CHECK_EQ(r.master().state().hvac_status, "Notfall (CO2)");
  CHECK(shows(r.master().state().co2_setpoint, 1000));
  r.sense_all([](Sensors &s) { s.co2 = 1250; });  // below the limit, but not good yet
  r.go(10 * MINUTE);
  CHECK_EQ(r.master().state().hvac_status, "Notfall (CO2)");
  r.sense_all([](Sensors &s) { s.co2 = 1190; });
  r.go(4 * MINUTE);
  CHECK_EQ(r.master().state().hvac_status, "Aktiv (gedrosselt)");
  CHECK(r.level() <= 3);
}

// Every unit latches the CO2 emergency itself; the level is the master's in any case.
SIM_TEST(ac_units_agree_after_a_lost_packet) {
  Auto r(2);
  r.master()->set_switch("hvac", true);
  r.set_ac(true);
  r.sense_all([](Sensors &s) { s.co2 = 1450; });
  r.go(20 * MINUTE);
  CHECK_LEVEL(r, r.level());
  r.sense(r.master(), [](Sensors &s) { s.co2 = 1505; });
  r.link(r.master(), r.slave(), false);
  r.go(30 * SECOND);
  r.sense(r.master(), [](Sensors &s) { s.co2 = 1450; });
  r.go(30 * SECOND);
  r.link(r.master(), r.slave(), true);
  r.go(10 * MINUTE);
  CHECK(r.master().state().hvac_status != r.slave().state().hvac_status);  // the peak was really missed
  CHECK_MSG(r.level() > 3, show(r.level()));
  CHECK_LEVEL(r, r.level());
  CHECK(!contains(r.slave().state().auto_status, "max. Stufe"));
  // An override counts as well: the emergency lets the automatic go higher in the whole room
  r.slave()->set_number("fan_intensity_display", 1);
  r.go(4 * MINUTE);
  CHECK_MSG(r.level() > 3, show(r.level()));
  CHECK_LEVEL(r, r.level());
}

// The emergency latches per unit; a slave that rebooted since has not seen the peak.
SIM_TEST(override_emergency_seen_by_the_master_only_keeps_the_room_together) {
  Auto r(2);
  r.sense_all([](Sensors &s) { s.co2 = 700; });
  r.go(MINUTE);
  r.master()->set_number("auto_override_duration", 300);
  r.master()->set_number("fan_intensity_display", 2);
  r.sense_all([](Sensors &s) { s.co2 = 1600; });
  r.go(5 * MINUTE);
  CHECK(r.level() > 2);
  r.sense_all([](Sensors &s) { s.co2 = 1300; });
  r.go(5 * MINUTE);
  r.slave().reboot();
  r.go(10 * MINUTE);
  CHECK(r.level() > 2);
  CHECK_LEVEL(r, r.level());
}

SIM_TEST(sensor_outage_of_hours_does_not_wind_up_the_demand) {
  Auto r(1);
  r.master()->set_number("co2_boost_start", 2000);
  r.sense_all([](Sensors &s) { s.co2 = 1100; });
  r.go(10 * MINUTE);
  r.sense_all([](Sensors &s) { s.board_error = true; });
  r.go(3 * HOUR);
  r.sense_all([](Sensors &s) { s.board_error = false; });
  r.clear_trace();
  r.go(5 * MINUTE);
  // Demand for 1100 ppm (setpoint 1000): about a tenth of the span, minimum level or one above
  CHECK_MSG(*std::max_element(r.trace[0].begin(), r.trace[0].end()) <= 3, show(r.level()));
}

SIM_TEST(home_assistant_outage_does_not_wind_up_the_humidity_demand) {
  Auto r(1);
  r.sense_all([](Sensors &s) { s.co2 = 600; s.humidity = 65; s.outdoor_humidity = 50; s.room_temp = s.ntc_in = 22; s.ntc_out = 8; });
  r.go(10 * MINUTE);
  const int before = r.level();
  r.ha_on = false;
  r.master()->set_api(false);
  r.go(8 * HOUR);
  r.ha_on = true;
  r.master()->set_api(true);
  r.clear_trace();
  r.go(10 * MINUTE);
  CHECK_MSG(*std::max_element(r.trace[0].begin(), r.trace[0].end()) <= before + 1, show(r.level()));
}

SIM_TEST(home_assistant_outage_ends_the_summer_bypass_after_15_min) {
  Auto r(1);
  auto bypass = [&] { return r.master().state().mode == esphome::MODE_VENTILATION; };
  r.master()->set_number("vent_timer", 45);  // no timer of the bypass
  r.sense_all([](Sensors &s) { s.summer = true; s.co2 = 600; s.room_temp = s.ntc_in = 26; s.ntc_out = 18; });
  r.go(HOUR);
  CHECK(bypass());
  r.ha_on = false;
  r.master()->set_api(false);
  r.go(13 * MINUTE);
  CHECK(bypass());  // bridges a restart
  r.go(4 * MINUTE);
  CHECK(!bypass());
  r.master()->set_api(true);
  r.go(5 * MINUTE);
  CHECK(bypass());
}

SIM_TEST(ac_emergency_only_at_the_slave_does_not_split_the_room) {
  Auto r(2);
  r.master()->set_switch("hvac", true);
  r.set_ac(true);
  r.sense_all([](Sensors &s) { s.co2 = 1450; });
  r.go(20 * MINUTE);
  r.link(r.slave(), r.master(), false);
  r.sense(r.slave(), [](Sensors &s) { s.co2 = 1505; });
  r.go(30 * SECOND);
  r.sense(r.slave(), [](Sensors &s) { s.co2 = 1450; });
  r.go(30 * SECOND);
  r.link(r.slave(), r.master(), true);
  r.go(10 * MINUTE);
  CHECK(r.master().state().hvac_status != r.slave().state().hvac_status);
  CHECK_MSG(r.level() <= 3, show(r.level()));
  CHECK_LEVEL(r, r.level());
}

SIM_TEST(ac_mold_guard_only_if_ventilation_can_dry) {
  Auto r(2);
  r.master()->set_switch("hvac", true);
  r.set_ac(true);
  r.sense_all([](Sensors &s) {
    s.co2 = 700;
    s.humidity = 78;
    s.room_temp = s.ntc_in = 22;
    s.ntc_out = 28;
    s.outdoor_humidity = 70;  // 19 g/m³ outside, 15 inside
  });
  r.go(8 * MINUTE);
  CHECK_LEVEL(r, 1);
  r.sense_all([](Sensors &s) { s.ntc_out = 10; });
  r.go(8 * MINUTE);
  CHECK(r.level() >= 5);
  CHECK_REASON(r.master(), "schimmelschutz");
  CHECK_EQ(r.master().state().mode, static_cast<int>(esphome::MODE_ECO_RECOVERY));
  r.sense_all([](Sensors &s) { s.humidity = 67; });  // hysteresis: ends at 65 %
  r.go(5 * MINUTE);
  CHECK_REASON(r.master(), "schimmelschutz");
  r.sense_all([](Sensors &s) { s.humidity = 64; });
  r.go(5 * MINUTE);
  CHECK_LEVEL(r, 1);
}

SIM_TEST(ac_compressor_cycling_does_not_move_the_fan) {
  Auto r(2);
  r.master()->set_switch("hvac", true);
  r.sense_all([](Sensors &s) { s.co2 = 1180; });
  r.set_ac(true);
  r.go(5 * MINUTE);
  r.clear_trace();
  for (int i = 0; i < 10; i++) {
    r.set_ac(i % 2 != 0);
    r.go(100 * SECOND);
  }
  CHECK_EQ(changes(r.trace[0]) + changes(r.trace[1]), 0);
  r.set_ac(false);
  r.go(5 * MINUTE);
  CHECK(shows(r.master().state().co2_setpoint, 1000));
  CHECK(r.level() >= 2);
  CHECK_EQ(r.master().state().hvac_status, "Bereit (Klima aus)");
}

SIM_TEST(ac_state_from_one_unit_counts_for_the_room_and_expires) {
  Auto r(3);
  r.ha_reaches = 2;  // Home Assistant only knows the second slave
  r.master()->set_switch("hvac", true);
  r.sense_all([](Sensors &s) { s.co2 = 1450; });
  r.set_ac(true);
  r.go(8 * MINUTE);
  for (auto &n : r.nodes) CHECK_EQ(n->state().hvac_status, "Aktiv (gedrosselt)");
  CHECK(r.level() <= 3);
  r.ha_on = false;  // Home Assistant stops sending, the last state was "on"
  r.go(12 * MINUTE);
  CHECK_EQ(r.master().state().hvac_status, "Aktiv (gedrosselt)");
  r.go(8 * MINUTE);
  for (auto &n : r.nodes) CHECK_EQ(n->state().hvac_status, "Bereit (Klima aus)");
  CHECK_MSG(r.level() >= 4, show(r.level()));
}

SIM_TEST(ac_lost_home_assistant_connection_ends_the_throttling) {
  Auto r;
  r.master()->set_switch("hvac", true);
  r.sense_all([](Sensors &s) { s.co2 = 1450; });
  r.set_ac(true);
  r.go(5 * MINUTE);
  r.ha_on = false;
  r.master()->set_api(false);
  r.go(90 * SECOND);
  CHECK_EQ(r.master().state().hvac_status, "Aktiv (gedrosselt)");  // a short reconnect is bridged
  r.go(2 * MINUTE);
  CHECK_EQ(r.master().state().hvac_status, "Bereit (Klima aus)");
}

SIM_TEST(ac_without_a_co2_value_never_throttles) {
  Auto r(2);
  r.master()->set_switch("hvac", true);
  r.sense_all([](Sensors &s) {
    s.humidity = 72;
    s.room_temp = s.ntc_in = 22;
    s.ntc_out = 8;
    s.outdoor_humidity = 70;
  });
  r.set_ac(true);
  r.go(8 * MINUTE);
  CHECK_EQ(r.master().state().hvac_status, "Ausgesetzt (kein CO2-Wert im Raum)");
  CHECK_MSG(r.level() >= 4, show(r.level()));  // humidity control stays on
}

SIM_TEST(ac_manual_modes_are_never_changed) {
  Auto r(2);
  r.master()->set_switch("hvac", true);
  r.set_ac(true);
  r.master()->select_mode(MODES[VENT]);
  r.master()->set_number("fan_intensity_display", 9);
  r.go(5 * MINUTE);
  CHECK_MODE(r, VENT);
  CHECK_LEVEL(r, 9);
}

SIM_TEST(ac_switch_off_ends_the_throttling_at_once) {
  Auto r(2);
  r.sense_all([](Sensors &s) { s.co2 = 1450; });
  r.set_ac(true);
  r.go(5 * MINUTE);
  CHECK(r.level() >= 4);  // switch off: the AC state means nothing
  r.slave()->set_switch("hvac", true);
  r.go(3 * MINUTE);
  CHECK(r.level() <= 3);
  r.slave()->set_switch("hvac", false);
  r.go(3 * MINUTE);
  CHECK(r.level() >= 4);
  CHECK_EQ(r.master().state().hvac_status, "Deaktiviert");
}

// === Summer cooling ==========================================================

SIM_TEST(summer_night_cooling_starts_and_stops_by_temperature) {
  Auto r(2);
  r.sense_all(warm_day);
  r.go(10 * MINUTE);
  for (auto &n : r.nodes) CHECK_EQ(n->state().mode, static_cast<int>(esphome::MODE_VENTILATION));
  CHECK(r.master().state().direction_in != r.slave().state().direction_in);
  CHECK_EQ(r.master().state().mode_select, MODES[AUTO]);
  CHECK(contains(r.master().state().auto_status, "Sommer-Kühlung"));
  r.go(2 * HOUR);  // each unit measures only one of the two temperatures now
  for (auto &n : r.nodes) CHECK_EQ(n->state().mode, static_cast<int>(esphome::MODE_VENTILATION));
  r.sense_all([](Sensors &s) { s.room_temp = s.ntc_in = 21.7f; });  // still inside the hysteresis
  r.go(10 * MINUTE);
  CHECK_EQ(r.master().state().mode, static_cast<int>(esphome::MODE_VENTILATION));
  r.sense_all([](Sensors &s) { s.room_temp = s.ntc_in = 21.3f; });
  r.go(5 * MINUTE);
  for (auto &n : r.nodes) CHECK_EQ(n->state().mode, static_cast<int>(esphome::MODE_ECO_RECOVERY));
}

SIM_TEST(summer_cooling_ends_with_the_season) {
  Auto r(2);
  r.sense_all(warm_day);
  r.go(10 * MINUTE);
  CHECK_EQ(r.master().state().mode, static_cast<int>(esphome::MODE_VENTILATION));
  r.sense_all([](Sensors &s) { s.summer = false; });
  r.go(MINUTE);
  for (auto &n : r.nodes) CHECK_EQ(n->state().mode, static_cast<int>(esphome::MODE_ECO_RECOVERY));
}

SIM_TEST(summer_cooling_ends_when_it_gets_warm_outside) {
  Auto r(2);
  r.sense_all(warm_day);
  r.go(10 * MINUTE);
  CHECK_EQ(r.master().state().mode, static_cast<int>(esphome::MODE_VENTILATION));
  r.sense_all([](Sensors &s) { s.ntc_out = 25.8f; });
  r.go(5 * MINUTE);
  for (auto &n : r.nodes) CHECK_EQ(n->state().mode, static_cast<int>(esphome::MODE_ECO_RECOVERY));
  r.sense_all([](Sensors &s) { s.ntc_out = 24.8f; });  // 1.2 K cooler: not enough to start again
  r.go(15 * MINUTE);
  for (auto &n : r.nodes) CHECK_EQ(n->state().mode, static_cast<int>(esphome::MODE_ECO_RECOVERY));
}

SIM_TEST(summer_cooling_never_without_the_season_or_with_the_ac) {
  Auto r(2);
  r.sense_all(warm_day);
  r.sense_all([](Sensors &s) { s.summer = false; });
  r.go(10 * MINUTE);
  CHECK_EQ(r.master().state().mode, static_cast<int>(esphome::MODE_ECO_RECOVERY));
  r.sense_all([](Sensors &s) { s.summer = true; });
  r.go(5 * MINUTE);
  CHECK_EQ(r.master().state().mode, static_cast<int>(esphome::MODE_VENTILATION));
  r.master()->set_switch("hvac", true);
  r.set_ac(true);
  r.go(2 * MINUTE);
  for (auto &n : r.nodes) CHECK_EQ(n->state().mode, static_cast<int>(esphome::MODE_ECO_RECOVERY));
  r.set_ac(false);
  r.go(10 * MINUTE);
  for (auto &n : r.nodes) CHECK_EQ(n->state().mode, static_cast<int>(esphome::MODE_VENTILATION));
}

SIM_TEST(summer_single_exhaust_unit_measures_again_every_half_hour) {
  // Phase B blows out: it cannot see the outdoor temperature while cooling.
  World w;
  Node &n = w.add(1, false);
  n.sensors.co2 = 600;
  warm_day(n.sensors);
  n.power_on();
  w.step_ms = 200;
  w.run(10 * MINUTE);
  CHECK_EQ(n.state().mode, static_cast<int>(esphome::MODE_VENTILATION));
  CHECK(!n.state().direction_in);
  const uint64_t start = w.now;
  CHECK(w.run_until(HOUR, [&] { return n.state().mode == esphome::MODE_ECO_RECOVERY; }));
  CHECK_MSG(w.now - start > 20 * MINUTE && w.now - start < 35 * MINUTE, show((w.now - start) / MINUTE));
  const uint64_t back = w.now;
  CHECK(w.run_until(HOUR, [&] { return n.state().mode == esphome::MODE_VENTILATION; }));
  CHECK_MSG(w.now - back >= 5 * MINUTE && w.now - back < 8 * MINUTE, show((w.now - back) / SECOND));
  CHECK(w.run_until(HOUR, [&] { return n.state().mode == esphome::MODE_ECO_RECOVERY; }));
  n.sensors.ntc_out = 27;  // meanwhile it is warmer outside
  n->set_sensors(n.sensors);
  w.run(HOUR);
  CHECK_EQ(n.state().mode, static_cast<int>(esphome::MODE_ECO_RECOVERY));
}

namespace {
/// Runs for an hour and returns how long the two units were in different modes.
uint64_t minutes_apart(Auto &r) {
  r.go(10 * MINUTE);
  uint64_t apart = 0;
  r.go(HOUR, [&] { apart += r.master().state().mode != r.slave().state().mode ? 10 * SECOND : 0; });
  return apart / MINUTE;
}
}  // namespace

SIM_TEST(summer_slightly_different_sensors_do_not_split_the_room) {
  for (const float room : {22.2f, 24.0f}) {
    Auto r(2);
    r.sense_all(warm_day);
    r.sense_all([&](Sensors &s) { s.room_temp = s.ntc_in = room; });
    r.sense(r.slave(), [&](Sensors &s) { s.room_temp = s.ntc_in = room - 0.4f; });
    CHECK_EQ(minutes_apart(r), 0u);
  }
}

SIM_TEST(summer_sensors_one_degree_apart_do_not_split_the_room) {
  Auto r(2);
  r.sense_all(warm_day);
  r.sense_all([](Sensors &s) { s.room_temp = s.ntc_in = 22.3f; });
  r.sense(r.slave(), [](Sensors &s) { s.room_temp = s.ntc_in = 21.3f; });
  CHECK(minutes_apart(r) <= 2);
}

SIM_TEST(summer_season_known_to_one_unit_does_not_split_the_room) {
  Auto r(2);
  r.sense_all(warm_day);
  r.sense(r.slave(), [](Sensors &s) { s.summer = false; });  // rebooted while Home Assistant was away
  CHECK(minutes_apart(r) <= 2);
  CHECK_EQ(r.slave().state().mode, static_cast<int>(esphome::MODE_VENTILATION));  // both cool
}

SIM_TEST(summer_slave_decides_itself_without_the_master) {
  Auto r(2);
  r.sense_all(warm_day);
  r.go(10 * MINUTE);
  CHECK_EQ(r.slave().state().mode, static_cast<int>(esphome::MODE_VENTILATION));
  r.master().power_off();
  r.sense(r.slave(), [](Sensors &s) { s.ntc_out = 27; });
  r.go(10 * MINUTE);
  CHECK_EQ(r.slave().state().mode, static_cast<int>(esphome::MODE_VENTILATION));  // master only silent
  r.sense(r.slave(), [](Sensors &s) { s.summer = false; });
  r.go(10 * MINUTE);
  CHECK_EQ(r.slave().state().mode, static_cast<int>(esphome::MODE_ECO_RECOVERY));
}

// === Level override ==========================================================

SIM_TEST(override_may_leave_the_window_but_not_the_ac_cap) {
  Auto r(2);
  r.sense_all([](Sensors &s) { s.co2 = 700; });
  r.go(3 * MINUTE);
  r.slave()->set_number("fan_intensity_display", 10);
  r.go(MINUTE);
  CHECK_LEVEL(r, 10);  // window 2-7
  r.master()->set_switch("hvac", true);
  r.set_ac(true);
  r.go(2 * MINUTE);
  CHECK_LEVEL(r, 3);
  CHECK_EQ(r.master().state().override_level, 10);
  r.set_ac(false);
  r.go(4 * MINUTE);
  CHECK_LEVEL(r, 10);
}

SIM_TEST(override_low_level_yields_to_bad_air) {
  Auto r(2);
  r.sense_all([](Sensors &s) { s.co2 = 1300; });
  r.master()->set_number("auto_override_duration", 300);
  r.go(MINUTE);
  r.slave()->set_number("fan_intensity_display", 1);
  r.go(30 * MINUTE);
  CHECK_LEVEL(r, 1);  // 1300 ppm: the user decides
  CHECK_REASON(r.master(), "uebersteuerung");
  r.sense_all([](Sensors &s) { s.co2 = 1600; });
  r.go(4 * MINUTE);
  CHECK_MSG(r.level() >= 5, show(r.level()));
  CHECK_LEVEL(r, r.level());
  CHECK_REASON(r.master(), "co2_notfall");
  r.sense_all([](Sensors &s) { s.co2 = 1100; });
  r.go(5 * MINUTE);
  CHECK(r.level() > 1);
  r.sense_all([](Sensors &s) { s.co2 = 950; });
  r.go(5 * MINUTE);
  CHECK_LEVEL(r, 1);  // the override is still running
  CHECK_EQ(r.master().state().override_level, 1);
}

SIM_TEST(override_ends_in_all_units_together_despite_clock_drift) {
  Auto r(2);
  r.slave().clock_error_ppm = -5000;  // 90 s in 5 h
  r.sense_all([](Sensors &s) { s.co2 = 700; });
  r.master()->set_number("auto_override_duration", 300);
  r.go(MINUTE);
  r.slave()->set_number("fan_intensity_display", 5);
  r.go(4 * HOUR + 55 * MINUTE);
  const double a = r.master().state().override_remaining_ms, b = r.slave().state().override_remaining_ms;
  CHECK_MSG(a > 0 && std::abs(a - b) < 10000, show(a) + " / " + show(b));
}

SIM_TEST(override_end_ramps_back_without_a_jump) {
  Auto r(2);
  r.sense_all([](Sensors &s) { s.co2 = 700; });
  r.master()->set_number("auto_override_duration", 30);
  r.go(MINUTE);
  r.master()->set_number("fan_intensity_display", 9);
  r.go(MINUTE);
  r.clear_trace();
  r.go(31 * MINUTE);
  CHECK_LEVEL(r, 2);
  for (auto &t : r.trace) CHECK_EQ(max_step(t), 1);
  CHECK_REASON(r.master(), "grundlueftung");
}

SIM_TEST(override_buttons_work_like_the_slider) {
  Auto r(2);
  r.sense_all([](Sensors &s) { s.co2 = 700; });
  r.go(3 * MINUTE);
  CHECK_LEVEL(r, 2);
  r.master()->press_level();
  r.run(SECOND);
  CHECK_EQ(r.slave().state().override_level, 3);
  for (int i = 0; i < 12; i++) r.slave()->hold_level_step();  // 4 … 10, then down again
  r.slave()->press_level();
  r.run(SECOND);
  CHECK_EQ(r.master().state().override_level, r.slave().state().override_level);
  r.run(3 * SECOND);
  r.slave()->select_mode(MODES[AUTO]);  // choosing the automatic again ends it
  r.go(3 * MINUTE);
  CHECK_LEVEL(r, 2);
  for (auto &n : r.nodes) CHECK_EQ(n->state().override_level, 0);
}

// The master's answer to the start arrives after the end: it must not start the override again.
SIM_TEST(override_ended_right_after_the_start) {
  Auto r(2);
  r.sense_all([](Sensors &s) { s.co2 = 700; });
  r.go(3 * MINUTE);
  for (int ms = 100; ms <= 1500; ms += 100) {
    r.slave()->set_number("fan_intensity_display", 6);
    r.run(static_cast<uint64_t>(ms));
    r.slave()->select_mode(MODES[AUTO]);
    r.go(2 * MINUTE);
    CHECK_LEVEL(r, 2);
  }
}

// === NOx boost ===============================================================

namespace {
/// Kitchen: the master has the SGP41; the index follows `index(minutes since start)`.
struct Kitchen : Auto {
  Kitchen() : Auto(2) {
    slave()->set_switch("nox_boost", true);
    sense_all([](Sensors &s) { s.co2 = 700; });
    nox(1);
    go(3 * MINUTE);
  }
  void nox(float v) { sense(master(), [v](Sensors &s) { s.nox_index = v; }); }
  /// The NOx source is inside: outdoor air lowers the index, without it the index rises.
  void cook(uint64_t ms, float peak) {
    float v = master().sensors.nox_index;
    go(ms, [&] {
      v = master().state().direction_in ? v - peak * 0.02f : std::min(peak * 1.1f, v + peak * 0.05f);
      nox(std::max(v, peak * 0.6f));
    });
  }
};
}  // namespace

SIM_TEST(nox_gas_stove_boosts_the_room_and_ends) {
  Kitchen r;
  r.nox(60);
  r.go(40 * SECOND);
  CHECK(!r.master().state().nox_active);  // a short peak is not enough
  r.nox(1);
  r.go(MINUTE);
  r.nox(60);
  r.cook(4 * MINUTE, 80);
  CHECK(r.master().state().nox_active);
  CHECK_LEVEL(r, 7);
  CHECK_REASON(r.master(), "nox");
  CHECK_REASON(r.slave(), "nox");
  CHECK(contains(r.slave().state().auto_status, "anderes Gerät"));
  r.cook(15 * MINUTE, 80);
  CHECK_LEVEL(r, 7);
  r.nox(5);
  r.go(9 * MINUTE);
  CHECK_LEVEL(r, 7);  // runs on for 10 min
  r.go(4 * MINUTE);
  CHECK_LEVEL(r, 2);
  CHECK(!r.master().state().nox_active);
}

SIM_TEST(nox_from_the_street_stops_the_boost) {
  Kitchen r;
  float v = 40;
  r.go(5 * MINUTE, [&] {
    if (r.master().state().direction_in) v += 2;  // outdoor air makes it worse
    r.nox(v);
  });
  CHECK(!r.master().state().nox_active);
  CHECK(has_event(r.master().state(), "nox_abbruch_aussenluft"));
  r.go(30 * MINUTE);
  CHECK_LEVEL(r, 2);  // locked until the index is back to normal
  r.nox(5);
  r.go(MINUTE);
  r.nox(60);
  r.cook(4 * MINUTE, 80);
  CHECK_LEVEL(r, 7);
}

SIM_TEST(nox_boost_is_limited_to_one_hour) {
  Kitchen r;
  r.nox(60);
  r.cook(58 * MINUTE, 80);
  CHECK_LEVEL(r, 7);
  r.cook(6 * MINUTE, 80);
  CHECK(has_event(r.master().state(), "nox_abbruch_max_dauer"));
  CHECK_LEVEL(r, 2);
}

SIM_TEST(nox_strong_event_lifts_the_ac_cap_a_weak_one_does_not) {
  Kitchen r;
  r.master()->set_switch("hvac", true);
  r.set_ac(true);
  r.go(3 * MINUTE);
  CHECK_LEVEL(r, 1);
  r.nox(80);
  r.cook(4 * MINUTE, 90);
  CHECK_LEVEL(r, 3);
  r.nox(300);
  r.cook(3 * MINUTE, 300);
  CHECK_LEVEL(r, 7);
  CHECK(contains(r.master().state().auto_status, "stark"));
}

SIM_TEST(nox_boost_goes_above_a_level_override) {
  Kitchen r;
  r.slave()->set_number("fan_intensity_display", 1);
  r.go(2 * MINUTE);
  CHECK_LEVEL(r, 1);
  r.nox(60);
  r.cook(5 * MINUTE, 80);
  CHECK_LEVEL(r, 7);
  r.nox(3);
  r.go(13 * MINUTE);
  CHECK_LEVEL(r, 1);
}

SIM_TEST(nox_only_with_the_switch_and_in_the_automatic) {
  Kitchen r;
  r.master()->set_number("nox_boost_threshold", 100);
  r.nox(80);
  r.go(5 * MINUTE);
  CHECK(!r.master().state().nox_active);  // below the threshold of this unit
  r.master()->set_number("nox_boost_threshold", 20);
  r.slave()->set_switch("nox_boost", false);
  r.go(5 * MINUTE);
  CHECK_LEVEL(r, 2);
  r.slave()->set_switch("nox_boost", true);
  r.go(10 * SECOND);
  r.master()->select_mode(MODES[WRG]);
  r.go(5 * MINUTE);
  CHECK_LEVEL(r, 2);
  CHECK_REASON(r.master(), "manuell");
  r.master()->select_mode(MODES[AUTO]);
  r.cook(4 * MINUTE, 80);
  CHECK(r.master().state().nox_active);
  r.sense(r.master(), [](Sensors &s) { s.board_error = true; });  // sensor lost during the boost
  r.go(5 * MINUTE);
  CHECK(!r.master().state().nox_active);
}

// === Room ====================================================================

SIM_TEST(room_slave_takes_over_and_hands_back) {
  Auto r(3);
  r.sense_all([](Sensors &s) { s.co2 = 1500; });
  r.go(5 * MINUTE);
  const int level = r.level();
  r.master().power_off();
  r.go(30 * MINUTE);
  CHECK(r.level(1) >= level);
  CHECK_EQ(r.level(1), r.level(2));
  r.sense_all([](Sensors &s) { s.co2 = 600; });
  r.go(20 * MINUTE);
  CHECK_EQ(r.level(1), 2);
  r.master().power_on();
  r.sense_all([](Sensors &s) { s.co2 = 1500; });
  r.go(6 * MINUTE);
  CHECK_LEVEL(r, r.level());
  CHECK(r.level() >= 4);
}

SIM_TEST(room_different_sensors_same_level_with_packet_loss) {
  Auto r(4);
  r.loss = 0.2;
  float ppm[] = {600, 1900, NAN, 1200};
  for (int i = 0; i < 4; i++) r.sense(*r.nodes[static_cast<size_t>(i)], [&](Sensors &s) { s.co2 = ppm[i]; });
  int apart = 0, samples = 0;
  r.go(5 * MINUTE);
  r.go(HOUR, [&] {
    samples++;
    apart += !r.level_mismatch(r.level()).empty();
  });
  CHECK_MSG(apart * 10 <= samples, show(apart) + " of " + show(samples));
  CHECK_LEVEL(r, 7);
}

SIM_TEST(window_forgotten_by_home_assistant_expires) {
  // HA stays connected but never reports again (deleted automation): after 15 min the unit ventilates.
  Auto r;
  r.set_window(true);
  r.ha_on = false;
  r.go(14 * MINUTE);
  CHECK(r.master().state().window_paused);
  r.go(3 * MINUTE);
  CHECK(!r.master().state().window_paused);
}

SIM_TEST(window_pauses_the_automatic_and_resumes) {
  Auto r(2);
  r.sense_all([](Sensors &s) { s.co2 = 1500; });
  r.go(5 * MINUTE);
  r.set_window(true);
  r.go(30 * MINUTE);
  for (auto &n : r.nodes) {
    CHECK(n->state().window_paused);
    CHECK(std::abs(n->state().pwm - 0.5f) < 0.01f);
    CHECK_REASON(*n, "fenster");
  }
  r.sense_all([](Sensors &s) { s.co2 = 700; });
  r.set_window(false);
  r.go(20 * MINUTE);
  for (auto &n : r.nodes) CHECK(!n->state().window_paused && n->state().fan_on);
  CHECK(r.level() <= 3);  // the integral of the bad air before still runs out
  r.set_window(true);
  for (auto &n : r.nodes) (*n)->set_switch("ignore_window", true);
  r.go(MINUTE);
  for (auto &n : r.nodes) CHECK(n->state().auto_reason != "fenster");
}

SIM_TEST(status_reasons_and_events_for_home_assistant) {
  Auto r;
  r.sense_all([](Sensors &s) { s.co2 = 600; });
  r.go(2 * MINUTE);
  CHECK(contains(r.master().state().auto_status, "Grundlüftung: kein Bedarf → Stufe 2"));
  r.sense_all([](Sensors &s) { s.co2 = 1300; });
  r.go(5 * MINUTE);
  CHECK_EQ(r.master().state().auto_status, "CO2 erhöht: 1300 ppm (Soll 1000) → Stufe " + show(r.level()));
  CHECK(has_event(r.master().state(), "co2"));
  const size_t events = r.master().state().events.size();
  r.master()->select_mode(MODES[AUS]);
  r.go(20 * SECOND);  // shorter than the 30 s debounce
  CHECK_REASON(r.master(), "aus");
  r.master()->select_mode(MODES[AUTO]);
  r.go(4 * MINUTE);
  CHECK(!has_event(r.master().state(), "aus"));
  r.master()->set_vacation(true);
  r.go(2 * MINUTE);
  CHECK_REASON(r.master(), "urlaub");
  CHECK(r.master().state().events.size() > events);
  r.master()->set_vacation(false);
  r.go(2 * MINUTE);
  CHECK(r.master().state().auto_active);
}

// === Whole days ==============================================================

namespace {

/// Air of a room, driven by what the simulated units really blow in.
struct Home : Auto {
  explicit Home(int devices, double volume_m3) : Auto(devices), volume(volume_m3) {
    step_ms = 500;
    apply();
  }
  void live(uint64_t ms) {
    go(ms, [this] {
      const double h = 10.0 / 3600;
      double flow = leakage;  // m³/h of outdoor air
      for (auto &n : nodes) {
        const Snapshot s = n->state();
        if (s.fan_on && s.direction_in && std::abs(s.pwm - 0.5f) > 0.02f)
          flow += ventosync::fan::volume_flow_m3h(s.level, ventosync::fan::FanType::VENTOMAXX);
      }
      co2 += (persons * 0.018 * 1e6 - flow * (co2 - 420)) / volume * h;
      water += (persons * 50 + steam - flow * (water - grams(outdoor_rh, outdoor_t))) / volume * h;
      water = std::min(water, grams(100, room_t));
      peak = std::max(peak, co2);
      apply();
    });
  }
  void apply() {
    sense_all([this](Sensors &s) {
      s.co2 = static_cast<float>(co2);
      s.humidity = static_cast<float>(100 * water / grams(100, room_t));
      s.room_temp = s.ntc_in = static_cast<float>(room_t);
      s.ntc_out = static_cast<float>(outdoor_t);
      s.outdoor_humidity = static_cast<float>(outdoor_rh);
    });
  }
  double rh() const { return 100 * water / grams(100, room_t); }
  double volume, persons = 0, steam = 0, leakage = 5;
  double co2 = 500, room_t = 21, outdoor_t = 5, outdoor_rh = 80, water = grams(45, 21), peak = 0;
};

}  // namespace

SIM_TEST(day_bedroom_night_with_two_people) {
  Home r(2, 45);
  r.live(HOUR);
  CHECK_LEVEL(r, 2);
  r.persons = 1.4;  // two people asleep
  r.live(8 * HOUR);
  CHECK_MSG(r.peak < 1300, "peak " + show(r.peak) + " ppm");
  CHECK_MSG(changes(r.trace[0]) <= 12, show(changes(r.trace[0])) + " level changes in a night");
  CHECK(max_step(r.trace[0]) <= 2);  // 2: a CO2 intensive ventilation started or ended
  const auto events = r.master().state().events;
  CHECK_EQ(std::count(events.begin(), events.end(), "co2_intensivlueftung"), 1);
  r.persons = 0;
  uint64_t t = 0;
  for (; r.level() > 2 && t < 12 * HOUR; t += 10 * MINUTE) r.live(10 * MINUTE);
  CHECK_MSG(t <= 3 * HOUR, "base ventilation after " + show(t / MINUTE) + " min");
  CHECK_LEVEL(r, 2);
}

SIM_TEST(day_bathroom_dries_after_a_shower) {
  Home r(2, 25);
  r.live(30 * MINUTE);
  r.steam = 1500;
  r.persons = 1;
  r.live(15 * MINUTE);
  CHECK_MSG(r.rh() > 70, show(r.rh()));
  r.steam = 0;
  r.persons = 0;
  r.live(5 * MINUTE);
  CHECK_MSG(r.level() >= 5, show(r.level()));
  uint64_t t = 0;
  for (; r.rh() > 60 && t < 12 * HOUR; t += 5 * MINUTE) r.live(5 * MINUTE);
  CHECK_MSG(t <= 2 * HOUR, "dry after " + show(t / MINUTE) + " min");
  r.live(3 * HOUR);
  CHECK_LEVEL(r, 2);
}

SIM_TEST(day_living_room_from_night_to_night) {
  Home r(2, 90);
  r.step_ms = 1000;
  r.live(4 * HOUR);
  CHECK_EQ(changes(r.trace[0]), 0);
  r.persons = 1;
  r.live(6 * HOUR);
  CHECK_MSG(r.peak < 1100, "one person: " + show(r.peak) + " ppm");
  r.persons = 3;
  r.live(4 * HOUR);
  CHECK_LEVEL(r, 7);  // more than the pair can remove: full power, ends at what 40 m³/h allow
  CHECK_MSG(r.peak < 1900, "three people: " + show(r.peak) + " ppm");
  r.persons = 0;
  uint64_t t = 0;
  for (; r.level() > 2 && t < 12 * HOUR; t += 10 * MINUTE) r.live(10 * MINUTE);
  CHECK_MSG(t <= 6 * HOUR, "base ventilation after " + show(t / MINUTE) + " min");
  CHECK_MSG(changes(r.trace[0]) <= 30, show(changes(r.trace[0])) + " level changes");
}

// === Frost protection of the one-way modes ===================================

namespace {
struct Frost : Auto {
  explicit Frost(int devices, float outdoor, uint32_t seed = 1) : Auto(devices, seed) { cold(outdoor); }
  void cold(float t) {
    sense_all([t](Sensors &s) { s.ntc_out = t; s.ntc_in = 21; });
  }
  bool in(int i = 0) { return nodes[static_cast<size_t>(i)]->state().direction_in; }
  /// Runs and returns the seconds between the direction changes of a unit; neighbours must blow
  /// against each other all the time (`overlap` = samples of 1 s blowing the same way).
  std::vector<int> swaps(uint64_t ms, int unit = 0) {
    std::vector<int> times;
    bool last = in(unit);
    int since = 0;
    for (uint64_t t = 0; t < ms; t += SECOND) {
      run(SECOND);
      since++;
      if (in(unit) != last) {
        times.push_back(since);
        since = 0;
        last = in(unit);
      }
      for (size_t i = 1; i < nodes.size(); i++)
        if (nodes[i]->powered() && nodes[i - 1]->powered()) overlap += in(static_cast<int>(i)) == in(static_cast<int>(i) - 1);
    }
    return times;
  }
  int overlap = 0;
};
void check_interval(const std::vector<int> &times, size_t count, int seconds) {
  CHECK_MSG(times.size() == count, show(times.size()) + " swaps");
  for (size_t i = 0; i < times.size(); i++) CHECK_MSG(std::abs(times[i] - seconds) <= 12, show(times[i]) + " s");
}
}  // namespace

SIM_TEST(frost_cross_ventilation_swaps_the_pair) {
  for (const auto &[outdoor, minutes] : {std::pair{-3.0f, 15}, {-15.0f, 8}}) {
    Frost r(4, outdoor);
    r.slave()->set_number("vent_timer", 0);
    r.slave()->select_mode(MODES[VENT]);
    r.run(5 * SECOND);
    check_interval(r.swaps(4 * static_cast<uint64_t>(minutes) * MINUTE + MINUTE), 4, minutes * 60);
    CHECK_MSG(r.overlap <= 8 * 3, show(r.overlap) + " s same direction");
    CHECK_MODE(r, VENT);
    for (auto &n : r.nodes) {
      CHECK_REASON(*n, "frostschutz");
      CHECK(contains(n->state().auto_status, ("wechselt alle " + show(minutes) + " min").c_str()));
      const auto events = n->state().events;
      CHECK_EQ(events.back(), std::string("frostschutz"));
      CHECK_EQ(std::count(events.begin(), events.end(), "frostschutz"), 1);
    }
  }
}

SIM_TEST(frost_mild_weather_changes_nothing) {
  Frost r(2, 5);
  r.master()->set_number("vent_timer", 0);
  r.master()->select_mode(MODES[VENT]);
  CHECK_EQ(r.swaps(2 * HOUR).size(), size_t{0});
  CHECK_REASON(r.master(), "manuell");
  r.master()->select_mode(MODES[STOSS]);
  r.run(14 * MINUTE);
  CHECK(r.master().state().fan_on);
  CHECK_REASON(r.master(), "manuell");
}

SIM_TEST(frost_without_ntc_changes_nothing) {
  Auto r(2);
  r.master()->set_number("vent_timer", 0);
  r.master()->select_mode(MODES[VENT]);
  r.run(HOUR);
  CHECK(r.master().state().direction_in);
  CHECK_REASON(r.master(), "manuell");
}

SIM_TEST(frost_exhausting_master_learns_the_temperature_from_its_slave) {
  Frost r(2, -15);
  r.master()->set_phase(false);
  r.slave()->set_phase(true);
  r.master()->set_number("vent_timer", 0);
  r.master()->select_mode(MODES[VENT]);
  r.run(5 * SECOND);
  CHECK(!r.in(0) && r.in(1));
  check_interval(r.swaps(33 * MINUTE), 4, 8 * 60);
  CHECK_MSG(r.overlap <= 8, show(r.overlap));
}

SIM_TEST(frost_starts_and_ends_while_ventilating) {
  Frost r(2, 6);
  r.master()->set_number("vent_timer", 0);
  r.master()->select_mode(MODES[VENT]);
  r.run(HOUR);
  CHECK(r.in());
  r.cold(0);
  r.run(3 * MINUTE);  // the block has been cooling for an hour: swapped as soon as it is known
  CHECK(!r.in(0) && r.in(1));
  r.cold(8);
  r.run(16 * MINUTE);  // warm again: back to the configured direction, then it stays
  CHECK(r.in(0) && !r.in(1));
  CHECK_EQ(r.swaps(HOUR).size(), size_t{0});
  CHECK_REASON(r.master(), "manuell");
  CHECK_REASON(r.slave(), "manuell");
}

SIM_TEST(frost_single_unit_changes_between_supply_and_exhaust) {
  Frost r(1, -4);
  r.master()->set_number("vent_timer", 0);
  r.master()->select_mode(MODES[VENT]);
  check_interval(r.swaps(76 * MINUTE), 5, 15 * 60);
  r.master()->select_mode(MODES[WRG]);
  r.master()->set_phase(false);  // exhaust only: its block stays warm
  r.master()->select_mode(MODES[VENT]);
  CHECK(!r.in());
  CHECK_EQ(r.swaps(HOUR).size(), size_t{0});
}

SIM_TEST(frost_swap_survives_reboots_and_bad_radio) {
  Frost r(2, -4);
  r.master()->set_number("vent_timer", 0);
  r.master()->select_mode(MODES[VENT]);
  r.run(20 * MINUTE);
  CHECK(!r.in(0) && r.in(1));
  r.slave().reboot();
  r.run(MINUTE);
  CHECK(!r.in(0) && r.in(1));
  r.master().reboot();
  r.run(MINUTE);
  CHECK(!r.in(0) && r.in(1));
  r.overlap = 0;
  r.loss = 0.5;
  CHECK_EQ(r.swaps(HOUR).size(), size_t{4});
  CHECK_MSG(r.overlap <= 40, show(r.overlap));
}

SIM_TEST(frost_remaining_units_keep_swapping_without_the_master) {
  Frost r(3, -15);
  r.master()->set_number("vent_timer", 0);
  r.master()->select_mode(MODES[VENT]);
  r.run(10 * MINUTE);
  r.master().power_off();
  r.overlap = 0;
  CHECK_EQ(r.swaps(80 * MINUTE, 1).size(), size_t{10});
  CHECK_MSG(r.overlap <= 20, show(r.overlap));
}

SIM_TEST(frost_starting_the_mode_again_uses_the_normal_direction) {
  Frost r(2, -4);
  r.master()->set_number("vent_timer", 0);
  r.master()->select_mode(MODES[VENT]);
  r.run(20 * MINUTE);
  r.slave()->select_mode(MODES[WRG]);
  r.run(MINUTE);
  CHECK_REASON(r.slave(), "manuell");
  r.slave()->select_mode(MODES[VENT]);
  r.run(MINUTE);
  CHECK(r.in(0) && !r.in(1));
}

SIM_TEST(frost_boost_burst_is_shorter_below_minus_ten) {
  for (const auto &[outdoor, minutes] : {std::pair{-5.0f, 15}, {-15.0f, 5}}) {
    Frost r(3, outdoor);
    r.slave()->select_mode(MODES[STOSS]);
    for (int burst = 0; burst < 3; burst++) {
      int on[3] = {};
      for (uint64_t t = 0; t < 2 * HOUR; t += 10 * SECOND) {
        r.run(10 * SECOND);
        for (int i = 0; i < 3; i++) on[i] += r.nodes[static_cast<size_t>(i)]->state().fan_on * 10;
      }
      for (int s : on) CHECK_MSG(std::abs(s - minutes * 60) <= 20, show(s) + " s");
    }
    for (auto &n : r.nodes) {
      CHECK_REASON(*n, minutes == 5 ? "frostschutz" : "manuell");
      const auto events = n->state().events;
      CHECK_EQ(std::count(events.begin(), events.end(), "frostschutz"), minutes == 5 ? 1 : 0);
    }
  }
}

SIM_TEST(frost_open_window_does_not_fake_a_warm_reading) {
  Frost r(2, -15);
  r.master()->set_number("vent_timer", 0);
  r.master()->select_mode(MODES[VENT]);
  r.go(4 * MINUTE);
  r.set_window(true);
  r.go(5 * MINUTE);
  CHECK_REASON(r.master(), "fenster");
  r.set_window(false);
  r.go(2 * MINUTE);
  CHECK(!r.in(0) && r.in(1));
  CHECK_REASON(r.master(), "frostschutz");
}

SIM_TEST(frost_ends_the_summer_cooling_of_the_automatic) {
  Auto r(2);
  r.sense_all(warm_day);
  r.go(5 * MINUTE);
  CHECK_EQ(r.master().state().mode, static_cast<int>(esphome::MODE_VENTILATION));
  r.sense_all([](Sensors &s) { s.ntc_out = 0; });  // an outdoor sensor that cannot be right, or a cold night
  r.go(5 * MINUTE);
  for (auto &n : r.nodes) CHECK_EQ(n->state().mode, static_cast<int>(esphome::MODE_ECO_RECOVERY));
}

// === Outdoor temperature: reference and corrected NTC (outdoor_temp.h) =======

#define CHECK_CLOSE(a, b, tolerance) CHECK_MSG(std::abs((a) - (b)) <= (tolerance), show(a))

SIM_TEST(outdoor_reference_teaches_the_ntc_and_the_ntc_takes_over) {
  Frost r(2, 5);
  Node &n = r.master();
  r.sense_all([](Sensors &s) { s.ntc_out_room_share = 0.35f; });
  r.go(10 * MINUTE);
  CHECK_CLOSE(n.state().outdoor_temp, 10.6, 0.3);  // 5 °C outdoors
  CHECK_EQ(n.state().outdoor_source, std::string("Außenfühler"));

  r.sense(n, [](Sensors &s) { s.outdoor_reference = 5; });
  r.go(HOUR);
  CHECK_CLOSE(n.state().outdoor_temp, 5, 0.05);
  CHECK_EQ(n.state().outdoor_source, std::string("Home Assistant"));
  CHECK_CLOSE(n.state().temp_out, 10.6, 0.3);  // the measured value stays visible
  CHECK_CLOSE(n.state().outdoor_share, 35, 2);

  n->set_api(false);  // Home Assistant gone, it gets colder
  r.cold(-6);
  r.go(30 * MINUTE);
  CHECK_CLOSE(n.state().outdoor_temp, -6, 0.8);
  CHECK_EQ(n.state().outdoor_source, std::string("Außenfühler, korrigiert"));
  n.reboot();  // the learned share is stored
  n->set_api(false);
  r.go(10 * MINUTE);
  CHECK_CLOSE(n.state().outdoor_temp, -6, 0.8);
}

SIM_TEST(outdoor_correction_shows_severe_frost_in_heat_recovery) {
  // At -12 °C the warm NTC reads about -0.5 °C: not severe, although a burst must then end after 5 min.
  for (const int share : {0, 35}) {
    Frost r(2, -12);
    r.sense_all([](Sensors &s) { s.ntc_out_room_share = 0.35f; });
    for (auto &n : r.nodes) (*n)->set_number("outdoor_sensor_share", static_cast<float>(share));
    r.go(10 * MINUTE);
    for (auto &n : r.nodes) {
      CHECK_CLOSE(n->state().outdoor_temp, share == 0 ? -0.5 : -12, 0.3);
      CHECK_EQ(n->state().outdoor_source, std::string(share == 0 ? "Außenfühler" : "Außenfühler, korrigiert"));
    }
  }
}

SIM_TEST(outdoor_reference_protects_devices_without_ntc) {
  Auto r(2);
  r.sense_all([](Sensors &s) { s.outdoor_reference = -5; });
  r.master()->set_number("vent_timer", 0);
  r.master()->select_mode(MODES[VENT]);
  r.run(20 * MINUTE);
  CHECK_REASON(r.master(), "frostschutz");
  CHECK_EQ(r.master().state().direction_in, false);  // swapped after 15 min
}

// === Nachtbetrieb ===========================================================

namespace {
/// Pair with a clock that runs with the simulation (UTC = local time here).
struct Night : Auto {
  explicit Night(int devices = 2) : Auto(devices) {
    master()->set_switch("night", true);
    clock(20, 0);
  }
  void clock(int hour, int minute) {
    unix = 1798675200 + hour * 3600 + minute * 60;  // 2026-12-31
    sense_all([this](Sensors &s) { s.unix_time = unix; });
  }
  void pass(int minutes) {
    for (int m = 0; m < minutes; m++) {
      go(MINUTE);
      unix += 60;
      sense_all([this](Sensors &s) { s.unix_time = unix; });
    }
  }
  void ppm(float v) { sense_all([v](Sensors &s) { s.co2 = v; }); }
  int unix = 0;
};
}  // namespace

SIM_TEST(night_limits_the_level_between_the_two_times) {
  Night r;
  r.ppm(1450);  // below the start of the CO2 emergency, a high level by day
  r.master()->set_number("co2_boost_start", 2000);
  r.pass(110);
  CHECK(r.level() >= 5);
  r.pass(20);  // 22:10
  CHECK_LEVEL(r, 3);
  for (auto &n : r.nodes) CHECK(contains(n->state().auto_status, "(Nachtbetrieb: max. Stufe 3)"));
  r.pass(7 * 60 + 45);  // 05:55, with the integral of a whole night
  CHECK_LEVEL(r, 3);
  r.pass(15);
  CHECK(r.level() >= 5);
  CHECK(!contains(r.master().state().auto_status, "Nachtbetrieb"));
}

SIM_TEST(night_very_bad_air_lifts_the_limit) {
  Night r;
  r.clock(23, 0);
  r.ppm(1950);
  r.pass(40);
  CHECK_LEVEL(r, 3);
  CHECK_REASON(r.master(), "co2");  // no intensive ventilation at the low level
  r.ppm(2050);
  r.pass(5);
  CHECK(r.level() >= 6);
  CHECK(contains(r.master().state().auto_status, "(Nachtbetrieb ausgesetzt)"));
  r.ppm(1800);
  r.pass(5);
  CHECK(r.level() >= 6);  // until the release value
  r.ppm(1690);
  r.pass(5);
  CHECK_LEVEL(r, 3);
}

SIM_TEST(night_the_users_level_and_the_switch_win) {
  Night r;
  r.clock(23, 0);
  r.ppm(1300);
  r.pass(15);
  CHECK_LEVEL(r, 3);
  r.slave()->set_number("fan_intensity_display", 6);
  r.pass(1);
  CHECK_LEVEL(r, 6);
  CHECK_REASON(r.master(), "uebersteuerung");
  r.pass(65);  // the override lasts 60 min
  CHECK_LEVEL(r, 3);
  r.slave()->set_switch("night", false);
  r.pass(5);
  CHECK(r.level() > 3);
}

SIM_TEST(night_needs_a_clock) {
  Night r;
  r.sense_all([](Sensors &s) { s.unix_time = 0; s.co2 = 1450; });
  r.go(30 * MINUTE);
  CHECK(r.level() > 3);
}

SIM_TEST(night_settings_are_room_wide_and_survive_a_reboot) {
  Night r(3);
  r.master()->set_number("night_level", 2);
  r.run(3 * SECOND);
  const auto post = [&](Node &n, const char *id, const char *val) {
    return n->http({"POST", "/set", {{"X-VentoSync", "1"}}, {{"id", id}, {"val", val}}}).status;
  };
  CHECK_EQ(post(r.slave(1), "night_start", "21:30"), 200);
  r.run(3 * SECOND);
  CHECK_EQ(post(r.slave(0), "night_end", "07:15"), 200);
  for (const char *bad : {"", "25:00", "7:15", "1290"}) CHECK_EQ(post(r.master(), "night_end", bad), 400);
  r.go(MINUTE);
  r.slave(0).power_off();
  r.run(5 * SECOND);
  r.slave(0).power_on();
  r.go(MINUTE);
  for (auto &n : r.nodes) {
    CHECK_EQ((*n)->global("night_enabled"), 1);
    CHECK_EQ((*n)->global("night_level"), 2);
    CHECK_EQ((*n)->global("night_start"), 21 * 60 + 30);
    CHECK_EQ((*n)->global("night_end"), 7 * 60 + 15);
    const auto body = (*n)->http({"GET", "/state", {}, {}}).body;
    CHECK(body.empty() || body == "Not ready" || contains(body, "\"night_start\":\"21:30\""));
  }
}

// === CO2 intensive ventilation ===============================================

namespace {
constexpr const char *BOOST = "co2_intensivlueftung";

/// Pair in winter-mild weather; only the slave has a CO2 sensor unless a test adds one.
struct Crowd : Frost {
  explicit Crowd(int devices = 2, float outdoor = 8) : Frost(devices, outdoor) { co2(slave(), 700); }
  void co2(Node &n, float ppm) { sense(n, [ppm](Sensors &s) { s.co2 = ppm; }); }
  void ppm(float v) { co2(slave(), v); }
  bool one_way() {
    return std::all_of(nodes.begin(), nodes.end(), [](auto &n) {
      return !n->powered() || n->state().mode == static_cast<int>(esphome::MODE_VENTILATION);
    });
  }
  bool recovering() {
    return std::all_of(nodes.begin(), nodes.end(), [](auto &n) {
      return !n->powered() || n->state().mode == static_cast<int>(esphome::MODE_ECO_RECOVERY);
    });
  }
  bool boosting() { return one_way() && std::all_of(nodes.begin(), nodes.end(), [](auto &n) {
      return !n->powered() || n->state().auto_reason == BOOST; }); }
  /// Minutes until the whole room is ventilated one-way, -1 after the limit.
  int minutes_to_boost(int limit) {
    for (int m = 0; m <= limit; m++) {
      if (boosting()) return m;
      go(MINUTE);
    }
    return -1;
  }
  int minutes_to_end(int limit) {
    for (int m = 0; m <= limit; m++) {
      if (recovering()) return m;
      go(MINUTE);
    }
    return -1;
  }
  void start() {
    ppm(1900);
    const int m = minutes_to_boost(25);
    CHECK_MSG(m >= 15 && m <= 18, "started after " + show(m) + " min");
  }
};
}  // namespace

SIM_TEST(co2_boost_sensor_device_drives_the_room_until_the_target) {
  Crowd r(4);
  r.go(5 * MINUTE);
  r.start();
  r.go(2 * MINUTE);
  CHECK_LEVEL(r, 7);
  CHECK_MODE(r, AUTO);  // still Smart-Automatik for the user
  CHECK_EQ(r.swaps(10 * MINUTE).size(), size_t{0});
  CHECK_EQ(r.overlap, 0);  // neighbours blow against each other
  CHECK(r.slave().state().co2_boost && !r.master().state().co2_boost);  // own decision only, no echo
  for (auto &n : r.nodes) {
    CHECK_EQ(n->state().auto_status, std::string("CO2-Intensivlüftung: 1900 ppm (Ziel 800) → Stufe 7"));
    const auto events = n->state().events;
    CHECK_EQ(std::count(events.begin(), events.end(), BOOST), 1);
  }
  r.ppm(850);  // below the setpoint of the controller, above the target
  r.go(5 * MINUTE);
  CHECK(r.boosting());
  CHECK_LEVEL(r, 7);
  r.ppm(790);
  r.go(2 * MINUTE);
  CHECK(r.recovering());
  CHECK(r.level() < 7);
  r.go(HOUR);
  CHECK(r.recovering());
  CHECK_LEVEL(r, 2);
}

SIM_TEST(co2_boost_first_tries_a_higher_level) {
  for (const auto &[ppm, from, to] : {std::tuple{1150.0f, -1, -1}, {1250.0f, 45, 80}, {1400.0f, 20, 45}, {1700.0f, 15, 18}}) {
    Crowd r;
    r.ppm(ppm);
    const int m = r.minutes_to_boost(180);
    CHECK_MSG(m >= from && m <= to, show(ppm) + " ppm: " + show(m) + " min");
  }
}

SIM_TEST(co2_boost_maximum_duration_then_half_an_hour_of_heat_recovery) {
  Crowd r;
  r.master()->set_number("co2_boost_duration", 30);  // any unit sets it for the room
  r.go(MINUTE);
  r.start();
  int m = r.minutes_to_end(70);
  CHECK_MSG(m >= 29 && m <= 31, show(m));
  m = r.minutes_to_boost(70);
  CHECK_MSG(m >= 29 && m <= 32, show(m));
}

SIM_TEST(co2_boost_settings_are_room_wide) {
  Crowd r(3);
  r.master()->set_number("co2_boost_start", 1500);
  r.run(3 * SECOND);
  r.slave(1)->set_number("co2_boost_target", 900);
  r.go(MINUTE);
  for (auto &n : r.nodes) {
    CHECK_EQ((*n)->global("co2_boost_start"), 1500);
    CHECK_EQ((*n)->global("co2_boost_target"), 900);
  }
  r.ppm(1430);
  CHECK_EQ(r.minutes_to_boost(120), -1);
  r.start();
  r.ppm(890);
  r.go(2 * MINUTE);
  CHECK(r.recovering());
}

SIM_TEST(co2_boost_user_ends_it) {
  // Mode left and selected again within a few seconds, on the unit without the sensor
  Crowd r;
  r.start();
  r.master()->select_mode(MODES[WRG]);
  r.run(3 * SECOND);
  CHECK_MODE(r, WRG);
  r.master()->select_mode(MODES[AUTO]);
  r.go(20 * MINUTE);
  CHECK(r.recovering());
  const int m = r.minutes_to_boost(30);
  CHECK_MSG(m >= 8 && m <= 13, show(m));  // 30 min pause since the abort

  // Level chosen by hand (below the CO2 emergency of 1500 ppm, which would lift it)
  Crowd h;
  h.ppm(1400);
  CHECK(h.minutes_to_boost(60) > 0);
  h.master()->set_number("fan_intensity_display", 3);
  h.go(MINUTE);
  CHECK(h.recovering());
  CHECK_LEVEL(h, 3);
  for (auto &n : h.nodes) CHECK_REASON(*n, "uebersteuerung");
  h.go(40 * MINUTE);
  CHECK(h.recovering());  // not while the user's level is active
}

SIM_TEST(co2_boost_ends_without_the_sensor) {
  Crowd r;
  r.start();
  r.sense(r.slave(), [](Sensors &s) { s.board_error = true; });
  int m = r.minutes_to_end(10);  // the last CO2 value stays valid for up to 7 min
  CHECK_MSG(m >= 6 && m <= 8, "sensor failed: " + show(m));

  Crowd p;
  p.start();
  p.slave().power_off();
  m = p.minutes_to_end(10);
  CHECK_MSG(m >= 4 && m <= 6, "unit without power: " + show(m));
}

SIM_TEST(co2_boost_goes_on_without_the_master) {
  Crowd r(3);
  r.start();
  r.master().power_off();
  r.go(20 * MINUTE);
  CHECK(r.boosting());
  CHECK(r.in(1) != r.in(2));
  r.master().power_on();
  r.go(MINUTE);
  CHECK(r.boosting());  // the rebooted master joins at once
  CHECK_LEVEL(r, 7);
}

SIM_TEST(co2_boost_two_sensors_share_the_pause) {
  Crowd r;
  r.master()->set_number("co2_boost_duration", 30);
  r.co2(r.master(), 1300);
  r.start();
  const int m = r.minutes_to_end(80);
  CHECK_MSG(m >= 29 && m <= 32, show(m));
  r.co2(r.master(), 1900);
  r.go(25 * MINUTE);
  CHECK(r.recovering());
}

SIM_TEST(co2_boost_not_with_the_air_conditioner) {
  Crowd r;
  r.master()->set_switch("hvac", true);
  r.start();
  r.set_ac(true);
  r.go(2 * MINUTE);
  CHECK(r.recovering());
  for (auto &n : r.nodes) CHECK_REASON(*n, "co2_notfall");
  r.go(HOUR);
  CHECK(r.recovering());
}

SIM_TEST(co2_boost_returns_to_the_summer_cooling) {
  Crowd r;
  r.sense_all(warm_day);
  r.ppm(1900);
  r.go(3 * MINUTE);
  CHECK(r.one_way());
  CHECK_REASON(r.master(), "co2");
  CHECK(contains(r.master().state().auto_status, "Sommer-Kühlung"));
  r.go(20 * MINUTE);
  CHECK(r.boosting());
  r.ppm(790);
  r.go(4 * MINUTE);
  CHECK(r.one_way());
  CHECK_REASON(r.master(), "grundlueftung");

  // The season ends during the boost: back to heat recovery, not to the cooling
  r.ppm(1900);
  r.go(25 * MINUTE);
  CHECK(r.boosting());
  r.sense_all([](Sensors &s) { s.summer = false; });
  r.go(5 * MINUTE);
  CHECK(r.boosting());
  r.ppm(790);
  r.go(2 * MINUTE);
  CHECK(r.recovering());
}

SIM_TEST(co2_boost_does_not_turn_into_summer_cooling) {
  // Only a little cooler outside: enough to keep a running cooling, too little to start one.
  Crowd r;
  r.sense_all([](Sensors &s) { s.summer = true; s.room_temp = s.ntc_in = 24; s.ntc_out = 23; });
  r.start();
  r.go(10 * MINUTE);
  r.ppm(790);
  r.go(2 * MINUTE);
  CHECK(r.recovering());
}

SIM_TEST(co2_boost_in_frost_swaps_the_pair) {
  for (const auto &[outdoor, minutes] : {std::pair{-3.0f, 15}, {-15.0f, 8}}) {
    Crowd r(2, outdoor);
    r.slave()->set_number("co2_boost_duration", 120);
    r.go(MINUTE);
    r.start();
    r.overlap = 0;
    const auto times = r.swaps(4 * static_cast<uint64_t>(minutes) * MINUTE);
    CHECK_MSG(times.size() >= 3 && times.size() <= 5, show(times.size()) + " swaps");
    for (size_t i = 1; i < times.size(); i++) CHECK_MSG(std::abs(times[i] - minutes * 60) <= 12, show(times[i]) + " s");
    CHECK_MSG(r.overlap <= 5 * 3, show(r.overlap) + " s same direction");
    CHECK(r.boosting());
    for (auto &n : r.nodes)
      CHECK(contains(n->state().auto_status, ("Frostschutz: Richtungswechsel alle " + show(minutes) + " min").c_str()));
    r.ppm(790);
    r.go(2 * MINUTE);
    CHECK(r.recovering());
  }
}

SIM_TEST(co2_boost_window_and_bad_radio) {
  Crowd r;
  r.loss = 0.3;
  r.ppm(1900);
  r.go(8 * MINUTE);
  r.set_window(true);  // the delay starts again: a paused fan has tried nothing
  r.go(10 * MINUTE);
  r.set_window(false);
  r.go(10 * MINUTE);
  CHECK(r.recovering());
  const int m = r.minutes_to_boost(15);
  CHECK_MSG(m >= 0, "not started");
  int apart = 0;
  r.go(20 * MINUTE, [&] { apart += r.in(0) == r.in(1); });
  CHECK_MSG(apart <= 2, show(apart));
}

// === Random operation ========================================================

/// Days of random events. Whatever happens: limits hold at every moment, and after a few
/// quiet minutes all units agree and run at the level the air requires.
namespace {
void random_days(uint32_t seed) {
  Auto r(3, seed);
  r.step_ms = 500;
  std::mt19937 rng(seed * 7919);
  auto pick = [&](int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(rng); };
  float ppm = 600;
  r.sense_all([&](Sensors &s) { s.co2 = ppm; });
  std::string history;
  for (int round = 0; round < 25; round++) {
    history.clear();
    r.loss = pick(0, 3) == 0 ? 0.3 : 0.0;
    for (int e = pick(1, 5); e > 0; e--) {
      Node &n = *r.nodes[static_cast<size_t>(pick(0, 2))];
      const int event = pick(0, 9);
      history += " " + show(event);
      switch (event) {
        case 0: case 1: ppm = static_cast<float>(pick(42, r.ac ? 145 : 250) * 10); break;
        case 2: r.set_ac(!r.ac && ppm < 1450); break;
        case 3: n->set_switch("hvac", pick(0, 1) == 1); break;
        case 4: r.set_window(!r.window); break;
        case 5: n->set_number("fan_intensity_display", static_cast<float>(pick(1, 10))); break;
        case 6: n->set_number("automatik_max_luefterstufe", static_cast<float>(pick(5, 10))); break;
        case 7: n->set_number("automatik_min_luefterstufe", static_cast<float>(pick(1, 3))); break;
        case 8: n->select_mode(MODES[pick(0, 4)]); break;
        case 9: n.reboot(); break;
      }
      r.go(static_cast<uint64_t>(pick(1, 12)) * 10 * SECOND, [&] {
        r.sense_all([&](Sensors &s) { s.co2 = ppm; });
        for (auto &d : r.nodes) {
          const Snapshot s = d->state();
          CHECK_MSG(s.level >= 1 && s.level <= 10 && s.pwm >= 0.02f && s.pwm <= 0.98f, history);
          CHECK_MSG(s.mode_index != AUS || std::abs(s.pwm - 0.5f) < 0.2f, history);
        }
      });
    }
    // Quiet again: back to the automatic
    r.loss = 0;
    if (r.ac && ppm >= 1450) ppm = 1400;
    r.sense_all([&](Sensors &s) { s.co2 = ppm; });
    if (r.window) r.set_window(false);
    r.go(20 * SECOND);
    r.master()->select_mode(MODES[AUTO]);
    r.clear_trace();
    r.go(9 * MINUTE);
    const std::string context = "seed " + show(seed) + ", round " + show(round) + ", events" + history + ", " + show(ppm) +
                                " ppm: " + r.master().state().auto_status;
    CHECK_MSG(r.mode_mismatch(AUTO).empty(), context + r.mode_mismatch(AUTO));
    CHECK_MSG(r.level_mismatch(r.level()).empty(), context + r.level_mismatch(r.level()));
    const Snapshot m = r.master().state();
    CHECK_MSG(m.direction_in != r.slave(0).state().direction_in || m.cycle_pos_ms % m.cycle_ms < 2000 ||
              m.cycle_ms - m.cycle_pos_ms % m.cycle_ms < 2000, context);
    for (auto &t : r.trace) CHECK_MSG(max_step(t) <= 2, context);
    const bool throttled = m.hvac_status == "Aktiv (gedrosselt)";
    const double p = co2_demand(ppm, throttled ? 1200 : 1000);
    const int lo = throttled ? 1 : r.master()->global("automatik_min_luefterstufe");
    const int hi = throttled ? r.master()->global("hvac_max_fan_level") : r.master()->global("automatik_max_luefterstufe");
    CHECK_MSG(level_fits(m.level, p, 1.0, lo, hi), context);  // the integral of the past may add up to 100 %
  }
}
}  // namespace

SIM_TEST(random_operation_seed_1) { random_days(1); }
SIM_TEST(random_operation_seed_2) { random_days(2); }
SIM_TEST(random_operation_seed_3) { random_days(3); }
SIM_TEST(random_operation_seed_4) { random_days(4); }
SIM_TEST(random_operation_seed_5) { random_days(5); }
SIM_TEST(random_operation_seed_6) { random_days(6); }
