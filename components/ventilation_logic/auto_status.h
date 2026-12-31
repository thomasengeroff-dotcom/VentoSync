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
// File:        auto_status.h
// Description: "What is the ventilation doing and why" — reason selection
//              and German status text for Home Assistant. Pure, unit-tested.
// Author:      Thomas Engeroff
// Created:     2026-10-16
// Modified:    2026-12-27
// ==========================================================================
#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

/// @file auto_status.h
/// @brief Status text ("Automatik-Status"), reason key ("Automatik-Grund")
///        and the debounced reason change that fires the HA event.

namespace ventosync {
namespace auto_status {

/// Reason for the current fan level, highest priority first.
enum class Reason : uint8_t {
  OFF,                ///< Mode "Aus".
  VACATION,           ///< Vacation mode.
  WINDOW,             ///< Paused by the window guard.
  FROST,              ///< Frost protection swaps the Durchlüften direction or shortens the Stoßlüftung.
  MANUAL,             ///< Manual mode (Wärmerückgewinnung / Durchlüften / Stoßlüftung).
  NOX,                ///< NOx boost (gas hob, fireplace).
  CO2_BOOST,          ///< CO2 intensive ventilation (one-way instead of heat recovery).
  EMERGENCY_CO2,      ///< CO2 emergency (Smart Climate Control or override guard).
  EMERGENCY_HUMIDITY, ///< Mold guard (Smart Climate Control).
  OVERRIDE,           ///< User level override (Level button, HA slider).
  NO_DATA,            ///< Own air quality sensor failed and no room value, or no demand data.
  CO2,                ///< CO2 above the setpoint.
  HUMIDITY,           ///< Humidity above the setpoint.
  BASE,               ///< Base ventilation, no demand.
};

/// Stable key of a reason — the "Automatik-Grund" text sensor and the HA
/// event types (event entity "Lüftung Ereignis") use exactly these strings.
inline const char *reason_key(Reason r) {
  switch (r) {
    case Reason::OFF:                return "aus";
    case Reason::VACATION:           return "urlaub";
    case Reason::WINDOW:             return "fenster";
    case Reason::FROST:              return "frostschutz";
    case Reason::MANUAL:             return "manuell";
    case Reason::NOX:                return "nox";
    case Reason::CO2_BOOST:          return "co2_intensivlueftung";
    case Reason::EMERGENCY_CO2:      return "co2_notfall";
    case Reason::EMERGENCY_HUMIDITY: return "schimmelschutz";
    case Reason::OVERRIDE:           return "uebersteuerung";
    case Reason::NO_DATA:            return "keine_daten";
    case Reason::CO2:                return "co2";
    case Reason::HUMIDITY:           return "feuchte";
    case Reason::BASE:               return "grundlueftung";
  }
  return "grundlueftung";
}

/// Demand below which the automatic counts as "no demand" (matches the CO2
/// PID grab threshold in auto_mode.h).
constexpr float DEMAND_EPSILON = 0.01f;

/// Snapshot of everything the status needs (filled by auto_mode.h).
struct Inputs {
  bool mode_off = false;
  bool vacation = false;
  bool window_paused = false;
  bool auto_mode = false;
  const char *mode_label = "";   ///< German mode name (manual modes).
  int level = 0;                 ///< Current fan level 1–10.
  int frost_vent_swap_min = 0;         ///< Frost protection swaps the Durchlüften direction every … min (0 = no).
  bool frost_stoss_shortened = false;  ///< Frost protection shortens the Stoßlüftung.
  float frost_t_out = NAN;             ///< Outdoor temperature for the text.
  bool summer_cooling = false;   ///< Smart-Automatik runs the summer bypass.

  bool nox_active = false;       ///< Room-wide NOx boost.
  float nox_index = NAN;         ///< Own NOx index (NaN on devices without SGP41).
  bool nox_from_peer = false;    ///< Boost reported by another device of the room.
  bool nox_strong = false;       ///< Strong event — lifts the AC cap.

  bool co2_boost = false;        ///< Room-wide CO2 intensive ventilation.
  int co2_boost_target = 0;      ///< Its target value (ppm).

  bool emergency_co2 = false;
  bool emergency_humidity = false;
  bool override_active = false;
  int override_remaining_min = 0;

  float demand = NAN;            ///< Combined room demand 0–1 (NaN = no data).
  /// Name of this device's failed air quality sensor ("CO2-Sensor" /
  /// "VOC-Sensor"), nullptr = working or no sensor board (see SensorFault).
  const char *failed_sensor = nullptr;
  bool co2_controlling = false;  ///< CO2 holds priority (PID hysteresis).
  float room_co2 = NAN;          ///< Room-wide max CO2 (ppm, may be a VOC equivalent).
  float co2_setpoint = NAN;
  float room_rh = NAN;           ///< Room-wide max humidity (%).
  float rh_setpoint = NAN;

