# TWC-Display

Firmware for a round ESP8266 display that shows up to two Tesla Wall Connectors Gen 3. Replaces "TWC9000". Deutsch: [README.md](README.md)

![Pages](vorschau/seiten-en.png)

**Status:** running on the device since 26 December 2026; charging a vehicle is still untested.

- Pages per Wall Connector: status with clock, charging power, last charge, temperatures; plus one page for the grid. When charging starts, the display jumps to it.
- Settings on the device's web page: addresses and names of the Wall Connectors, battery, maximum power, seconds per page, rotation, language.
- On first start it takes over Wi-Fi and the Wall Connector address from the original firmware. For the second one it enters the next address.

State as JSON (read-only): `http://<device>/zustand`

## Hardware

ESP8266EX, 4 MB flash, GC9A01 with 240×240 pixels. Read from the original firmware: CS = GPIO15, DC = GPIO0, RST = GPIO2, SCK = GPIO14, MOSI = GPIO13. No switchable backlight or button was found.

## Building and flashing

```
platformio run
platformio run -t upload --upload-port /dev/cu.usbserial-…
```

Preview on a Mac without the device (after the first build): `zsh vorschau/los.sh`

Updates over Wi-Fi only work with a password in `src/lokal.h` (not checked in): `#define OTA_KENNWORT "…"`

## Back to the original

```
esptool.py --port /dev/cu.usbserial-… --baud 230400 write_flash 0 sicherung/twc9000-v1.1-original.bin
```

The backup probably contains the Wi-Fi password and is therefore not in Git.
