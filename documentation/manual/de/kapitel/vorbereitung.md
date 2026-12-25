# Vorbereitung {: #vorbereitung }

## Teile und Werkzeug {: #teile }

| Teil | Hinweis |
|---|---|
| VentoSync-Platine PCB v2.0 | eine je Lüftungsgerät |
| Feinsicherung 5 × 20 mm, **1,6 A träge**, 250 V | für den Halter FH1 |
| Externe WLAN-Antenne | mit Stecker MHF III / W.FL |
| Sensorplatine | SCD43 oder SGP41 + SHT45, mindestens eine je Raum empfohlen |
| 2 Temperaturfühler NTC 10 kΩ | Typ ENTC-EI-10K9777-02, für die Messung der Wärmerückgewinnung |
| Werkzeug | Schraubendreher, Spannungsprüfer, Abisolierzange, Lötkolben für die Sensorplatine |
| USB-C-Datenkabel und Computer | zum ersten Aufspielen der Firmware |

## Firmware auswählen {: #firmware-variante }

Die Firmware muss zur Platine und zur Sensorplatine passen. Für die PCB v2.0 gibt es drei Varianten:

| Bestückung | Firmware-Variante |
|---|---|
| Sensorplatine **SCD43** (CO₂) und Temperaturfühler | `ventosync-v2-scd43-only` |
| Sensorplatine **SGP41 + SHT45** (VOC, NOx) und Temperaturfühler | `ventosync-v2-sgp41` |
| ohne Sensorplatine und ohne Temperaturfühler | `ventosync-v2-nosensor` |

Alle Geräte eines Raums brauchen **dieselbe Firmware-Version**, die Varianten dürfen sich unterscheiden.

## Firmware aufspielen {: #firmware-aufspielen .neue-seite }

!!! gefahr "GEFAHR"
    USB nur anschließen, solange die Platine **nicht** mit dem Stromnetz verbunden ist. Die Platine bekommt den Strom dabei
    über das USB-Kabel. Am einfachsten geht das auf dem Tisch, vor dem Einbau.

1. Auf der Projektseite `github.com/thomasengeroff-dotcom/VentoSync` unter *Releases* die Datei
   **`<Variante>.factory.bin`** herunterladen, zum Beispiel `ventosync-v2-scd43-only.factory.bin`.
2. Die Platine per USB-C mit dem Computer verbinden.
3. Die Datei mit einem Web-Flasher aufspielen, zum Beispiel `web.esphome.io` in Chrome oder Edge.
4. Findet der Computer die Platine nicht: Taste **BOOT** halten, kurz **RESET** drücken, dann BOOT loslassen.
5. Das WLAN gleich am Tisch einrichten, siehe [WLAN verbinden](#wlan). Danach das USB-Kabel abziehen.

!!! hinweis "Eigene Firmware bauen"
    Wer Home Assistant nutzt, baut die Firmware am besten selbst mit eigenen Schlüsseln (`api_encryption_key` und
    `espnow_key` in der Datei `secrets.yaml`). In der öffentlichen Firmware sind die Schlüssel für alle Geräte gleich
    und lassen sich auslesen. Alle Geräte eines Raums brauchen denselben `espnow_key`. Die Anleitung dazu steht in der
    Datei `Readme_de.md` des Projekts.
