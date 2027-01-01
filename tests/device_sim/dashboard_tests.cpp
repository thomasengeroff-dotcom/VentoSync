// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        dashboard_tests.cpp
// Description: Tests of the web dashboard server (components/wrg_dashboard) over its HTTP interface.
// Author:      Thomas Engeroff
// Created:     2026-12-26
// Modified:    2027-01-01
// ==========================================================================

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <set>
#include <thread>

#include "room.h"

namespace {

constexpr const char *ORIGINAL_FAN = "VentoMaxx Original (ebm-papst 4412)";

/// A JSON document as path -> value ("peers.0.name" -> "Bad"). Strings without quotes.
class Json {
 public:
  explicit Json(std::string text) : text_(std::move(text)) {
    value("");
    CHECK_MSG(pos_ == text_.size(), "invalid JSON at " + std::to_string(pos_) + ": " + text_.substr(0, 200));
  }
  bool has(const std::string &path) const { return values.count(path) > 0; }
  std::string at(const std::string &path) const {
    const auto it = values.find(path);
    return it == values.end() ? "(missing " + path + ")" : it->second;
  }
  float number(const std::string &path) const {
    CHECK_MSG(has(path) && at(path) != "null", path + " = " + at(path));
    return std::strtof(at(path).c_str(), nullptr);
  }
  /// Names (or indices) directly below a path.
  std::vector<std::string> keys(const std::string &path) const {
    const auto it = children.find(path);
    return it == children.end() ? std::vector<std::string>{} : it->second;
  }
  std::map<std::string, std::string> values;
  std::map<std::string, std::vector<std::string>> children;

 private:
  char peek() const { return pos_ < text_.size() ? text_[pos_] : '\0'; }
  std::string string() {
    std::string out;
    for (pos_++; peek() != '"' && peek() != '\0'; pos_++) {
      if (peek() == '\\') pos_++;
      out += peek();
    }
    pos_++;
    return out;
  }
  void value(const std::string &path) {
    if (peek() == '"') {
      values[path] = string();
    } else if (peek() == '{' || peek() == '[') {
      const bool object = peek() == '{';
      auto &names = children[path];
      while (++pos_, peek() != '}' && peek() != ']' && peek() != '\0') {
        names.push_back(object ? string() : std::to_string(names.size()));
        if (object) pos_++;  // colon
        value(path.empty() ? names.back() : path + "." + names.back());
        if (peek() != ',') break;
      }
      pos_++;
    } else {
      const size_t end = std::min(text_.find_first_of(",]}", pos_), text_.size());
      values[path] = text_.substr(pos_, end - pos_);
      pos_ = end;
    }
  }
  std::string text_;
  size_t pos_ = 0;
};

HttpResponse get(Node &n, const std::string &path, const std::map<std::string, std::string> &headers = {}) {
  return n->http({"GET", path, headers, {}});
}
/// POST /set the way the page sends it.
HttpResponse set(Node &n, const std::string &id, const std::string &value) {
  return n->http({"POST", "/set", {{"X-VentoSync", "1"}}, {{"id", id}, {"val", value}}});
}
/// Fresh /state, polled like the page does it.
Json state(Room &r, Node &n) {
  get(n, "/state");
  r.run(1200);
  const auto response = get(n, "/state");
  CHECK_EQ(response.status, 200);
  return Json(response.body);
}
Json meta(Node &n) {
  const auto response = get(n, "/meta");
  CHECK_EQ(response.status, 200);
  return Json(response.body);
}

/// A browser's EventSource.
struct Stream {
  explicit Stream(Node &n, int send_buffer = 0) { response = n->http_stream({"GET", "/stream", {}, {}}, fd, send_buffer); }
  Stream(const Stream &) = delete;
  ~Stream() { disconnect(); }
  void disconnect() {
    if (fd >= 0) close(fd);
    fd = -1;
  }
  /// Everything received since the last call; sets `closed` if the server hung up.
  std::string read() {
    std::string out;
    char buffer[4096];
    ssize_t n;
    while ((n = recv(fd, buffer, sizeof(buffer), MSG_DONTWAIT)) > 0) out.append(buffer, static_cast<size_t>(n));
    closed = n == 0;
    return out;
  }
  int fd = -1;
  bool closed = false;
  HttpResponse response;
};
/// The data of all events; checks the chunk framing (length line, CRLF).
std::vector<std::string> events(const std::string &raw) {
  std::vector<std::string> out;
  for (size_t pos = 0; pos < raw.size();) {
    const size_t line = raw.find("\r\n", pos);
    CHECK(line != std::string::npos);
    const size_t size = std::stoul(raw.substr(pos, line - pos), nullptr, 16);
    const std::string body = raw.substr(line + 2, size);
    CHECK_EQ(body.size(), size);
    CHECK(raw.substr(line + 2 + size, 2) == "\r\n");
    const std::string head = "event: state\ndata: ";
    CHECK(body.substr(0, head.size()) == head);
    CHECK(body.substr(size - 2) == "\n\n");
    out.push_back(body.substr(head.size(), size - head.size() - 2));
    pos = line + 2 + size + 2;
  }
  return out;
}

}  // namespace

// === Pages and access rules ====================================================

SIM_TEST(web_page_is_served_compressed_and_never_cached) {
  Room r(1);
  for (const char *path : {"/", "/ui"}) {
    const auto page = get(r.master(), path);
    CHECK_EQ(page.status, 200);
    CHECK(page.type == "text/html");
    CHECK(page.body == std::string(std::begin(DASHBOARD_PAGE), std::end(DASHBOARD_PAGE)));
    CHECK(page.headers.at("Content-Encoding") == "gzip");
    CHECK(page.headers.at("Cache-Control").find("no-store") != std::string::npos);
  }
  // Everything else belongs to the ESPHome web server
  for (const char *path : {"/events", "/update", "/state/", "/STATE", ""}) CHECK_EQ(get(r.master(), path).status, 0);
  CHECK_EQ(r.master()->http({"POST", "/state", {}, {}}).status, 0);
}

SIM_TEST(web_rejects_requests_of_other_sites) {
  Room r(1);
  Node &n = r.master();
  state(r, n);
  const std::string host = "ventosync-000001.local";
  for (const char *path : {"/state", "/meta", "/history", "/log", "/house"}) {
    CHECK_EQ(get(n, path, {{"Host", host}, {"Origin", "http://" + host}}).status, 200);
    CHECK_EQ(get(n, path, {{"Host", host}, {"Origin", ""}}).status, 200);
    for (const char *origin : {"http://evil.example", "http://ventosync-000001.local.evil.example", "null", "ventosync-000001.local"}) {
      CHECK_MSG(get(n, path, {{"Host", host}, {"Origin", origin}}).status == 403, std::string(path) + " from " + origin);
    }
    CHECK_EQ(get(n, path, {{"Origin", "http://" + host}}).status, 403);  // no Host header
  }
  const auto forged = n->http({"POST", "/set", {{"X-VentoSync", "1"}, {"Host", host}, {"Origin", "http://evil.example"}},
                               {{"id", "luefter_modus"}, {"val", MODES[AUS]}}});
  CHECK_EQ(forged.status, 403);
  // A plain form of another site cannot set the header
  CHECK_EQ(n->http({"POST", "/set", {}, {{"id", "luefter_modus"}, {"val", MODES[AUS]}}}).status, 403);
  CHECK_EQ(n->http({"GET", "/set", {{"X-VentoSync", "1"}}, {{"id", "luefter_modus"}, {"val", MODES[AUS]}}}).status, 405);
  r.run(2 * SECOND);
  CHECK_MODE(r, AUTO);
}

