# 📡 ESP-NOW Wireless Mesh & Room Synchronization

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_esp-now-communication.md)


VentoSync utilizes **ESP-NOW** (via the [ESPHome ESP-NOW Component](https://esphome.io/components/espnow.html)) for direct, ultra-low-latency device-to-device communication. ESP-NOW operates directly at the MAC layer on 2.4 GHz radio, eliminating the need for a central Wi-Fi router or physical interconnect cables.

<p align="center">
  <img src="../../EasyEDA-Pro/PCB%20mounting/PCB-ANT-in-Gehäuse.jpg" alt="External Antenna in Housing" width="500" />
</p>

---

## 💡 Architectural Decision: Why ESP-NOW over Powerline (PLC)?

Commercial systems like the original VentoMaxx rely on **Powerline Communication (PLC)** over the 230V mains power lines to synchronize paired fans. In residential environments, PLC frequently suffers from:
* Severe signal degradation and phase-crossing barriers across different electrical circuits.
* High susceptibility to switching noise and high-frequency harmonics from modern LED drivers, solar inverters, and power supplies.
* Complex installation requirements (such as needing expensive phase couplers in the sub-panel).

Standard Wi-Fi, on the other hand, creates a hard dependency on an active external router and access point availability.

**ESP-NOW** is the modern, optimal solution: it establishes a robust, highly reliable, and ultra-fast direct 2.4 GHz mesh directly between the ventilation units with zero wiring and full autonomy.

---

## ⚡ Core Advantages

* 🌐 **Complete Wi-Fi Independence**: Devices do not rely on an active Wi-Fi access point for synchronized operation. If the home router reboots or fails, all room ventilation groups continue operating synchronously without interruption.
* 🛡️ **Network Immunity**: Direct point-to-point transmission does not depend on the router or its load. It uses the same 2.4 GHz channel as the Wi-Fi, though, so strong radio interference there affects it too.
* ⚡ **Very Low Latency**: Packets require no TCP/IP handshake after discovery. Each unit times its direction changes itself; the Master sends its cycle position at every change and with every heartbeat, and the other units re-align as soon as they are off by more than 500 ms.
* 🔌 **Zero Interconnect Cabling**: No control wiring needed between walls or across floors.
* 📡 **Dynamic Room Discovery & NVS Persistence**: Devices automatically discover other units in the same virtual room and store their peer MAC addresses directly in non-volatile flash memory (NVS).
  > [!NOTE]
  > The peer list is limited to **10 peers** per device (`MAX_PEERS`), so it always fits into the 254-character string limit of ESPHome Globals. This is more than sufficient for standard residential rooms.
* ⚙️ **Efficient Unicast Routing**: After initial discovery, all PID demand, status telemetry, and synchronization commands are transmitted via targeted unicast packets (only a status request without known peers is broadcast), drastically reducing RF noise in the 2.4 GHz band.
* 🔄 **Global Settings Mirroring**: Changing parameters (CO2 thresholds, fan speed levels, active modes) on any unit in the room via Home Assistant or physical buttons is mirrored wirelessly to all peers in real-time.

---

## 🔍 Discovery & Pairing Process

```mermaid
sequenceDiagram
    autonumber
    participant D1 as Device 1 (New / Booting)
    participant D2 as Device 2 (Existing Room Peer)

    D1->>D2: Broadcast ROOM_DISC (Floor ID, Room ID)
    Note over D2: Check: Floor ID & Room ID Match?
    D2->>D1: Unicast ROOM_CONF (Floor ID, Room ID)
    Note over D1,D2: Save Peer MACs to Flash (NVS Persistence)
    loop Normal Operation
        D1->>D2: Unicast Sync / Mode / PID Demand
        D2->>D1: Unicast Status & Heartbeat
    end
```

1. **Broadcast (`ROOM_DISC`)**: A booting device or one whose Room/Floor ID changed broadcasts a discovery frame to `FF:FF:FF:FF:FF:FF`.
2. **Matching**: Receiving devices check whether the packet's Floor ID and Room ID match their own.
3. **Handshake (`ROOM_CONF`)**: If matched, the receiver adds the sender as a peer and responds with a direct unicast confirmation.
4. **Persistence**: The peer list is stored in NVS, allowing instantaneous synchronization upon subsequent reboots without waiting for discovery.

---

## 🔒 Protocol Architecture & Packet Validation (v19)

* **Frame Authentication (v13)**: every frame — state packets, heartbeats and the discovery strings, unicast and broadcast — carries a 16-byte trailer with a frame counter and an HMAC-SHA256 tag (see *Security* below). Frames without a valid tag or with an outdated counter are dropped before anything is parsed. Firmware ≥ 0.10.43 rejects v12 frames — **flash all devices of a room** and give them the same `espnow_key`.
* **Magic Header Validation**: Every state packet (`VentilationPacket`) begins with a fixed magic byte (`0x42`) to immediately discard foreign or malformed 2.4 GHz packets.
* **Firmware Version Guard**: Strict version validation ensures that packets from incompatible firmware builds are rejected cleanly.
* **Room Guard**: Packets whose Floor ID and Room ID differ from the receiver's are ignored completely (since 1.0.2). A device moved to another room therefore no longer takes over settings or the level override from its old room, even though the old devices keep sending to it.
* **Rejoining after a restart**: A device that boots asks the room for its state and takes over mode, level and the running Cross-Ventilation timer or Boost Ventilation schedule from the first answer. Since *1.1.7* this includes the Master: it holds back its own heartbeat until a device has answered (at most 15 seconds). Without an answer it continues with its own saved state.
* **Loop Prevention**: adopted values are applied without a new broadcast (`notify = false`), and devices only broadcast their **own** inputs, never a value fused from peers — so mirrored settings and room-wide maxima cannot ping-pong or latch between devices. (There are no sequence numbers in the packet.)
* **Level override (v12)**: every packet carries the room's Smart-Automatik level override (`auto_override_level`, `auto_override_remaining_s`). `MSG_STATE` from any device starts, changes or ends it; the Master heartbeat only starts / re-aligns it. Firmware ≥ 0.10.34 rejects v11 packets — **flash all devices of a room**.
* **Vacation preset (v14)**: every packet carries the room-wide vacation preset (`vacation_preset_mode_index`, `vacation_preset_level`), adopted like the sliders from `MSG_STATE` and the Master heartbeat. Firmware ≥ 0.10.52 rejects v13 packets — **flash all devices of a room**.
* **Summer cooling threshold (v15)**: every packet carries the room-wide `Smart-Automatik: Sommerkühlung Schwelle` (`summer_cooling_threshold`, 18–30 °C), adopted like the sliders from `MSG_STATE` and the Master heartbeat. Firmware ≥ 0.10.54 rejects v14 packets — **flash all devices of a room**.
* **Device name (v16)**: every packet carries the sender's own `Gerätename` (`device_name`, 32 bytes UTF-8, NUL-padded, empty = none), shown on the peer cards of the other devices' dashboards. Display only — never adopted or re-broadcast; `parse()` terminates the field instead of rejecting the packet. Firmware ≥ 0.10.60 rejects v15 packets — **flash all devices of a room**.
* **Direction swap in cross-ventilation (v17)**: for the [frost protection](en_comfort-and-safety-features.md#️-frost-protection) every packet carries the sender's schedule (`vent_swapped`, `vent_direction_elapsed_s`, `vent_swap_interval_min`). Only that of the device with the lowest ID in the room, normally the Master, is adopted. Every device then swaps by its own clock, so a lost packet does not bring a pair out of step. Firmware ≥ 1.3.0 rejects v16 packets — **flash all devices of a room**.
* **CO2 intensive ventilation (v18)**: every packet carries the three room-wide settings of the [CO2 intensive ventilation](en_smart-automatic-logic.md#10-co2-intensive-ventilation-since-140) (`co2_boost_start`, `co2_boost_target`, `co2_boost_duration_min`), adopted like the sliders from `MSG_STATE` and the Master heartbeat, and in `room_flags2` bit 0 whether the sender currently requests it based on its **own** CO2 sensor. Receivers OR the fresh reports and never re-broadcast the result. Firmware ≥ 1.4.0 rejects v17 packets — **flash all devices of a room**.
* **Night mode and return after Durchlüften (v19, 1.8.0)**: every packet carries the room-wide settings of the [night mode](en_smart-automatic-logic.md#11-night-mode-nachtbetrieb-since-180) (`night_level`, `night_start_min`, `night_end_min` in minutes since midnight, switch in `room_flags2` bit 6), adopted like the sliders, and the mode the room returns to after Durchlüften (`vent_return_mode_index`). Devices adopt it only while the room runs Durchlüften, so a device that restarted meanwhile returns to the same mode.

---

## 🔐 Security: Authenticated, Not Encrypted

Since 0.10.43 (protocol v13) every ESP-NOW frame is **authenticated** with a room key, but **not encrypted**.

**How it works** (`components/ventilation_logic/espnow_auth.h`, unit-tested):

* Trailer `epoch (4) | seq (4) | tag (8)` on every frame. `tag` = first 8 bytes of HMAC-SHA256(key, sender MAC ‖ payload ‖ epoch ‖ seq).
* The key is derived at compile time (SHA-256) from `espnow_key` in `secrets.yaml`; the firmware does not contain the passphrase itself. Release firmware uses the repository secret `ESPNOW_KEY`.
* **Own room key** *(1.2.0)*: a key entered in the web dashboard (*Gerätekonfiguration → Raumschlüssel* or step 1 of the setup wizard, 12–32 bytes) replaces the compiled one. The device derives it the same way, stores only the derived key (NVS), discards its known peers and searches the room again. A room is changed one device after the other: until the last one has the new key, the devices with different keys ignore each other. The dashboard warns when a device with the same floor and room ID but another key is in range.
* `epoch` is incremented and written to flash once per boot, `seq` per frame. Each device remembers the newest `(epoch, seq)` per sender and drops anything older (replay protection). The sender MAC is part of the tag, so a captured frame cannot be replayed under another address.
* Rejected frames are counted; the log shows one summary warning per minute (`espnow_auth: Dropped N unauthenticated ESP-NOW frame(s); last from …: bad tag / unsigned / replayed`).

**What it protects against:** a nearby device without the key can no longer switch the room's mode, change its level or room-wide settings, or pause the fans via the window flag — neither with forged frames nor by replaying recorded ones.

**Remaining limitations:**

* **Readable**: the payload is not encrypted — anyone within radio range can still read mode, fan level, CO2, humidity and temperatures.
* **Default key in release firmware**: without an own room key the compiled one applies. For the public GitHub releases it is the same for every user and can be extracted from the binary with some effort. For real protection set your own room key on every device; it survives updates.
* **Entering the room key**: the web dashboard uses plain HTTP, so someone who already records the traffic of your network can read the key at that moment.
* **Replay window after silence or reboot**: the replay memory lives in RAM. After a device reboots — or after a sender was silent for longer than the replay expiry (15 minutes; the ESP-NOW sync interval is limited to 5 min since *1.0.0*, so two heartbeats always fit in) — the first frame of each sender is accepted even if it is an old recording; the sender's next genuine frame (next heartbeat) supersedes it. The expiry lets a device whose flash was erased (USB flash, counter restarts) rejoin its room without rebooting the others; until then its frames are dropped.
* **All devices of a room need the same key** — devices with another key ignore each other (log: *bad tag*). Neighbouring VentoSync installations with their own key are therefore separated by more than just the Floor/Room ID.
* **Why not ESP-NOW's built-in encryption?** ESPHome (checked up to 2026.12.2) always adds peers unencrypted, the built-in encryption only covers unicast (discovery and, without known peers, status requests are broadcasts) and is limited to a few encrypted peers.

---

## 📶 RF & Antenna Optimization

To guarantee reliable wireless reach through concrete walls, drywall, and ceilings:
* **External Antenna**: The ESP32-C6 is equipped with an external omnidirectional antenna — connected via U.FL on PCB v1.0 (XIAO), via MHF III / W.FL on PCB v2.0 (ESP32-C6-MINI-1U).
* **Antenna Switching (PCB v1.0)**: ESPHome firmware is configured to route all RF signals through the external antenna connector rather than the small on-board PCB antenna, providing superior signal strength and link margins. The module of PCB v2.0 has no on-board antenna and needs no switching.
