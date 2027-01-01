// Interface de l'écran tactile 480 x 320. Aucun accès au matériel ici :
// le même code s'exécute sur l'ESP32 et dans le simulateur sur ordinateur.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string>
#include <vector>

#include "polices.h"

struct Fiche {
  int id = 0;
  std::string nom, marque;
  uint32_t couleur = 0x808080;
  float restant = 0, net = 1000, seuil = 0, tare = 0;
};

struct Etat {
  float poids = 0;
  bool capteur = false, nfc = false, etalonnee = false, stable = false, vide = true;
  bool pesee = false, wifi = false, mqtt = false, mqttRegle = false;
  int posee = 0, active = 0;
  std::string inconnue, message, ip, code;
};

// Ce que l'écran demande au reste du programme. Un texte renvoyé est une erreur à afficher.
struct Actions {
  virtual std::vector<Fiche> bobines() = 0;
  virtual std::string zero() = 0;
  virtual std::string etalonner(float grammes) = 0;
  virtual std::string choisir(int id) = 0;
  virtual std::string associer(int id) = 0;
  virtual std::string creerNeuve(const char *matiere, const char *couleurNom, uint32_t couleur) = 0;
  virtual void ignorerEtiquette() = 0;
  virtual void retournerEcran() = 0;
  virtual void reglerTactile() = 0;
  virtual ~Actions() {}
};

class Interface {
 public:
  Interface(lgfx::LovyanGFX &ecran, Actions &actions) : e(ecran), a(actions), chiffres(&ecran) {}

  void demarrer() {
    chiffres.setColorDepth(16);
    chiffres.createSprite(L_CHIFFRES, H_CHIFFRES);
    aller(ACCUEIL);
  }

  void redessiner() { cle.clear(); }

  void rafraichir(const Etat &etat, uint32_t ms) {
    s = etat;
    maintenant = ms;
    if (avis.size() && ms - avisLe > 3000) avis.clear();
    // Sans action pendant 2 minutes, retour à l'accueil.
    if (page != ACCUEIL && ms - touche > 120000) aller(ACCUEIL);
    std::string k = cleDePage();
    if (k != cle) {
      cle = k;
      dessiner();
    }
    if (page == ACCUEIL) dessinerPoids(174, 96, CARTE);
    if (page == NEUVE) dessinerPoids(100, 128, FOND);
    if (page == ETALONNAGE && ms - poidsLe > 400) {
      poidsLe = ms;
      std::string t = s.stable ? "Poids stable" : "Stabilisation...";
      texte(t, 150, 272, 2, &P14, s.stable ? OK : DOUX, FOND, 200);
    }
  }

  void toucher(int x, int y, uint32_t ms) {
    touche = maintenant = ms;
    for (const Zone &z : zones)
      if (x >= z.x && x < z.x + z.l && y >= z.y && y < z.y + z.h) {
        int action = z.action, valeur = z.valeur;
        agir(action, valeur);
        return;
      }
  }

 private:
  enum Page { ACCUEIL, LISTE, FICHE, MATIERE, COULEUR, NEUVE, REGLAGES, ETALONNAGE, TELEPHONE };
  enum Action { ALLER, PAGE_PLUS, OUVRIR, CHOISIR, CREER_MAT, CREER_COUL, CREER_FIN, ZERO, REF, ETALONNER,
                ASSOCIER, IGNORER, RETOURNER, TACTILE };
  struct Zone { int x, y, l, h, action, valeur; };
  struct Teinte { const char *nom; uint32_t rvb; };

  static constexpr uint32_t FOND = 0x14171Au, CARTE = 0x1E2327u, TRAIT = 0x3A434Au, TEXTE = 0xF1F3F4u,
                            DOUX = 0xA5AFB7u, ACCENT = 0xFF9D4Du, OK = 0x6FCF97u, BAS = 0xFF7A6Bu, SOMBRE = 0x1C1206u;
  static constexpr int L_CHIFFRES = 280, H_CHIFFRES = 66, PAR_PAGE = 4;

  static const char *const *matieres() {
    static const char *const m[6] = {"PLA", "PLA+", "PETG", "ABS", "ASA", "TPU"};
    return m;
  }
  static const Teinte *teintes() {
    static const Teinte t[12] = {{"noir", 0x202224u}, {"gris", 0x8B9096u}, {"blanc", 0xF4F4F2u}, {"ivoire", 0xE9E2CFu},
                                 {"rouge", 0xD23B33u}, {"orange", 0xF28C28u}, {"jaune", 0xF2CC2Fu}, {"vert", 0x3F9E55u},
                                 {"bleu", 0x2F6FD0u}, {"violet", 0x7D4FB3u}, {"rose", 0xE77FA8u}, {"marron", 0x7A5236u}};
    return t;
  }

