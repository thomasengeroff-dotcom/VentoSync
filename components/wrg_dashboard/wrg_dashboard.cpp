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
// File:        wrg_dashboard.cpp
// Description: Web server component for the room ventilation dashboard.
// Author:      Thomas Engeroff
// Created:     2026-03-09
// Modified:    2027-01-01
// ==========================================================================

#include "wrg_dashboard.h"
#include "peer_http.h"
#include "esphome/components/ventilation_group/ventilation_group.h"
#include "esphome/components/ventilation_logic/room_fusion.h"
#include "esphome/components/ventilation_logic/room_settings.h"
#include "esphome/components/ventilation_logic/ventilation_logic.h"
#include "esphome/core/application.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#ifdef USE_WIFI
#include "esphome/components/wifi/wifi_component.h"
#endif
#ifdef USE_ESP32
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <sys/socket.h>
#include <cerrno>
#endif
#include <ArduinoJson.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace esphome {
namespace wrg_dashboard {

static const char *const TAG = "wrg_dashboard";

/// Header the dashboard sends with every /set. A cross-site page cannot set
/// it without a CORS preflight, which this server never grants — so a
/// forged form or <img> request from another site is rejected.
static const char *const CSRF_HEADER = "X-VentoSync";

/// Current value of a sensor, NaN without one.
static float sensor_value(sensor::Sensor *s) { return (s != nullptr && s->has_state()) ? s->state : NAN; }

#ifdef USE_ESP32
/// Short German label of the last reset cause (Systeminfo row).
static const char *reset_reason_label() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:   return "Einschalten";
    case ESP_RST_EXT:       return "Reset-Pin";
    case ESP_RST_SW:        return "Software-Neustart";
    case ESP_RST_PANIC:     return "Absturz";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:       return "Watchdog";
    case ESP_RST_DEEPSLEEP: return "Deep Sleep";
    case ESP_RST_BROWNOUT:  return "Unterspannung";
    case ESP_RST_USB:       return "USB";
    default:                return "Unbekannt";
  }
}
#endif

#ifdef USE_ESP32
/**
 * @brief   Send function of a /stream session (httpd send override): never
 *          blocks the main loop, a full TCP buffer is retried next loop.
 * @return  Bytes sent, HTTPD_SOCK_ERR_TIMEOUT (buffer full) or
 *          HTTPD_SOCK_ERR_FAIL.
 */
static int stream_send(httpd_handle_t /*hd*/, int sockfd, const char *buf, size_t buf_len, int flags) {
  if (buf == nullptr) return HTTPD_SOCK_ERR_INVALID;
  const int ret = send(sockfd, buf, buf_len, flags | MSG_DONTWAIT);
  if (ret < 0) {
    return (errno == EAGAIN || errno == EWOULDBLOCK) ? HTTPD_SOCK_ERR_TIMEOUT : HTTPD_SOCK_ERR_FAIL;
  }
  return ret;
}

/// One SSE event as an HTTP chunk: "<hex len>\r\nevent: …\ndata: …\n\n\r\n".
/// `data` must not contain newlines (serialized JSON never does).
static std::string sse_chunk(const char *event, const std::string &data) {
  const size_t body_len = 7 + std::strlen(event) + 7 + data.size() + 2;  // "event: " … "\ndata: " … "\n\n"
  char head[12];
  std::snprintf(head, sizeof(head), "%X\r\n", static_cast<unsigned>(body_len));
  std::string out;
  out.reserve(std::strlen(head) + body_len + 2);
  out += head;
  out += "event: ";
  out += event;
  out += "\ndata: ";
  out += data;
  out += "\n\n\r\n";
  return out;
}

void StreamSession::destroy(void *ctx) {
  // httpd task: only mark the session dead; loop() deletes it
  static_cast<StreamSession *>(ctx)->fd.store(0);
}
#endif

/**
 * @brief   Same-origin check, like ESPHome's web_server: a browser request
 *          with an Origin header must come from the page served by this host.
 *          Requests without Origin (curl, scripts) are allowed.
 */
static bool origin_allowed(AsyncWebServerRequest *request) {
  const auto origin = request->get_header("Origin");
  if (!origin.has_value() || origin->empty()) {
    return true;
  }
  const size_t scheme_sep = origin->find("://");
  const auto host = request->get_header("Host");
  return scheme_sep != std::string::npos && host.has_value() && !host->empty() &&
         origin->compare(scheme_sep + 3, std::string::npos, *host) == 0;
}

bool WrgDashboard::canHandle(AsyncWebServerRequest *request) const {
  char url_buf[AsyncWebServerRequest::URL_BUF_SIZE];
  auto url = request->url_to(url_buf);
  if (url == "/set" || url == "/peer") {
    return true;  // any method: handle_set_() answers 405 for non-POST
  }
  return request->method() == HTTP_GET &&
         (url == "/" || url == "/ui" || url == "/state" || url == "/meta" || url == "/history" || url == "/log" ||
          url == "/house"
#ifdef USE_ESP32
          || url == "/stream"
#endif
         );
}

/// Entity registered under a JSON key, nullptr without one.
template<typename T> static T *find_entity(const std::vector<KeyedEntity<T>> &entities, const char *key) {
  for (const auto &e : entities) {
    if (std::strcmp(e.key, key) == 0) return e.entity;
  }
  return nullptr;
}

sensor::Sensor *WrgDashboard::find_sensor_(const char *key) const { return find_entity(this->sensors_, key); }

