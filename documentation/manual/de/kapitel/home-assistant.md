# Home Assistant {: #home-assistant }

Home Assistant ist nicht notwendig. Es ergänzt Fernbedienung, Benachrichtigungen und Funktionen, die Daten von außen
brauchen.

## Gerät einbinden {: #ha-einbinden }

Home Assistant muss mindestens Version **2026.9.0** haben.

1. In Home Assistant *Einstellungen → Geräte & Dienste* öffnen. Neue Geräte erscheinen dort meist von selbst.
2. Andernfalls *Integration hinzufügen → ESPHome* wählen und die IP-Adresse eintragen.
3. Das Gerät hinzufügen und einem Bereich zuordnen. Ein Schlüssel wird nicht abgefragt.

Home Assistant legt beim ersten Verbinden für jedes Gerät selbst einen Schlüssel fest. Danach ist die Verbindung verschlüsselt,
und nur dieses Home Assistant hat Zugriff.

!!! hinweis "Umstieg von Firmware 1.1 oder älter"
    Nach dem Update bittet Home Assistant **einmal je Gerät** um die Bestätigung, dass die Verschlüsselung entfernt wurde. Bis
    dahin ist das Gerät dort nicht verfügbar. Die Lüftung läuft weiter, Entitäten und Automationen bleiben erhalten.

## Bedienung {: #ha-bedienung .neue-seite }

