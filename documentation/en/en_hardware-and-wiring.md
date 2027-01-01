# 🛠️ Hardware, Bill of Materials (BOM) & Wiring

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_hardware-and-wiring.md)


This document provides detailed specifications of the central hardware components, actuators, environmental sensors, control panel connection, pin assignments, and schematic architecture for VentoSync.

---

## 🛠️ Hardware & Bill of Materials (BOM)

### Central Unit

| Component | Description |
| :--- | :--- |
| **MCU** | **PCB v2.0:** ESP32-C6-MINI-1U-H4 module directly on the board. **PCB v1.0:** [Seeed Studio XIAO ESP32C6](https://wiki.seeedstudio.com/xiao_esp32c6_getting_started/) (both RISC-V, WiFi 6, Zigbee/Matter ready) |
| **Power** | TRACO POWER TMPS 10-112 (230VAC to 12VDC, 10W) <br>– **Premium Choice:** Certified according to **EN 60335-1** (household appliances) and **EN 62368-1** (IT/industry). The choice fell on this high-end module from Traco Power (Switzerland) because it offers maximum safety through its double insulation (**protection class II**) and high insulation voltage (4kV). Unlike inexpensive power supplies, it meets the strict EMC requirements of **Class B** without external filters and is designed for maintenance-free continuous operation (>10 years) in residential spaces. |
| **Mains fuse** | 5×20 mm fuse, **1.6 A slow-blow**, 250 V, in holder FH1. The "10 A" in the BOM is only the rating of the **holder** — do not fit a 10 A fuse. |
| **DC/DC** | Diodes Inc. AP63205 (12V->5V) & AP63203 (12V->3.3V) <br>– **Custom Development:** These two professional step-down converters (Buck Converters) were implemented directly on the PCB for high-efficiency energy conversion (up to 94% efficiency). They ensure an extremely stable power supply for MCU and sensors with minimal heat generation – a key factor for the long-term stability of the system in continuous operation. |

### Actuators & Sensors

| Component | Description | Documentation |
| :--- | :--- | :--- |
| **Fan** | The original VentoMaxx V-WRG units use the **EBM-PAPST 4412 F/2 GLL (VarioPro)** **3-Pin PWM** (without tachometer signal) fan. Alternatively, the more modern, fully reversible **ebm-papst AxiRev 126** (4-Pin PWM with tacho) can be used — select it with *Lüftertyp*, see [Fan types](#fan-types-lüftertyp). It is mounted with a 3D-printed adapter ([AxiRev 126 adapter](en_axirev126-adapter.md)). *Wiring shown below.* | [Fan Component](https://esphome.io/components/fan/speed.html) |
| **SCD43** | Sensirion CO2 sensor (Real CO2 400-5000ppm, Temp, Hum) via I²C. Plug-in sensor board for H2 (PCB v1 and v2). Firmware with the SCD43 board as the only climate sensor: `ventosync_scd43_only.yaml` (PCB v1) / `ventosync_v2_scd43_only.yaml` (PCB v2); `ventosync.yaml` additionally expects the LD2450 | [SCD4X Component](https://esphome.io/components/sensor/scd4x.html) |
| **SGP41 + SHT45** | Alternative plug-in sensor board for H2 (PCB v1 and v2, instead of the SCD43 board): Sensirion SGP41 VOC/NOx index + SHT45 temperature/humidity via I²C (0x59 / 0x44, **3.3 V only**). Firmware `ventosync_sgp41.yaml` (PCB v1) / `ventosync_v2_sgp41.yaml` (PCB v2) — the SHT45 provides room temperature/humidity, the VOC index is mapped to a CO2 equivalent for Smart-Automatik. | [SGP4x](https://esphome.io/components/sensor/sgp4x.html), [SHT4x](https://esphome.io/components/sensor/sht4x.html) |
| **BMP390** / **BMP388** | Bosch high-precision barometric pressure sensor via I²C — BMP390 on PCB v1, BMP388 on PCB v2 (pin- and driver-compatible, same address 0x76; the BMP390 was not available at JLCPCB) | [BMP3XX Component](https://esphome.io/components/sensor/bmp3xx.html) |
| **NTCs** | 2x NTC 10k (Supply Air/Exhaust Air) for efficiency measurement | [NTC Sensor](https://esphome.io/components/sensor/ntc.html) |
| **I/O Expander** | **MCP23017** (I2C) for the buttons of the VentoMaxx panel — PCB v1.0 only; on PCB v2.0 the buttons are connected directly to GPIOs | [MCP23017](https://esphome.io/components/mcp23017.html) |
| **LED Driver** | **PCA9685** (I2C) for dimmable LEDs in VentoMaxx panel | [PCA9685](https://esphome.io/components/output/pca9685.html) |

![Fan Connection](../../EasyEDA-Pro/PCB%20mounting/PCB-Anschluss-FAN2.jpg)
*Fan connector wiring, with original cable.*

The complete Bill of Materials (BOM) of PCB v1.0 is located in the [EasyEDA-Pro](../../EasyEDA-Pro/) subfolder in the [BOM](../../EasyEDA-Pro/BOM_VentoSync_PWM_PCB_VentoSync-WRG_ESP32_PWM_2026-03-01.csv).

### Fan types (Lüftertyp)

Two fans are supported (since *1.1.0*). Both use **one PWM signal for speed and direction** (2 kHz) — 50 % = standstill,
below 50 % extract, above 50 % supply — and connect to the same fan terminal. Select the fan installed in each device with
**Lüftertyp** (`select.luftertyp`): Home Assistant → *Configuration*, web dashboard → *Einstellungen → Gerätekonfiguration*,
or step 2 of the setup wizard. Default: the original fan. The setting is per device and stored in NVS.

| | VentoMaxx original | ebm-papst AxiRev 126 |
| :--- | :--- | :--- |
| **Type** | ebm-papst 4412 F/2 GLL (VarioPro), 119 mm | AR126-00253 12V P/2 (part no. 8315100253), Ø 126 mm, 26.4 mm deep |
| **Wires** | 3: +12 V, GND, PWM — no tacho | 4: **red** +12 V, **blue** GND, **violet** PWM, **white** tacho |
| **PWM characteristic** | Level 1 = 30 % / 70 %, level 10 = 5 % / 95 % (measured on the original controller) | Data sheet: 4200 rpm at ≤ 10 % / ≥ 90 %, linear down to 500 rpm at 40 % / 60 %, 500 rpm up to 45 % / 55 %, stop in between (active brake at 50 %), 1–5 kHz |
| **Tacho** | — (RPM is estimated) | Open collector, 2 pulses/revolution → measured `Lüfter Drehzahl` (GPIO20), also 0 while it stands still |
| **PWM frequency** | 2 kHz | 2 kHz (1 kHz in *1.1.1* ran less smoothly) |
| **Board calibration** | — | Characteristic shifted by +2.0 points (since *1.1.3*), see below |
| **Free-air flow** | — | 130 m³/h (blowing over the struts) / 135 m³/h, max. 98–102 Pa, 2.5 W |
| **Installed volume flow, level 1–10** | 17–43 m³/h (VentoMaxx data) | 17–44 m³/h (estimate, see below) |
| **Data sheet** | — | [PDF](../datasheets/ebm-papst_AxiRev126_AR126-00253_8315100253.pdf) (product data sheet 8315100253, rev. 4.200) |

**AxiRev profile (since *1.1.4*):** the 10 levels are spread evenly — each about 11 % faster than the one below — from
893 rpm (level 1, 17 m³/h, the same air as the original's level 1) to 2310 rpm (level 10, ≈ 44 m³/h, about the original's
maximum). The AxiRev's speeds above 2310 rpm are not used: in the unit they are too loud. (*1.1.0*–*1.1.3*: levels 1–6 as
the original fan, levels 7–10 up to 4200 rpm — today's level 10 was level 8 then.)

| Level | Original (m³/h) | AxiRev (m³/h, est.) | AxiRev rpm | AxiRev PWM extract / supply (calibrated) | Original PWM extract / supply |
| :---: | :---: | :---: | :---: | :---: | :---: |
| 1 | 17 | 17 | 893 | 38.9 % / 65.2 % | 30.0 % / 70.0 % |
| 2 | 18 | 19 | 998 | 38.0 % / 66.1 % | 28.3 % / 71.7 % |
| 3 | 20 | 21 | 1103 | 37.2 % / 66.9 % | 26.4 % / 73.6 % |
| 4 | 21 | 23.5 | 1234 | 36.1 % / 68.0 % | 24.2 % / 75.8 % |
| 5 | 22.5 | 26 | 1365 | 35.0 % / 69.1 % | 21.7 % / 78.3 % |
| 6 | 24 | 29 | 1523 | 33.8 % / 70.3 % | 18.9 % / 81.1 % |
| 7 | 29 | 32 | 1680 | 32.5 % / 71.6 % | 15.8 % / 84.2 % |
| 8 | 34 | 35.5 | 1864 | 31.0 % / 73.1 % | 12.5 % / 87.5 % |
| 9 | 38.5 | 39.5 | 2074 | 29.3 % / 74.8 % | 8.9 % / 91.1 % |
| 10 | 43 | 44 | 2310 | 27.4 % / 76.7 % | 5.0 % / 95.0 % |

- **The AxiRev volume flows are an estimate, not a measurement.** The original fan's operating point (43 m³/h) gives the
  resistance of the unit (ceramic store, filter, hood); with the AxiRev's fan curve this yields 75–90 m³/h at 4200 rpm —
  80 m³/h is assumed, and the flow scales with the speed (2310 rpm → 44 m³/h). They only feed the recovered-energy estimate (Wh); the
  constants are in `components/ventilation_logic/fan_profile.h`.
- **Noise:** at full speed the AxiRev is clearly louder (data sheet: 52–55 dB(A) free air at 4200 rpm), which is why the
  profile stops at 2310 rpm. The default Smart-Automatik maximum (level 7) runs at about 1680 rpm.
- **Mixed rooms:** both fans move the same air at level 1 and almost the same at level 10 (44 / 43 m³/h); in between the
  AxiRev moves up to about 5 m³/h more (level 6: 29 / 24 m³/h). A push-pull pair with one fan of each type is therefore
  slightly unbalanced at the middle levels — use the same fan in all devices of a room.
- **12 V supply:** the fan runs only on the 12 V from the Traco power supply. With the board powered over USB alone the
  firmware runs, but the fan stands still.
- **Direction:** if the device blows out during its supply phase, turn the fan over in the housing — do not swap the phase.
  The 3D-printed adapter (version 6 and later) fits either way round.
- **Mounting:** the AxiRev (Ø 126 mm) needs an adapter in the VentoMaxx housing — a 3D-printable one is in
  [`3D-Print/AxiRev126-Adapter/`](../../3D-Print/AxiRev126-Adapter/), see [AxiRev 126 adapter](en_axirev126-adapter.md).

**AxiRev board calibration (since *1.1.3*).** The AxiRev regulates its speed itself — but to the duty cycle it *sees*.
The board pulls the PWM line low through a MOSFET; the fan's internal pull-up raises it again, slowly. Every high phase is
therefore a few microseconds short, so on the VentoSync board the whole data-sheet characteristic is shifted towards higher
duty cycles. Measured on a PCB v2.0 at 2 kHz: 900 rpm need **65.3 % supply / 38.8 % extract** instead of the data sheet's
63.2 % / 36.8 %. The firmware adds this shift (+2.06 points supply, +2.04 points extract) to every level (the PWM column
above already includes it); the stop stays at exactly 50 %. The constants are `AXIREV_CAL_*` in
`components/ventilation_logic/fan_profile.h`.

`Lüfter Drehzahl` shows the **measured** tacho speed — never an estimate, 0 while the rotor stands still. The firmware does
not regulate the speed from it: the closed-loop correction of *1.1.1* / *1.1.2* was replaced by this fixed calibration in
*1.1.3*. Back pressure from wind or the stack effect therefore reduces the flow along the fan curve. Since *1.6.0* the device reports a
blocked, broken or far too slow fan: [fan monitoring](en_comfort-and-safety-features.md#-fan-monitoring-axirev-126).

### 🌿 SGP41 + SHT45 Sensor Board: VOC & NOx

**Which board for which room?**

- **SCD43 board** – for all rooms where the air quality is mainly determined by the **CO₂ exhaled by people**: living room, bedroom, children's room, home office.
- **SGP41 + SHT45 board** – mainly for the **kitchen** and rooms with an **open fireplace, wood stove or other combustion appliances**. There, cooking fumes, odours and combustion gases (NOx) spoil the air while the CO₂ level often stays low. It also suits bathrooms (humidity + odours).

Firmware: SCD43 board `ventosync_scd43_only.yaml` (PCB v1) / `ventosync_v2_scd43_only.yaml` (PCB v2); SGP41 + SHT45 board `ventosync_sgp41.yaml` (PCB v1) / `ventosync_v2_sgp41.yaml` (PCB v2).

**What is NOx?** NOx stands for **nitrogen oxides**, mainly nitric oxide (NO) and nitrogen dioxide (NO₂). They are formed by combustion at high temperature:

- **Indoors:** gas hob and gas oven (the main source), a gas boiler with a flue problem, candles, open fireplace / wood stove, cigarettes.
- **Outdoors:** mainly road traffic (diesel exhaust) – it gets in through open windows or the ventilation.

NO₂ irritates the airways and matters especially for asthmatics and children, which is why the outdoor air has legal limits for it.

**What the SGP41 reports:** no concentration (no ppb or µg/m³), but an **index of 1–500**. Sensirion's algorithm compares the current signal with what it has learned over the last hours:

| NOx index | Meaning (rough guide) |
|---|---|
| **1** | Normal, no NOx event – the value you see most of the time |
| **~2–20** | Slight increase, e.g. a candle or some traffic air |
| **~20–150** | Clear event – typical when cooking on a gas hob |
| **> 150** | Heavy load, e.g. several gas burners for a long time or smoke |

These bands are rules of thumb, not official limits: an index of 50 does not mean "50 ppb", only "clearly more than the learned normal state".

**VOC index vs. NOx index:**

- **VOC index:** normal state = **100**; below means better than usual, above worse. Reacts to odours, cooking fumes, cleaning agents, outgassing and people. Firmware: mapped to a CO₂ equivalent (`400 + 4 × (index − 50)`, 400–2200 ppm) that drives the CO₂ regulation of Smart-Automatik.
- **NOx index:** normal state = **1**, because there is usually no NOx at all. Only rises with combustion events. Firmware: shown in Home Assistant (`sensor.sgp41_nox_index`) and drives the optional **NOx boost** (switch `NOx-Stoßlüftung`, off by default).

After power-up the algorithm needs a few minutes before it reports values (NOx somewhat longer than VOC), and several hours to learn the room's air – do not over-interpret the first readings after flashing.

**NOx boost (since 0.10.38):** in Smart-Automatik, a NOx index above the threshold (HA number `NOx-Stoßlüftung: Schwelle`, 20–100) for 60 s raises the room's fan to the automatic maximum level; it ends 10 min after the index has fallen below half the threshold (max. 60 min). Because the NOx can also come from **outdoors** (road traffic), the boost is **aborted immediately** if the index does not fall while the device blows outdoor air in. The room-wide switch `NOx-Stoßlüftung` is **off by default** — enable it in rooms with a gas hob or fireplace. Details: [Smart Automatic Logic – NOx boost](en_smart-automatic-logic.md#8-nox-boost-sgp41--sht45-board-since-01038).

### 🔌 PCB v2.0 Expansion Connectors (JST SH)

All expansion connectors of PCB v2.0 are **JST SH** (1.0 mm pitch, vertical, SMD). The I²C lines on U36 and CN4 are the **same 3.3 V bus** as the sensor board at H2 (4.7 kΩ pull-ups on the main board), so an additional external I²C sensor can be connected to either of them.

| Connector | Position | Assignment (silkscreen) | Part on the board | Mating connector (cable side) |
| :--- | :--- | :--- | :--- | :--- |
| **U36** – expansion | – | GND · 3V · GPB0 · GPB1 · GPB2 · GPB3 · SCL · SDA (8-pin) | JST BM08B-SRSS-TB | JST **SHR-08V-S-B** housing + **SSH-003T-P0.2** crimp contacts (AWG 28–32) |
| **CN4** – I²C | right board edge, below CN5 | GND · 3V3 · SCL · SDA (4-pin) | JST BM04B-SRSS-TB | JST **SHR-04V-S-B** housing + **SSH-003T-P0.2** crimp contacts |
| **CN5** – radar (UART0) | right board edge, above CN4 | 5V · GND · TX · RX (4-pin) | JST BM04B-SRSS-TB | JST **SHR-04V-S-B** housing + **SSH-003T-P0.2** crimp contacts |

- **Cables:** crimping the tiny SH contacts needs a special tool — pre-crimped JST SH 1.0 mm cables (single leads or 4/8-pin cables with a housing on one or both ends) are the practical choice.
- **Qwiic / STEMMA QT:** these cables also use 4-pin JST SH, but with the pin order GND · 3V3 · **SDA · SCL**. Compare with the silkscreen of CN4 before plugging one in — swapped SDA/SCL does no damage, but the sensor will not respond.
- **I²C addresses already in use:** 0x40 (PCA9685), 0x76 (BMP390 / BMP388) and the sensor board at H2 (SCD43 0x62 or SGP41 0x59 + SHT45 0x44). An external sensor needs a free address and its own ESPHome configuration — the firmware variants do not include one.
- **GPB0–GPB3** (U36) are IO4, IO5, IO14 and IO15. IO4, IO5 and IO15 are ESP32-C6 strapping pins: external circuitry must not force a fixed level on them during reset.

### 🔍 Test Points & First Power-Up (PCB v2.0)

For a newly manufactured board that has never been powered. A board that already runs does not need these steps.

> [!CAUTION]
> **The board carries 230 V mains.** Do all first checks **without mains**, only with USB or a current-limited 12 V bench supply. Values with mains connected may only be measured by a qualified electrician.

| Test point | Purpose | Expected value |
| :--- | :--- | :--- |
| **GND** | Reference | – |
| **12V** | Output of the Traco power supply | ≈ 12 V (not on USB power alone) |
| **5V** | Supply of the radar | ≈ 5.0 V (not on USB power alone) |
| **3V** | Supply of the ESP32 and the sensors | ≈ 3.3 V |
| **VIN_3V3** | Input of the 3.3 V regulator | ≈ 11.5 V with mains, ≈ 4.5 V on USB alone |
| **USBV5** | 5 V from the USB-C connector | ≈ 5 V with the USB cable plugged in |
| **EN** | Reset of the ESP32 | 3.3 V during operation, 0 V while **RESET** is pressed |
| **BOOT** | Download mode (IO9) | 3.3 V, 0 V while **BOOT** is pressed |
| **SDA / SCL** | I²C bus | 3.3 V when idle |
| **FAN_PWM / FAN_TACHO** | Fan control | PWM signal / tacho pulses |

**Sequence:**

1. **Visual check:** polarity of the diodes and electrolytic capacitors, orientation of the ESP32 module, USB protection chip and voltage regulators.
2. **Short-circuit check, unpowered:** 12V, 5V, 3V and USBV5 must not be shorted to GND.
3. **Connect USB-C only:** USBV5 ≈ 5 V, VIN_3V3 ≈ 4.5 V, 3V ≈ 3.3 V. Fan and radar stay off, which is correct.
4. **Install the firmware** with the [web installer](en_installation-and-setup.md#install-in-the-browser-recommended). If no USB port shows up, use [rescue flashing via CN5](en_installation-and-setup.md#rescue-flashing-via-cn5-pcb-v20).
5. **Check the I²C devices:** the ESPHome log must show 0x40 (PCA9685) and 0x76 (BMP388), plus the sensor board if fitted (SCD43 0x62 or SGP41 0x59 + SHT45 0x44).
6. **12 V from the bench supply** (current limit about 500 mA) on the low-voltage side: check 5V, then the PWM and tacho signals of the fan.
7. **Mains last**, and only with the board installed and nothing on the mains side touchable, ideally through an isolation transformer or an RCD.

### 🖱️ On-Device Control Panel

| Component | Description | Documentation |
| :--- | :--- | :--- |
| **VentoMaxx Panel** | Original panel (14-Pin FFC). 3 buttons, 9 LEDs (dimmable via PCA9685). | The pinout of the original panel was completely measured and documented by me to enable exact control via the custom PCB and the port expanders (MCP23017/PCA9685). |

<img src="../../images/Connection14-PinFFC.png" alt="Connection 14-Pin FFC" width="50%" />

---

## 🔌 Pin Assignment & Wiring

The table applies to **PCB v1.0** with the [Seeed XIAO ESP32C6](https://wiki.seeedstudio.com/xiao_esp32c6_getting_started/). **PCB v2.0** uses the same GPIOs, except: the panel buttons are on GPIO2 (Power), GPIO3 (Mode) and GPIO6 (Level) — there is no MCP23017 —, and the pressure sensor is a BMP388.

⚠️ **IMPORTANT:** The fan runs on 12V, the logic on 3.3V or 5V (radar sensor). Corresponding voltage dividers and protection circuits are present.

| XIAO Pin | GPIO | Function | Remark |
| :--- | :--- | :--- | :--- |
| **D0** | GPIO0 | [ADC Input](https://esphome.io/components/sensor/adc.html) | NTC Outside (`temp_zuluft`, "Temp. Zuluft (Außen)") |
| **D1** | GPIO1 | [ADC Input](https://esphome.io/components/sensor/adc.html) | NTC Inside (`temp_abluft`, "Temp. Abluft (Innen)") |
| **D2** | GPIO2 | Output | **MCP23017 Reset** |
| **D3** | GPIO21 | Output | **PCA9685 OE** (Output Enable) |
| **D4** | GPIO22 | [I2C SDA](https://esphome.io/components/i2c.html) | SCD43, BMP390, PCA9685, MCP23017 |
| **D5** | GPIO23 | [I2C SCL](https://esphome.io/components/i2c.html) | SCD43, BMP390, PCA9685, MCP23017 |
| **D6** | GPIO16 | [UART TX](https://esphome.io/components/uart.html) | → **HLK-LD2450 Radar RX** |
| **D7** | GPIO17 | [UART RX](https://esphome.io/components/uart.html) | ← **HLK-LD2450 Radar TX** |
| **D8** | GPIO19 | [PWM Output](https://esphome.io/components/output/ledc.html) | **Fan PWM Primary** |
| **D9** | GPIO20 | [Pulse Counter](https://esphome.io/components/sensor/pulse_counter.html) | **Fan Tach** (Pullup via 3V3) |
| **D10** | GPIO18 | - | Not connected (NC) |

### 📊 Schematic Representation (Concept, PCB v2.0)

Block diagram of the current **PCB v2.0** (ESP32-C6-MINI-1U-H4, GPIO numbers of the module). The pin table above and the collapsed diagram below describe the predecessor **PCB v1.0** (Seeed XIAO ESP32-C6 + MCP23017).

```mermaid
graph TD
    MAINS["230V AC"] -->|"fuse FH1 (1.6 A slow-blow)"| TRACO["Traco TMPS10-112 (230V→12V)"]
    TRACO --> AP5V["AP63205 (12V→5V)"]
    TRACO -->|"diode-OR"| AP3V["AP63203 (→3.3V)"]
    USBC["USB-C"] -->|"diode-OR"| AP3V
    AP3V --> ESP["ESP32-C6-MINI-1U-H4<br/>antenna MHF III / W.FL"]
    USBC -->|"USB D-/D+ IO12/IO13 (USBLC6)"| ESP

    subgraph Digital_Bus_I2C ["I2C Bus (IO22 SDA / IO23 SCL)"]
    ESP --> PCA9685["PCA9685 LED Driver"]
    ESP --> BMP388["BMP388 Pressure Sensor"]
    ESP --> H2["H2: sensor board<br/>SCD43 or SGP41 + SHT45"]
    ESP --> EXT_I2C["CN4 / U36: external I2C sensor"]
    end

    subgraph Panel ["VentoMaxx Control Panel (14-pin FPC, U8)"]
    PCA9685 -->|"OE IO21"| LEDS["Panel LEDs"]
    BTNS["Buttons Power / Mode / Level"] -->|"IO2 / IO3 / IO6"| ESP
    end

    subgraph Power_Fan ["Fan Control"]
    ESP -->|"PWM IO19"| FAN_CTRL["Fan Interface"]
    FAN_CTRL -->|"CN1 4-pin"| FAN["Fan 12V"]
    FAN -->|"Tach IO20"| ESP
    end
    TRACO -->|12V| FAN

    subgraph Sensors ["Sensors"]
    NTCS["NTC Sensors (U17 / U18)"] -->|"ADC IO0 / IO1"| ESP
    end

    subgraph UART_EXT ["CN5: UART0 (also rescue flashing)"]
    ESP <-->|"TXD0 IO16 / RXD0 IO17"| RADAR["HLK-LD2450 Radar"]
    end
    AP5V -->|5V| RADAR

    ESP -->|"IO4 / IO5 / IO14 / IO15"| GPB["U36: GPB0–GPB3"]
```

<details>
<summary>PCB v1.0 (Seeed XIAO ESP32-C6 + MCP23017)</summary>

```mermaid
graph TD
    PSU[12V Power Supply] --> FAN[Fan Motor]
    PSU --> AP5V["AP63205 (12V→5V)"]
    PSU --> AP3V["AP63203 (12V→3.3V)"]
    AP5V --> XIAO[ESP32C6 XIAO]
    AP3V --> MCP
    AP3V --> SCD43
    AP3V --> BMP390
    AP3V --> PCA9685

    subgraph Digital_Bus_I2C ["I2C Bus (D4/D5)"]
    XIAO -->|D4/D5| MCP[MCP23017 GPIO Expander]
    XIAO -->|D4/D5| SCD43[SCD43 CO2 Sensor]
    XIAO -->|D4/D5| BMP390[BMP390 Pressure Sensor]
    XIAO -->|D4/D5| PCA9685[PCA9685 PWM Expander]
    MCP -->|14-Pin FFC| PANEL[VentoMaxx Control Panel]
    end

    subgraph Power_Fan ["Fan Control"]
    XIAO -->|D8 PWM| FAN_CTRL[Universal Fan Interface]
    FAN_CTRL -->|4-Pin PWM| FAN[Fan 12V]
    FAN -->|Tach D9| XIAO
    end

    subgraph Sensors ["Sensors"]
    XIAO -->|ADC D0/D1| NTCS[NTC Sensors]
    end

    subgraph UART_EXT ["UART Expansion"]
    XIAO -->|TX D6 / RX D7| UART_CON[UART Connection / HLK-LD2450]
    end
```

</details>
