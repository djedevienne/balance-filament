// Balance à filament connectée
// Carte écran tactile 4" ESP32-32E (ST7796 + XPT2046) + HX711 + PN532 (I2C)
//
// La balance reconnaît la bobine grâce à son étiquette NFC, la pèse, tient la
// liste des bobines sur son propre site web et l'envoie à Home Assistant (MQTT).

#include <Arduino.h>
#include <Adafruit_PN532.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <HX711.h>
#include <LittleFS.h>
#include <PubSubClient.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <Wire.h>
#include <esp_random.h>
#include <time.h>

#include <algorithm>

#include "carte.h"
#include "logique.h"
#include "page.h"
#include "ui.h"

// ---------------------------------------------------------------- Câblage
// Broches de l'écran et du tactile : voir carte.h
constexpr int PIN_SDA = 32;       // prise I2C : PN532
constexpr int PIN_SCL = 25;       // prise I2C : PN532
constexpr int PIN_HX_DT = 19;     // prise SPI : HX711 DT (carte microSD non utilisable)
constexpr int PIN_HX_SCK = 21;    // prise SPI : HX711 SCK

// ---------------------------------------------------------------- Constantes
constexpr const char *VERSION = "2.0";
constexpr const char *NOM_RESEAU = "balance";
constexpr const char *F_BOBINES = "/bobines.json";
constexpr const char *F_CONFIG = "/config.json";
constexpr const char *F_HISTO = "/histo.csv";
constexpr const char *F_HISTO_ANCIEN = "/histo_ancien.csv";
constexpr size_t HISTO_MAX = 24000;
constexpr size_t MAX_BOBINES = 60;
constexpr const char *FUSEAU = "CET-1CEST,M3.5.0,M10.5.0/3";

struct Config {
  float facteur = 400.0f;  // points bruts par gramme (à étalonner)
  long zero = 0;           // valeur brute plateau vide
  bool etalonnee = false;
  String code;             // code affiché à l'écran : Wi-Fi de secours et mise à jour
  String mqttHote;
  uint16_t mqttPort = 1883;
  String mqttUser;
  String mqttPass;
  bool ecranInverse = false;
  uint16_t tactile[8] = {};  // réglage du tactile, tout à zéro = à faire
};

Config cfg;
JsonDocument bobines;  // tableau de bobines
int prochainId = 1;

HX711 hx;
Adafruit_PN532 nfc(-1, -1, &Wire);  // I2C, sans fil IRQ ni RESET
Carte ecran;
WebServer web(80);
WiFiClient tcp;
PubSubClient mqtt(tcp);

Pesee pesee;
bool nfcOk = false;
bool capteurOk = false;
long brutMoyen = 0;
uint32_t dernierHx = 0;

int bobineActive = 0;    // dernière bobine pesée
int bobinePosee = 0;     // bobine reconnue en ce moment (0 = aucune)
String uidInconnu;       // étiquette lue mais associée à aucune bobine
uint32_t uidInconnuLe = 0;
uint32_t luLe = 0;
bool dejaPesee = false;
String uidIgnore;          // étiquette ignorée tant qu'elle reste sur le lecteur
uint32_t uidIgnoreLe = 0;
String message;          // message court pour l'écran et le site
uint32_t messageLe = 0;
String idAppareil;
bool redemarrer = false;
bool majOk = false;

// ---------------------------------------------------------------- Outils
void dire(const String &t) {
  message = t;
  messageLe = millis();
  Serial.println(t);
}

time_t maintenant() {
  time_t t = time(nullptr);
  return t > 1700000000 ? t : 0;
}

JsonArray liste() { return bobines.as<JsonArray>(); }

JsonObject trouver(int id) {
  for (JsonObject b : liste())
    if (b["id"].as<int>() == id) return b;
  return JsonObject();
}

JsonObject trouverUid(const String &uid) {
  for (JsonObject b : liste())
    for (JsonVariant t : b["tags"].as<JsonArray>())
      if (uid == t.as<const char *>()) return b;
  return JsonObject();
}

String nomBobine(JsonObject b) {
  String n = b["matiere"] | "Filament";
  String c = b["couleurNom"] | "";
  if (c.length()) n += " " + c;
  return n;
}

// Écrit dans un fichier temporaire puis remplace : une coupure de courant
// pendant l'écriture laisse l'ancienne version intacte.
bool ecrireJson(const char *chemin, const JsonDocument &d) {
  String tmp = String(chemin) + ".tmp";
  File f = LittleFS.open(tmp, "w");
  if (!f) return false;
  size_t n = serializeJson(d, f);
  f.close();
  return n == measureJson(d) && LittleFS.rename(tmp, chemin);
}

bool sauverBobines() {
  bool ok = ecrireJson(F_BOBINES, bobines);
  if (!ok) dire("Erreur d'enregistrement");
  return ok;
}