SIM_TEST(web_rejects_invalid_values) {
  Room r(1);
  Node &n = r.master();
  const Json before = state(r, n);
  auto post = [&](const std::map<std::string, std::string> &params) {
    return n->http({"POST", "/set", {{"X-VentoSync", "1"}}, params}).status;
  };
  CHECK_EQ(post({}), 400);
  CHECK_EQ(post({{"id", "vent_timer"}}), 400);
  CHECK_EQ(post({{"val", "5"}}), 400);
  CHECK_EQ(set(n, "room_co2", "400").status, 400);  // read-only
  CHECK_EQ(set(n, "max_led_brightness", "50").status, 400);
  CHECK_EQ(set(n, "", "1").status, 400);
  for (const char *value : {"", "abc", "nan", "inf", "-inf"}) {
    CHECK_MSG(set(n, "auto_co2_threshold", value).status == 400, value);
    CHECK_MSG(set(n, "child_lock", value).status == 400, value);
  }
  CHECK_EQ(set(n, "device_name", std::string(65, 'x')).status, 400);
  // Accepted for dispatch, but rejected by the entity
  CHECK_EQ(set(n, "device_name", std::string(32, 'x')).status, 200);
  CHECK_EQ(set(n, "luefter_modus", "Turbo").status, 200);
  for (const auto &key : meta(n).keys("numbers")) {
    for (const float outside : {meta(n).number("numbers." + key + ".0") - 1, meta(n).number("numbers." + key + ".1") + 1}) {
      CHECK_EQ(set(n, key, show(outside)).status, 200);
      r.run(200);
    }
  }
  r.run(3 * SECOND);
  const Json after = state(r, n);
  for (const char *kind : {"numbers", "selects", "texts"}) {
    for (const auto &key : meta(n).keys(kind)) CHECK_MSG(after.at(key) == before.at(key), key + ": " + after.at(key));
  }
}

SIM_TEST(web_flood_of_changes_is_limited) {
  Room r(1);
  Node &n = r.master();
  int accepted = 0, busy = 0;
  for (int i = 0; i < 40; i++) {
    const int status = set(n, "vent_timer", std::to_string(i)).status;
    accepted += status == 200;
    busy += status == 503;
  }
  CHECK_EQ(accepted, 16);
  CHECK_EQ(busy, 24);
  r.run(2 * SECOND);
  CHECK(n.logged("24 request(s) rejected"));
  CHECK(shows(n->number("vent_timer"), 15));  // the accepted ones in their order
  CHECK_EQ(set(n, "vent_timer", "30").status, 200);
  r.run(2 * SECOND);
  CHECK(shows(n->number("vent_timer"), 30));
}

// === Settings ==================================================================

SIM_TEST(web_every_number_can_be_set_over_its_whole_range) {
  Room r(1);
  Node &n = r.master();
  n->select_mode(MODES[WRG]);
  r.run(3 * SECOND);
  const Json limits = meta(n);
  CHECK(limits.keys("numbers").size() >= 17);
  for (const auto &key : limits.keys("numbers")) {
    for (const char *limit : {".0", ".1"}) {
      const float value = limits.number("numbers." + key + limit);
      CHECK_EQ(set(n, key, show(value)).status, 200);
      r.run(2 * SECOND);
      CHECK_MSG(shows(state(r, n).number(key), static_cast<int>(value)), key + " = " + state(r, n).at(key) + ", set to " + show(value));
    }
  }
}

SIM_TEST(web_every_option_and_switch_can_be_selected) {
  Room r(1);
  Node &n = r.master();
  const Json limits = meta(n);
  CHECK_EQ(limits.keys("selects").size(), 4u);
  for (const auto &key : limits.keys("selects")) {
    for (const auto &index : limits.keys("selects." + key)) {
      const std::string option = limits.at("selects." + key + "." + index);
      CHECK_EQ(set(n, key, option).status, 200);
      r.run(2 * SECOND);
      CHECK_MSG(state(r, n).at(key) == option, key + " = " + state(r, n).at(key) + ", set to " + option);
    }
  }
  for (const char *key : {"hvac_enabled", "nox_boost", "child_lock", "ignore_window_guard", "peer_check", "setup_done"}) {
    for (const char *on : {"1", "0", "1"}) {
      CHECK_EQ(set(n, key, on).status, 200);
      r.run(SECOND);
      CHECK_MSG(state(r, n).at(key) == (*on == '1' ? "true" : "false"), std::string(key) + " set to " + on);
    }
  }
  CHECK_EQ(set(n, "device_name", "Bad \"Süd\" <1>").status, 200);
  r.run(SECOND);
  CHECK(state(r, n).at("device_name") == "Bad \"Süd\" <1>");
}

// The longest option (35 bytes): rejected as "Value too long" until 1.1.10.
SIM_TEST(web_original_fan_can_be_selected_again) {
  Room r(1);
  Node &n = r.master();
  CHECK_EQ(set(n, "fan_type", "ebm-papst AxiRev 126").status, 200);
  r.run(2 * SECOND);
  CHECK_EQ(set(n, "fan_type", ORIGINAL_FAN).status, 200);
  r.run(2 * SECOND);
  CHECK(state(r, n).at("fan_type") == ORIGINAL_FAN);
}

SIM_TEST(web_mode_and_settings_reach_the_room) {
  Room r(3);
  for (int mode : {WRG, VENT, STOSS, AUS, AUTO}) {
    Node &n = *r.nodes[static_cast<size_t>(mode) % 3];
    CHECK_EQ(set(n, "luefter_modus", MODES[mode]).status, 200);
    r.run(3 * SECOND);
    CHECK_MODE(r, mode);
    for (auto &unit : r.nodes) CHECK(state(r, *unit).at("luefter_modus") == MODES[mode]);
  }
  CHECK_EQ(set(r.slave(), "auto_co2_threshold", "900").status, 200);
  r.run(3 * SECOND);
  for (auto &unit : r.nodes) CHECK(shows(state(r, *unit).number("auto_co2_threshold"), 900));
}

