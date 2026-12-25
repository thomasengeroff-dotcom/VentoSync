
  > **⚙️ Voraussetzung für das Feuchte-Management: `sensor.outdoor_humidity` in Home Assistant**
  >
  > Das Feuchte-Management benötigt eine Außenluftfeuchtigkeit aus Home Assistant. Der ESPHome-Code erwartet die Entity-ID `sensor.outdoor_humidity` (konfiguriert in `packages/integration/homeassistant.yaml`). Es gibt zwei Wege, diesen Sensor bereitzustellen:
  >
  > **Option A: Wetterdienst-Integration** (kein zusätzlicher Sensor nötig)
  >
  > Installiere eine Wetter-Integration (z.B. [OpenWeatherMap](https://www.home-assistant.io/integrations/openweathermap/), [Met.no](https://www.home-assistant.io/integrations/met/)) und erstelle in `configuration.yaml` einen Template-Sensor:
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
  > **Option B: Physischer Außensensor** (z.B. ESP32 + BME280/SHT31 auf Balkon/Terrasse)
  >
  > Wenn der Außensensor bereits als HA-Entity existiert (z.B. `sensor.balkon_sht31_humidity`), erstelle einen Alias:
  >
  > ```yaml
  > template:
  >   - sensor:
  >       - name: "Outdoor Humidity"
  >         unique_id: outdoor_humidity
  >         unit_of_measurement: "%"
  >         state: "{{ states('sensor.balkon_sht31_humidity') }}"
  >         device_class: humidity
  > ```
  >
  > **Alternativ:** Wenn du die Firmware selbst baust, ändere direkt die `entity_id` in `packages/integration/homeassistant.yaml` auf deinen Sensor:
  >
  > ```yaml
  > entity_id: sensor.balkon_sht31_humidity  # statt sensor.outdoor_humidity
  > ```
  >
  > 💡 **Ohne `sensor.outdoor_humidity`** (fehlt oder `unavailable`) findet **keine Feuchteregelung** statt: Die Firmware kann nicht beurteilen, ob Außenluft den Raum trocknet, und ignoriert deshalb den Feuchtebedarf — ebenso den Schimmelschutz der Klima-Koordination. CO2-Regelung und Grundlüftung laufen weiter. Fehlen nur die Temperaturen, wird die relative statt der absoluten Feuchte verglichen.
