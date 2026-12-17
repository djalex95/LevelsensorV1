# LevelSense 2.3.1 · Feldgeräte, Kalibrierung und PIN

Lokaler BLE-Teststand für 1000A, 1001A und 1003A. Der vorhandene Bootloader bleibt bei BLE-Updates unverändert. Station 1.11.0 enthält noch 2.3.0. Keinesfalls damit über einen 2.3.1-Prüfling flashen. Vor der Felderprobung an einem separaten, kalibrierten Prüfling validieren.

## Bestandsgeräte

Feldgeräte bleiben vorerst auf ihrem bisherigen Stand. Die Standard-PIN ist **123123**. Keine automatische Fernumstellung. Keine Serienfunktion, kein Massenerase, kein alter Werksreset, kein Kalibrierreset und keine Änderung von Option Bytes an diesen Geräten. Der Werksreset bis einschließlich 2.2.1 löscht die Kalibrierung. Auch alte Bedienungs-PDFs beschreiben noch das alte Verhalten.

Vor einem späteren Update für jedes Gerät getrennt Seriennummer, HWV, Firmwareversion, Kalibrierstatus, 100-Prozent-Wert, Nullpunkt, Tankkennlinie und Einstellungen dokumentieren. Eine App-Sicherung enthält nicht zwingend die DAC-Daten. Für einen vollständigen Serviceabzug beide Konfigurationsseiten vor dem Eingriff unter Reset nur lesen, geschützt und der richtigen UID zugeordnet aufbewahren. Alte Sicherungen können persönliche PINs enthalten. Keine fremden Gerätekopien einspielen.

Ein BLE-Update ersetzt nur die Anwendung. Ohne Schlüssel bleiben die Standard-PIN und eine etwaige alte PIN gültig. Ab 2.3.1 ermöglicht die passende App einen PIN-Wechsel ohne SWD. Bei gültigen Standardeinstellungen erfolgt beim Laden keine PIN-Migration. Ein explizites SWD-Vollupdate legt einen fehlenden Schlüssel an, ohne einem Bestandsgerät eine Zufalls-PIN zuzuweisen. Das Tool vergleicht den Inhalt beider Konfigurationsseiten vor und nach dem Schreiben, vor dem Neustart. Das ist keine dauerhafte externe Sicherung.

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

## BLE-Nachrüstung mit 2.3.1

Die App erzeugt beim PIN-Wechsel 16 Zufallsbytes mit Random.secure() und sendet sie mit der PIN in einer gekoppelten BLE-Verbindung. Der Sensor prüft die Sicherheitsmeldung des Moduls. Im Feldbetrieb ohne Produktionsschlüssel verwendet er AES mit dem Zufallswert als Schlüssel und FLD1 plus Chip-UID als Eingabe, um den AES-KWP-Schlüssel abzuleiten. Der v4-Datensatz enthält die verpackte PIN ab Byte 72 und den Zufallswert ab Byte 88. Die ersten 72 Bytes enthalten keine persönliche PIN im Klartext. Das letzte geschriebene Doppelwort an Offset 64 bestätigt den Datensatz. Bei vollständigem Auslesen von Konfiguration und UID ist die PIN rekonstruierbar. Backups vertraulich behandeln.

Ein gültiger Produktionsschlüssel hat beim Speichern Vorrang. Mit kompatibler Firmware migriert der Sensor einen gültigen v4-Datensatz beim Laden auf v3, sobald der Produktionsschlüssel vorhanden ist. Die BLE-Funktion schreibt weder OTP noch Seiten 14 und 15. Kommunikationsreset entfernt die aktive Benutzer-PIN, ist aber keine sichere Datenlöschung der vorigen Kopie. Kein Downgrade auf 2.3.0 oder älter. Auch alte Apps und ältere SWD-Tools vermeiden.

## Hardwareabnahme vor einem Feldeinsatz

- [ ] Für jede Variante Altstand 2.2.1 mit bekannten Werten und 123123 prüfen, Werte und beide Flashseiten sichern.
- [ ] BLE-Update ohne Schlüssel, Kaltstart, erneute Kopplung, Kalibrierwerte und reale Messung vergleichen.
- [ ] Vor jedem SWD-Einsatz sicherstellen, dass Station und Firmware v4 verstehen. Bis dahin nur BLE am Prüfling.
- [ ] Ohne SWD zweimal eine eigene PIN mit führenden Nullen setzen, jeweils neu koppeln, nach Kaltstart Filter, DAC, Druck, Kennlinie und Messwert prüfen. Fehlgeschlagene Übertragung ohne Kopplungsverlust prüfen.
- [ ] Kommunikationsreset nur am Prüfling testen. Druck, DAC, Tankparameter, Nullpunkt und Glättung vorher und nachher vergleichen.
- [ ] Erstproduktion am leeren Prüfling mit PIN und Label prüfen, dann Druckfehler und fehlenden Start simulieren.
- [ ] Erst nach erfolgreicher Abnahme über Feldgeräte entscheiden.