void WrgDashboard::setup() {
#ifdef USE_ESP32
  this->reset_reason_ = reset_reason_label();
#endif
  this->efficiency_sensor_ = this->find_sensor_("heat_recovery_efficiency");
  this->t_out_sensor_ = this->find_sensor_("outdoor_temp");
  this->t_in_sensor_ = this->find_sensor_("temp_abluft");
  this->t_supply_sensor_ = this->find_sensor_("temp_zuluft_wrg");
  this->mode_select_ = find_entity(this->selects_, "luefter_modus");
  this->reason_sensor_ = find_entity(this->text_sensors_, "auto_reason");
  this->filter_alarm_ = find_entity(this->binary_sensors_, "filter_change_alarm");
  this->fan_fault_ = find_entity(this->binary_sensors_, "fan_fault");
  this->air_sensor_fault_ = find_entity(this->binary_sensors_, "air_sensor_fault");
  this->climate_sensor_fault_ = find_entity(this->binary_sensors_, "climate_sensor_fault");
  this->humidity_alarm_ = find_entity(this->binary_sensors_, "humidity_alarm");

  // mDNS names: with name_add_mac_suffix every device is "<name>-<MAC[3..5]>",
  // so a peer's host follows from the MAC of its ESP-NOW packets.
  const std::string name = App.get_name().str();
  this->host_ = name + ".local";
  if (App.is_name_add_mac_suffix_enabled() && name.size() > 6) {
    this->host_prefix_ = name.substr(0, name.size() - 6);
  }

  if (this->base_ != nullptr) {
    this->base_->add_handler(this);
    ESP_LOGI(TAG, "Webserver Dashboard Handler registered");
  } else {
    ESP_LOGE(TAG, "WebServerBase not provided!");
  }
}

void WrgDashboard::loop() {
  const uint32_t now = millis();
  if (now - this->last_queue_check_ms_ < 100) {
    return;
  }
  this->last_queue_check_ms_ = now;

  std::vector<DashboardAction> todo;
  uint32_t dropped = 0;
  bool need_meta = false;
  uint32_t built_ms = 0;
  {
    std::lock_guard<std::mutex> lock(this->mutex_);
    dropped = this->dropped_actions_;
    this->dropped_actions_ = 0;
    todo = std::move(this->action_queue_);
    this->action_queue_.clear(); // moved-from: valid but unspecified
    need_meta = this->meta_json_.empty();
    built_ms = this->state_built_ms_;
  }

  // One summary line per drain instead of one log line per rejected request
  if (dropped > 0) {
    ESP_LOGW(TAG, "Dashboard /set flood: %u request(s) rejected (queue full, max %u)",
             static_cast<unsigned>(dropped), static_cast<unsigned>(MAX_PENDING_ACTIONS));
  }

  for (const auto &action : todo) {
    this->dispatch_set_(action);
  }

  if (need_meta) {
    std::string meta = this->build_meta_json_();
    std::lock_guard<std::mutex> lock(this->mutex_);
    this->meta_json_ = std::move(meta);
  }

  if (now - this->last_sample_ms_ >= ventosync::history::SAMPLE_MS) {
    this->last_sample_ms_ = now;
    this->sample_history_(now);
  }
  if (now - this->last_event_check_ms_ >= EVENT_CHECK_MS) {
    this->last_event_check_ms_ = now;
    this->watch_events_(now);
  }

  this->search_house_(now);

  // Serialize /state only while a client polls or streams; a change from
  // /set is reflected at once (pushed, or re-read by the UI after 500 ms).
  bool streaming = false;
#ifdef USE_ESP32
  streaming = this->stream_count_.load() > 0;
#endif
  const bool polled = streaming || now - this->last_request_ms_.load() < STATE_IDLE_MS;
  const bool due = now - built_ms >= STATE_REBUILD_MS || !todo.empty() || this->client_waiting_.load();
  std::string json;
  const bool built = polled && due;
  if (built) {
    json = this->build_state_json_();
    this->client_waiting_.store(false);
  }
#ifdef USE_ESP32
  if (streaming) {
    const bool push = built && (now - this->last_push_ms_ >= STREAM_PUSH_MS || !todo.empty() ||
                                this->stream_push_now_.exchange(false));
    this->service_streams_(now, push ? &json : nullptr);
  }
#endif
  if (built) {
    std::lock_guard<std::mutex> lock(this->mutex_);
    this->state_json_ = std::move(json);
    this->state_built_ms_ = now;
  }
}

/**
 * @brief   Adds one sample of every history channel (runs in loop()).
 */
void WrgDashboard::sample_history_(uint32_t now) {
  namespace h = ventosync::history;
  h::Values v;
  v.fill(NAN);
  v[h::CO2] = this->room_co2_();
  v[h::ROOM_T] = this->room_temperature_();
  v[h::ROOM_RH] = this->room_humidity_();
  if (const auto *c = this->ventilation_ctrl_) {
    v[h::LEVEL] = c->state_machine.current_mode == MODE_OFF ? 0.0f : static_cast<float>(c->current_fan_intensity);
    v[h::DEMAND] = c->local_pid_demand;  // NaN outside Smart-Automatik / without own sensor
  }
  v[h::EFFICIENCY] = sensor_value(this->efficiency_sensor_);
  v[h::T_OUT] = sensor_value(this->t_out_sensor_);
  v[h::T_IN] = sensor_value(this->t_in_sensor_);
  v[h::T_SUPPLY] = sensor_value(this->t_supply_sensor_);
  std::lock_guard<std::mutex> lock(this->mutex_);
  this->history_.add(v, now);
}

/**
 * @brief   Logs changes of the device and its room (runs in loop()).
 */
