// Anzeige für den Tesla Wall Connector Gen 3 / display for the Tesla Wall Connector Gen 3
#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266WebServer.h>
#include <LittleFS.h>
#include <WiFiManager.h>
#include <time.h>
#include "anzeige.h"

#define VERSION "1.1.0"

static const int STREIFEN = 40;  // ganze Seite passt nicht in den Speicher
static const char *DATEI = "/twc.json";
static const char *KENNWORTDATEI = "/update.txt";  // nur der Digest-Prüfwert, nicht das Kennwort
static const char *BENUTZER = "admin";
static const char *NETZNAME = "TWC-Display";

TFT_eSPI tft;
TFT_eSprite bild(&tft);
U8g2_for_TFT_eSPI schrift;
Anzeige anzeige(bild, schrift);
ESP8266WebServer web(80);

struct Wallbox {
  String adresse, name;
  Werte werte;
  int akku = 78;  // kWh, Auto an dieser Wallbox, 0 = keine Prozentangabe
  uint32_t letzteSekunden = 0;
  uint32_t abruf = 0, erfolg = 0;
};
static const int BOXEN = 2;
Wallbox box[BOXEN];
Zusatz zusatz;
int gezeigt = 0;  // welche Wallbox
int sekunden[SEITEN] = {5, 10, 5, 5, 5};
int drehung = 0;
Seite aktuell = ZUSTAND;
uint32_t seitSeite = 0;
bool neuZeichnen = true;

static const char *NAMEN[SEITEN][2] = {
    {"Status", "Status"}, {"Ladeleistung", "Charging power"}, {"Letzte Ladung", "Last charge"},
    {"Temperaturen", "Temperatures"}, {"Stromnetz", "Grid"}};

const char *t(const char *de, const char *en) { return zusatz.englisch ? en : de; }

// ---------- Einstellungen ----------

String alteEinstellung(const char *name) {  // Datei der Originalfirmware TWC9000
  File f = LittleFS.open(String("/nvs/data/") + name, "r");
  if (!f) return "";
  String s = f.readString();
  f.close();
  s.trim();
  return s;
}

void lesen() {
  File f = LittleFS.open(DATEI, "r");
  JsonDocument d;
  if (f && !deserializeJson(d, f)) {
    for (int i = 0; i < BOXEN; i++) {
      box[i].adresse = d["boxen"][i]["adresse"] | "";
      box[i].name = d["boxen"][i]["name"] | "";
      box[i].letzteSekunden = d["boxen"][i]["letzte"] | 0;
      box[i].akku = d["boxen"][i]["akku"] | (d["akku"] | 78);  // bis 1.0.0 ein Wert für beide
    }
    zusatz.englisch = d["englisch"] | false;
    zusatz.maxKw = d["maxkw"] | 11.0f;
    drehung = d["drehung"] | 0;
    for (int i = 0; i < SEITEN; i++) sekunden[i] = d["sekunden"][i] | sekunden[i];
  } else {
    IPAddress ip;
    String alt = alteEinstellung("ipAddress");
    if (ip.fromString(alt)) {
      box[0].adresse = alt;
      // die zweite Wallbox hat hier die nächste Adresse, änderbar auf der Webseite
      if (ip[3] < 254) { ip[3] = ip[3] + 1; box[1].adresse = ip.toString(); }
    }
  }
  if (f) f.close();
  for (int i = 0; i < BOXEN; i++) if (!box[i].name.length()) box[i].name = "Wallbox " + String(i + 1);
}

