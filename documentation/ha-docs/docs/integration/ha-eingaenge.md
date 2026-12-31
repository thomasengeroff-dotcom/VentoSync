---
title: Eingänge aus Home Assistant
sidebar_label: Eingänge aus HA
---

Drei Werte **liest** die Firmware aus Home Assistant. Sie müssen in Home Assistant unter genau dieser Entitäts-ID existieren; die Firmware legt sie nicht an. Fehlt ein Eingang, läuft die Lüftung trotzdem — die jeweilige Funktion fällt dann sicher aus.

| Entitäts-ID | Typ | Zweck | Ohne den Eingang |
| --- | --- | --- | --- |
| [`sensor.outdoor_humidity`](#sensoroutdoor_humidity) | Sensor (% rF) | Enthalpie-Schutz der Entfeuchtung, Schimmelschutz | keine Feuchte-Regelung und kein Schimmelschutz (CO2-Regelung läuft weiter) |
| [`sensor.outdoor_temperature`](#sensoroutdoor_temperature) | Sensor (°C), seit 1.7.0 | Referenz für die Außentemperatur, u. a. für den Frostschutz | das Gerät nimmt seinen Außenfühler |
| [`binary_sensor.sommerbetrieb`](#binary_sensorsommerbetrieb) | Binary Sensor | Freigabe des Sommer-Bypasses | kein Sommer-Bypass |
| [`input_boolean.ventosync_vacation_mode`](#input_booleanventosync_vacation_mode) | Schalter-Helfer | Urlaubsmodus für alle Geräte | kein Urlaubsmodus |

Die Eingänge gelten für alle VentoSync-Geräte gemeinsam (eine Entität für das ganze Haus). Sie sind in der Firmware `internal` und erscheinen nicht als Geräte-Entitäten.

---

## sensor.outdoor_humidity

Relative Außenluftfeuchte in %. Mit der Außentemperatur berechnet die Firmware daraus die absolute Außenfeuchte und entfeuchtet nur, wenn die Außenluft trockener ist als die Raumluft.

**Aus einer Wetter-Integration** (z. B. Met.no):

```yaml
# configuration.yaml
template:
  - sensor:
      - name: "Outdoor Humidity"
        unique_id: outdoor_humidity
        unit_of_measurement: "%"
        device_class: humidity
        state_class: measurement
        state: "{{ state_attr('weather.forecast_home', 'humidity') }}"
```

**Aus einem eigenen Außensensor:**

```yaml
template:
  - sensor:
      - name: "Outdoor Humidity"
        unique_id: outdoor_humidity
        unit_of_measurement: "%"
        device_class: humidity
        state_class: measurement
        state: "{{ states('sensor.balkon_luftfeuchtigkeit') }}"
        availability: "{{ has_value('sensor.balkon_luftfeuchtigkeit') }}"
```

:::note Entitäts-ID prüfen
Der Name „Outdoor Humidity“ ergibt die ID `sensor.outdoor_humidity`. Heißt der Sensor anders, die ID unter *Einstellungen → Entitäten* anpassen — oder in der Firmware `entity_id:` in `packages/integration/homeassistant.yaml` ändern.
:::

---

## sensor.outdoor_temperature

Außentemperatur in °C, optional (seit 1.7.0). Der Außenfühler im Gerät liest in der Wärmerückgewinnung mehrere Grad zu warm. Mit dieser Referenz arbeitet das Gerät mit der richtigen Temperatur und gleicht seinen Fühler ab, für Zeiten ohne Home Assistant. Geeignet sind der Außenfühler der Heizung oder ein Wetterdienst (`state_attr('weather.forecast_home', 'temperature')`).

```yaml
template:
  - sensor:
      - name: "Outdoor Temperature"
        unique_id: outdoor_temperature
        unit_of_measurement: "°C"
        device_class: temperature
        state_class: measurement
        state: "{{ states('sensor.heizung_aussentemperatur') }}"
        availability: "{{ has_value('sensor.heizung_aussentemperatur') }}"
```

Hintergrund und Abgleich ohne Home Assistant: [Außentemperatur](https://github.com/thomasengeroff-dotcom/VentoSync/blob/master/documentation/de/de_heat-recovery-and-efficiency.md#außentemperatur-seit-170).

---

## binary_sensor.sommerbetrieb

Gibt den Sommer-Bypass der Smart-Automatik frei. Wann „Sommer“ ist, entscheidet Home Assistant — z. B. nach Jahreszeit und Außentemperatur. Ist der Sensor `off` oder fehlt er, bleibt die Wärmerückgewinnung aktiv (sichere Seite). Wird er vorübergehend `unavailable`, gilt der zuletzt empfangene Wert weiter.

Seit 1.1.10 entscheidet der **Master** (Gerät 1) über den Bypass des ganzen Raums. Der Wert muss also bei ihm ankommen: Der Master braucht eine Verbindung zu Home Assistant. Nur ein Gerät ohne erreichbaren Master entscheidet selbst.

```yaml
# configuration.yaml — Sommer: April bis Oktober und außen wärmer als 18 °C
template:
  - binary_sensor:
      - name: "Sommerbetrieb"
        unique_id: sommerbetrieb
        state: >
          {{ now().month in [4, 5, 6, 7, 8, 9, 10]
             and states('sensor.aussentemperatur') | float(0) > 18 }}
        delay_off:
          minutes: 30
```

`delay_off` verhindert, dass der Bypass bei Temperaturschwankungen um 18 °C ständig an- und ausgeht. Der Bypass selbst startet erst, wenn zusätzlich der Raum wärmer als `Smart-Automatik: Sommerkühlung Schwelle` und die Außenluft kühler als der Raum ist — siehe [Sommerkühlung](../entitaeten/smart-automatik.md#sommerkühlung-schwelle).

:::tip Manuell schalten
Wer den Sommerbetrieb selbst bestimmen möchte, legt statt der Vorlage einen Schalter-Helfer an und bildet ihn per Vorlage auf `binary_sensor.sommerbetrieb` ab:

```yaml
template:
  - binary_sensor:
      - name: "Sommerbetrieb"
        unique_id: sommerbetrieb
        state: "{{ is_state('input_boolean.sommerbetrieb_lueftung', 'on') }}"
```
:::

---

## input_boolean.ventosync_vacation_mode

Schaltet den [Urlaubsmodus](../entitaeten/urlaubsmodus.md) aller Geräte.

```yaml
# configuration.yaml
input_boolean:
  ventosync_vacation_mode:
    name: "VentoSync Urlaubsmodus"
    icon: mdi:palm-tree
```

| Zustand | Wirkung |
| --- | --- |
| `on` | Urlaubsmodus beginnt (jeder Raum über seinen Master). |
| `off` | Vorheriger Zustand wird wiederhergestellt. |
| umgeschaltet, während ein Gerät aus war | Das Gerät holt die Änderung nach dem Start nach (seit 1.1.8). |
| `unavailable` / `unknown` | keine Änderung — ein HA-Neustart beendet den Urlaub nicht. |

Eine andere Entitäts-ID lässt sich beim Kompilieren mit der Substitution `vacation_sensor_id` setzen.

---

## Uhrzeit

Home Assistant ist als Zeitquelle der Geräte eingerichtet, zusätzlich SNTP aus dem Internet. Beide stellen dieselbe Geräteuhr, mit der der [Nachtbetrieb](../entitaeten/smart-automatik.md#nachtbetrieb) (seit 1.8.0) und die Kalenderfrist des Filteralarms (3 Jahre) rechnen. Mit Home Assistant gilt dessen Zeitzone, sonst die deutsche Zeit. Für den Filteralarm gilt: nur ohne Home Assistant **und** ohne Internetzugang greift allein die Betriebsstunden-Grenze.
