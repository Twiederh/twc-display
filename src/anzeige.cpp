#include "anzeige.h"

#define FARBE(r, g, b) (uint16_t)((((r)&0xF8) << 8) | (((g)&0xFC) << 3) | ((b) >> 3))
static const uint16_t SCHWARZ = 0x0000, WEISS = 0xFFFF;
static const uint16_t GRAU = FARBE(150, 156, 165), DUNKEL = FARBE(38, 42, 48);
static const uint16_t GRUEN = FARBE(60, 210, 110), BLAU = FARBE(70, 150, 255);
static const uint16_t GELB = FARBE(255, 190, 40), ROT = FARBE(240, 60, 60);

// Zahl mit Komma (deutsch) bzw. Punkt (englisch)
static const char *zahl(char *p, size_t n, float w, int stellen, const char *einheit, bool en) {
  snprintf(p, n, "%.*f%s", stellen, (double)w, einheit);
  if (!en) for (char *c = p; *c; c++) if (*c == '.') *c = ',';
  return p;
}

static const char *dauer(char *p, size_t n, uint32_t s) {
  snprintf(p, n, "%u:%02u h", (unsigned)(s / 3600), (unsigned)(s / 60 % 60));
  return p;
}

void Anzeige::text(const uint8_t *font, uint16_t farbe, int x, int y, const char *t) {
  s.setFont(font);
  s.setFontMode(1);
  s.setForegroundColor(farbe);
  s.drawUTF8(x - s.getUTF8Width(t) / 2, y - oy, t);
}

// Bogen von unten links nach unten rechts, 0 Grad ist unten
void Anzeige::ring(float anteil, uint16_t farbe) {
  if (anteil < 0) anteil = 0;
  if (anteil > 1) anteil = 1;
  f.drawSmoothArc(120, 120 - oy, 117, 107, 40, 320, DUNKEL, SCHWARZ, true);
  int ende = 40 + (int)(280 * anteil);
  if (ende > 42) f.drawSmoothArc(120, 120 - oy, 117, 107, 40, ende, farbe, DUNKEL, true);
}

void Anzeige::zeile(int y, const char *name, const char *wert, uint16_t farbe) {
  s.setFontMode(1);
  s.setFont(u8g2_font_helvR14_tf);
  s.setForegroundColor(GRAU);
  s.drawUTF8(42, y - oy, name);
  s.setFont(u8g2_font_helvB18_tf);
  s.setForegroundColor(farbe);
  s.drawUTF8(200 - s.getUTF8Width(wert), y - oy, wert);
}

void Anzeige::status(const Werte &w, const Zusatz &z) {
  const char *a, *b;
  uint16_t c = GRAU;
  bool en = z.englisch;
  if (!w.erreichbar) {
    a = en ? "Wall Connector" : "Wallbox nicht"; b = en ? "unreachable" : "erreichbar"; c = ROT;
  } else if (w.meldungen > 0) {
    a = en ? "Wall Connector" : "Wallbox meldet"; b = en ? "reports a fault" : "eine Störung"; c = ROT;
  } else if (w.laedt()) {
    a = en ? "Charging" : "Fahrzeug lädt"; b = ""; c = GRUEN;
  } else switch (w.zustand) {
    case 0: a = en ? "Wall Connector" : "Wallbox"; b = en ? "starting" : "startet"; c = GELB; break;
    case 1: a = en ? "No vehicle" : "Kein Fahrzeug"; b = en ? "connected" : "angeschlossen"; break;
    case 6: a = en ? "Connected," : "Angeschlossen,"; b = en ? "negotiating" : "Aushandlung"; c = GELB; break;
    case 7: a = en ? "Wall Connector" : "Wallbox"; b = en ? "fault" : "Störung"; c = ROT; break;
    case 8: a = en ? "Charging" : "Ladung"; b = en ? "finished" : "beendet"; c = BLAU; break;
    case 9: a = en ? "Ready, waiting" : "Bereit, wartet"; b = en ? "for vehicle" : "auf Fahrzeug"; c = BLAU; break;
    default:
      if (w.fahrzeug) { a = en ? "Vehicle" : "Fahrzeug"; b = en ? "connected" : "angeschlossen"; c = BLAU; }
      else { a = en ? "No vehicle" : "Kein Fahrzeug"; b = en ? "connected" : "angeschlossen"; }
  }
  ring(1, c);
  if (z.uhr[0]) text(u8g2_font_logisoso42_tn, WEISS, 120, 100, z.uhr);
  int y = z.uhr[0] ? 138 : 118;
  text(u8g2_font_helvB18_tf, c == GRAU ? WEISS : c, 120, y, a);
  text(u8g2_font_helvB18_tf, c == GRAU ? WEISS : c, 120, y + 27, b);
  if (!z.uhr[0]) text(u8g2_font_helvR14_tf, GRAU, 120, 70, "Wall Connector");
}

