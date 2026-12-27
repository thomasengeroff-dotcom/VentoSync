# 🌴 Home Assistant Configuration: Vacation Mode

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_vacation-mode-ha-setup.md)


To enable the new global Vacation Mode for your VentoSync system, you need to create a simple **Toggle Helper** (Input Boolean) in Home Assistant. This single switch will globally activate Vacation Mode across all your VentoSync devices simultaneously.

**Default Entity ID:** `input_boolean.ventosync_vacation_mode`

## How to set it up

### Option A: Via the User Interface (Recommended)
1. Go to **Settings** > **Devices & Services** > **Helpers**.
2. Click **Create Helper** > **Toggle**.
3. **Name**: `VentoSync Vacation Mode` 
4. **Icon**: `mdi:palm-tree` (Optional, but looks nice)
5. **Entity ID**: Once created, Home Assistant should automatically generate the entity ID `input_boolean.ventosync_vacation_mode` if you used exactly that name. You can verify or edit this by clicking on the newly created helper, then selecting the gear icon (Settings) and checking the Entity ID.

### Option B: Via `configuration.yaml`
Add the following code to your Home Assistant configuration:

```yaml
input_boolean:
  ventosync_vacation_mode:
    name: "VentoSync Vacation Mode"
    icon: mdi:palm-tree
```

## How it works
- **Logic:** Switching this toggle to `on` triggers the Vacation Mode globally.
- **VentoSync Reaction:** **Every** device saves its current operating mode and fan intensity when the toggle flips, but only the **Master** (device ID 1) of the room applies the vacation preset — by default **Boost Ventilation (Stoßlüftung)** on the lowest intensity **Level 1** for maximum energy saving while keeping a baseline air exchange. The other devices take over the Master's mode and level over ESP-NOW. A device only acts on its own if no Master of its room is reachable — that is what its own saved state is for.
- **Frost:** below −10 °C outdoors the [frost protection](en_comfort-and-safety-features.md#️-frost-protection) shortens boost ventilation to 5 minutes per burst (since 1.3.0, with NTC probes).
- **Switch it automatically:** a Home Assistant automation can also set the helper, e.g. when all residents have left (geofencing) or the alarm system is armed.
- **Resume:** When you return from your vacation and switch the toggle back to `off`, the Master restores the previously active operating mode and speed level for the whole room.
- **Shared snapshot:** The Master continuously shares its saved state with the other devices of the room over ESP-NOW (protocol v11). This is needed because the Master's MSG_STATE can switch a device into the vacation preset **before** that device's own Home Assistant push arrives — both land within milliseconds of each other. Without the shared snapshot such a device would save the *vacation* state and "restore" it at the end of the holiday. If the Master fails during the vacation, the device taking over therefore restores the state the room actually had before.
- **Robust:** The vacation state is stored on the device, so a reboot or HA restart during the vacation never overwrites the saved state. A temporarily unavailable helper (e.g. during an HA restart) does not end the vacation either — only a real `off` does. The preset (`select.urlaubsmodus_betriebsmodus`, `number.urlaubsmodus_intensitat`) is **room-wide** (since 0.10.52, ESP-NOW protocol v14): a change on any device is taken over by every device of the room, so a device that steps in for the Master uses the same preset.
- **Switched while a device was off (since 1.1.8):** After a restart every device compares the helper with its stored vacation state, as soon as the room has answered (at most 15 s) and Home Assistant is connected. If the vacation ended in the meantime, the saved mode and level are restored; if the room is already running in another mode or level, the device takes that over instead. If the vacation started in the meantime, the device joins it.
