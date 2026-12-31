# 🖥️ Bedienung am Lüftungsgerät (VentoMaxx V-WRG-1)

[![Language: EN](https://img.shields.io/badge/Language-EN-red.svg)](../en/en_control-panel-operation.md)


Um ein intuitives und nahtloses Bedienerlebnis zu gewährleisten, nutzt VentoSync das originale Bedienpanel des VentoMaxx V-WRG-1 (14-Pin FFC-Schnittstelle; LEDs über PCA9685, Tasten über MCP23017 auf PCB v1.0 bzw. native GPIOs auf PCB v2.0) und erweitert dessen Funktionalität deutlich. Die Tasten sind mit „ON/OFF“ (Power), „Progr.“ (Modus) und einem Keil-Symbol (Stufe) beschriftet.

<p align="center">
  <img src="../../images/Ventomax%20V-WRG-1/PXL_20260128_232625674.jpg" alt="VentoSync Bedienpanel im Gehäuse" width="500" />
</p>

---

## 🔘 Tastenbelegung & Funktionen

Das Bedienfeld verfügt über 3 Taster:

| Taste | Funktion | Bedienung / Aktion |
| :--- | :--- | :--- |
| **Power (I/O)** | Raum Ein / Aus | • **Druck (< 10s)**: Schaltet zwischen `Aus` und dem zuletzt aktiven Modus um — **raumweit** (AUS stoppt die Lüfter per 50% PWM; die Geräte bleiben im Sensor-Monitoring-Modus online).<br>• **Sehr langer Druck (> 10s, bis 60s)**: Startet den ESP32-Mikrocontroller beim Loslassen neu (der Modus bleibt erhalten). |
| **Modus (M)** | Betriebsmodus | • **Kurzer Druck (< 0,35s)**: Zykliert durch die Betriebsmodi: **Automatik → Wärmerückgewinnung → Durchlüften → Stoßlüftung → Aus → Automatik...**<br>• **Ca. 5s halten**: Schaltet die [Kindersicherung](de_child-lock-implementation.md) um (der Modus wird nicht gewechselt). Dazwischenliegende Druckdauern bewirken nichts. |
| **Stufe (+)** | Lüfterintensität | • **Kurzer Druck (< 0,75s)**: Eine Stufe höher (1 → 10 → 1).<br>• **Gedrückt halten (ab 0,75s)**: Automatisches Hoch- und Runterschalten durch alle 10 Stufen (2 Stufen/s), bis die Taste losgelassen wird.<br>• **In der Smart-Automatik**: Die gewählte Stufe übersteuert die Automatik raumweit für die eingestellte Dauer (**Standard 60 Minuten**, 30–300 min) (`LED_WRG` pulsiert schnell); ein Moduswechsel beendet die Übersteuerung vorzeitig. |

---

## 🔆 Status-LEDs & Visuelles Feedback

Das Panel besitzt 9 grüne LEDs für die Systemzustandsanzeige:

| LED | Anzahl | Position | Verhalten |
| :--- | :---: | :--- | :--- |
| **Power** | 🟢 1x | Unter der ON/OFF-Taste | Leuchtet nach einer Bedienung hell. Dimmt nach 30s Inaktivität auf 10% Resthelligkeit ab. |
| **Master** | 🟢 1x | Ganz rechts (Beschriftung „Master“) | Leuchtet gedimmt auf dem Master-Gerät (Geräte-ID = 1). Signalisiert Störungen und Sonderzustände über Blinkmuster (siehe unten). |
| **Modus L** (`LED_WRG`) | 🟢 1x | Links | **Pulsiert langsam** im Smart-Automatik-Modus, **schnell** während einer Stufen-Übersteuerung. Leuchtet dauerhaft bei Wärmerückgewinnung und Durchlüften. |
| **Modus R** (`LED_VEN`) | 🟢 1x | Rechts | Leuchtet dauerhaft bei Stoßlüftung und Durchlüften. |
| **Intensität (1–5)** | 🟢 5x | Balken | Zeigt die aktuelle Lüfterstufe 1–10 über schwache (20 %, ungerade Stufe) und volle (100 %, gerade Stufe) LED-Helligkeit an. |

---

### 📊 Modus-LED Matrix

| Modus | `LED_WRG` (links) | `LED_VEN` (rechts) |
| :--- | :---: | :---: |
| **Smart Automatik (Standard)** | 🟢 (pulsiert langsam) | ⚫ |
| **Smart Automatik, Stufe übersteuert** | 🟢 (pulsiert schnell) | ⚫ |
| **Wärmerückgewinnung (Eco)** | 🟢 (dauerhaft an) | ⚫ |
| **Stoßlüftung (Boost)** | ⚫ | 🟢 (dauerhaft an) |
| **Durchlüften (Sommer-Querlüftung)** | 🟢 (dauerhaft an) | 🟢 (dauerhaft an) |
| **Aus / Standby** | ⚫ | ⚫ |

---

### 📶 Intensitäts-Balkenanzeige (10 Stufen über 5 LEDs)

Jede LED deckt genau 2 Lüftungsstufen ab (20% Helligkeit bei ungerader Stufe, 100% bei gerader Stufe):

* **Stufe 1**:  ◖ ◯ ◯ ◯ ◯  *(LED 1 @ 20%)*
* **Stufe 2**:  ⬤ ◯ ◯ ◯ ◯  *(LED 1 @ 100%)*
* **Stufe 3**:  ⬤ ◖ ◯ ◯ ◯  *(LED 2 startet @ 20%)*
* **Stufe 4**:  ⬤ ⬤ ◯ ◯ ◯  *(LED 2 @ 100%)*
* **Stufe 5**:  ⬤ ⬤ ◖ ◯ ◯  *(LED 3 startet @ 20%)*
* **Stufe 6**:  ⬤ ⬤ ⬤ ◯ ◯  *(LED 3 @ 100%)*
* **Stufe 7**:  ⬤ ⬤ ⬤ ◖ ◯  *(LED 4 startet @ 20%)*
* **Stufe 8**:  ⬤ ⬤ ⬤ ⬤ ◯  *(LED 4 @ 100%)*
* **Stufe 9**:  ⬤ ⬤ ⬤ ⬤ ◖  *(LED 5 startet @ 20%)*
* **Stufe 10**: ⬤ ⬤ ⬤ ⬤ ⬤  *(LED 5 @ 100%)*

---

## 🚨 Diagnose-Blinkcodes (Master-LED)

Tritt eine Störung oder ein Sonderzustand auf, signalisiert die **Master-LED** dies über ein wiederkehrendes Pulsmuster:

| Muster | Bedeutung / Störung | Beschreibung & Verhalten |
| :--- | :--- | :--- |
| **1x Blinken** | Sensor- oder Lüfterausfall | *(seit 1.6.0)* CO2-, VOC- oder Temperatur-/Feuchtesensor liefert seit mindestens 5 min keine Werte, oder der AxiRev 126 steht bzw. ist zu langsam. Blinkt gedimmt (10 %) eine Stunde lang, danach nur noch, solange das Panel nach einem Tastendruck wach ist. |
| **2x Blinken** | Sync-Fehler | Synchronisierungs-Verlust zwischen Partnergeräten im Raum (> 3 min keine Antwort, bzw. zwei `Sync Intervall` ohne ESP-NOW-Pakete). *(Nur aktiv, wenn Peer-Überwachung aktiv ist.)* |
| **3x Blinken** | WLAN-Verlust | Verbindung zum WLAN-Router unterbrochen (> 30s dauerhaft, um Roaming-Drops zu unterdrücken). |
| **4x Blinken** | Hitzewarnung | Gehäuse-Innentemperatur kritisch (ab 50°C). Ab 60°C stoppt der Lüfter für mindestens 60 Minuten. |
| **Langsamer Puls** *(1s An, 2s Aus)* | Fenstersperre aktiv | Fenster im Raum geöffnet, Lüfter pausiert. Der Puls beginnt 5s nach dem Greifen der Sperre und stoppt 30s später automatisch zur Vermeidung nächtlicher Lichtstörung. Seit 1.6.0 blinkt sie dabei nur noch ganz schwach (3 %, vorher volle Helligkeit). |

Liegen mehrere Zustände an, gilt seit 1.6.0 die Reihenfolge 4x (Hitze), 1x (Sensor / Lüfter), 2x (Partnergerät), 3x (WLAN), Fenster offen.

---

## ✨ Gruppen-Synchronisation & Auto-Dimming

* **Echtzeit Wake-Up Effekt**: Ändert ein Gerät im Raum den Modus oder die Stufe, wachen die LEDs aller Partner-Geräte (Peers) im Raum sofort auf und zeigen den neuen Status für 30 Sekunden synchron an.
* **30 Sekunden Auto-Dimming**: Die Modus- und Intensitäts-LEDs blenden 30 Sekunden nach der letzten Bedienung sanft aus (`ui_timeout_script` in `packages/ui/ui_controls.yaml`). Die **Power-LED** bleibt auf 10% Resthelligkeit gedimmt, um Betriebsbereitschaft diskret anzuzeigen; die **Master-LED** ist vom Timeout nicht betroffen.
* **Sofortige Reaktivierung**: Jeder wirksame Tastendruck aktiviert die Status-LEDs sofort wieder (im Modus `Aus` ist die Stufen-Taste ohne Funktion).
* **Dauerhafte Diagnose-Anzeige**: Die **Master-LED signalisiert Störungen und Blinkcodes** (z. B. WLAN-Verlust, Sync-Fehler, Hitzewarnung) auch dann, wenn die übrigen LEDs gedimmt bzw. ausgeschaltet sind.

> 📘 Eine kompakte Anleitung für Bewohner (Tasten, LEDs, Fehlercodes, Fehlerbehebung) steht in der **[📄 Geräte-Bedienungsanleitung (User Guide)](de_device-user-guide.md)**.
