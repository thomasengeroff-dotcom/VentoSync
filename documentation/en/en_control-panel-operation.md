# 🖥️ On-Device Control Panel Operation (VentoMaxx V-WRG-1)

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_control-panel-operation.md)


To ensure an optimal user experience, VentoSync retains and enhances the original control panel of the VentoMaxx V-WRG-1 ventilation units (14-Pin FFC interface; LEDs via PCA9685, buttons via MCP23017 on PCB v1.0 or native GPIOs on PCB v2.0). The buttons are labelled "ON/OFF" (Power), "Progr." (Mode) and with a wedge symbol (Level).

<p align="center">
  <img src="../../images/Ventomax%20V-WRG-1/PXL_20260128_232625674.jpg" alt="VentoSync Control Panel in Housing" width="500" />
</p>

---

## 🔘 Button Assignment & Functions

The control panel features 3 tactile buttons:

| Button | Function | Operation / Action |
| :--- | :--- | :--- |
| **Power (I/O)** | Room On / Off | • **Press (< 10s)**: Toggles between `Aus` and the last active mode — **room-wide** (OFF stops the fans at 50% PWM; the devices stay online in Sensor Monitoring mode).<br>• **Very long press (> 10s, up to 60s)**: Reboots the ESP32 microcontroller on release (the mode is kept). |
| **Mode (M)** | Operating Mode | • **Short press (< 0.35s)**: Cycles through programs: **Auto → Heat Recovery → Ventilation → Boost Ventilation → Off → Auto...**<br>• **Hold for about 5s**: Toggles the [child lock](en_child-lock-implementation.md) (the mode is not changed). Presses in between have no effect. |
| **Level (+)** | Fan Intensity | • **Short press (< 0.75s)**: One level up (1 → 10 → 1).<br>• **Hold (from 0.75s)**: Automatically cycles up and down through all levels (2 levels/sec) until released.<br>• **In Smart Automatic**: the chosen level overrides the automatic room-wide for the configured time (**default 60 minutes**, 30–300 min) (`LED_WRG` pulses fast); a mode change ends the override early. |

---

## 🔆 Status LEDs & Visual Feedback

The panel features 9 green LEDs providing real-time system state feedback:

| LED | Quantity | Position | Behavior |
| :--- | :---: | :--- | :--- |
| **Power** | 🟢 1x | Below the ON/OFF button | Bright after an interaction. Dims to 10% brightness after the 30s inactivity timeout. |
| **Master** | 🟢 1x | Far right (labelled "Master") | Lights up solid (dimmed) on the Master Device (Device ID = 1). Signals diagnostic error states via pulse blink patterns (see below). |
| **Mode L** (`LED_WRG`) | 🟢 1x | Left | **Pulses slowly** in Smart Automatic mode, **fast** during a level override. Stays permanently ON for Heat Recovery and Ventilation. |
| **Mode R** (`LED_VEN`) | 🟢 1x | Right | Permanently ON for Boost Ventilation and Ventilation. |
| **Intensity (1–5)** | 🟢 5x | Bar | Displays current fan speed level 1–10 using dim (20 %, odd level) and full (100 %, even level) LED brightness. |

---

### 📊 Mode LED Matrix

| Mode | `LED_WRG` (left) | `LED_VEN` (right) |
| :--- | :---: | :---: |
| **Smart Automatic (Default)** | 🟢 (pulses slowly) | ⚫ |
| **Smart Automatic, level overridden** | 🟢 (pulses fast) | ⚫ |
| **Heat Recovery (Eco)** | 🟢 (solid) | ⚫ |
| **Boost Ventilation** | ⚫ | 🟢 (solid) |
| **Ventilation (Summer Cross-Vent)** | 🟢 (solid) | 🟢 (solid) |
| **Off / Standby** | ⚫ | ⚫ |

---

### 📶 Intensity LED Fill Bar (10 Levels via 5 LEDs)

