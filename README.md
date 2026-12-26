# TWC-Display

Firmware für ein rundes Display mit ESP8266, das bis zu zwei Tesla Wall Connector Gen 3 anzeigt. Ersatz für „TWC9000“. English: [README.en.md](README.en.md)

![Seiten](vorschau/seiten-de.png)

**Stand:** läuft seit dem 26.12.2026 auf dem Gerät, das Laden eines Fahrzeugs ist noch ungeprüft.

- Seiten je Wallbox: Status mit Uhrzeit, Ladeleistung, letzte Ladung, Temperaturen; dazu einmal das Stromnetz. Beginnt eine Ladung, springt die Anzeige dorthin.
- Einstellungen auf der Webseite des Geräts: Adressen und Namen der Wallboxen, Akku, Höchstleistung, Sekunden je Seite, Drehung, Sprache.
- Beim ersten Start übernimmt sie WLAN und Wallbox-Adresse der Originalfirmware. Für die zweite Wallbox trägt sie die nächste Adresse ein.

Zustand als JSON (nur lesen): `http://<Gerät>/zustand`

## Hardware

ESP8266EX, 4 MB Flash, GC9A01 mit 240×240 Pixeln. Aus der Originalfirmware gelesen: CS = GPIO15, DC = GPIO0, RST = GPIO2, SCK = GPIO14, MOSI = GPIO13. Eine schaltbare Beleuchtung oder ein Taster wurden nicht gefunden.

## Bauen und aufspielen

```
platformio run
platformio run -t upload --upload-port /dev/cu.usbserial-…
```

Vorschau am Mac ohne Gerät (nach dem ersten Bauen): `zsh vorschau/los.sh`

Updates über WLAN gibt es nur mit einem Kennwort in `src/lokal.h` (nicht eingecheckt): `#define OTA_KENNWORT "…"`

## Zurück zum Original

```
esptool.py --port /dev/cu.usbserial-… --baud 230400 write_flash 0 sicherung/twc9000-v1.1-original.bin
```

Die Sicherung enthält vermutlich das WLAN-Kennwort und liegt deshalb nicht im Git.