SIM_TEST(web_buttons) {
  Room r(2);
  Node &n = r.master();
  n.sensors.unix_time = 1790000000;
  n->set_sensors(n.sensors);
  CHECK_EQ(meta(n).keys("buttons").size(), 5u);
  n->select_mode(MODES[WRG]);
  r.step_ms = SECOND;
  r.run(9 * HOUR);
  r.step_ms = 50;
  CHECK(n.state().filter_hours > 7.5f);  // counted in steps of 8 h
  CHECK_EQ(set(n, "filter_reset", "1").status, 200);
  r.run(2 * SECOND);
  CHECK(n.state().filter_hours < 0.1f);
  CHECK_EQ(n.state().filter_changed, 1790000000);
  CHECK_EQ(set(n, "force_discovery", "1").status, 200);
  r.run(2 * SECOND);
  CHECK(n.logged("Dashboard pressed button: force_discovery"));
  CHECK(!n.restart_requested);
  CHECK_EQ(set(n, "restart", "1").status, 200);
  r.run(2 * SECOND);
  CHECK(n.restart_requested);
}

SIM_TEST(web_meta_describes_limits_defaults_and_room_wide_settings) {
  Room r(1);
  const Json m = meta(r.master()), s = state(r, r.master());
  const auto room_wide = m.keys("room_wide");
  std::set<std::string> names;
  for (const auto &index : room_wide) names.insert(m.at("room_wide." + index));
  // en_home-assistant-entities.md: these belong to the unit, the others to the room
  for (const char *own : {"config_device_id", "config_room_id", "config_floor_id", "config_phase", "fan_type", "nox_boost_threshold",
                          "device_name", "child_lock", "peer_check"}) {
    CHECK_MSG(names.count(own) == 0, own);
    CHECK_MSG(s.has(own), own);
  }
  for (const char *shared : {"luefter_modus", "auto_co2_threshold", "vacation_mode", "hvac_enabled", "nox_boost"}) {
    CHECK_MSG(names.count(shared) == 1, shared);
  }
  for (const auto &key : m.keys("defaults")) {
    CHECK_MSG(s.has(key), key);
    if (m.values.count("numbers." + key + ".0") == 0) continue;  // option index of a select
    const float value = m.number("defaults." + key);
    CHECK_MSG(value >= m.number("numbers." + key + ".0") && value <= m.number("numbers." + key + ".1"), key);
  }
  CHECK_EQ(m.number("texts.device_name.1"), 31);
}

SIM_TEST(web_room_key_is_write_only) {
  Room r(1);
  Node &n = r.master();
  CHECK_EQ(meta(n).number("texts.room_key.1"), 32);
  CHECK(state(r, n).at("room_key_custom") == "false");
  CHECK_EQ(set(n, "room_key", "K7QM-3XFP-9TRW-2HND").status, 200);
  r.run(2 * SECOND);
  CHECK(state(r, n).at("room_key_custom") == "true");
  CHECK(get(n, "/state").body.find("K7QM") == std::string::npos);
  CHECK(get(n, "/meta").body.find("K7QM") == std::string::npos);
  CHECK(!n.logged("K7QM"));
  for (const auto &[key, value] : n.nvs) {
    CHECK_MSG(std::string(value.begin(), value.end()).find("K7QM") == std::string::npos, key);
  }
  CHECK_EQ(set(n, "room_key", "zu kurz").status, 200);  // rejected by the firmware
  r.run(2 * SECOND);
  CHECK(n.logged("Room key rejected"));
  CHECK(state(r, n).at("room_key_custom") == "true");
  CHECK_EQ(set(n, "room_key", "").status, 200);
  r.run(2 * SECOND);
  CHECK(state(r, n).at("room_key_custom") == "false");
}

SIM_TEST(web_api_key_can_be_reset) {
  Room r(1);
  Node &n = r.master();
  n.nvs["api_key"] = Bytes(32, 0x55);  // set by a Home Assistant that is gone
  CHECK_EQ(set(n, "api_key_reset", "1").status, 200);
  r.run(2 * SECOND);
  CHECK(n.nvs.at("api_key") == Bytes(sizeof(int), 0));
}

SIM_TEST(web_firmware_update) {
  Room r(1);
  Node &n = r.master();
  auto check = [&](const std::string &latest) {
    n.sensors.latest_firmware = latest;
    n->set_sensors(n.sensors);
    CHECK_EQ(set(n, "firmware_check", "1").status, 200);
    r.run(2 * SECOND);
    return state(r, n);
  };
  CHECK(state(r, n).at("update.state") == "unknown");
  CHECK_EQ(set(n, "firmware_install", "1").status, 200);  // nothing to install
  r.run(2 * SECOND);
  CHECK(state(r, n).at("update.state") == "unknown");
  CHECK(check("").at("update.error") == "true");  // GitHub not reachable
  Json s = check("1.2.3");
  CHECK(s.at("update.state") == "current");
  CHECK(s.at("update.error") == "false");
  s = check("1.3.0");
  CHECK(s.at("update.state") == "available");
  CHECK(s.at("update.latest") == "1.3.0");
  CHECK(s.at("update.url").find("/releases/tag/v1.3.0") != std::string::npos);
  CHECK_EQ(set(n, "firmware_install", "1").status, 200);
  r.run(2 * SECOND);
  CHECK(state(r, n).at("update.state") == "installing");
}

// === Displayed values ==========================================================

SIM_TEST(web_state_shows_the_units_values) {
  Room r(1);
  Node &n = r.master();
  n.sensors.co2 = 1200;
  n.sensors.room_temp = 21.5f;
  n.sensors.humidity = 48;
  n.sensors.ntc_out = 3;
  n.sensors.ntc_in = 21;
  n->set_sensors(n.sensors);
  r.run(30 * MINUTE);
  const Json s = state(r, n);
  const Snapshot unit = n.state();
  CHECK(std::abs(s.number("room_co2") - 1200) < 1);
  CHECK(std::abs(s.number("auto_room_co2") - 1200) < 1);
  CHECK(std::abs(s.number("room_temperature") - 21.5f) < 0.1f);
  CHECK(std::abs(s.number("room_humidity") - 48) < 0.5f);
  CHECK(s.at("auto_status") == unit.auto_status);
  CHECK(s.at("auto_reason") == unit.auto_reason);
  CHECK(shows(s.number("fan_intensity_display"), unit.level));
  CHECK(s.at("is_master") == "true");
  CHECK(s.at("device_id") == "1");
  CHECK(s.at("phase") == unit.phase);
  CHECK_EQ(s.keys("peers").size(), 0u);
  CHECK(s.at("outdoor_humidity") == "null");  // not available
  CHECK(s.at("sys.version") == "1.2.3");
  CHECK(s.at("sys.variant") == "ventosync-sim");
  CHECK(s.at("sys.host") == "ventosync-000001.local");
  CHECK(s.at("sys.reset_reason") == "Einschalten");
  CHECK(s.number("sys.uptime_s") > 1800 && s.number("sys.uptime_s") < 1840);
  CHECK(s.at("sys.rssi") == "-58");
  n->set_wifi(false);
  CHECK(!state(r, n).has("sys.rssi"));
  n->select_mode(MODES[WRG]);
  r.run(11 * SECOND);
  CHECK(state(r, n).at("auto_room_co2") == "null");  // the room value belongs to Smart-Automatik
}