Each LED represents 2 speed levels (20% brightness for the odd level, 100% brightness for the even level), providing a clean volume-bar style visual:

* **Level 1**:  ◖ ◯ ◯ ◯ ◯  *(LED 1 @ 20%)*
* **Level 2**:  ⬤ ◯ ◯ ◯ ◯  *(LED 1 @ 100%)*
* **Level 3**:  ⬤ ◖ ◯ ◯ ◯  *(LED 2 starts @ 20%)*
* **Level 4**:  ⬤ ⬤ ◯ ◯ ◯  *(LED 2 @ 100%)*
* **Level 5**:  ⬤ ⬤ ◖ ◯ ◯  *(LED 3 starts @ 20%)*
* **Level 6**:  ⬤ ⬤ ⬤ ◯ ◯  *(LED 3 @ 100%)*
* **Level 7**:  ⬤ ⬤ ⬤ ◖ ◯  *(LED 4 starts @ 20%)*
* **Level 8**:  ⬤ ⬤ ⬤ ⬤ ◯  *(LED 4 @ 100%)*
* **Level 9**:  ⬤ ⬤ ⬤ ⬤ ◖  *(LED 5 starts @ 20%)*
* **Level 10**: ⬤ ⬤ ⬤ ⬤ ⬤  *(LED 5 @ 100%)*

---

## 🚨 Diagnostic Blink Codes (Master LED)

When a malfunction or special operational state occurs, the **Master LED** pulses a specific blink code (repeating with a pause):

| Pattern | Meaning / Error | Description & System Action |
| :--- | :--- | :--- |
| **1x Blink** | Sensor or Fan Failure | *(since 1.6.0)* The CO2, VOC or temperature / humidity sensor has delivered no values for at least 5 min, or the AxiRev 126 stands still or is too slow. Blinks dimmed (10 %) for one hour, then only while the panel is awake after a key press. |
| **2x Blinks** | Peer Sync Lost | Synchronization lost with peer devices in the room group (> 3 minutes without an answer, or two `Sync Intervall` periods without ESP-NOW packets). *(Active when peer monitoring is enabled.)* |
| **3x Blinks** | Wi-Fi Disconnected | Connection to the local Wi-Fi router lost (> 30 seconds continuous disconnect to suppress roaming drops). |
| **4x Blinks** | Overheat Warning | Housing internal temperature is critical (from 50°C). Check air paths; at 60°C the fan stops for at least 60 minutes. |
| **Slow Pulse** *(1s ON, 2s OFF)* | Window Guard Active | Room windows are open. Fans are paused; the pulse starts 5 seconds after the lock engages and turns off 30 seconds later to prevent night light pollution. Since 1.6.0 it is very dim (3 %, full brightness before). |

If several states occur at once, the order since 1.6.0 is 4x (overheating), 1x (sensor / fan), 2x (partner unit), 3x (Wi-Fi), window open.

---

## ✨ Group Synchronization & Auto-Dimming

* **Real-time Peer Wake-Up**: When a user changes the mode or speed level on any unit in the room, all partner units in the group wake up their displays immediately and show the updated status for 30 seconds.
* **30s Auto-Dimming**: To prevent light pollution in living spaces and bedrooms, the Mode and Intensity LEDs smoothly fade out 30 seconds after the last interaction (`ui_timeout_script` in `packages/ui/ui_controls.yaml`). The **Power LED** stays dimmed at 10% to indicate operational readiness; the **Master LED** is not affected by the timeout.
* **Instant Reactivation**: Every effective button press immediately reactivates the status LEDs (in `Off` the Level button has no effect).
* **Persistent Diagnostic Feedback**: The **Master LED continues to signal error states and diagnostic blink codes** (e.g. Wi-Fi loss, peer sync lost, overheat warning), even while other LEDs are in the dimmed/timeout state.

> 📘 A compact guide for residents (buttons, LEDs, error codes, troubleshooting) is available in the **[📄 On-Device User Guide](en_device-user-guide.md)**.
