# 🛋️ Comfort wizard: all functions made simple

[![Sprache: DE](https://img.shields.io/badge/Sprache-DE-red.svg)](../de/de_comfort-wizard.md)

**VentoSync can do a lot. The comfort wizard makes sure that you only see the simple side of it:** one function after the other, briefly explained, with a picture and the matching controls below. No previous knowledge needed. It is part of every unit's web dashboard since version 1.9.0, under the name `Komfort-Assistent`. The dashboard is in German, so this page gives the German labels with a translation.

<p align="center">
  <img src="../screenshots/comfort-wizard-overview.png" alt="Overview of all functions" width="32%" />
  <img src="../screenshots/comfort-wizard-night.png" alt="Night mode over the day" width="32%" />
  <img src="../screenshots/comfort-wizard-summer.png" alt="Summer cooling as a flow chart" width="32%" />
</p>

## How easy it is

1. Open `http://<device-ip>/` in the browser and tap **Assistent starten** on the card **Komfort-Assistent**.
2. Read what the function is good for and move the sliders. **The picture follows at once**, so you see the effect before you save anything.
3. **Speichern & weiter** saves the values and goes on. Skip whatever you do not care about with **Weiter**.

There is little you can do wrong: everything has sensible defaults, a tap on *Standard* brings them back, and the wizard asks before it discards changes.

**What every screen looks like**

| Part | What you see |
| :--- | :--- |
| One sentence | what the function is good for |
| Explanation | how it works, without jargon |
| Picture | chart or flow chart with your values, often with the current reading |
| Settings | sliders and switches with a recommendation and the default |
| Note | only appears when the function currently has no effect, for example because a sensor is missing |

**RAUMWEIT** (room-wide) applies to all units of the room, you set it only once. **NUR DIESES GERÄT** (this device only) is set on each unit separately.

The pictures on this page show a simulated unit with the SGP41 board. Some functions are switched on there for illustration.

## All functions

| Group | Functions |
| :--- | :--- |
| Air on demand | [Fan levels](#fan-levels) · [Fresh air by CO2](#fresh-air-by-co2) · [Protection against humidity](#protection-against-humidity) · [CO2 intensive ventilation](#co2-intensive-ventilation) · [NOx boost](#nox-boost) |
| Quiet and operation | [Night mode](#night-mode) · [Choosing a level by hand](#choosing-a-level-by-hand) · [More air when someone is there](#more-air-when-someone-is-there) · [Cross-ventilation with a timer](#cross-ventilation-with-a-timer) · [Child lock](#child-lock) · [Brightness of the LEDs](#brightness-of-the-leds) |
| Summer, air conditioning and windows | [Summer cooling](#summer-cooling) · [Coordination with the air conditioner](#coordination-with-the-air-conditioner) · [Window guard](#window-guard) |
| Absence | [Vacation mode](#vacation-mode) |

## Air on demand (`Luft nach Bedarf`)

### Fan levels

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-levels.png" alt="Screen: Fan levels" width="100%" /></td>
<td valign="top">

**Sets how quiet and how strong the smart automatic mode may be.**

The automatic mode picks the level itself and always stays between the two limits. The picture shows the levels it may use and the one running now.

Name in the wizard: `Lüfterstufen`

**Settings**

- **Min. Stufe** (lowest level): 1 to 3, default 2
- **Max. Stufe** (highest level): 5 to 10, default 7

More: [Smart automatic mode](en_smart-automatic-logic.md)

</td>
</tr>
</table>

### Fresh air by CO2

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-co2.png" alt="Screen: Fresh air by CO2" width="100%" /></td>
<td valign="top">

**Above this CO2 value the automatic mode ventilates more.**

The higher the value and the longer it stays too high, the stronger the ventilation. Afterwards it goes back down. The curve shows which level runs at which value.

Name in the wizard: `Frische Luft nach CO2`

**Settings**

- **CO2-Grenzwert** (threshold): 400 to 2000 ppm, default 1000 ppm

**Needs:** A sensor board in the room (SCD43 or SGP41).

More: [CO2 control](en_co2-control.md)

</td>
</tr>
</table>

### Protection against humidity

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-humidity.png" alt="Screen: Protection against humidity" width="100%" /></td>
<td valign="top">

**If the air gets too humid, the automatic mode ventilates more and helps to prevent mould.**

It first checks whether the outdoor air is drier, because on muggy days ventilating would only make the room more humid. If it stays very humid for 2 hours, you get a warning.

Name in the wizard: `Schutz vor Feuchte`

**Settings**

- **Feuchte-Grenzwert** (threshold): 40 to 100 %, default 60 %
- **Warnung ab** (warning from): 60 to 85 %, default 70 % (this device only)

**Needs:** A sensor board; for the comparison with outdoors, the outdoor humidity from Home Assistant.

More: [Humidity management](en_humidity-management.md)

</td>
</tr>
</table>

### CO2 intensive ventilation

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-co2-boost.png" alt="Screen: CO2 intensive ventilation" width="100%" /></td>
<td valign="top">

**Helps when many people are in the room and normal ventilation is not enough.**

If the CO2 value stays above the start value for 15 minutes although the fan already runs strongly, the air flows through the room in one direction. At the target value or after the maximum duration, heat recovery resumes.

Name in the wizard: `CO2-Intensivlüftung`

**Settings**

- **Startwert** (start): 1000 to 2000 ppm, default 1200 ppm
- **Zielwert** (target): 600 to 950 ppm, default 800 ppm
- **Höchstdauer** (maximum duration): 30 to 120 min, default 60 min

**Needs:** A sensor board in the room.

More: [CO2 intensive ventilation](en_smart-automatic-logic.md#10-co2-intensive-ventilation-since-140)

</td>
</tr>
</table>

### NOx boost

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-nox-boost.png" alt="Screen: NOx boost" width="100%" /></td>
<td valign="top">

**Ventilates briefly and strongly when combustion gases are in the air.**

Gas stoves, fireplaces and candles produce nitrogen oxides. When the sensor detects them, the whole room runs at the highest automatic level, for 60 minutes at most. If the gases come from outdoors, it stops.

Name in the wizard: `NOx-Stoßlüftung`

**Settings**

- **NOx-Stoßlüftung:** on or off, default off
- **Schwelle** (threshold): index 20 to 100, default 20 (this device only)

**Needs:** The SGP41 + SHT45 board. Without it this step is left out.

More: [NOx boost](en_smart-automatic-logic.md#8-nox-boost-sgp41--sht45-board-since-01038)

</td>
</tr>
</table>

## Quiet and operation (`Ruhe und Bedienung`)

### Night mode

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-night.png" alt="Screen: Night mode" width="100%" /></td>
<td valign="top">

**Keeps the ventilation quiet at night, even if the automatic mode would like to do more.**

Between start and end it runs at most at the chosen level. Only from 2000 ppm CO2 may it ventilate more, until the value is down to 1700 ppm. The picture shows the course from noon to noon, with and without night mode.

Name in the wizard: `Nachtbetrieb`

**Settings**

- **Nachtbetrieb:** on or off, default off
- **Beginn / Ende** (start / end): default 22:00 to 06:00
- **Höchste Stufe in der Nacht** (highest level at night): 1 to 5, default 3

More: [Night mode](en_smart-automatic-logic.md#11-night-mode-nachtbetrieb-since-180)

</td>
</tr>
</table>

### Choosing a level by hand

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-manual-level.png" alt="Screen: Choosing a level by hand" width="100%" /></td>
<td valign="top">

**How long your own level applies before the automatic mode takes over again.**

If you choose a level on the unit, in the browser or in Home Assistant, the whole room follows it. After this time the automatic mode continues by itself, there is nothing to reset.

Name in the wizard: `Stufe von Hand wählen`

**Settings**

- **Dauer** (duration): 30 to 300 min, default 60 min

More: [Level override](en_smart-automatic-logic.md#7-level-override-level-button)

</td>
</tr>
</table>

### More air when someone is there

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-presence.png" alt="Screen: More air when someone is there" width="100%" /></td>
<td valign="top">

**In the modes without automatic control the room ventilates more strongly or more quietly while someone is there.**

A positive value brings more fresh air, a negative one more quiet. The smart automatic mode does not use it, it already notices people by the CO2 value.

Name in the wizard: `Mehr Luft bei Anwesenheit`

**Settings**

- **Anpassung** (offset): −5 to +5 levels, default 0 (off)

**Needs:** At least one unit with a radar sensor in the room.

More: [Operation & settings](en_control-and-settings.md)

</td>
</tr>
</table>

### Cross-ventilation with a timer

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-cross-ventilation.png" alt="Screen: Cross-ventilation with a timer" width="100%" /></td>
<td valign="top">

**How long cross-ventilation (`Durchlüften`) runs when you start it by hand.**

The air flows through the room in one direction. Afterwards the room returns by itself to the mode that ran before.

Name in the wizard: `Durchlüften mit Timer`

**Settings**

- **Dauer** (duration): 0 to 120 min, default 30 min, 0 = no time limit

More: [Operating modes](en_operating-modes.md)

</td>
</tr>
</table>

### Child lock

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-child-lock.png" alt="Screen: Child lock" width="100%" /></td>
<td valign="top">

**Locks the buttons on the unit so that nobody changes the ventilation by accident.**

Browser and Home Assistant keep working. On the unit itself, hold the mode button for 5 seconds to switch the lock.

Name in the wizard: `Kindersicherung`

**Settings**

- **Tasten sperren** (lock buttons): on or off, default off (this device only)

More: [Child lock](en_child-lock-implementation.md)

</td>
</tr>
</table>

### Brightness of the LEDs

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-led-brightness.png" alt="Screen: Brightness of the LEDs" width="100%" /></td>
<td valign="top">

**How bright the LEDs on the unit may be at most.**

The LEDs on the panel show the level and the operating mode. In a bedroom the light is quickly annoying, in a hallway it may be brighter. Part of the wizard since version 1.10.0.

Name in the wizard: `Helligkeit der Anzeigen`

**Settings**

- **Helligkeit** (brightness): 5 to 100 %, default 80 % (room-wide)

</td>
</tr>
</table>

## Summer, air conditioning and windows (`Sommer, Klima und Fenster`)

### Summer cooling

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-summer.png" alt="Screen: Summer cooling" width="100%" /></td>
<td valign="top">

**Brings cool night air into the room on warm days.**

If it is too warm indoors and at least 1.5 °C cooler outdoors, the automatic mode skips the heat recovery. The flow chart shows live which conditions are met.

Name in the wizard: `Sommerkühlung`

**Settings**

- **Kühlen ab einer Raumtemperatur von** (cool from a room temperature of): 18 to 30 °C, default 22 °C

**Needs:** Home Assistant with `binary_sensor.sommerbetrieb`.

More: [Summer cooling](en_smart-automatic-logic.md#4-summer-cooling-bypass-simulation)

</td>
</tr>
</table>

### Coordination with the air conditioner

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-climate.png" alt="Screen: Coordination with the air conditioner" width="100%" /></td>
<td valign="top">

**While the air conditioner runs, the automatic mode ventilates less so that the cool air stays in the room.**

A higher CO2 threshold and a lower maximum level apply. With very bad air or a risk of mould the automatic mode lifts these limits.

Name in the wizard: `Klima-Koordination`

**Settings**

- **Klima-Koordination:** on or off, default off
- **CO2-Grenzwert** (threshold): 800 to 1500 ppm, default 1200 ppm
- **Max. Stufe** (highest level): 1 to 5, default 3
- **Volle Lüftung wieder ab** (full ventilation from): 1200 to 2000 ppm, default 1500 ppm

**Needs:** Home Assistant with the action `set_ac_active`.

More: [Smart climate control](en_smart-climate-control.md)

</td>
</tr>
</table>

### Window guard

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-window.png" alt="Screen: Window guard" width="100%" /></td>
<td valign="top">

**The ventilation pauses while a window is open.**

The fans stop after 5 seconds and continue once the window is closed. Single units can be excluded.

Name in the wizard: `Fenstersperre`

**Settings**

- **Bei diesem Gerät ignorieren** (ignore on this device): on or off, default off (this device only)

**Needs:** Home Assistant with a window contact and the action `set_window_open`.

More: [Setting up the window guard](en_window-guard-ha-setup.md)

</td>
</tr>
</table>

## Absence (`Abwesenheit`)

### Vacation mode

<table>
<tr>
<td width="42%" valign="top"><img src="../screenshots/comfort-wizard-vacation.png" alt="Screen: Vacation mode" width="100%" /></td>
<td valign="top">

**While you are away the ventilation runs economically and still protects against humidity.**

The whole room changes to the chosen mode. Afterwards mode and level are as before.

Name in the wizard: `Urlaubsmodus`

**Settings**

- **Betriebsart im Urlaub** (mode): default `Stoßlüftung` (boost ventilation)
- **Lüfterstufe im Urlaub** (level): 1 to 10, default 1

**Needs:** Home Assistant with `input_boolean.ventosync_vacation_mode`.

More: [Setting up the vacation mode](en_vacation-mode-ha-setup.md)

</td>
</tr>
</table>

## At the end: everything at a glance

<p align="center">
  <img src="../screenshots/comfort-wizard-summary.png" alt="Summary with all functions" width="42%" />
</p>

The last screen shows what is set now. A tap on a function leads straight back to it. **Übersicht** (overview) opens this list from every step.

## Good to know

- The wizard never starts by itself and changes nothing that you do not save.
- It only shows functions that your unit has.
- The functions under *Air on demand*, night mode, the level by hand, summer cooling and the coordination with the air conditioner work in **Smart-Automatik**. If the room runs in another mode, one tap in the wizard switches it.
- The same values are still available under *Einstellungen* (settings) on the dashboard and in Home Assistant.
- Room, device ID and phase belong to the first setup, see the [setup wizard](en_local-web-dashboard.md#-setup-wizard-01056).
