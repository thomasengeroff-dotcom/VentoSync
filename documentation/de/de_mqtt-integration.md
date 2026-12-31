# 🔌 MQTT-Integration für externe Systeme

[![Language: EN](https://img.shields.io/badge/Language-EN-blue.svg)](../en/en_mqtt-integration.md)

VentoSync unterstützt optionales MQTT-Publishing zur Integration in **Node-RED**, **openHAB**, **ioBroker**, **IP-Symcon**, **LOXONE**, **Homey** und jede andere MQTT-basierte Automatisierungsplattform — ohne die native Home Assistant Integration zu beeinträchtigen.

---

## 🌐 Unterstützte Systeme & Kompatibilität

VentoSync lässt sich dank des hybriden Integrationsmodells (Native ESPHome API, MQTT und lokales Web-Dashboard) in nahezu jedes moderne Smart-Home-Ökosystem einbinden:

| Ökosystem / Plattform | Integrationsart | Beschreibung / Protokoll |
|---|---|---|
| **🏠 Home Assistant** | **Nativ** *(Primär)* | Tiefenintegration über die ESPHome Native API (`api:`). Automatische Erkennung aller Sensoren, Steuerungen, Betriebsmodi und Diagnose-Entitäten. |
| **🔴 Node-RED** | **Direkt** *(MQTT)* | Vollständige bidirektionale Steuerung und Telemetrie über MQTT-Topics und Befehle. |
| **⭕ openHAB** | **Direkt** *(MQTT)* | Anbindung über generische MQTT Things und Channels mit vollständiger Telemetrie- und Steuerungsfunktionalität. |
| **🔵 ioBroker** | **Direkt** *(MQTT)* | Integration über den ioBroker MQTT Broker/Client Adapter. |
| **🟦 IP-Symcon (SYMCON)** | **Direkt** *(MQTT)* | Bidirektionale Kommunikation über das native MQTT Server/Client Modul. |
| **🟩 LOXONE** | **Direkt** *(MQTT)* | Anbindung über das Loxone Miniserver MQTT-Gateway oder HTTP-Endpunkte. |
| **🌈 Homey** | **Direkt** *(MQTT)* | Integration über Homey MQTT Hub & Client Apps. |
| **🍏 Apple Home (HomeKit)** | **Indirekt** *(Bridge)* | Weiterleitung über die Home Assistant HomeKit Bridge oder Matter-Integration. |
| **🏠 Google Home** | **Indirekt** *(Bridge)* | Weiterleitung über die Home Assistant Google Assistant Integration. |
| **🔊 Amazon Alexa** | **Indirekt** *(Bridge)* | Weiterleitung über die Home Assistant Alexa Integration. |

---

## ✨ Übersicht

Das MQTT-Integrationspaket (`packages/integration/mqtt.yaml`) bindet die native ESPHome MQTT-Komponente parallel zur bestehenden Native API ein. Alle registrierten Entitäten (Sensoren, Selects, Numbers, Switches, Buttons, Fans, Text-Sensoren, Binärsensoren, Events) werden automatisch an einen MQTT-Broker übertragen — ganz ohne Konfigurationsaufwand pro Entität.

**Zentrale Design-Entscheidungen:**

- **Additiv, kein Ersatz**: Die native Home Assistant API (`api:`) bleibt aktiv und unverändert. MQTT dient als zweiter, unabhängiger Datenkanal.
- **`discovery: false`**: Die MQTT-Discovery ist explizit deaktiviert, um zu verhindern, dass ESPHome Entitäten über MQTT doppelt in Home Assistant registriert (**keine doppelten Entitäten**).
- **Opt-In**: Das MQTT-Paket ist in keiner Hardwarevariante standardmäßig aktiv und muss bei Bedarf explizit eingetragen werden.

---

## 🛠️ Einrichtung

### Voraussetzungen

- Ein laufender MQTT-Broker (z.B. [Mosquitto](https://mosquitto.org/) als Home Assistant Add-on oder eigenständige Instanz)
- Broker-Zugangsdaten (Benutzername/Passwort)

### Schritt 1: MQTT-Secrets hinzufügen

In deiner `secrets.yaml` (siehe `secrets_example.yaml` als Vorlage) eintragen:

```yaml
mqtt_broker: "192.168.1.100"     # IP oder Hostname deines MQTT-Brokers
mqtt_port: "1883"                # Standard MQTT-Port
mqtt_username: "dein_benutzername"
mqtt_password: "dein_passwort"
```

### Schritt 2: MQTT-Paket aktivieren

Füge eine einzelne Zeile im `packages:`-Abschnitt deiner Hardware-YAML ein (z.B. `ventosync.yaml`, `ventosync_nosensor.yaml`, etc.):

```yaml
packages:
  base: !include packages/base/ventosync_base.yaml
  # ... bestehende Pakete ...
  mqtt_integration: !include packages/integration/mqtt.yaml    # <-- Diese Zeile hinzufügen
```

### Schritt 3: Kompilieren und Flashen

```bash
esphome compile ventosync.yaml
esphome upload ventosync.yaml --device <IP>
```

> [!NOTE]
> Die fertige Release-Firmware `ventosync-nosensor-mqtt` ist mit einem Platzhalter-Broker (`127.0.0.1`) kompiliert, denn Broker-Adresse und Zugangsdaten werden beim Kompilieren festgelegt. Sie erreicht daher nie einen Broker. Für MQTT ist ein eigener Build nötig.

> [!WARNING]
> Auf einem Gerät mit eigenem MQTT-Build keine Firmware-Updates über Home Assistant oder das Web-Dashboard installieren: Das Update ersetzt ihn durch die öffentliche Release-Firmware, und MQTT funktioniert nicht mehr (gar kein MQTT oder nur der Platzhalter-Broker). Stattdessen das Repository aktualisieren und Schritt 3 wiederholen.

---

## 📡 Beispiel MQTT-Topics

Nach der Aktivierung publiziert das Gerät Status-Updates unter dem `topic_prefix`, das aus den **Substitutionen** `floor_id`, `room_id` und `device_id` des Firmware-Builds gebildet wird (Standard 1/1/1, siehe [Multi-Geräte Setups](#-multi-geräte-setups)). Für einen Build mit `floor_id: 1`, `room_id: 1`, `device_id: 1` lautet das Topic-Präfix `ventosync/1/1/1`:

| Entitätstyp | Topic | Beispiel-Payload |
|---|---|---|
| **Sensor** (CO2) | `ventosync/1/1/1/sensor/scd41_co2/state` | `823` |
| **Sensor** (Temperatur) | `ventosync/1/1/1/sensor/scd41_temperatur/state` | `22.4` |
| **Select** (Modus) | `ventosync/1/1/1/select/l__ftermodus/state` | `Smart-Automatik` |
| **Switch** (Kindersicherung) | `ventosync/1/1/1/switch/kindersicherung/state` | `ON` |
| **Number** (Lüfterstufe) | `ventosync/1/1/1/number/l__fter_intensit__t/state` | `5` |
| **Fan** (Lüfter) | `ventosync/1/1/1/fan/ventosync_hrv/state` | `ON` |
| **Binary Sensor** (Filteralarm) | `ventosync/1/1/1/binary_sensor/filterwechsel_alarm/state` | `OFF` |
| **Text Sensor** (Richtung) | `ventosync/1/1/1/sensor/l__fter_richtung/state` | `Zuluft (Rein)` |
| **Verfügbarkeit** | `ventosync/1/1/1/status` | `online` |

Der letzte Teil ist die Objekt-ID von ESPHome, gebildet aus dem **Entitätsnamen** (nicht aus der YAML-ID oder der Home-Assistant-Entitäts-ID): Kleinschreibung, Leerzeichen werden zu `_`, jedes andere Sonderzeichen wird je UTF-8-Byte zu `_` — ein Umlaut also zu **zwei** Unterstrichen (`Lüftermodus` → `l__ftermodus`). Text-Sensoren erscheinen unter `sensor/`. Alle Topics eines Geräts zeigt: `mosquitto_sub -h <broker> -u <user> -P <passwort> -v -t 'ventosync/1/1/1/#'`.

Befehls-Topics für steuerbare Entitäten folgen dem Muster `ventosync/<floor>/<room>/<device>/<domain>/<object_id>/command`, z.B. `ventosync/1/1/1/select/l__ftermodus/command` mit dem Payload `Smart-Automatik`. Die Stufe der Fan-Entität hat ein eigenes Topic: `…/fan/ventosync_hrv/speed_level/command` (1–10).

---

## 🏠 Multi-Geräte Setups

Jedes Gerät braucht einen **eigenen Build mit eigenen Substitutionen** — sonst publizieren alle Geräte unter `ventosync/1/1/1`.

Das MQTT `topic_prefix` wird beim Kompilieren aus den Substitutionen `${floor_id}`, `${room_id}` und `${device_id}` gebildet (Standard 1/1/1 in `packages/base/ventosync_core.yaml`). Es folgt **nicht** den IDs, die zur Laufzeit in Home Assistant oder im Einrichtungs-Assistenten gesetzt werden. Trage die Substitutionen in der Hardware-YAML jedes Geräts mit denselben Werten wie seine Laufzeit-IDs ein:

```yaml
substitutions:
  # ... bestehende Substitutionen ...
  floor_id: "1"
  room_id: "2"
  device_id: "1"
```

**Beispiel:** Drei Geräte in zwei Räumen, jedes mit seinen eigenen IDs gebaut, erzeugen getrennte Topic-Bäume:

| Gerät | Stockwerk | Raum | Geräte-ID | Topic-Präfix |
|--------|-------|------|-----------|--------------|
| Büro Gerät 1 | 1 | 1 | 1 | `ventosync/1/1/1/...` |
| Büro Gerät 2 | 1 | 1 | 2 | `ventosync/1/1/2/...` |
| Schlafzimmer | 1 | 2 | 1 | `ventosync/1/2/1/...` |

> [!TIP]
> Du kannst alle Geräte eines Stockwerks mit `ventosync/1/#`, alle Geräte eines Raums mit `ventosync/1/1/#` oder alle VentoSync-Geräte mit `ventosync/#` abonnieren.

---

## ⚙️ Broker-Konfigurationsbeispiele

### Mosquitto via Home Assistant Add-on

1. Installiere das **Mosquitto broker** Add-on in Home Assistant
2. Erstelle einen dedizierten MQTT-Benutzer unter **Einstellungen > Personen > Benutzer** (z.B. `ventosync_mqtt`)
3. Trage die Zugangsdaten in deine `secrets.yaml` ein:
   ```yaml
   mqtt_broker: "homeassistant.local"
   mqtt_port: "1883"
   mqtt_username: "ventosync_mqtt"
   mqtt_password: "dein_sicheres_passwort"
   ```

### Eigenständiges Mosquitto

Beispiel `mosquitto.conf` ACL-Eintrag für VentoSync:

```
# Lese-/Schreibzugriff für VentoSync auf den gesamten Baum
user ventosync
topic readwrite ventosync/#

# Oder beschränkt auf ein bestimmtes Gerät (Stockwerk 1, Raum 1, Gerät 1):
# topic readwrite ventosync/1/1/1/#
```

---

## ❓ Häufige Fragen (FAQ)

### Warum ist `discovery: false` erforderlich?

Ohne `discovery: false` würde die MQTT-Komponente von ESPHome Home-Assistant-Discovery-Nachrichten für jede Entität senden. Da VentoSync bereits die native ESPHome API nutzt (`packages/integration/homeassistant.yaml`), würden dadurch **doppelte Entitäten** entstehen. Das Deaktivieren der Discovery verhindert dies zuverlässig.

### Kann ich MQTT auch ohne Home Assistant nutzen (keine native API)?

Ja. `reboot_timeout: 0s` ist im `api:`-Block bereits gesetzt (`packages/base/esp32c6_common.yaml`), das Gerät startet also ohne verbundene HA-Instanz nicht neu. Die `api:`-Komponente sollte bleiben: `esphome logs` und Home Assistant nutzen sie.

### Was passiert, wenn der Broker nicht erreichbar ist?

Die Lüftung läuft weiter, und das Gerät verbindet sich von selbst wieder, sobald der Broker erreichbar ist. Seit *1.2.2* setzt `packages/integration/mqtt.yaml` dafür `reboot_timeout: 0s`; davor startete das Gerät ohne Broker-Verbindung alle 15 Minuten neu (ESPHome-Standard).

### Beeinflusst MQTT die Systemleistung?

Die MQTT-Komponente benötigt minimal RAM und Netzwerktraffic. Selbst bei der ressourcenschonenden `nosensor`-Variante hat dies keinen spürbaren Einfluss auf das Timing der PID-Regelschleife. Über den Diagnosesensor `Freier Speicher (RAM)` kann dies nach Aktivierung überprüft werden.
