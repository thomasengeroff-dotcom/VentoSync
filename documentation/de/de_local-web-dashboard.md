# 📊 VentoSync Lokales Web-Dashboard

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_local-web-dashboard.md)


Das **VentoSync Lokale Web-Dashboard** ist eine eigenständige, browserbasierte Steuer- und Diagnose-Oberfläche, die direkt vom ESP32-C6 Mikrocontroller bereitgestellt wird. Sie ermöglicht die volle Steuerung, Live-Messung und Konfiguration ganz ohne Home Assistant oder externe Server.

---

## ✨ Hauptfunktionen

* **Modernes responsives Design**: High-End Dark-Mode UI basierend auf **Tailwind CSS**, optimiert für Smartphones, Tablets und Desktop-PCs.
* **Raumansicht mit animiertem Luftstrom** *(1.5.0)*: Die oberste Kachel zeigt den Raum im Schnitt: links draußen, in der Mitte die Wand mit bis zu sechs Geräten des Raums, rechts das Zimmer.
  * Die Luft strömt so, wie die Geräte gerade laufen: Richtung, Farbe (blau = kalt, orange = warm) und Tempo folgen Luftrichtung, Temperatur und Lüfterstufe. Der Lüfter dreht sich, der Keramikspeicher zeigt seinen Temperaturverlauf, ein Ring um den Lüfter die Stufe. Steht der Lüfter, steht auch die Luft.
  * *Wechsel in* zählt die Sekunden bis zum nächsten Richtungswechsel (Wärmerückgewinnung und Frostschutz beim Durchlüften).
  * Darunter stehen vier Kennzahlen: CO2 im Raum, Wärmerückgewinnung, Temperatur der ankommenden Zuluft und Lüfterstufe. Kennzahlen ohne passenden Sensor entfallen.
  * Die Animation läuft im Browser und belastet das Gerät nicht. Sie pausiert, wenn sie nicht zu sehen ist, und bleibt ein Standbild, wenn im Betriebssystem „Bewegung reduzieren“ eingeschaltet ist.
* **Automatik-Status** *(0.10.48)*: Über der Raumansicht steht, was die Lüftung gerade tut und warum — derselbe Text wie der HA-Sensor `Automatik-Status` (z. B. „CO2 erhöht: 1150 ppm (Soll 1000) → Stufe 5“), mit einem Punkt in der Farbe des Grundes (`automatik_grund`: rot = CO2-Notfall / Schimmelschutz / NOx, gelb = CO2-Intensivlüftung (*1.4.0*) / Fenster / Frostschutz / Urlaub / Übersteuerung / keine Daten, türkis = CO2- / Feuchte-Bedarf). Darunter zeigen Chips die aktiven Raum-Eingänge: Urlaubsmodus, Fenster offen (pausiert oder Sperre ignoriert), Frostschutz aktiv (*1.3.0*), CO2-Intensivlüftung (*1.4.0*), NOx-Stoßlüftung, Stufen-Übersteuerung mit Restzeit, Anwesenheit im Raum, Status der Klima-Koordination (nur bei eingeschaltetem Schalter), Kindersicherung, Filterwechsel fällig.
* **Graphen & Verlauf** *(0.10.49)*: drei **Chart.js**-Diagramme, umschaltbar zwischen **Live** (letzte 10 Minuten, alle 2 s, nur im Browser), **6 h** und **24 h**:
  * *Luftqualität & Regelung*: CO2, Lüfterstufe (0 = Aus) und PID-Bedarf (lokaler Sensorbedarf, nur in der Smart-Automatik) — zeigt, wie die Regelung arbeitet (Hysterese, Stufensprünge).
  * *Raumklima*: Raumtemperatur, relative und **absolute Feuchte** (g/m³, Magnus-Formel wie beim Enthalpie-Schutz).
  * *Wärmerückgewinnung*: Außenluft (`Außentemperatur`, bis 1.6.0 der NTC Zuluft), Zuluft nach WRG (Innen-NTC in der Zuluft-Phase, *0.10.51*), Abluft (NTC Abluft) und WRG-Wirkungsgrad. Die Wirkungsgrad-Achse zeigt 60–100 % und reicht nur bei niedrigeren Werten weiter nach unten (*0.11.2*).

  Jede Kurve mit eigener Einheit hat eine eigene Achse, deren Titel und Beschriftung die Farbe der Kurve tragen (*0.11.2*); nur die drei Temperaturen der Wärmerückgewinnung teilen sich die neutrale °C-Achse.

  Die Ansichten 6 h / 24 h kommen aus dem **Gerät** (`GET /history`): 5-Minuten-Mittelwerte der letzten 24 h in einem RAM-Ringpuffer (288 Punkte, ~5,2 KB). Sie überstehen also ein Neuladen der Seite und sind in jedem Browser gleich. Der Verlauf liegt nur im RAM (kein Flash-Verschleiß) und beginnt nach einem Neustart neu. Unter den Diagrammen zeigt eine **Statistik** Min / Mittel / Max über den gespeicherten Verlauf (bis 24 h, aus den 5-Minuten-Mitteln) für CO2, Temperatur, relative und absolute Feuchte, Lüfterstufe, Bedarf, Wirkungsgrad, Außenluft, Zuluft nach WRG und Abluft.