  bool ac_cap = false;           ///< Smart Climate Control caps the level.
  int ac_max_level = 0;
  int night_max_level = 0;       ///< "Nachtbetrieb" limits the level, 0 = not night.
  bool night_lifted = false;     ///< Very high CO2 lifts that limit.
};

struct Status {
  Reason reason = Reason::BASE;
  std::string text;
};

namespace detail {
inline std::string fmt(const char *format, double a = 0, double b = 0) {
  char buf[96];
  std::snprintf(buf, sizeof(buf), format, a, b);
  return std::string(buf);
}
}  // namespace detail

/// @brief Picks the reason (priority order of `Reason`).
inline Reason select_reason(const Inputs &in) {
  if (in.mode_off) return Reason::OFF;
  const bool frost = !in.auto_mode && (in.frost_vent_swap_min > 0 || in.frost_stoss_shortened);
  // The vacation preset may be a one-way mode: its frost notice must not be hidden.
  if (in.vacation && !(frost && !in.window_paused)) return Reason::VACATION;
  if (in.window_paused) return Reason::WINDOW;
  if (!in.auto_mode) return frost ? Reason::FROST : Reason::MANUAL;
  if (in.nox_active) return Reason::NOX;
  if (in.co2_boost) return Reason::CO2_BOOST;
  if (in.emergency_co2) return Reason::EMERGENCY_CO2;
  if (in.emergency_humidity) return Reason::EMERGENCY_HUMIDITY;
  if (in.override_active) return Reason::OVERRIDE;
  if (std::isnan(in.demand)) return Reason::NO_DATA;
  if (in.demand < DEMAND_EPSILON) {
    // A failed sensor reads as "no demand" (the PID outputs 0 without a value).
    // Another device's CO2 value keeps the room regulated: regular reason.
    return in.failed_sensor != nullptr && std::isnan(in.room_co2) ? Reason::NO_DATA : Reason::BASE;
  }
  const bool co2_high = !std::isnan(in.room_co2) && !std::isnan(in.co2_setpoint) &&
                        in.room_co2 >= in.co2_setpoint;
  if (in.co2_controlling || co2_high) return Reason::CO2;
  const bool rh_high = !std::isnan(in.room_rh) && !std::isnan(in.rh_setpoint) && in.room_rh >= in.rh_setpoint;
  if (rh_high) return Reason::HUMIDITY;
  // Demand from a peer whose sensors this device does not see in detail.
  return std::isnan(in.room_co2) && !std::isnan(in.room_rh) ? Reason::HUMIDITY : Reason::CO2;
}

/**
 * @brief   German status text, e.g. "CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5".
 * @details Kept well below the 255-character limit of HA text states.
 */
inline Status describe(const Inputs &in) {
  Status s;
  s.reason = select_reason(in);
  const std::string level = " → Stufe " + std::to_string(in.level);
  std::string text;
  switch (s.reason) {
    case Reason::OFF:
      text = "Aus";
      break;
    case Reason::VACATION:
      text = "Urlaubsmodus" + level;
      break;
    case Reason::WINDOW:
      text = "Pausiert: Fenster offen";
      break;
    case Reason::FROST:
      text = "Frostschutz";
      if (!std::isnan(in.frost_t_out)) {
        std::string t = detail::fmt("%.1f", in.frost_t_out);
        t.replace(t.find('.'), 1, ",");
        text += " (" + t + " °C außen)";
      }
      text += in.frost_vent_swap_min > 0
                  ? ": Durchlüften wechselt alle " + std::to_string(in.frost_vent_swap_min) + " min die Richtung"
                  : std::string(": Stoßlüftung auf 5 min verkürzt");
      text += level;
      break;
    case Reason::MANUAL:
      text = std::string("Manuell: ") + in.mode_label + level;
      break;
    case Reason::NOX:
      if (!std::isnan(in.nox_index) && !in.nox_from_peer) {
        text = detail::fmt("NOx-Stoßlüftung: Index %.0f", in.nox_index);
      } else {
        text = "NOx-Stoßlüftung (anderes Gerät im Raum)";
      }
      if (in.nox_strong) text += ", stark";
      text += level;
      break;
    case Reason::CO2_BOOST:
      text = std::isnan(in.room_co2)
                 ? "CO2-Intensivlüftung (Ziel " + std::to_string(in.co2_boost_target) + ")"
                 : detail::fmt("CO2-Intensivlüftung: %.0f ppm (Ziel %.0f)", in.room_co2, in.co2_boost_target);
      text += level;
      if (in.frost_vent_swap_min > 0)
        text += " · Frostschutz: Richtungswechsel alle " + std::to_string(in.frost_vent_swap_min) + " min";
      break;
    case Reason::EMERGENCY_CO2:
      text = std::isnan(in.room_co2) ? std::string("CO2-Notfall")
                                     : detail::fmt("CO2-Notfall: %.0f ppm", in.room_co2);
      text += level;
      break;
    case Reason::EMERGENCY_HUMIDITY:
      text = std::isnan(in.room_rh) ? std::string("Schimmelschutz")
                                    : detail::fmt("Schimmelschutz: %.0f %%", in.room_rh);
      text += level;
      break;
    case Reason::OVERRIDE:
      text = detail::fmt("Übersteuerung: noch %.0f min", in.override_remaining_min) + level;
      break;
    case Reason::NO_DATA:
      text = in.failed_sensor != nullptr
                 ? std::string(in.failed_sensor) + " ausgefallen" + level
                 : "Keine Sensordaten: Stufe " + std::to_string(in.level) + " gehalten";
      break;
    case Reason::CO2:
      text = std::isnan(in.room_co2) ? std::string("CO2 erhöht")
             : std::isnan(in.co2_setpoint)
                 ? detail::fmt("CO2 erhöht: %.0f ppm", in.room_co2)
                 : detail::fmt("CO2 erhöht: %.0f ppm (Soll %.0f)", in.room_co2, in.co2_setpoint);
      text += level;
      break;
    case Reason::HUMIDITY:
      text = std::isnan(in.room_rh) ? std::string("Feuchte erhöht")
             : std::isnan(in.rh_setpoint)
                 ? detail::fmt("Feuchte erhöht: %.0f %%", in.room_rh)
                 : detail::fmt("Feuchte erhöht: %.0f %% (Soll %.0f %%)", in.room_rh, in.rh_setpoint);
      text += level;
      break;
    case Reason::BASE:
      text = "Grundlüftung: kein Bedarf" + level;
      break;
  }
  const bool automatic = s.reason != Reason::OFF && s.reason != Reason::VACATION &&
                         s.reason != Reason::WINDOW && s.reason != Reason::FROST && s.reason != Reason::MANUAL;
  const bool strong_nox = s.reason == Reason::NOX && in.nox_strong;
  const bool ac_cap = automatic && in.ac_cap && !strong_nox && s.reason != Reason::EMERGENCY_CO2 &&
                      s.reason != Reason::EMERGENCY_HUMIDITY;
  // The user's level (override) is not limited at night. Only the lower limit is named.
  const bool night = automatic && in.night_max_level > 0 && !strong_nox && s.reason != Reason::OVERRIDE;
  if (night && in.night_lifted) {
    text += " (Nachtbetrieb ausgesetzt)";
  } else if (night && !(ac_cap && in.ac_max_level <= in.night_max_level)) {
    text += " (Nachtbetrieb: max. Stufe " + std::to_string(in.night_max_level) + ")";
  }
  if (ac_cap && !(night && !in.night_lifted && in.night_max_level < in.ac_max_level)) {
    text += " (Klimaanlage: max. Stufe " + std::to_string(in.ac_max_level) + ")";
  }
  if (automatic && in.summer_cooling) text += " · Sommer-Kühlung";
  s.text = text;
  return s;
}

/// Time without a valid value before a sensor counts as failed. Covers the
/// warm-up after a boot; the drivers' own 2 min stale guard comes on top.
constexpr uint32_t SENSOR_FAULT_DELAY_MS = 5u * 60u * 1000u;

/**
 * @brief   Detects a failed sensor on devices that have a sensor board.
 * @details Only fed by the sensor board packages, so a device without a board
 *          never reports a fault. The delay starts at the first update (boot)
 *          and at every valid value; a valid value clears the fault at once.
 */
class SensorFault {
 public:
  /// @return true while the sensor counts as failed.
  bool update(bool valid, uint32_t now) {
    if (valid || !initialized_) {
      initialized_ = true;
      last_valid_ms_ = now;
      fault_ = false;
    } else if (now - last_valid_ms_ >= SENSOR_FAULT_DELAY_MS) {
      fault_ = true;  // latched, so the millis() wrap cannot clear it
    }
    return fault_;
  }