bool sauverConfig() {
  JsonDocument d;
  d["facteur"] = cfg.facteur;
  d["zero"] = cfg.zero;
  d["etalonnee"] = cfg.etalonnee;
  d["code"] = cfg.code;
  d["mqttHote"] = cfg.mqttHote;
  d["mqttPort"] = cfg.mqttPort;
  d["mqttUser"] = cfg.mqttUser;
  d["mqttPass"] = cfg.mqttPass;
  d["ecranInverse"] = cfg.ecranInverse;
  for (uint16_t v : cfg.tactile) d["tactile"].add(v);
  return ecrireJson(F_CONFIG, d);
}

void charger() {
  JsonDocument d;
  File f = LittleFS.open(F_CONFIG, "r");
  if (f) {
    if (!deserializeJson(d, f)) {
      cfg.facteur = d["facteur"] | cfg.facteur;
      cfg.zero = d["zero"] | cfg.zero;
      cfg.etalonnee = d["etalonnee"] | false;
      cfg.code = d["code"] | "";
      cfg.mqttHote = d["mqttHote"] | "";
      cfg.mqttPort = d["mqttPort"] | 1883;
      cfg.mqttUser = d["mqttUser"] | "";
      cfg.mqttPass = d["mqttPass"] | "";
      cfg.ecranInverse = d["ecranInverse"] | false;
      for (int i = 0; i < 8; i++) cfg.tactile[i] = d["tactile"][i] | 0;
    }
    f.close();
  }
  if (cfg.code.length() < 8) {
    // Sans 0/O ni 1/I, pour le recopier facilement depuis l'écran.
    const char *lettres = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    cfg.code = "";
    for (int i = 0; i < 8; i++) cfg.code += lettres[esp_random() % 32];
    sauverConfig();
  }
  f = LittleFS.open(F_BOBINES, "r");
  if (f) {
    DeserializationError e = deserializeJson(bobines, f);
    f.close();
    if (e) {
      // On garde le fichier illisible au lieu de l'écraser.
      LittleFS.rename(F_BOBINES, "/bobines_illisible.json");
      bobines.clear();
    }
  }
  if (!bobines.is<JsonArray>()) bobines.to<JsonArray>();
  for (JsonObject b : liste()) prochainId = max(prochainId, b["id"].as<int>() + 1);
}

void ajouterHisto(int id, float restant, const char *source) {
  File f = LittleFS.open(F_HISTO, "a");
  if (!f) return;
  f.printf("%lld,%d,%.0f,%s\n", (long long)maintenant(), id, restant, source);
  size_t taille = f.size();
  f.close();
  if (taille > HISTO_MAX) {
    LittleFS.remove(F_HISTO_ANCIEN);
    LittleFS.rename(F_HISTO, F_HISTO_ANCIEN);
  }
}

// ---------------------------------------------------------------- MQTT
String base() { return "balance_filament/" + idAppareil; }

void publierJson(const String &sujet, const JsonDocument &d) {
  String s;
  serializeJson(d, s);
  mqtt.publish(sujet.c_str(), s.c_str(), true);
}

void ajouterAppareil(JsonDocument &d) {
  d["availability_topic"] = base() + "/etat";
  JsonObject a = d["device"].to<JsonObject>();
  a["identifiers"][0] = idAppareil;
  a["name"] = "Balance à filament";
  a["manufacturer"] = "Fait maison";
  a["sw_version"] = VERSION;
  a["configuration_url"] = "http://" + WiFi.localIP().toString();
}

void publierBobine(JsonObject b) {
  if (!mqtt.connected()) return;
  int id = b["id"];
  JsonDocument d;
  d["name"] = nomBobine(b);
  d["unique_id"] = idAppareil + "_bobine_" + id;
  d["state_topic"] = base() + "/bobine/" + id;
  d["value_template"] = "{{ value_json.restant }}";
  d["json_attributes_topic"] = base() + "/bobine/" + id;
  d["unit_of_measurement"] = "g";
  d["device_class"] = "weight";
  d["state_class"] = "measurement";
  d["icon"] = "mdi:printer-3d-nozzle";
  ajouterAppareil(d);
  publierJson("homeassistant/sensor/" + idAppareil + "/bobine_" + id + "/config", d);

  JsonDocument e;
  e["restant"] = lroundf(b["restant"] | 0.0f);
  e["marque"] = b["marque"];
  e["matiere"] = b["matiere"];
  e["couleur"] = b["couleurNom"];
  e["seuil"] = b["seuil"];
  e["bas"] = (b["restant"] | 0.0f) < (b["seuil"] | 0.0f);
  e["active"] = id == bobineActive;
  publierJson(base() + "/bobine/" + id, e);
}

