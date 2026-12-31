// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        espnow_tests.cpp
// Description: ESP-NOW tests with several simulated devices in one room.
// Author:      Thomas Engeroff
// Created:     2026-12-25
// Modified:    2026-12-31
// ==========================================================================

#include "room.h"
#include "ventilation_logic/room_settings.h"

namespace {

esphome::VentilationPacket packet_of(const Bytes &b) {
  esphome::VentilationPacket p;
  CHECK(b.size() >= sizeof(p));
  std::memcpy(&p, b.data(), sizeof(p));
  return p;
}

/// Someone with (or without) the room key: a unit that is not running our firmware.
struct Forger {
  Mac mac{0x02, 0, 0, 0, 0, 0x99};
  ventosync::espnow_auth::Key key{};
  ventosync::espnow_auth::Counter counter{1, 0};
  Forger() { for (size_t i = 0; i < key.size(); i++) key[i] = static_cast<uint8_t>(i); }
  Bytes seal(const esphome::VentilationPacket &p) {
    const auto *b = reinterpret_cast<const uint8_t *>(&p);
    return seal(Bytes(b, b + sizeof(p)));
  }
  Bytes seal(Bytes b) {
    counter.seq++;
    ventosync::espnow_auth::seal(key, mac.data(), b, counter);
    return b;
  }
};

int count_frames(const World &w, const Node &from, size_t since) {
  return static_cast<int>(std::count_if(w.sniffed.begin() + static_cast<std::ptrdiff_t>(since), w.sniffed.end(),
                                        [&](const Frame &f) { return f.src == const_cast<Node &>(from).mac(); }));
}

}  // namespace

// === Pairing =================================================================

SIM_TEST(pairing_finds_all_units_of_the_room) {
  Room r(3);
  r.run(2 * MINUTE);  // the peer list is written to flash at most once a minute
  for (auto &n : r.nodes) {
    CHECK_EQ(n->state().peers, 2u);
    CHECK_EQ(n->state().peers_nvs.size(), 35u);  // two MACs, comma-separated
  }
}

SIM_TEST(pairing_late_unit_joins_running_room) {
  World w;
  Node &a = w.add(1, true), &b = w.add(2, false);
  a.power_on();
  w.run(10 * MINUTE);
  a->select_mode(MODES[VENT]);
  b.power_on();
  w.run(15 * SECOND);
  CHECK_EQ(b.state().mode_index, int(VENT));
  CHECK_EQ(a.state().mode_index, int(VENT));
  CHECK_EQ(a.state().peer_cache, 1u);
}

SIM_TEST(pairing_moved_unit_knows_the_whole_new_room_at_once) {
  Room r(3);
  Node &moved = r.slave(1);
  moved->set_number("config_room_id", 2);
  r.run(2 * MINUTE);
  CHECK_EQ(moved.state().peer_cache, 0u);
  moved->set_number("config_room_id", 1);
  r.run(5 * SECOND);
  CHECK_EQ(moved.state().peer_cache, 2u);
}

SIM_TEST(pairing_wifi_reconnect_keeps_the_current_peers) {
  Room r(1);
  r.run(MINUTE);
  Node &late = r.add(2, false);
  late.power_on();
  r.run(10 * SECOND);
  r.master()->set_wifi(false);
  r.run(3 * SECOND);
  r.master()->set_wifi(true);
  r.run(3 * SECOND);
  CHECK_EQ(r.master().state().peer_cache, 1u);
}

// The room key set in the dashboard replaces the key of the (public) firmware.
SIM_TEST(room_key_separates_neighbours_with_the_same_ids) {
  Room r(2);
  Node &neighbour = r.add(3, true);  // same floor and room ID, release firmware with the same key
  neighbour.power_on();
  r.run(20 * SECOND);
  r.master()->select_mode(MODES[WRG]);
  r.run(3 * SECOND);
  CHECK_EQ(neighbour.state().mode_index, int(WRG));  // the problem

  r.master()->set_room_key("Wohnzimmer Familie A");
  r.slave()->set_room_key("Wohnzimmer Familie A");
  r.run(20 * SECOND);
  CHECK_EQ(r.master().state().peers, 1u);
  CHECK_EQ(r.slave().state().peers, 1u);
  r.master()->select_mode(MODES[VENT]);
  r.run(3 * SECOND);
  CHECK_EQ(r.slave().state().mode_index, int(VENT));
  CHECK_EQ(neighbour.state().mode_index, int(WRG));
  neighbour->select_mode(MODES[AUS]);
  r.run(2 * MINUTE);
  CHECK_EQ(r.master().state().mode_index, int(VENT));
  CHECK_EQ(r.slave().state().mode_index, int(VENT));
}

SIM_TEST(room_key_survives_a_reboot_and_can_be_removed) {
  Room r(2);
  for (auto &n : r.nodes) (*n)->set_room_key("Wohnzimmer Familie A");
  r.run(20 * SECOND);
  for (auto &n : r.nodes) {
    n->power_off();
    r.run(5 * SECOND);
    n->power_on();
    r.run(20 * SECOND);
    CHECK(n->logged("room key set by the user"));
    CHECK_EQ(n->state().peers, 1u);
  }
  // Only one unit goes back to the key of the firmware: they separate, no crash, no mix
  r.slave()->set_room_key("");
  r.run(20 * SECOND);
  CHECK_EQ(r.slave().state().peers, 0u);
  r.master()->set_room_key("");
  r.run(20 * SECOND);
  CHECK_EQ(r.master().state().peers, 1u);
  CHECK_EQ(r.slave().state().peers, 1u);
}

// A room is changed one unit after the other; the units find each other again without a reboot.
SIM_TEST(room_key_changed_one_unit_after_the_other) {
  Room r(3);
  for (auto &n : r.nodes) {
    (*n)->set_room_key("Wohnzimmer Familie A");
    r.run(3 * MINUTE);
  }
  for (auto &n : r.nodes) CHECK_EQ(n->state().peers, 2u);
  r.slave(1)->select_mode(MODES[STOSS]);
  r.run(3 * SECOND);
  CHECK_MODE(r, STOSS);
}

