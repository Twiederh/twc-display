// Zeichnet die Seiten auf das runde Display (240x240).
// Derselbe Code läuft in der Vorschau am Mac (vorschau/), deshalb hier nichts vom ESP8266 benutzen.
#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <U8g2_for_TFT_eSPI.h>

enum Seite { ZUSTAND, LADEN, LETZTE, TEMPERATUREN, NETZ, SEITEN };

struct Werte {
  bool erreichbar = false;
  bool fahrzeug = false;
  bool schuetz = false;
  int zustand = -1;           // evse_state
  int meldungen = 0;          // Anzahl current_alerts
  float a[3] = {0, 0, 0};
  float v[3] = {0, 0, 0};
  float netzV = 0, netzHz = 0;
  float griff = 0, platine = 0, prozessor = 0;
  float wh = 0;
  uint32_t sekunden = 0;
  uint32_t laufzeit = 0;
  float kw() const { return (a[0] * v[0] + a[1] * v[1] + a[2] * v[2]) / 1000.0f; }
  // vehicle_connected und Schütz, nicht nur der Zustand: der ist von Tesla nicht dokumentiert
  bool laedt() const { return erreichbar && fahrzeug && schuetz && kw() > 0.2f; }
};

struct Zusatz {
  bool englisch = false;
  int akku = 78;              // kWh, Auto an der gezeigten Wallbox
  float maxKw = 11;
  const char *name = "";      // welche Wallbox, steht unten in der Lücke des Rings
  uint32_t letzteSekunden = 0; // Dauer der letzten Ladung, 0 = unbekannt
  char uhr[6] = "";           // "12:34", leer = noch keine Zeit
};

class Anzeige {
 public:
  Anzeige(TFT_eSPI &flaeche, U8g2_for_TFT_eSPI &schrift) : f(flaeche), s(schrift) {}
  // oben = erste Zeile des Streifens; gezeichnet wird immer die ganze Seite
  void seite(Seite n, const Werte &w, const Zusatz &z, int oben);
  void hinweis(const char *titel, const char *z1, const char *z2, const char *z3, int oben);

 private:
  TFT_eSPI &f;
  U8g2_for_TFT_eSPI &s;
  int oy = 0;
  void text(const uint8_t *font, uint16_t farbe, int x, int y, const char *t);
  void ring(float anteil, uint16_t farbe);
  void zeile(int y, const char *name, const char *wert, uint16_t farbe);
  void status(const Werte &w, const Zusatz &z);
  void laden(const Werte &w, const Zusatz &z);
  void letzte(const Werte &w, const Zusatz &z);
  void temperaturen(const Werte &w, const Zusatz &z);
  void netz(const Werte &w, const Zusatz &z);
};