 private:
  bool initialized_ = false;
  bool fault_ = false;
  uint32_t last_valid_ms_ = 0;
};

/// Time a new reason must persist before the HA event fires.
constexpr uint32_t EVENT_DEBOUNCE_MS = 30u * 1000u;

/**
 * @brief   Debounces reason changes for the HA event entity.
 * @details A short flip (e.g. CO2 hysteresis, a single cycle without data)
 *          does not fire an event; only a reason that persisted
 *          `EVENT_DEBOUNCE_MS` does. The first reason after boot is taken
 *          over silently.
 */
class ReasonTracker {
 public:
  /// @return true if `out` holds a new, stable reason to announce.
  bool update(Reason r, uint32_t now, Reason &out) {
    if (!initialized_) {
      initialized_ = true;
      published_ = pending_ = r;
      since_ms_ = now;
      return false;
    }
    if (r != pending_) {
      pending_ = r;
      since_ms_ = now;
    }
    if (pending_ != published_ && now - since_ms_ >= EVENT_DEBOUNCE_MS) {
      published_ = pending_;
      out = published_;
      return true;
    }
    return false;
  }
  Reason published() const { return published_; }

 private:
  bool initialized_ = false;
  Reason published_ = Reason::BASE;
  Reason pending_ = Reason::BASE;
  uint32_t since_ms_ = 0;
};

}  // namespace auto_status
}  // namespace ventosync