void publierActive() {
  if (!mqtt.connected()) return;
  JsonObject b = trouver(bobineActive);
  JsonDocument e;
  e["id"] = bobineActive;
  e["nom"] = b.isNull() ? String("Aucune") : nomBobine(b);
  e["restant"] = b.isNull() ? 0 : lroundf(b["restant"] | 0.0f);
  publierJson(base() + "/active", e);
}

void annoncer() {
  JsonDocument d;
  d["name"] = "Poids sur le plateau";
  d["unique_id"] = idAppareil + "_poids";
  d["state_topic"] = base() + "/poids";
  d["unit_of_measurement"] = "g";
  d["device_class"] = "weight";
  d["state_class"] = "measurement";
  ajouterAppareil(d);
  publierJson("homeassistant/sensor/" + idAppareil + "/poids/config", d);

  JsonDocument a;
  a["name"] = "Bobine active";
  a["unique_id"] = idAppareil + "_active";
  a["state_topic"] = base() + "/active";
  a["value_template"] = "{{ value_json.nom }}";
  a["json_attributes_topic"] = base() + "/active";
  a["icon"] = "mdi:label";
  ajouterAppareil(a);
  publierJson("homeassistant/sensor/" + idAppareil + "/active/config", a);

  for (JsonObject b : liste()) publierBobine(b);
  publierActive();
}

// Retire du filament consommé. id = 0 : la bobine active.
bool deduire(int id, float grammes) {
  if (!(grammes > 0 && grammes <= 5000)) return false;
  JsonObject b = trouver(id ? id : bobineActive);
  if (b.isNull()) return false;
  float r = max(0.0f, (b["restant"] | 0.0f) - grammes);
  b["restant"] = r;
  sauverBobines();
  ajouterHisto(b["id"], r, "impression");
  dire(String("-") + String(grammes, 0) + " g sur " + nomBobine(b));
  publierBobine(b);
  publierActive();
  return true;
}

// Home Assistant envoie {"grammes": 85} ou {"grammes": 85, "id": 3}, sans "retain" :
// un message conservé par le serveur serait déduit à chaque reconnexion.
void surMqtt(char *, byte *donnees, unsigned int longueur) {
  JsonDocument d;
  if (deserializeJson(d, donnees, longueur)) return;
  deduire(d["id"] | 0, d["grammes"] | 0.0f);
}

void boucleMqtt() {
  static uint32_t essai = 0;
  static float dernier = -9999;
  static uint32_t dernierLe = 0;
  if (!cfg.mqttHote.length() || WiFi.status() != WL_CONNECTED) return;
  if (!mqtt.connected()) {
    if (essai && millis() - essai < 20000) return;
    essai = millis();
    mqtt.setServer(cfg.mqttHote.c_str(), cfg.mqttPort);
    String etat = base() + "/etat";
    const char *u = cfg.mqttUser.length() ? cfg.mqttUser.c_str() : nullptr;
    const char *p = cfg.mqttUser.length() ? cfg.mqttPass.c_str() : nullptr;
    if (!mqtt.connect(idAppareil.c_str(), u, p, etat.c_str(), 0, true, "offline")) return;
    mqtt.publish(etat.c_str(), "online", true);
    mqtt.subscribe((base() + "/deduire").c_str());
    annoncer();
    dernier = -9999;
  }
  mqtt.loop();
  if (capteurOk && millis() - dernierLe > 2000 && fabsf(pesee.poids() - dernier) >= 1.0f) {
    dernierLe = millis();
    dernier = pesee.poids();
    mqtt.publish((base() + "/poids").c_str(), String(dernier, 0).c_str(), true);
  }
}

// ---------------------------------------------------------------- Pesée
void enregistrerPesee(JsonObject b) {
  float tare = b["tare"] | 0.0f;
  float restant = pesee.poids() - tare;
  if (restant < -15) {
    dire("Poids vide à vérifier");
    dejaPesee = true;
    return;
  }
  restant = max(0.0f, restant);
  b["restant"] = roundf(restant);
  b["pesee"] = (long long)maintenant();
  int ancienne = bobineActive;
  bobineActive = b["id"];
  dejaPesee = true;
  sauverBobines();
  ajouterHisto(bobineActive, restant, "pesee");
  dire("Pesée enregistrée");
  publierBobine(b);
  if (ancienne != bobineActive) {
    JsonObject a = trouver(ancienne);
    if (!a.isNull()) publierBobine(a);
  }
  publierActive();
}

