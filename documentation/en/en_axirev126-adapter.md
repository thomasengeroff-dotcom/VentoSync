# 🌀 3D-Printed Adapter for the ebm-papst AxiRev 126

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_axirev126-adapter.md)

The **ebm-papst AxiRev 126** (type AR126-00253, 12 V, 4-pin PWM with tacho) can replace the original VentoMaxx fan
(ebm-papst VarioPro 4412 F/2 GLL, 119 × 119 × 25 mm). It is round (Ø 126 mm) and does not fit the four screw holes of the
original fan, so it is held by a 3D-printed adapter. The adapter is screwed to the shell of the ceramic core at the
four screw points of the old fan — with longer screws (**M4 × 75 mm, hexagon socket head**).

Select the fan in the firmware with **Lüftertyp** = *ebm-papst AxiRev 126* — see
[Fan types](en_hardware-and-wiring.md#fan-types-lüftertyp) for the level profile and the PWM calibration.

![AxiRev 126 in the 3D-printed adapter on the ceramic core](../../3D-Print/AxiRev126-Adapter/AxiRev126-Adapter-montiert.jpg)
*AxiRev 126 in the adapter on the ceramic core (prototype print).*

---

## 📁 Files

All files are in [`3D-Print/AxiRev126-Adapter/`](../../3D-Print/AxiRev126-Adapter/):

| File | Content |
| :--- | :--- |
| `axirev126_adapter.scad` | Parametric OpenSCAD source (version 5.1) — all dimensions below are parameters |
| `axirev126_base.stl` | Base part: floor plate, fan pocket, screw bosses, anti-rotation features |
| `axirev126_retainer.stl` | Retainer (clamping plate) |
| `axirev126_pad.stl` | Optional TPU decoupling plate under the base (not needed on a foam mount) |
| `views/` | Rendered views (annotated top view, details, exploded view) |

Render the STLs yourself: open the `.scad` in OpenSCAD, set `part` to `"base"`, `"retainer"` or `"pad"`, render (F6)
and export as STL. `part = "assembly"` shows a preview of the whole stack with a fan dummy.

---

## 🧱 Construction

Stack, seen from the shell of the ceramic core:

1. **Foam rubber** (soft, insulating and sound-absorbing) — *or* the optional TPU plate `pad`
2. **Base** — floor plate with the air opening, fan pocket, four screw bosses with ribs, anti-rotation walls and keys
3. **AxiRev 126** — sits directly on the floor plate (no gaskets)
4. **Retainer** — flat plate that presses the fan onto the floor plate

All parts are held by the same four screws. The pocket is **0.2 mm lower than the fan** (26.2 mm vs. 26.4 mm), so the
retainer always clamps the fan firmly. Vibration decoupling is done by the foam the adapter is mounted on, which is why the
TPU gaskets of earlier versions were dropped.

![Exploded view](../../3D-Print/AxiRev126-Adapter/views/12_explosion.png)

### Anti-rotation

The fan reverses its direction every 50–70 s in heat-recovery mode. So that the reaction torque cannot turn it in the
pocket, the base copies the shape of its housing:

- **Flats (top / bottom):** the AxiRev housing is flattened to 123 mm. The base has a straight wall at each flat
  (0.2 mm clearance per side).
- **Notches (left / right):** the housing has a 5 mm notch on each side (measured on the fan). A key on the floor plate
  engages each notch.

This also fixes the position of the fan wires (see [Orientation & cable slots](#-orientation--cable-slots)).

![Annotated top view of the base](../../3D-Print/AxiRev126-Adapter/views/01_draufsicht.png)
*Top view of the base — light: floor plate, dark: section 5 mm above the floor.*

---

## 📐 Specification — Adapter (version 5.1)

| Feature | Value | Parameter |
| :--- | :--- | :--- |
| Base, outside | **125 × 125 mm**, corner radius 1.5 mm | `recess_w`, `side_buffer`, `base_shrink` |
| Base, height | **29.2 mm** (3.0 mm floor + 26.2 mm pocket) | `floor_t`, `fan_h`, `clamp` |
| Fan pocket | Ø 127 mm (fan Ø 126 + 1 mm), height 26.2 mm | `fit_clear`, `clamp` |
| Clamping | 0.2 mm (fan 26.4 mm, pocket 26.2 mm) | `clamp` |
| Pocket wall | 2.4 mm, open at the notch sides (window ±15.9°) | `wall`, `min_wall` |
| Flat walls (top / bottom) | at 123.4 mm, **0.8 mm** thick | `fan_flat`, `flat_clear` |
| Keys (left / right) | 4.6 mm wide × 0.7 mm radial × 12 mm high | `notch_w`, `key_clear`, `notch_depth`, `key_gap`, `key_h` |
| Cable slots | **−26° and −52°** (0° = 3 o'clock), 7 mm wide, full height, open at the top | `cable_angles`, `cable_w`, `fan_flipped` |
| Slot −26° | open up to the window (no narrow ring stub) | `slot_merge` |
| Air opening (floor plate) | Ø 116 mm — the fan's outer ring (inner Ø ≈ 118 mm) rests on the floor plate, which projects 1 mm further inwards | `bore_d` |
| Screw holes | Ø 4.5 mm, pitch 104.8 mm (4400 series), bosses Ø 10 mm | `hole_d`, `hole_pitch`, `boss_d` |
| Retainer | **128 × 128 × 3 mm**, opening Ø 118 mm | `retainer_t`, `airflow_d` |
| TPU plate (optional) | 125 × 125 × 1.5 mm | `decouple_t` (0 = without) |
| Base + retainer | 32.2 mm (+ foam or TPU plate) | — |
| Screws | 4 × **M4 × 75 mm**, hexagon socket head (ISO 4762 / DIN 912) | — |

**Shell of the ceramic core:** square recess 130 × 130 mm, 12 mm deep.

**Screws:** the stack is higher than the old fan (25 mm), so the original fan screws are too short. Use four
**M4 × 75 mm screws with hexagon socket head** (cylinder head, e.g. ISO 4762 / DIN 912), galvanised or stainless steel.

**Material:** base and retainer in ASA or PETG (warm air, UV-stable enough), the optional plate in TPU 95A.
**Print orientation:** all parts flat, the base with the floor plate down. The flat walls are 0.8 mm thick — print them
with at least two perimeters (0.4 mm nozzle).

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

The adapter is laid out for this orientation:

- **Rotor side up**, towards the retainer; the strut side with the label lies on the floor plate.
- Flats at the top and bottom, notches left and right (on the keys).
- The wires leave through the slots at −26° / −52°.

To mount the fan the other way round (label side towards the retainer), set `fan_flipped = true` — the cable slots are
then mirrored to +26° / +52° — and render the base again.

![Cable slots with fan](../../3D-Print/AxiRev126-Adapter/views/06_detail_kabelschlitze.png)

---

## 🔧 Assembly

1. Glue or place the foam (or the TPU plate) on the shell of the ceramic core.
2. Put the base on it, floor plate down.
3. Insert the fan with the rotor side up: flats on the flat walls, notches on the keys, wires in the cable slots.
4. Put the retainer on top and tighten the four M4 × 75 mm screws evenly until the retainer rests on the fan — do not overtighten,
   the clamping is only 0.2 mm.
5. Select **Lüftertyp** = *ebm-papst AxiRev 126*. If the device blows out during its supply phase, the fan has to be
   turned over — do not swap the phase (see [Fan types](en_hardware-and-wiring.md#fan-types-lüftertyp)). With this
   adapter that means a base rendered with `fan_flipped = true`, otherwise the wires no longer meet the cable slots.

---

## ⚠️ Check before printing

Values marked with `(!)` in the `.scad` are taken from the drawing or estimated — measure them:

| Parameter | Value | Why |
| :--- | :--- | :--- |
| `notch_depth` | 1.4 mm | Depth of the side notches; the keys only engage 0.7 mm |
| `fan_ring_id` | 118 mm | Inner edge of the fan's outer ring (only for the preview) |
| `hole_pitch` | 104.8 mm | Screw pitch of the shell |
| `recess_r` | 4 mm | Corner radius of the recess in the shell |

**Limits of the 125 mm base:**

- At the flats there is only 1 mm between the fan (61.5 mm from the centre) and the outer edge (62.5 mm) — the flat
  walls cannot be thicker than 0.8 mm.
- At the notch sides the fan (Ø 126) is 0.5 mm wider than the base; there is no pocket wall there, only the keys.
- The retainer keeps its 128 mm: it sits above the recess of the shell.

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
