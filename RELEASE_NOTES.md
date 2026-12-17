# LevelSense 2.3.1-rc.2

BLE-Testversion für einen separaten Prüfling. Die stabile Firmware bleibt 2.2.1. Die drei .lsrc-Dateien enthalten nur die Anwendung. Hardwarekennung vor dem Update prüfen und die Kalibrierung sichern. Der Bootloader bleibt erhalten.

## Neu seit RC1

- Kommunikation und Tankdaten lassen sich einzeln oder zusammen zurücksetzen. Die normalen Werkseinstellungen erhalten die Kalibrierung.
- Der vollständige Entwicklerreset löscht zusätzlich Nullpunkt und 100-%-Wert. Anschließend neu kalibrieren. DAC-Kalibrierung, OTP, Geräteschlüssel und Werks-PIN bleiben erhalten.
- Der Sensor meldet die Unterstützung der neuen Befehle mit RST=1. Der BLE-Kanal muss geöffnet und gesichert sein.
- Test-App 2.3.1 Build 39 für die neuen Funktionen verwenden. Testversionen in den Update-Einstellungen aktivieren.

## Vor dem Test

Die Hardwareabnahme steht aus. Keinen Werksreset mit Firmware 2.2.1 ausführen. Kein Downgrade auf ältere Speicherformate und kein SWD-Vollupdate mit Station 1.11.0. Der Entwicklermodus schützt vor Fehlbedienung in der App. Er ist keine gesonderte Geräteauthentifizierung. Konfigurationssicherungen vertraulich behandeln.