void bouclePesee() {
  if (hx.is_ready()) {
    long brut = hx.read();
    dernierHx = millis();
    capteurOk = true;
    pesee.ajouter((brut - cfg.zero) / cfg.facteur, millis());
    brutMoyen = brutMoyen ? brutMoyen + (brut - brutMoyen) / 4 : brut;
  } else if (millis() - dernierHx > 2000) {
    capteurOk = false;
    return;
  }
  if (!cfg.etalonnee || !pesee.stable()) return;

  if (pesee.plateauVide()) {
    // Petite dérive de la cellule : on recale doucement le zéro à vide.
    static uint32_t recalage = 0;
    if (millis() - recalage > 5000 && fabsf(pesee.poids()) < 3.0f) {
      recalage = millis();
      cfg.zero += lroundf(pesee.poids() * cfg.facteur * 0.3f);
    }
    if (dejaPesee || (bobinePosee && millis() - luLe > 60000)) {
      bobinePosee = 0;
      dejaPesee = false;
    }
    return;
  }
  // La bobine vient d'être reconnue (ou présentée au lecteur juste avant).
  if (bobinePosee && !dejaPesee && pesee.poids() > 60) {
    JsonObject b = trouver(bobinePosee);
    if (!b.isNull()) enregistrerPesee(b);
  }
}

void boucleNfc() {
  static uint32_t dernier = 0;
  if (!nfcOk || millis() - dernier < 400) return;
  uint8_t uid[7];
  uint8_t n = 0;
  bool lu = nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &n, 80);
  dernier = millis();
  if (!lu || (n != 4 && n != 7)) return;
  char t[15];
  for (int i = 0; i < n; i++) sprintf(t + 2 * i, "%02X", uid[i]);
  JsonObject b = trouverUid(t);
  if (b.isNull()) {
    if (uidIgnore == t && millis() - uidIgnoreLe < 5000) {
      uidIgnoreLe = millis();
      return;
    }
    uidIgnore = "";
    if (uidInconnu != t) dire("Étiquette inconnue");
    uidInconnu = t;
    uidInconnuLe = millis();
    return;
  }
  uidInconnu = "";
  luLe = millis();
  int id = b["id"];
  if (id != bobinePosee) {
    bobinePosee = id;
    dejaPesee = false;
    dire(nomBobine(b));
  }
}

// ---------------------------------------------------------------- Écran
String faireZero() {
  if (!capteurOk) return "Capteur de poids non détecté";
  if (!pesee.stable()) return "Attends que le poids se stabilise";
  cfg.zero = brutMoyen;
  pesee.vider();
  return sauverConfig() ? "" : "Enregistrement impossible";
}

String faireEtalonnage(float ref) {
  if (!(ref >= 50 && ref <= 5000)) return "Choisis un poids entre 50 et 5000 g";
  if (!capteurOk) return "Capteur de poids non détecté";
  if (!pesee.stable()) return "Attends que le poids se stabilise";
  float f = (brutMoyen - cfg.zero) / ref;
  if (fabsf(f) < 20) return "Fais le zéro à vide, puis pose le poids";
  cfg.facteur = f;  // négatif si la cellule est montée à l'envers : c'est géré
  cfg.etalonnee = true;
  pesee.vider();
  return sauverConfig() ? "" : "Enregistrement impossible";
}

// Une étiquette ne désigne qu'une bobine : on la retire de l'ancienne.
void associerUid(JsonObject b, const String &uid) {
  for (JsonObject x : liste()) {
    JsonArray t = x["tags"];
    for (int i = (int)t.size() - 1; i >= 0; i--)
      if (uid == t[i].as<const char *>()) t.remove(i);
  }
  b["tags"].add(uid);
  uidInconnu = "";
  bobinePosee = 0;
}

void texteSimple(const char *titre, const char *l1, const char *l2 = "") {
  ecran.fillScreen(TFT_BLACK);
  ecran.setTextColor(TFT_WHITE, TFT_BLACK);
  ecran.setTextDatum(lgfx::middle_center);
  ecran.setFont(&G24);
  ecran.drawString(titre, 240, 110);
  ecran.setFont(&G18);
  ecran.drawString(l1, 240, 170);
  ecran.setFont(&P14);
  ecran.drawString(l2, 240, 215);
}

void orienterEcran() { ecran.setRotation(cfg.ecranInverse ? 3 : 1); }

void calibrerTactile() {
  texteSimple("Réglage du tactile", "Touche la pointe de chaque flèche", "avec le stylet ou l'ongle");
  delay(1500);
  ecran.fillScreen(TFT_BLACK);
  ecran.calibrateTouch(cfg.tactile, 0xFF9D4Du, 0x000000u, 24);
  sauverConfig();
}

