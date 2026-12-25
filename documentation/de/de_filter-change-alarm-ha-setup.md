# 🧹 Filterwechsel-Alarm & Home Assistant Setup

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_filter-change-alarm-ha-setup.md)


VentoSync verfügt über eine intelligente, prädiktive Filterüberwachung, um dauerhaft optimalen Luftdurchsatz, Motorschutz und maximale Lufthygiene zu gewährleisten.

---

## ⚙️ Filter-Überwachungslogik

Das System trackt automatisch die Betriebsstunden (Zeit in jedem Modus außer `Aus`, einschließlich der Pausen der `Stoßlüftung`) und löst einen Alarm aus, wenn:

- **Betriebsstunden > 365 Tage** (8760h Laufzeit), oder
- **Kalenderzeit > 3 Jahre** seit dem letzten Filterwechsel.

**Verfügbare Entitäten:**

| Entität | Typ | Beschreibung |
| --- | --- | --- |
| `binary_sensor.filterwechsel_alarm` | Binary Sensor | `ON` = Filterwechsel empfohlen |
| `sensor.filter_betriebstage` | Sensor | Betriebszeit in Tagen seit letztem Wechsel |
| `button.filterwechsel_reset` | Button | Nach Filterwechsel drücken → setzt Zähler zurück |

**Beispiel: Push-Benachrichtigung via HA Automation**

Füge folgende Automation in deine Home Assistant `configuration.yaml` ein (in `automations.yaml` die erste Zeile `automation:` weglassen). Passe die Entitäts-IDs an — Home Assistant stellt ihnen normalerweise den Gerätenamen voran:

```yaml
automation:
  - alias: "Filterwechsel Benachrichtigung"
    triggers:
      - trigger: state
        entity_id: binary_sensor.filterwechsel_alarm
        to: "on"
    actions:
      - action: notify.mobile_app_<dein_geraet>
        data:
          title: "🧹 Filterwechsel empfohlen"
          message: >-
            Die Lüftungsanlage hat {{ states('sensor.filter_betriebstage') }} Betriebstage
            seit dem letzten Filterwechsel erreicht. Bitte Filter prüfen und wechseln.
          data:
            tag: "filterwechsel"
            importance: high
```

> 💡 **Nach dem Filterwechsel:** Drücke den Button `Filterwechsel (Reset)` in Home Assistant, um die Betriebsstunden und den Kalender-Timer zurückzusetzen.
