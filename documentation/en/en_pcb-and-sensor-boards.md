# 🎛️ Circuit Board & Sensor Boards

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_pcb-and-sensor-boards.md)

The VentoSync board (PCB v2.0 / v1.0), its connectors and the two sensor boards, with help on choosing one per room. Bill of materials and pin assignment: [Hardware, BOM & Wiring](en_hardware-and-wiring.md).

## 📑 Contents

- [🛠️ Custom made PCB](#️-custom-made-pcb)
- [🎛️ Custom Circuit Board - PCB](#️-custom-circuit-board---pcb)
  - [Specialized SCD43 Sensor Board](#specialized-scd43-sensor-board)
  - [🌿 Modular Sensor Ecosystem: The Right Metric for Every Room](#-modular-sensor-ecosystem-the-right-metric-for-every-room)

---

## 🛠️ Custom made PCB

The heart of the project is a custom developed circuit board that fits perfectly into the existing housing of the VentoMaxx units.

![VentoSync PCB v2.0 – 3D render](../../EasyEDA-Pro/PCB%20Prototype%20Images/3D_PCB_VentoSync-v2_2026-10-10.webp)

> [!TIP]
> The PCB is a private prototype and is currently **not for sale**. You can tell me about your **[interest in the PCB](https://github.com/thomasengeroff-dotcom/VentoSync/issues/new?template=pcb_interest.yml)** on GitHub. This is not an order; you need a free GitHub account, and the issue is public, so please leave out private data.
> Please note that I have not yet decided whether the PCB production files will be made open source.

![PCB in Housing with Antenna](../../EasyEDA-Pro/PCB%20mounting/PCB-FAN-ANT-in-Gehäuse.jpg)

> [!CAUTION]
> **DANGER TO LIFE (230V Mains Voltage):** Working on and installing the PCB into the ventilation unit involves **230V mains voltage**. Installation and electrical connection **MUST only be performed by a qualified electrician** in accordance with applicable safety regulations!

---

## 🎛️ Custom Circuit Board - PCB

A custom-engineered PCB integrates all core components into a compact, robust unit that fits the existing VentoMaxx housing. The current **PCB v2.0** carries an **ESP32-C6-MINI-1U-H4** module directly on the board (external antenna via MHF III / W.FL), Traco TMPS10-112 (12 V) plus AP63205 (5 V) and AP63203 (3.3 V) buck converters, and **USB-C** for flashing (with ESD protection); the MCP23017 port expander of v1.0 is gone — buttons and the expansion header use native GPIOs. PCB v2.0 is finished and in operation since VentoSync 1.0 — the board for every unit in the house; the predecessor **PCB v1.0** (Seeed XIAO ESP32-C6) is still fully supported by its own firmware variants.

**Key Design Principles:**

- **Long-Term Reliability**: Components were deliberately selected for a projected service life of >10 years under 24/7 continuous operation.
- **Safety First**: Despite the low power consumption, the layout follows strict safety standards to ensure fire safety and voltage stability.
- **Future-Proof Expansion** (v2.0):
  - **H2 (I²C)**: Sensor board (SCD43 or SGP41 + SHT45). H2 itself is not populated — the right-angle pins of the sensor board are soldered directly into the H2 holes (no plug connection). **Mind the orientation:** pin 1 (GND, square pad) of the sensor board must land on pin 1 of H2; turned the other way, GND and VDD are swapped.
  - **CN5 (UART, JST SH 4-pin)**: mmWave radar — also the [rescue path for flashing via UART0](en_installation-and-setup.md#rescue-flashing-via-cn5-pcb-v20).
  - **CN4 (I²C, JST SH 4-pin)** (GND / 3V3 / SCL / SDA), at the right edge of the board directly below CN5: additional environmental sensors.
  - **Expansion header U36 (JST SH 8-pin)**: 4 free GPIOs (GPB0–GPB3 = IO4, IO5, IO14, IO15) plus I²C, 3V3 and GND for custom DIY expansions — the I²C lines also take another external I²C sensor. IO4, IO5 and IO15 are ESP32-C6 strapping pins — external circuitry must not force a fixed level on them during reset. Mating connectors, cables and free I²C addresses: [Hardware Guide – PCB v2.0 Expansion Connectors](en_hardware-and-wiring.md#-pcb-v20-expansion-connectors-jst-sh).
  - **Status LEDs** for USB 5V, 5V and 3V3; a diode-OR lets the 3.3 V domain run from USB with or without mains.

![VentoSync PCB v2.0 – 3D render](../../EasyEDA-Pro/PCB%20Prototype%20Images/3D_PCB_VentoSync-v2_2026-10-15.png)

<p align="center">
  <img src="../../EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43.jpg" width="48%" alt="Assembled VentoSync PCB v2.0 with Traco power supply, ESP32-C6 module and SCD43 sensor board" />
  <img src="../../EasyEDA-Pro/PCB%20v2%20Images/VentoSync-PCB-v2_SCD43-Detail.jpg" width="48%" alt="SCD43 sensor board soldered into header H2 of the VentoSync PCB v2.0" />
</p>
<p align="center">
  <em><strong>The real thing (VentoSync 1.0):</strong> the assembled PCB v2.0 with Traco power supply, ESP32-C6-MINI module and USB-C (left), and the SCD43 sensor board soldered into header H2 (right).</em>
</p>

### Specialized SCD43 Sensor Board

To achieve the highest possible accuracy, I developed a secondary PCB specifically for the **Sensirion SCD43**. Unlike generic breakout boards, this design implements the manufacturer's reference specifications for decoupling:

- **Thermal Isolation**: A specialized milling slot and copper-free zones "thermally decouple" the sensor from the PCB's heat mass.
- **Precision Filtering**: Proper decoupling capacitors are placed in immediate proximity to the sensor.
- **Perfect Fit**: Designed with a 1.27 mm pitch right-angle header, soldered directly into connector H2, to align perfectly with the VentoMaxx housing's ventilation intake.

<img src="../../EasyEDA-Pro/PCB%20Prototype%20Images/2D_PCB_SCD43_Sensor_2026-10-12.png" alt="SCD43 sensor board v1.0 – layout" width="25%" />
<img src="../../EasyEDA-Pro/PCB%20v2%20Images/SCD43-Sensorboard-v1.jpg" alt="Assembled SCD43 sensor board v1.0" width="25%" />

### 🌿 Modular Sensor Ecosystem: The Right Metric for Every Room

In addition to the SCD43 CO₂ sensor board, the **SGP41 + SHT45 board** is designed for rooms where CO₂ alone does not adequately reflect air quality. Both boards (v1.0) are supported by the firmware; the SCD43 board is in operation since VentoSync 1.0:

- **Living & Sleeping Areas (Human Occupancy)**: CO₂ is directly proportional to human presence. In living rooms and bedrooms, human respiration is the primary source — the **SCD43** accurately tracks occupancy and controls ventilation accordingly.
- **Kitchen (Cooking Fumes, Odors & Combustion Gases)**: Indoor pollution is generated through cooking: aerosolized fats, strong odors, solvent fumes from cleaning agents, and nitrogen oxides (NOx) from gas stoves. CO₂ levels often remain low while air quality deteriorates significantly — a CO₂-only controller would fail to respond.
- **Bathroom (Moisture & Volatile Compounds)**: Requires fast dehumidification combined with VOC odor removal.

Both sensor boards share the exact same **4-pin I²C interface (1.27 mm pitch header, H2)**. This enables a **modular hardware architecture: One unified controller firmware across all units, but each room gets the sensor board perfectly tailored to its environment**:

- **Sensirion SGP41**: Provides separate **VOC Index** and **NOx Index** signals — two dedicated metrics for volatile organic compounds and combustion gases.
- **Sensirion SHT4x (e.g. SHT45)**: Delivers high-precision temperature and relative humidity for absolute humidity (enthalpy) calculation, crucial in kitchens and bathrooms.

| Sensor Board | Integrated Sensors | Measured Parameters | Ideal Application |
| :--- | :--- | :--- | :--- |
| **SCD43 Board** | Sensirion SCD43 | CO₂, Temperature, Rel. Humidity | Living Room, Bedroom, Home Office |
| **SGP41 + SHT4x Board** | Sensirion SGP41 + SHT45 | VOC Index, NOx Index, Temperature, Humidity (Absolute Humidity) | Kitchen, rooms with fireplace / combustion appliances, Bathroom |

**Which board for which room?** The **SCD43 board** is meant for all rooms where the air quality is mainly about the **CO₂ concentration caused by people** (living room, bedroom, children's room, home office). The **SGP41 + SHT45 board** is meant above all for the **kitchen** and rooms with an **open fireplace, wood stove or other combustion appliances**, where cooking fumes, odours and nitrogen oxides spoil the air while CO₂ often stays low.

**NOx in short:** nitrogen oxides (NO, NO₂) from combustion – gas hob, fireplace, candles indoors, road traffic outdoors. The SGP41 reports a **NOx index of 1–500**: **1** = normal (no event), ~2–20 slight increase, ~20–150 clear event (typical for cooking on gas), > 150 heavy load. It is a relative index, not a concentration in ppb. Details: [Hardware & Wiring – SGP41 + SHT45](en_hardware-and-wiring.md#-sgp41--sht45-sensor-board-voc--nox).

**Firmware support (SGP41 + SHT45 board):** `ventosync_sgp41.yaml` (PCB v1.0) / `ventosync_v2_sgp41.yaml` (PCB v2.0). The SHT45 provides room temperature and humidity (humidity PID, enthalpy and mold guard, room-wide fusion) and compensates the SGP41. Because the SGP41 measures no CO₂, its VOC index is mapped to a CO₂ equivalent (`400 + 4 × (index − 50)`, 400–2200 ppm: index 100 → 600 ppm, 200 → 1000 ppm = default CO₂ setpoint) that feeds `Effektiver CO2 Wert` and the CO₂ PID of Smart-Automatik. The VOC index is relative to the last 24 h (Sensirion algorithm), so it reacts to *events* like cooking or showering rather than to a constant pollution level. The NOx index drives the optional **NOx boost** (see Smart-Automatik features).

<p align="center">
  <img src="../../EasyEDA-Pro/PCB%20Prototype%20Images/3D_PCB_SGP41_SHT45_Sensor_2026-10-12.png" width="25%" alt="3D PCB SGP41 + SHT4x Sensor Board" />
</p>
<p align="center"><em>SGP41 + SHT45 board (VOC, NOx, temperature, humidity)</em></p>

> 👉 *For complete component specifications, the full Bill of Materials (BOM), fan wiring details, XIAO ESP32-C6 GPIO pin assignments, and schematic block diagrams, see [📄 Hardware, BOM & Wiring Guide](en_hardware-and-wiring.md).*
