# Hardware-Testanleitung — Code Review Fixes (ventilation_group.h)

Diese Fixes können **nicht** im nativen Unit-Test-Runner verifiziert werden,
da sie ESPHome-Komponenten, ESP-IDF-APIs oder ESP-NOW-Hardware voraussetzen.
Alle Tests setzen ein laufendes VentoSync-Gerät mit aktivem Serial-Monitor voraus.

---

## Voraussetzungen

- ESPHome Serial-Monitor geöffnet (`esphome logs ventosync.yaml`)
- Home Assistant erreichbar und mit dem Gerät verbunden
- Mindestens **zwei** Geräte für HW-1, **vier** für HW-3

---

## HW-1 — Strict-Aliasing-Safe Paketempfang (`on_packet_received`) {#hw-1}

**Betroffener Fix:** K-1 — `memcpy` statt C-Style-Cast  
**Code:** `ventosync::packet::parse()` in `ventilation_packet.h`; `on_packet_received()` erhält das geprüfte Struct

### Was getestet wird
Der Cast `(VentilationPacket *)data.data()` wurde durch `std::memcpy` ersetzt.
Das Verhalten ist semantisch identisch — dieser Test stellt sicher, dass die
neue Deserialisierung korrekt dekodierte Pakete liefert und keine Felder
korrumpiert.

### Testschritte

1. **Zwei Geräte starten** (Master ID 1, Slave ID 2)
2. Serial-Monitor auf dem Slave öffnen
3. Am Master: Modus oder Intensität ändern (z.B. Stufe auf 8 setzen)
4. Im Log des Slaves prüfen:

```
# Erwartete Log-Ausgaben auf dem Slave:
[D][vent_sync]: Valid packet received from device 1 (Type: 3)
[I][vent]: Syncing fan intensity from peer 1: 8
# bei einem Moduswechsel zusätzlich:
[I][vent]: Syncing mode from peer 1 (Type: 3): mode=X idx=Y
```

### Erwartetes Ergebnis
- Slave übernimmt **exakt** denselben Modus und dieselbe Intensität wie der Master
- Keine `[W]` oder `[E]` Ausgaben rund um `on_packet_received`
- Kein Neustart des Slaves

### Fehlerindikator
- Slave-Modus bleibt falsch (z.B. immer `MODE_OFF`) → `memcpy` schlägt fehl
- Slave-Intensität ist `0` oder `255` → Struct-Padding-Problem
- Watchdog-Reset innerhalb von 5s nach Empfang → Memory-Korruption

---

## HW-2 — HA-Synchronisation nach `update_hardware()` (`publish_state`) {#hw-2}

**Betroffener Fix:** K-3 — `main_fan->publish_state()` nach direkter State-Mutation  
**Code:** `VentilationController::update_hardware()` in `ventilation_group.h`

### Was getestet wird
`main_fan->state` wird im Fenstersperre-Pfad direkt gesetzt, ohne `turn_on()`/
`turn_off()` aufzurufen; `publish_state()` benachrichtigt die Listener. `main_fan` (`lueftung_fan`) ist
`internal` und in Home Assistant nicht sichtbar. Die HA-Lüfter-Entity "VentoSync HRV" zeigt Modus und
Stufe und bleibt bei aktiver Fenstersperre **An** — geprüft wird über *Fenstersperre Aktiv* und *Lüfter PWM*.

### Testschritte — Fenstersperre aktivieren

1. Serial-Monitor öffnen
2. In Home Assistant: Action `esphome.<gerätename>_set_window_open` mit
   `window_open: true` ausführen (Entwicklerwerkzeuge → Aktionen), bzw. die
   Fenstergruppe des Raums auf **Offen** setzen, wenn die Automation aktiv ist
3. Warten bis Lüfter stoppt (5 s Verzögerung). Ohne erneuten Aufruf läuft der Fensterstatus nach 15 min ab
4. In Home Assistant **Fenstersperre Aktiv** und **Lüfter PWM** prüfen

