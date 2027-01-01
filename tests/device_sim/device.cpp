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
// Modified:    2027-01-01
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
RESTORING(int, vent_return_mode_index, 0);
RESTORING(int, fan_intensity_level, 2);
RESTORING(int, automatik_min_fan_level, df::AUTO_MIN_FAN_LEVEL);
RESTORING(int, automatik_max_fan_level, df::AUTO_MAX_FAN_LEVEL);
RESTORING(bool, auto_mode_active, false);
RESTORING(int, auto_co2_threshold_val, df::AUTO_CO2_THRESHOLD_PPM);
RESTORING(int, auto_humidity_threshold_val, df::AUTO_HUMIDITY_THRESHOLD_PCT);
RESTORING(int, auto_presence_val, 0);
RESTORING(int, summer_cooling_threshold, 22);
RESTORING(int, outdoor_sensor_share_val, 0);
RESTORING(int, auto_override_duration_val, 60);
RESTORING(int, co2_boost_start_val, ventosync::co2_boost::DEFAULT_START_PPM);
RESTORING(int, co2_boost_target_val, ventosync::co2_boost::DEFAULT_TARGET_PPM);
RESTORING(int, co2_boost_duration_val, ventosync::co2_boost::DEFAULT_MAX_DURATION_MIN);
RESTORING(bool, night_enabled_val, false);
RESTORING(int, night_level_val, ventosync::night::DEFAULT_MAX_LEVEL);
RESTORING(int, night_start_val, ventosync::night::DEFAULT_START_MIN);
RESTORING(int, night_end_val, ventosync::night::DEFAULT_END_MIN);
RESTORING(int, vent_timer_val, -1);
RESTORING(int, sync_interval_val, -1);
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
RESTORING(bool, filter_reminder_sent, false);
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
ENTITY(tpl::TemplateNumber, co2_boost_start);
ENTITY(tpl::TemplateNumber, co2_boost_target);
ENTITY(tpl::TemplateNumber, co2_boost_duration);
ENTITY(tpl::TemplateNumber, night_level);
ENTITY(tpl::TemplateTime, night_start);
ENTITY(tpl::TemplateTime, night_end);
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
ENTITY(tpl::TemplateNumber, humidity_alarm_threshold);
ENTITY(tpl::TemplateNumber, outdoor_sensor_share);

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
ENTITY(tpl::TemplateSwitch, night_switch);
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
ENTITY(esphome::sensor::Sensor, ntc_innen_live);
ENTITY(esphome::ntc::NTC, temp_zuluft);
ENTITY(esphome::ntc::NTC, temp_abluft);
ENTITY(esphome::homeassistant::HomeassistantSensor, outdoor_humidity);
ENTITY(esphome::homeassistant::HomeassistantSensor, outdoor_temp_reference);
ENTITY(tpl::TemplateSensor, outdoor_temp);
ENTITY(tpl::TemplateTextSensor, outdoor_temp_source);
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
ENTITY(esphome::text::Text, room_key_text);
ENTITY(tpl::TemplateBinarySensor, room_key_custom);
ENTITY(tpl::TemplateBinarySensor, room_key_mismatch);
ENTITY(tpl::TemplateSwitch, setup_done_switch);
ENTITY(tpl::TemplateTextSensor, effective_co2_bewertung);
ENTITY(tpl::TemplateTextSensor, direction_display);
ENTITY(tpl::TemplateTextSensor, hvac_status);
ENTITY(tpl::TemplateTextSensor, dashboard_device_id);
ENTITY(tpl::TemplateTextSensor, dashboard_floor_id);
ENTITY(tpl::TemplateTextSensor, dashboard_room_id);
ENTITY(tpl::TemplateTextSensor, dashboard_phase);
ENTITY(tpl::TemplateSensor, heat_recovery_efficiency);
ENTITY(tpl::TemplateSensor, temp_zuluft_wrg);
ENTITY(tpl::TemplateSensor, filter_operating_days_sensor);
ENTITY(tpl::TemplateBinarySensor, filter_change_alarm);
ENTITY(tpl::TemplateBinarySensor, filter_change_soon);
ENTITY(tpl::TemplateBinarySensor, fan_fault);
ENTITY(tpl::TemplateTextSensor, fan_status);
ENTITY(tpl::TemplateBinarySensor, air_sensor_fault);
ENTITY(tpl::TemplateBinarySensor, climate_sensor_fault);
ENTITY(tpl::TemplateBinarySensor, humidity_alarm);
ENTITY(esphome::button::Button, filter_reset_btn);
ENTITY(esphome::button::Button, force_restart_button);
ENTITY(esphome::button::Button, force_discovery_button);
ENTITY(esphome::button::Button, api_key_reset_button);
ENTITY(esphome::button::Button, firmware_check_button);
ENTITY(esphome::http_request::HttpRequestUpdate, firmware_update);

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
#include "auto_mode.h"
#include "system_lifecycle.h"
#include "led_feedback.h"
#include "user_input.h"
#include "frost_helpers.h"
#include "wrg_dashboard/wrg_dashboard.h"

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
    room("co2_boost_start", co2_boost_start, co2_boost_start_val, st::CO2_BOOST_START);
    room("co2_boost_target", co2_boost_target, co2_boost_target_val, st::CO2_BOOST_TARGET);
    room("co2_boost_duration", co2_boost_duration, co2_boost_duration_val, st::CO2_BOOST_DURATION);
    room("night_level", night_level, night_level_val, st::NIGHT_LEVEL, [](int) { evaluate_auto_mode(); });
    auto time_of_day = [](tpl::TemplateTime *entity, RestoringGlobalsComponent<int> *g) {
      entity->lambda = [g] { return g->value(); };
      entity->control = [entity, g](int hour, int minute) {
        set_room_time(g->value(), entity, hour, minute);
        evaluate_auto_mode();
      };
    };
    time_of_day(night_start, night_start_val);
    time_of_day(night_end, night_end_val);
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
    numbers_["vent_timer"] = {vent_timer, set_ventilation_timer, true, nullptr, 30.0f};
    numbers_["sync_interval_config"] = {sync_interval_config, set_sync_interval_handler, true, nullptr, 1.0f};
    using F = ventosync::config::ConfigField;
    numbers_["config_floor_id"] = {config_floor_id, [](float x) { update_config_id(F::FLOOR_ID, x); }, true, nullptr, 1.0f};
    numbers_["config_room_id"] = {config_room_id, [](float x) { update_config_id(F::ROOM_ID, x); }, true, nullptr, 1.0f};
    numbers_["config_device_id"] = {config_device_id, [](float x) { update_config_id(F::DEVICE_ID, x); }, true, nullptr, 1.0f};

    numbers_["nox_boost_threshold"] = {nox_boost_threshold, [](float x) {
      nox_state::threshold = ventosync::nox::clamp_threshold(x);
    }, true, nullptr, 20.0f};
    numbers_["humidity_alarm_threshold"] = {humidity_alarm_threshold, [this](float x) {
      humidity_threshold_ = static_cast<int>(ventosync::humidity_alarm::clamp_threshold(x));
    }, true, nullptr, static_cast<float>(ventosync::humidity_alarm::DEFAULT_THRESHOLD_PCT)};
    numbers_["outdoor_sensor_share"] = {outdoor_sensor_share, [](float x) {
      id(outdoor_sensor_share_val) = static_cast<int>(std::lround(x));
      id(outdoor_sensor_share).publish_state(id(outdoor_sensor_share_val));
    }, false, outdoor_sensor_share_val};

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
    night_switch->write = [](bool on) {
      id(night_enabled_val) = on;
      id(night_switch).publish_state(on);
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
      const uint32_t ms = id(auto_mode_active) ? ventilation_ctrl->level_override.remaining_ms(millis()) : 0;
      return static_cast<float>((ms + 59999u) / 60000u);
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
    v->set_co2_boost_start_global(co2_boost_start_val);
    v->set_co2_boost_target_global(co2_boost_target_val);
    v->set_co2_boost_duration_global(co2_boost_duration_val);
    v->set_night_enabled_global(night_enabled_val);
    v->set_night_level_global(night_level_val);
    v->set_night_start_global(night_start_val);
    v->set_night_end_global(night_end_val);
    v->set_vent_return_mode_global(vent_return_mode_index);
    v->set_vent_timer_global(vent_timer_val);
    v->set_device_name_text(device_name);
    setup_dashboard();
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

    child_lock_switch->publish_state(id(child_lock_active));
    smart_climate_control->publish_state(id(hvac_enabled_val));
    nox_boost_switch->publish_state(id(nox_boost_enabled_val));
    night_switch->publish_state(id(night_enabled_val));
    peer_check_switch->publish_state(id(peer_check_enabled));
    int done = 0;
    esphome::Preference("setup_done").load(&done);
    setup_done_switch->publish_state(done != 0);
    const sim::Mac mac = fake::host->mac();
    char suffix[8];
    snprintf(suffix, sizeof(suffix), "%02x%02x%02x", mac[3], mac[4], mac[5]);
    esphome::App.name = std::string("ventosync-") + suffix;
    dashboard_.set_html(sim::DASHBOARD_PAGE, sizeof(sim::DASHBOARD_PAGE));
    dashboard_.setup();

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
    every(1000, [this] { update_display_entities(); });
    every(1000, [this] {  // hardware_fan.yaml
      const float rpm = sensors_.tacho_rpm < 0.0f ? -sensors_.tacho_rpm * std::abs(fan_output_speed) * 4200.0f : sensors_.tacho_rpm;
      const bool fault = update_fan_monitor(rpm);
      if (fan_fault->has_state() || ventosync::fan::has_tacho(current_fan_type())) fan_fault->publish_state(fault);
    });
    every(5000, [] { fan_status->publish_state(fan_status_text()); });
    every(60000, [this] {  // logic_maintenance.yaml
      if (!is_filter_reminder_pending() || !esphome::api::api_instance.connected) return;
      filter_messages_.push_back(filter_reminder_text());
      id(filter_reminder_sent) = true;
    });
    every(5000, [this] {
      sample_ntcs();
      sample_efficiency();
    });
    every(10000, [this] {
      sample_board();
      sample_alarms();
      check_board_temperature();
    });
    every(30000, [this] { effective_co2->publish_state(effective_co2_value()); });
    every(5000, [this] { fan_rpm->publish_state(calculate_virtual_fan_rpm(sensors_.tacho_rpm)); });
    every(10000, [] {
      guard_config_sync();
      frost_protection_tick();
      outdoor_temp->publish_state(std::round(outdoor_state::estimator.value() * 10.0f) / 10.0f);  // sensor_outdoor_temp.yaml
      outdoor_temp_source->publish_state(ventosync::outdoor::source_label(outdoor_state::estimator.source()));
      outdoor_sensor_share->publish_state(id(outdoor_sensor_share_val));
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
    sntp_time->time.hour = static_cast<uint8_t>(sensors_.unix_time % 86400 / 3600);
    sntp_time->time.minute = static_cast<uint8_t>(sensors_.unix_time % 3600 / 60);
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
    fake::httpd_task();
    dashboard_.loop();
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
    s.outdoor_temp = outdoor_temp->state;
    s.outdoor_source = outdoor_temp_source->state;
    s.outdoor_share = id(outdoor_sensor_share_val);
    s.temp_in = temp_abluft->state;
    s.efficiency = efficiency_;
    s.energy_wh = energy_wh_;
    s.supply_temp = supply_temp_;
    s.rpm = fan_rpm->state;
    s.nox_active = v->nox_local_active;
    s.co2_boost = v->co2_boost_local;
    const std::pair<const char *, esphome::light::LightState *> leds[] = {
        {"power", status_led_power}, {"master", status_led_master}, {"wrg", status_led_mode_wrg},
        {"vent", status_led_mode_vent}, {"l1", status_led_l1}, {"l2", status_led_l2}, {"l3", status_led_l3},
        {"l4", status_led_l4}, {"l5", status_led_l5}};
    for (const auto &[name, led] : leds) s.leds[name] = {led->on ? led->brightness : 0.0f, led->effect};
    s.pwm_hz = fan_pwm_primary->frequency;
    s.external_antenna = fake::gpio_output[3] && fake::gpio_level[3] == 0 && fake::gpio_output[14] && fake::gpio_level[14] == 1;
    s.filter_hours = id(filter_operating_hours);
    s.filter_changed = id(filter_last_change_ts);
    s.filter_due = is_filter_change_due();
    s.filter_soon = is_filter_change_soon();
    s.filter_messages = filter_messages_;
    s.config_summary = build_config_summary();
    s.phase = get_phase_short();
    s.mean_efficiency = mean_efficiency_;
    s.ntc_lag_s = ventosync::hrv::get_calculator().ntc_lag_s();
    for (const auto &p : v->peers) {
      s.peer_ids.push_back(p.device_id);
      s.peer_names.emplace_back(p.name.data());
    }
    s.card_on = ventosync_hrv_fan->state;
    s.card_speed = ventosync_hrv_fan->speed;
    s.card_preset = ventosync_hrv_fan->preset;
    s.pushes = pushes_;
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
      if (id != "vent_timer") n.entity->publish_state(value);  // vent_timer: optimistic: false
      esphome::Preference("number." + id).save(&value);
    }
  }
  float number(const std::string &id) override { return numbers_.at(id).entity->state; }
  int global(const std::string &id) override {
    if (id == "hvac_enabled") return hvac_enabled_val->value();
    if (id == "nox_boost") return nox_boost_enabled_val->value();
    if (id == "night_enabled") return night_enabled_val->value();
    if (id == "night_start") return night_start_val->value();
    if (id == "night_end") return night_end_val->value();
    if (id == "vacation_mode") return vacation_preset_mode_index_val->value();
    if (id == "vent_timer") return vent_timer_val->value();
    if (id == "sync_interval") return static_cast<int>(ventilation_ctrl->sync_interval_ms / 60000u);
    if (id == "led_percent") return static_cast<int>(std::lround(max_led_brightness->value() * 100.0f));
    if (id == "child_lock") return child_lock_active->value();
    if (id == "watchdog_restarts") return watchdog_restarts_count->value();
    return numbers_.at(id).global->value();
  }
  void set_switch(const std::string &id, bool on) override {
    if (id == "hvac") smart_climate_control->write(on);
    if (id == "nox_boost") nox_boost_switch->write(on);
    if (id == "night") night_switch->write(on);
    if (id == "child_lock") child_lock_switch->write(on);
    if (id == "ignore_window") ignore_window_guard_switch->write(on);
  }
  void set_name(const std::string &name) override {
    ventilation_ctrl->trigger_sync();
    device_name->publish_state(name);
    fake::host->nvs_save("device_name", sim::Bytes(name.begin(), name.end()));
  }
  void set_room_key(const std::string &passphrase) override { update_room_key(passphrase); }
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
  sim::HttpResponse http(const sim::HttpRequest &request) override {
    int fd = -1;
    return handle(request, fd);
  }
  sim::HttpResponse http_stream(const sim::HttpRequest &request, int &fd, int send_buffer) override {
    int ends[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, ends) != 0) std::abort();
    fd = ends[0];
    auto response = handle(request, fd);
    if (fd == -1) close(ends[0]), close(ends[1]);
    else fd = ends[1];
    if (send_buffer > 0 && fd != -1) fake::connections[ends[0]].max_send = static_cast<size_t>(send_buffer);
    return response;
  }
  void set_mdns(const std::vector<sim::MdnsAnswer> &answers, bool running, uint16_t port) override {
    fake::mdns_answers = answers;
    fake::mdns_running = running;
    esphome::wrg_dashboard::WrgDashboard::peer_port = port;
  }
  int mdns_searches() override { return fake::mdns_searches; }
  int mdns_open() override { return fake::mdns_open; }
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
  /// One request in the httpd task; `fd` = our end of the connection, -1 if it is not kept open.
  sim::HttpResponse handle(const sim::HttpRequest &request, int &fd) {
    sim::HttpResponse response;
    httpd_req_t raw;
    raw.fd = fd;
    raw.response = &response;
    AsyncWebServerRequest req(request, &raw);
    for (auto *handler : web_server_.handlers) {
      if (!handler->canHandle(&req)) continue;
      handler->handleRequest(&req);
      break;
    }
    if (raw.sess_ctx == nullptr) {
      fd = -1;
    } else {
      fake::connections[fd].ctx = raw.sess_ctx;
      fake::connections[fd].free_ctx = raw.free_ctx;
    }
    return response;
  }
  /// wrg_dashboard: block of ventosync_core.yaml.
  void setup_dashboard() {
    namespace st = ventosync::settings;
    auto &d = dashboard_;
    d.set_web_server_base(&web_server_);
    d.set_firmware_info("1.2.3", "ventosync-sim");
    d.set_ventilation_ctrl(ventilation_ctrl);
    d.set_scd41_co2(scd41_co2);
    d.set_effective_co2(effective_co2);
    d.set_scd41_temperature(scd41_temperature);
    d.set_scd41_humidity(scd41_humidity);
    d.add_sensor("temperature", temperature);
    d.add_sensor("outdoor_humidity", outdoor_humidity);
    d.add_sensor("outdoor_temp", outdoor_temp);
    d.add_sensor("temp_zuluft", temp_zuluft);
    d.add_sensor("temp_abluft", temp_abluft);
    d.add_sensor("temp_zuluft_wrg", temp_zuluft_wrg);
    d.add_sensor("heat_recovery_efficiency", heat_recovery_efficiency);
    d.add_sensor("fan_rpm", fan_rpm);
    d.add_sensor("filter_operating_days", filter_operating_days_sensor);
    d.add_sensor("auto_override_min", auto_override_remaining);
    d.add_sensor("nox_index", sgp41_nox_index);
    d.add_binary_sensor("filter_change_alarm", filter_change_alarm);
    d.add_binary_sensor("filter_change_soon", filter_change_soon);
    d.add_binary_sensor("fan_fault", fan_fault);
    d.add_binary_sensor("air_sensor_fault", air_sensor_fault);
    d.add_binary_sensor("climate_sensor_fault", climate_sensor_fault);
    d.add_binary_sensor("humidity_alarm", humidity_alarm);
    d.add_binary_sensor("radar_presence", radar_presence);
    d.add_binary_sensor("room_key_custom", room_key_custom);
    d.add_binary_sensor("room_key_mismatch", room_key_mismatch);
    d.set_firmware_update(firmware_update);
    d.add_text_sensor("room_co2_bewertung", effective_co2_bewertung);
    d.add_text_sensor("device_id", dashboard_device_id);
    d.add_text_sensor("floor_id", dashboard_floor_id);
    d.add_text_sensor("room_id", dashboard_room_id);
    d.add_text_sensor("phase", dashboard_phase);
    d.add_text_sensor("direction_display", direction_display);
    d.add_text_sensor("fan_status", fan_status);
    d.add_text_sensor("outdoor_temp_source", outdoor_temp_source);
    d.add_text_sensor("auto_status", automatik_status);
    d.add_text_sensor("auto_reason", automatik_grund);
    d.add_text_sensor("hvac_status", hvac_status);
    auto number = [&](const char *key, const char *id, st::Range range) {
      auto *entity = numbers_.at(id).entity;
      entity->name = id;
      entity->traits = {static_cast<float>(range.min), static_cast<float>(range.max)};
      entity->control = [this, id](float v) { set_number(id, v); };
      d.add_number(key, entity);
    };
    for (const auto &s : st::ROOM_SETTINGS) {
      if (s.kind == st::Kind::NUMBER) number(s.key.data(), s.yaml_id.data(), s.range);
    }
    number("fan_intensity_display", "fan_intensity_display", {1, 10});
    number("nox_boost_threshold", "nox_boost_threshold", {20, 100});
    number("humidity_alarm_threshold", "humidity_alarm_threshold", {60, 85});
    number("outdoor_sensor_share", "outdoor_sensor_share", {ventosync::outdoor::SHARE_MIN_PCT, ventosync::outdoor::SHARE_MAX_PCT});
    number("config_floor_id", "config_floor_id", {0, 9});
    number("config_room_id", "config_room_id", {0, 10});
    number("config_device_id", "config_device_id", {1, 25});
    auto select = [&](const char *key, auto *entity, std::vector<const char *> options, std::function<void(const std::string &)> fn) {
      entity->traits.options = std::move(options);
      entity->control = std::move(fn);
      d.add_select(key, entity);
    };
    const std::vector<const char *> modes(std::begin(MODE_NAMES), std::end(MODE_NAMES));
    select("luefter_modus", luefter_modus, modes, set_operating_mode_select);
    select("vacation_mode", vacation_mode_select, modes, vacation_set_preset_mode);
    select("config_phase", config_phase, {PHASE_A, PHASE_B}, [this](const std::string &o) { set_phase(o == PHASE_A); });
    select("fan_type", config_fan_type, {std::begin(ventosync::fan::FAN_TYPE_NAMES), std::end(ventosync::fan::FAN_TYPE_NAMES)},
           set_fan_type);
    peer_check_switch->write = [](bool on) {
      id(peer_check_enabled) = on;
      id(peer_check_switch).publish_state(on);
      sync_settings_to_peers();
    };
    setup_done_switch->write = [](bool on) {
      const int done = on;
      esphome::Preference("setup_done").save(&done);
      id(setup_done_switch).publish_state(on);
    };
    d.add_switch("hvac_enabled", smart_climate_control);
    d.add_switch("nox_boost", nox_boost_switch);
    d.add_switch("night_enabled", night_switch);
    d.add_time("night_start", night_start);
    d.add_time("night_end", night_end);
    d.add_switch("child_lock", child_lock_switch);
    d.add_switch("ignore_window_guard", ignore_window_guard_switch);
    d.add_switch("peer_check", peer_check_switch);
    d.add_switch("setup_done", setup_done_switch);
    device_name->traits.max = 31;
    device_name->control = [this](const std::string &v) { set_name(v); };
    d.add_text("device_name", device_name);
    room_key_text->traits.max = 32;
    room_key_text->control = [this](const std::string &v) { set_room_key(v); };
    d.add_text("room_key", room_key_text);
    filter_reset_btn->on_press = reset_filter_counters;
    force_restart_button->on_press = esp_restart;
    force_discovery_button->on_press = force_discovery_with_diagnostics;
    d.add_button("filter_reset", filter_reset_btn);
    d.add_button("restart", force_restart_button);
    d.add_button("force_discovery", force_discovery_button);
    api_key_reset_button->on_press = reset_api_key;
    firmware_check_button->on_press = [this] { firmware_update->check(sensors_.latest_firmware); };
    d.add_button("api_key_reset", api_key_reset_button);
    d.add_button("firmware_check", firmware_check_button);
    for (const auto &[key, value] : std::initializer_list<std::pair<const char *, int>>{
             {"config_floor_id", 1}, {"config_room_id", 1}, {"config_device_id", 1}, {"fan_type", 0},
             {"automatik_min_luefterstufe", df::AUTO_MIN_FAN_LEVEL}, {"automatik_max_luefterstufe", df::AUTO_MAX_FAN_LEVEL},
             {"auto_co2_threshold", df::AUTO_CO2_THRESHOLD_PPM}, {"auto_humidity_threshold", df::AUTO_HUMIDITY_THRESHOLD_PCT},
             {"auto_summer_cooling_threshold", 22}, {"auto_override_duration", 60},
             {"co2_boost_start", 1200}, {"co2_boost_target", 800}, {"co2_boost_duration", 60},
             {"night_level", 3}, {"night_start", 1320}, {"night_end", 360},
             {"auto_presence_slider", 0}, {"humidity_alarm_threshold", 70},
             {"hvac_co2_threshold", 1200}, {"hvac_max_fan_level", 3}, {"hvac_emergency_co2", 1500},
             {"vacation_intensity", df::VACATION_LEVEL}, {"led_max_brightness", df::LED_MAX_BRIGHTNESS_PCT}, {"vacation_mode", df::VACATION_MODE_INDEX}}) {
      d.add_default(key, static_cast<float>(value));
    }
  }
  /// Template sensors of ui_controls.yaml, device_config.yaml, logic_maintenance.yaml and sensor_hrv_efficiency.yaml.
  void update_display_entities() {
    effective_co2_bewertung->publish_state(get_co2_classification(effective_co2->state));
    direction_display->publish_state(last_fan_pwm_level < 0.45f   ? "Abluft (Raus)"
                                     : last_fan_pwm_level > 0.55f ? "Zuluft (Rein)" : "Stillstand");
    hvac_status->publish_state(ventosync::hvac::state_label(hvac_state::last_decision.state));
    dashboard_device_id->publish_state(std::to_string(ventilation_ctrl->device_id));
    dashboard_floor_id->publish_state(std::to_string(ventilation_ctrl->floor_id));
    dashboard_room_id->publish_state(std::to_string(ventilation_ctrl->room_id));
    dashboard_phase->publish_state(get_phase_short());
    room_key_custom->publish_state(espnow_auth_state::custom_room_key);
    room_key_mismatch->publish_state(is_foreign_room_key_heard());
    heat_recovery_efficiency->publish_state(mean_efficiency_);
    temp_zuluft_wrg->publish_state(supply_temp_);
    filter_operating_days_sensor->publish_state(id(filter_operating_hours) / 24.0f);
    filter_change_alarm->publish_state(is_filter_change_due());
    filter_change_soon->publish_state(is_filter_change_soon());
    auto_override_remaining->update();
  }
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
    const float reference = sensors_.outdoor_reference;  // "unavailable" arrives as NaN
    if (std::isnan(reference) != std::isnan(outdoor_temp_reference->state) ||
        (!std::isnan(reference) && outdoor_temp_reference->state != reference))
      outdoor_temp_reference->publish_state(reference);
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
    // Only the variants with a sensor board have the failure sensor.
    had_co2_ = had_co2_ || !std::isnan(sensors_.co2);
    if (had_co2_) publish_alarm(air_sensor_fault, update_air_sensor_fault(scd41_co2->state, "CO2-Sensor"), [](bool on) {
      push(on ? "CO2-Sensor ausgefallen" : "CO2-Sensor wieder in Ordnung", on ? air_sensor_fault_text() : "");
    });
  }
  /// on_press / on_release: only a change after the first state fires.
  static void publish_alarm(tpl::TemplateBinarySensor *sensor, bool on, const std::function<void(bool)> &changed) {
    const bool fire = sensor->has_state() && sensor->state != on;
    sensor->publish_state(on);
    if (fire) changed(on);
  }
  static void push(const std::string &title, const std::string &text) { pushes_.push_back(title + " | " + text); }
  /// climate_alarms.yaml and the SHT45 part of sensor_SGP41_SHT45.yaml (a board with a NOx sensor).
  void sample_alarms() {
    has_sht45_ = has_sht45_ || (!std::isnan(sensors_.nox_index) && !std::isnan(sensors_.humidity));
    if (has_sht45_) publish_alarm(climate_sensor_fault, update_climate_sensor_fault(scd41_humidity->state), [](bool on) {
      push(on ? "Temperatur- und Feuchtesensor ausgefallen" : "Temperatur- und Feuchtesensor wieder in Ordnung",
           on ? climate_sensor_fault_text() : "");
    });
    publish_alarm(humidity_alarm, update_humidity_alarm(humidity_threshold_), [](bool on) {
      auto &alarm = climate_alarm_state::humidity;
      if (on && alarm.take_start_message(millis())) push("Hohe Luftfeuchtigkeit", humidity_alarm_text());
      if (!on && alarm.take_end_message()) push("Luftfeuchtigkeit wieder in Ordnung", "");
    });
  }
  /// on_value_range of logic_safety.yaml: warning from 50 °C, all-clear below 48 °C.
  void check_board_temperature() {
    temperature->publish_state(sensors_.board_temp);
    update_thermal_shutdown(sensors_.board_temp);
    if (board_temperature_lost(sensors_.board_temp)) push("BMP390", "");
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
    // In heat recovery the outdoor NTC also sees a share of the room heat (outdoor_temp.h).
    const bool warmed = both && ventilation_ctrl->state_machine.current_mode == MODE_ECO_RECOVERY;
    const float intake = warmed ? out + sensors_.ntc_out_room_share * (in - out) : out;
    const float at_outdoor_ntc = hw.direction_in || !both ? intake : in - RECOVERED * (in - out);
    const float at_indoor_ntc = !hw.direction_in || !both ? in : out + RECOVERED * (in - out);
    // The live value lags behind the air like the real NTC (first order).
    const float before = ntc_innen_live->state;
    ntc_innen_live->publish_state(std::isnan(before) || std::isnan(at_indoor_ntc)
                                      ? at_indoor_ntc
                                      : before + (at_indoor_ntc - before) * (1.0f - std::exp(-5.0f / sensors_.ntc_lag_s)));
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
    ventosync::hrv::Sample sample;
    sample.now_ms = millis();
    sample.supply = ventilation_ctrl->state_machine.get_target_state(sample.now_ms).direction_in;
    sample.heat_recovery = sm.current_mode == MODE_ECO_RECOVERY && !thermal_shutdown::active;
    sample.phase_ms = sm.cycle_duration_ms;
    sample.t_indoor_ntc = ntc_innen_live->state;
    sample.t_room = temp_abluft->state;
    sample.t_outside = temp_zuluft->state;
    sample.flow_m3h = ventosync::fan::volume_flow_m3h(ventilation_ctrl->current_fan_intensity, current_fan_type());
    auto &calculator = ventosync::hrv::get_calculator();
    if (!calculator.update(sample)) return;
    const auto &values = calculator.values();
    supply_temp_ = outdoor_state::estimator.supply_air(values.supply_temp, temp_abluft->state);
    efficiency_ = values.phase_pct;
    energy_wh_ = values.energy_wh;
    mean_efficiency_ = values.mean_pct;
  }
  void every(uint32_t period, std::function<void()> fn) { intervals_.push_back({period, millis(), std::move(fn)}); }

  std::map<std::string, Number> numbers_;
  std::vector<Interval> intervals_;
  esphome::Component board_;  ///< Driver of the sensor board at H2 (SCD43 or SGP41 + SHT45)
  sim::Sensors sensors_;
  uint32_t board_ok_ms_ = 0, co2_ok_ms_ = 0;
  bool had_co2_ = false;
  bool has_sht45_ = false;
  int humidity_threshold_ = ventosync::humidity_alarm::DEFAULT_THRESHOLD_PCT;
  static inline std::vector<std::string> pushes_;
  std::array<uint32_t, 2> ntc_ok_ms_{};
  std::vector<std::string> filter_messages_;
  float efficiency_ = NAN, energy_wh_ = NAN, supply_temp_ = NAN, mean_efficiency_ = NAN;
  uint32_t ui_timeout_start_ = 0;
  bool ui_timeout_running_ = false;
  bool controller_frozen_ = false;
  esphome::web_server_base::WebServerBase web_server_;
  /// Never destroyed, like on the device (it owns the open /stream sessions).
  esphome::wrg_dashboard::WrgDashboard &dashboard_ = *new esphome::wrg_dashboard::WrgDashboard();
};

}  // namespace

extern "C" __attribute__((visibility("default"))) sim::Device *create_device(sim::Host *host, const char *key_hex) {
  fake::host = host;
  static SimDevice device(key_hex);
  return &device;
}
