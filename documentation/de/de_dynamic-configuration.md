# 🔧 Dynamische Geräte-Konfiguration via Home Assistant

[![Language: EN](https://img.shields.io/badge/Language-EN-blue.svg)](../en/en_dynamic-configuration.md)


## Übersicht

Statt die Geräte-IDs fest im YAML-Code zu definieren, können alle Lüftungsgeräte derselben Hardware-Variante mit der **gleichen Firmware** geflasht werden. Die individuelle Konfiguration (Stockwerk, Raum, Geräte-ID, Phase) erfolgt dann bequem über **Home Assistant** nach dem ersten Einbinden ins WLAN.

## ✨ Vorteile

- ✅ **Eine Firmware je Hardware-Variante** - Keine individuellen Builds mehr nötig
- ✅ **Einfache Konfiguration** - Einstellung über Home Assistant UI
- ✅ **Persistent gespeichert** - Werte bleiben nach Neustart erhalten
- ✅ **Jederzeit änderbar** - Flexibel anpassbar ohne Neu-Flashen
- ✅ **Sofort wirksam** - Änderungen werden direkt übernommen

## 📋 Konfigurierbare Parameter

### In Home Assistant verfügbar

| Parameter | Beschreibung | Bereich | Standard |
| :--- | :--- | :--- | :--- |
| **ID Stockwerk** | Stockwerk-Nummer | 1-9 (0 = nicht eingerichtet) | 1 |
| **ID Raum** | Raum-Nummer | 1-10 (0 = nicht eingerichtet) | 1 |
| **ID Gerät** | Geräte-ID, eindeutig im Raum (1 = Master) | 1-25 | 1 |
| **Geräte-Phase (A\|B)** | Startphase des Geräts | A oder B | A |
| **Gerätename** (*0.10.60*) | Optionaler sprechender Name, erscheint in den Web-Dashboards des Raums | max. 31 Byte | (leer) |
| **Lüftertyp** (*1.1.0*) | In diesem Gerät eingebauter Lüfter — PWM-Kennlinie und Luftmenge je Stufe, siehe [Lüftertypen](de_hardware-and-wiring.md#lüftertypen-lüftertyp) | VentoMaxx Original (ebm-papst 4412) oder ebm-papst AxiRev 126 | VentoMaxx Original |

> ⚠️ **Stockwerk und Raum 0 nicht verwenden:** Die Eingabefelder erlauben zwar 0, ein Gerät mit Stockwerk **oder** Raum 0 sendet aber keine Suchrufe (Discovery-Broadcasts) und findet die anderen Geräte seines Raums nicht. Die Nummerierung beginnt deshalb bei 1 — z. B. Stockwerk 1 = Erdgeschoss, Stockwerk 2 = Obergeschoss.

**Hinweis zu ESP-NOW:** Die Kommunikation erfolgt automatisch über ein **hybrides Discovery-System**. Neue Geräte finden sich per Broadcast, der restliche Datenaustausch erfolgt ressourcenschonend und sicher per **Unicast**. Es ist **keine manuelle MAC-Konfiguration** erforderlich!

### Phase A vs. Phase B

**Phase A:** Startet mit **Zuluft** (Rein)  
**Phase B:** Startet mit **Abluft** (Raus)

Die Phase bezieht sich auf den Raum (hinein / hinaus), nicht auf die Wand, an der das Gerät sitzt.

**Regel:** Bei der Wärmerückgewinnung arbeiten die Geräte eines Raums im Gegentakt. Damit gleich viel Luft hinein- wie hinausströmt, sollten im Raum **gleich viele Geräte Phase A und Phase B** haben — ein **Paar braucht also ein Gerät mit Phase A und eines mit Phase B**, egal ob die beiden an derselben oder an gegenüberliegenden Wänden sitzen. Beim Durchlüften bläst Phase A dauerhaft hinein und Phase B hinaus; für eine Querlüftung setzt man das A-Gerät an die eine und das B-Gerät an die gegenüberliegende Seite der Wohnung.

## 🚀 Workflow: Geräte einrichten

### 1. Firmware flashen (einmalig)

Alle Geräte derselben Hardware-Variante erhalten die **gleiche** Firmware (Beispiel: Vollvariante):

```bash
esphome run ventosync.yaml
```

### 2. In Home Assistant einbinden

1. Gerät mit WLAN verbinden (Fallback-AP oder vorkonfiguriert)
2. In Home Assistant wird das Gerät automatisch erkannt
3. Integration hinzufügen

### 3. Geräte-Konfiguration setzen

> 💡 **Ohne Home Assistant:** Seit 0.10.56 öffnet das lokale Web-Dashboard (`http://<device-ip>/`) auf einem noch nicht eingerichteten Gerät einen **Einrichtungs-Assistenten** — Stockwerk/Raum, Geräte-ID mit Prüfung gegen die im Raum schon vergebenen IDs, Phase mit Vorschlag, Lüftertyp (seit 1.1.0), danach Betriebsmodus, Grundeinstellungen der Smart-Automatik, Klima-Koordination, Urlaubsvorgabe und Kindersicherung (seit 0.10.58). Siehe [Lokales Web-Dashboard → Einrichtungs-Assistent](de_local-web-dashboard.md#-einrichtungs-assistent-01056).

In Home Assistant unter dem Gerät findest du folgende Einstellungen:

#### Beispiel: Wohnzimmer, Stockwerk 1, Gerät 1

```text
ID Stockwerk:         1
ID Raum:              2  (z.B. Wohnzimmer)
ID Gerät:             1  (Erstes Gerät im Raum = Master)
Geräte-Phase (A|B):   Phase A (Startet mit Zuluft)
```

#### Beispiel: Wohnzimmer, Stockwerk 1, Gerät 2 (Paar-Betrieb)

```text
ID Stockwerk:         1
ID Raum:              2  (Gleicher Raum!)
ID Gerät:             2  (Zweites Gerät im Raum)
Geräte-Phase (A|B):   Phase B (Startet mit Abluft) — Gegenstück zu Gerät 1, ein Paar braucht A und B!
```

### 4. ESP-NOW Kommunikation (automatisch)

**Keine manuelle Konfiguration erforderlich!**

Die ESP-NOW Kommunikation nutzt ein hybrides Modell aus **Broadcast** und **Unicast**:

✅ **Broadcast zur Entdeckung:** Der Broadcast-Modus (`FF:FF:FF:FF:FF:FF`) wird **nur** verwendet, um neue Peers im gleichen Stockwerk und Raum automatisch zu identifizieren.
✅ **Unicast für den Betrieb:** Sobald sich Peers gefunden haben, erfolgt die gesamte operative Kommunikation (Status-Updates, Einstellungs-Sync) gezielt per **Unicast**. Dies ist deutlich zuverlässiger (Hardware-ACK) und reduziert die Funk-Last.
✅ **Masterrolle (Device ID 1):** Das Gerät mit der **Device ID 1** übernimmt automatisch die Masterrolle: Es gibt den Takt der Lüftungszyklen vor, und sein Heartbeat bestätigt Modus, Lüfterstufe (Smart-Automatik) und die raumweiten Einstellungen.
✅ **Dezentrale Befehlsverteilung:** Befehle (z.B. Intensitätsänderungen oder Modus-Wechsel) werden von **jedem** Gerät in der Gruppe entgegengenommen. Das auslösende Gerät verteilt die Änderung sofort per Unicast an alle anderen Peers der Gruppe.
✅ **Gruppen-Synchronität:** Geht eine Änderung auf dem Funkweg verloren, korrigiert sie der nächste Heartbeat des Masters (`Sync Intervall`, Standard 1 min).

**Vorteile:**

- 🚀 **Plug & Play** - Es müssen keine MAC-Adressen eingetragen werden, Peers finden sich von selbst
- 🔄 **Zuverlässigkeit** - Unicast mit Empfangsbestätigung (Hardware-ACK)
- 🛡️ **Sicher** - Authentifizierte Pakete (Raumschlüssel) und Filterung nach Stockwerk und Raum

### 5. Speichern & Fertig

Die Werte werden **automatisch im Flash** gespeichert und bleiben nach Neustarts erhalten.

## 🏢 Beispiel-Konfiguration: Mehrgeschossiges Haus

Stockwerk- und Raum-IDs beginnen bei **1** (mit 0 sendet ein Gerät keine Suchrufe, siehe oben).

### Erdgeschoss (Floor 1)

| Raum | Gerät | Floor ID | Room ID | Device ID | Phase |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Küche | 1 | 1 | 1 | 1 | A |
| Küche | 2 | 1 | 1 | 2 | B |
| Wohnzimmer | 1 | 1 | 2 | 1 | A |
| Wohnzimmer | 2 | 1 | 2 | 2 | B |

### Obergeschoss (Floor 2)

| Raum | Gerät | Floor ID | Room ID | Device ID | Phase |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Schlafzimmer | 1 | 2 | 1 | 1 | A |
| Schlafzimmer | 2 | 2 | 1 | 2 | B |
| Kinderzimmer | 1 | 2 | 2 | 1 | A |
| Bad | 1 | 2 | 3 | 1 | A |

Ein Einzelgerät (Kinderzimmer, Bad) hat kein Gegenstück; seine Phase ist dann beliebig.

## 🔄 ESP-NOW Synchronisation

Geräte kommunizieren nur mit anderen Geräten, die:

- ✅ **Gleiche Floor ID** haben
- ✅ **Gleiche Room ID** haben
- ✅ **Unterschiedliche Device ID** haben
- ✅ **Gleichen Raumschlüssel** haben (im Web-Dashboard gesetzt, sonst der Standard `espnow_key` der Firmware) — Pakete mit anderem Schlüssel werden verworfen
- ✅ **Gleiche ESP-NOW-Protokollversion** haben (aktuell v16) — alle Geräte eines Raums gemeinsam flashen

### Beispiel: Paar-Betrieb

```text
Gerät A: Floor 1, Room 2, Device 1, Phase A
Gerät B: Floor 1, Room 2, Device 2, Phase B
```

Diese beiden Geräte synchronisieren sich automatisch:

- Gerät A: Zuluft → Gerät B: Abluft
- Nach 70 s (Stufe 1) bis 50 s (Stufe 10) wechseln beide die Richtung
- Kontinuierlicher Luftaustausch mit Wärmerückgewinnung

## 🛠️ Technische Details

### Persistenz

Die drei IDs sind Template-Numbers mit `restore_value: true` (`packages/base/device_config.yaml`) und liegen im **Flash-Speicher**:

```yaml
- platform: template
  name: "ID Stockwerk"
  id: config_floor_id
  restore_value: true  # ← Persistent!
```

### Echtzeit-Update

Änderungen werden sofort an den VentilationController übergeben:

```yaml
set_action:
  then:
    - lambda: "update_config_id(ventosync::config::ConfigField::FLOOR_ID, x);"
```

### Logging

Alle Änderungen werden geloggt:

```text
[config] Floor ID updated to: 2
[config] Room ID updated to: 3
[config] Device ID updated to: 1
[config] Phase updated to: B (Phase B (Startet mit Abluft))
```

## 📱 Home Assistant UI

Die Einstellungen erscheinen als **Number-Inputs** und **Select-Dropdown**:

```text
┌─────────────────────────────────────┐
│ VentoSync                           │
├─────────────────────────────────────┤
│ ID Stockwerk                [  1  ] │
│ ID Raum                     [  2  ] │
│ ID Gerät                    [  1  ] │
│ Geräte-Phase (A|B)          [ A ▼ ] │
├─────────────────────────────────────┤
│ Lüftermodus                 [Wärme▼]│
│ Durchlüften Dauer (min)     [ 30  ] │
└─────────────────────────────────────┘
```

## ⚠️ Wichtige Hinweise

### Beim ersten Einrichten

1. **Stockwerk & Raum** zuerst setzen
2. **Geräte-ID** eindeutig vergeben (1, 2, 3, ...)
3. **Phase** so wählen, dass im Raum gleich viele Geräte Phase A und Phase B haben (Paar: A + B)
4. Kein Neustart nötig: Das Gerät sucht nach einer Änderung von Stockwerk oder Raum sofort nach den Geräten des neuen Raums

### Phase-Auswahl

- **Paar** (zwei Geräte im Raum) → ein Gerät **Phase A**, eines **Phase B** — unabhängig von der Wand
- **Mehrere Geräte** → möglichst gleich viele A und B (bei ungerader Anzahl eines mehr A oder B)
- **Einzelgerät** → Phase beliebig (Standard: A)
- Der Einrichtungs-Assistent im Web-Dashboard zählt die Phasen der Geräte im Raum und schlägt die passende vor

### Änderungen während Betrieb

- Änderungen werden **sofort** wirksam
- Eine neue **Stockwerk- oder Raum-ID** leert die Peer-Liste und startet sofort Suchruf und Statusabfrage im neuen Raum; daraus übernimmt das Gerät Modus und Stufe
- Die Suche wiederholt sich alle 5 min; von Hand startet sie der Button `Force ESPNOW Discovery`

## 🔍 Troubleshooting

### Geräte synchronisieren nicht

**Problem:** Zwei Geräte im gleichen Raum arbeiten nicht zusammen.

**Lösung:**

1. Prüfe Floor ID und Room ID (müssen identisch und dürfen nicht 0 sein!)
2. Prüfe Device ID (müssen unterschiedlich sein!)
3. Prüfe, ob alle Geräte dieselbe Firmware-Version und denselben Raumschlüssel haben
4. Drücke `Force ESPNOW Discovery`

### Falsche Luftrichtung

**Problem:** Gerät bläst in die falsche Richtung.

**Lösung:**

1. Ändere Phase von A → B oder B → A
2. Beobachte Verhalten
3. Bei Paar-Betrieb: Die beiden Geräte müssen gegenläufig blasen (eines hinein, eines hinaus) — also unterschiedliche Phasen haben. Bläst ein Gerät trotz richtiger Phase falsch herum, ist der Lüfter verkehrt herum eingebaut oder angeschlossen; dann seine Phase tauschen, sodass die Luftrichtungen wieder gegenläufig sind

### Werte werden nicht gespeichert

**Problem:** Nach Neustart sind alte Werte wieder da.

**Lösung:**

1. ESPHome schreibt Änderungen verzögert in den Flash (bis zu 1 min) → direkt nach einer Änderung nicht den Strom trennen
2. `Auf Standardwerte zurücksetzen` und ein USB-Flash, der den Flash löscht oder die Partitionstabelle ändert, setzen die IDs zurück
3. Prüfe Logs auf Fehler

## 📚 Weiterführende Informationen

- **Konfigurations-Handler:** `components/helpers/config_helpers.h`
- **Packet-Struktur:** `VentilationPacket` in `components/ventilation_group/ventilation_packet.h`
- **Synchronisations-Logik:** `components/helpers/network_sync.h`

---

**Vorteil dieser Lösung:** Du kannst **eine Firmware** je Hardware-Variante erstellen und auf alle Geräte dieser Variante flashen. Die individuelle Konfiguration erfolgt dann bequem über die Home Assistant UI - kein Code-Anpassen mehr nötig! 🎉