struct ActionsEcran : Actions {
  std::vector<Fiche> bobines() override {
    std::vector<Fiche> v;
    for (JsonObject b : liste()) {
      Fiche f;
      f.id = b["id"];
      f.nom = nomBobine(b).c_str();
      f.marque = b["marque"] | "";
      const char *c = b["couleur"] | "#808080";
      f.couleur = strtoul(*c == '#' ? c + 1 : c, nullptr, 16);
      f.restant = b["restant"] | 0.0f;
      f.net = b["net"] | 1000.0f;
      f.seuil = b["seuil"] | 0.0f;
      f.tare = b["tare"] | 0.0f;
      v.push_back(f);
    }
    std::stable_sort(v.begin(), v.end(), [](const Fiche &x, const Fiche &y) {
      if ((x.id == bobineActive) != (y.id == bobineActive)) return x.id == bobineActive;
      return x.nom < y.nom;
    });
    return v;
  }
  std::string zero() override { return faireZero().c_str(); }
  std::string etalonner(float g) override { return faireEtalonnage(g).c_str(); }
  std::string choisir(int id) override {
    if (trouver(id).isNull()) return "Bobine introuvable";
    bobinePosee = id;
    dejaPesee = false;
    luLe = millis();
    return "";
  }
  std::string associer(int id) override {
    JsonObject b = trouver(id);
    if (b.isNull() || !uidInconnu.length()) return "Présente à nouveau l'étiquette";
    associerUid(b, uidInconnu);
    return sauverBobines() ? "" : "Enregistrement impossible";
  }
  std::string creerNeuve(const char *matiere, const char *couleurNom, uint32_t couleur) override {
    if (!capteurOk || !cfg.etalonnee) return "Étalonne d'abord la balance";
    if (!pesee.stable()) return "Attends que le poids se stabilise";
    float tare = roundf(pesee.poids() - 1000);
    if (tare < 0 || tare > 600) return "Il faut une bobine neuve de 1 kg";
    if (liste().size() >= MAX_BOBINES) return "60 bobines au maximum";
    JsonObject b = liste().add<JsonObject>();
    int id = prochainId++;
    char hex[8];
    snprintf(hex, sizeof hex, "#%06x", (unsigned)couleur);
    b["id"] = id;
    b["marque"] = "";
    b["matiere"] = matiere;
    b["couleurNom"] = couleurNom;
    b["couleur"] = hex;
    b["tare"] = tare;
    b["net"] = 1000;
    b["seuil"] = 150;
    b["restant"] = 1000;
    b["pesee"] = 0;
    b["tags"].to<JsonArray>();
    if (uidInconnu.length()) associerUid(b, uidInconnu);
    if (!sauverBobines()) return "Enregistrement impossible";
    publierBobine(b);
    return choisir(id);
  }
  void ignorerEtiquette() override {
    uidIgnore = uidInconnu;
    uidIgnoreLe = millis();
    uidInconnu = "";
  }
  void retournerEcran() override {
    cfg.ecranInverse = !cfg.ecranInverse;
    orienterEcran();
    sauverConfig();
  }
  void reglerTactile() override { calibrerTactile(); }
};

ActionsEcran actions;
Interface interfaceTactile(ecran, actions);

void boucleEcran() {
  static uint32_t dernier = 0, appuiLe = 0;
  static bool appuye = false;
  uint32_t ms = millis();
  int32_t x, y;
  bool contact = ecran.getTouch(&x, &y) > 0;
  // Une action par appui, avec un temps mort contre les rebonds du tactile résistif.
  if (contact && !appuye && ms - appuiLe > 200) {
    appuye = true;
    appuiLe = ms;
    interfaceTactile.toucher(x, y, ms);
    dernier = 0;
  } else if (contact) {
    appuiLe = ms;
  } else if (ms - appuiLe > 60) {
    appuye = false;
  }
  if (dernier && ms - dernier < 200) return;
  dernier = ms;
  Etat e;
  e.poids = pesee.poids();
  e.capteur = capteurOk;
  e.nfc = nfcOk;
  e.etalonnee = cfg.etalonnee;
  e.stable = pesee.stable();
  e.vide = pesee.plateauVide();
  e.pesee = dejaPesee;
  e.wifi = WiFi.status() == WL_CONNECTED;
  e.mqtt = mqtt.connected();
  e.mqttRegle = cfg.mqttHote.length() > 0;
  e.posee = bobinePosee;
  e.active = bobineActive;
  if (uidInconnu.length() && ms - uidInconnuLe < 60000) e.inconnue = uidInconnu.c_str();
  if (messageLe && ms - messageLe < 3000) e.message = message.c_str();
  if (e.wifi) e.ip = WiFi.localIP().toString().c_str();
  e.code = cfg.code.c_str();
  interfaceTactile.rafraichir(e, ms);
}

// ---------------------------------------------------------------- Site web
void repondre(int code, const JsonDocument &d) {
  String s;
  serializeJson(d, s);
  web.sendHeader("Cache-Control", "no-store");
  web.send(code, "application/json", s);
}

void erreur(int code, const char *texte) {
  JsonDocument d;
  d["erreur"] = texte;
  repondre(code, d);
}