void Anzeige::laden(const Werte &w, const Zusatz &z) {
  char p[24], q[24];
  bool en = z.englisch;
  ring(w.kw() / z.maxKw, GRUEN);
  text(u8g2_font_helvR12_tf, GRAU, 120, 50, en ? "Charging power" : "Ladeleistung");
  text(u8g2_font_logisoso50_tn, WEISS, 120, 110, zahl(p, sizeof p, w.kw(), 1, "", en));
  text(u8g2_font_helvB14_tf, GRUEN, 120, 132, "kW");
  zahl(p, sizeof p, w.wh / 1000, 1, " kWh", en);
  if (z.akku > 0) {
    // geladene Energie im Verhältnis zum Akku, nicht der Ladestand
    snprintf(q, sizeof q, "%s  +%d %%", p, (int)(w.wh / 10 / z.akku + 0.5f));
    text(u8g2_font_helvB14_tf, WEISS, 120, 160, q);
  } else text(u8g2_font_helvB14_tf, WEISS, 120, 160, p);
  text(u8g2_font_helvR14_tf, GRAU, 120, 183, dauer(p, sizeof p, w.sekunden));
  snprintf(q, sizeof q, "%.0f / %.0f / %.0f A", (double)w.a[0], (double)w.a[1], (double)w.a[2]);
  text(u8g2_font_helvR12_tf, GRAU, 120, 205, q);
}

void Anzeige::letzte(const Werte &w, const Zusatz &z) {
  char p[24];
  bool en = z.englisch;
  float anteil = z.akku > 0 ? w.wh / 1000 / z.akku : 0;
  ring(anteil, BLAU);
  text(u8g2_font_helvR14_tf, GRAU, 120, 54, en ? "Last charge" : "Letzte Ladung");
  text(u8g2_font_logisoso46_tn, WEISS, 120, 116, zahl(p, sizeof p, w.wh / 1000, 1, "", en));
  text(u8g2_font_helvB14_tf, BLAU, 120, 139, "kWh");
  if (z.akku > 0) {
    snprintf(p, sizeof p, en ? "%d %% of battery" : "%d %% vom Akku", (int)(anteil * 100 + 0.5f));
    text(u8g2_font_helvB14_tf, WEISS, 120, 168, p);
  }
  if (z.letzteSekunden) text(u8g2_font_helvR14_tf, GRAU, 120, 192, dauer(p, sizeof p, z.letzteSekunden));
}

static uint16_t warm(float t, float gelb, float rot) { return t >= rot ? ROT : t >= gelb ? GELB : WEISS; }

void Anzeige::temperaturen(const Werte &w, const Zusatz &z) {
  char p[24];
  bool en = z.englisch;
  ring(w.griff / 80, warm(w.griff, 50, 65) == WEISS ? BLAU : warm(w.griff, 50, 65));
  text(u8g2_font_helvR14_tf, GRAU, 120, 58, en ? "Temperatures" : "Temperaturen");
  zeile(100, en ? "Plug" : "Stecker", zahl(p, sizeof p, w.griff, 1, "°", en), warm(w.griff, 50, 65));
  zeile(134, en ? "Board" : "Platine", zahl(p, sizeof p, w.platine, 1, "°", en), warm(w.platine, 65, 80));
  zeile(168, en ? "Processor" : "Prozessor", zahl(p, sizeof p, w.prozessor, 1, "°", en), warm(w.prozessor, 75, 90));
}

void Anzeige::netz(const Werte &w, const Zusatz &z) {
  char p[24];
  bool en = z.englisch;
  // 49,8 bis 50,2 Hz, Mitte = 50
  ring((w.netzHz - 49.8f) / 0.4f, GELB);
  text(u8g2_font_helvR14_tf, GRAU, 120, 58, en ? "Grid" : "Stromnetz");
  text(u8g2_font_logisoso34_tf, WEISS, 120, 110, zahl(p, sizeof p, w.netzV, 0, " V", en));
  text(u8g2_font_helvB18_tf, WEISS, 120, 146, zahl(p, sizeof p, w.netzHz, 2, " Hz", en));
  snprintf(p, sizeof p, en ? "up %u days" : "läuft %u Tage", (unsigned)(w.laufzeit / 86400));
  text(u8g2_font_helvR14_tf, GRAU, 120, 180, p);
}

void Anzeige::seite(Seite n, const Werte &w, const Zusatz &z, int oben) {
  oy = oben;
  switch (n) {
    case LADEN: laden(w, z); break;
    case LETZTE: letzte(w, z); break;
    case TEMPERATUREN: temperaturen(w, z); break;
    case NETZ: netz(w, z); break;
    default: status(w, z);
  }
  text(u8g2_font_helvB12_tf, GRAU, 120, 230, z.name);
}

void Anzeige::hinweis(const char *titel, const char *z1, const char *z2, const char *z3, int oben) {
  oy = oben;
  ring(1, BLAU);
  text(u8g2_font_helvB18_tf, WEISS, 120, 86, titel);
  text(u8g2_font_helvR14_tf, GRAU, 120, 115, z1);
  text(u8g2_font_helvB14_tf, WEISS, 120, 140, z2);
  text(u8g2_font_helvR14_tf, GRAU, 120, 165, z3);
}
