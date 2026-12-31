# 📡 ESP-NOW Funk-Mesh & Raum-Synchronisation

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_esp-now-communication.md)


VentoSync nutzt **ESP-NOW** (über die [ESPHome ESP-NOW Komponente](https://esphome.io/components/espnow.html)) für die direkte, ultra-latenzarme Kommunikation von Gerät zu Gerät. ESP-NOW arbeitet direkt auf der MAC-Schicht im 2,4-GHz-Band, ohne Umweg über einen zentralen WLAN-Router oder Steuerkabel.

<p align="center">
  <img src="../../EasyEDA-Pro/PCB%20mounting/PCB-ANT-in-Gehäuse.jpg" alt="Externe Antenne im Gehäuse" width="500" />
</p>

---

## 💡 Architekturentscheidung: Warum ESP-NOW statt Powerline (PLC)?

Kommerzielle Systeme wie das originale VentoMaxx setzen auf **Powerline Communication (PLC)** über die 230V-Stromleitung, um Lüfterpaare zu synchronisieren. Im Wohnalltag führt PLC jedoch häufig zu Problemen:
* Hohe Anfälligkeit für Störungen durch Phasenverschiebungen bei unterschiedlichen Stromkreisen.
* Starke Beeinträchtigung durch Schaltnetzteile, LED-Treiber und Wechselrichter moderner Photovoltaikanlagen.
* Erfordert oft teure Phasenkoppler im Sicherungskasten.

Ein reiner Betrieb über herkömmliches WLAN hingegen erzeugt eine dauerhafte Abhängigkeit vom WLAN-Router und dessen Verfügbarkeit.

**ESP-NOW** ist der moderne, optimale Mittelweg: Es baut ein extrem robustes, schnelles und direktes 2,4-GHz-Funknetzwerk zwischen den Lüftern auf — ohne Leitungen, ohne Phasenprobleme und mit voller lokaler Autonomie.

---

## ⚡ Zentrale Vorteile

* 🌐 **Vollständige WLAN-Unabhängigkeit**: Die Geräte benötigen keinen aktiven WLAN-Router für den synchronen Lüftungsbetrieb. Fällt das Heim-WLAN aus, arbeitet die Raum-Lüftungsgruppe ungestört weiter.
* 🛡️ **Netzwerk-Immunität**: Direkte Punkt-zu-Punkt-Kommunikation hängt nicht vom Router und dessen Auslastung ab. Sie nutzt aber denselben 2,4-GHz-Kanal wie das WLAN, starke Funkstörungen dort betreffen sie also ebenfalls.
* ⚡ **Nahezu verzögerungsfreie Übertragung**: Nach der Discovery sind keine TCP/IP-Handshakes erforderlich. Jedes Gerät taktet seine Richtungswechsel selbst; der Master sendet seine Zyklusposition bei jedem Wechsel und mit jedem Heartbeat, und die anderen Geräte gleichen sich an, sobald sie um mehr als 500 ms abweichen.
* 🔌 **Keine Steuerleitungen**: Kein Verlegen von Datenkabeln zwischen Wänden oder Räumen erforderlich.
* 📡 **Dynamische Discovery & NVS-Persistenz**: Geräte im selben Raum finden sich automatisch und speichern die MAC-Adressen der Partnergeräte dauerhaft im Flash-Speicher (NVS).
  > [!NOTE]
  > Die Peer-Liste ist auf **10 Peers** pro Gerät begrenzt (`MAX_PEERS`) und passt damit immer in die 254-Zeichen-Begrenzung der ESPHome Globals — mehr als ausreichend für jeden Wohnraum.
* ⚙️ **Effiziente Unicast-Kommunikation**: Nach der ersten Erkennung erfolgen alle Sync-, Status- und PID-Datenübertragungen über gezielte Unicast-Pakete (nur eine Statusabfrage ohne bekannte Peers geht als Broadcast hinaus), was das 2,4-GHz-Frequenzband schont und die Stabilität maximiert.
* 🔄 **Echtzeit-Spiegelung von Einstellungen**: Änderungen an Parametern (CO2-Grenzwerte, Lüfterstufen, Betriebsmodi) an einem Gerät werden sofort drahtlos auf alle Peers der Raumgruppe übertragen.

---

## 🔍 Discovery- & Kopplungs-Ablauf

```mermaid
sequenceDiagram
    autonumber
    participant D1 as Gerät 1 (Neu / Start)
    participant D2 as Gerät 2 (Bestehender Peer)

    D1->>D2: Broadcast ROOM_DISC (Floor ID, Room ID)
    Note over D2: Prüfung: Stimmen Floor ID & Room ID überein?
    D2->>D1: Unicast ROOM_CONF (Floor ID, Room ID)
    Note over D1,D2: MAC-Adressen im Flash (NVS) speichern
    loop Normalbetrieb
        D1->>D2: Unicast Sync / Modus / PID-Bedarf
        D2->>D1: Unicast Status & Heartbeat
    end
```

1. **Broadcast (`ROOM_DISC`)**: Ein startendes Gerät oder eines, dessen Etagen- oder Raum-ID geändert wurde, sendet ein Suchpaket an alle (`FF:FF:FF:FF:FF:FF`).
2. **Matching**: Empfänger prüfen, ob Etagen- und Raum-ID mit den eigenen Parametern übereinstimmen.
3. **Handshake (`ROOM_CONF`)**: Bei Übereinstimmung wird der Sender gespeichert und eine Unicast-Bestätigung zurückgesendet.
4. **Persistenz**: Die Peer-Liste übersteht Neustarts und ermöglicht sofortige Synchronisation direkt nach dem Booten.

---

## 🔒 Protokoll-Architektur & Paketvalidierung (v19)

* **Frame-Authentifizierung (v13)**: Jeder Frame — Statuspakete, Heartbeats und die Discovery-Strings, Unicast wie Broadcast — trägt einen 16-Byte-Trailer mit Frame-Zähler und HMAC-SHA256-Tag (siehe *Sicherheit* unten). Frames ohne gültigen Tag oder mit veraltetem Zähler werden verworfen, bevor irgendetwas ausgewertet wird. Firmware ≥ 0.10.43 verwirft v12-Frames — **alle Geräte eines Raums flashen** und ihnen denselben `espnow_key` geben.
* **Magic Header**: Jedes Statuspaket (`VentilationPacket`) beginnt mit einem festen Prüfbyte (`0x42`), um fremde oder fehlerhafte 2,4-GHz-Pakete sofort zu verwerfen.
* **Firmware-Versionsprüfung**: Strikte Validierung verhindert Fehlinterpretationen bei unterschiedlichen Firmware-Ständen.
* **Raumprüfung**: Pakete, deren Floor ID und Room ID nicht zum Empfänger passen, werden vollständig ignoriert (seit 1.0.2). Ein in einen anderen Raum verschobenes Gerät übernimmt daher keine Einstellungen und keine Stufen-Übersteuerung mehr aus seinem alten Raum, auch wenn die alten Geräte weiter an es senden.
* **Wiedereinstieg nach einem Neustart**: Ein startendes Gerät fragt den Raum nach seinem Zustand und übernimmt aus der ersten Antwort Modus, Stufe und den laufenden Durchlüften-Timer bzw. Stoßlüftungs-Ablauf. Seit *1.1.7* gilt das auch für den Master: Er hält seinen eigenen Heartbeat zurück, bis ein Gerät geantwortet hat (höchstens 15 Sekunden). Ohne Antwort macht er mit seinem gespeicherten Zustand weiter.
* **Schleifen-Schutz**: Übernommene Werte werden ohne neuen Broadcast angewendet (`notify = false`), und Geräte senden nur ihre **eigenen** Eingangswerte, nie einen aus Peers fusionierten Wert — gespiegelte Einstellungen und raumweite Maxima können daher nicht zwischen Geräten hin- und herspringen oder sich gegenseitig festhalten. (Sequenznummern gibt es im Paket nicht.)
* **Stufen-Übersteuerung (v12)**: Jedes Paket trägt die Stufen-Übersteuerung der Smart-Automatik des Raums (`auto_override_level`, `auto_override_remaining_s`). `MSG_STATE` eines beliebigen Geräts startet, ändert oder beendet sie; der Master-Heartbeat startet bzw. synchronisiert sie nur. Firmware ≥ 0.10.34 verwirft v11-Pakete — **alle Geräte eines Raums flashen**.
* **Urlaubs-Voreinstellung (v14)**: Jedes Paket trägt die raumweite Urlaubs-Voreinstellung (`vacation_preset_mode_index`, `vacation_preset_level`), übernommen wie die Slider aus `MSG_STATE` und dem Master-Heartbeat. Firmware ≥ 0.10.52 verwirft v13-Pakete — **alle Geräte eines Raums flashen**.
* **Sommerkühlung-Schwelle (v15)**: Jedes Paket trägt die raumweite `Smart-Automatik: Sommerkühlung Schwelle` (`summer_cooling_threshold`, 18–30 °C), übernommen wie die Slider aus `MSG_STATE` und dem Master-Heartbeat. Firmware ≥ 0.10.54 verwirft v14-Pakete — **alle Geräte eines Raums flashen**.
* **Gerätename (v16)**: Jedes Paket trägt den eigenen `Gerätename` des Senders (`device_name`, 32 Byte UTF-8, mit NUL aufgefüllt, leer = keiner), angezeigt auf den Peer-Karten der Dashboards der anderen Geräte. Nur zur Anzeige — nie übernommen oder weitergesendet; `parse()` terminiert das Feld, statt das Paket zu verwerfen. Firmware ≥ 0.10.60 verwirft v15-Pakete — **alle Geräte eines Raums flashen**.
* **Richtungstausch beim Durchlüften (v17)**: Für den [Frostschutz](de_comfort-and-safety-features.md#️-frostschutz) trägt jedes Paket den Zeitplan des Senders (`vent_swapped`, `vent_direction_elapsed_s`, `vent_swap_interval_min`). Übernommen wird nur der des Geräts mit der niedrigsten ID im Raum, normalerweise des Masters. Jedes Gerät tauscht danach nach eigener Uhr, ein verlorenes Paket bringt das Paar also nicht aus dem Takt. Firmware ≥ 1.3.0 verwirft v16-Pakete — **alle Geräte eines Raums flashen**.
* **CO2-Intensivlüftung (v18)**: Jedes Paket trägt die drei raumweiten Einstellungen der [CO2-Intensivlüftung](de_smart-automatic-logic.md#10-co2-intensivlüftung-seit-140) (`co2_boost_start`, `co2_boost_target`, `co2_boost_duration_min`), übernommen wie die Slider aus `MSG_STATE` und dem Master-Heartbeat, und in `room_flags2` Bit 0, ob der Sender sie nach seinem **eigenen** CO2-Sensor gerade fordert. Die Empfänger verknüpfen die frischen Meldungen per ODER und senden das Ergebnis nicht weiter. Firmware ≥ 1.4.0 verwirft v17-Pakete — **alle Geräte eines Raums flashen**.
* **Nachtbetrieb und Rückkehr aus dem Durchlüften (v19, 1.8.0)**: Jedes Paket trägt die raumweiten Einstellungen des [Nachtbetriebs](de_smart-automatic-logic.md#11-nachtbetrieb-seit-180) (`night_level`, `night_start_min`, `night_end_min` in Minuten seit Mitternacht, Schalter in `room_flags2` Bit 6), übernommen wie die Slider, und den Modus, in den der Raum nach dem Durchlüften zurückkehrt (`vent_return_mode_index`). Ihn übernehmen die Geräte nur, solange der Raum durchlüftet; so kehrt auch ein zwischendurch neu gestartetes Gerät in denselben Modus zurück.

---

## 🔐 Sicherheit: authentifiziert, nicht verschlüsselt

Seit 0.10.43 (Protokoll v13) ist jeder ESP-NOW-Frame mit einem Raum-Schlüssel **authentifiziert**, aber **nicht verschlüsselt**.

**Funktionsweise** (`components/ventilation_logic/espnow_auth.h`, mit Unit-Tests):

* Trailer `epoch (4) | seq (4) | tag (8)` an jedem Frame. `tag` = die ersten 8 Bytes von HMAC-SHA256(Schlüssel, Absender-MAC ‖ Nutzdaten ‖ epoch ‖ seq).
* Der Schlüssel wird beim Kompilieren (SHA-256) aus `espnow_key` in der `secrets.yaml` abgeleitet; die Passphrase selbst steht nicht in der Firmware. Release-Firmware verwendet das Repository-Secret `ESPNOW_KEY`.
* **Eigener Raumschlüssel** *(1.2.0)*: Ein im Web-Dashboard eingetragener Schlüssel (*Gerätekonfiguration → Raumschlüssel* oder Schritt 1 des Einrichtungs-Assistenten, 12–32 Byte) ersetzt den einkompilierten. Das Gerät leitet ihn genauso ab, speichert nur den abgeleiteten Schlüssel (NVS), verwirft seine bekannten Peers und sucht den Raum neu. Ein Raum wird Gerät für Gerät umgestellt: Bis das letzte den neuen Schlüssel hat, ignorieren sich Geräte mit verschiedenen Schlüsseln. Das Dashboard warnt, wenn ein Gerät mit gleicher Stockwerk- und Raum-ID, aber anderem Schlüssel in Reichweite ist.
* `epoch` wird einmal pro Boot hochgezählt und in den Flash geschrieben, `seq` pro Frame. Jedes Gerät merkt sich pro Absender das neueste `(epoch, seq)` und verwirft alles Ältere (Replay-Schutz). Die Absender-MAC geht in den Tag ein, ein mitgeschnittener Frame lässt sich also nicht unter einer anderen Adresse wiederverwenden.
* Verworfene Frames werden gezählt; das Log zeigt höchstens eine zusammenfassende Warnung pro Minute (`espnow_auth: Dropped N unauthenticated ESP-NOW frame(s); last from …: bad tag / unsigned / replayed`).

**Wogegen es schützt:** Ein Gerät in der Nähe ohne Schlüssel kann den Modus des Raums nicht mehr umschalten, Stufe oder raumweite Einstellungen nicht ändern und die Lüfter nicht über das Fenster-Flag anhalten — weder mit gefälschten noch mit wieder eingespielten mitgeschnittenen Frames.

**Verbleibende Einschränkungen:**

* **Mitlesbar**: Die Nutzdaten sind nicht verschlüsselt — jeder in Funkreichweite kann Modus, Lüfterstufe, CO2, Luftfeuchte und Temperaturen weiterhin lesen.
* **Standardschlüssel in der Release-Firmware**: Ohne eigenen Raumschlüssel gilt der einkompilierte. Bei den öffentlichen GitHub-Releases ist er für alle Nutzer gleich und lässt sich mit etwas Aufwand aus dem Binary auslesen. Für echten Schutz auf jedem Gerät einen eigenen Raumschlüssel setzen; er übersteht Updates.
* **Eintragen des Raumschlüssels**: Das Web-Dashboard nutzt unverschlüsseltes HTTP. Wer den Verkehr deines Netzes bereits mitschneidet, kann den Schlüssel in diesem Moment lesen.
* **Replay-Fenster nach Funkstille oder Neustart**: Das Replay-Gedächtnis liegt im RAM. Nach einem Neustart eines Geräts — oder wenn ein Absender länger als die Replay-Ablaufzeit still war (15 Minuten; das ESP-NOW-Sync-Intervall ist seit *1.0.0* auf 5 min begrenzt, zwei Heartbeats passen also immer hinein) — wird der erste Frame jedes Absenders angenommen, auch wenn er ein alter Mitschnitt ist; der nächste echte Frame des Absenders (nächster Heartbeat) löst ihn ab. Die Ablaufzeit lässt ein Gerät, dessen Flash gelöscht wurde (USB-Flash, Zähler beginnt neu), wieder in seinen Raum, ohne die anderen neu zu starten; bis dahin werden seine Frames verworfen.
* **Alle Geräte eines Raums brauchen denselben Schlüssel** — Geräte mit anderem Schlüssel ignorieren sich gegenseitig (Log: *bad tag*). Benachbarte VentoSync-Installationen mit eigenem Schlüssel sind damit nicht nur über Etagen-/Raum-ID getrennt.
* **Warum nicht die eingebaute ESP-NOW-Verschlüsselung?** ESPHome (geprüft bis 2026.12.2) legt Peers immer unverschlüsselt an, die eingebaute Verschlüsselung deckt nur Unicast ab (Discovery und, ohne bekannte Peers, Statusabfragen sind Broadcasts) und ist auf wenige verschlüsselte Peers begrenzt.

---

## 📶 Funk- & Antennen-Optimierung

Zur Gewährleistung maximaler Funkreichweite durch Betonwände und Decken:
* **Externe Antenne**: Der ESP32-C6 nutzt eine externe Rundstrahlantenne — auf PCB v1.0 (XIAO) über einen U.FL-Anschluss, auf PCB v2.0 (ESP32-C6-MINI-1U) über MHF III / W.FL.
* **Antennen-Routing (PCB v1.0)**: Die ESPHome-Firmware ist so konfiguriert, dass alle Funksignale über die externe Antenne statt über die interne PCB-Antenne geleitet werden, was die Signalstärke und Verbindungsqualität deutlich verbessert. Das Modul von PCB v2.0 hat keine interne Antenne und braucht keine Umschaltung.