SIM_TEST(room_key_of_a_self_built_firmware_matches_the_passphrase) {
  World w;
  const auto key = ventosync::room_key::derive("a-self-built-room-key");
  std::string hex;
  for (uint8_t b : key) {
    char digits[3];
    std::snprintf(digits, sizeof(digits), "%02x", b);
    hex += digits;
  }
  Node &built = w.add(1, true, 1, 1, hex);
  Node &release = w.add(2, false);
  built.power_on();
  release.power_on();
  w.run(20 * SECOND);
  CHECK_EQ(release.state().peers, 0u);
  release->set_room_key("a-self-built-room-key");
  w.run(20 * SECOND);
  CHECK_EQ(release.state().peers, 1u);
  CHECK_EQ(built.state().peers, 1u);
}

SIM_TEST(pairing_ignores_other_room_floor_and_key) {
  World w;
  Node &a = w.add(1, true);
  Node &room = w.add(1, true, 2), &floor = w.add(1, true, 1, 2);
  Node &key = w.add(2, false, 1, 1, std::string(64, 'a'));
  for (auto &n : w.nodes) n->power_on();
  w.run(2 * MINUTE);
  for (auto &n : w.nodes) CHECK_EQ(n->state().peer_cache, 0u);
  a->select_mode(MODES[AUS]);
  w.run(2 * MINUTE);
  CHECK_EQ(a.state().mode_index, int(AUS));
  for (Node *n : {&room, &floor, &key}) CHECK_EQ(n->state().mode_index, int(AUTO));
  CHECK(key.logged("bad tag"));
}

SIM_TEST(pairing_survives_a_reboot_without_discovery) {
  Room r(2);
  r.slave().power_off();
  r.run(MINUTE);
  r.slave().power_on();
  // Peer list comes from NVS, before the first answer of the master
  r.run(3 * SECOND);
  CHECK_EQ(r.slave().state().peer_cache, 1u);
}

SIM_TEST(pairing_more_units_than_peer_slots) {
  World w;
  for (int i = 0; i < 13; i++) w.add(i + 1, i % 2 == 0).power_on();
  w.run(3 * MINUTE);
  for (auto &n : w.nodes) {
    CHECK(n->state().peer_cache <= 10u);
    CHECK(n->state().peers <= 10u);
  }
}

SIM_TEST(pairing_unit_moved_to_another_room) {
  Room r(3);
  Node &moved = r.slave(1);
  moved->set_number("config_room_id", 2);
  r.run(30 * SECOND);
  CHECK_EQ(moved.state().peers, 0u);
  // The old room still sends to it, but neither side follows the other any more
  r.master()->select_mode(MODES[VENT]);
  r.run(2 * SECOND);
  r.master()->set_number("automatik_max_luefterstufe", 5);
  r.run(2 * MINUTE);
  CHECK_EQ(moved.state().mode_index, int(AUTO));
  CHECK_EQ(moved->global("automatik_max_luefterstufe"), 7);
  CHECK_EQ(r.slave(0).state().mode_index, int(VENT));
  moved->select_mode(MODES[AUS]);
  moved->set_number("auto_co2_threshold", 800);
  r.run(2 * MINUTE);
  CHECK_EQ(r.master().state().mode_index, int(VENT));
  CHECK_EQ(r.master()->global("auto_co2_threshold"), 1000);
}

SIM_TEST(peer_names_reach_the_room) {
  Room r(2);
  r.slave()->set_name("Schlafzimmer Süd");
  r.run(2 * SECOND);
  CHECK_EQ(r.master().state().peer_names.at(0), std::string("Schlafzimmer Süd"));
}

// === Mode switching ==========================================================

SIM_TEST(mode_every_transition_from_every_unit) {
  // A master heartbeat that is in the air at the moment of the change carries the
  // old mode back to the sender; the next heartbeat repairs that. The simulated
  // latency (50 ms) makes this far more likely than the real one.
  int crossed = 0;
  auto switched = [&crossed](Room &r, int mode) {
    r.run(1500);
    if (r.mode_mismatch(mode).empty()) return;
    crossed++;
    r.run(65 * SECOND);
    CHECK_MODE(r, mode);
  };
  for (int sender = 0; sender < 3; sender++) {
    Room r(3, static_cast<uint32_t>(sender) + 1);
    for (int from = 0; from < 5; from++) {
      for (int to = 0; to < 5; to++) {
        Node &n = *r.nodes[static_cast<size_t>(sender)];
        n->select_mode(MODES[from]);
        switched(r, from);
        n->select_mode(MODES[to]);
        switched(r, to);
        r.run(65 * SECOND);  // stays after the next heartbeat of every unit
        CHECK_MODE(r, to);
      }
    }
  }
  CHECK_MSG(crossed <= 2, show(crossed) + " of 150 changes were not immediate");
}

SIM_TEST(mode_button_cycles_the_whole_room) {
  Room r(2);
  for (int i = 1; i <= 10; i++) {
    r.nodes[static_cast<size_t>(i % 2)]->operator->()->press_mode();
    r.run(1500);
    CHECK_MODE(r, i % 5);
  }
}

SIM_TEST(mode_fast_button_presses_end_in_the_last_mode) {
  Room r(3);
  for (int i = 0; i < 4; i++) {  // Auto -> … -> Aus within 400 ms (settings rate limit: 500 ms)
    r.slave()->press_mode();
    r.run(100);
  }
  r.run(3 * SECOND);
  CHECK_MODE(r, AUS);
}

SIM_TEST(mode_power_button_restores_the_last_mode_room_wide) {
  for (int mode : {AUTO, WRG, VENT, STOSS}) {
    Room r(2);
    r.master()->select_mode(MODES[mode]);
    r.run(2 * SECOND);
    r.slave()->press_power();
    r.run(2 * SECOND);
    CHECK_MODE(r, AUS);
    for (auto &n : r.nodes) {
      CHECK(!n->state().fan_on);
      CHECK_EQ(n->state().pwm, 0.5f);
    }
    r.master()->press_power();  // the other unit switches on again
    r.run(2 * SECOND);
    CHECK_MODE(r, mode);
  }
}