void WrgDashboard::watch_events_(uint32_t now) {
  ventosync::events::Inputs in;
  if (this->mode_select_ != nullptr) {
    int index = 0;
    for (const char *option : this->mode_select_->traits.get_options()) {
      if (std::strcmp(this->mode_select_->current_option().c_str(), option) == 0) in.mode = index;
      index++;
    }
  }
  if (this->reason_sensor_ != nullptr && this->reason_sensor_->has_state()) {
    in.reason = ventosync::events::reason_from_key(this->reason_sensor_->state);
  }
  const auto flag = [](const binary_sensor::BinarySensor *b) { return b != nullptr && b->has_state() ? (b->state ? 1 : 0) : -1; };
  in.filter = flag(this->filter_alarm_);
  in.fan = flag(this->fan_fault_);
  in.air_sensor = flag(this->air_sensor_fault_);
  in.climate_sensor = flag(this->climate_sensor_fault_);
  in.humid = flag(this->humidity_alarm_);
  if (const auto *c = this->ventilation_ctrl_) {
    in.window = c->is_window_guard_active() ? 1 : 0;
    in.vacation = c->is_vacation_active() ? 1 : 0;
    in.level = c->current_fan_intensity;
    in.co2 = c->auto_room_co2;
    in.humidity = c->auto_room_rh;
    const uint32_t fusion_age = ventosync::room::fusion_max_age_ms(c->sync_interval_ms, PEER_TIMEOUT_MS);
    for (const auto &peer : c->peers) {
      const bool fresh = static_cast<int32_t>(now - peer.last_seen_ms) < static_cast<int32_t>(fusion_age);
      if (fresh && peer.device_id > 0 && peer.device_id < 32) in.peers |= 1u << peer.device_id;
    }
  }
#ifdef USE_WIFI
  if (wifi::global_wifi_component != nullptr) in.wifi = wifi::global_wifi_component->is_connected() ? 1 : 0;
#endif
  std::lock_guard<std::mutex> lock(this->mutex_);
  this->watcher_.update(in, static_cast<uint32_t>(millis_64() / 1000ULL), this->log_);
}

#ifdef USE_ESP32
/**
 * @brief   Adopts new /stream sessions, removes closed ones and sends
 *          `state_json` (if given) as an SSE "state" event to every client.
 * @details A client still busy with the previous event skips this one — the
 *          next event carries the complete state anyway.
 */
void WrgDashboard::service_streams_(uint32_t now, const std::string *state_json) {
  {
    std::lock_guard<std::mutex> lock(this->mutex_);
    this->streams_.insert(this->streams_.end(), this->pending_streams_.begin(), this->pending_streams_.end());
    this->pending_streams_.clear();
  }
  std::shared_ptr<const std::string> frame;
  if (state_json != nullptr) {
    frame = std::make_shared<const std::string>(sse_chunk("state", *state_json));
    this->last_push_ms_ = now;
  }
  for (size_t i = 0; i < this->streams_.size();) {
    StreamSession *s = this->streams_[i];
    if (s->fd.load() == 0) {  // socket closed: destroy() ran, httpd holds no reference any more
      delete s;  // NOLINT(cppcoreguidelines-owning-memory)
      this->streams_[i] = this->streams_.back();
      this->streams_.pop_back();
      this->stream_count_--;
      continue;
    }
    if (!s->closing) {
      if (frame && !s->frame) {
        s->frame = frame;
        s->sent = 0;
      }
      flush_stream_(s, now);
    }
    i++;
  }
}

/**
 * @brief   Sends the rest of a session's pending event (non-blocking).
 * @details A dead or stuck client (no progress for STREAM_STALL_MS) is
 *          closed via httpd; the session is deleted once destroy() ran.
 */
void WrgDashboard::flush_stream_(StreamSession *s, uint32_t now) {
  if (!s->frame) return;
  const int fd = s->fd.load();
  if (fd == 0) return;
  const std::string &f = *s->frame;
  const int n = httpd_socket_send(s->hd, fd, f.data() + s->sent, f.size() - s->sent, 0);
  if (n > 0) {
    s->stalled = false;
    s->sent += static_cast<size_t>(n);
    if (s->sent >= f.size()) {
      s->frame.reset();
      s->sent = 0;
    }
    return;
  }
  if (n == HTTPD_SOCK_ERR_TIMEOUT || n == 0) {  // TCP send buffer full
    if (!s->stalled) {
      s->stalled = true;
      s->stalled_since_ms = now;
      return;
    }
    if (now - s->stalled_since_ms < STREAM_STALL_MS) return;
    ESP_LOGW(TAG, "Closing stuck /stream client (fd %d)", fd);
  } else {
    ESP_LOGD(TAG, "/stream send failed (fd %d), closing", fd);
  }
  s->closing = true;
  s->frame.reset();
  httpd_sess_trigger_close(s->hd, fd);
}
#endif

bool WrgDashboard::is_writable_key_(const std::string &key) const {
#ifdef USE_BUTTON
  for (const auto &e : this->buttons_) if (key == e.key) return true;
#endif
#ifdef USE_UPDATE
  if (this->firmware_update_ != nullptr && key == FIRMWARE_INSTALL_KEY) return true;
#endif
  return this->is_setting_key_(key) || this->is_text_key_(key);
}

/// A value the user sets: no text (name, room key), no button and no firmware installation.
bool WrgDashboard::is_setting_key_(const std::string &key) const {
  for (const auto &e : this->numbers_) if (key == e.key) return true;
  for (const auto &e : this->selects_) if (key == e.key) return true;
#ifdef USE_SWITCH
  for (const auto &e : this->switches_) if (key == e.key) return true;
#endif
  return this->is_time_key_(key);
}