bool schreiben() {
  JsonDocument d;
  for (int i = 0; i < BOXEN; i++) {
    d["boxen"][i]["adresse"] = box[i].adresse;
    d["boxen"][i]["name"] = box[i].name;
    d["boxen"][i]["letzte"] = box[i].letzteSekunden;
    d["boxen"][i]["akku"] = box[i].akku;
  }
  d["englisch"] = zusatz.englisch;
  d["maxkw"] = zusatz.maxKw;
  d["drehung"] = drehung;
  for (int i = 0; i < SEITEN; i++) d["sekunden"][i] = sekunden[i];
  File f = LittleFS.open("/twc.neu", "w");
  if (!f) return false;
  bool ok = serializeJson(d, f) > 0;
  f.close();
  return ok && LittleFS.rename("/twc.neu", DATEI);
}

// ---------- Display ----------

template <typename F> void zeichnen(F was) {
  for (int y = 0; y < 240; y += STREIFEN) {
    bild.fillSprite(TFT_BLACK);
    was(y);
    bild.pushSprite(0, y);
    yield();
  }
}

void hinweis(const char *titel, const char *a, const char *b, const char *c) {
  zeichnen([&](int y) { anzeige.hinweis(titel, a, b, c, y); });
}

bool sichtbar(int b, Seite n) {
  if (!box[b].adresse.length()) return false;
  const Werte &w = box[b].werte;
  if (n == ZUSTAND) return !w.erreichbar || sekunden[n] > 0;
  if (sekunden[n] <= 0 || !w.erreichbar) return false;
  if (n == LADEN) return w.laedt();
  if (n == LETZTE) return !w.laedt() && w.wh > 0;
  // beide hängen am selben Netz, eine Seite genügt
  if (n == NETZ) return b == 0 || !box[0].adresse.length() || !box[0].werte.erreichbar;
  return true;
}

void zeige(int b, Seite n) {
  gezeigt = b;
  aktuell = n;
  seitSeite = millis();
  neuZeichnen = true;
}

// erst alle Seiten der einen Wallbox, dann die der anderen
void weiter() {
  int jetzt = gezeigt * SEITEN + aktuell;
  for (int i = 1; i <= BOXEN * SEITEN; i++) {
    int k = (jetzt + i) % (BOXEN * SEITEN);
    if (sichtbar(k / SEITEN, (Seite)(k % SEITEN))) return zeige(k / SEITEN, (Seite)(k % SEITEN));
  }
  zeige(box[gezeigt].adresse.length() ? gezeigt : 1 - gezeigt, ZUSTAND);
}

// ---------- Wallbox ----------

bool abrufen(Wallbox &b) {
  WiFiClient c;
  HTTPClient h;
  h.setTimeout(3000);
  if (!h.begin(c, "http://" + b.adresse + "/api/1/vitals")) return false;
  bool ok = false;
  if (h.GET() == 200) {
    JsonDocument d;
    // getString() statt getStream(): die Wallbox antwortet immer in Stücken (chunked)
    if (!deserializeJson(d, h.getString()) && d["evse_state"].is<int>()) {
      Werte n;
      n.erreichbar = true;
      n.fahrzeug = d["vehicle_connected"];
      n.schuetz = d["contactor_closed"];
      n.zustand = d["evse_state"];
      n.meldungen = d["current_alerts"].size();
      n.a[0] = d["currentA_a"]; n.a[1] = d["currentB_a"]; n.a[2] = d["currentC_a"];
      n.v[0] = d["voltageA_v"]; n.v[1] = d["voltageB_v"]; n.v[2] = d["voltageC_v"];
      n.netzV = d["grid_v"];
      n.netzHz = d["grid_hz"];
      n.griff = d["handle_temp_c"];
      n.platine = d["pcba_temp_c"];
      n.prozessor = d["mcu_temp_c"];
      n.wh = d["session_energy_wh"];
      n.sekunden = d["session_s"];
      n.laufzeit = d["uptime_s"];
      // Nach dem Abstecken meldet die Wallbox session_s = 0, die Energie bleibt stehen
      if (b.werte.erreichbar && b.werte.fahrzeug && !n.fahrzeug && b.werte.sekunden) {
        b.letzteSekunden = b.werte.sekunden;
        schreiben();
      }
      b.werte = n;
      ok = true;
    }
  }
  h.end();
  return ok;
}