SIM_TEST(mode_ha_fan_card_controls_the_room) {
  Room r(2);
  auto command = [&r](Node &n, const char *action, const char *value) {
    n->ha_fan(action, value);
    r.run(10 * SECOND);
  };
  r.run(10 * SECOND);
  command(r.slave(), "preset", MODES[WRG]);
  CHECK_MODE(r, WRG);
  command(r.slave(), "speed", "8");
  CHECK_LEVEL(r, 8);
  command(r.master(), "off", "");
  CHECK_MODE(r, AUS);
  command(r.slave(), "on", "");
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 8);
}

SIM_TEST(mode_ha_fan_card_shows_level_and_preset) {
  Room r(2);
  r.run(10 * SECOND);
  for (const int mode : {WRG, VENT, STOSS, AUTO, AUS, WRG}) {
    r.master()->select_mode(MODES[mode]);
    r.run(10 * SECOND);
    for (auto &n : r.nodes) {
      const auto s = n->state();
      CHECK_EQ(s.card_on, mode != AUS);
      CHECK_EQ(s.card_preset, mode == AUS ? "" : MODES[mode]);
      CHECK_EQ(s.card_speed, s.level);
    }
  }
  r.slave()->ha_fan("speed", "7");  // a level is no mode change
  r.run(10 * SECOND);
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 7);
  CHECK_EQ(r.slave().state().card_preset, MODES[WRG]);
}

SIM_TEST(mode_ha_fan_card_off_right_after_a_room_change) {
  for (int delay = 0; delay < 32; delay++) {  // every phase of the 3 s card sync
    Room r(2);
    r.run(10 * SECOND);
    r.slave()->select_mode(MODES[WRG]);
    r.run(1000 + 100 * static_cast<uint64_t>(delay));
    r.master()->ha_fan("off", "");
    r.run(10 * SECOND);
    CHECK_MODE(r, AUS);
  }
}

SIM_TEST(mode_simultaneous_changes_converge) {
  for (uint32_t seed = 1; seed <= 6; seed++) {
    Room r(3, seed);
    r.master()->select_mode(MODES[WRG]);
    r.slave(0)->select_mode(MODES[VENT]);
    r.slave(1)->select_mode(MODES[STOSS]);
    r.run(3 * MINUTE);
    CHECK_MODE(r, r.master().state().mode_index);
  }
}

SIM_TEST(mode_child_lock_blocks_buttons_and_radio) {
  Room r(2);
  r.master()->select_mode(MODES[WRG]);
  r.run(2 * SECOND);
  r.slave()->toggle_child_lock_combo();
  r.run(2 * SECOND);
  const size_t before = r.sniffed.size();
  r.slave()->press_mode();
  r.slave()->press_power();
  r.slave()->press_level();
  r.run(500);
  CHECK_EQ(count_frames(r, r.slave(), before), 0);
  CHECK_MODE(r, WRG);
  // Only the panel is locked, not the room
  r.master()->select_mode(MODES[AUS]);
  r.run(2 * SECOND);
  CHECK_MODE(r, AUS);
}

SIM_TEST(mode_change_does_not_echo) {
  Room r(3);
  r.run(MINUTE);
  const size_t before = r.sniffed.size();
  r.slave()->select_mode(MODES[WRG]);
  r.run(5 * SECOND);
  // A handful of frames, not a ping-pong between the units
  CHECK_MSG(r.sniffed.size() - before <= 12, show(r.sniffed.size() - before) + " frames");
}

// === Direction / timing ======================================================

SIM_TEST(direction_push_pull_stays_opposite_with_clock_drift) {
  Room r(2);
  r.master().clock_error_ppm = 60;
  r.slave().clock_error_ppm = -60;
  for (int level : {1, 5, 10}) {
    r.master()->select_mode(MODES[WRG]);
    r.master()->set_number("fan_intensity_display", static_cast<float>(level));
    r.run(2 * MINUTE);
    int same = 0, samples = 0;
    for (int i = 0; i < 30 * 60 * 5; i++, samples++) {
      r.run(200);
      same += r.master().state().direction_in == r.slave().state().direction_in;
    }
    CHECK_MSG(same * 100 < samples, show(same) + " of " + show(samples) + " samples blow the same way");
  }
}

SIM_TEST(direction_one_way_modes_make_cross_ventilation) {
  Room r(2);
  for (int mode : {VENT, STOSS}) {
    r.master()->select_mode(MODES[mode]);
    r.run(MINUTE);
    CHECK(r.master().state().direction_in);
    CHECK(!r.slave().state().direction_in);
    CHECK(r.master().state().direction_switch);
    CHECK(!r.slave().state().direction_switch);
  }
}

SIM_TEST(stoss_rebooted_slave_joins_the_running_schedule) {
  Room r(2);
  r.master()->select_mode(MODES[STOSS]);
  r.run(2 * HOUR + 5 * MINUTE);  // second burst: direction inverted
  CHECK(!r.master().state().direction_in);
  r.slave().reboot();
  r.run(2 * MINUTE);
  CHECK_MODE(r, STOSS);
  CHECK(r.slave().state().direction_in);
  const auto a = r.master().state().remaining_ms, b = r.slave().state().remaining_ms;
  CHECK_MSG(std::max(a, b) - std::min(a, b) <= 3000, show(a) + " / " + show(b));
}

SIM_TEST(vent_timer_ends_room_wide) {
  Room r(3);
  r.slave()->set_number("vent_timer", 30);
  r.slave()->select_mode(MODES[VENT]);
  r.run(29 * MINUTE);
  CHECK_MODE(r, VENT);
  r.run(2 * MINUTE);
  CHECK_MODE(r, AUTO);  // as before
}

SIM_TEST(vent_timer_returns_to_the_mode_before) {
  for (const int before : {AUTO, WRG, STOSS, AUS}) {
    Room r(2);
    r.slave()->set_number("vent_timer", 5);
    r.run(5 * SECOND);
    r.master()->select_mode(MODES[before]);
    r.run(MINUTE);
    r.slave()->select_mode(MODES[VENT]);
    r.run(4 * MINUTE);
    CHECK_MODE(r, VENT);
    r.run(2 * MINUTE);
    CHECK_MODE(r, before);
  }
  Room r(3);  // Mode button from Smart-Automatik: passes heat recovery; one unit reboots meanwhile
  r.master()->set_number("vent_timer", 5);
  r.run(MINUTE);
  r.slave()->press_mode();
  r.run(2 * SECOND);
  r.slave()->press_mode();
  r.run(MINUTE);
  CHECK_MODE(r, VENT);
  r.slave(1).reboot();
  r.master().reboot();
  r.run(5 * MINUTE);
  CHECK_MODE(r, AUTO);

  Room off(1);  // the Power button does not start Durchlüften again
  off.master()->set_number("vent_timer", 5);
  off.master()->select_mode(MODES[AUS]);
  off.run(MINUTE);
  off.master()->select_mode(MODES[VENT]);
  off.run(6 * MINUTE);
  CHECK_MODE(off, AUS);
  off.master()->press_power();
  off.run(SECOND);
  CHECK_MODE(off, AUTO);
}

