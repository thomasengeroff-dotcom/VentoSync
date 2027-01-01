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
// File:        wrg_dashboard.h
// Description: Web server component definitions for the dashboard.
// Author:      Thomas Engeroff
// Created:     2026-03-09
// Modified:    2027-01-01
// ==========================================================================

#pragma once

#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/number/number.h"
#include "esphome/components/select/select.h"
#ifdef USE_DATETIME_TIME
#include "esphome/components/datetime/time_entity.h"
#endif
#ifdef USE_SWITCH
#include "esphome/components/switch/switch.h"
#endif
#ifdef USE_BUTTON
#include "esphome/components/button/button.h"
#endif
#ifdef USE_TEXT
#include "esphome/components/text/text.h"
#endif
#ifdef USE_UPDATE
#include "esphome/components/update/update_entity.h"
#endif
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/web_server_base/web_server_base.h"
#include "esphome/components/ventilation_group/ventilation_group.h"
#include "esphome/components/ventilation_logic/event_log.h"
#include "esphome/components/ventilation_logic/history.h"
#include "esphome/core/component.h"
#ifdef USE_ESP32
#include <esp_http_server.h>
#endif
#if defined(USE_ESP32) && defined(USE_MDNS)
#include <mdns.h>
#endif
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace esphome {
namespace wrg_dashboard {

struct DashboardAction {
  std::string key;
  std::string s_value;
  float f_value;
};

/// An entity exposed under a fixed JSON key in /state (and /set if writable).
/// The key is a string literal from the code generator (__init__.py).
template<typename T> struct KeyedEntity {
  const char *key;
  T *entity;
};

/// Another VentoSync device in the same network, found over mDNS.
struct HouseDevice {
  std::string host;     ///< mDNS host name without ".local"
  std::string ip;
  std::string version;  ///< Firmware version
  uint32_t seen_ms;
};

#ifdef USE_ESP32
/// One open GET /stream connection (Server-Sent Events). Created in the httpd
/// task, owned and deleted by loop(). httpd only marks it dead (fd = 0) via
/// destroy() when the socket closes, so the object outlives every httpd
/// reference to it.
struct StreamSession {
  httpd_handle_t hd{nullptr};
  std::atomic<int> fd{0};
  std::shared_ptr<const std::string> frame;  ///< Chunk being sent (main loop only).
  size_t sent{0};                            ///< Bytes of `frame` already sent.
  bool stalled{false};                       ///< Send buffer full since stalled_since_ms.
  uint32_t stalled_since_ms{0};
  bool closing{false};                       ///< Close requested, waiting for destroy().
  /// httpd free_ctx callback (httpd task): the socket is closing.
  static void destroy(void *ctx);
};
#endif

class WrgDashboard : public Component, public AsyncWebHandler {
public:
  /// Maximum number of /set actions waiting for loop(). The queue is drained
  /// every 100 ms, so a human using the UI never gets near it; a client
  /// flooding /set gets HTTP 503 instead of exhausting the heap.
  static constexpr size_t MAX_PENDING_ACTIONS = 16;
  /// Maximum length of a /set value in bytes (longest legit values: a fan
  /// type name with 35 bytes, the room key with 32, the device name with max. 31 bytes).
  static constexpr size_t MAX_VALUE_LEN = 64;
  /// /set key that installs the available firmware update.
  static constexpr const char *FIRMWARE_INSTALL_KEY = "firmware_install";
  /// /state is rebuilt this often while a client polls.
  static constexpr uint32_t STATE_REBUILD_MS = 1000;
  /// Stop rebuilding /state this long after the last request (no client).
  static constexpr uint32_t STATE_IDLE_MS = 15000;
  /// A cached /state older than this is not served (503, the UI retries).
  static constexpr uint32_t STATE_MAX_AGE_MS = 5000;
  /// /stream pushes /state this often (and at once after a /set change).
  static constexpr uint32_t STREAM_PUSH_MS = 2000;
  /// The event log compares the device's state this often.
  static constexpr uint32_t EVENT_CHECK_MS = 1000;
  /// Open /stream connections; more get HTTP 503 and the UI polls instead.
  static constexpr uint8_t MAX_STREAMS = 3;
  /// A /stream client that accepts no data for this long is disconnected.
  static constexpr uint32_t STREAM_STALL_MS = 20000;
  /// Search for the other devices of the house (GET /house): duration, and how long a result is used.
  static constexpr uint32_t HOUSE_SEARCH_MS = 2500;
  static constexpr uint32_t HOUSE_REUSE_MS = 15000;
  /// A device that no search has found for this long is dropped (one search can miss a device).
  static constexpr uint32_t HOUSE_KEEP_MS = 10 * 60 * 1000;
  /// Every ESPHome device answers the search; only the VentoSync devices are kept.
  static constexpr size_t HOUSE_MAX_ANSWERS = 64;
  static constexpr const char *HOUSE_PROJECT = "thomasengeroff.ventosync";
  /// Port of the other devices' dashboards (changed by the simulation only).
  static inline uint16_t peer_port = 80;

  /**
   * @brief   Initializes the web server handler.
   */
  void setup() override;
  /**
   * @brief   Processes the action queue and rebuilds the cached JSON documents.
   */
  void loop() override;
  /**
   * @brief   Returns the setup priority.
   * @return  WIFI priority minus 0.5 — above web_server (WIFI - 1.0), so this
   *          handler is registered first and answers "/" instead of the
   *          native ESPHome page.
   */
  float get_setup_priority() const override {
    return setup_priority::WIFI - 0.5f;
  }

  // Web server
  void set_web_server_base(web_server_base::WebServerBase *b) { base_ = b; }

  // Room climate (CO2: SCD43 → SGP41 VOC CO2 equivalent; temperature / humidity: SCD43 or SHT45)
  void set_scd41_co2(sensor::Sensor *s) { scd41_co2_ = s; }
  void set_effective_co2(sensor::Sensor *s) { effective_co2_ = s; }
  void set_scd41_temperature(sensor::Sensor *s) { scd41_temperature_ = s; }
  void set_scd41_humidity(sensor::Sensor *s) { scd41_humidity_ = s; }

  void set_ventilation_ctrl(esphome::VentilationController *c) { ventilation_ctrl_ = c; }
  void set_firmware_info(const char *version, const char *variant) {
    project_version_ = version;
    firmware_variant_ = variant;
  }
#ifdef USE_UPDATE
  /// GitHub release updates: `update` in /state, /set key FIRMWARE_INSTALL_KEY.
  /// Every update platform is an UpdateEntity and a Component (its error state).
  template<typename T> void set_firmware_update(T *u) {
    firmware_update_ = u;
    firmware_update_status_ = u;
  }
#endif
  /// The gzipped dashboard.html (generated by __init__.py).
  void set_html(const uint8_t *data, size_t size) {
    html_gz_ = data;
    html_gz_size_ = size;
  }

  // Pass-through entities: published in /state under `key`. A key is only
  // present when its entity is configured (e.g. voc_index on the sgp41
  // variants, bt_proxy in the Bluetooth proxy variant); the UI hides the
  // matching rows otherwise.
  void add_sensor(const char *key, sensor::Sensor *s) { sensors_.push_back({key, s}); }
  void add_binary_sensor(const char *key, binary_sensor::BinarySensor *b) { binary_sensors_.push_back({key, b}); }
  void add_text_sensor(const char *key, text_sensor::TextSensor *t) { text_sensors_.push_back({key, t}); }
  // Writable entities: also accepted by /set under `key` (the whitelist).
  void add_number(const char *key, number::Number *n) { numbers_.push_back({key, n}); }
  void add_select(const char *key, select::Select *s) { selects_.push_back({key, s}); }
#ifdef USE_DATETIME_TIME
  /// Time of day, "HH:MM" in /state and /set.
  void add_time(const char *key, datetime::TimeEntity *t) { times_.push_back({key, t}); }
#endif
#ifdef USE_SWITCH
  void add_switch(const char *key, switch_::Switch *s) { switches_.push_back({key, s}); }
#endif
#ifdef USE_BUTTON
  void add_button(const char *key, button::Button *b) { buttons_.push_back({key, b}); }
#endif
#ifdef USE_TEXT
  void add_text(const char *key, text::Text *t) { texts_.push_back({key, t}); }
#endif
  /// Factory default of a number key, a select's option index or a time (minutes since midnight) (setup wizard, listed in /meta).
  void add_default(const char *key, float value) { defaults_.push_back({key, value}); }

  /**
   * @brief   Checks if the request can be handled by this component.
   * @param[in] request  The incoming AsyncWebServerRequest.
   * @return  true for GET /, /ui, /state, /meta, /history, /log, /stream, /house, /peer and POST /set.
   */
  bool canHandle(AsyncWebServerRequest *request) const override;
  /**
   * @brief   Handles the incoming web request.
   * @param[in] request  The incoming AsyncWebServerRequest.
   */
  void handleRequest(AsyncWebServerRequest *request) override;
  /**
   * @brief   Indicates if the request handler is trivial.
   * @return  false.
   */
  bool isRequestHandlerTrivial() const override { return false; }

protected:
  void handle_root_(AsyncWebServerRequest *request);
  void handle_cached_json_(AsyncWebServerRequest *request, bool meta);
  void handle_set_(AsyncWebServerRequest *request);
  void handle_history_(AsyncWebServerRequest *request);
  void handle_log_(AsyncWebServerRequest *request);
  void handle_house_(AsyncWebServerRequest *request);
  void handle_peer_(AsyncWebServerRequest *request);
  void search_house_(uint32_t now);
  bool is_setting_key_(const std::string &key) const;
  bool is_writable_key_(const std::string &key) const;
  bool is_text_key_(const std::string &key) const;
  bool is_time_key_(const std::string &key) const;
  void dispatch_set_(const DashboardAction &action);
  std::string build_state_json_();
  std::string build_meta_json_();
  float room_co2_() const;
  float room_temperature_() const;
  float room_humidity_() const;
  sensor::Sensor *find_sensor_(const char *key) const;
  void sample_history_(uint32_t now);
  void watch_events_(uint32_t now);
#ifdef USE_ESP32
  void handle_stream_(AsyncWebServerRequest *request);
  void service_streams_(uint32_t now, const std::string *state_json);
  static void flush_stream_(StreamSession *s, uint32_t now);
#endif

  // The web server runs in its own task. Entities and the peer list are only
  // read in loop() (main task), which serializes /state and /meta into these
  // strings; the request handler just copies them under the mutex.
  std::mutex mutex_;
  std::vector<DashboardAction> action_queue_;  ///< Guarded by mutex_, max MAX_PENDING_ACTIONS.
  uint32_t dropped_actions_{0};                ///< /set requests rejected (queue full), guarded by mutex_.
  std::string state_json_;                     ///< Guarded by mutex_.
  uint32_t state_built_ms_{0};                 ///< Guarded by mutex_.
  std::string meta_json_;                      ///< Guarded by mutex_, built once.
  std::atomic<uint32_t> last_request_ms_{0};
  std::atomic<bool> client_waiting_{false};    ///< A request found no fresh /state.
  uint32_t last_queue_check_ms_{0};

  // 24 h history (GET /history): fed by loop() every SAMPLE_MS, read by the
  // request handler — both under mutex_.
  ventosync::history::Recorder history_;       ///< Guarded by mutex_.
  uint32_t last_sample_ms_{0};

  // Other devices of the house (GET /house): searched in loop() on request
  std::vector<HouseDevice> house_;             ///< Guarded by mutex_.
  bool house_searching_{false};                ///< Guarded by mutex_, requested or running.
  bool house_searched_{false};                 ///< Guarded by mutex_, house_done_ms_ is valid.
  uint32_t house_done_ms_{0};                  ///< Guarded by mutex_.
#if defined(USE_ESP32) && defined(USE_MDNS)
  mdns_search_once_t *house_search_{nullptr};  ///< Main loop only.
#endif

  // Event log (GET /log): fed by loop() every EVENT_CHECK_MS.
  ventosync::events::Log log_;                 ///< Guarded by mutex_.
  ventosync::events::Watcher watcher_;         ///< Main loop only.
  uint32_t last_event_check_ms_{0};
  select::Select *mode_select_{nullptr};       ///< Resolved in setup().
  text_sensor::TextSensor *reason_sensor_{nullptr};
  binary_sensor::BinarySensor *filter_alarm_{nullptr};
  binary_sensor::BinarySensor *fan_fault_{nullptr};
  binary_sensor::BinarySensor *air_sensor_fault_{nullptr};
  binary_sensor::BinarySensor *climate_sensor_fault_{nullptr};
  binary_sensor::BinarySensor *humidity_alarm_{nullptr};

  sensor::Sensor *efficiency_sensor_{nullptr};  ///< Resolved from sensors_ in setup().
  sensor::Sensor *t_out_sensor_{nullptr};
  sensor::Sensor *t_in_sensor_{nullptr};
  sensor::Sensor *t_supply_sensor_{nullptr};

#ifdef USE_ESP32
  // Server-Sent Events (GET /stream)
  std::vector<StreamSession *> pending_streams_;  ///< New sessions from the httpd task, guarded by mutex_.
  std::vector<StreamSession *> streams_;          ///< Main loop only.
  std::atomic<uint8_t> stream_count_{0};          ///< pending + active sessions.
  std::atomic<bool> stream_push_now_{false};      ///< A client connected: push without waiting.
  uint32_t last_push_ms_{0};
#endif

  web_server_base::WebServerBase *base_{nullptr};

  sensor::Sensor *scd41_co2_{nullptr};
  sensor::Sensor *effective_co2_{nullptr};
  sensor::Sensor *scd41_temperature_{nullptr};
  sensor::Sensor *scd41_humidity_{nullptr};
  esphome::VentilationController *ventilation_ctrl_{nullptr};
  const uint8_t *html_gz_{nullptr};
  size_t html_gz_size_{0};
  const char *project_version_{""};
  const char *firmware_variant_{""};
  const char *reset_reason_{""};
  std::string host_prefix_;  ///< "<name>-" when the MAC suffix is on: peer host = prefix + MAC[3..5].
  std::string host_;         ///< Own mDNS host name ("<name>.local").

  // Filled by the code generator before setup(); read-only afterwards.
  std::vector<KeyedEntity<sensor::Sensor>> sensors_;
  std::vector<KeyedEntity<binary_sensor::BinarySensor>> binary_sensors_;
  std::vector<KeyedEntity<text_sensor::TextSensor>> text_sensors_;
  std::vector<KeyedEntity<number::Number>> numbers_;
  std::vector<KeyedEntity<select::Select>> selects_;
#ifdef USE_DATETIME_TIME
  std::vector<KeyedEntity<datetime::TimeEntity>> times_;
#endif
#ifdef USE_SWITCH
  std::vector<KeyedEntity<switch_::Switch>> switches_;
#endif
#ifdef USE_BUTTON
  std::vector<KeyedEntity<button::Button>> buttons_;
#endif
#ifdef USE_TEXT
  std::vector<KeyedEntity<text::Text>> texts_;
#endif
  std::vector<std::pair<const char *, float>> defaults_;
#ifdef USE_UPDATE
  update::UpdateEntity *firmware_update_{nullptr};
  Component *firmware_update_status_{nullptr};
#endif
};

} // namespace wrg_dashboard
} // namespace esphome
