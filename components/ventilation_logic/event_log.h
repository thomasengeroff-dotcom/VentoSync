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
// File:        event_log.h
// Description: Dashboard event log: the last changes of mode, reason, window,
//              vacation, filter alarm, Wi-Fi and the other devices of the
//              room in a RAM ring buffer, serialized for GET /log. No ESPHome
//              dependencies — unit-tested.
// Author:      Thomas Engeroff
// Created:     2026-12-27
// Modified:    2026-12-27
// ==========================================================================
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>

#include "auto_status.h"

/// @file event_log.h
/// @brief Device-side event log of the web dashboard (wrg_dashboard).
namespace ventosync {
namespace events {

/// Events kept (oldest dropped). RAM only: no flash wear, starts over after a reboot.
constexpr size_t CAPACITY = 100;
/// Time a change must persist before it is logged (mode button clicked through, contact bouncing).
constexpr uint32_t DEBOUNCE_S = 5;
/// Same for the Wi-Fi connection: short reconnects are normal.
constexpr uint32_t WIFI_DEBOUNCE_S = 30;

/// What happened; `Event::value` depends on it.
enum class Kind : uint8_t {
  BOOT,      ///< Device started (the reason of the restart is in /state sys).
  MODE,      ///< Mode index 0–4 (MODE_NAMES).
  REASON,    ///< auto_status::Reason of the automatic, with level and measured value.
  WINDOW,    ///< 1 = window open, 0 = closed.
  VACATION,  ///< 1 = started, 0 = ended.
  FILTER,    ///< 1 = filter change due, 0 = confirmed.
  WIFI,      ///< 1 = connected again, 0 = lost.
  PEER,      ///< Device ID of the room: positive = reachable, negative = no data any more.
  FAN,       ///< 1 = fan stands still or is too slow, 0 = runs again (fan_monitor.h).
  SENSOR,    ///< Sensor of this device: positive = failed, negative = works again; 1 = CO2 / VOC, 2 = temperature / humidity.
  HUMIDITY,  ///< 1 = humidity warning started, 0 = ended (humidity_alarm.h).
};

/// JSON key per kind (order of Kind).
constexpr std::array<const char *, 11> KIND_KEYS = {
    {"boot", "mode", "reason", "window", "vacation", "filter", "wifi", "peer", "fan", "sensor", "humid"}};

/// Measured value of an event that has none.
constexpr int16_t NO_VALUE = INT16_MIN;

struct Event {
  uint32_t t_s = 0;  ///< Uptime in seconds.
  Kind kind = Kind::BOOT;
  uint8_t level = 0;  ///< Fan level (REASON only).
  int16_t value = 0;
  int16_t measured = NO_VALUE;  ///< ppm or % (REASON only).
};

/// Ring buffer of the last events.
class Log {
 public:
  void add(const Event &e) {
    ring_[head_] = e;
    head_ = (head_ + 1) % CAPACITY;
    if (count_ < CAPACITY) count_++;
    total_++;
  }
  size_t size() const { return count_; }
  /// Events since boot; the page re-reads the log when it changes.
  uint32_t total() const { return total_; }
  /// Event i, 0 = oldest.
  const Event &at(size_t i) const { return ring_[(head_ + CAPACITY - count_ + i) % CAPACITY]; }

  /**
   * @brief   Appends the log as JSON to `out` (GET /log).
   * @details {"now_s":7200,"total":2,"events":[{"t":0,"k":"boot","v":0},
   *          {"t":95,"k":"reason","v":"co2","l":5,"m":1150}]} — oldest first,
   *          t = uptime in seconds, so an event happened now_s − t seconds ago.
   */
  void append_json(std::string &out, uint32_t now_s) const {
    char buf[96];
    out.reserve(out.size() + 64 + count_ * 56);
    std::snprintf(buf, sizeof(buf), "{\"now_s\":%u,\"total\":%u,\"events\":[", static_cast<unsigned>(now_s),
                  static_cast<unsigned>(total_));
    out += buf;
    for (size_t i = 0; i < count_; i++) {
      const Event &e = at(i);
      std::snprintf(buf, sizeof(buf), "%s{\"t\":%u,\"k\":\"%s\",\"v\":", i > 0 ? "," : "",
                    static_cast<unsigned>(e.t_s), KIND_KEYS[static_cast<size_t>(e.kind)]);
      out += buf;
      if (e.kind == Kind::REASON) {
        std::snprintf(buf, sizeof(buf), "\"%s\",\"l\":%u",
                      auto_status::reason_key(static_cast<auto_status::Reason>(e.value)),
                      static_cast<unsigned>(e.level));
        out += buf;
        if (e.measured != NO_VALUE) {
          std::snprintf(buf, sizeof(buf), ",\"m\":%d", static_cast<int>(e.measured));
          out += buf;
        }
      } else {
        std::snprintf(buf, sizeof(buf), "%d", static_cast<int>(e.value));
        out += buf;
      }
      out += '}';
    }
    out += "]}";
  }

