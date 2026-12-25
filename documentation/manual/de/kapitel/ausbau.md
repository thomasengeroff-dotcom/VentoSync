# Außerbetriebnahme und Rückbau {: #ausbau }

!!! gefahr "GEFAHR"
    Aus- und Rückbau nur durch eine Elektrofachkraft. Leitungsschutzschalter ausschalten, gegen Wiedereinschalten
    sichern, Spannungsfreiheit prüfen.

## Originalsteuerung wieder einbauen {: #rueckbau }

1. Blendendeckel und Abdeckung des Anschlussfachs abnehmen.
2. Netzadern, Lüfter, Temperaturfühler und Flachbandkabel von der VentoSync-Platine lösen.
3. VentoSync-Platine herausnehmen.
4. Originalplatine nach den Fotos vom Umbau und der Anleitung des Geräteherstellers einbauen.
5. Wurde ein anderer Lüfter eingebaut, auch den Originallüfter wieder einsetzen.
6. Abdeckungen schließen, Strom einschalten, Funktion prüfen.

Wird ein Raum nur teilweise zurückgebaut, arbeiten Originalgeräte und VentoSync-Geräte nicht zusammen.

## Weitergabe {: #weitergabe }

Auf der Platine sind die WLAN-Zugangsdaten gespeichert, in selbst gebauter Firmware auch die eigenen Schlüssel. Vor der
Weitergabe den Speicher am Computer über USB vollständig löschen, zum Beispiel mit
`esptool --chip esp32c6 erase-flash`, und die Firmware neu aufspielen.

## Entsorgung {: #entsorgung }

Platine, Sensorplatinen, Lüfter und Netzteil gehören nicht in den Hausmüll. Als Elektro-Altgerät bei einer kommunalen Sammelstelle abgeben.
Gebrauchte Filter können in den Restmüll.
