// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        fake_web.h
// Description: ESPHome web server, httpd and ArduinoJson replacements for the web dashboard.
// Author:      Thomas Engeroff
// Created:     2026-12-26
// Modified:    2027-01-01
// ==========================================================================
#pragma once

/// Included by fake_esphome.h. Only what components/wrg_dashboard uses.

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <string_view>
#include <utility>

// --- ArduinoJson -------------------------------------------------------------
namespace fake {
struct Json {
  enum { VALUE, OBJECT, ARRAY } kind = VALUE;
  std::string text = "null";
  std::vector<std::pair<std::string, std::unique_ptr<Json>>> children;

  Json &member(const std::string &key) {
    kind = OBJECT;
    for (auto &c : children) if (c.first == key) return *c.second;
    return append(key);
  }
  Json &append(const std::string &key = "") {
    if (kind == VALUE) kind = ARRAY;
    children.emplace_back(key, std::make_unique<Json>());
    return *children.back().second;
  }
  void set(bool v) { text = v ? "true" : "false"; }
  void set(const std::string &v) {
    text = "\"";
    for (const char c : v) {
      if (c == '"' || c == '\\') text += '\\';
      if (static_cast<unsigned char>(c) < 0x20) {
        char esc[8];
        snprintf(esc, sizeof(esc), "\\u%04x", c);
        text += esc;
      } else {
        text += c;
      }
    }
    text += '"';
  }
  void set(const char *v) { set(std::string(v)); }
  template<typename T> std::enable_if_t<std::is_arithmetic_v<T>> set(T v) {
    if constexpr (std::is_floating_point_v<T>) {
      char number[32];
      snprintf(number, sizeof(number), "%.7g", static_cast<double>(v));
      text = std::isfinite(v) ? number : "null";
    } else {
      text = std::to_string(v);
    }
  }
  void write(std::string &out) const {
    if (kind == VALUE) { out += text; return; }
    out += kind == OBJECT ? '{' : '[';
    for (size_t i = 0; i < children.size(); i++) {
      if (i > 0) out += ',';
      if (kind == OBJECT) out += '"' + children[i].first + "\":";
      children[i].second->write(out);
    }
    out += kind == OBJECT ? '}' : ']';
  }
};
}  // namespace fake

struct JsonObject;
struct JsonVariant {
  fake::Json *node;
  template<typename T> void operator=(const T &v) { node->set(v); }
  template<typename T> T to() {
    node->kind = T::KIND;
    return T{node};
  }
};
struct JsonObject {
  static constexpr auto KIND = fake::Json::OBJECT;
  fake::Json *node;
  JsonVariant operator[](const std::string &key) { return {&node->member(key)}; }
};
struct JsonArray {
  static constexpr auto KIND = fake::Json::ARRAY;
  fake::Json *node;
  template<typename T> void add(const T &v) { node->append().set(v); }
  template<typename T> T add() {
    fake::Json &child = node->append();
    child.kind = T::KIND;
    return T{&child};
  }
};
struct JsonDocument {
  fake::Json root;
  JsonVariant operator[](const std::string &key) { return {&root.member(key)}; }
};
inline void serializeJson(const JsonDocument &doc, std::string &out) { doc.root.write(out); }

// --- httpd -------------------------------------------------------------------
using httpd_handle_t = void *;
using httpd_send_func_t = int (*)(httpd_handle_t, int, const char *, size_t, int);
constexpr int HTTPD_SOCK_ERR_FAIL = -1, HTTPD_SOCK_ERR_INVALID = -2, HTTPD_SOCK_ERR_TIMEOUT = -3;
constexpr const char *HTTPD_200 = "200 OK";
constexpr ssize_t HTTPD_RESP_USE_STRLEN = -1;
enum http_method { HTTP_GET = 1, HTTP_POST = 3 };

