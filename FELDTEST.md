# LevelSense 2.3.0 · Feldgeräte, Kalibrierung und PIN

Lokaler Teststand für 1000A, 1001A und 1003A mit unverändertem Bootloader 1.1.4 und Campertronic-Produktion 1.11.0. Vor der Felderprobung an einem separaten, kalibrierten Prüfling validieren.

## Die zwei Feldgeräte

Beide bleiben vorerst auf ihrem bisherigen Stand. Ihre Standard-PIN ist **123123**. Keine automatische Fernumstellung. Keine Serienfunktion, kein Massenerase, kein alter Werksreset, kein Kalibrierreset und keine Änderung von Option Bytes an diesen Geräten. Der Werksreset bis einschließlich 2.2.1 löscht die Kalibrierung. Auch alte Bedienungs-PDFs beschreiben noch das alte Verhalten.

Vor einem späteren Update für jedes Gerät getrennt Seriennummer, HWV, Firmwareversion, Kalibrierstatus, 100-Prozent-Wert, Nullpunkt, Tankkennlinie und Einstellungen dokumentieren. Eine App-Sicherung enthält nicht zwingend die DAC-Daten. Für einen vollständigen Serviceabzug beide Konfigurationsseiten vor dem Eingriff unter Reset nur lesen, geschützt und der richtigen UID zugeordnet aufbewahren. Alte Sicherungen können persönliche PINs enthalten. Keine fremden Gerätekopien einspielen.

Ein BLE-Update ersetzt nur die Anwendung. Ohne Schlüssel bleiben die Standard-PIN und eine etwaige alte PIN gültig. Eine neue Benutzer-PIN erfordert die erste Schlüsseleinrichtung über SWD. Bei gültigen Standardeinstellungen erfolgt beim Laden keine PIN-Migration. Ein explizites SWD-Vollupdate legt einen fehlenden Schlüssel an, ohne einem Bestandsgerät eine Zufalls-PIN zuzuweisen. Das Tool vergleicht den Inhalt beider Konfigurationsseiten vor und nach dem Schreiben, vor dem Neustart. Das ist keine dauerhafte externe Sicherung.

## Speicherbereiche

| Bereich | Zweck |
|---|---|
| 0x08000000–0x08006FFF | Bootloader 1.1.4 innerhalb des bisherigen 32-KiB-Bereichs |
| 0x08007000–0x080077FF | Seite 14, optionaler Werks-PIN-Ersatz |
| 0x08007800–0x08007FFF | Seite 15, CPK1, UID, individueller Schlüssel und ursprüngliche Werks-PIN oder Leermarkierung |
| 0x08008000–0x0801E7FF | Sensoranwendung, maximal 90 KiB |
| 0x0801E800–0x0801EFFF | Update-Metadaten |
| 0x0801F000–0x0801FFFF | Seiten 62 und 63, abwechselnde Konfigurationsdatensätze |
| 0x1FFF7000 | Sensor-OTP, Variante und Revision, keine PIN |

Keine älteren Vollpakete, generischen Bootloader-Images oder früheren Stationen zum Nachflashen verwenden. Sie können das Schlüsselmaterial überschreiben. Das alte Provisionierungsprojekt bleibt bis zur Hardwareabnahme separat verfügbar.

## PIN und Kalibrierung

1. Persönliche PIN aus der gültigen Konfiguration, sonst Werks-PIN auf Seite 14, sonst Seite 15, sonst **123123**. Das Etikett zeigt nur die Werks-PIN. Ein späterer Wechsel im Adminmodus ändert die bestehende Kopplung nicht automatisch.
2. Die Station erzeugt pro Gerät einen zufälligen 128-Bit-Schlüssel. Getrennte AES-Ableitungen mit UID und den Kennungen FAC1 und BLE1 dienen der Werks- und Benutzer-PIN. Beide verwenden AES-KWP. Der Schlüssel liegt auf demselben Mikrocontroller, SWD bleibt offen. Kein Schutz gegen vollständiges Flash-Auslesen. Der STM32G0 nutzt hier keine HDP-Konfiguration des Dimmers.
3. Der alte v2-Datensatz enthält die persönliche PIN als Zahl. Nach der Schlüsselbereitstellung migriert die Firmware einen gültigen persönlichen Wert in beide Kopien. In v3 bleiben die ersten 72 Bytes für die bisherige Kalibrierlogik lesbar. Die früheren PIN-Bytes bleiben leer. Der verschlüsselte Anhang liegt an Offset 72–87. Die Firmware schreibt Sequenz, Kennung und CRC zuletzt. Eine ungültige verschlüsselte PIN führt zum Abbruch. Kein automatischer Wechsel auf 123123.
4. Ab 2.3.0 setzt der Kommunikationsreset über App, CAN oder Taster Name, Adresse, Instanz, Benutzer-PIN und Kopplungen zurück. Druck- und DAC-Kalibrierung, Nullpunkt, Tankinhaltstyp, Kapazität, Kennlinie und Filter bleiben erhalten. Die App verwendet RESETCOMM und sperrt diesen Reset für alte oder unbekannte Versionen. Ausdrückliche Kalibrierbefehle und die blaue Tasterfunktion können Messwerte weiterhin verändern. Ein Backup ohne Kalibrierwert löst keinen Kalibrierreset mehr aus.
5. In der Serienproduktion sind PIN-Erzeugung, Übernahme auf das Typenschild und Druck getrennte Optionen. Nur vollständig leere Sensoren erhalten auf Wunsch eine zufällige Werks-PIN. Die Bestätigung des Aufdrucks ist bei Erstbelegung obligatorisch. 1001A und 1003A haben dieselbe Platine, aber verschiedene Messbereiche. Bei Flash mit leerem OTP oder widersprüchlicher Kennung stoppt das Tool.

## Hardwareabnahme vor einem Feldeinsatz

- [ ] Für jede Variante Altstand 2.2.1 mit bekannten Werten und 123123 prüfen, Werte und beide Flashseiten sichern.
- [ ] BLE-Update ohne Schlüssel, Kaltstart, erneute Kopplung, Kalibrierwerte und reale Messung vergleichen.
- [ ] SWD-Vollupdate mit dem passenden Profil, OTP und Kalibrierung vergleichen. Erneut flashen und Schlüsselbestand kontrollieren.
- [ ] Eigene PIN mit führenden Nullen setzen, erneut koppeln und nach Kaltstart prüfen.
- [ ] Kommunikationsreset nur am Prüfling testen. Druck, DAC, Tankparameter, Nullpunkt und Glättung vorher und nachher vergleichen.
- [ ] Erstproduktion am leeren Prüfling mit PIN und Label prüfen, dann Druckfehler und fehlenden Start simulieren.
- [ ] Erst nach erfolgreicher Abnahme über die beiden Feldgeräte entscheiden.
