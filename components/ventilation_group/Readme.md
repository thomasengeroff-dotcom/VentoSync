# 🌀 Ventilation Group Component

This folder contains the core ESPHome custom component for managing decentralized VentoSync ventilation units. It implements high-level group coordination, hardware sensor abstraction, and the finite state machine (FSM) for synchronized push-pull heat recovery.

## 📄 File Overview

| File | Description |
| :--- | :--- |
| **`ventilation_packet.h`** | **ESP-NOW Wire Format (pure, unit-tested)**: `VentilationPacket` (protocol v19), `MessageType`, `ROOM_FLAG_*` / `ROOM_FLAG2_*`, `PeerState`, the single deserialisation point `ventosync::packet::parse()` (header, version, size, `memcpy`, field ranges) and `update_peer_state()` (room flag decoding, device name); `copy_device_name()` (UTF-8-safe truncation). Frame authentication: `ventilation_logic/espnow_auth.h`. |
| **`ventilation_group.h`** | **Group Coordinator (`VentilationController`)**: Manages local device state, Master/Slave roles, ESP-NOW v19 mesh communication, LRU peer discovery, Window Guard contact evaluation, and hardware sensor routing (Fan PWM, RPM tacho, Board/NTC/SCD41 temperature). |
| **`ventilation_state_machine.h` / `.cpp`** | **Deterministic Cycle Engine (`VentilationStateMachine`)**: Pure logic state machine governing direction cycles, half-cycle timing (70 s at level 1 … 50 s at level 10), smooth 5-second soft ramps (`RAMP_DURATION_MS`), and operating modes (`MODE_OFF`, `MODE_ECO_RECOVERY`, `MODE_VENTILATION`, `MODE_STOSSLUEFTUNG`). |
| **`__init__.py`** | **ESPHome Python Generator**: Registers the `VentilationController` component and `GlobalsComponent` in ESPHome, exposing YAML configuration options (`room_id`, `device_id`, `floor_id`, `is_phase_a`, fan outputs, and sensor bindings). |

## ⚙️ Key Mechanisms

- **Deterministic State Machine**: Calculates `HardwareState` (fan enable, airflow direction, and linear ramp factor $[0.0 \dots 1.0]$) at sub-second precision to ensure soft direction reversals without acoustic noise.
- **Push-Pull Phase Assignment**: Units in Phase A blow inwards while units in Phase B exhaust outwards, alternating simultaneously every half-cycle (70 s at level 1 down to 50 s at level 10).
- **Stoßlüftung Sub-Cycles**: Implements an automated 2-hour burst ventilation cycle (15 minutes one-way burst — Phase A in, Phase B out — followed by a 105-minute pause); every second burst inverts the direction. The 4-hour schedule position is shared by the Master (`remaining_duration_ms`) so all devices of a room stay aligned. In severe frost `limit_stoss_burst()` shortens a burst to 5 minutes.
- **Frost Direction Swap**: In `MODE_VENTILATION` the device with the lowest ID sets `vent_swap_interval_ms`; the others mirror its schedule with `sync_vent_swap()`, so pairs swap together and stay balanced.
- **ESP-NOW Wireless Mesh**: Communicates with `network_sync.h` using binary packets (`VentilationPacket`, protocol v19) to mirror master operating mode and target fan level across the room.