void ok() {
  JsonDocument d;
  d["ok"] = true;
  repondre(200, d);
}

// Un autre site ouvert dans le navigateur ne peut pas ajouter cet en-tête :
// il ne peut donc pas modifier la balance à ton insu.
bool requeteSure() {
  if (web.header("X-Balance") == "1") return true;
  erreur(403, "Requête refusée");
  return false;
}

bool lireCorps(JsonDocument &d) {
  if (!requeteSure()) return false;
  if (web.arg("plain").length() > 4000 || deserializeJson(d, web.arg("plain")) ||
      !d.is<JsonObject>()) {
    erreur(400, "Données illisibles");
    return false;
  }
  return true;
}

String court(JsonVariantConst v, size_t n) {
  String s = v | "";
  s.trim();
  if (s.length() > n) {
    while (n && (s[n] & 0xC0) == 0x80) n--;  // ne coupe pas un caractère accentué
    s = s.substring(0, n);
  }
  return s;
}

void apiEtat() {
  JsonDocument d;
  d["poids"] = capteurOk && cfg.etalonnee ? roundf(pesee.poids() * 10) / 10 : 0;
  d["stable"] = pesee.stable();
  d["capteur"] = capteurOk;
  d["nfc"] = nfcOk;
  d["etalonnee"] = cfg.etalonnee;
  d["posee"] = bobinePosee;
  d["active"] = bobineActive;
  d["pesee"] = dejaPesee;
  d["inconnue"] = uidInconnuLe && millis() - uidInconnuLe < 60000 ? uidInconnu : String("");
  d["mqtt"] = mqtt.connected();
  d["mqttRegle"] = cfg.mqttHote.length() > 0;
  d["message"] = messageLe && millis() - messageLe < 4000 ? message : String("");
  d["wifi"] = WiFi.RSSI();
  d["version"] = VERSION;
  repondre(200, d);
}

void apiEnregistrer() {
  JsonDocument d;
  if (!lireCorps(d)) return;
  int id = d["id"] | 0;
  float tare = d["tare"] | -1.0f;
  float net = d["net"] | 1000.0f;
  float seuil = d["seuil"] | 150.0f;
  if (!(tare >= 0 && tare <= 2000) || !(net > 0 && net <= 5000) || !(seuil >= 0 && seuil <= 5000))
    return erreur(400, "Vérifie les poids saisis");
  String couleur = court(d["couleur"], 7);
  if (!couleurValide(couleur.c_str())) return erreur(400, "Couleur non valide");
  if (!court(d["matiere"], 20).length()) return erreur(400, "Indique la matière");
  String uid = court(d["uid"], 14);
  if (uid.length() && !uidValide(uid.c_str())) return erreur(400, "Étiquette non valide");
  JsonObject b = trouver(id);
  bool nouvelle = b.isNull();
  if (nouvelle) {
    if (id) return erreur(404, "Bobine introuvable");
    if (liste().size() >= MAX_BOBINES) return erreur(400, "60 bobines au maximum");
    b = liste().add<JsonObject>();
    b["id"] = prochainId++;
    b["restant"] = net;
    b["pesee"] = 0;
    b["tags"].to<JsonArray>();
  }
  float ancienneTare = b["tare"] | tare;
  b["marque"] = court(d["marque"], 30);
  b["matiere"] = court(d["matiere"], 20);
  b["couleurNom"] = court(d["couleurNom"], 24);
  b["couleur"] = couleur;
  b["tare"] = tare;
  b["net"] = net;
  b["seuil"] = seuil;
  // Corriger le poids à vide corrige aussi la dernière pesée.
  if (!nouvelle && (b["pesee"] | 0LL) != 0)
    b["restant"] = max(0.0f, (b["restant"] | 0.0f) + ancienneTare - tare);
  if (uid.length()) {
    JsonObject autre = trouverUid(uid);
    if (autre.isNull()) b["tags"].add(uid);
    if (uid == uidInconnu) uidInconnu = "";
  }
  if (!sauverBobines()) return erreur(500, "Enregistrement impossible");
  publierBobine(b);
  JsonDocument r;
  r["id"] = b["id"];
  repondre(200, r);
}

void apiAssocier() {
  JsonDocument d;
  if (!lireCorps(d)) return;
  JsonObject b = trouver(d["id"] | 0);
  String uid = court(d["uid"], 14);
  if (b.isNull()) return erreur(404, "Bobine introuvable");
  if (!uidValide(uid.c_str())) return erreur(400, "Étiquette non valide");
  associerUid(b, uid);
  sauverBobines();
  ok();
}

