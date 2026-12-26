# TWC-Display

Firmware für ein rundes Display mit ESP8266, das bis zu zwei Tesla Wall Connector Gen 3 anzeigt. Ersatz für „TWC9000“. English: [README.en.md](README.en.md)

![Seiten](vorschau/seiten-de.png)

**Stand:** läuft seit dem 26.12.2026 auf dem Gerät, auch das Laden eines Fahrzeugs ist geprüft.

- Seiten je Wallbox: Status mit Uhrzeit, Ladeleistung, letzte Ladung, Temperaturen; dazu einmal das Stromnetz. Beginnt eine Ladung, springt die Anzeige dorthin.
- Einstellungen auf der Webseite des Geräts: Adressen und Namen der Wallboxen, Akku des Autos je Wallbox, Höchstleistung, Sekunden je Seite, Drehung, Sprache.
- Beim ersten Start übernimmt sie WLAN und Wallbox-Adresse der Originalfirmware. Für die zweite Wallbox trägt sie die nächste Adresse ein; wer nur eine hat, leert das Feld auf der Webseite.
- Ohne gespeichertes WLAN öffnet das Gerät das Netz „TWC-Display“ zum Einrichten (192.168.4.1).
- Firmware-Updates über die Webseite des Geräts, mit Kennwort.

Zustand als JSON (nur lesen): `http://<Gerät>/zustand`

## Hardware

ESP8266EX, 4 MB Flash, GC9A01 mit 240×240 Pixeln. Aus der Originalfirmware gelesen: CS = GPIO15, DC = GPIO0, RST = GPIO2, SCK = GPIO14, MOSI = GPIO13. Eine schaltbare Beleuchtung oder ein Taster wurden nicht gefunden.

## Fertige Firmware aufspielen

`twc-display.bin` aus den [Releases](https://github.com/Twiederh/twc-display/releases/latest) laden.

### Ab Version 1.1.0: über die Webseite

Auf der Webseite des Geräts (`http://<Gerät>/`, nicht https) unten „Firmware aktualisieren“ öffnen, beim ersten Mal ein Kennwort wählen, mit dem Benutzer `admin` anmelden, Datei auswählen, „Aufspielen“. Einstellungen und WLAN bleiben erhalten.

Kennwort vergessen: `esptool.py --port … erase_flash` und neu über USB aufspielen. Das löscht auch WLAN und Einstellungen.

### Von der Originalfirmware oder 1.0.0: einmal über USB

Vorher das Original sichern (siehe unten). Ohne Installation geht es in Chrome oder Edge mit [esptool-js](https://espressif.github.io/esptool-js/) von Espressif (hier nicht ausprobiert): verbinden, `twc-display.bin` ab Adresse 0 schreiben. Sonst mit esptool:

```
esptool.py --port /dev/cu.usbserial-… --baud 230400 write_flash 0 twc-display.bin
```

Nur für ein Gerät mit der Hardware oben.

## Selbst bauen

```
platformio run
platformio run -t upload --upload-port /dev/cu.usbserial-…
```

Vorschau am Mac ohne Gerät (nach dem ersten Bauen): `zsh vorschau/los.sh`

## Zurück zum Original

Vor dem ersten Aufspielen den ganzen Flash sichern, die Originalfirmware liegt diesem Repo nicht bei:

```
esptool.py --port /dev/cu.usbserial-… --baud 230400 read_flash 0 0x400000 original.bin
esptool.py --port /dev/cu.usbserial-… --baud 230400 write_flash 0 original.bin
```

Die erste Zeile sichert, die zweite spielt zurück. Die Sicherung enthält vermutlich das WLAN-Kennwort, also nicht weitergeben.

## Hinweise

- Nur Firmware-Updates sind durch ein Kennwort geschützt, die Einstellungen nicht. Übertragen wird alles ohne Verschlüsselung: nur im eigenen Netz betreiben und kein anderswo benutztes Kennwort nehmen.
- Die Schnittstelle der Wallbox ist von Tesla nicht dokumentiert und kann sich ändern.
- Privates Projekt ohne Verbindung zu Tesla oder dem Hersteller von TWC9000. Aufspielen auf eigene Gefahr.
- Benutzt [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI), [U8g2_for_TFT_eSPI](https://github.com/Bodmer/U8g2_for_TFT_eSPI), [WiFiManager](https://github.com/tzapu/WiFiManager), [ArduinoJson](https://github.com/bblanchon/ArduinoJson) und den [Arduino-Kern für ESP8266](https://github.com/esp8266/Arduino); Lizenzen in [LIZENZEN-DRITTER.txt](LIZENZEN-DRITTER.txt).

## Lizenz

[MIT](LICENSE). Für die Bibliotheken gelten deren eigene Lizenzen.
