// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        fake_esphome.h
// Description: Minimal ESPHome / ESP-IDF stand-ins for the native device simulation.
// Author:      Thomas Engeroff
// Created:     2026-12-25
// Modified:    2027-01-01
// ==========================================================================
#pragma once

/// Only what components/helpers and ventilation_group.h use, with the behaviour
/// of the pinned ESPHome version where the firmware depends on it (id(), Restoring
/// globals, ESP-NOW send / add_peer results). No logic of VentoSync lives here.

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../device_api.h"

#define USE_API
#define USE_TEXT
#define USE_SWITCH
#define USE_DATETIME_TIME
#define USE_BUTTON
#define USE_UPDATE
#define USE_API_NOISE
#define USE_ESP32
#define USE_MDNS
#define USE_WIFI

namespace fake {
inline sim::Host *host = nullptr;

__attribute__((format(printf, 3, 4))) inline void log(char level, const char *tag, const char *fmt, ...) {
  char buf[512];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  host->log(level, tag, buf);
}
/// Delayed actions of scripts and set_timeout().
struct Timer {
  uint32_t start, delay;
  std::function<void()> fn;
};
inline std::vector<Timer> timers;
inline void after(uint32_t delay, std::function<void()> fn) { timers.push_back({host->millis(), delay, std::move(fn)}); }
}  // namespace fake

#define ESP_LOGE(tag, ...) ::fake::log('E', tag, __VA_ARGS__)
#define ESP_LOGW(tag, ...) ::fake::log('W', tag, __VA_ARGS__)
#define ESP_LOGI(tag, ...) ::fake::log('I', tag, __VA_ARGS__)
#define ESP_LOGD(tag, ...) ::fake::log('D', tag, __VA_ARGS__)
#define ESP_LOGV(tag, ...) ::fake::log('V', tag, __VA_ARGS__)
#define ESP_LOGCONFIG(tag, ...) ::fake::log('C', tag, __VA_ARGS__)
#define LOG_STR_ARG(s) (s)

// --- ESP-IDF ---------------------------------------------------------------
using esp_err_t = int;
constexpr esp_err_t ESP_OK = 0, ESP_FAIL = -1, ESP_ERR_INVALID_ARG = 0x102, ESP_ERR_INVALID_MAC = 0x10B;
inline const char *esp_err_to_name(esp_err_t) { return "ESP_ERR"; }
inline esp_err_t esp_task_wdt_add(void *) { return ESP_OK; }
inline esp_err_t esp_task_wdt_reset() { return ESP_OK; }
enum esp_mac_type_t { ESP_MAC_WIFI_STA };
inline esp_err_t esp_read_mac(uint8_t *mac, esp_mac_type_t) {
  const sim::Mac m = fake::host->mac();
  std::copy(m.begin(), m.end(), mac);
  return ESP_OK;
}
enum esp_reset_reason_t {
  ESP_RST_UNKNOWN, ESP_RST_POWERON, ESP_RST_EXT, ESP_RST_SW, ESP_RST_PANIC, ESP_RST_INT_WDT,
  ESP_RST_TASK_WDT, ESP_RST_WDT, ESP_RST_DEEPSLEEP, ESP_RST_BROWNOUT, ESP_RST_SDIO, ESP_RST_USB
};
inline esp_reset_reason_t esp_reset_reason() { return static_cast<esp_reset_reason_t>(fake::host->reset_reason()); }
inline void esp_restart() { fake::host->restart(); }
inline uint32_t esp_get_free_heap_size() { return 200000; }
enum gpio_num_t { GPIO_NUM_3 = 3, GPIO_NUM_14 = 14 };
enum gpio_mode_t { GPIO_MODE_OUTPUT };
namespace fake {
inline std::map<int, uint32_t> gpio_level;  ///< Pins driven as outputs
inline std::map<int, bool> gpio_output;
}
inline esp_err_t gpio_reset_pin(gpio_num_t pin) { fake::gpio_output[pin] = false; return ESP_OK; }
inline esp_err_t gpio_set_direction(gpio_num_t pin, gpio_mode_t) { fake::gpio_output[pin] = true; return ESP_OK; }
inline esp_err_t gpio_set_level(gpio_num_t pin, uint32_t level) { fake::gpio_level[pin] = level; return ESP_OK; }
#define pdMS_TO_TICKS(x) (x)
inline void vTaskDelay(uint32_t) {}