bool WrgDashboard::is_time_key_(const std::string &key) const {
#ifdef USE_DATETIME_TIME
  for (const auto &e : this->times_) if (key == e.key) return true;
#endif
  return false;
}

bool WrgDashboard::is_text_key_(const std::string &key) const {
#ifdef USE_TEXT
  for (const auto &e : this->texts_) if (key == e.key) return true;
#endif
  return false;
}

void WrgDashboard::dispatch_set_(const DashboardAction &action) {
  for (const auto &e : this->numbers_) {
    if (action.key == e.key) {
      auto call = e.entity->make_call();
      call.set_value(action.f_value);  // NumberCall rejects values outside min/max
      call.perform();
      return;
    }
  }
  for (const auto &e : this->selects_) {
    if (action.key == e.key) {
      auto call = e.entity->make_call();
      call.set_option(action.s_value);
      call.perform();
      return;
    }
  }
#ifdef USE_DATETIME_TIME
  for (const auto &e : this->times_) {
    if (action.key == e.key) {
      const int minute = ventosync::night::parse_time(action.s_value);  // checked by handle_set_()
      if (minute < 0) return;
      auto call = e.entity->make_call();
      call.set_time(static_cast<uint8_t>(minute / 60), static_cast<uint8_t>(minute % 60), 0);
      call.perform();
      return;
    }
  }
#endif
#ifdef USE_SWITCH
  for (const auto &e : this->switches_) {
    if (action.key == e.key) {
      if (action.f_value > 0.5f) {
        e.entity->turn_on();
      } else {
        e.entity->turn_off();
      }
      return;
    }
  }
#endif
#ifdef USE_BUTTON
  for (const auto &e : this->buttons_) {
    if (action.key == e.key) {
      ESP_LOGI(TAG, "Dashboard pressed button: %s", e.key);
      e.entity->press();
      return;
    }
  }
#endif
#ifdef USE_TEXT
  for (const auto &e : this->texts_) {
    if (action.key == e.key) {
      auto call = e.entity->make_call();
      call.set_value(action.s_value);  // TextCall rejects values outside min/max length
      call.perform();
      return;
    }
  }
#endif
#ifdef USE_UPDATE
  if (this->firmware_update_ != nullptr && action.key == FIRMWARE_INSTALL_KEY) {
    ESP_LOGI(TAG, "Dashboard installs firmware %s", this->firmware_update_->update_info.latest_version.c_str());
    this->firmware_update_->perform();  // ignored unless an update is available
    return;
  }
#endif
  ESP_LOGW(TAG, "Unknown action trigger received: %s", action.key.c_str());
}

/**
 * @brief   Routes the request to the appropriate handler based on the URL.
 * @param[in] request  The incoming AsyncWebServerRequest.
 */
void WrgDashboard::handleRequest(AsyncWebServerRequest *request) {
  char url_buf[AsyncWebServerRequest::URL_BUF_SIZE];
  auto url = request->url_to(url_buf);
  if (url == "/" || url == "/ui") {  // "/ui": old bookmarks and peer links of older firmware
    this->handle_root_(request);
    return;
  }
  if (!origin_allowed(request)) {
    request->send(403, "text/plain", "Cross-origin request rejected");
    return;
  }
  if (url == "/state") {
    this->handle_cached_json_(request, false);
  } else if (url == "/meta") {
    this->handle_cached_json_(request, true);
  } else if (url == "/history") {
    this->handle_history_(request);
  } else if (url == "/log") {
    this->handle_log_(request);
#ifdef USE_ESP32
  } else if (url == "/stream") {
    this->handle_stream_(request);
#endif
  } else if (url == "/house") {
    this->handle_house_(request);
  } else if (url == "/peer") {
    this->handle_peer_(request);
  } else if (url == "/set") {
    this->handle_set_(request);
  }
}

/**
 * @brief   Serves the 24 h history (GET /history, see history.h).
 * @details The ring buffer is only written by loop() under the mutex, so it
 *          is serialized (~13 KB) right here.
 */
void WrgDashboard::handle_history_(AsyncWebServerRequest *request) {
  std::string body;
  {
    std::lock_guard<std::mutex> lock(this->mutex_);
    this->history_.append_json(body, millis());
  }
  request->send(200, "application/json", body.c_str());
}

/**
 * @brief   Serves the event log (GET /log, see event_log.h).
 */
void WrgDashboard::handle_log_(AsyncWebServerRequest *request) {
  std::string body;
  {
    std::lock_guard<std::mutex> lock(this->mutex_);
    this->log_.append_json(body, static_cast<uint32_t>(millis_64() / 1000ULL));
  }
  request->send(200, "application/json", body.c_str());
}

#ifdef USE_ESP32
/**
 * @brief   Opens a Server-Sent Events stream (GET /stream, httpd task).
 * @details Same mechanism as ESPHome's /events: the response headers and a
 *          first chunk go out here, the socket stays open and loop() sends
 *          one "state" event (the /state JSON) every STREAM_PUSH_MS. The
 *          session is tied to the socket (sess_ctx / free_ctx), so httpd
 *          reports its closing via StreamSession::destroy().
 */
