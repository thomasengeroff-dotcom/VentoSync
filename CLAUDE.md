# VentoSync — Claude Code Context

## Project Overview

VentoSync is an advanced ESPHome-based smart heat recovery ventilation (HRV) controller
for the VentoMaxx V-WRG Series. It runs on a custom PCB with a **Seeed XIAO ESP32-C6**
and replaces the proprietary VentoMaxx control unit entirely.

**Key facts:**

- Platform: ESP32-C6 (RISC-V), ESPHome `2026.12.2`
- Hardware: Custom PCB with Traco power supply, MCP23017 GPIO expander, PCA9685 LED driver
- Sensors: Sensirion **SCD43** (CO2 / temperature / humidity) or **SGP41 + SHT45** board (VOC / NOx / temperature / humidity), BMP390 (pressure, board temperature),
  2× NTC thermistors, HLK-LD2450 (mmWave radar).
  **Naming:** the SCD43 is driven by the ESPHome `scd4x` platform; all IDs, files and globals are
  historically named `scd41_*` (`sensor_SCD41.yaml`, `mock_scd41.yaml`, `VENTOSYNC_NO_SCD41`). Keep that
  naming — do not rename to `scd43_*`.
- Communication: ESP-NOW (protocol v19, HMAC-authenticated) for multi-device sync (no Wi-Fi router required between units),
  ESPHome Native API to Home Assistant (optional MQTT variant)
- Language policy: **Code comments and all internal developer documentation in English.** HA entity names,
  UI labels, and user-facing strings remain in **German**.
