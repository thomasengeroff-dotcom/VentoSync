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
ENTITY(tpl::TemplateNumber, nox_boost_threshold);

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
ENTITY(esphome::sensor::Sensor, temp_abluft_raw);
ENTITY(esphome::ntc::NTC, temp_zuluft);
ENTITY(esphome::ntc::NTC, temp_abluft);
ENTITY(esphome::homeassistant::HomeassistantSensor, outdoor_humidity);
ENTITY(esphome::homeassistant::HomeassistantBinarySensor, sommerbetrieb);
ENTITY(esphome::homeassistant::HomeassistantBinarySensor, vacation_mode_ha);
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

    numbers_["nox_boost_threshold"] = {nox_boost_threshold, [](float x) {
      nox_state::threshold = ventosync::nox::clamp_threshold(x);
    }, true, nullptr, 20.0f};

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
    flash_leds_child_lock_3x->body = [] { flash_leds(3, 150, 200); };
    flash_leds_child_lock_2x->body = [] { flash_leds(2, 200, 300); };
    ui_timeout_script->body = [this] { ui_timeout_start_ = millis(); ui_timeout_running_ = true; };
    auto_override_remaining->lambda = [] {
      return static_cast<float>(ventilation_ctrl->level_override.remaining_ms(millis()) / 60000u);
    };
    ventosync_hrv_fan->on_turn_on = ha_fan_on_turn_on;
    ventosync_hrv_fan->on_turn_off = ha_fan_on_turn_off;
    ventosync_hrv_fan->on_speed_set = ha_fan_on_speed_set;
    ventosync_hrv_fan->on_preset_set = ha_fan_on_preset_set;

    pid_co2->configure(effective_co2, [](float u) { id(co2_pid_result) = u; }, 0.001f, 0.0000005f, 10.0f, 1000.0f);
    pid_humidity->configure(scd41_humidity, [](float u) { id(humidity_pid_result) = u; }, 0.05f, 0.00001f, 1.0f, 60.0f);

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
    init_external_antenna();  // PCB v1.0, priority 900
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
    nox_state::sensor_component = &board_;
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
    every(1000, [] { vacation_sync_with_ha(); });
    every(1000, [] { for (auto *g : esphome::globals::restoring) g->store(); });
    every(1000, [] { fan_speed_update->execute(); });
    every(3000, [] { ha_fan_sync_state(); });
    every(5000, [this] {
      sample_ntcs();
      sample_efficiency();
    });
    every(10000, [this] {
      sample_board();
      check_board_temperature();
    });
    every(30000, [this] { effective_co2->publish_state(effective_co2_value()); });
    every(5000, [this] { fan_rpm->publish_state(calculate_virtual_fan_rpm(sensors_.tacho_rpm)); });
    every(10000, [] {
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
    if (!controller_frozen_) ventilation_ctrl->loop();
    sntp_time->time.timestamp = sensors_.unix_time;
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
    sample_home_assistant();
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
    s.auto_status = automatik_status->state;
    s.hvac_status = ventosync::hvac::state_label(hvac_state::last_decision.state);
    s.events = lueftung_ereignis->events;
    s.co2_setpoint = pid_co2->target_temperature;
    s.effective_co2 = effective_co2->state;
    s.temp_out = temp_zuluft->state;
    s.temp_in = temp_abluft->state;
    s.efficiency = efficiency_;
    s.energy_wh = energy_wh_;
    s.supply_temp = supply_temp_;
    s.rpm = fan_rpm->state;
    s.nox_active = v->nox_local_active;
    const std::pair<const char *, esphome::light::LightState *> leds[] = {
        {"power", status_led_power}, {"master", status_led_master}, {"wrg", status_led_mode_wrg},
        {"vent", status_led_mode_vent}, {"l1", status_led_l1}, {"l2", status_led_l2}, {"l3", status_led_l3},
        {"l4", status_led_l4}, {"l5", status_led_l5}};
    for (const auto &[name, led] : leds) s.leds[name] = {led->on ? led->brightness : 0.0f, led->effect};
    s.pwm_hz = fan_pwm_primary->frequency;
    s.external_antenna = fake::gpio_output[3] && fake::gpio_level[3] == 0 && fake::gpio_output[14] && fake::gpio_level[14] == 1;
    s.filter_hours = id(filter_operating_hours);
    s.filter_changed = id(filter_last_change_ts);
    s.config_summary = build_config_summary();
    s.phase = get_phase_short();
    s.live_efficiency = ventosync::hrv::get_calculator().get_live_efficiency();
    for (const auto &p : v->peers) {
      s.peer_ids.push_back(p.device_id);
      s.peer_names.emplace_back(p.name.data());
    }
    return s;
  }

  void set_sensors(const sim::Sensors &s) override { sensors_ = s; }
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
  void set_vacation(bool on) override { vacation_mode_ha->publish_state(on); }
  void push_window(bool open) override { window_on_ha_state(open); }
  void push_ac(bool active) override { hvac_on_ha_ac_state(active); }
  void select_fan_type(const std::string &option) override { set_fan_type(option); }
  void select_vacation_mode(const std::string &option) override { vacation_set_preset_mode(option); }
  void freeze_controller() override { controller_frozen_ = true; }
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
  /// Scripts of logic_buttons.yaml: blink, then restore the display.
  static void flash_leds(int count, uint32_t on_ms, uint32_t off_ms) {
    if (count == 0) return restore_leds_after_flash();
    flash_all_leds_on();
    fake::after(on_ms, [=] {
      led_guard::turn_off_all_leds();
      fake::after(off_ms, [=] { flash_leds(count - 1, on_ms, off_ms); });
    });
  }
  /// homeassistant platform: a value arrives when it changes and after a reconnect.
  void sample_home_assistant() {
    if (!esphome::api::api_instance.connected) return;
    const float rh = sensors_.outdoor_humidity;
    if (!std::isnan(rh) && outdoor_humidity->state != rh) outdoor_humidity->publish_state(rh);
    if (!sommerbetrieb->has_state() || sommerbetrieb->state != sensors_.summer) sommerbetrieb->publish_state(sensors_.summer);
    radar_presence->publish_state(sensors_.presence);
  }
  /// sensor_SCD41.yaml / sensor_SGP41_SHT45.yaml: a failing driver only raises its warning and keeps the last values.
  void sample_board() {
    const bool fitted = !std::isnan(sensors_.co2) || !std::isnan(sensors_.humidity) ||
                        !std::isnan(sensors_.room_temp) || !std::isnan(sensors_.nox_index);
    board_.warning = sensors_.board_error;
    if (fitted && !sensors_.board_error) {
      scd41_co2->publish_state(sensors_.co2);
      scd41_temperature->publish_state(sensors_.room_temp);
      scd41_humidity->publish_state(sensors_.humidity);
      sgp41_nox_index->publish_state(sensors_.nox_index);
    }
    invalidate_stale_sensors(&board_, {scd41_co2, scd41_temperature, scd41_humidity}, board_ok_ms_);
  }
  /// on_value_range of logic_safety.yaml: warning from 50 °C, all-clear below 48 °C.
  void check_board_temperature() {
    temperature->publish_state(sensors_.board_temp);
    const bool warning = id(thermal_warning_active) ? sensors_.board_temp >= 48.0f : sensors_.board_temp >= 50.0f;
    if (warning == id(thermal_warning_active)) return;
    id(thermal_warning_active) = warning;
    update_leds->execute();
  }
  /// Lambda of effective_co2 (sensors_climate.yaml), voc_co2eq = NaN.
  float effective_co2_value() {
    const float co2 = scd41_co2->state;
    if (!std::isnan(co2)) {
      co2_ok_ms_ = millis();
      return co2;
    }
    return millis() - co2_ok_ms_ > 300000 ? NAN : effective_co2->state;
  }
  /// Filter chain of temp_zuluft / temp_abluft (sensor_NTC.yaml): clamp, filter_ntc_combined(), timeout 120 s.
  /// The NTC on the far side of the ceramic block sees the air after the heat exchange (80 % recovered).
  void sample_ntcs() {
    const auto hw = ventilation_ctrl->state_machine.get_target_state(millis());
    const float out = sensors_.ntc_out, in = sensors_.ntc_in;
    constexpr float RECOVERED = 0.8f;
    const bool both = !std::isnan(out) && !std::isnan(in);
    const float at_outdoor_ntc = hw.direction_in || !both ? out : in - RECOVERED * (in - out);
    const float at_indoor_ntc = !hw.direction_in || !both ? in : out + RECOVERED * (in - out);
    temp_abluft_raw->publish_state(at_indoor_ntc);
    filter_ntc(0, at_indoor_ntc, -25.0f, 55.0f, temp_abluft, temp_zuluft);
    filter_ntc(1, at_outdoor_ntc, -30.0f, 50.0f, temp_zuluft, temp_abluft);
  }
  void filter_ntc(int index, float raw, float lo, float hi, esphome::sensor::Sensor *ntc, esphome::sensor::Sensor *other) {
    if (raw >= lo && raw <= hi) {
      if (const auto value = filter_ntc_combined(index, raw, other->state)) {
        ntc_ok_ms_[index] = millis();
        ntc->publish_state(*value);
        return;
      }
    }
    if (!std::isnan(ntc->state) && millis() - ntc_ok_ms_[index] >= 120000) ntc->publish_state(NAN);
  }
  /// 5 s interval of sensor_hrv_efficiency.yaml.
  void sample_efficiency() {
    const auto &sm = ventilation_ctrl->state_machine;
    const bool is_supply = ventilation_ctrl->state_machine.get_target_state(millis()).direction_in;
    auto &calc = ventosync::hrv::get_calculator();
    if (last_was_supply_ && !is_supply) {
      const float flow = ventosync::fan::volume_flow_m3h(ventilation_ctrl->current_fan_intensity, current_fan_type());
      const auto result = calc.finalize_cycle(flow);
      const bool wrg_phase = sm.current_mode == MODE_ECO_RECOVERY &&
                             result.cycle_duration_s * 1000.0f <= static_cast<float>(sm.cycle_duration_ms + 10000);
      supply_temp_ = wrg_phase ? result.avg_supply_temp : NAN;
      if (result.valid) {
        efficiency_ = result.efficiency_pct;
        energy_wh_ = result.energy_recovered_wh;
      }
    } else if (!last_was_supply_ && is_supply) {
      calc.reset();
    }
    last_was_supply_ = is_supply;
    if (sm.current_mode != MODE_ECO_RECOVERY) supply_temp_ = NAN;
    if (is_supply) calc.add_sample(temp_abluft_raw->state, temp_abluft->state, temp_zuluft->state, millis());
  }
  void every(uint32_t period, std::function<void()> fn) { intervals_.push_back({period, millis(), std::move(fn)}); }

  std::map<std::string, Number> numbers_;
  std::vector<Interval> intervals_;
  esphome::Component board_;  ///< Driver of the sensor board at H2 (SCD43 or SGP41 + SHT45)
  sim::Sensors sensors_;
  uint32_t board_ok_ms_ = 0, co2_ok_ms_ = 0;
  std::array<uint32_t, 2> ntc_ok_ms_{};
  bool last_was_supply_ = false;
  float efficiency_ = NAN, energy_wh_ = NAN, supply_temp_ = NAN;
  uint32_t ui_timeout_start_ = 0;
  bool ui_timeout_running_ = false;
  bool controller_frozen_ = false;
};

}  // namespace

extern "C" __attribute__((visibility("default"))) sim::Device *create_device(sim::Host *host, const char *key_hex) {
  fake::host = host;
  static SimDevice device(key_hex);
  return &device;
}