SIM_TEST(vent_timer_unit_that_was_away_takes_the_rooms_return_mode) {
  Room r(3);
  r.master()->select_mode(MODES[WRG]);
  r.run(MINUTE);
  r.slave(1).power_off();
  r.master()->set_number("vent_timer", 5);
  r.master()->select_mode(MODES[AUTO]);
  r.run(MINUTE);
  r.master()->select_mode(MODES[VENT]);
  r.run(MINUTE);
  r.slave(1).power_on();
  r.run(2 * MINUTE);
  CHECK_MODE(r, VENT);
  r.master().power_off();  // nobody corrects it afterwards
  r.run(3 * MINUTE);
  CHECK_MODE(r, AUTO);
}

SIM_TEST(vent_timer_running_room_joined_by_rebooted_slave) {
  Room r(2);
  r.master()->set_number("vent_timer", 30);
  r.master()->select_mode(MODES[VENT]);
  r.run(20 * MINUTE);
  r.slave().reboot();
  r.run(2 * MINUTE);
  const auto a = r.master().state().remaining_ms, b = r.slave().state().remaining_ms;
  CHECK_MSG(b <= a + 5 * SECOND && a <= b + 5 * SECOND, "remaining: master " + show(a) + " ms, slave " + show(b) + " ms");
  CHECK_EQ(r.slave()->number("vent_timer"), 30.0f);
}

SIM_TEST(vent_timer_changed_while_running_counts_from_the_start) {
  for (float minutes : {10.0f, 60.0f}) {  // already elapsed / longer
    Room r(3);
    r.master()->set_number("vent_timer", 30);
    r.master()->select_mode(MODES[VENT]);
    r.run(20 * MINUTE);
    r.slave()->set_number("vent_timer", minutes);
    r.run(5 * SECOND);
    CHECK_MODE(r, minutes < 20 ? AUTO : VENT);
    r.run(39 * MINUTE);
    CHECK_MODE(r, minutes < 20 ? AUTO : VENT);
    r.run(2 * MINUTE);
    CHECK_MODE(r, AUTO);
  }
}

SIM_TEST(vent_continuous_joined_by_rebooted_units) {
  Room r(2);
  r.master()->set_number("vent_timer", 0);
  r.master()->select_mode(MODES[VENT]);
  r.run(20 * MINUTE);
  r.slave().reboot();
  r.run(2 * MINUTE);
  r.master().reboot();
  r.run(3 * HOUR);
  CHECK_MODE(r, VENT);
}

SIM_TEST(vent_timer_setting_survives_a_master_reboot_in_another_mode) {
  Room r(2);
  r.master()->select_mode(MODES[WRG]);
  r.run(2 * SECOND);
  r.slave()->set_number("vent_timer", 45);
  r.slave()->set_number("sync_interval_config", 3);
  r.run(MINUTE);
  r.master().reboot();
  r.run(5 * MINUTE);
  for (auto &n : r.nodes) {
    CHECK_EQ((*n)->number("vent_timer"), 45.0f);
    CHECK_EQ((*n)->global("vent_timer"), 45);
    CHECK_EQ((*n)->number("sync_interval_config"), 3.0f);
    CHECK_EQ((*n)->global("sync_interval"), 3);
  }
  r.slave()->set_number("vent_timer", 0);
  r.run(10 * MINUTE);
  CHECK_EQ(r.master()->global("vent_timer"), 0);
  r.master()->select_mode(MODES[VENT]);
  r.run(2 * HOUR);
  CHECK_MODE(r, VENT);
}

// Firmware up to 1.7.1 sends only its running timer, 0 outside Durchlüften.
SIM_TEST(vent_timer_setting_survives_a_peer_with_older_firmware) {
  Room r(2);
  r.master()->select_mode(MODES[WRG]);
  r.run(2 * SECOND);
  r.master()->set_number("vent_timer", 45);
  r.run(2 * SECOND);
  const size_t before = r.sniffed.size();
  r.slave()->set_number("fan_intensity_display", 6);
  r.run(2 * SECOND);
  Forger f;
  int sent = 0;
  for (size_t i = before; i < r.sniffed.size(); i++) {
    const Frame frame = r.sniffed[i];
    esphome::VentilationPacket p;
    if (frame.src != r.slave().mac() || frame.data.size() < sizeof(p)) continue;
    std::memcpy(&p, frame.data.data(), sizeof(p));
    CHECK_EQ(int(p.vent_timer_min), 45);  // an older receiver takes the setting from here
    CHECK_EQ(ventosync::packet::vent_setting_of(p), 45);
    p.room_flags2 = 0;
    p.vent_timer_min = 0;
    r.master()->receive(f.mac, f.seal(p), false);
    sent++;
  }
  CHECK(sent > 0);
  r.run(2 * MINUTE);
  for (auto &n : r.nodes) CHECK_EQ((*n)->global("vent_timer"), 45);
}

SIM_TEST(vent_timer_not_extended_by_a_level_change) {
  Room r(2);
  r.master()->set_number("vent_timer", 30);
  r.master()->select_mode(MODES[VENT]);
  r.run(20 * MINUTE);
  r.slave().reboot();
  r.run(2 * MINUTE);
  r.slave()->set_number("fan_intensity_display", 5);
  r.run(10 * MINUTE);
  CHECK_MODE(r, AUTO);
}

// === Fan level ===============================================================