- License: GPL v3
- Current version: `version.json` (single source of truth — see [Versioning & Release](#versioning--release))

---

## Before Every Commit (Checklist)

1. **Unit tests pass** (exact CI command, see [Commands](#commands)).
2. **YAML still validates** for the affected variants (`esphome config <variant>.yaml`) when YAML changed.
3. **Behaviour / entity / configuration changed →** update `CHANGELOG.md`, the matching guides in
   `documentation/en/` **and** `documentation/de/`, and both READMEs (`Readme.md`, `Readme_de.md`) if their overview is affected.
4. **Every PR into `master` →** bump `version.json` once per PR to the version of the new top CHANGELOG
   entry, or label the PR `no-release` (docs / tooling only). Enforced by the *Version Guard* check
   (see [Versioning & Release](#versioning--release)).
5. **`VentilationPacket` changed →** follow the [ESP-NOW rules](#esp-now-protocol--cluster-synchronization)
   (protocol version bump, size assert, update this file).
6. **Never commit** build artifacts, backups or local files (see [Files to Never Commit](#files-to-never-commit)).
7. Update the `Modified:` date in the header of every source file you touch.

---

## Repository Structure

```text
VentoSync/
├── 3D-Print/                  # 3D-printable parts (AxiRev 126 fan adapter: STLs, STEP model, plans PDF, pictures)
├── .github/                   # CI/CD workflows (build, lint, codeql, security, version-guard), scripts/, variants.json
├── components/                # Custom ESPHome C++ external components & helper libraries
│   ├── helpers/               # Modular C++ headers included by the YAML lambdas (see list below)
│   ├── ventilation_group/     # VentilationController (ESP-NOW group, peers) & VentilationStateMachine
│   ├── ventilation_logic/     # Pure, unit-tested logic: math/PWM, HVAC coordinator, room fusion
│   └── wrg_dashboard/         # Built-in Web UI dashboard (Tailwind CSS & Chart.js)
├── documentation/             # Technical deep-dive guides, datasheets & HA setup tutorials
│   ├── en/                    # English documentation (en_*.md)
│   ├── de/                    # German documentation (de_*.md)
│   ├── checks/                # Dated hardware reviews (BOM, schematic)
│   ├── ha-docs/               # Docusaurus documentation site
│   ├── datasheets/            # Component PDF datasheets
│   ├── screenshots/           # UI & dashboard screenshots
│   └── video/                 # Explainer videos (short + extended; each < 10 MB) and preview images: German ones in Readme_de.md and on the start page, English ones (`VentoSync-Explainer*`) in Readme.md
├── EasyEDA-Pro/               # PCB documentation (layout PDF, BOM, datasheets, photos; no Gerber files)
├── ESPHome-VentoMaxx-Analyser/# Hardware analysis & PWM oscilloscope verification tools
├── ha_integration_example/    # Home Assistant dashboard templates & master-node configs
├── images/                    # Images referenced by the READMEs
├── include -> components/helpers  # Symlink (IDE / PlatformIO include path) — edit the originals only
├── json/                      # manifest_template.json for OTA release manifests
├── packages/                  # Modular YAML configuration packages
│   ├── actuators/             # PID controllers, automations, safety & maintenance logic
│   ├── base/                  # ESP32-C6 core, device base config, Wi-Fi/OTA, ventosync_base.yaml
│   ├── board/                 # PCB v1.0 / v2.0 board packages, Bluetooth proxy partition table
│   ├── communication/         # ESP-NOW unicast & broadcast
│   ├── globals/               # Global variables (automation, network, UI, ventilation)
│   ├── integration/           # Home Assistant entities, HA fan entity, optional MQTT
│   ├── io/                    # Fan PWM, buttons, PCA9685/MCP23017 hardware pinouts
│   ├── sensors/               # Drivers & mocks for SCD4x, SGP41/SHT45, Radar, BMP390, NTCs
│   └── ui/                    # On-device front panel controls & diagnostic entities
├── tests/                     # Unit tests, device simulation, dashboard page & Python script tests, hardware test guide
├── ventosync*.yaml            # Variant entry points (see Hardware Variants)
├── upload_all.sh              # Multi-device batch compilation & OTA flash script (bumps version locally)
├── website/                   # Start page for new users on GitHub Pages (German; index.html, style.css, app.js, fonts, photos)
├── web_installer/             # Browser installer for GitHub Pages (ESP Web Tools): page + build.py
├── version_bump.py            # Local build version bump (disabled in CI)
└── version.json               # Current semantic release version & metadata
```

---

## Hardware Variants & Build Flags

Every top-level YAML includes a **board base** plus sensor packages or their mocks:

- `packages/base/ventosync_base.yaml` → **PCB v1.0** (Seeed XIAO ESP32-C6, MCP23017 buttons, XIAO RF switch)
- `packages/base/ventosync_base_v2.yaml` → **PCB v2.0** (ESP32-C6-MINI-1U-H4, buttons on native GPIOs)

Both are thin wrappers: `ventosync_core.yaml` (board-independent logic, always contains the NTC and HRV
efficiency packages) + a board package `packages/board/pcb_v1.yaml` / `pcb_v2.yaml` (shared
`hardware_io.yaml` + `logic_buttons.yaml`; v1 adds `hardware_io_mcp23017.yaml`, re-maps the buttons to the
MCP23017 via `!extend` and runs `init_external_antenna()` at boot priority 900). Never call
`init_external_antenna()` on PCB v2 — it drives GPIO3 (BTN_MOD) and GPIO14 as outputs. Preprocessor flags control conditional
compilation in `globals.h`; substitutions control which entities are visible in HA.

| Variant YAML | Build flags | Sensor packages | `hide_ntc_sensors` | Hardware |
|---|---|---|---|---|
| `ventosync.yaml` | *(none)* | SCD41, LD2450 | `false` | Full: SCD43 + radar + NTCs |
| `ventosync_scd43_only.yaml` | `NO_RADAR` | SCD41, mock radar | `false` | SCD43 board at H2 as the only climate sensor + NTCs |
| `ventosync_radar_only.yaml` | `NO_SCD41` | LD2450, mock SCD41 | `false` | Radar presence + NTCs, no climate sensor |
| `ventosync_NTConly.yaml` | `NO_SCD41`, `NO_RADAR` | mocks only | `false` | **NTCs fitted** (air temperature before/after fan & ceramic block), no I2C sensors |
| `ventosync_nosensor.yaml` | `NO_SCD41`, `NO_RADAR` | mocks only | `true` | **No sensors at all** — not even NTCs |
| `ventosync_v2_nosensor.yaml` | `NO_SCD41`, `NO_RADAR` | mocks only | `true` | **PCB v2.0** — as `nosensor` |
| `ventosync_sgp41.yaml` | `NO_SCD41`, `NO_RADAR` | SGP41 + SHT45 (extends mock SCD41 and `voc_co2eq`), mock radar | `false` | SGP41/SHT45 VOC board at H2 instead of the SCD43 board |
| `ventosync_v2_scd43_only.yaml` | `NO_RADAR` | SCD41, mock radar | `false` | **PCB v2.0** — as `scd43_only` |
| `ventosync_v2_sgp41.yaml` | `NO_SCD41`, `NO_RADAR` | SGP41 + SHT45 (extends mock SCD41 and `voc_co2eq`), mock radar | `false` | **PCB v2.0** — as `sgp41` |
| `ventosync_nosensor_btproxy.yaml` | `NO_SCD41`, `NO_RADAR` | mocks + `integration/bluetooth_proxy.yaml` | `true` | **Experimental** — `nosensor` + HA Bluetooth proxy, own partition table |

(Flags are written without the `-DVENTOSYNC_` prefix, e.g. `NO_SCD41` = `-DVENTOSYNC_NO_SCD41`.)

- `NTConly` and `nosensor` compile the **same code**; they differ only in the substitutions
  (`hide_ntc_sensors`, `firmware_variant`). In `nosensor` the NTC package is still compiled but its
  entities are hidden (`internal: true`) because no thermistors are connected.
- CI additionally generates `ventosync_nosensor_mqtt.yaml` (`nosensor` + MQTT in addition to the native API) — the file is
  not in the repository.
- Missing sensors are replaced by `mock_*.yaml` packages that return clean `NaN`/`false` values.
  Never add real sensor YAML without the corresponding mock for the fallback variants.
- **No BME680** (removed in 0.11.0, it was a test sensor only): room CO2 comes from the SCD43 or the SGP41 VOC CO2
  equivalent, room temperature / humidity only from the sensor board at H2 (SCD43 or SHT45 → `scd41_temperature` /
  `scd41_humidity`).
- **Bluetooth proxy** (`packages/integration/bluetooth_proxy.yaml`, only in `ventosync_nosensor_btproxy.yaml`): the BLE stack
  (~610 KB) does not fit ESPHome's default 4 MB layout, so the package sets `esp32: partitions:
  packages/board/partitions_4mb_btproxy.csv` (2 × 0x1F0000 app, 64 KB NVS), BLE 5.0 off, `assertion_level: SILENT`,
  logger INFO, ESP-IDF `log_level: NONE` (saves ~120 KB; without it the image does not fit since ESP-IDF 6). Image
  1,938,354 / 2,031,616 B (~91 KB headroom, 1.5.0 / ESPHome 2026.12.2) — CI compiles it only after the merge (PRs build
  `ventosync-full` and `ventosync-v2-sgp41`), so check the size locally (`esphome compile ventosync_nosensor_btproxy.yaml`) when a change adds code. Switching a device to it
  needs a **USB flash** (partition table, NVS lost); back to a standard variant works over OTA. BLE is off after boot,
  switch `bt_proxy_switch` ("Bluetooth Proxy", per device, also in the web dashboard). Do not add it to other variants
  without a size check. Details: `documentation/en/en_bluetooth-proxy.md`.
- **SGP41 + SHT45 board** (`packages/sensors/sensor_SGP41_SHT45.yaml`, in `ventosync_sgp41.yaml` / `ventosync_v2_sgp41.yaml`): takes over the
  SCD41 *roles* by `!extend`-ing the mock — SHT45 → `scd41_temperature` / `scd41_humidity` (room climate),
  SGP41 VOC index → `voc_co2eq` (NaN placeholder in `sensors_climate.yaml`; `VentilationLogic::voc_index_to_co2eq()`:
  400 + 4 × (index − 50), 400–2200 ppm) → `effective_co2`. The variant must therefore include `mock_scd41.yaml`. NOx index is
  used for the NOx boost (see ESP-NOW section). The mirrors go through `sensor_value_or_nan()` (`climate.h`): the drivers keep their last value on
  read errors, so the mirrors turn NaN after 2 min of warnings or a failed component. The package also sets
  `wrg_dashboard: voc_index_id / nox_index_id` (dashboard label "CO2-Äquivalent (VOC)" + index rows). The SGP41 board needs 3.3 V at H2 (identical on PCB v1 and v2).
- **SCD43 stale guard** (`sensor_SCD41.yaml`, all variants with the real SCD43): `scd4x` also keeps its last values on read
  errors, and its sensors are read directly everywhere (PID, room fusion, dashboard), so a 10 s `interval` calls
  `invalidate_stale_sensors()` (`climate.h`): after 2 min of warnings or a failed component the three sensors are set to
  NaN via `internal_send_state_to_frontend()` — **not** `publish_state()`, the `median` filter skips NaN.
- PCB v2 variants use their own `firmware_variant` (`ventosync-v2-*`) and therefore their own OTA manifest —
  a v1 device is never offered v2 firmware and vice versa.
- Adding a variant or flag: add it to **`.github/variants.json`** (single source of the CI build matrix, the YAML lint
  and the generated MQTT variant; `"pr": true` = also compiled on pull requests; `installer` = entry in the web installer) and to this table.
  `python3 .github/scripts/ci_config.py check` (runs in `lint.yaml`) fails if a `ventosync*.yaml` is not listed, its
  `firmware_variant` differs from the `name`, or the table misses it. `upload_all.sh` is **not** derived from it — it
  only lists the maintainer's manually updated test devices; do not extend it.

---

## Commands

```bash
# Activate Python virtual environment (VS Code integrated terminal / WSL)
source venv/bin/activate

# Validate configuration (syntax check, no compilation) — needs a secrets.yaml
esphome config ventosync.yaml
esphome config ventosync_nosensor.yaml

# Compile only (generates .bin, no upload) — NOTE: bumps version.json locally, do not commit that bump
esphome compile ventosync.yaml

# Compile + OTA upload to a specific device
esphome run ventosync.yaml --device <IP> --no-logs

# Upload a pre-compiled binary
esphome upload ventosync.yaml --device <IP> --no-logs

# Bulk upload to all network devices
./upload_all.sh

# Initial USB flash via UART/USB-C
esphome run ventosync.yaml --device /dev/ttyACM0

# Native C++ unit tests — run from the repository root (identical to CI in build.yaml)
# (covers components/ventilation_logic/ and the pure headers in components/ventilation_group/)
g++ -std=c++17 -Wall -Wextra -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer \
    -o simple_test tests/simple_test_runner.cpp \
    components/ventilation_logic/ventilation_logic.cpp \
    components/ventilation_group/ventilation_state_machine.cpp \
    -Icomponents && ./simple_test && rm -f simple_test

# Device simulation: one or several devices running the real components (also in CI; filters e.g. auto_, web_) and
# coverage report (needs gcovr, fails below 90 % of the lines)
./tests/device_sim/run.sh [name filter]
./tests/coverage.sh

# Dashboard page in a browser (needs Playwright and a previous run of the simulation), CI scripts and version_bump.py
node --test tests/dashboard/page.test.mjs
python3 -m unittest discover tests/python
```

Always validate before uploading. CI pins ESPHome to `2026.12.2` (needs Python 3.12–3.15) — use the same version
locally; `upload_all.sh` aborts on a mismatch (override `ALLOW_ESPHOME_MISMATCH=1`).
**ESPHome upgrade:** change `ESPHOME_VERSION` in `.github/workflows/build.yaml`, `.github/workflows/lint.yaml` and
`upload_all.sh`, plus the version in this file and in `de_/en_build-from-source.md`; validate all variants (see `lint.yaml`).
Pure logic belongs in `components/ventilation_logic/` (no ESPHome dependencies) so it can be unit-tested;
`components/helpers/` is tested natively only through the device simulation in `tests/device_sim/`, whose `device.cpp`
repeats the YAML wiring (entities, intervals, set_actions, codegen setters): change it together with `packages/`.
Fixing a `SIM_KNOWN_BUG` makes the run fail until the macro is changed to `SIM_TEST`.

---

## Operating Modes

| Mode | German UI / HA value | C++ (`VentilationMode`) | Behaviour |
|---|---|---|---|
| Smart automatic | `Smart-Automatik` | `auto_mode_active` flag on top of `MODE_ECO_RECOVERY` / `MODE_VENTILATION` | Sensor-driven PID demand (CO2, humidity/enthalpy), summer bypass |
| Heat recovery | `Wärmerückgewinnung` | `MODE_ECO_RECOVERY` | Alternating push-pull cycles (70 s at level 1 → 50 s at level 10) |
| Cross-ventilation | `Durchlüften` | `MODE_VENTILATION` | Continuous one-directional ventilation with optional timer (0 = continuous), then back to the previous mode; below 2 °C outdoors the room swaps the direction (frost protection) |
| Boost ventilation | `Stoßlüftung` | `MODE_STOSSLUEFTUNG` | 2 h cycle: 15 min one-way burst (A in / B out) / 105 min pause, direction inverted every 2nd burst; 5 min burst below −10 °C |
| Off | `Aus` | `MODE_OFF` | Fan stopped, room-wide like every mode; Wi-Fi/sensors stay on (no sleep state) |

The German strings are the values of the HA select **and** the HA fan preset modes.
LED behaviour per mode: `documentation/en/en_operating-modes.md`.

---

## ESP-NOW Protocol & Cluster Synchronization

- **Protocol version:** `v19` (`PACKET_MAGIC = 0x42`, `PROTOCOL_VERSION = 19` in `ventilation_packet.h`;
  v8 added `room_co2` and the room-wide Smart Climate Control thresholds, v9 added `room_humidity`,
  v10 added `room_flags`: bit 0 room-wide HVAC switch, bit 1 the sender's own HA AC state, bit 2 its own HA
  window state, bit 3 its own radar presence — bit 3 added in 0.10.23 without a bump, layout unchanged;
  bits 4–6 (0.10.38, no bump): bit 4 room-wide NOx-boost switch, bit 5 the sender's own NOx boost, bit 6 its own
  strong NOx event — an older Master never sets bit 4 and therefore keeps the room's NOx switch off;
  bit 7 (0.10.56, no bump): the sender's configured phase is B — only for the dashboard's setup wizard, older firmware
  reads as phase A;
  v11 added `vacation_pre_mode_index` / `vacation_pre_intensity`, the room leader's pre-vacation snapshot;
  v12 added `auto_override_level` / `auto_override_remaining_s` / `auto_override_duration_min`, the room's
  Smart-Automatik level override and its duration setting; v13 added the authentication trailer, see below;
  v14 added `vacation_preset_mode_index` / `vacation_preset_level`, the room-wide vacation preset;
  v15 added `summer_cooling_threshold`, the room-wide summer cooling threshold;
  v16 added `device_name`, the sender's own `Gerätename` (32 bytes, display only — `parse()` terminates it,
  `copy_device_name()` cuts on a UTF-8 boundary; YAML `max_length: 31` = `DEVICE_NAME_SIZE - 1`);
  v17 added `vent_swapped` / `vent_direction_elapsed_s` / `vent_swap_interval_min`, the direction swap of the frost protection;
  v18 added `co2_boost_start` / `co2_boost_target` / `co2_boost_duration_min`, the room-wide settings of the CO2 intensive
  ventilation, and `room_flags2`: bit 0 the sender's own CO2 intensive ventilation, bits 1–5 (1.7.2, no bump) the setting
  `Durchlüften Dauer` (`vent_setting_flags()` / `vent_setting_of()`; `vent_timer_min` is the running timer during one-way operation);
  v19 (1.8.0) added `night_level` / `night_start_min` / `night_end_min` with `room_flags2` bit 6 (night mode switch, bit 7 free) and
  `vent_return_mode_index`, the mode after Durchlüften).
- **Changing `VentilationPacket`** (`components/ventilation_group/ventilation_packet.h`, with `PeerState`, the room
  flags and `update_peer_state()`): bump `PROTOCOL_VERSION`, keep the `static_assert(sizeof + trailer ≤ 250)`,
  extend the range checks in `ventosync::packet::parse()` and the unit tests T-8a/T-8b,
  update the version above (and in the `network_sync.h` entry below), and note in the CHANGELOG that **all devices of a
  room must be flashed** (mixed versions reject each other's packets).
- **Frame authentication (v13, `espnow_auth.h`, `ventosync::espnow_auth`):** every frame (VentilationPacket and
  the ROOM_DISC / ROOM_CONF strings, unicast and broadcast) ends with `epoch | seq | tag` (16 bytes,
  HMAC-SHA256 over sender MAC ‖ payload ‖ counter, truncated to 8 bytes). Send **only** via `espnow_send_frame()` /
  `espnow_seal_frame()` and parse only what `espnow_open_frame()` returned (`network_sync.h`) — never call
  `global_esp_now->send()` with an unsealed payload. Key: `espnow_key` secret → SHA-256 in `ventilation_group/__init__.py`
  (CI: repository secret `ESPNOW_KEY`, required for release builds). `epoch` is persisted once per boot (ESPHome
  preference `ventosync_espnow_tx_epoch`); the `ReplayGuard` (RAM, 16 senders) forgets a sender after
  `replay_expiry_ms()` = max(15 min, 2 × sync interval) without an accepted frame — never a fixed value below two
  heartbeats, or replays pass in every silent gap. HMAC / SHA-256 are the dependency-free implementation of the
  header on the device and in the tests (ESP-IDF 6 removed the mbedtls HMAC API); `self_test()` (RFC 4231) gates ESP-NOW at runtime. The pre-queue
  duplicate guard in `handle_espnow_receive()` hashes the whole frame (counter makes genuine frames unique).
  Not encrypted — payloads stay readable; the default key in the releases is extractable.
- **Own room key** (1.2.0, `room_key.h`, `ventosync::room_key`): `room_key_text` (dashboard / wizard, internal, write-only: never
  published, logged or put into `/state`) → `update_room_key()` (`network_sync.h`) derives it like `espnow_auth_key_hex()`,
  stores only the derived key (preference `ventosync_room_key`) and replaces `VentilationController::espnow_auth_key`; loaded once by
  `espnow_auth_key_ready()` before the first frame. Empty = back to the compiled `espnow_key`. The compiled key must never change
  between releases, or rooms without an own key split during an update. `is_foreign_room_key_heard()`: a packet of the own
  floor / room failed the tag check (dashboard hint only, unauthenticated — never act on it).
- **Safe deserialization:** only via `std::memcpy` into a stack-local struct in `ventosync::packet::parse()`
  (pure, unit-tested; `espnow_handler::validate_and_parse_packet()` only logs) — **never** cast `uint8_t*` to a
  struct pointer.
- **Discovery:** broadcast `ROOM_DISC` on boot → matching Floor + Room ID → unicast pairing.
- **Room guard:** `process_espnow_packet_local()` drops packets of another room (`ventosync::packet::is_same_room()`) before
  `handle_config_sync()` / `auto_override_adopt()`, which have no check of their own. A valid tag does not imply the same room:
  the key is shared, and old peers keep sending to a device moved to another room (their frames are ACKed).
- **Peer lists:** both capped at `MAX_PEERS` = 10: `VentilationController::peers` evicts the oldest entry (LRU), the ESP-NOW
  `peer_cache` (`network_sync.h`) rejects new peers when full.
- **Master/Slave authority:** device ID 1 (`MASTER_DEVICE_ID`, check with `is_master()` / `is_from_master()`) is Master. Slaves mirror mode and — in Smart-Automatik — the
  Master's **fan level**. `Aus` is a room mode like the others: a device in `MODE_OFF` still follows the room
  (no "autonomy" exception since 0.10.26), so switching on is as room-wide as switching off.
  Consequence: the Master decides for the whole room, so every demand must reach it.
- **Stoßlüftung schedule:** `remaining_duration_ms` carries the remaining time of the 4 h super-cycle (two bursts);
  slaves re-align to the **Master** only (`stoss_misaligned` in `ventilation_group.h`), so a rebooted slave never
  restarts the room's schedule and push-pull pairs never blow in the same direction.
- **Durchlüften timer:** receivers join it with `sync_ventilation()` (configured duration kept, start backdated). Never set
  `ventilation_duration_ms` from a packet elsewhere: remaining time and duration are different values.
- **Master after a boot** (1.1.7): `is_holding_state()` keeps its MSG_SYNC pending until a status response arrived or
  15 s passed (restarted by a Wi-Fi connect / room change while unsynced); otherwise it would push its old state to the room.
- **Mode and level together** (vacation): wrap both setters in a `SettingsSyncBatch` so the room gets one `MSG_STATE`.
- **Heartbeat:** `sync_interval_config` (default 1 min, range 1–5 min = `ventosync::room::SYNC_INTERVAL_*_MIN`; a
  `static_assert` keeps two heartbeats inside `PEER_TIMEOUT_MS`; clamped on input, boot restore and peer adoption). **Peer timeout:** `PEER_TIMEOUT_MS = 900000` (15 min)
  for mode/level following and the dashboard.
- **Room-wide settings** (sliders incl. the summer cooling threshold, HVAC switch, vacation preset): a change is sent as `MSG_STATE` (`sync_settings_to_peers()`),
  applied in `handle_config_sync()` only inside the HA slider ranges, and re-asserted by the Master heartbeat. The list and the
  ranges live in **one registry**, `components/ventilation_logic/room_settings.h` (`ventosync::settings::ROOM_SETTINGS`): peers'
  numbers go through `adopt_room_number()`, local `set_action`s through `set_room_number()` (both `network_sync.h`), `/meta`
  `room_wide` feeds the dashboard's RAUMWEIT badges, and `ci_config.py check` compares each range with its YAML slider. Never
  hard-code a range or a room-wide flag elsewhere.
- **Level from a peer** (`handle_state_sync()`): decided by `ventosync::packet::level_to_adopt()` — by the packet's mode
  (a packet that switches the room out of Smart-Automatik arrives while the receiver still runs it) and compared with
  `fan_intensity_level`, never with `VentilationController::current_fan_intensity` (`on_packet_received()` has already
  updated that cache — a level that arrived first in a heartbeat would never reach the fan).
- **Room-wide fusion** (`components/ventilation_logic/room_fusion.h`, `ventosync::room`):
  - Devices broadcast **only their own inputs**: `pid_demand` (NaN without sensors), `room_co2`,
    `room_humidity`, the HA-pushed AC / window state (`ROOM_FLAG_AC_ACTIVE`, `ROOM_FLAG_WINDOW_OPEN`), the own
    radar presence held 30 s (`ROOM_FLAG_PRESENCE`), the own NOx boost (`ROOM_FLAG_NOX_ACTIVE` / `_STRONG`).
    **Never re-broadcast a fused/adopted value** —
    two devices would latch each other at a high level (feedback loop, CHANGELOG 0.10.21).
  - Receivers fuse the maximum (or OR) over all fresh peers — not only the last received packet. Freshness:
    `fusion_max_age_ms()` = max(5 min, two heartbeats), capped at `PEER_TIMEOUT_MS`.
  - **Vacation snapshot** (`leader_vacation_snapshot()`): the exception to "only own inputs" — while the room
    leader is in vacation mode it broadcasts the mode/level it saved *before* the vacation, so followers can
    restore the room state even if the leader is replaced or reboots without NVS. Followers adopt it only in
    `VACATION_FOLLOWING`, never re-broadcast it (they send `VACATION_SNAPSHOT_NONE`), and pick the lowest
    device ID among fresh peers, so exactly one snapshot wins.
  - **Vacation preset** (`vacation_preset_mode_index_val` / `vacation_preset_level_val`, HA "Urlaubsmodus
    Betriebsmodus" / "Urlaubsmodus Intensität", v14): the mode and level the leader applies — a room-wide *setting*
    like the sliders (`vacation_adopt_preset()` in `handle_config_sync()`), not part of the snapshot.
- **Dashboard room values:** `VentilationController::auto_room_co2` / `auto_room_rh` are filled by `evaluate_auto_mode()` (NaN while
  it is not regulating) and serialized as `/state` `auto_room_co2` / `auto_room_rh`. The page only displays them; never compute
  room values from `peers[]` in `dashboard.html`, and never broadcast them (fused values).
- **Level override** (`level_override.h`, `ventosync::auto_override`, `VentilationController::level_override`): the
  Level button in Smart-Automatik holds its level room-wide for `auto_override_duration_val` (30–300 min, default 60,
  room-wide setting synced like the min/max levels). Room-wide **state** like the mode, not a fused
  value: `MSG_STATE` from any device is adopted in full (incl. "none"); the Master heartbeat / boot status response
  only start or re-align it, never end it (a rebooted device must not cancel it), and cannot restart it within
  `RESTART_BLOCK_MS` after `end()`. Countdown on each device's own clock,
  never restarted by an adoption. Ended by expiry or `cycle_operating_mode()`. Safety: HVAC cap clamps it, a health
  emergency (HVAC CO2 / mold guard or the override's `Co2Guard`) lets the automatic go higher (`resolve_level()`).
- **NOx boost** (`nox_boost.h`, `ventosync::nox`, only fed on the `sgp41` variants via `nox_state` in `globals.h`):
  Smart-Automatik only, room-wide switch `nox_boost_enabled_val` (room flag bit 4, synced like the HVAC switch),
  threshold per device (`nox_boost_threshold_val`, 20–100). Start ≥ threshold for 60 s, end 10 min below half of it,
  cap 60 min. **Outdoor-air test:** every intake window of the SGP41 device must lower the index, otherwise immediate
  abort + lockout (event `nox_abbruch_aussenluft`). While the room boosts, `evaluate_auto_mode()` sets the demand to
  1.0; a strong event (≥ 150) lifts the HVAC cap; any boost is a health emergency for the level override.
- **Frost protection** (1.3.0, `frost_guard.h`, `frost_helpers.h`, always on, needs the outdoor NTC or the HA reference): in manual Durchlüften the
  room swaps all directions every 15 min below 2 °C and every 8 min below −10 °C; a Stoßlüftung burst lasts 5 min below −10 °C.
  Temperature = minimum of the devices' own `t_out` (`ventosync::outdoor`; without a reference a device measures only while it blows in;
  never use the NTC with a standing fan). The schedule is `vent_swapped` / `vent_direction_start` / `vent_swap_interval_ms` in `VentilationStateMachine`: only the
  device with the lowest ID (`is_vent_swap_leader()`) sets the interval, the others mirror it (`sync_vent_swap()`) and swap on
  their own clock. Every direction rule must go through `direction_in_for()`. The summer bypass ends below 2 °C.
- **CO2 intensive ventilation** (1.4.0, `co2_boost.h`, `co2_boost_state` in `globals.h`, `update_co2_boost_detector()` in `auto_mode.h`):
  Smart-Automatik only. Each device with a CO2 value runs the `Detector` on its **own** `effective_co2` and broadcasts only its own
  result (`ROOM_FLAG2_CO2_BOOST`); the room runs `MODE_VENTILATION` at the automatic's maximum level while any fresh device reports it
  (`co2_boost_state::room_active`). The mode index stays Smart-Automatik, so `MODE_VENTILATION` + `auto_mode_active` means summer
  bypass **or** CO2 intensive ventilation: the bypass keeps its own state (`auto_mode_state::summer_bypass`). Start needs a level in the upper half
  of the window for 15 min; reaching the target resets the CO2 PID integral. A running AC blocks it, a user mode change or level
  override ends it (`co2_boost_abort()`), and the frost protection swaps the direction during it.
- **Night mode** (1.8.0, `night_mode.h`, `night_max_level()` in `auto_mode.h`): `decide()` cuts the automatic's target off at `night_level` — never narrow
  the level window instead, that also lowers levels below the limit. Lifted from 2000 ppm room CO2 until 1700 ppm and by a strong NOx event; a level
  override wins; no valid clock = no limit. The Master decides. Times are room-wide settings of `Kind::TIME` (`set_room_time()` / `adopt_room_time()`).
- **Mode after Durchlüften** (1.8.0, `mode_return.h`): `remember_active_mode()` feeds the `Tracker` on every mode change (local, peer, boot); a mode counts
  after 10 s, so taps with the Mode button do not. `vent_return_mode_index` (NVS) travels in the packet and is adopted only while the room runs
  Durchlüften. `handle_ventilation_timer_expiry()` applies it; heat recovery during the vacation.
- **Automatik-Status** (`auto_status.h`, `update_auto_status()` in `auto_mode.h`): text sensor `automatik_status`
  (reason + level, every 10 s), `automatik_grund` (stable key) and event entity `lueftung_ereignis` (reason key after
  30 s debounce, NOx aborts). `evaluate_auto_mode()` stores a snapshot in `auto_status_state::last`; keep the
  `event_types` list in `ui_controls.yaml` in sync with `reason_key()`.
- **Sensor failure** (1.1.9): only the sensor board packages (`sensor_SCD41.yaml`, `sensor_SGP41_SHT45.yaml`) call
  `update_air_sensor_fault()` (`climate.h`) and define the binary sensor `air_sensor_fault`; variants without a board never report
  a failure ("Grundlüftung" is correct there). Without a CO2 value in the room the reason is `keine_daten`. Display only — the
  level stays the minimum level. Peers see only NaN, not the failure (`room_flags2` bit 7 is free).
- **HA-pushed room inputs** (API actions in `packages/integration/homeassistant.yaml`): `set_ac_active`,
  `set_window_open`. Stored as `ventosync::room::HaPushedFlag` (expires after 15 min, false while the API is
  down), shared room-wide via `room_flags`; a local change triggers an immediate `MSG_SYNC`
  (`refresh_local_room_flags()`), so HA only has to reach one device per room.

---

## C++ Architecture & Coding Rules

### Namespaces

Use `ventosync::` for project-wide constants, guards, and helper structs. Sub-namespaces in use:
`ventosync::config`, `ventosync::espnow`, `ventosync::ha_fan`, `ventosync::health`, `ventosync::hrv`,
`ventosync::hvac`, `ventosync::hw`, `ventosync::room`, `ventosync::vacation`, `ventosync::auto_override`,
`ventosync::nox`, `ventosync::auto_status`, `ventosync::espnow_auth`, `ventosync::auto_level`, `ventosync::summer`,
`ventosync::packet`, `ventosync::defaults`, `ventosync::history`, `ventosync::fan`, `ventosync::settings`, `ventosync::room_key`,
`ventosync::frost`, `ventosync::events`, `ventosync::co2_boost`, `ventosync::fan_monitor`, `ventosync::humidity_alarm`,
`ventosync::outdoor`, `ventosync::night`, `ventosync::mode_return`.

### Modular C++ Headers (`components/helpers/`)

Complex YAML lambda logic is extracted into focused header files:

- **`globals.h`** — Central `extern` registry and shared pointers for all ESPHome sensors and entities
- **`auto_mode.h`** — Dual-PID demand evaluation, CO2 priority hysteresis, summer bypass, room demand fusion, HVAC glue
  (incl. the HA API action handlers `hvac_on_ha_ac_state()` and `window_on_ha_state()`)
- **`automation_helpers.h`** — Fan motor actuation, V-curve PWM duty calculation, soft ramps, signed output limiter (`fan_output_speed`, direction only through standstill), thermal cutoff
- **`climate.h`** — Phase-locked NTC stabilization filter, sensor mapping, and human-readable AQI formatting
- **`config_helpers.h`** — Dynamic runtime configuration (Room, Floor, Device ID, Phase) and NVS persistence
- **`espnow_helpers.h`** — Unified incoming packet validation, source tagging (`RxSource`), and dispatch routing
- **`frost_helpers.h`** — Frost protection glue: room outdoor temperature, direction swap interval, short Stoßlüftung burst
- **`ha_fan_helpers.h`** — HA Fan platform bridge, bidirectional state sync, and loopback suppression
- **`health_helpers.h`** — System watchdog, loop freeze detection, boot diagnostics (reset reason, free heap)
- **`led_feedback.h`** — Original VentoMaxx panel LED control (PCA9685), dimming, diagnostic blinks
- **`network_sync.h`** — ESP-NOW v19 mesh communication (frame authentication glue), packet handlers, peer caching, and room sync
- **`system_boot_helpers.h`** — Low-level GPIO configuration, RF-switch antenna path activation, boot discovery
- **`system_lifecycle.h`** — Multi-stage boot orchestration, filter operating hours tracking, reboot hooks
- **`user_input.h`** — Button debouncing, click/long-press handlers, timed boost countdowns, Child Lock
- **`vacation_helpers.h`** — Vacation mode scheduling and low-intensity interval ventilation

### Custom Components (`components/`)

- **`ventilation_group`** (`VentilationController`, `VentilationStateMachine`): multi-device coordination,
  peer tracking, 5 s soft ramps (`RAMP_DURATION_MS`), push-pull timing.
- **`ventilation_logic`**: hardware-agnostic, unit-tested logic.
  - `ventilation_logic.h/.cpp` (`VentilationLogic`): static math — fan curve, PWM, cycle timing, efficiency,
    Smart-Automatik level mapping (`calculate_auto_target_level`, always inside the level window).
  - `hvac_coordinator.h` (`ventosync::hvac::Coordinator`): Smart Climate Control state machine (AC debounce and
    expiry, CO2 emergency, mold guard), applied by `auto_mode.h` as a modifier to Smart-Automatik. Also holds the
    configuration ranges (`CO2_THRESHOLD_*`, `EMERGENCY_CO2_*`, `MAX_FAN_LEVEL_CONFIG_*`) that must match the
    HA sliders in `ui_controls.yaml`.
  - `room_fusion.h` (`ventosync::room`): room-wide max of CO2 / humidity / peer demand, OR of the peers' AC /
    window / presence flags (freshness ≥ 5 min), `HaPushedFlag` for expiring HA-pushed inputs, `PresenceHold`.
  - `level_override.h` (`ventosync::auto_override`): Smart-Automatik level override (30–300 min) (`LevelOverride`
    countdown + packet adoption, `Co2Guard`, `resolve_level()`).
  - `nox_boost.h` (`ventosync::nox`): NOx boost `Detector` (trigger, hold, cap, outdoor-air test, lockout).
  - `co2_boost.h` (`ventosync::co2_boost`): CO2 intensive ventilation `Detector` (start delay, target, maximum duration, pause),
    slider ranges and defaults of its settings.
  - `auto_status.h` (`ventosync::auto_status`): Automatik-Status reason/text (`describe()`), keys, `ReasonTracker`,
    `SensorFault` (5 min without a value).
  - `room_key.h` (`ventosync::room_key`): derivation, length limits and NVS record of the user's ESP-NOW room key.
  - `espnow_auth.h` (`ventosync::espnow_auth`): SHA-256 / HMAC-SHA256, frame trailer `seal()` / `verify()`, `ReplayGuard`.
  - `auto_level.h` (`ventosync::auto_level`): Smart-Automatik soft ramp (`ramp_level()`, ±1 / ±2 after a mode
    change), `master_level()` / `master_mode()` (slaves follow a fresh Master's level and
    summer bypass, never their own window or decision; `master_lifts_cap()`), `level_window()` and `decide()` — the level decision of
    `evaluate_auto_mode()` as one pure function (NOx boost, NaN hold, window / AC cap, Master following, demand mapping,
    level override, ramp). `evaluate_auto_mode()` only collects the `Inputs` and applies the `Decision`; put new level
    rules into `decide()` with a T-8l scenario, not into the glue.
  - `room_settings.h` (`ventosync::settings`): registry of the room-wide settings (dashboard key, YAML entity, slider
    range), see *Room-wide settings* in the ESP-NOW section.
  - `summer_bypass.h` (`ventosync::summer`): summer bypass `decide()` (thresholds, hysteresis, AC lock) and
    `RemeasureGuard`; owns the `SUMMER_*` constants.
  - `frost_guard.h` (`ventosync::frost`): frost stages `Guard` (2 °C / −10 °C, hysteresis, 30 min hold) and
    `vent_swap_interval_ms()`, see *Frost protection* in the ESP-NOW section.
  - `outdoor_temp.h` (`ventosync::outdoor`, 1.7.0): outdoor temperature `Estimator` (HA reference `sensor.outdoor_temperature` → NTC minus
    the learned share of the room heat → NTC), state in `outdoor_state::estimator`, updated every 10 s by `update_outdoor_temperature()`
    (`frost_helpers.h`). Entity `outdoor_temp`; per-device setting `outdoor_sensor_share_val` (0 = no correction), learned while the reference is there.
  - `hrv_efficiency.h` (`ventosync::hrv`): heat recovery efficiency `Calculator` (per supply phase + mean of 5, sensible heat only). Fed
    every 5 s with the **unfiltered** `ntc_innen_live` — never `temp_abluft_raw`, its `heartbeat: 30s` delays it by up to 30 s (read too
    high until 1.5.0). The lag of the NTC is learned in the exhaust phase and removed instead of waiting.
  - `history.h` (`ventosync::history`): dashboard 24 h history `Recorder` (5-min averages, RAM ring buffer, `GET /history`).
  - `event_log.h` (`ventosync::events`): dashboard event log `Log` (100 entries, RAM only, never flash; `GET /log`) and `Watcher`
    (debounced state → events, fed by `WrgDashboard::watch_events_()`). A new `auto_status::Reason` needs a German text in
    `REASON_LABEL` (`dashboard.html`).
  - `fan_monitor.h` (`ventosync::fan_monitor`, 1.6.0): `Detector` for a blocked / broken / too slow fan, only for `has_tacho()` types. Fed every
    second by `update_fan_monitor()` (`automation_helpers.h`) with `fan_output_speed` and the raw pulse counter; entities `fan_fault` /
    `fan_status` and the push message (`notify.notify`) in `hardware_fan.yaml`. Report only: it never stops or drives the fan, and it is not sent to peers.
  - `humidity_alarm.h` (`ventosync::humidity_alarm`, 1.6.0): humidity warning `Detector` (2 h, 5 points earlier in the cold, one message per
    24 h) and the message text. Entities and all climate push messages live in the sensor board packages (`climate_alarms.yaml`, included by
    `sensor_SCD41.yaml` / `sensor_SGP41_SHT45.yaml`), glue in `climate.h` / `auto_mode.h`. Per device, message only.
  - `defaults.h` (`ventosync::defaults`): factory defaults of the Smart-Automatik settings (see *Factory defaults*).
  - `fan_profile.h` (`ventosync::fan`): fan types — `FanType` (0 = VentoMaxx original, 1 = ebm-papst AxiRev 126 = option
    index of the per-device HA select `config_fan_type` "Lüftertyp", global `fan_type_val`, NVS, **not** room-wide), the AxiRev
    data-sheet PWM characteristic, its level profile (since 1.1.4: 10 geometric levels 893–2310 rpm = 17–44 m³/h; the range up to 4200 rpm is unused, too loud) and the
    volume flow per level and type. `VentilationLogic::calculate_fan_speed_from_intensity()` / `calculate_fan_pwm()` have
    overloads taking the type; the firmware calls them with `current_fan_type()` (`automation_helpers.h`). Keep
    `FAN_TYPE_NAMES` in sync with the select options; `default_fan_type` (core substitution) ↔ `DEFAULT_FAN_TYPE_INDEX`.
    AxiRev only (1.1.3): `axirev_pwm()` adds a fixed board calibration `AXIREV_PWM_SHIFT_*` (from `AXIREV_CAL_*`, measured
    on PCB v2.0: 900 rpm at 65.3 % / 38.8 %), because the open-drain driver shortens the high phase the fan sees; the stop
    stays at exactly 50 %. No closed loop from the tacho (the `SpeedTrim` of 1.1.1 was removed in 1.1.3). `Lüfter Drehzahl`
    shows only the tacho for a fan type with `has_tacho()` — never the 4200-RPM model. PWM frequency per type:
    `pwm_frequency_hz()` / `apply_fan_pwm_frequency()` (boot, type change) — both 2 kHz since 1.1.2 (AxiRev ran less
    smoothly at 1 kHz).
- **`ventilation_group/ventilation_packet.h`** (pure, unit-tested): wire format (`VentilationPacket`, `MessageType`,
  `ROOM_FLAG_*`, `PROTOCOL_VERSION`), `PeerState`, `ventosync::packet::parse()` and `update_peer_state()`.
- **`wrg_dashboard`** (`WrgDashboard`): async web server hosting the local SPA (`/`, alias `/ui`, `/state`, `/stream`,
  `/history`, `/log`, `/meta`, `POST /set`, `/house`, `/peer`). Since 0.10.55 it answers `/` instead of the native ESPHome page: its setup priority
  (`WIFI - 0.5`) is above `web_server`'s (`WIFI - 1.0`), so its handler is registered first. Keep `web_server:`
  (`local: false`, `log: false`, `ota: false`) — without it the device reports no web port and Home Assistant drops the
  device page's "Visit" link (`configuration_url`). The page is `dashboard.html` — gzipped into flash by `__init__.py` at build time, edit it directly.
  Its Tailwind styles are **not** loaded from a CDN: `__init__.py` inlines the committed, generated `dashboard.css` in place
  of `<link rel="stylesheet" href="dashboard.css">`, so the page works offline (fallback hotspot). After changing classes
  run `components/wrg_dashboard/tailwind/build_css.sh` and commit `dashboard.css` (`lint.yaml` runs it with `--check`);
  never build class names from fragments in JavaScript. Only Chart.js still comes from a CDN (charts degrade to a note).
  The server runs in its own task: read entities / `peers` only in `loop()` (it serializes `/state` and `/meta`),
  never in the request handler; the history ring buffer (`history.h`) is shared under the same mutex. `/stream`
  (Server-Sent Events) follows ESPHome's `/events` pattern: a `StreamSession` is tied to the socket, sent to only from
  `loop()` (non-blocking) and deleted only after httpd's `free_ctx` (`destroy()`) marked it dead. Entities are
  registered by JSON key (tables in `__init__.py`); `/set` accepts only those keys (texts: `TEXTS`, e.g. `device_name`; `/meta` lists their length limits), via POST with the `X-VentoSync`
  header and same origin (CSRF). `/meta` also lists the factory defaults (`defaults:` option, filled from the
  `default_*` substitutions — never literal values; a select's default is its option index). **Setup wizard** (0.10.56, `dashboard.html`): opens while
  `setup_done_switch` (internal, `device_config.yaml`) is off and the IDs equal their defaults; it relies on a floor /
  room change clearing `VentilationController::peers` and sending a status request (`invalidate_peer_cache_and_rediscover()`)
  and on the Master's `MSG_STATUS_RESPONSE` carrying the room-wide settings (`handle_config_sync()`, like its heartbeat),
  so a new slave shows — and never overwrites — the room's values. Steps 3/4 are data-driven (`WIZ_GROUPS`: groups, rows
  with a room-wide flag → **RAUMWEIT** / orange **PRÜFEN** badge, optional `when`, e.g. NOx only with `nox_index`); the
  summary reuses the groups. RAUMWEIT / PRÜFEN come from `/meta` `room_wide` (`roomWide()`), never from a flag in the rows.
  **Comfort wizard** (1.9.0): `CW_STEPS`, one function per step (lead, text, rows, `fig()` drawn from the edited values, `hint()`); a new extended
  setting gets a row or step there as well as in `SETTINGS`. Its texts state fixed limits of the firmware (e.g. night 2000 / 1700 ppm,
  CO2 boost 15 min): change them together with the code. Every step has a section and a screenshot in `documentation/en/en_comfort-wizard.md` / `de_`.
  **Transfer of the settings** (1.10.0, `tr*` functions; without the file since 1.11.1): the rows of `SETTINGS`, except `TR_STAYS` and the operating mode. A new
  device-specific setting that describes the installation or the hardware (identity, fan, sensor correction, keys) must be added to `TR_STAYS`.
  The other device may run an older or newer firmware: a changed meaning of a key needs a new key.
  **Transfer between devices** (1.11.0, `hs*` functions): `GET /house` (mDNS search in `loop()`) and `/peer` (relay in the httpd task through
  `peer_http.h`, plain sockets, short timeouts). The page talks only to its own device; never add CORS headers, never relay to an address that
  `search_house_()` did not find, and keep `config_*`, texts, buttons and updates out of `/peer`. In the httpd task (4.5 KB stack) no large
  buffers and no `esp_http_client`.
  **Room view / Excel** (1.5.0): canvas scene drawn from `/state` only (`swap_s` / `swap_left_s` = countdown to the change of
  direction); the `.xlsx` export is built in the page without a library.
  **Firmware update** (1.2.0): `/state` `update` (`firmware_update_id`), `/set` keys `firmware_check` / `firmware_install`
  (`FIRMWARE_INSTALL_KEY` → `UpdateEntity::perform()`). The main loop blocks while flashing, so `/state` stands still and the page
  tracks the installation itself (`FW_JOB`) and reloads when `sys.version` changes.
  Chart.js is pinned (version + SRI hash in `dashboard.html`); to update it, take the sha384 of `dist/chart.umd.min.js` from the
  npm tarball.

### Type Safety & Best Practices

- Use `static_cast<>` everywhere; no C-style casts
- Prefer `constexpr` over `const` for compile-time constants
- Add `static_assert` for critical constants (packet sizes, enum types, timing bounds)
- Use `std::clamp` for all float/integer bounds enforcement — never allow silent overflow
- Use `const std::vector<uint8_t>&` for packet receive parameters to avoid heap copies
- `millis()` comparisons: always `now - last < interval` (unsigned, wrap-safe) — never `last + interval > now`

### ESPHome-Specific Patterns

- Always call `->publish_state()` after direct state mutation; never mutate `->state` without publishing
- Use `make_call()` for fan and climate state changes, not direct state assignment
- `internal: true` on HA entities that depend on sensors absent in some hardware variants
- Template sensors reading C++ globals require an explicit `update_interval` (e.g., `1s` or `5s`)

### Factory defaults

First-boot values of the room-wide Smart-Automatik settings and the vacation preset exist on two sides: the `default_*` / `hvac_default_*`
substitutions in `packages/base/ventosync_core.yaml` (used by the globals and HA numbers) and the C++ constants in
`components/ventilation_logic/defaults.h` / `hvac_coordinator.h` (fallbacks, e.g. in `build_packet()`). Change both —
`ci_config.py check` fails on a mismatch. Never hard-code a default value in C++ or YAML.

### NVS / Flash wear

- Filter runtime: accumulate in RAM, write to NVS every **8 hours** max (was 30 min → 1440 writes/day)
- Prefer native `restore_mode` for UI switches (no extra global variable)

---

## Known Pitfalls

- **`"Smart-Automatik"`** must match exactly in the YAML select/preset options and all C++ code
  (`globals.h`, `network_sync.h`, `user_input.h`, `dashboard.html`). A mismatch silently breaks mode
  switching (CHANGELOG 0.8.169).
- **Strobe effects ignore the brightness of the call:** every step of an ESPHome `strobe` sets its own `brightness` (default 100 %). Set it in
  `ui_lights.yaml` (until 1.6.0 the window blinking ran at full brightness) and keep `WINDOW_LED_BRIGHTNESS` / `DEVICE_LED_BRIGHTNESS` equal.
- **PID output without sensor is `0.0`, not NaN.** The ESPHome PID writes 0 when its input is NaN, and
  `co2_pid_result` starts at `0.0`. To detect "no local sensor", check the sensor value
  (`effective_co2->state`), not the PID output.
- **Re-broadcasting fused values** creates latching feedback loops (see ESP-NOW section, CHANGELOG 0.10.21).
- **Template switch mirroring a global** (`lambda: return id(x);` + turn_on/off actions): set
  `restore_mode: DISABLED`, otherwise the boot-time restore runs the turn_off action and overwrites the global
  (e.g. `switch.kindersicherung` cleared the child lock on every reboot until 0.10.27)
  (and, for room-wide settings, broadcasts it).
- **Compile-time `${room_id}` ≠ runtime room:** the room is configured at runtime (`config_room_id`, NVS); never
  derive per-room HA entity IDs from the substitution — push room data via API actions instead (see
  `set_ac_active`, `set_window_open`).
- **Phase-locked NTCs in `MODE_VENTILATION`:** with one-way airflow only the NTC facing its own air stream
  publishes (intake: outdoor, exhaust: indoor); the other one freezes at its last value. Never use it —
  `get_effective_temperatures()` falls back to peers / `HeldReading` (≤ 30 min) and `guard_summer_bypass()`
  returns to heat recovery to re-measure.
- **The outdoor NTC (`temp_zuluft`) reads too warm in heat recovery** (about +8 K at 0 °C, measured over 41 days): never use it as the
  outdoor temperature, use `outdoor_state::estimator.value()` / `outdoor_temp`. `Temp. Zuluft (nach WRG)` loses the same share
  (`Estimator::supply_air()`, 1.7.1). Exception: the heat recovery efficiency stays on both measured NTCs (the same share on both sides cancels
  out; correcting only one side would change it), and so does the energy. The indoor NTC in the exhaust phase (`temp_abluft`) is right.
- **The BMP390 (`id: temperature`) is not the room temperature:** it sits on the board near the Traco power supply
  and reads 10–15 K above the room (power supply guard and `board_temp` only). The indoor temperature `eff_in`
  (summer bypass, absolute humidity) comes from the sensor board (`scd41_temperature`: SCD43 / SHT45) → indoor NTC →
  peer → held reading (`get_effective_temperatures()`); until 0.11.0 the BMP390 was used and kept the summer bypass on.
- **Time zone:** the substitution `timezone` (default `Europe/Berlin`) is set on `sntp` only; the `homeassistant` time platform must stay without it, so that
  HA's own time zone wins. Without it a CI build uses UTC.
- **No power-off / sleep state:** `system_on`, the Wi-Fi-off long press and `system_sleep` were removed in 0.10.26
  (rev. 1 PCB cannot wake from deep sleep). `api.reboot_timeout: 0s` keeps standalone devices (no HA client) from
  rebooting every 15 min; `wifi.reboot_timeout` and `mqtt.reboot_timeout` are `0s` for the same reason (since ESPHome 2026.11 the
  Wi-Fi timeout also fires with a fallback hotspot: 1.1.5–1.2.1 rebooted every 5 min without Wi-Fi). The Power button toggles `Aus` ↔ `last_active_mode_index`.
- **Vacation mode is led by the Master:** only device ID 1 (or a device without a reachable Master) snapshots,
  applies and restores (`vacation_is_room_leader()`); `vacation_state` (NVS) makes repeated calls idempotent.
  `vacation_sync_with_ha()` compares it with the HA helper every second, after a boot once the room answered
  (`is_asking_room()`). Never go back to `on_press` / `on_release`: ESPHome skips them for the first state after a boot.
  Followers take the leader's snapshot from the packet (`vacation_adopt_leader_snapshot()`, protocol v11), so a
  device that joins or is promoted mid-vacation still restores the room's pre-vacation mode and level.
- **`vent_timer` = 0 means continuous** (`ventilation_duration_ms = 0`); only values > 0 are clamped to 1–1440 min. The setting lives in
  the globals `vent_timer_val` / `sync_interval_val` (since 1.7.2): `publish_state()` of a template number is **not** persisted, so never
  read a room-wide setting back from the number. `ventilation_duration_ms` is the running timer and only follows the setting in Durchlüften.
- **The PWM output must never stop or restart at 0 %:** 50 % = standstill, 0 / 100 % = full speed. No deep sleep, no `restore_mode` on
  `lueftung_fan`; `hardware_fan.yaml` writes 50 % right after the output's setup. The overheating stop (≥ 60 °C) is the latch
  `thermal_shutdown::active` (`update_thermal_shutdown()`), honoured by `set_fan_logic()` in every mode.
- **`on_boot` in a package must be a list** (`- priority: ...`): ESPHome merges lists, but a mapping replaces the `on_boot` of all other
  packages (SGP41 variants until 1.7.1). Checked by `ci_config.py check`.
- **HA fan card:** ESPHome's `FanCall` drops the preset when a speed is set in the same call — `ha_fan_sync_state()` sends them separately.
- **`static` locals in `inline` header functions** are shared state for the whole firmware — they persist across
  mode switches and are not per-instance. The Smart-Automatik state lives in `auto_mode_state` (`auto_mode.h`:
  held readings, summer re-measure guard, ramp, hold-off); prefer such a named namespace over new hidden `static`s.
- **`effective_co2` may be a VOC-based eCO2 estimate** (SGP41 VOC index in the `sgp41` variants); room-wide maxima
  include it as if it were an NDIR value. The SGP41 VOC index is relative to the
  last 24 h — a constant pollution level drifts back to index 100 (≈ 600 ppm).
- **Local builds bump `version.json`** via `version_bump.py` — never commit that local bump.
- **No API key in the firmware** (since 1.2.0): `api: encryption:` stays **without** `key:` — Home Assistant generates one per
  device on the first connection and the device stores it (NVS). Never add a key to the committed YAML: the unpublished key of
  0.10.31–1.1.10 locked everybody else out of the releases. Consequences: a bare `ota: encryption:` is a config error, so
  LAN uploads are accepted without a key (documented in `en_installation-and-setup.md`, "OTA Security"); `web_server: ota: false` keeps `/update`
  closed. A device coming from ≤ 1.1.10 triggers one reauth confirmation in Home Assistant
  (`reauth_encryption_removed_confirm`); it must take that update over the update entity. `reset_api_key()`
  (`config_helpers.h`, dashboard button `api_key_reset`) is the way out when the Home Assistant with the key is gone.

---

## PID Controller & Smart-Automatik Mode

- **CO2 PID:** `kp = 0.001`, `ki = 0.0000005` (slow integral — smooth level transitions every 20–30 min)
- **Humidity PID:** `kp = 0.05`, `ki = 0.00001`
- **Anti-windup:** both PIDs run in COOL mode with `min_integral: -1`, `max_integral: 0` — never raise `max_integral`:
  hours below the setpoint would wind the integral up to "heat" and delay the demand by hours (issue #4).
- **Conflict resolution (hysteresis):** CO2 grabs exclusive priority at `co2_demand >= 0.01`, releases at
  `< 0.005`; while CO2 controls, the higher of both demands is used.
- **Room fusion:** effective demand = max(local sensor demand, freshest peer demands) — see ESP-NOW section.
- **Presence offset** (`auto_presence_val`, -5…+5, room-wide setting): applied only in the **manual** modes while
  radar presence is detected anywhere in the room (`room_presence_detected()` in `automation_helpers.h`), never
  in Smart-Automatik. Room-wide so push-pull pairs stay balanced.
- **Soft rate limiting:** at most ±1 level per 10-second evaluation cycle (±2 right after a mode change).
- **Dynamic limits:** `automatik_min_luefterstufe` (default 2) … `automatik_max_luefterstufe` (default 7).
- **Enthalpy guard (Magnus formula):** humidity demand is suppressed when outdoor absolute humidity (g/m³)
  exceeds indoor. Requires `sensor.outdoor_humidity` in Home Assistant.

Fan curve & PWM mapping (50 % = standstill, level 1 = 30 %/70 %, level 10 = 5 %/95 %):
`VentilationLogic::calculate_fan_speed_from_intensity()` / `calculate_fan_pwm()` and
`documentation/en/en_hardware-and-wiring.md`. With the **AxiRev 126** (`Lüftertyp`) the profile of `fan_profile.h`
applies instead, incl. the board calibration of 1.1.3 (level 1 = 38.9 %/65.2 %, level 10 = 27.4 %/76.7 %; table in
`documentation/en/en_hardware-and-wiring.md`).

---

## CI / GitHub Actions

Triggered on push and pull request to `master`:

- **Docs-only changes skip the firmware jobs:** `build.yaml` (job *Detect Changes*), `lint.yaml` and `codeql.yaml`
  run `.github/scripts/detect_changes.py`; when every changed file matches `DOC_ONLY_PATTERNS` (`*.md`,
  `documentation/`, `images/`, `EasyEDA-Pro/`, `3D-Print/`, `ha_integration_example/`, `ESPHome-VentoMaxx-Analyser/`, image/PDF
  files, `LICENSE`), the jobs start but skip their steps, so every check still reports success (a skipped matrix
  job would leave required checks pending). Unknown files, `workflow_dispatch`, `schedule` and an undeterminable diff
  always build; a push also builds while the tag `v<version.json>` is missing (pending release). This is independent
  of the `no-release` label — a firmware PR labelled `no-release` is still compiled. Adding a docs-only
  directory: extend `DOC_ONLY_PATTERNS`.
- **`build.yaml`**
  - *Run Unit Tests*: native `g++` build of `tests/simple_test_runner.cpp` with ASan/UBSan (command above), the device
    simulation, the dashboard page tests (Chrome) and the coverage report in the job summary. Fails below 90 % of the C++
    lines (`coverage.sh`) or of the page's script (`page.test.mjs`).
  - *Build* matrix from `.github/variants.json` (`ci_config.py matrix`, computed in the *Detect Changes* job):
    **pull requests build the `"pr": true` variants `ventosync-full`** (required check `Build ventosync-full`) **and
    `ventosync-v2-sgp41`** (PCB v2.0 board package + the only variant with the SGP41/SHT45 drivers); the size-critical
    Bluetooth proxy image is compiled only after the merge — compile it locally when a change adds code. Push to
    `master` / `workflow_dispatch` build all
    variants (incl. the generated `nosensor-mqtt`), ESPHome pinned to `2026.12.2`, secret-free OTA configs. The release
    job needs all builds. Check names stay `Build <name>` — renaming a variant changes a required check.
  - *Create Release* (push to `master`, or `workflow_dispatch` with `force_release: true`): tag
    `v<version.json>`, `.ota.bin`, `.factory.bin`, `manifest-<variant>.json`; release notes = first section
    of `CHANGELOG.md`. **Skipped if the tag already exists** (never silently overwrites a release). The release is a draft on the
    built commit until all files are uploaded (a re-run completes a leftover draft); only the highest version becomes *latest*.
- **`lint.yaml`**: `ci_config.py check` (variant list ↔ files / `firmware_variant` / CLAUDE.md table, YAML
  `default_*` substitutions ↔ C++ defaults, `room_settings.h` ranges ↔ YAML sliders; runs on every change), `build_css.sh --check` (dashboard stylesheet up to
  date), the Python tests (`tests/python/`) and `esphome config` validation of **all** variants
  of `variants.json` incl. the generated MQTT one (dummy secrets) — catches YAML errors of the variants that PRs no
  longer compile.
- **`codeql.yaml`**: CodeQL analysis of the C/C++ code (`build-mode: none`, `security-extended` +
  `security-and-quality`). Without the ESPHome headers CodeQL misparses functions / locals, so the quality rules
  `cpp/unused-static-variable` and `cpp/short-global-name` are excluded via `query-filters` (false positives only).
- **`security.yaml`**: TruffleHog secret scanner.
- **`version-guard.yaml`** (PRs only): runs `.github/scripts/check_version.py` — `version.json` must be
  greater than on `master`, match the top `CHANGELOG.md` entry, and its tag must not exist yet.
  Label `no-release` skips the check. Run locally: `python3 .github/scripts/check_version.py`.

- **`pages.yaml`**: start page (`website/`, https://thomasengeroff-dotcom.github.io/VentoSync/) and web installer (`web_installer/`, `…/install/`) on
  GitHub Pages, after every successful master build and by hand. **Start page:** plain HTML / CSS / JS without a build tool, German only. It repeats facts of the
  guides (installation steps, terminal assignment, LED codes, modes, wizard steps): change them together with `documentation/de/` and the manual. Files of the
  repository are referenced with `../<path>`; `build.py` copies them to `media/` and fails if one is missing. A new German guide needs an entry under
  *Alle Dokumente* (`test_scripts.py` checks this, all links and anchors). Fonts are self-hosted, never load anything from a CDN.
  Never offer the PCB for sale there. `build.py` copies the `factory.bin` files of the latest release into the site (release
  assets have no CORS header) and writes the ESP Web Tools manifests; texts and boards come from `variants.json` (`installer`,
  `false` = not offered, e.g. MQTT with its dummy broker). ESP Web Tools is pinned (version + npm integrity). Ends with a notice
  while Pages is not enabled (Settings → Pages → Source: GitHub Actions).

Devices use NVS-stored Wi-Fi credentials; secrets are stripped from release binaries — except the default ESP-NOW key
(`ESPNOW_KEY` repository secret, never change it); push/`workflow_dispatch` builds fail without it, PR builds fall back to the public
example key.

---

## Versioning & Release

- `version.json` is the single source of truth: it is included into the firmware
  (`packages/base/esp32c6_common.yaml`) and defines the release tag `v<version>`.
- **One version bump per PR, not per commit.** Every merge into `master` publishes a release; CI never bumps
  the version itself.
- **Release PR** (firmware / behaviour change): bump `version.json` (convention: separate commit
  `chore: bump version to x.y.z`) and add the matching top entry `## [x.y.z] - YYYY-MM-DD` to `CHANGELOG.md`.
- **Non-release PR** (docs, CI, tooling only): label `no-release`, leave `version.json` and the CHANGELOG
  version headings untouched. After the merge the release job finds the existing tag and skips.
- Enforcement: *Version Guard* (PR check, should be **required** in the branch protection of `master` —
  direct pushes to `master` bypass it) and the release job's existing-tag skip.
- Rebuilding an existing release on purpose: *Actions → Build ESPHome Firmware → Run workflow* with
  `force_release: true`.
- Parallel PRs claiming the same version: the second one fails the guard after the first is merged
  (tag exists) → bump again.
- `version_bump.py` only bumps during **local** builds (`esphome compile`, `upload_all.sh`), guarded by
  `.version_bump_lock`. Do not commit those local bumps.

---

## Files to Never Commit

- `secrets.yaml` — gitignored, use `secrets_example.yaml` as template
- `.version_bump_lock` — lockfile managed by `version_bump.py`
- Build artifacts: `build.log`, `.esphome/`, test binaries (`test_runner`, `simple_test`, `*.exe`,
  `tests/manual_test_runner`)
- Backups: `*.bak`, `*.backup`

---

## CHANGELOG Convention

Format: [Keep a Changelog](https://keepachangelog.com/en/1.0.0/), Semantic Versioning.
Sections: `Added`, `Changed`, `Fixed`, `Removed`, `Security / Stability`.
Security items are tagged **K-n** (Kritisch/Critical), **H-n** (High), **M-n** (Medium).
The top `## [x.y.z] - YYYY-MM-DD` entry must match `version.json` (it becomes the release notes).

---

## Documentation Structure

- **English:** `documentation/en/*.md` (e.g., `documentation/en/en_home-assistant-entities.md`)
- **German:** `documentation/de/*.md` (e.g., `documentation/de/de_home-assistant-entities.md`)
- **Datasheets:** `documentation/datasheets/*.pdf`
- **Main READMEs:** `Readme.md` (EN) and `Readme_de.md` (DE) in the repository root — a short landing page for visitors
  (what it is, does it fit, getting started, FAQ, index of all guides). Keep them short and parallel: details, version notes
  and entity lists go into the guides; a new guide gets a row under *All guides* / *Alle Anleitungen* in both.
- **Guides split out of the READMEs:** `features-in-detail`, `control-and-settings`, `pcb-and-sensor-boards`,
  `installation-and-setup` (incl. OTA / dashboard / ESP-NOW security), `build-from-source` (variants, project structure, releases)
- **Component READMEs:** `components/*/Readme.md` — update when adding/removing files in a component

When modifying features, behaviour, or configuration entities, always update the corresponding guides in
`documentation/en/` and `documentation/de/` and `CHANGELOG.md`, and both README files if their overview is affected.
