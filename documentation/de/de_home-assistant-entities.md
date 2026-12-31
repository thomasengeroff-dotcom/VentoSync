# Home Assistant Entitäten: VentoSync

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_home-assistant-entities.md)


Diese Datei listet die Home-Assistant-Entitäten der VentoSync-Firmware (`ventosync.yaml` und ihre Packages), nach Themen gruppiert.

> [!IMPORTANT]
> **Entitäts-IDs:** Home Assistant bildet die Entitäts-ID aus **Gerätename + Entitätsname** (Umlaute werden zu einfachen Buchstaben: `ü` → `u`). Die IDs unten sind **ohne Geräte-Präfix** angegeben — bei einem Gerät „Wohnzimmer“ heißt der Modus-Select `select.wohnzimmer_luftermodus`, nicht `select.luftermodus`. Die Namen in Anführungszeichen sind die in HA angezeigten Entitätsnamen; die YAML-ID wird nur beim Bearbeiten der Firmware benötigt. ESPHome-Text-Sensoren (`text_sensor` im YAML) legt Home Assistant in der Domain **`sensor`** an — daher `sensor.automatik_status`, nicht `text_sensor.automatik_status`.
>
> Entitäten, die fehlende Hardware voraussetzen, sind in den reduzierten Varianten ausgeblendet (`internal: true`): die CO2-Werte in allen Varianten ohne Sensorboard (SCD43 / SGP41 + SHT45), also `radar_only`, `NTConly` und den `nosensor`-Varianten; NTC- und Effizienzsensoren in den `nosensor`-Varianten (`nosensor`, `v2_nosensor`, `nosensor_btproxy`). Die Radar-Entitäten gibt es nur in `ventosync.yaml` und `ventosync_radar_only.yaml`.

> [!NOTE]
> **Raumweite** Einstellungen teilen alle Geräte des Raums per ESP-NOW. Ein Gerät übernimmt einen Wert von einem anderen Gerät nur innerhalb des hier genannten Bereichs (HA-Slider-Bereich); seit *1.1.6* gilt das für jede raumweite Zahl, vorher wurde der CO2-Grenzwert bis 5000 ppm und der Feuchte-Grenzwert ab 0 % übernommen. Die Liste der raumweiten Einstellungen mit ihren Bereichen steht in `components/ventilation_logic/room_settings.h`.

## 1. Steuerung & Betriebsmodus

* **`fan.ventosync_hrv`** („VentoSync HRV“, YAML-ID `ventosync_hrv_fan`)
  * *Typ:* Fan (10 Geschwindigkeitsstufen, Presets = Betriebsmodi)
  * *Dokumentation:* Standard-Fan-Entität für Dashboards und Sprachassistenten: Ein/Aus (raumweit, *Ein* stellt den zuletzt aktiven Modus wieder her), 10 Stufen (10 % … 100 % = Stufe 1 … 10; in der Smart-Automatik startet eine Stufenänderung die Übersteuerung), Preset = Betriebsmodus (die vier aktiven Modi; `Aus` = Fan ausgeschaltet).
* **`select.luftermodus`** („Lüftermodus“, YAML-ID `luefter_modus`)
  * *Typ:* Select
  * *Dokumentation:* Betriebsmodus: `Smart-Automatik`, `Wärmerückgewinnung`, `Durchlüften`, `Stoßlüftung`, `Aus` — raumweit. Details: [Betriebsmodi](de_operating-modes.md).
* **`number.lufter_intensitat`** („Lüfter Intensität“, YAML-ID `fan_intensity_display`)
  * *Typ:* Number (1–10)
  * *Dokumentation:* Manuelle Lüfterstufe. In der Smart-Automatik zeigt sie die Stufe der Automatik; eine Änderung (hier oder im Web-Dashboard) startet wie die Stufen-Taste die raumweite **Stufen-Übersteuerung** (siehe `number.smart_automatik_ubersteuerung_dauer`).
* **`sensor.lufter_drehzahl`** („Lüfter Drehzahl“, YAML-ID `fan_rpm`)
  * *Typ:* Sensor (RPM, negativ bei Abluft)
  * *Dokumentation:* Mit *Lüftertyp* AxiRev immer die gemessene Tacho-Drehzahl (0 im Stillstand, unbekannt bei Werten über
    6000 RPM). Mit dem Original-Lüfter: ein plausibler Tacho-Wert, sonst
    geschätzt als Geschwindigkeitsanteil × 4200 RPM (auch bei Werten über 6000 RPM, Störimpulse an einem offenen Tacho-Eingang).
