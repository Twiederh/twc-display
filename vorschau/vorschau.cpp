// Zeichnet alle Seiten nebeneinander in eine PPM-Datei
#include <vector>
#include "../src/anzeige.h"
int main(int n, char **v) {
  static TFT_eSPI f; U8g2_for_TFT_eSPI s; s.begin(f); Anzeige a(f, s);
  bool en = n > 2 && !strcmp(v[2], "en");
  Werte frei; frei.erreichbar = true; frei.zustand = 1; frei.netzV = 233.1; frei.netzHz = 49.901; frei.griff = 10.1; frei.platine = 14.1; frei.prozessor = 22.2; frei.wh = 2407; frei.laufzeit = 3329422;
  Werte lad = frei; lad.fahrzeug = lad.schuetz = true; lad.zustand = 11; for (int i = 0; i < 3; i++) { lad.a[i] = 16; lad.v[i] = 230; } lad.wh = 18450; lad.sekunden = 6120; lad.griff = 53;
  Werte halb = lad; for (float &x : halb.a) x = 6;
  Werte weg, an = frei; an.fahrzeug = true; an.zustand = 4; Werte stoer = frei; stoer.meldungen = 1;
  struct { const Werte *w; Seite s; int box; const char *uhr; } b[] = {{&frei, ZUSTAND, 1, "12:34"}, {&an, ZUSTAND, 2, "12:34"}, {&lad, LADEN, 1, ""}, {&halb, LADEN, 2, ""}, {&frei, LETZTE, 1, ""}, {&lad, TEMPERATUREN, 2, ""}, {&frei, NETZ, 1, ""}, {&weg, ZUSTAND, 2, ""}, {&stoer, ZUSTAND, 1, "12:34"}, {&frei, SEITEN, 0, ""}};
  const int S = 5, R = 250; std::vector<uint8_t> o(S * R * 2 * R * 3, 90);
  for (int k = 0; k < 10; k++) for (int y = 0; y < 240; y += 40) {
    Zusatz z; z.englisch = en; strcpy(z.uhr, b[k].uhr); z.name = b[k].box == 1 ? "Wallbox 1" : "Wallbox 2"; z.letzteSekunden = 1260;
    f.fillSprite(0);
    if (b[k].s == SEITEN) a.hinweis(en ? "Set up Wi-Fi" : "WLAN einrichten", en ? "Join this network:" : "Dieses Netz wählen:", "TWC-Display", "192.168.4.1", y);
    else a.seite(b[k].s, *b[k].w, z, y);
    for (int j = 0; j < 40; j++) for (int i = 0; i < 240; i++) {
      if (hypot(i - 119.5, y + j - 119.5) > 120) continue;
      uint16_t c = f.p[j * 240 + i]; uint8_t *q = &o[((k / S * R + y + j + 5) * S * R + k % S * R + i + 5) * 3];
      q[0] = (c >> 11) * 255 / 31; q[1] = (c >> 5 & 63) * 255 / 63; q[2] = (c & 31) * 255 / 31;
    }
  }
  FILE *d = fopen(v[1], "wb"); fprintf(d, "P6 %d %d 255\n", S * R, 2 * R); fwrite(o.data(), 1, o.size(), d); fclose(d);
}
