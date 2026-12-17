# LevelSense 2.3.1-rc.3

BLE-Testversion für einen separaten Prüfling. Die drei .lsrc-Dateien enthalten ausschließlich die Anwendung für 1000, 1001 und 1003. Bootloader und OTP bleiben unverändert.

## Änderungen seit RC2

- Nach einem PIN-Wechsel oder einem Reset der Kommunikation vergleicht der Sensor die PIN im BLE-Modul mit dem gespeicherten Sollwert. Bei einer Abweichung wiederholt er die Übernahme. Frühe Verbindungen können den Abschluss nicht mehr auf den nächsten Start verschieben.
- Die CAN-Diagnose gibt keine PIN mehr aus.
- Bei Fehlern beim Speichern von Einstellungen meldet der Sensor einen Fehler an die App.

## Test mit Campertronic Build 42

Testversionen in den Update-Einstellungen aktivieren und die Liste der Firmwarepakete aktualisieren. Vor dem Update Hardwarekennung prüfen und Kalibrierdaten sichern. Build 42 verlangt einen Bootloader ab 1.1.2 mit passender HWV.

Eine eigene PIN setzen, neu koppeln und einmal die Kommunikation zurücksetzen. Nach dem BLE-Neustart mit der Werks-PIN vom Etikett oder bei Altgeräten ohne individuelle Werks-PIN mit 123123 koppeln. Die normalen Werkseinstellungen erhalten die Kalibrierung. Der vollständige Entwicklerreset löscht zusätzlich Nullpunkt und 100-%-Wert.

Die Hardwareabnahme steht aus. Keine Feldgeräte aktualisieren. Bei einer dauerhaft fehlgeschlagenen PIN-Übernahme bleibt die Anwendung über BLE gesperrt. Der nächste Kaltstart wiederholt die ausstehende Umstellung. Bei wiederholtem Fehler die SWD-Diagnose verwenden.
