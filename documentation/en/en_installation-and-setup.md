# 🛠️ Installation & Setup

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_installation-and-setup.md)

From mounting the board and installing the firmware in the browser to Home Assistant, updates and security. To compile the firmware yourself, also read [Building the Firmware & Development](en_build-from-source.md).

## 📑 Contents

- [🧰 PCB Mounting & Fan Wiring](#-pcb-mounting--fan-wiring)
  - [Housing Installation & Cable Routing](#housing-installation--cable-routing)
  - [Fan Connector Wiring (Original 3-Pin / 4-Pin)](#fan-connector-wiring-original-3-pin--4-pin)
  - [AxiRev 126 Fan Adapter (3D Print)](#axirev-126-fan-adapter-3d-print)
- [⚡ Initial Flashing & Provisioning](#-initial-flashing--provisioning)
- [🔄 OTA Updates & Home Assistant Integration](#-ota-updates--home-assistant-integration)
  - [🔐 OTA Security & API Key](#-ota-security--api-key)
  - [🌐 Web Dashboard Access (no login by default)](#-web-dashboard-access-no-login-by-default)
  - [📡 ESP-NOW Security (authenticated, not encrypted)](#-esp-now-security-authenticated-not-encrypted)
- [🌡️ Calibration of NTC Sensors](#️-calibration-of-ntc-sensors)

---

## 🧰 PCB Mounting & Fan Wiring

The custom VentoSync PCB is designed to drop directly into the original **VentoMaxx V-WRG** housing using the factory mounting points and retaining the stock front panel.

> [!CAUTION]
> **MAINS VOLTAGE (230V):** Working inside the ventilation unit involves 230V AC mains electricity. Always disconnect power at the main circuit breaker and verify that the system is de-energized before opening the housing or touching any wires. Electrical work must only be carried out by a qualified electrician.

### Housing Installation & Cable Routing

- **Form Factor**: The board slides directly into the original housing guide rails.
- **Mains Fuse**: Holder FH1 takes a 5×20 mm fuse, **1.6 A slow-blow** (250 V).
- **Antenna Placement**: Ensure the external antenna (the firmware uses no on-board PCB antenna) is oriented freely towards the room for optimal Wi-Fi and ESP-NOW range.
- **Sensor Cable Routing**: Route the 14-pin FFC cable to the front control panel and attach the optional sensor board (SCD43 or SGP41 + SHT45) at header **H2** (facing the intake air path). On PCB v2.0 its pins are soldered directly into the H2 holes — mind the orientation, see [Custom Circuit Board](en_pcb-and-sensor-boards.md#️-custom-circuit-board---pcb).

![PCB and Fan Installed in Housing](../../EasyEDA-Pro/PCB%20mounting/PCB-FAN-ANT-in-Gehäuse.jpg)
*VentoSync PCB mounted inside the VentoMaxx housing with fan connector and antenna routed.*

### Fan Connector Wiring (Original 3-Pin / 4-Pin)

Connect the fan cable to the dedicated **FAN** header on the PCB. The PCB supports both the original 3-pin EBM-Papst fan (4412 F/2 GLL VarioPro) and modern 4-pin PWM fans (e.g. AxiRev with tachometer). Set the installed fan with **Lüftertyp** (HA *Configuration*, web dashboard or setup wizard) — the PWM characteristic and the airflow per level depend on it ([Fan types](en_hardware-and-wiring.md#fan-types-lüftertyp)). The fan runs only on the 12 V of the Traco power supply, not with the board powered over USB alone.

![Fan Connection](../../EasyEDA-Pro/PCB%20mounting/PCB-Anschluss-FAN2.jpg)
*Fan connector wiring, with original cable.*

| Pin / Wire | Original cable color | AxiRev 126 wire color | Function | Description |
| :--- | :--- | :--- | :--- | :--- |
| **GND** | Green | Blue | Ground (0V) | Fan Ground (0V) |
| **+12V** | Brown | Red | 12V DC Supply | Constant 12V supply from the Traco Power module (only the PWM line is switched) |
| **PWM** | White | Violet | PWM Control | Speed & direction control signal from ESP32-C6 (GPIO19) |
| **TACH** | - | White | Tachometer Pulse | *(Optional for 4-pin fans)* RPM feedback pulse counter (GPIO20) |

### AxiRev 126 Fan Adapter (3D Print)

The round **ebm-papst AxiRev 126** (Ø 126 mm) does not fit the screw holes of the original 119 mm fan. A 3D-printed adapter
holds it on the shell of the ceramic core, using the four original screw holes. It consists of a base (125 × 125 mm) and a
retainer (126 × 126 mm) that holds the fan with eight flexing pressure points. Flat walls and two keys in the side notches
keep the fan from turning when it reverses. The fan fits either way round, the cable slots are mirrored for that. The
adapter sits on foam rubber for vibration decoupling. The original fan screws are too short — use four **M4 × 75 mm
hexagon socket head screws** with washers. Still open: a professional 4-core cable with a plug-in connector to the
**FAN** header (the fan has loose single wires), so the insert with the ceramic core can be pulled out of the wall
housing for cleaning.

![AxiRev 126, retainer and base pulled apart](../../3D-Print/AxiRev126-Adapter/views/explosion.png)
*Retainer, AxiRev 126 and base on the shell of the ceramic core (adapter version 6, CAD rendering).*

STLs and STEP file: [`3D-Print/AxiRev126-Adapter/`](../../3D-Print/AxiRev126-Adapter/) — dimensions, fan data,
orientation and assembly: [AxiRev 126 adapter](en_axirev126-adapter.md).

---

## ⚡ Initial Flashing & Provisioning

### Install in the browser (recommended)

The **[VentoSync web installer](https://thomasengeroff-dotcom.github.io/VentoSync/install/)** writes the ready-made firmware over USB. Nothing to compile, no extra program.

> [!CAUTION]
> **Switch off the mains.** The board must not be connected to 230 V while it is plugged into the computer. USB power is enough for the installation.

**You need:** a computer with Chrome or Edge, a USB-C cable that also carries data, and your Wi-Fi password.

**Is VentoSync already running on the unit?** Then use the [update](#-ota-updates--home-assistant-integration) in Home Assistant or the web dashboard. The web installer is meant for the first installation, which deletes all settings of the unit.

1. Connect the board to the computer by USB-C and open the [web installer](https://thomasengeroff-dotcom.github.io/VentoSync/install/).
2. Choose your board and the connected sensors and click *Connect and install*.

<p align="center">
  <img src="../screenshots/web-installer-page-en.png" alt="Web installer: choose board and sensors, then install" width="55%" />
</p>

3. Select the port *USB JTAG/serial debug unit* in the browser window and confirm.
4. Click *Install VentoSync*, tick *Erase device* for a first installation, then *Next* and *Install*. Writing takes about two minutes. Keep the page visible and the cable plugged in.

<p align="center">
  <img src="../screenshots/web-installer-dialog-1-install.png" alt="Installation dialog: Install VentoSync" width="32%" />
  <img src="../screenshots/web-installer-dialog-2-erase.png" alt="Installation dialog: Erase device ticked" width="32%" />
  <img src="../screenshots/web-installer-dialog-3-progress.png" alt="Installation dialog: progress" width="32%" />
</p>

5. After *Installation complete!* click *Next*, choose your Wi-Fi, enter the password and click *Connect*. If the menu appears instead, choose *Connect to Wi-Fi* there.
6. *Visit Device* opens the web dashboard. Its [setup wizard](en_local-web-dashboard.md) (German) guides you through room, device ID, direction and automatic mode. *Add to Home Assistant* is optional, Home Assistant also discovers the unit by itself.

<p align="center">
  <img src="../screenshots/web-installer-dialog-4-wifi.png" alt="Installation dialog: choosing the Wi-Fi and entering the password" width="40%" />
  <img src="../screenshots/web-installer-dialog-5-connected.png" alt="Installation dialog: unit connected, Visit Device opens the dashboard" width="40%" />
</p>

*The pictures show the user interface with example data.*

**If something does not work:**

| Problem | Solution |
| :--- | :--- |
| No port is shown | Try another USB-C cable, many only charge. On PCB v1.0 you can also hold the **BOOT** button of the XIAO module, plug in the cable and release it. On PCB v2.0 hold **BOOT**, briefly press **RESET** and release **BOOT**. If the port still does not show up, see [rescue flashing via CN5](#rescue-flashing-via-cn5-pcb-v20). |
| “This browser cannot access USB devices” | Open the page in Chrome or Edge on a computer. |
| Error message that the port is not ready | Close other programs that use the port (e.g. ESPHome logs or a serial terminal) and connect again. |
| The Wi-Fi could not be entered in the dialog | The unit opens its own hotspot “ventosync Hotspot” (password `ventosync`), see *Initial Provisioning (Captive Portal)* below. |

### Rescue Flashing via CN5 (PCB v2.0)

Only needed when the board can no longer be reached over USB-C at all, for example because the USB connector is broken. The firmware then goes to the ESP32 through the radar connector **CN5** (JST SH, 4-pin: 5V · GND · TX · RX). Keep the mains switched off.

**You need:** a USB-UART adapter with **3.3 V logic**, a cable from JST SH (4-pin) to the adapter and [esptool](https://docs.espressif.com/projects/esptool/) (`pip install esptool`).

1. **Unplug the radar**, otherwise it disturbs the transfer.
2. Connect the adapter. CN5 is labelled from the radar's point of view and the adapter takes its place: **TX to TX, RX to RX, GND to GND**. **Do not connect 5V.**
3. Power the board: over USB-C (this also works if only the data lines are broken) or with 12 V from a bench supply.
4. Hold **BOOT**, briefly press **RESET**, release **BOOT**.
5. Download the matching `ventosync-v2-….factory.bin` from the [latest release](https://github.com/thomasengeroff-dotcom/VentoSync/releases/latest) and write it (adjust the port, e.g. `/dev/ttyUSB0` on Linux):

   ```bash
   esptool --chip esp32c6 --port COM5 write-flash 0x0 ventosync-v2-nosensor.factory.bin
   ```

6. Press **RESET**, unplug the adapter and plug the radar back in.

### With your own build

1. **Prepare Firmware**: Compile the firmware with your own Wi-Fi settings (using `secrets.yaml`, template `secrets_example.yaml`). Since 0.10.43 it also needs `espnow_key` — the same room key on every device of a room (see *ESP-NOW Security* below).
2. **Initial Flash**: Flash the ESP32-C6 initially via USB with the VentoSync firmware using the ESPHome dashboard or ESPHome CLI command (example: full variant for PCB v1.0 — use the YAML file that matches your board and sensors):

   ```bash
   esphome run ventosync.yaml --device /dev/ttyACM0
   ```

3. **Initial Provisioning (Captive Portal)**:
   VentoSync firmware binary releases on GitHub are "secret-free" and do not contain any hardcoded Wi-Fi credentials. When performing an OTA update using these official release binaries, or if your device loses its Wi-Fi connection, follow these steps to restore connectivity:
   1. Search for the Wi-Fi network **"ventosync Hotspot"** on your smartphone or PC.
   2. Connect to it using the password `ventosync` (release firmware; in your own build it is the value of `appw` in `secrets.yaml`).
   3. A Captive Portal window should automatically open (if not, browse to `192.168.4.1`).
   4. Select your home Wi-Fi network from the list and enter your password.
   **Done!** ESPHome has now permanently saved your credentials to the ESP32's internal non-volatile storage (NVS). **All future OTA updates will automatically use these stored credentials and connect seamlessly.**
4. **Network Configuration**: Locate the device in your router and assign a **static IP address** to ensure reliable communication.

---

## 🔄 OTA Updates & Home Assistant Integration

1. **Home Assistant Integration**: Add the device to Home Assistant under the ESPHome integration (it should be automatically discovered immediately).
2. **Configure Device Settings**: Once integrated, adjust the following parameters in the Home Assistant UI or the local Dashboard:
   - **Device ID** (Unique number for this device)
   - **Room ID** (Devices with the same Room ID will synchronize)
   - **Floor ID** (use 1 or higher for all three IDs — with a 0 the device does not take over its IDs after a restart)
   - **Device name** (`Gerätename`, optional, e.g. "VentoSync - DG Büro" — the web dashboards of all devices in the room show it; the device cannot read the name from HA's device registry, so enter it here)
3. **Alternative - Web Dashboard**: If you don't use Home Assistant, you can configure all settings except the LED brightness — including floor, room and device ID, the phase and the device name — via the local web dashboard at `http://<device-ip>/`. Since 0.10.56 a **setup wizard** opens there on a device that was never set up: floor and room, device ID (checked against the IDs already used in the room) and phase (with a suggestion), then — grouped and explained — the operating mode, the Smart-Automatik basics, Klima-Koordination, NOx-Stoßlüftung (SGP41 board only), vacation preset and child lock (since 0.10.58). **RAUMWEIT** marks values that come from the room's Master, an orange **PRÜFEN** the ones that apply to this device only. It can be reopened under *Gerätekonfiguration → Einrichtungs-Assistent*.
4. **Enjoy**: Sit back and enjoy your smart HRV system!
5. **OTA Updates**:
   Example of Update process in Home Assistant:
   ![OTA Update in Home Assistant](../screenshots/OTA-Update.png)

### 🔐 OTA Security & API Key

Since 1.2.0 the firmware contains **no API key**. Home Assistant generates one per device on the first connection and the device stores it; from then on the connection is encrypted and only this Home Assistant gets in. You are never asked for a key.

- **Updating from ≤ 1.1.x:** install 1.2.0 with the **update entity in Home Assistant** (the old firmware rejects uploads without its key). Afterwards the device shows up under *Settings → Devices & services* with a request to **confirm once that the encryption key was removed**; Home Assistant then sets a new one by itself. Entities, history and automations stay as they are. Until you confirm, the device is *unavailable* in Home Assistant; the ventilation itself keeps running.
- **Without Home Assistant:** the web dashboard shows new versions under *Gerät & System* and installs them (*Update installieren*).
- **Home Assistant lost, no backup?** *Gerätekonfiguration → Home-Assistant-Schlüssel zurücksetzen* in the web dashboard deletes the stored key; the next Home Assistant that connects sets a new one.
- **⚠️ The LAN is the trust boundary:** until Home Assistant connects for the first time, any Home Assistant in the network can take the device over. Direct uploads (`esphome run`, `upload_all.sh`) are accepted without a key, because ESPHome cannot make encryption mandatory for a key it does not know at build time. The endpoint `http://<device-ip>/update` stays closed (the captive portal keeps its upload page while the fallback hotspot is active).
- **Own build with a fixed key:** put `key: !secret api_encryption_key` below `api: encryption:` in `packages/base/esp32c6_common.yaml` and `encryption:` below `ota: - platform: esphome`; uploads are then only accepted with this key. Do not install GitHub releases on such a device, they remove the key.
- **Compressed uploads** (since 0.10.50, ESPHome 2026.10): direct uploads are compressed automatically when both sides support it.

### 🌐 Web Dashboard Access (no login by default)

The web dashboard (`http://<device-ip>/`) has **no login**: anyone in the same network can read the values and change the mode, fan level and room-wide settings. The LAN is the trust boundary, as for the API (see above). Room-wide values received from another device are only taken over inside the HA slider ranges (all room-wide numbers since 1.1.6).

- **Enable a login** in your own build: uncomment the `auth:` block under `web_server:` in `packages/base/esp32c6_common.yaml` and add `webuser` / `webpw` to `secrets.yaml`. It protects the dashboard and all its endpoints (`/`, `/ui`, `/state`, `/stream`, `/history`, `/log`, `/meta`, `/set`). The release binaries keep it off, because they are built without secrets.
- **Flood protection** (since 0.10.42): the dashboard queues at most 16 pending changes; further `/set` requests get HTTP 503 until the queue is drained (every 100 ms), and values longer than 64 bytes are rejected.
- **No cross-site changes** (since 0.10.48): `/set` only accepts `POST` with the header `X-VentoSync` from the device's own page; requests with a foreign `Origin` get HTTP 403. Another web page opened in the same network can no longer switch the ventilation through a hidden link or form.

### 📡 ESP-NOW Security (authenticated, not encrypted)

Since 0.10.43 (protocol v13) every ESP-NOW frame between the devices of a room is **authenticated** with a room key (HMAC-SHA256, replay protection): devices without the key can no longer switch the mode or change levels and settings. The frames are **not encrypted** — anyone within radio range can still read the values.

- **Own room key** (since 1.2.0): enter it in the setup wizard or under *Gerätekonfiguration → Raumschlüssel* in the web dashboard (12–32 characters, *Erzeugen* creates one). It must be identical on all devices of a room; devices with another key ignore each other. It is stored on the device, survives updates and is never shown again, so write it down.
- **Without an own key** the default compiled into the firmware applies (`espnow_key` in `secrets.yaml`, 16–128 characters; releases: repository secret `ESPNOW_KEY`). In the public release binaries it is the same for everyone and extractable, so a neighbour's VentoSync with the same floor and room ID would join your room. Existing rooms keep working without any change.

Details: [ESP-NOW Communication → Security](en_esp-now-communication.md).

---

## 🌡️ Calibration of NTC Sensors

The configuration is optimized for the **[ENTC-EI-10K9777-02](https://www.reichelt.de/de/de/shop/produkt/thermistor_ntc_-40_bis_125_c-350474)** NTC thermistor (10 kΩ, B25/85 = 3976 K). If you use other sensors, you must adapt the `b_constant` and `reference_resistance` values in the YAML code accordingly.
