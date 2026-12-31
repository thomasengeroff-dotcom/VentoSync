---
title: Smart-Automatik
sidebar_label: Smart-Automatik
---

Im Modus `Smart-Automatik` wählt die Firmware die Lüfterstufe selbst. Zwei PID-Regler ermitteln den Lüftungsbedarf aus CO2 und relativer Luftfeuchte; alle 10 Sekunden wird daraus eine Stufe zwischen Mindest- und Höchststufe berechnet und um höchstens ±1 Stufe pro Zyklus angepasst. Die folgenden Entitäten stellen die Regelung ein.

Hintergründe zur Regelung: [Smart-Automatik-Logik](https://github.com/thomasengeroff-dotcom/VentoSync/blob/master/documentation/de/de_smart-automatic-logic.md).

## Übersicht

| Entität | Entitäts-ID | Bereich | Standard | Gültigkeit | Kategorie |
| --- | --- | --- | --- | --- | --- |
| Smart-Automatik: CO2 Grenzwert | `number.…_smart_automatik_co2_grenzwert` | 400 – 2000 ppm, Schritt 50 | 1000 | Raum | – |
| Smart-Automatik: Feuchte Grenzwert | `number.…_smart_automatik_feuchte_grenzwert` | 40 – 100 %, Schritt 5 | 60 | Raum | – |
| Smart-Automatik Min Lüfterstufe | `number.…_smart_automatik_min_lufterstufe` | 1 – 3 | 2 | Raum | – |
| Smart-Automatik Max Lüfterstufe | `number.…_smart_automatik_max_lufterstufe` | 5 – 10 | 7 | Raum | – |
| Smart-Automatik: Übersteuerung Dauer | `number.…_smart_automatik_ubersteuerung_dauer` | 30 – 300 min, Schritt 5 | 60 | Raum | config |
| Automatik-Übersteuerung Restzeit | `sensor.…_automatik_ubersteuerung_restzeit` | min | – | Raum (Zustand) | – |
| Smart-Automatik: Sommerkühlung Schwelle | `number.…_smart_automatik_sommerkuhlung_schwelle` | 18 – 30 °C | 22 | Raum | config |
| CO2-Intensivlüftung: Startwert | `number.…_co2_intensivluftung_startwert` | 1000 – 2000 ppm, Schritt 50 | 1200 | Raum | config |
| CO2-Intensivlüftung: Zielwert | `number.…_co2_intensivluftung_zielwert` | 600 – 950 ppm, Schritt 50 | 800 | Raum | config |
| CO2-Intensivlüftung: Höchstdauer | `number.…_co2_intensivluftung_hochstdauer` | 30 – 120 min, Schritt 5 | 60 | Raum | config |
| Nachtbetrieb | `switch.…_nachtbetrieb` | an / aus | aus | Raum | config |
| Nacht Stufe | `number.…_nacht_stufe` | 1 – 5 | 3 | Raum | config |
| Nacht Beginn | `time.…_nacht_beginn` | Uhrzeit | 22:00 | Raum | config |
| Nacht Ende | `time.…_nacht_ende` | Uhrzeit | 06:00 | Raum | config |
| Radar Lüfter-Anpassung | `number.…_radar_lufter_anpassung` | −5 … +5 | 0 | Raum | config |

Alle Einstellungen werden im Gerät gespeichert. Raumweite Einstellungen nur an einem Gerät (am besten dem Master) ändern — siehe [Raum & Master](../konzepte/raum-und-master.md#raumweit-oder-pro-gerät).

---

## CO2 Grenzwert

`number.…_smart_automatik_co2_grenzwert` — Sollwert des CO2-Reglers. Liegt der CO2-Wert des Raums darüber, lüftet die Automatik stärker. Die CO2-Regelung ist in der Smart-Automatik immer aktiv und hat Vorrang vor der Feuchte: Sobald CO2 Bedarf meldet, übernimmt der CO2-Regler; die Feuchte kann die Stufe dann nur noch anheben, nicht absenken.

Geregelt wird nach dem **höchsten** aktuellen CO2-Wert aller Geräte des Raums (bei Geräten mit SGP41 nach deren CO2-Äquivalent).

| Wert | Einordnung (DIN EN 13779) |
| --- | --- |
| ≤ 800 ppm | IDA 1 — ausgezeichnet |
| ≤ 1000 ppm | IDA 2 — gut, Pettenkofer-Grenze (**Standard**) |
| ≤ 1200 ppm | IDA 3 — akzeptabel |
| ≤ 1500 ppm | IDA 4 — tolerierbar, nicht für Dauerbetrieb |

## Feuchte Grenzwert

`number.…_smart_automatik_feuchte_grenzwert` — relative Luftfeuchte, oberhalb derer die Automatik zur Entfeuchtung stärker lüftet.

:::info Enthalpie-Schutz
Entfeuchtet wird nur, wenn die Außenluft **absolut** trockener ist als die Raumluft (Magnus-Formel, g/m³). Dafür braucht die Firmware die Außenfeuchte aus Home Assistant — [`sensor.outdoor_humidity`](../integration/ha-eingaenge.md#sensoroutdoor_humidity). Ohne diesen Sensor ist die Feuchte-Regelung inaktiv, die Automatik regelt dann nur nach CO2.
:::

## Min Lüfterstufe & Max Lüfterstufe

- **`Smart-Automatik Min Lüfterstufe`** — Grundlüftung (Feuchteschutz). Die Automatik geht nie darunter, auch ohne Bedarf.
- **`Smart-Automatik Max Lüfterstufe`** — Obergrenze der Automatik, z. B. als Geräuschbegrenzung im Schlafzimmer.

Die Höchststufe begrenzt **nicht** die [Übersteuerung](#übersteuerung) — wer manuell eine höhere Stufe wählt, bekommt sie. Die Klima-Koordination kann die Höchststufe zusätzlich absenken (`Klima-Koordination: Max Lüfterstufe`).

```yaml
# Nachts leiser: Höchststufe 5 (kleinster Wert), morgens wieder 7
- action: number.set_value
  target:
    entity_id: number.ventosync_wohnzimmer_smart_automatik_max_lufterstufe
  data:
    value: 5
```

---

## Übersteuerung

Wählt jemand in der Smart-Automatik eine Stufe von Hand, hält der ganze Raum diese Stufe für eine einstellbare Zeit, statt dass die Automatik sofort zurückregelt. Auslöser:

- die Stufen-Taste am Gerät,
- `number.…_lufter_intensitat` in Home Assistant,
- die Geschwindigkeit der Fan-Entität (`fan.set_percentage`),
- der Stufen-Regler im Web-Dashboard.

### Übersteuerung Dauer

`number.…_smart_automatik_ubersteuerung_dauer` — wie lange eine Übersteuerung gilt. Eine Änderung gilt ab der **nächsten** Übersteuerung; eine laufende behält ihre Restzeit.

### Automatik-Übersteuerung Restzeit

| | |
| --- | --- |
| **Entitäts-ID** | `sensor.…_automatik_ubersteuerung_restzeit` |
| **Firmware-ID** | `auto_override_remaining` |
| **Einheit** | `min` (aufgerundet; aktualisiert alle 30 s und bei jeder Änderung) |
| **Werte** | `0` = keine Übersteuerung, die Automatik regelt |

### Verhalten

| Situation | Ergebnis |
| --- | --- |
| Restzeit läuft ab | Die Automatik regelt von der Übersteuerungsstufe aus mit der normalen Rampe weiter. |
| Moduswechsel (auch erneutes Wählen von `Smart-Automatik`) | Übersteuerung endet sofort. |
| Klima-Koordination drosselt den Raum | Die Übersteuerung wird auf `Klima-Koordination: Max Lüfterstufe` begrenzt. |
| CO2-Notfall, Schimmelschutz oder NOx-Stoßlüftung | Die Automatik darf höher lüften als die Übersteuerung. |
| Gerät startet neu | Ein neu gestartetes Gerät übernimmt die laufende Übersteuerung des Raums, beendet sie aber nicht. |

```yaml
# Übersteuerung vorzeitig beenden: Smart-Automatik erneut wählen
action: select.select_option
target:
  entity_id: select.ventosync_wohnzimmer_luftermodus
data:
  option: Smart-Automatik
```

```yaml
# Bedingung: keine Übersteuerung aktiv
condition: numeric_state
entity_id: sensor.ventosync_wohnzimmer_automatik_ubersteuerung_restzeit
below: 1
```

---

## Sommerkühlung Schwelle

`number.…_smart_automatik_sommerkuhlung_schwelle` — Raumtemperatur, ab der die Automatik den **Sommer-Bypass** starten darf: Statt Wärme zurückzugewinnen, lüftet das Gerät in eine Richtung (wie `Durchlüften`) und holt kühlere Außenluft herein. Die Schwelle gilt raumweit (seit 0.10.54): Eine Änderung an einem Gerät übernehmen alle Geräte des Raums.

Der Bypass startet, wenn **alle** Bedingungen erfüllt sind:

1. Raumtemperatur > Schwelle,
2. Außentemperatur mindestens 1,5 °C unter der Raumtemperatur,
3. [`binary_sensor.sommerbetrieb`](../integration/ha-eingaenge.md#binary_sensorsommerbetrieb) in Home Assistant ist `on`,
4. die Klima-Koordination ist nicht aktiv (sie erzwingt bei laufender Klimaanlage die Wärmerückgewinnung).

Er endet, wenn `Sommerbetrieb` ausgeht, außen nicht mehr mindestens 0,5 °C kühler ist oder der Raum unter Schwelle − 0,5 °C abkühlt. Die Raumtemperatur kommt vom Klimasensor (SCD43 bzw. SHT45), ohne ihn vom Innen-NTC, die Außentemperatur vom Außen-NTC; fehlt ein Wert, gilt der eines anderen Geräts im Raum.

Seit 1.1.10 entscheidet der Master für den ganzen Raum, die anderen Geräte übernehmen seinen Modus. `Sommerbetrieb` muss deshalb beim Master ankommen. Nur ein Gerät ohne erreichbaren Master entscheidet selbst.

Während des Bypasses hängt `Automatik-Status` den Zusatz `· Sommer-Kühlung` an.

---

## CO2-Intensivlüftung

Seit 1.4.0. Bleibt der CO2-Wert hoch, obwohl die Automatik schon kräftig lüftet, setzt der Raum die Wärmerückgewinnung für begrenzte Zeit aus und lüftet in eine Richtung (wie `Durchlüften`) auf der `Max Lüfterstufe`.

| Entität | Bedeutung |
| --- | --- |
| `number.…_co2_intensivluftung_startwert` | Start, wenn der CO2-Wert 15 min lang trotz hoher Lüfterstufe (obere Hälfte zwischen Min und Max) mindestens so hoch ist |
| `number.…_co2_intensivluftung_zielwert` | Ende, sobald der CO2-Wert so weit gesunken ist |
| `number.…_co2_intensivluftung_hochstdauer` | spätestes Ende; danach mindestens 30 min Wärmerückgewinnung |

- Das Gerät mit dem CO2-Sensor entscheidet, alle Geräte des Raums lüften mit.
- Ein Moduswechsel oder eine Übersteuerung beendet sie sofort. Bei laufender Klimaanlage startet sie nicht.
- `Automatik-Status` zeigt `CO2-Intensivlüftung: 1250 ppm (Ziel 800) → Stufe 7`, `Automatik-Grund` den Schlüssel `co2_intensivlueftung`.
- Einen Schalter gibt es nicht. Mit Startwert 2000 ppm greift sie praktisch nie.

Im Winter kostet sie Wärme. In Schlafzimmern, in denen die höchste Stufe nachts stört, den Startwert höher einstellen.

---

## Nachtbetrieb

Seit 1.8.0. Hält die Automatik nachts leise: Zwischen `Nacht Beginn` und `Nacht Ende` lüftet sie höchstens auf `Nacht Stufe`, auch wenn der CO2-Wert über dem Grenzwert liegt.

| Entität | Bedeutung |
| --- | --- |
| `switch.…_nachtbetrieb` | schaltet die Begrenzung ein |
| `number.…_nacht_stufe` | höchste Stufe in der Nacht |
| `time.…_nacht_beginn` / `time.…_nacht_ende` | Zeitraum, auch über Mitternacht; gleiche Zeiten = keine Begrenzung |

- Ab 2000 ppm CO2 im Raum ist die Begrenzung aufgehoben, bis der Wert auf 1700 ppm gefallen ist, ebenso bei einem starken NOx-Ereignis.
- Eine von Hand gewählte Stufe gilt auch nachts. Die manuellen Modi werden nicht begrenzt.
- `Automatik-Status` zeigt am Ende `(Nachtbetrieb: max. Stufe 3)` oder `(Nachtbetrieb ausgesetzt)`.
- Ohne gültige Uhrzeit im Gerät gibt es keine Begrenzung.

---

## Radar Lüfter-Anpassung

`number.…_radar_lufter_anpassung` — Stufen, die in den **manuellen** Modi (`Wärmerückgewinnung`, `Durchlüften`, `Stoßlüftung`) zur eingestellten Stufe addiert werden, solange ein Radar im Raum Anwesenheit erkennt. `0` = aus.

- `+2`: mehr Frischluft, wenn jemand im Raum ist.
- `−2`: leiser, wenn jemand im Raum ist (z. B. Arbeitszimmer).

Die Anwesenheit gilt raumweit (jedes LD2450-Radar des Raums zählt) und wird 30 s nachgehalten. In der Smart-Automatik wird der Wert **nicht** angewendet; die Panel-LEDs zeigen weiterhin die Grundstufe. Siehe auch [Radar](radar.md).
