// Calculs sans matériel : testables sur un ordinateur.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

// Filtre les mesures du HX711 (environ 10 par seconde) et dit quand le poids est stable.
class Pesee {
 public:
  void ajouter(float g, uint32_t) {
    v_[pos_] = g;
    pos_ = (pos_ + 1) % N;
    if (n_ < N) n_++;
  }
  void vider() { n_ = pos_ = 0; }

  // Moyenne sans la plus petite ni la plus grande valeur : un parasite isolé est ignoré.
  float poids() const {
    if (!n_) return 0;
    float s = 0, mn = v_[0], mx = v_[0];
    for (int i = 0; i < n_; i++) {
      s += v_[i];
      mn = fminf(mn, v_[i]);
      mx = fmaxf(mx, v_[i]);
    }
    return n_ < 3 ? s / n_ : (s - mn - mx) / (n_ - 2);
  }

  bool stable() const {
    if (n_ < N) return false;
    // Écart toléré sans compter les deux valeurs extrêmes.
    int iMin = 0, iMax = 0;
    for (int i = 1; i < n_; i++) {
      if (v_[i] < v_[iMin]) iMin = i;
      if (v_[i] > v_[iMax]) iMax = i;
    }
    float mn = 1e9f, mx = -1e9f;
    for (int i = 0; i < n_; i++) {
      if (i == iMin || i == iMax) continue;
      mn = fminf(mn, v_[i]);
      mx = fmaxf(mx, v_[i]);
    }
    return mx - mn < 3.0f || iMin == iMax;
  }

  bool plateauVide() const { return poids() < 20.0f; }

 private:
  static constexpr int N = 16;  // environ 1,6 seconde
  float v_[N] = {};
  int n_ = 0, pos_ = 0;
};

inline bool hexa(char c) {
  return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
}

inline bool uidValide(const char *s) {
  size_t n = strlen(s);
  if (n != 8 && n != 14) return false;
  for (size_t i = 0; i < n; i++)
    if (!hexa(s[i])) return false;
  return true;
}

inline bool couleurValide(const char *s) {
  if (strlen(s) != 7 || s[0] != '#') return false;
  for (int i = 1; i < 7; i++)
    if (!hexa(s[i])) return false;
  return true;
}
