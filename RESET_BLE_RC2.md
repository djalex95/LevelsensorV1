# LevelSense 2.3.1-rc.2 und Campertronic 2.3.1 Build 39

Lokaler Teststand. Nur am separaten Prüfling einsetzen. Die beiden Feldgeräte bleiben unverändert. Kein älteres Vollpaket und keine Station 1.11.0 über diesen Stand schreiben.

## Testablauf

1. Hardwarekennung prüfen, Ausgangswerte und Kalibrierung sichern. Das App-Backup enthält keine vollständige DAC-Sicherung. Für eine Servicekopie beide Konfigurationsseiten der UID zuordnen und vertraulich aufbewahren.
2. Android-Test-App installieren und unter Wartung → Firmware-Update die lokale BIN mit genau passender Hardwarekennung auswählen. 1000 ist V1, 1001 ist ±10 kPa, 1003 ist ±1 kPa. Der Bootloader bleibt erhalten.
3. Nach dem Neustart Version und Messwert prüfen. Unter Wartung → Zurücksetzen meldet der Sensor die erweiterten Funktionen über das Feld RST=1. Auf RC1 bleiben sie gesperrt.
4. Vor jedem Test erkennbare eigene Werte einstellen, dokumentieren und nach dem Neustart erneut auslesen. Bei fehlender Bestätigung zuerst den tatsächlichen Gerätestand prüfen.
5. Den vollständigen Reset zuletzt testen. Auf der Startseite siebenmal die Versionszeile antippen. Im Sensor unter Wartung → Zurücksetzen → Vollständiger Werksreset die Löschung der Kalibrierwerte bestätigen. Danach Nullpunkt und 100-%-Wert neu einrichten.

| Auswahl | Kommunikation | Tankdaten | 100 % und Nullpunkt |
|---|---|---|---|
| Kommunikation zurücksetzen | Standard | erhalten | erhalten |
| Tankdaten zurücksetzen | erhalten | Standard | erhalten |
| Werkseinstellungen | Standard | Standard | erhalten |
| Vollständiger Werksreset im Entwicklermodus | Standard | Standard | löschen |

Kommunikation umfasst Name, NMEA-Adresse und Instanz, Benutzer-PIN und Kopplungen. Nach dem Zurücksetzen mit Werks-PIN oder bei Altgeräten mit 123123 koppeln. Die Tankvorgaben sind Wasser, 100 Liter, lineare Kennlinie und Filter 50. Bei reinem Tankreset müssen PIN, Name und Instanz unverändert bleiben. DAC-Kalibrierung, OTP, Geräteschlüssel und Werks-PIN bleiben immer erhalten. Ein Reset ersetzt den aktiven Datensatz und ist keine sichere Löschung der vorherigen Flashkopie.

## Verbindungsprüfung

- [ ] Neue Kopplung, Wiederverbindung nach Stromausfall und Wechsel zwischen Vordergrund und Hintergrund testen.
- [ ] Wiederholt zwischen zwei erreichbaren Sensoren wechseln. Keine alten Antworten oder fremden Gerätewerte übernehmen.
- [ ] Namen mit Umlaut und fragmentierte Statusmeldungen prüfen. Beim Start zuerst VER, LIN und NAME sowie anschließend CAL und FILT beobachten.
- [ ] Während einer Abfrage trennen. Keine falsche Erfolgsmeldung, aktuelle Daten nach erneutem Verbindungsaufbau prüfen.
- [ ] Bei reiner Tankrücksetzung erneut verbinden, ohne die Android-Kopplung zu löschen. Nach Kommunikationsreset neu koppeln.
- [ ] BLE-Update bei kleiner und großer MTU sowie Wiederholung bei verlorener Blockbestätigung testen. Die App begrenzt die Datenmenge anhand der ausgehandelten Paketgröße.
- [ ] Dimmer erneut verbinden und Status lesen. Er nutzt dieselbe Proteus-Verbindungsschicht.

## Technische Grenzen

Der Entwicklermodus ist ein Schutz vor Fehlbedienung in der App. Die Firmware prüft den gesicherten Kanal und einen eigenen Bestätigungsbefehl. Ein anderer gekoppelter BLE-Client kann diesen ebenfalls senden. Es gibt keine separate Entwickleridentität im Sensor.

Das BLE-Modul übergibt jeweils ein ausstehendes Kommando an die Hauptschleife. Die Startabfragen warten einzeln auf Antworten. Bei schnellen manuellen Befehlen und parallelen Zugriffen bleibt ein Lasttest sinnvoll. Die bisherigen CAN- und Tasterbefehle für den Kommunikationsreset wurden nicht erweitert. Die separate blaue Kalibrierfunktion bleibt bestehen.