* **Excel-Download** *(1.5.0)*: Der Button *Excel herunterladen* bei *Graphen & Verlauf* speichert den gesamten Verlauf des Geräts (höchstens 24 Stunden, ein Wert je 5 Minuten) als echte `.xlsx`-Datei, unabhängig von der gewählten Ansicht. Die Blätter sind *Messwerte* (mit Zeitstempel und Zahlen, mit denen Excel rechnen kann), *Statistik*, *Ereignisse* und *Gerät*. Die Datei entsteht im Browser, ohne Internet und ohne fremden Dienst.
* **Ereignisprotokoll** *(1.5.0)*: Die Kachel zeigt mit Uhrzeit, was zuletzt passiert ist: Gerätestart, Moduswechsel, Grund der Automatik mit Messwert und Stufe (nach 30 s, damit kurze Schwankungen das Protokoll nicht füllen), Fenster, Urlaubsmodus, Filterwechsel, WLAN-Ausfall und Geräte des Raums, die nicht mehr erreichbar oder wieder verbunden sind. Das Gerät behält die letzten **100 Ereignisse im Arbeitsspeicher** (~1,2 KB), das älteste wird überschrieben. Es schreibt nichts in den Flash; nach einem Neustart beginnt das Protokoll neu. Für die Langzeit-Historie ist Home Assistant zuständig.
* **Verbindungsanzeige** *(0.10.49)*: unter dem Titel — türkis „Live-Verbindung (Stream)“, gelb „Verbunden (Abfrage alle 2 s)“ (Ausweichweg), rot „Keine Verbindung“. Kommen 6 s lang keine Daten, nennt ein roter Hinweis das Alter der angezeigten Werte („letzte Daten vor 34 s“) und die Kacheln werden abgeblendet — veraltete Werte sehen nie wie aktuelle aus. Jede Anfrage hat ein Timeout (4 s, `/history` 8 s).
* **Rückmeldung bei Änderungen** *(0.10.49)*: Eine Änderung gilt erst als bestätigt, wenn das Gerät den neuen Wert meldet (**„Gespeichert: …“**). Übernimmt das Gerät den Wert nicht innerhalb von 5 s, erscheint **„Nicht übernommen: … (aktuell …)“**; bei einer abgelehnten Anfrage der Grund (ungültiger Wert, Sicherheitsprüfung, Gerät ausgelastet, keine Verbindung), bei einer Zahl außerhalb des Gerätebereichs „Wert außerhalb min–max“. Die Meldungen erscheinen unten rechts; das Bedienelement wird wie bisher türkis / rot umrandet.
* **Gerätename** *(0.10.60)*: Ist ein `Gerätename` gesetzt (z. B. „VentoSync - DG Büro“), ersetzt er den Titel „WRG Lüftung Dashboard“ und den Titel des Browser-Tabs und steht über der Karte dieses Geräts sowie — per ESP-NOW übertragen (Protokoll v16) — über seiner Karte in den Dashboards der anderen Geräte des Raums (mit der Geräte-ID daneben); auch die Geräteliste des Einrichtungs-Assistenten zeigt ihn. Ohne Namen steht wie bisher „Gerät <ID>“. Einstellbar unter *Gerätekonfiguration* (oder in Schritt 2 des Assistenten) oder in Home Assistant (`text.geratename`); bis zu 31 Byte (Umlaute zählen doppelt). Den Namen aus der Geräteverwaltung von Home Assistant kann das Gerät nicht lesen — einmal hier oder in HA eintragen.
* **Gerät & System**: Gerätename, Geräte-ID (mit **MASTER**-Kennzeichnung bei Gerät 1), Floor / Raum, Phase, Firmware-Version und -Variante, mDNS-Hostname (*0.10.49*), Laufzeit, Ursache des letzten Neustarts (Einschalten, Software-Neustart, Absturz, Watchdog, Unterspannung …), WLAN-Signal, freier RAM (und das Minimum seit dem Start). Name, IDs und Phase werden in der Einstellungsgruppe *Gerätekonfiguration* eingestellt (*0.10.55*, Name *0.10.60*).
* **Einstellungen** — die Einstellungen des Geräts, gruppiert wie in HA; **RAUMWEIT** kennzeichnet raumweite Einstellungen (per ESP-NOW verteilt; das Gerät meldet sie seit *1.1.6* in `/meta` `room_wide`). Seit *1.0.0* ist die Kachel **standardmäßig zugeklappt** — ein Klick auf die Überschrift *Einstellungen* oder den runden Pfeil-Button rechts (seit *1.0.1* größer) öffnet sie; der Browser merkt sich den Zustand je Gerät (lokaler Speicher):
  * *Steuerung*: Modus, Lüfterstufe, Durchlüften-Dauer (0 = unbegrenzt), Kindersicherung, LED-Helligkeit (*1.10.0*), Bluetooth Proxy (nur `ventosync_nosensor_btproxy`).
  * *Smart-Automatik*: Min-/Max-Stufe, CO2- und Feuchte-Grenzwert, Anwesenheits-Anpassung, Übersteuerungsdauer, Sommerkühlung-Schwelle, Start-, Zielwert und Höchstdauer der CO2-Intensivlüftung (*1.4.0*).
  * *Nachtbetrieb* *(1.8.0)*: Schalter, höchste Stufe, Beginn und Ende.
  * *Klima-Koordination*: Schalter, CO2-Grenzwert, Max-Stufe, CO2-Notfallgrenze.
  * *NOx-Stoßlüftung*: raumweiter Schalter; die Schwelle nur bei den SGP41-Varianten.
  * *Urlaubsmodus*: Betriebsmodus und Stufe, beide raumweit (*0.10.52*).
  * *Netzwerk*: ESP-NOW-Sync-Intervall, ESP-NOW-Peerprüfung (Master-LED blinkt ohne Peers; je Gerät — bis 1.1.5 fälschlich als RAUMWEIT markiert).
  * *Gerätekonfiguration* *(0.10.55)*, seit 0.10.58 standardmäßig zugeklappt (nur beim Einrichten oder Umziehen eines Geräts nötig — ein Klick auf die Überschrift öffnet sie): Gerätename (*0.10.60*), Stockwerk-ID, Raum-ID, Geräte-ID, Phase A/B, *Lüftertyp* (eingebauter Lüfter, *1.1.0*), *Außenfühler Wärmeeinfluss* ([Außentemperatur](de_heat-recovery-and-efficiency.md#außentemperatur-seit-170), *1.7.0*) und „Fenstersperre ignorieren“ (alle pro Gerät) sowie die Buttons **„ESP-NOW Discovery starten“** und **„Gerät neu starten“** (mit Rückfrage). Eine Änderung von Stockwerk oder Raum startet wie bei den HA-Entitäten eine neue Peer-Suche.

  Zahlenfelder übernehmen ihre Grenzen vom Gerät (`/meta`); ein Wert außerhalb des HA-Slider-Bereichs wird nicht gesendet. Das Bedienelement wird kurz türkis (übernommen) oder rot (abgelehnt) umrandet.
* **Filter-Erinnerung** *(1.8.0)*: 14 Tage vor dem Filterwechsel zeigt die Wartungs-Kachel „Bald fällig“ und die Raumansicht den Hinweis „Filter bald fällig“. Ist der Wechsel fällig, erscheint wie bisher der Alarm.
* **Firmware-Updates** *(1.2.0)*: Die Kachel *Gerät & System* zeigt, ob es ein neueres Release gibt (das Gerät sucht selbst, *Nach Updates suchen* sucht sofort), mit Link zu den Änderungen. *Update installieren* installiert es nach einer Rückfrage, auch ohne Home Assistant; ein bis zwei Minuten lang regelt das Gerät nicht, dann startet es neu, alle Einstellungen bleiben, und die Seite lädt sich mit der neuen Version selbst neu. Von allein wird nie etwas installiert.
* **Raumschlüssel** *(1.2.0)*: *Gerätekonfiguration → Raumschlüssel (ESP-NOW)* setzt, erzeugt oder entfernt den eigenen Schlüssel des Raums (12–32 Zeichen, auf allen Geräten des Raums gleich, wird nicht wieder angezeigt). Siehe [ESP-NOW-Kommunikation → Sicherheit](de_esp-now-communication.md#-sicherheit-authentifiziert-nicht-verschlüsselt).
* **Home-Assistant-Schlüssel zurücksetzen** *(1.2.0)*: Button in der *Gerätekonfiguration* für den Fall, dass dein Home Assistant ohne Backup neu aufgesetzt wurde und das Gerät die Verbindung ablehnt.
* **Radar-Präsenz** dieses Geräts: seit *1.0.3* in *Aktuelle Sensordaten*.
* **Luftqualität, zwei Kacheln** *(1.0.3)*: *Dieses Gerät* zeigt, was das eigene Sensorboard misst (CO2, Bewertung, Temperatur, relative Luftfeuchtigkeit; ohne Sensor `--` und ein kurzer Hinweis). *Von der Automatik genutzt (Raum)* zeigt den raumweiten CO2- und Feuchtewert, mit dem die Smart-Automatik arbeitet (höchster Wert aus diesem Gerät und allen aktuellen Geräten des Raums: Klima-Koordination, Schimmelschutz, Automatik-Status). Die Firmware liefert sie (`/state`-Schlüssel `auto_room_co2`, `auto_room_rh`), die Seite rechnet nichts selbst; außerhalb der Smart-Automatik weist die Kachel darauf hin. Die Lüfterstufe selbst folgt dem höchsten PID-Bedarf im Raum, den jedes Gerät aus seinem eigenen Sensor berechnet. Die Werte der einzelnen Geräte stehen auf den Karten unter *Verbundene Geräte*.
* **Wartung** (seit *1.0.3* unter *Gerät & System*): Filter-Betriebstage, Filteralarm und ein Button **„Filterwechsel bestätigen“** (mit Rückfrage), der den Filterzähler wie der HA-Button `Filterwechsel (Reset)` zurücksetzt. Seit *1.6.0* steht hier auch der Befund der [Lüfterüberwachung](de_comfort-and-safety-features.md#-lüfterüberwachung-axirev-126); bei einer Störung erscheint zusätzlich oben *Lüfter-Störung* und ein Eintrag im Ereignisprotokoll. Ein [Sensorausfall oder hohe Luftfeuchtigkeit](de_comfort-and-safety-features.md#-sensorausfall--feuchte-warnung) erscheint ebenfalls oben und im Ereignisprotokoll.
* **Stufen-Slider in der Smart-Automatik**: Eine Stufenänderung startet die raumweite **Stufen-Übersteuerung** (wie die Stufen-Taste, Dauer `Smart-Automatik: Übersteuerung Dauer`, Standard 60 min). Ein Hinweis unter dem Slider zeigt die Restzeit (`/state`-Schlüssel `auto_override_min`); ein Moduswechsel beendet die Übersteuerung. Siehe [Smart-Automatik Logik](de_smart-automatic-logic.md#7-stufen-übersteuerung-stufen-taste).
* **SGP41 + SHT45 Sensorboard** (nur `ventosync_sgp41` / `ventosync_v2_sgp41`): Die Luftqualitäts-Kachel *Dieses Gerät* beschriftet den CO2-Wert als **„CO2-Äquivalent (VOC)“** und zeigt zusätzlich **VOC-Index** und **NOx-Index** (`/state`-Schlüssel `voc_index`, `nox_index`, nur von diesen Varianten gesendet). Andere Varianten behalten die Beschriftung „CO2“. Die Peer-Karten zeigen weiterhin „CO2“ — das ESP-NOW-Paket enthält den Sensortyp nicht.
* **Autarker Standalone-Betrieb**: Vollständig ohne Home Assistant nutzbar. Erreichbar unter `http://<deine-IP-Adresse>/` (oder `http://ventosync-a1b2c3.local/`); auch der Link **„Besuchen“** auf der Geräteseite in Home Assistant öffnet es. `/ui` funktioniert weiterhin (alte Lesezeichen).

> [!NOTE]
> Seit 0.10.55 ersetzt das Dashboard die native ESPHome-Seite unter `/`. ESPHomes `web_server`-Komponente bleibt nur in der Firmware (`local: false`, `log: false`), weil Home Assistant den „Besuchen“-Link aus dem gemeldeten Web-Port baut; `wrg_dashboard` startet vor ihr, daher beantwortet sein Handler `/`. Die native Entitätstabelle und die Log-Anzeige sind damit nicht mehr erreichbar — Logs über `esphome logs <variante>.yaml --device <ip>` oder das ESPHome-Add-on.

### 🏠 Dashboard aus Home Assistant öffnen

Ohne IP-Adresse oder Lesezeichen: In Home Assistant *Einstellungen → Geräte & Dienste → ESPHome* öffnen und das
VentoSync-Gerät wählen (oder eine seiner Entitäten anklicken und dann auf den Gerätenamen). In der Karte
**Geräte-Informationen** links öffnet der Link **„Besuchen“** (mit ⚙- und ↗-Symbol, unter dem Eintrag der
*ESPHome*-Integration) das Dashboard des Geräts in einem neuen Browser-Tab.

![Home-Assistant-Geräteseite eines VentoSync-Geräts mit dem Link „Besuchen“ in der Karte Geräte-Informationen](../screenshots/ha-device-page-visit.png)

* Der Link funktioniert überall, wo der Browser die IP-Adresse des Geräts erreicht — zu Hause oder unterwegs per VPN.
  Nur über Nabu Casa / eine externe HA-URL ist das Gerät selbst nicht erreichbar.
* Jedes Gerät hat seinen eigenen Link; von dort springt man über *„Dashboard dieses Geräts öffnen ↗“* auf den
  Peer-Karten zu den anderen Geräten des Raums.
* Der Link fehlt, wenn die Firmware keinen `web_server:`-Block hat (siehe Hinweis oben) — in eigenen Konfigurationen
  beibehalten.

---

## 🧭 Einrichtungs-Assistent *(0.10.56)*

Auf einem noch nicht eingerichteten Gerät öffnet das Dashboard von selbst einen **Einrichtungs-Assistenten** — die Einrichtung vor Ort ohne Home Assistant. Er erscheint, solange das (interne) Merkmal *Einrichtung abgeschlossen* aus ist **und** Stockwerk, Raum und Geräte-ID noch auf Werkseinstellung stehen; über *Gerätekonfiguration → Einrichtungs-Assistent* ist er jederzeit erreichbar. „×“ (oder Esc) verschiebt ihn auf den nächsten Aufruf, **„Bereits eingerichtet“** blendet ihn auf diesem Gerät dauerhaft aus. *Auf Standardwerte zurücksetzen* (HA-Button) setzt das Merkmal wieder zurück.

1. **Raum** — Stockwerk-ID und Raum-ID. Geräte mit gleichem Paar bilden einen Raum (gleicher Modus und Takt, geteilte Sensorwerte per ESP-NOW). 0 wird nicht angeboten: mit Stockwerk oder Raum 0 sendet ein Gerät keinen Discovery-Broadcast. Optional *(1.2.0)* der **Raumschlüssel**: beim ersten Gerät erzeugen und notieren, bei den weiteren denselben eintragen; leer = Standard der Firmware bzw. unverändert.
2. **Gerät im Raum** — das Gerät sucht 8 s lang die Geräte des Raums (Discovery-Broadcast + Statusanfrage; nach einem Stockwerk-/Raumwechsel wird zuerst die Peer-Liste des alten Raums verworfen) und listet sie mit Name, ID, MASTER-Kennzeichnung und Phase.
   * **Geräte-ID**: wird laufend gegen die vergebenen IDs geprüft — eine belegte ID erscheint rot mit den freien IDs, *Weiter* bleibt gesperrt. Vorschlag: die aktuelle ID, wenn sie frei ist, sonst die kleinste freie. Hinweise „dieses Gerät wird Master“ und „kein Master (Gerät 1) im Raum gefunden“.
   * **Phase**: Vorschlag = die Phase, die weniger Geräte des Raums haben, damit gleich viel Luft hinein- wie hinausströmt (Paar: eines A, eines B). Peers melden ihre eingestellte Phase seit 0.10.56 (Raum-Flag Bit 7); ältere Firmware erscheint als A.
   * **Lüftertyp** *(1.1.0)*: der in diesem Gerät eingebaute Lüfter — *VentoMaxx Original (ebm-papst 4412)* (Standard) oder
     *ebm-papst AxiRev 126*; bestimmt die PWM-Kennlinie und die Luftmenge je Stufe
     ([Lüftertypen](de_hardware-and-wiring.md#lüftertypen-lüftertyp)).
   * **Gerätename** *(0.10.60)*: optionaler, sprechender Name (siehe *Gerätename* oben).
3. **Betrieb & Smart-Automatik** — gruppiert in *Betriebsmodus*, *Lüfterstufen der Smart-Automatik* (Min./Max. Stufe, Übersteuerungsdauer), *Grenzwerte der Smart-Automatik* (CO2- und Feuchte-Grenzwert, Sommerkühlung-Schwelle) und *CO2-Intensivlüftung* (Startwert, Zielwert, Höchstdauer; *1.4.0*). Ist ein anderes Gerät schon fertig eingestellt, übernimmt *Aus Datei übernehmen* dessen [Einstellungen](#-einstellungen-übertragen-1100) (*1.10.0*).
4. **Weitere Funktionen** *(0.10.58)* — *Nachtbetrieb* (Schalter, höchste Stufe, Beginn, Ende; *1.8.0*), *Klima-Koordination* (Schalter), *NOx-Stoßlüftung* (Schalter, nur wenn ein SGP41 + SHT45 Board verbaut ist, d. h. `/state` enthält `nox_index`), *Urlaubsmodus* (Betriebsmodus und Intensität der Urlaubsvorgabe) und *Bedienung am Gerät* (Kindersicherung).
5. **Fertig** — Zusammenfassung in denselben Gruppen (plus *Raum & Gerät*: Stockwerk/Raum, ID, Master, Phase, Lüftertyp, Gerätename, Geräte im Raum); das Merkmal wird gesetzt.

Jeder Wert hat eine Erklärung, seine Werkseinstellung, falls es eine gibt (*Standardwerte eintragen* trägt die Werkseinstellungen des aktuellen Schritts ein, als Modus die empfohlene Smart-Automatik), und eine Kennzeichnung *(0.10.58)*:

* **RAUMWEIT** — gilt für alle Geräte des Raums und kommt vom Master (Gerät 1). Auf einem Slave zeigt der Assistent die Werte des Raums (direkt nach dem Setzen der Geräte-ID aus der Statusantwort des Masters übernommen); ändern muss man sie nur, um die Werte des Masters anzupassen, und eine Änderung gilt wie überall für den ganzen Raum.
* **PRÜFEN** (orange) — gilt nur für dieses Gerät und sollte geprüft werden: Stockwerk/Raum, Geräte-ID, Phase, Lüftertyp, Gerätename und Kindersicherung.

Gesendet werden nur Werte, die vom aktuellen Stand des Geräts abweichen — über denselben `/set`-Weg wie die Einstellungen (mit den üblichen Rückmeldungen).

<p align="center">
  <img src="../screenshots/setup-wizard-0-welcome.png" alt="Einrichtungs-Assistent: Willkommen" width="32%" />
  <img src="../screenshots/setup-wizard-1-room.png" alt="Einrichtungs-Assistent Schritt 1: Raum" width="32%" />
  <img src="../screenshots/setup-wizard-2-device.png" alt="Einrichtungs-Assistent Schritt 2: Geräte-ID und Phase" width="32%" />
</p>
<p align="center">
  <img src="../screenshots/setup-wizard-3-automatik.png" alt="Einrichtungs-Assistent Schritt 3: Betrieb und Smart-Automatik" width="32%" />
  <img src="../screenshots/setup-wizard-4-functions.png" alt="Einrichtungs-Assistent Schritt 4: Weitere Funktionen" width="32%" />
  <img src="../screenshots/setup-wizard-5-summary.png" alt="Einrichtungs-Assistent: Zusammenfassung" width="32%" />
</p>

*Oben: Willkommen mit der Legende der Kennzeichnungen, Raum, Gerät im Raum (drei Geräte gefunden, Vorschlag ID 4 und Phase A). Unten: Betrieb & Smart-Automatik, Weitere Funktionen (SGP41-Variante, daher mit NOx-Stoßlüftung), Zusammenfassung.*

---

## 🛋️ Komfort-Assistent *(1.9.0)*

Die Kachel **Komfort-Assistent → Assistent starten** führt durch alle erweiterten Einstellungen, eine Funktion je Schritt. Jeder Schritt sagt in einem Satz, was die Funktion bringt, erklärt sie dann genauer und zeigt sie in einem Bild (Diagramm oder Ablauf). Darunter stehen die Einstellungen; das Bild ändert sich mit, während du sie verstellst.

👉 Alle Masken mit Erklärung: **[Komfort-Assistent im Detail](de_comfort-wizard.md)**

| Bereich | Funktionen |
| :--- | :--- |
| Luft nach Bedarf | Lüfterstufen, CO2-Grenzwert, Schutz vor Feuchte, CO2-Intensivlüftung, NOx-Stoßlüftung (nur mit SGP41-Board) |
| Ruhe und Bedienung | Nachtbetrieb, Stufe von Hand wählen (Übersteuerung), Anwesenheit, Durchlüften mit Timer, Kindersicherung, Helligkeit der Anzeigen |
| Sommer, Klima und Fenster | Sommerkühlung, Klima-Koordination, Fenstersperre |
| Abwesenheit | Urlaubsmodus |

* Die **Übersicht** am Anfang und am Ende zeigt den Stand aller Funktionen. Ein Klick führt direkt zur Funktion.
* **Weiter** überspringt einen Schritt, **Speichern & weiter** sendet die geänderten Werte. Wer einen Schritt mit ungespeicherten Änderungen verlässt, wird gefragt. „Standard“ trägt die Werkseinstellung ein.
* **RAUMWEIT** gilt für alle Geräte des Raums, **NUR DIESES GERÄT** stellst du auf jedem Gerät einzeln ein.
* Ein Hinweis erscheint, wenn eine Funktion gerade nicht wirkt: weil der Raum nicht in der Smart-Automatik läuft (mit einem Klick umschaltbar) oder ein Sensor fehlt.
* Der Assistent startet nie von selbst. Raum, Geräte-ID und Phase stellt weiterhin der Einrichtungs-Assistent ein.

<p align="center">
  <img src="../screenshots/comfort-wizard-overview.png" alt="Komfort-Assistent: Übersicht" width="32%" />
  <img src="../screenshots/comfort-wizard-night.png" alt="Komfort-Assistent: Nachtbetrieb mit Diagramm" width="32%" />
  <img src="../screenshots/comfort-wizard-summer.png" alt="Komfort-Assistent: Sommerkühlung mit Ablauf" width="32%" />
</p>

---

## 📋 Einstellungen übertragen *(1.10.0)*

Ein Gerät ist fertig eingestellt, das nächste soll genauso laufen? Die Kachel **Einstellungen übertragen** nimmt dir das Merken und Abtippen ab.

Dafür gibt es zwei Wege: direkt von Gerät zu Gerät über das WLAN oder mit einer Datei.

### Direkt von Gerät zu Gerät *(1.11.0)*

**Andere Geräte** antippen. Das Gerät sucht alle VentoSync-Geräte im WLAN und zeigt sie nach Stockwerk und Raum sortiert.

* **Von einem anderen Gerät übernehmen:** Gerät auswählen, die Unterschiede mit altem und neuem Wert prüfen, übernehmen.
* **Auf andere Geräte übertragen:** einzelne Geräte oder mit *Ganzer Raum* alle Geräte eines Raums auswählen. Ein Balken zeigt den Gesamtstand, darunter steht jedes Gerät mit seinem eigenen Stand. Ein Haken erscheint erst, wenn die Werte vom Gerät zurückgelesen wurden und stimmen.

<p align="center">
  <img src="../screenshots/settings-transfer-5-devices.png" alt="Geräte und ganze Räume auswählen" width="48%" />
  <img src="../screenshots/settings-transfer-6-progress.png" alt="Fortschritt je Raum und Gerät" width="48%" />
</p>

* Ist ein Gerät nicht erreichbar, werden die anderen trotzdem fertig. *Erneut versuchen* nimmt sich nur die offenen Geräte vor.
* *Rückgängig* stellt auf allen Geräten die vorherigen Werte wieder her, solange das Fenster offen ist.
* Alle Geräte müssen im selben WLAN sein, und der Router darf sie nicht voneinander trennen (Gäste-WLAN, „Client-Isolation“). Sonst hilft die Datei.
* Nur das Gerät, dessen Webseite offen ist, braucht Version 1.11.0. Die anderen sollten mindestens 1.10.0 haben; Einstellungen, die eine ältere Firmware nicht kennt, werden ausgelassen.
* Gib den Geräten einen [Namen](#-einrichtungs-assistent-01056), dann erkennst du sie in der Liste leichter.

### Mit einer Datei *(1.10.0)*

1. Am fertigen Gerät **Als Datei sichern** antippen und die Datei speichern. Am Handy geht auch *Als Text kopieren*.
2. Die Webseite des nächsten Geräts öffnen, **Aus Datei** antippen und die Datei auswählen oder den Text einfügen.
3. Die Seite zeigt nur die Unterschiede, mit altem und neuem Wert. Was nicht passt, wählst du ab.
4. Nach der Bestätigung liest die Seite die Werte vom Gerät zurück. *Rückgängig* stellt die vorherigen Werte wieder her, solange das Fenster offen ist.

<p align="center">
  <img src="../screenshots/settings-transfer-1-save.png" alt="Einstellungen sichern" width="48%" />
  <img src="../screenshots/settings-transfer-3-check.png" alt="Änderungen prüfen: alte und neue Werte" width="48%" />
</p>

### Was übertragen wird

| Wird übertragen | Wird nie übertragen |
| :--- | :--- |
| alle raumweiten Einstellungen: Automatik, Nachtbetrieb, Klima-Koordination, NOx-Stoßlüftung, Urlaub, Durchlüften-Dauer, LED-Helligkeit, Sync-Intervall | Betriebsmodus |
| Einstellungen des einzelnen Geräts: Kindersicherung, Feuchte-Warnung, NOx-Schwelle, Fenstersperre ignorieren, Peerprüfung | Name, Stockwerk, Raum, Geräte-ID, Phase |
| | Lüftertyp, Außenfühler-Korrektur, Bluetooth Proxy |
| | Raumschlüssel, WLAN-Daten, Schlüssel von Home Assistant |

* **RAUMWEIT** gilt sofort für alle Geräte des Raums. Mit der Datei genügt dafür ein Gerät je Raum; nur die Einstellungen mit **NUR DIESES GERÄT** übernimmst du auf jedem Gerät einzeln. *Ganzer Raum* erledigt beides.
* Einstellungen, die das Gerät nicht hat (zum Beispiel NOx ohne SGP41-Board), werden übersprungen und genannt.
* Der [Einrichtungs-Assistent](#-einrichtungs-assistent-01056) bietet beide Wege in Schritt 3 an, direkt nach Raum und Geräte-ID.
* Die Datei eignet sich auch als Sicherung, zum Beispiel vor einem Gerätetausch. Sie enthält keine Passwörter oder Schlüssel.

---

## 📸 Dashboard-Vorschau

### VentoSync Dashboard (Tailwind CSS UI)

<p align="center">
  <img src="../screenshots/wrg-dashboard1.png" alt="WRG Dashboard Einstellungen & Übersicht" width="48%" />
  &nbsp;
  <img src="../screenshots/wrg-dashboard2.png" alt="WRG Dashboard Verbundene Geräte & Live-Sensordaten" width="48%" />
</p>

*Links: Automatik-Status, Raumansicht mit Luftstrom, Kennzahlen und die ersten Kacheln.*  
*Rechts: Geräte im Raum (ESP-NOW, mit Link auf ihr Dashboard), Ereignisprotokoll und 24-h-Verlauf mit Excel-Download.*

![Raumansicht: kalte Außenluft strömt durch ein Gerät in den Raum, warme Raumluft durch das andere nach draußen](../screenshots/dashboard-room-view.png)

![Ereignisprotokoll mit Uhrzeit, Ereignis und Details](../screenshots/dashboard-event-log.png)

---

## 📡 ESP-NOW Visualisierung

Das Web-Dashboard scannt und visualisiert alle aktiven Lüftungsgeräte im selben Raum in Echtzeit. Die Kachel **"Verbundene Geräte (ESP-NOW)"** (standardmäßig aufgeklappt, seit *1.0.0* per Klick auf die Überschrift zuklappbar; der Browser merkt sich den Zustand) zeigt:
* **Gerätename** *(0.10.60, Protokoll v16)* mit der Geräte-ID daneben — oder nur „Gerät <ID>“, wenn der Peer keinen Namen hat — mit **MASTER**-Kennzeichnung bei Gerät 1 und dem Alter des letzten Pakets („zuletzt vor 12 s“)
* **Status-Punkt**: türkis, solange die Daten des Peers frisch genug für die Raum-Fusion sind (≥ 5 min, zwei Heartbeats), gelb, wenn sie älter sind (die Karte bleibt bis zum 15-Minuten-Peer-Timeout)
* **Aktueller Betriebsmodus** (Automatik, WRG, Durchlüften, Stoßlüftung, Aus) — seit 0.10.48 erscheint ein Peer in der Smart-Automatik als „Automatik“ statt mit dem Modus, den er gerade fährt
* **Lüfterstufe** (1–10)
* **Aktuelle Luftrichtung** (IN / OUT; `--`, solange der Lüfter steht — Aus, Stoßlüftungs-Pause — oder der Peer gerade in einen anderen Modus wechselt). Seit 0.10.59 berechnet das Gerät sie aus seinem eigenen, raumweit synchronisierten Push-Pull-Zyklus und der **eingestellten Phase** A/B des Peers; sie stimmt damit jederzeit und wechselt mit dem Zyklus. Vorher zeigte die Karte die Zyklus-Phase des Raums aus dem letzten Paket des Peers (für A und B gleich, bis zu einen Heartbeat alt) und war daher meist falsch. Peers mit Firmware vor 0.10.56 melden keine Phase und erscheinen als Phase A.
* **Raum-Eingänge dieses Geräts**: Präsenz, Fenster offen, Klima an, NOx (seine eigenen ESP-NOW-Raum-Flags)
* **Telemetrie** (Lüfter-RPM, Board-Temperatur, PID-Bedarf)
* **Luftqualität je Gerät** (CO2 in ppm, Bewertung, Temperatur, relative Luftfeuchtigkeit)
* **„Dashboard dieses Geräts öffnen ↗“** *(0.10.49)*: Link zum Dashboard des Peers über seinen mDNS-Namen (`http://ventosync-a1b2c3.local/`). Jedes Gerät heißt `ventosync-<letzte 6 Hex-Stellen seiner MAC>` (`name_add_mac_suffix`), und das Dashboard kennt die MAC jedes Peers aus seinen ESP-NOW-Paketen — keine Protokolländerung. Der Link braucht einen Client, der `.local`-Namen auflöst (macOS, iOS, Windows 10+, Linux mit Avahi, aktuelles Android); sonst den Peer über seine IP öffnen.

> [!NOTE]
> Die Luftqualitätswerte werden per ESP-NOW (seit Protokoll v11) geteilt. Jede Karte zeigt also die Messwerte des **jeweiligen** Geräts — egal ob SCD43 oder das VOC-CO2-Äquivalent eines SGP41. Geräte ohne Klimasensor zeigen `--`; die Bewertung nutzt dieselbe Klassifizierung wie die lokale Kachel „Luftqualität", sodass beide immer übereinstimmen.

---

## 🔒 Zugriff & Sicherheit

* **Standardmäßig ohne Login** — `/`, `/ui`, `/state`, `/stream`, `/history`, `/log`, `/meta`, `/set`, `/house` und `/peer` für jeden Client im Netzwerk offen. Betreibe die Geräte in einem vertrauenswürdigen Netz (oder einem eigenen VLAN).
* **Optionaler Login** — im eigenen Build `auth:` unter `web_server:` in `packages/base/esp32c6_common.yaml` aktivieren (Zugangsdaten `webuser` / `webpw` in `secrets.yaml`). Das Dashboard registriert sich über `web_server_base::add_handler()`, daher schützt derselbe Login alle Endpunkte.
* **Keine Änderungen von fremden Seiten** *(0.10.48)* — `/set` nimmt nur `POST` mit dem Header `X-VentoSync` an (sonst `405` / `403`), und zwar nur von der Seite des Geräts selbst: Anfragen mit fremdem `Origin` werden mit `403` abgelehnt, auch bei `/state`, `/stream`, `/history`, `/log` und `/meta` (dieselbe Regel wie beim ESPHome-Webserver). Eine Webseite, die du im selben Netz öffnest, kann die Lüftung also nicht mehr über einen versteckten Link oder ein Formular umschalten. Skripte ohne Browser (`curl`) funktionieren weiter: `curl -X POST -H 'X-VentoSync: 1' -d 'id=luefter_modus&val=Aus' http://<ip>/set`.
* **Grenzen für `/set`** — nur die Schlüssel der im Dashboard gezeigten Einstellungen werden angenommen, Werte sind auf 64 Byte begrenzt (`400 Value too long`), Zahlen müssen numerisch sein (`400 Invalid value`), und höchstens 16 Änderungen warten auf die Hauptschleife (`503 Busy`, wenn voll; das Gerät loggt pro Abarbeitung eine zusammenfassende Warnung). Eine Zahl außerhalb des Bereichs der Entität wird trotzdem mit `200` beantwortet, von der Entität aber abgelehnt (Warnung im Geräte-Log, Wert unverändert) — Skripte sollten den Wert aus `/state` zurücklesen.
* **`/state` entsteht in der Hauptschleife** (einmal pro Sekunde, solange eine Seite abfragt oder streamt) und wird vom Webserver-Task nur kopiert — der Webserver liest die Peer-Liste also nie, während ESP-NOW sie ändert. Die erste Anfrage nach einer Pause antwortet ~100 ms lang mit `503`; die Seite wiederholt automatisch.
* **Server-Sent Events statt Abfrage** *(0.10.49)* — die Seite öffnet `GET /stream` (`text/event-stream`), das Gerät schickt das `/state`-JSON alle 2 s und sofort nach einer Änderung als Ereignis `state`; keine Anfrage pro Aktualisierung. Höchstens 3 Streams gleichzeitig (weitere erhalten `503`), ein Client, der 20 s lang keine Daten annimmt, wird getrennt. Liefert der Stream 5 s lang nichts (abgelehnt, Neuverbindung, ältere Firmware), fragt die Seite stattdessen alle 2 s `/state` ab und versucht den Stream nach 30 s erneut.
* **`GET /house`**, **`/peer`** *(1.11.0)* — `/house` sucht die anderen VentoSync-Geräte im WLAN (mDNS, rund 3 s; `searching` ist so lange `true`) und liefert `host`, `ip` und `version`. `GET /peer?ip=…&path=state` (oder `meta`) liest die Werte eines dieser Geräte, `POST /peer` mit `ip`, `id`, `val` ändert dort eine Einstellung (Header `X-VentoSync` nötig). Weitergereicht wird nur an selbst gefundene Geräte und nie an Name, Raum, Geräte-ID, Phase, Raumschlüssel, Tasten oder Updates. Antwortet das andere Gerät nicht, kommt `504`.
* **`GET /history`** — `{"interval_s":300,"age_s":42,"scale":{"co2":1,"t":10,…},"series":{"co2":[612,…],…}}`: ältester Wert zuerst, Festkomma (durch `scale` teilen), `null` = keine Daten; der neueste Wert endete vor `age_s` Sekunden. Kanäle: `co2`, `t`, `rh`, `level`, `demand` (0–1), `eff`, `t_out`, `t_in`, `t_sup` (Zuluft nach WRG, *0.10.51*).
* **`GET /log`** *(1.5.0)* — `{"now_s":…,"total":…,"events":[{"t":…,"k":"reason","v":"co2","l":5,"m":1150},…]}`: ältestes Ereignis zuerst, `t` und `now_s` in Sekunden seit dem Gerätestart. Die Seite lädt das Protokoll nur neu, wenn sich `log_total` in `/state` ändert.

---

## 🌐 Hybrider Offline-Betrieb

> [!IMPORTANT]
> **Nur die Diagramme brauchen Internet**: Alle Steuerungslogiken, PID-Regelungen und Sensorauswertungen laufen zu 100 % lokal auf dem ESP32-C6. Seit *0.10.57* steckt auch die Gestaltung des Dashboards (**Tailwind CSS**) in der Firmware, die Seite ist also ohne Internetzugang vollständig — z. B. im Fallback-Hotspot. Nur **Chart.js** wird weiterhin von einem CDN geladen (`cdn.jsdelivr.net`, ~70 KB komprimiert, zu groß für den Flash der Bluetooth-Proxy-Variante); ohne Internet zeigt die Seite statt der drei Diagramme einen Hinweis. Seit *1.1.6* lädt die Seite eine feste Version (4.6.4) mit Subresource-Integrity-Hash: Eine veränderte Datei lehnt der Browser ab, und ein neues Chart.js-Release kann die Diagramme nicht mehr brechen.

Die Seite selbst (`components/wrg_dashboard/dashboard.html`) wird beim Build gzip-komprimiert (*0.10.49*) und mit `Content-Encoding: gzip` ausgeliefert. Seit *0.10.57* bettet der Build vorher das erzeugte Stylesheet `dashboard.css` ein (nur die Tailwind-Klassen, die die Seite nutzt, ~4 KB komprimiert), ~225 KB → ~62 KB im Flash (1.9.0). Nach Änderungen an Klassen in `dashboard.html` wird es mit `components/wrg_dashboard/tailwind/build_css.sh` neu erzeugt (gepinnte Tailwind-Standalone-CLI, kein Node.js) und mit eingecheckt; die CI (`lint.yaml`) schlägt fehl, solange es veraltet ist.