void WrgDashboard::handle_stream_(AsyncWebServerRequest *request) {
  if (this->stream_count_.load() >= MAX_STREAMS) {
    request->send(503, "text/plain", "Too many streams");  // the UI polls /state instead
    return;
  }
  httpd_req_t *req = *request;
  httpd_resp_set_status(req, HTTPD_200);
  httpd_resp_set_type(req, "text/event-stream");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  httpd_resp_set_hdr(req, "Connection", "keep-alive");
  // "retry": reconnect delay of the browser's EventSource after a drop
  static const char HELLO[] = "retry: 3000\n\n";
  if (httpd_resp_send_chunk(req, HELLO, sizeof(HELLO) - 1) != ESP_OK) {
    return;
  }
  auto *s = new StreamSession();  // NOLINT(cppcoreguidelines-owning-memory) owned by loop()
  req->sess_ctx = s;
  req->free_ctx = StreamSession::destroy;
  s->hd = req->handle;
  s->fd.store(httpd_req_to_sockfd(req));
  httpd_sess_set_send_override(s->hd, s->fd.load(), stream_send);
  this->stream_count_++;
  {
    std::lock_guard<std::mutex> lock(this->mutex_);
    this->pending_streams_.push_back(s);
  }
  this->client_waiting_.store(true);   // build /state now …
  this->stream_push_now_.store(true);  // … and push it without waiting for the interval
}
#endif

/**
 * @brief   Serves the dashboard page (dashboard.html, gzipped at build time).
 * @param[in] request  The incoming AsyncWebServerRequest.
 */
void WrgDashboard::handle_root_(AsyncWebServerRequest *request) {
  AsyncWebServerResponse *response =
      request->beginResponse(200, "text/html", this->html_gz_, this->html_gz_size_);
  response->addHeader("Content-Encoding", "gzip");
  response->addHeader("Cache-Control",
                      "no-store, no-cache, must-revalidate, max-age=0");
  response->addHeader("Pragma", "no-cache");
  response->addHeader("Expires", "0");
  request->send(response);
}

/**
 * @brief   Serves the /state or /meta JSON built by loop().
 * @details A missing or outdated /state (no client polled for a while)
 *          answers 503; loop() rebuilds it within ~100 ms and the UI retries.
 */
void WrgDashboard::handle_cached_json_(AsyncWebServerRequest *request, bool meta) {
  const uint32_t now = millis();
  std::string body;
  {
    std::lock_guard<std::mutex> lock(this->mutex_);
    if (meta) {
      body = this->meta_json_;
    } else {
      this->last_request_ms_.store(now);
      if (!this->state_json_.empty() && now - this->state_built_ms_ < STATE_MAX_AGE_MS) {
        body = this->state_json_;
      }
    }
  }
  if (body.empty()) {
    if (!meta) {
      this->client_waiting_.store(true);
    }
    request->send(503, "text/plain", "Not ready");
    return;
  }
  request->send(200, "application/json", body.c_str());
}

/**
 * @brief   Serializes the current system state (runs in loop()).
 * @details Sensor values, room status, system info, writable settings and
 *          the ESP-NOW peer list. NaN values serialize as null.
 */
