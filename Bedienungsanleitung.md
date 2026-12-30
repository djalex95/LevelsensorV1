# Bedienungsanleitung – Füllstandsensor (LevelSense)

## 1. Überblick

Misst den Füllstand und gibt ihn über **NMEA2000**, einen **Analogausgang**
(0,5–4,5 V) und eine **RGB-LED** aus. Bedienung und Kalibrierung per **Taster**,
**PC-Programm** (PEAK PCAN-USB) oder **Handy-App** (Bluetooth).

## 2. LED-Anzeige

**Normalbetrieb** – Farbe zeigt den Füllstand, langsam pulsierend:

- **Rot** = leer · **Blau** = halb · **Grün** = voll

**Störung** (LED blinkt):

- **Grün blinkt** = Drucksensor antwortet nicht
- **Rot blinkt** = Firmware passt nicht zur Hardware oder Speicher beschädigt

Ohne gültigen Messwert gibt der Analogausgang ab Firmware 2.3.2 **0 V** aus und
NMEA2000 meldet den Füllstand als nicht verfügbar.

**Bootloader / Firmware-Update:**

- **Weiß blinkt** = Update-Modus, wartet
- **Blau blinkt** = Firmware wird übertragen

## 3. Taster

Kurz ≈ 0,2–0,5 s · Lang ≈ 4 s halten.

- **Kurz** (Normalbetrieb): Druck in ganzen mBar als Blinkcode (Rot = Hunderter, Grün = Zehner, Blau = Einer, Weiß = 0; 23 mBar → 2× grün, 3× blau)
- **Lang**: Setup-Modus ein/aus
- **Kurz** (Setup): Auswahl – **Grün** = nichts, **Gelb** = 100 % kalibrieren,
  **Blau** = Kalibrierung zurücksetzen, **Rot** = Kommunikationsreset

Ausgeführt wird die Auswahl erst beim Verlassen des Setup-Modus (langer
Druck). Im Setup ohne Eingabe: nach **10 s** Abbruch, nichts passiert.

**3× kurz rot** nach dem Verlassen (ab 2.3.2): Der Befehl wurde abgelehnt oder
nicht gespeichert, zum Beispiel weil der Sensor keinen Druck misst. Die
bisherigen Werte gelten weiter.

## 4. Kalibrierung am Sensor (100 %)

Tank voll füllen, kurz warten, dann: **Lang** (grün) → **1× kurz** (gelb) →
**Lang**. Kalibrierung zurücksetzen: im Setup **2× kurz** (blau) → **Lang**.
Die Kalibrierung bleibt erhalten – auch nach Stromausfall und
Firmware-Update.

## Zurücksetzen in der App

Ab Firmware 2.3.1 stehen unter Wartung → Zurücksetzen getrennte Funktionen für Kommunikation und Tankdaten zur Verfügung. Die normalen Werkseinstellungen erhalten die Kalibrierung. Nur der vollständige Entwicklerreset entfernt zusätzlich den 100-%-Wert und den Nullpunkt. Die DAC-Werkskalibrierung bleibt erhalten.

## 4a. Werksreset am Sensor

Im Setup **3× kurz** (rot) → **Lang**. Danach blinkt die LED **5 Sekunden
schnell rot** und wartet auf einen weiteren **kurzen Druck** als Bestätigung;
ohne ihn passiert nichts. Ab Firmware 2.3.0 setzt der Sensor Name, Adresse,
Instanz, Benutzer-PIN und Kopplungen zurück. Es gilt danach die Werks-PIN
vom Etikett oder bei Altgeräten 123123. Kalibrierung, Nullpunkt, DAC,
Tankkurve, Kapazität, Fluidtyp und Glättung bleiben erhalten.

Ausnahme ab 2.3.2: Sind beide Kopien der gespeicherten Einstellungen
beschädigt (rot blinkend, kein Füllstand), setzt derselbe Werksreset alles
zurück. Danach neu kalibrieren.

**Achtung bei älteren Geräten bis 2.2.1** — Der rote Werksreset löscht dort
die Kalibrierung. Nicht an Feldgeräten ausführen. Die blaue Funktion setzt
auch in 2.3.0 gezielt die Kalibrierung zurück.

Jeder ausgeführte Werksreset quittiert mit **rot → grün → blau → weiß** kurz
hintereinander. Das gilt auch für den Werksreset aus der App und aus dem
PC-Programm.

Nach einem Werksreset kennt das Handy noch die alte Kopplung, der Sensor
nicht mehr. Die App merkt das nach ein paar Fehlversuchen und bietet an, die
Kopplung zu erneuern; danach fragt der Sensor wieder nach der PIN. Auf einem
iPhone muss die Kopplung von Hand in den Bluetooth-Einstellungen entfernt
werden.

## 5. Konfiguration & Tankform (PC-Tool / App)

Live-Anzeige, Fluidtyp/Kapazität/Instanz, 100%-Kalibrierung und Reset, Tankform
(11 Stützstellen per Assistent). Die App kann zusätzlich den Bluetooth-Namen
ändern und die Firmware aktualisieren.

## 6. Firmware-Update (über die App)

App → **Modul → Firmware-Update**, Version wählen, bestätigen. Der Sensor startet
in den Bootloader (**weiß**), überträgt (**blau**), prüft und startet neu. Bei
Abbruch bleibt er sicher im Bootloader und ist erneut startbar; die Kalibrierung
bleibt erhalten. **Notfall:** Taster **beim Einschalten** halten erzwingt den
Bootloader.

## 7. Kurzreferenz

| Ich möchte … | So geht's |
|---|---|
| Druck in mBar ablesen | Kurz drücken → Blinkcode |
| Auf 100 % kalibrieren | Lang → kurz (gelb) → lang |
| Kalibrierung zurücksetzen | Lang → 2× kurz (blau) → lang |
| Werksreset am Sensor | Lang → 3× kurz (rot) → lang → kurz zum Bestätigen |
| Fluidtyp/Kapazität setzen | PC-Tool oder App |
| Tank einmessen | App → Tankform-Assistent |
| Firmware aktualisieren | App → Firmware-Update |
| Notfall-Update erzwingen | Taster halten beim Einschalten |
