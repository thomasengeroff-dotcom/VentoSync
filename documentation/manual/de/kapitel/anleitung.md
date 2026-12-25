# Zu dieser Anleitung {: #anleitung }

Dieses Handbuch beschreibt Einbau, Einrichtung, Bedienung und Wartung von VentoSync. Es gilt für die Platine **PCB v2.0**
und die auf der Titelseite genannte Firmware. Neuere Firmware kann zusätzliche Funktionen haben.

| Leser | Wichtige Kapitel |
|---|---|
| Bewohner | [Bedienung am Gerät](#bedienung), [Betriebsarten](#betriebsarten), [Wartung und Pflege](#wartung) |
| Betreiber | zusätzlich [Smart-Automatik](#smart-automatik), [Web-Dashboard](#dashboard), [Home Assistant](#home-assistant) |
| Elektrofachkraft | [Sicherheit](#sicherheit), [Elektrischer Anschluss](#anschluss), [Montage](#montage) |

## Darstellung {: #darstellung }

!!! gefahr "GEFAHR"
    Lebensgefahr oder Gefahr schwerer Verletzungen.

!!! vorsicht "VORSICHT"
    Gefahr leichter Verletzungen oder Schäden am Gerät.

!!! hinweis "HINWEIS"
    Nützliche Information ohne Gefahr.

| Zeichen | Bedeutung |
|---|---|
| [[1]] | Nummer in einer Abbildung |
| ((an)) ((schwach)) ((puls)) ((aus)) | LED leuchtet hell, leuchtet schwach, pulsiert, ist aus |
| {{raumweit}} | Einstellung gilt für alle Geräte des Raums |
| *Kursiv* | Beschriftung im Web-Dashboard oder in Home Assistant |

## Begriffe {: #begriffe .neue-seite }

| Begriff | Bedeutung |
|---|---|
| Zuluft / Abluft | Luft strömt von außen in den Raum / aus dem Raum nach außen |
| Keramikspeicher | Block im Luftkanal, der Wärme der Abluft speichert und an die Zuluft abgibt |
| Raum | alle Geräte mit gleicher Stockwerk-ID und Raum-ID |
| Master | Gerät mit der Geräte-ID 1; es gibt Modus, Stufe und Takt vor |
| Phase A / B | legt fest, ob ein Gerät mit Zuluft (A) oder Abluft (B) beginnt |
| Hotspot | eigenes WLAN des Geräts zur Einrichtung |
| CO₂-Äquivalent | aus dem VOC-Wert abgeleiteter Ersatzwert, keine CO₂-Messung |