// --- ESPHome core ----------------------------------------------------------
namespace esphome {
inline uint32_t millis() { return fake::host->millis(); }
inline uint64_t millis_64() { return fake::host->millis(); }
inline void delay(uint32_t) {}
inline uint32_t random_uint32() { return fake::host->random(); }
template<typename T> using optional = std::optional<T>;

inline uint32_t fnv1_hash(const char *s) {
  uint32_t h = 2166136261u;
  for (; *s; s++) h = (h * 16777619u) ^ static_cast<uint8_t>(*s);
  return h;
}
inline bool parse_hex(const char *hex, uint8_t *data, size_t count) {
  if (std::strlen(hex) != 2 * count) return false;
  for (size_t i = 0; i < count; i++) {
    char byte[3] = {hex[2 * i], hex[2 * i + 1], 0}, *end = nullptr;
    data[i] = static_cast<uint8_t>(std::strtoul(byte, &end, 16));
    if (end != byte + 2) return false;
  }
  return true;
}

namespace setup_priority {
constexpr float WIFI = 250.0f;
}
class Component {
 public:
  virtual ~Component() = default;
  virtual void setup() {}
  virtual void loop() {}
  virtual float get_setup_priority() const { return 0.0f; }
  bool is_failed() const { return failed; }
  bool status_has_warning() const { return warning; }
  bool status_has_error() const { return error; }
  bool failed = false, warning = false, error = false;

 protected:
  void set_timeout(uint32_t ms, std::function<void()> fn) { fake::after(ms, std::move(fn)); }
};

class Preference {
 public:
  explicit Preference(std::string key) : key_(std::move(key)) {}
  template<typename T> bool load(T *v) {
    sim::Bytes b;
    if (!fake::host->nvs_load(key_, b) || b.size() != sizeof(T)) return false;
    std::memcpy(v, b.data(), sizeof(T));
    return true;
  }
  template<typename T> bool save(const T *v) {
    const auto *p = reinterpret_cast<const uint8_t *>(v);
    fake::host->nvs_save(key_, sim::Bytes(p, p + sizeof(T)));
    return true;
  }

 private:
  std::string key_;
};
using ESPPreferenceObject = Preference;
class Preferences {
 public:
  template<typename T> Preference make_preference(uint32_t hash, bool) { return Preference("pref" + std::to_string(hash)); }
  bool sync() { return true; }
};
inline Preferences preferences_instance;
inline Preferences *global_preferences = &preferences_instance;

namespace globals {
template<typename T> class GlobalsComponent : public Component {
 public:
  explicit GlobalsComponent(T v) : value_(v) {}
  T &value() { return value_; }

 private:
  T value_;
};
/// Saved values are restored in setup() and written back by store() (1 s polling in ESPHome).
struct Restoring {
  virtual ~Restoring() = default;
  virtual void restore() = 0;
  virtual void store() = 0;
};
inline std::vector<Restoring *> restoring;
template<typename T> class RestoringGlobalsComponent : public Component, public Restoring {
 public:
  RestoringGlobalsComponent(const char *key, T v) : value_(v), pref_(key) { restoring.push_back(this); }
  T &value() { return value_; }
  void update() { store(); }
  void restore() override { pref_.load(&value_); }
  void store() override { pref_.save(&value_); }

 private:
  T value_;
  Preference pref_;
};
template<typename T, uint8_t SZ> class RestoringGlobalStringComponent : public Component, public Restoring {
 public:
  explicit RestoringGlobalStringComponent(const char *key) : key_(key) { restoring.push_back(this); }
  T &value() { return value_; }
  void restore() override {
    sim::Bytes b;
    if (fake::host->nvs_load(key_, b)) value_.assign(b.begin(), b.end());
  }
  void store() override {
    if (value_.size() < SZ) fake::host->nvs_save(key_, sim::Bytes(value_.begin(), value_.end()));
  }

 private:
  T value_;
  const char *key_;
};
}  // namespace globals

template<typename T> T &id(T *value) { return *value; }
template<typename T> T &id(globals::GlobalsComponent<T> *value) { return value->value(); }
template<typename T> T &id(globals::RestoringGlobalsComponent<T> *value) { return value->value(); }
template<typename T, uint8_t SZ> T &id(globals::RestoringGlobalStringComponent<T, SZ> *value) { return value->value(); }

// --- Entities --------------------------------------------------------------
class EntityBase {
 public:
  const char *get_log_name() const { return name; }
  bool has_state() const { return has_state_; }
  const char *name = "";