  lgfx::LovyanGFX &e;
  Actions &a;
  lgfx::LGFX_Sprite chiffres;
  Etat s;
  Page page = ACCUEIL;
  std::vector<Zone> zones;
  std::vector<Fiche> fiches;
  std::string cle, avis, dernierPoids;
  bool avisErreur = false, associe = false;
  int feuille = 0, choisie = 0, matiere = 0, couleur = 0, reference = 1000;
  uint32_t maintenant = 0, touche = 0, avisLe = 0, poidsLe = 0;

  // ------------------------------------------------------------ Actions
  void aller(Page p) {
    page = p;
    if (p == LISTE || p == ACCUEIL) feuille = 0;
    cle.clear();
  }

  void dire(const std::string &t, bool erreur) {
    avis = t;
    avisErreur = erreur;
    avisLe = maintenant;
  }

  bool reussi(const std::string &err, const char *bravo) {
    dire(err.size() ? err : std::string(bravo), !err.empty());
    return err.empty();
  }

  void agir(int action, int v) {
    switch (action) {
      case ALLER:
        if (v == LISTE) associe = false;
        aller((Page)v);
        break;
      case PAGE_PLUS: feuille += v; break;
      case OUVRIR:
        if (associe) {
          if (reussi(a.associer(v), "Étiquette associée")) aller(ACCUEIL);
        } else {
          choisie = v;
          aller(FICHE);
        }
        break;
      case CHOISIR:
        if (reussi(a.choisir(v), "Pose la bobine sur le plateau")) aller(ACCUEIL);
        break;
      case ASSOCIER:
        aller(LISTE);
        associe = true;
        break;
      case IGNORER: a.ignorerEtiquette(); break;
      case CREER_MAT: matiere = v; aller(COULEUR); break;
      case CREER_COUL: couleur = v; aller(NEUVE); break;
      case CREER_FIN:
        if (reussi(a.creerNeuve(matieres()[matiere], teintes()[couleur].nom, teintes()[couleur].rvb), "Bobine créée"))
          aller(ACCUEIL);
        break;
      case ZERO: reussi(a.zero(), "Zéro fait"); break;
      case REF:
        reference += v;
        reference = reference < 50 ? 50 : reference > 5000 ? 5000 : reference;
        break;
      case ETALONNER:
        if (reussi(a.etalonner(reference), "Balance étalonnée")) aller(ACCUEIL);
        break;
      case RETOURNER: a.retournerEcran(); cle.clear(); break;
      case TACTILE: a.reglerTactile(); cle.clear(); break;
    }
  }

  // ------------------------------------------------------------ Dessin
  static uint32_t c(uint32_t rvb) { return lgfx::color888(rvb >> 16, rvb >> 8, rvb); }

  // alignement : 0 gauche, 1 droite, 2 centre. y est le haut du texte. Coupe ce qui dépasse.
  void texte(std::string t, int x, int y, int alignement, const lgfx::IFont *p, uint32_t coul, uint32_t fond, int lMax) {
    e.setFont(p);
    if (e.textWidth(t.c_str()) > lMax) {
      while (t.size() && e.textWidth((t + "...").c_str()) > lMax) {
        while (t.size() && ((uint8_t)t.back() & 0xC0) == 0x80) t.pop_back();
        if (t.size()) t.pop_back();
      }
      t += "...";
    }
    e.setTextColor(c(coul), c(fond));
    e.setTextDatum(alignement == 0 ? lgfx::top_left : alignement == 1 ? lgfx::top_right : lgfx::top_center);
    e.setTextPadding(lMax);
    e.drawString(t.c_str(), x, y);
    e.setTextPadding(0);
  }

  void bouton(const char *t, int x, int y, int l, int h, int action, int valeur, bool fort = false) {
    uint32_t f = fort ? ACCENT : CARTE;
    e.fillRoundRect(x, y, l, h, 10, c(f));
    if (!fort) e.drawRoundRect(x, y, l, h, 10, c(TRAIT));
    texte(t, x + l / 2, y + h / 2 - 9, 2, &G14, fort ? SOMBRE : TEXTE, f, l - 12);
    zones.push_back({x, y, l, h, action, valeur});
  }