SIM_TEST(web_state_shows_the_other_units_of_the_room) {
  Room r(3);
  Node &a = r.master(), &b = r.slave(0), &c = r.slave(1);
  b->set_name("Süd \"2\"");
  b.sensors.co2 = 1600;
  b.sensors.humidity = 55;
  b.sensors.room_temp = 22;
  b.sensors.presence = true;
  b->set_sensors(b.sensors);
  c->push_window(true);
  c->push_ac(true);
  r.run(3 * MINUTE);
  const Json s = state(r, a);
  CHECK_EQ(s.keys("peers").size(), 2u);
  std::string pb, pc;
  for (const auto &i : s.keys("peers")) (s.at("peers." + i + ".device_id") == "2" ? pb : pc) = "peers." + i + ".";
  CHECK(s.at(pb + "name") == "Süd \"2\"");
  CHECK(std::abs(s.number(pb + "co2") - 1600) < 1);
  CHECK(s.at(pb + "co2_rating").size() > 3);
  CHECK(std::abs(s.number(pb + "humidity") - 55) < 1);
  CHECK(s.at(pb + "presence") == "true");
  CHECK(s.at(pb + "window") == "false");
  CHECK(s.at(pb + "phase_cfg") == "B");
  CHECK(s.at(pb + "host") == "ventosync-000002.local");
  CHECK(s.at(pb + "master") == "false");
  CHECK(s.at(pb + "fresh") == "true");
  CHECK(s.number(pb + "age_s") <= 61);
  CHECK(!s.has(pc + "name") && !s.has(pc + "co2") && !s.has(pc + "humidity"));
  CHECK(s.at(pc + "window") == "true");
  CHECK(s.at(pc + "ac") == "true");
  CHECK(s.at(pc + "phase_cfg") == "A");
  CHECK(s.at("room_presence") == "true");
  CHECK(s.at("window_guard") == "true");
  CHECK(s.at("window_paused") == "true");
  const Json from_slave = state(r, b);
  CHECK(from_slave.at("is_master") == "false");
  for (const auto &i : from_slave.keys("peers")) {
    const std::string p = "peers." + i + ".";
    CHECK(from_slave.at(p + "master") == (from_slave.at(p + "device_id") == "1" ? "true" : "false"));
  }
}

SIM_TEST(web_state_direction_of_a_peer_matches_its_fan) {
  Room r(3);
  r.master()->select_mode(MODES[WRG]);
  r.run(20 * SECOND);
  int seen = 0;
  for (int i = 0; i < 40; i++) {
    r.run(5 * SECOND);
    const Json s = state(r, r.master());
    for (const auto &index : s.keys("peers")) {
      const std::string p = "peers." + index + ".";
      const float pwm = (s.at(p + "device_id") == "2" ? r.slave(0) : r.slave(1)).state().pwm;
      if (std::abs(pwm - 0.5f) < 0.15f) continue;  // ramp around the reversal
      seen++;
      const auto cycle = r.master().state();
      const uint32_t pos = cycle.cycle_pos_ms % cycle.cycle_ms;
      if (pos < 8 * SECOND || pos > cycle.cycle_ms - 8 * SECOND) continue;
      CHECK_MSG(s.at(p + "dir") == (pwm > 0.5f ? "in" : "out"), "peer " + s.at(p + "device_id") + " " + s.at(p + "dir"));
    }
  }
  CHECK(seen > 40);
  r.master()->select_mode(MODES[AUS]);
  r.run(3 * SECOND);
  CHECK(!state(r, r.master()).has("peers.0.dir"));
}

SIM_TEST(web_state_marks_and_drops_silent_units) {
  Room r(2);
  r.run(2 * MINUTE);
  r.slave().power_off();
  r.run(4 * MINUTE);
  CHECK(state(r, r.master()).at("peers.0.fresh") == "true");
  r.run(3 * MINUTE);
  CHECK(state(r, r.master()).at("peers.0.fresh") == "false");
  CHECK(state(r, r.master()).number("peers.0.age_s") > 300);
  r.run(9 * MINUTE);
  CHECK_EQ(state(r, r.master()).keys("peers").size(), 0u);
}

SIM_TEST(web_state_reset_reasons_in_german) {
  Room r(1);
  for (const auto &[reason, text] : std::map<int, std::string>{
           {0, "Unbekannt"}, {1, "Einschalten"}, {2, "Reset-Pin"}, {3, "Software-Neustart"}, {4, "Absturz"}, {5, "Watchdog"},
           {6, "Watchdog"}, {7, "Watchdog"}, {8, "Deep Sleep"}, {9, "Unterspannung"}, {11, "USB"}}) {
    r.master().power_off();
    r.master().power_on(0, reason);
    r.run(5 * SECOND);
    CHECK_MSG(state(r, r.master()).at("sys.reset_reason") == text, text);
  }
}

SIM_TEST(web_state_is_only_built_for_clients_and_never_old) {
  Room r(1);
  Node &n = r.master();
  CHECK_EQ(get(n, "/state").status, 503);  // nobody asked before
  r.run(200);
  CHECK_EQ(get(n, "/state").status, 200);
  r.run(4 * SECOND);
  CHECK_EQ(get(n, "/state").status, 200);  // still polled
  r.run(5 * MINUTE);
  CHECK_EQ(get(n, "/state").status, 503);  // the old values are not shown
  r.run(200);
  const Json s(get(n, "/state").body);
  CHECK(s.number("sys.uptime_s") >= 324);
  // A change is visible at the next poll of the page
  set(n, "vent_timer", "45");
  r.run(500);
  CHECK(shows(Json(get(n, "/state").body).number("vent_timer"), 45));
}

SIM_TEST(web_works_across_the_millis_wrap) {
  World w;
  Node &n = w.add(1, true);
  n.power_on(UINT32_MAX - 60 * SECOND);
  for (int i = 0; i < 120; i++) {
    get(n, "/state");
    w.run(SECOND);
    CHECK_EQ(get(n, "/state").status, 200);
  }
  CHECK_EQ(set(n, "vent_timer", "45").status, 200);
  w.run(SECOND);
  CHECK(shows(n->number("vent_timer"), 45));
}

// === History ===================================================================

