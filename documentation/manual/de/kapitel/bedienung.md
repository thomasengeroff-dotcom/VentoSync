# Bedienung am Gerät {: #bedienung }

{{figur:bedienfeld|Bedienfeld am Gerät.}}

## Tasten {: #tasten }

| Taste | Antippen | Gedrückt halten |
|---|---|---|
| [[A]] **Modus** (Progr.) | nächste Betriebsart: Smart-Automatik, Wärmerückgewinnung, Durchlüften, Stoßlüftung, Aus | 5 Sekunden: [Kindersicherung](#kindersicherung) ein oder aus |
| [[B]] **Stufe** (Keil) | eine Stufe höher, nach 10 folgt 1 | nach knapp einer Sekunde laufen die Stufen durch; bei der gewünschten Stufe loslassen |
| [[C]] **Power** (ON/OFF) | Raum ausschalten, oder mit der letzten Betriebsart wieder einschalten | länger als 10 Sekunden, dann loslassen: Neustart |

- Modus, Stufe und Ein/Aus gelten für **alle Geräte des Raums**.
- In den ersten 10 Sekunden nach dem Start reagiert die Stufen-Taste nicht, ebenso in der Betriebsart *Aus*.
- In der Smart-Automatik übersteuert die Stufen-Taste die Automatik für eine Stunde, siehe [Stufe vorübergehend selbst wählen](#uebersteuerung).

## Anzeigen {: #anzeigen .neue-seite }

**Betriebsart**, Modus-LEDs [[1]]:

| Anzeige | Betriebsart |
|---|---|
| ((puls))((aus)) | Smart-Automatik |
| ((an))((aus)) | Wärmerückgewinnung |
| ((an))((an)) | Durchlüften |
| ((aus))((an)) | Stoßlüftung |
| ((aus))((aus)) | Aus |

**Lüfterstufe**, fünf Stufen-LEDs. Jede LED steht für zwei Stufen:

| Stufe | Anzeige | Stufe | Anzeige |
|---|---|---|---|
| 1 | ((schwach))((aus))((aus))((aus))((aus)) | 2 | ((an))((aus))((aus))((aus))((aus)) |
| 3 | ((an))((schwach))((aus))((aus))((aus)) | 4 | ((an))((an))((aus))((aus))((aus)) |
| 5 | ((an))((an))((schwach))((aus))((aus)) | 6 | ((an))((an))((an))((aus))((aus)) |
| 7 | ((an))((an))((an))((schwach))((aus)) | 8 | ((an))((an))((an))((an))((aus)) |
| 9 | ((an))((an))((an))((an))((schwach)) | 10 | ((an))((an))((an))((an))((an)) |

30 Sekunden nach der letzten Bedienung wird das Bedienfeld dunkel. Die Power-LED leuchtet dann noch schwach. Ein
Tastendruck schaltet die Anzeige wieder ein und führt zugleich die Funktion der Taste aus.

## Meldungen der Master-LED {: #master-led .neue-seite }

| Anzeige | Bedeutung | Was tun |
|---|---|---|
| **4× sehr schnell**, 2 Sekunden Pause | Gerät zu warm (ab 50 °C; ab 60 °C steht der Lüfter) | Luftwege und Umgebung prüfen |
| **1× lang**, 5 Sekunden Pause, gedimmt | Sensor oder Lüfter dieses Geräts ausgefallen; blinkt 1 Stunde, danach nur nach einem Tastendruck | Ursache im Web-Dashboard ablesen, siehe [Alarme](#alarme) |
| **2× lang**, 5 Sekunden Pause | Ein Gerät des Raums antwortet seit über 3 Minuten nicht | Stromversorgung und Raumzuordnung prüfen |
| **3× lang**, 5 Sekunden Pause | Seit über 30 Sekunden kein WLAN | Router prüfen, siehe [Störungen](#stoerungen) |
| ganz schwaches, langsames Pulsieren (1 s an, 2 s aus) | [Fenstersperre](#fenstersperre) hat gestoppt | Fenster schließen; die Anzeige endet nach etwa 30 Sekunden |
| leuchtet schwach | Dieses Gerät ist der Master | nichts, Normalzustand |

Liegen mehrere Meldungen an, erscheint die oberste zuerst.