// ---------- Webseite ----------

String sicher(String s) {
  s.replace("&", "&amp;"); s.replace("<", "&lt;"); s.replace("\"", "&quot;");
  return s;
}

String feld(const char *name, const String &titel, const String &wert, const char *art) {
  return "<label>" + titel + "<input name=" + name + " " + art + " value=\"" + sicher(wert) + "\"></label>";
}

static const char KOPF[] PROGMEM =
    "<!DOCTYPE html><html><head><meta charset=utf-8><meta name=viewport content='width=device-width'>"
    "<title>Wall Connector</title><style>body{font:16px system-ui;max-width:26em;margin:2em auto;padding:0 1em;"
    "color-scheme:light dark}label{display:block;margin:.8em 0}input,select{display:block;width:100%;"
    "box-sizing:border-box;font:inherit;padding:.4em}button{font:inherit;padding:.5em 1em}</style></head><body>"
    "<h1>Wall Connector</h1>";

void startseite() {
  String h = FPSTR(KOPF);
  h += F("<form method=post action=/speichern>");
  for (int i = 0; i < BOXEN; i++) {
    String nr = " " + String(i + 1);
    h += feld(("a" + String(i)).c_str(), t("Adresse der Wallbox", "Wall Connector address") + nr, box[i].adresse, i ? "" : "required");
    h += feld(("n" + String(i)).c_str(), t("Name der Wallbox", "Wall Connector name") + nr, box[i].name, "maxlength=14");
    h += feld(("k" + String(i)).c_str(), t("Akku des Autos in kWh an Wallbox", "Car battery in kWh at Wall Connector") + nr + t(" (0 = keine Prozentangabe)", " (0 = no percentage)"),
              String(box[i].akku), "type=number min=0 max=250");
  }
  h += feld("maxkw", t("Höchste Ladeleistung in kW", "Maximum charging power in kW"), String(zusatz.maxKw, 1), "type=number step=0.1 min=1 max=22");
  h += t("<h2>Seiten</h2><p>Sekunden je Seite, 0 = nicht zeigen</p>", "<h2>Pages</h2><p>Seconds per page, 0 = hidden</p>");
  for (int i = 0; i < SEITEN; i++)
    h += feld(("s" + String(i)).c_str(), t(NAMEN[i][0], NAMEN[i][1]), String(sekunden[i]), "type=number min=0 max=99");
  h += String("<label>") + t("Drehung", "Rotation") + "<select name=drehung>";
  for (int i = 0; i < 4; i++) h += "<option value=" + String(i) + (i == drehung ? " selected>" : ">") + String(i * 90) + "°</option>";
  h += String("</select></label><label>Sprache / Language<select name=sprache><option value=de>Deutsch</option><option value=en") +
       (zusatz.englisch ? " selected" : "") + ">English</option></select></label><button>" + t("Speichern", "Save") + "</button></form><p><a href=/update>" + t("Firmware aktualisieren", "Update firmware") + "</a> (Version " VERSION ")</p></body></html>";
  web.send(200, "text/html; charset=utf-8", h);
}