 private:
  std::array<Event, CAPACITY> ring_{};
  size_t head_ = 0;
  size_t count_ = 0;
  uint32_t total_ = 0;
};

/// Reason of a key ("Automatik-Grund"), -1 for an unknown or empty one.
inline int reason_from_key(const std::string &key) {
  for (int r = 0; r <= static_cast<int>(auto_status::Reason::BASE); r++) {
    if (key == auto_status::reason_key(static_cast<auto_status::Reason>(r))) return r;
  }
  return -1;
}

/// Reasons that another event already tells (mode, window, vacation).
inline bool is_covered_by_other_event(auto_status::Reason r) {
  using auto_status::Reason;
  return r == Reason::OFF || r == Reason::MANUAL || r == Reason::WINDOW || r == Reason::VACATION;
}

/// Current state, compared with the last one by the Watcher. -1 = unknown.
struct Inputs {
  int mode = -1;
  int reason = -1;  ///< auto_status::Reason
  int window = -1;
  int vacation = -1;
  int filter = -1;
  int wifi = -1;
  int fan = -1;  ///< Fan fault
  int air_sensor = -1, climate_sensor = -1;  ///< Sensor failures
  int humid = -1;  ///< Humidity warning
  uint32_t peers = 0;  ///< Bit n = device ID n of the room sends (IDs 1–31).
  int level = 0;
  float co2 = NAN;       ///< Room value of the automatic in ppm.
  float humidity = NAN;  ///< Room value of the automatic in %.
};

/**
 * @brief   Turns state changes into log entries, fed about once per second.
 * @details The state found after the boot is taken over silently, only the
 *          devices of the room are reported when they are heard first.
 */
class Watcher {
 public:
  void update(const Inputs &in, uint32_t now_s, Log &log) {
    if (!booted_) {
      booted_ = true;
      log.add({0, Kind::BOOT, 0, 0, NO_VALUE});
    }
    simple_(mode_, in.mode, DEBOUNCE_S, Kind::MODE, now_s, log);
    simple_(window_, in.window, DEBOUNCE_S, Kind::WINDOW, now_s, log);
    simple_(vacation_, in.vacation, DEBOUNCE_S, Kind::VACATION, now_s, log);
    simple_(filter_, in.filter, DEBOUNCE_S, Kind::FILTER, now_s, log);
    simple_(wifi_, in.wifi, WIFI_DEBOUNCE_S, Kind::WIFI, now_s, log);
    simple_(fan_, in.fan, DEBOUNCE_S, Kind::FAN, now_s, log);
    simple_(humid_, in.humid, DEBOUNCE_S, Kind::HUMIDITY, now_s, log);
    sensor_(air_sensor_, in.air_sensor, 1, now_s, log);
    sensor_(climate_sensor_, in.climate_sensor, 2, now_s, log);
    // As long as the event entity of Home Assistant (ReasonTracker)
    if (reason_.update(in.reason, auto_status::EVENT_DEBOUNCE_MS / 1000u, now_s)) {
      const auto r = static_cast<auto_status::Reason>(in.reason);
      if (!is_covered_by_other_event(r)) {
        log.add({now_s, Kind::REASON, static_cast<uint8_t>(in.level), static_cast<int16_t>(in.reason),
                 measured_(r, in)});
      }
    }
    for (int id = 1; id < 32; id++) {
      const uint32_t bit = 1u << id;
      if (((in.peers ^ peers_) & bit) == 0) continue;
      log.add({now_s, Kind::PEER, 0, static_cast<int16_t>((in.peers & bit) != 0 ? id : -id), NO_VALUE});
    }
    peers_ = in.peers;
  }

 private:
  /// A value that only counts once it persisted; unknown (-1) never does.
  struct Debounced {
    int published = -1, pending = -1;
    uint32_t since_s = 0;
    /// @return true if a new value has to be logged (not the first one).
    bool update(int v, uint32_t debounce_s, uint32_t now_s) {
      if (v < 0) return false;
      if (published < 0) {
        published = pending = v;
        return false;
      }
      if (v != pending) {
        pending = v;
        since_s = now_s;
      }
      if (pending == published || now_s - since_s < debounce_s) return false;
      published = pending;
      return true;
    }
  };
  static void simple_(Debounced &d, int v, uint32_t debounce_s, Kind kind, uint32_t now_s, Log &log) {
    if (d.update(v, debounce_s, now_s)) log.add({now_s, kind, 0, static_cast<int16_t>(v), NO_VALUE});
  }
  static void sensor_(Debounced &d, int v, int16_t id, uint32_t now_s, Log &log) {
    if (d.update(v, DEBOUNCE_S, now_s)) log.add({now_s, Kind::SENSOR, 0, static_cast<int16_t>(v != 0 ? id : -id), NO_VALUE});
  }
  static int16_t measured_(auto_status::Reason r, const Inputs &in) {
    using auto_status::Reason;
    float v = NAN;
    if (r == Reason::HUMIDITY || r == Reason::EMERGENCY_HUMIDITY) {
      v = in.humidity;
    } else if (r != Reason::BASE && r != Reason::NO_DATA && r != Reason::NOX && r != Reason::FROST &&
               r != Reason::OVERRIDE) {
      v = in.co2;
    }
    if (!std::isfinite(v) || v < 0.0f || v > 32767.0f) return NO_VALUE;
    return static_cast<int16_t>(std::lround(v));
  }

  bool booted_ = false;
  Debounced mode_, reason_, window_, vacation_, filter_, wifi_, fan_, humid_, air_sensor_, climate_sensor_;
  uint32_t peers_ = 0;
};

}  // namespace events
}  // namespace ventosync