  void entete(const std::string &titre, int retour) {
    int x = 14;
    if (retour >= 0) {
      bouton("Retour", 8, 5, 96, 40, ALLER, retour);
      x = 118;
    }
    if (avis.size()) texte(avis, x, 15, 0, &G14, avisErreur ? BAS : OK, FOND, 466 - x);
    else texte(titre, x, 15, 0, &G14, TEXTE, FOND, (page == ACCUEIL ? 300 : 466) - x);
  }

  void pastille(int x, int y, int r, uint32_t coul) {
    e.fillSmoothCircle(x, y, r, c(coul));
    e.drawCircle(x, y, r, c(0x6B757Du));
  }

  const Fiche *fiche(int id) {
    for (const Fiche &f : fiches)
      if (f.id == id) return &f;
    return nullptr;
  }

  std::string cleDePage() {
    std::string k = std::to_string(page) + "|" + avis + "|";
    if (page == ACCUEIL) {
      k += std::to_string(s.posee) + "|" + s.inconnue + "|" + s.ip + "|" + s.message + "|";
      for (bool b : {s.capteur, s.nfc, s.etalonnee, s.vide, s.pesee, s.wifi, s.mqtt, s.mqttRegle}) k += b ? '1' : '0';
      const Fiche *f = fiche(s.posee);
      if (f && !s.vide) k += std::to_string((int)(partRestante(*f) * 50));
    }
    if (page == LISTE) k += std::to_string(feuille);
    if (page == ETALONNAGE) k += std::to_string(reference);
    if (page == TELEPHONE) k += s.ip;
    return k;
  }

  float partRestante(const Fiche &f) {
    float r = s.vide ? f.restant : s.poids - f.tare;
    return f.net > 0 ? fminf(1, fmaxf(0, r / f.net)) : 0;
  }

  void dessinerPoids(int x, int y, uint32_t fond) {
    bool valable = s.capteur && s.etalonnee;
    const Fiche *f = page == ACCUEIL ? fiche(s.posee) : nullptr;
    float g = s.poids;
    if (f) g = s.vide ? f->restant : fmaxf(0, s.poids - f->tare);
    long n = lroundf(g);
    if (labs(n) < 2) n = 0;
    std::string t = valable ? std::to_string(n) : "--";
    std::string k = t + "/" + std::to_string(page);
    if (k == dernierPoids) return;
    dernierPoids = k;
    chiffres.fillScreen(c(fond));
    chiffres.setTextDatum(lgfx::top_left);
    chiffres.setTextColor(c(TEXTE), c(fond));
    chiffres.setFont(&CHIFFRES);
    int l = chiffres.drawString(t.c_str(), 0, 2);
    chiffres.setFont(&G24);
    chiffres.setTextColor(c(DOUX), c(fond));
    chiffres.drawString("g", l + 8, 30);
    chiffres.pushSprite(x, y);
  }

  void dessiner() {
    zones.clear();
    dernierPoids.clear();
    fiches = a.bobines();
    e.startWrite();
    e.fillScreen(c(FOND));
    switch (page) {
      case ACCUEIL: accueil(); break;
      case LISTE: liste(); break;
      case FICHE: detail(); break;
      case MATIERE: pageMatiere(); break;
      case COULEUR: pageCouleur(); break;
      case NEUVE: pageNeuve(); break;
      case REGLAGES: reglages(); break;
      case ETALONNAGE: etalonnage(); break;
      case TELEPHONE: telephone(); break;
    }
    e.endWrite();
  }