SIM_TEST(web_history_holds_24_hours_of_averages) {
  Room r(1);
  Node &n = r.master();
  r.step_ms = SECOND;
  r.record = false;
  CHECK_EQ(Json(get(n, "/history").body).keys("series.co2").size(), 0u);
  auto climate = [&](float co2, float temperature) {
    n.sensors.co2 = co2;
    n.sensors.room_temp = temperature;
    n.sensors.humidity = 50;
    n->set_sensors(n.sensors);
  };
  climate(800, 21.5f);
  r.run(HOUR);
  climate(1000, 19.5f);
  r.run(HOUR);
  Json h(get(n, "/history").body);
  const auto count = h.keys("series.co2").size();
  CHECK_MSG(count >= 23 && count <= 25, show(count));
  CHECK(std::abs(h.number("series.co2.5") - 800) < 2);
  CHECK(h.at("series.t.5") == "215");  // tenths, see "scale"
  CHECK(h.at("series.rh.5") == "500");
  CHECK(h.at("scale.t") == "10" && h.at("scale.rh") == "10");
  CHECK(std::abs(h.number("series.co2." + std::to_string(count - 1)) - 1000) < 2);
  for (const auto &[key, values] : h.children) {
    if (key.rfind("series.", 0) == 0) CHECK_MSG(values.size() == count, key);  // one time axis
  }
  climate(NAN, NAN);  // sensor failed
  r.run(HOUR);
  h = Json(get(n, "/history").body);
  CHECK(h.at("series.co2." + std::to_string(h.keys("series.co2").size() - 1)) == "null");
  n->select_mode(MODES[AUS]);
  r.run(23 * HOUR);
  h = Json(get(n, "/history").body);
  CHECK_EQ(h.keys("series.co2").size(), 288u);
  CHECK(h.at("series.co2.0") == "null" || h.number("series.co2.0") > 900);  // the first hour has been dropped
  CHECK(h.at("series.level.287") == "0");
}

// === Event log =================================================================

SIM_TEST(web_log_tells_what_happened) {
  Room r(2);
  Node &n = r.master();
  auto log = [&] { return Json(get(n, "/log").body); };
  auto last = [&] {
    const Json l = log();
    const std::string p = "events." + std::to_string(l.keys("events").size() - 1) + ".";
    return l.at(p + "k") + " " + l.at(p + "v");
  };
  r.run(MINUTE);
  CHECK(log().at("events.0.k") == "boot");
  CHECK(last() == "peer 2");
  n->select_mode(MODES[AUTO]);
  n.sensors.co2 = 1500;
  n->set_sensors(n.sensors);
  r.run(30 * MINUTE);
  Json l = log();
  std::string co2;
  for (const auto &i : l.keys("events")) if (l.at("events." + i + ".v") == "co2") co2 = "events." + i + ".";
  CHECK(!co2.empty());
  CHECK(std::abs(l.number(co2 + "m") - 1500) < 5);
  CHECK(l.number(co2 + "l") >= 1);
  n->push_window(true);
  r.run(20 * SECOND);
  CHECK_MSG(last() == "window 1", last());
  n->push_window(false);
  r.run(10 * SECOND);
  CHECK_MSG(last() == "window 0", last());
  r.run(MINUTE);
  n->select_mode(MODES[AUS]);
  r.run(MINUTE);
  CHECK_MSG(last() == "mode 4", last());
  r.slave().power_off();
  r.run(7 * MINUTE);
  CHECK_MSG(last() == "peer -2", last());
  // The page re-reads the log when the number of events changes
  CHECK(state(r, n).at("log_total") == log().at("total"));
  CHECK(log().number("now_s") - state(r, n).number("sys.uptime_s") < 5);
  n.power_off();
  n.power_on(0, 4);
  r.run(2 * SECOND);
  CHECK_EQ(log().keys("events").size(), 1u);  // RAM only
}

SIM_TEST(web_fan_fault_with_a_tacho) {
  // AxiRev 126: a blocked fan is reported on the page and in the event log; the original fan is not monitored.
  Room r(1);
  Node &n = r.master();
  auto tacho = [&](float rpm) {
    n.sensors.tacho_rpm = rpm;  // -1 = turns as commanded
    n->set_sensors(n.sensors);
  };
  auto last_event = [&] {
    const Json l(get(n, "/log").body);
    const std::string p = "events." + std::to_string(l.keys("events").size() - 1) + ".";
    return l.at(p + "k") + " " + l.at(p + "v");
  };
  n->select_mode(MODES[WRG]);
  tacho(0);
  r.run(10 * MINUTE);
  CHECK(state(r, n).at("fan_fault") == "false");
  CHECK(state(r, n).at("fan_status") == "Nicht überwacht (Lüfter ohne Drehzahlsignal)");
  n->select_fan_type("ebm-papst AxiRev 126");
  tacho(-1);
  for (const int level : {1, 10, 4}) {
    n->set_number("fan_intensity_display", static_cast<float>(level));
    r.run(10 * MINUTE);
    CHECK(state(r, n).at("fan_fault") == "false");
    CHECK(state(r, n).at("fan_status") == "In Ordnung");
  }
  tacho(0);
  r.run(4 * MINUTE);
  CHECK(state(r, n).at("fan_fault") == "true");
  CHECK(state(r, n).at("fan_status") == "Steht still oder kein Drehzahlsignal");
  CHECK_MSG(last_event() == "fan 1", last_event());
  tacho(-1);
  r.run(5 * MINUTE);
  CHECK(state(r, n).at("fan_fault") == "false");
  CHECK_MSG(last_event() == "fan 0", last_event());
  // Half the speed only
  tacho(-0.5f);
  r.run(10 * MINUTE);
  CHECK(state(r, n).at("fan_status").rfind("Zu langsam: ", 0) == 0);
  // The wrong fan type was set: the message disappears
  n->select_fan_type("VentoMaxx Original (ebm-papst 4412)");
  r.run(20 * SECOND);
  CHECK(state(r, n).at("fan_fault") == "false");
  // Modes with a standing fan and one direction
  n->select_fan_type("ebm-papst AxiRev 126");
  tacho(-1);
  for (const int mode : {STOSS, VENT, AUS, AUTO}) {
    n->select_mode(MODES[mode]);
    r.run(30 * MINUTE);
    CHECK_MSG(state(r, n).at("fan_fault") == "false", MODES[mode]);
  }
}

