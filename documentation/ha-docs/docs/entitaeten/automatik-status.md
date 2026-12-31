---
title: Automatik-Status & Ereignisse
sidebar_label: Automatik-Status
---

Drei Entitäten beantworten die Frage **„Was macht die Lüftung gerade — und warum?“**. Sie gibt es in allen Varianten und in allen Betriebsmodi (nicht nur in der Smart-Automatik).

| Entität | Entitäts-ID | Typ | Zweck |
| --- | --- | --- | --- |
| Automatik-Status | `sensor.…_automatik_status` | Text-Sensor | Klartext für Dashboards |
| Automatik-Grund | `sensor.…_automatik_grund` | Text-Sensor | stabiler Schlüssel für Bedingungen |
| Lüftung Ereignis | `event.…_luftung_ereignis` | Event | Trigger für Automationen |

---

## Automatik-Status

| | |
| --- | --- |
| **Entitäts-ID** | `sensor.…_automatik_status` |
| **Firmware-ID** | `automatik_status` |
| **Aktualisierung** | alle 10 s, gesendet nur bei Änderung |

Text aus Grund und angewendeter Lüfterstufe, zum Beispiel:

| Beispiel | Situation |
| --- | --- |
| `CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5` | CO2-Regelung |
| `Feuchte erhöht: 68 % (Soll 60 %) → Stufe 4` | Entfeuchtung |
| `Grundlüftung: kein Bedarf → Stufe 2` | kein Bedarf, Mindeststufe |
| `Übersteuerung: noch 35 min → Stufe 4` | manuell gewählte Stufe in der Smart-Automatik |
| `CO2-Notfall: 1600 ppm → Stufe 7` | Notfall trotz Klimaanlage |
| `Schimmelschutz: 78 % → Stufe 6` | Feuchte-Notfall trotz Klimaanlage |
| `NOx-Stoßlüftung: Index 85 → Stufe 7` | NOx-Ereignis an diesem Gerät |
| `NOx-Stoßlüftung (anderes Gerät im Raum) → Stufe 7` | NOx-Ereignis an einem anderen Gerät |
| `CO2-Intensivlüftung: 1250 ppm (Ziel 800) → Stufe 7` | seit 1.4.0: CO2 trotz hoher Stufe zu hoch, der Raum lüftet ohne Wärmerückgewinnung in eine Richtung |
| `CO2-Sensor ausgefallen → Stufe 2` | seit 1.1.9: Der Sensor dieses Geräts liefert keinen Wert mehr und kein anderes Gerät im Raum misst CO2; der Lüfter läuft auf der Mindeststufe (`sgp41`-Varianten: `VOC-Sensor ausgefallen`). Geräte ohne Sensorplatine zeigen `Grundlüftung` |
| `Keine Sensordaten: Stufe 3 gehalten` | Sicherheitsnetz, falls kein Bedarf berechenbar ist; im Normalbetrieb nicht zu erwarten |
| `Pausiert: Fenster offen` | Fenstersperre stoppt den Lüfter |
| `Frostschutz (-3,2 °C außen): Durchlüften wechselt alle 15 min die Richtung → Stufe 4` | seit 1.3.0: Unter 2 °C außen tauschen die Geräte des Raums beim Durchlüften paarweise die Richtung (unter −10 °C alle 8 min) |
| `Frostschutz (-12,0 °C außen): Stoßlüftung auf 5 min verkürzt → Stufe 1` | seit 1.3.0: Stoßlüftung unter −10 °C außen |
| `Manuell: Wärmerückgewinnung → Stufe 5` | manueller Modus |
| `Urlaubsmodus → Stufe 1` | Urlaubsmodus aktiv (Stufe = `Urlaubsmodus Intensität` des Masters) |
| `Aus` | Modus `Aus` |

Zusätze am Ende des Texts:

- ` (Klimaanlage: max. Stufe 3)` — die Klima-Koordination begrenzt die Stufe,
- ` (Nachtbetrieb: max. Stufe 3)` — der Nachtbetrieb begrenzt die Stufe; ` (Nachtbetrieb ausgesetzt)` bei zu hohem CO2 oder starkem NOx (seit 1.8.0),
- ` · Sommer-Kühlung` — der Sommer-Bypass ist aktiv,
- ` · Frostschutz: Richtungswechsel alle 15 min` — Frostschutz während der CO2-Intensivlüftung (seit 1.4.0; unter −10 °C alle 8 min),
- `, stark` (bei NOx) — starkes NOx-Ereignis (Index ≥ 150), hebt die Klima-Obergrenze auf.

