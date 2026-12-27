// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        room.h
// Description: A room with several paired devices and checks shared by the simulation tests.
// Author:      Thomas Engeroff
// Created:     2026-12-25
// Modified:    2026-12-27
// ==========================================================================
#pragma once

#include "sim.h"
#include "ventilation_group/ventilation_packet.h"
#include "ventilation_logic/room_key.h"

using namespace sim;

inline constexpr const char *MODES[] = {"Smart-Automatik", "Wärmerückgewinnung", "Durchlüften", "Stoßlüftung", "Aus"};
enum { AUTO, WRG, VENT, STOSS, AUS };

/// True if a HA number shows this integer value (false for NaN = no state).
inline bool shows(float state, int value) { return std::abs(state - static_cast<float>(value)) < 0.01f; }

/// Master (ID 1, phase A) + slaves (ID 2…, phase B, A, …), booted and paired.
struct Room : World {
  explicit Room(int devices = 2, uint32_t seed = 1) : World(seed) {
    for (int i = 0; i < devices; i++) add(i + 1, i % 2 == 0);
    for (auto &n : nodes) n->power_on();
    run(20 * SECOND);
    for (auto &n : nodes) CHECK_EQ(n->state().peer_cache, nodes.size() - 1);
  }
  Node &master() { return *nodes[0]; }
  Node &slave(int i = 0) { return *nodes[static_cast<size_t>(i) + 1]; }

  /// All powered units show the same mode everywhere a user can see it.
  std::string mode_mismatch(int mode) {
    for (auto &n : nodes) {
      if (!n->powered()) continue;
      const Snapshot s = n->state();
      // The CO2 intensive ventilation of the automatic runs one-way as well
      const bool one_way = mode == VENT || (mode == AUTO && s.auto_reason == "co2_intensivlueftung");
      if (s.mode_index != mode || s.mode_select != MODES[mode] || s.auto_active != (mode == AUTO) ||
          (mode == AUS) != (s.mode == esphome::MODE_OFF) || one_way != (s.mode == esphome::MODE_VENTILATION) ||
          (mode == STOSS) != (s.mode == esphome::MODE_STOSSLUEFTUNG))
        return "device " + std::to_string(s.device_id) + ": index " + std::to_string(s.mode_index) + ", select '" +
               s.mode_select + "', state machine " + std::to_string(s.mode) + ", expected " + MODES[mode];
    }
    return "";
  }
  std::string level_mismatch(int level) {
    for (auto &n : nodes) {
      if (!n->powered()) continue;
      const Snapshot s = n->state();
      if (s.level != level || s.level_cached != level || !shows(s.level_display, level))
        return "device " + std::to_string(s.device_id) + ": level " + std::to_string(s.level) + ", cached " +
               std::to_string(s.level_cached) + ", shown " + show(s.level_display) + ", expected " + show(level);
    }
    return "";
  }
};

#define CHECK_MODE(room, mode) do { const auto m = (room).mode_mismatch(mode); CHECK_MSG(m.empty(), m); } while (0)
#define CHECK_LEVEL(room, level) do { const auto m = (room).level_mismatch(level); CHECK_MSG(m.empty(), m); } while (0)
