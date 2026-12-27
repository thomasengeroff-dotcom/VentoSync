# 🤖 CO2-gesteuerte adaptive Lüfterregelung

[![Language: EN](https://img.shields.io/badge/Language-EN-blue.svg)](../en/en_co2-control.md)

## Übersicht

Die CO2-Regelung ist Teil des Betriebsmodus **Smart-Automatik**: Sie passt die Lüfterintensität automatisch an den aktuellen CO2-Gehalt der Raumluft an.
Steigt der CO2-Wert über den Sollwert, erhöht sich die Lüfterdrehzahl schrittweise — sinkt der Wert, wird dezent zurückgeregelt.
Eine einstellbare **Mindest-Lüfterstufe** stellt sicher, dass auch bei Abwesenheit (niedriges CO2) eine Grundlüftung zum Feuchteschutz aktiv bleibt (nach DIN 1946-6).

**Voraussetzung:** Ein SCD43 CO2-Sensor am I2C-Bus (Header H2) mindestens eines Geräts im Raum — Geräte ohne Sensor übernehmen den Bedarf des Sensorgeräts per ESP-NOW.
Ohne CO2-Quelle im Raum entsteht kein CO2-Bedarf; die Smart-Automatik läuft dann auf der Mindeststufe, sofern kein anderer Bedarf (z. B. Feuchte) höher ist.

> **SGP41 + SHT45 Board (`ventosync_sgp41` / `ventosync_v2_sgp41`):** Statt echtem CO2 wird der VOC-Index des SGP41 auf ein CO2-Äquivalent abgebildet (`400 + 4 × (Index − 50)`, 400–2200 ppm; Index 200 ≙ 1000 ppm) und steuert dieselbe CO2-Regelung. Der VOC-Index ist relativ zu den letzten 24 h — er reagiert auf Ereignisse (Kochen, Duschen, Reinigungsmittel), nicht auf eine konstante Belastung.

---

## CO2-Bewertung (DIN EN 13779 / Umweltbundesamt)

Der Textsensor `sensor.co2_bewertung` („CO2 Bewertung“) bewertet den effektiven CO2-Wert. Die Grenzwerte orientieren sich an der DIN EN 13779 und den Empfehlungen des Umweltbundesamts für Innenraumluftqualität. Die Bewertung dient nur der Anzeige — die Lüfterstufe bestimmt der PID-Regler (nächster Abschnitt).

| CO2 (ppm) | Bewertung (HA-Wert) | Bedeutung |
| ---------:| :------------------ | :-------- |
|    ≤ 600  | `Ausgezeichnet` | Sehr gute Raumluft |
|    ≤ 800  | `Gut` | Gute Raumluft |
|   ≤ 1000  | `Mäßig` | Bis zur Pettenkofer-Grenze |
|   ≤ 1200  | `Erhöht` | Erhöhte Belastung |
|   ≤ 1400  | `Schlecht` | Schlechte Raumluft |
|   > 1400  | `Inakzeptabel` | Inakzeptable Raumluft |

> **Hinweis:** Außenluft hat typischerweise 400–420 ppm CO2.
> Der Pettenkofer-Grenzwert (1000 ppm) gilt seit über 150 Jahren als Maßstab für akzeptable Raumluft.

---

## Regelung (PID-Regler)

Ein PID-Regler vergleicht den effektiven CO2-Wert mit dem Sollwert **`Smart-Automatik: CO2 Grenzwert`** (Standard 1000 ppm) und berechnet daraus einen Bedarf von 0 bis 100 %:

- **Proportionalanteil** (`kp = 0.001`): rund **10 % Bedarf je 100 ppm** über dem Sollwert; ±10 ppm um den Sollwert werden ignoriert (Totband).
- **Integralanteil** (`ki = 0.0000005`): wächst langsam, solange der Wert über dem Sollwert bleibt — 100 ppm zu viel über eine Stunde ergeben etwa 18 % zusätzlichen Bedarf. Eine anhaltende Überschreitung wird also mit der Zeit stärker weggelüftet.

Der Bedarf verteilt sich gleichmäßig auf die Stufen zwischen Mindest- und Maximalstufe. Die Stufe wechselt erst, wenn der Bedarf das Band der aktuellen Stufe um mehr als **25 % eines Stufenschritts** verlässt (Hysterese, Pendelschutz), und höchstens um ±1 Stufe pro 10 s. Mit dem Standardfenster 2–7:

| Stufe | Erreicht ab Bedarf | Rückfall unterhalb |
| :---: | :----------------: | :----------------: |
| 2 | — | — |
| 3 | 15 % | 5 % |
| 4 | 35 % | 25 % |
| 5 | 55 % | 45 % |
| 6 | 75 % | 65 % |
| 7 | 95 % | 85 % |

Zusammenspiel mit Feuchteregelung, raumweitem Bedarf und Master-Stufe: [📄 Smart-Automatik Modus](de_smart-automatic-logic.md). Bei laufender Klimaanlage lockert die [📄 Klima-Koordination](de_smart-climate-control.md) den Sollwert und begrenzt die Stufe.

---

## CO2-Intensivlüftung *(seit 1.4.0)*

Reicht die Regelung nicht aus und bleibt der CO2-Wert trotz hoher Stufe 15 Minuten über **`CO2-Intensivlüftung: Startwert`** (Standard 1200 ppm), lüftet der Raum ohne Wärmerückgewinnung in eine Richtung, auf der höchsten Automatik-Stufe. Bei **`CO2-Intensivlüftung: Zielwert`** (800 ppm), spätestens nach **`CO2-Intensivlüftung: Höchstdauer`** (60 min), läuft die Wärmerückgewinnung wieder. Ablauf, Zusammenspiel mit Klimaanlage, Frostschutz und Fenstersperre: [Smart-Automatik Logik §10](de_smart-automatic-logic.md#10-co2-intensivlüftung-seit-140).

---

## Geräuschbegrenzung (Max-Level)

Der Slider **`Smart-Automatik Max Lüfterstufe`** (5–10) begrenzt die maximale Lüfterstufe, die die Automatik anfordern darf.

| Einstellung | Bedeutung |
| :---------: | :-------- |
|     10      | Volle Leistung erlaubt (kein Limit) |
|      7      | **Standard** — guter Kompromiss aus Lüftung und Lärm |
|      5      | Moderate Lüftung, sehr leise (niedrigste mögliche Einstellung) |

> **Tipp:** Im **Schlafzimmer** empfiehlt sich ein Max-Level von **5**.
> Im **Wohnzimmer** oder **Büro** ist Level **7–8** ein guter Kompromiss.

---

## Grundlüftung (Min-Level) — Feuchteschutz

Der Slider **`Smart-Automatik Min Lüfterstufe`** (1–3) garantiert eine **Mindestlüftung**, auch wenn der CO2-Wert niedrig ist (z. B. leerer Raum, Nacht). Dies ist wichtig für:

- **Feuchteschutz** — Schimmelprävention auch bei Abwesenheit (DIN 1946-6: „Lüftung zum Feuchteschutz“)
- **VOC-Abbau** — Ausdünstungen von Möbeln, Baumaterialien und Farben
- **Lufthygiene** — Grundlegender Luftaustausch gegen abgestandene Luft

| Einstellung | Empfehlung |
| :---------: | :--------- |
|      1      | Absolutes Minimum (nur für gut belüftete Räume) |
|      2      | **Standard** — leise Grundlüftung für Feuchteschutz |
|      3      | Für Räume mit erhöhter Feuchtebelastung (Bad, Küche) und Neubauten mit Restbaufeuchte |

> **Hinweis:** In der Smart-Automatik regelt die Automatik **nie unter diese Stufe** — selbst wenn CO2 bei 400 ppm liegt. So bleibt die Bausubstanz geschützt. Ausnahmen: Die Klima-Koordination darf bei laufender Klimaanlage bis Stufe 1 absenken, eine manuelle Stufen-Übersteuerung darf niedriger liegen, und die Fenstersperre stoppt den Lüfter.

---

## Aktivierung

### Home Assistant und Web-Dashboard

1. **Betriebsmodus:** `Lüftermodus` (`select.luftermodus`) → `Smart-Automatik` (Werkseinstellung)
2. **Sollwert:** `Smart-Automatik: CO2 Grenzwert` → 400–2000 ppm (Standard: 1000)
3. **Slider:** `Smart-Automatik Min Lüfterstufe` → 1–3 (Standard: 2, Feuchteschutz)
4. **Slider:** `Smart-Automatik Max Lüfterstufe` → 5–10 (Standard: 7, Geräuschbegrenzung)

Einen eigenen Schalter für die CO2-Regelung gibt es nicht. Alle diese Einstellungen gelten **raumweit**: Eine Änderung an einem Gerät wirkt auf alle Geräte des Raums.

### Lokal (Bedienpanel)

Die **Modus**-Taste wählt die Smart-Automatik; Sollwert und Stufengrenzen lassen sich nur in Home Assistant oder im Web-Dashboard ändern.

---

## Architektur

```text
SCD43 (oder SGP41-VOC-Äquivalent) @ H2
      │  effective_co2 (alle 30 s)
      ▼
PID-Regler pid_co2 ──▶ Bedarf 0–100 %
      │
      ▼  evaluate_auto_mode() (alle 10 s)
Kombination mit Feuchtebedarf und Raumbedarf (Peers)
      │
      ▼
Stufe: Fenster Min…Max, Hysterese, Rampe ±1 pro Zyklus
      │
      ▼
Lüfter-PWM, Panel-LEDs, Home Assistant
```

### Dateien

| Datei | Inhalt |
| :--- | :--- |
| `packages/sensors/sensor_SCD41.yaml` | SCD43-Treiber inkl. Median-Filter und Ausfallerkennung |
| `packages/sensors/sensors_climate.yaml` | `effective_co2` (Fallback-Kette) und `CO2 Bewertung` |
| `packages/actuators/logic_pid.yaml` | PID-Regler und Dummy-Ausgänge |
| `components/helpers/auto_mode.h` | Zentrale Auswertung: `evaluate_auto_mode()`, `calculate_combined_demand()` |
| `components/ventilation_logic/ventilation_logic.h/.cpp` | Pure C++ Logik: `calculate_auto_target_level()`, `get_co2_classification()`, `voc_index_to_co2eq()` |
| `packages/ui/ui_controls.yaml` | Betriebsmodus, Sollwert- und Stufen-Slider |

---

## Fehlerbehebung

| Problem | Lösung |
| :--- | :--- |
| Lüfter reagiert nicht auf CO2-Anstieg | Prüfen, ob `Lüftermodus` auf `Smart-Automatik` steht; `sensor.automatik_status` („Automatik-Status“) zeigt, was der Lüfter macht und warum. Die Regelung ist bewusst langsam |
| `SCD41 CO2` hat keinen Wert | SCD43 nicht erkannt → Sensorboard am H2 Header (SDA/SCL, Kabelbruch) und die Firmware-Variante (mit SCD43-Unterstützung) prüfen |
| Lüfter dreht zu hoch | `Smart-Automatik Max Lüfterstufe` auf gewünschten Wert reduzieren |
| Lüfter dreht nie ab (auch bei gutem CO2) | `Smart-Automatik Min Lüfterstufe` prüfen — dies ist beabsichtigt (Feuchteschutz) |
| CO2 Wert springt stark | Median-Filter in der SCD43-Sensorkonfiguration bereits aktiv (`window_size: 5`) |
| CO2 / Temperatur / Feuchte des SCD43 werden `unbekannt` | Der SCD43 antwortet seit > 2 min nicht. Die Firmware setzt seine Werte dann auf NaN, statt den letzten Messwert einzufrieren — `Effektiver CO2 Wert` wird nach weiteren 5 Minuten NaN, die Raumtemperatur fällt auf den Innen-NTC zurück. Sensorboard an H2 prüfen (Log: `Sensor '…' stale`). Seit 1.1.9 meldet `binary_sensor.co2_sensor_storung` den Ausfall, und der Automatik-Status zeigt `CO2-Sensor ausgefallen`, wenn kein anderes Gerät im Raum CO2 misst |
