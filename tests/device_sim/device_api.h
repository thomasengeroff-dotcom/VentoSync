// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        device_api.h
// Description: Interface between the test process and one simulated VentoSync device.
// Author:      Thomas Engeroff
// Created:     2026-12-25
// Modified:    2027-01-01
// ==========================================================================
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

/// Every simulated device is one privately loaded copy of the device library, so
/// it owns its `inline` globals and function-local statics like a real ESP32.
/// Test process and device talk only through the two interfaces below.
namespace sim {

using Mac = std::array<uint8_t, 6>;
using Bytes = std::vector<uint8_t>;

/// What the hardware and ESP-IDF provide to the firmware (implemented by the test process).
class Host {
 public:
  virtual ~Host() = default;
  virtual uint32_t millis() = 0;     ///< Device uptime, wraps like the real one.
  virtual uint32_t random() = 0;     ///< Deterministic.
  virtual Mac mac() = 0;
  virtual int reset_reason() = 0;    ///< esp_reset_reason_t
  virtual void restart() = 0;        ///< esp_restart()
  virtual void radio_send(const Mac &dest, const Bytes &frame, std::function<void(int)> ack) = 0;
  virtual bool nvs_load(const std::string &key, Bytes &value) = 0;
  virtual void nvs_save(const std::string &key, const Bytes &value) = 0;
  virtual void log(char level, const char *tag, const std::string &text) = 0;
};

/// One ESPHome device that answers an mDNS search for _esphomelib._tcp.
struct MdnsAnswer {
  std::string host, ip, project = "thomasengeroff.ventosync", version = "1.11.0";
};

/// One front panel LED as the user sees it.
struct Led {
  float brightness = 0;  ///< 0 = off
  std::string effect = "None";
};

/// Observable state of a device: what the user, Home Assistant and the peers see.
struct Snapshot {
  int mode = 0;              ///< esphome::VentilationMode
  int mode_index = 0;        ///< 0 = Smart-Automatik … 4 = Aus
  bool auto_active = false;
  std::string mode_select;   ///< HA select "Lüftermodus"
  int level = 0;             ///< fan_intensity_level (drives the PWM)
  int level_cached = 0;      ///< VentilationController::current_fan_intensity (sent to peers)
  float level_display = NAN;
  bool fan_on = false;
  float pwm = 0.5f;
  bool direction_in = false;
  bool direction_switch = false;
  uint32_t cycle_pos_ms = 0;
  uint32_t cycle_ms = 0;
  uint32_t remaining_ms = 0;
  int override_level = 0;
  uint32_t override_remaining_ms = 0;
  int vacation_state = 0;
  int pre_vacation_mode = 0;
  int pre_vacation_level = 0;
  bool window_paused = false;
  float local_demand = NAN;
  float room_co2 = NAN;
  int device_id = 0, floor_id = 0, room_id = 0;
  size_t peers = 0;          ///< VentilationController::peers (dashboard, fusion)
  size_t peer_cache = 0;     ///< Unicast targets
  std::string peers_nvs;
  std::string auto_reason;   ///< Automatik-Grund
  std::string auto_status;   ///< Automatik-Status
  std::string hvac_status;   ///< Klima-Koordination Status
  std::vector<std::string> events;  ///< Lüftung Ereignis, since boot
  float co2_setpoint = NAN;  ///< Target of the CO2 PID
  float effective_co2 = NAN;
  float temp_out = NAN, temp_in = NAN;  ///< Filtered NTCs
  float efficiency = NAN, energy_wh = NAN, supply_temp = NAN;  ///< Last heat recovery cycle
  float rpm = NAN;           ///< Lüfter Drehzahl
  bool nox_active = false;   ///< This unit's own NOx boost
  bool co2_boost = false;    ///< This unit's own CO2 intensive ventilation
  std::map<std::string, Led> leds;  ///< "power", "master", "wrg", "vent", "l1" ... "l5"
  float pwm_hz = NAN;
  bool external_antenna = false;    ///< PCB v1.0: RF switch on, U.FL selected
  float filter_hours = 0;
  int filter_changed = 0;           ///< Unix time of the last filter change
  bool filter_due = false, filter_soon = false;
  std::vector<std::string> filter_messages;  ///< Push messages of the filter reminder since the boot
  std::string config_summary, phase;
  float mean_efficiency = NAN;      ///< Mean of the last heat recovery phases (WRG Effizienz)
  float outdoor_temp = NAN;         ///< Außentemperatur (reference or corrected NTC)
  std::string outdoor_source;
  int outdoor_share = 0;            ///< Außenfühler Wärmeeinfluss in %
  float ntc_lag_s = NAN;            ///< Learned lag of the indoor NTC
  std::vector<int> peer_ids;
  std::vector<std::string> peer_names;
  bool card_on = false;             ///< HA fan entity "VentoSync HRV"
  int card_speed = 0;
  std::string card_preset;
  std::vector<std::string> pushes;  ///< Push messages "title | text" of the climate alarms, since boot
};

/// The world around a unit (NaN = sensor not fitted). The device samples it at the
/// intervals of the YAML packages and through their filters.
struct Sensors {
  float co2 = NAN, humidity = NAN, room_temp = NAN;  ///< Sensor board at H2
  float outdoor_humidity = NAN;                      ///< From Home Assistant
  float outdoor_reference = NAN;                     ///< sensor.outdoor_temperature from Home Assistant
  float ntc_out_room_share = 0.0f;                   ///< Room heat seen by the outdoor NTC in heat recovery (0..1)
  float ntc_out = NAN, ntc_in = NAN;                 ///< True outdoor / room air temperature at the unit
  float ntc_lag_s = 8.0f;                            ///< Thermal lag of the indoor NTC
  float nox_index = NAN;
  bool presence = false;
  bool summer = false;                               ///< From Home Assistant (Sommerbetrieb)
  bool board_error = false;                          ///< I2C read errors of the board at H2
  float tacho_rpm = 0.0f;                            ///< Fixed reading; negative = this multiple of the commanded speed
  float board_temp = 35.0f;                          ///< BMP390 next to the power supply
  int unix_time = 0;                                 ///< SNTP, 0 = no internet
  std::string latest_firmware;                       ///< Version in the release manifest, "" = GitHub not reachable
};

/// Stands for dashboard.html, which the build gzips into the flash.
inline constexpr unsigned char DASHBOARD_PAGE[] = {0x1f, 0x8b, 0x08, 0x00, 0x42};

struct HttpRequest {
  std::string method, path;
  std::map<std::string, std::string> headers, params;
};
struct HttpResponse {
  int status = 0;  ///< 0 = no handler for this address
  std::string type, body;
  std::map<std::string, std::string> headers;
};

class Device {
 public:
  virtual ~Device() = default;
  virtual void boot() = 0;
  virtual void tick() = 0;  ///< One pass of the ESPHome main loop.
  virtual void receive(const Mac &src, const Bytes &frame, bool broadcast) = 0;
  virtual Snapshot snapshot() = 0;
  virtual void set_sensors(const Sensors &s) = 0;
  virtual void set_wifi(bool connected) = 0;
  virtual void set_api(bool connected) = 0;