| Entität | Funktion |
|---|---|
| *VentoSync HRV* | Lüfter mit Ein/Aus, 10 Stufen und Betriebsart, auch für Sprachassistenten |
| *Lüftermodus* | Betriebsart |
| *Lüfter Intensität* | Lüfterstufe |
| *Automatik-Status* | Grund für die aktuelle Stufe |
| *Nachtbetrieb*, *Nacht Stufe*, *Nacht Beginn*, *Nacht Ende* | [leise Automatik in der Nacht](#nachtbetrieb) |
| *Filter bald fällig* | Filterwechsel in den nächsten 14 Tagen |
| *Filterwechsel Alarm* | Filter wechseln |
| *Lüfter Störung*, *Lüfter Status* | AxiRev 126 steht oder läuft zu langsam, mit Befund im Klartext |
| *CO2-Sensor Störung* oder *VOC-Sensor Störung* | Sensorplatine liefert seit mindestens 5 Minuten keine Werte |
| *Temperatur-/Feuchtesensor Störung* | wie oben, nur bei der Sensorplatine SGP41 + SHT45 |
| *Hohe Luftfeuchtigkeit* | Luft seit 2 Stunden zu feucht |
| *Außentemperatur*, *Außentemperatur Quelle* | [abgeglichene Außentemperatur](#aussentemperatur) und ihre Herkunft |
| *Firmware Update* | neue Firmware verfügbar |

Eine vollständige Liste der Einstellungen steht im [Anhang](#anhang).

!!! hinweis "HINWEIS"
    Home Assistant stellt den Gerätenamen voran. In den folgenden Beispielen die Entitäts-IDs an die eigene Anlage anpassen.

## Eingänge aus Home Assistant {: #ha-eingaenge .neue-seite }

Diese Entitäten liest VentoSync. Sie müssen genau so heißen und gelten für alle Geräte im Haus.

| Entitäts-ID | Zweck, sonst nicht verfügbar |
|---|---|
| `sensor.outdoor_humidity` | Außenfeuchte in %, für die Regelung nach Feuchte |
| `sensor.outdoor_temperature` | Außentemperatur in °C, empfohlen. Ohne sie nimmt das Gerät seinen Außenfühler, siehe [Außentemperatur abgleichen](#aussentemperatur) |
| `binary_sensor.sommerbetrieb` | Freigabe der Sommerkühlung |
| `input_boolean.ventosync_vacation_mode` | Urlaubsmodus |

Fällt Home Assistant aus, gelten Außenfeuchte und Sommerbetrieb noch 15 Minuten.

Beispiel für die `configuration.yaml`:

```yaml
template:
  - sensor:
      - name: "Outdoor Humidity"
        unique_id: outdoor_humidity
        unit_of_measurement: "%"
        device_class: humidity
        state: "{{ state_attr('weather.forecast_home', 'humidity') }}"
      - name: "Outdoor Temperature"
        unique_id: outdoor_temperature
        unit_of_measurement: "°C"
        device_class: temperature
        state: "{{ states('sensor.heizung_aussentemperatur') }}"
        availability: "{{ has_value('sensor.heizung_aussentemperatur') }}"
  - binary_sensor:
      - name: "Sommerbetrieb"
        unique_id: sommerbetrieb
        state: >
          {{ now().month in [4, 5, 6, 7, 8, 9, 10]
             and states('sensor.outdoor_temperature') | float(0) > 18 }}
        delay_off:
          minutes: 30

input_boolean:
  ventosync_vacation_mode:
    name: "VentoSync Urlaubsmodus"
    icon: mdi:palm-tree
```

## Fenster melden {: #ha-fenster .neue-seite }

Home Assistant sendet den Fensterstatus an mindestens ein Gerät des Raums. Weil die Meldung nach 15 Minuten abläuft, wird
sie alle 5 Minuten wiederholt. Der Name der Aktion enthält die letzten sechs Stellen der MAC-Adresse und ist unter
*Entwicklerwerkzeuge → Aktionen* zu finden.

```yaml
automation:
  - alias: "VentoSync: Fenster Wohnzimmer"
    mode: queued
    triggers:
      - trigger: state
        entity_id: binary_sensor.fenster_wohnzimmer
      - trigger: homeassistant
        event: start
      - trigger: time_pattern
        minutes: "/5"
    actions:
      - action: esphome.ventosync_a1b2c3_set_window_open
        data:
          window_open: "{{ is_state('binary_sensor.fenster_wohnzimmer', 'on') }}"
```

## Klimaanlage melden {: #ha-klima }

Zusätzlich im Web-Dashboard die *Klima-Koordination* einschalten.

```yaml
automation:
  - alias: "VentoSync: Klimaanlage Wohnzimmer"
    mode: queued
    triggers:
      - trigger: state
        entity_id: climate.wohnzimmer
      - trigger: homeassistant
        event: start
      - trigger: time_pattern
        minutes: "/5"
    actions:
      - action: esphome.ventosync_a1b2c3_set_ac_active
        data:
          active: "{{ states('climate.wohnzimmer') in
                      ['cool', 'heat', 'heat_cool', 'dry', 'auto'] }}"
```

## Push-Nachrichten einrichten {: #ha-push .neue-seite }

Bei [Alarmen](#alarme) und 14 Tage vor dem Filterwechsel schickt das Gerät selbst eine Nachricht über `notify.notify`. Dafür braucht es **je Gerät einmal** eine Freigabe:
*Einstellungen → Geräte & Dienste → ESPHome → Gerät → Konfigurieren* und dort *Erlaube dem Gerät, Home Assistant-Aktionen
auszuführen* einschalten. Auf dem Smartphone muss die App von Home Assistant eingerichtet sein.

## Benachrichtigung zum Filterwechsel {: #ha-filter }

```yaml
automation:
  - alias: "VentoSync: Filter wechseln"
    triggers:
      - trigger: state
        entity_id: binary_sensor.wohnzimmer_filterwechsel_alarm
        to: "on"
    actions:
      - action: notify.mobile_app_mein_smartphone
        data:
          title: "Lüftung"
          message: "Bitte den Filter im Wohnzimmer wechseln."
```

## Andere Systeme über MQTT {: #mqtt }

Für ioBroker, openHAB, Node-RED und ähnliche Systeme gibt es ein MQTT-Paket. Es erfordert eine selbst gebaute Firmware. Die
Einrichtung beschreibt die Datei `documentation/de/de_mqtt-integration.md` im Projekt.
