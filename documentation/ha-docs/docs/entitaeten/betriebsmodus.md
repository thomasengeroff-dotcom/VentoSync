---
title: Betriebsmodus & Lüfter
sidebar_label: Betriebsmodus & Lüfter
---

Diese Entitäten wählen den Betriebsmodus und die Lüfterstufe und zeigen, was der Lüfter gerade tut. Modus und Stufe sind **raumweit**: Eine Änderung an einem Gerät übernehmen alle Geräte der Raumgruppe.

## Übersicht

| Entität | Entitäts-ID | Typ | Gültigkeit |
| --- | --- | --- | --- |
| [Lüftermodus](#lüftermodus) | `select.…_luftermodus` | Select | Raum |
| [Lüfter Intensität](#lüfter-intensität) | `number.…_lufter_intensitat` | Number | Raum |
| [Durchlüften Dauer (min)](#durchlüften-dauer-min) | `number.…_durchluften_dauer_min` | Number | Raum |
| [Lüfter Drehzahl](#lüfter-drehzahl) | `sensor.…_lufter_drehzahl` | Sensor | Gerät |
| [Lüfter PWM](#lüfter-pwm) | `sensor.…_lufter_pwm` | Sensor | Gerät |
| [Lüfter Richtung](#lüfter-richtung) | `sensor.…_lufter_richtung` | Text-Sensor | Gerät |

Die Fan-Entität `VentoSync HRV`, die Modus und Stufe zusammenfasst, hat eine [eigene Seite](fan.md).

---

## Lüftermodus

Wählt den Betriebsmodus des Raums.

| | |
| --- | --- |
| **Entitäts-ID** | `select.…_luftermodus` |
| **Firmware-ID** | `luefter_modus` |
| **Optionen** | `Smart-Automatik`, `Wärmerückgewinnung`, `Durchlüften`, `Stoßlüftung`, `Aus` |
| **Standard** | `Smart-Automatik` (beim allerersten Start) |
| **Gültigkeit** | Raum |
| **Gespeichert** | ja — nach einem Neustart läuft der zuletzt gewählte Modus weiter |

### Betriebsmodi

| Option | Verhalten |
| --- | --- |
| `Smart-Automatik` | Sensorgeführte Regelung nach CO2 und Luftfeuchte (PID), mit Sommer-Bypass, Klima-Koordination und NOx-Stoßlüftung. Stufe zwischen `Smart-Automatik Min Lüfterstufe` und `Smart-Automatik Max Lüfterstufe`. Siehe [Smart-Automatik](smart-automatik.md). |
| `Wärmerückgewinnung` | Pendelbetrieb: Die Geräte wechseln zyklisch zwischen Zu- und Abluft (70 s bei Stufe 1 bis 50 s bei Stufe 10); der Keramikspeicher hält die Wärme im Raum. Manuelle Stufe. |
| `Durchlüften` | Dauerhafter Luftstrom in eine Richtung (Phase A rein, Phase B raus) — Querlüftung ohne Wärmerückgewinnung, z. B. zur Nachtkühlung. Endet nach `Durchlüften Dauer (min)` und kehrt dann in den vorherigen Modus zurück (seit 1.8.0); mit der Dauer `0` läuft es ohne Zeitbegrenzung. Unter 2 °C außen tauschen die Geräte paarweise alle 15 min die Richtung, unter −10 °C alle 8 min (Frostschutz, seit 1.3.0). |
| `Stoßlüftung` | 2-Stunden-Zyklus: 15 min Lüften in eine Richtung, 105 min Pause; jeder zweite Durchgang läuft in Gegenrichtung. Läuft auf der manuellen Stufe. Unter −10 °C außen dauert ein Durchgang nur 5 min (Frostschutz, seit 1.3.0). |
| `Aus` | Lüfter steht. WLAN, Sensoren, Home-Assistant-Verbindung und ESP-NOW bleiben aktiv. Auch `Aus` gilt raumweit. |

:::warning Exakte Schreibweise
Die Optionen müssen in Automationen **exakt** so geschrieben werden — mit Bindestrich in `Smart-Automatik` und Umlauten in `Wärmerückgewinnung`, `Durchlüften`, `Stoßlüftung`. Eine abweichende Schreibweise wird ignoriert.
:::

Kehrt ein Moduswechsel die Luftrichtung um, bremst der Lüfter seit 1.1.10 erst bis zum Stillstand ab und läuft dann in der neuen Richtung an (jeweils höchstens 5 s). `Aus` stoppt ihn sofort.

### Nutzung

```yaml
action: select.select_option
target:
  entity_id: select.ventosync_wohnzimmer_luftermodus
data:
  option: Durchlüften
```

```yaml
# Bedingung: Raum läuft in der Smart-Automatik
condition: state
entity_id: select.ventosync_wohnzimmer_luftermodus
state: Smart-Automatik
```

:::note Modi in Ausnahmesituationen
Fenstersperre und Urlaubsmodus ändern den Lüftermodus nicht sichtbar bzw. setzen ihn danach zurück:

- **Fenster offen:** Der Lüfter steht, `Lüftermodus` behält seinen Wert. Nach dem Schließen geht es im selben Modus weiter.
- **Urlaubsmodus:** Der Master schaltet den Raum in `Urlaubsmodus Betriebsmodus` und stellt danach den vorherigen Modus wieder her.
- **Sommer-Bypass:** In der Smart-Automatik lüftet das Gerät zeitweise wie `Durchlüften`; `Lüftermodus` bleibt `Smart-Automatik`.
:::

---

## Lüfter Intensität

Lüfterstufe des Raums.

| | |
| --- | --- |
| **Entitäts-ID** | `number.…_lufter_intensitat` |
| **Firmware-ID** | `fan_intensity_display` |
| **Bereich** | 1 – 10, Schritt 1 (Schieberegler) |
| **Gültigkeit** | Raum |
| **Gespeichert** | ja |

| Modus | Bedeutung des Werts | Wirkung beim Setzen |
| --- | --- | --- |
| `Wärmerückgewinnung`, `Durchlüften`, `Stoßlüftung` | manuelle Stufe | neue Stufe für den Raum |
| `Smart-Automatik` | von der Automatik gewählte Stufe | startet die raumweite [Übersteuerung](smart-automatik.md#übersteuerung) für `Smart-Automatik: Übersteuerung Dauer` |

Begrenzt die Klima-Koordination den Raum gerade (z. B. auf Stufe 3), zeigt die Entität nach dem Setzen die **tatsächlich angewendete** Stufe.

In den manuellen Modi addiert die Firmware bei erkannter Anwesenheit den Wert von `Radar Lüfter-Anpassung` zur Stufe; `Lüfter Intensität` zeigt weiterhin die Grundstufe.

```yaml
action: number.set_value
target:
  entity_id: number.ventosync_wohnzimmer_lufter_intensitat
data:
  value: 4
```

---

## Durchlüften Dauer (min)

Laufzeit des manuellen Modus `Durchlüften`.

| | |
| --- | --- |
| **Entitäts-ID** | `number.…_durchluften_dauer_min` |
| **Firmware-ID** | `vent_timer` |
| **Bereich** | 0 – 120 min, Schritt 5 |
| **Standard** | 30 |
| **Gültigkeit** | Raum |
| **Gespeichert** | ja |

- `0` = Dauerbetrieb: `Durchlüften` läuft ohne Zeitbegrenzung, bis ein anderer Modus gewählt wird.
- Nach Ablauf kehrt der Raum in den vorherigen Modus zurück (seit 1.8.0, davor immer `Wärmerückgewinnung`). Es zählt der letzte Modus, der mindestens 10 s lief. Während des Urlaubsmodus folgt `Wärmerückgewinnung`.
- Gilt **nicht** für `Stoßlüftung` (fester 15/105-min-Zyklus) und nicht für den automatischen Sommer-Bypass der Smart-Automatik.
- Eine Änderung während `Durchlüften` läuft, gilt sofort; gezählt wird ab dem Start der Durchlüftung (30 → 60 min verlängert die laufende Durchlüftung um 30 min).

```yaml
# 45 Minuten querlüften
- action: number.set_value
  target:
    entity_id: number.ventosync_wohnzimmer_durchluften_dauer_min
  data:
    value: 45
- action: select.select_option
  target:
    entity_id: select.ventosync_wohnzimmer_luftermodus
  data:
    option: Durchlüften
```

---

## Lüfter Drehzahl

| | |
| --- | --- |
| **Entitäts-ID** | `sensor.…_lufter_drehzahl` |
| **Firmware-ID** | `fan_rpm` |
| **Einheit** | `RPM` (`state_class: measurement`) |
| **Aktualisierung** | alle 2 s |
| **Gültigkeit** | Gerät |

Drehzahl des Lüfters. **Negative Werte** bedeuten Abluft (Luft nach draußen), positive Zuluft. Mit dem Lüftertyp ebm-papst AxiRev 126 ist der Wert immer gemessen (Tacho) — `0`, wenn der Lüfter steht —. Mit dem Original-Lüfter (kein Tacho) ist er geschätzt (Drehzahlanteil × 4200 RPM).

---

## Lüfter PWM

| | |
| --- | --- |
| **Entitäts-ID** | `sensor.…_lufter_pwm` |
| **Firmware-ID** | `fan_pwm_percent` |
| **Einheit** | `%` (`state_class: measurement`) |
| **Aktualisierung** | alle 2 s |
| **Gültigkeit** | Gerät |

Aktuelles PWM-Tastverhältnis des Lüftermotors: **50 % = Stillstand**, unter 50 % Abluft, über 50 % Zuluft. Mit dem Original-Lüfter entspricht Stufe 1 30 % / 70 %, Stufe 10 5 % / 95 %; mit dem ebm-papst AxiRev 126 (Einstellung [Lüftertyp](einrichtung-diagnose.md#raumzuordnung), seit 1.1.0) Stufe 1 38,9 % / 65,2 % und Stufe 10 27,4 % / 76,7 % (2310 U/min, seit 1.1.4; Datenblatt-Kennlinie plus Platinen-Kalibrierung von etwa +2 Prozentpunkten, seit 1.1.3). Richtungswechsel laufen über eine 5-Sekunden-Rampe, Stufenwechsel ändern die Drehzahl um höchstens 10 Prozentpunkte pro Sekunde.

---

## Lüfter Richtung

| | |
| --- | --- |
| **Entitäts-ID** | `sensor.…_lufter_richtung` |
| **Firmware-ID** | `direction_display` |
| **Werte** | `Zuluft (Rein)`, `Abluft (Raus)`, `Stillstand` |
| **Gültigkeit** | Gerät |

Aktuelle Luftrichtung, abgeleitet aus dem PWM-Wert. Der Wert wird nur bei einer Änderung gesendet; im Pendelbetrieb wechselt er also etwa jede Minute.

:::tip Recorder entlasten
`Lüfter Drehzahl`, `Lüfter PWM` und `Lüfter Richtung` ändern sich im Pendelbetrieb ständig. Wer keine Verlaufsdiagramme dieser Werte braucht, schließt sie vom Recorder aus:

```yaml
recorder:
  exclude:
    entity_globs:
      - sensor.ventosync_*_lufter_drehzahl
      - sensor.ventosync_*_lufter_pwm
      - sensor.ventosync_*_lufter_richtung
```
:::