std::string WrgDashboard::build_state_json_() {
  JsonDocument doc;
  const uint32_t now = millis();
  auto *v = this->ventilation_ctrl_;

  doc["room_co2"] = this->room_co2_();
  doc["room_temperature"] = this->room_temperature_();
  doc["room_humidity"] = this->room_humidity_();

  for (const auto &e : this->sensors_) doc[e.key] = sensor_value(e.entity);
  for (const auto &e : this->binary_sensors_) doc[e.key] = e.entity->has_state() && e.entity->state;
  for (const auto &e : this->text_sensors_) doc[e.key] = e.entity->has_state() ? e.entity->state.c_str() : "";
  for (const auto &e : this->numbers_) doc[e.key] = e.entity->has_state() ? e.entity->state : NAN;
  for (const auto &e : this->selects_) doc[e.key] = e.entity->current_option().c_str();
#ifdef USE_DATETIME_TIME
  for (const auto &e : this->times_)
    doc[e.key] = e.entity->has_state() ? ventosync::night::format_time(e.entity->hour * 60 + e.entity->minute) : "";
#endif
#ifdef USE_SWITCH
  for (const auto &e : this->switches_) doc[e.key] = e.entity->state;
#endif
#ifdef USE_TEXT
  for (const auto &e : this->texts_) doc[e.key] = e.entity->has_state() ? e.entity->state.c_str() : "";
#endif

  // Room status (same sources as the automatic itself)
  if (v != nullptr) {
    const uint32_t fusion_age = ventosync::room::fusion_max_age_ms(v->sync_interval_ms, PEER_TIMEOUT_MS);
    doc["pid_demand"] = v->local_pid_demand;
    doc["auto_room_co2"] = v->auto_room_co2;  // as used by evaluate_auto_mode(), null outside Smart-Automatik
    doc["auto_room_rh"] = v->auto_room_rh;
    doc["is_master"] = v->device_id == MASTER_DEVICE_ID;
    doc["room_presence"] = v->presence_local || ventosync::room::any_fresh_peer_presence(v->peers, now, fusion_age);
    doc["window_guard"] = v->is_window_guard_active();
    doc["window_paused"] = v->is_window_guard_pausing();
    doc["vacation_active"] = v->is_vacation_active();

    // Time until the room swaps its airflow (absent without a regular change)
    const auto &sm = v->state_machine;
    if (sm.current_mode == MODE_ECO_RECOVERY && sm.cycle_duration_ms > 0) {
      doc["swap_s"] = sm.cycle_duration_ms / 1000u;
      doc["swap_left_s"] = (sm.cycle_duration_ms - sm.get_cycle_pos(now) % sm.cycle_duration_ms) / 1000u;
    } else if (sm.current_mode == MODE_VENTILATION && sm.vent_swap_interval_ms > 0) {
      const uint32_t elapsed = sm.vent_direction_elapsed(now);
      doc["swap_s"] = sm.vent_swap_interval_ms / 1000u;
      doc["swap_left_s"] = elapsed < sm.vent_swap_interval_ms ? (sm.vent_swap_interval_ms - elapsed) / 1000u : 0u;
    }

    JsonArray peers_array = doc["peers"].to<JsonArray>();
    for (const auto &peer : v->peers) {
      const uint32_t age = now - peer.last_seen_ms;
      if (static_cast<int32_t>(age) > static_cast<int32_t>(PEER_TIMEOUT_MS)) {
        continue;  // dropped by the controller on its next cleanup
      }
      JsonObject p = peers_array.add<JsonObject>();
      p["device_id"] = peer.device_id;
      p["master"] = peer.device_id == MASTER_DEVICE_ID;
      p["mode_index"] = peer.current_mode_index;
      p["speed"] = peer.fan_intensity;
      // Current direction from our room-synced cycle and the peer's configured
      // phase (absent while the fan stands or the direction is unknown)
      bool dir_in = false;
      if (v->state_machine.peer_direction_in(peer.current_mode, !peer.phase_b, now, dir_in)) {
        p["dir"] = dir_in ? "in" : "out";
      }
      // last_seen_ms can be a few ms ahead of now (packet stamped after the loop's timestamp)
      p["age_s"] = static_cast<int32_t>(age) < 0 ? 0u : age / 1000u;
      p["fresh"] = static_cast<int32_t>(age) < static_cast<int32_t>(fusion_age);
      if (!std::isnan(peer.pid_demand)) p["pid_demand"] = peer.pid_demand;
      if (!std::isnan(peer.fan_rpm)) p["rpm"] = peer.fan_rpm;
      if (!std::isnan(peer.board_temp)) p["board_t"] = peer.board_temp;
      if (!std::isnan(peer.room_temp)) p["room_t"] = peer.room_temp;
      // Air quality shared over ESP-NOW (SCD43 or SGP41 VOC CO2 equivalent, whichever the peer has).
      // The rating uses the same classification as the local card so both agree.
      if (!std::isnan(peer.room_co2) && peer.room_co2 > 0.0f) {
        p["co2"] = peer.room_co2;
        p["co2_rating"] = VentilationLogic::get_co2_classification(peer.room_co2);
      }
      if (!std::isnan(peer.room_humidity)) p["humidity"] = peer.room_humidity;
      // The peer's own inputs (room flags) — shown as icons on its card
      p["presence"] = peer.presence;
      p["window"] = peer.window_open;
      p["ac"] = peer.hvac_ac_active;
      p["nox"] = peer.nox_active;
      p["phase_cfg"] = peer.phase_b ? "B" : "A";  // configured phase (firmware < 0.10.56: always "A")
      if (peer.name[0] != '\0') p["name"] = peer.name.data();  // its "Gerätename" (v16)
      // Link to the peer's dashboard (mDNS, see setup())
      if (!this->host_prefix_.empty()) {
        char host[16];
        std::snprintf(host, sizeof(host), "%02x%02x%02x.local", peer.mac[3], peer.mac[4], peer.mac[5]);
        p["host"] = this->host_prefix_ + host;
      }
    }
  }

#ifdef USE_UPDATE
  if (const auto *u = this->firmware_update_) {
    JsonObject up = doc["update"].to<JsonObject>();
    switch (u->state) {
      case update::UPDATE_STATE_NO_UPDATE:  up["state"] = "current"; break;
      case update::UPDATE_STATE_AVAILABLE:  up["state"] = "available"; break;
      case update::UPDATE_STATE_INSTALLING: up["state"] = "installing"; break;
      default:                              up["state"] = "unknown"; break;  // no successful check yet
    }
    up["latest"] = u->update_info.latest_version;
    up["url"] = u->update_info.release_url;
    if (u->update_info.has_progress) up["progress"] = u->update_info.progress;
    up["error"] = this->firmware_update_status_->status_has_error();  // last check or installation failed
  }
#endif

  {
    std::lock_guard<std::mutex> lock(this->mutex_);
    doc["log_total"] = this->log_.total();  // the page re-reads /log when it changes
  }

  JsonObject sys = doc["sys"].to<JsonObject>();
  sys["version"] = this->project_version_;
  sys["variant"] = this->firmware_variant_;
  sys["uptime_s"] = static_cast<uint32_t>(millis_64() / 1000ULL);
  sys["reset_reason"] = this->reset_reason_;
  sys["host"] = this->host_;
#ifdef USE_WIFI
  if (wifi::global_wifi_component != nullptr && wifi::global_wifi_component->is_connected()) {
    sys["rssi"] = wifi::global_wifi_component->wifi_rssi();
  }
#endif
#ifdef USE_ESP32
  sys["heap_free"] = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  sys["heap_min"] = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
#endif

  std::string out;
  serializeJson(doc, out);
  return out;
}

// Room climate: effective CO2 (may be a VOC CO2 equivalent), temperature /
// humidity of the sensor board at H2 (SCD43 or SHT45)
float WrgDashboard::room_co2_() const {
  return sensor_value(this->effective_co2_ != nullptr ? this->effective_co2_ : this->scd41_co2_);
}
float WrgDashboard::room_temperature_() const { return sensor_value(this->scd41_temperature_); }
float WrgDashboard::room_humidity_() const { return sensor_value(this->scd41_humidity_); }