struct httpd_req_t {
  httpd_handle_t handle = nullptr;
  void *sess_ctx = nullptr;
  void (*free_ctx)(void *) = nullptr;
  int fd = -1;
  sim::HttpResponse *response = nullptr;
};
namespace fake {
/// Open keep-alive connections (Server-Sent Events): our end of a socket pair.
struct Connection {
  void *ctx;
  void (*free_ctx)(void *);
  httpd_send_func_t send = nullptr;
  size_t max_send = SIZE_MAX;  ///< Room in the TCP send buffer
};
inline std::map<int, Connection> connections;
inline std::vector<int> closing;  ///< httpd closes sockets in its own task, later
/// The httpd task: frees the sessions of sockets that are to be closed.
inline void httpd_task() {
  for (const auto &[fd, connection] : connections) {
    char c;
    if (recv(fd, &c, 1, MSG_PEEK | MSG_DONTWAIT) == 0) closing.push_back(fd);  // closed by the client
  }
  for (const int fd : std::exchange(closing, {})) {
    const auto it = connections.find(fd);
    if (it == connections.end()) continue;
    it->second.free_ctx(it->second.ctx);
    connections.erase(it);
    close(fd);
  }
}
}  // namespace fake
inline esp_err_t httpd_resp_set_status(httpd_req_t *r, const char *status) { r->response->status = std::atoi(status); return ESP_OK; }
inline esp_err_t httpd_resp_set_type(httpd_req_t *r, const char *type) { r->response->type = type; return ESP_OK; }
inline esp_err_t httpd_resp_set_hdr(httpd_req_t *r, const char *key, const char *value) {
  r->response->headers[key] = value;
  return ESP_OK;
}
inline esp_err_t httpd_resp_send_chunk(httpd_req_t *r, const char *data, size_t size) {
  if (r->fd < 0) return ESP_FAIL;  // client already gone
  r->response->body.append(data, size);
  return ESP_OK;
}
inline esp_err_t httpd_resp_send(httpd_req_t *r, const char *data, ssize_t size) {
  r->response->body = size == HTTPD_RESP_USE_STRLEN ? std::string(data) : std::string(data, static_cast<size_t>(size));
  return ESP_OK;
}
inline int httpd_req_to_sockfd(httpd_req_t *r) { return r->fd; }
inline esp_err_t httpd_sess_set_send_override(httpd_handle_t, int fd, httpd_send_func_t fn) {
  fake::connections[fd].send = fn;
  return ESP_OK;
}
inline int httpd_socket_send(httpd_handle_t hd, int fd, const char *data, size_t size, int flags) {
  const auto it = fake::connections.find(fd);
  if (it == fake::connections.end()) return HTTPD_SOCK_ERR_INVALID;
  return it->second.send(hd, fd, data, std::min(size, it->second.max_send), flags | MSG_NOSIGNAL);
}
inline esp_err_t httpd_sess_trigger_close(httpd_handle_t, int fd) { fake::closing.push_back(fd); return ESP_OK; }

// --- mDNS (espressif/mdns 1.16) ------------------------------------------------
enum { ESP_IPADDR_TYPE_V4 = 0, ESP_IPADDR_TYPE_V6 = 6 };
constexpr uint16_t MDNS_TYPE_PTR = 0x000C;
struct mdns_ip_addr_t {
  struct { struct { struct { uint32_t addr; } ip4; } u_addr; int type; } addr;
  mdns_ip_addr_t *next;
};
struct mdns_txt_item_t { const char *key, *value; };
struct mdns_result_t {
  mdns_result_t *next;
  const char *hostname;
  mdns_txt_item_t *txt;
  size_t txt_count;
  mdns_ip_addr_t *addr;
};
struct mdns_search_once_t { uint32_t start, timeout; };
namespace fake {
inline std::vector<sim::MdnsAnswer> mdns_answers;
inline bool mdns_running = true;
inline int mdns_searches = 0, mdns_open = 0;  ///< Started / not freed (searches and results)
}  // namespace fake
inline mdns_search_once_t *mdns_query_async_new(const char *, const char *service, const char *proto, uint16_t type,
                                                uint32_t timeout, size_t max_results, void *) {
  if (!fake::mdns_running || std::string(service) + proto != "_esphomelib_tcp" || type != MDNS_TYPE_PTR || max_results == 0) return nullptr;
  fake::mdns_searches++;
  fake::mdns_open++;
  return new mdns_search_once_t{fake::host->millis(), timeout};
}
inline bool mdns_query_async_get_results(mdns_search_once_t *search, uint32_t, mdns_result_t **results, uint8_t *) {
  if (fake::host->millis() - search->start < search->timeout) return false;
  *results = nullptr;
  for (const auto &a : fake::mdns_answers) {
    auto *r = new mdns_result_t{*results, a.host.empty() ? nullptr : a.host.c_str(), new mdns_txt_item_t[3], 3, nullptr};
    r->txt[0] = {"project_name", a.project.c_str()};
    r->txt[1] = {"project_version", a.version.c_str()};
    r->txt[2] = {"flag", nullptr};
    if (!a.ip.empty()) r->addr = new mdns_ip_addr_t{{{{inet_addr(a.ip.c_str())}}, ESP_IPADDR_TYPE_V4}, nullptr};
    r->addr = new mdns_ip_addr_t{{{{0}}, ESP_IPADDR_TYPE_V6}, r->addr};
    *results = r;
  }
  return true;
}
inline void mdns_query_async_delete(mdns_search_once_t *search) { delete search; fake::mdns_open--; }
inline void mdns_query_results_free(mdns_result_t *results) {
  while (results != nullptr) {
    mdns_result_t *next = results->next;
    for (auto *a = results->addr; a != nullptr;) { auto *n = a->next; delete a; a = n; }
    delete[] results->txt;
    delete results;
    results = next;
  }
}

