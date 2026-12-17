# LevelSense 2.3.1-rc.3 · Campertronic Build 42

Teststand für den Laborprüfling. Beide Feldgeräte unverändert lassen. Die Firmware enthält ausschließlich die Anwendung. Bootloader, OTP, Werks-PIN und DAC-Kalibrierung sind kein Bestandteil der BIN. Die App-Sicherung enthält weder die Werkskalibrierung des DAC noch die PIN.

## Installation über BLE

1. Build 42 über die bisherige Debug-App installieren. Bei einem Signaturkonflikt die vorhandene App mit ihren Einstellungen erhalten und die Signatur prüfen.
2. Hardwarekennung und Seriennummer dokumentieren. Tankdaten sichern, Nullpunkt und 100-%-Wert zusätzlich aufschreiben.
3. Die zur angezeigten Hardware passende BIN unverändert aus dem ZIP entnehmen. 1000 bezeichnet V1, 1001 den ±10-kPa-Sensor, 1003 den ±1-kPa-Sensor.
4. Unter Wartung das lokale Firmware-Update wählen. Keine zweite Verbindung oder Update-App starten. Der Bootloader muss ab 1.1.2 eine passende HWV melden. Bei fehlender Kennung die Ursache klären und keine andere Variante probieren.
5. „Start geprüft“ und 2.3.1-rc.3 abwarten. Bei „Start ausstehend“ die aktuelle Version erneut prüfen. Erst nach dem Versionsvergleich weitere Änderungen vornehmen.

## Fehlerbild und Änderung

Der STM32 speichert die neue Konfiguration und bestätigt den Reset vor seinem Neustart. Das Proteus-e-Modul hat einen eigenen PIN-Speicher. Eine frühe Wiederverbindung konnte die bisherige Übernahme verzögern. Außerdem fehlte ein Vergleich der aktiven Modul-PIN vor dem Abschluss. Der genaue Ablauf am betroffenen Gerät ist rückwirkend nicht belegt.

RC3 priorisiert eine ausstehende PIN-Änderung vor der Namenssynchronisation. Während dieser Zeit werden frühe Verbindungen getrennt. Nach der Modulbestätigung, dem Löschen der Kopplungen und einem Modulneustart liest die Firmware die sechs Ziffern aus Einstellung 18 zurück. Erst die Übereinstimmung mit der Soll-PIN und ein erfolgreicher Flash-Commit schließen den Vorgang ab. Grundlage ist [Würth Proteus-e, Abschnitt 8.7](https://redexpert.we-online.com/redexpert/catalog/text/wireless/Manuals/2612011024000.pdf#page=107).

Bei Abweichung wird das Setzen bis zu dreimal versucht. Bei anhaltendem Fehler bleibt BLE für Anwendungsbefehle gesperrt. Nach einem Powercycle versucht die Firmware die offene Umstellung erneut. Besteht das Problem weiter, den Prüfling für SWD-Diagnose zurückstellen. Keine weiteren Werksresets auslösen. Eine bereits als abgeschlossen gespeicherte alte Provisionierung wird durch das Update allein nicht geändert.

Die App hält die automatische Verbindung mindestens fünf Sekunden und bis zum Ende der Kopplungsentfernung an. Das ist keine Garantie für die Dauer des Modulstarts. Erst ein neuer Status bestätigt, dass die App wieder mit der Sensorfirmware kommuniziert.

## Prüffolge

- [ ] Nach dem Update bestehende PIN, Tankdaten, Nullpunkt, 100-%-Wert und Messung prüfen.
- [ ] Eigene Test-PIN setzen und nach dem Neustart neu koppeln. Die PIN weder im Protokoll noch in Screenshots erfassen.
- [ ] Zuerst „Kommunikation zurücksetzen“ genau einmal auslösen. Automatische Wiederverbindung zulassen. Bei dieser Variante bleiben die Tankdaten erhalten.
- [ ] Bei einem Altgerät ohne individuelle Werks-PIN muss 123123 bei der ersten neuen Kopplung funktionieren. Bei individualisierten Geräten gilt die Werks-PIN vom Etikett. Eine bestehende Android-Kopplung allein prüft keine PIN.
- [ ] Nach Stromunterbrechung erneut testen. Für eine unabhängige Prüfung die Kopplung auf dem Testtelefon entfernen. Bei Ablehnung genaue Uhrzeit, Version, Resetart und Verbindungszustand dokumentieren.
- [ ] Mit geänderter Test-PIN „Werkseinstellungen“ prüfen. Tankdaten gehen auf Standard. Nullpunkt und 100-%-Wert müssen erhalten bleiben.
- [ ] Vollständigen Entwicklerreset nur zuletzt am Laborgerät testen. Er löscht zusätzlich Nullpunkt und 100-%-Wert. Anschließend neu kalibrieren. Die DAC-Werkskalibrierung bleibt erhalten.
- [ ] Tankreset separat prüfen. Die aktive PIN darf sich dabei nicht ändern.

Keine öffentliche Freigabe auf Grundlage der simulierten Tests allein.
