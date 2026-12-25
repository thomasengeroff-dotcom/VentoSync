# Wartung und Pflege {: #wartung }

| Wann | Was | Wer |
|---|---|---|
| bei Bedarf | Blende mit weichem, leicht feuchtem Tuch abwischen | Bewohner |
| alle 3 Monate (Empfehlung) | Filter ansehen, bei starker Verschmutzung wechseln | Bewohner |
| bei *Filterwechsel Alarm* | Filter wechseln | Bewohner |
| bei neuer Firmware | [Update](#update) für alle Geräte des Raums | Betreiber |
| nach Angaben des Geräteherstellers | Keramikspeicher und Luftkanal reinigen | nach Einweisung oder Fachkraft |

## Filter wechseln {: #filterwechsel }

VentoSync meldet den Filterwechsel nach **365 Betriebstagen**, spätestens nach **3 Jahren**. Als Betriebszeit zählt jede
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

Alle Geräte eines Raums **direkt nacheinander** aktualisieren. Mit unterschiedlichen Versionen verstehen sich die Geräte unter
Umständen nicht.

!!! gefahr "GEFAHR: Update über USB"
    Vor dem Anschließen des USB-Kabels das Gerät vom Stromnetz trennen. Den Ausbau der Platine übernimmt eine Elektrofachkraft.

<div class="zwei" markdown="1">
<div markdown="1">

**Öffentliche Firmware:** Ist das Gerät mit Home Assistant verbunden, dort bei *Firmware Update* auf *Aktualisieren*
klicken. Sonst die neue Datei wie bei der ersten Installation über USB aufspielen.

**Selbst gebaute Firmware:** Mit `esphome run <Variante>.yaml --device <IP-Adresse>` übertragen. Das Update aus Home Assistant
hier **nicht** verwenden, weil es die eigenen Schlüssel ersetzt.

WLAN-Daten und Einstellungen bleiben beim Update über das Netzwerk erhalten. Während des Updates den Strom nicht ausschalten.

</div>
<div markdown="1">

![Update in Home Assistant.](documentation/screenshots/OTA-Update.png)

</div>
</div>
