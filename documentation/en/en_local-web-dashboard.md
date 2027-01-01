# 📊 VentoSync Local Web Dashboard

[![Language: DE](https://img.shields.io/badge/Language-DE-red.svg)](../de/de_local-web-dashboard.md)


The **VentoSync Local Web Dashboard** is a standalone, browser-based management and monitoring interface served directly from the ESP32-C6 microcontroller. It allows full control, live monitoring, and configuration without requiring Home Assistant or an external smart home hub.

---

## ✨ Core Features

* **Modern Responsive Interface**: High-end dark mode design built with **Tailwind CSS**, optimized for smartphones, tablets, and desktop computers.
* **Room view with animated air flow** *(1.5.0)*: the top card shows the room in section: outdoors on the left, the wall with up to six units of the room in the middle, the room on the right.
  * The air flows the way the units currently run: direction, colour (blue = cold, orange = warm) and speed follow the airflow direction, temperature and fan level. The fan turns, the ceramic core shows its temperature gradient and a ring around the fan the level. When the fan stands, the air stands too.
  * *Wechsel in* counts the seconds to the next change of direction (heat recovery, and frost protection in cross-ventilation).
  * Four key figures follow below: CO2 in the room, heat recovery, temperature of the arriving supply air and fan level. Figures without a matching sensor are left out.
  * The animation runs in the browser and puts no load on the device. It pauses while it is out of sight and stays a still picture when "reduce motion" is switched on in the operating system.
* **Automatik-Status** *(0.10.48)*: the line above the room view shows what the ventilation does and why — the same text as the HA sensor `Automatik-Status` (e.g. "CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5"), with a dot in the colour of the reason (`automatik_grund`: red = CO2 emergency / mold guard / NOx, amber = CO2 intensive ventilation (*1.4.0*) / window / frost protection / vacation / override / no data, teal = CO2 / humidity demand). Below it, chips list the active room inputs: vacation mode, window open (paused or guard ignored), frost protection active (*1.3.0*), CO2 intensive ventilation (*1.4.0*), NOx boost, level override with remaining time, presence anywhere in the room, Smart Climate Control state (only while the switch is on), child lock, filter change due.
* **Charts & history** *(0.10.49)*: three **Chart.js** charts, switchable between **Live** (last 10 minutes, every 2 s, kept in the browser), **6 h** and **24 h**:
  * *Luftqualität & Regelung*: CO2, fan level (0 = Aus) and PID demand (local sensor demand, Smart-Automatik only) — shows how the control works (hysteresis, level steps).
  * *Raumklima*: room temperature, relative and **absolute humidity** (g/m³, Magnus formula as in the enthalpy guard).
  * *Wärmerückgewinnung*: outdoor air (`Außentemperatur`, the NTC Zuluft up to 1.6.0), supply air after heat recovery (indoor NTC during the supply phase, *0.10.51*), extract air (NTC Abluft) and the heat recovery efficiency. The efficiency axis shows 60–100 % and extends further down only for lower values (*0.11.2*).

  Every series with its own unit has its own axis, whose title and labels share the series' colour (*0.11.2*); only the three heat recovery temperatures share the neutral °C axis.

  The 6 h / 24 h views come from the **device** (`GET /history`): 5-minute averages of the last 24 h in a RAM ring buffer (288 points, ~5.2 KB), so they survive a page reload and are the same in every browser. The history lives in RAM only (no flash wear) and starts over after a reboot. Below the charts a **statistics table** shows min / mean / max over the stored history (up to 24 h, from the 5-minute averages) for CO2, temperature, relative and absolute humidity, fan level, demand, efficiency, outdoor air, supply air after heat recovery and extract air.
* **Excel download** *(1.5.0)*: the button *Excel herunterladen* in *Graphen & Verlauf* saves the whole history of the device (at most 24 hours, one value per 5 minutes) as a real `.xlsx` file, regardless of the selected view. The sheets are *Messwerte* (readings with time stamps and numbers Excel can calculate with), *Statistik*, *Ereignisse* (events) and *Gerät* (device). The file is created in the browser, without internet and without any third-party service.
* **Event log** *(1.5.0)*: the card *Ereignisprotokoll* shows with the time what happened last: device start, mode changes, reason of the automatic with reading and level (after 30 s, so short fluctuations do not fill the log), window, vacation mode, filter change, Wi-Fi outages, and devices of the room that are no longer reachable or connected again. The device keeps the last **100 events in RAM** (~1.2 KB) and overwrites the oldest. Nothing is written to flash; the log starts over after a restart. Home Assistant is the place for the long-term history.
* **Connection indicator** *(0.10.49)*: below the title — teal "Live-Verbindung (Stream)", amber "Verbunden (Abfrage alle 2 s)" (fallback), red "Keine Verbindung". When no data arrived for 6 s a red banner says how old the shown values are ("letzte Daten vor 34 s") and the cards are dimmed, so outdated values are never mistaken for current ones. Every request has a timeout (4 s, `/history` 8 s).
* **Feedback for changes** *(0.10.49)*: a change is confirmed only when the device reports the new value (**"Gespeichert: …"**); a value the device did not take within 5 s shows **"Nicht übernommen: … (aktuell …)"**, a rejected request the reason (invalid value, security check, device busy, no connection), a number outside the device's range "Wert außerhalb min–max". Messages appear bottom right; the control is outlined teal / red as before.
* **Device name** *(0.10.60)*: once a `Gerätename` is set (e.g. "VentoSync - DG Büro"), it replaces the title "WRG Lüftung Dashboard" and the browser tab title, and it heads this device's card and — sent over ESP-NOW (protocol v16) — its card on the dashboards of the other devices of the room (with the device ID beside it); the setup wizard's device list shows it as well. Without a name everything shows "Gerät <ID>" as before. Set it in *Gerätekonfiguration* (or in the wizard's step 2) or in Home Assistant (`text.geratename`); up to 31 bytes (umlauts count twice). The device cannot read the name you gave it in Home Assistant's device registry — enter it once here or in HA.
* **Device & system info**: device name, Device ID (with a **MASTER** badge on device 1), floor / room, phase, firmware version and variant, mDNS host name (*0.10.49*), uptime, cause of the last restart (power-on, software restart, crash, watchdog, brown-out …), Wi-Fi signal, free RAM (and the minimum since boot). Name, IDs and phase are set in the settings group *Gerätekonfiguration* (*0.10.55*, name *0.10.60*).
* **Settings** — the settings of the device, grouped like in HA; a **RAUMWEIT** tag marks room-wide settings (shared over ESP-NOW; the device lists them in `/meta` `room_wide`, since *1.1.6*). Since *1.0.0* the card is **collapsed by default** — click the heading *Einstellungen* or the round arrow button on the right (larger since *1.0.1*) to open it; the browser remembers the state per device (local storage):
  * *Steuerung*: mode, fan level, Durchlüften duration (0 = continuous), child lock, LED brightness (*1.10.0*), Bluetooth proxy (only `ventosync_nosensor_btproxy`).
  * *Smart-Automatik*: min / max level, CO2 and humidity thresholds, presence offset, override duration, summer cooling threshold, start value, target and maximum duration of the CO2 intensive ventilation (*1.4.0*).
  * *Nachtbetrieb* (night mode, *1.8.0*): switch, highest level, start and end time.
  * *Klima-Koordination*: switch, CO2 threshold, max level, CO2 emergency limit.
  * *NOx-Stoßlüftung*: room-wide switch; the threshold only on the SGP41 variants.
  * *Urlaubsmodus*: operating mode and level, both room-wide (*0.10.52*).
  * *Netzwerk*: ESP-NOW sync interval, ESP-NOW peer check (Master LED blinks without peers; per device — tagged RAUMWEIT by mistake up to 1.1.5).
  * *Gerätekonfiguration* *(0.10.55)*, collapsed by default since 0.10.58 (only needed when setting up or moving a device — click the heading to open it): device name (*0.10.60*), floor ID, room ID, device ID, phase A/B, *Lüftertyp* (installed fan, *1.1.0*), *Außenfühler Wärmeeinfluss* ([outdoor temperature](en_heat-recovery-and-efficiency.md#outdoor-temperature-since-170), *1.7.0*) and "Fenstersperre ignorieren" (all per device), plus the buttons **"ESP-NOW Discovery starten"** and **"Gerät neu starten"** (with confirmation). Changing floor or room starts a new peer discovery, like the HA entities.

  Number fields take their limits from the device (`/meta`), so a value outside the HA slider range is not sent; the control briefly outlines teal (applied) or red (rejected).
* **Filter reminder** *(1.8.0)*: 14 days before the filter change the maintenance card shows "Bald fällig" and the room view the notice "Filter bald fällig". Once the change is due, the alarm appears as before.
* **Firmware updates** *(1.2.0)*: the tile *Gerät & System* shows whether a newer release exists (the device checks by itself, *Nach Updates suchen* checks at once), with a link to the release notes. *Update installieren* installs it after a confirmation, without Home Assistant; for one to two minutes the device does not control the fan, then it restarts; all settings are kept and the page reloads itself with the new version. Nothing is ever installed automatically.
* **Room key** *(1.2.0)*: *Gerätekonfiguration → Raumschlüssel (ESP-NOW)* sets, generates or removes the own key of the room (12–32 characters, identical on all devices of the room, never shown again). See [ESP-NOW Communication → Security](en_esp-now-communication.md#-security-authenticated-not-encrypted).
* **Home-Assistant-Schlüssel zurücksetzen** *(1.2.0)*: button in *Gerätekonfiguration* for the case that your Home Assistant was set up anew without a backup and the device refuses the connection.
* **Radar presence** of this device: in *Aktuelle Sensordaten* since *1.0.3*.
* **Air quality, two tiles** *(1.0.3)*: *Dieses Gerät* shows what this device's own sensor board measures (CO2, rating, temperature, relative humidity; `--` and a short note without a sensor). *Von der Automatik genutzt (Raum)* shows the room-wide CO2 and humidity the Smart-Automatik works with (highest value of this device and all current devices of the room: Klima-Koordination, mold guard, Automatik-Status). The firmware delivers them (`/state` keys `auto_room_co2`, `auto_room_rh`), the page computes nothing; outside Smart-Automatik the tile says so. The fan level itself follows the highest PID demand in the room, which each device computes from its own sensor. The values of the individual devices are on the cards under *Verbundene Geräte*.
* **Maintenance** (below *Gerät & System* since *1.0.3*): filter operating days, filter alarm and a **"Filterwechsel bestätigen"** button (with confirmation) that resets the filter counter like the HA button `Filterwechsel (Reset)`. Since *1.6.0* it also shows the finding of the [fan monitoring](en_comfort-and-safety-features.md#-fan-monitoring-axirev-126); a fault additionally shows *Lüfter-Störung* at the top and an entry in the event log. A [sensor failure or high humidity](en_comfort-and-safety-features.md#-sensor-failure--humidity-warning) is shown at the top and in the event log as well.
* **Level slider in Smart-Automatik**: changing the level starts the room-wide **level override** (like the Level button, duration `Smart-Automatik: Übersteuerung Dauer`, default 60 min). A hint below the slider shows the remaining time (`/state` key `auto_override_min`); a mode change ends the override. See [Smart Automatic Logic](en_smart-automatic-logic.md#7-level-override-level-button).
* **SGP41 + SHT45 board** (`ventosync_sgp41` / `ventosync_v2_sgp41` only): the *Dieses Gerät* air quality tile labels the CO2 value **"CO2-Äquivalent (VOC)"** and adds the **VOC index** and **NOx index** rows (`/state` keys `voc_index`, `nox_index`, only sent by these variants). Other variants keep the plain "CO2" label. The peer cards still say "CO2" — the ESP-NOW packet does not carry the sensor type.
* **Standalone Operation**: Full autonomy without Home Assistant. Accessible at `http://<your-device-ip>/` (or `http://ventosync-a1b2c3.local/`); the **"Visit"** link on the device page in Home Assistant opens it too. `/ui` still works (old bookmarks).

> [!NOTE]
> Since 0.10.55 the dashboard replaces the native ESPHome page at `/`. ESPHome's `web_server` component stays in the firmware (`local: false`, `log: false`) only because Home Assistant builds the "Visit" link from the web port it reports; `wrg_dashboard` sets up before it, so its handler answers `/`. The native entity table and log viewer are therefore no longer reachable — logs via `esphome logs <variant>.yaml --device <ip>` or the ESPHome add-on.

### 🏠 Opening the dashboard from Home Assistant

No IP address or bookmark needed: in Home Assistant open *Settings → Devices & services → ESPHome* and select the
VentoSync device (or click any of its entities and then the device name). In the **Device info** card on the left,
below the *ESPHome* integration entry, the link **"Visit"** (German UI: **„Besuchen“**, with the ⚙ and ↗ icons) opens
the device's dashboard in a new browser tab.

![Home Assistant device page of a VentoSync unit with the "Besuchen" (Visit) link in the device info card](../screenshots/ha-device-page-visit.png)

* The link works wherever the browser can reach the device's IP address — at home, or remotely through a VPN. Through
  Nabu Casa / a remote HA URL alone the device itself is not reachable.
* Each device has its own link; from there the peer cards' *"Dashboard dieses Geräts öffnen ↗"* jumps to the other
  devices of the room.
* The link is missing when the firmware has no `web_server:` block (see the note above) — keep it in custom configs.

---

## 🧭 Setup Wizard *(0.10.56)*

On a device that was never set up, the dashboard opens a **setup wizard** by itself — the on-site setup without Home Assistant. It appears while the device's (internal) flag *Einrichtung abgeschlossen* is off **and** floor, room and device ID still have their factory values; *Gerätekonfiguration → Einrichtungs-Assistent* opens it at any time. "×" (or Esc) postpones it until the next visit, **"Bereits eingerichtet"** hides it on this device for good. *Auf Standardwerte zurücksetzen* (HA button) clears the flag again.

1. **Room** — floor ID and room ID. Devices with the same pair form a room (same mode and cycle, shared sensor values over ESP-NOW). 0 is not offered: with floor or room 0 a device sends no discovery broadcast. Optional *(1.2.0)* the **room key** (*Raumschlüssel*): generate it on the first device and write it down, enter the same one on the others; empty = default of the firmware, or unchanged.
2. **Device in the room** — the device searches the room for 8 s (discovery broadcast + status request; after a floor / room change the peer list of the old room is dropped first) and lists the devices found with name, ID, MASTER tag and phase.
   * **Device ID**: checked live against the IDs in use — a taken ID is shown in red with the free IDs, and *Weiter* stays disabled. Suggestion: the current ID if it is free, otherwise the lowest free one. Hints for "this device becomes the Master" and "no Master (device 1) found in the room".
   * **Phase**: suggestion = the phase fewer devices of the room have, so as much air flows in as out (a pair: one A, one B). Peers report their configured phase since 0.10.56 (room flag bit 7); older firmware is shown as A.
   * **Lüftertyp** *(1.1.0)*: the fan installed in this device — *VentoMaxx Original (ebm-papst 4412)* (default) or
     *ebm-papst AxiRev 126*; selects the PWM characteristic and the airflow per level
     ([Fan types](en_hardware-and-wiring.md#fan-types-lüftertyp)).
   * **Gerätename** *(0.10.60)*: optional readable name (see *Device name* above).
3. **Betrieb & Smart-Automatik** — grouped into *Betriebsmodus*, *Lüfterstufen der Smart-Automatik* (min / max level, override duration), *Grenzwerte der Smart-Automatik* (CO2 and humidity threshold, summer cooling threshold) and *CO2-Intensivlüftung* (start value, target, maximum duration; *1.4.0*). If another device is already set up, *Aus Datei übernehmen* takes over its [settings](#-transferring-the-settings-1100) (*1.10.0*).
4. **Weitere Funktionen** *(0.10.58)* — *Nachtbetrieb* (switch, highest level, start, end; *1.8.0*), *Klima-Koordination* (switch), *NOx-Stoßlüftung* (switch, only when an SGP41 + SHT45 board is fitted, i.e. `/state` has `nox_index`), *Urlaubsmodus* (operating mode and level of the vacation preset) and *Bedienung am Gerät* (child lock).
5. **Done** — summary in the same groups (plus *Raum & Gerät*: floor / room, ID, Master, phase, fan type, device name, devices in the room); the flag is set.

Every value has an explanation, its factory default where one exists (*Standardwerte eintragen* fills in the defaults of the current step; the mode becomes the recommended Smart-Automatik) and a tag *(0.10.58)*:

* **RAUMWEIT** — applies to all devices of the room and comes from the Master (device 1). On a slave the values shown are the room's (taken over from the Master's status response right after the device ID was set); changing them is only needed to adjust the Master's values, and a change applies to the whole room, like everywhere else.
* **PRÜFEN** (orange) — applies to this device only and should be checked: floor / room, device ID, phase, fan type, device name and the child lock.

Only values that differ from the device's current ones are sent, through the same `/set` path as the settings (with the usual feedback messages).

<p align="center">
  <img src="../screenshots/setup-wizard-0-welcome.png" alt="Setup wizard: welcome" width="32%" />
  <img src="../screenshots/setup-wizard-1-room.png" alt="Setup wizard step 1: room" width="32%" />
  <img src="../screenshots/setup-wizard-2-device.png" alt="Setup wizard step 2: device ID and phase" width="32%" />
</p>
<p align="center">
  <img src="../screenshots/setup-wizard-3-automatik.png" alt="Setup wizard step 3: mode and Smart-Automatik" width="32%" />
  <img src="../screenshots/setup-wizard-4-functions.png" alt="Setup wizard step 4: further functions" width="32%" />
  <img src="../screenshots/setup-wizard-5-summary.png" alt="Setup wizard: summary" width="32%" />
</p>

*Top: welcome with the legend of the tags, room, device in the room (three devices found, ID 4 and phase A suggested). Bottom: Betrieb & Smart-Automatik, Weitere Funktionen (SGP41 variant, hence with NOx-Stoßlüftung), summary.*

---

## 🛋️ Comfort Wizard *(1.9.0)*

The card **Komfort-Assistent → Assistent starten** (German) leads through all extended settings, one function per step. Every step says in one sentence what the function is good for, then explains it in more detail and shows it in a picture (chart or flow chart). The settings are below it; the picture follows them while you change them.

👉 All screens with explanations: **[Comfort wizard in detail](en_comfort-wizard.md)**

| Group | Functions |
| :--- | :--- |
| Luft nach Bedarf | fan levels, CO2 threshold, humidity protection, CO2 intensive ventilation, NOx boost (SGP41 board only) |
| Ruhe und Bedienung | night mode, level by hand (override), presence, `Durchlüften` with timer, child lock, LED brightness |
| Sommer, Klima und Fenster | summer cooling, Klima-Koordination, window guard |
| Abwesenheit | vacation mode |

* The **overview** at the beginning and at the end shows the state of all functions. A click leads straight to the function.
* **Weiter** skips a step, **Speichern & weiter** sends the changed values. Leaving a step with unsaved changes asks first. "Standard" enters the factory value.
* **RAUMWEIT** applies to all devices of the room, **NUR DIESES GERÄT** is set on each device separately.
* A note appears when a function currently has no effect: because the room does not run in Smart-Automatik (one click switches it) or a sensor is missing.
* The wizard never starts by itself. Room, device ID and phase are still set by the setup wizard.

<p align="center">
  <img src="../screenshots/comfort-wizard-overview.png" alt="Comfort wizard: overview" width="32%" />
  <img src="../screenshots/comfort-wizard-night.png" alt="Comfort wizard: night mode with chart" width="32%" />
  <img src="../screenshots/comfort-wizard-summer.png" alt="Comfort wizard: summer cooling with flow chart" width="32%" />
</p>

---

## 📋 Transferring the Settings *(1.10.0)*

One device is set up and the next one should run the same way? The card **Einstellungen übertragen** (transfer settings) saves you from remembering and retyping.

There are two ways: directly from device to device over Wi-Fi, or with a file.

### Directly from device to device *(1.11.0)*

Tap **Andere Geräte** (other devices). The device searches the Wi-Fi network for all VentoSync devices and lists them by floor and room.

* **Von einem anderen Gerät übernehmen** (take over from another device): choose the device, check the differences with the old and the new value, apply.
* **Auf andere Geräte übertragen** (transfer to other devices): choose single devices, or all devices of a room with *Ganzer Raum* (whole room). A bar shows the overall progress, and every device is listed with its own state below. The check mark appears only after the values have been read back from the device and match.

<p align="center">
  <img src="../screenshots/settings-transfer-5-devices.png" alt="Choosing devices and whole rooms" width="48%" />
  <img src="../screenshots/settings-transfer-6-progress.png" alt="Progress per room and device" width="48%" />
</p>

* If a device cannot be reached, the others are still finished. *Erneut versuchen* (try again) only handles the open ones.
* *Rückgängig* (undo) restores the previous values on all devices as long as the window is open.
* All devices must be in the same Wi-Fi network, and the router must not separate them (guest network, "client isolation"). Otherwise use the file.
* Only the device whose page is open needs version 1.11.0. The others should have at least 1.10.0; settings an older firmware does not know are left out.
* Give the devices a [name](#-setup-wizard-01056), then they are easier to recognise in the list.

### With a file *(1.10.0)*

1. On the finished device tap **Als Datei sichern** (save as a file) and save the file. On a phone, *Als Text kopieren* (copy as text) works too.
2. Open the page of the next device, tap **Aus Datei** (from a file) and choose the file or paste the text.
3. The page lists only the differences, with the old and the new value. Deselect what you do not want.
4. After the confirmation the page reads the values back from the device. *Rückgängig* (undo) restores the previous values as long as the window is open.

<p align="center">
  <img src="../screenshots/settings-transfer-1-save.png" alt="Saving the settings" width="48%" />
  <img src="../screenshots/settings-transfer-3-check.png" alt="Checking the changes: old and new values" width="48%" />
</p>

### What is transferred

| Transferred | Never transferred |
| :--- | :--- |
| all room-wide settings: automatic, night mode, Klima-Koordination, NOx boost, vacation, Durchlüften duration, LED brightness, sync interval | operating mode |
| settings of the single device: child lock, humidity warning, NOx threshold, ignore window guard, peer check | name, floor, room, device ID, phase |
| | fan type, outdoor sensor correction, Bluetooth proxy |
| | room key, Wi-Fi data, key of Home Assistant |

* **RAUMWEIT** applies to all devices of the room at once. With the file one device per room is therefore enough; only the settings tagged **NUR DIESES GERÄT** have to be taken over on every device. *Ganzer Raum* does both.
* Settings the device does not have (e.g. NOx without the SGP41 board) are skipped and named.
* The [setup wizard](#-setup-wizard-01056) offers both ways in step 3, right after room and device ID.
* The file is also a backup, for example before a device is replaced. It contains no passwords or keys.

---

## 📸 Interface Preview

### VentoSync Dashboard (Tailwind CSS UI)

<p align="center">
  <img src="../screenshots/wrg-dashboard1.png" alt="WRG Dashboard Settings & Overview" width="48%" />
  &nbsp;
  <img src="../screenshots/wrg-dashboard2.png" alt="WRG Dashboard Connected Devices & Live Sensor Data" width="48%" />
</p>

*Left: Automatik-Status, room view with the air flow, key figures and the first cards.*  
*Right: devices in the room (ESP-NOW, with a link to their dashboard), event log and 24 h history with the Excel download.*

![Room view: cold outdoor air flows into the room through one unit, warm room air flows out through the other](../screenshots/dashboard-room-view.png)

![Event log with time, event and details](../screenshots/dashboard-event-log.png)

---

## 📡 ESP-NOW Peer Visualization

The dashboard dynamically scans and lists all active ESP-NOW ventilation units in the same room. The **"Verbundene Geräte (ESP-NOW)"** tile (open by default, collapsible with a click on its heading since *1.0.0*; the browser remembers the state) displays:
* **Device name** *(0.10.60, protocol v16)* with the device ID beside it — or only "Gerät <ID>" when the peer has no name — with a **MASTER** badge on device 1 and the age of the last packet ("zuletzt vor 12 s")
* **Status dot**: teal while the peer's data is fresh enough for the room fusion (≥ 5 min, two heartbeats), amber when it is older (the card stays until the 15-minute peer timeout)
* **Operating Mode** (Automatik, WRG, Durchlüften, Stoßlüftung, Aus) — since 0.10.48 a peer in Smart-Automatik is shown as "Automatik" instead of the mode it currently runs
* **Fan Speed Level** (1–10)
* **Current Airflow Direction** (IN / OUT; `--` while the fan stands — Aus, Stoßlüftung pause — or while the peer is switching to another mode). Since 0.10.59 the device computes it from its own room-synced push-pull cycle and the peer's **configured phase** A/B, so it is right at any moment and changes with the cycle. Before, the card showed the room's cycle phase from the peer's last packet (the same for A and B, up to one heartbeat old), so it was mostly wrong. Peers with firmware older than 0.10.56 report no phase and are shown as phase A.
* **Room inputs of that device**: Präsenz, Fenster offen, Klima an, NOx (its own ESP-NOW room flags)
* **Telemetry** (fan RPM, board temperature, PID demand)
* **Air quality per device** (CO2 in ppm, rating, temperature, relative humidity)
* **"Dashboard dieses Geräts öffnen ↗"** *(0.10.49)*: link to the peer's own dashboard via its mDNS name (`http://ventosync-a1b2c3.local/`). Every device is called `ventosync-<last 6 hex digits of its MAC>` (`name_add_mac_suffix`), and the dashboard knows each peer's MAC from its ESP-NOW packets — no protocol change. The link needs a client that resolves `.local` names (macOS, iOS, Windows 10+, Linux with Avahi, recent Android); otherwise open the peer by its IP.

> [!NOTE]
> The air quality values are shared over ESP-NOW (since protocol v11), so each card shows the readings of **that** device's own sensor — whether it is an SCD43 or the VOC CO2 equivalent of an SGP41. A device without a climate sensor shows `--`; the rating uses the same classification as the local "Luftqualität" tile, so both always agree.

---

## 🔒 Access & Security

* **No login by default** — `/`, `/ui`, `/state`, `/stream`, `/history`, `/log`, `/meta`, `/set`, `/house` and `/peer` are open to every client in the network. Keep the devices in a trusted network (or a separate VLAN).
* **Optional login** — enable `auth:` under `web_server:` in `packages/base/esp32c6_common.yaml` (credentials `webuser` / `webpw` in `secrets.yaml`) in your own build. The dashboard registers through `web_server_base::add_handler()`, so the same login protects all endpoints.
* **No cross-site changes** *(0.10.48)* — `/set` only accepts `POST` with the header `X-VentoSync` (`405` / `403` otherwise) from the device's own page: requests carrying a foreign `Origin` are rejected with `403`, on `/state`, `/stream`, `/history`, `/log` and `/meta` too (same rule as ESPHome's own web server). A web page you visit in the same network can therefore no longer switch the ventilation via a hidden link or form. Scripts without a browser (`curl`) keep working: `curl -X POST -H 'X-VentoSync: 1' -d 'id=luefter_modus&val=Aus' http://<ip>/set`.
* **`/set` limits** — only the keys of the settings shown in the dashboard are accepted, values are limited to 64 bytes (`400 Value too long`), numbers must be numeric (`400 Invalid value`), and at most 16 changes wait for the main loop (`503 Busy` when full; the device logs one summary warning per drain). A number outside the entity's range is still answered with `200`, but the entity rejects it (warning in the device log, value unchanged) — scripts should read the value back from `/state`.
* **`/state` is built in the main loop** (once per second while a page polls or streams) and only copied by the web server task, so the server never reads the peer list while ESP-NOW changes it. The first request after a pause answers `503` for ~100 ms; the page retries automatically.
* **Server-Sent Events instead of polling** *(0.10.49)* — the page opens `GET /stream` (`text/event-stream`), and the device pushes the `/state` JSON as event `state` every 2 s and right after a change; no request per update. Up to 3 streams at a time (more get `503`), a client that takes no data for 20 s is disconnected. Whenever the stream delivers nothing for 5 s (refused, reconnecting, older firmware) the page polls `/state` every 2 s instead and retries the stream after 30 s.
* **`GET /house`**, **`/peer`** *(1.11.0)* — `/house` searches the Wi-Fi network for the other VentoSync devices (mDNS, about 3 s; `searching` is `true` meanwhile) and returns `host`, `ip` and `version`. `GET /peer?ip=…&path=state` (or `meta`) reads the values of one of them, `POST /peer` with `ip`, `id`, `val` changes a setting there (header `X-VentoSync` required). Requests are only passed on to devices it has found itself, and never for the name, room, device ID, phase, room key, buttons or updates. `504` if the other device does not answer.
* **`GET /history`** — `{"interval_s":300,"age_s":42,"scale":{"co2":1,"t":10,…},"series":{"co2":[612,…],…}}`: oldest bucket first, values in fixed point (divide by `scale`), `null` = no data; the newest bucket ended `age_s` seconds ago. Channels: `co2`, `t`, `rh`, `level`, `demand` (0–1), `eff`, `t_out`, `t_in`, `t_sup` (supply air after heat recovery, *0.10.51*).
* **`GET /log`** *(1.5.0)* — `{"now_s":…,"total":…,"events":[{"t":…,"k":"reason","v":"co2","l":5,"m":1150},…]}`: oldest event first, `t` and `now_s` in seconds since the device started. The page reloads the log only when `log_total` in `/state` changes.

---

## 🌐 Hybrid-Offline Operation

> [!IMPORTANT]
> **Only the charts need internet**: All ventilation logic, PID control and sensor telemetry run 100 % locally on the ESP32-C6. Since *0.10.57* the dashboard's styling (**Tailwind CSS**) is built into the firmware too, so the page is complete without internet access — e.g. in the fallback hotspot. Only **Chart.js** is still loaded from a CDN (`cdn.jsdelivr.net`, ~70 KB compressed, too large for the flash of the Bluetooth proxy variant); without internet the page shows a note instead of the three charts. Since *1.1.6* the page loads a fixed version (4.6.4) with a Subresource Integrity hash: the browser refuses a changed file, and a new Chart.js release cannot break the charts.

The page itself (`components/wrg_dashboard/dashboard.html`) is gzip-compressed at build time (*0.10.49*) and served with `Content-Encoding: gzip`. Since *0.10.57* the build first inlines the generated stylesheet `dashboard.css` (only the Tailwind classes the page uses, ~4 KB compressed), ~225 KB → ~62 KB in flash (1.9.0). After changing classes in `dashboard.html`, regenerate it with `components/wrg_dashboard/tailwind/build_css.sh` (pinned Tailwind standalone CLI, no Node.js) and commit the result; CI (`lint.yaml`) fails while it is outdated.