  // User actions, wired like the YAML packages do it
  virtual void select_mode(const std::string &mode) = 0;  ///< HA select
  virtual void press_mode() = 0;
  virtual void press_power() = 0;
  virtual void press_level() = 0;
  virtual void hold_level_step() = 0;
  virtual void toggle_child_lock_combo() = 0;
  virtual void ha_fan(const std::string &action, const std::string &value) = 0;
  virtual void set_number(const std::string &id, float value) = 0;
  virtual float number(const std::string &id) = 0;  ///< Displayed state of the HA number
  virtual int global(const std::string &id) = 0;    ///< Value behind it
  virtual void set_switch(const std::string &id, bool on) = 0;
  virtual void set_name(const std::string &name) = 0;
  virtual void set_phase(bool phase_a) = 0;
  virtual void set_room_key(const std::string &passphrase) = 0;  ///< Web dashboard, "" = key of the firmware
  virtual void set_vacation(bool on) = 0;   ///< State of the HA helper; the first one after a boot is the initial state
  virtual void push_window(bool open) = 0;  ///< HA API action set_window_open
  virtual void push_ac(bool active) = 0;    ///< HA API action set_ac_active
  virtual void select_fan_type(const std::string &option) = 0;       ///< HA select "Lüftertyp"
  virtual void select_vacation_mode(const std::string &option) = 0;  ///< HA select "Urlaubsmodus Betriebsmodus"
  virtual void freeze_controller() = 0;     ///< The controller's loop() is never called again
  virtual void discover() = 0;              ///< HA button "Force ESPNOW Discovery"

  // Web dashboard
  virtual HttpResponse http(const HttpRequest &request) = 0;
  /// Like http(); `fd` is the client's end of the connection, -1 if the server did not keep it open.
  /// `send_buffer` limits how many bytes the device can send at once (0 = no limit).
  virtual HttpResponse http_stream(const HttpRequest &request, int &fd, int send_buffer) = 0;

  /// What the next searches find; `running` false = no network. `port` = where the other devices' dashboards listen.
  virtual void set_mdns(const std::vector<MdnsAnswer> &answers, bool running, uint16_t port) = 0;
  virtual int mdns_searches() = 0;
  virtual int mdns_open() = 0;  ///< Searches not freed

  // Wire access for forged / damaged packets
  virtual Bytes build_packet(int type) = 0;  ///< Unsealed VentilationPacket
};

/// Room key used by all simulated devices unless a test sets another one.
inline constexpr const char *ROOM_KEY_HEX =
    "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";

using CreateFn = Device *(*)(Host *, const char *key_hex);

}  // namespace sim
