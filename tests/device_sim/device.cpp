// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        device.cpp
// Description: One simulated VentoSync device: the real helpers wired like the YAML packages.
// Author:      Thomas Engeroff
// Created:     2026-12-25
// Modified:    2026-12-25
// ==========================================================================

/// Stands in for the ESPHome-generated main.cpp: entity objects, include order
/// (packages/base/ventosync_core.yaml), codegen setters, on_boot, intervals and
/// set_actions. Built as a shared library; the test process loads one copy per
/// device. Keep the wiring in step with packages/.

#include "fake_esphome.h"

#include "globals.h"

// --- Entities of the YAML packages (ids as in packages/) ---------------------
using namespace esphome::globals;
namespace tpl = esphome::template_;
namespace df = ventosync::defaults;
namespace hv = ventosync::hvac;

#define GLOBAL(type, name, init) GlobalsComponent<type> *const name = new GlobalsComponent<type>(init)
#define RESTORING(type, name, init) \
  RestoringGlobalsComponent<type> *const name = new RestoringGlobalsComponent<type>(#name, init)
#define ENTITY(type, name) type *const name = new type()

GLOBAL(bool, ventilation_enabled, true);
RESTORING(int, current_mode_index, 0);
RESTORING(int, last_active_mode_index, 0);
RESTORING(int, fan_intensity_level, 2);
RESTORING(int, automatik_min_fan_level, df::AUTO_MIN_FAN_LEVEL);
RESTORING(int, automatik_max_fan_level, df::AUTO_MAX_FAN_LEVEL);
RESTORING(bool, auto_mode_active, false);
RESTORING(int, auto_co2_threshold_val, df::AUTO_CO2_THRESHOLD_PPM);
RESTORING(int, auto_humidity_threshold_val, df::AUTO_HUMIDITY_THRESHOLD_PCT);
RESTORING(int, auto_presence_val, 0);
RESTORING(int, summer_cooling_threshold, 22);
RESTORING(int, auto_override_duration_val, 60);
RESTORING(int, hvac_co2_threshold_val, static_cast<int>(hv::DEFAULT_CO2_THRESHOLD_PPM));
RESTORING(int, hvac_emergency_co2_val, static_cast<int>(hv::DEFAULT_EMERGENCY_CO2_PPM));
RESTORING(int, hvac_max_fan_level_val, hv::DEFAULT_MAX_FAN_LEVEL);
RESTORING(bool, hvac_enabled_val, false);
RESTORING(bool, nox_boost_enabled_val, false);
RESTORING(int, vacation_state, 0);
RESTORING(int, pre_vacation_mode_index, 0);
RESTORING(int, pre_vacation_intensity, 2);
RESTORING(int, vacation_preset_mode_index_val, df::VACATION_MODE_INDEX);
RESTORING(int, vacation_preset_level_val, df::VACATION_LEVEL);
RESTORING(int, fan_type_val, 0);
RESTORING(float, filter_operating_hours, 0.0f);
RESTORING(int, filter_last_change_ts, 0);
RESTORING(int, watchdog_restarts_count, 0);
RESTORING(bool, peer_check_enabled, true);
RESTORING(float, max_led_brightness, df::LED_MAX_BRIGHTNESS_PCT / 100.0f);
RESTORING(bool, child_lock_active, false);
GLOBAL(float, co2_pid_result, 0.0f);
GLOBAL(float, humidity_pid_result, 0.0f);
GLOBAL(bool, ui_active, false);
GLOBAL(bool, intensity_bounce_up, true);
GLOBAL(bool, thermal_warning_active, false);
GLOBAL(bool, ha_fan_syncing, false);
GLOBAL(uint32_t, ha_fan_guard_set_ms, 0);
RestoringGlobalStringComponent<std::string, 255> *const espnow_peers =
    new RestoringGlobalStringComponent<std::string, 255>("espnow_peers");

ENTITY(tpl::TemplateNumber, vent_timer);
ENTITY(tpl::TemplateNumber, fan_intensity_display);
ENTITY(tpl::TemplateNumber, automatik_min_luefterstufe);
ENTITY(tpl::TemplateNumber, automatik_max_luefterstufe);
ENTITY(tpl::TemplateNumber, auto_presence_slider);
ENTITY(tpl::TemplateNumber, auto_co2_threshold);
ENTITY(tpl::TemplateNumber, auto_humidity_threshold);
ENTITY(tpl::TemplateNumber, auto_summer_cooling_threshold);
ENTITY(tpl::TemplateNumber, auto_override_duration);
ENTITY(tpl::TemplateNumber, sync_interval_config);
ENTITY(tpl::TemplateNumber, config_floor_id);
ENTITY(tpl::TemplateNumber, config_room_id);
ENTITY(tpl::TemplateNumber, config_device_id);
ENTITY(tpl::TemplateNumber, hvac_co2_threshold);
ENTITY(tpl::TemplateNumber, hvac_max_fan_level);
ENTITY(tpl::TemplateNumber, hvac_emergency_co2);
ENTITY(tpl::TemplateNumber, led_max_brightness_config);
ENTITY(tpl::TemplateNumber, vacation_intensity_number);

using ModeSelect = tpl::TemplateSelectWithSetAction<false, false, false, 0>;
using PhaseSelect = tpl::TemplateSelectWithSetAction<false, true, true, 0>;
ENTITY(ModeSelect, luefter_modus);
ENTITY(ModeSelect, vacation_mode_select);
ENTITY(ModeSelect, config_fan_type);
ENTITY(PhaseSelect, config_phase);

ENTITY(tpl::TemplateSwitch, peer_check_switch);
ENTITY(tpl::TemplateSwitch, fan_direction);
ENTITY(tpl::TemplateSwitch, child_lock_switch);
ENTITY(tpl::TemplateSwitch, smart_climate_control);
ENTITY(tpl::TemplateSwitch, nox_boost_switch);
ENTITY(tpl::TemplateSwitch, ignore_window_guard_switch);

ENTITY(tpl::TemplateSensor, watchdog_restarts);
ENTITY(tpl::TemplateSensor, auto_override_remaining);
ENTITY(tpl::TemplateSensor, effective_co2);
ENTITY(esphome::sensor::Sensor, scd41_co2);
ENTITY(esphome::sensor::Sensor, scd41_temperature);
ENTITY(esphome::sensor::Sensor, scd41_humidity);
ENTITY(esphome::sensor::Sensor, fan_rpm);
ENTITY(esphome::sensor::Sensor, temperature);
ENTITY(esphome::sensor::Sensor, sgp41_nox_index);
ENTITY(esphome::ntc::NTC, temp_zuluft);
ENTITY(esphome::ntc::NTC, temp_abluft);
ENTITY(esphome::homeassistant::HomeassistantSensor, outdoor_humidity);
ENTITY(esphome::homeassistant::HomeassistantBinarySensor, sommerbetrieb);
ENTITY(esphome::binary_sensor::BinarySensor, radar_presence);
ENTITY(tpl::TemplateBinarySensor, window_locked);
ENTITY(tpl::TemplateBinarySensor, hvac_ac_active);
ENTITY(tpl::TemplateTextSensor, espnow_peers_display);
ENTITY(tpl::TemplateTextSensor, automatik_status);
ENTITY(tpl::TemplateTextSensor, automatik_grund);
ENTITY(tpl::TemplateEvent, lueftung_ereignis);
ENTITY(esphome::text::Text, device_name);

ENTITY(esphome::script::RestartScript<>, update_leds);
ENTITY(esphome::script::RestartScript<>, ui_timeout_script);
ENTITY(esphome::script::RestartScript<>, fan_speed_update);
ENTITY(esphome::script::RestartScript<>, flash_leds_child_lock_3x);
ENTITY(esphome::script::RestartScript<>, flash_leds_child_lock_2x);
using FanScript = esphome::script::SingleScript<float, int>;
ENTITY(FanScript, set_fan_speed_and_direction);

ENTITY(esphome::pid::PIDClimate, pid_co2);
ENTITY(esphome::pid::PIDClimate, pid_humidity);
ENTITY(esphome::sntp::SNTPComponent, sntp_time);
ENTITY(esphome::speed::SpeedFan, lueftung_fan);
ENTITY(esphome::HrvFan, ventosync_hrv_fan);
ENTITY(esphome::ledc::LEDCOutput, fan_pwm_primary);

ENTITY(esphome::light::LightState, status_led_l1);
ENTITY(esphome::light::LightState, status_led_l2);
ENTITY(esphome::light::LightState, status_led_l3);
ENTITY(esphome::light::LightState, status_led_l4);
ENTITY(esphome::light::LightState, status_led_l5);
ENTITY(esphome::light::LightState, status_led_power);
ENTITY(esphome::light::LightState, status_led_master);
ENTITY(esphome::light::LightState, status_led_mode_wrg);
ENTITY(esphome::light::LightState, status_led_mode_vent);
ENTITY(esphome::VentilationController, ventilation_ctrl);

// --- Helpers in the order of ventosync_core.yaml -----------------------------
#include "automation_helpers.h"
#include "ha_fan_helpers.h"
#include "config_helpers.h"
#include "vacation_helpers.h"
#include "health_helpers.h"
#include "espnow_helpers.h"
#include "system_boot_helpers.h"
#include "network_sync.h"
#include "climate.h"
#include "hrv_efficiency.h"
#include "auto_mode.h"
#include "system_lifecycle.h"
#include "led_feedback.h"
#include "user_input.h"

namespace {

constexpr const char *PHASE_A = ventosync::config::PHASE_A_LABEL;
constexpr const char *PHASE_B = ventosync::config::PHASE_B_LABEL;

class SimDevice final : public sim::Device {
 public:
  explicit SimDevice(const char *key_hex) {
    namespace st = ventosync::settings;
    auto room = [this](const char *id, tpl::TemplateNumber *n, RestoringGlobalsComponent<int> *g, st::Range r,
                       std::function<void(int)> extra = nullptr) {
      numbers_[id] = {n, [n, g, r, extra](float x) {
                        const int v = set_room_number(g->value(), n, x, r);
                        if (extra) extra(v);
                      }, false, g};
    };
    auto setpoint = [](esphome::pid::PIDClimate *pid) {
      return [pid](int v) { pid->target_temperature = static_cast<float>(v); };
    };
    room("automatik_min_luefterstufe", automatik_min_luefterstufe, automatik_min_fan_level, st::AUTO_MIN_FAN_LEVEL);
    room("automatik_max_luefterstufe", automatik_max_luefterstufe, automatik_max_fan_level, st::AUTO_MAX_FAN_LEVEL);
    room("auto_co2_threshold", auto_co2_threshold, auto_co2_threshold_val, st::AUTO_CO2_THRESHOLD, setpoint(pid_co2));
    room("auto_humidity_threshold", auto_humidity_threshold, auto_humidity_threshold_val, st::AUTO_HUMIDITY_THRESHOLD,
         setpoint(pid_humidity));
    room("auto_presence_slider", auto_presence_slider, auto_presence_val, st::AUTO_PRESENCE);
    room("auto_summer_cooling_threshold", auto_summer_cooling_threshold, summer_cooling_threshold,
         st::SUMMER_COOLING_THRESHOLD);
    room("auto_override_duration", auto_override_duration, auto_override_duration_val, st::AUTO_OVERRIDE_DURATION);
    room("hvac_co2_threshold", hvac_co2_threshold, hvac_co2_threshold_val, st::HVAC_CO2_THRESHOLD);
    room("hvac_max_fan_level", hvac_max_fan_level, hvac_max_fan_level_val, st::HVAC_MAX_FAN_LEVEL);
    room("hvac_emergency_co2", hvac_emergency_co2, hvac_emergency_co2_val, st::HVAC_EMERGENCY_CO2);
    numbers_["vacation_intensity_number"] = {vacation_intensity_number, vacation_set_preset_level, false,
                                             vacation_preset_level_val};
    numbers_["led_max_brightness_config"] = {led_max_brightness_config, [](float x) {
      id(max_led_brightness) = st::LED_MAX_BRIGHTNESS.clamp(std::lround(x)) / 100.0f;
      id(update_leds).execute();
      sync_settings_to_peers();
    }, true, nullptr};
    numbers_["fan_intensity_display"] = {fan_intensity_display, [](float x) {
      set_fan_intensity_user(x);
      id(fan_intensity_display).publish_state(id(fan_intensity_level));
    }, false, fan_intensity_level};
    numbers_["vent_timer"] = {vent_timer, set_ventilation_timer, true, nullptr, 0.0f};
    numbers_["sync_interval_config"] = {sync_interval_config, set_sync_interval_handler, true, nullptr, 1.0f};
    using F = ventosync::config::ConfigField;
    numbers_["config_floor_id"] = {config_floor_id, [](float x) { update_config_id(F::FLOOR_ID, x); }, true, nullptr, 1.0f};
    numbers_["config_room_id"] = {config_room_id, [](float x) { update_config_id(F::ROOM_ID, x); }, true, nullptr, 1.0f};
    numbers_["config_device_id"] = {config_device_id, [](float x) { update_config_id(F::DEVICE_ID, x); }, true, nullptr, 1.0f};

    fan_direction->write = [](bool on) {
      notify_fan_direction_changed();
      id(fan_direction).publish_state(on);
      fan_speed_update->execute();
    };
    smart_climate_control->write = [](bool on) {
      id(hvac_enabled_val) = on;
      id(smart_climate_control).publish_state(on);
      sync_settings_to_peers();
      evaluate_auto_mode();
    };
    nox_boost_switch->write = [](bool on) {
      id(nox_boost_enabled_val) = on;
      id(nox_boost_switch).publish_state(on);
      sync_settings_to_peers();
      evaluate_auto_mode();
    };
    child_lock_switch->write = [](bool on) {
      id(child_lock_active) = on;
      id(child_lock_switch).publish_state(on);
    };
    ignore_window_guard_switch->write = [](bool on) {
      id(ignore_window_guard_switch).publish_state(on);
      id(ventilation_ctrl).set_ignore_window_guard(on);
    };
    fan_speed_update->body = [] { update_fan_logic(); };
    set_fan_speed_and_direction->body = [](float s, int d) { set_fan_logic(s, d); };
    update_leds->body = [] { update_leds_logic(); };
    flash_leds_child_lock_3x->body = [] { flash_all_leds_on(); restore_leds_after_flash(); };
    flash_leds_child_lock_2x->body = flash_leds_child_lock_3x->body;
    ui_timeout_script->body = [this] { ui_timeout_start_ = millis(); ui_timeout_running_ = true; };
    auto_override_remaining->lambda = [] {
      return static_cast<float>(ventilation_ctrl->level_override.remaining_ms(millis()) / 60000u);
    };
    ventosync_hrv_fan->on_turn_on = ha_fan_on_turn_on;
    ventosync_hrv_fan->on_turn_off = ha_fan_on_turn_off;
    ventosync_hrv_fan->on_speed_set = ha_fan_on_speed_set;
    ventosync_hrv_fan->on_preset_set = ha_fan_on_preset_set;

    auto *v = ventilation_ctrl;
    v->set_espnow_auth_key_hex(key_hex);
    v->set_main_fan(lueftung_fan);
    v->set_direction_switch(fan_direction);
    v->set_fan_rpm_sensor(fan_rpm);
    v->set_board_temp_sensor(temperature);
    v->set_scd41_temp_sensor(scd41_temperature);
    v->set_co2_sensor(effective_co2);
    v->set_scd41_humidity_sensor(scd41_humidity);
    v->set_mode_index_global(current_mode_index);
    v->set_automatik_min_fan_level_global(automatik_min_fan_level);
    v->set_automatik_max_fan_level_global(automatik_max_fan_level);
    v->set_auto_co2_threshold_global(auto_co2_threshold_val);
    v->set_auto_humidity_threshold_global(auto_humidity_threshold_val);
    v->set_auto_presence_global(auto_presence_val);
    v->set_max_led_brightness_global(max_led_brightness);
    v->set_hvac_co2_threshold_global(hvac_co2_threshold_val);
    v->set_hvac_emergency_co2_global(hvac_emergency_co2_val);
    v->set_hvac_max_fan_level_global(hvac_max_fan_level_val);
    v->set_vacation_state_global(vacation_state);
    v->set_pre_vacation_mode_index_global(pre_vacation_mode_index);
    v->set_pre_vacation_intensity_global(pre_vacation_intensity);
    v->set_vacation_preset_mode_global(vacation_preset_mode_index_val);
    v->set_vacation_preset_level_global(vacation_preset_level_val);
    v->set_summer_cooling_threshold_global(summer_cooling_threshold);
    v->set_hvac_enabled_global(hvac_enabled_val);
    v->set_nox_boost_enabled_global(nox_boost_enabled_val);
    v->set_auto_override_duration_global(auto_override_duration_val);
    v->set_device_name_text(device_name);
  }

  void boot() override {
    for (auto *g : esphome::globals::restoring) g->restore();
    // Component setup: restored / initial states of the template entities
    for (auto &[id, n] : numbers_) {
      if (n.global != nullptr) {
        n.entity->publish_state(static_cast<float>(n.global->value()));
      } else {
        float value = n.initial;
        if (n.restore) esphome::Preference("number." + id).load(&value);
        if (!std::isnan(value)) n.entity->publish_state(value);
      }
    }
    int phase_b = 0;
    esphome::Preference("config_phase").load(&phase_b);
    config_phase->publish_state(phase_b ? PHASE_B : PHASE_A);
    luefter_modus->publish_state(MODE_NAME_AUTO);
    vacation_mode_select->publish_state(vacation_preset_mode_name());
    sim::Bytes name;
    if (fake::host->nvs_load("device_name", name)) device_name->publish_state(std::string(name.begin(), name.end()));
    fan_direction->publish_state(false);
    ignore_window_guard_switch->publish_state(false);
    nox_state::sensor_component = &sgp41_;
    nox_state::nox_index = sgp41_nox_index;

    log_boot_diagnostics();
    ventilation_ctrl->setup();
    fake::after(1000, [] { init_core_system(); });
    fake::after(2000, [] { boot_discovery_broadcast(1); });
    fake::after(4000, [] { boot_discovery_broadcast(2); });
    fake::after(6000, [] { boot_discovery_broadcast(3); });
    fake::after(7000, [] { boot_finish_discovery(); });

    every(2000, [] {
      if (!wifi_just_connected()) return;
      load_peers_from_runtime_cache();  // script espnow_discovery
      send_discovery_broadcast();
      fake::after(2000, [] { request_peer_status(); });
      fake::after(2500, [] {
        run_led_self_test();
        fake::after(3000, [] {
          update_leds_logic(true);
          ui_timeout_script->execute();
          fan_speed_update->execute();
        });
      });
    });
    every(1000, [] {
      handle_ventilation_timer_expiry();
      process_pending_broadcast();
      flush_deferred_settings_sync();
    });
    every(1000, [] { for (auto *g : esphome::globals::restoring) g->store(); });
    every(1000, [] { fan_speed_update->execute(); });
    every(3000, [] { ha_fan_sync_state(); });
    every(10000, [] {
      id(co2_pid_result) = pid_co2->output(effective_co2->state, 0.001f);
      id(humidity_pid_result) = pid_humidity->output(scd41_humidity->state, 0.05f);
      guard_config_sync();
      evaluate_auto_mode();
      vacation_adopt_leader_snapshot();
      automatik_status->publish_state(update_auto_status());
    });
    every(30000, [] { check_master_led_error(); });
    every(60000, [] {
      sync_config_to_controller();
      peer_presence_watchdog();
      update_filter_analytics();
    });
    every(300000, [] {
      check_brain_health();
      periodic_peer_rediscovery();
    });
  }

  void tick() override {
    const uint32_t now = millis();
    ventilation_ctrl->loop();
    for (size_t i = 0; i < fake::timers.size();) {
      if (now - fake::timers[i].start < fake::timers[i].delay) { i++; continue; }
      auto fn = std::move(fake::timers[i].fn);
      fake::timers.erase(fake::timers.begin() + static_cast<std::ptrdiff_t>(i));
      fn();
    }
    if (ui_timeout_running_ && now - ui_timeout_start_ >= 30000) {
      ui_timeout_running_ = false;
      ui_active->value() = false;
      update_leds->execute();
    }
    for (auto &i : intervals_) {
      if (now - i.last < i.period) continue;
      i.last = now;
      i.fn();
    }
  }

  void receive(const sim::Mac &src, const sim::Bytes &frame, bool broadcast) override {
    const auto &known = esphome::espnow::global_esp_now->peers;
    using S = ventosync::espnow::RxSource;
    const bool is_known = std::find(known.begin(), known.end(), src) != known.end();
    dispatch_espnow_packet(frame.data(), frame.size(), src.data(),
                           !is_known ? S::UNKNOWN_PEER : broadcast ? S::BROADCAST : S::UNICAST);
  }

  sim::Snapshot snapshot() override {
    auto *v = ventilation_ctrl;
    const uint32_t now = millis();
    const auto hw = v->state_machine.get_target_state(now);
    sim::Snapshot s;
    s.mode = v->state_machine.current_mode;
    s.mode_index = id(current_mode_index);
    s.auto_active = id(auto_mode_active);
    s.mode_select = luefter_modus->current_option();
    s.level = id(fan_intensity_level);
    s.level_cached = v->current_fan_intensity;
    s.level_display = fan_intensity_display->state;
    s.fan_on = lueftung_fan->state;
    s.pwm = fan_pwm_primary->level;
    s.direction_in = hw.direction_in;
    s.direction_switch = fan_direction->state;
    s.cycle_pos_ms = v->state_machine.get_cycle_pos(now);
    s.cycle_ms = v->state_machine.cycle_duration_ms;
    s.remaining_ms = v->state_machine.get_remaining_duration(now);
    s.override_level = v->level_override.active(now) ? v->level_override.level : 0;
    s.override_remaining_ms = v->level_override.remaining_ms(now);
    s.vacation_state = id(vacation_state);
    s.pre_vacation_mode = id(pre_vacation_mode_index);
    s.pre_vacation_level = id(pre_vacation_intensity);
    s.window_paused = v->is_window_guard_pausing();
    s.local_demand = v->local_pid_demand;
    s.room_co2 = v->auto_room_co2;
    s.device_id = v->device_id;
    s.floor_id = v->floor_id;
    s.room_id = v->room_id;
    s.peers = v->peers.size();
    s.peer_cache = peer_cache.size();
    s.peers_nvs = id(espnow_peers);
    s.auto_reason = automatik_grund->state;
    for (const auto &p : v->peers) {
      s.peer_ids.push_back(p.device_id);
      s.peer_names.emplace_back(p.name.data());
    }
    return s;
  }

  void set_sensors(const sim::Sensors &s) override {
    effective_co2->publish_state(s.co2);
    scd41_co2->publish_state(s.co2);
    scd41_humidity->publish_state(s.humidity);
    scd41_temperature->publish_state(s.room_temp);
    outdoor_humidity->publish_state(s.outdoor_humidity);
    temp_zuluft->publish_state(s.ntc_out);
    temp_abluft->publish_state(s.ntc_in);
    sgp41_nox_index->publish_state(s.nox_index);
    radar_presence->publish_state(s.presence);
    sommerbetrieb->publish_state(s.summer);
  }
  void set_wifi(bool connected) override { esphome::wifi::wifi_instance.connected = connected; }
  void set_api(bool connected) override { esphome::api::api_instance.connected = connected; }

  void select_mode(const std::string &mode) override { set_operating_mode_select(mode); }
  void press_mode() override { handle_button_mode_click(); }
  void press_power() override { handle_button_power_short_click(); }
  void press_level() override { handle_button_level_click(); }
  void hold_level_step() override { handle_intensity_bounce(); }
  void toggle_child_lock_combo() override { toggle_child_lock(); flash_leds_child_lock_2x->execute(); }
  void ha_fan(const std::string &action, const std::string &value) override {
    auto call = ventosync_hrv_fan->make_call();
    if (action == "on") call.set_state(true);
    if (action == "off") call.set_state(false);
    if (action == "speed") call.set_speed(std::atoi(value.c_str()));
    if (action == "preset") call.set_preset_mode(value.c_str());
    call.perform();
  }
  void set_number(const std::string &id, float value) override {
    Number &n = numbers_.at(id);
    n.action(value);
    if (n.restore) {  // optimistic + restore_value
      n.entity->publish_state(value);
      esphome::Preference("number." + id).save(&value);
    }
  }
  float number(const std::string &id) override { return numbers_.at(id).entity->state; }
  int global(const std::string &id) override {
    if (id == "hvac_enabled") return hvac_enabled_val->value();
    if (id == "nox_boost") return nox_boost_enabled_val->value();
    if (id == "vacation_mode") return vacation_preset_mode_index_val->value();
    if (id == "sync_interval") return static_cast<int>(ventilation_ctrl->sync_interval_ms / 60000u);
    if (id == "led_percent") return static_cast<int>(std::lround(max_led_brightness->value() * 100.0f));
    if (id == "child_lock") return child_lock_active->value();
    if (id == "watchdog_restarts") return watchdog_restarts_count->value();
    return numbers_.at(id).global->value();
  }
  void set_switch(const std::string &id, bool on) override {
    if (id == "hvac") smart_climate_control->write(on);
    if (id == "nox_boost") nox_boost_switch->write(on);
    if (id == "child_lock") child_lock_switch->write(on);
    if (id == "ignore_window") ignore_window_guard_switch->write(on);
  }
  void set_name(const std::string &name) override {
    ventilation_ctrl->trigger_sync();
    device_name->publish_state(name);
    fake::host->nvs_save("device_name", sim::Bytes(name.begin(), name.end()));
  }
  void set_phase(bool phase_a) override {
    const std::string option = phase_a ? PHASE_A : PHASE_B;
    update_phase_config(option);
    config_phase->publish_state(option);
    const int phase_b = phase_a ? 0 : 1;
    esphome::Preference("config_phase").save(&phase_b);
  }
  void set_vacation(bool on) override { on ? activate_vacation_mode() : deactivate_vacation_mode(); }
  void push_window(bool open) override { window_on_ha_state(open); }
  void push_ac(bool active) override { hvac_on_ha_ac_state(active); }
  void discover() override { force_discovery_with_diagnostics(); }
  sim::Bytes build_packet(int type) override {
    return build_and_populate_packet(static_cast<esphome::MessageType>(type));
  }

 private:
  struct Number {
    tpl::TemplateNumber *entity = nullptr;
    std::function<void(float)> action;
    bool restore = false;
    RestoringGlobalsComponent<int> *global = nullptr;
    float initial = NAN;
  };
  struct Interval {
    uint32_t period, last;
    std::function<void()> fn;
  };
  void every(uint32_t period, std::function<void()> fn) { intervals_.push_back({period, millis(), std::move(fn)}); }

  std::map<std::string, Number> numbers_;
  std::vector<Interval> intervals_;
  esphome::Component sgp41_;
  uint32_t ui_timeout_start_ = 0;
  bool ui_timeout_running_ = false;
};

}  // namespace

extern "C" __attribute__((visibility("default"))) sim::Device *create_device(sim::Host *host, const char *key_hex) {
  fake::host = host;
  static SimDevice device(key_hex);
  return &device;
}