SIM_TEST(level_from_any_unit_in_manual_mode) {
  Room r(3);
  r.master()->select_mode(MODES[WRG]);
  r.run(2 * SECOND);
  for (int level = 1; level <= 10; level++) {
    r.nodes[static_cast<size_t>(level % 3)]->operator->()->set_number("fan_intensity_display", static_cast<float>(level));
    r.run(2 * SECOND);
    CHECK_LEVEL(r, level);
  }
  r.run(3 * MINUTE);
  CHECK_LEVEL(r, 10);
}

SIM_TEST(level_override_in_automatic_is_room_wide_and_expires) {
  Room r(3);
  r.master()->set_number("auto_override_duration", 30);
  r.run(2 * SECOND);
  r.slave()->set_number("fan_intensity_display", 6);
  r.run(2 * SECOND);
  for (auto &n : r.nodes) CHECK_EQ(n->state().override_level, 6);
  CHECK_LEVEL(r, 6);
  r.run(20 * MINUTE);
  r.slave(1).reboot();  // a rebooted unit neither cancels nor restarts the countdown
  r.run(MINUTE);
  for (auto &n : r.nodes) {
    CHECK_EQ(n->state().override_level, 6);
    CHECK(n->state().override_remaining_ms < 10 * MINUTE);
  }
  r.run(10 * MINUTE);
  for (auto &n : r.nodes) CHECK_EQ(n->state().override_level, 0);
  CHECK_LEVEL(r, 2);
}

SIM_TEST(automatic_worst_sensor_drives_the_room_without_latching) {
  Room r(3);
  r.slave(1).sensors.co2 = 1700;
  r.slave(1)->set_sensors(r.slave(1).sensors);
  r.run(5 * MINUTE);
  const int level = r.master().state().level;
  CHECK_MSG(level > 4, show(level));
  CHECK_LEVEL(r, level);
  CHECK(std::isnan(r.master().state().local_demand));  // a fused value is never sent as an own one
  r.slave(1).sensors.co2 = 600;
  r.slave(1)->set_sensors(r.slave(1).sensors);
  r.run(5 * MINUTE);
  CHECK_LEVEL(r, 2);
}

SIM_TEST(automatic_high_co2_of_a_lost_unit_expires) {
  Room r(2);
  r.slave().sensors.co2 = 1700;
  r.slave()->set_sensors(r.slave().sensors);
  r.run(5 * MINUTE);
  CHECK(r.master().state().level > 4);
  r.slave().power_off();
  r.run(8 * MINUTE);
  CHECK_EQ(r.master().state().level, 2);
}

// === Room-wide settings ======================================================

SIM_TEST(settings_every_slider_from_a_slave_reaches_the_room) {
  using namespace ventosync::settings;
  Room r(3);
  for (const auto &s : ROOM_SETTINGS) {
    if (s.kind != Kind::NUMBER) continue;
    const std::string id(s.yaml_id);
    for (int value : {s.range.min, s.range.max}) {
      r.slave()->set_number(id, static_cast<float>(value));
      r.run(2 * SECOND);
      for (auto &n : r.nodes)
        CHECK_MSG(shows((*n)->number(id), value), id + " = " + show((*n)->number(id)) + ", expected " + show(value));
    }
  }
  r.slave()->set_switch("hvac", true);
  r.run(2 * SECOND);
  r.slave()->set_switch("nox_boost", true);
  r.run(3 * MINUTE);
  for (auto &n : r.nodes) {
    CHECK((*n)->global("hvac_enabled"));
    CHECK((*n)->global("nox_boost"));
  }
}

SIM_TEST(settings_dragged_slider_ends_at_the_last_value) {
  Room r(3);
  for (int ppm = 800; ppm <= 1400; ppm += 50) {
    r.master()->set_number("auto_co2_threshold", static_cast<float>(ppm));
    r.run(50);
  }
  r.run(3 * SECOND);
  for (auto &n : r.nodes) CHECK_EQ((*n)->global("auto_co2_threshold"), 1400);
}

SIM_TEST(settings_changed_while_a_slave_was_off) {
  Room r(2);
  r.slave().power_off();
  r.master()->set_number("auto_co2_threshold", 850);
  r.run(2 * SECOND);
  r.master()->set_number("automatik_max_luefterstufe", 5);
  r.master()->select_mode(MODES[STOSS]);
  r.run(5 * MINUTE);
  r.slave().power_on();
  r.run(15 * SECOND);
  CHECK_EQ(r.slave()->global("auto_co2_threshold"), 850);
  CHECK_EQ(r.slave()->global("automatik_max_luefterstufe"), 5);
  CHECK_MODE(r, STOSS);
  CHECK_EQ(r.master()->global("auto_co2_threshold"), 850);
}

// === Loss, outages, reboots ==================================================

SIM_TEST(loss_room_converges_with_30_percent_packet_loss) {
  for (uint32_t seed = 1; seed <= 5; seed++) {
    Room r(3, seed);
    r.loss = 0.3;
    for (int i = 0; i < 10; i++) {
      r.nodes[r.rng() % 3]->operator->()->select_mode(MODES[r.rng() % 5]);
      r.run(20 * SECOND);
    }
    r.loss = 0;
    r.run(2 * MINUTE);
    CHECK_MODE(r, r.master().state().mode_index);
    CHECK_LEVEL(r, r.master().state().level);
  }
}

SIM_TEST(loss_interrupted_link_recovers) {
  Room r(2);
  r.link(r.master(), r.slave(), false);
  r.master()->select_mode(MODES[WRG]);
  r.run(40 * MINUTE);
  CHECK_EQ(r.master().state().peers, 0u);  // peer timeout 15 min
  CHECK_EQ(r.slave().state().mode_index, int(AUTO));
  r.link(r.master(), r.slave(), true);
  r.run(3 * MINUTE);
  CHECK_MODE(r, WRG);
  CHECK_EQ(r.master().state().peer_cache, 1u);
  CHECK_EQ(r.slave().state().peer_cache, 1u);
}

SIM_TEST(loss_unit_dropped_by_one_side_is_found_again) {
  Room r(3);
  r.master()->select_mode(MODES[WRG]);
  r.run(MINUTE);
  r.link(r.master(), r.slave(), false);  // one direction only
  for (int i = 0; i < 20; i++) {
    r.master()->set_number("fan_intensity_display", static_cast<float>(3 + i % 3));
    r.run(5 * SECOND);
  }
  CHECK_EQ(r.master().state().peer_cache, 1u);
  r.link(r.master(), r.slave(), true);
  r.run(3 * MINUTE);
  CHECK_EQ(r.master().state().peer_cache, 2u);
  r.master()->select_mode(MODES[STOSS]);
  r.run(2 * SECOND);
  CHECK_MODE(r, STOSS);
}