SIM_TEST(web_failed_sensor_is_reported) {
  Room r(2);
  Node &n = r.master();
  auto set = [&](Node &d, auto change) { change(d.sensors); d->set_sensors(d.sensors); };
  auto last_events = [&] {
    const Json l(get(n, "/log").body);
    std::string all;
    for (const auto &i : l.keys("events")) all += l.at("events." + i + ".k") + " " + l.at("events." + i + ".v") + ", ";
    return all;
  };
  auto has = [](const std::string &text, const char *part) { return text.find(part) != std::string::npos; };
  n->select_mode(MODES[AUTO]);
  set(n, [](Sensors &s) { s.co2 = 700; s.humidity = 50; s.room_temp = 21; s.nox_index = 1; });
  r.run(10 * MINUTE);
  CHECK(state(r, n).at("air_sensor_fault") == "false");
  CHECK(state(r, n).at("climate_sensor_fault") == "false");
  CHECK(n.state().pushes.empty());
  set(n, [](Sensors &s) { s.board_error = true; });
  r.run(9 * MINUTE);
  CHECK(state(r, n).at("air_sensor_fault") == "true");
  CHECK(state(r, n).at("climate_sensor_fault") == "true");
  CHECK_MSG(has(last_events(), "sensor 1") && has(last_events(), "sensor 2"), last_events());
  CHECK_EQ(n.state().pushes.size(), 2u);
  CHECK_MSG(has(n.state().pushes[0], "CO2-Sensor ausgefallen") && has(n.state().pushes[0], "nur auf Mindeststufe"), n.state().pushes[0]);
  CHECK_MSG(has(n.state().pushes[1], "Temperatur- und Feuchtesensor ausgefallen"), n.state().pushes[1]);
  set(n, [](Sensors &s) { s.board_error = false; });
  r.run(MINUTE);
  CHECK(state(r, n).at("air_sensor_fault") == "false");
  CHECK_EQ(n.state().pushes.size(), 4u);
  CHECK_MSG(has(last_events(), "sensor -1"), last_events());
  // Another device of the room still measures; in the manual modes nothing about the automatic
  set(r.slave(), [](Sensors &s) { s.co2 = 800; });
  r.run(5 * MINUTE);
  set(n, [](Sensors &s) { s.board_error = true; });
  r.run(9 * MINUTE);
  CHECK_MSG(has(n.state().pushes.at(4), "eines anderen Geräts"), n.state().pushes.at(4));
  CHECK(r.slave().state().pushes.empty());
  // A room without a sensor board never reports a failure
  CHECK(state(r, r.slave()).at("climate_sensor_fault") != "true");
}

SIM_TEST(web_humidity_warning) {
  Room r(1);
  Node &n = r.master();
  auto climate = [&](float rh, float t_out, float rh_out) {
    n.sensors.humidity = rh;
    n.sensors.room_temp = 21;
    n.sensors.ntc_in = 21;
    n.sensors.ntc_out = t_out;
    n.sensors.outdoor_humidity = rh_out;
    n->set_sensors(n.sensors);
  };
  auto on = [&] { return state(r, n).at("humidity_alarm") == "true"; };
  auto pushes = [&] { return n.state().pushes; };
  n->select_mode(MODES[WRG]);
  climate(80, 12, 70);
  r.run(HOUR);  // shower
  climate(55, 12, 70);
  r.run(HOUR);
  climate(74, 12, 70);
  r.run(110 * MINUTE);
  CHECK(!on() && pushes().empty());
  r.run(15 * MINUTE);
  CHECK(on());
  CHECK_EQ(pushes().size(), 1u);
  CHECK_MSG(pushes()[0].find("über 70 % (jetzt 74 %)") != std::string::npos, pushes()[0]);
  CHECK_MSG(pushes()[0].find("Tipp: Smart-Automatik einschalten") != std::string::npos, pushes()[0]);
  CHECK(Json(get(n, "/log").body).at("events." + std::to_string(Json(get(n, "/log").body).keys("events").size() - 1) + ".k") == "humid");
  climate(68, 12, 70);
  r.run(10 * MINUTE);
  CHECK(on());
  climate(66, 12, 70);
  r.run(MINUTE);
  CHECK(!on());
  CHECK_EQ(pushes().size(), 2u);  // all-clear
  // The same day again: shown, but no second message
  climate(75, 12, 70);
  r.run(130 * MINUTE);
  CHECK(on());
  climate(50, 12, 70);
  r.run(MINUTE);
  CHECK(!on());
  CHECK_EQ(pushes().size(), 2u);
  // Frost: from 65 %, and the setting is moved in the dashboard
  climate(66, 0, 80);
  r.run(130 * MINUTE);
  CHECK(on());
  n->set_number("humidity_alarm_threshold", 80);
  r.run(MINUTE);
  CHECK(!on());
}

SIM_TEST(web_state_counts_down_to_the_change_of_direction) {
  Room r(1);
  Node &n = r.master();
  n->select_mode(MODES[WRG]);
  r.run(20 * SECOND);
  const Json before = state(r, n);
  CHECK(shows(before.number("swap_s"), static_cast<int>(n.state().cycle_ms / 1000)));
  const float left = before.number("swap_left_s");
  CHECK(left >= 0 && left <= before.number("swap_s"));
  const bool in = n.state().pwm > 0.5f;
  r.run((static_cast<uint32_t>(left) + 8) * SECOND);
  CHECK((n.state().pwm > 0.5f) != in);
  n->select_mode(MODES[VENT]);
  r.run(3 * SECOND);
  CHECK(!state(r, n).has("swap_left_s"));  // one direction only
  n.sensors.ntc_out = -5;  // frost protection swaps every 15 min
  n->set_sensors(n.sensors);
  r.run(3 * MINUTE);
  CHECK(shows(state(r, n).number("swap_s"), 900));
  CHECK(state(r, n).number("swap_left_s") < 900);
}

// === Live stream ===============================================================

SIM_TEST(web_stream_pushes_the_state) {
  Room r(1);
  Node &n = r.master();
  Stream client(n);
  CHECK_EQ(client.response.status, 200);
  CHECK(client.response.type == "text/event-stream");
  CHECK(client.response.body == "retry: 3000\n\n");
  r.run(300);
  auto received = events(client.read());
  CHECK_EQ(received.size(), 1u);  // at once, not after the interval
  CHECK(Json(received[0]).at("sys.version") == "1.2.3");
  r.run(60 * SECOND);
  received = events(client.read());
  CHECK_MSG(received.size() >= 25 && received.size() <= 31, show(received.size()));
  set(n, "vent_timer", "45");
  r.run(300);
  received = events(client.read());
  CHECK(!received.empty() && shows(Json(received.back()).number("vent_timer"), 45));
  CHECK_EQ(get(n, "/state").status, 200);
}

SIM_TEST(web_stream_limits_the_clients) {
  Room r(1);
  Node &n = r.master();
  Stream a(n), b(n), c(n), d(n);
  CHECK_EQ(c.response.status, 200);
  CHECK_EQ(d.response.status, 503);
  CHECK(d.fd == -1);
  r.run(5 * SECOND);
  CHECK(!events(a.read()).empty() && !events(b.read()).empty() && !events(c.read()).empty());
  b.disconnect();
  r.run(5 * SECOND);
  Stream e(n);
  CHECK_EQ(e.response.status, 200);  // the place of the closed one
  r.run(5 * SECOND);
  CHECK(!events(a.read()).empty() && !events(c.read()).empty() && !events(e.read()).empty());
}

