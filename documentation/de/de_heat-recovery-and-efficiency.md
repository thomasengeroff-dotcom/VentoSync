# 🧠 Wärmerückgewinnung, Sensor-Physik & Effizienzberechnung

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_heat-recovery-and-efficiency.md)


Dieses Dokument bietet tiefe technische Einblicke in den regenerativen Keramik-Wärmerückgewinnungszyklus, die phasen-synchrone NTC-Temperaturstabilisierung, die energiebasierte Effizienzberechnung (DIN EN 13141-8) sowie die kabellose ESP-NOW Push-Pull-Gruppensynchronisation.

---

### Betriebszyklus (50s bis 70s pro Phase)

```mermaid
graph LR
    A[Phase 1: ABLUFT 70s] -->|Keramik lädt sich auf| B[Phase 2: ZULUFT 70s]
    B -->|Keramik gibt Wärme ab| A
    
    style A fill:#ff6b6b
    style B fill:#4ecdc4
```

### Phase 1: Abluft (Rausblasen) - 70 Sekunden

```text
Innenraum (warm) → Keramikspeicher → Außen
    21°C              ↓ Wärme         5°C
                  speichern
```

**Was passiert:**

- 🔥 Warme Raumluft (21°C) strömt durch den Keramikspeicher
- 📈 Keramik erwärmt sich und speichert Energie
- 🌡️ **NTC Innen** misst am Ende die wahre Raumtemperatur
- 💨 Abgekühlte Luft (~10°C) wird nach außen geblasen

### Phase 2: Zuluft (Reinblasen) - 70 Sekunden

```text
Außen → Keramikspeicher → Innenraum (vorgewärmt)
 5°C     ↑ Wärme           ~16°C
        abgeben
```

**Was passiert:**

- ❄️ Kalte Außenluft (5°C) strömt durch den warmen Keramikspeicher
- 🔄 Keramik gibt gespeicherte Wärme ab
- 🌡️ **NTC Außen** misst Außentemperatur
- 🌡️ **NTC Innen** misst vorgewärmte Zuluft (~16°C)
- 🏠 Vorgewärmte Luft strömt in den Raum

### NTC Sensoren (Temperatur-Stabilisierung)

Die NTC Sensoren messen die Temperatur am Keramikspeicher außen und innen (`temp_zuluft` und `temp_abluft`). Da die Lüfterrichtung im Wärmerückgewinnungs-Modus zyklisch (z.B. alle 70 Sekunden) wechselt, benötigen die Sensoren aufgrund ihrer thermischen Masse eine gewisse Zeit, um sich an die neue Lufttemperatur anzupassen. Um die Messung möglichst genau zu machen, werden sehr kleine NTC Sensoren genutzt, mit möglichst geringer Masse und hoher Genauigkeit. Dadurch wird die Anpassung an die wechselnde Temperatur je nach Lüftungsrichtung möglichst schnell und präzise.
Um fehlerhafte Zwischenwerte in Home Assistant zu vermeiden und die wahren thermischen Grenzwerte exakt zu erfassen, nutzen beide Sensoren eine **intelligente, vereinheitlichte und phasengesteuerte Temperatur-Stabilisierung**:

- **Phase-Lock:** Das System verwirft Messwerte während der "falschen" Luftrichtung explizit (z.B. Innensensor während der Zuluft-Phase). Dies verhindert, dass der Puffer mit bereits erwärmter/gekühlter Luft verfälscht wird.
- **Thermische Wartezeit:** Nach einem Richtungswechsel (Push/Pull) wird die Messwertübertragung für **40% der Phasendauer (eine Richtung, min. 15s)** pausiert, damit sich der NTC an den neuen Luftstrom anpassen kann.
- **Kombinierter Filter:** Alle Stufen (Phase-Lock, History-Invalidierung, Stabilitätscheck und saisonale Selektion) sind in einer einzigen, performanten C++ Funktion (`filter_ntc_combined`) vereint.
- **Dynamische Saison-Selektion:**
  - **Winter/Übergang:** Der Außensensor nimmt den Minimalwert (wahre kalte Außenluft), der Innensensor den Maximalwert (wahre warme Raumluft).
  - **Sommer-Kühlung:** Wenn die Außenluft heißer ist als die Innenluft, kehrt sich die Logik automatisch um (Außen nimmt Max, Innen nimmt Min).