void speichern() {
  String adr[BOXEN];
  for (int i = 0; i < BOXEN; i++) {
    adr[i] = web.arg("a" + String(i));
    adr[i].trim();
    bool gut = adr[i].length() < 64 && (i > 0 || adr[i].length());  // die zweite darf fehlen
    for (char c : adr[i]) if (!isalnum(c) && c != '.' && c != '-') gut = false;
    if (!gut) {
      web.send(400, "text/plain; charset=utf-8", t("Adresse der Wallbox ist ungültig.", "The Wall Connector address is invalid."));
      return;
    }
  }
  for (int i = 0; i < BOXEN; i++) {
    if (adr[i] != box[i].adresse) { box[i].werte = Werte(); box[i].letzteSekunden = 0; box[i].erfolg = millis(); }
    box[i].adresse = adr[i];
    box[i].abruf = 0;
    box[i].name = web.arg("n" + String(i));
    box[i].name.trim();
    if (!box[i].name.length()) box[i].name = "Wallbox " + String(i + 1);
    box[i].akku = constrain(web.arg("k" + String(i)).toInt(), 0, 250);
  }
  zusatz.maxKw = constrain(web.arg("maxkw").toFloat(), 1.0f, 22.0f);
  for (int i = 0; i < SEITEN; i++) sekunden[i] = constrain(web.arg("s" + String(i)).toInt(), 0, 99);
  drehung = constrain(web.arg("drehung").toInt(), 0, 3);
  zusatz.englisch = web.arg("sprache") == "en";
  tft.setRotation(drehung);
  zeige(0, ZUSTAND);
  if (!schreiben()) {
    web.send(500, "text/plain; charset=utf-8", t("Speichern ist fehlgeschlagen.", "Saving failed."));
    return;
  }
  web.sendHeader("Location", "/");
  web.send(303);
}

void zustand() {
  JsonDocument d;
  d["version"] = VERSION;
  d["laufzeit_s"] = millis() / 1000;
  d["neustart"] = ESP.getResetReason();
  d["speicher_frei"] = ESP.getFreeHeap();
  d["bild_ok"] = bild.created();
  d["wlan_dbm"] = WiFi.RSSI();
  d["uhr"] = zusatz.uhr;
  d["zeigt"] = String(gezeigt + 1) + "/" + NAMEN[aktuell][0];
  for (int i = 0; i < BOXEN; i++) {
    JsonObject o = d["boxen"].add<JsonObject>();
    const Werte &w = box[i].werte;
    o["name"] = box[i].name;
    o["akku_kwh"] = box[i].akku;
    o["erreichbar"] = w.erreichbar;
    if (!w.erreichbar) continue;
    o["alter_s"] = (millis() - box[i].erfolg) / 1000;
    o["zustand"] = w.zustand;
    o["laedt"] = w.laedt();
    o["kw"] = w.kw();
    o["kwh"] = w.wh / 1000;
    o["stecker_c"] = w.griff;
    o["netz_v"] = w.netzV;
  }
  String s;
  serializeJson(d, s);
  web.send(200, "application/json", s);
}

// ---------- Firmware über die Webseite ----------

String kennwort;     // MD5 aus Benutzer, Bereich und Kennwort, leer = noch keins gewählt
bool updateDarf = false, updateFertig = false;

void nachricht(int code, const char *text) { web.send(code, "text/plain; charset=utf-8", text); }

// Fremde Webseiten sollen den Browser nicht für sich hochladen lassen
bool eigeneSeite() {
  String o = web.header("Origin");
  return !o.length() || o == "http://" + web.hostHeader();
}

bool angemeldet() {
#ifdef TEST_OHNE_KENNWORT
  return true;
#endif
  return kennwort.length() == 32 && web.authenticateDigest(BENUTZER, kennwort);
}

void anmelden() { web.requestAuthentication(DIGEST_AUTH, NETZNAME, t("Anmeldung nötig", "Login required")); }

void updateSeite() {
  if (kennwort.length() && !angemeldet()) return anmelden();
  String h = FPSTR(KOPF);
  h += String("<p>Version " VERSION "</p>");
  if (angemeldet())
    h += String("<form method=post action=/update enctype=multipart/form-data><label>") + t("Neue Firmware (twc-display.bin)", "New firmware (twc-display.bin)") +
         "<input type=file name=firmware accept=.bin required></label><button>" + t("Aufspielen", "Install") + "</button></form><h2>" +
         t("Kennwort ändern", "Change password") + "</h2>";
  else
    h += t("<p>Wähle zuerst ein Kennwort für Updates. Danach fragt der Browser danach, der Benutzername ist <b>admin</b>.</p>",
           "<p>First choose a password for updates. Your browser will then ask for it, the user name is <b>admin</b>.</p>");
  h += String("<form method=post action=/kennwort><label>") + t("Kennwort (8 bis 63 Zeichen, ohne Umlaute)", "Password (8 to 63 characters, ASCII only)") +
       "<input type=password name=kennwort autocomplete=new-password minlength=8 maxlength=63 required></label><button>" + t("Speichern", "Save") +
       "</button></form><p><a href=/>" + t("Zurück", "Back") + "</a></p></body></html>";
  web.send(200, "text/html; charset=utf-8", h);
}