### Erwartetes Ergebnis

| Schritt | *Fenstersperre Aktiv* | Physikalischer Lüfter |
|---------|-----------------|----------------------|
| Fenster öffnen | **Ja** (innerhalb ~15s) | Motor auf 50% PWM (Stopp) |
| Fenster schließen | **Nein** (innerhalb ~10s) | Motor läuft wieder |

### Fehlerindikator
- *Fenstersperre Aktiv* = **Ja**, aber Lüfter **dreht** → falscher Pfad in `update_hardware()` (oder
  "Fenstersperre ignorieren" ist eingeschaltet)

### Log-Erwartung
```
[I][vent]: Window Guard: LOCKED (engaged after 5s delay)
[I][vent]: Window Guard: UNLOCKED
```

---

## HW-3 — Peer-Liste LRU-Eviction (MAX_PEERS = 10) {#hw-3}

**Betroffener Fix:** H-5 — Peer-Liste auf 10 Einträge begrenzt mit LRU-Eviction  
**Code:** `VentilationController::on_packet_received()` in `ventilation_group.h`

### Was getestet wird
Wenn mehr als 10 Peers einer Gruppe gesehen werden, wird der älteste (längste
inaktive) entfernt. Die Peer-Liste darf unbegrenzt **nie** wachsen.

### Testschritte (vier Geräte)

Die Liste enthält nur die *anderen* Geräte; bei vier Geräten sieht jedes also drei Peers.

1. Im Code `MAX_PEERS` temporär auf `2` setzen und **nur Gerät 1** damit flashen
2. Geräte 1, 2 und 3 sequenziell booten — warten bis 2 und 3 im Log von Gerät 1 als Peer erscheinen
3. Viertes Gerät (ID 4) booten
4. Log des ersten Geräts beobachten

### Erwartetes Ergebnis
```
# Wenn ein Paket von Gerät 4 eintrifft:
[W][vent_sync]: Peer list full (2). Evicting oldest peer (device N).
# Der ESP-NOW-peer_cache verdrängt nicht, er lehnt ab:
[W][espnow_disc]: Peer cache full (2/2), rejecting <MAC>
```

- Die Peer-Liste bleibt bei **≤ 2 Einträgen** (die Verdrängung wiederholt sich, solange drei Peers senden)
- Das evakuierte Gerät ist das mit dem **ältesten `last_seen_ms`-Timestamp**
- Heap-Nutzung bleibt stabil (kein kontinuierlicher Anstieg über Stunden)

### Langzeit-Test (24h)
```bash
# Heap-Monitoring im Serial-Log aktivieren:
# heap_caps_get_free_size(MALLOC_CAP_DEFAULT) sollte stabil bleiben
# Erwartung: Variation < 1 KB über 24h im Normalbetrieb
```

### Fehlerindikator
- Log zeigt > 10 Peer-Einträge → Eviction-Logik defekt
- `E (MALLOC)` oder Watchdog-Reset nach vielen Peer-Wechseln → Heap-Erschöpfung

---

## HW-4 — Timer-Clamp in `build_packet()` {#hw-4}

**Betroffener Fix:** H-4 — `sync_interval_ms` und `ventilation_duration_ms`
werden vor `uint16_t`-Cast geclampt  
**Code:** `VentilationController::build_packet()` in `ventilation_group.h` (`MAX_TIMER_MS` = 24 h)

### Was getestet wird
Das Sync-Intervall wird schon bei der Eingabe, beim Boot und beim Empfang auf 1–5 min begrenzt; der Clamp
in `build_packet()` ist die letzte Absicherung und schreibt **kein** Log. Wenn `sync_interval_ms` oder `ventilation_duration_ms` einen Wert > 24h annimmt
(z.B. durch NVS-Korruption oder UI-Eingabefehler), darf der Cast nicht still
auf `0` überrollen.

