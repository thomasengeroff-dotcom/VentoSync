# 🔌 MQTT Integration for External Systems

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_mqtt-integration.md)


VentoSync supports optional MQTT publishing for integration with **Node-RED**, **openHAB**, **ioBroker**, **IP-Symcon**, **LOXONE**, **Homey**, and any other MQTT-based automation platform — without affecting the native Home Assistant integration.

---

## 🌐 Supported Systems & Compatibility

VentoSync can be integrated into virtually any modern smart home ecosystem through its hybrid architecture (Native ESPHome API, MQTT, and Local Web Dashboard):

| Ecosystem / Platform | Integration Type | Description / Protocol |
|---|---|---|
| **🏠 Home Assistant** | **Native** *(Primary)* | Deep, seamless integration via ESPHome Native API (`api:`). Automatic discovery of all sensors, controls, modes, and diagnostic entities. |
| **🔴 Node-RED** | **Direct** *(MQTT)* | Full bidirectional control and telemetry via standard MQTT topic subscription and publishing. |
| **⭕ openHAB** | **Direct** *(MQTT)* | Generic MQTT Things and Channels with full telemetry and command capabilities. |
| **🔵 ioBroker** | **Direct** *(MQTT)* | Integration via the ioBroker MQTT Broker/Client adapter. |
| **🟦 IP-Symcon (SYMCON)** | **Direct** *(MQTT)* | Bidirectional communication via the native MQTT Server/Client module. |
| **🟩 LOXONE** | **Direct** *(MQTT)* | Connection via Loxone Miniserver MQTT Gateway or HTTP endpoints. |
| **🌈 Homey** | **Direct** *(MQTT)* | Integration via Homey MQTT Hub & Client apps. |
| **🍏 Apple Home (HomeKit)** | **Indirect** *(Bridge)* | Exposed via Home Assistant HomeKit Bridge or Matter integration. |
| **🏠 Google Home** | **Indirect** *(Bridge)* | Exposed via Home Assistant Google Assistant integration. |
| **🔊 Amazon Alexa** | **Indirect** *(Bridge)* | Exposed via Home Assistant Alexa integration. |

---

## ✨ Overview

The MQTT integration package (`packages/integration/mqtt.yaml`) adds ESPHome's built-in MQTT component alongside the existing native API. All registered entities (sensors, selects, numbers, switches, buttons, fans, text sensors, binary sensors, events) are automatically published to an MQTT broker — no per-entity configuration required.

**Key design decisions:**

- **Additive, not replacing**: The native Home Assistant API (`api:`) remains active and unmodified. MQTT is a second, independent publishing channel.
- **`discovery: false`**: MQTT discovery is explicitly disabled to prevent ESPHome from auto-registering entities in Home Assistant via MQTT, which would create **duplicate entities** alongside the existing native API integration.
- **Opt-in only**: The MQTT package is never included by default in any hardware variant. Users must explicitly add it.

---

## 🛠️ Setup

### Prerequisites

