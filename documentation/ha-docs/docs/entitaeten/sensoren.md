---
title: Sensoren & Raumklima
sidebar_label: Sensoren
---

Messwerte der verbauten Sensoren und daraus berechnete Größen. Alle Sensoren gelten **pro Gerät** — sie zeigen die eigenen Messwerte, nicht den Raum. Welche Sensoren eine Variante hat, steht unter [Hardware-Varianten](../konzepte/varianten.md).

:::info Ausgefallene Sensoren
Fällt ein Sensor aus oder fehlt die Sensorplatine, verwendet die Regelung die Werte von SCD43, SHT45 und SGP41 nach 2 Minuten mit Lesefehlern nicht mehr. `SCD41 …` und `SGP41 VOC CO2-Äquivalent` haben dann **keinen Wert mehr** (in Home Assistant `unknown`). `SHT45 …`, `SGP41 VOC Index` und `SGP41 NOx Index` können in Home Assistant dagegen den letzten Messwert weiter anzeigen.

Seit 1.1.9 meldet eine eigene Störungsanzeige den Ausfall, siehe [Störungsanzeige](#störungsanzeige).
:::

## Berechnete Werte

| Entität | Entitäts-ID | Einheit | Aktualisierung | Beschreibung |
| --- | --- | --- | --- | --- |
| Effektiver CO2 Wert | `sensor.…_effektiver_co2_wert` | ppm (`carbon_dioxide`) | 30 s | CO2-Wert, nach dem dieses Gerät regelt. |
| CO2 Bewertung | `sensor.…_co2_bewertung` | Text | mit dem CO2-Wert | Einordnung des effektiven CO2-Werts. |

### Effektiver CO2 Wert

Die Quelle hängt von der Variante ab:

1. **SCD43** (NDIR, echte CO2-Messung), sonst
2. **SGP41**-CO2-Äquivalent aus dem VOC-Index (`sgp41`-Varianten), sonst
3. der letzte gültige Wert, höchstens 5 Minuten lang, danach kein Wert.

Für Dashboards und Luftqualitäts-Automationen ist das die richtige CO2-Entität, weil sie in allen Varianten mit Klimasensor existiert. In Varianten ohne Klimasensor (`radar_only`, `NTConly`, `nosensor`) ist sie ausgeblendet.

### CO2 Bewertung

| Wert | CO2 |
| --- | --- |
| `Ausgezeichnet` | ≤ 600 ppm |
| `Gut` | ≤ 800 ppm |
| `Mäßig` | ≤ 1000 ppm |
| `Erhöht` | ≤ 1200 ppm |
| `Schlecht` | ≤ 1400 ppm |
| `Inakzeptabel` | > 1400 ppm |
| `Unbekannt` | kein Wert |
| `Sensor-Fehler` | > 10 000 ppm |

## Wärmerückgewinnung

Berechnet aus den NTC-Fühlern (nach DIN EN 13141-8). In `nosensor`-Varianten ausgeblendet.

| Entität | Entitäts-ID | Einheit | Beschreibung |
| --- | --- | --- | --- |
| WRG Effizienz | `sensor.…_wrg_effizienz` | % | Gemessener Wirkungsgrad, Mittelwert der letzten 5 Zuluft-Phasen (nur im WRG-Betrieb, sonst *unbekannt*). |
| WRG Effizienz (Zyklus) | `sensor.…_wrg_effizienz_zyklus` | % | Energiebasierter Wirkungsgrad der letzten vollständigen Zuluft-Phase. |
| WRG Energie (Zyklus) | `sensor.…_wrg_energie_zyklus` | Wh | Im letzten Zyklus zurückgewonnene Energie. |
| Temp. Zuluft (nach WRG) | `sensor.…_temp_zuluft_nach_wrg` | °C | Temperatur der Luft, die nach dem Keramikspeicher in den Raum strömt: Mittelwert des Innen-NTC über die letzte Zuluft-Phase (am Ende jeder Zuluft-Phase, nur im WRG-Betrieb, sonst *unbekannt*). Seit 1.7.1 um den Anteil `Außenfühler Wärmeeinfluss` korrigiert. |
| WRG Referenz-Messpunkt | `sensor.…_wrg_referenz_messpunkt` | Text | Quelle der Referenztemperaturen. |

Details zur Berechnung: [Wärmerückgewinnung & Effizienz](https://github.com/thomasengeroff-dotcom/VentoSync/blob/master/documentation/de/de_heat-recovery-and-efficiency.md).

## NTC-Temperaturfühler

Zwei Thermistoren im Luftkanal, vor und hinter dem Keramikspeicher.

| Entität | Entitäts-ID | Einheit | Kategorie | Beschreibung |
| --- | --- | --- | --- | --- |
| Temp. Abluft (Innen) | `sensor.…_temp_abluft_innen` | °C | – | Raumseitige Lufttemperatur (gefiltert). |
| Temp. Zuluft (Außen) | `sensor.…_temp_zuluft_aussen` | °C | – | Außenseitige Lufttemperatur (gefiltert). |
| Temp. Abluft (Innen) RAW | `sensor.…_temp_abluft_innen_raw` | °C | diagnostic | Ungefilterter Rohwert. |
| Temp. Zuluft (Außen) RAW | `sensor.…_temp_zuluft_aussen_raw` | °C | diagnostic | Ungefilterter Rohwert. |
| Außentemperatur | `sensor.…_aussentemperatur` | °C | – | Seit 1.7.0: [Referenz aus Home Assistant](../integration/ha-eingaenge.md#sensoroutdoor_temperature) oder korrigierter Außenfühler. |
| Außentemperatur Quelle | `sensor.…_aussentemperatur_quelle` | Text | diagnostic | `Home Assistant`, `Außenfühler, korrigiert`, `Außenfühler` oder `Kein Messwert`. |
| Außenfühler Wärmeeinfluss | `number.…_aussenfuhler_warmeeinfluss` | % | config | Raumwärme im Messwert des Außenfühlers, 0–60 %, Standard 0 = keine Korrektur. Das Gerät lernt den Wert, solange es die Referenz hat. |

:::caution Phasengekoppelt
Ein NTC misst nur dann die „richtige“ Luft, wenn sein eigener Luftstrom durch ihn strömt: der Innenfühler bei Abluft, der Außenfühler bei Zuluft. Die gefilterten Werte werden deshalb nur in der passenden Phase aktualisiert. Bei `Durchlüften` (Luft nur in eine Richtung) bleibt einer der beiden Werte stehen — für Automationen ist er dann nicht aussagekräftig.
:::

## SCD43 (CO2, Temperatur, Feuchte)

Varianten `ventosync`, `scd43_only`, `v2_scd43_only`. Die Entitäten heißen aus historischen Gründen `SCD41 …`.

| Entität | Entitäts-ID | Einheit | Beschreibung |
| --- | --- | --- | --- |
| SCD41 CO2 | `sensor.…_scd41_co2` | ppm | NDIR-CO2, Median über 5 Messungen, luftdruckkompensiert (BMP390), automatische Selbstkalibrierung. |
| SCD41 Temperatur | `sensor.…_scd41_temperatur` | °C | Raumtemperatur (4 °C Eigenerwärmung abgezogen). |
| SCD41 Luftfeuchtigkeit | `sensor.…_scd41_luftfeuchtigkeit` | % | Relative Raumluftfeuchte, Eingang der Feuchte-Regelung. |

## SGP41 + SHT45 (VOC, NOx, Temperatur, Feuchte)

Varianten `sgp41`, `v2_sgp41`.

| Entität | Entitäts-ID | Einheit | Beschreibung |
| --- | --- | --- | --- |
| SHT45 Temperatur | `sensor.…_sht45_temperatur` | °C | Raumtemperatur für die Regelung. |
| SHT45 Luftfeuchtigkeit | `sensor.…_sht45_luftfeuchtigkeit` | % | Raumfeuchte für die Regelung. |
| SGP41 VOC Index | `sensor.…_sgp41_voc_index` | Index 1–500 | 100 = Durchschnitt der letzten 24 h; höher = mehr flüchtige organische Stoffe. |
| SGP41 NOx Index | `sensor.…_sgp41_nox_index` | Index 1–500 | 1 = saubere Luft; steuert die [NOx-Stoßlüftung](nox-stossluftung.md). |
| SGP41 VOC CO2-Äquivalent | `sensor.…_sgp41_voc_co2_aquivalent` | ppm (`carbon_dioxide`) | VOC-Index umgerechnet: 400 + 4 × (Index − 50), begrenzt auf 400–2200 ppm. Speist `Effektiver CO2 Wert`. |

Der Index-Algorithmus braucht nach dem Start etwa 1 Minute (VOC) bzw. 5 Minuten (NOx) und rund 12 Stunden, um den Raum zu lernen.

## Störungsanzeige

Seit 1.1.9, nur in Varianten mit Sensorplatine.

| Entität | Entitäts-ID | Typ | Varianten |
| --- | --- | --- | --- |
| CO2-Sensor Störung | `binary_sensor.…_co2_sensor_storung` | Binary Sensor (`problem`), diagnostic | SCD43 |
| VOC-Sensor Störung | `binary_sensor.…_voc_sensor_storung` | Binary Sensor (`problem`), diagnostic | SGP41 |
| Temperatur-/Feuchtesensor Störung (seit 1.6.0) | `binary_sensor.…_temperatur_feuchtesensor_storung` | Binary Sensor (`problem`), diagnostic | SGP41 |

Wird `on` (= Problem), wenn der Sensor **dieses Geräts** 5 Minuten lang keinen gültigen Wert liefert. Fällt er im Betrieb aus, sind es etwa 7 Minuten, weil Lesefehler zuerst 2 Minuten überbrückt werden. Sobald wieder ein Wert kommt, geht die Anzeige aus. Sie meldet auch dann, wenn ein anderes Gerät den Raum weiter mit Messwerten versorgt; `Automatik-Status` zeigt in dem Fall den regulären Grund. Der SHT45 (Temperatur, Feuchte) hat seit 1.6.0 eine eigene Anzeige.

Seit 1.6.0 schickt das Gerät bei Ausfall und Entwarnung selbst eine [Push-Nachricht](../integration/actions.md#vom-gerät-ausgelöste-benachrichtigungen), und die Master-LED blinkt einfach.

:::caution Passende Variante
Läuft auf einem Gerät ohne Sensorplatine eine Variante mit Sensor, bleibt die Störung dauerhaft an. Dann die passende [Variante](../konzepte/varianten.md) flashen.
:::

Beispiel: [Benachrichtigung bei Sensorausfall](../beispiele/automationen.md#sensorausfall).

## Feuchte-Warnung

Seit 1.6.0, nur in Varianten mit Sensorplatine, je Gerät.

| Entität | Entitäts-ID | Typ | Werte |
| --- | --- | --- | --- |
| Hohe Luftfeuchtigkeit | `binary_sensor.…_hohe_luftfeuchtigkeit` | Binary Sensor (`problem`) | `on` / `off` |
| Feuchte-Warnung ab | `number.…_feuchte_warnung_ab` | Number, config | 60–85 %, Schritt 1, Standard 70 |

Wird `on`, wenn die Raumfeuchte 2 Stunden lang mindestens so hoch war wie die Schwelle. Unter 5 °C Außentemperatur gilt sie 5 Punkte niedriger, weil die Wände dann kälter sind. Die Warnung endet, wenn die Feuchte mehr als 3 Punkte unter die Schwelle fällt. Die [Push-Nachricht](../integration/actions.md#vom-gerät-ausgelöste-benachrichtigungen) kommt höchstens einmal in 24 Stunden. Auf die Lüfterstufe hat die Warnung keinen Einfluss.

## BMP390 (Luftdruck)

Auf der Platine, alle Varianten.

| Entität | Entitäts-ID | Einheit | Beschreibung |
| --- | --- | --- | --- |
| BMP390 Luftdruck | `sensor.…_bmp390_luftdruck` | hPa | Absoluter Luftdruck; kompensiert die SCD43-Messung. |
| BMP390 Temperatur | `sensor.…_bmp390_temperatur` | °C | Temperatur auf der Platine (Gehäusetemperatur, nicht Raumtemperatur — liegt 10–15 K über dem Raum und wird von der Regelung nie als Raumtemperatur verwendet). Überwacht das Netzteil: Warnung ab 50 °C, Not-Abschaltung ab 60 °C — siehe [Benachrichtigungen](../integration/actions.md#vom-gerät-ausgelöste-benachrichtigungen). |

Aktualisierung: Luftdruck alle 60 s, Temperatur alle 5 min (Median über 5 Messungen).
