# Wartung und Pflege {: #wartung }

| Wann | Was | Wer |
|---|---|---|
| bei Bedarf | Blende mit weichem, leicht feuchtem Tuch abwischen | Bewohner |
| alle 3 Monate (Empfehlung) | Filter ansehen, bei starker Verschmutzung wechseln | Bewohner |
| bei *Filter bald fällig* | neuen Filter besorgen | Bewohner |
| bei *Filterwechsel Alarm* | Filter wechseln | Bewohner |
| bei neuer Firmware | [Update](#update) für alle Geräte des Raums | Betreiber |
| nach Angaben des Geräteherstellers | Keramikspeicher und Luftkanal reinigen | nach Einweisung oder Fachkraft |

## Filter wechseln {: #filterwechsel }

VentoSync meldet den Filterwechsel nach **365 Betriebstagen**, spätestens nach **3 Jahren**. 14 Tage
vorher kommt einmal eine Erinnerung, auch als [Push-Nachricht](#ha-push). Als Betriebszeit zählt jede
Betriebsart außer *Aus*. In staubiger Umgebung früher wechseln. Die Meldung erscheint im Web-Dashboard und in Home Assistant, nicht
am Bedienfeld.

!!! gefahr "GEFAHR"
    Zum Filterwechsel genügt es, den Blendendeckel abzunehmen. Die **Abdeckung des Anschlussfachs nicht öffnen**. Dahinter liegt
    Netzspannung an.

1. Den Raum ausschalten (Power-Taste), dann den Leitungsschutzschalter ausschalten.
2. Lasche unten in der Mitte drücken und den Blendendeckel abnehmen.
3. Die beiden Rastungen am Filter drücken und den Filter an der mittleren Lasche herausziehen.
4. Neuen Filter gleicher Bauart einsetzen und einrasten.
5. Blendendeckel oben einhängen, unten einrasten und den Strom wieder einschalten.
6. Im Web-Dashboard *Filterwechsel bestätigen* drücken, oder in Home Assistant *Filterwechsel (Reset)*. Das ist an jedem Gerät
   einzeln nötig.

{{foto:Filter mit den beiden Rastungen und der mittleren Lasche}}

## Firmware aktualisieren {: #update .neue-seite }

!!! vorsicht "VORSICHT: Zuerst Home Assistant aktualisieren"
    Home Assistant muss mindestens Version **2026.9.0** haben. Sonst legt es die Entitäten der aktualisierten Geräte neu an. Wer
    zu Firmware 1.2.0 oder älter zurückkehrt, muss Raum, Geräte-ID und Einstellungen neu eintragen.

Alle Geräte eines Raums **direkt nacheinander** aktualisieren. Mit unterschiedlichen Versionen verstehen sich die Geräte unter
Umständen nicht. Geräte ab Firmware 1.8.0 und ältere Geräte ignorieren sich, bis alle aktualisiert sind.

!!! hinweis "Selbst gebaute Firmware"
    Mit `esphome run <Variante>.yaml --device <IP-Adresse>` übertragen. Ein Update aus dem Dashboard oder aus Home Assistant ersetzt
    die eigene Firmware durch die öffentliche.

<div class="zwei" markdown="1">
<div markdown="1">

**Im Web-Dashboard:** Die Kachel *Gerät & System* zeigt neue Versionen. Auf *Update installieren* klicken und bestätigen.

**In Home Assistant:** Bei *Firmware Update* auf *Aktualisieren* klicken.

Das Update dauert ein bis zwei Minuten. In dieser Zeit regelt das Gerät nicht, danach startet es neu. Alle Einstellungen
bleiben erhalten. Den Strom währenddessen nicht ausschalten.

Updates werden nie von selbst installiert. Das Gerät braucht dafür Internetzugang.

</div>
<div markdown="1">

![Update in Home Assistant.](documentation/screenshots/OTA-Update.png)

</div>
</div>
