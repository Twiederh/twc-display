# TWC-Display

Firmware for a round ESP8266 display that shows up to two Tesla Wall Connectors Gen 3. Replaces "TWC9000". Deutsch: [README.md](README.md)

![Pages](vorschau/seiten-en.png)

**Status:** running on the device since 26 December 2026; charging a vehicle has been tested as well.

- Pages per Wall Connector: status with clock, charging power, last charge, temperatures; plus one page for the grid. When charging starts, the display jumps to it.
- Settings on the device's web page: addresses and names of the Wall Connectors, car battery per Wall Connector, maximum power, seconds per page, rotation, language.
- On first start it takes over Wi-Fi and the Wall Connector address from the original firmware. For the second one it enters the next address; if you only have one, clear that field on the web page.
- Without saved Wi-Fi the device opens the network "TWC-Display" for setup (192.168.4.1).
- Firmware updates on the device's web page, protected by a password.

State as JSON (read-only): `http://<device>/zustand`

## Hardware

ESP8266EX, 4 MB flash, GC9A01 with 240×240 pixels. Read from the original firmware: CS = GPIO15, DC = GPIO0, RST = GPIO2, SCK = GPIO14, MOSI = GPIO13. No switchable backlight or button was found.

## Flashing the ready-made firmware

Download `twc-display.bin` from the [releases](https://github.com/Twiederh/twc-display/releases/latest).

### From version 1.1.0: on the web page

Open "Update firmware" at the bottom of the device's web page (`http://<device>/`, not https), choose a password the first time, log in as `admin`, select the file, "Install". Settings and Wi-Fi are kept.

Forgotten password: run `esptool.py --port … erase_flash` and flash again over USB. This also erases Wi-Fi and settings.

### From the original firmware or 1.0.0: once over USB

Back up the original first (see below). Without installing anything it should work in Chrome or Edge with Espressif's [esptool-js](https://espressif.github.io/esptool-js/) (not tried here): connect and write `twc-display.bin` at address 0. Otherwise use esptool:

```
esptool.py --port /dev/cu.usbserial-… --baud 230400 write_flash 0 twc-display.bin
```

Only for a device with the hardware above.

## Building it yourself

```
platformio run
platformio run -t upload --upload-port /dev/cu.usbserial-…
```

Preview on a Mac without the device (after the first build): `zsh vorschau/los.sh`

## Back to the original

Back up the whole flash before flashing for the first time, the original firmware is not part of this repository:

```
esptool.py --port /dev/cu.usbserial-… --baud 230400 read_flash 0 0x400000 original.bin
esptool.py --port /dev/cu.usbserial-… --baud 230400 write_flash 0 original.bin
```

The first line makes the backup, the second restores it. The backup probably contains your Wi-Fi password, so do not share it.

## Notes

- Only firmware updates are protected by a password, the settings are not. Nothing is encrypted in transit: only use it in your own network and do not reuse a password from elsewhere.
- Tesla does not document the Wall Connector's interface, it may change.
- Private project, not affiliated with Tesla or the maker of TWC9000. Flash at your own risk.
- Uses [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI), [U8g2_for_TFT_eSPI](https://github.com/Bodmer/U8g2_for_TFT_eSPI), [WiFiManager](https://github.com/tzapu/WiFiManager), [ArduinoJson](https://github.com/bblanchon/ArduinoJson) and the [Arduino core for ESP8266](https://github.com/esp8266/Arduino); licences in [LIZENZEN-DRITTER.txt](LIZENZEN-DRITTER.txt).

## Licence

[MIT](LICENSE). The libraries are covered by their own licences.