SIM_TEST(loss_units_that_dropped_each_other_are_found_again) {
  Room r(3);
  r.master()->select_mode(MODES[WRG]);
  r.run(MINUTE);
  r.link(r.master(), r.slave(), false);
  r.link(r.slave(), r.master(), false);
  r.run(40 * MINUTE);
  CHECK_EQ(r.master().state().peer_cache, 1u);
  r.link(r.master(), r.slave(), true);
  r.link(r.slave(), r.master(), true);
  r.run(12 * MINUTE);
  for (auto &n : r.nodes) CHECK_EQ(n->state().peer_cache, 2u);
}

SIM_TEST(loss_one_dead_peer_does_not_disturb_the_others) {
  Room r(3);
  r.slave(1).power_off();
  r.run(20 * MINUTE);
  CHECK_EQ(r.master().state().peer_cache, 1u);
  r.slave(0)->select_mode(MODES[VENT]);
  r.run(2 * SECOND);
  CHECK_MODE(r, VENT);
}

SIM_TEST(outage_slaves_keep_working_without_the_master) {
  Room r(3);
  r.master().power_off();
  r.run(20 * MINUTE);
  r.slave(0)->select_mode(MODES[WRG]);
  r.slave(0)->set_number("fan_intensity_display", 7);
  r.run(3 * SECOND);
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 7);
}

SIM_TEST(outage_returning_master_adopts_the_room) {
  Room r(3);
  r.master().power_off();
  r.run(20 * MINUTE);
  r.slave(0)->select_mode(MODES[WRG]);
  r.slave(0)->set_number("fan_intensity_display", 7);
  r.run(3 * SECOND);
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 7);
  r.master().power_on();
  r.run(3 * MINUTE);
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 7);
}

SIM_TEST(outage_returning_master_joins_running_timers) {
  auto difference = [](Room &r) {
    const auto a = r.master().state().remaining_ms, b = r.slave().state().remaining_ms;
    return std::max(a, b) - std::min(a, b);
  };
  Room vent(2);
  vent.master()->set_number("vent_timer", 60);
  vent.master()->select_mode(MODES[VENT]);
  vent.run(30 * MINUTE);
  vent.master().reboot();
  vent.run(3 * MINUTE);
  CHECK_MODE(vent, VENT);
  CHECK(vent.slave().state().remaining_ms < 28 * MINUTE);
  CHECK(difference(vent) <= 3 * SECOND);

  Room stoss(2);
  stoss.master()->select_mode(MODES[STOSS]);
  stoss.run(2 * HOUR + 5 * MINUTE);
  stoss.master().reboot();
  stoss.run(3 * MINUTE);
  CHECK_MODE(stoss, STOSS);
  CHECK(!stoss.master().state().direction_in);  // still the second, inverted burst
  CHECK(difference(stoss) <= 3 * SECOND);
}

SIM_TEST(outage_master_without_an_answer_leads_with_its_own_state) {
  Room r(2);
  r.master()->select_mode(MODES[WRG]);
  r.run(5 * SECOND);
  r.link(r.master(), r.slave(), false);
  r.slave()->select_mode(MODES[STOSS]);
  r.master().reboot();
  r.run(30 * SECOND);
  r.link(r.master(), r.slave(), true);
  r.run(3 * MINUTE);
  CHECK_MODE(r, WRG);
}

SIM_TEST(outage_power_failure_of_the_whole_room) {
  for (int mode : {AUTO, WRG, VENT, STOSS, AUS}) {
    Room r(3);
    r.master()->select_mode(MODES[mode]);
    r.run(5 * SECOND);
    for (auto &n : r.nodes) n->power_off();
    r.run(MINUTE);
    for (auto &n : r.nodes) n->power_on();
    r.run(2 * MINUTE);
    CHECK_MODE(r, mode);
  }
}

SIM_TEST(uptime_millis_overflow_of_one_unit) {
  World w;
  Node &a = w.add(1, true), &b = w.add(2, false);
  a.power_on();
  b.power_on(static_cast<uint32_t>(-static_cast<int64_t>(5 * MINUTE)));  // wraps after 5 min (49.7 days)
  w.run(MINUTE);
  a->set_number("vent_timer", 20);
  a->select_mode(MODES[VENT]);
  w.run(10 * MINUTE);
  CHECK_EQ(b.state().mode_index, int(VENT));
  CHECK_EQ(b.state().peers, 1u);
  w.run(11 * MINUTE);
  CHECK_EQ(b.state().mode_index, int(AUTO));
  b->select_mode(MODES[STOSS]);
  w.run(2 * SECOND);
  CHECK_EQ(a.state().mode_index, int(STOSS));
}

// === Window guard, vacation ==================================================

SIM_TEST(window_open_at_one_unit_stops_the_room) {
  Room r(3);
  r.master()->select_mode(MODES[WRG]);
  r.run(20 * SECOND);
  r.slave()->push_window(true);
  r.run(2 * SECOND);
  for (auto &n : r.nodes) CHECK(!n->state().window_paused);  // 5 s delay
  r.run(10 * SECOND);
  for (auto &n : r.nodes) {
    CHECK(n->state().window_paused);
    CHECK(!n->state().fan_on);
  }
  r.slave()->push_window(false);
  r.run(5 * SECOND);
  for (auto &n : r.nodes) CHECK(!n->state().window_paused);
}

SIM_TEST(window_open_state_never_blocks_forever) {
  Room r(2);
  r.slave()->push_window(true);
  r.run(MINUTE);
  CHECK(r.master().state().window_paused);
  r.slave().power_off();  // the only unit that knew about the window is gone
  r.run(6 * MINUTE);
  CHECK(!r.master().state().window_paused);
}