SIM_TEST(web_stream_client_that_stops_reading_is_disconnected) {
  Room r(2);
  Node &n = r.master();
  Stream stuck(n), healthy(n);
  int received = 0;
  // The socket buffer holds some events, then nothing moves for 20 s
  const bool closed = r.run_until(30 * MINUTE, [&] {
    if (r.now % 2000 == 0) received += static_cast<int>(events(healthy.read()).size());
    return n.logged("Closing stuck /stream client");
  });
  CHECK(closed);
  CHECK(received > 10);
  r.run(2 * SECOND);
  stuck.read();
  CHECK(stuck.closed);
  Stream again(n);
  CHECK_EQ(again.response.status, 200);
  r.run(5 * SECOND);
  CHECK(!events(healthy.read()).empty() && !events(again.read()).empty());
  r.run(3 * SECOND);
  CHECK_MODE(r, AUTO);
}

SIM_TEST(web_stream_slow_client_receives_complete_events) {
  Room r(6);
  r.run(2 * MINUTE);
  Stream client(r.master(), 1000);  // an event has more than 2 KB
  std::string received;
  int split = 0;
  for (int i = 0; i < 600; i++) {
    r.run(100);
    received += client.read();
    split += received.substr(received.size() - 4) != "\n\n\r\n";
  }
  CHECK_MSG(split >= 20, "no event was sent in parts: " + show(split));
  received.resize(received.rfind("\n\n\r\n") + 4);  // the last one is still on its way
  const auto states = events(received);
  CHECK_MSG(states.size() >= 20, show(states.size()));
  for (const auto &s : states) CHECK_EQ(Json(s).keys("peers").size(), 5u);
}

SIM_TEST(web_stream_client_gone_before_the_first_event) {
  Room r(1);
  Node &n = r.master();
  for (int i = 0; i < 20; i++) {
    Stream client(n);
    CHECK_EQ(client.response.status, 200);
    client.disconnect();
    r.run(SECOND);
  }
  Stream client(n);
  r.run(SECOND);
  CHECK(!events(client.read()).empty());
}

// === Other devices of the house =================================================

namespace {
/// Web server of another device on a local port: answers every connection with `answer(request)`.
class PeerServer {
 public:
  explicit PeerServer(std::function<std::string(const std::string &)> answer) {
    fd_ = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    socklen_t len = sizeof(addr);
    CHECK(bind(fd_, reinterpret_cast<sockaddr *>(&addr), len) == 0 && listen(fd_, 4) == 0);
    getsockname(fd_, reinterpret_cast<sockaddr *>(&addr), &len);
    port = ntohs(addr.sin_port);
    thread_ = std::thread([this, answer = std::move(answer)] {
      for (int c; (c = accept(fd_, nullptr, nullptr)) >= 0; close(c)) {
        std::string request;
        char buffer[2048];
        const ssize_t n = recv(c, buffer, sizeof(buffer), 0);
        if (n > 0) request.assign(buffer, static_cast<size_t>(n));
        const std::string out = answer(request);
        for (size_t i = 0; i < out.size(); i += 700) {  // arrives in pieces
          send(c, out.data() + i, std::min<size_t>(700, out.size() - i), MSG_NOSIGNAL);
        }
      }
    });
  }
  ~PeerServer() {
    shutdown(fd_, SHUT_RDWR);
    thread_.join();
    close(fd_);
  }
  uint16_t port = 0;

 private:
  int fd_;
  std::thread thread_;
};
std::string http_answer(int status, const std::string &body) {
  return "HTTP/1.1 " + std::to_string(status) + " X\r\nContent-Type: text/plain\r\nContent-Length: " + std::to_string(body.size()) +
         "\r\nAccept-Ranges: none\r\n\r\n" + body;
}
/// GET /house until the search is over.
Json house(Room &r, Node &n) {
  CHECK_EQ(get(n, "/house").status, 200);
  r.run(4 * SECOND);
  return Json(get(n, "/house").body);
}
HttpResponse peer_get(Node &n, const std::string &ip, const std::string &path) {
  return n->http({"GET", "/peer", {}, {{"ip", ip}, {"path", path}}});
}
HttpResponse peer_set(Node &n, const std::string &ip, const std::string &id, const std::string &value) {
  return n->http({"POST", "/peer", {{"X-VentoSync", "1"}}, {{"ip", ip}, {"id", id}, {"val", value}}});
}
}  // namespace

SIM_TEST(web_house_lists_the_other_ventosync_devices) {
  Room r(1);
  Node &n = r.master();
  CHECK_EQ(n->mdns_searches(), 0);  // never without a request
  n->set_mdns({{"ventosync-000001", "192.168.1.11"},  // this device
               {"ventosync-00000a", "192.168.1.20", "thomasengeroff.ventosync", "1.10.0"},
               {"ventosync-00000b", "192.168.1.21"},
               {"kitchen-light", "192.168.1.30", "someone.light"},
               {"ventosync-00000c", ""},  // no address (yet)
               {"", "192.168.1.31"}}, true, 80);
  Json first(get(n, "/house").body);
  CHECK(first.at("searching") == "true");
  CHECK(first.keys("devices").empty());
  const Json h = house(r, n);
  CHECK(h.at("searching") == "false");
  CHECK_EQ(h.keys("devices").size(), 2u);
  std::map<std::string, std::string> found;
  for (const auto &i : h.keys("devices")) found[h.at("devices." + i + ".host")] = h.at("devices." + i + ".ip") + " " + h.at("devices." + i + ".version");
  CHECK(found.at("ventosync-00000a") == "192.168.1.20 1.10.0");
  CHECK(found.at("ventosync-00000b") == "192.168.1.21 1.11.0");
  CHECK_EQ(n->mdns_searches(), 1);  // a fresh result is used again
  CHECK_EQ(n->mdns_open(), 0);

  // One search misses a device, another one got a new address
  r.run(20 * SECOND);
  n->set_mdns({{"ventosync-00000b", "192.168.1.99"}}, true, 80);
  const Json again = house(r, n);
  CHECK_EQ(n->mdns_searches(), 2);
  CHECK_EQ(again.keys("devices").size(), 2u);
  CHECK(again.at("devices.0.ip") == "192.168.1.99");
  CHECK(again.at("devices.1.host") == "ventosync-00000a");
  r.run(11 * MINUTE);
  CHECK_EQ(house(r, n).keys("devices").size(), 1u);  // gone for good

  r.run(11 * MINUTE);
  n->set_mdns({}, false, 80);  // no network: an empty list, not an endless search
  const Json none = house(r, n);
  CHECK(none.at("searching") == "false");
  CHECK(none.keys("devices").empty());
}