void apiSupprimer() {
  JsonDocument d;
  if (!lireCorps(d)) return;
  int id = d["id"] | 0;
  JsonArray l = liste();
  for (size_t i = 0; i < l.size(); i++) {
    if (l[i]["id"].as<int>() != id) continue;
    l.remove(i);
    if (bobineActive == id) bobineActive = 0;
    if (bobinePosee == id) bobinePosee = 0;
    sauverBobines();
    if (mqtt.connected()) {
      mqtt.publish(("homeassistant/sensor/" + idAppareil + "/bobine_" + id + "/config").c_str(), "", true);
      mqtt.publish((base() + "/bobine/" + id).c_str(), "", true);
      publierActive();
    }
    return ok();
  }
  erreur(404, "Bobine introuvable");
}

void resultat(const String &err, const char *bravo) {
  if (err.length()) return erreur(409, err.c_str());
  dire(bravo);
  ok();
}

void apiZero() {
  if (requeteSure()) resultat(faireZero(), "Zéro fait");
}

void apiEtalonner() {
  JsonDocument d;
  if (lireCorps(d)) resultat(faireEtalonnage(d["poids"] | 0.0f), "Étalonnage fait");
}

void apiDeduire() {
  JsonDocument d;
  if (!lireCorps(d)) return;
  if (!deduire(d["id"] | 0, d["grammes"] | 0.0f)) return erreur(400, "Bobine ou quantité non valide");
  ok();
}

void envoyerHisto(int id, bool csv) {
  web.sendHeader("Cache-Control", "no-store");
  if (csv) web.sendHeader("Content-Disposition", "attachment; filename=historique_bobines.csv");
  web.setContentLength(CONTENT_LENGTH_UNKNOWN);
  web.send(200, "text/csv; charset=utf-8", csv ? "date_unix,bobine,restant_g,source\n" : "");
  String bloc;
  for (const char *chemin : {F_HISTO_ANCIEN, F_HISTO}) {
    if (!LittleFS.exists(chemin)) continue;
    File f = LittleFS.open(chemin, "r");
    while (f && f.available()) {
      String l = f.readStringUntil('\n');
      int v = l.indexOf(',');
      if (v < 0 || (id && l.substring(v + 1).toInt() != id)) continue;
      bloc += l + "\n";
      if (bloc.length() > 1000) {
        web.sendContent(bloc);
        bloc = "";
      }
    }
    f.close();
  }
  if (bloc.length()) web.sendContent(bloc);
  web.sendContent("");
}

void apiLireConfig() {
  JsonDocument d;
  d["mqttHote"] = cfg.mqttHote;
  d["mqttPort"] = cfg.mqttPort;
  d["mqttUser"] = cfg.mqttUser;
  d["mqttPassRegle"] = cfg.mqttPass.length() > 0;  // le mot de passe ne ressort jamais
  d["sujet"] = base() + "/deduire";
  repondre(200, d);
}

void apiConfig() {
  JsonDocument d;
  if (!lireCorps(d)) return;
  int port = d["mqttPort"] | 1883;
  if (port < 1 || port > 65535) return erreur(400, "Port non valide");
  String hote = court(d["mqttHote"], 60);
  // Un nouveau serveur ne reçoit jamais l'ancien mot de passe.
  if (hote != cfg.mqttHote) cfg.mqttPass = "";
  cfg.mqttHote = hote;
  cfg.mqttPort = port;
  cfg.mqttUser = court(d["mqttUser"], 60);
  String passe = d["mqttPass"] | "";
  if (passe.length() && passe.length() <= 100) cfg.mqttPass = passe;
  if (!sauverConfig()) return erreur(500, "Enregistrement impossible");
  mqtt.disconnect();
  ok();
}

bool majAutorisee() {
  return web.header("X-Balance") == "1" && web.authenticate("admin", cfg.code.c_str());
}

void majFin() {
  if (!majAutorisee()) return erreur(401, "Code incorrect");
  if (!majOk) return erreur(500, "Fichier refusé, l'ancien programme est conservé");
  ok();
  redemarrer = true;
}

void majMorceau() {
  static bool actif = false;
  HTTPUpload &u = web.upload();
  if (u.status == UPLOAD_FILE_START) {
    majOk = false;
    actif = majAutorisee() && Update.begin(UPDATE_SIZE_UNKNOWN);
    if (actif) texteSimple("Mise à jour", "Ne débranche pas la balance");
  } else if (u.status == UPLOAD_FILE_WRITE && actif) {
    if (Update.write(u.buf, u.currentSize) != u.currentSize) {
      Update.abort();
      actif = false;
    }
  } else if (u.status == UPLOAD_FILE_END && actif) {
    majOk = Update.end(true);
    actif = false;
  } else if (u.status == UPLOAD_FILE_ABORTED && actif) {
    Update.abort();
    actif = false;
  }
}