SIM_TEST(vacation_room_returns_to_the_state_before) {
  Room r(3);
  r.master()->select_mode(MODES[WRG]);
  r.master()->set_number("fan_intensity_display", 6);
  r.run(5 * SECOND);
  for (auto &n : r.nodes) (*n)->set_vacation(true);  // HA tells every unit
  r.run(30 * SECOND);
  CHECK_MODE(r, STOSS);
  CHECK_LEVEL(r, 1);
  r.slave().reboot();
  r.run(MINUTE);
  for (auto &n : r.nodes) (*n)->set_vacation(false);
  r.run(MINUTE);
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 6);
}

/// Vacation starts, the master dies, the slaves get "vacation over" from HA.
static void vacation_without_master(uint64_t between_slaves) {
  Room r(3);
  r.master()->select_mode(MODES[WRG]);
  r.master()->set_number("fan_intensity_display", 6);
  r.run(5 * SECOND);
  for (auto &n : r.nodes) (*n)->set_vacation(true);
  r.run(MINUTE);
  r.master().power_off();
  r.run(20 * MINUTE);
  r.slave(0)->set_vacation(false);
  r.run(between_slaves);
  r.slave(1)->set_vacation(false);
  r.run(MINUTE);
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 6);
}

SIM_TEST(vacation_ends_after_the_master_failed) { vacation_without_master(5 * SECOND); }

SIM_TEST(vacation_ends_after_the_master_failed_same_moment) {
  vacation_without_master(0);
}

/// Home Assistant reports the helper to a unit that just booted once its API connects.
static void boot_with_helper(Room &r, Node &n, bool on, uint64_t api_delay = 4 * SECOND) {
  n.power_on();
  r.run(api_delay);
  n->set_vacation(on);
}

/// Room in Wärmerückgewinnung, level 6, then in vacation mode (Stoßlüftung, level 1).
static void start_vacation(Room &r) {
  for (auto &n : r.nodes) (*n)->set_vacation(false);
  r.master()->select_mode(MODES[WRG]);
  r.master()->set_number("fan_intensity_display", 6);
  r.run(5 * SECOND);
  for (auto &n : r.nodes) (*n)->set_vacation(true);
  r.run(2 * MINUTE);
  CHECK_MODE(r, STOSS);
  CHECK_LEVEL(r, 1);
}

static void check_no_vacation(Room &r) {
  for (auto &n : r.nodes) if (n->powered()) CHECK_EQ(n->state().vacation_state, 0);
}

SIM_TEST(vacation_ends_while_a_single_unit_is_off) {
  for (const uint64_t api_delay : {SECOND, 4 * SECOND, 40 * SECOND}) {
    Room r(1);
    start_vacation(r);
    r.master().power_off();
    r.run(HOUR);
    boot_with_helper(r, r.master(), false, api_delay);
    r.run(30 * SECOND);
    CHECK_MODE(r, WRG);
    CHECK_LEVEL(r, 6);
    check_no_vacation(r);
  }
}

SIM_TEST(vacation_ends_while_the_whole_room_is_off) {
  Room r(3);
  start_vacation(r);
  for (auto &n : r.nodes) n->power_off();
  r.run(HOUR);
  for (auto &n : r.nodes) n->power_on();
  r.run(4 * SECOND);
  for (auto &n : r.nodes) (*n)->set_vacation(false);
  r.run(MINUTE);
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 6);
  check_no_vacation(r);
}

SIM_TEST(vacation_ends_during_a_short_master_outage) {
  Room r(3);
  start_vacation(r);
  r.master().power_off();
  r.run(5 * MINUTE);  // the slaves still wait for the master
  r.slave(0)->set_vacation(false);
  r.slave(1)->set_vacation(false);
  r.run(MINUTE);
  boot_with_helper(r, r.master(), false);
  r.run(MINUTE);
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 6);
  check_no_vacation(r);
}

SIM_TEST(vacation_returning_master_keeps_what_the_room_does_now) {
  Room r(3);
  start_vacation(r);
  r.master().power_off();
  r.run(20 * MINUTE);
  r.slave(0)->set_vacation(false);  // the slaves restore the room
  r.slave(1)->set_vacation(false);
  r.run(MINUTE);
  CHECK_MODE(r, WRG);
  r.slave()->select_mode(MODES[AUTO]);
  r.run(MINUTE);
  boot_with_helper(r, r.master(), false);
  r.run(2 * MINUTE);
  CHECK_MODE(r, AUTO);
  check_no_vacation(r);
}

SIM_TEST(vacation_returning_slave_keeps_what_the_room_does_now) {
  for (const uint64_t api_delay : {SECOND, 4 * SECOND, 40 * SECOND}) {
    Room r(3);
    start_vacation(r);
    r.slave().power_off();
    r.run(MINUTE);
    r.master()->set_vacation(false);
    r.slave(1)->set_vacation(false);
    r.run(MINUTE);
    r.master()->select_mode(MODES[AUTO]);
    r.run(MINUTE);
    boot_with_helper(r, r.slave(), false, api_delay);
    r.run(2 * MINUTE);
    CHECK_MODE(r, AUTO);
    check_no_vacation(r);
  }
}

SIM_TEST(vacation_starts_while_a_single_unit_is_off) {
  Room r(1);
  r.master()->set_vacation(false);
  r.master()->select_mode(MODES[WRG]);
  r.master()->set_number("fan_intensity_display", 6);
  r.run(2 * MINUTE);
  r.master().power_off();
  r.run(HOUR);
  boot_with_helper(r, r.master(), true);
  r.run(30 * SECOND);
  CHECK_MODE(r, STOSS);
  CHECK_LEVEL(r, 1);
  r.master()->set_vacation(false);
  r.run(5 * SECOND);
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 6);
}

/// The vacation starts during a master outage; the master must not save the vacation state as "before".
static void vacation_starts_without_master(uint64_t outage) {
  Room r(3);
  for (auto &n : r.nodes) (*n)->set_vacation(false);
  r.master()->select_mode(MODES[WRG]);
  r.master()->set_number("fan_intensity_display", 6);
  r.run(2 * MINUTE);
  r.master().power_off();
  r.run(outage);
  r.slave(0)->set_vacation(true);
  r.slave(1)->set_vacation(true);
  r.run(2 * MINUTE);
  boot_with_helper(r, r.master(), true);
  r.run(2 * MINUTE);
  CHECK_MODE(r, STOSS);
  CHECK_LEVEL(r, 1);
  for (auto &n : r.nodes) (*n)->set_vacation(false);
  r.run(MINUTE);
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 6);
  check_no_vacation(r);
}