/**
 * @brief   Serializes the static limits of the writable settings (runs once).
 * @details numbers: [min, max, step] from the entity traits, selects: their
 *          options, times: the keys of the "HH:MM" settings, texts: [min, max] length in bytes, buttons: their keys,
 *          defaults: the factory values of the `defaults:` option (setup
 *          wizard; a select's default is its option index), room_wide: the
 *          keys of the room-wide settings (room_settings.h) — so the UI never
 *          duplicates the YAML ranges, defaults and the room-wide list.
 */
std::string WrgDashboard::build_meta_json_() {
  JsonDocument doc;
  JsonObject numbers = doc["numbers"].to<JsonObject>();
  for (const auto &e : this->numbers_) {
    JsonArray r = numbers[e.key].to<JsonArray>();
    r.add(e.entity->traits.get_min_value());
    r.add(e.entity->traits.get_max_value());
    r.add(e.entity->traits.get_step());
  }
  JsonObject selects = doc["selects"].to<JsonObject>();
  for (const auto &e : this->selects_) {
    JsonArray opts = selects[e.key].to<JsonArray>();
    for (const char *opt : e.entity->traits.get_options()) opts.add(opt);
  }
  JsonArray times = doc["times"].to<JsonArray>();
#ifdef USE_DATETIME_TIME
  for (const auto &e : this->times_) times.add(e.key);
#endif
  JsonObject texts = doc["texts"].to<JsonObject>();
#ifdef USE_TEXT
  for (const auto &e : this->texts_) {
    JsonArray r = texts[e.key].to<JsonArray>();
    r.add(e.entity->traits.get_min_length());
    r.add(e.entity->traits.get_max_length());
  }
#endif
  JsonArray buttons = doc["buttons"].to<JsonArray>();
#ifdef USE_BUTTON
  for (const auto &e : this->buttons_) buttons.add(e.key);
#endif
  JsonObject defaults = doc["defaults"].to<JsonObject>();
  for (const auto &d : this->defaults_) defaults[d.first] = d.second;
  // Keys of the room-wide settings (RAUMWEIT badges), from the registry the
  // ESP-NOW adoption uses — the page keeps no list of its own.
  JsonArray room_wide = doc["room_wide"].to<JsonArray>();
  for (const auto &rs : ventosync::settings::ROOM_SETTINGS) room_wide.add(std::string(rs.key));
  std::string out;
  serializeJson(doc, out);
  return out;
}

/**
 * @brief   Searches the network for other VentoSync devices when a client asked for them (runs in loop()).
 * @details mDNS instead of ESP-NOW: the radio only reaches devices in range, on the same Wi-Fi channel and
 *          with the same room key. Every ESPHome device announces _esphomelib._tcp with its project name.
 */
