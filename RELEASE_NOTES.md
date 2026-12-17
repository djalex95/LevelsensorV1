# LevelSense 2.3.1-rc.1

Öffentlicher BLE-Teststand für einen separaten, kalibrierten Prüfling. Keine Feldfreigabe. Die stabile Firmware bleibt 2.2.1.

- Persönliche PIN nach einem BLE-Update mit der passenden Test-App auch ohne SWD ändern. Die bisherige PIN bleibt bis zur Änderung gültig.
- Kommunikationsreset erhält Kalibrierung und Tankdaten. Auf 2.2.1 keinen Werksreset durchführen.
- Die Dateien mit der Endung .lsrc enthalten ausschließlich die Anwendung für 1000, 1001 oder 1003. Der vorhandene Bootloader bleibt erhalten.
- Vor dem Update Hardwarekennung und Kalibrierwerte sichern. Erst nach bestätigter Version 2.3.1-rc.1 den PIN-Wechsel testen. Keine ältere Firmware oder Station 1.11.0 darüber installieren.
- Bei vollständigem Zugriff auf Konfigurationsdaten und Chip-UID ist die persönliche PIN rekonstruierbar. Sicherungen vertraulich behandeln.

Hardwareabnahme ausstehend. Die Test-App muss den Testkanal unterstützen und dieser muss ausdrücklich aktiviert sein.