SIM_TEST(web_peer_reads_and_changes_another_room) {
  // Two devices of different rooms: device 1 passes the requests on to device 2's web server
  Room r(1);
  Room other(1, 2);
  Node &n = r.master(), &target = other.master();
  std::vector<std::string> requests;
  PeerServer server([&](const std::string &request) {
    requests.push_back(request);
    HttpRequest q{request.substr(0, request.find(' ')), "", {}, {}};
    const size_t start = request.find(' ') + 1;
    q.path = request.substr(start, request.find(' ', start) - start);
    if (request.find("X-VentoSync: 1") != std::string::npos) q.headers["X-VentoSync"] = "1";
    if (q.method == "POST") {
      const std::string form = request.substr(request.find("\r\n\r\n") + 4);
      const size_t amp = form.find("&val=");
      q.params = {{"id", form.substr(3, amp - 3)}, {"val", form.substr(amp + 5)}};
    }
    const auto response = target->http(q);
    return http_answer(response.status, response.body);
  });
  n->set_mdns({{"ventosync-00000a", "127.0.0.1"}}, true, server.port);
  CHECK_EQ(peer_get(n, "127.0.0.1", "state").status, 404);  // not found yet: never contacted
  house(r, n);
  CHECK(requests.empty());

  CHECK_EQ(peer_get(n, "127.0.0.1", "state").status, 503);  // passed on: no fresh /state yet
  other.run(SECOND);
  const auto state = peer_get(n, "127.0.0.1", "state");
  CHECK_EQ(state.status, 200);
  CHECK(state.type == "application/json");
  CHECK(Json(state.body).has("auto_co2_threshold"));
  CHECK_EQ(Json(peer_get(n, "127.0.0.1", "meta").body).keys("numbers").size(), meta(target).keys("numbers").size());

  CHECK_EQ(peer_set(n, "127.0.0.1", "auto_co2_threshold", "850").status, 200);
  other.run(SECOND);
  CHECK(shows(target->number("auto_co2_threshold"), 850));
  CHECK(!shows(n->number("auto_co2_threshold"), 850));
  peer_set(n, "127.0.0.1", "vacation_mode", "Wärmerückgewinnung");
  CHECK(requests.back().find("val=W%C3%A4rmer%C3%BCckgewinnung") != std::string::npos);
  CHECK(requests.back().find("Origin") == std::string::npos);

  // Not through this way: unknown addresses, other pages, identity, keys, buttons, updates
  const size_t count = requests.size();
  CHECK_EQ(peer_get(n, "192.168.1.1", "state").status, 404);
  CHECK_EQ(peer_get(n, "", "state").status, 404);
  for (const char *path : {"", "/", "set", "history", "state HTTP/1.1"}) CHECK_EQ(peer_get(n, "127.0.0.1", path).status, 400);
  for (const char *id : {"device_name", "room_key", "restart", "api_key_reset", "firmware_install", "config_room_id", "config_device_id", "config_phase", "no_such_key", ""})
    CHECK_MSG(peer_set(n, "127.0.0.1", id, "1").status == 400, id);
  CHECK_EQ(peer_set(n, "127.0.0.1", "night_level", "").status, 400);
  CHECK_EQ(peer_set(n, "127.0.0.1", "night_level", std::string(65, '1')).status, 400);
  CHECK_EQ(n->http({"POST", "/peer", {}, {{"ip", "127.0.0.1"}, {"id", "night_level"}, {"val", "2"}}}).status, 403);
  CHECK_EQ(n->http({"POST", "/peer", {{"X-VentoSync", "1"}, {"Host", "a"}, {"Origin", "http://evil.example"}},
                    {{"ip", "127.0.0.1"}, {"id", "night_level"}, {"val", "2"}}}).status, 403);
  CHECK_EQ(requests.size(), count);
}

SIM_TEST(web_peer_without_a_usable_answer) {
  Room r(1);
  Node &n = r.master();
  std::string answer;
  uint16_t closed_port = 0;
  {
    PeerServer server([&](const std::string &) { return answer; });
    closed_port = server.port;
    n->set_mdns({{"ventosync-00000a", "127.0.0.1"}}, true, server.port);
    house(r, n);
    for (const std::string &bad : {std::string(), std::string("nonsense\r\n\r\n"), std::string("HTTP/1.1 200 OK\r\n"),
                                  std::string("HTTP/1.1 200 OK\r\n\r\nno length"), std::string("HTTP/1.1 99 X\r\nContent-Length: 0\r\n\r\n"),
                                  std::string("HTTP/1.1 200 OK\r\nContent-Length: 99999\r\n\r\n"),
                                  std::string("HTTP/1.1 200 OK\r\nContent-Length: 50\r\n\r\ncut off"), std::string(40000, 'x')}) {
      answer = bad;
      CHECK_MSG(peer_get(n, "127.0.0.1", "state").status == 504, bad.substr(0, 60));
    }
    answer = "HTTP/1.1 200 OK\r\ncontent-LENGTH: 2\r\n\r\n{}";
    CHECK(peer_get(n, "127.0.0.1", "state").body == "{}");
    answer = http_answer(401, "Login Required");  // own build with a web login
    CHECK_EQ(peer_get(n, "127.0.0.1", "state").status, 401);
  }
  n->set_mdns({}, true, closed_port);
  CHECK_EQ(peer_get(n, "127.0.0.1", "state").status, 504);  // switched off
}

// === Input for the page tests (tests/dashboard/) =================================

SIM_TEST(web_fixtures_for_the_page) {
  Room r(2);
  Node &n = r.master(), &peer = r.slave();
  auto save = [](const std::string &name, const HttpResponse &response) {
    CHECK_EQ(response.status, 200);
    std::filesystem::create_directories(std::string(SIM_OUT_DIR) + "/fixtures");
    std::ofstream(std::string(SIM_OUT_DIR) + "/fixtures/" + name + ".json") << response.body;
  };
  state(r, n);
  save("state_new", get(n, "/state"));  // no sensors, wizard not finished
  n.sensors = {.co2 = 1200, .humidity = 48, .room_temp = 21.5f, .outdoor_humidity = 80, .ntc_out = 3, .ntc_in = 21, .nox_index = 12, .latest_firmware = {}};
  peer.sensors = {.co2 = 950, .humidity = 51, .room_temp = 20.5f, .presence = true, .latest_firmware = {}};
  n->set_sensors(n.sensors);
  peer->set_sensors(peer.sensors);
  peer->set_name("<b>Bad</b> & \"Süd\"");
  set(n, "setup_done", "1");
  n->set_number("co2_boost_start", 2000);  // normal heat recovery, not the CO2 intensive ventilation
  r.run(2 * HOUR);
  state(r, n);
  save("state", get(n, "/state"));
  save("meta", get(n, "/meta"));
  save("history", get(n, "/history"));
  save("log", get(n, "/log"));
}