void WrgDashboard::search_house_(uint32_t now) {
#if defined(USE_ESP32) && defined(USE_MDNS)
  std::vector<HouseDevice> found;
  if (this->house_search_ == nullptr) {
    {
      std::lock_guard<std::mutex> lock(this->mutex_);
      if (!this->house_searching_) return;
    }
    this->house_search_ = mdns_query_async_new(nullptr, "_esphomelib", "_tcp", MDNS_TYPE_PTR, HOUSE_SEARCH_MS,
                                               HOUSE_MAX_ANSWERS, nullptr);
    if (this->house_search_ != nullptr) return;  // else: no network, answered with what is known
  } else {
    mdns_result_t *results = nullptr;
    if (!mdns_query_async_get_results(this->house_search_, 0, &results, nullptr)) return;  // still running
    const std::string own = App.get_name().str();
    for (const mdns_result_t *r = results; r != nullptr; r = r->next) {
      HouseDevice d{r->hostname != nullptr ? r->hostname : "", "", "", now};
      bool ours = false;
      for (size_t i = 0; i < r->txt_count; i++) {
        if (r->txt[i].key == nullptr || r->txt[i].value == nullptr) continue;
        if (std::strcmp(r->txt[i].key, "project_name") == 0) ours = std::strcmp(r->txt[i].value, HOUSE_PROJECT) == 0;
        if (std::strcmp(r->txt[i].key, "project_version") == 0) d.version = r->txt[i].value;
      }
      for (const mdns_ip_addr_t *a = r->addr; a != nullptr && d.ip.empty(); a = a->next) {
        if (a->addr.type != ESP_IPADDR_TYPE_V4) continue;
        uint8_t b[4];
        std::memcpy(b, &a->addr.u_addr.ip4.addr, sizeof(b));  // network byte order
        char ip[16];
        std::snprintf(ip, sizeof(ip), "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
        d.ip = ip;
      }
      if (ours && !d.host.empty() && !d.ip.empty() && d.host != own) found.push_back(std::move(d));
    }
    mdns_query_results_free(results);
    mdns_query_async_delete(this->house_search_);
    this->house_search_ = nullptr;
  }

  std::lock_guard<std::mutex> lock(this->mutex_);
  for (auto &d : this->house_) {
    // Found again, or its address now belongs to another device: the new entry replaces it
    const bool replaced = std::any_of(found.begin(), found.end(),
                                      [&d](const HouseDevice &f) { return f.host == d.host || f.ip == d.ip; });
    if (!replaced && now - d.seen_ms < HOUSE_KEEP_MS) found.push_back(std::move(d));
  }
  this->house_ = std::move(found);
  this->house_searching_ = false;
  this->house_searched_ = true;
  this->house_done_ms_ = now;
#endif
}

/**
 * @brief   Serves the other devices of the house (GET /house) and starts a search if the last one is too old.
 * @details `searching` is true until the result is complete; the page asks again meanwhile.
 */
void WrgDashboard::handle_house_(AsyncWebServerRequest *request) {
  JsonDocument doc;
  {
    std::lock_guard<std::mutex> lock(this->mutex_);
#if defined(USE_ESP32) && defined(USE_MDNS)
    if (!this->house_searched_ || millis() - this->house_done_ms_ >= HOUSE_REUSE_MS) this->house_searching_ = true;
#endif
    doc["searching"] = this->house_searching_;
    JsonArray devices = doc["devices"].to<JsonArray>();
    for (const auto &d : this->house_) {
      JsonObject o = devices.add<JsonObject>();
      o["host"] = d.host;
      o["ip"] = d.ip;
      o["version"] = d.version;
    }
  }
  std::string out;
  serializeJson(doc, out);
  request->send(200, "application/json", out.c_str());
}

/**
 * @brief   Passes a request on to another device of the house.
 * @details GET /peer?ip=…&path=state|meta reads its values, POST /peer (ip, id, val) changes a setting. The page
 *          only ever talks to its own device, so the protection against other web sites stays complete on
 *          every device. Only addresses found by search_house_() are contacted, and only settings are
 *          written (never names, room, device ID, keys, buttons or updates). Answers the other device's status, 504 if it is silent.
 */
void WrgDashboard::handle_peer_(AsyncWebServerRequest *request) {
  const bool write = request->method() == HTTP_POST;
  if (write && !request->hasHeader(CSRF_HEADER)) {
    request->send(403, "text/plain", "Missing X-VentoSync header");
    return;
  }
  const auto param = [request](const char *name) {
    return request->hasParam(name) ? std::string(request->getParam(name)->value().c_str()) : std::string();
  };
  const std::string ip = param("ip");
  bool known = false;
  {
    std::lock_guard<std::mutex> lock(this->mutex_);
    for (const auto &d : this->house_) known = known || d.ip == ip;
  }
  if (!known) {
    request->send(404, "text/plain", "Unknown device");
    return;
  }
  const char *path = "/set";
  std::string form;
  if (write) {
    const std::string id = param("id"), val = param("val");
    if (!this->is_setting_key_(id) || id.rfind("config_", 0) == 0 || val.empty() || val.size() > MAX_VALUE_LEN) {
      request->send(400, "text/plain", "Invalid parameter");
      return;
    }
    form = "id=" + id + "&val=" + ventosync::peer_http::url_encode(val);
  } else {
    const std::string what = param("path");
    if (what != "state" && what != "meta") {
      request->send(400, "text/plain", "Invalid parameter");
      return;
    }
    path = what == "state" ? "/state" : "/meta";
  }

  std::string body;
  const int status = ventosync::peer_http::request(ip, peer_port, path, form, body);
  if (status == 0) {
    httpd_req_t *req = *request;
    httpd_resp_set_status(req, "504 Gateway Timeout");  // request->send() knows no 504
    httpd_resp_set_type(req, "text/plain");
    httpd_resp_send(req, "No answer", HTTPD_RESP_USE_STRLEN);
    return;
  }
  const bool json = status == 200 && !write;
  request->send(status, json ? "application/json" : "text/plain", body.c_str());
}

/**
 * @brief   Handles POST /set (form fields id, val) to change a setting.
 * @details CSRF protection: POST only, X-VentoSync header required, same
 *          origin. Only keys of configured writable entities are accepted;
 *          the change is queued for loop().
 * @param[in] request  The incoming AsyncWebServerRequest.
 */
void WrgDashboard::handle_set_(AsyncWebServerRequest *request) {
  if (request->method() != HTTP_POST) {
    // request->send() knows no 405 and would answer 500
    httpd_req_t *req = *request;
    httpd_resp_set_status(req, "405 Method Not Allowed");
    httpd_resp_set_type(req, "text/plain");
    httpd_resp_send(req, "POST required", HTTPD_RESP_USE_STRLEN);
    return;
  }
  if (!request->hasHeader(CSRF_HEADER)) {
    request->send(403, "text/plain", "Missing X-VentoSync header");
    return;
  }
  if (!request->hasParam("id") || !request->hasParam("val")) {
    request->send(400, "text/plain", "Missing parameters");
    return;
  }

  std::string id(request->getParam("id")->value().c_str());
  std::string val(request->getParam("val")->value().c_str());

  if (val.size() > MAX_VALUE_LEN) {
    request->send(400, "text/plain", "Value too long");
    return;
  }

  if (!this->is_writable_key_(id)) {
    ESP_LOGW(TAG, "Blocked invalid parameter from dashboard: %s", id.c_str());
    request->send(400, "text/plain", "Invalid parameter");
    return;
  }

  if (this->is_time_key_(id) && ventosync::night::parse_time(val) < 0) {
    request->send(400, "text/plain", "Invalid value");
    return;
  }

  DashboardAction a;
  a.key = std::move(id);
  a.s_value = val;
  char *end = nullptr;
  a.f_value = std::strtof(val.c_str(), &end);
  if (end == val.c_str() || !std::isfinite(a.f_value)) {
    a.f_value = NAN;  // only selects, times and texts take non-numeric values
    bool takes_text = this->is_text_key_(a.key) || this->is_time_key_(a.key);
    for (const auto &e : this->selects_) takes_text = takes_text || a.key == e.key;
    if (!takes_text) {
      request->send(400, "text/plain", "Invalid value");
      return;
    }
  }

  {
    std::lock_guard<std::mutex> lock(this->mutex_);
    if (this->action_queue_.size() >= MAX_PENDING_ACTIONS) {
      this->dropped_actions_++;
      request->send(503, "text/plain", "Busy");
      return;
    }
    this->action_queue_.push_back(std::move(a));
  }
  request->send(200, "text/plain", "OK");
}

} // namespace wrg_dashboard
} // namespace esphome