 protected:
  bool has_state_ = false;
};
namespace sensor {
class Sensor : public EntityBase {
 public:
  void publish_state(float v) { internal_send_state_to_frontend(v); }
  void internal_send_state_to_frontend(float v) {
    state = v;
    has_state_ = true;
    for (auto &fn : callbacks) fn(v);
  }
  void add_on_state_callback(std::function<void(float)> fn) { callbacks.push_back(std::move(fn)); }
  float state = NAN;
  std::vector<std::function<void(float)>> callbacks;
};
}  // namespace sensor
namespace binary_sensor {
class BinarySensor : public EntityBase {
 public:
  void publish_state(bool v) { state = v; has_state_ = true; }
  bool state = false;
};
}  // namespace binary_sensor
namespace number {
struct Traits {
  float get_min_value() const { return min; }
  float get_max_value() const { return max; }
  float get_step() const { return 1.0f; }
  float min = NAN, max = NAN;
};
class Number : public EntityBase {
 public:
  /// Like NumberCall::perform(): values outside the range are only logged.
  struct Call {
    Number *parent;
    float value = NAN;
    void set_value(float v) { value = v; }
    void perform() {
      if (std::isnan(value) || value < parent->traits.min || value > parent->traits.max) {
        ESP_LOGW("number", "'%s': value %f rejected", parent->name, value);
        return;
      }
      parent->control(value);
    }
  };
  Call make_call() { return Call{this}; }
  Traits traits;
  std::function<void(float)> control;
  void publish_state(float v) { state = v; has_state_ = true; }
  float state = NAN;
};
}  // namespace number
namespace datetime {
class TimeEntity : public EntityBase {
 public:
  struct Call {
    TimeEntity *parent;
    int hour = 0, minute = 0;
    void set_time(uint8_t h, uint8_t m, uint8_t) { hour = h; minute = m; }
    void perform() { parent->control(hour, minute); }
  };
  Call make_call() { return Call{this}; }
  std::function<void(int, int)> control;
  uint8_t hour = 0, minute = 0, second = 0;
};
}  // namespace datetime
namespace text {
struct Traits {
  int get_min_length() const { return 0; }
  int get_max_length() const { return max; }
  int max = 255;
};
class Text : public EntityBase {
 public:
  struct Call {
    Text *parent;
    std::string value;
    void set_value(const std::string &v) { value = v; }
    void perform() {
      if (static_cast<int>(value.size()) <= parent->traits.max) parent->control(value);
    }
  };
  Call make_call() { return Call{this, {}}; }
  Traits traits;
  std::function<void(const std::string &)> control;
  void publish_state(const std::string &v) { state = v; has_state_ = true; }
  std::string state;
};
}  // namespace text
namespace text_sensor {
class TextSensor : public EntityBase {
 public:
  void publish_state(const std::string &v) { state = v; has_state_ = true; }
  std::string state;
};
}  // namespace text_sensor
namespace update {
struct UpdateInfo {
  std::string latest_version, current_version, title, summary, release_url, firmware_url, md5;
  bool has_progress{false};
  float progress{0};
};
enum UpdateState : uint8_t { UPDATE_STATE_UNKNOWN, UPDATE_STATE_NO_UPDATE, UPDATE_STATE_AVAILABLE, UPDATE_STATE_INSTALLING };
class UpdateEntity : public EntityBase {
 public:
  virtual ~UpdateEntity() = default;
  virtual void perform(bool force) = 0;
  void perform() { perform(false); }
  UpdateInfo update_info;
  UpdateState state{UPDATE_STATE_UNKNOWN};
};
}  // namespace update
namespace http_request {
/// Reads the "manifest" from sim::Sensors instead of GitHub.
class HttpRequestUpdate : public update::UpdateEntity, public Component {
 public:
  void perform(bool force) override {
    if (state == update::UPDATE_STATE_AVAILABLE || force) state = update::UPDATE_STATE_INSTALLING;
  }
  void check(const std::string &latest) {
    error = latest.empty();
    if (error) return;
    update_info.current_version = "1.2.3";
    update_info.latest_version = latest;
    update_info.release_url = "https://github.com/thomasengeroff-dotcom/VentoSync/releases/tag/v" + latest;
    state = latest == update_info.current_version ? update::UPDATE_STATE_NO_UPDATE : update::UPDATE_STATE_AVAILABLE;
  }
};
}  // namespace http_request
namespace button {
class Button {
 public:
  void press() { on_press(); }
  std::function<void()> on_press;
};
}  // namespace button
namespace select {
struct Traits {
  const std::vector<const char *> &get_options() const { return options; }
  std::vector<const char *> options;
};
class Select : public EntityBase {
 public:
  /// Like SelectCall::perform(): unknown options are ignored.
  struct Call {
    Select *parent;
    std::string option;
    void set_option(const std::string &v) { option = v; }
    void perform() {
      for (const char *o : parent->traits.options) if (option == o) return parent->control(option);
    }
  };
  Call make_call() { return Call{this, {}}; }
  void publish_state(const std::string &v) { option_ = v; has_state_ = true; }
  const std::string &current_option() const { return option_; }
  Traits traits;
  std::function<void(const std::string &)> control;