void demarrerSite() {
  static const char *entetes[] = {"X-Balance"};
  web.collectHeaders(entetes, 1);
  web.on("/", HTTP_GET, [] {
    web.sendHeader("Cache-Control", "no-cache");
    web.send_P(200, "text/html; charset=utf-8", PAGE);
  });
  web.on("/api/etat", HTTP_GET, apiEtat);
  web.on("/api/bobines", HTTP_GET, [] { repondre(200, bobines); });
  web.on("/api/bobines", HTTP_POST, apiEnregistrer);
  web.on("/api/associer", HTTP_POST, apiAssocier);
  web.on("/api/supprimer", HTTP_POST, apiSupprimer);
  web.on("/api/zero", HTTP_POST, apiZero);
  web.on("/api/etalonner", HTTP_POST, apiEtalonner);
  web.on("/api/deduire", HTTP_POST, apiDeduire);
  web.on("/api/histo", HTTP_GET, [] { envoyerHisto(web.arg("id").toInt(), false); });
  web.on("/api/export.csv", HTTP_GET, [] { envoyerHisto(0, true); });
  web.on("/api/config", HTTP_GET, apiLireConfig);
  web.on("/api/config", HTTP_POST, apiConfig);
  web.on("/api/maj", HTTP_POST, majFin, majMorceau);
  web.onNotFound([] { erreur(404, "Page introuvable"); });
  web.begin();
}

// ---------------------------------------------------------------- Démarrage
void setup() {
  Serial.begin(115200);
  Carte::couperInutile();
  Wire.begin(PIN_SDA, PIN_SCL);
  if (!LittleFS.begin(true)) Serial.println("Stockage indisponible");
  charger();
  ecran.init();
  orienterEcran();
  ecran.setBrightness(200);
  texteSimple("Balance à filament", "Démarrage...");
  bool regle = false;
  for (uint16_t v : cfg.tactile) regle |= v != 0;
  if (regle) ecran.setTouchCalibrate(cfg.tactile);
  else calibrerTactile();

  char id[24];
  snprintf(id, sizeof id, "balance_%06llx", (unsigned long long)(ESP.getEfuseMac() >> 24) & 0xFFFFFF);
  idAppareil = id;

  hx.begin(PIN_HX_DT, PIN_HX_SCK);
  nfc.begin();
  nfcOk = nfc.getFirmwareVersion() != 0;
  if (nfcOk) nfc.SAMConfig();
  Serial.println(nfcOk ? "Lecteur NFC : OK" : "Lecteur NFC : absent (interrupteurs en mode I2C ?)");

  texteSimple("Balance à filament", "Connexion au Wi-Fi...");
  Serial.printf("Code de la balance : %s\n", cfg.code.c_str());

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(NOM_RESEAU);
  WiFiManager wm;
  wm.setConnectTimeout(20);
  wm.setConfigPortalTimeout(300);
  wm.setAPCallback([](WiFiManager *) {
    // QR code : le téléphone rejoint directement le Wi-Fi de la balance.
    String qr = "WIFI:T:WPA;S:Balance-Filament;P:" + cfg.code + ";;";
    ecran.fillScreen(TFT_BLACK);
    ecran.fillRect(16, 40, 240, 240, TFT_WHITE);
    ecran.qrcode(qr.c_str(), 28, 52, 216, 3);
    ecran.setTextDatum(lgfx::top_left);
    ecran.setTextColor(TFT_WHITE, TFT_BLACK);
    ecran.setFont(&G18);
    ecran.drawString("1. Scanne le code", 272, 50);
    ecran.setFont(&P14);
    ecran.drawString("ou Wi-Fi Balance-Filament", 272, 82);
    ecran.drawString("Code :", 272, 108);
    ecran.setFont(&G18);
    ecran.drawString(cfg.code.c_str(), 272, 130);
    ecran.drawString("2. Ouvre", 272, 186);
    ecran.setFont(&G14);
    ecran.drawString("http://192.168.4.1", 272, 218);
  });
  if (!wm.autoConnect("Balance-Filament", cfg.code.c_str())) ESP.restart();
  WiFi.setAutoReconnect(true);

  configTzTime(FUSEAU, "fr.pool.ntp.org", "pool.ntp.org");
  if (MDNS.begin(NOM_RESEAU)) MDNS.addService("http", "tcp", 80);
  tcp.setConnectionTimeout(1500);
  mqtt.setBufferSize(1024);
  mqtt.setSocketTimeout(3);
  mqtt.setCallback(surMqtt);
  demarrerSite();
  interfaceTactile.demarrer();
  dire("Prêt");
  Serial.printf("Site : http://%s.local ou http://%s\n", NOM_RESEAU, WiFi.localIP().toString().c_str());
}

void loop() {
  web.handleClient();
  bouclePesee();
  boucleNfc();
  boucleMqtt();
  boucleEcran();
  if (redemarrer) {
    delay(800);
    ESP.restart();
  }
  delay(2);
}