- **Median-Fallback:** Sollte ein Referenzsensor temporär ausfallen, nutzt das System den Median der letzten 3 Werte als sicheren Kompromiss.
- **120s Failsafe-Timeout:** Ein großzügiger Watchdog hält die Sensoren in Home Assistant "online", auch wenn der Phase-Lock während der Gegenphase keine Werte liefert. Ohne Richtungswechsel (z. B. *Durchlüften*) wird der NTC außerhalb seines eigenen Luftstroms nach etwa 2–3 Minuten *unbekannt*.

*Hinweis zur Redundanz:* `temp_zuluft` (Außen-NTC) misst bei nach innen gerichtetem Luftstrom die Außenluft, im WRG-Betrieb aber zu warm (siehe [Außentemperatur](#außentemperatur-seit-170)). `temp_abluft` (Innen-NTC) liefert bei nach außen gerichtetem Luftstrom die Raumtemperatur und dient als Redundanz zum präziseren Sensorboard. Die Smart-Automatik nimmt die Innentemperatur vom Sensorboard an H2 (SCD43 oder SHT45), danach vom Innen-NTC; der BMP390 auf der Hauptplatine misst die Platine bzw. das Netzteil (10–15 K über dem Raum) und wird nie als Raumtemperatur verwendet.

Konkret wird der folgende Sensor verwendet:

| Hersteller | Artikelnummer | Bezugsquelle | Genauigkeit | Datenblatt |
| :--- | :--- | :--- | :--- | :--- |
| **VARIOHM** | `ENTC-EI-10K9777-02` | [Reichelt Elektronik](https://www.reichelt.de/de/de/shop/produkt/thermistor_ntc_-40_bis_125_c-350474) | ± 0,2 °C | [PDF](../datasheets/ENTC_EI-10K9777-02E.pdf) |

### Außentemperatur (seit 1.7.0)

Im WRG-Betrieb zeigt der Außen-NTC **zu warm** an: Jede Abluft-Phase heizt Keramik, Gehäuse und die Luft vor der Wand auf, und die 70 s
Zuluft danach reichen nicht zum Abkühlen. Der Fehler ist kein fester Wert, er wächst mit dem Unterschied zur Raumtemperatur. Gemessen an
einem V-WRG über 41 Tage, verglichen mit dem Außenfühler einer Wärmepumpe:

| Außen (Wärmepumpe) | Abweichung des NTC |
| :--- | :--- |
| um 0 °C | etwa +8 K |
| um 6 °C | etwa +4,5 K |
| um 12 °C | etwa +1 K |

Der Frostschutz (2 °C) hätte in der Wärmerückgewinnung nie ausgelöst: Obwohl es rund 250 Stunden lang kälter als 3 °C war, lag der niedrigste
Stundenmittelwert des NTC bei 4,9 °C. Deshalb gibt es jetzt den eigenen Wert **`Außentemperatur`**:

1. **Mit Referenz aus Home Assistant** (`sensor.outdoor_temperature`): Das Gerät verwendet die Referenz. Nebenbei lernt es, welcher Anteil der
   Raumwärme im Messwert steckt, und speichert ihn als `Außenfühler Wärmeeinfluss`. Der Mittelwert läuft über etwa 24 Stunden Betrieb.
2. **Ohne Referenz** (Home Assistant länger als 15 min weg oder nicht vorhanden): Das Gerät rechnet diesen Anteil aus dem NTC-Wert heraus:
   $T_{außen} = (T_{NTC} - a \cdot T_{Raum}) / (1 - a)$. In derselben Messreihe sank der typische Fehler damit von gut 5 K auf rund 2 K.
3. **Von Hand**: Ohne Home Assistant `Außenfühler Wärmeeinfluss` in der Gerätekonfiguration verstellen, bis `Außentemperatur` zu einem
   Thermometer passt, am besten an einem kalten Tag. 0 % (Standard) schaltet die Korrektur ab, typisch waren 10–45 %.

Referenz einrichten, z. B. mit dem Außenfühler der Heizung (`configuration.yaml` oder *Einstellungen → Helfer → Template*):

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

- **Plausibilitätsprüfung**: Der NTC liegt immer zwischen Außenluft und Raum. Eine Referenz, die wärmer als der NTC ist (im Winter), wird deshalb
  auf dessen Wert begrenzt. Das kappt z. B. Spitzen, wenn eine Wärmepumpe neben ihrem Fühler abtaut.
- **Durchlüften und Stoßlüftung**: Ohne Abluft-Phasen kühlt das Gerät aus. Die Korrektur klingt dort mit etwa 10 min Zeitkonstante ab (Schätzwert)
  und kommt in der Wärmerückgewinnung zurück.
- **Verwendung**: Frostschutz, Sommerkühlung, Entfeuchtung, Feuchte-Warnung, Geräte-Webseite und Verlauf. Das Gerät teilt den Wert wie bisher mit dem Raum.
- **Zulufttemperatur nach WRG** (seit 1.7.1): Auch der Innen-NTC liest in der Zuluft-Phase zu warm. Von `Temp. Zuluft (nach WRG)` wird derselbe
  Anteil abgezogen, siehe [Zulufttemperatur nach WRG](#zulufttemperatur-nach-wrg).
- **Abluft (Raum)**: braucht keine Korrektur. In 1000 Stunden zeigte der Innen-NTC in der Abluft-Phase bei −2 bis 12 °C außen immer rund 22 °C.
- **Wirkungsgrad**: Er rechnet weiter mit den Messwerten. Zieht man von Zuluft und Außenluft denselben Anteil ab, kürzt er sich heraus, das
  Ergebnis ist also gleich.
- `Außentemperatur Quelle` zeigt, woher der Wert kommt: `Home Assistant`, `Außenfühler, korrigiert`, `Außenfühler` oder `Kein Messwert`.

### Effizienzberechnung (Energiebasiert)

Die wahre Wärmerückgewinnungseffizienz eines Keramikspeichers über einen vollständigen Zyklus ist energiebasiert, nicht basierend auf punktuellen Temperaturen (gemäß DIN EN 13141-8).

Am Ende der Zuluft-Phase berechnet das System die Effizienz mittels **numerischer Trapez-Integration** über die gesamte Phasendauer:

$$
\eta_{WRG} = \frac{\int (\text{T}_{Zuluft} - \text{T}_{Außen}) dt}{\int (\text{T}_{Raum} - \text{T}_{Außen}) dt}
$$

**So wird gemessen (seit 1.5.1):**

- **Zulufttemperatur:** Innen-NTC, ungefiltert alle 5 s ab dem Beginn der Zuluft-Phase. Bis 1.5.0 war dieser Wert bis zu 30 s
  alt. Am Phasenanfang zählte deshalb noch die warme Raumluft der Abluft-Phase mit und der Wirkungsgrad war zu hoch.
- **Außen- und Raumtemperatur:** die gefilterten NTC-Werte, also mit der Wartezeit von 40 % der Phase nach dem Richtungswechsel.
- **Trägheit des Fühlers:** Der NTC folgt der Luft verzögert und zeigt die abkühlende Zuluft zu warm an. Das Gerät rechnet das
  heraus: $\int T_{Luft}\,dt = \int T_{NTC}\,dt + \tau \cdot (T_{NTC,Ende} - T_{NTC,Anfang})$. Die Zeitkonstante $\tau$ misst es
  in jeder Abluft-Phase selbst, weil dort gleichmäßig warme Raumluft am Fühler vorbeiströmt (Startwert 12,5 s, erlaubt 3–30 s).
  Eine Wartezeit für die Zuluft gibt es bewusst nicht: Am Phasenanfang ist sie tatsächlich am wärmsten.
- **Nur vollständige Zuluft-Phasen** im WRG-Betrieb zählen, mit mindestens 2 K Unterschied zwischen innen und außen.
- **Anzeige:** `WRG Effizienz` ist der Mittelwert der letzten 5 Zuluft-Phasen (gut 10 Minuten, auch auf der Geräte-Webseite),
  `WRG Effizienz (Zyklus)` der Wert der letzten Phase. Außerhalb des WRG-Betriebs sind beide *unbekannt*.

Beispiel aus einer Messung (V-WRG, Stufe 1, 10 °C außen): 1.5.0 zeigte 95–97 % pro Zyklus und zeitweise 100 %, dieselben
Messwerte ergeben mit der neuen Rechnung rund 90 %.

**Grenze der Messung:** Erwärmen Gehäuse und Keramik den Innen-NTC zusätzlich, ist der Wert weiterhin zu hoch. Das lässt sich nur mit
einem Vergleichsthermometer im Luftstrom prüfen. Der Wert taugt gut zum Vergleichen, er ersetzt keine Prüfstandsmessung.

**Warum das mathematisch überlegen ist:**
Würde man die Effizienz als simplen Durchschnitt der momentanen Effizienzwerte berechnen, würde der Wert bei sehr kleinen Temperaturunterschieden ($\Delta T$) extrem ungenau und numerisch instabil werden (explodierende Werte) – etwa in der Übergangszeit. Durch die Integration der Temperaturdifferenzen über die Zeit bleibt die Berechnung physikalisch korrekt, stabil und liefert ein echtes Abbild der während des Zyklus zurückgewonnenen Wärmeenergie.

**Zurückgewonnene thermische Energie (Wh):**
Zusätzlich zur prozentualen Effizienz berechnet das System die tatsächlich zurückgewonnene thermische Energie in **Wattstunden (Wh)**. Dies erfolgt durch ein nicht-lineares Mapping der 10 Lüfterstufen auf die Volumenströme des eingebauten Lüfters (*Lüftertyp*, seit 1.1.0): die realen Volumenströme des Ventomaxx v-wrg-1 mit dem Original-Lüfter (von ca. 17 m³/h auf Stufe 1 bis zu 43 m³/h auf Stufe 10) oder die geschätzten Volumenströme des Profils für den ebm-papst AxiRev 126 (17 m³/h auf Stufe 1 bis ca. 44 m³/h auf Stufe 10, siehe [Hardware & Verkabelung → Lüftertypen](de_hardware-and-wiring.md#lüftertypen-lüftertyp)) — und der Integration der tatsächlichen Temperaturdifferenz ($T_{Zuluft} - T_{Außen}$) über die Zeit. So lässt sich genau nachvollziehen, wie viel Heizenergie (oder Kühlenergie im Sommer) das System pro Zyklus "eingespart" hat.

#### Zulufttemperatur nach WRG

In der Zuluft-Phase sitzt der Innen-NTC in der Luft, die gerade den Keramikspeicher durchströmt hat und in den Raum
geblasen wird — der Phase-Lock verwirft diese Messwerte für die Ablufttemperatur, die Effizienzberechnung nutzt sie aber
als $T_{Zuluft}$. Seit 0.10.51 wird ihr **Mittelwert über jede Zuluft-Phase** als `sensor.temp_zuluft_nach_wrg`
(„Temp. Zuluft (nach WRG)“) veröffentlicht und im Web-Dashboard angezeigt (Karte, Diagramm *Wärmerückgewinnung*,
Statistik, dazu der Gewinn gegenüber der Außenluft in K). Die drei Temperaturen machen die Wärmerückgewinnung greifbar,
z. B. im Winter:

| Außenluft | Zuluft nach WRG | Abluft (Raum) | Wirkungsgrad |
|---|---|---|---|
| 2,0 °C | 18,4 °C | 21,0 °C | ≈ 86 % |

Der Mittelwert ist seit 1.5.1 um die Trägheit des Fühlers korrigiert und umfasst die ganze Phase — zu Beginn ist die Keramik noch warm, gegen Ende wird die Zuluft kühler — und
passt damit zum energiebasierten Wirkungsgrad ($\eta \approx (T_{Zuluft} - T_{Außen}) / (T_{Raum} - T_{Außen})$).
Er wird nur im WRG-Betrieb (auch Smart-Automatik) veröffentlicht; in *Durchlüften*, *Stoßlüftung* und *Aus* gibt es keine
Rückgewinnung, der Sensor ist dann *unbekannt*. Eine Phase, die länger als ein Halbzyklus ist (z. B. Rest eines
Moduswechsels), wird verworfen. Der Wert braucht alle drei NTC-Messwerte (Zuluft, Abluft, Außenluft) — ohne NTCs
(`nosensor`) bleibt die Entität ausgeblendet.

**Raumwärme am Fühler (seit 1.7.1):** Der Innen-NTC sitzt im warmen Gehäuse und liest die Zuluft etwas zu warm. Das zeigt die Wärmebilanz
eines V-WRG (Stufe 1, drei Stunden, rund 9 °C außen): Die Zuluft hätte sich um 1,1 bis 1,7 K stärker erwärmt, als sich die Abluft in derselben
Keramik abgekühlt hat. Bei gleichen Luftmengen ist das unmöglich. Deshalb wird der Anteil `Außenfühler Wärmeeinfluss` auch hier abgezogen:
$T_{Zuluft} = (T_{NTC} - a \cdot T_{Raum}) / (1 - a)$. Mit 19 bis 31 % sinkt der Wert im Beispiel um 0,4 bis 0,8 K. Bei 0 % ändert sich nichts.

- `WRG Effizienz` ändert sich nicht, weil sich der Anteil herauskürzt.
- `WRG Energie (Zyklus)` rechnet weiter mit den Messwerten. Mit den korrigierten Temperaturen wäre sie höher, die Wärmebilanz spricht
  aber nicht für mehr zurückgewonnene Wärme.
- Die gleiche Bilanz ergibt von der Abluftseite nur 67 bis 75 % statt 80 bis 88 % Wirkungsgrad. Der wahre Wert liegt vermutlich dazwischen;
  ungleiche Luftmengen (Wind) können einen Teil des Unterschieds erklären.

**Interpretation:**

- **> 70%:** Ausgezeichnete Wärmerückgewinnung
- **50-70%:** Gute Wärmerückgewinnung
- **< 50%:** Keramik zu kalt, Zyklus zu kurz oder Temperaturdifferenz zu gering

### Optimierung der Effizienz

| Parameter                 | Auswirkung                          | Empfehlung      |
| :------------------------ | :---------------------------------- | :-------------- |
| **Zyklusdauer**           | Folgt automatisch der Lüfterstufe (nicht einstellbar) | 70 s pro Richtung auf Stufe 1 → 50 s auf Stufe 10 |
| **Lüftergeschwindigkeit** | Langsamer = mehr Wärmeübertragung   | Niedrigste Stufe mit guter Luftqualität |
| **Keramikvolumen**        | Mehr Masse = mehr Speicher          | Größer ist besser|
| **Außentemperatur**       | Kälter = höhere Effizienz möglich   | -               |

### Synchronisation mehrerer Geräte

Bei Verwendung mehrerer Geräte im gleichen Raum:

**Paar-Betrieb (2 Geräte):**

```text
Gerät A: Phase A (Zuluft)  ←→  Gerät B: Phase B (Abluft)
         ↓ Wechsel nach 50–70s ↓
Gerät A: Phase B (Abluft) ←→  Gerät B: Phase A (Zuluft)
```

**Vorteile:**

- ✅ Kontinuierlicher Luftaustausch
- ✅ Keine Druckschwankungen
- ✅ Optimale Wärmerückgewinnung
- ✅ Synchronisiert über ESP-NOW
