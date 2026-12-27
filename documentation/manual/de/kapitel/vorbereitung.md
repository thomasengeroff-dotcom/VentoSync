# Vorbereitung {: #vorbereitung }

## Teile und Werkzeug {: #teile }

| Teil | Hinweis |
|---|---|
| VentoSync-Platine PCB v2.0 | eine je Lüftungsgerät |
| Feinsicherung 5 × 20 mm, **1,6 A träge**, 250 V | für den Halter FH1 |
| Externe WLAN-Antenne | mit Stecker MHF III / W.FL |
| Sensorplatine | SCD43 oder SGP41 + SHT45, mindestens eine je Raum empfohlen |
| 2 Temperaturfühler NTC 10 kΩ | Typ ENTC-EI-10K9777-02, für Frostschutz und Messung der Wärmerückgewinnung |
| Werkzeug | Schraubendreher, Spannungsprüfer, Abisolierzange, Lötkolben für die Sensorplatine |
| USB-C-Datenkabel und Computer | zum ersten Aufspielen der Firmware |

!!! hinweis "Woher kommt die Platine"
    Die VentoSync-Platine ist ein privater Prototyp und wird derzeit **nicht verkauft**. Interesse lässt sich unverbindlich auf
    der Projektseite `github.com/thomasengeroff-dotcom/VentoSync` unter *Issues* mitteilen. Die Einträge dort sind öffentlich.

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

1. Am Computer in **Chrome oder Edge** die Installationsseite öffnen:
   `thomasengeroff-dotcom.github.io/VentoSync/install/`
2. Platine **PCB v2.0** und die vorhandene Sensorplatine auswählen.
3. Die Platine per USB-C verbinden, *Verbinden und installieren* wählen und den Anschluss *USB JTAG/serial debug unit* bestätigen.
   Danach *Install VentoSync* wählen, den Haken bei *Erase device* setzen und mit *Next* und *Install* starten.
4. Findet der Computer die Platine nicht: Taste **BOOT** halten, kurz **RESET** drücken, dann BOOT loslassen.
5. Nach der Installation im selben Dialog das eigene WLAN eintragen. Wer das überspringt, richtet es später ein,
   siehe [WLAN verbinden](#wlan).
6. *Visit Device* öffnet das Web-Dashboard mit dem [Einrichtungs-Assistenten](#assistent). Danach das USB-Kabel abziehen.

!!! vorsicht "VORSICHT: Nur für neue Platinen"
    Die Installationsseite löscht alle Einstellungen auf der Platine. Eingerichtete Geräte stattdessen über das
    Netzwerk [aktualisieren](#update).

!!! hinweis "Eigene Firmware bauen"
    Für die meisten Anlagen ist das nicht nötig. Wer die Firmware ändern oder MQTT nutzen möchte, findet die Anleitung in der
    Datei `documentation/de/de_build-from-source.md` des Projekts.
