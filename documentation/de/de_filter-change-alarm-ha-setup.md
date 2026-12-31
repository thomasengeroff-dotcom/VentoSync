# 🧹 Filterwechsel-Alarm & Home Assistant Setup

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_filter-change-alarm-ha-setup.md)


VentoSync verfügt über eine intelligente, prädiktive Filterüberwachung, um dauerhaft optimalen Luftdurchsatz, Motorschutz und maximale Lufthygiene zu gewährleisten.

---

## ⚙️ Filter-Überwachungslogik

Das System trackt automatisch die Betriebsstunden (Zeit in jedem Modus außer `Aus`, einschließlich der Pausen der `Stoßlüftung`) und löst einen Alarm aus, wenn:

- **Betriebsstunden > 365 Tage** (8760h Laufzeit), oder
- **Kalenderzeit > 3 Jahre** seit dem letzten Filterwechsel.

**Erinnerung vorab** *(1.8.0)*: 14 Tage bevor eine der beiden Grenzen erreicht ist, schickt das Gerät eine Push-Nachricht über `notify.notify` („Der Filter ist in etwa 14 Tagen fällig …“). Sie kommt einmal pro Filter; ist Home Assistant gerade nicht erreichbar, wird sie nachgeholt. Dafür muss dem Gerät in Home Assistant erlaubt sein, Aktionen auszuführen (*ESPHome → Konfigurieren*). Den fälligen Wechsel selbst meldet weiterhin der Alarm, siehe Automation unten.

**Verfügbare Entitäten:**

| Entität | Typ | Beschreibung |
| --- | --- | --- |
| `binary_sensor.filterwechsel_alarm` | Binary Sensor | `ON` = Filterwechsel empfohlen |
| `binary_sensor.filter_bald_faellig` | Binary Sensor | `ON` = Filterwechsel in höchstens 14 Tagen fällig |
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