* **`binary_sensor.lufter_storung`** („Lüfter Störung“, YAML-ID `fan_fault`, seit 1.6.0)
  * *Typ:* Binary Sensor (Problem)
  * *Dokumentation:* Aktiv, wenn der AxiRev 126 trotz Vorgabe steht oder viel zu langsam dreht; das Gerät sendet dazu eine Push-Nachricht. Mit dem Original-Lüfter *unbekannt*. Details: [Lüfterüberwachung](de_comfort-and-safety-features.md#-lüfterüberwachung-axirev-126).
* **`sensor.lufter_status`** („Lüfter Status“, YAML-ID `fan_status`, seit 1.6.0)
  * *Typ:* Textsensor (Diagnose)
  * *Dokumentation:* Befund der Lüfterüberwachung im Klartext, z. B. `In Ordnung` oder `Steht still oder kein Drehzahlsignal`.
* **`sensor.lufter_pwm`** („Lüfter PWM“, YAML-ID `fan_pwm_percent`)
  * *Typ:* Sensor (%)
  * *Dokumentation:* Aktuelles PWM-Tastverhältnis (50 % = Stillstand, < 50 % Abluft, > 50 % Zuluft). Die Werte je Stufe
    hängen vom `select.luftertyp` ab.
* **`sensor.lufter_richtung`** („Lüfter Richtung“, YAML-ID `direction_display`)
  * *Typ:* Textsensor
  * *Dokumentation:* Aktuelle Luftrichtung: `Zuluft (Rein)`, `Abluft (Raus)` oder `Stillstand`.
* **`number.durchluften_dauer_min`** („Durchlüften Dauer (min)“, YAML-ID `vent_timer`)
  * *Typ:* Number (0–120 min, Schrittweite 5, Standard 30), raumweit
  * *Dokumentation:* Dauer des manuellen Modus `Durchlüften`; danach kehrt der Raum in den vorherigen Modus zurück (seit 1.8.0, davor immer `Wärmerückgewinnung`). **0 = Dauerbetrieb** ohne Zeitbegrenzung. Wird von `Stoßlüftung` (fester 15/105-min-Zyklus) und vom automatischen Sommer-Bypass nicht verwendet.

## 2. Smart-Automatik (Sensor-gesteuerte Regelung)

* **`number.smart_automatik_co2_grenzwert`** („Smart-Automatik: CO2 Grenzwert“, YAML-ID `auto_co2_threshold`)
  * *Typ:* Number (400–2000 ppm, Schrittweite 50, Standard 1000), raumweit
  * *Dokumentation:* CO2-Sollwert des PID-Reglers. Die CO2-Regelung ist in der Smart-Automatik immer aktiv und hat Vorrang vor der Feuchte.
* **`number.smart_automatik_feuchte_grenzwert`** („Smart-Automatik: Feuchte Grenzwert“, YAML-ID `auto_humidity_threshold`)
  * *Typ:* Number (40–100 %, Schrittweite 5, Standard 60), raumweit
  * *Dokumentation:* Relative Feuchte, ab der die Lüftung hochregelt (unterdrückt, wenn die Außenluft feuchter ist — Enthalpie-Schutz).
* **`number.smart_automatik_min_lufterstufe`** („Smart-Automatik Min Lüfterstufe“, YAML-ID `automatik_min_luefterstufe`)
  * *Typ:* Number (1–3, Standard 2), raumweit
  * *Dokumentation:* Grundlüftung (Schimmelschutz) — die Automatik unterschreitet diese Stufe nie.
* **`number.smart_automatik_max_lufterstufe`** („Smart-Automatik Max Lüfterstufe“, YAML-ID `automatik_max_luefterstufe`)
  * *Typ:* Number (5–10, Standard 7), raumweit
  * *Dokumentation:* Obergrenze (z. B. Lärmschutz) für die Automatik. Begrenzt keine Stufen-Übersteuerung (Stufen-Taste).
* **`sensor.automatik_ubersteuerung_restzeit`** („Automatik-Übersteuerung Restzeit“, YAML-ID `auto_override_remaining`)
  * *Typ:* Sensor (min, Aktualisierung alle 30 s), raumweiter Zustand
  * *Dokumentation:* Restzeit der in der Smart-Automatik gestarteten Übersteuerung – per Stufen-Taste, Slider `Lüfter Intensität`, Geschwindigkeit der Fan-Entität oder Web-Dashboard (raumweit). `0` = die Automatik regelt. Ein Moduswechsel beendet sie vorzeitig. Siehe [📄 Smart-Automatik Logik](de_smart-automatic-logic.md#7-stufen-übersteuerung-stufen-taste).
* **`number.smart_automatik_sommerkuhlung_schwelle`** („Smart-Automatik: Sommerkühlung Schwelle“, YAML-ID `auto_summer_cooling_threshold`)
  * *Typ:* Number (18–30 °C, Standard 22), Konfiguration, raumweit (seit 0.10.54)
  * *Dokumentation:* Innentemperatur, ab der der Sommer-Bypass (freie Kühlung per `Durchlüften`) starten darf. Wird wie die übrigen Smart-Automatik-Slider per ESP-NOW abgeglichen, sodass alle Geräte eines Raums den Bypass bei derselben Temperatur starten. Details: [Smart-Automatik Logik](de_smart-automatic-logic.md).
* **`number.smart_automatik_ubersteuerung_dauer`** („Smart-Automatik: Übersteuerung Dauer“, YAML-ID `auto_override_duration`)
  * *Typ:* Number (30–300 min, Schrittweite 5, Standard 60), Konfiguration, raumweit
  * *Dokumentation:* Wie lange eine in der Smart-Automatik gewählte Stufe (Stufen-Taste, HA-Slider / Fan-Geschwindigkeit, Web-Dashboard) die Automatik übersteuert. Gilt ab der nächsten Übersteuerung; eine laufende behält ihre Restzeit. Siehe [📄 Smart-Automatik Logik](de_smart-automatic-logic.md#7-stufen-übersteuerung-stufen-taste).
* **`switch.nachtbetrieb`** („Nachtbetrieb“, YAML-ID `night_switch`, seit 1.8.0)
  * *Typ:* Switch (Standard aus), Konfiguration, raumweit
  * *Dokumentation:* Begrenzt die Smart-Automatik zwischen `Nacht Beginn` und `Nacht Ende` auf `Nacht Stufe`. Siehe [📄 Smart-Automatik Logik](de_smart-automatic-logic.md#11-nachtbetrieb-seit-180).
* **`number.nacht_stufe`** („Nacht Stufe“, YAML-ID `night_level`, seit 1.8.0)
  * *Typ:* Number (1–5, Standard 3), Konfiguration, raumweit
  * *Dokumentation:* Höchste Stufe der Automatik in der Nacht. Liegt sie unter der Mindeststufe, gilt nachts sie.
* **`time.nacht_beginn`** / **`time.nacht_ende`** („Nacht Beginn“ / „Nacht Ende“, YAML-IDs `night_start` / `night_end`, seit 1.8.0)
  * *Typ:* Time (Standard 22:00 / 06:00), Konfiguration, raumweit
  * *Dokumentation:* Zeitraum des Nachtbetriebs in Ortszeit, auch über Mitternacht. Gleiche Zeiten = keine Begrenzung.
* **`number.radar_lufter_anpassung`** („Radar Lüfter-Anpassung“, YAML-ID `auto_presence_slider`)
  * *Typ:* Number (-5 … +5, `0` = aus), Konfiguration, raumweit
  * *Dokumentation:* Stufen, die in den **manuellen** Modi zur Grundstufe addiert werden, solange irgendwo im Raum Radar-Anwesenheit erkannt wird (LD2450 eines beliebigen Geräts, per ESP-NOW geteilt). Ohne Anwesenheit keine Anpassung, in der Smart-Automatik nie.

**Eingänge aus Home Assistant** (müssen in HA existieren; die Firmware liest sie, legt sie aber nicht an): `sensor.outdoor_humidity` (relative Außenfeuchte für den Enthalpie-Schutz), optional `sensor.outdoor_temperature` (Referenz für die [Außentemperatur](de_heat-recovery-and-efficiency.md#außentemperatur-seit-170), seit 1.7.0) und `binary_sensor.sommerbetrieb` (Sommerbetrieb-Schalter für den Sommer-Bypass; muss seit 1.1.10 beim Master des Raums ankommen).

### Klima-Koordination (Smart Climate Control)

Modifikator für die `Smart-Automatik`, solange die Raumklimaanlage aktiv ist. Vollständige Beschreibung: [📄 Intelligente Klimaanlagen-Koordination](de_smart-climate-control.md).

* **`switch.klima_koordination`** („Klima-Koordination“, YAML-ID `smart_climate_control`)
  * *Typ:* Switch (Konfiguration, persistent), raumweit
  * *Dokumentation:* Aktiviert die HVAC-Koordination für den ganzen Raum. Solange Home Assistant die Klimaanlage als aktiv meldet (API-Action `set_ac_active`, an ein beliebiges Gerät des Raums), wechselt die Automatik auf eine reine CO2-Regelung mit gelockertem Sollwert, Stufenbegrenzung und erzwungener Wärmerückgewinnung. Standard: aus.
* **`number.klima_koordination_co2_grenzwert`** („Klima-Koordination: CO2 Grenzwert“, YAML-ID `hvac_co2_threshold`)
  * *Typ:* Number (800–1500 ppm, Standard 1200), Konfiguration, raumweit
  * *Dokumentation:* Gelockerter CO2-Sollwert bei aktiver Klimaanlage; zugleich Freigabeschwelle des CO2-Notfalls.
* **`number.klima_koordination_max_lufterstufe`** („Klima-Koordination: Max Lüfterstufe“, YAML-ID `hvac_max_fan_level`)
  * *Typ:* Number (1–5, Standard 3), Konfiguration, raumweit
  * *Dokumentation:* Harte Stufen-Obergrenze bei aktiver Klimaanlage.
* **`number.klima_koordination_co2_notfallgrenze`** („Klima-Koordination: CO2 Notfallgrenze“, YAML-ID `hvac_emergency_co2`)
  * *Typ:* Number (1200–2000 ppm, Standard 1500), Konfiguration, raumweit
  * *Dokumentation:* CO2-Wert, ab dem die normale Automatik unabhängig vom Klima-Status greift (mindestens 100 ppm über dem gelockerten Sollwert).
* **`sensor.klima_koordination_status`** („Klima-Koordination Status“, YAML-ID `hvac_status`)
  * *Typ:* Textsensor (Diagnose)
  * *Dokumentation:* `Deaktiviert`, `Inaktiv (kein Smart-Automatik)`, `Bereit (Klima aus)`, `Aktiv (gedrosselt)`, `Notfall (CO2)`, `Notfall (Feuchte)`, `Ausgesetzt (kein CO2-Wert im Raum)`.
* **`binary_sensor.klima_aktiv_ha_signal`** („Klima aktiv (HA-Signal)“, YAML-ID `hvac_ac_active`)
  * *Typ:* Binary-Sensor (Diagnose)
  * *Dokumentation:* Zuletzt von HA an dieses Gerät gesendeter Klima-Status (läuft ohne neue Meldung nach 15 min ab). Der Koordinator berücksichtigt auch den Klima-Status, den ein Peer des Raums erhalten hat.

### Fenstersperre

Raumweiter Lüftungsstopp, solange ein Fenster offen ist. Einrichtung: [📄 Fenstersperre einrichten](de_window-guard-ha-setup.md).

* **`binary_sensor.fenster_offen_ha_signal`** („Fenster offen (HA-Signal)“, YAML-ID `window_locked`)
  * *Typ:* Binary-Sensor (Diagnose)
  * *Dokumentation:* Zuletzt von HA per API-Action `set_window_open` gesendeter Fensterstatus (läuft nach 15 min ab → gilt als geschlossen). Fensterstatus der Peers wird ebenfalls berücksichtigt.
* **`sensor.fenstersperre_aktiv`** („Fenstersperre Aktiv“, YAML-ID `window_guard_status`)
  * *Typ:* Textsensor (`Ja` / `Nein`)
  * *Dokumentation:* Resultierende raumweite Sperre (greift nach 5 s „offen“).
* **`switch.fenstersperre_ignorieren`** („Fenstersperre ignorieren“, YAML-ID `ignore_window_guard_switch`)
  * *Typ:* Switch (Konfiguration, persistent, pro Gerät)
  * *Dokumentation:* Nimmt dieses Gerät von der Fenstersperre aus.

## 3. Sensordaten & Klima

### Kombinierte & berechnete Werte
* **`sensor.effektiver_co2_wert`** („Effektiver CO2 Wert“, YAML-ID `effective_co2`) — CO2 für die Regelung: SCD43 (NDIR); in den `sgp41`-Varianten das CO2-Äquivalent des SGP41-VOC-Index.
* **`sensor.co2_bewertung`** („CO2 Bewertung“, YAML-ID `effective_co2_bewertung`) — qualitative Einstufung des CO2-Werts.
* **`sensor.wrg_effizienz`** („WRG Effizienz“, YAML-ID `heat_recovery_efficiency`) — gemessener WRG-Wirkungsgrad (%), Mittelwert der letzten 5 Zuluft-Phasen (seit 1.5.1), außerhalb des WRG-Betriebs *unbekannt*, siehe [Wärmerückgewinnung & Effizienz](de_heat-recovery-and-efficiency.md).
* **`sensor.wrg_effizienz_zyklus`** („WRG Effizienz (Zyklus)“) / **`sensor.wrg_energie_zyklus`** („WRG Energie (Zyklus)“) — Wirkungsgrad und rückgewonnene Energie (Wh) des letzten Push-Pull-Zyklus.
* **`sensor.temp_zuluft_nach_wrg`** („Temp. Zuluft (nach WRG)“, YAML-ID `temp_zuluft_wrg`, seit 0.10.51) — Temperatur der Luft, die nach dem Keramikspeicher in den Raum strömt: Mittelwert des Innen-NTC über die letzte Zuluft-Phase, aktualisiert am Ende jeder Zuluft-Phase im WRG-Betrieb (auch Smart-Automatik), in den übrigen Modi *unbekannt*. Seit 1.7.1 um den Anteil `Außenfühler Wärmeeinfluss` korrigiert. Zusammen mit Außen- und Abluft zeigt sie, was die Wärmerückgewinnung bringt, siehe [Wärmerückgewinnung & Effizienz](de_heat-recovery-and-efficiency.md#zulufttemperatur-nach-wrg).
* **`sensor.wrg_referenz_messpunkt`** („WRG Referenz-Messpunkt“, YAML-ID `wrg_reference_sensor`) — Referenz der Wirkungsgrad-Messung; meldet immer `NTC Sensoren` (Diagnose, eine andere Quelle wird nicht verwendet).

### Automatik-Status & Ereignis (seit 0.10.38)
* **`sensor.automatik_status`** („Automatik-Status“, YAML-ID `automatik_status`) — was der Lüfter gerade macht und warum, z. B. `CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5`, `NOx-Stoßlüftung: Index 85 → Stufe 7`, `CO2-Intensivlüftung: 1250 ppm (Ziel 800) → Stufe 7` (1.4.0), `Pausiert: Fenster offen`, `Manuell: Wärmerückgewinnung → Stufe 5`, `Frostschutz (-12,0 °C außen): Stoßlüftung auf 5 min verkürzt → Stufe 1` (1.3.0). Siehe [Smart-Automatik Logik §9](de_smart-automatic-logic.md#9-automatik-status-automatik-grund--ha-ereignis-seit-01038).
* **`sensor.automatik_grund`** („Automatik-Grund“, YAML-ID `automatik_grund`) — Grund als stabiler Schlüssel: `aus`, `urlaub`, `fenster`, `frostschutz` (1.3.0), `manuell`, `nox`, `co2_intensivlueftung` (1.4.0), `co2_notfall`, `schimmelschutz`, `uebersteuerung`, `keine_daten`, `co2`, `feuchte`, `grundlueftung`.
* **`event.luftung_ereignis`** („Lüftung Ereignis“, YAML-ID `lueftung_ereignis`) — HA-Ereignis-Entität: löst mit dem neuen Grund-Schlüssel aus, sobald er 30 s besteht, und sofort mit `nox_abbruch_aussenluft` / `nox_abbruch_max_dauer`, wenn eine NOx-Stoßlüftung abgebrochen wird.

### CO2-Intensivlüftung (seit 1.4.0)
Drei **raumweite** Einstellungen (Konfiguration, gespeichert) der Smart-Automatik: Bleibt der CO2-Wert trotz hoher Lüfterstufe zu hoch, lüftet der Raum ohne Wärmerückgewinnung in eine Richtung. Ablauf und Zusammenspiel: [Smart-Automatik Logik §10](de_smart-automatic-logic.md#10-co2-intensivlüftung-seit-140).
* **`number.co2_intensivluftung_startwert`** („CO2-Intensivlüftung: Startwert“, YAML-ID `co2_boost_start`) — CO2-Wert, ab dem sie startet, wenn er 15 min lang trotz hoher Stufe überschritten bleibt, 1000–2000 ppm, Schritt 50, Standard 1200.
* **`number.co2_intensivluftung_zielwert`** („CO2-Intensivlüftung: Zielwert“, YAML-ID `co2_boost_target`) — CO2-Wert, bei dem sie endet, 600–950 ppm, Schritt 50, Standard 800.
* **`number.co2_intensivluftung_hochstdauer`** („CO2-Intensivlüftung: Höchstdauer“, YAML-ID `co2_boost_duration`) — spätestes Ende, 30–120 min, Schritt 5, Standard 60; danach mindestens 30 min Wärmerückgewinnung.

### NOx-Stoßlüftung (seit 0.10.38)
* **`switch.nox_stossluftung`** („NOx-Stoßlüftung“, YAML-ID `nox_boost_switch`) — aktiviert die NOx-Stoßlüftung in der Smart-Automatik, **raumweit** (Konfiguration, gespeichert, Standard aus). Alle Varianten haben ihn, damit der Master des Raums mitlüftet.
* **`number.nox_stossluftung_schwelle`** („NOx-Stoßlüftung: Schwelle“, YAML-ID `nox_boost_threshold`) — NOx-Index, der die Stoßlüftung startet, 20–100, Schritt 5, Standard 20 (Konfiguration, pro Gerät, nur `sgp41`-Varianten).

### Hardware-Sensoren
* **SCD43** (Präzisions-CO2, `ventosync` / `ventosync_scd43_only` / `ventosync_v2_scd43_only`): `sensor.scd41_co2`, `sensor.scd41_temperatur`, `sensor.scd41_luftfeuchtigkeit`
* **SGP41 + SHT45 Sensorboard** (nur `ventosync_sgp41` / `ventosync_v2_sgp41`): `sensor.sht45_temperatur`, `sensor.sht45_luftfeuchtigkeit` (Raumtemperatur / -feuchte für die Regelung), `sensor.sgp41_voc_index`, `sensor.sgp41_nox_index` (Sensirion-Index 1–500, 100 bzw. 1 = normal; der VOC-Index speist das CO2-Äquivalent, der NOx-Index die [NOx-Stoßlüftung](#nox-stoßlüftung-seit-01038)), `sensor.sgp41_voc_co2_aquivalent` („SGP41 VOC CO2-Äquivalent“, VOC-Index abgebildet auf 400–2200 ppm, speist `Effektiver CO2 Wert`)
* **`binary_sensor.co2_sensor_storung`** („CO2-Sensor Störung“, SCD43-Varianten) / **`binary_sensor.voc_sensor_storung`** („VOC-Sensor Störung“, `sgp41`-Varianten), YAML-ID `air_sensor_fault`, seit 1.1.9 — aktiv, wenn der Sensor dieses Geräts 5 Minuten lang keinen gültigen Wert liefert (im Betrieb etwa 7 Minuten nach dem Ausfall). In Varianten ohne Sensorboard gibt es die Entität nicht. Läuft eine Sensor-Variante ohne angeschlossenes Board, bleibt sie dauerhaft aktiv.
* **`binary_sensor.temperatur_feuchtesensor_storung`** („Temperatur-/Feuchtesensor Störung“, YAML-ID `climate_sensor_fault`, nur `sgp41`-Varianten, seit 1.6.0) — dasselbe für den SHT45. Seit 1.6.0 schickt das Gerät bei jedem Sensorausfall auch eine [Push-Nachricht](de_comfort-and-safety-features.md#-sensorausfall--feuchte-warnung).
* **`binary_sensor.hohe_luftfeuchtigkeit`** („Hohe Luftfeuchtigkeit“, YAML-ID `humidity_alarm`, Varianten mit Sensorplatine, seit 1.6.0) — [Feuchte-Warnung](de_comfort-and-safety-features.md#-sensorausfall--feuchte-warnung): aktiv, wenn die Raumfeuchte 2 Stunden lang zu hoch war.
* **`number.feuchte_warnung_ab`** („Feuchte-Warnung ab“, YAML-ID `humidity_alarm_threshold`, seit 1.6.0) — Schwelle dafür, 60–85 %, Standard 70 % (Konfiguration, pro Gerät). Unter 5 °C außen gilt sie 5 Punkte niedriger.
* **BMP390** (Präzisions-Luftdruck): `sensor.bmp390_luftdruck`, `sensor.bmp390_temperatur` (Platinentemperatur neben dem Netzteil, deutlich über der Raumtemperatur — kein Raumsensor)
* **NTC-Thermistoren** (Luft im Rohr): `sensor.temp_abluft_innen` („Temp. Abluft (Innen)“), `sensor.temp_zuluft_aussen` („Temp. Zuluft (Außen)“), dazu die Diagnosewerte `…_raw`
* **`sensor.aussentemperatur`** („Außentemperatur“, YAML-ID `outdoor_temp`, seit 1.7.0) — Referenz aus Home Assistant oder der um die Raumwärme korrigierte Außen-NTC, siehe [Außentemperatur](de_heat-recovery-and-efficiency.md#außentemperatur-seit-170). `sensor.temp_zuluft_aussen` bleibt der unkorrigierte Messwert. In `nosensor`-Varianten ausgeblendet.
* **`sensor.aussentemperatur_quelle`** („Außentemperatur Quelle“, YAML-ID `outdoor_temp_source`, seit 1.7.0, Diagnose) — `Home Assistant`, `Außenfühler, korrigiert`, `Außenfühler` oder `Kein Messwert`.
* **`number.aussenfuhler_warmeeinfluss`** („Außenfühler Wärmeeinfluss“, YAML-ID `outdoor_sensor_share`, seit 1.7.0) — Anteil der Raumwärme im Messwert des Außen-NTC, 0–60 %, Standard 0 = keine Korrektur (Konfiguration, pro Gerät). Mit Referenz lernt das Gerät den Wert selbst.

## 4. Radar / Anwesenheit (HLK-LD2450)

Nur in den Varianten mit Radar (`ventosync` / `ventosync_radar_only`).

* **`binary_sensor.radar_anwesenheit`** („Radar Anwesenheit“) — Anwesenheit erkannt
* `binary_sensor.radar_bewegung` („Radar Bewegung“), `binary_sensor.radar_stillstand` („Radar Stillstand“), `sensor.radar_anzahl_ziele` („Radar Anzahl Ziele“)

## 5. Wartung & Hardware

* **`binary_sensor.filterwechsel_alarm`** („Filterwechsel Alarm“, YAML-ID `filter_change_alarm`) — aktiv nach 8.760 Lüfter-Betriebsstunden oder 3 Jahren seit dem letzten Filterwechsel. Einrichtung: [Filterwechsel-Alarm](de_filter-change-alarm-ha-setup.md).
* **`binary_sensor.filter_bald_faellig`** („Filter bald fällig“, YAML-ID `filter_change_soon`) *(1.8.0)* — aktiv in den letzten 14 Tagen vor dem Filterwechsel; dazu kommt einmal eine Push-Nachricht.
* **`sensor.filter_betriebstage`** („Filter Betriebstage“, YAML-ID `filter_operating_days_sensor`) — Betriebstage seit dem letzten Filterwechsel (Diagnose).
* **`button.filterwechsel_reset`** („Filterwechsel (Reset)“, YAML-ID `filter_reset_btn`) — setzt den Zähler nach dem Filtertausch zurück (Konfiguration).
* **`button.esp_neustart_erzwingen`** („ESP Neustart erzwingen“, YAML-ID `force_restart_button`) — startet den ESP32 neu (Konfiguration).
* **`number.maximale_led_helligkeit`** („Maximale LED Helligkeit“, YAML-ID `led_max_brightness_config`) — maximale Panel-LED-Helligkeit, 5–100 % (Standard 80 %), raumweit.
* **`switch.kindersicherung`** („Kindersicherung“, YAML-ID `child_lock_switch`) — sperrt die Tasten dieses Geräts (Konfiguration, persistent). Siehe [Komfort & Sicherheit](de_comfort-and-safety-features.md#-kindersicherung-child-protection-mode).

Die Panel-LEDs selbst steuert die Firmware; sie sind **keine** Light-Entitäten in HA.

**Bluetooth-Proxy (experimentell, nur `ventosync_nosensor_btproxy.yaml`):**

* **`switch.bluetooth_proxy`** („Bluetooth Proxy“, YAML-ID `bt_proxy_switch`) — schaltet den Home-Assistant-Bluetooth-Proxy dieses Geräts ein/aus (Konfiguration, persistent, Standard aus, pro Gerät). Aus gibt den BLE-Stack frei (RAM, Funkzeit). Siehe [Bluetooth-Proxy](de_bluetooth-proxy.md).

## 6. Urlaubsmodus

* **`select.urlaubsmodus_betriebsmodus`** („Urlaubsmodus Betriebsmodus“) — Modus während des Urlaubs (Standard `Stoßlüftung`), Konfiguration, raumweit.
* **`number.urlaubsmodus_intensitat`** („Urlaubsmodus Intensität“) — Stufe während des Urlaubs (1–10, Standard 1), Konfiguration, raumweit.
* Geschaltet über den HA-Helper `input_boolean.ventosync_vacation_mode` (Substitution `vacation_sensor_id`); der Master schaltet den Raum. Einrichtung: [Urlaubsmodus](de_vacation-mode-ha-setup.md).

## 7. Einrichtung, Netzwerk & Diagnose

(Hauptsächlich für die Erstkonfiguration nach dem Einbau der Hardware.)

* **`number.id_stockwerk`**, **`number.id_raum`**, **`number.id_gerat`** („ID Stockwerk“ / „ID Raum“ / „ID Gerät“, Konfiguration) — Stockwerk- (0–9), Raum- (0–10) und Geräte-ID (1–25), Standard jeweils 1; Stockwerk oder Raum 0 nicht verwenden (keine Peer-Suche). Geräte mit gleichem Stockwerk + Raum bilden eine Raumgruppe; Geräte-ID 1 ist der Master.
* **`text.geratename`** („Gerätename“, Konfiguration, *0.10.60*) — sprechender Gerätename, z. B. `VentoSync - DG Büro` (max. 31 Byte, leer = keiner, im NVS gespeichert). Das Web-Dashboard zeigt ihn als Titel und auf den Gerätekarten, und das Gerät sendet ihn per ESP-NOW (Protokoll v16) an die Geräte seines Raums, sodass auch deren Dashboards ihn zeigen. Den Namen aus der Geräteverwaltung von HA kann das Gerät nicht lesen — hier oder im Web-Dashboard (*Gerätekonfiguration*) eintragen.
* **`select.gerate_phase_a_b`** („Geräte-Phase (A|B)“, YAML-ID `config_phase`) — Phase A beginnt mit Zuluft, Phase B mit Abluft (Push-Pull-Paare brauchen je eines).
* **`select.luftertyp`** („Lüftertyp“, YAML-ID `config_fan_type`, Konfiguration, *1.1.0*) — der in diesem Gerät eingebaute
  Lüfter: `VentoMaxx Original (ebm-papst 4412)` (Standard) oder `ebm-papst AxiRev 126`. Bestimmt die PWM-Kennlinie, die
  Luftmenge je Stufe und den Volumenstrom für die zurückgewonnene Energie. Pro Gerät (im NVS gespeichert, nicht raumweit) und
  wird von *Auf Standardwerte zurücksetzen* nicht verändert. Profile: [Hardware & Verkabelung → Lüftertypen](de_hardware-and-wiring.md#lüftertypen-lüftertyp).
* **`button.auf_standardwerte_zurucksetzen`** („Auf Standardwerte zurücksetzen“, Konfiguration) — setzt Stockwerk-, Raum- und Geräte-ID sowie die Phase zurück; das Web-Dashboard bietet danach wieder den Einrichtungs-Assistenten an (0.10.56).
* **`update.firmware_update`** („Firmware Update“) — neue GitHub-Releases; das Installieren von hier behält alle Einstellungen. Das Web-Dashboard bietet dasselbe Update seit *1.2.0* an. Nach dem Update von ≤ 1.1.x auf 1.2.0 bittet Home Assistant einmal je Gerät um die Bestätigung, dass die Verschlüsselung entfernt wurde (README *OTA-Sicherheit*).
* **`button.force_espnow_discovery`** („Force ESPNOW Discovery“, Diagnose) — sucht nach Peers des Raums.
* **`number.sync_intervall`** („Sync Intervall“, YAML-ID `sync_interval_config`) — Heartbeat-Intervall des Masters über ESP-NOW, raumweit (1–5 min, Standard 1; bis *0.11.2* 1–360 min — bei längeren Intervallen liefen Peers zwischen zwei Heartbeats ab, größere gespeicherte oder empfangene Werte werden auf 5 min gesenkt).
* **`sensor.gerate_konfiguration`** („Geräte-Konfiguration“), **`sensor.id_stockwerk`**, **`sensor.id_raum`**, **`sensor.id_gerat`** — aktive IDs und Phase (Diagnose).
* **`sensor.esp_now_peers`** („ESP-NOW Peers“) und **`switch.esp_now_peerprufung`** („ESP-NOW Peerprüfung“) — bekannte Peers des Raums; die Peerprüfung übersteht seit *1.0.0* einen Neustart.
* System: `sensor.wlan_signal`, `sensor.wlan_kanal`, `sensor.laufzeit`, `sensor.freier_speicher_ram`, `sensor.watchdog_restarts`, `sensor.internal_esp32_c6_temperature`, `sensor.ip_adresse`, `sensor.wlan_ssid`, `sensor.esphome_version`, `sensor.projektversion`, `update.firmware_update`.
  `sensor.watchdog_restarts` („Watchdog Restarts“) zählt die vom Brain-Freeze-Watchdog erzwungenen Neustarts
  (Hauptschleife 10 min still); im NVS gespeichert, alle 60 s veröffentlicht.

## 8. Flash-Speicher & Lebensdauer (NVS)

Um den Flash-Speicher des ESP32 vor vorzeitigem Verschleiß zu schützen, werden hochfrequente Daten im RAM gepuffert:

* **Filter-Betriebsstunden:** höchstens alle **8 Stunden** in den NVS geschrieben (nach einem plötzlichen Stromausfall gehen höchstens die letzten 8 h Laufzeit verloren).
* **Einstellungen** (Modus, Slider, Schalter): werden bei Änderung gespeichert.
