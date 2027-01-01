# 🌬️ VentoSync

**Smart control for decentralized ventilation units of the VentoMaxx V-WRG series: swap the circuit board, keep the original housing, fan and control panel.**

**A lot of technology, simple to use:** a wizard explains every function in plain words and pictures. You only set what you need.

[![Sprache: DE](https://img.shields.io/badge/Sprache-DE-red.svg)](Readme_de.md)
[![Build Status](https://github.com/thomasengeroff-dotcom/VentoSync/actions/workflows/build.yaml/badge.svg)](https://github.com/thomasengeroff-dotcom/VentoSync/actions/workflows/build.yaml)
[![GitHub Release](https://img.shields.io/github/v/release/thomasengeroff-dotcom/VentoSync?color=blue&logo=github)](https://github.com/thomasengeroff-dotcom/VentoSync/releases)
[![ESPHome](https://img.shields.io/badge/ESPHome-Compatible-blue?logo=esphome)](https://esphome.io/)
[![Home Assistant](https://img.shields.io/badge/Home%20Assistant-Integration-green?logo=home-assistant)](https://www.home-assistant.io/)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

[Does it fit?](#does-it-fit-my-ventilation) · [Simple to use](#many-functions-simple-to-use) · [Features](#what-can-ventosync-do) · [Sensors](#which-sensor-for-which-room) · [Get started](#getting-started) · [FAQ](#frequently-asked-questions) · [All guides](#all-guides)

<p align="center">
  <a href="documentation/video/VentoSync-Explainer.mp4"><img src="documentation/video/VentoSync-Explainer.jpg" width="48%" alt="Play the explainer video: VentoSync in just over two minutes" /></a>
  <a href="documentation/video/VentoSync-Explainer-Extended.mp4"><img src="documentation/video/VentoSync-Explainer-Extended.jpg" width="48%" alt="Play the extended explainer video: all main functions and the sensor boards in just over five minutes" /></a>
</p>
<p align="center">
  <em>▶️ <a href="documentation/video/VentoSync-Explainer.mp4">Explainer video</a>: VentoSync in just over two minutes (left) · <a href="documentation/video/VentoSync-Explainer-Extended.mp4">Extended explainer video</a>: all main functions and the two sensor boards in just over five minutes (right). The screens are shown in English for the videos, the device interface itself is in German.</em>
</p>

<p align="center">
  <img src="EasyEDA-Pro/PCB%20mounting/Ventomaxx-WRG-mit-VentoSync-PCB.jpg" width="48%" alt="VentoSync PCB in VentoMaxx V-WRG housing" />
  <img src="EasyEDA-Pro/PCB%20mounting/Ventomaxx-WRG-mit-VentoSync-PCB_Radarsensor.jpg" width="48%" alt="VentoSync PCB with mmWave radar sensor in VentoMaxx V-WRG housing" />
</p>
<p align="center">
  <em>The VentoSync board in the original V-WRG housing: standard setup with external antenna (left) and with the optional radar sensor, which sits invisibly behind the front cover (right).</em>
</p>

## What is VentoSync?

VentoSync replaces the control unit of VentoMaxx V-WRG heat recovery ventilation (HRV) units with a custom circuit board based on the ESP32-C6 and open-source firmware built on [ESPHome](https://esphome.io/). The ventilation then follows the actual air quality, the units of a room coordinate by radio, and you control everything on the unit, in the browser or in Home Assistant.

> ⚠️ **VentoSync is an independent community project and NOT affiliated with VentoMaxx GmbH.**

## Many functions, simple to use

Good ventilation is complicated: CO2, humidity, heat recovery, quiet nights, summer heat. **Using it is not.** VentoSync regulates itself out of the box, and if you want more, the **comfort wizard** in the browser leads you through all extended settings:

- **One function per step**, explained in one sentence and then in a little more detail, without jargon.
- **A picture shows the effect** and follows at once when you move a slider.
- **Sensible defaults everywhere.** Skip whatever you do not care about.

<p align="center">
  <a href="documentation/en/en_comfort-wizard.md"><img src="documentation/screenshots/comfort-wizard-levels.png" alt="Comfort wizard: fan levels of the automatic mode" width="32%" /></a>
  <a href="documentation/en/en_comfort-wizard.md"><img src="documentation/screenshots/comfort-wizard-night.png" alt="Comfort wizard: night mode over the day" width="32%" /></a>
  <a href="documentation/en/en_comfort-wizard.md"><img src="documentation/screenshots/comfort-wizard-summer.png" alt="Comfort wizard: summer cooling as a flow chart" width="32%" /></a>
</p>
<p align="center">
  <em>Three of the 15 functions: fan levels (left), night mode (middle) and summer cooling (right). The user interface is in German.</em>
</p>

👉 Pictures of all screens: **[Comfort wizard](documentation/en/en_comfort-wizard.md)**

## Does it fit my ventilation?

| Your ventilation | Does VentoSync fit? |
| :--- | :--- |
| **VentoMaxx V-WRG** | ✅ Yes. Board and firmware were developed for it; the board fits the housing and uses the existing mounting points. |
| **VentoMaxx ZR-WRG** | ❌ No. This series uses a central control unit; an adaptation would be possible but is currently not implemented. |
| **Other decentralized units** with a reversible 12 V fan (3-pin or 4-pin PWM) | ⚠️ In principle yes, but board dimensions and control panel need to be adapted. |

**You need:** one VentoSync board per ventilation unit, Wi-Fi for the setup, the dashboard and Home Assistant, and a **qualified electrician** for the installation (230 V). A sensor board, a radar sensor and Home Assistant are optional. The user interface (dashboard, Home Assistant entities) is in German for now.

### Alternative fan: ebm-papst AxiRev 126

The original fan can stay. But the **ebm-papst AxiRev 126** is the clearly better and more modern fan:

- **Almost the same in both directions:** thanks to its nearly symmetrical blades, the fan curves for supply and exhaust air are almost identical (130 and 135 m³/h in free air).
- **More pleasant in the room:** the change of direction is less noticeable. According to the [manufacturer](https://mag.ebmpapst.com/en/industries/refrigeration-ventilation/reversible-axial-fan-axirev-brings-new-wind-for-decentralized-residential-ventilation_16243/) it is up to 5 dB(A) quieter than its predecessor.
- **More air performance:** it has more reserve than its predecessor. VentoSync limits it to about the airflow of the original to keep it quiet.
- **Measured speed** through a tacho signal.

It is round and does not fit the existing screw holes, so there is a 3D-printed adapter for it.

<p align="center">
  <img src="3D-Print/AxiRev126-Adapter/views/montiert.png" width="24%" alt="AxiRev 126 in the 3D-printed adapter on the shell of the ceramic core" />
  <img src="3D-Print/AxiRev126-Adapter/views/explosion.png" width="40%" alt="Retainer with four screws, AxiRev 126 and base pulled apart" />
  <img src="3D-Print/AxiRev126-Adapter/views/zusammenbau.png" width="34%" alt="CAD view of the assembled adapter" />
</p>
<p align="center">
  <em>Version 6 of the adapter as a CAD rendering: assembled (left), exploded (middle) and as a CAD view (right).</em>
</p>

👉 Print files, dimensions and assembly: **[AxiRev 126 adapter](documentation/en/en_axirev126-adapter.md)**

## What can VentoSync do?

- 🤖 **Ventilates on demand:** the smart automatic mode (`Smart-Automatik`) follows CO2 or VOC and humidity. The whole room follows the highest demand, including units without a sensor of their own.
- 💧 **Keeps moisture out:** before dehumidifying it checks whether the outdoor air really is drier (absolute humidity).
- 🔥 **Recovers heat:** the fan reverses every 50 to 70 seconds, with up to 85 % heat recovery (manufacturer figure). The actual efficiency is calculated continuously.
- 📡 **Units find each other:** all units of a room run in sync by radio (ESP-NOW), without a control cable, central unit or Wi-Fi router in between.
- 📊 **Built-in web dashboard:** live animated air flow, 24 h history with Excel download, event log, settings ([transferable](documentation/en/en_local-web-dashboard.md#-transferring-the-settings-1110) to other devices) and updates in the browser, no app and no smart home server required.
- 🏠 **Home Assistant:** discovered automatically, and shows what the ventilation is doing and why. [MQTT](documentation/en/en_mqtt-integration.md) is optional, a [Bluetooth proxy](documentation/en/en_bluetooth-proxy.md) is experimental.
- 🪟 **Thinks ahead:** [window guard](documentation/en/en_window-guard-ha-setup.md), [coordination with the air conditioner](documentation/en/en_smart-climate-control.md), summer night cooling, [vacation mode](documentation/en/en_vacation-mode-ha-setup.md), [filter change alarm](documentation/en/en_filter-change-alarm-ha-setup.md) and child lock.
- 🌙 **Quiet and economical:** 10 finely graded fan levels, gentle direction changes, LEDs that dim by themselves at night. Measured at about 2.7 to 6 W per unit, roughly €7 to €8.50 of electricity per year in automatic mode (€0.30/kWh).

👉 Everything at length: **[Features in Detail](documentation/en/en_features-in-detail.md)**

### Compared with the original control

| | VentoMaxx (original) | VentoSync |
| :--- | :--- | :--- |
| Operating modes | 3 | 5, incl. smart automatic |
| Fan levels | 5 | 10 |
| Air quality | fixed humidity thresholds, optional VOC | CO2 or VOC / NOx per room, humidity with outdoor-air check |
| Coordination of the units | over the power line | by radio (ESP-NOW) |
| Setup | DIP switches on the board | wizards in the browser, for the setup and for all [comfort functions](documentation/en/en_comfort-wizard.md) |
| Smart home and dashboard | ❌ | ✅ |
| Updates | unit must be sent in | over Wi-Fi (OTA) |
| Frost protection | by reversing the airflow, down to −20 °C according to the manufacturer | same principle, plus [frost protection](documentation/en/en_comfort-and-safety-features.md#️-frost-protection) for cross and boost ventilation |
| License | proprietary | open source (GPL v3) |

👉 Point by point: **[Feature comparison with VentoMaxx](documentation/en/en_ventomaxx-comparison.md)**

### What it looks like

<p align="center">
  <img src="documentation/screenshots/dashboard-room-view.png" alt="Web dashboard: section through the room with two units, animated air flow and key figures" width="97%" />
</p>
<p align="center">
  <img src="documentation/screenshots/dashboard-phone.png" alt="Web dashboard on a phone" width="22%" />
  <img src="documentation/screenshots/wrg-dashboard2.png" alt="Web dashboard: devices in the room, event log and 24 h history with Excel download" width="42%" />
  <img src="documentation/screenshots/setup-wizard-1-room.png" alt="Setup wizard: assigning the room" width="32%" />
</p>
<p align="center">
  <em>The web dashboard of every unit shows in an animation how the air currently flows through the room (top). Below: on a phone (left), devices, event log and 24 h history (middle), and the setup wizard (right).</em>
</p>

The original control panel with 3 buttons and 9 LEDs keeps working:

![Control panel on the ventilation unit](images/Ventomax%20V-WRG-1/PXL_20260128_232625674.jpg)

### The five operating modes

| Mode | What happens? |
| :--- | :--- |
| 🤖 **Smart automatic** – `Smart-Automatik` *(default)* | Regulates itself by CO2 or VOC, humidity and outdoor air, normally with heat recovery. |
| ❄️ **Heat recovery** – `Wärmerückgewinnung` | Alternates continuously between supply and extract air, you choose the level. |
| 🌬️ **Cross-ventilation** – `Durchlüften` | Constant airflow in one direction, e.g. for cool summer nights, with a timer or continuous. |
| 💨 **Boost ventilation** – `Stoßlüftung` | 15 minutes of strong ventilation, then a 105-minute pause. |
| ⭕ **Off** – `Aus` | The fans of the room stop, sensors and dashboard keep running. |

👉 Buttons, LEDs and all settings: **[User guide for residents](documentation/en/en_device-user-guide.md)** · **[Operation & Settings](documentation/en/en_control-and-settings.md)**

## Which sensor for which room?

VentoSync also works without any sensors. For air-quality control, each room gets the board that matches its air. One unit with a sensor board per room is enough.

| Sensor | Measures | Ideal for |
| :--- | :--- | :--- |
| **SCD43 board** | real CO2, temperature, humidity | living room, bedroom, children's room, home office |
| **SGP41 + SHT45 board** | VOC, NOx (combustion gases), temperature, humidity | kitchen, bathroom, rooms with a fireplace or stove |
| **HLK-LD2450 radar** *(optional)* | presence | rooms where the level should adapt to presence. Ready-made firmware currently exists for PCB v1.0 only. |

<p align="center">
  <img src="EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43.jpg" width="48%" alt="Assembled VentoSync PCB v2.0 with Traco power supply, ESP32-C6 module and SCD43 sensor board" />
  <img src="EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43-Detail.jpg" width="48%" alt="SCD43 sensor board soldered into header H2 of the VentoSync PCB v2.0" />
</p>
<p align="center">
  <em>The current PCB v2.0 with Traco power supply, ESP32-C6 and USB-C (left) and the soldered-in SCD43 sensor board (right).</em>
</p>

👉 Design, connectors and help with choosing: **[Circuit Board & Sensor Boards](documentation/en/en_pcb-and-sensor-boards.md)**

## Getting started

> [!CAUTION]
> **DANGER TO LIFE (230 V mains voltage):** installation and electrical connection **MUST only be performed by a qualified electrician**. Before opening the housing, switch off the circuit breaker and verify that the system is de-energized.

1. **The board.** My PCB is a private prototype and is currently **not for sale**. You can tell me about your **[interest in the PCB](https://github.com/thomasengeroff-dotcom/VentoSync/issues/new?template=pcb_interest.yml)** on GitHub (public, not an order). Whether the production files of the board will be published is not decided yet; layout PDF and bill of materials of PCB v1.0 are in [`EasyEDA-Pro/`](EasyEDA-Pro/).
2. **Install the firmware.** With the mains switched off, connect the board to a computer by USB-C, open the **[VentoSync web installer](https://thomasengeroff-dotcom.github.io/VentoSync/install/)** in Chrome or Edge, choose board and sensors and enter your Wi-Fi. Nothing to compile.
3. **Have it installed.** The electrician fits the board into the original housing and connects fan, control panel and mains.
4. **Set it up.** Open `http://<device-ip>/` in the browser. The setup wizard guides you through room, device ID, direction and automatic mode. Afterwards the [comfort wizard](documentation/en/en_comfort-wizard.md) explains all other functions.
5. **Optional: Home Assistant.** The unit is discovered automatically, there is no key to type in.

<p align="center">
  <img src="documentation/screenshots/web-installer-page-en.png" alt="Web installer: choosing board and sensors" width="32%" />
  <img src="documentation/screenshots/web-installer-dialog-4-wifi.png" alt="Installation dialog: choosing the Wi-Fi and entering the password" width="32%" />
  <img src="documentation/screenshots/web-installer-dialog-5-connected.png" alt="Installation dialog: the unit is connected to the Wi-Fi" width="32%" />
</p>
<p align="center">
  <em>Installing the firmware in the browser: choose board and sensors, enter your Wi-Fi, open the dashboard with “Visit Device”. <a href="documentation/en/en_installation-and-setup.md#install-in-the-browser-recommended">All steps with pictures</a></em>
</p>

👉 Step by step, with wiring, updates and security: **[Installation & Setup](documentation/en/en_installation-and-setup.md)**

## Frequently asked questions

<details>
<summary><strong>Do I need Home Assistant?</strong></summary>

No. The web dashboard covers the CO2/VOC automatic, all manual modes, updates and all settings except the LED brightness. Only functions that need data from Home Assistant stay inactive without it: humidity control (outdoor humidity), summer cooling, window guard, Smart Climate Control and the vacation mode trigger.

</details>

<details>
<summary><strong>What happens if the Wi-Fi or router fails?</strong></summary>

The ventilation keeps running. The units of a room talk directly to each other, and the control panel works independently of the Wi-Fi. Each unit reconnects by itself as soon as the Wi-Fi is back. Only Home Assistant, the web dashboard and updates are unavailable in the meantime. (Versions 1.1.5 to 1.2.1 restart about every 5 minutes during an outage; fixed in 1.2.2.) [More about ESP-NOW](documentation/en/en_esp-now-communication.md)

</details>

<details>
<summary><strong>Do I have to convert all units?</strong></summary>

VentoSync units only coordinate with other VentoSync units, because the original communicates over the power line and VentoSync by radio. It is therefore best to convert all units of a room together. Converting one room after the other is fine.

</details>

<details>
<summary><strong>Which fans are supported?</strong></summary>

The original ebm-papst 4412 F/2 GLL and the ebm-papst AxiRev 126, for which there is a [3D-printed adapter](documentation/en/en_axirev126-adapter.md). Select the installed fan in the settings under *Lüftertyp*.

</details>

<details>
<summary><strong>How secure is it on my network?</strong></summary>

The connection to Home Assistant is encrypted and the radio commands between the units are authenticated. The web dashboard has no login by default: anyone on your network can operate it. You should also set your own room key, because the default key in the firmware is public. [Details](documentation/en/en_installation-and-setup.md#-ota-security--api-key)

</details>

<details>
<summary><strong>Can I customize the firmware?</strong></summary>

Yes, it is open source and based on ESPHome. [Building the Firmware & Development](documentation/en/en_build-from-source.md)

</details>

<details>
<summary><strong>Will I lose my warranty?</strong></summary>

The conversion may void the warranty of the ventilation unit, see the [legal disclaimer](#legal-disclaimer).

</details>

## All guides

**Install and set up**

| Guide | Content |
| :--- | :--- |
| 🧭 [Start page for new users](https://thomasengeroff-dotcom.github.io/VentoSync/) | Six guided steps with room planner, board explorer and videos (German) |
| 📕 [Quick guide (PDF, German)](documentation/manual/VentoSync-Kurzanleitung.pdf) | Wiring, mounting and commissioning of PCB v2.0, illustrated, for printing (draft) |
| [Installation & Setup](documentation/en/en_installation-and-setup.md) | Mounting, fan connection, web installer, Wi-Fi, updates, security |
| [Dynamic Device Configuration](documentation/en/en_dynamic-configuration.md) | Floor, room, device ID and phase, with an example house |
| [Circuit Board & Sensor Boards](documentation/en/en_pcb-and-sensor-boards.md) | PCB v2.0 / v1.0, connectors, sensor choice per room |
| [Hardware, BOM & Wiring](documentation/en/en_hardware-and-wiring.md) | Bill of materials, pin assignment, fan types, schematics |
| [AxiRev 126 Adapter](documentation/en/en_axirev126-adapter.md) | 3D-printed adapter for the alternative fan |

**Operate and understand**

| Guide | Content |
| :--- | :--- |
| 📕 [User manual (PDF, German)](documentation/manual/VentoSync-Benutzerhandbuch.pdf) | All functions in one document, for PCB v2.0 (draft) |
| [User guide for residents](documentation/en/en_device-user-guide.md) | Buttons, LEDs and error codes without prior knowledge |
| [Control Panel Operation](documentation/en/en_control-panel-operation.md) | LED logic and button functions in detail |
| [Operation & Settings](documentation/en/en_control-and-settings.md) | Modes, controls in Home Assistant, fan levels with PWM and speed |
| [Local Web Dashboard](documentation/en/en_local-web-dashboard.md) | Dashboard and setup wizard |
| [Comfort Wizard](documentation/en/en_comfort-wizard.md) | All extended settings simply explained, with pictures of every screen |
| [Features in Detail](documentation/en/en_features-in-detail.md) | Every feature at length, power consumption, motivation |
| [Operating Modes & Logic](documentation/en/en_operating-modes.md) | How the modes run, with timing examples |
| [Comfort & Safety Features](documentation/en/en_comfort-and-safety-features.md) | Soft start, child lock, vacation mode |
| [Child Lock](documentation/en/en_child-lock-implementation.md) | Implementation and behaviour of the button lock |
| [Feature comparison with VentoMaxx](documentation/en/en_ventomaxx-comparison.md) | Original and VentoSync point by point |

**Home Assistant and other systems**

| Guide | Content |
| :--- | :--- |
| [Home Assistant documentation](documentation/ha-docs/docs/intro.md) *(German)* | Entities, actions, events, example automations |
| [All entities](documentation/en/en_home-assistant-entities.md) | Reference list with IDs and ranges |
| [Home Assistant dashboard](documentation/en/en_ha-lovelace-dashboard.md) | Ready-made dashboard template |
| [Window Guard](documentation/en/en_window-guard-ha-setup.md) · [Vacation Mode](documentation/en/en_vacation-mode-ha-setup.md) · [Filter Change Alarm](documentation/en/en_filter-change-alarm-ha-setup.md) | Setup in Home Assistant |
| [Smart Climate Control](documentation/en/en_smart-climate-control.md) | Working together with the air conditioner |
| [MQTT](documentation/en/en_mqtt-integration.md) · [Bluetooth Proxy](documentation/en/en_bluetooth-proxy.md) | Node-RED, openHAB, ioBroker; BLE devices (experimental) |

**Technology and development**

| Guide | Content |
| :--- | :--- |
| [Smart automatic logic](documentation/en/en_smart-automatic-logic.md) | Regulation, CO2 intensive ventilation, NOx boost, Automatik-Status |
| [CO2 control](documentation/en/en_co2-control.md) · [Humidity management](documentation/en/en_humidity-management.md) | PID controllers, absolute humidity, outdoor sensor |
| [Heat Recovery & Efficiency](documentation/en/en_heat-recovery-and-efficiency.md) | Physics, formulas, NTC filters |
| [ESP-NOW Communication](documentation/en/en_esp-now-communication.md) | Radio protocol, room discovery, security |
| [Building the Firmware & Development](documentation/en/en_build-from-source.md) | ESPHome environment, variants, project structure, releases |
| [System architecture](documentation/en/en_system-architecture.md) · [Code architecture](documentation/en/en_code-architecture-and-maintainability.md) · [Architecture review](documentation/en/en_architecture-review.md) | Structure of system and code |
| [Roadmap](documentation/en/en_roadmap-and-future-enhancements.md) · [AI-powered ventilation](documentation/en/en_ai-powered-ventilation-control.md) | Planned features and ideas |
| [CHANGELOG](CHANGELOG.md) | All changes per version |

## About the project

Many years ago I installed ten VentoMaxx V-WRG units as part of a house renovation and was very satisfied with them, but the proprietary control and the missing smart home integration always bothered me. As there was no ready-made solution, I developed my own. It is meant to help everyone in the same situation. The full story is under [Motivation](documentation/en/en_features-in-detail.md#motivation).

> 🎉 **VentoSync 1.0 — ready for the whole house.** With version 1.0.0 (November 2026) the hardware is finished: the
> **PCB v2.0** runs in the VentoMaxx V-WRG together with the other units of its room, and the **SCD43 sensor board**
> measures CO2, temperature and humidity as planned. From here on, every ventilation unit in the house gets a VentoSync
> board — open hardware and open firmware instead of the proprietary control. What 1.0 includes:
> [Release notes](CHANGELOG.md).

VentoSync is actively maintained and continuously evolving with a focus on deeper sensor fusion, acoustic optimization, and next-generation smart automations: [Roadmap](documentation/en/en_roadmap-and-future-enhancements.md).

## Contributing & Security

Bug reports, measurements from real devices and pull requests are welcome — please use the issue forms and read [CONTRIBUTING.md](CONTRIBUTING.md) first. Report security issues privately as described in [SECURITY.md](SECURITY.md), never as a public issue.

## Safety Instructions

> [!CAUTION]
> **230V AC Mains Hazard:** While the VentoSync control logic and fan circuit operate in the safe low-voltage range (12V / 3.3V DC), the internal power supply connects directly to **230V AC mains electricity**.
>
> Always isolate and de-energize the circuit breaker before opening the unit housing. Installation and mains wiring **MUST strictly be carried out by a qualified electrician** in accordance with local safety standards and national electrical regulations.
>
> *Please review the specific installation warnings in the [PCB Mounting Section](documentation/en/en_installation-and-setup.md#-pcb-mounting--fan-wiring) and the [Hardware & Wiring Guide](documentation/en/en_hardware-and-wiring.md).*

## Legal Disclaimer

This project is an independent open-source development. It is **not** affiliated with, endorsed by, or associated with **VentoMaxx GmbH**. The use of the trade name "VentoMaxx" is for identification and compatibility description purposes only.

While every effort has been made to ensure the safety and functionality of this firmware and the corresponding PCB design, the end-user assumes all responsibility for installation, wiring, and usage. Modifying your ventilation unit may void your warranty and should only be performed by qualified individuals.

## Acknowledgements / Credits

A special thank you goes to **[patrickcollins12](https://github.com/patrickcollins12)** for his excellent project **[ESPHome Fan Controller](https://github.com/patrickcollins12/esphome-fan-controller)**. His implementation and explanations for using the [ESPHome PID Climate](https://esphome.io/components/climate/pid/) module for quiet, stepless PWM fan controls served as significant inspiration and basis for the CO2 and humidity automation in this project.

## License

This project is licensed under the [GNU General Public License v3.0 (GPLv3)](LICENSE).
Feel free to fork & improve!

---

**Made with ❤️ and ESPHome**