 private:
  std::string option_;
};
}  // namespace select
namespace switch_ {
class Switch : public EntityBase {
 public:
  void publish_state(bool v) { state = v; has_state_ = true; }
  void turn_on() { write(true); }
  void turn_off() { write(false); }
  std::function<void(bool)> write;
  bool state = false;
};
}  // namespace switch_
namespace template_ {
class TemplateNumber : public number::Number {};
class TemplateTime : public datetime::TimeEntity {
 public:
  void update() { const int m = lambda(); hour = static_cast<uint8_t>(m / 60); minute = static_cast<uint8_t>(m % 60); has_state_ = true; }
  std::function<int()> lambda;
};
class TemplateSensor : public sensor::Sensor {
 public:
  void update() { if (lambda) publish_state(lambda()); }
  std::function<float()> lambda;
};
class TemplateBinarySensor : public binary_sensor::BinarySensor {};
class TemplateSwitch : public switch_::Switch {};
class TemplateTextSensor : public text_sensor::TextSensor {};
class TemplateEvent {
 public:
  void trigger(const char *type) { events.emplace_back(type); }
  std::vector<std::string> events;
};
template<bool, bool, bool, int> class TemplateSelectWithSetAction : public select::Select {};
}  // namespace template_
namespace homeassistant {
class HomeassistantSensor : public sensor::Sensor {};
class HomeassistantBinarySensor : public binary_sensor::BinarySensor {};
}  // namespace homeassistant
namespace ntc {
class NTC : public sensor::Sensor {};
}  // namespace ntc

namespace fan {
class Fan : public EntityBase {
 public:
  void publish_state() {}
  bool state = false;
};
}  // namespace fan
namespace speed {
class SpeedFan : public fan::Fan {};
}  // namespace speed
/// HA fan entity: a call changes the state and fires the YAML triggers.
class HrvFan : public fan::Fan {
 public:
  struct Preset {
    std::string value;
    const std::string &str() const { return value; }
  };
  struct Call {
    HrvFan *parent;
    std::optional<bool> state{};
    std::optional<int> speed{};
    std::optional<std::string> preset{};
    void set_state(bool v) { state = v; }
    void set_speed(int v) { speed = v; }
    void set_preset_mode(const char *v) { preset = v; }
    void perform() {
      HrvFan &f = *parent;
      const bool was_on = f.state;
      const int was_speed = f.speed;
      const std::string was_preset = f.preset;
      // FanCall::validate_(): a speed drops the preset, turning on without a known speed means 100 %
      if (preset && preset->empty()) preset.reset();
      if (speed) {
        speed = std::clamp(*speed, 1, 10);
        preset.reset();
      }
      if (!f.state && state && *state && !preset && f.preset.empty() && f.speed == 0 && !speed) speed = 10;
      if (state) f.state = *state;
      if (speed) f.speed = *speed;
      if (preset) f.preset = *preset;
      else if (speed) f.preset.clear();
      if (f.state != was_on) (f.state ? f.on_turn_on : f.on_turn_off)();
      if (f.speed != was_speed) f.on_speed_set(f.speed);
      if (f.preset != was_preset) f.on_preset_set(f.preset);
    }
  };
  Call make_call() { return Call{this, {}}; }
  bool has_preset_mode() const { return !preset.empty(); }
  Preset get_preset_mode() const { return {preset}; }
  int speed = 0;
  std::string preset;
  std::function<void()> on_turn_on, on_turn_off;
  std::function<void(int)> on_speed_set;
  std::function<void(const std::string &)> on_preset_set;
};
namespace ledc {
class LEDCOutput {
 public:
  void set_level(float v) { level = v; }
  void update_frequency(float v) { frequency = v; }
  float level = 0.5f, frequency = 0.0f;
};
}  // namespace ledc
namespace script {
template<typename... Ts> class Script {
 public:
  void execute(Ts... args) { count++; if (body) body(args...); }
  std::function<void(Ts...)> body;
  int count = 0;
};
template<typename... Ts> class RestartScript : public Script<Ts...> {};
template<typename... Ts> class SingleScript : public Script<Ts...> {};
}  // namespace script
namespace light {
class LightState {
 public:
  struct Call {
    LightState *parent;
    std::optional<bool> state{};
    std::optional<float> brightness{};
    std::optional<std::string> effect{};
    Call &set_state(bool v) { state = v; return *this; }
    Call &set_brightness(float v) { brightness = v; return *this; }
    Call &set_effect(const std::string &v) { effect = v; return *this; }
    void perform() {
      if (state) parent->on = *state;
      if (brightness) parent->brightness = *brightness;
      if (effect) parent->effect = *effect;
    }
  };
  Call make_call() { return Call{this, {}}; }
  Call turn_on() { return Call{this, true}; }
  Call turn_off() { return Call{this, false}; }
  bool on = false;
  float brightness = 0.0f;
  std::string effect = "None";
};
}  // namespace light
namespace climate {
enum ClimateMode { CLIMATE_MODE_OFF, CLIMATE_MODE_COOL };
}
namespace pid {
/// PIDController::update() + PIDClimate::update_pid_() of the pinned ESPHome version without the
/// D part, with the parameters of packages/actuators/logic_pid.yaml (COOL only, ki_multiplier 0).
class PIDClimate {
 public:
  struct Call {
    PIDClimate *parent;
    void set_target_temperature(float v) { parent->target_temperature = v; }
    void set_mode(climate::ClimateMode v) { parent->mode = v; }
    void perform() { if (parent->mode == climate::CLIMATE_MODE_OFF) parent->output(0.0f); }
  };
  Call make_call() { return Call{this}; }
  void reset_integral_term() { integral = 0.0f; }
  /// Codegen: sensor, output, control and deadband parameters; setup() starts in COOL.
  void configure(sensor::Sensor *source, std::function<void(float)> out, float kp, float ki, float deadband,
                 float default_target) {
    output = std::move(out);
    kp_ = kp;
    ki_ = ki;
    deadband_ = deadband;
    target_temperature = default_target;
    mode = climate::CLIMATE_MODE_COOL;
    source->add_on_state_callback([this](float v) { update(v); });
  }
  float target_temperature = NAN, integral = 0.0f;
  climate::ClimateMode mode = climate::CLIMATE_MODE_OFF;
  std::function<void(float)> output;

