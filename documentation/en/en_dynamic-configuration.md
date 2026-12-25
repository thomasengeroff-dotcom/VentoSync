# 🔧 Dynamic Device Configuration via Home Assistant

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_dynamic-configuration.md)

## Overview

Instead of hardcoding device addresses in YAML code, all ventilation units of the same hardware variant can be flashed with the **exact same firmware binary**. Individual configuration (floor, room, device ID, phase) is then configured conveniently via **Home Assistant** after connecting to Wi-Fi.

## ✨ Advantages

- ✅ **Single Firmware per Hardware Variant** - No need for individual builds per device
- ✅ **Easy Setup** - Configure parameters directly in the Home Assistant UI
- ✅ **Persistently Stored** - Values are preserved across reboots in NVS flash
- ✅ **Change Anytime** - Adapt room assignments without re-flashing
- ✅ **Instant Effect** - Changes are applied in real time

---

## 📋 Configurable Parameters

### Available in Home Assistant

| Parameter | Description | Range | Default |
| :--- | :--- | :--- | :--- |
| **ID Stockwerk** | Floor / Story number | 1-9 (0 = not set up) | 1 |
| **ID Raum** | Room number | 1-10 (0 = not set up) | 1 |
| **ID Gerät** | Device ID, unique within the room (1 = Master) | 1-25 | 1 |
| **Geräte-Phase (A\|B)** | Initial ventilation cycle phase | A or B | A |
| **Gerätename** (*0.10.60*) | Optional readable name, shown in the web dashboards of the room | max. 31 bytes | (empty) |
| **Lüftertyp** (fan type, *1.1.0*) | Fan installed in this device — PWM characteristic and airflow per level, see [Fan types](en_hardware-and-wiring.md#fan-types-lüftertyp) | VentoMaxx Original (ebm-papst 4412) or ebm-papst AxiRev 126 | VentoMaxx Original |

> ⚠️ **Do not use floor or room 0:** the inputs accept 0, but a device with floor **or** room 0 sends no discovery broadcasts and never finds the other devices of its room. Numbering therefore starts at 1 — e.g. floor 1 = ground floor, floor 2 = upper floor.

**Note on ESP-NOW:** Communication uses an automated **hybrid discovery model**. New peers find each other via broadcast, while operational data sync runs resource-efficiently via **unicast**. **No manual MAC configuration is required!**

### Phase A vs. Phase B

- **Phase A:** Starts with **Supply Air** (Intake / IN)
- **Phase B:** Starts with **Exhaust Air** (Extract / OUT)

The phase refers to the room (in / out), not to the wall the unit is mounted on.

**Rule:** In heat recovery the units of a room run push-pull. For as much air to flow in as out, a room should have **as many Phase A as Phase B units** — a **pair therefore needs one Phase A and one Phase B unit**, whether both sit on the same wall or on opposite walls. In cross-ventilation Phase A blows in continuously and Phase B blows out; for a through-draught put the A unit on one side of the home and the B unit on the opposite side.

---

## 🚀 Setup Workflow

### 1. Flash Firmware (Once)

All devices of the same hardware variant receive the identical firmware binary (example: full variant):

```bash
esphome run ventosync.yaml
```

### 2. Connect to Home Assistant

1. Connect device to Wi-Fi (via Captive Portal fallback AP or pre-configured secrets)
2. Home Assistant automatically discovers the ESPHome device
3. Click "Configure" to add the integration

### 3. Set Device Parameters

> 💡 **Without Home Assistant:** since 0.10.56 the local web dashboard (`http://<device-ip>/`) opens a **setup wizard** on a device that was never set up — floor / room, device ID with a check against the IDs already used in the room, phase with a suggestion, fan type (since 1.1.0), then the operating mode, the Smart-Automatik basics, Klima-Koordination, vacation preset and child lock (since 0.10.58). See [Local Web Dashboard → Setup Wizard](en_local-web-dashboard.md#-setup-wizard-01056).

In Home Assistant under the device card, configure the location:

#### Example: Living Room, Floor 1, Device 1

```text
ID Stockwerk:         1
ID Raum:              2  (e.g., Living Room)
ID Gerät:             1  (First unit in the room = Master)
Geräte-Phase (A|B):   Phase A (Startet mit Zuluft)
```

#### Example: Living Room, Floor 1, Device 2 (Paired Unit)

```text
ID Stockwerk:         1
ID Raum:              2  (Same room!)
ID Gerät:             2  (Second unit in the room)
Geräte-Phase (A|B):   Phase B (Startet mit Abluft) — counterpart of device 1, a pair needs A and B!
```

### 4. Automated ESP-NOW Discovery

**Zero manual configuration required!**

ESP-NOW uses a hybrid broadcast/unicast protocol:

- ✅ **Broadcast Discovery:** Broadcast mode (`FF:FF:FF:FF:FF:FF`) is **only** used to discover new peers on the same floor and in the same room.
- ✅ **Unicast Operation:** Once discovered, all ongoing operational sync (status updates, speed changes) runs targeted via **unicast** with hardware ACKs.
- ✅ **Master Authority (Device ID 1):** The unit with **Device ID 1** automatically acts as group master: it sets the cycle timing, and its heartbeat re-asserts mode, fan level (Smart-Automatik) and the room-wide settings.
- ✅ **Decentralized Command Distribution:** Changes made on any physical unit or UI are instantly forwarded to all peers.
- ✅ **Group Synchronicity:** A change that was lost on the radio is corrected by the next Master heartbeat (`Sync Intervall`, default 1 min).

---

## 🏢 Multi-Floor Example Configuration

Floor and room IDs start at **1** (with 0 a device sends no discovery broadcasts, see above).

### Ground Floor (Floor 1)

| Room | Unit | Floor ID | Room ID | Device ID | Phase |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Kitchen | 1 | 1 | 1 | 1 | A |
| Kitchen | 2 | 1 | 1 | 2 | B |
| Living Room | 1 | 1 | 2 | 1 | A |
| Living Room | 2 | 1 | 2 | 2 | B |

### Upper Floor (Floor 2)

| Room | Unit | Floor ID | Room ID | Device ID | Phase |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Bedroom | 1 | 2 | 1 | 1 | A |
| Bedroom | 2 | 2 | 1 | 2 | B |
| Child Room | 1 | 2 | 2 | 1 | A |
| Bathroom | 1 | 2 | 3 | 1 | A |

A single unit (child room, bathroom) has no counterpart; its phase does not matter.

---

## 🔄 ESP-NOW Pairing Rules

Devices only exchange sync packets with peers that share:

- ✅ **Identical Floor ID**
- ✅ **Identical Room ID**
- ✅ **Different Device ID**
- ✅ **Identical room key** (*Raumschlüssel* in the web dashboard, else the default `espnow_key` of the firmware) — frames with a different key are rejected
- ✅ **Identical ESP-NOW protocol version** (currently v16) — flash all units of a room together

### Example: Paired Operation

Device 1 (Phase A) and device 2 (Phase B) of a room synchronize automatically: while one supplies air, the other extracts it, and both reverse direction every 70 s (level 1) to 50 s (level 10).

### Changing IDs During Operation

- Changes take effect **immediately**, no restart needed.
- A new **floor or room ID** clears the peer list and at once starts a discovery broadcast and a status request in the new room, from which the device adopts mode and level. The search is repeated every 5 min; the button `Force ESPNOW Discovery` starts it by hand.
- **Phase choice:** pair = one A, one B; several units = as equal a number of A and B as possible; single unit = any.

---

## 🛠️ Technical Details

### Flash Persistence

The three IDs are template numbers with `restore_value: true` (`packages/base/device_config.yaml`):

```yaml
- platform: template
  name: "ID Stockwerk"
  id: config_floor_id
  restore_value: true
```

### Real-Time Update

Changes made in Home Assistant take effect immediately on the `VentilationController`:

```yaml
set_action:
  then:
    - lambda: "update_config_id(ventosync::config::ConfigField::FLOOR_ID, x);"
```

The log (`esphome logs`) confirms every change, e.g. `Floor ID updated to: 2` or `Phase updated to: B (Phase B (Startet mit Abluft))`.

### Source Files

- Configuration handlers: `components/helpers/config_helpers.h`
- Packet structure `VentilationPacket`: `components/ventilation_group/ventilation_packet.h`
- Synchronization logic: `components/helpers/network_sync.h`

---

## 🔍 Troubleshooting

| Problem | Solution |
| :--- | :--- |
| Units do not synchronize | Verify that floor and room ID match (not 0), device IDs are unique and all units have the same firmware version and room key (*Raumschlüssel*); then press `Force ESPNOW Discovery` |
| Paired units blow in the same direction | A pair needs different phases (one A, one B). If a unit blows the wrong way despite the right phase, its fan is mounted or wired the other way round — toggle its phase so the two units run opposite again |
| Settings reset after reboot | ESPHome writes changes to flash with a delay (up to 1 min) — do not cut the power right after a change. `Auf Standardwerte zurücksetzen` and a USB flash that erases the flash or changes the partition table reset the IDs |
