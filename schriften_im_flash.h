// Die Schriftbibliothek legt ihre Tabellen beim ESP8266 sonst ins RAM, dann fehlt der Platz für das Bild.
#ifndef __ASSEMBLER__
#define U8X8_FONT_SECTION(name) __attribute__((section(".irom.text." name)))
#define u8x8_pgm_read(adr) pgm_read_byte(adr)
#endif