### Testschritte

1. In HA: **Sync-Intervall-Slider** auf den **Maximalwert** setzen (5 min)
2. Serial-Monitor beobachten

**Log-Erwartung (Normalfall, kein Clamp nötig):**
```
[I][vent]: Sync interval updated to 300000 ms
```

3. Zum Test eines Clamp-Eingriffs: `MAX_TIMER_MS` temporär auf `120000` (2 min) senken, neu flashen und den
   Slider auf 5 min setzen — der Peer übernimmt dann 2 min

### Erwartetes Ergebnis
- *Sync Intervall* des empfangenden Geräts zeigt **5** (mit aktivem Clamp aus Schritt 3: **2**)
- Kein `0` oder `65535` im dekodiertem Wert beim Empfänger
- Kein Neustart

### Fehlerindikator
- Peer übernimmt nach dem Empfang einen anderen Wert (z. B. 1 min) → Cast-Overflow aktiv
- Cycler bricht sofort ab → `ventilation_duration` ist auf 0 überrollt

---

## HW-5 — Watchdog-Fehlerbehandlung beim Soft-Reset (`esp_task_wdt_add`) {#hw-5}

**Betroffener Fix:** M-1 — `esp_task_wdt_add()` Rückgabewert geprüft  
**Code:** `VentilationController::setup()` in `ventilation_group.h`

### Was getestet wird
Nach einem **OTA-Update** oder manuellem **Soft-Reset** (`esp_restart()`) ist der
Task bereits beim WDT registriert. `esp_task_wdt_add()` gibt dann
`ESP_ERR_INVALID_ARG` zurück. Ohne Fix: stiller Fehler. Mit Fix: Debug-Log.

### Testschritte

1. Gerät normal booten — eine erfolgreiche WDT-Registrierung erzeugt keine Log-Ausgabe

2. **Soft-Reset auslösen** (z.B. über HA-Button "ESP Neustart erzwingen" oder
   `esp_restart()` via Konsole)
3. Serial direkt nach dem Neustart beobachten

### Erwartetes Ergebnis nach Soft-Reset
```
# Option A: Bereits registriert (erwartet nach Soft-Reset):
[D][vent]: WDT: Task already registered (e.g. after soft-reset)

# Option B: Echter Fehler:
[W][vent]: WDT registration failed: <Fehlername>
```

**Kein Szenario darf** zu einem sofortigen Watchdog-Reset führen.

### Fehlerindikator
- Gerät bootet nach Soft-Reset in **Reboot-Loop** → WDT wurde doppelt
  registriert und löst sofort aus
- Log enthält `panic` oder `Task watchdog got triggered` direkt beim Boot

---

## Testmatrix — Schnellübersicht

| Test | Geräteanzahl | Dauer | Aufwand |
|------|-------------|-------|---------|
| HW-1 Paketempfang | 2 | 5 min | ⭐⭐ |
| HW-2 HA-Sync Fenstersperre | 1 | 10 min | ⭐ |
| HW-3 Peer LRU (MAX=2) | 4 | 20 min | ⭐⭐⭐ |
| HW-4 Timer-Clamp | 1 | 5 min | ⭐⭐ |
| HW-5 WDT Soft-Reset | 1 | 5 min | ⭐ |

**Empfohlene Reihenfolge:** HW-2 → HW-5 → HW-1 → HW-4 → HW-3

> [!TIP]
> HW-2 und HW-5 lassen sich auf einem einzelnen Gerät ohne weitere
> Hardware-Voraussetzungen in < 15 Minuten durchführen und decken die
> kritischsten Fixes ab.

> [!NOTE]
> HW-3 (`MAX_PEERS = 2`) und Schritt 3 von HW-4 (`MAX_TIMER_MS`) erfordern eine
> temporäre Codeänderung. Nach dem Test wieder auf `10` bzw. 24 h zurücksetzen
> und neu flashen.