void kennwortSpeichern() {
  if (!eigeneSeite()) return nachricht(403, t("Nicht erlaubt.", "Not allowed."));
  if (kennwort.length() && !angemeldet()) return anmelden();
  String k = web.arg("kennwort");
  bool gut = k.length() >= 8 && k.length() <= 63;
  for (char c : k) if (c < 32 || c > 126) gut = false;
  if (!gut) return nachricht(400, t("Das Kennwort braucht 8 bis 63 Zeichen, ohne Umlaute.", "The password needs 8 to 63 ASCII characters."));
  String neu = ESP8266WebServer::credentialHash(BENUTZER, NETZNAME, k);
  File f = LittleFS.open("/update.neu", "w");
  bool ok = f && f.print(neu) == neu.length();
  if (f) f.close();
  if (!ok || !LittleFS.rename("/update.neu", KENNWORTDATEI)) return nachricht(500, t("Speichern ist fehlgeschlagen.", "Saving failed."));
  kennwort = neu;
  web.sendHeader("Location", "/update");
  web.send(303);
}

void updateDaten() {
  HTTPUpload &u = web.upload();
  if (u.status == UPLOAD_FILE_START) {
    updateFertig = false;
    updateDarf = eigeneSeite() && angemeldet();
    if (!updateDarf) return;
    hinweis("Update", t("Neue Firmware", "New firmware"), t("Nicht ausschalten", "Do not unplug"), "");
    Update.begin((ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000, U_FLASH);
  } else if (!updateDarf) {
    return;
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (!Update.hasError()) Update.write(u.buf, u.currentSize);
  } else if (u.status == UPLOAD_FILE_END) {
    updateFertig = !Update.hasError() && u.totalSize && Update.end(true);
  } else {
    Update.end();  // abgebrochen: die laufende Firmware bleibt
    neuZeichnen = true;
  }
  yield();
}

void updateEnde() {
  bool fertig = updateFertig, durfte = updateDarf;
  updateFertig = updateDarf = false;
  if (!durfte) {
    if (kennwort.length() && eigeneSeite() && !angemeldet()) return anmelden();
    return nachricht(403, t("Nicht erlaubt.", "Not allowed."));
  }
  if (!fertig) {
    String grund = Update.hasError() ? Update.getErrorString() : String(t("Datei ist leer oder unvollständig", "file is empty or incomplete"));
    Update.end();
    neuZeichnen = true;
    return nachricht(400, (String(t("Nicht aufgespielt, die bisherige Firmware läuft weiter: ", "Not installed, the current firmware keeps running: ")) + grund).c_str());
  }
  web.sendHeader("Refresh", "20;url=/");
  String h = FPSTR(KOPF);
  h += t("<p>Aufgespielt, das Gerät startet neu. Diese Seite lädt in 20 Sekunden neu.</p>", "<p>Installed, the device is restarting. This page reloads in 20 seconds.</p>");
  web.send(200, "text/html; charset=utf-8", h);
  delay(300);
  web.client().stop();
  ESP.restart();
}

// ---------- Start ----------

void setup() {
  Serial.begin(115200);
  LittleFS.begin();
  lesen();
  if (File f = LittleFS.open(KENNWORTDATEI, "r")) { kennwort = f.readString(); f.close(); }
  tft.init();
  tft.setRotation(drehung);
  tft.fillScreen(TFT_BLACK);
  bild.setColorDepth(16);
  if (!bild.createSprite(240, STREIFEN)) Serial.println("Kein Speicher für das Bild");
  schrift.begin(bild);
  hinweis("Wall Connector", "", t("Verbinde mit WLAN", "Connecting to Wi-Fi"), "");

  WiFi.setPhyMode(WIFI_PHY_MODE_11G);  // mit 802.11n gingen hier 30 bis 50 % der Pakete verloren, so keine
  // WLAN-Zugang liegt im Speicher des ESP8266 und gilt nach dem Wechsel der Firmware weiter
  WiFi.hostname(NETZNAME);
  WiFiManager m;
  m.setConfigPortalTimeout(300);
  m.setAPCallback([](WiFiManager *) {
    hinweis(t("WLAN einrichten", "Set up Wi-Fi"), t("Dieses Netz wählen:", "Join this network:"), NETZNAME, "192.168.4.1");
  });
  if (!m.autoConnect(NETZNAME)) ESP.restart();  // Router noch nicht da: neu versuchen

  WiFi.setSleepMode(WIFI_NONE_SLEEP);  // hängt am Netzteil, Stromsparen kostet nur Antwortzeit
  configTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org");
  web.on("/", HTTP_GET, startseite);
  web.on("/speichern", HTTP_POST, speichern);
  web.on("/zustand", HTTP_GET, zustand);
  web.on("/update", HTTP_GET, updateSeite);
  web.on("/update", HTTP_POST, updateEnde, updateDaten);
  web.on("/kennwort", HTTP_POST, kennwortSpeichern);
  web.begin();
  web.collectHeaders("Origin");
  if (!box[0].adresse.length()) hinweis(t("Wallbox fehlt", "No address"), t("Adresse eintragen unter", "Enter it at"), WiFi.localIP().toString().c_str(), "");
}

void loop() {
  web.handleClient();
  if (!box[0].adresse.length()) return;

  // je Durchlauf höchstens eine Wallbox, damit die Webseite antwortet
  static int dran = 0;
  dran = (dran + 1) % BOXEN;
  Wallbox &b = box[dran];
  bool lud = b.werte.laedt(), da = b.werte.erreichbar;
  uint32_t takt = lud ? 2000 : da || !b.erfolg ? 5000 : 15000;  // eine ausgeschaltete bremst sonst die andere
  if (b.adresse.length() && (!b.abruf || millis() - b.abruf > takt)) {
    if (abrufen(b)) b.erfolg = millis();
    else if (millis() - b.erfolg > 20000) b.werte.erreichbar = false;  // keine alten Werte zeigen
    b.abruf = millis();
    if (b.werte.laedt() && !lud && sichtbar(dran, LADEN)) zeige(dran, LADEN);
    else if (dran == gezeigt) {
      if (da != b.werte.erreichbar) zeige(dran, ZUSTAND);
      else if (!sichtbar(dran, aktuell)) weiter();
      neuZeichnen = true;
    }
  }

  time_t n = time(nullptr);
  if (n > 1700000000) {
    char u[6];
    strftime(u, sizeof u, "%H:%M", localtime(&n));
    if (strcmp(u, zusatz.uhr)) { strcpy(zusatz.uhr, u); neuZeichnen = true; }
  }
  if (millis() - seitSeite > (uint32_t)max(sekunden[aktuell], 1) * 1000) weiter();
  if (neuZeichnen) {
    neuZeichnen = false;
    zusatz.name = box[1].adresse.length() ? box[gezeigt].name.c_str() : "";
    zusatz.akku = box[gezeigt].akku;
    zusatz.letzteSekunden = box[gezeigt].letzteSekunden;
    zeichnen([](int y) { anzeige.seite(aktuell, box[gezeigt].werte, zusatz, y); });
  }
}