SIM_TEST(vacation_starts_during_a_short_master_outage) { vacation_starts_without_master(MINUTE); }

SIM_TEST(vacation_starts_during_a_long_master_outage) { vacation_starts_without_master(20 * MINUTE); }

SIM_TEST(vacation_reboot_during_the_vacation_changes_nothing) {
  Room r(2);
  start_vacation(r);
  r.master().power_off();
  boot_with_helper(r, r.master(), true);
  r.run(MINUTE);
  CHECK_MODE(r, STOSS);
  for (auto &n : r.nodes) (*n)->set_vacation(false);
  r.run(MINUTE);
  CHECK_MODE(r, WRG);
  CHECK_LEVEL(r, 6);
}

// === Forged and damaged frames ===============================================

SIM_TEST(attack_unauthenticated_frames_change_nothing) {
  Room r(2);
  r.slave()->select_mode(MODES[WRG]);
  r.run(5 * SECOND);
  Forger f;
  auto pkt = packet_of(r.master()->build_packet(esphome::MSG_STATE));
  pkt.current_mode = esphome::MODE_OFF;
  pkt.current_mode_index = AUS;
  const auto *raw = reinterpret_cast<const uint8_t *>(&pkt);
  r.slave()->receive(f.mac, Bytes(raw, raw + sizeof(pkt)), false);  // no trailer
  Bytes sealed = f.seal(pkt);
  r.slave()->receive(r.master().mac(), sealed, false);  // sealed for another sender MAC
  for (size_t i = 0; i < sealed.size(); i += 7) {       // any flipped bit
    Bytes damaged = f.seal(pkt);
    damaged[i] ^= 0x10;
    r.slave()->receive(f.mac, damaged, false);
    r.run(50);
  }
  f.key[0] ^= 1;
  r.slave()->receive(f.mac, f.seal(pkt), false);
  r.run(5 * SECOND);
  CHECK_MODE(r, WRG);
  CHECK_EQ(r.slave().state().peers, 1u);
}

SIM_TEST(attack_replayed_mode_change_is_ignored) {
  Room r(2);
  const size_t before = r.sniffed.size();
  r.master()->select_mode(MODES[AUS]);
  r.run(2 * SECOND);
  const std::vector<Frame> recorded(r.sniffed.begin() + static_cast<std::ptrdiff_t>(before), r.sniffed.end());
  CHECK(!recorded.empty());
  r.master()->select_mode(MODES[WRG]);
  r.run(MINUTE);
  r.master().power_off();  // the guard forgets a sender after 15 min of silence at the earliest
  for (int minute = 0; minute < 14; minute++) {
    for (const Frame &f : recorded) {
      if (f.src == r.master().mac()) r.slave()->receive(f.src, f.data, false);
      r.run(100);
    }
    r.run(MINUTE - 1 * SECOND);
  }
  CHECK_EQ(r.slave().state().mode_index, int(WRG));
}

SIM_TEST(attack_out_of_range_values_of_a_valid_sender) {
  Room r(2);
  r.slave()->select_mode(MODES[WRG]);
  r.run(2 * SECOND);
  Forger f;
  const auto good = packet_of(r.master()->build_packet(esphome::MSG_STATE));
  auto send = [&](const std::function<void(esphome::VentilationPacket &)> &change) {
    auto p = good;
    change(p);
    r.slave()->receive(f.mac, f.seal(p), false);
    r.run(100);
  };
  // Rejected as a whole
  send([](auto &p) { p.current_mode_index = 5; });
  send([](auto &p) { p.current_mode = 4; });
  send([](auto &p) { p.fan_intensity = 11; });
  send([](auto &p) { p.sync_interval_min = 0; });
  send([](auto &p) { p.vent_timer_min = 1441; });
  send([](auto &p) { p.protocol_version = 15; });
  send([](auto &p) { p.magic_header = 0; });
  send([](auto &p) { p.vacation_preset_level = 0; });
  CHECK_EQ(r.slave().state().peers, 1u);
  // Accepted, but never outside the slider range
  send([](auto &p) { p.auto_co2_threshold_val = 5000; p.auto_humidity_threshold_val = 5; p.auto_presence_val = 100;
                     p.hvac_co2_threshold = 0; p.max_led_brightness = NAN; p.auto_override_duration_min = 1; });
  send([](auto &p) { p.max_led_brightness = INFINITY; p.sync_interval_min = 1440; });
  CHECK_EQ(r.slave()->global("auto_co2_threshold"), 1000);
  CHECK_EQ(r.slave()->global("auto_humidity_threshold"), 60);
  CHECK_EQ(r.slave()->global("auto_presence_slider"), 0);
  CHECK_EQ(r.slave()->global("hvac_co2_threshold"), 1200);
  CHECK_EQ(r.slave()->global("auto_override_duration"), 60);
  CHECK_EQ(r.slave()->global("led_percent"), 80);
  CHECK(r.slave()->global("sync_interval") <= 5);
}

SIM_TEST(attack_random_frames_and_flood) {
  Room r(2);
  r.slave()->select_mode(MODES[WRG]);
  r.run(2 * SECOND);
  Forger f;
  const Bytes good = r.master()->build_packet(esphome::MSG_STATE);
  for (int i = 0; i < 4000; i++) {
    Bytes b(r.rng() % 251);
    for (auto &c : b) c = static_cast<uint8_t>(r.rng());
    if (i % 4 == 1) b = f.seal(b.size() > 230 ? Bytes(b.begin(), b.begin() + 200) : b);  // valid tag, random content
    if (i % 4 == 2) b = f.seal(Bytes{'R', 'O', 'O', 'M', '_', 'D', 'I', 'S', 'C', ':', uint8_t(r.rng()), ':', uint8_t(r.rng())});
    r.slave()->receive(f.mac, b, i % 2 == 0);
    if (i % 100 == 0) r.run(50);  // far more than the 32 queue slots in between
  }
  r.run(5 * SECOND);
  CHECK_MODE(r, WRG);
  r.master()->select_mode(MODES[VENT]);
  r.run(2 * SECOND);
  CHECK_MODE(r, VENT);
}
