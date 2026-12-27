# 🌀 3D-Printed Adapter for the ebm-papst AxiRev 126

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_axirev126-adapter.md)

The **ebm-papst AxiRev 126** (type AR126-00253, 12 V, 4-pin PWM with tacho) can replace the original VentoMaxx fan
(ebm-papst VarioPro 4412 F/2 GLL, 119 × 119 × 25 mm). It is round (Ø 126 mm) and does not fit the four screw holes of the
original fan, so it is held by a 3D-printed adapter. The adapter is screwed to the shell of the ceramic core at the
four screw points of the old fan — with longer screws (**M4 × 75 mm, hexagon socket head**).

Select the fan in the firmware with **Lüftertyp** = *ebm-papst AxiRev 126* — see
[Fan types](en_hardware-and-wiring.md#fan-types-lüftertyp) for the level profile and the PWM calibration.

<p align="center">
  <img src="../../3D-Print/AxiRev126-Adapter/views/montiert.png" width="38%" alt="CAD rendering: AxiRev 126 in the adapter on the shell of the ceramic core" />
  <img src="../../3D-Print/AxiRev126-Adapter/views/explosion.png" width="60%" alt="CAD rendering: retainer with screws, AxiRev 126 and base pulled apart" />
</p>
<p align="center">
  <em>Adapter version 6 (CAD rendering): assembled (left) and exploded (right).</em>
</p>

---

## 📁 Files

All files are in [`3D-Print/AxiRev126-Adapter/`](../../3D-Print/AxiRev126-Adapter/):

| File | Content |
| :--- | :--- |
| `axirev126_base_v6.stl` | Base: floor plate, fan pocket, screw bosses, cable slots |
| `axirev126_retainer_v6.stl` | Retainer with eight pressure points and two keys |
| `axirev126_pad_v6.stl` | Optional TPU plate under the base (not needed on a foam mount) |
| `axirev126_adapter_v6.step` | CAD model of the whole assembly for changes, with simplified fan, screws and shell |
| `axirev126_adapter_v6_plans.pdf` | Overview with overall dimensions, shopping list and parts (German) |
| `views/` | Pictures of this page |

The STLs are already in print orientation. To change the adapter, open the STEP file in a CAD program (e.g. FreeCAD or
Fusion). The shell in it is only an approximation, its outer size and its opening are estimated.

---

## 🧱 Construction

Stack, seen from the shell of the ceramic core:

1. **Foam rubber** (soft, insulating and sound-absorbing) — *or* the optional TPU plate
2. **Base** — floor plate with the air opening, fan pocket, four screw bosses with ribs, flat walls
3. **AxiRev 126** — sits directly on the floor plate (no gaskets)
4. **Retainer** — rests on the screw bosses and presses the fan onto the floor plate with eight pressure points

All parts are held by the same four screws.

![AxiRev 126 in the adapter, CAD view](../../3D-Print/AxiRev126-Adapter/views/zusammenbau.png)
*Assembly in the shell of the ceramic core: retainer and base (blue), fan (black), TPU plate (orange).*

### Clamping

The pocket is **0.6 mm higher than the fan** (26.8 mm, fan measured at 26.2 mm). The screw force is therefore carried by
the screw bosses and not by the fan housing. The retainer holds the fan with eight pressure points, 0.9 mm high, next to
the screws: the plate flexes by **0.3 mm** and so takes up the height tolerance of the fan (data sheet: 26.4 ±0.3 mm).
Vibration decoupling is done by the foam the adapter is mounted on.

### Anti-rotation

The fan reverses its direction every 50–70 s in heat-recovery mode. Two features hold it against the reaction torque:

- **Flats (top / bottom):** the AxiRev housing is flattened to 123 mm. The base has a wall at each flat (0.25 mm
  clearance per side) that follows its slight gable shape.
- **Notches (left / right):** the housing has a 5 mm notch on each side (measured on the fan). A key on the **retainer**
  engages each notch from above.

This also fixes the position of the fan wires (see [Orientation & cable slots](#-orientation--cable-slots)).

![Annotated top view of base and retainer](../../3D-Print/AxiRev126-Adapter/views/draufsicht_en.png)
*Base (dark: section 17 mm above the floor) and retainer seen from the fan side.*

---

## 📐 Specification — Adapter (version 6)

| Feature | Value |
| :--- | :--- |
| Base, outside | **125 × 125 mm** inside the recess, up to **126 mm** above 12.5 mm height, corner radius 1.5 mm |
| Base, height | **29.8 mm** (3.0 mm floor + 26.8 mm pocket) |
| Fan pocket | Ø 127 mm (fan Ø 126 + 1 mm), lead-in chamfer at the top |
| Clamping | 0.3 mm flex over eight pressure points (2.4 × 4 mm, 0.9 mm high) on the retainer |
| Pocket wall | 2.4 mm, open at the notch sides |
| Flat walls (top / bottom) | at 123.5 mm, **0.75 mm** thick, **1.25 mm** above 12.5 mm height |
| Keys (left / right) | on the retainer, 4.6 mm wide × 0.9 mm radial × 5 mm long |
| Cable slots | **±26°** (7 mm, open to the window) and **±51°** (9 mm), 0° = 3 o'clock, full height, open at the top |
| Air opening | Ø 119 mm in base and retainer, chamfered towards the outside (Ø 122 / 121 mm) |
| Screw holes | Ø 4.5 mm, pitch 104.8 mm (4400 series), bosses Ø 10 mm |
| Retainer | **126 × 126 × 4 mm**, corner radius 3 mm (9 mm high with the keys) |
| TPU plate (optional) | 125 × 125 × 1.5 mm, opening Ø 122 mm |
| Base + retainer | 33.8 mm, with the TPU plate **35.3 mm** (+ foam) |
| Screws | 4 × **M4 × 75 mm**, hexagon socket head (ISO 4762), with M4 washers (ISO 7089) |

**Shell of the ceramic core:** square recess 130 × 130 mm, 12 mm deep.

**Screws:** the stack is higher than the old fan (25 mm), so the original fan screws are too short. Use four
**M4 × 75 mm screws with hexagon socket head** (ISO 4762 / DIN 912) with washers, galvanised or stainless steel.

### Print settings

| Part | Material | Walls | Infill | Position on the print bed |
| :--- | :--- | :--- | :--- | :--- |
| Base | PETG or ASA | 3 | 30 % | floor plate down |
| Retainer | PETG or ASA | 4 | 50 % | smooth outer side down, keys up |
| TPU plate (optional) | TPU 95A | 3 | 20 % | flat |

No supports are needed, the step to 126 mm in the base is a 45° slope. The lower part of the flat walls is only 0.75 mm
thick, so the slicer has to fit two lines there (0.4 mm nozzle).

---

## 🌀 Specification — Fan ebm-papst AxiRev 126

From the [product data sheet 8315100253](../datasheets/ebm-papst_AxiRev126_AR126-00253_8315100253.pdf) (rev. 4.200),
the type label and own measurements:

| Feature | Value |
| :--- | :--- |
| Type | AR126-00253, part number 8315100253 (*AxiRev 126*, fully reversible) |
| Supply | 12 V DC nominal, 10.8–13.2 V, label: 0.21 A / 2.5 W |
| Diameter | Ø 126 ±0.5 mm |
| Across the flats | 123 ±0.3 mm (top / bottom) |
| Depth | 26.4 ±0.3 mm |
| Side notches | 5 mm wide (measured), ≈ 1.4 mm deep (from the drawing — check!), through the full height |
| Mass | 0.17 kg |
| Housing / impeller | plastic |
| Control input | PWM, open collector, 1–5 kHz (typical 2 kHz); **50 % = stop** (active brake ≤ 2600 rpm) |
| Connection | 4 single wires AWG 26, 310 ±10 mm, ends tinned 6 mm |
| Wire colours | red = +12 V, blue = GND, white = tacho, violet = PWM |

The wiring to the VentoSync board is described in [Installation & Setup](en_installation-and-setup.md#fan-connector-wiring-original-3-pin--4-pin).

---

## 🔌 Orientation & cable slots

The AxiRev's four wires leave its housing in two channels on the **strut side** (the side with the type label), at
about −26° and −52° when you look at the **rotor side** (magnet ring with the digits 1–22) — between 3 and 5 o'clock,
with the flats at the top and bottom.

The base has its cable slots mirrored above and below the centre. The fan therefore fits **either way round**, and a
separate base for the turned fan is no longer needed:

- **Rotor side towards the retainer:** the wires leave through the slots at −26° / −51°.
- **Strut side (type label) towards the retainer:** the wires leave through the slots at +26° / +51°.

Either way, the flats belong at the top and bottom and the wires on the side with the four cable slots. So turn the fan
over around its horizontal axis.

<img src="../../3D-Print/AxiRev126-Adapter/AxiRev126-Adapter-montiert.jpg" width="45%" alt="Photo: AxiRev 126 in the printed adapter, type label outside" />

*Printed prototype of an earlier version, here with the type label towards the retainer.*

---

## 🔧 Assembly

1. Glue or place the foam (or the TPU plate) on the shell of the ceramic core.
2. Put the base on it, floor plate down.
3. Insert the fan: flats on the flat walls, wires in the cable slots (see [Orientation](#-orientation--cable-slots)).
4. Put the retainer on top with the keys down, so that they engage the two side notches of the fan.
5. Tighten the four M4 × 75 mm screws with washers evenly and crosswise until the retainer rests on the screw bosses. Do
   not tighten further, the clamping sets itself.
6. Turn the impeller by hand: it has to run freely.
7. Select **Lüftertyp** = *ebm-papst AxiRev 126*. If the device blows out during its supply phase, turn the fan over — do
   not swap the phase (see [Fan types](en_hardware-and-wiring.md#fan-types-lüftertyp)). The base fits that way round too.

---

## ⚠️ Check before printing

These values come from the drawing or from a single fan — measure them:

| Dimension | Value in the model | Why |
| :--- | :--- | :--- |
| Height of the fan | 26.2 mm | Sets the height of the pressure points. With 26.1–26.7 mm the retainer flexes by 0.2–0.8 mm |
| Depth of the side notches | 1.4 mm | The keys engage 0.9 mm |
| Screw pitch of the shell | 104.8 mm | Has to match the screw holes of the shell |
| Recess of the shell | 130 × 130 × 12 mm, corner radius 4 mm | The base only gets wider above 12.5 mm |

At the notch sides the fan (Ø 126 mm) is 0.5 mm wider than the lower part of the base, so there is no pocket wall there.

---

## 🚧 Open points

- **Cable and connector:** the AxiRev comes with four loose single wires (AWG 26, 310 mm, tinned ends). A professional
  solution is still open — a 4-core cable with a proper plug-in connector between the fan and the board's **FAN** header.
  The connection must be separable so that the insert with the ceramic core can be pulled out of the wall housing for
  cleaning.

---

## 📝 Version history

| Version | Changes |
| :--- | :--- |
| 4 | Fan sits lowered in the recess; base 128 × 128 mm; TPU gaskets above and below the fan; one cable slot at −25° |
| 5 | Base 125 × 125 mm; pocket 26.2 mm (clamps the fan by 0.2 mm); gaskets dropped; flat walls and keys against rotation; two cable slots at −26° / −52° |
| 5.1 | Narrow ring stub between the window and the −26° cable slot removed |
| 6 | Fan fits either way round (mirrored cable slots, ±26° / ±51°); retainer 126 × 126 × 4 mm with eight flexing pressure points; screw force on the bosses instead of the fan; keys on the retainer instead of the base; flat walls 1.25 mm at the top; air opening Ø 119 mm with chamfers; the source is a STEP file |

The files of version 5.1 (OpenSCAD source, STLs, views) are in the [state before version 6](https://github.com/thomasengeroff-dotcom/VentoSync/tree/695929387f536b96d95fe79a571cf234a7307e8f/3D-Print/AxiRev126-Adapter).
