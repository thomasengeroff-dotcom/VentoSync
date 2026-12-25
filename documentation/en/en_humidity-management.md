> **⚙️ Prerequisite for Humidity Management: `sensor.outdoor_humidity` in Home Assistant**
>
> Humidity management requires the outdoor air humidity from Home Assistant. The ESPHome code expects the entity ID `sensor.outdoor_humidity` (configured in `packages/integration/homeassistant.yaml`). There are two ways to provide this sensor:
>
> **Option A: Weather Service Integration** (no additional sensor needed)
>
> Install a weather integration (e.g., [OpenWeatherMap](https://www.home-assistant.io/integrations/openweathermap/), [Met.no](https://www.home-assistant.io/integrations/met/)) and create a template sensor in `configuration.yaml`:
>
> ```yaml
> template:
>   - sensor:
>       - name: "Outdoor Humidity"
>         unique_id: outdoor_humidity
>         unit_of_measurement: "%"
>         state: "{{ state_attr('weather.home', 'humidity') }}"
>         device_class: humidity
> ```
>
> **Option B: Physical Outdoor Sensor** (e.g., ESP32 + BME280/SHT31 on balcony/terrace)
>
> If the outdoor sensor already exists as an HA entity (e.g., `sensor.balcony_sht31_humidity`), create an alias:
>
> ```yaml
> template:
>   - sensor:
>       - name: "Outdoor Humidity"
>         unique_id: outdoor_humidity
>         unit_of_measurement: "%"
>         state: "{{ states('sensor.balcony_sht31_humidity') }}"
>         device_class: humidity
> ```
>
> **Alternatively:** If you build the firmware yourself, change the `entity_id` directly in `packages/integration/homeassistant.yaml` to your sensor:
>
> ```yaml
> entity_id: sensor.balcony_sht31_humidity  # instead of sensor.outdoor_humidity
> ```
>
> 💡 **Without `sensor.outdoor_humidity`** (missing or `unavailable`) there is **no humidity control**: the firmware cannot tell whether outdoor air would dry the room, so it ignores the humidity demand — and the mold guard of Smart Climate Control. CO2 control and base ventilation keep working. If only the temperatures are missing, relative instead of absolute humidity is compared.
