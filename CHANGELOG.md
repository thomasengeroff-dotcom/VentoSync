# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.11.1] - 2027-01-01

### Removed

- **Settings file of the web dashboard:** the buttons *Als Datei sichern* and *Aus Datei* (with *Als Text kopieren*) and *Aus Datei übernehmen* in
  step 3 of the setup wizard are gone. Since 1.11.0 the settings are transferred directly between the devices (*Andere Geräte*), so the file of
  1.10.0 is no longer needed. Saved files can no longer be read. No change to the web endpoints or the ESP-NOW protocol.

## [1.11.0] - 2027-01-01

### Added

- **Transfer the settings directly between devices (`Einstellungen übertragen` → `Andere Geräte`, web dashboard):** the device finds the other
  VentoSync devices in the Wi-Fi network and lists them by floor and room. It can take over the settings of one of them (with the known
  preview of old and new values) or transfer its own to single devices or whole rooms. The progress is shown per device, a device counts as
  finished only after its values were read back, unreachable devices can be repeated, and the transfer can be undone. The setup wizard offers
  it as well (step 3). The file of 1.10.0 stays available; operating mode, name, room, device ID, phase, fan type and keys are never transferred.
  Only the device whose page is used needs this version. Not tested on real hardware yet.
- Web server: `GET /house` (the other devices, found over mDNS) and `/peer` (passes `/state`, `/meta` and single settings on to one of them).
  Requests go only to devices the search has found, other web sites stay locked out as before. No change to the ESP-NOW protocol.

### Changed

- The buttons of `Einstellungen übertragen` are now called *Als Datei sichern*, *Aus Datei* and *Andere Geräte*.

## [1.10.0] - 2027-01-01

### Added

- **Transfer the settings to other devices (`Einstellungen übertragen`, web dashboard):** *Sichern* saves the settings of a device as a file
  (or copies them as text), *Übernehmen* takes them over on another device. Before anything changes, the page lists the differences with the
  old and the new value, and every line can be deselected. Afterwards it reads the values back and can undo the change. Settings a device
  does not have are skipped and named. The file never contains the operating mode, name, floor, room, device ID, phase, fan type, outdoor
  sensor correction, room key or Wi-Fi data. The setup wizard offers the file as well (step 3). Works in the browser only: no change to the
  ESP-NOW protocol, and only the devices whose page is used need this version. Not tested on real hardware yet.
- **LED brightness on the web dashboard:** `Maximale LED Helligkeit` was only available in Home Assistant. It is now in the settings and a step
  of the comfort wizard (`Helligkeit der Anzeigen`), so it is part of the transfer too.

### Changed

- The setup wizard and the transfer repeat a request up to five times while the device is busy, instead of giving up at once.

## [1.9.0] - 2027-01-01

### Added

- **Comfort wizard on the web dashboard (`Komfort-Assistent`, German):** leads through the extended settings one function at a time. Every
  step says in one sentence what the function does, explains it, shows it in a chart or flow chart that follows the values
  while they are changed, and has the settings below it. Functions: fan levels, CO2, humidity, CO2 intensive ventilation, NOx boost
  (SGP41 board only), night mode, level by hand, presence, `Durchlüften` timer, child lock, summer cooling, Klima-Koordination, window guard
  and vacation mode. It says when a function has no effect because of the mode or a missing sensor. Each function can also be opened
  directly from the overview. The setup wizard and the settings list are unchanged.
  Guide with pictures of every screen: `documentation/en/en_comfort-wizard.md` (German: `documentation/de/de_comfort-wizard.md`).
- `/meta` also lists the factory defaults of the presence offset, the humidity warning and the Klima-Koordination.

## [1.8.0] - 2026-12-31

**Flash all devices of a room together:** the ESP-NOW protocol is now v19, devices with an older version do not
understand each other.

### Added

- **`Nachtbetrieb` (night mode):** between two times the Smart-Automatik runs at most at a chosen level, so that it stays quiet at night
  even if the CO2 rises above its threshold. Four room-wide settings: `Nachtbetrieb` (switch, off by default), `Nacht Stufe` (1 to 5,
  default 3), `Nacht Beginn` (22:00) and `Nacht Ende` (06:00), in Home Assistant, on the web dashboard and in the setup wizard.
  The limit is lifted at 2000 ppm CO2 until the value is back at 1700 ppm, and during a strong NOx event. A level chosen by
  hand still applies, and the manual modes are not limited. Without a valid time of day there is no limit. Not tested on real hardware yet.

- **Reminder 14 days before the filter change:** a push message in Home Assistant, once per filter, so that a new filter can be
  bought in time. If Home Assistant is offline, the message follows later. New binary sensor `Filter bald fällig`; the web dashboard shows the same
  notice. The filter alarm itself is unchanged (365 days of operation or 3 years), and so is the reset after the change.

### Changed

- **`Durchlüften` returns to the previous mode** when `Durchlüften Dauer` has expired, no longer always to heat recovery (part of issue #59):
  from Smart-Automatik back to Smart-Automatik, from `Aus` back to `Aus`. A mode counts as previous after 10 seconds, so the modes passed
  with the Mode button on the way do not count. All devices of the room return to the same mode, also after a reboot. During the
  vacation mode it is still heat recovery. As before, a duration of 0 ventilates without a time limit.
- **Time zone:** without Home Assistant the devices use German time including daylight saving time (until now UTC in the releases). With
  Home Assistant its time zone applies. Own builds change it with the substitution `timezone`.

## [1.7.2] - 2026-12-31

Result of a complete code review. **Flash all devices of a room** so that the fixes work room-wide (no protocol change, a room
keeps running while it is updated). Check `Durchlüften Dauer` once afterwards.

### Fixed

- **Variants with the SGP41 board skipped the boot sequence.** The start-up block of the sensor package replaced all others, so the
  initialisation, the room search at start, the enabling of the panel LEDs and, on PCB v1.0, the switch to the external antenna did not run.
- **Overheating protection.** At 60 °C the device went into deep sleep. Without the control signal the fan could then run at full speed
  instead of standing still, and on waking everything started over. Now the device stays on and holds the fan at standstill for at least
  60 minutes and until the board is below 48 °C, in every mode. No efficiency is calculated meanwhile. The Master LED keeps blinking and `Automatik-Status` shows the reason.
- The board temperature is measured every 15 s instead of reported every 5 minutes. A failed sensor (BMP390) no longer keeps its last
  value; after 5 minutes without values a push message reports that the overheating protection does not work.
- **Short full-speed burst at start-up:** the fan output now starts at standstill.
- **`Durchlüften Dauer` and `Sync Intervall` were lost.** A value taken over from another device was not saved, so after a reboot
  the Master could reset the room to the old one. A duration set in another mode did not reach the room, and one of 0 (continuous) could be
  lost. The duration no longer cuts off the summer cooling or the CO2 intensive ventilation.
- **Devices that lost each other find each other again.** After a radio outage in one direction, or one that made both sides drop the other,
  mode changes no longer arrived. A device that is moved to another room now finds all of its devices at once, and a
  Wi-Fi reconnect no longer brings back an outdated device list.
- **Level override and CO2 emergency:** a slave that rebooted meanwhile could run at another level than the Master.
- **Smart-Automatik after a sensor failure:** the integral grew during the outage, so the fan ran too high afterwards.
- **Home Assistant offline:** `sommerbetrieb` and the outdoor humidity are used for another 15 minutes only, no longer indefinitely.
  The humidity demand starts fresh once the outdoor humidity is back.
- **Fan entity in Home Assistant:** it always shows the preset again, and switching it on no longer jumps to 100 %.
- **Filter reset without internet time:** the running time of the last hours was added again and an invalid date could be stored, which
  triggered the filter alarm.
- **Master LED:** no false "partner device lost" with a `Sync Intervall` of 3 to 5 minutes; small brightness changes and a changed device ID
  take effect at once.
- **Bluetooth proxy variant:** an enabled proxy starts again after a reboot.
- **Web dashboard:** rows no longer keep an outdated value, a stalled answer no longer blocks the page, and the event log is read
  again after a restart of the device. Device number, floor, room and phase are updated within a second.
- **MQTT variant:** its online update used the file of the variant without MQTT and would have removed MQTT.

### Changed

- **Releases** are published only once all files are uploaded; a re-run completes an interrupted one, and an older version no longer
  becomes *latest*. Renamed files are checked with both names when deciding whether to build.
- **VentoMaxx analyser firmware:** OTA uploads are encrypted with the API key instead of the old password. A device already flashed may need
  one USB flash.
- Tests for all of these cases in the device simulation.

### Removed

- `print_size.cpp` (unused).

## [1.7.1] - 2026-12-28

### Fixed

- **`Temp. Zuluft (nach WRG)` read too warm.** The indoor sensor also picks up room heat while the supply air passes it: over three hours it
  showed 1.1 to 1.7 K more warming than the extract air had lost in the same ceramic. The share `Außenfühler Wärmeeinfluss` of 1.7.0 is now
  removed from this value too. With a share of 19 to 31 % it drops by 0.4 to 0.8 K at 9 °C outdoors. With 0 % nothing changes.
- The efficiency does not change (the same share on both temperatures cancels out), nor does the recovered energy. `Temp. Abluft (Innen)`
  needs no correction.

## [1.7.0] - 2026-12-28

### Added

- **Correct outdoor temperature.** In heat recovery the outdoor sensor of the unit reads too warm, because every exhaust phase heats the
  unit: about 8 K at 0 °C, 4.5 K at 6 °C and 1 K at 12 °C (one V-WRG, 41 days, compared with the outdoor sensor of a heat pump). The new
  entity `Außentemperatur` corrects this:
  - **Reference from Home Assistant** (optional): create `sensor.outdoor_temperature`, e.g. from the heating or a weather service. The
    device uses it and learns meanwhile how much its own sensor is off.
  - **Without Home Assistant** the device keeps correcting its sensor with the learned value. It can also be set by hand with
    `Außenfühler Wärmeeinfluss` (0–60 %, per device). The default 0 % means no correction, so nothing changes without a calibration.
  - `Außentemperatur Quelle` shows where the value comes from.
- Frost protection for units without NTCs (`nosensor` variants), if Home Assistant provides the reference.

### Changed

- Frost protection, summer cooling, dehumidification, the humidity warning, the device page and its 24 h history use `Außentemperatur`.
  `Temp. Zuluft (Außen)` stays the uncorrected reading.
- The heat recovery efficiency still uses the measured temperatures and does not change.

### Fixed

- **The frost protection could miss frost.** During the 41 days measured, the hourly mean of the outdoor sensor never fell below 4.9 °C,
  although it was colder than 3 °C for about 250 hours. With a reference or a calibrated sensor the thresholds of 2 °C and −10 °C apply to
  the real outdoor temperature.

## [1.6.0] - 2026-12-27

### Added

- **Fan monitoring for the ebm-papst AxiRev 126.** The device compares the measured with the commanded speed and reports a fan that
  stands still (blocked, broken or no speed signal) after about 2 to 3 minutes in heat recovery, and one that runs below 60 % of its
  speed after 3 minutes of judged running time. The message disappears by itself once the fan runs properly for 2 minutes.
  - Home Assistant: new entities `Lüfter Störung` (problem) and `Lüfter Status` (finding in plain text).
  - Push message on a fault and on the all-clear via `notify.notify`. The device must be allowed to perform Home Assistant actions
    (ESPHome integration → device → Configure).
  - Web dashboard: tag *Lüfter-Störung*, the finding in the *Wartung* card and an entry in the event log. `/state` has the new keys
    `fan_fault` and `fan_status`.
- The original VentoMaxx fan has no speed signal and cannot be monitored; `Lüfter Störung` stays *unknown* there.
- **Push message when a sensor fails** (variants with a sensor board), with an all-clear once it works again. The SHT45 of the SGP41 board
  is now monitored too: new entity `Temperatur-/Feuchtesensor Störung`. Web dashboard: tag and entry in the event log.
- **Humidity warning** (variants with a sensor board): `Hohe Luftfeuchtigkeit` turns on after 2 hours at or above the new per-device setting
  `Feuchte-Warnung ab` (60–85 %, default 70 %), 5 points earlier below 5 °C outdoors. The push message says whether ventilation
  helps at the moment and comes at most once in 24 hours. Web dashboard: tag, setting and entry in the event log.
- **Blink code 1×** on the Master LED for a failed sensor or fan of this device: dimmed (10 %), for one hour, then only after a key press.

### Changed

- **The blinking for an open window is now very dim** (3 %). It always used full brightness, because the blink effect ignored the
  brightness set by the firmware.
- **Order of the blink codes**: overheating now comes first, then the device's own sensor or fan, the partner device, Wi-Fi and the open
  window. Until now a missing partner device hid the overheating warning.

### Notes

If the AxiRev is selected but its white tacho wire is not connected, the device now reports a fault. The ESP-NOW protocol is unchanged
by this release. Checked with unit tests, simulated devices and a browser, not yet on a real device with a blocked fan or a failed
sensor.

## [1.5.1] - 2026-12-27

### Fixed

- **Heat recovery efficiency was too high.** The device showed 95 to 100 %; the same readings (level 1, 10 °C outdoors) give about
  90 % with the corrected calculation. `Temp. Zuluft (nach WRG)` and `WRG Energie (Zyklus)` were slightly too high for the same
  reasons.
  - The supply air temperature was up to 30 s old, so the warm room air of the exhaust phase was still counted at the start of
    every supply phase. It is now read every 5 s.
  - The indoor NTC follows the air with a lag of about 12 s and read the cooling supply air too warm. The device now measures this lag
    in every exhaust phase and removes the error.

### Changed

- **`WRG Effizienz` (device page and Home Assistant) is the mean of the last 5 supply phases** instead of the running value of the
  current phase, which started at 100 % every time. It appears after the first complete supply phase and is *unknown* outside heat
  recovery, as is `WRG Effizienz (Zyklus)`.
- Only complete supply phases in heat recovery count. Until now, phases of `Durchlüften` and `Stoßlüftung` could also end up in
  `WRG Effizienz (Zyklus)` and `WRG Energie (Zyklus)`.

The ESP-NOW protocol is unchanged by this release. Checked with recorded readings of one device, unit tests and simulated devices, not
yet on a real device. The efficiency can still read too high if the housing warms the indoor NTC; this needs a reference measurement.

## [1.5.0] - 2026-12-27

### Added

- **Animated air flow on the device page.** The top card of the web dashboard now shows the room in section: outdoors, the wall with
  up to six units of the room, and the room itself. The air streams follow the real direction, temperature and fan level of each
  unit, the fans turn, and a countdown shows when the direction changes. Four key figures follow below: CO2, heat recovery,
  temperature of the arriving supply air and fan level. The animation runs in the browser and puts no load on the device.
- **Event log.** The new card *Ereignisprotokoll* shows with the time what happened last: mode changes, reasons of the automatic,
  window, vacation, filter change, Wi-Fi outages and devices of the room that dropped out or came back. The device keeps the last
  100 events in RAM only (~1.2 KB, nothing is written to flash); the log starts over after a restart.
- **Excel download of the readings.** *Excel herunterladen* in *Graphen & Verlauf* saves the history of the device (up to 24 hours,
  one value per 5 minutes) with statistics, events and device data as an `.xlsx` file, created in the browser without internet.
- New endpoint `GET /log`; `/state` has the new keys `log_total`, `swap_s` and `swap_left_s`.

### Changed

- **New look of the device page:** calmer dark palette, larger figures, switches instead of check boxes, wider layout on a PC and a
  layout for phones. All functions and settings are still there. The page takes ~46 KB in flash (was ~31 KB).

The ESP-NOW protocol is unchanged by this release. Tested with unit tests, simulated devices and a browser, not yet on a real device;
the Excel file was checked with LibreOffice, not with Microsoft Excel.

## [1.4.0] - 2026-12-27

> **Update all devices of a room.** The ESP-NOW protocol changes to v18: devices with 1.4.0 and older devices ignore each other
> until all of them are updated.

### Added

- **CO2 intensive ventilation (`CO2-Intensivlüftung`) in `Smart-Automatik`.** If the CO2 stays too high although the automatic
  already ventilates strongly, the room suspends heat recovery for a limited time and ventilates in one direction at the
  automatic's maximum level: one unit blows in, its partner out.
  - Starts after **15 minutes** at or above the start value while the fan level is in the upper half of the automatic's range
    (from level 5 by default).
  - Ends at the target value, at the latest after the maximum duration. After the maximum duration or a manual abort, at least
    **30 minutes** of heat recovery follow.
  - The device with the CO2 sensor decides, all devices of the room follow. If the sensor or its device fails, the room returns to
    heat recovery.
  - A mode change or a level override ends it. It does not run while the air conditioner is on (`Klima-Koordination`). Below 2 °C
    outdoors the units swap their direction as in `Durchlüften` (frost protection).
- **Three room-wide settings** in Home Assistant, the web dashboard and the setup wizard: `CO2-Intensivlüftung: Startwert`
  (1000–2000 ppm, default 1200), `CO2-Intensivlüftung: Zielwert` (600–950 ppm, default 800) and `CO2-Intensivlüftung: Höchstdauer`
  (30–120 min, default 60). There is no switch; a start value of 2000 ppm practically turns it off.
- **Status.** `Automatik-Status` shows for example `CO2-Intensivlüftung: 1250 ppm (Ziel 800) → Stufe 7`. `Automatik-Grund` and
  `Lüftung Ereignis` have the new key `co2_intensivlueftung`, and the web dashboard shows a tag.

### Changed

- **ESP-NOW protocol v18** (was v17): the packets carry the three settings and whether the sender's own CO2 sensor requests the
  intensive ventilation.
- The roadmap item "CO2 rescue" is implemented and removed from the roadmap.

Tested with unit tests and simulated devices, not yet on real units. Whether the one-way airflow lowers the CO2 faster than heat
recovery at the same level has not been measured yet.

## [1.3.0] - 2026-12-27

> **Update all devices of a room.** The ESP-NOW protocol changes to v17: devices with 1.3.0 and older devices ignore each other
> until all of them are updated.

### Added

- **Frost protection for the one-way modes.** In heat recovery the constant reversal keeps the ceramic core warm; in `Durchlüften`
  and `Stoßlüftung` the core of the supply unit only cooled down. The firmware now reacts to the outdoor temperature:
  - `Durchlüften` keeps running, but below **2 °C** the units of a room swap their direction in pairs every **15 minutes**, below
    **−10 °C** every **8 minutes**. Room air warms the cold core while the partner unit takes over the supply air. A unit without
    a partner alternates between supply and extract air on its own.
  - `Stoßlüftung` is shortened from 15 to **5 minutes** below **−10 °C**; the 2-hour schedule stays the same.
  - The summer cooling of `Smart-Automatik` ends below 2 °C.
  - It uses the lowest outdoor temperature measured by the NTC probes of the room. Devices without NTCs (`nosensor`) have no
    frost protection.
- **Notice in Home Assistant and on the web dashboard.** `Automatik-Status` shows for example
  `Frostschutz (-3,2 °C außen): Durchlüften wechselt alle 15 min die Richtung → Stufe 4`. `Automatik-Grund` and
  `Lüftung Ereignis` have the new key `frostschutz`, and the dashboard shows the tag *Frostschutz aktiv*.

### Changed

- **ESP-NOW protocol v17** (was v16): the packets carry the schedule of the direction swap.
- **Outdoor temperature in the manual modes.** Devices now also share their current outdoor temperature with the room in
  `Wärmerückgewinnung`, `Durchlüften` and `Stoßlüftung` instead of the last value from `Smart-Automatik`.

Tested with unit tests and simulated devices, not yet in real frost.

## [1.2.2] - 2026-12-26

### Fixed

- **Restart every 5 minutes without Wi-Fi.** While the router or Wi-Fi was down, every device that had been set up for a Wi-Fi
  restarted about every 5 minutes. The cause was `wifi: reboot_timeout: 5min`: ESPHome used to ignore it on devices with a
  fallback hotspot, but applies it to them since 2026.11, so VentoSync 1.1.5 to 1.2.1 were affected. The timeout is now off
  (`0s`), as it effectively was before. The device keeps ventilating and reconnects by itself when the Wi-Fi is back.
- **MQTT: restart every 15 minutes without a broker.** `packages/integration/mqtt.yaml` now sets `reboot_timeout: 0s`, so neither
  a broker nor a Wi-Fi outage restarts the device.

No ESP-NOW protocol change — devices can be updated individually.

## [1.2.1] - 2026-12-26

> **Before updating:** Home Assistant must be **2026.9.0 or newer**, otherwise it recreates the entities of the updated devices.
> **Going back** to a release up to 1.2.0 resets small stored values (switches, numbers, selects, room and device IDs) to their
> defaults. Update one device first.

### Changed

- **ESPHome 2026.12.2** (was 2026.11.2): CI, YAML lint, `upload_all.sh` and the guides. ESP32 builds now use ESP-IDF 6.1.1. It
  includes the [security update](https://esphome.io/blog/2026/12/11/critical-security-update-in-esphome-2026-11-3/) of the ESPHome
  tools (Python library `orjson`); according to ESPHome, device firmware was not affected.
- **ESP-NOW frame authentication without mbedtls.** ESP-IDF 6 removed the HMAC functions used so far. The device now uses the
  unit-tested implementation in `espnow_auth.h`. Frames are unchanged.
- **Web dashboard: Chart.js 4.6.4** (was 4.6.3), still pinned with a Subresource Integrity hash.

- **Bluetooth proxy variant without ESP-IDF log messages.** With ESP-IDF 6 the image no longer fitted its partition. Leaving out
  the log strings of ESP-IDF itself frees about 120 KB (image 1,921,248 / 2,031,616 B). ESPHome and VentoSync log as before.

No ESP-NOW protocol change — devices can be updated individually.

## [1.2.0] - 2026-12-26

The ready-made firmware can now be used by everyone: installable from the browser, without a key nobody knows, and with updates
that also work without Home Assistant.

> **Updating existing devices:** install this version with the update entity in Home Assistant. Afterwards Home Assistant asks
> **once per device** (*Settings → Devices & services*) to confirm that the encryption key was removed, and sets its own key.
> Entities, history and automations stay as they are. Until you confirm, the device is not available in Home Assistant; the
> ventilation keeps running.

### Added

- **Install from the browser.** The [web installer](https://thomasengeroff-dotcom.github.io/VentoSync/install/) flashes a new board over
  USB with Chrome or Edge: choose board and sensors, enter the Wi-Fi, done. It always offers the latest release.
- **Updates without Home Assistant.** The web dashboard shows new releases under *Gerät & System* with a link to the changes and
  installs them after a confirmation.
- **Own ESP-NOW room key.** Set or generate it in the setup wizard or under *Gerätekonfiguration → Raumschlüssel* (12–32
  characters, the same on all devices of the room). It keeps a neighbour's VentoSync with the same floor and room ID out and
  survives updates. Without one everything stays as before. The dashboard warns when a device with another key uses the same IDs.
- **Reset the Home Assistant key.** Button in the web dashboard for the case that Home Assistant was set up anew without a backup.

### Changed

- **No API key in the firmware.** Releases carried a fixed key that was never published, so only the maintainer could add them to
  Home Assistant. Home Assistant now generates a key per device on the first connection.
- **Direct uploads from the LAN** (`esphome run`, `upload_all.sh`) no longer need a key. A device that still runs ≤ 1.1.x rejects
  them; update it once with the update entity.
- `api_encryption_key` in `secrets.yaml` and the repository secret `API_ENCRYPTION_KEY` are no longer used. Your own build can still
  use a fixed key (README, *OTA Security*).

### Security / Stability

- **M-1:** the API key in the public release binaries was the same for every device and could be extracted. It is gone. In exchange
  the first Home Assistant in the network that connects to a new device sets the key, and firmware uploads from the LAN are
  accepted without a key: the LAN is the trust boundary, as for the web dashboard.

No ESP-NOW protocol change — devices can be updated individually.

## [1.1.10] - 2026-12-26

Five fixes for errors found with the device simulation, most of them in rooms with several devices.

### Fixed

- **Summer cooling no longer splits the room.** Every device decided about the summer bypass itself. With temperatures one
  degree apart, or `Sommerbetrieb` known to one device only, one device blew in one direction while the other one alternated.
  The Master now decides and the slaves take its mode over; a slave decides itself only without a reachable Master.
  Rooms in which `Sommerbetrieb` reaches only a slave no longer cool: enable the Home Assistant connection of the Master.
- **CO2 emergency with a running air conditioner.** After a lost packet one device could lift the fan cap while the other kept
  it, until the CO2 fell below the setpoint. Slaves now always run the Master's level, and the Master sends every
  level change at once instead of with the next heartbeat.
- **An override ended within about a second of its start** was restarted on that device by the Master's answer and
  held its level for the full duration. Heartbeats can no longer start an override for 5 s after its end.
- **A device whose fan kept its level against an override** (health emergency) broadcast the override level instead of its real one.
- **Mode change in the middle of a phase.** The fan switched from full extract to full supply air at once. It now slows down to
  standstill and accelerates in the new direction, at most 5 s each. Switching to `Aus` still stops it immediately.
- **Web dashboard: the original fan can be selected again.** `VentoMaxx Original (ebm-papst 4412)` was rejected as too long, so
  the way back from the AxiRev was only possible in Home Assistant.

No ESP-NOW protocol change — devices can be updated individually; update all devices of a room to get all fixes.

## [1.1.9] - 2026-12-25

### Fixed

- **A failed CO2 or VOC sensor is no longer shown as "Grundlüftung: kein Bedarf".** Without a sensor value the PID outputs 0,
  which looked like good air. A device whose sensor board has failed now shows `CO2-Sensor ausgefallen → Stufe 2` (`sgp41`
  variants: `VOC-Sensor ausgefallen`; `Automatik-Grund` and event `keine_daten`), as long as no other device in the room
  measures CO2. Rooms that never had a sensor board still show `Grundlüftung`. The fan level does not change.

### Added

- **Binary sensor `CO2-Sensor Störung`** (SCD43 variants) / **`VOC-Sensor Störung`** (`sgp41` variants): on when this device's
  sensor delivers no valid value for 5 minutes, i.e. about 7 minutes after a failure in operation. It also reports when another
  device keeps the room regulated. A device that runs a sensor variant without a sensor board shows a permanent failure — flash
  the matching variant.

No ESP-NOW protocol change — devices can be updated individually.

## [1.1.8] - 2026-12-25

### Fixed

- **Vacation mode switched while a device was off.** ESPHome does not run `on_press` / `on_release` for the first helper
  state after a boot. A device that was without power or restarting when the vacation ended therefore stayed in vacation
  mode; one that missed the start did not enter it. Every device now compares the helper with its stored vacation state
  once per second (`vacation_sync_with_ha()`), after a boot as soon as the room has answered (at most 15 s).
- A device that returns after the end of the vacation restores the saved mode and level only if the room is still in the
  vacation state. If the room has already moved on, it keeps the room's current mode and level.
- A Master that returns to a vacation started without it takes over the saved state of the leading device,
  so the end of the vacation restores the state from before it.

No ESP-NOW protocol change — devices can be updated individually; update all devices of a room to get all fixes.

## [1.1.7] - 2026-12-25

Four fixes for rooms with several devices, found with the new ESP-NOW device simulation.

### Fixed

- **Durchlüften timer after a restart.** A slave that restarted while the timer ran began again with the full duration,
  and a level change at that slave then changed the timer of the whole room. It now joins with the remaining time and
  keeps the configured duration (`VentilationStateMachine::sync_ventilation()`). Shortening the timer below the time
  already elapsed ends the mode in the whole room; before, the other devices started a new timer.
- **A returning Master no longer overwrites the room.** After a restart it broadcast its old mode and level about one
  second after the boot, before it had asked the room. It now holds its heartbeat back until a device has answered, at most
  15 s, and also joins a running Durchlüften timer or Stoßlüftung schedule. Without an answer it continues with its own
  state. Room-wide *settings* changed while the Master was off are still replaced by the Master's values.
- **Home Assistant fan card: commands no longer dropped.** For up to 3 s after a mode or level change in the room the card's
  commands were ignored. The loop guard now only covers the card update itself.
- **End of vacation without a Master.** Two slaves that restored at the same moment overwrote each other's level with the
  vacation level. Mode and level now go out in one packet (`SettingsSyncBatch`).
- `Lüfter Intensität` shows the level taken over from the room right after a restart.

### Added

- **Device simulation** (`tests/device_sim/`): complete devices run the real firmware code over a simulated ESP-NOW radio.
  170 tests of the communication, the Smart-Automatik, the hardware helpers and the dashboard server.
- **Tests of the dashboard page** in a browser (`tests/dashboard/`) and of the CI scripts (`tests/python/`).
- **CI fails below 90 % test coverage** of the C++ code (`tests/coverage.sh`) and of the page's script.

No ESP-NOW protocol change — devices can be updated individually; update all devices of a room to get all fixes.

## [1.1.6] - 2026-12-20

Refactoring from the tech-debt review (phases 1–3): one registry for the room-wide settings, the Smart-Automatik level
decision as a tested pure function, Chart.js pinned. Little visible behaviour change; the fixes are listed under *Fixed*.

### Fixed

- **Room-wide values from other devices only inside the HA slider ranges.** `handle_config_sync()` took over the
  Smart-Automatik CO2 setpoint from 400 to 5000 ppm (slider 400–2000) and the humidity setpoint from 0 % (slider 40–100):
  a peer could set a value Home Assistant cannot show, and the PID setpoint followed it. Now every room-wide number uses
  its slider range — also the min / max level (1–3 / 5–10, before only 1–10), the Durchlüften duration (0–120 min, before
  up to 1440) and the LED brightness (5–100 %). Values from the sliders were always inside, so rooms with only 1.1.x
  devices see no difference.
- **Dashboard: "ESP-NOW Peerprüfung" no longer tagged RAUMWEIT** — it is set per device and was never shared.

### Changed

- **Registry of the room-wide settings** (`components/ventilation_logic/room_settings.h`, `ventosync::settings`): key,
  HA entity and slider range of every room-wide setting in one table. It drives the peer adoption (`adopt_room_number()`,
  which replaces ~150 lines of repeated blocks in `handle_config_sync()`), the local `set_action`s in `ui_controls.yaml`
  (`set_room_number()`: clamp, store, publish, send; no C-style casts any more), the dashboard's RAUMWEIT / PRÜFEN badges
  (new `/meta` key `room_wide`; the page no longer keeps its own flags) and a new CI check: `ci_config.py check` fails if a
  range differs from its YAML slider or an entity is missing.
- **Smart-Automatik level decision as one pure function** (`ventosync::auto_level::decide()` in `auto_level.h`):
  NOx boost, hold on missing demand data, level window / Smart Climate Control cap, Master following, demand mapping,
  level override and soft ramp. `evaluate_auto_mode()` (213 → ~150 lines) only collects the inputs and applies the result;
  the order and every rule are unchanged.
- **Web dashboard: Chart.js pinned** to 4.6.3 (`dist/chart.umd.min.js`) with a Subresource Integrity hash — a new
  Chart.js release can no longer break the charts or run unreviewed code in the device's page. Same version as before
  (the unversioned URL served 4.6.3).
- Unit tests T-8k (registry: ranges, adoption, keys) and T-8l (scenarios of the level decision: NaN hold, NOx boost,
  AC cap and its lift, Master following, override with cap / emergency / NOx).

No ESP-NOW protocol change — devices can be updated individually.

## [1.1.5] - 2026-12-09

### Changed

- **ESPHome 2026.11.2** — CI, YAML lint, `upload_all.sh` and the READMEs pin ESPHome `2026.11.2` (was `2026.10.2`).
  None of the 2026.11 breaking changes applies to VentoSync (checked: ESP-IDF ≥ 5.1, `web_server` internal entities /
  `allowed_origins`, non-blocking `http_request` actions, MQTT `on_json_message`, sub-device `relation:`). All variants
  validate unchanged; ESP-IDF 5.5.6 (was 5.5.5). Python 3.12–3.15 (package metadata: `>=3.12,<3.16`). Relevant for VentoSync:
  - **OTA:** native OTA falls back to a UDP data phase on a lossy link (esphome#20498); `old_key` lets an upload retry
    with the previous key during a key rotation (esphome#19398).
  - **ESP-NOW:** the `espnow` component still adds peers unencrypted — the HMAC frame authentication stays necessary.
- `EntityBase::get_name()` is deprecated (removal planned for ESPHome 2027.5.0): the two log calls in `climate.h` and
  `system_lifecycle.h` use `get_log_name()` instead.
- Local builds: `upload_all.sh` aborts with ESPHome 2026.10.2 — update with `pip install esphome==2026.11.2`.

No ESP-NOW protocol change — devices can be updated individually.

## [1.1.4] - 2026-12-05

### Changed

- **AxiRev 126: quieter level profile.** The old levels 9 and 10 (3098 / 4200 rpm) were too loud in the unit. The 10 levels
  are now spread evenly (≈ +11 % per level, `AXIREV_FLOW_M3H` in `fan_profile.h`) over the range of the old levels 1–8:
  level 1 unchanged (893 rpm, 17 m³/h, 38.9 % / 65.2 %), level 10 = the old level 8 (2310 rpm, ≈ 44 m³/h, 27.4 % / 76.7 %,
  `AXIREV_TOP_LEVEL_RPM`). The AxiRev now covers about the original fan's range (17–43 m³/h); its speeds above 2310 rpm are
  no longer used. The board calibration of 1.1.3 stays unchanged.
  New speeds (rpm): 893, 998, 1103, 1234, 1365, 1523, 1680, 1864, 2074, 2310.
- The recovered-energy estimate uses the new volume flows (17–44 m³/h instead of 17–80 m³/h).
- Mixed rooms (one original fan, one AxiRev): level 1 and level 10 now move about the same air; in between the AxiRev
  moves up to ≈ 5 m³/h more (previously the same at levels 1–6 and much more at 7–10).
- Unit test T-8i checks the new profile (even steps, level 10 = 2310 rpm, level-10 PWM).
- Documentation: *Hardware & Wiring* (fan types, PWM table), *Heat recovery & efficiency*, `Lüftertyp` / `Lüfter PWM` in
  the HA docs, the dashboard help text, READMEs.

## [1.1.3] - 2026-12-04

### Changed

- **AxiRev 126: fixed board calibration instead of the tacho speed correction.** On the VentoSync board the AxiRev's
  data-sheet characteristic is shifted by about +2 duty points (open-drain driver, slow rising edge). Measured on a
  PCB v2.0 at 2 kHz: 900 rpm need 65.3 % supply / 38.8 % extract (data sheet: 63.2 % / 36.8 %). `axirev_pwm()` now adds
  this shift to every level (`AXIREV_CAL_*` → `AXIREV_PWM_SHIFT_INTAKE` +2.06 / `_EXHAUST` +2.04 points,
  `fan_profile.h`); the stop stays at exactly 50 %. New PWM values: level 1 = 38.9 % / 65.2 %, level 10 = 7.0 % / 97.1 %.
- `Lüfter Drehzahl` still shows the measured tacho speed for the AxiRev.
- Unit test T-8j now checks the calibration (calibration point, shift, saturated full speed, stop not shifted).
- Documentation: *Hardware & Wiring* (fan types, PWM table), *Home Assistant entities*, `Lüfter PWM` / `Lüfter Drehzahl`
  in the HA docs, READMEs.

### Removed

- **Tacho speed correction `SpeedTrim`** (1.1.1) incl. `fan_tacho_update()` and the pulse counter's `on_value` hook — the
  closed loop is replaced by the fixed calibration above. The stall warning "Lüfter dreht nicht" is gone with it.

## [1.1.2] - 2026-12-04

### Changed

- **AxiRev 126 back to 2 kHz PWM** (data sheet typical value): at 1 kHz (1.1.1) the fan ran noticeably less smoothly. The
  larger edge error of the open-drain driver at 2 kHz (≈ 2.3 duty points) is corrected by the tacho speed correction
  (`SpeedTrim`, limit ±6 points). The per-type frequency (`pwm_frequency_hz()`, `apply_fan_pwm_frequency()`) stays in
  place; both fan types now use 2 kHz.
- Documentation: *Hardware & Wiring* (fan types), READMEs.

## [1.1.1] - 2026-12-04

### Fixed

- **AxiRev 126: supply and extract ran at different speeds.** The AxiRev regulates its speed to the duty cycle it sees,
  and the board's open-drain PWM driver shortens every high phase (slow rising edge through the fan's internal pull-up).
  The fan therefore saw a few percent less than commanded: on a PCB v2 at 2 kHz level 1 (target 893 rpm) ran at about
  630 rpm supply and 1200 rpm extract, and the supply side sometimes did not start. Fixed by:
  - **Tacho speed correction** (`ventosync::fan::SpeedTrim`, `fan_profile.h`): per direction a duty correction is learned
    from the tacho (±6 points max, ≤ 1 point per reading, only in steady state below full speed, only after the tacho has
    shown the fan running). A fan that stands still although commanded is driven harder until it starts (log warning).
    RAM only, relearned after a boot.
  - **1 kHz PWM for the AxiRev** (data sheet 1–5 kHz) — halves the edge error; the original fan stays at 2 kHz.
- **`Lüfter Drehzahl` showed an estimate instead of the tacho:** with no tacho pulses the sensor fell back to the model
  value (speed × 4200 rpm = 893 rpm at AxiRev level 1) and hid a fan that did not start. With *Lüftertyp* AxiRev it now
  always shows the measured speed — 0 while the rotor stands still, unknown for noise above 6000 rpm. The original fan
  (no tacho) keeps the estimate.

### Added

- Unit test **T-8j** (AxiRev trim: convergence against the measured driver error, both directions, other levels, settling,
  full speed, stall, deadband, no tacho; PWM frequency per type).

### Changed

- Documentation: *Hardware & Wiring* (fan types: PWM frequency, speed correction), entities (`Lüfter Drehzahl`), HA docs,
  READMEs.

### Notes

- The correction holds the **speed**, not the airflow: back pressure from wind or the stack effect still lowers the flow
  along the fan curve. A flow-holding control would need an airflow or differential-pressure measurement.

## [1.1.0] - 2026-12-04

### Added

- **Selectable fan type ("Lüftertyp")** — besides the original VentoMaxx fan (ebm-papst 4412 F/2 GLL), the fully
  reversible **ebm-papst AxiRev 126** (AR126-00253 12V P/2, part no. 8315100253) is supported. New per-device select
  `select.luftertyp` (YAML ID `config_fan_type`, HA category *Configuration*), options `VentoMaxx Original (ebm-papst 4412)`
  (default) and `ebm-papst AxiRev 126`. Stored in NVS (global `fan_type_val`), not sent to the room, not reset by
  *Auf Standardwerte zurücksetzen*; factory value from the substitution `default_fan_type`.
- **AxiRev 126 profile** (`components/ventilation_logic/fan_profile.h`, `ventosync::fan`) from the data sheet:
  4200 rpm at ≤ 10 % / ≥ 90 % PWM, linear down to 500 rpm at 40 % / 60 %, stop at 45–55 % (active brake at 50 %).
  Levels 1–6 move the same air as the original fan (17–24 m³/h — the default Smart-Automatik range 2–7 behaves almost as
  before), levels 7–10 rise by about 35 % each up to the AxiRev's full speed: level 8 ≈ the original's maximum
  (44 m³/h), level 10 = 4200 rpm (≈ 80 m³/h, estimate). Level 1 = 36.8 % / 63.2 % (≈ 890 rpm), level 10 = 5 % / 95 %.
  The original fan's profile is unchanged.
- **Web dashboard:** *Lüftertyp* in *Einstellungen → Gerätekonfiguration* and in step 2 (*Gerät*) of the setup wizard
  (tag PRÜFEN, also in the summary). New `/state` / `/set` key `fan_type`, factory default in `/meta`.
- Unit test **T-8i** (fan types: option mapping, unchanged original profile, AxiRev characteristic and levels, volume flows).
- Data sheet of the AxiRev 126 (`documentation/datasheets/ebm-papst_AxiRev126_AR126-00253_8315100253.pdf`), linked from
  *Hardware & Wiring*.

### Changed

- **Recovered energy (Wh):** the volume flow per level now comes from the installed fan (`ventosync::fan::volume_flow_m3h()`;
  original 17–43 m³/h as before, AxiRev 17–80 m³/h).
- Documentation: fan types with wiring (AxiRev: red +12 V, blue GND, violet PWM, white tacho), level table and notes
  (estimated volume flows, noise, mixed rooms, 12 V supply) in *Hardware & Wiring*; entities, setup wizard, dynamic
  configuration, heat recovery, READMEs and the HA docs.

No ESP-NOW protocol change — devices can be updated individually. After the update every device keeps the original fan
profile until *Lüftertyp* is changed. Use the same fan in all devices of a room: at levels 7–10 the AxiRev moves more air
than the original fan, so a mixed push-pull pair is only balanced at levels 1–6.

## [1.0.6] - 2026-11-16

### Changed

- **Web dashboard:** the Rim redesign from 1.0.5 is reverted; the dashboard looks as in 1.0.4 again (`dashboard.html`,
  `dashboard.css`, labels `RAUMWEIT` / `PRÜFEN` / `MASTER` and the dashboard documentation are back as before).

No firmware logic or ESP-NOW protocol change — devices can be updated individually.

## [1.0.5] - 2026-11-16

### Changed

- **Web dashboard redesign** (Hallmark, *Rim* theme): dark warm-black paper with hairline-divided sections instead of cards,
  nothing rounded, orange for actions and the current state, sky blue for live values. The air quality of this device
  (CO2, temperature, humidity) is now set as large monospace figures at the top of the page. System fonts only (the
  page is served from flash and must work offline).
- Colours and fonts are tokens at `:root` in `components/wrg_dashboard/tailwind/input.css` (RGB channels); charts and
  the change feedback read them from there. `build_css.sh` prepends the Hallmark stamp (`tailwind/stamp.css`) to
  `dashboard.css`.
- Labels reworded for the new look: the `RAUMWEIT` / `PRÜFEN` / `MASTER` badges are now `Raumweit` / `Prüfen` / `Master`;
  the `↗` after the peer dashboard link, the `·` in the wizard's peer list and the trailing colons of the labels are gone.
- Chart legends and the wizard no longer use round markers or a pulsing dot.
- Charts, change feedback and the setup wizard are unchanged in behaviour; all element ids and `/set` keys are kept.

No firmware logic or ESP-NOW protocol change — devices can be updated individually. The dashboard screenshots in the
documentation still show the old look.

## [1.0.4] - 2026-11-05

### Changed

- **ESPHome 2026.10.2** — CI, YAML lint, `upload_all.sh` and the READMEs pin ESPHome `2026.10.2` (was `2026.10.0`). Bug fix
  releases without breaking changes, no YAML or C++ change needed. Python requirement unchanged (3.12–3.14). Relevant for
  VentoSync:
  - **Lambdas:** generated lambda code is now emitted after the user includes (esphome#21307).
  - **Bluetooth proxy:** held connections are released when a new client replaces the subscriber (esphome#22077).
- Local builds: `upload_all.sh` aborts with ESPHome 2026.10.0 — update with `pip install esphome==2026.10.2`.

No ESP-NOW protocol change — devices can be updated individually.

## [1.0.3] - 2026-11-05

### Changed

- **Web dashboard:** air quality now has two tiles in the right-hand column. *Dieses Gerät* shows the values of the device's
  own sensor board. *Von der Automatik genutzt (Raum)* shows the room-wide CO2 and humidity of the Smart-Automatik's last
  evaluation, delivered by the firmware (new `/state` keys `auto_room_co2`, `auto_room_rh`, `null` outside Smart-Automatik).
  The values of the individual devices stay on the *Verbundene Geräte* cards. No change to the control itself or the ESP-NOW
  packet (protocol v16).
- **Web dashboard:** *Wartung* moved below *Gerät & System* to make room, and *Radar Präsenz* moved from *Wartung* to
  *Aktuelle Sensordaten*. On tablet width the two air quality tiles sit side by side.

### Fixed

- **Web dashboard:** the tile with the device's own air quality kept showing the last CO2, temperature and humidity after a
  sensor failed. It now shows `--`, with a note when no value is available at all.

## [1.0.2] - 2026-11-03

### Fixed

- **ESP-NOW room guard:** a device took over room-wide settings (Smart-Automatik sliders, Klima-Koordination, vacation
  preset, sync interval, LED brightness and more) and the level override from packets of another room. This could happen
  after moving a device to another floor or room: its old peers keep it in their peer list and keep sending to it, so
  every change there, and every heartbeat of the old room's Master, still reached the moved device. Packets of another
  room are now ignored before anything is adopted. Same-room traffic is unchanged and the packet format stays the same
  (protocol v16). The old devices keep sending to the moved device, which only costs a little airtime.

## [1.0.1] - 2026-11-02

### Changed

- **Web dashboard:** the arrows that open and close the *Einstellungen* and *Verbundene Geräte (ESP-NOW)* cards and the
  *Gerätekonfiguration* section were tiny `▾` characters and easy to miss. They are now a chevron icon in a round
  button (40 px on the cards, 28 px on *Gerätekonfiguration*) that lights up in the accent colour on hover and still
  turns over when the card opens.

## [1.0.0] - 2026-11-02

### 🎉 VentoSync 1.0 — ready for the whole house

**The hardware is finished.** The first **PCB v2.0** runs in a VentoMaxx V-WRG together with the existing units of its room: in
the same ESP-NOW group, in step with its push-pull partner and fully integrated into Home Assistant. The **SCD43 sensor
board** measures CO2, temperature and humidity as planned. From here on, every ventilation unit in the house gets a
VentoSync board — the proprietary VentoMaxx control is replaced completely by open hardware and open firmware.

What 1.0 stands for:

- **Own hardware, drop-in:** PCB v2.0 with the ESP32-C6-MINI-1U-H4, USB-C, Traco power supply and buck converters,
  fits the original housing and keeps the original control panel. PCB v1.0 stays fully supported.
- **Modular sensor boards at H2:** the SCD43 board for real CO2 in living rooms, bedrooms and offices, the
  SGP41 + SHT45 board (VOC / NOx) for kitchens and rooms with combustion appliances, plus the optional mmWave radar.
- **The room as one unit, without a router:** ESP-NOW (protocol v16, HMAC-authenticated) with a Master, synchronized
  push-pull, room-wide modes and settings, and room-wide fusion of CO2, humidity, presence, AC and window state.
- **Smart-Automatik:** dual PID for CO2 and humidity with an enthalpy guard, summer bypass, Klima-Koordination,
  NOx boost, room-wide level override, vacation mode, and `Automatik-Status`, which explains in Home Assistant what the
  ventilation does and why.
- **Local web dashboard:** setup wizard, live values, 24 h history and statistics, every setting — fully usable without
  Home Assistant and without internet.
- **Maintained like a product:** native unit tests with sanitizers, a CI build of every hardware variant, CodeQL and
  secret scanning, a release with an OTA manifest per variant, and OTA updates encrypted with the API key.

Thanks to everyone who followed the project from its first prototype to this release.

**Update:** works over OTA like 0.11.x. The ESP-NOW protocol is unchanged (v16), so the devices of a room can be
updated one after another.

### Added

- **Web dashboard:** the *Einstellungen* card can be collapsed (**collapsed by default** — open it with a click on the
  heading), and so can *Verbundene Geräte (ESP-NOW)* (open by default). The browser remembers the chosen state.
- **README:** photos of the assembled PCB v2.0 and the SCD43 sensor board.


### Fixed

- **`ESP-NOW Peerprüfung` was switched off on every reboot:** the template switch mirrors a restoring global but had no
  `restore_mode: DISABLED`, so the boot-time restore ran its turn-off action. That also sent the room settings before
  the device IDs were loaded (as device 1 with default values — harmless only because no peers were loaded yet).
- **`Sync Intervall` after a reboot:** the stored value never reached the controller, which ran with 60 s while HA
  showed the stored value. It is now applied at boot.

### Changed

- **`Sync Intervall` limited to 1–5 min** (was 1–360 min). With longer intervals, peers timed out between two heartbeats
  (15 min peer timeout) and their room data counted as stale. Larger values — stored on the device or received from a
  device with older firmware — are lowered to 5 min.

## [0.11.2] - 2026-11-02

### Changed

- **Web dashboard charts:** every series with its own unit has its own axis, title and labels in the series' colour —
  *Luftqualität & Regelung*: `Bedarf %` gets its own yellow axis next to the teal `Lüfterstufe` axis; *Raumklima*:
  `Abs. Feuchte` (now green instead of light blue, easily confused with `Rel. Feuchte`) gets its own g/m³ axis
  next to the red °C axis. The three temperatures of *Wärmerückgewinnung* share a neutral °C axis.
- **Web dashboard:** the `WRG-Wirkungsgrad` axis shows 60–100 % instead of 0–100 %; lower values still extend it.

## [0.11.1] - 2026-10-28

### Fixed

- **Web dashboard:** the value of `Temperatur Zuluft (nach WRG)` no longer breaks inside the bracketed gain
  ("(+3.4" / "K)" on two lines); the label wraps instead.

### Changed

- **Web dashboard:** the gain of the supply air over the outdoor air is shown in °C instead of K, e.g.
  `24.3 °C (+3.4 °C)`.

## [0.11.0] - 2026-10-26

### Removed

- **BME680 support** — the BME680 was only a test sensor; room air quality now comes from the plug-in sensor boards
  at H2 (SCD43, or SGP41 + SHT45). Removed: `sensor_BME680.yaml`, `mock_bme680.yaml`, the IAQ engine
  (`bme680_iaq_engine.h`), the build flag `VENTOSYNC_NO_BME680`, all `BME680 …` entities and the button
  `BME680 Basiswert zurücksetzen`, the BME680 fallback in the ESP-NOW packet and the web dashboard.
- **Firmware variants `ventosync_bme680_only.yaml` and `ventosync_v2_bme680_only.yaml`** — their OTA manifests
  (`manifest-ventosync-bme680-only.json`, `manifest-ventosync-v2-bme680-only.json`) are no longer published, so devices
  running them get **no further updates**. Switch such a device once over OTA to another variant of the same board
  (e.g. `ventosync_NTConly.yaml`); the partition table is the same. `ventosync.yaml` (full) is now SCD43 board + LD2450
  radar + NTCs; its old `BME680 …` entities stay in Home Assistant as orphans and can be deleted there.

### Fixed

- **Indoor temperature came from the board sensor** — Smart-Automatik used the BMP390 as the room's indoor
  temperature (`eff_in`). The BMP390 sits on the main board next to the Traco power supply and reads 10–15 K above
  the room (e.g. 40 °C at 24 °C room temperature), so the indoor NTC was effectively never used, the **summer bypass**
  (indoor > threshold, default 22 °C) could engage whenever `Sommerbetrieb` was active, and the **absolute indoor humidity** of
  the enthalpy and mold guards was calculated far too high (ventilation was rated as "drying" too often). The indoor
  temperature now comes from the sensor board at H2 (SCD43 or SHT45), then the indoor NTC, then a peer / the last
  reading (≤ 30 min); the BMP390 is only used for the power supply guard and the board temperature. The ESP-NOW
  field `t_in` now carries this room temperature as well (no protocol change).

### Changed

- **Room temperature / humidity in the ESP-NOW packet** come only from the sensor board at H2 (SCD43 or SHT45); NaN
  without a board. Protocol stays **v16** — no joint flashing of a room needed.
- **VOC CO2 equivalent** — the SGP41 VOC index now feeds `voc_co2eq` (internal ID, before `iaq_co2eq`), a NaN
  placeholder defined in `sensors_climate.yaml`; the Home Assistant entity `SGP41 VOC CO2-Äquivalent` is unchanged.
- `upload_all.sh`: the test device 192.168.178.225 gets `ventosync_NTConly.yaml`.

## [0.10.60] - 2026-10-26

### Added

- **Device name (`Gerätename`)** — new text entity `text.geratename` (config, max. 31 bytes, stored in NVS) for a
  readable name such as „VentoSync - DG Büro“. The web dashboard shows it as page and browser-tab title, on the
  *Gerät & System* card and on this device's card; it is editable under *Einstellungen → Gerätekonfiguration* and in
  step 2 of the setup wizard (summary included), so it also works without Home Assistant. Without a name everything
  shows „Gerät <ID>“ as before. The device cannot read the name given in Home Assistant's device registry — enter it
  once in HA or the dashboard.
- **Peer cards show the other devices' names** — every device sends its name over ESP-NOW, so the *Verbundene Geräte*
  cards and the setup wizard's device list show „VentoSync - DG Büro“ (with „Gerät 2“ beside it) instead of only
  „Gerät 2“. `/state` peer key `name` (absent when empty), `/meta` key `texts` (length limits), `/set` accepts text
  keys.

### Changed

- **ESP-NOW protocol v16** — `VentilationPacket` carries the sender's own `device_name` (32 bytes, UTF-8, display
  only; `parse()` terminates it instead of rejecting the packet, the sender cuts it on a UTF-8 boundary). Mixed v15 /
  v16 devices reject each other's packets — **flash all devices of a room**.

## [0.10.59] - 2026-10-22

### Fixed

- **Dashboard: wrong IN / OUT on the peer cards** — the badge showed the room's push-pull cycle phase from the peer's
  last ESP-NOW packet (`phase_state`): the same value for phase A and phase B devices and up to one heartbeat (60 s)
  old, while the direction flips every 50–70 s — so it was mostly wrong, although the fans themselves ran correctly.
  The device now computes each peer's direction from its own room-synced cycle and the peer's configured phase
  (`VentilationStateMachine::peer_direction_in()`, unit-tested), so the badge is right at any moment; `--` while the
  fan stands (Aus, Stoßlüftung pause) or the peer is switching to another mode. `/state` peer key `phase` replaced by
  `dir` (`"in"` / `"out"`, absent when unknown). No protocol change; peers with firmware older than 0.10.56 report no
  phase and are shown as phase A.

### Changed

- Docs: the local web dashboard guide explains how to open the dashboard from Home Assistant (device page →
  **„Besuchen“** / "Visit").

## [0.10.58] - 2026-10-22

### Added

- **Setup wizard: further functions** — a new step *Weitere Funktionen* sets **Klima-Koordination** (room-wide switch),
  **NOx-Stoßlüftung** (room-wide switch, only shown when an SGP41 + SHT45 board is fitted), the **vacation preset**
  (*Urlaubsmodus*: operating mode and level, room-wide) and the **child lock** (this device only), each with an
  explanation. *Standardwerte eintragen* also fills in the vacation preset's factory values (`/meta` `defaults` now
  lists select defaults as option index).

### Changed

- **Setup wizard grouped** — four steps instead of three: *Raum*, *Gerät im Raum*, *Betrieb & Smart-Automatik*
  (groups *Betriebsmodus*, *Lüfterstufen*, *Grenzwerte*) and *Weitere Funktionen*; the summary shows the same groups.
  Every value carries a tag: **RAUMWEIT** values come from the room's Master — changing them is only needed to adjust
  the Master's values — and an orange **PRÜFEN** marks the values of this device only (floor / room, device ID, phase,
  child lock), which should be checked.
- **Dashboard: *Gerätekonfiguration* collapsed by default** — the settings group is only needed when setting up or
  moving a device; a click on its heading opens it (the wizard button is inside).
- Docs: screenshots of the setup wizard in the local web dashboard guide.

## [0.10.57] - 2026-10-22

### Fixed

- **Dashboard works without internet** — the Tailwind CSS styling is now built into the firmware instead of being
  loaded from `cdn.tailwindcss.com`. Without internet access (e.g. in the fallback hotspot or the setup wizard of a
  device that is not yet in the home network) the page used to be unstyled, and since 0.10.55 there is no native
  ESPHome page left as a fallback. Only the charts still load Chart.js from the internet; offline they show a note as
  before. As a side effect the page appears styled immediately instead of being styled in the browser after loading.
  Costs ~4 KB of flash (page ~22 KB → ~26 KB gzip).

### Changed

- **Dashboard stylesheet** — `components/wrg_dashboard/dashboard.css` holds only the Tailwind classes the page uses and
  is generated by `components/wrg_dashboard/tailwind/build_css.sh` (pinned Tailwind v3.4.17 standalone CLI, SHA-256
  checked, no Node.js); `__init__.py` inlines it into the page at build time. The firmware build itself needs no extra
  tools. The *ESPHome Config Lint* workflow fails when `dashboard.css` is not regenerated after a class change.

## [0.10.56] - 2026-10-22

### Added

- **Setup wizard in the web dashboard** (issue #61, "On-Site Device Setup") — on a device that was never set up
  (internal switch *Einrichtung abgeschlossen* off and floor / room / device ID at their factory values) the dashboard
  opens a wizard by itself; *Gerätekonfiguration → Einrichtungs-Assistent* opens it any time:
  1. floor and room ID (0 is not offered — it disables the discovery broadcast),
  2. device ID and phase: the device searches the room for 8 s and lists the devices found (ID, Master, phase); a
     taken ID is shown with the free ones and blocks *Weiter*, the suggestions are the own ID if free (else the lowest
     free one) and the phase fewer devices of the room have,
  3. the room-wide Smart-Automatik basics (min / max level, CO2 and humidity threshold, summer cooling threshold,
     override duration) and the operating mode, each with an explanation and its factory default,
  4. summary.
  Only changed values are sent. "Bereits eingerichtet" hides the wizard on that device, the HA button
  *Auf Standardwerte zurücksetzen* offers it again.
- `/meta` lists the factory defaults of the settings (`defaults:` option of `wrg_dashboard`, filled from the `default_*`
  substitutions); `/state` peers carry their configured phase (`phase_cfg`).

### Changed

- **ESP-NOW room flag bit 7 = the sender's configured phase B** — no protocol bump (same layout, v15); devices with
  older firmware never set it and are shown as phase A in the wizard.
- **Floor / room change**: the peer list of the old room is dropped at once (it stayed in the room fusion and the
  dashboard for up to 15 min) and the new room is asked for its status immediately, so the device adopts the room's
  mode and level without waiting for the next heartbeat. *ESP-NOW Discovery starten* also sends a status request.
- **The Master's status response carries its room-wide settings** like its heartbeat: a device that just joined a room
  has the room's sliders at once, so a change made right after joining cannot push its factory values to the room.
- New substitutions `default_auto_override_duration` (60 min, checked against `DEFAULT_DURATION_MIN` by
  `ci_config.py`) and `default_auto_presence_offset` (0) instead of literal initial values.
- The dashboard page grows to ~22 KB in flash (gzip, was ~15.5 KB).

## [0.10.55] - 2026-10-22

### Changed

- **VentoSync dashboard is the device's web page** — `http://<device-ip>/` (and the **"Visit"** link on the device page
  in Home Assistant) now opens the VentoSync dashboard instead of the native ESPHome entity table; `/ui` keeps working
  for bookmarks, the peer links now point to `/`. `wrg_dashboard` sets up before `web_server`
  (`setup_priority::WIFI - 0.5`), so its handler answers `/`. ESPHome's `web_server` stays (`local: false`,
  `log: false`, `ota: false`) because Home Assistant builds the "Visit" link from the web port it reports. The native
  page and its log viewer are no longer reachable — logs via `esphome logs` or the ESPHome add-on. `local: false`
  drops the native page's bundled JS from flash.
- **Device configuration in the dashboard** — new settings group *Gerätekonfiguration*: floor ID, room ID, device ID,
  phase A/B and *Fenstersperre ignorieren*, plus the buttons *ESP-NOW Discovery starten* and *Gerät neu starten*
  (with confirmation); the group *Netzwerk* gained the room-wide *ESP-NOW Peerprüfung*. Until now IDs and phase could
  only be set in Home Assistant or on the native page.

## [0.10.54] - 2026-10-22

> ⚠️ **ESP-NOW protocol v15 — flash all devices of a room.** v14 and v15 devices reject each other's packets.
> After the update the **Master's** *Smart-Automatik: Sommerkühlung Schwelle* applies to the whole room (Master
> heartbeat) — check the value once and change it on any device if needed.

### Changed

- **Summer cooling threshold is room-wide** — *Smart-Automatik: Sommerkühlung Schwelle* was stored per device, so
  the devices of one room could start the summer bypass at different indoor temperatures (field test: 30 °C on two
  devices, 22 °C on the other two). It is now synced like the other Smart-Automatik sliders: a change on any device
  (HA or web dashboard, which now shows the **RAUMWEIT** badge) goes out as `MSG_STATE`, the other devices adopt it in
  `handle_config_sync()` and the Master heartbeat re-asserts it. New packet field `summer_cooling_threshold`
  (18–30 °C, `ventosync::summer::THRESHOLD_MIN_C` / `THRESHOLD_MAX_C`), range-checked in
  `ventosync::packet::parse()` (T-8a); `PROTOCOL_VERSION` is now 15. The factory default moved to the substitution
  `default_summer_cooling_threshold` (22 °C) ↔ `ventosync::summer::DEFAULT_THRESHOLD_C`, checked by
  `ci_config.py check`.

### Fixed

- **BME680 warning flooded the log** — a missing or failing BME680 logged `Sensor unhealthy: N consecutive failures`
  on every IAQ cycle (every 30 s) once 10 readings in a row had failed. The warning is now logged once per failure
  phase; `Sensor recovered after N failures` (INFO) still marks the end. Same pattern as the CO2 staleness fix in
  0.10.53.

## [0.10.53] - 2026-10-22

### Fixed

- **CO2 staleness warning flooded the Home Assistant log** — variants without a CO2 source (`nosensor`, `NTConly`,
  `radar_only`) logged `CO2 staleness timeout (>5min). Publishing NaN.` on every `effective_co2` update (every 30 s,
  ~2,900 lines per device and day in `home-assistant.log`). The warning is now logged once per stale phase, and
  `CO2 value available again.` (INFO) once the value returns. Behaviour unchanged: `effective_co2` still turns NaN
  after 5 min without data.
- **"Watchdog Restarts" stayed *unknown*** — the sensor had `update_interval: never` and was never published; it now
  publishes the counter every 60 s. The counter itself could get lost: `check_brain_health()` incremented it right
  before `esp_restart()`, which runs no shutdown hooks, so the value never reached NVS. It is now stored and committed
  (`global_preferences->sync()`) before the restart.
- **Implausible fan RPM from an open tacho input** — without a 4-pin fan the tacho input (GPIO20) can pick up noise,
  `sensor.lufter_drehzahl` then showed about ±19,000 RPM (a new value every 2 s). Tacho readings above 6000 RPM
  (`VentilationLogic::TACHO_MAX_RPM`, level 10 ≈ 4200 RPM) now fall back to the virtual RPM model
  (`VentilationLogic::is_plausible_tacho_rpm()`, unit test *Tacho Plausibility*).

## [0.10.52] - 2026-10-22

> ⚠️ **ESP-NOW protocol v14 — flash all devices of a room.** v13 and v14 devices reject each other's packets.
> The vacation preset (*Urlaubsmodus Betriebsmodus* / *Urlaubsmodus Intensität*) starts at the factory default
> (*Stoßlüftung*, level 1) after the update — set it once on any device of the room.

### Added

- **Room-wide vacation preset** — *Urlaubsmodus Betriebsmodus* and *Urlaubsmodus Intensität* are room-wide settings
  like the Smart-Automatik sliders: a change on any device (HA or web dashboard) is sent to the room (`MSG_STATE`),
  adopted in `handle_config_sync()` and re-asserted by the Master heartbeat. Until now every device kept its own
  values, only the Master's were applied, and a device stepping in for an unreachable Master switched the room with
  its own — different — preset. Packet fields `vacation_preset_mode_index` (0–4) and `vacation_preset_level` (1–10),
  range-checked in `ventosync::packet::parse()` (T-8a). The values live in the globals `vacation_preset_mode_index_val`
  / `vacation_preset_level_val` (factory defaults `default_vacation_mode_index` / `default_vacation_level` ↔
  `ventosync::defaults::VACATION_*`, CI-checked); the HA select / number are template entities reading them. The web
  dashboard marks both settings **RAUMWEIT**.

### Fixed

- **Vacation mode: the other devices of a room ran on their old level** — the Master applied the vacation preset
  (e.g. *Stoßlüftung* level 3), but the other devices only took over the mode and kept the level they had before
  (level 1 in a room coming from Smart-Automatik). Found in a field test with four devices. Two causes in
  `handle_state_sync()` (`network_sync.h`):
  - The level was skipped while the receiver still ran Smart-Automatik — the packet that switches the room to the
    preset arrives exactly then. The decision now also uses the packet's mode.
  - The level was compared with `VentilationController::current_fan_intensity`, which `on_packet_received()` had
    already updated. When the Master's heartbeat (`MSG_SYNC`) carried the new level before the rate-limited
    `MSG_STATE`, the fan never got it, and no later packet corrected it. It is now compared with the level the fan
    runs on (`fan_intensity_level`).

  The same applied to any level change that reached a device first through a heartbeat, e.g. restoring a manual
  mode after the vacation. The decision is the new pure function `ventosync::packet::level_to_adopt()`
  (`ventilation_packet.h`, unit test T-8g).
- **"Lüfter Intensität" lagged up to 60 s** when the firmware set the level itself (vacation preset and restore):
  `set_fan_intensity_slider()` now publishes the number right away.

### Changed

- Vacation mode docs (ha-docs, EN/DE guides, READMEs, ESP-NOW guides): the preset is room-wide, the other devices
  take over the Master's mode **and** level, and `Automatik-Status` shows the preset level (the docs always said
  "Stufe 1").

## [0.10.51] - 2026-10-21

### Added

- **Supply air temperature after heat recovery** — new sensor `sensor.temp_zuluft_nach_wrg` ("Temp. Zuluft (nach
  WRG)", YAML ID `temp_zuluft_wrg`): during the supply phase the indoor NTC measures the air that has just passed the
  ceramic and is blown into the room. Its mean over each supply phase (the value the energy-based efficiency already
  integrated, `CycleResult::avg_supply_temp`) is published at the end of every supply phase in heat recovery mode
  (incl. Smart-Automatik); in *Durchlüften*, *Stoßlüftung* and *Aus* it is *unknown*, and a phase longer than one
  half-cycle (left over from a mode change) is discarded. Hidden in `nosensor` like the other NTC sensors.
- **Web dashboard: supply air after heat recovery** — the sensor card shows *Außenluft*, *Zuluft (nach WRG)* with the
  gain over the outdoor air in K, and *Abluft (innen)*; the *Wärmerückgewinnung* chart and the statistics table got a
  supply air row, the device history a ninth channel `t_sup` (`GET /history`, RAM ring buffer ~4.6 → ~5.2 KB).

### Changed

- Web dashboard: the outdoor NTC is labelled "Temperatur Außenluft" instead of "Temperatur Zuluft" (the HA entity
  names are unchanged).

## [0.10.50] - 2026-10-21

### Changed

- **ESPHome 2026.10.0** — CI, YAML lint, `upload_all.sh` and the READMEs pin ESPHome `2026.10.0` (was `2026.9.1`). No
  YAML or C++ change needed: all 12 variants validate without deprecation warnings, `ventosync-full`,
  `ventosync-v2-sgp41` and the Bluetooth proxy compile, unit tests pass. Python requirement unchanged (3.12–3.14).
  Relevant for VentoSync:
  - **Compressed OTA uploads** (esphome#19037): direct uploads (`esphome run`, `upload_all.sh`) are about a third
    smaller, negotiated automatically. Effective from the second update: the device must already run 0.10.50.
  - **ESP-IDF 5.5.6** (was 5.5.5, esphome#20987); ESP-IDF builds now run `cmake`/`ninja` directly (faster builds,
    the first build after the update is a clean build).
  - **Smaller image:** mbedTLS TLS is only compiled when a component needs it (esphome#18877; the GitHub updater
    `http_request` keeps it), plus API / web server flash optimisations. The Bluetooth proxy image shrinks from
    2,003,762 B to 1,989,418 B (headroom ~27 KB → ~41 KB); full variant 1,489,730 B. The ESP-NOW HMAC-SHA256 is not
    affected (hashes and HMAC stay available).
  - **Web server (`web_server_idf`)**, which also serves the VentoSync dashboard: HTTP server task stack raised to
    4512 bytes (esphome#21038), stalled EventSource sessions are closed (esphome#17800), active SSE sessions are no
    longer purged by the LRU (esphome#17383).
  - Breaking changes of 2026.10 (lights `restore_mode`, ESP8266 toolchain, speaker, remote receiver, …) do not affect
    VentoSync: the panel LEDs use neither `restore_mode` nor `initial_state`.
- `upload_all.sh` uploads with `--skip-bootloader` (new in 2026.10): OTA-only builds skip the bootloader and factory
  image.
- Local builds: `upload_all.sh` aborts with ESPHome 2026.9.x — update with `pip install esphome==2026.10.0`.

No ESP-NOW protocol change — devices can be updated individually.

## [0.10.49] - 2026-10-21

### Added

- **Web dashboard: 24 h history on the device** — the device records 5-minute averages of CO2, room temperature and
  humidity, fan level, PID demand, heat recovery efficiency, outdoor and extract air in a RAM ring buffer (288 points,
  ~4.6 KB; `ventosync::history`, `components/ventilation_logic/history.h`, unit test T-8f) and serves them at the new
  endpoint `GET /history`. The charts switch between **Live** (last 10 min in the browser), **6 h** and **24 h**, so a
  page reload no longer loses the history. The history starts over after a reboot (RAM only, no flash wear).
- **Web dashboard: new charts** — *Luftqualität & Regelung* (CO2, fan level, PID demand: shows hysteresis and level
  steps), *Raumklima* (temperature, relative and **absolute humidity**), *Wärmerückgewinnung* (outdoor air, extract
  air, efficiency). Below them a **statistics table** with min / mean / max over the stored history (up to 24 h) — the
  daily values and the absolute humidity the documentation had promised before 0.10.48.
- **Web dashboard: Server-Sent Events** — new endpoint `GET /stream`: the device pushes the `/state` JSON every 2 s and
  right after a change instead of being polled (same mechanism as ESPHome's `/events`, max 3 streams, a stuck client is
  disconnected after 20 s). If the stream is unavailable, the page falls back to polling `/state` every 2 s.
- **Web dashboard: connection indicator** — "Live-Verbindung (Stream)" / "Verbunden (Abfrage alle 2 s)" / "Keine
  Verbindung" below the title; after 6 s without data a banner shows the age of the displayed values and the cards are
  dimmed. All requests have a timeout (a Wi-Fi drop no longer leaves a hanging request).
- **Web dashboard: feedback for changes** — "Gespeichert" only once the device reports the new value, "Nicht
  übernommen" (with the current value) if it did not take it within 5 s, and a visible reason for rejected requests
  (invalid value, security check, device busy, no connection) instead of a console message.
- **Web dashboard: links between devices** — each peer card links to that device's dashboard via its mDNS name
  (`ventosync-<MAC suffix>.local`, derived from the MAC of its ESP-NOW packets — no protocol change); the own host name
  is shown in the system info.

### Changed

- **Dashboard page gzipped** — the page moved from `dashboard_html.h` to `components/wrg_dashboard/dashboard.html` and
  is gzip-compressed at build time (~50 KB → ~14 KB in flash, 24 KB less than the uncompressed 0.10.48 page), served
  with `Content-Encoding: gzip`. Keeps the Bluetooth proxy image within its partition.
- Without internet (no Chart.js from the CDN) the dashboard stays usable and shows a note instead of the charts.

## [0.10.48] - 2026-10-20

### Added

- **Web dashboard: Automatik-Status banner and room chips** — the top card shows the `Automatik-Status` text (what the
  ventilation does and why) with a coloured edge per `automatik_grund`, plus chips for the active room inputs: vacation
  mode, window open (paused / guard ignored), NOx boost, level override with remaining time, presence anywhere in the
  room, Smart Climate Control state, child lock, filter change due.
- **Web dashboard: all settings** — besides mode, level and the Smart-Automatik thresholds the dashboard now also sets
  the Durchlüften duration, override duration, summer cooling threshold, Smart Climate Control (switch, CO2 threshold,
  max level, CO2 emergency limit), NOx boost (room-wide switch; threshold on the SGP41 variants), vacation mode
  (operating mode, level), ESP-NOW sync interval and the child lock. Room-wide settings carry a **RAUMWEIT** tag. Number
  fields take their limits from the device (new endpoint `/meta`, built from the entity definitions), so values outside
  the HA slider range are no longer sent and silently rejected; every change briefly outlines the control teal (applied)
  or red (rejected).
- **Web dashboard: filter reset** — button "Filterwechsel bestätigen" (with confirmation) in the *Wartung* card, same
  action as the HA button `Filterwechsel (Reset)`.
- **Web dashboard: system info** — firmware version (also in the header instead of the fixed "v2.0") and variant,
  uptime, cause of the last restart, Wi-Fi signal, free RAM and its minimum since boot; **MASTER** badge on device 1.
- **Web dashboard: peer cards** — age of the last packet, status dot amber when the peer's data is too old for the room
  fusion, **MASTER** badge, and the peer's own room inputs (Präsenz, Fenster offen, Klima an, NOx).

### Fixed

- **Peers in Smart-Automatik shown as "WRG" or "Durchlüften"** — the dashboard derived the peer's mode from the
  running state-machine mode; `PeerState` now keeps the packet's UI mode index (`current_mode_index`, already on the
  wire — no protocol change, unit test T-8b), so the card says "Automatik".
- **Peer direction shown as "OUT" in mode Aus** — the badge now shows `--` while the peer is off.
- **Dashboard documentation** listed features that did not exist (on-device setup of the IDs, daily min / max / average
  values, absolute humidity in the chart); the guides now describe the actual dashboard. IDs and phase stay on the
  native ESPHome page (`/`), linked from the dashboard.

### Security / Stability

- **M-1: Cross-site requests could change settings** — `/set` was a plain `GET`, so any web page opened in the same
  network could switch the ventilation via a hidden image or link. `/set` now only accepts `POST` with the header
  `X-VentoSync` (`405` / `403` otherwise), and `/state`, `/meta` and `/set` reject a foreign `Origin` with `403` (same
  rule as ESPHome's own web server). Scripts: `curl -X POST -H 'X-VentoSync: 1' -d 'id=…&val=…' http://<ip>/set`.
- **M-2: Web server read the peer list while ESP-NOW changed it** — `/state` iterated `VentilationController::peers`
  in the web server task while the main loop could erase entries (LRU eviction at 10 peers, timeout cleanup), a possible
  crash. `/state` is now serialized in the component's `loop()` (once per second while a page polls) and the handler
  only copies the string; the first request after a pause answers `503` for ~100 ms and the page retries.

## [0.10.47] - 2026-10-19

### Fixed

- **"Durchlüften" jumped straight back to "Wärmerückgewinnung"**
  ([#54](https://github.com/thomasengeroff-dotcom/VentoSync/issues/54)) — the device that received the mode change via
  ESP-NOW started the Durchlüften timer with its own `millis()`, which was later than the timestamp the
  `VentilationController` loop had taken *before* draining the packet queue. `now - start` wrapped to ~49 days, so with
  a timer configured (`vent_timer` > 0, default 30 min) the timer expired in the same loop: the device fell back to heat
  recovery and — as Master — sent "Wärmerückgewinnung" back to the whole room within about a second. The loop now takes
  its timestamp after the drain, and the state machine counts a start time in the future as "just started"
  (`VentilationStateMachine::elapsed_ms()`, unit test T-8e). The same wrap could shift the **Stoßlüftung** schedule anchor of
  a device that adopted the mode from a peer by about an hour; fixed by the same change.
- **Smart-Automatik minimum level ignored after a restart**
  ([#55](https://github.com/thomasengeroff-dotcom/VentoSync/issues/55)) — two boot defects:
  - The `VentilationController` started with its default level 5 and only learned the real level on the next change.
    Every packet carried level 5 until then, so after a **Master** restart the slaves followed level 5 in
    Smart-Automatik instead of the automatic (at low demand: the minimum level) — indefinitely while the Master's own
    level stayed constant. The controller now takes the restored level at boot.
  - The HA numbers of the room-wide settings (min / max level, CO2 / humidity thresholds, presence offset, Smart
    Climate Control values, override duration, LED brightness) only persist values set on the device itself; a value
    received from a peer was shown but not saved. After a restart the number showed its old value while the device
    regulated with the room's value, so the setting looked ignored. The numbers are now re-published from the
    (persisted) room-wide values at boot.
- **Smart-Automatik reacted to CO2 / humidity only after hours**
  ([#4](https://github.com/thomasengeroff-dotcom/VentoSync/issues/4)) — integral windup on the unused side: both PIDs
  run in COOL mode, but their integral was clamped to ESPHome's default [-1, +1]. Below the setpoint (the normal case)
  the integral wound up to +1 ("heat") within 1–2 h; after a rise above the setpoint it first had to unwind before any
  ventilation demand appeared — in a simulation of the ESPHome PID after 3 h at 600 ppm a rise to 1200 ppm (setpoint
  1000) produced demand only after ~137 min, humidity 45 → 70 % (setpoint 60) after ~93 min. `max_integral: 0` now
  limits the integral to the ventilation side; the reaction starts within the first PID cycles.
- **Child lock: all LEDs stayed off after the flash**
  ([#57](https://github.com/thomasengeroff-dotcom/VentoSync/issues/57)) — with the child lock active, a button press
  flashes the panel 3× (2× when the lock is toggled with the Mode button). The flash switches the LEDs directly, past
  the state cache of `update_leds_logic()`; the following redraw was not forced, so while the panel was already awake
  (a second press within 30 s, or a mode change shortly before) it saw "nothing changed" and left every LED off —
  including the dimmed power LED — until the next mode or level change. `restore_leds_after_flash()` now forces the redraw.

No ESP-NOW protocol change. The Durchlüften and boot-level fixes act on the receiving / restarting device — update all
devices of a room.

## [0.10.46] - 2026-10-18

Fixes from the code review of 0.10.41 – 0.10.45.

### Security / Stability

- **M-1: Replay protection with a long ESP-NOW sync interval** — the replay memory forgot a sender after a fixed
  15 min. With a sync interval above 7.5 min (configurable up to 6 h) every entry expired between two heartbeats, so a
  recorded frame (e.g. `Aus`) could be replayed after each silent gap. The expiry is now
  max(15 min, 2 × sync interval) (`ventosync::espnow_auth::replay_expiry_ms()`, unit-tested).
- **ESP-NOW duplicate guard dropped distinct frames** — `handle_espnow_receive()` treated two frames of the same sender
  within 50 ms as duplicates when their first 8 bytes matched (e.g. two `MSG_SYNC` with different room flags), so the
  second, newer frame was lost. It now hashes the whole frame incl. the authentication counter — only exact duplicates
  are suppressed.

### Changed

- **HMAC-SHA256 on the device via mbedtls** (hardware SHA of the ESP32-C6, already linked by ESP-IDF) instead of the
  software implementation, which remains the native unit-test implementation; a known-answer self-test (RFC 4231) runs
  before the first ESP-NOW frame and keeps ESP-NOW off if it fails. Firmware −910 bytes (Bluetooth proxy image
  2,011,136 / 2,031,616 B).
- The ESP-NOW room key setter uses ESPHome's `parse_hex()` and logs an invalid key.
- `handle_config_sync()` no longer repeats the range checks `ventosync::packet::parse()` already did.
- CI: the CLAUDE.md variant-table check only counts table rows (a file named in prose no longer hides a missing row);
  `ci_config.py check` fails if a generated variant file is tracked by git; `ventosync_nosensor_mqtt.yaml` is in
  `.gitignore`.
- `Modified:` headers of the YAML files changed in 0.10.43 / 0.10.45 updated.

No ESP-NOW protocol change — devices can be updated individually.

## [0.10.45] - 2026-10-18

### Changed

- **Factory defaults from one place** (no behaviour change) — the first-boot values of the Smart-Automatik settings
  (min / max level 2 / 7, CO2 setpoint 1000 ppm, humidity setpoint 60 %, LED brightness 80 %) were written separately
  into the globals, the HA numbers and several C++ fallbacks (some of them different: `build_packet()` used 1 / 10
  for the level window). Now:
  - YAML: `default_*` substitutions in `packages/base/ventosync_core.yaml`, used by the globals and HA numbers;
  - C++: `components/ventilation_logic/defaults.h` (`ventosync::defaults`) and the existing `DEFAULT_*` of
    `hvac_coordinator.h`, used by `build_packet()` and `auto_mode.h`;
  - `.github/scripts/ci_config.py check` (lint workflow) fails if both sides differ.
- **CI: one variant list** — `.github/variants.json` is the single source of the firmware variants. The build matrix
  (pull requests: `"pr": true`), the YAML lint and the generated MQTT variant are derived from it by
  `.github/scripts/ci_config.py`; `check` also verifies that every `ventosync*.yaml` is listed, its `firmware_variant`
  matches the variant name and the CLAUDE.md variant table lists it. Check names (`Build <variant>`) are unchanged.
  `upload_all.sh` stays a manually maintained list of test devices.
- **CI: pull requests build `ventosync-full` and `ventosync-v2-sgp41`** (PCB v2.0 + SGP41/SHT45 drivers; was: also
  `ventosync-v2-nosensor` and `ventosync-nosensor-btproxy`) — faster PR feedback; the other variants are still
  validated by the YAML lint on every PR and compiled after the merge. READMEs (EN/DE): the outdated *CI builds*
  paragraph (1 / 6 variants) now says 2 / 13.

No ESP-NOW protocol change — devices can be updated individually.

## [0.10.44] - 2026-10-18

### Changed

- **More logic is unit-tested (no behaviour change)** — three pieces of firmware logic moved out of the ESPHome glue
  (`components/helpers/`) into pure headers covered by the native tests:
  - `components/ventilation_group/ventilation_packet.h`: the ESP-NOW wire format (`VentilationPacket`, room flags,
    `PeerState`), the packet validation `ventosync::packet::parse()` (header, version, size, all field ranges) and
    the packet → `PeerState` conversion. `network_sync.h` only logs the result. Tests T-8a, T-8b.
  - `components/ventilation_logic/auto_level.h`: Smart-Automatik soft ramp (±1 level per cycle, ±2 after a mode
    change) and "slaves follow the Master's level". Test T-8c.
  - `components/ventilation_logic/summer_bypass.h`: summer bypass decision (thresholds, hysteresis, AC lock) and the
    re-measure guard. Test T-8d.
- The hidden function-local `static` state of `auto_mode.h` (held readings, summer guard, ramp, hold-off, log edges)
  is now kept in one named namespace `auto_mode_state`.

No ESP-NOW protocol change — devices can be updated individually.

## [0.10.43] - 2026-10-18

### Security / Stability

- **H-1: Authenticated ESP-NOW frames (protocol v13)** — until now any device within radio range could forge ESP-NOW
  packets (the format is public) and switch a room to `Aus`, change its level or room-wide settings, or pause the fans
  via the window flag. Every frame — state packets, heartbeats and the `ROOM_DISC` / `ROOM_CONF` discovery strings,
  unicast and broadcast — now carries a 16-byte trailer: frame counter (`epoch` per boot, persisted; `seq` per frame)
  and an 8-byte HMAC-SHA256 tag over sender MAC, payload and counter. Frames with a wrong tag or an outdated counter
  (replay) are dropped before they are parsed; the log shows one summary warning per minute.
  New pure, unit-tested module `components/ventilation_logic/espnow_auth.h` (SHA-256 / HMAC-SHA256 checked against
  the FIPS 180-4 and RFC 4231 vectors, replay guard incl. `millis()` overflow and capacity).
  - **New secret `espnow_key`** (16–128 characters, `secrets.yaml`, see `secrets_example.yaml`) — the same key on
    every device of a room. It is hashed at compile time; the firmware does not contain the passphrase. Self-built
    firmware fails to compile without it. Using the example value logs a compile warning.
  - **CI / releases:** new repository secret **`ESPNOW_KEY`**; push / `workflow_dispatch` builds refuse to build
    without it (like `API_ENCRYPTION_KEY`), PR builds use the public example key. ⚠️ In the public release binaries the
    key is the same for everyone and extractable — the same limitation as the API key; build with your own key for
    real protection.
  - **Not encrypted:** the payload stays readable within radio range.
  - **Replay window:** the replay memory is in RAM — after a reboot, or after a sender was silent for 15 min, the first
    frame of each sender is accepted even if it is an old recording (superseded by the sender's next heartbeat). The
    15-minute expiry lets a device whose flash was erased (USB flash) rejoin its room without rebooting the others.
- ⚠️ **ESP-NOW protocol v13 — flash all devices of a room** and give them the same `espnow_key`. v12 and v13 devices
  ignore each other (log: `unsigned` / `bad tag`).

### Changed

- Documentation: ESP-NOW guides (EN/DE) — new section *Security: Authenticated, Not Encrypted*; READMEs — *ESP-NOW
  Security* and the `espnow_key` setup step; CLAUDE.md — send/receive rules for authenticated frames.

## [0.10.42] - 2026-10-18

### Security / Stability

- **M-1: Web dashboard `/set` flood protection** — the action queue between the web server task and the main loop
  had no limit; a client in the LAN sending `/set` requests faster than the 100 ms drain could exhaust the heap.
  The queue now holds at most 16 pending changes (`WrgDashboard::MAX_PENDING_ACTIONS`); further requests get
  **HTTP 503 Busy**, and the device logs one summary warning per drain instead of one line per request. Values
  longer than 32 characters are rejected with HTTP 400. The page logs a rejected change in the browser console.
- **Documented: the web interfaces have no login** — `http://<device-ip>/` and the dashboard (`/ui`, `/state`,
  `/set`) are open to every client in the network. READMEs and the web dashboard guides explain how to enable the
  optional `web_server: auth:` login in your own build; it also protects the dashboard endpoints.

### Fixed

- `wrg_dashboard.h`: the VOC / NOx index sensor members were declared only with `USE_SWITCH` while their setters are
  always compiled (latent build error for a configuration without any switch; no effect on the current variants).
- `components/wrg_dashboard/Readme.md` named the `/set` parameter `key` — it is `id`.

No ESP-NOW protocol change — devices can be updated individually.

## [0.10.41] - 2026-10-18

### Fixed

- **Stale peers after the `millis()` overflow** — the peer list cleanup in `VentilationController::loop()` guarded
  with `now >= last_seen_ms`. After ~49.7 days of uptime a peer that went offline right before the overflow stayed
  in the list (web dashboard, one of the 10 slots) for up to another 49 days. The timeout now compares the signed
  difference (wrap-safe). The room-wide fusion was not affected (its freshness checks were already wrap-safe).
- **ESP-NOW packet validation** — `current_mode` (0–3) is now range-checked like `current_mode_index`; a packet
  with an unknown mode is rejected instead of being cast into `VentilationMode`.

### Changed

- **Less log noise** — the per-packet ESP-NOW messages ("on_packet_received() called", "Valid packet received",
  "Building packet") moved from INFO to DEBUG.
- Code cleanup (no behaviour change): named constants instead of magic numbers (`PACKET_MAGIC`,
  `MASTER_DEVICE_ID`, `MAX_PEERS`, `MODE_INDEX_*`, `VACATION_STATE_LEADING`), the mode-name lookup in the
  ESP-NOW state sync uses `MODE_NAMES[]`, C-style casts replaced by `static_cast`, unused constants removed
  (`MAX_PEER_CACHE_SIZE`, `STATUS_REQUEST_INTERVAL_MS`, `PID_SYNC_THRESHOLD`, `MSG_DISCOVERY`,
  `SUMMER_COOLING_THRESHOLD_INDOOR_HYSTERESIS`, `is_single_device_group()`), an ineffective fan `make_call()`
  without `perform()` removed from the "Aus" transition (`update_hardware()` already publishes the fan as off),
  outdated comments in `globals.h` corrected, two compiler warnings in the unit tests and a `-Wformat` warning in
  `auto_mode.h` fixed.

No ESP-NOW protocol change — devices can be updated individually.

## [0.10.40] - 2026-10-18

### Changed

- **ESPHome 2026.9.1** — CI, YAML lint, `upload_all.sh` and the READMEs pin ESPHome `2026.9.1` (was `2026.9.0`).
  Bug-fix release; relevant for VentoSync:
  - the OTA encryption key is kept when the api server is not running, so uploads in **safe mode** work again
    with the encrypted OTA (esphome#19349);
  - the crash report of the previous boot is printed before the logger reads it (esphome#19351);
  - the warning "OTA encryption does not cover the web_server OTA platform" is no longer logged, because
    `web_server: ota: false` disables that endpoint (esphome#19348).
- Local builds: `upload_all.sh` aborts with ESPHome 2026.9.0 — update with `pip install esphome==2026.9.1`.

## [0.10.39] - 2026-10-16

### Fixed

- **Automatik-Status ignored "Fenstersperre ignorieren"** — with an open window and the switch
  `Fenstersperre ignorieren` on, the fan keeps running, but `Automatik-Status` still showed
  `Pausiert: Fenster offen`, `Automatik-Grund` stayed `fenster` and the event `Lüftung Ereignis` fired
  `fenster`. The status now uses the effective lock (`VentilationController::is_window_guard_pausing()`:
  lock active **and** not ignored) and shows the regular reason (CO2, humidity, base ventilation …).
- **NOx outdoor-air test with an ignored window lock** — intake windows of a device whose fan keeps running
  because the window lock is ignored now count for the outdoor-air test (they were skipped before).
- The master LED's window-open pulse uses the same helper (behaviour unchanged).

No ESP-NOW protocol change — devices can be updated individually.

## [0.10.38] - 2026-10-16

### Added

- **NOx boost ventilation** (SGP41 + SHT45 board, `sgp41` variants) — for kitchens with a gas hob and rooms with a fireplace or other combustion appliances:
  - Only in **Smart-Automatik** and only while the new **room-wide switch `switch.nox_stossluftung`** ("NOx-Stoßlüftung", default **off**) is on — synced over ESP-NOW like `Klima-Koordination`, present on all variants so a Master without SGP41 follows the boost.
  - Starts when the NOx index stays at or above **`number.nox_stossluftung_schwelle`** ("NOx-Stoßlüftung: Schwelle", **20–100**, default 20, per device with SGP41) for 60 s; the room demand is set to 100 % so the automatic ramps to `Smart-Automatik Max Lüfterstufe`. Ends 10 min after the index has fallen below half the threshold; hard cap 60 min.
  - **Outdoor-air test:** while the boost runs, every intake phase of the SGP41 device must lower the NOx index. If it does not, the NOx comes from outside (road traffic) and the boost is **aborted immediately** (then locked until the index is back below half the threshold).
  - A strong event (index ≥ 150) lifts the Smart Climate Control fan cap; any NOx boost counts as a health emergency for the level override.
  - Room-wide via ESP-NOW room flags (bit 4 switch, bit 5 own boost, bit 6 own strong event) — **no protocol bump**, devices on 0.10.37 and 0.10.38 still work together. ⚠️ An older device acting as **Master** keeps the room's NOx switch off — update all devices of the room to use the NOx boost.
  - Pure logic `components/ventilation_logic/nox_boost.h` (`ventosync::nox`), unit-tested (T-7x).
- **`text_sensor.automatik_status`** ("Automatik-Status", all variants): what the ventilation is doing and why, e.g. `CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5`, `Feuchte erhöht: 68 % (Soll 60 %) → Stufe 4`, `NOx-Stoßlüftung: Index 85 → Stufe 7`, `Übersteuerung: noch 35 min → Stufe 4`, `Grundlüftung: kein Bedarf → Stufe 2`, `Pausiert: Fenster offen`, `Manuell: Wärmerückgewinnung → Stufe 5`; notes the AC cap and the summer bypass.
- **`text_sensor.automatik_grund`** ("Automatik-Grund"): the same reason as a stable key for automations (`co2`, `feuchte`, `nox`, `uebersteuerung`, `co2_notfall`, `schimmelschutz`, `grundlueftung`, `keine_daten`, `fenster`, `manuell`, `urlaub`, `aus`).
- **`event.luftung_ereignis`** ("Lüftung Ereignis", HA event entity): fires the new reason key once it has persisted 30 s, and `nox_abbruch_aussenluft` / `nox_abbruch_max_dauer` immediately. Pure logic `components/ventilation_logic/auto_status.h` (`ventosync::auto_status`), unit-tested (T-7y).

### Changed

- The roadmap item "NOx boost ventilation for gas hobs" is implemented and removed from the roadmap.
## [0.10.37] - 2026-10-16

### Added

- **New firmware variants `ventosync_scd43_only` (PCB v1.0) and `ventosync_v2_scd43_only` (PCB v2.0)** for devices with the **SCD43 CO2 sensor board** at H2 as the only climate sensor (no BME680, no LD2450 radar) — the SCD43 board ordered together with the SGP41 + SHT45 board. OTA manifests `manifest-ventosync-scd43-only.json` / `manifest-ventosync-v2-scd43-only.json`.
  - SCD43 (NDIR) CO2 → `Effektiver CO2 Wert`, SCD43 temperature / humidity → room climate for Smart-Automatik, humidity PID, enthalpy and mold guard and the room-wide fusion. Same entities as the SCD43 part of `ventosync.yaml` (`sensor.scd41_co2`, `sensor.scd41_temperatur`, `sensor.scd41_luftfeuchtigkeit`); BME680 and radar entities are mocked and hidden.
  - Build flags `NO_BME680` + `NO_RADAR` (existing code paths, no C++ change).
  - CI builds both on push to `master` (13 variants) and validates both in `lint.yaml`.

### Security / Stability

- **SCD43 failure → NaN** (all variants with the SCD43, incl. `ventosync`): `scd4x` only raises a warning on a failed read and keeps its last CO2, temperature and humidity values, so a lost or loose sensor board froze the CO2 regulation, humidity PID, mold guard and the room-wide fusion at the last reading. After 2 minutes of read errors, or when the board is missing at boot, the three SCD43 sensors now turn NaN (`invalidate_stale_sensors()` in `climate.h`, checked every 10 s); the next successful read restores them. In `ventosync.yaml` the `Effektiver CO2 Wert` then falls back to the BME680 as intended; without a BME680 it turns NaN after its 5-minute hold. Log: `Sensor '…' stale (driver errors) - publishing NaN`.

No protocol change — devices on 0.10.36 and 0.10.37 work together.

## [0.10.36] - 2026-10-15

### Added

- **New firmware variants `ventosync_sgp41` (PCB v1.0) and `ventosync_v2_sgp41` (PCB v2.0)** for the **SGP41 + SHT45 VOC sensor board** at H2 (same connector on both boards) — the alternative to the SCD43 board for kitchens and bathrooms. OTA manifests `manifest-ventosync-sgp41.json` / `manifest-ventosync-v2-sgp41.json`.
  - **SHT45** (0x44): room temperature and humidity for the regulation — humidity PID, enthalpy guard, mold guard, room-wide humidity fusion and the web dashboard (it takes over the role of the SCD43 values). It also compensates the SGP41 (`sgp4x` `compensation`). Substitution `sht45_temperature_offset` (°C, default 0.0) corrects the warm-up near the Traco power supply.
  - **SGP41** (0x59): VOC and NOx index (Sensirion algorithm, baseline stored in flash). The VOC index is mapped to a **CO2 equivalent** (`400 + 4 × (index − 50)`, 400–2200 ppm; index 100 → 600 ppm, 200 → 1000 ppm, 325 → 1500 ppm) that feeds `Effektiver CO2 Wert` — so the CO2 PID of Smart-Automatik, the CO2 guards and the room-wide CO2 fusion work unchanged. The NOx index is informational only.
  - **New entities** (these variants only): `sensor.sht45_temperatur`, `sensor.sht45_luftfeuchtigkeit`, `sensor.sgp41_voc_index`, `sensor.sgp41_nox_index`, `sensor.sgp41_voc_co2_aquivalent`.
  - New package `packages/sensors/sensor_SGP41_SHT45.yaml` (extends `mock_scd41` / `mock_bme680`), pure mapping `VentilationLogic::voc_index_to_co2eq()` with unit tests.
  - **Sensor failure → NaN:** `sht4x` / `sgp4x` only raise a warning on a failed read and keep (sgp4x even re-publishes) their last value. Room temperature / humidity and the VOC CO2 equivalent now turn NaN after 2 minutes of read errors or when the board is missing at boot (`sensor_value_or_nan()` in `climate.h`), so a lost sensor board no longer freezes the humidity PID, mold guard or CO2 regulation.
  - **Web dashboard:** on these variants the *Luftqualität* tile shows "CO2-Äquivalent (VOC)" instead of "CO2" and adds the VOC and NOx index (`/state` keys `voc_index` / `nox_index`, new optional `voc_index_id` / `nox_index_id` of `wrg_dashboard`).
  - HA dashboard example (`ha_integration_example/ha_dashboard_example.yaml`): kitchen panel with VOC / NOx index chips.
  - CI builds both on push to `master` (11 variants), compiles `ventosync-v2-sgp41` on every PR (only variant with the SGP41/SHT45 drivers) and validates both in `lint.yaml`.

No protocol change — devices on 0.10.35 and 0.10.36 work together.

## [0.10.35] - 2026-10-11

### Changed

- **Level override from Home Assistant and the web dashboard** — in `Smart-Automatik`, changing the level with the HA number `Lüfter Intensität`, the speed of the HA fan entity `fan.ventosync_hrv` (ventosync-card) or the slider of the web dashboard now starts the same room-wide level override as the Level button (duration `Smart-Automatik: Übersteuerung Dauer`). Before, the automatic pulled the level straight back. New entry point `set_fan_intensity_user()`; internal level changes (vacation restore) still use `set_fan_intensity_slider()` and never start an override. While Smart Climate Control caps the room, the slider shows the applied (capped) level.
- **Web dashboard:** a hint below the level slider shows the remaining override time in Smart-Automatik (new `/state` key `auto_override_min`, new optional `auto_override_remaining_id` of `wrg_dashboard`).
- The sensor `Automatik-Übersteuerung Restzeit` is published immediately on every override change instead of only every 30 s.

No protocol change — devices on 0.10.34 and 0.10.35 work together.

## [0.10.34] - 2026-10-11

### Added

- **Level override in Smart-Automatik** — the Level button (+) no longer fights the automatic. A short press or hold in `Smart-Automatik` starts a **room-wide override for a configurable time (default 60 minutes)**: the chosen level replaces the automatic level on all devices of the room; afterwards the automatic continues from that level with its normal ramp (±1 level per 10 s). Another press selects the next level and restarts the countdown. A mode change (also re-selecting `Smart-Automatik`) ends it early.
  - **Safety first:** the Smart Climate Control cap (`Klima-Koordination: Max Lüfterstufe`) still limits the level while the AC runs; during a health emergency the automatic may go higher than the override — Smart Climate Control's CO2 emergency / mold guard, or the override's own CO2 guard (room-wide CO2 ≥ `Klima-Koordination: CO2 Notfallgrenze`, default 1500 ppm, released at the normal CO2 setpoint), which also works without Smart Climate Control. The automatic min/max window does not apply to the override.
  - **LED feedback:** the left mode LED (`LED_WRG`) **pulses fast** (new effect `Automatik Override`, 1 s period) instead of the slow automatic pulse while the override runs; the level LEDs show the override level.
  - **New entity** `number.smart_automatik_ubersteuerung_dauer` ("Smart-Automatik: Übersteuerung Dauer", config, **30–300 min**, default 60, step 5) — **room-wide** like the min/max levels (synced over ESP-NOW, re-asserted by the Master heartbeat). Applies to the next override; a running one keeps its remaining time.
  - **New entity** `sensor.automatik_ubersteuerung_restzeit` ("Automatik-Übersteuerung Restzeit", minutes, 0 = automatic regulates).
  - Pure logic in `components/ventilation_logic/level_override.h` (`ventosync::auto_override`), unit-tested (T-7w).

### Changed

- **ESP-NOW protocol v12** (`PROTOCOL_VERSION = 12`): `VentilationPacket` carries the room's level override (`auto_override_level`, `auto_override_remaining_s`) and the room-wide duration setting (`auto_override_duration_min`). `MSG_STATE` from any device starts, changes or ends it; the Master heartbeat and the boot status response only start / re-align it, so a rebooted device cannot cancel the room's override. ⚠️ **All devices of a room must be flashed** — v11 and v12 devices reject each other's packets.

### Fixed

- A settings change suppressed by the 500 ms rate limit of `sync_settings_to_peers()` (e.g. fast Level clicks) was never sent, so peers kept an older level until the next interaction. The last change is now sent as soon as the rate limit allows (`flush_deferred_settings_sync()`, every second).

## [0.10.33] - 2026-10-02

### Added

- **Bluetooth proxy (experimental)** — new variant **`ventosync_nosensor_btproxy.yaml`** (PCB v1.0, no sensors) with the Home Assistant [Bluetooth proxy](https://esphome.io/components/bluetooth_proxy/) (`esp32_ble` + `esp32_ble_tracker` + `bluetooth_proxy`, active connections, 3 slots):
  - New package `packages/integration/bluetooth_proxy.yaml`. The BLE stack is **off after boot** (`enable_on_boot: false`) and switched per device with the new config switch **"Bluetooth Proxy"** (`switch.<device>_bluetooth_proxy`, `restore_mode: RESTORE_DEFAULT_OFF`, not synchronised room-wide). `ble.disable` tears the stack down and returns its heap.
  - **Web dashboard:** toggle "Bluetooth Proxy (experimentell)" in *Einstellungen → Steuerung* — only shown when `/state` reports `bt_proxy` (new optional `bluetooth_proxy_switch_id` of `wrg_dashboard`, `/set?id=bt_proxy`).
  - **Firmware size:** the Bluetooth stack adds ~610 KB and does not fit into ESPHome's default 4 MB layout (2 × 1.75 MB app). The variant uses its own partition table `packages/board/partitions_4mb_btproxy.csv` (2 × 1.94 MB app, NVS 448 KB → 64 KB) and drops BLE 5.0 host code, assertion strings and DEBUG logs (logger level INFO). Result: 1,994,218 of 2,031,616 bytes (98.2 %, ~37 KB headroom).
  - ⚠️ **Switching a device to this variant requires a one-time USB flash** (factory image) — the partition table cannot be changed over OTA. NVS moves: Wi-Fi credentials and floor / room / device ID must be configured again. Going back to a standard variant works over OTA.
  - Documentation: `documentation/en/en_bluetooth-proxy.md` / `documentation/de/de_bluetooth-proxy.md` (function, measurements, partition layout, radio coexistence with Wi-Fi/ESP-NOW).
- CI: `ventosync-nosensor-btproxy` is validated in `lint.yaml`, built and released with all other variants and additionally compiled on **every pull request** (little partition headroom). `upload_all.sh` validates the config.

### Removed

- Two Windows `Zone.Identifier` metadata files committed by accident under `EasyEDA-Pro/`; `.gitignore` now ignores `*Zone.Identifier` everywhere.

## [0.10.32] - 2026-10-01

### Added

- **PCB v2.0 support** (ESP32-C6-MINI-1U-H4 on board, no MCP23017, U.FL antenna without RF switch):
  - New variants **`ventosync_v2_nosensor.yaml`** and **`ventosync_v2_bme680_only.yaml`** — same features, build flags and sensor packages as `ventosync_nosensor.yaml` / `ventosync_bme680_only.yaml`.
  - Own `firmware_variant` values `ventosync-v2-nosensor` / `ventosync-v2-bme680-only` → own OTA manifests. A v1 device is never offered v2 firmware and vice versa.
  - Front panel buttons on native GPIOs: Power **GPIO2**, Mode **GPIO3**, Level **GPIO6** (external 10 kΩ pull-ups on the PCB). All other GPIOs (I2C 22/23, PCA9685 OE 21, fan 19/20, NTC 0/1, radar UART 16/17) are identical to v1.
  - `init_external_antenna()` is **not** called on PCB v2 — it would drive GPIO3 (BTN_MOD) and GPIO14 (expansion header) as outputs.
  - The BMP388 of PCB v2 is pin- and driver-compatible with the BMP390 (same address 0x76); `sensor_BMP390.yaml` is reused unchanged, entity names stay the same.
- CI: both v2 variants are validated in `lint.yaml` and built and released with all other variants; pull requests additionally compile `ventosync-v2-nosensor` (one compile per board package). `upload_all.sh` validates both v2 configs.

### Changed

- **Board abstraction** (`packages/base/`, new `packages/board/`):
  - `packages/base/ventosync_core.yaml` — board-independent core (former content of `ventosync_base.yaml` without the hardware I/O, the buttons and the RF switch boot hook).
  - `packages/base/ventosync_base.yaml` is now the **PCB v1.0** board base (`ventosync_core.yaml` + `packages/board/pcb_v1.yaml`); `packages/base/ventosync_base_v2.yaml` is the **PCB v2.0** base (`ventosync_core.yaml` + `packages/board/pcb_v2.yaml`).
  - MCP23017 hub and reset switch moved from `hardware_io.yaml` to `packages/io/hardware_io_mcp23017.yaml` (v1 only).
  - `logic_buttons.yaml` defaults to the v2 native GPIOs; `pcb_v1.yaml` re-maps the three buttons to MCP23017 GPA0–GPA2 via `!extend`.
- **No functional change for PCB v1.0:** the existing variant YAMLs are untouched; `esphome config` of all six v1 variants (incl. the generated `nosensor_mqtt`) renders the same components and settings as 0.10.31 — only the order of top-level component lists and of the `on_boot` entries differs (`on_boot` runs by priority, not list order).

## [0.10.31] - 2026-09-26

### Security / Stability

- **H-1: Unauthenticated OTA uploads closed** (`packages/base/esp32c6_common.yaml`):
  - The CI removed the OTA password from the release binaries, so every device running a GitHub release accepted firmware on port 3232 from anyone on the LAN. `ota: - platform: esphome` now uses `encryption:` without its own key: ESPHome 2026.9 reuses the api encryption key and **requires** encrypted, authenticated uploads. The OTA password (`otapw`) is gone — ESPHome does not allow `password` together with `encryption`.
  - `web_server: ota: false`: the local web server no longer accepts firmware at `http://<device-ip>/update` (plaintext, no authentication — it bypassed the OTA encryption). The captive portal keeps its upload page while the fallback hotspot is active. ESPHome 2026.9 still logs "OTA encryption does not cover the web_server OTA platform"; that warning ignores this option.
  - Updates via the Home Assistant update entity / GitHub release (`http_request`) are unchanged.
  - **Limitation:** the api key is compiled into the firmware and the GitHub release binaries are public, so the key of release firmware is not secret — anyone who extracts it from a downloaded release can still flash and control devices on the LAN. The encryption raises the bar (no more zero-effort uploads), it does not make release firmware safe on an untrusted LAN. Real protection requires a self-built firmware with a private key (see README, "OTA Security").
- **Release builds require the `API_ENCRYPTION_KEY` secret** (`.github/workflows/build.yaml`): push and `workflow_dispatch` builds abort instead of silently falling back to the public dummy key, which would now also be the OTA key of every released device. Pull requests (incl. forks) still build with the dummy key and a warning.

### Changed

- Removed the no-longer-needed OTA password patch from `build.yaml` and `otapw` from `secrets_example.yaml`; the example now documents how to generate the api key and that it must match the repository secret.

### Migration

- **All devices must share the api key stored in the repository secret `API_ENCRYPTION_KEY`.**
- Devices on ≤ 0.10.30 only accept the OTA password, which the ESPHome CLI no longer sends: install 0.10.31 once **via the Home Assistant update entity** (or USB). Afterwards `upload_all.sh` / `esphome run` work again with the key.

## [0.10.30] - 2026-09-25

### Changed

- **ESPHome 2026.8.0 → 2026.9.0** (`.github/workflows/build.yaml`, `.github/workflows/lint.yaml`, `upload_all.sh`):
  - CI builds and validates with ESPHome `2026.9.0`. All six variants (incl. the generated `nosensor_mqtt`) pass `esphome config` unchanged — no YAML migration needed.
  - The version is now set once per workflow as `ESPHOME_VERSION` instead of being repeated in the install steps.
  - The PlatformIO/build cache key and its restore keys now contain the ESPHome version, so a build never restores the build directory or toolchain of another ESPHome release.
  - `upload_all.sh` aborts if the locally installed ESPHome differs from the CI version (override: `ALLOW_ESPHOME_MISMATCH=1`), so OTA-flashed firmware matches the release binaries. The script was converted from CRLF to LF line endings (required for the new `if` block under `bash`).
- ESPHome 2026.9 requires **Python 3.12–3.14** for local installs; the install instructions in `Readme.md` / `Readme_de.md` now pin `esphome==2026.9.0` instead of `--upgrade`.

## [0.10.29] - 2026-09-25

### Changed

- **ESP-NOW protocol v10 → v11** (`components/ventilation_group/ventilation_group.h`, `components/ventilation_group/__init__.py`, `components/ventilation_logic/room_fusion.h`, `packages/base/ventosync_base.yaml`):
  - `VentilationPacket` gains `vacation_pre_mode_index` and `vacation_pre_intensity` (2 bytes, packet size 76 of the 250 available), the pre-vacation room state of the device that is **leading** the vacation. Every other device sends `VACATION_SNAPSHOT_NONE` (`0xFF`), so an adopted snapshot is never re-broadcast and cannot latch between devices.
  - New `ventilation_group` config keys `vacation_state_global`, `pre_vacation_mode_index_global` and `pre_vacation_intensity_global`, wired in `ventosync_base.yaml`.
  - **All devices of a room must be flashed together**, as with every protocol bump — nodes reject packets carrying a different protocol version.

### Fixed

- **Vacation mode restored the vacation state instead of the pre-vacation state** (`components/helpers/vacation_helpers.h`, `components/ventilation_logic/room_fusion.h`): every device snapshots its own mode and fan level when Home Assistant flips the vacation toggle, but the room leader applies the vacation preset and broadcasts `MSG_STATE` immediately — and that packet can reach a follower **before** its own HA push does (both arrive within milliseconds, in whatever order Home Assistant notifies its subscribers). Such a follower saved `Stoßlüftung` / level 1 as its "previous" state and would have restored exactly that if it ever had to act on its own (Master unreachable, or promoted to Master mid-vacation). Followers now adopt the leader's snapshot from the packet (`vacation_adopt_leader_snapshot()`, `leader_vacation_snapshot()`, checked every 10 s); if several devices claim to lead after a Master outage, the lowest device ID wins, deterministically on every device of the room. Writes are free when nothing changed — ESPHome only persists a global on a real value change. Unit test **T-7v** covers the sentinel, the range validation, the freshness window and the split-brain tie-break.
- **NaN vacation intensity applied the mode without its fan level** (`components/helpers/vacation_helpers.h`): the range check `intensity < 1 || intensity > 10` is false for `NaN` (every comparison with `NaN` is), so an uninitialized `number.urlaubsmodus_intensitat` slipped through and was passed to the fan call as-is. `NaN` is now tested explicitly and falls back to level 1 like any other out-of-range value.

### Documentation

- **Vacation mode guide corrected** (`documentation/en/en_vacation-mode-ha-setup.md`, `documentation/de/de_vacation-mode-ha-setup.md`):
  - "The Master saves its current mode" was wrong — **every** device snapshots, only the Master *applies* and *restores*; a device acts on its own solely when no Master of its room is reachable.
  - Added the shared snapshot (protocol v11) with the race it fixes.
  - Documented that an unavailable helper (e.g. during an HA restart) does not end the vacation — only a real `off` does — and that the vacation preset entities are **not** synchronized room-wide.
- Corrected the column header of the configuration table in `documentation/en/en_smart-automatic-logic.md` and `documentation/de/de_smart-automatic-logic.md`: it lists **YAML IDs**, not HA entity IDs (introduced in 0.10.28), and now points to the entity guide for the real HA entity IDs.
- Updated the protocol version references in `CLAUDE.md`, both READMEs, both ESP-NOW guides, both Smart Climate Control guides, both Window Guard guides, both dashboard guides and the component/package READMEs.

## [0.10.28] - 2026-09-25

### Fixed

- **Mode-switch hold-off no longer leaks the distrusted PID demand into the room** (`components/helpers/auto_mode.h`):
  - The hold-off introduced in 0.10.15 zeroed only the *local* `demand`, but `calculate_combined_demand()` had already published the same value as `local_pid_demand` — the value the device broadcasts. Peers fuse the **maximum** of all peer demands, so within the hold-off window a transient PID spike ramped the whole room up while the device that switched modes correctly held at its minimum level. `local_pid_demand` is now set to `NaN` ("no data", skipped by `room_max_peer_demand()`) while the hold-off is active.
  - The window is narrow — the spike can only appear from the second evaluation cycle onwards (~10 s) until the hold-off expires (15 s), and a peer only sees it if a heartbeat or state packet falls into it — but the effect was room-wide.
- **Hold-off timing is now wrap-safe** (`components/ventilation_logic/room_fusion.h`, `components/helpers/globals.h`): the deadline was computed as `now + 15000`, the one place in the codebase violating the project rule "always `now - last < interval`". Extracted into the pure, unit-tested `ventosync::room::Holdoff` (self-disarming) with the duration as `MODE_SWITCH_HOLDOFF_MS`. Unit test **T-7u** covers the window boundaries, re-arming and the millis() rollover.

### Documentation

- **Smart-Automatik guide brought back in sync with the code** (`documentation/en/en_smart-automatic-logic.md`, `documentation/de/de_smart-automatic-logic.md`):
  - Added the **room-wide demand fusion** (section 3), which was missing entirely: `max(local, highest fresh peer demand)`, why only the own local-sensor demand is broadcast, and that a Master without sensors therefore regulates the room like the sensor device.
  - Added the **mode-switch hold-off** and the "demand is NaN → hold the last state" abort.
  - Completed the **temperature fallback chain** (section 1) with the 4th stage, the own held reading (≤ 30 min), and resolved the contradiction with section 4 about the frozen NTC in continuous ventilation (it is deliberately neither used nor broadcast).
  - Completed **Master/Slave** (section 5): slaves clamp the Master's level into their own window and fall back to their own calculation when the Master is stale; the ±2 ramp step right after a mode change.
  - Section 6 now states that the CO2 emergency and mold guard are fed with the **room-wide** worst case, not the local sensor alone.
  - Reworked the flow diagram: HVAC coordination gating the mode decision, the summer-bypass re-measure guard, hold-off, NaN abort and the level clamp.
  - Configuration table: corrected the entity display names (`Smart-Automatik …`, not `Automatik …`), split the mixed ID column into entity ID and C++ global, and added the missing `Smart-Automatik: Sommerkühlung Schwelle`.
- Corrected the stale ESP-NOW protocol version in `components/ventilation_group/Readme.md` (v9 → v10).

## [0.10.27] - 2026-09-24

### Fixed

- **Child lock cleared on every reboot:** `switch.kindersicherung` had no `restore_mode`; ESPHome's default `ALWAYS_OFF` ran its turn_off action at boot and set `child_lock_active` to false — after every OTA update or power loss the panel was unlocked although the docs promised persistence. Now `restore_mode: DISABLED` (state comes from the NVS global only).
- **Vacation mode could restore the wrong state in multi-device rooms:** every device snapshotted and applied the vacation preset on its own. A peer's MSG_STATE could switch a device into the vacation mode before its own HA trigger arrived, so it saved the vacation state as its "previous" state; on deactivation all devices restored and broadcast their snapshots and the last one won — the room could stay in Stoßlüftung level 1. Now only the room leader (Master, or a device without a reachable Master — `vacation_is_room_leader()`) applies and restores; the other devices follow its MSG_STATE. The persistent `vacation_state` (0 inactive / 1 following / 2 leading) makes repeated triggers idempotent and lets a device that led the activation restore even if the Master is back by then. Devices that are in vacation mode while updating: toggle the helper off and on once.

### Changed

- Comfort & safety docs (EN/DE): slew rate is 10 % of full speed per second (≈ 2.8 % PWM/s, not 5 % PWM/s); cycle example corrected (level 2 = 68 s, level 6 = 59 s per direction); virtual RPM = speed fraction × 4200, tacho is display only (no closed loop); direction sensor is `text_sensor.lufter_richtung` with German values; child lock is toggled by holding the **Mode** button alone (not Mode + Level), 8 LEDs flash, dashboard stays unblocked; vacation mode led by the Master. Child-lock implementation docs (EN/DE) and `Readme_de.md` corrected accordingly; vacation setup guides updated.

## [0.10.26] - 2026-09-24

### Fixed

- **Power button could not switch on after "Aus":** switching off (Power button, HA, Mode button) stored mode index 4; the next short press "restored the last mode" — i.e. "Aus" again — so the fan stayed off. The last active mode is now kept in `last_active_mode_index` (0–3, restored after reboot) and restored by the Power button and the HA fan *turn on*.
- **"Aus" was only half room-wide:** switching off reached all peers, but a device in `MODE_OFF` ignored every group command ("autonomy" check in `on_packet_received()`), so after a room-wide off every device had to be switched on individually, and a slave switched on while the Master was off was turned off again by the next heartbeat. `Aus` is now a normal room mode: switching on at any device (Power button, HA, dashboard) starts the whole room with the last active mode.
- **Standalone devices rebooted every 15 minutes:** without a Home Assistant client the ESPHome API rebooted the device after its default `reboot_timeout` (15 min). Set to `0s`; Wi-Fi loss is still handled by `wifi.reboot_timeout`.
- **Peer LEDs in "Aus":** a device switched off by a peer turned off all LEDs incl. the power LED, while a locally switched-off device kept it lit. Both now behave the same (power LED on, mode LEDs off).

### Removed

- **Long press (> 5 s) "Light Sleep":** it only switched off Wi-Fi (and with it ESP-NOW) and the panel LEDs — CPU, sensors and radar kept running, the documented "< 0.1 W / radar off" was never true — and it ended by itself after 15 minutes (API reboot timeout) with the fan running again in the previous mode. The rev. 1 PCB cannot wake the ESP32 from deep sleep with a button, so there is no sleep state any more. Removed `handle_button_power_long_click()`, the `system_sleep` / `system_wakeup` scripts, the `system_on` global and the wake-up sync watchdog (`sync_timeout_ms`). A press shorter than 10 s now always toggles; > 10 s still restarts the device (mode kept).

### Changed

- Operating-modes docs (EN/DE), Off: room-wide behaviour, Power button, no sleep mode (hardware limitation); control-panel docs, READMEs, CLAUDE.md updated accordingly.

## [0.10.25] - 2026-09-24

### Changed

- **Stoßlüftung runs one-way** (`ventilation_state_machine.cpp`): during the 15 min burst the fan now runs in one direction like `Durchlüften` (Phase A in, Phase B out) instead of push-pull alternation every 50–70 s — more air exchanged (no ramps, no back-and-forth of the air in the core) and better moisture removal. Every second burst inverts the direction; the flip happens during the pause, never under load. This matches the original VentoMaxx control (direction change after every 2 h cycle). Soft start / stop (5 s) at both ends of each burst remain. The burst level is the manual fan level (plus radar offset) — there is no separate boost level.
- Operating-modes docs (EN/DE), Boost Ventilation: one-way bursts, manual level instead of a non-existent "boost level", real direction change, room synchronization, winter note (no heat recovery during the burst; vacation mode can use `Wärmerückgewinnung`); overview table cycle "2 h (15 / 105 min)" instead of "Continuous (15 min)".
- Entity docs (EN/DE): removed the non-existent `sensor.ventilation_timer_remaining`; EN mode select corrected to `select.luefter_modus` with its real German options. VentoMaxx comparison: time is fixed (15/105 min), only the level is selectable. READMEs, comfort features and component README: ramps apply at direction changes (heat recovery) and burst start/end.

### Fixed

- **Stoßlüftung schedule not aligned across the room:** each device ran its 2 h burst/pause schedule on its own timer and the sync only compared the `Durchlüften` timer. A restarted device began a new burst while its partner paused, and once the per-burst direction counters diverged, both devices of a push-pull pair blew in the same direction — until the mode was changed. The schedule is now a 4 h super-cycle (two bursts) derived from one anchor; its remaining time is sent in the existing `remaining_duration_ms` field and slaves re-align to the **Master** when they differ by more than 2 s (a rebooted slave never restarts the room's schedule). Same packet layout, no protocol bump — **flash all devices of a room** for the alignment to take effect.

### Added

- Unit test T-7t (one-way bursts, direction inversion, Master schedule sync incl. rebooted slave, `millis()` wrap).

## [0.10.24] - 2026-09-24

### Fixed

- **Durchlüften timer `0` ran for 1 minute:** `set_ventilation_timer()` and `cycle_operating_mode()` clamped the timer to ≥ 1 min, so the documented "0 = continuous" ended the mode after 60 s. `0` now means continuous operation; only values > 0 are clamped to 1–1440 min.
- **UI kept showing "Durchlüften" after the timer expired:** the state machine fell back to heat recovery, but the mode index, the HA select, the fan preset and the Master heartbeat still said "Durchlüften" (the mode button then jumped to "Stoßlüftung"). The state machine now raises `ventilation_timer_expired`; `handle_ventilation_timer_expiry()` (1 s interval) switches the UI to "Wärmerückgewinnung" and broadcasts the new mode index.
- **Summer bypass used a frozen temperature:** in continuous ventilation the phase-locked NTC filter only publishes the NTC facing its own air stream, the other one froze — but `get_effective_temperatures()` kept using (and broadcasting) it. A Phase-B Master therefore kept its night-time outdoor temperature and the bypass could not end on "outdoor ≥ indoor − 0.5 °C", drawing in warm morning air. Now only the measurable NTC is used; the missing value comes from a peer or the device's last reading (≤ 30 min, `ventosync::room::HeldReading`), and if none is available `guard_summer_bypass()` returns to heat recovery and blocks re-entry for 5 min to re-measure.

### Changed

- Operating-modes docs (EN/DE), Cross-Ventilation: timer range/semantics, return to heat recovery, the real summer-bypass conditions (HA `sommerbetrieb`, threshold slider, AC lock, release hysteresis — no time-of-day condition), temperature handling during one-way flow. Smart-automatic-logic docs, entity docs and READMEs: `vent_timer` applies only to `Durchlüften` (not `Stoßlüftung`) and returns to heat recovery (not "the previous mode"); AC state wording updated to the HA action.

### Added

- Unit tests: timer-expiry event and continuous timer in "Ventilation Timer", T-7s (held reading).

## [0.10.23] - 2026-09-24

### Fixed

- **Presence offset unbalanced push-pull pairs** (`automation_helpers.h`, `room_fusion.h`): the radar presence offset (`auto_presence_val`, "Radar Lüfter-Anpassung") was evaluated per device — if only one device of a push-pull pair saw a person, it ran e.g. at level 5+3 while its partner stayed at 5, so supply and exhaust airflow no longer matched. Presence is now **room-wide**: each device shares its own LD2450 presence (`ROOM_FLAG_PRESENCE`, bit 3 of `room_flags`, held 30 s against flicker, broadcast immediately on change) and every device applies the offset while presence is detected anywhere in the room. Backward compatible (same packet layout, no protocol bump): devices still on 0.10.22 just don't share their presence.

### Changed

- Operating-modes docs (EN/DE), Heat Recovery: exact direction interval per level (level 5 = 61 s, was documented as 60 s), clarified that 50–70 s is the time **per direction** (full cycle 100–140 s) with 5 s ramps, fan level kept when switching from Smart Automatic, presence adjustment described correctly (only while occupied, all manual modes, room-wide, never in Smart Automatic), 85 % marked as manufacturer figure with a pointer to the measured `sensor.wrg_effizienz`.
- Corrected the presence slider description in the entity docs (actual entity name "Radar Lüfter-Anpassung"), the VentoMaxx comparison and the misleading `auto_presence_val` comment in `globals_automation.yaml`.

### Added

- Unit test T-7r (presence hold, peer presence fusion).

## [0.10.22] - 2026-09-23

> **Breaking (Smart Climate Control, Window Guard):** ESP-NOW protocol **v10** — flash **all devices of a room** together. AC state and window state now come from Home Assistant **automations** calling the API actions `set_ac_active` / `set_window_open` (the imported `binary_sensor.ventosync_hvac_active_room_<room_id>` and `binary_sensor.ventosync_window_lock_room_<room_id>` are no longer read — existing HA helpers can serve as the automations' triggers). The "Klima-Koordination" switch starts **off** after the update — switch it on once per room. Setup: `documentation/en/en_smart-climate-control.md`, `documentation/en/en_window-guard-ha-setup.md`.

### Fixed

- **Smart Climate Control fan cap not enforced** (`VentilationLogic::calculate_auto_target_level()`, `auto_mode.h`): the level hysteresis held the *unclamped* current level, so a fan running at level 6 stayed at 6 when the AC cap (e.g. 3) applied and the demand was ≥ 0.625 of the window. The level mapping is now a pure, unit-tested function whose result always lies inside the level window (also when the user lowers `automatik_max`, and when the window grows back after the AC turns off). Slaves clamp the level adopted from the Master to their own window as well.
- **Window Guard listened to the wrong room:** `window_sensor_id` was derived from the compile-time `${room_id}` (default `1`) as well — devices assigned to another room at runtime were paused by room 1's windows and ignored their own. Replaced by the HA API action `set_window_open`, shared room-wide over ESP-NOW. A pushed "open" expires after 15 min (reads as closed), so a lost HA connection can never keep the ventilation stopped.
- **AC state from the wrong room:** the AC entity ID was derived from the compile-time `${room_id}` substitution (default `1`), while the room is configured at runtime — every device listened to room 1. Replaced by the HA API action `set_ac_active`, shared room-wide over ESP-NOW (independent of the room ID).
- **Inconsistent per-device switch:** with the switch on only some devices, the Master's level governed the room while a slave reported "Aktiv (gedrosselt)", and a throttled Master adopted humidity-driven demand from unthrottled peers. The switch is now **room-wide** (synced like the sliders) and the AC state is shared, so every device of the room applies the same profile.
- **Slider ranges vs. ESP-NOW:** peers could push values outside the HA slider ranges (400–5000 ppm, level 1–10). Config sync now adopts only values inside the slider ranges (shared constants `CO2_THRESHOLD_*`, `EMERGENCY_CO2_*`, `MAX_FAN_LEVEL_CONFIG_*` in `hvac_coordinator.h`) and the coordinator clamps them.
- **Room-wide fusion with long sync intervals:** peer data was only trusted for 5 min, so with an ESP-NOW sync interval ≥ 3 min CO2/humidity/demand fusion never saw fresh peers. The window is now max(5 min, two heartbeats), capped at the 15-min peer timeout.

### Added

- HA API action **`set_ac_active`** (`active: bool`) and the diagnostic binary sensor **"Klima aktiv (HA-Signal)"**. A pushed AC state expires after 15 min (`AC_STATE_MAX_AGE_MS`) — the recommended HA automation re-sends it every 5 min.
- HA API action **`set_window_open`** (`window_open: bool`) and the diagnostic binary sensor **"Fenster offen (HA-Signal)"**.
- ESP-NOW `VentilationPacket::room_flags` (protocol v10): bit 0 room-wide HVAC switch, bit 1 the sender's own HA AC state, bit 2 its own HA window state (never fused values). A local change triggers an immediate broadcast.
- Unit tests T-7n (AC state sources: expiry, API link, peers), T-7o (config ranges, fusion window), T-7p (level window regression), T-7q (window state: expiry, peers).

### Removed

- Substitutions `hvac_ac_sensor_id` / `window_sensor_id`, the imported HA binary sensors `hvac_ac_active` / `window_locked` and the `window_sensor` option of `ventilation_group` (replaced by the API actions).

## [0.10.21] - 2026-09-23

### Fixed

- **Room-wide demand fusion without a feedback loop** (`components/helpers/auto_mode.h`, `components/ventilation_logic/room_fusion.h`):
  - Root cause of the latching demand fixed in 0.10.20: devices re-broadcast their *fused* demand (max of local and peer), so two devices kept each other at 1.00. Each device now broadcasts **only the demand of its own sensors** (`pid_demand`, NaN without sensors); fused values are never re-broadcast.
  - Restored room-wide demand adoption, now as the maximum over **all** fresh peers (`peers[].pid_demand`, max age 5 min) instead of the last received packet. A Master without sensors again follows the sensor device with its full CO2 **and** humidity PID (integral term, hysteresis, enthalpy guard) instead of the proportional-only CO2 estimate introduced in 0.10.20.
  - **Humidity:** 0.10.20 dropped humidity demand propagation entirely; since slaves follow the Master's level, a room whose Master has no humidity sensor ignored high humidity. Fixed by the demand fusion above.
  - **Mold guard (Smart Climate Control):** uses the room-wide highest rH (local SCD41 + peers' `room_humidity`, with the temperature of the same spot) instead of the local SCD41 only.
  - Room-wide CO2 for Smart Climate Control now trusts peer values for 5 min again (was 15 min in 0.10.20); the "via Peer" log flag also covers a higher peer reading.
  - Devices outside Smart-Automatik no longer advertise a frozen demand.
  - Note: flash **all** devices of a room — an old firmware still re-broadcasts fused demand.

### Removed

- `last_peer_pid_demand`, `has_peer_pid_demand`, `last_peer_co2`, `has_peer_co2` (`VentilationController`) and `ventosync::hvac::select_co2_source()` — replaced by the `ventosync::room` helpers (unit tests T-7k … T-7m).
- Accidentally committed `components/helpers/auto_mode.h.bak` and the `tests/test_runner` binary; `*.bak` added to `.gitignore`.

## [0.10.20] - 2026-09-23

### Fixed

- **Room-wide CO2 Sensor Fusion** (`components/helpers/auto_mode.h`):
  - Fixed an issue where a device without a local CO2 sensor could adopt a high peer PID demand during a CO2 spike and continue propagating it via ESP-NOW, locking the entire room group in a high-demand state even after the actual CO2 levels returned to normal.
  - Replaced the blind adoption of peer PID demand (`last_peer_pid_demand`) with an explicit "room-wide maximum CO2" calculation (`get_room_max_co2()`). Each device now independently calculates its own PID demand based on the highest actual CO2 value measured anywhere in the room.
  - This eliminates the feedback loop and ensures the system always reacts to the true current air quality.
  - The HVAC coordinator now also leverages this unified `get_room_max_co2()` function for robust room-wide CO2 evaluation.

## [0.10.19] - 2026-09-19

### Added

- **Per-device air quality on the local web dashboard** (`components/wrg_dashboard/`, `components/ventilation_group/`, `packages/base/ventosync_base.yaml`):
  - Every card in the "Verbundene Geräte (ESP-NOW)" tile — including the local device — now shows a **Luftqualität** block with CO2 (ppm), rating, temperature and relative humidity, mirroring the standalone "Luftqualität" tile.
  - The values come from whichever climate sensor the device actually has: SCD43, or the BME680 eCO2 / humidity fallback. A device without a climate sensor shows `--`.
  - The CO2 rating is computed with `VentilationLogic::get_co2_classification()`, the same function that feeds the local tile, so peer cards and the local tile can never disagree.
  - Room temperature moved from the technical block into the new air quality block, so it is no longer shown twice per card.

### Changed

- **ESP-NOW protocol v8 → v9** (`components/ventilation_group/ventilation_group.h`, `components/ventilation_group/__init__.py`):
  - `VentilationPacket` gains `room_humidity` (float, SCD41 → BME680 fallback, mirroring the existing `room_temp` chain); `room_co2` and `room_temp` were already shared since v8. Packet size is 73 bytes, well inside the 250-byte ESP-NOW payload limit, and a new `static_assert` now guards that bound.
  - New `ventilation_group` config keys `scd41_humidity_sensor` and `bme680_humidity_sensor`, wired in `ventosync_base.yaml`.
  - **All devices of a room must be flashed together**, as with every protocol bump — nodes reject packets carrying a different protocol version.

### Documentation

- Updated `documentation/*/…local-web-dashboard.md` with the new air quality fields, and the protocol version references in `CLAUDE.md`, both READMEs, both ESP-NOW guides, both Smart Climate Control guides and the component/package READMEs.

## [0.10.18] - 2026-09-19

### Fixed

- **Documentation review of `Readme.md` / `Readme_de.md`** — corrected factual errors found by verifying every claim against the firmware:
  - **Broken table-of-contents anchors**: 24 of 39 internal links in `Readme.md` and 27 of 40 in `Readme_de.md` did not resolve on GitHub. The files mixed two anchor conventions; GitHub strips the emoji but keeps the variation selector. All internal links regenerated from the rendered headings and verified against GitHub's own renderer.
  - **Fan PWM table**: the PWM columns for levels 2–9 were derived from a linear level→speed mapping, while the firmware uses the quadratic curve in `ventilation_logic.cpp` (`0.005x² + 0.055x + 0.10`). Recomputed from the actual formula (e.g. level 5: 18.9 % → **21.7 %** direction A). The performance and RPM columns were already correct.
  - **Operating mode numbering**: modes 3 and 4 were listed in the wrong order (Boost before Cross-Ventilation), contradicting the documented button sequence and the mode indices in `globals.h` / `user_input.h` (2 = `Durchlüften`, 3 = `Stoßlüftung`). Corrected in both READMEs and in `documentation/*/…operating-modes.md` (overview table and detailed sections).
  - **Non-existent Home Assistant entities**: `number.max_led_brightness` → `number.led_max_brightness_config` (range 5–100 %, not 0–100 %), `number.auto_CO2_threshold` → `number.auto_co2_threshold` (400–2000 ppm), `number.lueftungsdauer` → `number.vent_timer`, `select.modus_lueftungsanlage` → `select.luefter_modus`. Mode values corrected from invented English strings to the actual German select options.
  - **LED auto-dimming**: documented as 60 s and configurable via `ui_active_timeout`; the firmware uses a hardcoded 30 s (`ui_timeout_script` in `packages/ui/ui_controls.yaml`) and has no such parameter. Corrected in both READMEs and both control-panel guides.
  - **ESP-NOW protocol version**: `Readme.md`, `Readme_de.md` and both ESP-NOW guides still referenced protocol v4 (current: v8).
  - **PWM direction labels in `CLAUDE.md`** were swapped relative to `ventilation_logic.cpp` (< 50 % = exhaust, > 50 % = supply); the level 5 values were corrected there as well.
  - **Smart Climate Control scope**: the three threshold sliders have been room-wide since 0.10.14; both READMEs now state this and that only the enable switch is per device.
  - Added the missing `ventosync_NTConly.yaml` variant to the configuration sections, added the missing vacation-mode entities to `Readme_de.md`, clarified the fan/timer entity descriptions, noted that the level 10 energy figure is calculated at the upper 6.0 W bound, and refreshed the stale version-bump example.

### Changed

- **`Readme_de.md` restructured to match `Readme.md`** — the German README duplicated the content of `de_operating-modes.md` and `de_control-panel-operation.md` inline, so the same facts had to be maintained twice. The detailed per-mode sections and the button/LED tables are now condensed to the same overview table plus guide link that the English README uses. Both READMEs now have an identical heading structure (47 headings, same levels).
  - This removed two errors that existed only in the inline duplicate: a cycle time of "Stufe 5: 50 Sek." (the formula in `ventilation_logic.cpp` yields ~60 s, as the guide states) and a reference to the non-existent global `co2_min_fan_level`.
  - Content that existed only in the README was preserved in the guides first: the "what is a PID controller" car analogy and a new behavior rule documenting the ESP-NOW group fallback for devices without their own sensors — both added to `de_operating-modes.md` and `en_operating-modes.md` to keep them in parity.

## [0.10.15] - 2026-09-04

### Fixed

- **Mode-Switch Holdoff Guard** (`components/helpers/auto_mode.h`):
  - After switching from a manual mode (e.g. Wärmerückgewinnung) into Smart-Automatik, stale PID output values caused the fan to immediately ramp up to the HVAC coordination max cap (default Level 3) despite very low CO2 levels (~600 ppm). Root cause: the PID controller's internal proportional term overwrote the reset-to-zero outputs set in `system_lifecycle.h` before the first genuine sensor cycle completed.
  - Added a 15-second holdoff (`mode_switch_holdoff_until_ms`) that forces `demand = 0.0f` after every mode switch into Smart-Automatik. This ensures the fan starts at `min_level` and only ramps up once the CO2/humidity PIDs have processed real sensor data. The holdoff duration covers ~1.5 SCD4x update cycles (~5–30 s each).
  - Affects both normal Smart-Automatik and HVAC-coordinated operation. All 27 existing unit tests pass unchanged.

## [0.10.14] - 2026-09-02

### Changed

- **Smart Climate Control: room-wide thresholds & shared CO2 (ESP-NOW protocol v8)** (`components/ventilation_group/ventilation_group.h`, `components/ventilation_group/__init__.py`, `components/helpers/network_sync.h`, `components/helpers/auto_mode.h`, `components/ventilation_logic/hvac_coordinator.h`, `packages/globals/globals_automation.yaml`, `packages/ui/ui_controls.yaml`, `packages/base/ventosync_base.yaml`):
  - `VentilationPacket` gains `room_co2` (float) plus `hvac_co2_threshold`, `hvac_emergency_co2` (uint16) and `hvac_max_fan_level` (uint8); `PROTOCOL_VERSION` bumped 7 → 8 (simultaneous OTA rollout of all room devices required).
  - Devices without a CO2 sensor now evaluate the coordinator with the freshest peer CO2 reading (max age 5 min, `select_co2_source()`), fixing a Master without sensor that never throttled and the misleading "Ausgesetzt" status on sensor-less slaves. Status label is now `Ausgesetzt (kein CO2-Wert im Raum)` and only appears when no device in the room delivers CO2.
  - The three HVAC sliders are now **room-wide**: backed by new persisted globals `hvac_co2_threshold_val`, `hvac_emergency_co2_val`, `hvac_max_fan_level_val`, pushed to peers on change via `sync_settings_to_peers()` and adopted in `handle_config_sync()` (same authority rule as the Smart-Automatik min/max levels). First-boot values via new substitutions `hvac_default_co2_threshold`, `hvac_default_emergency_co2`, `hvac_default_max_fan_level`.
  - New `ventilation_group` config keys: `co2_sensor`, `hvac_co2_threshold_global`, `hvac_emergency_co2_global`, `hvac_max_fan_level_global`. Packet validation rejects `hvac_max_fan_level` outside 1–10.
- **Unit tests** (`tests/simple_test_runner.cpp`): T-7k covers CO2 source selection (local first, fresh peer fallback, stale peer rejected, coordinator escalation from peer CO2).

### Documentation

- Updated `documentation/*/…smart-climate-control.md` (room-wide thresholds, shared CO2, protocol v8 multi-device section), `documentation/*/…home-assistant-entities.md`, `CLAUDE.md` and the component/package READMEs (protocol v8).

## [0.10.13] - 2026-09-02

### Added

- **Smart Climate Control — HVAC Coordination** (`components/ventilation_logic/hvac_coordinator.h`, `components/helpers/auto_mode.h`, `components/helpers/globals.h`, `packages/ui/ui_controls.yaml`, `packages/integration/homeassistant.yaml`, `packages/base/ventosync_base.yaml`):
  - New pure, unit-tested state machine `ventosync::hvac::Coordinator` that restricts `Smart-Automatik` while the room air conditioner is active: CO2-only regulation with relaxed setpoint (default 1200 ppm, DIN EN 13779 IDA 3), fan level window `[1, hvac_max_fan_level]` (default 1–3), humidity PID ignored, summer bypass suppressed and heat recovery enforced.
  - Health guards with hysteresis: CO2 emergency override (enter ≥ `hvac_emergency_co2` = 1500 ppm, release ≤ `hvac_co2_threshold`; emergency kept ≥ setpoint + 100 ppm) and a mold guard (enter ≥ 70 % rH while outdoor air is drier in absolute terms, release ≤ 65 %). Without a CO2 reading the coordinator never throttles (`Ausgesetzt (kein CO2-Wert)`).
  - AC-state robustness: 120 s release debounce (`AC_RELEASE_DELAY_MS`) against compressor cycling and HA reconnects; unknown / unavailable entity or disconnected HA API is treated as "AC inactive" (fail-safe for health).
  - CO2 PID setpoint authority: `apply_co2_setpoint()` re-asserts the correct target every cycle (relaxed vs. user threshold) and resets the integral on change; humidity PID integral is reset when re-enabled.
  - New HA entities: `switch.klima_koordination` (`smart_climate_control`, default off, persisted), `number` sliders `hvac_co2_threshold` (800–1500 ppm), `hvac_max_fan_level` (1–5), `hvac_emergency_co2` (1200–2000 ppm), diagnostic `text_sensor` `hvac_status`, and the internal HA import `hvac_ac_active` bound to the new substitution `hvac_ac_sensor_id` (default `binary_sensor.ventosync_hvac_active_room_${room_id}`).
  - Multi-device rooms need no ESP-NOW protocol change: slaves already mirror the Master's discrete level and mode; the feature is configured per device.
- **Unit tests** (`tests/simple_test_runner.cpp`): T-7a–T-7j covering disabled transparency, standby, throttled profile and cap clamping, CO2 emergency hysteresis, emergency margin guard, AC release debounce, fail-safe unknown AC state, suspension without CO2, mold guard, and latch reset.

### Documentation

- Rewrote `documentation/en/en_smart-climate-control.md` and `documentation/de/de_smart-climate-control.md` to reflect the implemented behavior. Concept corrections found during review: the `climate` entity `state` (hvac_mode) must be mapped instead of the cycling `hvac_action` (would oscillate); mixed hvac_mode/hvac_action values in the original mapping fixed; `select.ventilation_mode` corrected to `select.luefter_modus`; the invented 1100 ppm "ramping" hysteresis replaced by the real PID + level-hysteresis behavior; the "humidity PID disabled" rule is unsafe while the AC runs in heating mode and was replaced by the mold guard; emergency now documented as also lifting the humidity suppression while keeping heat recovery enforced; HA setup example with template binary sensor added.
- Updated `Readme.md`, `Readme_de.md`, `documentation/*/…home-assistant-entities.md`, `documentation/*/…smart-automatic-logic.md`, `documentation/*/…roadmap-and-future-enhancements.md` (marked as implemented), `tests/README.md` and `CLAUDE.md`.

## [0.10.12] - 2026-08-30

### Documentation

- **Sensirion SCD43 Migration** (`Readme.md`, `Readme_de.md`, `documentation/`):
  - Updated all references across 26 markdown files from SCD41 to the upgraded Sensirion **SCD43** sensor model.
  - Fixed TOC anchors for the specialized SCD43 sensor board in English and German README files.
- **Modular Sensor Ecosystem & Dedicated 3D PCB Renderings** (`Readme.md`, `Readme_de.md`):
  - Added dedicated documentation for the modular room-specific sensor architecture sharing a unified 4-pin I²C connector (Header H2):
    - **SCD43**: CO₂ tracking for living and sleeping areas (human occupancy detection).
    - **SGP41 + SHT4x (SHT45)**: VOC, NOx, temperature, and absolute humidity for kitchens and bathrooms.
    - **SGP41**: VOC and NOx monitoring when ambient climate data is already available.
  - Added high-resolution 3D board renderings for the main PCB, SCD43 sensor board, SGP41 + SHT4x board, and standalone SGP41 board.
- **Aerodynamic Reverse Compensation Roadmap** (`documentation/en/en_roadmap-and-future-enhancements.md`, `documentation/de/de_roadmap-and-future-enhancements.md`):
  - Documented volumetric efficiency loss (30–50%) of standard axial fans (ebm-papst 4412 F/2 GLL) in reverse rotation due to blade profile camber and stator strut obstruction.
  - Added roadmap item for software-based flow balancing via configurable `REVERSE_COMPENSATION_FACTOR` in `calculate_fan_pwm()`.
- **Home Assistant Entity Documentation Harmonization** (`Readme.md`, `Readme_de.md`):
  - Aligned operating mode table entries with ESPHome `ui_controls.yaml` definitions (`select.luefter_modus` with exact German state options).

## [0.10.11] - 2026-08-29

### Documentation

- **Documentation Restructuring & Full 1:1 Bi-Directional Parity** (`documentation/`):
  - Standardized file naming convention across all documentation: `documentation/en/en_<name>.md` for English and `documentation/de/de_<name>.md` for German.
  - Added missing English documentation files (`en_co2-control.md`, `en_dynamic-configuration.md`, `en_ha-lovelace-dashboard.md`), achieving 100% parity with 24 complete documentation pairs.
  - Added missing German documentation files (`de_smart-automatic-logic.md`, `de_operating-modes.md`, `de_mqtt-integration.md`, `de_child-lock-implementation.md`, `de_system-architecture.md`, `de_architecture-review.md`).
  - Updated all cross-language navigation badges (`[Language: EN]` / `[Language: DE]`) across all 48 documentation files.
  - Updated all internal markdown references in `Readme.md`, `Readme_de.md`, `CHANGELOG.md`, `CLAUDE.md`, and subpage links.
  - Verified 446 markdown links across the repository with 0 broken references.

## [0.10.10] - 2026-08-29

### Documentation

- **Smart Automatic Mode Logic Review & Alignment** (`documentation/en/en_smart-automatic-logic.md`):
  - Corrected file references for PID controllers (`logic_automation.yaml` -> `logic_pid.yaml`).
  - Documented separated fallback chains for CO2 (`effective_co2` template sensor: SCD41 -> BME680 eCO2 -> 5min hold -> NaN) and Temperature (`auto_mode.h`: SCD41 Temp -> phase-locked NTC readings -> peer ESP-NOW).
  - Clarified NTC phase-lock behavior (physically fixed sensors with direction-locked filtering in `climate.h`, guaranteeing `temp_zuluft` represents outdoor and `temp_abluft` represents indoor).
  - Updated Mermaid flow diagram with hysteresis hold-state branch (`0.005 to 0.01`) and connection to Master evaluation.
  - Clarified PID demand conflict resolution as "Priority with Boost" (`max(CO2, Humidity)`) rather than exclusive suppression.
  - Added technical note regarding $K_d = 0.0$ tuning for CO2 regulation to prevent noise amplification from SCD41 sensors.

## [0.10.9] - 2026-08-27

### Added

- **Optional MQTT Integration Package** (`packages/integration/mqtt.yaml`):
  - Native ESPHome `mqtt:` component package for interoperability with external automation consumers (Node-RED, openHAB, ioBroker, IP-Symcon).
  - Additive architecture that coexists with the ESPHome Native API (`api:`) without replacing it.
  - Explicit `discovery: false` guard preventing duplicate entity registration in Home Assistant.
  - Automatic collision-free topic prefix generation `ventosync/${floor_id}/${room_id}/${device_id}` derived from existing device location substitutions.
  - Credential placeholders for `mqtt_broker`, `mqtt_port`, `mqtt_username`, and `mqtt_password` in `secrets_example.yaml`.
- **MQTT Documentation & Guides** (`documentation/en/en_mqtt-integration.md`, `Readme.md`, `Readme_de.md`):
  - Added comprehensive English setup tutorial with published topic hierarchies, multi-unit address mappings, broker configuration examples (Mosquitto HA add-on / standalone ACL), and standalone API timeout FAQs.
  - Added MQTT feature teaser and status badges to both `Readme.md` and `Readme_de.md`.
- **CI / Build Workflow Validation** (`.github/workflows/build.yaml`):
  - Extended GitHub Actions build matrix with `ventosync-nosensor-mqtt` to validate compilation of the MQTT package alongside dummy secrets on every push and PR.

### Security / Stability

- **Code Review & Helper Hardening** (`components/helpers/`, `components/ventilation_group/`):
  - **NVS Wear Protection**: Gated BME680 baseline writes by `save_interval_ms` (1h min) and `save_delta_pct` (2% change) in `bme680_iaq_engine.h`.
  - **T-1 / K-3**: Fixed `set_mode()` early-return when mode is unchanged to prevent redundant state resets.
  - **T-2 / K-4**: Guarded `get_cycle_pos()` against division-by-zero on zero cycle duration.
  - **T-3 / K-2**: Prevented ramp-factor overlap in `get_target_state()`.
  - **T-4 / H-2**: Added zero-guard and jitter tolerance in `sync_time()`.
  - **T-5 / K-1**: Enforced overflow bounds and proportional scaling in `set_cycle_duration()`.

## [0.10.6] - 2026-08-21

### Fixed

- **HRV Efficiency Metrics Logging** (`hrv_efficiency.h`, `sensor_hrv_efficiency.yaml`):
  - Added `sample_count` directly into `CycleResult` struct so callers retain access to integrated sample statistics after `finalize_cycle()` resets internal phase state.
  - Resolved logging bug where `get_sample_count()` was called post-reset, consistently reporting `Samples: 0`.
- **Time-Jump / Rollover Guard** (`hrv_efficiency.h`):
  - Replaced partial update on sample time-gap anomalies (>300s) with a complete phase reset and clean re-initialization to maintain mathematical integrity of temperature summation and sample counts.
- **Dead Code Cleanup** (`hrv_efficiency.h`):
  - Removed unused variable `prev_supply_temp` across struct members, reset routines, and integration steps.

### Documentation

- **Enthalpy Guard & Absolute Humidity Logic** (`Readme.md`, `Readme_de.md`):
  - Clarified the 2-stage humidity protection mechanism (Stage 1: PID threshold setpoint trigger, Stage 2: Enthalpy absolute humidity veto filter).
- **Stealth Mode** (`Readme.md`, `Readme_de.md`):
  - Highlighted automatic LED dimming/shutoff behavior to prevent light pollution in bedrooms at night.

## [0.10.01] - 2026-08-20

### Changed

- **ESPHome 2026.8.0 Migration**:
  - Migrated deprecated `platformio_options.build_flags` to `esphome.build_flags` across all 4 hardware variant configurations (`ventosync_nosensor.yaml`, `ventosync_NTConly.yaml`, `ventosync_bme680_only.yaml`, `ventosync_radar_only.yaml`).
  - Removed legacy PlatformIO configuration blocks (including `extra_scripts`) from `packages/base/esp32c6_common.yaml` to align with native ESP-IDF toolchain.
  - Simplified `text_project_version` sensor to directly consume `${project_version}`.
  - Automated build version bumping for ESP-IDF builds via `upload_all.sh`, CLI wrapper `esphome-build`, and automated Git `pre-commit` hook (`.git/hooks/pre-commit`).
- **Documentation Modularization**: Streamlined `Readme.md` and `Readme_de.md` by modularizing and extracting comprehensive guides into dedicated Markdown files under `documentation/` (Control Panel Operation, Comfort & Safety Features, ESP-NOW Mesh Communication, Local Web Dashboard, Window Guard HA Setup, Roadmap).

### Fixed

- **Compiler Warnings & Build Cleanliness** (ESP-IDF 5.5.5 / GCC 14):
  - Added `-Wno-address` to `esphome.build_flags` in `esp32c6_common.yaml` to suppress `-Waddress` warnings generated by ESPHome's placement-new component storage null-guards.
  - Resolved 32-bit RISC-V `-Wformat` format specifier warnings (`%u`/`%d` expecting `unsigned int` instead of `uint32_t`/`unsigned long`) across `climate.h`, `automation_helpers.h`, `ventilation_group.h`, and `sensor_hrv_efficiency.yaml`.
  - Fixed `-Wtype-limits` unsigned comparison warning (`>= 0`) on `pkt->auto_humidity_threshold_val` in `network_sync.h`.

## [0.9.25] - 2026-07-13

### Fixed

- **Critical Peer Recovery Loop** (`network_sync.h`): Moved `process_peer_events()` execution above the empty-queue guard in `process_queued_packets()` to ensure offline peer removal and discovery triggers run consistently every loop iteration.
- **NaN-to-int Undefined Behavior** (`network_sync.h`): Extracted a centralized, NaN-guarded helper `get_local_room_ids()` to replace direct float-to-int C-style casts across confirmation, status request, and reboot sync paths.
- **Malformed Input Validation** (`network_sync.h`): Added strict boundary validations for `current_mode_index` and `vent_timer_min` in `validate_and_parse_packet()` to drop invalid/out-of-range payloads from the wire.
- **Peer Cache Overflows** (`network_sync.h`): Implemented a `MAX_PEER_CACHE_SIZE = 10` capacity cap in `register_peer_dynamic()` to align with the LRU logic in VentilationController and avoid NVS overflow.
- **Queue Memory Growth**: Capped `peer_event_queue` length at `64` elements in `send_sync_to_all_peers()` to protect against heap exhaustion during disconnected states.
- **Compiler Warnings & Cast Safety**: Resolved C-style cast violations using `static_cast` and updated printf specifiers from `%d` to `%zu` for all `size_t` metrics to eliminate CI format warnings.

### Changed

- **State Sync Redundancies**: Consolidated duplicate writes to `auto_mode_active` into a single mode-mapping block and documented the ordering dependency on `on_packet_received()` in `handle_state_sync()`.

## [0.9.24] - 2026-06-15

### Added

- **System Sleep/Wakeup Scripts**: Added references to `system_sleep` and `system_wakeup` scripts in `globals.h` to support low-power transitions.

### Changed

- **Power Button Wakeup Integration** (`user_input.h`): Integrated `system_wakeup` script execution into `handle_button_power_short_click()`. When the system is off, a short click will now execute `system_wakeup` to restore the last active mode and wake the device from Light Sleep before enabling ventilation.
- **Documentation for Power Button States**: Updated `Readme.md` and `Readme_de.md` to document the distinct Power button states:
  - **Short Press**: Toggles ventilation ON/OFF. OFF stops the fan via 50% PWM while remaining online in Monitoring Mode (Wi-Fi/sensors active), whereas ON restores the last active mode and wakes from Light Sleep.
  - **Long Press (5s)**: Enters Light Sleep Mode (stops fan, turns off status LEDs, and disables the Wi-Fi radio to save power).
  - **Very Long Press (10s)**: Enters Light Sleep Mode and restarts the ESP32 (reboot).

## [0.9.23] - 2026-06-09

### Changed

- **Dashboard Design Reverted**: Reverted the custom styling, premium slate-blue color palette, Inter font, custom badges, and chart styles back to the original dark-gray and cyan theme, while keeping all structural layout improvements (stacked air quality/maintenance cards and split settings groups).

## [0.9.22] - 2026-06-09

### Changed

- **Dashboard UI Overhaul** (`dashboard_html.h`): Complete redesign of the WRG web dashboard with premium dark mode aesthetics and modern UX patterns:
  - **Typography**: Replaced system default font with Google Fonts *Inter* for a professional, modern appearance. Applied `font-variant-numeric: tabular-nums` for aligned numeric displays.
  - **Color Palette**: Migrated from neutral dark gray (`#121212`/`#1e1e1e`) to a premium Slate-Blue palette (`#0f172a`/`#1e293b`) with a harmonious extended color system (`accent`, `danger`, `warning`, `success`, `muted`, `subtle`).
  - **Label/Value Contrast**: Labels now use muted gray (`#64748b`) while values use high-contrast white (`#f1f5f9`, `font-weight: 600`). Unit suffixes (`°C`, `%`, `ppm`) rendered in smaller, subdued style to emphasize the actual data.
  - **Semantic Status Badges**: All status indicators (IN/OUT, Luftrichtung, CO2 Bewertung, Filter Alarm, Radar Präsenz) now use colored pill badges with semi-transparent backgrounds instead of plain text. Fixed misleading green color for "Stillstand" — now rendered in neutral gray.
  - **Layout Optimization**: Luftqualität and Wartung cards now stack vertically in the third column, eliminating the wasted space from the previous single-row Wartung card. Einstellungen section split into two logical groups: "Steuerung" and "Schwellwerte & Automatik".
  - **Section Headers**: Each card now features an icon badge with color-coded background for visual orientation (⚙ blue, 📡 cyan, 🌿 emerald, 🔧 amber, 🎛 violet, 📶 sky, 📈 pink).
  - **Micro-Animations**: Added `sensor-row:hover` highlight effect, card hover transitions (`border-color`, `box-shadow`), pulsing online indicators for connected ESP-NOW peers, input focus glow rings, and slider thumb glow effects.
  - **Input Styling**: All number inputs and selects now have rounded corners (`border-radius: 8px`), subtle borders, and a cyan focus ring. Hover effects on setting groups improve discoverability.
  - **Chart Improvements**: Reduced grid line opacity to ~15% for cleaner data visualization. Added semi-transparent area fill under RPM line. Improved tooltip styling with rounded corners and slate background. Applied Inter font to legends and axis labels.
  - **ESP-NOW Peer Cards**: Improved layout with more spacing and clearer value hierarchy. Local device visually distinguished with "(lokal)" label. Remote peers show pulsing cyan dot when online.

## [0.9.20] - 2026-06-09

### Fixed

- **Dashboard Mode Dropdown**: Fix Lueftermodus dropdown: option value Automatik -> Smart-Automatik to match actual ESPHome select entity option string in `dashboard_html.h`.

### Changed

- **Documentation Restructuring**: Restructured Setup & Installation sections in `Readme.md` / `Readme_de.md` with a unified hierarchical table of contents.
- **NTC Sensor Attenuation**: Updated deprecated attenuation `11db` -> `12db` in `sensor_NTC.yaml`.

## [0.9.19] - 2026-05-21

### Fixed

- **ESPHome Config Validation Errors**:
  - Removed the invalid `watchdog_timeout: 30s` option under the `esp32:` platform block in `esp32c6_common.yaml` and `dashboard_main.yaml` (since `watchdog_timeout` is an RP2040-only option). Task watchdog parameters for ESP32 are configured via SDKConfig options.
  - Removed the invalid `round_to_significant_digits` filter from `sensor_BMP390.yaml` (pressure sensor) and `sensor_SCD41.yaml` (CO2 sensor), which is not supported by ESPHome. Decimal precision is handled via `accuracy_decimals`.

### Changed

- **CI/CD Pipeline Security and Robustness (`.github/workflows/build.yaml` & `lint.yaml`)**:
  - Pinned ESPHome compilation and validation tools to version `2026.5.0` to match the target platform version.
  - Restricted global repository permissions to `contents: read`, with `contents: write` scoped specifically to the `release` job.
  - Added caching for pip dependencies and PlatformIO toolchains to drastically reduce build times.
  - Added compiler flags (`-std=c++17`, `-Wall`, `-Wextra`, `-Wpedantic`, `-fsanitize=address,undefined`) to unit tests for early memory leak and undefined behavior checks.
  - Securely passed secrets via environment variables instead of direct CLI injection.
  - Implemented defensive `sed` statements with path existence checks to prevent workflow failures when files are missing.
  - Replaced the hardcoded variant list for generating `manifest.json` update files with a dynamic shell expansion loop over `*.ota.bin` files.
  - Implemented file-based release notes generation to avoid bash escaping issues.

## [0.9.18] - 2026-05-21

### Added

- **ESPHome 2026.5.0 Migration**:
  - Configured watchdog timeout (`watchdog_timeout: 30s`) under the `esp32:` platform block in `esp32c6_common.yaml` and `dashboard_main.yaml` for improved stability.
  - Increased connection limit (`max_connections: 8`) under `api:` block in `esp32c6_common.yaml`, `wifi_ota.yaml`, and `dashboard_main.yaml` to support higher client concurrency.
  - Configured `safe_mode:` component across configurations for soft-brick boot recovery.
  - Optimized environmental sensors by adding `round_to_significant_digits: 4` filters to SCD41 CO2 and BMP390 pressure measurements.
  - Aligned GitHub Actions build and lint workflows to pin the compilation/lint tools to ESPHome `2026.5.0`.

## [0.9.17] - 2026-05-18

### Fixed

- **Critical Peer Sync Bug (Unsigned Underflow)**: Fixed a silent but fatal bug in the peer cleanup loop in `ventilation_group.h`. When a packet was received, its `last_seen_ms` was set with a fresh `millis()` call (e.g. `1005 ms`), slightly ahead of the loop's cached `now` timestamp (e.g. `1000 ms`). The unsigned subtraction `now - last_seen_ms` underflowed to ~`4.294.967.291 ms`, causing every freshly-received peer to be **immediately deleted within the same loop iteration**. As a result, no device ever retained its peers in memory, making room-wide ESP-NOW synchronization completely non-functional.
  - **Fix**: Added `now >= it->last_seen_ms &&` guard before the timeout comparison to prevent underflow. Peers are now correctly retained until the 15-minute `PEER_TIMEOUT_MS` timeout.

- **Humidity Demand Silently Suppressed During CO2 Control**: When CO2 was controlling (i.e., CO2 demand ≥ `0.01`), the humidity demand was completely discarded (`local_demand = co2_demand` only). This meant that if humidity needed Level 6 while CO2 only needed Level 3, the system would under-ventilate for humidity for 30+ minutes until CO2 released control and humidity suddenly took over.
  - **Fix**: Changed demand selection to `std::max(co2_demand, hum_demand)` when CO2 is controlling. CO2 remains the primary signal for the hysteresis grab/release logic, but humidity can now boost the demand higher if it requires more ventilation. Since `max()` can only increase demand, it cannot cause oscillation.

### Changed

- **PID Parameters Retuned for Gentler Response** (`logic_pid.yaml`):
  - CO2 PID: `kp` reduced from `0.002` → `0.001` (fan increases by 10% per 100 ppm excess instead of 20%), `ki` reduced from `0.000003` → `0.0000005` (integral buildup ~6× slower — level transitions occur every 20-30 minutes instead of every few minutes). This prevents aggressive fan jumps when entering Auto mode with elevated CO2.
  - Humidity PID: `kp` reduced from `0.1` → `0.05`, `ki` reduced from `0.0001` → `0.00001`. Humidity-driven ventilation is now much more gradual, preventing unnecessary noise from mold-clearing cycles.

- **Humidity PID Integral Reset Comment Corrected** (`auto_mode.h`): The comment "Reset humidity PID integral since it was suppressed during CO2 control" was factually wrong — the reset happens at the *start* of CO2 control, not the end. Updated to accurately reflect that the integral starts fresh from this point so it accumulates correctly during CO2 control.

### Added

- **Comprehensive README Documentation** (`Readme.md`, `Readme_de.md`):
  - **Smart Automatic Mode**: Complete beginner-friendly PID explanation with a car-driver analogy, description of P and I components, a real-world 90-minute CO2 timeline table, and key behavior rules (max ±1 level per 10s, min/max limits, gentle mode entry).
  - **Absolute Humidity Guard**: Expanded the Enthalpy-Balance section from a one-liner into a full explanation with a 3-scenario comparison table (normal summer day ☀️, rainy/muggy day 🌧️, winter night ❄️). Added a TIP note explaining why this sets VentoSync apart from conventional HRV units.
  - Updated CO2 priority statement to accurately reflect the new `max(co2, humidity)` logic.

## [0.9.16] - 2026-05-17

### Added

- **Button-Helper-Modul** (`user_input.h`): Neuer Header mit ausgelagerten
  Funktionen für die physische Bedienfeld-Logik und LED-Feedback:
  - `toggle_child_lock()` – Kindersicherung umschalten mit Timestamp-
    Suppression zur Unterdrückung des verspäteten Mode-Click-Events
    nach Button-Release. Nutzt `RestoringGlobalsComponent*` und
    `TemplateSwitch*` Pointer-Zugriff (globals.h).
  - `flash_all_leds_on()` – Deduplizierte Funktion zum Einschalten
    aller 8 Status-LEDs auf konfigurierter Maximalhelligkeit. Ersetzt
    2× identischen 8-Zeilen-Block in den Flash-Scripts. Null-Check-
    Fallback auf 1.0f falls `max_led_brightness` noch nicht initialisiert.
  - `restore_leds_after_flash()` – Deduplizierte LED-Wiederherstellung
    nach Flash-Sequenzen. Aktiviert UI-State, triggert `update_leds`-
    Script und startet `ui_timeout_script`. Alle Zugriffe über extern
    Pointer mit Null-Checks für Boot-Race-Condition-Sicherheit.

### Changed

- **logic_buttons.yaml**: LED-Flash-Scripts (`flash_leds_child_lock_3x`,
  `flash_leds_child_lock_2x`) von ~20 duplizierten Inline-C++-Zeilen auf
  je 3 Einzeiler-Lambdas reduziert. Child-Lock-Toggle-Logik (6 Zeilen
  Multi-Global-Mutation + Publish + Logging) in `toggle_child_lock()`
  ausgelagert. Code-Duplikation zwischen beiden Flash-Scripts: 0 Zeilen
  (vorher ~16 Zeilen identischer Code).

### Fixed

- **Pointer-Konsistenz**: Alle Zugriffe auf `child_lock_active`,
  `child_lock_switch`, `max_led_brightness`, `ui_active`, `update_leds`
  und `ui_timeout_script` in `user_input.h` verwenden korrekt die extern
  Pointer-Syntax (`->value()`, `->execute()`, `->publish_state()`) statt
  `id()`, da die Funktionen in einem C++-Header laufen, nicht in einem
  YAML-Lambda-Kontext.

## [0.9.14] - 2026-05-17

### Added

- **HA Fan Helper-Modul**: Neuer Header `ha_fan_helpers.h` mit vollständiger
  Auslagerung der Fan-Entity-Logik:
  - `ha_fan_sync_state()` – 65-Zeilen Sync-Engine aus dem Intervall-Lambda extrahiert
  - `ha_fan_on_speed_set/preset_set/turn_on/turn_off()` – Alle Card-Input-Handler
  - `ha_fan_guard_active/set_guard/try_release_guard()` – Feedback-Loop-Guard als
    dedizierte Funktionen (vorher in 5 Lambdas verstreut)
  - Benannte Konstanten für Guard-Timeouts (`GUARD_PROPAGATION_MS`,
    `GUARD_STUCK_TIMEOUT_MS`) und Mode-Indizes

### Changed

- **ha_fan_entity.yaml**: Von ~100 Inline-C++-Zeilen auf 5 Einzeiler-Lambdas reduziert.
  Die gesamte Sync-Engine und Guard-Logik lebt nun testbar in `ha_fan_helpers.h`.

## [0.9.13] - 2026-05-17

### Added

- **Unified ESP-NOW Receive Dispatcher**: Neue Funktion `dispatch_espnow_packet()`
  in `espnow_helpers.h` ersetzt die dreifache Code-Duplikation in den
  `on_broadcast`/`on_receive`/`on_unknown_peer` Callbacks. Enthält:
  - `RxSource`-Enum für typsichere Quell-Identifikation im Log
  - Vollständige Source-MAC-Adresse im Debug-Log
  - Minimum-Paketgröße-Validierung (2 Bytes) als erste Verteidigungslinie
- **Post-Boot UI Init Script**: Neues Script `post_boot_ui_init` trennt
  LED-Self-Test und UI-Initialisierung von der ESP-NOW Discovery
  (Single Responsibility).
- **Peer Presence Watchdog**: Neue Funktion `peer_presence_watchdog()`
  konsolidiert die doppelte Peer-Prüfung (60s in `esp_now.yaml` +
  5min in `logic_automation.yaml`) zu einem einzigen, konfigurierbaren
  Watchdog.

### Changed

- **ESP-NOW Receive Callbacks**: Alle drei Callbacks sind nun Einzeiler,
  die `dispatch_espnow_packet()` mit dem jeweiligen `RxSource`-Enum aufrufen.
- **Heap-Allokation optimiert**: Die `std::vector<uint8_t>`-Kopie findet
  nun zentral in `dispatch_espnow_packet()` statt (1× statt 3×), mit
  dokumentiertem Pfad zu einer zukünftigen Zero-Copy-Implementierung.

### Removed

- **Doppelter Peer-Watchdog**: Das redundante 5min-Intervall
  `periodic_peer_rediscovery()` aus `logic_automation.yaml` entfernt.
  Der 60s-Watchdog in `esp_now.yaml` übernimmt diese Aufgabe.

## [0.9.12] - 2026-05-16

### Added

- **Erweiterte Boot-Diagnose**: Einführung von `log_boot_diagnostics()`. Die Funktion loggt beim Systemstart detaillierte Informationen wie den Reset-Grund (ESP-IDF), verfügbaren Heap und den Watchdog-Restart-Counter.

- **System-Health Monitoring**: Implementierung von `check_brain_health()` zur Erkennung von "Brain-Freezes" (stalling main loop). Der Restart-Counter wird nun konsistent vor dem Reboot im Flash persistiert.

- **Automatisierungs-Guard**: Neue Funktion `guard_config_sync()` zur sauberen Kapselung der Boot-Race-Condition-Prüfung zwischen Home Assistant und dem lokalen Controller.

- **Config-Helper-Modul**: Neuer Header `config_helpers.h` mit zentralisierten Funktionen für Gerätekonfiguration:
  - `update_config_id()` – Unified Handler für Floor/Room/Device-ID-Änderungen mit automatischer Peer-Cache-Invalidierung bei Topologie-Änderungen.
  - `update_phase_config()` – Typsichere Phasen-Umschaltung (A/B) ohne Magic Strings im Lambda.
  - `build_config_summary()` – Ausgelagerte Diagnostic-Summary für den HA Text-Sensor.
  - `get_phase_short()` – Kurzform-Phasen-Identifier für Dashboard-Sensoren.
  - `force_discovery_with_diagnostics()` – Strukturierte ESP-NOW-Diagnoseausgabe für den manuellen Discovery-Button.

- **Verbessertes Logging**:
  - `wifi_just_connected()` loggt WiFi Connect/Disconnect Ereignisse nun explizit im Serial-Log.
  - `process_pending_broadcast()` loggt nun die exakte Anzahl der erreichten Peers bei Status-Updates.
  - `invalidate_peer_cache_and_rediscover()` loggt Peer-Cache-Resets bei Topologie-Änderungen.

- **System-Boot-Helper-Modul**: Neuer Header `system_boot_helpers.h` mit zentralisierten Boot-Funktionen:
  - `init_external_antenna()` – XIAO ESP32-C6 RF-Switch-Konfiguration für externe U.FL-Antenne mit benannten GPIO-Konstanten (`PIN_WIFI_ENABLE`, `PIN_WIFI_ANT_SELECT`).
  - `init_core_system()` – Konsolidierte Core-Initialisierung (Controller-Sync + Window-Guard-Override).
  - `boot_discovery_broadcast(phase)` – Parametrisierte Discovery-Broadcasts mit Phase-Logging (ersetzt 3× duplizierten Code).
  - `boot_finish_discovery()` – Abschluss der Discovery-Sequenz mit Peer-Status-Request und Peer-Count-Logging.

### Changed

- **C++ Modularisierung**: Weitere Auslagerung komplexer YAML-Lambdas in spezialisierte Helper-Dateien (`vacation_helpers.h`, `health_helpers.h`, `espnow_helpers.h`, `config_helpers.h`).

- **Namespacing & Clean Code**: Einführung von Namespaces (`ventosync::vacation`, `ventosync::health`, `ventosync::config`) für Konstanten zur Eliminierung von Magic Numbers. Phase-Strings sind nun als `constexpr`-Konstanten (`PHASE_A_LABEL`, `PHASE_B_LABEL`) zentralisiert.

- **Deduplizierung Config-IDs**: Die drei nahezu identischen `set_action`-Lambdas für Floor/Room/Device-ID wurden zu einem einzigen `update_config_id()`-Handler mit `ConfigField`-Enum konsolidiert. Die bewusste Entscheidung, bei Device-ID-Änderungen den Peer-Cache *nicht* zu invalidieren (Intra-Room-Identität vs. Topologie), ist nun explizit im Code dokumentiert.

- **C-Style Casts eliminiert**: Alle `(esphome::VentilationController*)` und `(uint8_t)x` Casts in `device_config.yaml` durch `static_cast<>` in den Helper-Funktionen ersetzt.

- **Struktur-Optimierung**: Einrichtung eines `include/` Symlinks für übersichtlichere YAML-Konfigurationen und Umbenennung von `fan_control.h` in `automation_helpers.h` zur besseren fachlichen Einordnung.

- **Boot-Sequenz vereinfacht**: Die `on_boot`-Blöcke in `ventosync.yaml` sind von ~30 Inline-C++-Zeilen auf 5 Einzeiler-Lambdas reduziert. Hardware-Delays bleiben bewusst in YAML (kooperatives non-blocking Yielding).
- **GPIO Magic Numbers eliminiert**: Die rohen GPIO-Nummern `3` und `14` für den Antennen-Switch sind durch `constexpr`-Konstanten im Namespace `ventosync::hw` ersetzt und mit Hardware-Dokumentation versehen.

- **Globals modularisiert**: Die monolithische `globals:`-Sektion (25 Einträge) aus
  `ventosync.yaml` wurde in vier thematische Package-Dateien aufgeteilt:
  - `globals_ventilation.yaml` – Systemzustand, Betriebsmodus, Lüfterstufe, Vacation-Memory (8 Globals)
  - `globals_automation.yaml` – Smart-Automatik-Schwellwerte, PID-Ausgänge, Filterwartung (10 Globals)
  - `globals_ui.yaml` – LED-Helligkeit, UI-State, Kindersicherung, Bounce-Richtung (4 Globals)
  - `globals_network.yaml` – ESP-NOW Peers, Peer-Check, Watchdog-Counter (3 Globals)
- **Globals-Migration**: `watchdog_restarts_count` (vorher `logic_automation.yaml`) und
  `intensity_bounce_up` (vorher `logic_automation.yaml`) in die thematisch passenden
  Globals-Dateien verschoben. Duplikate in der Quelldatei entfernt.

### Fixed

- **Implizite Peer-Cache-Logik dokumentiert**: Im Original-Code invalidierte `floor_id` und `room_id` den Peer-Cache, `device_id` jedoch nicht – ohne erkennbare Dokumentation dieser Designentscheidung. Das Verhalten ist nun im `update_config_id()`-Handler explizit kommentiert und über den `ConfigField`-Enum-Switch nachvollziehbar.

## [0.9.11] - 2026-05-16

### Added

- **Advanced BME680 IAQ Engine**: Migration der BME680-Logik auf eine dedizierte C++ Engine (`BME680IAQEngine`). Diese bietet präzises Baseline-Tracking, einen Health-Watchdog und intelligentes Flash-Wear-Leveling zur Schonung des Speichers.
- **Dynamische Thermokompensation**: Einführung eines temperaturabhängigen Offsets für den BME680 zur Kompensation der Eigenwärme basierend auf der Umgebungstemperatur.
- **Heater-Profil Optimierung**: Umstellung des BME680 Heaters auf 300°C / 150ms gemäß Bosch-Empfehlungen für Wohnraum-IAQ-Anwendungen.

### Changed

- **Code-Struktur**: Bereinigung der globalen Variablen und Korrektur der Include-Pfade in den Sensor-Paketen.
- **Dokumentation**: Ausführliche Beschreibung der neuen BME680-Architektur in den Readme-Dateien (DE/EN) hinzugefügt.

## [0.9.10] - 2026-05-16

### Added

- **Unified NTC Filter**: Implementierung der C++ Funktion `filter_ntc_combined()`, die Phase-Lock, thermische Wartezeit und saisonale Min/Max-Selektion in einer Pipeline vereint. Dies garantiert 100% Datenintegrität durch Ausschluss von Fehlmessungen während der falschen Luftrichtung.
- **Robustness Features**: Erhöhung des NTC-Timeouts auf 120s (konfigurierbar via `ntc_timeout`), um "Unavailable"-Zustände in Home Assistant bei langen Lüftungszyklen zu verhindern.
- **Median Fallback**: Einführung eines Median-basierten Fallbacks für NTC-Sensoren zur Auflösung von zirkulären Abhängigkeiten beim Systemstart.

### Changed

- **Dokumentations-Parität**: Vollständige Synchronisierung der englischen und deutschen Readme-Dateien bezüglich der neuen Filter-Architektur und technischer Exzellenz-Optimierungen.
- **Hardware-Abstraktion**: Umstellung auf `11db` ADC Attenuation (ESP-IDF v5+) und Optimierung der Sensor-Deklarationsreihenfolge im YAML.

## [0.9.9] - 2026-05-16

### Fixed

- **Volumenstrom-Schätzung**: Korrektur der bisherigen linearen Heuristik (4,5 m³/h pro Stufe). Diese wurde durch eine präzise, nicht-lineare Lookup-Tabelle ersetzt, welche die 10 benutzerdefinierten Lüfterstufen auf die realen Herstellerdaten des Ventomaxx v-wrg-1 (17–43 m³/h) abbildet. Dies stellt die physikalische Korrektheit der berechneten Wattstunden (Wh) sicher.

### Added

- **Technische Dokumentation (v0.9.9)**: Ergänzung der Readme-Dateien um wichtige technische Details: NVS-Flash-Schutz (8h-Speicherintervall), LED-Selbsttest beim Booten und die NTC-Fallback-Logik (NaN bei Sensorausfall).

### Changed

- **Energie-Integration**: Verfeinerung der HRV-Integrator-Logik. Die Berechnung der zurückgewonnenen thermischen Energie nutzt nun die realen Volumenstromwerte der jeweiligen Lüfterstufe für ein exaktes energetisches Abbild.

## [0.9.8] - 2026-05-15

### Fixed

- **WRG Effizienz Mapping**: Korrektur der Sensor-Zuweisung in `sensor_hrv_efficiency.yaml`. Die Zuluft-Temperatur (`t_supply`) wird nun korrekt vom ungefilterten Innensensor (`temp_abluft_raw`) bezogen, da der Haupt-Innensensor während der Zuluft-Phase thermisch stabilisiert ("eingefroren") bleibt. Dies behebt den Fehler, bei dem die Effizienz dauerhaft `0.0 %` anzeigte.
- **Release-Workflow**: Die Sperrdatei `.version_bump_lock` wird nun vor jedem Build automatisch gelöscht, um sicherzustellen, dass die Versionsnummer bei manuellen Release-Aufrufen zuverlässig hochgezählt wird.

### Added

- **Volumenstrom-Schätzung**: Implementierung einer heuristischen Volumenstrom-Berechnung (ca. 4,5 m³/h pro Lüfterstufe). Dies ermöglicht dem HRV-Integrator die Berechnung der tatsächlich zurückgewonnenen thermischen Energie in **Wattstunden (Wh)**.

## [0.9.4] - 2026-05-15

### Added

- **Energiebasierte WRG-Effizienz**: Die Berechnung der Wärmerückgewinnung nutzt nun eine numerische Trapez-Integration über den gesamten Luftzyklus (gemäß DIN EN 13141-8). Dies löst das Problem mathematisch instabiler "Live"-Werte bei geringen Temperaturdifferenzen in der Übergangszeit und liefert ein echtes physikalisches Abbild der zurückgewonnenen Energie.

### Fixed

- **NTC Sensor-Dokumentation**: Korrektur der vertauschten Sensor-Beschreibungen in den Readme-Dateien (Indoor/Outdoor Mapping) zur Vermeidung von Missverständnissen bei der Verkabelung.
- **C++ Namespace Konflikt**: Behebung des Fehlers `ventosync was not declared in this scope` beim Firmware-Build. Die globale Instanziierung des HRV-Rechners über ESPHomes `globals` wurde auf ein natives und threadsicheres C++ Singleton-Pattern (`get_calculator()`) umgestellt.

## [0.9.1] - 2026-05-14

### Fixed

- **UI Latenz & Synchronisation**: Behebung drastischer Verzögerungen bei der Aktualisierung von Template-Sensoren im Home Assistant Dashboard (z.B. "Lüfter Richtung" und "WRG Effizienz").
- **Event-Driven Template Sensors**: Fehlende `update_interval` Angaben führten dazu, dass Template-Sensoren, die auf C++ Variablen (`globals`) basieren, auf den langsamen 60-Sekunden Standard-Polling-Zyklus von ESPHome zurückfielen. Entsprechende Sensoren erzwingen nun via `update_interval: 1s` oder `5s` sofortige HA-Statusupdates.
- **WRG-Effizienz Schwebung**: Ein statisches 60-Sekunden-Intervall führte dazu, dass die Effizienz-Berechnung fast nie das korrekte 42-Sekunden-Zuluft-Fenster traf. Dies wurde in einen Event-gesteuerten Modus mit 5-Sekunden-Takt (`update_interval: 5s`) umgeschrieben. Die Effizienzkurve wird nun live und hochauflösend gerendert.

### Changed

- **NTC Sensor Mapping**: Konsequenter Tausch der NTC-Rollen zur physischen Realität: `temp_abluft` repräsentiert die Referenz-Innentemperatur (gemessen während der Abluft-Phase), während `temp_zuluft` die Außentemperatur repräsentiert.
- **Median-Filter Tuning**: Anpassung der Window-Send-Rate in `sensor_NTC.yaml` (`send_every: 3` -> `1`), um die trägen thermischen Messwerte mit der sehr kurzen 70-Sekunden Richtungsphase zu synchronisieren und das "Verschlucken" von gültigen Fenstern zu beenden.
- **CO2 Bewertung**: Die Text-Klassifizierung ("Gut", "Schlecht") reagiert nun ohne 60-Sekunden Verzögerung latenzfrei auf Änderungen des darunterliegenden CO2-Wertes.

## [0.8.259] - 2026-05-13

### Fixed

- **UI Responsiveness**: Resolved an issue where the "Lüfter Intensität" slider and "ESP-NOW Peerprüfung" switch in Home Assistant would take up to 60 seconds to update or revert to their previous state.
- Added explicit `publish_state()` calls to the `set_action` and `turn_on/off_action` blocks for template entities configured with `optimistic: false`.

## [0.8.257] - 2026-05-08

### Added

- **Automated Versioning**: Implemented a "Single Source of Truth" system where `esp32c6_common.yaml` dynamically pulls its version from `version.json` via YAML `!include`.

### Changed

- **Refactored `version_bump.py`**: Simplified the build script by removing manual YAML mutation logic, now relying on ESPHome's native JSON parsing capabilities.
- **Improved Maintainability**: Reduced the number of manual version update points from three to one (`version.json`).

## [0.8.256] - 2026-05-08

### Changed

- **Project Structure Optimization**: Moved `ventosync_base.yaml` to `packages/base/` for a cleaner root directory and improved modularity.
- **Path Resolution**: Updated all internal `!include` and `external_components` paths to ensure correct resolution from the new nested directory structure.

### Fixed

- **Pre-compile Script Path**: Corrected root-relative path to `version_bump.py` in `esp32c6_common.yaml` after the move.

### Added

- **Documentation Parity**: Updated `Readme.md`, `Readme_de.md`, and architectural reviews to reflect the new file locations and ensure consistent documentation.

## [0.8.255] - 2026-05-07

### Added

- **ESP-NOW Staggering**: Added random jitter (up to 5s) to periodic heartbeat broadcasts to prevent RF collisions in multi-device environments.

### Changed

- **Peer Reliability**: Increased peer stale timeout from 5 to 15 minutes (`PEER_TIMEOUT_MS = 900000`) to improve dashboard persistence during intermittent packet loss.
- **Queue Optimization**: Doubled ESP-NOW receive queue size (`RX_QUEUE_MAX_DEPTH`) from 16 to 32 packets to handle concurrent bursts from multiple nodes.
- **Sync Interval**: Reduced default `sync_interval_config` from 180 to 1 minute to ensure high-frequency status updates for the web dashboard.

### Fixed

- **Dashboard Synchronization**: Improved heartbeat authority logic to ensure peers remain visible even if cycle synchronization is ignored by Slaves.

## [0.8.253] - 2026-05-07

### Changed

- **NVS Verschleiß-Schutz**: Das Speicherintervall für die Filter-Betriebsstunden wurde von 30 Minuten auf 8 Stunden erhöht. Dies reduziert die Schreibzugriffe auf den Flash-Speicher drastisch (max. 3x pro Tag statt 48x).
- **LED Self-Test**: Beim Start (Boot) werden die LEDs jetzt explizit auf 100% Helligkeit gezwungen, unabhängig von der Nutzereinstellung. Direkt nach dem 3-sekündigen Test stellt das System automatisch die vom Nutzer konfigurierte Helligkeit wieder her (`update_leds_logic` wurde um einen `force` Parameter erweitert, um den LED-Cache sicher zu überschreiben).
- **Code Qualität**: Die verbliebenen deutschen Kommentare in `system_lifecycle.h` wurden ins Englische übersetzt, um einen einheitlichen und sauberen Quellcode zu gewährleisten.

## [0.8.252] - 2026-05-07

### Changed

- **NTC Sensor Fallback**: Verbesserung der `filter_ntc_stable` und Wärmerückgewinnung-Logik. Nicht angeschlossene NTC-Sensoren (die ~87°C melden) werden nun frühzeitig herausgefiltert und als `NaN` (Unknown) deklariert.
- **WRG-Effizienz Anzeige**: Die Berechnung der Wärmerückgewinnungs-Effizienz wird sofort abgebrochen (und liefert `NaN`), wenn relevante NTC-Sensoren fehlen. Dadurch zeigt das System saubere Sensor-Zustände in Home Assistant, anstatt ungültige Messwerte auszugeben.

## [0.8.251] - 2026-05-06

### Added

- **OTA Dokumentation**: Ausführlicher Abschnitt in `Readme.md` und `Readme_de.md` zur Ersteinrichtung über das Captive Portal ("VentoSync Hotspot"), inklusive Passwort-Hinweis (`ventosync`) und Screenshots.
- **WLAN-Stabilität**: Klärung des "Secret-Free" Prinzips in der Dokumentation, um Nutzer bei der Migration von lokalen zu GitHub-Releases zu unterstützen.

### Changed

- **Update-Intervall**: Das Intervall für die Firmware-Überprüfung (`update_interval`) in `esp32c6_common.yaml` wurde von 10 Minuten auf 30 Minuten erhöht, um unnötigen Netzwerk-Traffic zu reduzieren.

## [0.8.250] - 2026-05-06

### Fixed

- **WLAN Verbindungsabbruch nach OTA**: Ein Fehler in der CI-Pipeline (`build.yaml`) wurde behoben. Das `sed`-Kommando zum Entfernen lokaler Netzwerkdaten schnitt zu viel ab und machte die YAML-Struktur für `wifi:` ungültig. Dadurch verlor der ESP nach dem OTA-Update seine Netzwerkeinstellungen.
- **Workflow Release Notes**: Der "unexpected EOF"-Absturz im GitHub-Actions-Workflow wurde behoben, indem die Changelog-Extraktion nun `release_notes.md` nutzt anstatt den Text als Bash-Variable zu übergeben (Escaping-Probleme mit Backticks gelöst).

### Changed

- **SMB Deployment entfernt**: Der automatische Netzwerk-Kopiervorgang (`shutil.copy2`) auf Windows-SMB-Pfade (`\\192.168.178.45\...`) wurde aus `version_bump.py` entfernt, da er unter Linux/WSL zu Fehlern führte.
- **OTA Update-Intervall**: Das OTA-Abfrage-Intervall in der `esp32c6_common.yaml` wurde auf `10min` (statt `15min`) verkürzt.

## [0.8.249] - 2026-05-05

### Fixed

- **OTA-Update-Fehler behoben**: Die `http_request`-Komponente verwendet nun einen deutlich größeren Transmit-Puffer (`buffer_size_tx: 20248`). Dies behebt das Problem, dass OTA-Updates über GitHub-Releases (HTTPS/TLS) aufgrund von Puffer-Überläufen beim Handshake oder Redirect stillschweigend fehlschlugen.
- **Update-Entität Stabilisierung**: Durch die Speicher-Optimierung wird die Update-Entität in Home Assistant nun zuverlässig aktualisiert, sobald ein neues Release auf GitHub verfügbar ist.

## [0.8.247] - 2026-05-05

### Changed

- **OTA-Update-Optimierung**: Das Abfrage-Intervall der `http_request` Update-Plattform wurde auf **15 Minuten** optimiert. Dies beschleunigt die Benachrichtigung über neue Firmware-Releases in Home Assistant erheblich.
- **Fehlerbehebung CI**: Der `IndentationError` im GitHub-Workflow wurde durch Umstellung auf eine einzeilige Python-Generierung behoben.
- **Workflow-Vollendung**: Der automatisierte Release-Prozess (Changelog-Generierung & Git-Push) ist nun vollständig einsatzbereit.

## [0.8.234] - 2026-05-04

### Added

- **Multi-Varianten CI Build**: GitHub Action baut nun alle 4 Firmware-Varianten (`full`, `nosensor`, `radar_only`, `bme680_only`) automatisch als Matrix. Bei GitHub Releases werden OTA-Binaries und `manifest.json` als Assets hochgeladen.
- **WiFi Provisioning**: `captive_portal` und `improv_serial` hinzugefügt für die Ersteinrichtung neuer Geräte ohne serielle Verbindung.
- **OTA ohne Secrets**: Neue `wifi_ota.yaml` für CI-Builds — der ESP nutzt NVS-gespeicherte WiFi-Credentials vom initialen Flash, keine Secrets im Repository nötig.

### Fixed

- **Sanftanlauf (Slew-Rate) Intervall**: Das Aufrufintervall für `update_fan_logic()` wurde von 10s auf **1s** korrigiert. Das bisherige 10s-Intervall lag über der 5s-Recovery-Schwelle, wodurch jeder einzelne Tick die "Long pause detected"-Warnung auslöste und die Slew-Rate effektiv auf 1% pro Tick statt der vorgesehenen 10%/Sekunde reduziert wurde.

## [0.8.231] - 2026-05-03

### Changed

- **Härtung der State-Machine**:
  - **Stoßlüftung Sanftanlauf**: Implementierung von Sanftanlauf (Soft-Start) und Sanftstopp (Soft-Stop) für die Übergänge zwischen Pausen- und Aktivphasen in der Stoßlüftung zur Schonung der Lüftermotoren.
  - **Sync-Stabilität**: Behebung eines potenziellen Überlaufs in der Zeit-Synchronisierungslogik (`sync_time`) durch Nutzung von 64-Bit-Arithmetik für die Offset-Berechnung.
  - **Code-Bereinigung**: Entfernung von redundantem Code in der Zyklus-Synchronisierung (`set_cycle_duration`).

## [0.8.230] - 2026-05-03

### Changed

- **Präzisierung der PID-Regelung**: Die Dokumentation wurde korrigiert, um klarzustellen, dass die PID-Regelung (CO2/Feuchte) die Lüfterstufe in 10 diskreten Schritten ansteuert, statt stufenlos. Betrifft `Readme.md`, `Readme_de.md` und den VentoMaxx-Vergleich.
- **Härtung der Ventilation Group Komponente**:
  - **Window Guard**: Korrektur der Inkonsistenz zwischen Code und Dokumentation. Die Fenstersperre greift nach **5 Sekunden** (wie im Code implementiert), Logs und Kommentare wurden entsprechend angepasst.
  - **Heartbeat-Intervall**: Das periodische Senden des Status (Heartbeat) berücksichtigt nun korrekt den via UI/YAML konfigurierbaren `sync_interval_ms` Wert, statt hartkodiert auf 60 Sekunden festzuliegen.
  - **Timing-Konsistenz**: Optimierung der Paketverarbeitung (`on_packet_received`) und Paketerstellung (`build_packet`) durch Nutzung eines einheitlichen Zeitstempels (`now`) pro Funktionsaufruf zur Vermeidung minimaler Zeitdrifts.
  - **Code-Qualität**: Refactoring der Peer-Verwaltung zur Vermeidung von Code-Duplizierung (DRY) durch Einführung eines zentralen Helpers für die Peer-Status-Aktualisierung.

## [0.8.226] - 2026-04-28

### Added

- **Kindersicherung (Child Protection Mode)**: Implementierung einer Sperrfunktion für die physische Bedienoberfläche zur Vermeidung ungewollter Interaktionen.
  - **Home Assistant Integration**: Neue Entität `switch.kindersicherung` (Kategorie Konfiguration) zum raumweiten oder gerätespezifischen Sperren der Tasten.
  - **Physischer Override**: Lokales Deaktivieren/Aktivieren direkt am Gerät durch Halten der **Modus**-Taste für 5 Sekunden möglich.
  - **Visuelles Feedback**:
    - 3-faches Aufblinken aller LEDs bei blockiertem Tastendruck signalisiert aktive Sperre.
    - 2-faches Aufblinken aller LEDs bestätigt die erfolgreiche Umschaltung via Tastenkombination.
  - **HA-Priorität**: Änderungen über Home Assistant sind jederzeit möglich und werden nicht durch die Kindersicherung blockiert.
  - **Persistenz**: Der Status der Sperre bleibt über Neustarts hinweg erhalten (NVS).

## [0.8.210] - 2026-04-26

### Added

- **Konfigurierbarer Urlaubsmodus**: Einführung neuer Home Assistant Entitäten zur individuellen Konfiguration des Urlaubsmodus.
  - `select.urlaubsmodus_betriebsmodus`: Auswahl des Zielmodus (z.B. Stoßlüftung, Wärmerückgewinnung, Aus).
  - `number.urlaubsmodus_intensitat`: Einstellung der Lüfterstufe (1-10) für die Dauer der Abwesenheit.
  - Diese Einstellungen erlauben es, das Systemverhalten bei längerer Abwesenheit präzise an saisonale Anforderungen oder persönliche Vorlieben anzupassen.
- **Rechtlicher Haftungsausschluss (Legal Disclaimer)**: Ergänzung der Dokumentation um einen Haftungsausschluss zur Klarstellung der Unabhängigkeit von der VentoMaxx GmbH und der Eigenverantwortung des Nutzers bei Installation und Betrieb.

### Changed

- **Zentralisierung der Betriebsmodi (C++ Constants)**: Refactoring der Betriebsmodus-Namen in eine zentrale Konstante in `globals.h`.
  - Alle C++ Komponenten und YAML-Lambdas greifen nun auf eine "Single Source of Truth" (`MODE_NAMES[]`) zu.
  - Dies verbessert die Wartbarkeit signifikant, da Modus-Bezeichnungen nun an einer einzigen Stelle im Code gepflegt werden können.
- **Dokumentations-Update**: Aktualisierung der `Readme.md` und `Readme_de.md` bezüglich der neuen Urlaubsmodus-Funktionen und der Roadmap.

## [0.8.200] - 2026-04-25

### Added

- **Vollständiges Dokumentations-Audit (Doxygen)**: Umfassende Dokumentation des gesamten C++-Codes im `components/`-Verzeichnis. Alle Funktionen und Methoden in `.h` und `.cpp` Dateien verfügen nun über standardisierte Doxygen-Kommentare (`@brief`, `@param`, `@return`), um die Wartbarkeit und die Onboarding-Experience für neue Entwickler zu verbessern.
  - Betrifft: `VentilationController`, `VentilationStateMachine`, `VentilationLogic`, `WrgDashboard` sowie alle Hilfs-Header in `components/helpers/`.
- **Hybrid-Offline Dokumentation**: Aktualisierung der README-Dateien zur Klarstellung des Asset-Status. Das lokale Web-Dashboard nutzt für maximale Flexibilität Tailwind CSS und Chart.js über CDNs, während die gesamte physikalische Steuerungslogik (PID, Sensor-Fusion, ESP-NOW) weiterhin zu 100% lokal und offline-fähig auf dem ESP32-C6 läuft.

## [0.8.197] - 2026-04-24

### Fixed

- **ESP-NOW Peer-Tracking & Dashboard-Anzeige**: Behebung eines Fehlers, bei dem Peers im Web-Dashboard überschrieben wurden oder gar nicht erschienen, wenn mehrere Geräte die gleiche `device_id` (z.B. Standardwert 1) verwendeten.
  - Umstellung des Peer-Trackings im `VentilationController` von `device_id` auf die eindeutige **MAC-Adresse** (`src_mac`).
  - Härtung der Loopback-Erkennung: Eigene Pakete werden nun zuverlässig anhand der lokalen MAC-Adresse gefiltert (`is_local_mac`), statt sich auf die konfigurierbare `device_id` zu verlassen.
  - Dies stellt sicher, dass das Dashboard auch bei ID-Kollisionen alle physischen Geräte korrekt auflistet und die gegenseitige Steuerung (Mode/Fan-Sync) robust funktioniert.

## [0.8.187] - 2026-04-23

### Added

- **Tiered NVS Storage für Filter-Betriebsstunden**: Die Filter-Laufzeit wird nun im RAM minutengenau akkumuliert, aber nur alle 30 Minuten dauerhaft im Flash (NVS) gespeichert. Dies verhindert den Verschleiß des Flash-Speichers durch zu häufige Schreibvorgänge (NVS Wear-Out) bei gleichzeitiger Erhaltung der Persistenz über Reboots hinweg.

### Changed

- **Nomenklatur der Luftdruck-Sensoren**: Umbenennung der BME680-Entitäten zur fachlichen Korrektheit. `bme680_pressure` wurde zu `bme680_pressure_absolute` (statischer Druck) und `bme680_sea_level_pressure` zu `bme680_pressure_relative` (auf Meereshöhe korrigiert).
- **Härtung der Einstellungen-Synchronisation**: Optimierung der Zuweisungslogik für via ESP-NOW empfangene Parameter. Die Nutzung des ESPHome-eigenen Polling-Mechanismus garantiert nun, dass Konfigurationsänderungen (z.B. CO2-Grenzwerte) nur bei tatsächlicher Änderung in den Flash geschrieben werden, was die Systemstabilität erhöht.

### Fixed

- **BME680 NVS Wear-Out (Kritisch)**: Behebung eines kritischen Architekturfehlers, bei dem der Gas-Basiswert-Zähler (`burn_in_counter`) jede Minute einen Flash-Schreibvorgang auslöste. Die neue RAM-basierte Zählung mit 30-minütigem Sync-Intervall reduziert die Schreiblast von 1440 auf max. 48 Vorgänge pro Tag.
- **Filter-Persistenz**: Korrektur eines Fehlers, bei dem die akkumulierten Filter-Betriebsstunden nach einem Neustart des Geräts verloren gingen.
- **Dokumentations-Update**: Aktualisierung der `Entities_Documentation.md` zur Erläuterung der "Tiered Storage" Strategie und der neuen Sensor-IDs.

## [0.8.177] - 2026-04-22

### Added

- **Weitere Hardware-Variante**: `ventosync_bme680_only.yaml` für Geräte mit BME680, aber ohne SCD41/LD2450.
- **Granulare Sensor-Mocks**: Aufteilung der Mocks in `mock_scd41.yaml` und `mock_bme680.yaml` für maximale Flexibilität bei der Sensor-Kombination.
- **Automatisierte Bereitstellung**: Das `upload_all.sh` Skript wurde vollständig auf die neue modulare Struktur umgestellt und weist jedem Gerät (Büro, Flur, Wohnraum) automatisch die passende Firmware-Variante zu.

### Changed

- **Verfeinerte Build-Flags**: Umstellung auf granulare Flags (`-DVENTOSYNC_NO_SCD41`, `-DVENTOSYNC_NO_BME680`, `-DVENTOSYNC_NO_RADAR`) für präzise C++ Typ-Steuerung in `globals.h`.
- **Standardisierte Datei-Header**: Alle Haupt-Konfigurationsdateien verfügen nun über den vollständigen GPLv3-Standardheader.

## [0.8.173] - 2026-04-21

### Added

- **Hardware-Varianten (Wrapper)**: Neue Konfigurationsdateien für unterschiedliche Hardware-Ausstattungen (`ventosync_nosensor.yaml` und `ventosync_radar_only.yaml`).
- **Sensor-Mocks**: Neue Pakete `mock_climate.yaml` und `mock_radar.yaml` ermöglichen das Kompilieren der Firmware auch ohne SCD41, BME680 oder LD2450. Diese Mocks verhindern Spamming im Log und geben saubere `NAN`/`false`-Werte an die internen C++-Regler weiter.
- **C++ Preprocessor Flags**: Einführung von `-DVENTOSYNC_NO_CLIMATE` und `-DVENTOSYNC_NO_RADAR` Build-Flags für saubere, konfliktfreie C++-Deklarationen in `globals.h`.

### Changed

- **Base-Konfiguration (`packages/base/ventosync_base.yaml`)**: Die `ventosync.yaml` wurde vollständig entschlackt. Der gesamte gemeinsame Code (Hardware-Pins, UI, Netzwerk, Lüfter) liegt nun zentral in der Base-Datei. Die Hauptdateien fungieren nur noch als schlanke Wrapper.
- **Home Assistant Entitäten aufgeräumt**: Fehlende Sensoren (via Mocks) und davon abgeleitete Berechnungen (z.B. "Effektiver CO2 Wert", "WRG Effizienz") werden durch `internal: true` dynamisch vor Home Assistant versteckt. Es gibt keine "Unknown"-Sensoren mehr im Dashboard.

## [0.8.171] - 2026-04-21

### Added

- **Standardisierte Datei-Header**: Alle YAML-Konfigurationsdateien in `packages/` und die Hauptdatei `ventosync.yaml` verfügen nun über einen einheitlichen, professionellen Header inklusive GPLv3-Lizenz, Dateibeschreibung und Metadaten.
- **Neue Sub-Pakete**: Einführung von `ui_lights.yaml`, `ui_diagnostics.yaml` und `homeassistant.yaml` zur besseren Kapselung von UI-Elementen und externen Integrationen.

### Changed

- **Struktur-Refactoring (Modularisierung)**: Komplette Reorganisation des `packages/`-Verzeichnisses in eine hierarchische Unterordner-Struktur (`base/`, `actuators/`, `io/`, `ui/`, `integration/`, `sensors/`). Dies verbessert die Übersichtlichkeit und Wartbarkeit erheblich.
- **Logik-Entkopplung**:
  - Hochperformante Steuerungslogik (Lüfter-Skripte, Urlaubsmodus) wurde in `actuators/logic_automation.yaml` zentralisiert.
  - Sicherheitshritische thermische Abschaltung wurde in ein eigenes Modul `actuators/logic_safety.yaml` ausgelagert.
  - Externe Home Assistant Datenpunkte wurden konsequent in `integration/homeassistant.yaml` isoliert, um das System unabhängiger von der Zentrale betreiben zu können.
- **Dokumentations-Update**: Die `packages/Readme.md` wurde vollständig überarbeitet und spiegelt nun die neue Verzeichnisstruktur und die funktionalen Zuständigkeiten der Module wider.

### Fixed

- **ID-Konflikt gelöst**: Behebung eines Fehlers mit doppelt definierten IDs (`pid_humidity_output`), der durch die Extraktion der PID-Logik entstanden war.

## [0.8.169] - 2026-04-18

### Fixed

- **Smart-Automatik Modus springt zurück zu Wärmerückgewinnung (BUGFIX)**
  Beim Wechsel in den Modus "Smart-Automatik" wurde die HA-Select-Entity sofort
  auf "Wärmerückgewinnung" zurückgesetzt. Ursache: String-Mismatch zwischen den
  C++-Konstanten (`"Automatik"`) und den YAML-Select-Optionen (`"Smart-Automatik"`).
  ESPHome lehnt ungültige `publish_state()`-Werte still ab und behält den letzten
  gültigen Wert bei. Betraf zwei Stellen:
  - `system_lifecycle.h`: `mode_names[0]` von `"Automatik"` → `"Smart-Automatik"`
  - `network_sync.h`: `mode_str` bei `auto_mode_active` von `"Automatik"` → `"Smart-Automatik"`
  Der Bug entstand beim Umbenennen "Automatik" → "Smart-Automatik" in einer früheren
  Session: die YAML-Optionen wurden damals aktualisiert, die C++-Strings nicht.
  
- **Smart-Automatik Modus-Sync über ESP-NOW wird vom Slave ignoriert (BUGFIX)**
  Ein Wechsel auf Smart-Automatik durch den Master wurde von den Slaves nicht übernommen,
  wenn diese bereits in "Wärmerückgewinnung" waren. Ursache: Beide Modi basieren auf
  dem gleichen Enum (`MODE_ECO_RECOVERY`). Die alte ESP-NOW Logik verglich nur dieses
  Enum und hielt den Sync für unnötig, wodurch der Wechsel ignoriert wurde.
  Fix: Die Sync-Bedingung in `ventilation_group.h` prüft nun zusätzlich den via ESP-NOW
  übertragenen HA-Modus-Index (`pkt->current_mode_index`). `network_sync.h` übernimmt
  diesen Index 1:1, um das UI und das globale `auto_mode_active`-Flag präzise zu steuern.

- **Lokale UI Auswahl von Smart-Automatik wird ignoriert (BUGFIX)**
  Die C++ Funktion `set_operating_mode_select` in `user_input.h` erwartete beim
  Klick im Dashboard noch immer den String `"Automatik"`. Da das ESPHome-Select
  aber `"Smart-Automatik"` liefert, wurde die Eingabe mit einer Log-Warnung verworfen
  und der Modus fiel zurück.
  Fix: String auf `"Smart-Automatik"` aktualisiert.

- **`esphome logs` Disconnect-Loop nach ESPHome 2026.4.0 Update (HOTFIX)**
  Der Log-Monitor crashte wiederholt mit `AttributeError: 'NumberInfo' object has
  no attribute 'accuracy_decimals'`. Ursache: `aioesphomeapi==44.15.0` übergibt bei
  bestimmten State-Updates ein `NumberInfo`-Objekt an `_format_sensor()`, das
  `accuracy_decimals` (in `NumberInfo` nicht vorhanden) erwartet. Die Firmware
  und OTA-Funktion waren nicht betroffen — nur der Python-Log-Client.
  Hotfix: `hasattr(info, "accuracy_decimals")`-Guard in
  `aioesphomeapi/state_log_formatter.py`. Muss nach einem `pip upgrade` ggf.
  erneut angewendet werden.

## [0.8.163] - 2026-04-18

### Security / Stability

- **K-2 — Stoßlüftungs-Konstanten mit Compile-Zeit-Verifikation abgesichert**
  `STOSS_ACTIVE_MS` und `STOSS_PAUSE_MS` verwendeten `UL`-Suffix statt portablem `u`. Da `unsigned long` auf 32-Bit-Plattformen (ESP32-C6 RISC-V) nur 32 Bit breit ist, wäre ein zukünftiger Wert >4,29 Milliarden still übergelaufen. Jetzt: `u`-Suffix + `static_assert` verifiziert die erwarteten Werte und den Gesamtzyklus zur Compile-Zeit.
- **H-2 — `VentilationMode` Enum um expliziten `uint8_t` Underlying Type ergänzt**
  Der Enum ohne Typ-Angabe ließ dem Compiler freie Wahl (potenziell `int` = 4 Byte). Da `VentilationPacket::current_mode` als `uint8_t` serialisiert und über ESP-NOW übertragen wird, ist eine implizite Narrowing-Conversion die Folge. Mit `enum VentilationMode : uint8_t` ist die Paket-Kompatibilität nun vom Typ-System garantiert. `static_assert(sizeof(VentilationMode) == sizeof(uint8_t))` verifiziert dies zur Compile-Zeit.

### Changed

- **H-1 — Parameternamen-Konflikt `now_ms` vs. `now` zwischen Header und Implementation behoben**
  `get_target_state()` und `get_remaining_duration()` verwendeten `now_ms` im Header aber `now` im .cpp — inkonsistent mit `get_cycle_pos(uint32_t now)`. Alle Deklarationen auf konsistentes `now` normalisiert.
- **H-3 — Totes Feld `needs_update` aus `HardwareState` entfernt**
  Das Feld wurde in `get_target_state()` stets auf `false` gesetzt und nirgends ausgewertet. Entfernt in Header und Implementation.
- **M-1 — `DEFAULT_CYCLE_DURATION_MS` als benannte Konstante mit `static_assert` eingeführt**
  Der Default-Wert 70000 war bisher ein Magic Number. Jetzt als `static constexpr` Klassenmember mit `static_assert(DEFAULT_CYCLE_DURATION_MS >= 2 * RAMP_DURATION_MS)` gegen die Rahmenbedingung des K-2-Fixes aus dem .cpp abgesichert: Wenn jemand den Default unter 10000ms senkt, schlägt die Kompilierung fehl.
- **M-2 — Serialisierungs-Dokumentation für `VentilationMode` Enum-Werte**
  Explizite Warnung im Doxygen-Kommentar, dass die Enum-Werte nicht umbenannt werden dürfen, da sie über ESP-NOW serialisiert werden. Trailing-Comma für zukünftige Erweiterbarkeit.

### Not fixed (audited, no action required)

- **K-1 — Default `cycle_duration_ms = 70000`**
  Der Default-Wert ist eine bewusste Engineering-Entscheidung: Das System startet in einem sicheren, bekannten Zustand. Das Boot-Race-Window (~100-2000ms mit dem Default statt dem konfigurierten Wert) ist folgenlos, da der Slew-Rate-Limiter den Motor ohnehin sanft hochfährt. Die K-4-Guards im .cpp (Division-by-Zero bei 0) fangen den Fall ab, falls jemand den Default auf 0 ändert.

## [0.8.162] - 2026-04-18

### Security / Stability

- **K-1 — int64→int32 Cast-Overflow in `set_cycle_duration()` behoben (KRITISCH)**
  `time_offset_ms = (int32_t)target_offset` wurde ohne Bereichsprüfung ausgeführt. Wenn `target_offset` nach der Normalisierung außerhalb des int32_t-Bereichs lag, führte dies zu falschen Richtungswechsel-Zeitpunkten. Jetzt: `std::clamp` gegen `INT32_MAX` vor dem Cast.
- **K-2 — Division-by-Zero und Ramp-Overlap in `get_target_state()` behoben (KRITISCH)**
  Bei extrem kurzen Halbzyklen (`cycle_duration_ms < 2 × RAMP_DURATION_MS`) überlappten sich Ramp-Up und Ramp-Down — der `ramp_factor` wurde erst auf Anlauf und direkt danach auf Auslauf gesetzt. Neuer Guard springt die Rampenlogik komplett, wenn der Halbzyklus zu kurz für zwei separate 5s-Rampen ist. Tote Variable `full` entfernt (S-1).
- **K-3 — Tote Variable `changed` in `set_mode()` entfernt (KRITISCH)**
  `bool changed = (current_mode != mode)` wurde nach dem Early-Return nie wieder gelesen. Durch direkte inline-Vergleichung ersetzt: `if (current_mode == mode && duration == ventilation_duration_ms) return;`. Die Timer-Reset-Logik für `ventilation_start_time` war bereits korrekt.
- **K-4 — Division-by-Zero in `get_cycle_pos()` behoben (KRITISCH)**
  `raw_pos % (int64_t)period` crashte wenn `cycle_duration_ms == 0` (period = 0 → Modulo durch Null). Guard `if (cycle_duration_ms == 0) return 0;` + Overflow-Prüfung für `period = cycle_duration_ms * 2` eingefügt.

### Changed

- **H-2 — Zero-Guard für `sync_time()` eingefügt**
  `time_offset_ms %= (int32_t)period` ohne vorherige Prüfung auf `cycle_duration_ms == 0` crashte mit Division-by-Zero. Guard hinzugefügt, C-Style-Cast durch `static_cast` ersetzt.
- **H-3 — Input-Validierung in `set_cycle_duration()` gehärtet**
  `ms == 0` Guard gegen ungültige Eingaben und Overflow-Guard für `ms * 2` eingefügt. `new_period` und `old_half` als `const` deklariert, Code-Reihenfolge optimiert.

### Not fixed (audited, no action required)

- **H-1 — Future-Start-Time Guard in `update()`**
  Der vorgeschlagene Guard `if (ventilation_start_time <= now)` würde die korrekte `millis()`-Wraparound-Behandlung nach 49,7 Tagen brechen. Beispiel: `start_time = 4.294.000.000`, `now = 500.000` (5s nach Overflow) — der Guard würde den Timer fälschlicherweise zurücksetzen, obwohl `now - start_time` korrekt ~5s ergibt. uint32_t-Subtraktion ist inhärent überlaufsicher; der Finding erübrigt sich.

## [0.8.161] - 2026-04-18

### Security / Stability

- **K-1 — Strict-Aliasing-Verletzung in `on_packet_received()` behoben (KRITISCH)**
  Der C-Style-Cast `(VentilationPacket *)data.data()` auf `uint8_t*`-Rohdaten ist nach C++17 [basic.lval]/11 Undefined Behavior. Mit `-O2` darf der Compiler annehmen, dass `uint8_t*` und `VentilationPacket*` niemals denselben Speicher adressieren und Lese-/Schreibzugriffe rund um den Cast neu ordnen — mit potenziell silenten Datenfehlern. Ersetzt durch `std::memcpy` auf eine Stack-lokale `VentilationPacket`-Instanz. Für trivially-copyable Typen ist dieser Copy bei `-O2` zero-cost (NRVO).
- **K-3 — Direktes State-Mutation-Antipattern in `update_hardware()` behoben (KRITISCH)**
  `main_fan->state = true/false` umging ESPHome's Event-Loop vollständig: Home Assistant erhielt kein Update, wenn die Fenstersperre den Lüfter abschaltete oder freigab. Ergänzt um `main_fan->publish_state()` (kein Argument, kein `perform()`) direkt nach der State-Zuweisung: HA wird informiert, ohne dass ESPHome den PWM-Ausgang berührt — die eigentliche Hardware-Steuerung obliegt unverändert `update_fan_logic()`.
- **H-5 — Peer-Liste auf maximal 10 Einträge begrenzt (KRITISCH für Langzeitbetrieb)**
  `std::vector<PeerState> peers` wuchs bei jedem unbekannten `device_id` unbegrenzt. Ohne Limit könnte ein Gerät mit wechselnden IDs (z.B. nach mehreren Firmware-Updates oder in Testszenarien) den Heap fragmentieren und einen OOM-Reset provozieren. Implementiert: LRU-Eviction — bei vollem Slot (>= 10) wird der am längsten inaktive Peer anhand von `last_seen_ms` ermittelt und entfernt, bevor der neue eingetragen wird.

### Changed

- **H-1 — `on_packet_received()` Parameter auf `const`-Referenz umgestellt**
  `bool on_packet_received(std::vector<uint8_t> data)` erzeugte bei jedem eingehenden Paket eine unnötige Heap-Allokation und -Kopie. Geändert auf `const std::vector<uint8_t> &data` — zero-copy, kombiniert mit dem K-1-Fix (memcpy auf Stack-Objekt).
- **H-2 — Doppelte Schrittnummerierung im Loop-Kommentar korrigiert**
  Im `loop()`-Body waren zwei unabhängige Codeblöcke beide als `// 5.` kommentiert. Korrigiert auf `// 5. Cleanup old peers` und `// 6. Watchdog Feed`.
- **H-3 — Redundanten `millis()` Re-Fetch in `loop()` entfernt**
  `now = millis()` wurde mitten im Loop ein zweites Mal aufgerufen, mit dem irreführenden Kommentar, es sei nötig, damit `now >= last_seen_ms`. uint32_t-Subtraktion ist von Haus aus überlaufsicher; zwei verschiedene Zeitstempel in derselben Loop-Iteration sind hingegen eine potenzielle Inkonsistenz-Quelle. `now` ist jetzt `const` und wird einmalig am Funktionsanfang gesetzt. Der stale-peer check wurde von `(now >= it->last_seen_ms && now - it->last_seen_ms > 300000)` auf die korrekte `(now - it->last_seen_ms > 300000)` vereinfacht.
- **H-4 — Timer-Konvertierung in `build_packet()` mit Clamp gesichert**
  `(uint16_t)(sync_interval_ms / 60000)` wurde ohne vorherige Bereichsprüfung gecasted. Bei einem durch einen Bug oder NVS-Fehler korrumpierten Wert > 65535 min würde der Cast still auf 0 umbrechen. Jetzt: `std::min(value, MAX_TIMER_MS)` vor dem `static_cast<uint16_t>`, plus `static_assert`, der zur Compile-Zeit sicherstellt, dass 1440 min in uint16_t passt.
- **M-1 — `esp_task_wdt_add()` mit Fehlerbehandlung versehen**
  Rückgabewert wurde bisher ignoriert. Nach einem Soft-Reset ist der Task bereits registriert (`ESP_ERR_INVALID_ARG`) — das ist kein Fehler, aber war bisher nicht unterscheidbar. Jetzt wird `ESP_ERR_INVALID_ARG` als erwartet eingestuft (Debug-Log), echte Fehler werden als Warning geloggt.
- **M-2 — `PROTOCOL_VERSION` von `static const` auf `static constexpr` umgestellt**
  `static const` für eine Compile-Time-Integer-Konstante erzeugt eine Variable mit Speicheradresse und Linker-Symbol. `static constexpr` ist die semantisch korrekte Wahl: kein Speicher, kein Linker-Symbol, kann in `static_assert` und Template-Parametern verwendet werden.

## [0.8.160] - 2026-04-18

### Fixed

- **NVS-Verlust der Fenstersperre ("Fenstersperre ignorieren") behoben**
  Der UI-Switch hat seinen Status nach System-Updates (OTA) oder Stromverlust regelmäßig vergessen, weil ESPHome Änderungen über Lambda-Zuweisungen nicht von selbst in den Flash-Speicher wegschreibt.

### Refactored

- **Nativer NVS Restore-Mode für UI Switches (Wohnraumlüftung)**
  Die überflüssige globale Variable (`ignore_window_guard_val`) wurde zur Speichereffizienz komplett gestrichen. Der Switch nutzt jetzt seinen nativen `restore_mode` via `optimistic: true` Evaluierung und synchronisiert diesen beim Boot-Vorgang naturgemäß in den C++ Core-Controller (Priorität `-10.0`).

## [0.8.156] - 2026-04-18

### Security / Stability

- **K-1 — UI Slider Overflow Limits (KRITISCH)**
  Ein fehlerhafter Float-Rundungsguard für die manuelle Timer- bzw. Sync-Intervall Steuerung in der UI wurde korrigiert, um eine uint32_t Multiplikationskorruption zu vermeiden. Die Werte kappen jetzt verlässlich Hardware-Sicherheitsgrenzen zwischen 1m und 1440m um physikalisch kritische Auslastungen zu unterbinden.
- **K-2, H-3 — Absolute Timestamps aus Netzwerk-Sync entfernt (KRITISCH)**
  Die Race-Condition durch Überlaufe beim Sync-Timeout (49-Tage ESP32 `millis()` Overflow Limit) wurde restrukturiert und auf Delta-Berechnungen umgebaut. Dies verhindert den "Brainfreeze" des Master-Syncs, bei dem ein ESP nach rund 49 Tagen Laufzeit nie wieder die Steuerung von anderen Peers übernimmt.

### Changed

- **H-1 — Slider Stufen Rundung korrigiert**
  Vermeidung von Off-By-One Level Truncations durch direkte Float-auf-Integer Casts bei Touch-Device Slidern.
- **H-2 — Modus Array-Crash Loop korrigiert**
  Ein defekter NVS Schreibvorgang des Cycle-Modes konnte in eine negative modulo-Schleife fallen und die State-Machine zum Absturz bringen.
- **H-4 — De-Coupling für Emergency Power-Cuts**
  Der Long-Press (Langes Halten) Power-Down Befehl funktionierte u.U. nicht wenn HA-Hardware Definitionen fehlten. Die Notabschaltung erzwingt nun Hardware-PWM Stops vor Software Callbacks.
- **M-1 — Cloud UI API String Sanitizer**
  Whitespaces via Automatisierungs-Systeme und Templates konnten API-Steuerbefehle korrumpieren, dies wird nun trim-normalisiert.

## [0.8.155] - 2026-04-18

### Security / Stability

- **K-1 — Durchlüften Timer Overflow behoben (KRITISCH)**
  Ein reiner Float-Overflow-Bug in der Dauerberechnung wurde geschlossen. Der `vent_timer` (Float) wird nun vor der Konvertierung in Millisekunden (uint32_t) strikt geclampt, um Implementation-Defined Behavior und unvorhersehbare Auto-Fallback Dauern bei NVS-Fehlern zu vermeiden.
- **K-2 — Sicherung der ESPHome State-Konsistenz (KRITISCH)**
  Direktes manuelles Setzen der internen Objektstatusrepräsentation (`lueftung_fan->state = false`) im "Aus"-Modus umging die Event-Loop Architektur. Der Controller bedient die internen State-Ebenen nun sicher über generierte `make_call()` Anweisungen.
- **K-3 — Modus Operations-Safety bei NVS-Corruption (KRITISCH)**
  Ein korrupter Parameterwert für den `current_mode_index` konnte Systemzustände aus dem Tritt bringen. Harte Bounds-Checks am Eintritt der Orchestration fangen invalide Enums ab und forcieren "Wärmerückgewinnung" (Modus 1) als sicheren Standard.

### Changed

- **H-1 — Filter-Betriebsstunden: Langzeit-Rundung behoben**
  Das direkte Akkumulieren von asynchron tickenden Millisekunden in einer Float-Repräsentation führte systembedingt nach ~40 Tagen zu einem heimlichen Einfrieren des Filter-Trackers durch Limitierungen der 23-Bit Gleitkomma-Genauigkeit. Eine separierte Integer-Engine bereinigt das.
- **H-2 — NVS Cast-Safeguards**
  Das Umleiten der 8-Bit Identifier Werte werfen nun im Bootloader bei ungültigen Bounds dedizierte Logs und sichern das Discovery System vor Speicherglitches des Flash Roms.
- **H-3 — Erweiterte System-Reset Diagnostik**
  Das Reset-Logging erfasst ab sofort neben regulären Task-Watchdogs auch ESP32-generierte Brownouts (Unterspannung), Panther-Panics (Stackoverflow) oder blockierte Interrupt-Service-Routinen in der Analytik-Zähler-Engine für besseres Debugging.
- **H-4 — Ausfallsichere LED Startroutinen**
  Poka-Yoke-Überprüfungen im Startup der visuellen LEDs deaktivieren den "Knight-Rider" Bootsequence Mode nicht mehr komplett, sobald eine singuläre Indicator-LED einen defekten Bus meldet.

## [0.8.154] - 2026-04-18

### Security / Stability

- **K-1 — Sanftanlauf-Limiter Bootstrap behoben (KRITISCH)**
  Die Initialisierung des Variablen `current_smoothed_speed` beim ersten Aufruf wurde auf `0.0` korrigiert. Damit entfällt ein vorher existierender, ungebremster 100%-Anlauf des Motors bei Systemstart. Der Slew-Rate-Limiter erzwingt nun konsistent einen Material-schonenden Hochlauf aus dem Stillstand.
- **K-2 — Sicherung der internen PWM State Updates (KRITISCH)**
  Die unsaubere Kapselung der PWM-Wertverfolgung für die virtuellen RPM-Statistiken ist behoben. Ein fehlender PWM-Treiber (z.B. im Software-Testbetrieb) friert nicht mehr versehentlich die `last_fan_pwm_level` für abhängige Routinen wie `calculate_virtual_fan_rpm()` ein.
- **K-3 — Freeze-Recovery nach Watchdog oder OTA-Updates**
  Wenn das Betriebssystem außergewöhnlich lange Pausen (>5s) einlegen musste (z.B. Firmware Update Download), versuchte der Slew-Rate Limiter anschließend den Motor sprunghaft in Position zu bringen. Ein neuer 5000ms Trigger resetet nun sanft den Puffer auf halbe Fahrtrichtung, um Mechanik-Sprünge zu verhindern.
- **H-1 — Heimliche Clamp-Verletzungen der Präsenz-Kompensation**
  Wenn das Radar (+2 Stufen) den Basiswert (Stufe 9) ins physikalisch unmögliche verschob, schlug blind der Limit-Clamp auf Stufe 10 an und der Nutzer sah keine Aktion. Das Ranging ist nun gefixt und im Log nachvollziehbar dokumentiert.

### Changed

- **H-3, H-4 — Richtungszuweisungen & History Redundanz**
  Der Target-Speed Logger erhält die Windrichtung nun synchron aus der State-Machine Arrays und nicht mehr aus der langsameren UI-Switch-Repräsentation (`fan_direction->state`). Redundante Pufferlöschoperationen entfallen, da sie von der Klimakontrolle (`filter_ntc_stable`) abgefangen werden, wie es konzeptionell gedacht war.
- **M-1, M-2, M-3 — Type Safety & Log-Polishing**
  Fehlende Bounds-Checks bei Floats auf Float-Ramping Arrays (0-99 iterations) wurden geschlossen (`std::clamp`) und ein Bug im State-Logger ("Ramping complete" wurde asynchron geworfen) bereinigt.

## [0.8.152] - 2026-04-17

### Security / Stability

- **K-1 — WRG-Effizienz Ausgabe-Validierung (KRITISCH)**
  Ein fehlender Clamp in der Effizienzberechnung (`calculate_heat_recovery_efficiency`) konnte potenziell Werte jenseits von 1.0 (z.B. >100%) oder mathematische Fehler (NaN/Inf) bei Gleichheit der Temperaturen direkt an Home Assistant melden. Eingefügte Plausibilitätskorridore ([0.0, 1.1]) und ein harter Clamp auf `1.0` garantieren sichere Anzeige-Metriken.
- **K-2 — NTC-Filter: Sliding-Window Invalidierung (KRITISCH)**
  Die Temperatur-Stabilisierungs-History der NTC Sensoren wurde bei einem Wechsel der Luftrichtung nicht invalidiert. Dadurch wurden alte thermische Werte in den Puffer verschleppt und der Filter hat fälschlicherweise "stabil" gemeldet. Das Sliding-Window unterbindet nun thermische Pollution durch ein `history.clear()` nach jedem Wechsel.
- **H-1 — NTC-Filter: Out-of-Bounds Protection**
  Der von außen übergebene `sensor_idx` für die History greift nun nicht mehr blind auf das Array zu, sondern wird vorher strikt mittels Bounds-Check auf das Sensor-Limit `(0, 1)` geprüft.

### Changed

- **H-2 — WRG-Effizienz: Boot-Safety Guard**
  Die Heuristik zum Messen der Effizienz ("erst 30s nach Flip") triggerte versehentlich sofort nach dem ESP-Kaltstart, weil `last_direction_change_time = 0` falsch evaluiert wurde. Ein dediziertes 60s Boot-Flag sorgt jetzt dafür, dass während der Anlaufphase keine instabilen Messungen durchrutschen.
- **H-3 — NTC-Filter: Safety-Clamp bei kurzen Zyklen gefixt**
  Fehlerhafte Mindestwartezeiten, die den Stabilisierungsfilter im Worst-Case komplett deaktivierten, wenn der WRG-Zyklus extrem kurz eingestellt war, wurden überarbeitet. Kurze Zyklen profitieren nun von einem offiziellen Bypass inkl. Warning Log.
- **M-1 — CO2-Klassifizierung validiert Daten**
  Der ungenutzte Wrapper `get_co2_classification()` validiert Werte vor der Weitergabe nun gegen `NaN`, tieferliegendes Negative und astronomische Werte (über `10000 ppm`), um komische Strings in Home Assistant abzufangen.

## [0.8.151] - 2026-04-17

### Security / Stability

- **K-1 — Division-by-Zero in Hysterese-Berechnung behoben (KRITISCH)**
  Ein Fehler in der Hysterese-Kalkulation des Automatikmodus konnte potenziell Inf/NaN Werte provozieren, wenn `current_level` außerhalb der Bandbreite zwischen `min_l` und `max_l` lag. Es wurde ein defensiver `std::clamp` implementiert, um den Wert vorher zu limitieren und Endlos-Ramping zu unterbinden.
- **K-2 — Numerische Instabilität bei absoluter Feuchtekalkulation behoben (KRITISCH)**
  Die fehlenden Bounds-Checks auf absurde Sensor-Temperaturen produzierten in der `calculate_absolute_humidity()` Funktion potenziell negative absolute Feuchtigkeitswerte durch Division durch negative Nenner oder astronomische Exponenten (z.B. via NaN Propagation). Temperaturgrenzen und Ergebnisvalidierung verhindern nun ein Fehlverhalten des PID-Managers.
- **H-2 — Peer-Demand Plausibilitätsprüfungen eingefügt**
  Fehlerhafte PID-Sensordaten eines Peers werden nicht mehr blind übernommen, da sie den lokalen Lüfter unnötigerweise auf Maximum rampten konnten. Peer-Werte werden nun sauber auf die Grenzen `0.0` bis `1.0` gekappt (`std::clamp`) und asynchrone Sprünge werfen nun klare Warnungen (Log).
- **H-3 — Asymmetrische NTC-Sensorik-Fallbacks gefixt**
  Beim Kreuzabgleichen der Injektions- und Extraktionskanäle kam es im `Ventilation`-Modus zu falsch zugeordneten Sensoren (`local_in`/`local_out`), wodurch das System temporär blind für Innenwerte werden konnte. Der Sensor-Mapping-Prozess nutzt nun stabile Fallbacks und logische Symmetrie durch das `read_sensor()` Lambda.

### Changed

- **H-1, K-3 — Klarstellung Master Peer Authority Logiken**
  Dokumentations-Refactoring zur Klärung, weshalb der Master im Auto Mode über die lokale `v->peers` Variable iteriert (Staleness <= PEER_TIMEOUT_MS) und Begradigung der fehlerhaften Schrittnummerierungen in der Automode-Evaluation.

## [0.8.149] - 2026-04-17

### Security / Stability

- **K-1 — Null-Pointer-Dereferenzierungen in LED-Steuerung (KRITISCH)**
  Die ungeschützten Pointer-Aufrufe in `led_feedback.h` (`status_led_...->turn_off()`) wurden durch die neuen `led_guard`-Helferfunktionen abgelöst. Ein fehlender Eintrag im YAML crasht nun nicht mehr den ESP32, da jeder Zugriff sicher via `if (led != nullptr)` geschützt ist. Fehlen essenzielle Zeiger wie der der Power-LED, führt dies nun zu einem ausfallsicheren Early-Exit (M-3).
- **K-2 — Variables Shadowing in Master-LED behoben**
  Eine gefährliche Re-Deklaration von `max_b` im inneren Scope der Master-Funktion logisch korrigiert, um asynchrones Helligkeits-Clipping künftig auszuschließen.

### Changed

- **H-1, H-2 — Stabileres State-Tracking & Sentinel Boot-Flags**
  Static Initializer wurden durch dedizierte Bool-Flags (`first_call`, `initialized`) ersetzt. Dies stoppt False-Positive WLAN-Fehler während der Boot-Phase auf dem Master und erzwingt garantiert ein sicheres erstes Initial-Rendering aller Status-LEDs aus jedem beliebigen Boot-Zustand.
- **H-3, M-2 — Refactoring zu Lookup-Table ("Fill Bar") + I2C-Overhead halbiert**
  Ein überlanges, fehleranfälliges 60-Zeilen `switch`-Statement wurde ins effiziente `LedLevelConfig` Array ausgelagert. Unnötige "immer alle aus, dann 3 wieder an" Befehle entfallen — dies entlastet den I2C-Bus drastisch (<5 Transaktionen statt z.T. >10).
  - **Neues "Fill Bar"-Design**: Entgegen der vorherigen, teils asymmetrischen Ansteuerung agiert die 5-Stufige Level-Matrix (für 10-Intensitäten) nun als gewohnter Füllbalken (jede LED macht exakt zwei Schritte: 20% → 100%, bevor die nächste greift).
- **M-1 — Deterministischere "Sync-Loss" Erkennung**
  Die Heuristik zum Triggern des Master-Peer-Fehlers (2x Blinken) wurde geschärft. Es wird nicht mehr ein abgeleiteter Demand geprüft, sondern direkt die Timestamps der einzelnen verbuchten Peers auslesbar gemacht.

## [0.8.147] - 2026-04-17

### Security / Stability

- **K-1 — Thread-Safety: ACK-Callback greift nicht mehr direkt auf `peer_cache` zu (KRITISCH)**
  Die WiFi-Task-Send-Callbacks von `send_sync_to_all_peers()` mutierten `peer_cache` direkt aus dem WiFi-Task-Kontext — ein Data Race, der auf dem Single-Core ESP32-C6 via Task-Preemption zu Heap-Korruption und Watchdog-Resets führen kann. Die Callbacks schreiben nun ausschließlich ein `PeerEvent` (MAC + Ergebnis) in eine neue, Mutex-geschützte `peer_event_queue`. Die Mutation von `peer_cache` (`fail_count++`, `remove_stale_peer()`, usw.) erfolgt sicher im Main-Loop-Kontext durch die neue Funktion `process_peer_events()`.
  - Neue Typen in `globals.h`: `PeerEvent` (Struct mit MAC-Array + `Type::SEND_OK`/`SEND_FAIL`), `peer_event_queue` (`std::queue<PeerEvent>`), `peer_event_mutex` (`std::mutex`).
  - Neue Funktion `process_peer_events()` in `network_sync.h`, aufgerufen aus `process_queued_packets()`.

- **K-2 — Thread-Safety: `is_local_mac()` MAC-Initialisierung via `std::call_once` gesichert**
  Das nicht-atomare `static bool cached`-Flag-Muster hatte ein theoretisches Race Window zwischen zwei Tasks. Ersetzt durch `std::once_flag` + `std::call_once()` — nach C++11-Standard garantiert-einmalig und thread-sicher, ohne YAML-Änderung.

- **N-2 — Design: Doppelter `reinterpret_cast` auf eine einzige sichere Parse-Funktion konsolidiert**
  `validate_packet()` castete via `reinterpret_cast` fuer Feld-Checks; `process_espnow_packet_local()` machte einen zweiten, unabhaengigen Cast. Zwei lose gekoppelte Cast-Stellen bedeuten: ein Struct-Refactor kann eine Stelle vergessen.
  Ersetzt durch `validate_and_parse_packet()` -> gibt `std::optional<VentilationPacket>` zurueck.
  Einziger Cast-Punkt: `std::memcpy(&pkt, data.data(), sizeof(pkt))` — formal Strict-Aliasing-sicher (im Gegensatz zu `reinterpret_cast`). Alle Checks (Magic, Version, Groesse, Wertebereich) haben nun eigene `ESP_LOGW`-Ausgaben fuer bessere Diagnosierbarkeit.

### Changed

- **H-1 — `register_peer_dynamic()`: `peer_cache` als einzige Source of Truth**
  Direkter Append auf `espnow_peers->value()` entfernt. Die NVS-Repraesentation wird nun ausschliesslich ueber `rebuild_peers_string()` abgeleitet — Divergenz zwischen binaeren Cache und persistiertem String strukturell unmoglich.

- **H-2 — `rebuild_peers_string()`: Lokale Buffer-Strategie**
  Baut den String in einem lokalen `std::string` auf und weist ihn via `std::move()` zu. Erlaubt `reserve()` fuer eine einzige Allokation und eliminiert Unklarheit ueber Mutation waehrend Iteration.

- **H-3 — `handle_discovery_payload()`: Hardcoded Offset `10` durch Prefix-Konstanten ersetzt**
  `sscanf` verwendete den Magic-Offset `10` (Laenge von `"ROOM_DISC:"`/`"ROOM_CONF:"`). Ersetzt durch `constexpr std::string_view DISC_PREFIX_DISC` / `DISC_PREFIX_CONF` mit dynamischem Offset aus `.size()`.

- **H-4 — `process_queued_packets()`: Kommentar zu Lock-freiem Fast-Path praezisiert**
  Frueherer Kommentar "benign race" ohne Begruendung. Ersetzt durch akkurate Erklaerung: 32-bit-aligned read ist natuerlich atomar auf RISC-V; der echte Schutz gegen Korruption liegt im `lock_guard` darunter.

### Not fixed (audited, no action required)

- **K-3**: `handle_espnow_receive()` Deduplication-Statics — nur aus einem Task aufgerufen, kein echter Race.
- **K-4**: Buffer-Overread in `validate_packet()` — Cast erfolgte erst nach dem strikten Size-Check. Unabhaengig durch N-2 aufgeraeumt.
- **H-5**: Null-Checks in `handle_state_sync()` — korrekt durch implizite `if (ptr)` gesichert.
- **N-1**: Integer Overflow in Timer-Berechnung — `uint16_t` wird durch C++ Integral Promotion zu `int` (32-bit) hochgestuft; `1440 x 60 x 1000 = 86.400.000 << INT32_MAX`.

## [0.8.135] - 2026-04-15

### Added

- **Globaler Urlaubsmodus (Vacation Mode)**: Einführung eines hausweiten Energiesparmodus, der über einen Home Assistant Helfer (`input_boolean.ventosync_vacation_mode`) gesteuert wird.
  - **Automatisches Save/Restore**: Das System speichert beim Aktivieren den aktuellen Modus und die Intensität und stellt diese beim Deaktivieren nahtlos wieder her.
  - **Energiespar-Logik**: Automatische Umstellung aller Geräte auf „Stoßlüftung“ (Stufe 1) während der Abwesenheit.
  - **Detaillierte Dokumentation**: Neue Schritt-für-Schritt-Anleitungen (`documentation/Vacation-Mode-HA-Setup-DE.md`) für die Einrichtung des Helfers in Home Assistant.

## [0.8.134] - 2026-04-14

### Changed

- **Smart-Automatik Rebranding**: Projektweite Umstellung des primären Automatik-Modus von „Standard Automatic“ auf **„Smart automatic“** (Englisch) bzw. „Smart-Automatik“ (Deutsch) in Dokumentation, UI und Home Assistant Entitäten.
- **UI & Entitäten-Update**: Umbenennung der Steuerungs-Entitäten in Home Assistant für ein einheitliches Markenbild und bessere Benutzerführung.
- **Dokumentations-Refining**: Aktualisierung der README mit korrekter Hersteller-Nennung (**Bosch**) für den BME680-Sensor und Präzisierung der Automatik-Beschreibungen.

## [0.8.133] - 2026-04-12

### Added

- **"Fenstersperre ignorieren" Bypass**: Einführung eines gerätespezifischen Overrides, um die raumweite Fenstersperre für einzelne Einheiten zu deaktivieren. Inklusive NVS-Persistenz.
- **Detaillierte Logik-Dokumentation**: Neues Dokument `documentation/Automatic-Mode-Logic.md` zur präzisen Beschreibung der Entscheidungsmatrix und PID-Steuerung des Automatik-Modus.
- **Erweiterte Roadmap**: Detaillierung fortgeschrittener mmwave-Radar-Strategien (Silent Sleep, Personenzählung, Abwesenheits-Absenkung).

### Changed

- **Globales Rebranding**: Projektweite Umstellung des Namens von „WRG Wohnraumlüftung“ auf **„VentoSync HRV“** in allen Headers, Log-Ausgaben und Beschreibungen.
- **Standardisierte Datei-Header**: Alle YAML- und C++-Dateien erhielten einen einheitlichen Header mit Lizenz- (GPL v3), Autor- und Versionsinformationen.
- **LED-Feedback Optimierung**: Das "Window Guard" Blinkmuster wird nun unterdrückt, wenn der lokale Bypass aktiv ist. Die Grundhelligkeit der Master-LED bei aktiven Effekten wurde auf 30% reduziert, um Blendung bei Nacht zu vermeiden.

## [0.8.131] - 2026-04-11

### Added

- **Status-Entität für Fenstersperre**: Neuer Binär-Sensor in Home Assistant (`binary_sensor.fenstersperre_aktiv`), der den gefilterten Zustand der Sperre anzeigt.

### Changed

- **Fenstersperre Aktivierungs-Verzögerung**: Die Sperre greift nun erst nach **10 Sekunden** durchgehender Fenster-Öffnung, um kurzes Lüften/Nachschauen abzufedern.
- **LED-Feedback Timeout**: Das Pulsieren der Master-LED ist nun auf **5 Minuten** begrenzt. Bei dauerhaft offenem Fenster kehrt die LED in den Normalzustand zurück, während der Lüfter zum Schutz vor Wärmeverlust weiterhin gestoppt bleibt.
- **Dokumentations-Refactoring**: Die detaillierte Anleitung zur Home Assistant Konfiguration wurde in separate Dokumentationsdateien ausgelagert, um die Übersichtlichkeit der READMEs zu erhöhen.

### Fixed

- **Fenstersperre (Window Guard) Motor-Stopp**: Korrektur der Motorsteuerung, die den "AUS"-Befehl der Fenstersperre im Hardware-Loop ignorierte. Der Lüfter bremst nun bei geöffnetem Fenster wie vorgesehen sanft bis zum Stillstand ab.

## [0.8.128] - 2026-04-11

### Added

- **Fenstersperre (Window Guard)**: Implementierung einer raumübergreifenden Schutzfunktion. Wenn ein Fenster im Raum geöffnet wird (erkannt über einen Home Assistant Gruppen-Sensor), pausieren alle VentoSync-Geräte im Raum sofort ihre Lüfter.
- **Smart-Resume Logik**: Das System behält seinen aktuellen Modus (z. B. Automatik) bei und nimmt den Betrieb nahtlos wieder auf, sobald alle Fenster geschlossen sind.
- **Visuelles Feedback für Fenstersperre**: Die Master-LED pulsiert in einem 1s/2s Rhythmus, um anzuzeigen, dass das System aufgrund eines offenen Fensters pausiert.
- **Konfigurierbare Sensor-ID**: Über die YAML-Substitution `window_sensor_id` lässt sich die HA-Entity pro Raum flexibel zuweisen (Standard: `binary_sensor.ventosync_window_lock_room_${room_id}`).

### Changed

- **Architektur-Härtung (Dependency Injection)**: Umstellung der Sensor-Integration in der `VentilationController`-Komponente auf Dependency Injection. Dies löst Linker-Konflikte und verbessert die Stabilität bei der Kompilierung komplexer Raum-Konfigurationen.

## [0.8.121] - 2026-04-11

### Fixed

- **Mesh-Stabilität (Stale Peer Fix)**: Korrektur eines Race-Conditions in der Peer-Verwaltung. Durch das erneute Abrufen von `millis()` vor dem Bereinigungs-Loop und zusätzliche Plausibilitätsprüfungen (`now >= last_seen_ms`) wird verhindert, dass Peers fälschlicherweise unmittelbar nach Empfang aufgrund eines `uint32_t` Underflows gelöscht werden.
- **Netzwerk-Synchronisierung der PID-Sollwerte**: Änderungen an den CO2- und Feuchte-Grenzwerten werden nun sofort an die lokalen PID-Controller auf allen Zielgeräten im Raum übertragen. Zuvor wurden nur die UI-Slider aktualisiert, während die Regellogik auf alten Werten verharrte.
- **Boot-Initialisierung der PID-Regler**: Die beim Systemstart aus dem NVS wiederhergestellten Grenzwerte werden nun explizit als Sollwerte (Setpoint) an die PID-Controller übergeben.

## [0.8.120] - 2026-04-10

### Added

- **Saisonale Sperre für Sommerkühlung**: Integration der Home Assistant Entität `binary_sensor.sommerbetrieb`. Die Sommerkühlung (Bypass) aktiviert sich nun nur noch, wenn HA die warme Jahreszeit bestätigt UND die Außentemperatur über 18°C liegt. Dies verhindert zuverlässig das Einblasen von Kaltluft im Winter.
- **Wissenschaftlich korrekte Entfeuchtung (Absolute Feuchte)**: Implementierung der Magnus-Formel zur Berechnung der absoluten Luftfeuchtigkeit (g/m³). Der Feuchte-PID berücksichtigt nun, ob die Außenluft absolut trockener ist als die Innenluft, anstatt nur die relativen Werte zu vergleichen.
- **Konfigurierbare Kühlschwelle**: Die Innentemperatur-Schwelle für die Sommerkühlung (zuvor hartkodiert 22°C) ist nun über die neue HA-Entität "Automatik: Sommerkühlung Schwelle" (18-30°C) einstellbar.
- **Sensorbewertung-Timeout (Staleness)**: Der `effective_co2` Sensor veröffentlicht nun nach 5 Minuten ohne gültige Rohdaten (SCD41/BME680 beide NaN) einen `NaN` Wert, um den PID-Regler sicher zu deaktivieren und den letzten Zustand zu halten.

### Changed

- **PID-Regler Wartung**: Automatischer Reset der Integral-Speicher (I-Anteil) beim Umschalten zwischen CO2- und Feuchte-Priorität sowie beim Wechsel von Manuell zu Automatik. Dies verhindert "Überschwinger" (Integral Windup) nach langen Standzeiten.
- **Boot-Modus Glitch-Fix**: Korrektur der Rampen-Initialisierung beim Systemstart. `last_committed_mode` startet nun im Smart-Automatik-Zustand (`MODE_ECO_RECOVERY`), was den ersten Rampen-Schritt sauber auf 1 begrenzt.

### Removed

- **Legacy Dead-Code**: Vollständige Entfernung der veralteten `get_co2_fan_level()` Funktion (Berechnung der diskreten Stufen) zugunsten der stufenlosen PID-Regelung. Alle Unit-Tests wurden entsprechend migriert.

## [0.8.115] - 2026-04-09

### Added

- **Detailliertes Debug-Logging für WRG-Effizienz**: Implementierung von `ESP_LOGD` Statements in `ventilation_logic.cpp` und `climate.h`, um die Berechnung der Wärmerückgewinnung (NaN-Handling, ΔT Schwellenwerte, Stabilisierungsphasen) im Betrieb präzise zu überwachen.
- **Unit-Test Kompatibilität**: Logging-Erweiterungen in der C++ Logik wurden mit `#ifdef ESPHOME` Makros abgesichert, um die Testbarkeit in Nicht-ESPHome Umgebungen (Unit-Tests) beizubehalten.

### Changed

- **Dashboard-Abstraktion (Sensor-Fallback)**: Umstellung der internen API und des Web-Dashboards auf generische Identifikatoren (z.B. `room_temperature` statt `scd41_temperature`). Dies sorgt für eine transparente Darstellung, egal ob die Daten vom SCD41 oder dem BME680-Fallback kommen.
- **Modulare Optimierung der Custom Components**: Umfassendes Refactoring der `__init__.py` Generatoren für `ventilation_group`, `ventilation_logic` und `wrg_dashboard`.
  - Bereinigung ungenutzter Imports.
  - Verwendung spezifischer Datentypen (`uint8_t`) für IDs zur Platzeinsparung und Validierung.
  - Automatisierung der Header-Includes zur Reduzierung von manuellem YAML-Aufwand.
- **Stabilitäts-Fixes**: Korrektur der `http_request` Konfiguration in der Basis-Firmware zur Sicherstellung der Firmware-Update-Funktionalität.
- **Dokumentations-Update (README)**: Umfassende Korrektur und Synchronisierung der Projektdokumentation.
  - Korrektur der Lizenzangaben (GPL v3), Protokollversion (v7) und Entity-Namen.
  - Präzisierung der Fehler-Blinkcodes (Hysterese-Zeiten und Abhängigkeiten).
  - Vervollständigung der Projektstruktur und Behebung von Darstellungsfehlern (Emojis/Bilder).

### Fixed

- **ESPHome Version-Kompatibilität**: Behebung von Kompilierfehlern durch Rückfall auf die bewährte `cg.add_global(cg.RawStatement(...))` Methode für Header-Includes, da `cg.add_include` in der verwendeten ESPHome-Version nicht zur Verfügung steht.

## [0.8.101] - 2026-04-09

### Fixed

- **Dashboard Sensor-Fallback**: Implementierung eines transparenten Fallbacks für Raumtemperatur und Luftfeuchtigkeit. Wenn der SCD41 nicht angeschlossen ist, nutzt das Dashboard nun automatisch die Werte des BME680.
- **UI-Verbesserung**: Umbenennung der Kachel "Luftqualität (SCD41)" in "Luftqualität", da die Daten nun dynamisch von beiden Sensortypen bezogen werden können.

## [0.8.100] - 2026-04-08

### Added

- **Synchronisierte Entitäten-Dokumentation**: Vollständiger Audit und Abgleich von `Entities_Documentation.md` mit dem aktuellen YAML-Code (v0.8.x).
  - Hinzufügen von BME680 Umweltsensoren (IAQ, Taupunkt, Luftdruck absolut, Trend, Status).
  - Hinzufügen von Diagnose-Entitäten (ESP-NOW Peers, MAC-Adresse, interne IDs).
  - Hinzufügen von Hardware-Entitäten (Lüfter PWM %, LED-Helligkeit).
  - Korrektur der Entitätstypen (z.B. Phasen-Konfiguration als Select statt Switch).

### Changed

- **ESP-NOW Architektur-Dokumentation**: Überarbeitung der `Dynamic-Configuration.md` zur präzisen Beschreibung des Hybrid-Kommunikationsmodells (Broadcast für Discovery, Unicast für Betrieb) und der Master-Rolle von ID 1.
- **Konfigurations-Parameter**: Aktualisierung der dokumentierten Wertebereiche für Floor/Room/Device IDs passend zu den Firmware-Limits in `packages/device_config.yaml`.

### Fixed

- **Dokumentations-Konsistenz**: Entfernung redundanter Einträge (z.B. doppelte Lüfterintensität) und Bereinigung veralteter IDs in der technischen Dokumentation.

## [0.8.95] - 2026-04-08

### Added

- **Umfassende Doxygen-Dokumentation**: Der gesamte C++ Helper-Code und die kritischen YAML-Lambdas wurden vollständig dokumentiert. Fokus auf die Erklärung der architektonischen Hintergründe ("WARUM") statt nur der Funktion.
- **Modulare Dokumentations-Architektur**: Erstellung dedizierter `Readme.md` Dateien für alle Kernbereiche (`packages/`, `components/helpers/`, `components/ventilation_group/`, `components/ventilation_logic/`, `components/wrg_dashboard/`) zur Verbesserung der Onboarding-Experience und Wartbarkeit.
- **Troubleshooting & Guide**: Erweiterung der Haupt-Dokumentation um einen Troubleshooting-Guide für häufige Hardware- und Synchronisationsprobleme.
- **NAN-Prüfung für Benutzereingaben**: Implementierung von `std::isnan()` Prüfungen in `user_input.h` für alle float-basierten Handler (Timer, Sync-Intervall, Intensität), um undefiniertes Verhalten beim Integer-Casting zu verhindern.

### Changed

- **Refactoring der Boot-Logik (Phase 1)**: Auslagerung der System-Initialisierung (Watchdog-Erkennung, Komponenten-Sync, PID-Start) von `ventosync.yaml` in eine dedizierte C++ Funktion `run_system_boot_initialization()` in `system_lifecycle.h`. Dies vereinfacht die YAML-Konfiguration erheblich.
- **Inhaltsverzeichnis & Struktur**: Überarbeitung der Lesbarkeit und Navigation in der Haupt-Dokumentation (`Readme.md` / `Readme_de.md`).

### Fixed

- **Code-Stabilisierung**: Behebung von Syntaxfehlern und Fragmenten in `network_sync.h`, die durch Refactoring-Versuche entstanden waren.

## [0.8.91] - 2026-04-08

### Added

- **Externe Antennen-Unterstützung (Seed Studio XIAO ESP32C6)**: Implementierung einer High-Priority Boot-Frequenz (900), die den hardwareseitigen RF-Switch auf den U.FL-Anschluss umschaltet. Dies löst Empfangsprobleme bei Verbau in tiefen Wänden/Lüftungsrohren.
- **WiFi-Sendeleistung**: Erhöhung der WiFi-Ausgangsleistung auf **20dB** (physikalisches Limit des C6) für verbesserte Durchdringung von Mauerwerk.

### Changed

- **Optimierte Button-Logik (Click/Hold Separation)**: Vollständige Trennung von kurzem Klick und langem Halten für den Intensitäts-Button.
  - Implementierung eines **750ms Initial-Delays** im Hold-Handler, um "Geister-Änderungen" bei kurzen Klicks zu vermeiden.
  - Erhöhung der Scroll-Geschwindigkeit beim Halten auf **200ms** pro Stufe für ein flüssigeres Bedienerlebnis.

## [0.8.88] - 2026-04-07

### Fixed

- **Master-LED Bug auf Slave-Geräten**: Behebung des Fehlers, bei dem die Master-LED (ID 3) nach dem Booten dauerhaft leuchtete.
  - Initialisierung der `device_id` auf `0` statt `1`, um eine voreilige Master-Erkennung vor dem Laden der NvS-Daten zu verhindern.
  - Einführung eines globalen `led_state` Namespace zur konsistenten Zustandsverfolgung.
  - Synchronisation des LED-Selbsttests mit der Steuerlogik, damit die LED nach Ablauf des Tests korrekt abgeschaltet wird.
- **Debug-Logging**: Hinzufügen von `[led]` Diagnose-Ausgaben zur besseren Nachverfolgbarkeit von Zustandsänderungen.

## [0.8.83] - 2026-04-07

### Fixed

- **ESP-NOW Kommunikations-Stabilisierung (Framework Integration)**:
  - Umstellung von manuellen ESP-IDF API-Aufrufen (`esp_now_add_peer`, `esp_now_del_peer`, `esp_wifi_get_channel`) auf das native ESPHome-Framework (`global_esp_now`).
  - Dies stellt sicher, dass alle Radio-Operationen (Peer-Registration, Löschen und Kanalabfragen) synchron vom ESPHome-Treiber koordiniert werden – ein entscheidender Faktor für die Funk-Stabilität des ESP32-C6 (Single-Radio STA/ESP-NOW Time-Slicing).
- **Netzwerk-Resilienz (Timeout-Handling)**: Erhöhung der tolerierten Sende-Fehlversuche (`MAX_PEER_SEND_FAILURES`) von **3 auf 10**. Dies verhindert den voreiligen Verlust von Peers bei kurzzeitigen Funkstörungen oder WiFi-Powersave-Intervallen.
- **Build-Fix (Variable Scope)**: Behebung eines Kompilierungsfehlers in `network_sync.h`, bei dem eine gelöschte Variable in einem Log-Statement referenziert wurde.
- **Web-Server Sicherheit**: Vorübergehende Deaktivierung der HTTP-Authentifizierung (Port 80) zur Vereinfachung des Debugging-Zugriffs während der Instabilitäts-Phase.

## [0.8.81] - 2026-04-06

### Added

- **Sanftanlauf (Slew-Rate-Limiter)**: Implementierung einer sanften Geschwindigkeitsanpassung (verdoppelt auf ca. **10% pro Sekunde**) für den Lüfter bei Intensitätsänderungen. Dies verhindert abrupte elektrische Lastsprünge und sorgt für eine angenehmere Akustik.
- **Kontinuierliche Hardware-Synchronisation**: Hardware-Updates werden nun während einer laufenden Geschwindigkeitsanpassung (Slew) forciert, anstatt auf den nächsten Richtungswechsel zu warten.

### Fixed

- **Nahtlose Intensitätsanpassung (Cycle Phase Continuity)**: Behebung des Fehlers, bei dem der Lüfter bei Änderung der Intensität abrupt stoppte oder den Zyklus zurücksetzte. Die relative Position im Lüftungszyklus wird nun bei Änderung der Zyklusdauer proportional skaliert.
- **Build-Fix (Forward Declarations)**: Behebung von Kompilierungsfehlern in `ventilation_group.h` durch Hinzufügen notwendiger `extern` Deklarationen für `current_smoothed_speed` und `get_current_target_speed()`.

## [0.8.77] - 2026-04-06

### Fixed

- **Build-Fix (Scope Error)**: Behebung eines Kompilierungsfehlers in `ventilation_group.h`, bei dem versucht wurde, auf die globale Variable `fan_pwm_primary` zuzugreifen, bevor diese im Scope bekannt war.
- **Code-Bereinigung**: Redundante Logik in `update_hardware()` entfernt, da der Motor-Stopp (50% PWM) bereits implizit durch die nachfolgende `update_fan_logic()` korrekt berechnet wird.

## [0.8.74] - 2026-04-06

### Fixed

- **Motor-Stopp Logik**: Konsistente Implementierung des Hardware-Stopps bei 50% PWM für bidirektionale VarioPro-Lüfter.
  - Entfernung von `zero_means_zero`, um zu verhindern, dass ESPHome beim Ausschalten fälschlicherweise 0% PWM (Vollgas Rückwärts) ansteuert.
  - Direkte PWM-Ansteuerung auf 0.5f in allen "Aus"-Pfaden unter Umgehung der fehleranfälligen `turn_off()` Vererbung.
- **UI & System-Crash Protektion**:
  - Lückenlose Implementierung von Null-Pointer-Checks für `ventilation_ctrl` in allen Button-Handlern und HA-Select-Callbacks.
  - Explizites Error-Handling für unbekannte Modus-Strings in `set_operating_mode_select` zur Vermeidung von Fehlsteuerungen.
- **Synchronisations-Resilienz**: Neuer **Sync-Watchdog** (30s), der ein Gerät nach dem Aufwachen zur aktiven Meldung zwingt, falls kein Master-Status empfangen wurde (verhindert "Pantomimen-Zustand" im Netzwerk).

## [0.8.73] - 2026-04-06

### Fixed

- **Boot-Up LED Flash**: Behebung eines Fehlers, bei dem alle LEDs beim Start kurzzeitig mit voller Helligkeit aufblitzten. Die PCA9685 Output-Enable (OE) Leitung wird nun erst nach der vollständigen Initialisierung der PWM-Register im C++ Boot-Prozess freigeschaltet.
- **I2C-Bus Stabilität**:
  - Erhöhung der Frequenz auf **400kHz** für schnellere Transaktionen.
  - Reduzierung des Timeouts auf **10ms**, um Blockaden des Haupt-Loops bei Sensorstörungen zu minimieren.
  - Deaktivierung des I2C-Scans im Normalbetrieb zur Reduzierung von Boot-Latenzen.
- **Sensor-Diagnose**: Der WLAN-Kanal-Sensor zeigt nun korrekt `NaN` (Nicht verfügbar) an, wenn keine aktive Verbindung besteht, anstatt den letzten (potenziell falschen) Wert anzuzeigen.

### Added

- **Hardware-Dokumentation**: Zusätzliche Kommentare für GPIO-Zuweisungen (D2/Reset, D3/OE) und deren elektrisches Verhalten (Pull-Ups/Bootregeln) direkt in der YAML zur besseren Wartbarkeit.

## [0.8.72] - 2026-04-05

### Fixed

- **ESP-NOW Funkkollisionen (Simultaneous Transmit Clash)**: Behebung drastischer Sendeaussetzer (`err=1 / ESP_NOW_SEND_FAIL`), die durch exakt gleichzeitige Broadcasts von Geräten im selben Raum entstanden sind.
  - Bei deterministischen Richtungsänderungen (Timer-Flip) sendet nun **ausschließlich der Master (Device ID 1)** ein Status-Paket, um ungleiche Latenzen und RF-Kollisionen der Slaves zu verhindern.
  - Der 60-Sekunden Dashboard-Heartbeat erhielt einen Geräte-ID basierten Zeitversatz (Jitter: `device_id * 1500 ms`), wodurch synchrone Dauer-Kollisionen nach einem gleichzeitigen Boot der Module ausgemerzt wurden.
- **Hardware-Watchdog Konfiguration**: Entfernung des ungültigen `CONFIG_ESP_TASK_WDT_CHECK_IDLE_TASK_CPU1` Flags, da der ESP32-C6 ein reiner Single-Core Prozessor (RISC-V) ist, was zu internen Fehlkonfigurationen im ESP-IDF führen konnte.
- **Variablen-Referenzierung**: Tippfehler im Diagnose-Sensor "Watchdog Restarts" behoben (`watchdog_restart_count` -> `watchdog_restarts_count`).

### Added

- **Unabhängige Zeitsynchronisation**: Integration nativer SNTP-Zeitserver (`pool.ntp.org`) als ausfallsicherer Fallback, falls die Home Assistant API beim Start vorübergehend nicht als Zeitquelle zur Verfügung steht. Dies ist kritisch für die Filterwechsel-Logik.
- **Netzwerk-Resilienz**: Erhöhung des `reboot_timeout` bei WLAN-Verlust auf 5 bis 15 Minuten, um das System bei kurzen Router-Wartungen vom ungewollten Reboot abzuhalten.

## [0.8.37] - 2026-04-04

### Fixed

- **ESP-NOW Discovery Handshake**: Behebung eines Fehlers, bei dem Geräte nach dem Booten keine Peers registrierten. Durch die Implementierung einer bilateralen Registrierung in den `MSG_STATUS_REQUEST` und `MSG_STATUS_RESPONSE` Handlern finden sich Master und Slaves nun zuverlässig und dauerhaft.
- **Wi-Fi Stabilität (Channel 9)**: Fixierung des WLAN-Kanals auf **Kanal 9** zur Vermeidung von "Deafness"-Effekten durch Hintergrund-Scans auf dem ESP32-C6. Korrektur der YAML-Struktur (Umstellung auf `networks`-Liste) für eine valide ESPHome-Konfiguration.
- **Log-Remediation (HTTP Error)**: Deaktivierung des periodischen Firmware-Update-Checks (`update_interval: never`), um die Fehlermeldung "Failed to fetch manifest" bei Nichterreichbarkeit des Home Assistant Servers zu eliminieren. Manuelle Updates bleiben weiterhin möglich.
- **I2C-Bus Optimierung**: Erhöhung der I2C-Frequenz auf **400kHz** und des Timeouts auf **50ms**. Dies behebt die `pca9685 set Warning flag` Meldungen, die durch Funkinterferenzen (Wi-Fi/ESP-NOW) auf dem ESP32-C6 verursacht wurden.
- **Code-Qualität**: Korrektur eines Syntaxfehlers (fehlendes `ESP_LOGI`) in `network_sync.h`, der durch einen Refactoring-Fehler entstanden war.
- **Noise Reduction**: Entfernung redundanter "Registered via ESPHome API" Log-Einträge zur besseren Übersichtlichkeit der Konsole.

## [0.8.32] - 2026-04-04

### Fixed

- **Sync-Echo-Unterdrückung**: Einführung von `notify`-Flags in `VentilationController`, um zirkuläre ESP-NOW-Sync-Schleifen zu verhindern. Statusänderungen, die von Peers empfangen werden, lösen nun keine automatische Gegen-Synchronisation mehr aus.
- **Auto-Modus-Stabilität**: Im "Smart-Automatik"-Modus übernimmt der Master (Device ID 1) nun die finale Entscheidungsgewalt über die diskrete Lüfterstufe (1-10) basierend auf dem aggregierten CO2/Feuchte-Bedarf aller Peers. Dies verhindert "Jumping"-Effekte bei Grenzwertüberschreitungen auf einzelnen Geräten.
- **Phasen-Jitter**: Erhöhung des Synchronisations-Schwellenwerts in der State Machine auf 500ms, um häufige Richtungswechsel (Phase-Flips) durch minimalen Takt-Drift zu vermeiden.

## [0.8.30] - 2026-04-03

### Changed

- **v0.8.31**: Stabilisierung der Synchronisation & Smart-Automatik. Fix von Sync-Schleifen.
- **v0.8.30**: Progressive quadratische RPM-Kennlinie für Lüfterstufen 1-10.
- **RPM-Kennlinie**: Optimierte quadratische Verteilung der Lüfterstufen (v0.8.30) zur feineren Steuerung in niedrigen Bereichen (1-4) bei gleichbleibender Maximallast.
- **Dokumentation**: Aktualisierung der RPM-Tabellen in Readme.md und Readme_de.md.

## [0.8.27] - 2026-04-03

### Optimized

- **NTC Stabilization Filter**: Refactoring des `filter_ntc_stable` in `climate.h`. Umstellung auf `constexpr` Konstanten und Optimierung der Sliding-Window-Logik für präzisere Wertermittlung während der thermischen Einschwingphase.
- **Code Modernization**: Nutzung von `std::minmax_element` zur effizienten Abweichungsberechnung innerhalb des Filter-Fensters.

## [0.8.26] - 2026-04-03

### Added

- **Optimized ESP-NOW Sync Strategy**: Bei aktiven Peers im Cache erfolgt die Statusabfrage (`request_peer_status`) nun via Unicast. Dies nutzt die Hardware-Bestätigungen (ACKs) des ESP32 für eine robustere Erkennung und reduziert die Broadcast-Last im WLAN.
- **Unicast-Discovery-Antworten**: Die Bestätigung von Discovery-Anfragen (`send_discovery_confirmation`) wurde auf Unicast umgestellt, um Kollisionen zu vermeiden und die Zuverlässigkeit beim Pairing zu erhöhen.

### Changed

- **Logging-Efficiency**: Das Log-Level für `request_peer_status` wurde von DEBUG auf INFO angehoben, um die Synchronisationsphasen nach dem Boot besser zu dokumentieren. Umgekehrt wurde das redundante Loop-Prevention-Logging in `sync_settings_to_peers` auf DEBUG gesenkt, um das Haupt-Log übersichtlicher zu halten.
- **Protocol-Robustness**: Erweiterung des `handle_espnow_receive` Handlers zur direkten Verarbeitung der Absender-MAC-Adresse (`src_mac`) für zukünftige bidirektionale Diagnose-Features.

### Fixed

- **ESP-NOW Reliability**: Behebung eines Fehlers, bei dem Statusabfragen unter bestimmten Bedingungen nicht an alle bekannten Peers verteilt wurden.

## [0.8.22] - 2026-04-03

### Added

- **Master Device Architecture**: Device ID=1 ist ab sofort der authoritative Master innerhalb einer Raumgruppe. Nur der Master gibt Zyklus-Timing und Richtungs-Synchronisation vor. Einstellungsänderungen (Button / Home Assistant) werden weiterhin von allen Geräten akzeptiert (`MSG_STATE`).
- **Master LED Indicator**: Die Master-LED (PCA9685 Channel 7) leuchtet dauerhaft gedimmt auf dem Master-Gerät (ID=1), sofern kein Fehlerzustand aktiv ist. Non-Master-Geräte behalten das bisherige Verhalten (LED nur bei Fehler).
- **Zentrale Helper-Funktionen**: `is_master()` und `is_from_master()` ersetzen alle hardcodierten `device_id == 1` Prüfungen für bessere Wartbarkeit.

### Fixed

- **Boot Button Glitch**: MCP23017 I/O Expander konnte während der Boot-Initialisierung den Level-Button als gedrückt interpretieren (GPIOs floaten LOW → `inverted: true` = ON). Ein 10-Sekunden Boot-Guard in `handle_intensity_bounce()` und `handle_button_level_click()` verhindert dies jetzt.
- **Zyklus-Timing Drift**: `sync_time()` wird nun ausschließlich vom Master (ID=1) übernommen. Zuvor konnte jeder `MSG_SYNC` Heartbeat die Zyklusposition überschreiben, was bei mehreren Non-Master-Geräten zu kurzzeitigem Timing-Jitter führen konnte.
- **Reboot-Sync Logging**: `MSG_STATUS_RESPONSE` protokolliert jetzt, ob der Sync vom Master oder als Fallback von einem anderen Peer erfolgte.

## [0.8.21] - 2026-04-03

### Added

- **ESP-NOW Hardware-ACK Recovery**: Implementierung eines Fehler-Trackings für Unicast-Übertragungen.
- **Peer-Management**: Automatisches Entfernen von "Stale Peers" nach 3 aufeinanderfolgenden Übertragungsfehlern (`MAX_PEER_SEND_FAILURES`).
- **Selbstheilung**: Intelligente Re-Discovery mit 30s Throttle bei Peer-Verlust zur Wiederherstellung der Gruppen-Integrität.
- **Diagnose-Logging**: Neue Log-Kategorien `espnow_ack` und `espnow_recovery` zur Überwachung der Hardware-Bestätigungen und Recovery-Aktionen.

### Optimized

- **Binary Peer Storage**: Komplette Umstellung des Peer-Managements von rechenintensivem String-Parsing auf einen binären `peer_cache` (`std::vector<PeerEntry>`). Dies ermöglicht O(1) MAC-Lookups bei jedem Sendevorgang und reduziert die CPU-Last im Main-Loop erheblich. Die NVS-basierte Persistenz des `espnow_peers` Strings bleibt für Reboots erhalten und wird im Hintergrund synchronisiert.
- **Performance**: Reduzierung der Latenz bei Unicast-Kommunikation durch Wegfall der String-Interpreten während des Sende-Loops.

## [0.8.15] - 2026-04-03

### Refactored

- **Architektur-Bereinigung**: Vollständige Entfernung des Umbrella-Headers `automation_helpers.h`. Alle Komponenten inkludieren nun nur noch die spezifisch benötigten Header (`globals.h`, `fan_control.h`, etc.), was die Abhängigkeiten minimiert und die Kompilierungszeiten optimiert.
- **Relative Inkludierung**: Normalisierung der Inklusionspfade innerhalb der Helper-Bibliothek, um Redefinitionen durch unterschiedliche Pfad-Mappings im ESPHome-Buildsystem zu verhindern.

### Changed

- **Logging-Optimierung (Noise Reduction)**:
  - Die Sensoren für "Lüfter Richtung" und "BME680 IAQ Bewertung" nutzen nun einen Filter, der nur bei tatsächlicher Statusänderung ein Log-Ereignis auslöst. Dies eliminiert das periodische Log-Spamming alle 2 bzw. 30 Sekunden im Leerlauf.
  - Erhöhung des Update-Intervalls für Zustands-Textsensoren von 2s auf 10s zur Entlastung der CPU.
- **Visuelles Feedback**: Hinzufügen eines "Ramping complete" Logs, um dem Nutzer eine Bestätigung zu geben, wenn der Lüfter nach einer Richtungsänderung oder Modus-Anpassung seinen stabilen Zielzustand erreicht hat.

## [0.8.10] - 2026-04-03

### Changed

- **Fan-Control Refactoring**: `calculate_automatic_pid_demand()` entfernt (Toter Code), da die Demand-Berechnung nun zentral in `auto_mode.h` erfolgt.
- **Tacho-Konsistenz**: `calculate_virtual_fan_rpm()` liefert nun auch bei physischen Tacho-Werten ein korrektes Vorzeichen (negativ für Abluft) für eine konsistente Anzeige im Dashboard.
- **Optimierung der Fan-Logik**: Race-Condition im Logging behoben durch Caching der Basisgeschwindigkeit.
- **Robustheit**: Manueller Demand wird nun direkt in `calculate_manual_demand()` geclampt (1.0 - 10.0), um Überlauf durch Präsenzerkennung zu verhindern.
- **Wärmerückgewinnung**: Refactoring der Effizienzberechnung in `climate.h` für bessere Stabilität und sauberere Sensorhandhabung.

## [0.8.5] - 2026-04-03

### Changed

- **Auto-Modus Optimierung (Akustik)**: Einführung von Soft-Ramping (max. ±1 Stufe pro 10s) für einen akustisch unauffälligen Betrieb bei Demand-Schwankungen.
- **Hysterese-Verfeinerung**: Implementierung eines 25% Hysterese-Bandes an den Stufengrenzen zur Vermeidung von schnellem Hin- und Herschalten ("Ping-Pong-Effekt").
- **Race Condition Protection**: Ein 2-Sekunden Rate-Limiter in `evaluate_auto_mode()` verhindert Mehrfachausführungen durch konkurrierende Trigger (Timer vs. Netzwerk).
- **Zentralisierung des Hysterese-Status**: `co2_is_controlling` wurde zu einem Klassen-Member verschoben, um die Konsistenz des Regelkreises bei re-entranten Aufrufen zu sichern.
- **Ramping-Boost**: Erlaubt einen einmaligen Sprung von ±2 Stufen direkt nach einem Moduswechsel (z.B. Sommerkühlung), für eine schnellere Reaktion bei stabilen Zielzuständen.

## [0.8.3] - 2026-04-03

### Changed

- **Status-LED Helligkeit**: Der minimale Dimmbereich der Status-LEDs wurde von 10% auf 5% gesenkt, um eine noch dezentere Anzeige in sehr dunklen Räumen zu ermöglichen.

## [0.8.2] - 2026-04-02

### Changed

- **ESP-NOW Unicast-Refactoring**: Umstellung der Zustandssynchronisation von BROADCAST auf gezielten UNICAST. Dies reduziert die Netzwerklast und verhindert, dass Steuerungsbefehle (Modus, Intensität) fälschlicherweise von Geräten in benachbarten Räumen auf demselben Kanal verarbeitet werden.
- **Zielgerichtete Status-Antworten**: `handle_status_request()` antwortet nun direkt per UNICAST an den anfragenden Peer, anstatt eine Antwort an das gesamte Netzwerk zu senden.
- **Bereinigung der Sync-Logik**: Entfernung redundanter BROADCAST-Pakete für das periodische Heartbeat-Interval (`MSG_SYNC`) in der `logic_automation.yaml`.

## [0.8.1] - 2026-04-02

### Changed

- **Internationalization (Documentation)**: Full translation and normalization of the project's documentation into English.
- **Filename Normalization**: Renamed English documentation files to descriptive English filenames (e.g., `Fan-Interface-Guide_en.md`, `VentoMaxx-Comparison_en.md`) for better clarity.
- **Link Updating**: Comprehensive update of the main `Readme_en.md` and internal documentation to ensure all links point correctly to the new English versions.

## [0.8.0] - 2026-04-02

### Changed

- **Prio-Steuerung (CO2 vor Feuchte)**: Grundlegende Umstellung der Automatik-Logik. CO2-Werte haben nun immer Priorität vor der Luftfeuchtigkeit. Nur wenn der CO2-Bedarf gedeckt ist, greift die Feuchtigkeits-Regelung.
- **Hysterese-Härtung**: Implementierung einer intelligenten Hysterese beim Wechsel zwischen CO2- und Feuchtigkeits-PID, um "Ping-Pong"-Effekte und unnötige Drehzahländerungen zu vermeiden.
- **Vereinfachung**: Entfernung des separaten "Automatik CO2" Schalters. Die adaptive Regelung ist nun integraler und permanenter Bestandteil des Automatik-Modus.
- **Protokoll-Update**: Bereinigung des ESP-NOW Datenpakets (`VentilationPacket`). Dies ist ein Breaking Change, der ein Update aller Geräte in der Gruppe erfordert.

## [0.7.42] - 2026-04-02

### Fixed

- **NaN-Härtung**: Absicherung aller PID-Anforderungsberechnungen in `auto_mode.h` und `fan_control.h` gegen `NaN`-Werte. Bei Sensorausfällen (z.B. SCD41/BME680 Glitches) hält das System nun den letzten gültigen Zustand ("Hold-Last-State"), anstatt auf die minimalste Stufe abzufallen. Dies eliminiert das "Yo-Yo"-Verhalten des Lüfters.
- **Steuerungs-Autorität**: Konsolidierung der Intensitätsberechnung auf `evaluate_auto_mode()` als einzige "Source of Truth". Das unabhängige 10s-Intervall `fan_speed_update` nutzt nun den bereits berechneten Level, was Oszillationen durch konkurrierende Berechnungswege verhindert.
- **ESP-NOW Synchronisation**: Übertragung des `auto_mode_active` Status an Peers via `current_mode_index`. Peers im selben Raum synchronisieren nun zuverlässig den Automatik-Modus und ignorieren externe Intensitäts-Overrides, wenn sie selbst im PID-Modus sind.
- **Broadcast-Optimierung**: Umstellung auf direkte Zuweisung der Lüfterintensität im Auto-Modus. Dies verhindert rekursive Broadcast-Kaskaden (Ping-Pong-Effekt) bei jeder PID-Anpassung und schont die Netzwerk-Bandbreite.
- **Konfigurations-Sicherheit**: Implementierung eines Swap-Guards für die `Min/Max Lüfterstufe`. Bei Fehlkonfiguration (Min > Max) korrigiert das System die Werte intern, um eine invertierte Kennlinie zu vermeiden.

## [0.7.39] - 2026-04-01

### Changed

- **UI & Entitäten-Bereinigung**: Umfassende Umbenennung von Entitäten für bessere Klarheit in Home Assistant (z.B. "Lüfter Richtung", "WRG Effizienz").
- **Kategorisierung**: Umzug von Wartungs-Buttons (BME680 Reset) in die Kategorie "Konfiguration".
- **Präfix-Entfernung**: Entfernung des Gerätenamens aus allen Diagnose-Entitäten für eine sauberere Ansicht.
- **ESP-NOW Peers**: Formatierung der Anzeige mit Leerzeichen nach Kommas für bessere Zeilenumbrüche.
- **Bereinigung**: Entfernung des redundanten "System Reboot" Buttons.

## [0.7.37] - 2026-04-01

### Fixed

- **Boot-Log Optimierung**: Hinzufügen einer `on_boot` Synchronisierung für die PID-Regler. Dies verhindert, dass der CO2-Regler beim Systemstart unnötig im Modus `COOL` initialisiert wird und Log-Einträge erzeugt, wenn die Automatik deaktiviert ist.

## [0.7.36] - 2026-04-01

### Fixed

- **Peer-Diagnose Härtung**: Der Peer-Synchronisationsfehler (2x Blinken) respektiert nun den "Peerprüfung" Schalter im Dashboard.
- **Timeout-Optimierung**: Reduzierung des Peer-Timeouts von 5 auf 3 Minuten für eine schnellere Fehlererkennung bei gleichzeitig minimierten Fehlalarmen durch eine 3-minütige Einschalt-Hysterese.

## [0.7.31] - 2026-04-01

### Added

- **ESP-NOW Protokoll v7**: Erweiterung des Kommunikations-Pakets um Echtzeit-Daten für Lüfter-Drehzahl (RPM), Board-Temperatur (BMP390), Raum-Temperatur (SCD41/BME680) und PID-Anforderung.
- **Dashboard-Modernisierung**: Komplette Überarbeitung der Peer-Ansicht ("Verbundene Geräte") mit neuem Diagnose-Layout.
- **Intelligente Temperatur-Logik**: Implementierung eines automatischen Fallbacks für die Raumtemperatur (SCD41 bevorzugt, BME680 als Ersatz).

### Changed

- **UI-Standardisierung**: Umbenennung des Modus "Wärmerückgewinnung" in das kompaktere "WRG" in der gesamten Weboberfläche.
- **Peer-Visualisierung**: Ersetzung der NTC-Werte ("In/Out") durch ein hochauflösendes Diagnose-Gitter (RPM, PID, Board- & Raum-Temp) für alle vernetzten Geräte.

### Fixed

- **System-Stabilität**: Härtung der Sensor-Abfragen gegen fehlende Hardware (Nullpointer-Schutz und NaN-Handling) in der `ventilation_group`.
- **JS-Robustheit**: Absicherung der Dashboard-Anzeige gegen fehlerhafte oder fehlende Sensor-Daten durch verbesserte Validierung.

## [0.7.30] - 2026-04-01

### Fixed

- **Log-Bereinigung**: Deaktivierung des sekündlichen Debug-Spams ("0.00 pulses/min") der `pulse_counter`-Komponente für Lüfter ohne physischen Tacho-Anschluss.
- **RPM-Diagnose**: Der Sensor für die **virtuelle Drehzahl** (berechnet aus PWM & Richtung) loggt nun ohne Delta-Filter, um in der Konsole eine konsistente Echtzeit-Rückmeldung der Lüfteraktivität zu geben.

## [0.7.28] - 2026-04-01

### Fixed

- **Log-Spam & I2C-Optimierung**: Die LED-Ansteuerung (`update_leds_logic`) wurde komplett auf eine **statusbewusste (stateful) Logik** umgestellt. Hardware-Befehle werden nun nur noch gesendet, wenn sich der Zustand (Modus, Helligkeit, UI-Aktivität) tatsächlich ändert. Dies stoppt das wiederholte Auftreten von "Setting"-Logs bei Sensor-Updates.
- **C++ Struktur**: Behebung eines Kompilierfehlers durch korrekte Anordnung der Funktions-Deklarationen in `led_feedback.h`.
- **UI-Priorität**: Sicherstellung, dass die Fehleranzeige der Master-LED (`check_master_led_error`) immer ausgeführt wird, unabhängig vom Status der restlichen Lüftungs-Logik.

## [0.7.27] - 2026-04-01

### Added

- **System-Härtung (Watchdog)**: Implementierung eines gestuften Sicherheits-Konzepts gegen "Zombie-Zustände" (ESP ist online, aber interne Tasks hängen).
  - ESP-IDF Task Watchdog (TWDT) auf **15s** verkürzt mit Idle-Task Monitoring auf beiden Cores.
  - Aktivierung der Kernel-Flags `CONFIG_ESP_TASK_WDT_INIT` und `CONFIG_FREERTOS_WDT_EN` für maximale Ausfallsicherheit.
  - Neuer Diagnose-Sensor `Watchdog Restarts` (persistent via NVS) zur Überwachung unerwarteter Neustarts in Home Assistant.
- **Automatisierte Selbstheilung (Health Check)**: Einführung eines 10-Minuten-Timers, der die Aktivität des Haupt-Loops überwacht und bei einem "Brain Freeze" (Logik-Hängern) einen automatischen Neustart erzwingt.

### Fixed

- **Blockierender Code**: Entfernung eines `delay()`-Aufrufs in der `network_sync.h`, der den Systemstart verzögern konnte.
- **Endlosschleife (Rekursion)**: Behebung einer zirkulären Abhängigkeit zwischen Fan-Logik und Hardware-Aktualisierung in `fan_control.h`, die zu System-Hängern führen konnte.
- **Framework-Kompatibilität**: Umstellung des Reset-Befehls auf `esp_restart()` für volle Kompatibilität mit dem ESP-IDF Framework.

## [0.7.21] - 2026-03-31

### Fixed

- **System-Stabilität**: Einführung einer "Stateful"-Logik in der `led_feedback.h`, um I2C-Bus-Flutungen durch redundante LED-Befehle zu verhindern.
- **WLAN & Erreichbarkeit**:
  - Reduzierung des I2C-Timeouts auf **20ms** zur Vermeidung von Loop-Blocking.
  - Verkürzung des `reboot_timeout` auf **1min** für schnellere Selbstheilung bei Verbindungsverlust.
  - Umstellung auf `power_save_mode: LIGHT` zur Verbesserung der Stabilität auf dem ESP32-C6.
- **Sicherheit**: Mathematische Absicherung (`NaN`-Check) der Effizienzberechnung in der `sensors_climate.yaml`.

### Changed

- **I2C-Bus Optimierung**: Anpassung der Frequenz auf 100kHz und Timeout auf 100ms für eine noch robustere Kommunikation mit den Sensoren.
- **Dokumentation**: Übersetzung technischer Kommentare in der `hardware_io.yaml` ins Englische.

### Fixed

- **Wärmerückgewinnung (WRG) Effizienz**:
  - Entfernung des ungenauen **BMP390** (Gehäuse-Sensor) als Referenzquelle zur Vermeidung von Verfälschungen durch Elektronik-Abwärme.
  - Senkung der Berechnungsschwelle von **1,0 K auf 0,3 K** zur Verbesserung der Messgenauigkeit bei geringen Temperaturunterschieden (Übergangszeit).

### Added

- **Diagnose-Sensor**: Neuer Text-Sensor `WRG Referenz-Messpunkt` zur transparenten Anzeige der verwendeten Temperaturquelle (SCD41 vs. BME680).

### Added

- **Priorisierte Diagnose-Blinkcodes**: Die Master-LED signalisiert nun verschiedene Fehlerzustände über ein mehrstufiges Blink-System (Prioritäts-Ladder):
  1. **2 Pulse (Höchste Prio)**: ESP-NOW Peer-Synchronisierungsfehler.
  2. **3 Pulse (Mittlere Prio)**: WLAN-Verbindungsverlust.
  3. **4 Pulse (Niedrige Prio)**: Thermische Warnung (Traco PSU Schutz, aktiv zwischen 50°C und 60°C).
- **Netzwerk-Härtung (ESP32-C6)**:
  - `power_save_mode: NONE` erzwingt permanent aktives WLAN zur Vermeidung von Stack-Lockups.
  - `reboot_timeout: 15min` als Watchdog für nicht-reaktive Netzwerkzustände.

### Changed

- **Codestyle-Bereinigung**: Alle verbleibenden Kommentare in den YAML-Konfigurationsdateien wurden zur besseren internationalen Wartbarkeit auf Englisch umgestellt.
- **C++ Refactoring**: Optimierung der `check_master_led_error` Logik in `led_feedback.h` zur sauberen Abbildung der neuen Fehler-Prioritäten.

### Added

- **Hardware-Sicherheitssystem**: Implementierung einer mehrstufigen Temperaturüberwachung (BMP390) zum Schutz des Traco-Netzteils.
  - Warnstufe (50°C): Warn-Log und HA-Benachrichtigung.
  - Kritische Stufe (60°C): Error-Log, kritische Benachrichtigung, automatischer Lüfterstopp (50% PWM) und 60-minütiger Deep Sleep zur Abkühlung.
  - Entwarnung (<48°C): Info-Log und Entwarnungs-Benachrichtigung.
- **System-Diagnose**: Integration einer Debug-Komponente zur Überwachung des freien Speichers (Heap RAM) in Home Assistant.
- **Geräte-Identifikation**: Home Assistant Benachrichtigungen enthalten nun automatisch den `${friendly_name}` für eine einfachere Zuordnung bei mehreren Geräten.

### Changed

- **I2C-Bus Härtung**: Optimierung der I2C-Parameter zur Vermeidung von "Zombie-Zuständen" (Bus-Lockups). Frequenz auf 50kHz (Standard) und Timeout auf 13ms gesetzt für schnellere Recovery.
- **Architektur-Refactoring (Modularisierung)**: Die Sensorkonfiguration wurde für bessere Wartbarkeit in dedizierte Pakete aufgeteilt:
  - `sensor_BMP390.yaml`: BMP390 Druck & Temperatur + Sicherheitslogik.
  - `sensor_SCD41.yaml`: SCD41 CO2, Temp & Feuchte + Kalibrierung.
  - `sensor_NTC.yaml`: Analoge NTC-Fühler (Zuluft/Abluft) + ADC-Konfiguration.
  - `hardware_fan.yaml`: Konsolidierung von PWM-Output, RPM-Tacho und Lüfter-Komponente.

## [0.7.6] - 2026-03-30

### Fixed

- Fixed Slave synchronization when Master ID is 2 (e.g., during device transition).
- Heartbeats (`MSG_SYNC`) are now accepted from ID 1 and ID 2 to ensure state consensus.
- Forced UI sync for manual state changes (`MSG_STATE`) even if internal state matches.
- Added detailed debug logging for why packets are ignored in the room group.

## [0.7.0] - 2026-03-30

### Fixed

- **Manueller State-Override (HA/UI)**: Es wurde ein Fehler behoben, bei dem manuelle Änderungen in Home Assistant (Modus-Wechsel, Intensitäts-Slider) nicht sofort an alle Peers übertragen wurden. Dies passierte, da das neue 60-Sekunden-Heartbeat-System (`MSG_SYNC`) fälschlicherweise als "ausreichend" für die Synchronisation angesehen wurde. Wir haben nun explizite `sync_settings_to_peers()`-Aufrufe in jeden UI-Interaktionspfad implementiert. Jede manuelle Änderung triggert nun sofort ein `MSG_STATE`-Paket, das alle Peers zur sofortigen Übernahme zwingt.

## [0.6.97] - 2026-03-30

### Fixed

- **Dashboard Verbundene Geräte (ESP-NOW)**: Fehler behoben, bei dem die Nachbargeräte aus dem Dashboard verschwunden sind. Grund war, dass der konfigurierbare `sync_interval_config` (z. B. 3 Stunden) dafür gesorgt hat, dass Geräte in bestimmten Modi (z. B. Durchlüften oder Aus) nicht mehr regelmäßig gesendet haben und deshalb nach dem internen 5-Minuten-Timeout fälschlicherweise als "Offline" markiert und gelöscht wurden. Es wurde nun ein konstanter UI-Heartbeat (alle 60 Sekunden) implementiert.
- **WLAN Kanal-Hopping & I2C Aussetzer**: Ist die WLAN-Verbindung zum Router abgerissen, hat das Gerät intensiv das komplette 2.4GHz Band gescannt. Dies hat den Single-Core SoC überlastet, die I2C-Sensorkommunikation (SCD41) abreißen lassen und parallel den ESP-NOW Funkverkehr zu den anderen Räumen blockiert. Durch `fast_connect: true` fokussiert sich das Gerät nun stabil auf den konfigurierten Kanal.
- **Webserver-Crash & Tote Sockets (Error 23)**: Ein Router-Neustart führte dazu, dass im Hintergrund Web-Browser (SSE / EventSource) "unsichtbar" die Verbindung verloren haben. Der ESP-IDF Webserver lief mit maximal 10 Sockets durch Fehler 23 (`httpd_accept_conn: error in accept (23) ENFILE`) über. Durch das Erhöhen auf `CONFIG_LWIP_MAX_SOCKETS: 16` gibt es nun den essenziellen Pufferraum.
- **Kompletter Auto-Recovery nach Router-Ausfall**: Bleibt der Router / das WLAN für mehr als 5 Minuten verschwunden, macht das Gerät nun automatisch einen sauberen Neustart (`reboot_timeout: 5min`). Das entfernt zuverlässig gestrandete Zombie-Sockets und startet den System-Bus fehlerfrei neu durch, um sich nahtlos zurück ins Netzwerk zu integrieren.

## [0.6.96] - 2026-03-30

- (Interne Anpassungen)

## [0.6.95] - 2026-03-30

- (Interne Anpassungen)

## [0.6.94] - 2026-03-30

### Fixed

- **Aggressives Master-Override (ESP-NOW)**: Der "Master Device Authority Enforcer" in `network_sync.h` wurde entfernt. Dieser überschrieb zuvor fehlerhaft die gesamte Gruppe, wenn ein "Master"-Gerät neu startete und sein Recovery-Paket mit alten Konfigurationseinstellungen flashte. Geräte übernehmen nun Modus-Zustände aus dem Netzwerk nur noch bei dedizierten Sync-Events, echten State-Änderungen oder Status-Requests.
- **Boot-Loop und Light Sleep Wakeup**: Beim Aufwecken aus dem energiersparenden "Aus"-Zustand (Hardware-Button) flutet das Gerät das ESP-NOW-Netzwerk nicht mehr sofort mit seinem alten, lokal gespeicherten Zustand. Es fährt stattdessen die Lüfter lokal hoch, stummgeschaltet (`pending_broadcast = false`), und wartet auf den `MSG_STATUS_RESPONSE` des Master-Geräts, um sich nahtlos in die Gruppe einzufügen.
- **WiFi Connect Discovery**: Die Recovery-Erkennung (`request_peer_status`) triggert nun intelligent bei **jedem** erfolgreichen WLAN-Reconnect und nicht nur einmalig beim Hardware-Boot (wie bisheriger `static done` Guard).

### Changed

- **Web-Dashboard Sicherheit (XSS)**: Einführung strikter HTML-Sanitisierung (`sanitizeHTML`) und Umstellung von `innerHTML`/`innerText` Zuweisungen auf saubere Typkonvertierungen im Web-Dashboard (`dashboard_html.h`), um serverseitige XSS-Angriffsvektoren über den `/state` Endpoint sicher auszuschließen.
- **Backend-Whitelist Validierung**: Der lokale `/set` Endpoint in `wrg_dashboard.cpp` schützt die REST-Schnittstelle nun mit einem Whitelist-Filter (`std::unordered_set`) und verhindert die Verarbeitung von manipulierten GET-Parametern.
- **C++ Bounds Checking & Memory Safety**: Die `calculate_ramp_up` und `calculate_ramp_down` Funktionen in der Lüftungslogik erhielten saubere In-/Out-Bounding Checks sowie `memset` Zero-Init für das `VentilationPacket` Struktur-Objekt, um potentielle Integer-Overflows oder Memory-Padding Leaks abzufangen.

## [0.6.79] - 2026-03-29

### Refactored

- **C++ Modularisierung**: Die große Datei `automation_helpers.h` (~1750 Zeilen) wurde drastisch aufgeräumt und fachlich in kleinere, gekapselte Module im neuen Ordner `components/helpers/` unterteilt (z. B. `fan_control.h`, `auto_mode.h`, `network_sync.h`, `led_feedback.h`).
- **Abhängigkeiten optimiert**: `automation_helpers.h` fungiert nun als sauberer *Umbrella-Header*, wodurch keine YAML-Änderungen an den Lambdas erforderlich sind. Zirkuläre Abhängigkeiten wurden durch automatisch generierte *Forward Declarations* in `globals.h` behoben.

## [0.6.74] - 2026-03-29

### Added

- **LED-Helligkeit Synchronisierung**: Unterstützung für die raumweite Synchronisierung der "Maximalen LED Helligkeit". Änderungen an einem Gerät werden nun sofort via ESP-NOW an alle Peer-Geräte übertragen.
- **Protokoll-Update (v5)**: Erhöhung der `PROTOCOL_VERSION` auf 5 zur Unterstützung der Helligkeits-Synchronisierung. (Erfordert Neu-Flashen aller Geräte).

### Fixed

- **Lüfterstufen-Limit (Automatik)**: Implementierung einer strikten Bedarfs-Begrenzung (PID Clamping) und Hardware-Clamping (Stufe 10), um ein Überschreiten der konfigurierten "Max-Lüfterstufe" bei extremen CO2-Werten zu verhindern.
- **Log-Spam Reduzierung**: Reduzierung der "Hardware Refresh" und "Ramping speed" Log-Frequenz auf 1s-Intervalle. Kritische Zustandsänderungen (z. B. Richtungswechsel) werden weiterhin sofort geloggt.

## [0.6.70] - 2026-03-28

### Fixed

- **C++ Kompilierfehler**: Behebung eines Typs-Konflikts in `automation_helpers.h`. Die Variable `fan_intensity_level` wurde auf `RestoringGlobalsComponent<int>` umgestellt, um mit der YAML-Einstellung `restore_value: true` übereinzustimmen.
- **Filter-Laufzeit Logik**: Sicherstellung der Funktionsfähigkeit der Filter-Wartungsanzeige durch Verschiebung der SNTP-Zeitsynchronisation (`sntp_time`) in das Basis-Paket `packages/esp32c6_common.yaml`.

### Removed

- **Diagnose-Display**: Vollständige Entfernung des optionalen OLED-Pakets `display_diagnostics.yaml` sowie aller zugehörigen Code-Referenzen und Dokumentationseinträge.

## [0.6.67] - 2026-03-27

### Changed

- **Internationalisierung**: Übersetzung aller Kommentare und UI-Texte (Namen, Optionen) in allen Paket-Dateien (`packages/*.yaml`) von Deutsch nach Englisch zur besseren Wartbarkeit.
- **System**: Erhöhung der Projektversion auf 0.6.67.

## [0.6.66] - 2026-03-27

### Changed

- **Modularisierung**: Weitere Auslagerung von Sensor-Komponenten in dedizierte Pakete.
  - Neuerstellung von `packages/sensor_LD2450.yaml` (Radar-Präsenzerkennung).
  - Umbenennung von `packages/BME680.yaml` in `packages/sensor_BME680.yaml` zur Vereinheitlichung.
  - Bereinigung der `packages/sensors_climate.yaml` (Entfernung von Radar-Entitäten).
  - Update der Hauptkonfiguration `ventosync.yaml` mit den neuen Pfaden.

## [0.6.65] - 2026-03-27

### Changed

- **OLED Diagnostics Display**: Umfassende Überarbeitung der UI für bessere Ablesbarkeit.
  - Erhöhung der Schriftgrößen (Small: 12pt, Medium: 16pt, Large: 22pt).
  - Neue dedizierte Seite für **BME680 IAQ/eCO2**, inklusive Trend-Anzeige und Sensor-Status.
  - Optimierung der **Wärmetauscher-Seite** zur Anzeige der neuen, stabilisierten WRG-Effizienz.
  - Layout-Anpassungen für klarere Datenvisualisierung auf dem SH1106 Display.

## [0.6.64] - 2026-03-27

### Added

- **BME680 Standalone Package**: Vollständige Modularisierung der BME680-Logik in `packages/BME680.yaml` zur besseren Wartbarkeit.
- **Advanced IAQ & eCO2 Logic**: Implementierung einer selbstlernenden Gas-Baseline mit **NVS-Speicherung** (überlebt Reboots) und einem präzisen eCO2-Modell (400–5000 ppm).
- **Erweiterte Umwelt-Sensorik**: Neue Berechnungen für Taupunkt, absolute Luftfeuchtigkeit und höhenkorrigierten Luftdruck (250m).
- **IAQ Trend- & Status-Analyse**: Echtzeit-Tracking der Luftqualitätsänderung (ppm/min) und Überwachung der 48-stündigen Burn-in Phase mit Statusanzeige.
- **Diagnose-Tools**: Neuer Reset-Button zum manuellen Zurücksetzen der gelernten BME680-Baseline.

### Fixed

- **Wärmerückgewinnung Effizienz**: Grundlegende Korrektur der WRG-Berechnung. Die Effizienz wird nun ausschließlich in der stabilen **Zuluft-Phase** (Intake) ermittelt, inklusive einer 30-sekündigen thermischen Stabilisierungszeit nach jedem Richtungswechsel.
- **Präzisions-Upgrade**: Die Raumtemperatur für die WRG-Berechnung wird nun mit Priorität vom **SCD41** oder **BME680** bezogen, um Verfälschungen durch Eigenwärme (BMP390) zu minimieren.

### Changed

- **Plattform-Migration & Performance**: Umstellung von `bme68x_bsec2` auf die Standard `bme680` Plattform. Dies führt zu einer massiven Reduzierung der Kompilierungszeit durch Entfernung der proprietären Bosch BSEC2-Bibliothek.
- **Transparente Fallback-Logik**: `effective_co2` nutzt nun das verbesserte eCO2-Modell des BME680 als redundanten Indikator zum SCD41.

### Removed

- **BSEC2-Abhängigkeiten**: Vollständige Entfernung aller BSEC-spezifischen Komponenten und Hub-Konfigurationen zur Systemverschlankung.

## [0.6.60] - 2026-03-27

### Added

- **Gruppenweite UI-Synchronisierung**: Wenn ein Gerät in einer Lüftungsgruppe den Modus oder die Intensität ändert (via Taster, Dashboard oder Home Assistant), wachen nun automatisch die Displays (LEDs) aller Peer-Geräte im Raum auf.
  - Aktiviert `ui_active` für 30 Sekunden auf allen synchronisierten Geräten.
  - Sorgt für unmittelbares visuelles Feedback im gesamten Raum, auch wenn die Teilnehmer vorher gedimmt waren.
- **Umfassende Roadmap-Erweiterung**: Integration zahlreicher Profi-Features in die Planung (inspiriert von Ambientika Smart):
  - Außer-Haus-Modus (Schimmelschutz via Sicherheits-Entfeuchtung).
  - Überwachungs-Modus (Sensor-Only ohne Sleep).
  - Frostschutz-Automatik für den Wärmetauscher.
  - Zeitgesteuerter Einrichtbetrieb (Manueller Timer).
  - Autarker Wochenzeitplan (direkt auf dem ESP32).

### Fixed

- **ESP-NOW Hybrid-Synchronisation**: Optimierung der Sende-Logik für Statusänderungen. Kritische Änderungen (Modus/Stufe) werden nun sofort via Broadcast (für maximale Robustheit) und zusätzlich via Unicast (für Zuverlässigkeit) verteilt.
- **Boot-Initialisierungs-Race-Condition**: Behebung eines Problems, bei dem Geräte-IDs beim Start fälschlicherweise als "0" initialisiert wurden, bevor die NVS-Wiederherstellung abgeschlossen war.
  - `on_boot` Priorität auf `-100.0` (DATA) gesenkt.
  - 2s Sicherheits-Delay vor der ersten Konfigurations-Synchronisation hinzugefügt.
  - Zyklischer Integrity-Check (10s) erkennt und korrigiert unvollständige Initialisierungen automatisch.

### Changed

- **Versionierung**: Projektversion auf 0.6.60 angehoben.

## [0.6.50] - 2026-03-26

### Fixed

- **Kritische ESP-NOW Synchronisation**: Grundlegender Fix der `send()` API (direkte Nutzung von Pointer und Größe statt `std::vector`-Objekt), was die Kommunikation und Status-Synchronisation zwischen den Geräten wiederhergestellt hat.
- **ESP-NOW Protokoll-Sicherheit (K2)**: Einführung eines `protocol_version` Feldes im `VentilationPacket` und Anhebung auf **Protokoll-Version 4**. Dies verhindert Speicher-Korruption bei inkompatiblem Firmware-Mischbetrieb während Rollouts.
- **ESP-NOW Loop-Prävention (K1/W6)**: Unterbindung einer potentiellen Endlosschleife (Ping-Pong-Effekt) beim Konfigurations-Sync durch gezielte Guards in `evaluate_auto_mode()`.
- **Systemstabilität nach 49,7 Tagen (W3)**: Behebung eines Fehlers bei der Peer-Timeout-Erkennung nach einem `millis()` Overflows durch Einführung eines dedizierten `has_peer_pid_demand` Flags.
- **Summer-Cooling Hysterese**: Implementierung eines 1.5°C/0.5°C Totbands, um hektisches Umschalten (Flapping) zwischen WRG und Sommer-Kühlung an der Temperaturschwelle zu verhindern.
- **Verbesserte Fehlerbehandlung**: Korrektur von Format-Strings (%lld -> %d), Namespace-Zuweisungen (`esphome::HardwareState`) und Hinzufügen von Cast-Guards zur Vermeidung von Undefined Behaviour beim Paketempfang.
- **Power-Off Logik**: Fix eines Fehlers, bei dem das System nach Power-Down via Long-Click nicht vollständig in den "Aus"-Zustand wechselte.

### Changed

- **C++17 Modernisierung**: Umstellung mutabler statischer Variablen auf `inline` zur Gewährleistung der Linkage-Sicherheit in einer Single-Translation-Unit.
- **Architektur & Modulardesign**: Einführung von `extern` Deklarationen in `automation_helpers.h`, was eine sauberere Trennung von generiertem Code und Logik ermöglicht.
- **NTC Filter-Diagnose (W1)**: Neue Warnung im Log, falls die gewählte Zyklusdauer physikalisch zu kurz für eine stabile NTC-Messung ist.
- **Refactoring Discovery**: Umbenennung von `load_peers_from_flash()` in `load_peers_from_runtime_cache()`, um das tatsächliche Verhalten (flüchtige Speicherung) korrekt im Code zu dokumentieren.
- **YAML Performance**: Unnötige String-Kopien (via `c_str()`) in UI-Actions entfernt.

## [0.6.37] - 2026-03-26

### Added

- **Dynamische ESP-NOW Discovery**: Umstellung von statischem Broadcast auf ein intelligentes Peer-to-Peer Discovery-System. Geräte finden sich nun beim Booten oder bei Raumwechseln automatisch über einen Discovery-Handshake (`ROOM_DISC` / `ROOM_CONF`).
- **NVS-basierte Peer-Persistenz**: Entdeckte Peers werden dauerhaft im Flash-Speicher gespeichert, was einen sofortigen Verbindungsaufbau nach einem Neustart ermöglicht.
- **Effiziente Unicast-Synchronisation**: Nach der initialen Kopplung erfolgt der gesamte Datenaustausch (PID-Demand, Status-Sync) per gezieltem Unicast statt Broadcast. Dies reduziert den Netzwerk-Overhead massiv.
- **Diagnose-Entität "ESP-NOW Peers"**: Neuer Text-Sensor in Home Assistant zur Echtzeit-Anzeige aller aktuell verbundenen MAC-Adressen der Lüftungsgruppe.
- **Sensor-Sichtbarkeit in HA**: Einführung eines `delta: 0.1` Filters für RAW-Temperatursensoren, um sicherzustellen, dass Werte unmittelbar in Home Assistant veröffentlicht werden.

### Fixed

- **Wiederherstellung NTC-Filter**: Die versehentlich entfernte Funktion `filter_ntc_stable` wurde wiederhergestellt, wodurch die primären Temperatursensoren wieder zuverlässige Werte liefern (statt "unknown").
- **ESPHome Kompilierfehler**: Korrektur von Typ-Konflikten in `automation_helpers.h` (Nutzung der statischen Variablen aus `main.cpp` statt fehlerhafter `extern` Deklarationen).
- **YAML Validierung**: Behebung von Fehlern bei den Global-Variablen (Umbenennung `max_length` -> `max_restore_data_length` und Korrektur auf den Maximalwert 254).

## [0.6.14] - 2026-03-22

### Added

- **GitHub Actions CI**: Offizielle `esphome/build-action` als `.github/workflows/build.yaml` hinterlegt, um die Firmware-Kompilierung bei jedem Git Push automatisch zu prüfen.
- **Echte VentoMaxx V-Kennlinie (Stopp-Modus)**: Der Lüfter wird nun exakt nach Oszilloskop-Messungen der Original-Steuerung angesteuert (50% = Stopp, V-Kurve für Richtungswechsel).
- **Text-Sensor "Aktuelle Luftrichtung"**: Neue Entität in HA und Dashboard zur Anzeige der Strömungsrichtung ("Zuluft (Rein)", "Abluft (Raus)", "Stillstand").
- **Virtuelle Drehzahlberechnung (Fallback)**: Automatische Berechnung der RPM (4200 RPM @ 100%), falls kein physisches Tacho-Signal (4-Pin) erkannt wird. Berücksichtigt weiche Anlauf-/Auslauframpen und zeigt die Luftrichtung (Abluft = negative Werte) an.
- **Dynamische Präsenz-Kompensation (Manuelle Modi)**: Der Radar-Sensor wirkt nun als flexibler Boost/Dämpfer (+/- Stufen) in den Modi WRG, Durchlüften und Stoßlüftung.
- **Power-Button Toggle-Funktion**: Ein kurzes Drücken des Power-Buttons wechselt nun zwischen Ein- und Ausschalten (vorher nur Einschalten möglich).
- **Light Sleep & Hardware-Energiesparen**: Automatische Abschaltung von WLAN und PCA9685 LED-Treiber im Modus "Aus" zur signifikanten Reduzierung des Stromverbrauchs (Light Sleep Modus).

### Changed

- **Dashboard UI (Lokales Gerät)**: Das eigene Gerät wird in der ESP-NOW Peer-Liste des Dashboards ab sofort permanent oben links, grau abgesetzt und als "(lokales Gerät)" markiert dargestellt.
- **Dokumentation Stromverbrauch**: Die `Readme.md` wurde mit echten gemessenen Leistungsdaten aktualisiert (Stufe 1: ~2,8W, Stufe 5: ~3,5W, Stufe 10: ~5,5W inkl. gesamter Sensorik).
- **Dashboard-Optimierung**: Veralteter "Test Speed Slider" entfernt und durch die dynamische Anzeige der Luftrichtung ersetzt.
- **PWM-Logik-Invertierung**: MOSFET-Ansteuerung in `hardware_io.yaml` auf `inverted: true` gesetzt, um konsistente Spannungspegel zu gewährleisten.
- **Radar-Logik Refactoring**: Präsenz-Kompensation aus dem Automatik-Modus entfernt (dort nun rein PID-basiert für CO2/Feuchte) und stattdessen als dynamischen Boost in manuelle Modi integriert.
- **Reaktionszeit-Optimierung**: Automatik- und Lüfter-Intervalle von 60s auf **10s** verkürzt für unmittelbarere Reaktion auf Präsenz und Sommer/Winter-Umschaltung.
- **Bereinigung Automatisierungs-Logik**: Veraltete und konkurrierende CO2-Prüfintervalle (`apply_co2_auto_control`) vollständig entfernt.

- **Software-gesteuertes Fan Ramping (WRG)**: Einführung einer 5-sekündigen sanften Anlauf- und Auslauframpe bei Richtungswechseln im WRG- und Stoßlüftungs-Modus. Dies schont die Hardware und reduziert Geräusche während der Umschaltphasen. Die Intensitäts-LEDs bleiben dabei entkoppelt auf dem Zielwert.
- **Optimierte LED-Logik & Power-Dimming**:
  - Die **Power-LED** dimmt bei Inaktivität (nach 60s) nun auf 20% Helligkeit herunter, anstatt vollständig zu löschen, um den Betriebszustand dezent anzuzeigen.
  - Fehler im **Boot-Selbsttest** behoben (3s LED-Lauflicht funktioniert nun zuverlässig).
  - Modus-LEDs reagieren nun unmittelbar auf Änderungen über das Home Assistant Web-Interface.
- **Dokumentations-Restrukturierung (`Readme.md`)**: "Implementierte Erweiterungen"-Sektion aufgelöst und alle Features (ESP-NOW Dashboard, Adaptive Automatik, Radar, Feuchte-Management) thematisch fließend in die jeweiligen Hauptkapitel integriert für eine logischere Leserführung.
- **Bedienkonzept & Stoßlüftung**: Dokumentation der Stoßlüftung korrigiert (Lüfter läuft auf der aktuell eingestellten manuellen Stufe, nicht zwingend auf 100%). Modus-Zyklus-Reihenfolge in der Readme exakt an das physische Taster-Verhalten (Automatik → WRG → Durchlüften → Stoßlüftung → Aus) angeglichen.
- **Feuchte-Management HA Setup**: Die detaillierte Anleitung zur Bereitstellung des externen `sensor.outdoor_humidity` für das Feuchte-Management in ein separates Dokument (`documentation/Feuchte-Management-HA-Sensor.md`) ausgelagert.
- **VentoMaxx 3-Pin Lüfter**: Hinweise zum fehlenden Tacho-Signal bei originalen VentoMaxx EBM-PAPST Lüftern in der `Readme.md` und `documentation/Anleitung-Fan-Circuit.md` präzisiert.
- **Sensor-Lock im manuellen Betrieb**: `apply_co2_auto_control` in `automation_helpers.h` ist nun durch `auto_mode_active->value()` flankiert. Sensordaten und PID-Regler verändern die PWM-Leistung nur noch im bestätigten "Smart-Automatik" Modus und funken manuellen Modi (WRG, Querlüftung, Stoßlüftung) nicht mehr dazwischen.
- **Modern Web-Dashboard (Tailwind CSS) & UX**: Vollständige Neugestaltung des asynchronen Web-Dashboards (`wrg_dashboard`) mit Tailwind CSS. Modernes Dark-Mode Design, voll-responsives Layout und verbesserte Performance durch optimiertes CSS-Delivery via CDN.
- **Dashboard Sektion: Grundeinstellungen**: Integration einer neuen Sektion zur Anzeige von Geräte-ID, Floor ID, Room ID und Geräte-Phase (A/B) direkt im Dashboard für eine einfachere Vor-Ort-Identifikation und Konfiguration.
- **C++ Automatik Optimierungen & Thread Safety (`wrg_dashboard.cpp`)**: Einführung von `std::mutex` und `std::lock_guard` für ein 100% exception-sicheres Queueing von Web-API Actions. Komplettes Neuschreiben der `loop()` und internen JSON Parsing-Logik mit DRY C++ Lambdas. Strikte "const correctness" (`const std::string&`) angewendet und ungenutzte Cache-Referenzen (`DashboardSnapshot`) für minimalen RAM-Footprint entfernt.
- **C++ Code-Style & Best Practices**: Umfangreiches Refactoring der Logik in `automation_helpers.h`. Konstanten (`const`), C++ STL-Algorithmen (`std::max`, `std::clamp`) und C++17 Bindings ersetzen alte Magic-Numbers und C-Macros.
- **Dynamische Zyklusdauer**: Der statische UI-Slider für die `Zyklusdauer` wurde vollständig entfernt. Das System berechnet die Zyklusdauer im C++-Code nun dynamisch basierend auf der Lüfterintensität (linear skalierend von 70s bei Stufe 1 bis zu rasanten 50s bei Stufe 10) in `update_fan_logic()`.
- **Dynamische NTC-Temperatur-Stabilisierung (`filter_ntc_stable`)**:
  - Statischer Wartezeitraum für thermische Trägheit der NTCs wurde nach dem Richtungswechsel skalierend gestaltet: Wartet dynamisch **60 % des Zyklus (z. B. 30s bei Stufe 10)** ab.
  - Das `delta: 0.2` Flag in der YAML Konfiguration blockierte stabile konstante Temperaturen vom Weiterleiten und verklemmte das Window: **Filter wurde entfernt**, das fortlaufend gleitende Sensor-Zeitfenster wächst nun im C++ dynamisch mit.
- **Zusammengefasste Radar Anwesenheits-Kompensation (-5 bis +5)**:
  - Drei getrennte Variablen für das Anwesenheitsverhalten zusammengelegt zu einem einzigen gleitenden Range-Slider (`auto_presence_slider` von -5 bis +5) für Home Assistant.
  - `VentilationPacket` Struktur aktualisiert: `int8_t auto_presence_val` ersetzt die drei Vorgängervariablen. **ESP-NOW Protokoll-Version auf v3 angehoben.** (Erfordert Neu-Flashen aller Raumnodes).
- **Einheitliche Min/Max Parameter (`automatik_min_fan_level`)**: Zuvor fälschlicherweise auf CO2-Auto begrenzte Bezeichner wurden generisch umbenannt (`co2_min_fan_level` -> `automatik_min_fan_level`), da sie gleichermaßen die Begrenzungslinien des Feuchtigkeitsreglers darstellen.

### Added

- **ESP-NOW Peer Visualisierung auf dem Dashboard**: Anzeige der verbundenen ESP-NOW Geräte der Lüftungsgruppe im lokalen Web-Dashboard (`/ui`). Zeigt dynamisch Node-ID, Modus, Phase (Zuluft/Abluft), Lüfterstufe und Temperaturen für alle aktiven Peers in Echtzeit an.
- **Lokales Web-Dashboard URL (`/ui`)**: Das benutzerdefinierte Dashboard (`wrg_dashboard`) wurde von `/` auf `/ui` verschoben, um Konflikte mit dem Standard-ESPHome-UI (`web_server`) zu verhindern.
- **Lokales Web-Dashboard (`wrg_dashboard`)**: Neues Feature für den Zugriff auf alle Sensorwerte, Statusinformationen und Einstellungen (Lüfterstufe, Modus, CO2-Grenzwerte) direkt über einen integrierten, asynchronen Webserver auf dem ESP32. Die responsive Weboberfläche bietet animierte Kacheln, Echtzeit-Updates und interaktive Graphen – völlig unabhängig von Cloud-Diensten oder zwingendem Home Assistant Einsatz.
- **Entitäten-Dokumentation**: Neues Referenz-Dokument `documentation/Entities_Documentation.md` mit einer vollständigen Übersicht und thematischen Gruppierung aller bereitgestellten Home Assistant Entitäten inklusive technischer IDs hinzugefügt.

- **ebm-papst VarioPro: Korrektes Single-PWM-Mapping** (`set_fan_logic()` in `automation_helpers.h`):
  - Der Lüfter 4412 F/2 GLL nutzt **ein einzelnes PWM-Signal** für Drehzahl und Richtung: `50 % = Stopp`, `< 50 % = Richtung A (Abluft)`, `> 50 % = Richtung B (Zuluft)`.
  - Vorher wurde 0–100 % direkt ausgegeben (Lüfter drehte immer in Richtung B, kein Stopp möglich).
  - Neu: `direction 0 → pwm = 0.5 - (speed × 0.5)`, `direction 1 → pwm = 0.5 + (speed × 0.5)`.
  - Soft-Stop-Zone: Unterhalb von 5 % Drehzahl wird immer exakt 50 % PWM ausgegeben (sicheres Stoppen ohne Kriechen).
- **Mindestdrehzahl Stufe 1 (10 %)** (`update_fan_logic()` in `automation_helpers.h`):
  - Das alte lineare Mapping `(intensity - 1) / 9` lieferte für Stufe 1 `speed = 0.0`, was in der Soft-Stop-Zone lag und den Lüfter stoppte.
  - Neu: `speed = 0.10 + ((intensity - 1) / 9) × 0.90` — Stufe 1 entspricht nun 10 % Drehzahl, Stufe 10 = 100 %.
- **Richtungssteuerung dynamisch** (`update_fan_logic()`): Richtung wird jetzt aus dem `fan_direction`-Switch gelesen (vorher hardcoded `direction = 0`).
- **Smart-Automatik als Standard-Startmodus**: Der intelligente Automatik-Modus (Modus-Index 3) ist jetzt der Standard-Startmodus beim ersten Start oder nach Factory Reset.
  - `current_mode_index` Default geändert: `0` (WRG) → `3` (Automatik).
  - `co2_auto_enabled` Default geändert: `false` → `true` (CO2-Regelung standardmäßig aktiv).
  - Alle Smart-Features (CO2-PID, Feuchte-PID, Radar-Anwesenheit, Sommer-Kühlung) sind damit out-of-the-box aktiv.
- **LED_WRG Puls-Effekt für Automatik-Modus**: Im Smart-Automatik Modus pulsiert `LED_WRG` (links) langsam (2s Zyklus, 15%-100%), um sich optisch vom manuellen Wärmerückgewinnung-Modus (Dauerleuchten) zu unterscheiden.
  - Neuer ESPHome Effekt `"Automatik Pulse"` auf `status_led_mode_wrg` in `ui_controls.yaml` definiert.
  - `update_leds_logic()` in `automation_helpers.h` prüft `auto_mode_active` und setzt den Effekt entsprechend.
- **Erweiterte Power-Button Logik (Haltedauer)**: Der physische Power-Button reagiert nun unterschiedlich basierend auf der Druckdauer (native ESPHome `on_click` Längenmessung):
  - *Kurzer Druck (0.05s - 4.9s)*: Schaltet das System EIN (falls es aus war).
  - *Langer Druck (5.0s - 9.9s)*: Schaltet das System AUS (Lüfter und PWM-Signale werden gestoppt).
  - *Sehr langer Druck (ab 10.0s)*: Schaltet das System AUS und löst einen Neustart (Reboot) des ESP32 aus.
- **30s LED Auto-Dimming**: Alle LEDs (Modus, Intensität, Power, Master) werden 30 Sekunden nach dem letzten Tastendruck sanft auf 0% gedimmt, um ein störendes Dauerleuchten zu vermeiden.
  - Das Drücken eines beliebigen Buttons am Bedienfeld weckt die UI auf und startet den Timer neu.
  - *Ausnahme:* Die Master-LED dimmt nicht herunter, wenn sie durch einen Fehlerzustand (wie Verbindungsverlust) blinkt.
- **HLK-LD2450 Radar-Anwesenheitserkennung**: Integration des mmWave-Radarsensors über UART (TX: GPIO16, RX: GPIO17, 256000 Baud).
  - Sensoren in Home Assistant: Radar Moving Target, Radar Presence, Radar Still Target, Radar Total Target Count.
  - `has_state()` Safety-Guard: System funktioniert fehlerfrei auch ohne angeschlossenen Radar-Sensor.
  - Bedarfsgesteuerte Lüftungsanpassung bei erkannter Anwesenheit mit 4 konfigurierbaren Profilen.
- **Radar Anwesenheits-Profile**: Dropdown `Anwesenheitsverhalten` in Home Assistant mit 4 Optionen:
  - *Keine Anpassung* (Default) — kein Einfluss auf Lüfterleistung.
  - *Intensiv (z. B. für Büro)* — Lüfterstufe +3 bei Anwesenheit.
  - *Normal (z. B. für Wohnraum)* — Lüfterstufe +1 bei Anwesenheit.
  - *Gering (z. B. für Schlafzimmer)* — Lüfterstufe -1 bei Anwesenheit.
- **Master LED Fehleranzeige**: `status_led_master` blinkt via Strobe-Effekt (500ms on/off) bei:
  - WiFi-Verbindungsverlust (via `esphome::wifi::global_wifi_component->is_connected()`).
  - Keine ESP-NOW Nachrichten von Peer-Geräten innerhalb von 5 Minuten (`last_peer_pid_demand_time`).
  - LED schaltet sich bei normalem Betrieb automatisch ab.
  - `check_master_led_error()` Inline-Funktion in `automation_helpers.h`, aufgerufen alle 5 Sekunden.
- **Prädiktiver Filterwechsel-Alarm**: Automatisches Wartungs-Management für rechtzeitige Filterwechsel.
  - Persistentes Tracking der Lüfter-Betriebsstunden (`filter_operating_hours`, `restore_value`) und Kalenderzeit seit letztem Wechsel (`filter_last_change_ts`).
  - Alarm-Bedingungen: Betriebsstunden > 8760h (365 Tage) ODER Kalenderzeit > 3 Jahre (94608000s).
  - `binary_sensor.filterwechsel_alarm` (device_class: problem) — wird `ON` bei Filterwechselbedarf.
  - `sensor.filter_betriebstage` — zeigt Laufzeit in Tagen seit letztem Filterwechsel.
  - `button.filter_gewechselt_reset` — setzt nach Filterwechsel alle Zähler zurück.
  - 60s Tracking-Intervall in `logic_automation.yaml` (zählt nur bei aktivem Lüfter).
  - HA Automation-Beispiel für Push-Benachrichtigungen in `Readme.md` dokumentiert.
- **OLED Diagnose-Display** (`display_diagnostics.yaml`): Integration eines SH1106 1.3" OLED (128x64, I²C 0x3C) mit 3 automatisch wechselnden Diagnoseseiten (alle 5s):
  - *System Info*: Aktueller Betriebsmodus und Lüfterstufe (1-10).
  - *Klima Daten*: Innen-/Außentemperatur (NTC) und CO2-Wert (ppm, SCD41) — mit `isnan`/`has_state()` Guards für fehlende Sensoren.
  - *Netzwerk*: IP-Adresse, WiFi-Signalstärke (dBm) und Uptime (Tage).
  - Google Fonts (Roboto) in 3 Größen (10/14/20px) für optimale Lesbarkeit.
- **Globale Konfigurations-Synchronisation via ESP-NOW**: Alle in Home Assistant (oder über das Panel) vorgenommenen Einstellungen (CO2 Automatik, Lüfter Min/Max-Level, CO2/Feuchte/Präsenz-Grenzwerte, Timer, Zykluszeiten) werden nun automatisch und nahtlos über das ESP-NOW Netzwerk an die gesamte Lüftungsgruppe übertragen.
  - Verhindert asynchrones Verhalten von Geräten im selben Raum. Wird ein Timer oder ein Grenzwert auf Gerät A geändert, übernimmt Gerät B diesen sofort.
  - Sende-Optimierung: Konfigurationen werden nur bei tatsächlicher Änderung übermittelt.
- **Stufenlose PID-Regelung (Lautlos)**: Der Lüfter wird nun über interne PID-Regler (`pid_co2` / `pid_humidity`) komplett stufenlos und extrem präzise (`0.0 - 1.0` Duty Cycle) gesteuert.
  - Verhindert jegliche hörbaren Drehzahlsprünge beim Hoch-/Runterregeln (Ablösung der alten starren 10-Stufen-Logik).
  - CO2 und Humbidity Limits nutzen Deadbands, um Mikro-Schwankungen zu ignorieren.
- **Globale PID-Synchronisation via ESP-NOW**: Der errechnete Leistungsbedarf (PID Demand) wird sekündlich über das kabellose ESP-NOW Netzwerk mit allen Geräten der Raumgruppe geteilt.
  - Verhindert, dass Lüfter im selben Raum "gegeneinander" kämpfen (z. B. ein Lüfter misst viel CO2 am Bett, der andere am offenen Flur wenig). Beide fahren nun absolut synchron und harmonisch auf identischer Maximalstufe hoch.
  - Hinweis: Durch die Erweiterung der `VentilationPacket`-Größe müssen alle Geräte der Lüftungsgruppe zeitgleich geflasht werden!
- **Adaptive CO2-Regelung**: Automatische Lüfteranpassung basierend auf SCD41 CO2-Werten (ppm).
  - 6-stufige Schwellwerte nach DIN EN 13779 / Umweltbundesamt (600/800/1000/1200/1400 ppm).
  - 100 ppm Hysterese gegen Pendelverhalten.
  - Konfigurierbarer Min-Level (Feuchteschutz / DIN 1946-6) — Standard: 2.
  - Konfigurierbarer Max-Level (Noise Control) — Standard: 7.
  - Nur aktiv wenn SCD41 angeschlossen (`isnan` Guard).
  - `VentilationLogic::get_co2_fan_level()` / `get_co2_classification()` (pure C++, unit-testbar).
  - `CO2 Automatik` Switch + `CO2 Min/Max Lüfterstufe` Slider + `CO2 Bewertung` Text-Sensor in Home Assistant.
  - 30s Regelintervall via `interval` Automation.
  - Dokumentation: `documentation/CO2-Automatik.md`.
  - **Unit Tests**: CO2-Logic Test Cases (`test_co2_logic`) hinzugefügt (Klassifikation, Schwellwerte, Hysterese, Min/Max-Clamping).
- **Sommer-Kühlfunktion (Querlüftung) via ESP-NOW**:
  - Erweiterung der "Smart-Automatik" um eine bedarfsgesteuerte passiv-kühlende Querlüftung an Sommermonaten.
  - Dezentrales Thermometer-Netzwerk: Die echten physikalischen Temperaturdaten der NTC-Sensoren (`temp_zuluft`/`temp_abluft`) werden ausgelesen, wenn die Lüfter im Querlüften einen konstanten Luftstrom haben.
  - Das `VentilationPacket` verteilt die präzisen Innen- und Außentemperaturen im Sekundentakt an die gesamte Lüftungsgruppe via ESP-NOW.
  - Automatisches Rückschalt-Sicherheitsnetz: Die Automatik erkennt gruppenweit sofort einen Temperaturanstieg der Außenluft und schaltet nahtlos alle Lüfter in den effizienten `Eco Recovery` (WRG) Modus zurück.
- **NTC Temperatursensoren (Analog)**:
  - Integration von NTC-Sensoren via ADC (GPIO4 am Slave / GPIO0/1 am Master).
  - Optimiertes Sampling: 1000ms Intervall mit Median- (Window 5) und Delta-Filter (0.2°C) für stabile Messwerte.
  - C++ `filter_ntc_stable` Logik: Pausiert nach jedem Richtungswechsel für 45s (thermal adaptation) und sendet Messwerte erst bei <= 0.3°C Schwankung über 30s Window an Home Assistant, um springende Werte zu verhindern.
  - Korrekte `UPSTREAM`/`DOWNSTREAM` Konfiguration je nach Hardware-Setup.
  - Deprecation Fix: `attenuation` von 11db auf 12db aktualisiert.
- **AI-Lüftungssteuerung (Konzept)**:
  - Initiales Konzeptdokument (`documentation/KI-gestützte-Lüftungssteuerung.md`) erstellt.
  - Ansätze für lokale Datenaufzeichnung, externe Wetterdaten und proaktive Regelung (Sommer-Hitzeschutz, Entfeuchtung).

### Changed

- **Entitäten Harmonisierung & Umbenennung**: Diverse Entitäten in YAML und C++ Code wurden für ein einheitliches Namensschema überarbeitet (z. B. Wechsel von `co2_min_fan_level` zu `automatik_min_luefterstufe`, `co2_sensor` zu `scd41_co2`, Modus-Auswahl zu `luefter_modus`). Das Dokument `Entities_Documentation.md` wurde hierfür als Quellreferenz verfasst.
- **Dynamische Zyklusdauer (WRG)**: Der Wechselintervall im Wärmerückgewinnungsmodus ist nicht mehr statisch, sondern wird nun im C++ Code (`automation_helpers.h`) dynamisch aus der Lüfterstufe abgeleitet. Stufe 1 läuft mit 70 Sekunden, Stufe 10 mit 50 Sekunden. Dies optimiert automatisch die thermische Effizienz des Keramikspeichers unter verschiedenen Lasten.
- **ESP-NOW Payload Optimerung**: Die Variable `cycle_duration_sec` wurde aus dem `VentilationPacket` der ESP-NOW Synchronisationslogik gestrichen. Die Master-Geräte übermitteln stattdessen nur die Basis-Parameter, der lokale C++ Code berechnet die Zyklusdauer nun selbst deterministisch, was die Paketgröße reduziert und Asynchronitäten vermeidet.
- **Radar Präsenz-Steuerung**: Die drei separaten Slider und Entitäten für "Intensiv", "Normal" und "Gering" wurden durch einen einzelnen übersichtlichen UI-Slider `Anwesenheit Lüfter-Anpassung` (-5 bis +5) in Home Assistant ersetzt, was die Ansicht stark vereinfacht.
- **Readme.md Restrukturierung**: Implementierte Features (CO2-Regelung, Radar-Anwesenheit, Wartungs-Management, Master LED Fehleranzeige) aus dem Roadmap-Bereich in eine eigene Sektion "✅ Implementierte Erweiterungen" verschoben. Roadmap enthält nun ausschließlich geplante Features.
  - Inhaltsverzeichnis erweitert.
  - Projektstruktur aktualisiert (u. a. `display_diagnostics.yaml` ergänzt).
  - Korrektur: "5 Lüfterstufen" → "10 Geschwindigkeitsstufen".
  - Typo-Fix: "Drehlzahlsprünge" → "Drehzahlsprünge".
  - HA Filterwechsel-Automation YAML-Beispiel für Push-Benachrichtigungen hinzugefügt.
  - **Feuchte-Management** als bereits implementiert erkannt und von Roadmap → Implementierte Erweiterungen verschoben: PID-Regler (`pid_humidity`) mit Deadband-Hysterese (±2%), konfigurierbarem Grenzwert (40-100%, HA Slider), Outdoor-Feuchte-Vergleich und ESP-NOW Synchronisation.
- **Projektstruktur & Modularisierung (ESPHome Best-Practices)**: Das gesamte Projekt wurde extrem verschlankt und nach offiziellen ESPHome Best-Practices in saubere Verzeichnisse restrukturiert:
  - `packages/`: Die fünf in sich geschlossenen Logikbausteine (`hardware_io.yaml`, `sensors_climate.yaml`, `ui_controls.yaml`, `logic_automation.yaml`, `display_diagnostics.yaml` sowie die Basis-Konfigs) wurden hierhin verschoben.
  - `components/`: Die `automation_helpers.h` befindet sich nun korrekt im Komponenten-Ordner neben den C++-Klassen (`ventilation_logic`, `ventilation_group`).
  - `experimental/`: Entwicklungs-Boards, Test-Knoten und Demo-Setups (`espslavetest.yaml`, `integration_test.yaml`, `espslaveNTC.yaml`) isoliert, um das Hauptverzeichnis sauber zu halten.
  - `assets/`: Ablageort für lokale Ressourcen (z. B. Fonts).
  - Keine "Mischung" von C++ und YAML im Root-Ordner mehr.
- **BOM (Bill of Materials) Update**: Die Komponentenlisten (CSV) wurden auf den neuesten Stand gebracht und mit aktuellen Daten von JLCPCB/LCSC (Preise, Warenbestände, erweiterte Bauteile wie z. B. PCA9685PW) abgeglichen und aktualisiert.
- **Auto-Modus Basis-Level**: Die Automatik (CO2/Feuchte) nutzt nun strikt den eingestellten Wert des "CO2 Min Lüfterstufe" Sliders aus Home Assistant als absolutes Grundrauschen (Moisture Protection), auf den sie bei fallenden Werten zurückfällt.
- **C++ Refactoring**: `evaluate_auto_mode()` und `update_fan_logic()` in `automation_helpers.h` komplett neu geschrieben, um float-basierte PID-Werte und Peer-Network-Demands (`last_peer_pid_demand`) zusammenzuführen, aufzulösen und auf das tatsächliche physische PWM-Signal sowie die 1-10 Indikator-LEDs zu mappen.
- **Hardware Pinout Update**: Pinbelegung für den Seeed Studio XIAO ESP32C6 an den neuesten Schaltplan (2026-02-22) angepasst:
  - Taster (Power, Mode, Level) werden nun über den **MCP23017** I/O Expander (`GPA0`-`GPA2`) ausgelesen, um direkte GPIOs am ESP32 freizumachen.
  - **PCA9685** LED-Mapping im Code korrigiert (z. B. `out_led_l1` auf `channel: 1`), um exakt der Schaltplan-Verdrahtung zu entsprechen. Alle ungenutzten Kanäle als `NC` dokumentiert.
  - UART-Pins (`D6`/`D7`) explizit für den **MR24HPC1** Radar-Sensor (RX/TX) vorgesehen.
  - Lüfter PWM und Tacho auf `D8` und `D9` verschoben.
- **Dokumentations-Update**: `Hardware-Setup-Readme.md` und `Readme.md` (inkl. Mermaid-Diagramm) umfassend überarbeitet, um die neuen Pin-Zuweisungen (sowohl ESP32 als auch I/O-Expander) fehlerfrei abzubilden. Alle alten Interrupt (INTB) Hinweise des MCP23017 entfernt.
- **BME680 Entfernung**: BME680-spezifischer IAQ- und BSEC-Code (`get_iaq_classification`, `get_iaq_traffic_light_data`) aus C++-Komponenten (`ventilation_logic`, `automation_helpers.h`) und Unit-Tests restlos entfernt, da der Sensor durch SCD41 / BMP390 ersetzt wurde.
- **SCD41 Konfiguration**: Zusätzliche Sensor-Parameter für SCD41 in `ventosync.yaml` ergänzt (`temperature_offset`, `altitude_compensation`, `automatic_self_calibration`).
- **Lüfterkompatibilität**: Vollständige Entfernung der obsoleten "3-Pin Dual-GND" (VarioPro) Lüftersteuerung aus dem ESPHome-Code und der Dokumentation. Das System unterstützt nun ausschließlich "4-Pin PWM" Lüfter (AxiRev) sowie "3-Pin PWM" Lüfter (ohne Tacho-Signal).
- **GPIO Pin-Mapping**: Korrektur der Hardware-Zuweisungen (physische D-Pins zu internen GPIO-Pins) für das Seeed Studio XIAO ESP32C6 Board in `ventosync.yaml` (betrifft I2C, Fan PWM, Tacho, NTCs).
- **Fan Logic Update**: C++ Helper (`automation_helpers.h`) vereinfacht durch Entfernung der Dual-GND Logik und alter Variablen (`fan_mode_select`, `fan_direction`).
- **Dokumentations-Update**: Umfangreiche Aktualisierung von `Readme.md`, `Hardware-Setup-Readme.md`, `Anleitung-Fan-Circuit.md` und `Technical-Details.md` passend zu den neuen Lüfter-Spezifikationen und Pin-Belegungen.
- **Refactoring**: komplette Fan-Logik (`set_fan_speed_and_direction`, `fan_speed_update`) aus YAML-Lambdas in C++ Helper-Funktionen (`set_fan_logic`, `update_fan_logic`) in `automation_helpers.h` ausgelagert.

### Verified

- **PCA9685 Support**: Bestätigt auf ESP32-C6 (Revision v0.0 / DevKitC-1) mit Framework `esp-idf` (v5.x).
  - `switch` und `light` (Monochromatic) Entities erfolgreich kompiliert und getestet.
- **Hardware PCA9685**:
  - `PCA9685PW` (TSSOP-28) vs `PCA9685BS` (HVQFN-28): Identischer Chip, nur Package-Unterschied.
  - **OE Pin**: Benötigt Pull-Up (4.7kΩ - 10kΩ) gegen Floating-States beim Boot (Active-Low). Ansteuerung via GPIO21 (als Switch inverted) möglich.
- **I2C Bus Hardware**:
  - **ESD Protection**: **UMW USBLC6-2SC6** (SOT-23-6) als Schutzdiode validiert (<1pF, optimiert für I2C/Data). Empfohlen: 1x pro Connector direkt am Eingang.
  - **Pull-Up Resistors**: **4.7kΩ** (0402, z. B. FRC0402F4701TS) als Standardwert bestätigt.
- **Cleanup**: `ventosync.yaml` bereinigt und Inline-Logik durch einfache Funktionsaufrufe ersetzt.
- **Readme**: Update mit Verweis auf KI-Lüftungskonzept.
- **Dokumentation**: NTC-Sensor-Spezifikationen in `Readme.md` tabellarisch dargestellt und Datenblatt-Link ergänzt.
- **ESPHome Build (März 2026)**: Erfolgreicher Kompiliertest aller neuen Features (Radar, Master LED, Filterwechsel-Alarm). RAM: 12.5%, Flash: 69.1%.

### Fixed

- **Start-Modus Bugfix (UI vs. Backend)**: Ein Bug wurde behoben, bei dem das System nach einem Neustart nicht im korrekten "Smart-Automatik" Modus gestartet ist. Obwohl das Backend den Modus "Automatik" vorbereitete, hat das Home-Assistant-Dropdown (`luefter_modus`) durch seine fehlerhafte `initial_option` ("Wärmerückgewinnung") beim Booten ein Event ausgelöst und die Automatik ungewollt überschrieben. Dies wurde in `ui_controls.yaml` korrigiert, sodass beide Systeme nun synchron auf "Automatik" starten.
- **BMP390 Konfiguration**: I2C-Adresse für BMP390 in `ventosync.yaml` fest auf `0x76` korrigiert und ungültige `bmp3xx_i2c` Top-Level-Konfiguration entfernt.
- **Kompilierung**: `RestoringGlobalsComponent` Typ-Konflikt in `automation_helpers.h` behoben (`co2_auto_enabled`, `co2_min/max_fan_level`).
- **Validierung**: `switch.template` Fehler bei `co2_auto_switch` korrigiert (redundante `component.update` Calls entfernt).
- **WiFi-Check auf ESP-IDF**: `WiFi.isConnected()` (Arduino-only) durch `esphome::wifi::global_wifi_component->is_connected()` ersetzt, um Kompatibilität mit ESP-IDF Framework sicherzustellen.
- **Display Typ-Fehler**: `current_option()` Rückgabetyp in `display_diagnostics.yaml` korrigiert (gibt `std::string` zurück, nicht `const char*`).

## [0.6.1] - 2026-03-21

### Added

- **Automatisierte Versionierung**: Implementierung eines `version_bump.py` Skripts, das bei jedem Compile die Patch-Version (0.6.x) automatisch erhöht und als C++ Makro (`PROJECT_VERSION`) zur Verfügung stellt.
- **Projekt-Version Sensor**: Neue Entität in Home Assistant zur Anzeige der aktuellen Firmware-Version.
- **Kontinuierliche Intensitäts-Anpassung**: Durch Gedrückthalten der Intensitäts-Taste werden die Stufen nun automatisch zyklisch durchlaufen (1→10→1) mit einer Geschwindigkeit von einer Stufe pro Sekunde.
- **Optimierter Automatik-Pulse**: Das Pulsieren der LED im Automatik-Modus wurde verlangsamt (3.5s Fade) und vertieft (bis auf 5% Helligkeit), um es deutlich vom statischen WRG-Modus unterscheidbar zu machen.
- **Globale LED-Helligkeitssteuerung**: Über einen neuen Schieberegler in Home Assistant kann die maximale Helligkeit aller LEDs (Status, Modus, Stufen) begrenzt werden (Standard: 80%).
- **Performance-Optimierungen**: Systemweite Entlastung der CPU durch reduziertes Log-Level (INFO), intelligente Delta-Filter für Sensoren (RPM/PWM) und optimierte Taktung der Dashboard-Prozesse.

### Changed

- **Echtzeit-Synchronisations-Trigger**: Das System sendet nun **sofort** einen ESP-NOW Broadcast, sobald ein Richtungswechsel (Zyklus-Ende) oder ein physischer Richtungs-Toggle eintritt. Dies garantiert, dass alle Geräte im Raum ohne Latenz synchron bleiben.

### Fixed

- **Home Assistant Langzeitstatistiken**: `state_class: measurement` zu den Sensoren für Drehzahl hinzugefügt, um die Datenaufzeichnung in der HA-Datenbank zu reparieren.

## [0.6.0] - 2026-03-20

### Changed

- **Echtzeit-Synchronisations-Trigger**: Das System sendet nun **sofort** einen ESP-NOW Broadcast, sobald ein Richtungswechsel (Zyklus-Ende) oder ein Phasenwechsel (Stoßlüftung) eintritt. Dies garantiert, dass alle Geräte im Raum exakt zeitgleich umschalten.
- **ESP-NOW Broadcast Refactoring**: Umstellung von `espnow.send` auf die native `espnow.broadcast` Action in der YAML-Konfiguration für saubereren Code und bessere Kompatibilität.
- **Unmittelbare Hardware-Reaktion**: Settermethoden für Phase (A/B) und Intensität triggern nun sofort einen Hardware-Refresh, anstatt auf den nächsten 1s-Loop zu warten.

### Fixed

- **Home Assistant Langzeitstatistiken**: `state_class: measurement` zu den Sensoren für Drehzahl, PWM-Ansteuerung und WRG-Effizienz hinzugefügt. Behebt die Warnung "Entität hat keine Zustandsklasse" und stellt Grafiken in HA wieder her.

## [0.5.0] - 2026-03-20

### Changed

- **WLAN-Stabilität (ESP32-C6)**: `power_save_mode` in `esp32c6_common.yaml` von `HIGH` auf `NONE` geändert. Behebt häufige Verbindungsabbrüche zur API und verbessert die Zuverlässigkeit von ESP-NOW.
- **Logger-Optimierung**: Standard-Log-Level auf `DEBUG` angehoben, um Synchronisationsvorgänge besser nachvollziehen zu können.

### Fixed

- **ESP-NOW Analyse**: Identifikation des "Interface does not match" Fehlers im Light-Sleep-Modus (WLAN-Deaktivierung im "AUS"-Zustand).

## [0.4.0] - 2026-02-15

### Added

- **Unit Tests**: Natives C++ Test-Framework (`tests/simple_test_runner.cpp`) mit 5 Testfällen — IAQ-Klassifikation, WRG-Effizienz, Fan-Logik, Stoßlüftungs-Zyklus, Phasen-Logik. Alle PASS.
- **Test-Infrastruktur**: `run_tests.bat` Build & Run Skript, `tests/README.md` Dokumentation.
- **Integration Test**: `integration_test.yaml` komplett neu geschrieben mit vollständigen Mock-Komponenten für alle `extern`-Deklarationen.
- **Doxygen-Kommentare**: `/// @brief` / `@param` / `@return` zu allen C++/H-Dateien hinzugefügt (`ventilation_state_machine.h/.cpp`, `ventilation_group.h`, `ventilation_logic.h/.cpp`, `automation_helpers.h`).
- **C22, C23** (BOM V2): 22 µF / 25 V MLCC (CL21A226MAQNNNE, LCSC C45783) als VIN-Eingangskondensatoren für AP63203 (U25) und AP63205 (U26) Buck-Converter ergänzt.

### Changed

- **L1** (BOM V2): Von ASPI-0804T-471M (470 µH / 500 mA) auf SLH1207S221MTT (220 µH / 1.16 A / Isat 2.36 A, LCSC C182174) aufgerüstet — geschirmte SMD-Spule, verkraftet 920 mA Anlaufstrom des VarioPro bei Richtungswechsel alle 70 s.
- Schematic Review (`schematic_review_2026-02-15.md`): Alle 3 Findings als behoben markiert.
- Dokumentation (`Hardware-Setup-Readme.md`, `Anleitung-Fan-Circuit.md`, `bom_cross_reference.md`) an BOM V2 angepasst.

### Fixed

- **`ventilation_logic` Component**: `ventilation_logic:` Include in YAML fehlte — Build schlug fehl.
- **`automation_helpers.h`**: Zugriffspfade korrigiert (`v->current_mode` → `v->state_machine.current_mode`, 3 Stellen; `v->ventilation_duration_ms` → `v->state_machine.ventilation_duration_ms`, 1 Stelle).
- [x] `ventilation_group.h` anpassen: Heartbeat-Zuständigkeit erweitern
- [x] `network_sync.h` anpassen: Erzwungene UI-Synchronisation bei MSG_STATE
- [x] Version auf 0.7.5 anheben
- [x] Verifikation durch Kompilierungt (`id(x)->value() = wert` → `id(x) = wert`, 5 Stellen).

### Removed

- Manueller Slider `number.zyklusdauer_eine_richtung` in Home Assistant entfernt, da diese nun vollautomatisch und lüfterdrehzahlabhängig berechnet wird.
- Fehlerhafte `current_mode()` Getter-Methode aus `ventilation_group.h`.

## [0.3.0] - 2026-02-14

### Changed

- **v0.8.31**: Synchronization and Auto-Mode Stabilization. Fixed sync loops and improved group authority logic.
- **v0.8.30**: Progressive quadratic RPM mapping for fan levels 1-10.
- **Pinout**: Pin-Mapping an finales Board-Layout angepasst (basierend auf Hardware Verification Report).
  - Buttons: Power (D6/GPIO16), Mode (D9/GPIO20), Level (D2/GPIO2).
  - Fan PWM: Primary (D8/GPIO19), Secondary (D10/GPIO18).
  - NTCs: ADC Swapped (Out=D0, In=D1).
- **Logger**: Umzug auf `USB_SERIAL_JTAG` (GPIO16/17 jetzt für Buttons/Tacho frei).
- **Q1 MOSFET**: DMP3098L (Vgs ±20V) ist jetzt Pflicht-Bauteil (ersetzt AO3401).
- `Anleitung-Fan-Circuit.md`: Q1 auf DMP3098L aktualisiert, Vgs Warnung entfernt.
- `Hardware-Setup-Readme.md`: Neue Pin-Tabelle (D0-D10) eingepflegt.
- `PCB-Best-Practices.md`: Neue Regel für Teardrops (Mechanische Stabilität), Tacho-Filter Hinweis ergänzt.

### Removed

- AO3401 Warnung (Bauteil durch DMP3098L ersetzt).
- R_GS Widerstand (nicht mehr nötig mit DMP3098L).

## [0.2.0] - 2026-02-10

### Added

- **Universal Fan Interface**: Board unterstützt 3-Pin oder 4-Pin PWM Lüfter.
- **Neue Komponenten**: Q4/Q5 (PMV16XNR), D1–D3 (B5819WS), R18/R19 (10kΩ), JP1 (VCC Moduswahl), JP2/JP3 (Pin-Moduswahl).
- GPIO2 als Fan PWM Secondary (Low-Side GND2 via Q4).
- `Anleitung-Fan-Circuit.md`, `Technical-Details.md`: Neue Dokumentation zum Hybrid Fan Interface.

### Fixed

- D1 Freilaufdiode an PWM_12V_OUT fehlte — ohne diese wird Q1 durch induktive Spannungsspitzen zerstört.
- R8: Dokumentation korrigiert (2.2kΩ / 0805, nicht 10kΩ / 0603).
- R3: Beschreibung korrigiert („für Q3" statt „für Q2").
- D1 (SS14) in Schaltplan → korrigiert zu D1 (B5819WS).
- Dioden-Designatoren: D1/D3 → D2/D3 im Low-Side Circuit.

### Changed

- `Hardware-Setup-Readme.md`: Universal Fan Interface komplett überarbeitet.
- `Readme.md`: Pin-Tabelle, Mermaid-Diagramm, Projektstruktur erweitert.

## [0.1.0] - 2026-01-28

### Added

- **APDS9960 Sensor Optimierung**: Update interval 100ms → 500ms, Proximity gain 4x → 2x, LED drive 100mA → 50mA, Delta-Filter (5), Throttle-Filter (500ms).
- **Adaptive Display-Helligkeit**: Automatische Anpassung basierend auf Umgebungslicht (>100: volle Helligkeit, ≤100: halbe Helligkeit).
- Konfigurierbarer Proximity-Threshold via Substitutions.
- `apds9960_config_optimized.yaml` — Optimierte Sensorkonfiguration.
- README.md um 372 Zeilen erweitert: Projektstruktur, Technische Details, Troubleshooting (15+ Einträge), 20+ Code-Beispiele.
- VS-Code YAML-Tag-Support (`!lambda`, `!secret`, `!include`) in `settings.json`.

### Fixed

- 5 Lambda-Syntax-Fehler („Unresolved tag: !lambda") in `ventosync.yaml` — ESPHome erfordert YAML Block-Scalar-Format (`|-`) statt Quoted Strings.

### Changed

- Logging auf DEBUG-Level reduziert (weniger Spam).

[0.4.0]: https://github.com/thomasengeroff-dotcom/VentoSync/compare/v0.3.0...v0.4.0
[0.3.0]: https://github.com/thomasengeroff-dotcom/VentoSync/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/thomasengeroff-dotcom/VentoSync/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/thomasengeroff-dotcom/VentoSync/releases/tag/v0.1.0