  void accueil() {
    const Fiche *f = fiche(s.posee);
    entete("Balance à filament", -1);
    if (avis.empty()) {
      texte(s.wifi ? "Wi-Fi" : "Hors ligne", s.mqttRegle ? 404 : 466, 15, 1, &P14, s.wifi ? OK : BAS, FOND, 90);
      if (s.mqttRegle) texte("HA", 466, 15, 1, &P14, s.mqtt ? OK : BAS, FOND, 40);
    }
    e.fillRoundRect(12, 50, 456, 172, 14, c(CARTE));
    float part = f ? partRestante(*f) : 0;
    e.fillArc(92, 136, 62, 44, 0, 360, c(TRAIT));
    if (part > 0.005f) e.fillArc(92, 136, 62, 44, 270, 270 + 360 * part, c(f->couleur));
    e.drawCircle(92, 136, 63, c(0x6B757Du));
    if (f) texte(std::to_string((int)lroundf(part * 100)) + "%", 92, 128, 2, &G14, TEXTE, CARTE, 60);

    std::string nom = !s.capteur ? "Capteur non détecté" : !s.etalonnee ? "Balance à étalonner"
                      : f ? f->nom : s.inconnue.size() ? "Nouvelle étiquette" : s.vide ? "Pose une bobine" : "Bobine non reconnue";
    texte(nom, 174, 66, 0, &G18, TEXTE, CARTE, 284);
    bool bas = f && part * f->net < f->seuil;
    std::string d;
    uint32_t cd = DOUX;
    if (!s.capteur) d = "Vérifie les fils du HX711";
    else if (!s.etalonnee) d = "Ouvre les réglages";
    else if (s.message.size()) d = s.message;
    else if (f && s.vide) d = "Pose-la sur le plateau";
    else if (bas) { d = "Stock bas"; cd = BAS; }
    else if (f) d = s.pesee ? "restants, enregistré" : "Stabilisation...";
    else if (s.inconnue.size()) d = s.inconnue;
    else if (!s.vide) d = "Choisis-la dans la liste";
    else if (!s.nfc) d = "Lecteur NFC non détecté";
    else d = s.ip;
    texte(d, 174, 182, 0, &P14, cd, CARTE, 284);

    if (s.inconnue.size()) {
      bouton("Nouvelle bobine", 12, 236, 178, 72, ALLER, MATIERE, true);
      bouton("Associer", 200, 236, 129, 72, ASSOCIER, 0);
      bouton("Ignorer", 339, 236, 129, 72, IGNORER, 0);
    } else {
      bouton("Mes bobines", 12, 236, 178, 72, ALLER, LISTE, true);
      bouton("Zéro", 200, 236, 129, 72, ZERO, 0);
      bouton("Réglages", 339, 236, 129, 72, ALLER, REGLAGES);
    }
  }

  void liste() {
    entete(associe ? "À quelle bobine ?" : "Mes bobines", ACCUEIL);
    int pages = ((int)fiches.size() + PAR_PAGE - 1) / PAR_PAGE;
    if (pages < 1) pages = 1;
    feuille = feuille < 0 ? 0 : feuille >= pages ? pages - 1 : feuille;
    if (fiches.empty()) texte("Aucune bobine enregistrée", 240, 140, 2, &P14, DOUX, FOND, 440);
    for (int i = 0; i < PAR_PAGE; i++) {
      size_t n = feuille * PAR_PAGE + i;
      if (n >= fiches.size()) break;
      const Fiche &f = fiches[n];
      int y = 54 + i * 52;
      e.fillRoundRect(12, y, 456, 48, 10, c(CARTE));
      if (f.id == s.active) e.drawRoundRect(12, y, 456, 48, 10, c(ACCENT));
      pastille(38, y + 24, 14, f.couleur);
      texte(f.nom, 64, y + 7, 0, &G14, TEXTE, CARTE, 270);
      texte(f.marque.size() ? f.marque : std::string("Sans marque"), 64, y + 27, 0, &P12, DOUX, CARTE, 270);
      texte(std::to_string(lroundf(f.restant)) + " g", 456, y + 13, 1, &G18, f.restant < f.seuil ? BAS : TEXTE, CARTE, 110);
      zones.push_back({12, y, 456, 48, OUVRIR, f.id});
    }
    if (feuille > 0) bouton("Précédent", 12, 266, 140, 46, PAGE_PLUS, -1);
    texte(std::to_string(feuille + 1) + " / " + std::to_string(pages), 240, 281, 2, &P14, DOUX, FOND, 80);
    if (feuille < pages - 1) bouton("Suivant", 328, 266, 140, 46, PAGE_PLUS, 1);
  }

  void detail() {
    const Fiche *f = fiche(choisie);
    entete(f ? f->nom : std::string("Bobine supprimée"), LISTE);
    if (!f) return;
    pastille(62, 110, 38, f->couleur);
    texte(std::to_string(lroundf(f->restant)) + " g restants", 120, 78, 0, &G24, f->restant < f->seuil ? BAS : TEXTE, FOND, 346);
    texte(f->marque.size() ? f->marque : std::string("Sans marque"), 120, 118, 0, &P14, DOUX, FOND, 346);
    float p = f->net > 0 ? fminf(1, fmaxf(0, f->restant / f->net)) : 0;
    e.fillRoundRect(24, 168, 432, 16, 8, c(TRAIT));
    if (p > 0.04f) e.fillRoundRect(24, 168, (int)(432 * p), 16, 8, c(f->couleur));
    e.drawRoundRect(24, 168, 432, 16, 8, c(0x6B757Du));
    texte("Pour modifier la fiche, ouvre le site.", 240, 200, 2, &P14, DOUX, FOND, 440);
    bouton("Peser cette bobine", 12, 236, 456, 72, CHOISIR, f->id, true);
  }

