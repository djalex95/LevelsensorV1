# LevelSense Füllstandsensor · Firmware

Hier gibt es die fertige Firmware für den Füllstandsensor LevelSense. Der Quellcode ist nicht öffentlich.

- **[Aktuelle Version](https://github.com/djalex95/LevelsensorV1/releases/latest)** mit Änderungen und Hinweisen
- **[Bedienungsanleitung](Bedienungsanleitung.md)**

## Aktualisieren

Am einfachsten geht es mit der App Campertronic: Sensor verbinden, dann **Firmware-Update** öffnen. Die App findet die passende Datei selbst und prüft sie vor dem Aufspielen.

## Welche Datei gehört zu welchem Sensor?

| Datei | Sensor |
|---|---|
| `…_hwv1000.bin` | 1000, Platine V1 |
| `…_hwv1001.bin` | 1001, Messbereich ±10 kPa |
| `…_hwv1003.bin` | 1003, Messbereich ±1 kPa |

Die Hardware-Variante steht in der App in den Geräteinfos. `SHA256SUMS.txt` enthält die Prüfsummen.

## Datenschutz

Die [Datenschutzerklärung](https://djalex95.github.io/LevelSensor-App/datenschutz/) der App beschreibt auch die Suche nach Updates.
