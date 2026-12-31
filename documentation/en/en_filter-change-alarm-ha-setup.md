# 🧹 Filter Change Alarm & Home Assistant Setup

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_filter-change-alarm-ha-setup.md)


VentoSync features intelligent predictive filter monitoring to ensure optimal air throughput, motor longevity, and indoor air hygiene.

---

## ⚙️ Filter Monitoring Logic

The system automatically tracks the operating hours (time in any mode except `Aus`, including the pauses of `Stoßlüftung`) and triggers an alarm when:

- **Operating Hours > 365 days** (8760h runtime), or
- **Calendar Time > 3 years** since the last filter change.

**Reminder in advance** *(1.8.0)*: 14 days before one of the two limits is reached, the device sends a push message via `notify.notify` ("Der Filter ist in etwa 14 Tagen fällig …"). It comes once per filter; if Home Assistant is not reachable at that moment, it follows later. The device must be allowed to perform actions in Home Assistant (*ESPHome → Configure*). The change that is due is still reported by the alarm, see the automation below.

**Available Entities:**

| Entity | Type | Description |
| --- | --- | --- |
| `binary_sensor.filterwechsel_alarm` | Binary Sensor | `ON` = filter change recommended |
| `binary_sensor.filter_bald_faellig` | Binary Sensor | `ON` = filter change due within 14 days |
| `sensor.filter_betriebstage` | Sensor | Operating time in days since last change |
| `button.filterwechsel_reset` | Button | Press after filter change → resets counter |

**Example: Push notification via HA Automation**

Add the following automation to your Home Assistant `configuration.yaml` (in `automations.yaml` omit the first line `automation:`). Adjust the entity IDs — Home Assistant normally prefixes them with the device name:

```yaml
automation:
  - alias: "Filter Change Notification"
    triggers:
      - trigger: state
        entity_id: binary_sensor.filterwechsel_alarm
        to: "on"
    actions:
      - action: notify.mobile_app_<your_device>
        data:
          title: "🧹 Filter change recommended"
          message: >-
            The ventilation system has reached {{ states("sensor.filter_betriebstage") }} operating days
            since the last filter change. Please check and change filter.
          data:
            tag: "filter_change"
            importance: high
```

> 💡 **After the filter change:** Press the button `Filterwechsel (Reset)` in Home Assistant to reset the operating hours and the calendar timer.
