# LevelSense 2.3.1

Die drei BLE-Updates enthalten die Anwendung für 1000 (V1), 1001 (±10 kPa) und 1003 (±1 kPa). Bootloader und OTP bleiben unverändert. Gegenüber RC3 ändert sich in der Firmware nur die Versionskennung.

## Änderungen gegenüber 2.2.1

- Persönliche PINs lassen sich auch bei Bestandsgeräten ohne Produktionsschlüssel ändern. Nach einer Änderung oder einem Kommunikationsreset prüft der Sensor die PIN im BLE-Modul vor der Freigabe. Die CAN-Diagnose gibt keine PIN mehr aus.
- Kommunikation und Tankdaten können getrennt zurückgesetzt werden. Die normalen Werkseinstellungen erhalten Nullpunkt und 100-%-Wert. Nur der vollständige Entwicklerreset löscht zusätzlich diese beiden Werte. Die DAC-Werkskalibrierung bleibt bei allen Resetarten erhalten.
- Fehler beim Speichern von Einstellungen werden über BLE gemeldet.

## Hinweise zum Update

Vorher Tankdaten und Kalibrierwerte sichern. Die App-Sicherung enthält weder die PIN noch die DAC-Werkskalibrierung. Auf 2.2.1 vor dem Update keinen Werksreset ausführen. Für den geprüften Updateweg mit Campertronic Build 43 ist ein Bootloader der 1.x-Reihe ab 1.1.2 mit passender OTP-Hardwarekennung erforderlich.

Nach dem Update die bisherige PIN verwenden und Messwerte nach einem Kaltstart prüfen. Ein Reset ist zum Aktualisieren unnötig. Nach einem Kommunikationsreset gilt die individuelle Werks-PIN oder bei Altgeräten ohne individuelle Werks-PIN 123123. Nach einer PIN-Änderung kein Downgrade auf ältere Speicherformate durchführen.

Der Migrationstest von 2.2.1 auf RC3 einschließlich Kaltstart, PIN-Wechsel und Kommunikationsreset wurde an einem Sensor 1000A mit Bootloader 1.1.3 durchgeführt.
