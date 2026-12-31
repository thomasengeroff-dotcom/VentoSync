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
// File:        ha_fan_helpers.h
// Description: Home Assistant fan entity integration helpers.
//              Manages the bidirectional state sync between the VentoSync
//              system and the HA fan entity (used by ventosync-card).
//              Implements a feedback-loop guard to prevent infinite
//              re-triggering between card input and system state sync.
// Author:      Thomas Engeroff
// Created:     2026-05-16
// Modified:    2026-12-31
//
// Dependencies: globals.h (MODE_NAMES, MODE_NAME_OFF, MODE_NAME_AUTO,
//                           ventilation_enabled, last_active_mode_index,
//                           current_mode_index, fan_intensity_level)
//               automation_helpers.h (set_operating_mode_select,
//                                     set_fan_intensity_slider)
//               ha_fan_entity.yaml (ventosync_hrv_fan, ha_fan_syncing)
// ==========================================================================

#pragma once

#include "esphome.h"
#include <algorithm>  // std::clamp

// ---------------------------------------------------------
// CONSTANTS
// ---------------------------------------------------------

namespace ventosync {
namespace ha_fan {

/// Mode index that represents "Aus" (Off).
static constexpr int MODE_INDEX_OFF = 4;

/// Maximum number of active preset modes (0–3, excluding "Aus").
static constexpr int MODE_INDEX_MAX_ACTIVE = 3;

}  // namespace ha_fan
}  // namespace ventosync

// ---------------------------------------------------------
// GUARD MANAGEMENT
// ---------------------------------------------------------

/**
 * @brief True while ha_fan_sync_state() writes the system state to the entity.
 *
 * FanCall::perform() publishes the state and runs the on_* triggers
 * synchronously (ESPHome fan/automation.h), so the flag only covers that
 * call. Any other trigger is user input and must never be dropped.
 */
inline bool ha_fan_guard_active() {
    return id(ha_fan_syncing);
}

// ---------------------------------------------------------
// CARD → SYSTEM: Input Handlers
// ---------------------------------------------------------

/**
 * @brief Handles speed changes from the ventosync-card circular slider.
 *
 * @param speed  Speed value from ESPHome (1–10 for speed_count: 10,
 *               0 = turn off via HA service call with percentage: 0)
 */
inline void ha_fan_on_speed_set(int speed) {
    if (ha_fan_guard_active()) return;

    // Speed 0 = turn off (handles HA service calls that send
    // percentage: 0 instead of fan.turn_off)
    if (speed <= 0) {
        set_operating_mode_select(MODE_NAME_OFF);
        ESP_LOGI("ha_fan", "Speed 0 received → turning off");
        return;
    }

    const int step = std::clamp(speed, 1, 10);
    // In Smart-Automatik this starts the room-wide level override
    set_fan_intensity_user(static_cast<float>(step));
    ESP_LOGI("ha_fan", "Card set intensity to step %d", step);
}

/**
 * @brief Handles preset mode changes from the ventosync-card.
 *
 * @param preset  Preset mode string from ESPHome (StringRef)
 */
inline void ha_fan_on_preset_set(const std::string &preset) {
    // Setting a speed clears the preset (FanCall): not a mode choice.
    if (ha_fan_guard_active() || preset.empty()) return;

    set_operating_mode_select(preset);
    ESP_LOGI("ha_fan", "Card set mode: %s", preset.c_str());
}

/**
 * @brief Handles turn-on from the ventosync-card or HA service call.
 *
 * Resumes the last active (non-"Aus") mode — the same one the Power button
 * restores. Switching on is room-wide like every mode change.
 */
inline void ha_fan_on_turn_on() {
    if (ha_fan_guard_active()) return;

    int idx = id(last_active_mode_index);
    if (idx < 0 || idx >= MODE_INDEX_AUS) idx = 0;  // Smart-Automatik
    const std::string target_mode = MODE_NAMES[idx];

    set_operating_mode_select(target_mode);
    ESP_LOGI("ha_fan", "Turned ON → mode: %s", target_mode.c_str());
}

/**
 * @brief Handles turn-off from the ventosync-card or HA service call.
 */
inline void ha_fan_on_turn_off() {
    if (ha_fan_guard_active()) return;

    set_operating_mode_select(MODE_NAME_OFF);
    ESP_LOGI("ha_fan", "Turned OFF");
}

// ---------------------------------------------------------
// SYSTEM → CARD: State Sync Engine
// ---------------------------------------------------------

/**
 * @brief Synchronizes the current system state to the HA fan entity.
 *
 * Called every 3s from the sync interval. Reads the actual system state
 * (mode, intensity, on/off) and publishes it to the fan entity so the
 * ventosync-card stays in sync.
 *
 * Reads the system state, detects changes and applies them via
 * fan.make_call() under the guard.
 *
 * The guard prevents the feedback loop:
 *   sync → call.perform() → on_speed_set fires → set_intensity
 *   → intensity changes → next sync detects change → loop forever
 *
 * The guard is set around call.perform() only: the callbacks run inside it.
 *
 * Speed and preset need separate calls: FanCall drops the preset of a call
 * that sets a speed, and a speed clears the active preset. Off carries the
 * speed as well — it clears the preset, and a later turn-on without a known
 * speed would jump to 100 %.
 */
inline void ha_fan_sync_state() {
    using namespace ventosync::ha_fan;

    // ── Phase 1: Read current system state ──
    bool sys_on = id(ventilation_enabled);
    const int mode_idx = id(current_mode_index);

    // Mode index 4 = "Aus" → system is logically off
    if (mode_idx == MODE_INDEX_OFF) {
        sys_on = false;
    }

    const int intensity = std::clamp(
        static_cast<int>(id(fan_intensity_level)), 1, 10);

    // Map mode index → preset name (only for active modes 0–3)
    const char *target_preset = nullptr;
    if (sys_on && mode_idx >= 0 && mode_idx <= MODE_INDEX_MAX_ACTIVE) {
        target_preset = MODE_NAMES[mode_idx];
    }

    // ── Phase 2: Detect changes and apply them under the guard ──
    auto &fan = id(ventosync_hrv_fan);

    bool changed = false;
    id(ha_fan_syncing) = true;
    if (fan.state != sys_on || fan.speed != intensity || (!sys_on && fan.has_preset_mode())) {
        auto call = fan.make_call();
        call.set_state(sys_on);
        call.set_speed(intensity);
        call.perform();
        changed = true;
    }
    if (target_preset != nullptr &&
        !(fan.has_preset_mode() && fan.get_preset_mode().str() == target_preset)) {
        auto call = fan.make_call();
        call.set_preset_mode(target_preset);
        call.perform();
        changed = true;
    }
    id(ha_fan_syncing) = false;
    if (!changed) return;

    ESP_LOGD("ha_fan", "Synced → on:%s speed:%d preset:%s",
             sys_on ? "yes" : "no",
             intensity,
             target_preset ? target_preset : "n/a");
}