  void pageMatiere() {
    entete("Matière de la bobine", ACCUEIL);
    for (int i = 0; i < 6; i++) bouton(matieres()[i], 12 + i % 3 * 156, 62 + i / 3 * 122, 144, 108, CREER_MAT, i);
  }

  void pageCouleur() {
    entete(std::string(matieres()[matiere]) + " : couleur la plus proche", MATIERE);
    for (int i = 0; i < 12; i++) {
      int x = 12 + i % 4 * 116, y = 54 + i / 4 * 88;
      e.fillRoundRect(x, y, 108, 80, 10, c(CARTE));
      pastille(x + 54, y + 30, 19, teintes()[i].rvb);
      texte(teintes()[i].nom, x + 54, y + 56, 2, &P12, TEXTE, CARTE, 100);
      zones.push_back({x, y, 108, 80, CREER_COUL, i});
    }
  }

  void pageNeuve() {
    entete(std::string(matieres()[matiere]) + " " + teintes()[couleur].nom, COULEUR);
    texte("Pose la bobine neuve sur le plateau", 240, 66, 2, &G18, TEXTE, FOND, 460);
    texte("Avec 1 kg de filament, j'en déduis le poids à vide.", 240, 96, 2, &P14, DOUX, FOND, 460);
    texte("Bobine entamée : crée-la depuis le site.", 240, 206, 2, &P14, DOUX, FOND, 460);
    bouton("Enregistrer", 12, 236, 456, 72, CREER_FIN, 0, true);
  }

  void reglages() {
    entete("Réglages", ACCUEIL);
    bouton("Étalonner la balance", 12, 62, 224, 100, ALLER, ETALONNAGE);
    bouton("Ouvrir le site", 244, 62, 224, 100, ALLER, TELEPHONE);
    bouton("Retourner l'écran", 12, 172, 224, 100, RETOURNER, 0);
    bouton("Régler le tactile", 244, 172, 224, 100, TACTILE, 0);
    texte(s.ip.size() ? "http://balance.local  ou  http://" + s.ip : std::string("Non connectée au Wi-Fi"), 240, 290, 2, &P14, DOUX, FOND, 460);
  }

  void etalonnage() {
    entete("Étalonner", REGLAGES);
    texte("1. Plateau vide :", 14, 68, 0, &P14, TEXTE, FOND, 290);
    bouton("Faire le zéro", 310, 54, 158, 46, ZERO, 0);
    texte("2. Pose un objet et indique son poids exact :", 14, 116, 0, &P14, TEXTE, FOND, 452);
    texte(std::to_string(reference) + " g", 240, 146, 2, &G24, ACCENT, FOND, 160);
    static const int pas[6] = {-100, -10, -1, 1, 10, 100};
    static const char *const nom[6] = {"-100", "-10", "-1", "+1", "+10", "+100"};
    for (int i = 0; i < 6; i++) bouton(nom[i], 12 + i * 77, 186, 71, 54, REF, pas[i]);
    bouton("Étalonner", 310, 254, 158, 54, ETALONNER, 0, true);
    poidsLe = 0;
  }

  void telephone() {
    entete("Ouvrir le site", REGLAGES);
    if (s.ip.empty()) {
      texte("Non connectée au Wi-Fi", 240, 150, 2, &P14, DOUX, FOND, 440);
      return;
    }
    e.fillRoundRect(16, 62, 240, 240, 10, c(0xFFFFFFu));
    e.qrcode(("http://" + s.ip).c_str(), 28, 74, 216, 3);
    texte("Scanne avec", 272, 74, 0, &P14, TEXTE, FOND, 200);
    texte("ton téléphone", 272, 96, 0, &P14, TEXTE, FOND, 200);
    texte(s.ip, 272, 132, 0, &G14, ACCENT, FOND, 200);
    texte("Code de mise à jour", 272, 220, 0, &P12, DOUX, FOND, 200);
    texte(s.code, 272, 240, 0, &G18, TEXTE, FOND, 200);
  }
};