- A running MQTT broker (e.g., [Mosquitto](https://mosquitto.org/) via the Home Assistant add-on, or a standalone instance)
- Broker credentials (username/password)

### Step 1: Add MQTT secrets

In your `secrets.yaml` (see `secrets_example.yaml` for the template), add:

```yaml
mqtt_broker: "192.168.1.100"     # IP or hostname of your MQTT broker
mqtt_port: "1883"                # Default MQTT port
mqtt_username: "your_username"
mqtt_password: "your_password"
```

### Step 2: Enable the MQTT package

Add a single line to the `packages:` section of your variant YAML (e.g., `ventosync.yaml`, `ventosync_nosensor.yaml`, etc.):

```yaml
packages:
  base: !include packages/base/ventosync_base.yaml
  # ... existing packages ...
  mqtt_integration: !include packages/integration/mqtt.yaml    # <-- Add this line
```

### Step 3: Compile and flash

```bash
esphome compile ventosync.yaml
esphome upload ventosync.yaml --device <IP>
```

> [!NOTE]
> The pre-built release firmware `ventosync-nosensor-mqtt` is compiled with a placeholder broker (`127.0.0.1`), because broker address and credentials are compile-time values. It therefore never reaches a broker. MQTT needs your own build.

> [!WARNING]
> Do not install firmware updates from Home Assistant or the web dashboard on a device with your own MQTT build: the update replaces it with the public release firmware, and MQTT stops working (no MQTT at all, or the placeholder broker). Update the repository and repeat step 3 instead.

---

## 📡 Example MQTT Topics

After enabling MQTT, the device publishes state updates to topics under the `topic_prefix`, which is built from the **substitutions** `floor_id`, `room_id` and `device_id` of the firmware build (default 1/1/1, see [Multi-Unit Setups](#-multi-unit-setups)). For a build with `floor_id: 1`, `room_id: 1`, `device_id: 1`, the topic prefix is `ventosync/1/1/1`:

| Entity Type | Topic | Example Payload |
|---|---|---|
| **Sensor** (CO2) | `ventosync/1/1/1/sensor/scd41_co2/state` | `823` |
| **Sensor** (Temperature) | `ventosync/1/1/1/sensor/scd41_temperatur/state` | `22.4` |
| **Select** (Mode) | `ventosync/1/1/1/select/l__ftermodus/state` | `Smart-Automatik` |
| **Switch** (Child Lock) | `ventosync/1/1/1/switch/kindersicherung/state` | `ON` |
| **Number** (Fan Intensity) | `ventosync/1/1/1/number/l__fter_intensit__t/state` | `5` |
| **Fan** (HRV Fan) | `ventosync/1/1/1/fan/ventosync_hrv/state` | `ON` |
| **Binary Sensor** (Filter Alarm) | `ventosync/1/1/1/binary_sensor/filterwechsel_alarm/state` | `OFF` |
| **Text Sensor** (Direction) | `ventosync/1/1/1/sensor/l__fter_richtung/state` | `Zuluft (Rein)` |
| **Availability** | `ventosync/1/1/1/status` | `online` |

The last part is ESPHome's object ID, formed from the **entity name** (not the YAML ID and not the Home Assistant entity ID): lower case, spaces become `_`, and every other special character becomes `_` per UTF-8 byte — an umlaut therefore becomes **two** underscores (`Lüftermodus` → `l__ftermodus`). Text sensors are published under `sensor/`. To see all topics of a device: `mosquitto_sub -h <broker> -u <user> -P <password> -v -t 'ventosync/1/1/1/#'`.

Command topics follow the pattern `ventosync/<floor>/<room>/<device>/<domain>/<object_id>/command` for controllable entities, e.g. `ventosync/1/1/1/select/l__ftermodus/command` with the payload `Smart-Automatik`. The fan level of the fan entity has its own topic: `…/fan/ventosync_hrv/speed_level/command` (1–10).

---

## 🏠 Multi-Unit Setups

Every device needs its **own build with its own substitutions** — otherwise all devices publish to `ventosync/1/1/1`.

The MQTT `topic_prefix` is fixed at compile time from the substitutions `${floor_id}`, `${room_id}` and `${device_id}` (default 1/1/1 in `packages/base/ventosync_core.yaml`). It does **not** follow the IDs set at runtime in Home Assistant or in the setup wizard. Set the substitutions in the variant YAML of each device to the same values as its runtime IDs:

```yaml
substitutions:
  # ... existing substitutions ...
  floor_id: "1"
  room_id: "2"
  device_id: "1"
```

**Example:** Three units across two rooms, each built with its own IDs, produce isolated topic trees:

| Device | Floor | Room | Device ID | Topic Prefix |
|--------|-------|------|-----------|--------------|
| Office Unit 1 | 1 | 1 | 1 | `ventosync/1/1/1/...` |
| Office Unit 2 | 1 | 1 | 2 | `ventosync/1/1/2/...` |
| Bedroom | 1 | 2 | 1 | `ventosync/1/2/1/...` |

> [!TIP]
> You can subscribe to all devices on a floor with `ventosync/1/#`, all devices in a room with `ventosync/1/1/#`, or all VentoSync devices with `ventosync/#`.

---

## ⚙️ Broker Configuration Examples

### Mosquitto via Home Assistant Add-on

1. Install the **Mosquitto broker** add-on in Home Assistant
2. Create a dedicated MQTT user under **Settings > People > Users** (e.g., `ventosync_mqtt`)
3. Add the credentials to your `secrets.yaml`:
   ```yaml
   mqtt_broker: "homeassistant.local"
   mqtt_port: "1883"
   mqtt_username: "ventosync_mqtt"
   mqtt_password: "your_secure_password"
   ```

### Standalone Mosquitto

Example `mosquitto.conf` ACL entry for VentoSync:

```
# Allow VentoSync read/write on its own topic tree
user ventosync
topic readwrite ventosync/#

# Or restrict to a specific device (Floor 1, Room 1, Device 1):
# topic readwrite ventosync/1/1/1/#
```

---

## ❓ FAQ

### Why is `discovery: false` required?

Without `discovery: false`, ESPHome's MQTT component would publish Home Assistant MQTT discovery messages for every entity. Since VentoSync already uses the native ESPHome API for Home Assistant integration (`packages/integration/homeassistant.yaml`), this would create **duplicate entities** — one set from the native API, another set from MQTT discovery. Disabling discovery prevents this.

### Can I use MQTT without Home Assistant (no native API)?

Yes. `reboot_timeout: 0s` is already set in the `api:` block (`packages/base/esp32c6_common.yaml`), so the device does not reboot when no HA instance connects. Keep the `api:` component: `esphome logs` and Home Assistant use it.

### What happens when the broker is unreachable?

The ventilation keeps running, and the device reconnects by itself as soon as the broker is reachable again. Since *1.2.2* `packages/integration/mqtt.yaml` sets `reboot_timeout: 0s` for this; before, the device restarted every 15 minutes without a broker connection (ESPHome default).

### Does enabling MQTT affect performance?

The MQTT component adds a small amount of RAM usage and network traffic. For the `nosensor` variant (the lightest resource budget), this is minimal and should not impact PID control loop timing. Monitor the `Freier Speicher (RAM)` diagnostic sensor after enabling MQTT to verify.