// --- ESPHome web server --------------------------------------------------------
namespace fake {
/// AsyncWebServerRequest::init_response_() of ESPHome 2026.12.2: other codes leave the device as 500.
inline int sent_status(int code) {
  for (const int known : {200, 204, 400, 401, 403, 404, 409, 422, 503}) if (code == known) return code;
  return 500;
}
}  // namespace fake
namespace esphome {
class AsyncWebServerResponse {
 public:
  void addHeader(const char *key, const char *value) { response.headers[key] = value; }
  sim::HttpResponse response;
};
class AsyncWebParameter {
 public:
  const std::string &value() const { return text; }
  std::string text;
};
class AsyncWebServerRequest {
 public:
  static constexpr size_t URL_BUF_SIZE = 256;
  AsyncWebServerRequest(const sim::HttpRequest &request, httpd_req_t *raw) : request_(request), raw_(raw) {
    for (const auto &[key, value] : request.params) params_[key] = {value};
  }
  http_method method() const { return request_.method == "GET" ? HTTP_GET : HTTP_POST; }
  std::string_view url_to(char (&)[URL_BUF_SIZE]) const { return request_.path; }
  std::optional<std::string> get_header(const char *name) const {
    const auto it = request_.headers.find(name);
    return it == request_.headers.end() ? std::nullopt : std::optional(it->second);
  }
  bool hasHeader(const char *name) const { return request_.headers.count(name) > 0; }
  bool hasParam(const char *name) const { return params_.count(name) > 0; }
  AsyncWebParameter *getParam(const char *name) { return &params_.at(name); }
  void send(int code, const char *type, const char *content) { *raw_->response = {fake::sent_status(code), type, content, {}}; }
  void send(AsyncWebServerResponse *r) {
    *raw_->response = r->response;
    delete r;
  }
  AsyncWebServerResponse *beginResponse(int code, const char *type, const uint8_t *data, size_t size) {
    auto *r = new AsyncWebServerResponse();
    r->response = {fake::sent_status(code), type, std::string(reinterpret_cast<const char *>(data), size), {}};
    return r;
  }
  operator httpd_req_t *() const { return raw_; }

 private:
  const sim::HttpRequest &request_;
  httpd_req_t *raw_;
  std::map<std::string, AsyncWebParameter> params_;
};
class AsyncWebHandler {
 public:
  virtual ~AsyncWebHandler() = default;
  virtual bool canHandle(AsyncWebServerRequest *) const { return false; }
  virtual void handleRequest(AsyncWebServerRequest *) {}
  virtual bool isRequestHandlerTrivial() const { return true; }
};
namespace web_server_base {
class WebServerBase {
 public:
  void add_handler(AsyncWebHandler *handler) { handlers.push_back(handler); }
  std::vector<AsyncWebHandler *> handlers;
};
}  // namespace web_server_base

struct Application {
  const std::string &str() const { return name; }
  const Application &get_name() const { return *this; }
  bool is_name_add_mac_suffix_enabled() const { return true; }
  std::string name;
};
inline Application App;
}  // namespace esphome

constexpr int MALLOC_CAP_INTERNAL = 0;
inline size_t heap_caps_get_free_size(int) { return 180000; }
inline size_t heap_caps_get_minimum_free_size(int) { return 120000; }