 private:
  void update(float value) {
    float u = 0.0f;  // NaN input or target: outputs off, controller untouched
    if (!std::isnan(value) && !std::isnan(target_temperature)) u = controller(target_temperature - value);
    output(mode == climate::CLIMATE_MODE_OFF || u >= 0.0f ? 0.0f : std::min(1.0f, -u));
  }
  float controller(float error) {
    const uint32_t now = millis();
    const float dt = last_ms_ == 0 ? 0.0f : static_cast<float>(now - last_ms_) / 1000.0f;
    last_ms_ = now;
    const bool in_deadband = -deadband_ < -error && -error < deadband_;
    constexpr float KP_MULTIPLIER = 0.1f;  // default of deadband_parameters
    float p = kp_ * error;
    if (in_deadband) {
      p *= KP_MULTIPLIER;
    } else {
      const float threshold = error < 0 ? deadband_ : -deadband_;
      p += (threshold - KP_MULTIPLIER * threshold) * kp_;
      integral += error * dt * ki_;
    }
    integral = std::clamp(integral, -1.0f, 0.0f);  // min_integral / max_integral
    const size_t samples = in_deadband ? 1 : 5;    // output_averaging_samples
    if (samples == 1) {
      window_.clear();
      return p + integral;
    }
    while (window_.size() >= samples) window_.pop_front();
    window_.push_back(p + integral);
    float sum = 0.0f;
    for (float v : window_) sum += v;
    return sum / static_cast<float>(window_.size());
  }
  float kp_ = 0.0f, ki_ = 0.0f, deadband_ = 0.0f;
  uint32_t last_ms_ = 0;
  std::deque<float> window_;
};
}  // namespace pid
struct ESPTime {
  uint8_t second = 0, minute = 0, hour = 0;  ///< The simulated devices live in UTC.
  int32_t timestamp = 0;
  bool is_valid() const { return timestamp >= 1546300800; }  // year >= 2019
};
namespace sntp {
class SNTPComponent {
 public:
  ESPTime now() const { return time; }
  ESPTime time;
};
}  // namespace sntp

namespace wifi {
struct WiFiComponent {
  bool is_connected() const { return connected; }
  int wifi_rssi() const { return -58; }
  bool connected = false;
};
inline WiFiComponent wifi_instance;
inline WiFiComponent *global_wifi_component = &wifi_instance;
}  // namespace wifi
namespace network {
inline bool is_connected() { return wifi::wifi_instance.connected; }
}
namespace api {
struct APIServer {
  bool is_connected() const { return connected; }
  bool connected = false;
  /// Key set by Home Assistant, kept in NVS.
  bool clear_noise_psk(bool /*make_active*/) {
    const int none = 0;
    return Preference("api_key").save(&none);
  }
};
inline APIServer api_instance;
inline APIServer *global_api_server = &api_instance;
}  // namespace api

namespace espnow {
using send_callback_t = std::function<void(esp_err_t)>;
constexpr esp_err_t ESP_ERR_ESPNOW_OWN_ADDRESS = 0x3067, ESP_ERR_ESPNOW_DATA_SIZE = 0x3068,
                    ESP_ERR_ESPNOW_PEER_NOT_PAIRED = 0x306A;
/// Same results as ESPNowComponent of the pinned ESPHome version (auto_add_peer: false).
class ESPNowComponent {
 public:
  esp_err_t send(const uint8_t *dest, const std::vector<uint8_t> &payload, const send_callback_t &cb = nullptr) {
    sim::Mac mac;
    std::copy(dest, dest + 6, mac.begin());
    if (mac == fake::host->mac()) return ESP_ERR_ESPNOW_OWN_ADDRESS;
    if (payload.size() > 250) return ESP_ERR_ESPNOW_DATA_SIZE;
    const bool broadcast = std::all_of(mac.begin(), mac.end(), [](uint8_t b) { return b == 0xFF; });
    if (!broadcast && std::find(peers.begin(), peers.end(), mac) == peers.end()) return ESP_ERR_ESPNOW_PEER_NOT_PAIRED;
    fake::host->radio_send(mac, payload, cb);
    return ESP_OK;
  }
  esp_err_t add_peer(const uint8_t *peer) {
    sim::Mac mac;
    std::copy(peer, peer + 6, mac.begin());
    if (mac == fake::host->mac()) return ESP_ERR_INVALID_MAC;
    if (std::find(peers.begin(), peers.end(), mac) == peers.end()) peers.push_back(mac);
    return ESP_OK;
  }
  esp_err_t del_peer(const uint8_t *peer) {
    peers.erase(std::remove_if(peers.begin(), peers.end(),
                               [peer](const sim::Mac &m) { return std::equal(m.begin(), m.end(), peer); }),
                peers.end());
    return ESP_OK;
  }
  uint8_t get_wifi_channel() const { return 6; }
  std::vector<sim::Mac> peers;
};
inline ESPNowComponent espnow_instance;
inline ESPNowComponent *global_esp_now = &espnow_instance;
}  // namespace espnow
}  // namespace esphome

#include "fake_web.h"

using namespace esphome;