CO2- und Feuchtewerte im Text sind die **raumweiten Höchstwerte**, nach denen tatsächlich geregelt wird — sie können vom eigenen Sensor des Geräts abweichen.

:::warning Nicht für Bedingungen verwenden
Der Text enthält Messwerte und ändert sich laufend. Für Automationen [`Automatik-Grund`](#automatik-grund) oder [`Lüftung Ereignis`](#lüftung-ereignis) verwenden.
:::

---

## Automatik-Grund

| | |
| --- | --- |
| **Entitäts-ID** | `sensor.…_automatik_grund` |
| **Firmware-ID** | `automatik_grund` |
| **Aktualisierung** | sofort bei Änderung (ohne Entprellung) |

Der Grund als stabiler Schlüssel. Bei mehreren gleichzeitigen Gründen gewinnt der in der Tabelle weiter oben stehende.

| Priorität | Schlüssel | Bedeutung |
| :---: | --- | --- |
| 1 | `aus` | Betriebsmodus `Aus` |
| 2 | `urlaub` | Urlaubsmodus aktiv (greift dabei der Frostschutz, steht `frostschutz`) |
| 3 | `fenster` | Fenstersperre stoppt den Lüfter (nicht, wenn `Fenstersperre ignorieren` an ist) |
| 4 | `frostschutz` | Frostschutz ändert `Durchlüften` oder `Stoßlüftung` (seit 1.3.0, braucht die NTC-Fühler) |
| 5 | `manuell` | manueller Modus (`Wärmerückgewinnung`, `Durchlüften`, `Stoßlüftung`) |
| 6 | `nox` | NOx-Stoßlüftung im Raum |
| 7 | `co2_intensivlueftung` | CO2-Intensivlüftung im Raum (seit 1.4.0) |
| 8 | `co2_notfall` | CO2-Notfall der Klima-Koordination oder CO2 über der `CO2 Notfallgrenze` während einer Übersteuerung (auch ohne Klima-Koordination) |
| 9 | `schimmelschutz` | Feuchte-Notfall der Klima-Koordination |
| 10 | `uebersteuerung` | Übersteuerung läuft |
| 11 | `keine_daten` | CO2- oder VOC-Sensor dieses Geräts ausgefallen und kein CO2-Wert im Raum (seit 1.1.9); in Räumen ohne Sensorplatine gilt `grundlueftung` |
| 12 | `co2` | CO2 über Sollwert |
| 13 | `feuchte` | Luftfeuchte über Sollwert |
| 14 | `grundlueftung` | kein Bedarf, Mindeststufe |

```yaml
# Bedingung: Die Automatik regelt gerade wegen CO2 oder Feuchte
condition: state
entity_id: sensor.ventosync_wohnzimmer_automatik_grund
state:
  - co2
  - feuchte
```

---

## Lüftung Ereignis

| | |
| --- | --- |
| **Entitäts-ID** | `event.…_luftung_ereignis` |
| **Firmware-ID** | `lueftung_ereignis` |
| **Event-Typen** | die 14 Schlüssel von `Automatik-Grund` sowie `nox_abbruch_aussenluft`, `nox_abbruch_max_dauer` |

Eine [Event-Entität](https://www.home-assistant.io/integrations/event/): Ihr Zustand ist der Zeitstempel des letzten Ereignisses, das Attribut `event_type` dessen Typ.

| Event-Typ | Wann |
| --- | --- |
| Grund-Schlüssel (`co2`, `fenster`, …) | wenn ein **neuer** Grund mindestens **30 s** ununterbrochen besteht — kurzes Hin und Her löst nichts aus. Beim Gerätestart wird kein Ereignis ausgelöst. |
| `nox_abbruch_aussenluft` | sofort, wenn eine NOx-Stoßlüftung abbricht, weil die Zuluft den NOx-Index nicht senkt (NOx kommt von draußen). |
| `nox_abbruch_max_dauer` | sofort, wenn eine NOx-Stoßlüftung nach 60 min Höchstdauer endet. |

Trigger-Muster, Attribute und weitere Beispiele: [Events](../integration/events.md).
