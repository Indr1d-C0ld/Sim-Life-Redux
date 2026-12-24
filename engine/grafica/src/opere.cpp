// Opere dei villaggi, campi, muri e simboli: disegnati con poche forme e molta trama.
#include <cmath>
#include <cstring>

#include "gra/figure.hpp"

namespace gra {
using eco::Opera;
namespace {
void rett(Figura& f, int x, int y, int w, int h, Px c) { for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) f.metti(x + i, y + j, c); }
// parete di graticcio: intonaco chiaro a sinistra, travi, ombra sotto la gronda
void parete(Figura& f, int x, int y, int w, int h, Rampa r, float base, int seme, bool travi = true) {
  for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) { float l = base - .22f * float(i) / float(w) + (grana(x + i, (y + j) / 2, seme) - .5f) * .16f; if (j < 3) l -= .22f - .05f * float(j); if (j > h - 3) l -= .10f; f.metti(x + i, y + j, r.f(std::clamp(l, .02f, .98f))); }
  if (travi) for (int k = 0; k <= 3; ++k) { const int tx = x + k * (w - 1) / 3; for (int j = 0; j < h; ++j) f.metti(tx, y + j, LEGNO[3 - (k > 1)]); }
  if (travi) for (int i = 0; i < w; ++i) f.metti(x + i, y + h - 1, LEGNO[1]);
}
void sassi(Figura& f, int x, int y, int w, int h, float base, int seme) {
  for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) { const int riga = j / 3, sf = (riga & 1) * 2, col = (i + sf) / 5; const bool giunto = j % 3 == 2 || (i + sf) % 5 == 4; const float l = base - .20f * float(i) / float(w) + (grana(col, riga, seme) - .5f) * .30f; f.metti(x + i, y + j, ROCCIA.f(std::clamp(giunto ? l - .30f : l, .03f, .97f))); }
}
// falda: file di paglia (o tegole) che sporgono dal muro, bordo sfrangiato
void falda(Figura& f, float cx, int y, float w0, float w1, int h, Rampa r, int seme, int fila = 4, float base = .62f, bool curva = false) {
  for (int j = 0; j < h; ++j) {
    const float t = float(j) / float(h - 1), w = w0 + (w1 - w0) * (curva ? std::sqrt(t) : t);
    for (int x = int(cx - w); x <= int(cx + w); ++x) {
      const float u = (float(x) - cx) / (w + .01f), g = grana(x, (j + int(3 * u * u)) / fila, seme); const int jj = j + int(3 * u * u * (curva ? 1 : 0));
      float l = base - .26f * u - .06f * t + (g - .5f) * .26f; const int q = jj % fila; if (q == fila - 1) l -= .22f; else if (q == 0) l += .08f;
      if (j == h - 1 && grana(x, 1, seme) < .35f) continue;
      f.metti(x, y + j, r.f(std::clamp(l, .02f, .98f)));
    }
  }
}
void porta(Figura& f, int x, int y, int w, int h, Px tenda) { rett(f, x, y, w, h, LEGNO[0]); rett(f, x, y, w, 2, tenda); f.metti(x + w - 1, y + 2, tenda); f.metti(x, y + 2, tenda); rett(f, x - 1, y, 1, h, LEGNO[5]); rett(f, x + w, y, 1, h, LEGNO[2]); rett(f, x - 1, y - 1, w + 2, 1, LEGNO[5]); }
void finestra(Figura& f, int x, int y) { rett(f, x - 1, y - 1, 5, 5, LEGNO[2]); rett(f, x, y, 3, 3, LUCE[0]); f.metti(x + 1, y + 1, LUCE[1]); f.metti(x + 1, y, LUCE[2]); }
void vessillo(Figura& f, int x, int y, int tinta) { for (int j = 0; j < 14; ++j) f.metti(x, y + j, LEGNO[4]); const Px c = Px(STEMMI.inizio + tinta), s = OMBRA[5][c]; for (int j = 0; j < 7; ++j) for (int i = 1; i < 6 - (j > 4 ? j - 4 : 0); ++i) f.metti(x + i, y + 1 + j, i > 3 || j == 6 ? s : c); f.metti(x + 2, y + 3, CREMA[5]); f.metti(x + 3, y + 4, CREMA[5]); }

Figura rovina(const Figura& o, int seme) {      // il tetto se ne va, i muri restano a denti, l'erba entra
  Figura f = o;
  for (int x = 0; x < f.w; ++x) { const int resta = 5 + int(onde(float(x) / 4, float(seme), 3) * float(f.h) * .30f); for (int y = 0; y < f.h; ++y) { Px& c = f.at(x, y); if (!c) continue; if (y < f.py - resta) c = VUOTO; else if (grana(x, y, seme) < .16f) c = FOGLIA[4 + int(grana(x, y, 4) * 4)]; else if (c >= LUCE.inizio && c < LUCE.inizio + 3) c = NERO; else c = OMBRA[3][c]; } }
  for (int k = 0; k < 9; ++k) { const int x = int(grana(k, seme, 5) * float(f.w - 4)) + 1, y = f.py - 1 + int(grana(k, seme, 6) * 3) - 1; rett(f, x, y, 3, 2, ROCCIA[4 + k % 4]); f.metti(x, y - 1, FOGLIA[6]); }
  return f;
}
Figura costruita(Opera o, int v, int tinta, int k) {
  switch (o) {
    case Opera::Casa: {
      if (v % 4 == 1) {                            // capanna tonda
        Figura f(34, 36, 17, 32); for (int j = 0; j < 12; ++j) for (int x = -11; x <= 11; ++x) { const float u = float(x) / 11.5f; const int giu = int(2.5f * std::sqrt(1 - u * u)); float l = .74f - .34f * u + (grana(x, j / 2, v) - .5f) * .14f - (j < 3 ? .2f : 0); if ((x + 20) % 5 == 0) l -= .22f; f.metti(17 + x, 19 + j + giu, CREMA.f(std::clamp(l, .02f, .95f))); }
        falda(f, 17, 3, 1.5f, 15.5f, 20, PAGLIA, v * 7 + 1, 4, .64f, true); rett(f, 15, 1, 4, 4, LEGNO[4]); f.metti(16, 0, LEGNO[5]); porta(f, 15, 24, 5, 9, Px(STEMMI.inizio + tinta)); finestra(f, 23, 24); f.contorno(NERO); return f; }
      if (v % 4 == 2) {                            // tana col tumulo d'erba
        Figura f(36, 32, 18, 28); for (int y = 0; y < 26; ++y) for (int x = -17; x <= 17; ++x) { const float u = float(x) / 17, w = float(26 - y) / 25; if (u * u + w * w * 1.02f > 1) continue; const float nz = std::sqrt(std::max(0.f, 1 - u * u - w * w * .9f)); f.metti(18 + x, 3 + y, PRATO.f(std::clamp(.42f - .34f * u + .30f * w * .8f + .12f * nz + (grana(x, y / 2, 3) - .5f) * .24f, .03f, .97f))); }
        for (int y = 0; y < 13; ++y) for (int x = -7; x <= 7; ++x) { const float d = std::hypot(float(x), float(y) - 7.f); if (d < 7.4f && y < 13) f.metti(18 + x, 16 + y, d > 5.6f ? LEGNO[5 - (x > 0)] : d > 5 ? LEGNO[1] : LEGNO[2 + ((x + 9) % 4 == 0 ? 1 : 0)]); }
        f.metti(21, 23, LUCE[1]); finestra(f, 27, 19); rett(f, 8, 3, 3, 7, ROCCIA[4]); rett(f, 8, 2, 3, 1, ROCCIA[7]); for (int i = 0; i < 6; ++i) f.metti(6 + i * 5, 8 + (i * 7) % 9, FIORI[i % 2 ? 3 : 1]); rett(f, 11, 15, 14, 2, Px(STEMMI.inizio + tinta)); f.contorno(NERO); return f; }
      const bool camino = v % 4 == 3; Figura f(38, 40, 19, 36);          // casa di graticcio, col camino se la variante lo vuole
      parete(f, 6, 21, 26, 14, CREMA, .86f, v); falda(f, 19, 5, 11.f, 17.f, 19, camino ? COTTO : PAGLIA, v * 7 + 2, camino ? 3 : 4, camino ? .60f : .64f); rett(f, 8, 4, 22, 2, camino ? COTTO[6] : PAGLIA[7]); rett(f, 8, 4, 22, 1, camino ? COTTO[3] : PAGLIA[4]);
      if (camino) { sassi(f, 25, 1, 5, 10, .7f, 4); rett(f, 24, 0, 7, 2, ROCCIA[7]); }
      porta(f, 12, 26, 5, 9, Px(STEMMI.inizio + tinta)); finestra(f, 23, 26); rett(f, 22, 30, 5, 1, LEGNO[4]); f.metti(22, 29, FIORI[5]); f.metti(24, 29, FIORI[3]); f.metti(26, 29, FIORI[9]); f.contorno(NERO); return f; }
    case Opera::Granaio: { Figura f(30, 40, 15, 36); for (const int x : {6, 13, 21}) { rett(f, x, 28, 2, 8, LEGNO[3]); f.metti(x, 28, LEGNO[5]); rett(f, x - 1, 28, 4, 1, ROCCIA[7]); } parete(f, 5, 15, 20, 13, LEGNO, .72f, 9, false); for (int j = 0; j < 13; j += 3) rett(f, 5, 15 + j, 20, 1, LEGNO[2]); falda(f, 15, 2, 3.f, 14.f, 15, PAGLIA, 11, 4, .66f); rett(f, 12, 19, 6, 9, LEGNO[1]); rett(f, 12, 23, 6, 5, PAGLIA[5]); rett(f, 13, 22, 4, 1, PAGLIA[7]); for (int j = 0; j < 8; ++j) { f.metti(10 + 9, 28 + j, LEGNO[5]); f.metti(12 + 9 - 5, 28 + j, LEGNO[4]); if (j % 2) rett(f, 16, 28 + j, 4, 1, LEGNO[5]); } vessillo(f, 24, 6, tinta); f.contorno(NERO); return f; }
    case Opera::Pozzo: { Figura f(26, 30, 13, 26); for (int y = -3; y <= 3; ++y) for (int x = -8; x <= 8; ++x) if (x * x / 64.f + y * y / 10.f <= 1) f.metti(13 + x, 17 + y, x * x / 36.f + y * y / 5.f <= 1 ? (y < 0 ? NERO : ACQUA[6 + ((x + y) & 1)]) : ROCCIA[8]); for (int x = -8; x <= 8; ++x) { const int g = int(3 * std::sqrt(1 - x * x / 66.f)); for (int j = 0; j < 7; ++j) f.metti(13 + x, 17 + g + j, ROCCIA.f(std::clamp(.66f - .03f * float(x) - (j % 3 == 2 ? .22f : 0) + (grana((x + (j / 3) * 2) / 4, j / 3, 6) - .5f) * .2f, .05f, .95f))); } rett(f, 4, 6, 2, 13, LEGNO[4]); rett(f, 20, 6, 2, 13, LEGNO[2]); falda(f, 13, 1, 3, 11.f, 7, PAGLIA, 5, 3); rett(f, 6, 9, 14, 1, LEGNO[5]); for (int j = 0; j < 5; ++j) f.metti(13, 10 + j, CREMA[2]); rett(f, 11, 14, 5, 3, LEGNO[4]); f.contorno(NERO); return f; }
    case Opera::Arnia: { Figura f(18, 20, 9, 17); for (int y = 0; y < 13; ++y) { const int w = int(6.4f * std::sqrt(1 - std::pow(float(13 - y) / 13.6f, 2.f))) + 1; for (int x = -w; x <= w; ++x) f.metti(9 + x, 2 + y, PAGLIA.f(std::clamp(.66f - .045f * float(x) - (y % 3 == 2 ? .24f : 0) + (grana(x, y, 2) - .5f) * .1f, .05f, .97f))); } rett(f, 8, 11, 3, 3, NERO); rett(f, 2, 15, 15, 2, LEGNO[4]); f.contorno(NERO); return f; }
    case Opera::Officina: { Figura f(40, 36, 20, 32); parete(f, 6, 16, 28, 14, LEGNO, .55f, 3, false); rett(f, 9, 19, 14, 12, LEGNO[0]); sassi(f, 10, 23, 7, 8, .55f, 2); rett(f, 12, 25, 3, 4, FUOCO[2]); rett(f, 13, 26, 1, 2, FUOCO[5]); rett(f, 18, 27, 5, 2, ROCCIA[7]); rett(f, 19, 29, 3, 2, ROCCIA[3]); falda(f, 20, 4, 13, 18.f, 14, COTTO, 21, 3, .58f); sassi(f, 9, 0, 6, 8, .62f, 8); for (int j = 0; j < 9; ++j) { f.metti(27, 21 + j, LEGNO[6]); f.metti(30, 20 + j, LEGNO[6]); } rett(f, 25, 20, 4, 2, ROCCIA[8]); rett(f, 29, 19, 3, 3, ROCCIA[6]); vessillo(f, 34, 8, tinta); f.contorno(NERO); return f; }
    case Opera::Menhir: { Figura f(20, 34, 10, 30); for (int y = 0; y < 28; ++y) { const float w = 5.4f + 1.4f * std::sin(float(y) * .11f) - (y < 4 ? float(4 - y) * 1.1f : 0); for (int x = int(-w); x <= int(w); ++x) f.metti(10 + x + (y < 10), 2 + y, ROCCIA.f(std::clamp(.70f - .075f * float(x) + (grana(x / 2, y / 3, 4) - .5f) * .22f, .05f, .97f))); } for (int a = 0; a < 40; ++a) { const float t = float(a) * .34f, rr = .4f + float(a) * .082f; f.metti(10 + int(std::lround(rr * std::cos(t))), 13 + int(std::lround(rr * std::sin(t))), Px(STEMMI.inizio + tinta)); } for (int x = 3; x < 17; x += 2) f.metti(x, 29, FOGLIA[6]); rett(f, 4, 24, 4, 3, FOGLIA[4]); f.contorno(NERO); return f; }
    case Opera::Mercato: { Figura f(48, 36, 24, 32); const Px c = Px(STEMMI.inizio + tinta), s = OMBRA[4][c]; rett(f, 5, 12, 2, 20, LEGNO[4]); rett(f, 41, 12, 2, 20, LEGNO[2]); rett(f, 7, 21, 34, 9, LEGNO[3]); rett(f, 7, 21, 34, 2, LEGNO[6]); for (int x = 9; x < 40; x += 6) f.metti(x, 26, LEGNO[1]), f.metti(x + 1, 26, LEGNO[1]); static const Px M_[6] = {FIORI[5], FIORI[3], FOGLIA[7], COTTO[6], PAGLIA[6], FIORI[7]}; for (int k2 = 0; k2 < 10; ++k2) { rett(f, 9 + k2 * 3, 19 - (k2 % 3 == 0), 3, 2 + (k2 % 3 == 0), M_[(k2 + v) % 6]); f.metti(9 + k2 * 3, 19 - (k2 % 3 == 0), CREMA[5]); } for (int j = 0; j < 13; ++j) { const int w = 17 + j / 2; for (int x = -w; x <= w; ++x) { const bool st = ((x + 60) / 5) & 1; if (j == 12 && ((x + 60) % 5 == 0 || (x + 60) % 5 == 4)) continue; Px q = st ? c : CREMA[5]; if (j > 9 || x > w - 4) q = st ? s : CREMA[3]; f.metti(24 + x, 2 + j, q); } } rett(f, 7, 1, 34, 1, LEGNO[5]); f.contorno(NERO); return f; }
    case Opera::Archivio: { Figura f(42, 44, 21, 40); sassi(f, 5, 19, 32, 19, .78f, 12); for (const int x : {7, 14, 25, 32}) { rett(f, x, 19, 3, 19, ROCCIA[8]); rett(f, x, 19, 1, 19, ROCCIA[9]); rett(f, x + 2, 19, 1, 19, ROCCIA[5]); rett(f, x - 1, 19, 5, 1, ROCCIA[9]); } porta(f, 19, 27, 5, 11, Px(STEMMI.inizio + tinta)); falda(f, 21, 4, 2.f, 19.f, 15, COTTO, 31, 3, .60f); rett(f, 3, 18, 36, 2, ROCCIA[7]); rett(f, 18, 10, 7, 6, CREMA[4]); rett(f, 21, 10, 1, 6, CREMA[1]); for (int j = 0; j < 3; ++j) { rett(f, 19, 11 + j * 2, 2, 1, CREMA[0]); rett(f, 22, 11 + j * 2, 2, 1, CREMA[0]); } rett(f, 2, 38, 38, 2, ROCCIA[6]); finestra(f, 10, 26); finestra(f, 29, 26); f.contorno(NERO); return f; }
    case Opera::Mulino: { Figura f(56, 62, 28, 58); for (int y = 0; y < 34; ++y) { const float w = 8.f + float(y) * .13f; for (int x = int(-w); x <= int(w); ++x) { const float l = .80f - .036f * float(x) + (grana((x + (y / 3 % 2) * 2) / 4, y / 3, 6) - .5f) * .18f - (y % 3 == 2 ? .16f : 0); f.metti(28 + x, 23 + y, CREMA.f(std::clamp(l, .03f, .97f))); } } falda(f, 28, 9, 1.f, 11.f, 15, COTTO, 41, 3, .58f, true); porta(f, 26, 47, 5, 10, Px(STEMMI.inizio + tinta)); finestra(f, 27, 33);
      const float a0 = float(k % 8) * .19635f; for (int b = 0; b < 4; ++b) { const float a = a0 + float(b) * 1.5708f, c = std::cos(a), s = std::sin(a); for (int r = 2; r < 24; ++r) { f.metti(28 + int(std::lround(c * float(r))), 24 + int(std::lround(s * float(r))), LEGNO[5]); if (r > 6) for (int w = 1; w < 6; ++w) { const int x = 28 + int(std::lround(c * float(r) - s * float(w))), y = 24 + int(std::lround(s * float(r) + c * float(w))); f.metti(x, y, r % 5 == 0 || w == 5 ? LEGNO[4] : CREMA[w < 3 ? 5 : 4]); } } } rett(f, 27, 23, 3, 3, LEGNO[2]); f.contorno(NERO); return f; }
    case Opera::Tomba: { Figura f(16, 18, 8, 15); for (int y = 0; y < 5; ++y) for (int x = -6 + (4 - y) / 2; x <= 6 - (4 - y) / 2; ++x) f.metti(8 + x, 10 + y, TERRA.f(std::clamp(.62f - .05f * float(x) + (grana(x, y, 3) - .5f) * .2f, .05f, .95f))); for (int y = 0; y < 9; ++y) for (int x = -3 + (y == 0); x <= 3 - (y == 0); ++x) f.metti(8 + x, 2 + y, ROCCIA.f(std::clamp(.78f - .09f * float(x) + (grana(x, y, 5) - .5f) * .1f, .05f, .97f))); rett(f, 6, 4, 4, 1, ROCCIA[3]); rett(f, 7, 6, 3, 1, ROCCIA[3]); f.metti(3, 11, FIORI[5]); f.metti(12, 12, FIORI[3]); f.metti(4, 13, FOGLIA[6]); f.contorno(NERO); return f; }
    default: return Figura(4, 4, 2, 2);
  }
}
Figura da_testo(const char* s, bool contorno_ = true) {                          // lettere → colori, righe separate da '/'
  int w = 0, h = 1, x = 0; for (const char* p = s; *p; ++p) { if (*p == '/') { ++h; x = 0; } else w = std::max(w, ++x); }
  Figura f(w + 2, h + 2, (w + 2) / 2, (h + 2) / 2); x = 0; int y = 0;
  for (const char* p = s; *p; ++p) { if (*p == '/') { ++y; x = 0; continue; } Px c = VUOTO;
    switch (*p) { case 'w': c = UI_BIANCO; break; case 'W': c = UI_TESTO; break; case 's': c = UI_TENUE; break; case 'S': c = UI_BORDO2; break; case 'k': c = NERO; break; case 'g': c = UI_VERDE; break; case 'G': c = UI_VERDE2; break; case 'd': c = BOSCO[5]; break; case 'b': c = UI_BLU; break; case 'B': c = UI_BLU2; break; case 'r': c = UI_ROSSO; break; case 'R': c = UI_ROSSO2; break; case 'y': c = UI_ORO; break; case 'Y': c = UI_ORO2; break; case 'o': c = UI_ARANCIO; break; case 'n': c = LEGNO[4]; break; case 'N': c = LEGNO[6]; break; case 'p': c = UI_VIOLA; break; case 'c': c = UI_CIANO; break; case 'P': c = UI_ROSA; break; default: break; }
    f.metti(x + 1, y + 1, c); ++x; }
  if (contorno_) f.contorno(NERO); return f;
}
}  // namespace

const Figura& opera(Opera o, int variante, int tinta, bool rudere, int fotogramma) {
  static std::unordered_map<int, Figura> memoria; const int k = o == Opera::Mulino && !rudere ? fotogramma % 8 : 0, chiave = int(o) | (variante % 4) << 4 | (tinta % 12) << 6 | int(rudere) << 10 | k << 11;
  auto it = memoria.find(chiave); if (it == memoria.end()) { Figura f = costruita(o, variante % 4, tinta % 12, k); it = memoria.emplace(chiave, rudere ? rovina(f, variante * 13 + int(o)) : std::move(f)).first; }
  return it->second;
}
Figura campo_coltivato(float crescita, int resa, bool neve, int v, int giorno) {
  Figura f(26, 34, 1, 9);                        // solchi; le spighe alte superano il bordo della cella
  for (int y = 0; y < 24; ++y) for (int x = 0; x < 24; ++x) { const int s = y % 6; float l = s == 0 ? .30f : s == 1 ? .42f : s < 4 ? .62f : .50f; l += (grana(x, y, v) - .5f) * .16f; Px c = TERRA.f(l); if (neve && s > 1 && grana(x, y, 9) > .3f) c = NEVE.f(l + .3f); if ((x == 0 || x == 23) && grana(y, x, v) < .5f) c = PRATO[5]; f.metti(x + 1, y + 9, c); }
  if (neve || crescita < .03f) return f;
  const int alto = 1 + int(crescita * (5.f + float(resa) / 64)); const bool maturo = crescita > .72f || giorno % eco::GIORNI_ANNO > 62;
  for (int r = 0; r < 4; ++r) for (int x = 1; x < 23; x += 2) {
    const int px = x + 1 + int(grana(x, r, v) * 2), py = 9 + r * 6 + 3; const int a = std::max(1, alto - int(grana(x, r, v + 1) * 2)); const Rampa q = maturo ? PAGLIA : FOGLIA;
    for (int j = 0; j < a; ++j) f.metti(px, py - j, q[maturo ? 3 + j / 2 : 4 + j / 2]);
    if (a > 2) f.metti(px + 1, py - a / 2, q[5]);
    if (crescita > .55f) { f.metti(px, py - a, q[7]); f.metti(px, py - a - 1, maturo ? PAGLIA[7] : FOGLIA[8]); if (resa > 150) { f.metti(px - 1, py - a, q[6]); f.metti(px + 1, py - a, q[5]); } }
  }
  return f;
}
const Figura& muro(int vicini, int v) {
  static std::unordered_map<int, Figura> memoria; const int k = vicini | (v % 3) << 4; auto it = memoria.find(k); if (it != memoria.end()) return it->second;
  Figura f(28, 36, 2, 10); auto blocco = [&](int x, int y, int w, int h) { for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) f.metti(x + 2 + i, y + j, ROCCIA.f(std::clamp(.78f + (grana((x + i) / 4, (y + j) / 3, v) - .5f) * .3f, .05f, .97f))); for (int j = 0; j < 9; ++j) for (int i = 0; i < w; ++i) { const int r = j / 3, sf = (r & 1) * 3; const bool gi = j % 3 == 2 || (x + i + sf) % 6 == 5; f.metti(x + 2 + i, y + h + j, ROCCIA.f(std::clamp(.46f - .012f * float(i) + (grana((x + i + sf) / 6, r, v + 3) - .5f) * .26f - (gi ? .24f : 0), .03f, .95f))); } };
  if (vicini & 4) blocco(8, 0, 8, 14); if (vicini & 8) blocco(8, 10, 8, 16); if (vicini & 2) blocco(0, 9, 10, 7); if (vicini & 1) blocco(14, 9, 10, 7); blocco(7, 8, 10, 9);
  f.contorno(NERO); return memoria.emplace(k, std::move(f)).first->second;
}
const Figura& diga() {
  static const Figura F = [] { Figura f(32, 22, 16, 15); for (int k = 0; k < 30; ++k) { const float x = 2 + grana(k, 1, 7) * 20, y = 5 + grana(k, 2, 7) * 10, a = (grana(k, 3, 7) - .5f) * .7f; const int l = 7 + int(grana(k, 4, 7) * 7); for (int i = 0; i < l; ++i) { const int xx = int(x + float(i) * std::cos(a)), yy = int(y + float(i) * std::sin(a)); f.metti(xx, yy, LEGNO[4 + k % 3]); f.metti(xx, yy + 1, LEGNO[1 + k % 2]); } if (k % 4 == 0) f.metti(int(x), int(y), CREMA[4]); } for (int k = 0; k < 10; ++k) f.metti(3 + k * 3 - k % 2, 16 + k % 2, FOGLIA[4]); f.contorno(NERO); return f; }(); return F;
}
const Figura& fiamma(int k) {
  static std::unordered_map<int, Figura> M; k %= 6; auto it = M.find(k); if (it != M.end()) return it->second;
  Figura f(24, 30, 12, 26); for (int y = 0; y < 26; ++y) for (int x = 0; x < 24; ++x) { const float h = float(25 - y) / 25, u = (float(x) - 11.5f) / 11, s = onde(float(x) / 4 + float(k) * .37f, float(y) / 5 + float(k) * 1.3f, 81); const float v = 1.15f - h * 1.25f - u * u * (1 + h) + (s - .5f) * 1.1f; if (v > .32f) f.metti(x, y + 1, FUOCO.f(std::clamp((v - .25f) * 1.05f, 0.f, .99f))); }
  return M.emplace(k, std::move(f)).first->second;
}
const Figura& ossa() { static const Figura F = da_testo("....ww....../w..wWWw..w../.wwwwwwwww.w/..w.w.w.w.w./..W.W.W.W.../"); return F; }
const Figura& nido() { static const Figura F = da_testo("...NN.../..NyyN../.NyNNyN./NyNkkNyN/NNykkyNN/.nNNNNn./"); return F; }
const Figura& carretto(int tinta, int k) {
  static std::unordered_map<int, Figura> M; const int c = tinta % 12 * 2 + (k & 1); auto it = M.find(c); if (it != M.end()) return it->second;
  Figura f(24, 20, 12, 17); const Px t = Px(STEMMI.inizio + tinta % 12); for (int y = 0; y < 8; ++y) { const int w = int(8.4f * std::sqrt(1 - std::pow(float(8 - y) / 8.6f, 2.f))) + 1; for (int x = -w; x <= w; ++x) f.metti(11 + x, 1 + y, (x + 20) % 5 == 0 ? OMBRA[5][t] : x > w - 3 ? OMBRA[3][t] : x < -2 && y < 5 ? CREMA[5] : t); } rett(f, 2, 9, 18, 4, LEGNO[4]); rett(f, 2, 9, 18, 1, LEGNO[6]); rett(f, 20, 11, 4, 1, LEGNO[3]);
  for (const int x : {6, 16}) for (int j = -3; j <= 3; ++j) for (int i = -3; i <= 3; ++i) { const int d = i * i + j * j; if (d <= 10) f.metti(x + i, 14 + j, d > 5 ? LEGNO[2] : ((k & 1) ? (i == 0 || j == 0) : (i == j || i == -j)) ? LEGNO[6] : LEGNO[1]); } f.contorno(NERO); return M.emplace(c, std::move(f)).first->second;
}
const Figura& bombo(int k) { static const Figura F[2] = {da_testo("w.w./yky./.yk./", false), da_testo("..../yky./wykw/", false)}; return F[k & 1]; }
const Figura& arvicola(int k) { static const Figura F[2] = {da_testo("..nn./.nNNn/nnnnk/", false), da_testo(".nn.../nNNnn./n.nnk./", false)}; return F[k & 1]; }
const Figura& segno(eco::Segno s) {
  static const Figura F[18] = {
    da_testo(".ooo.../oooooWW/oooooW./.ooo.W./......W"),                         // fame
    da_testo("..www../.wsssw./.wsssw./.wsssw./wwwwwww"),                         // vecchiaia
    da_testo("r.....r/.r...r./..r.r../...r.../..r.r../.r...r./r.....r"),         // predato
    da_testo(".GGGGG./GkGGGkG/GGGGGGG/GGkkkGG/.GGGGG."),                         // malattia
    da_testo("..www../.wwwww./.wBwww./wwwwPww/.wwwww./..www.."),                 // nascita
    da_testo(".RR.RR./RwRRRRR/RRRRRRR/.RRRRR./..RRR../...R..."),                 // amore
    da_testo("..YYY../.YwYYY./.YYYYY./..YYY../..sss../...s..."),                 // idea
    da_testo("wwwwwww/wsswssw/wwwwwww/wsswssw/wwwwwww"),                         // lezione
    da_testo("..YY.../.YyyY../.YyyYBB/..YYBbb/....Bbb/.....BB"),                 // scambio
    da_testo("s.....s/ss...ss/.ss.ss./..sss../.nn.nn./n.....n"),                 // lite
    da_testo("..r.r../...r.../YYYrYYY/YYYrYYY/yyyryyy/yyyryyy"),                 // dono
    da_testo(".wwwww./wwwwwww/wkwkwkw/wwwwwww/.wwwww./..w..../"),                // parola
    da_testo("..Y.Y../.Y.Y.Y./.yYyYy./..yyy../.ooooo./..yyy.."),                 // raccolto
    da_testo("..r...r./.rRr.rRr/rR.RrR.R/r...r.../"),                         // trillo
    da_testo("..BBB.../.B...B../B..b..B./..b.b.../...w..../"),                 // fischio
    da_testo("G.G..G.G/G.G..G.G/G.G..G.G/......../.d....d./"),                 // battito
    da_testo("ppppppp/pkkpkkp/ppppppp/.pwwwp./..ppp.."),                      // inganno
    da_testo("..ccc../..ccc../ccccccc/ccccccc/..ccc../..ccc.."),              // soccorso
  };
  return F[std::clamp(int(s), 0, 17)];
}
const Figura& icona(std::string_view n) {
  static const std::unordered_map<std::string_view, Figura> M = {
    {"osserva", da_testo("...sss...../..sBBBs..../.sBwBBBs.../.sBBBBBs.../.sBBBBBs.../..sBBBs..../...sssNN.../.......NN../........NN./.........N.")},
    {"atlante", da_testo("....w....../...wWw...w./..wWWWw.wWw/.sWWWWWWWWW/GGGGGGGGGGG/gGgGgGgGgGg/BBBBBBBBBBB/bbBBbbBBbbB/.bbbbbbbbb.")},
    {"erbario", da_testo(".wwwwwwwww./.w...G...w./.w..GGG..w./.w.GGgGG.w./.w.GgGgG.w./.w..GgG..w./.w...d...w./.w...d...w./.wwwwwwwww.")},
    {"voci", da_testo(".wwwwwww.../wwwwwwwww../wkkwkkwkw../wwwwwwwww../.wwwwwww.../..ww..BBBB./..w..BBBBBB/.....BkBkBB/......BBBB./........B..")},
    {"enciclopedia", da_testo("..www.www../.wssswsssw./wwwwwkwwwww/wsswwkwwssw/wwwwwkwwwww/wsswwkwwssw/wwwwwkwwwww/nNNNNkNNNNn/.nnnn.nnnn.")},
    {"museo", da_testo(".....Y...../...YYYYY.../.YYYYYYYYY./YYYYYYYYYYY/.w.w.w.w.w./.w.w.w.w.w./.w.w.w.w.w./.w.w.w.w.w./wwwwwwwwwww/sssssssssss")},
    {"istituto", da_testo(".........ww/.......wwW./......wwW../.....wWW.../....wWW..../...wWs...../...Ws....../..k......../.k..BBBB.../...BBBBBB../...bBBBBb..")},
    {"penna", da_testo("........oo./.......oYo./......YYo../.....YYo.../....YYo..../...YYo...../..wYo....../..kw......./")},
    {"stella", da_testo(".....Y...../.....Y...../....YYY..../YYYYYYYYYYY/.YYYYYYYYY./..YYYYYYY../..YYYYYYY../.YYYY.YYYY./.YY.....YY.")},
    {"bombo", da_testo("...ww.ww.../..wBwwBw.../...wwwww.../..YkYkYkY../.YYkYkYkYY./.YYkYkYkYk./..YkYkYkY../...k..k....")},
    {"osso", da_testo(".ww......../wwww......./wwwww....../.ww.ww...../.....ww..../......ww.ww/.......wwww/.......wwww/........ww.")},
    {"semina", da_testo("....GGG..../..GGgGGG.../.GGgggGGg../.GggGggggg./..ggggggg../...gdNdg.../.....N...../.....N...../....NNN....")},
    {"fiori", da_testo("...P.P...../..PPYPP..../...PPP...B./...gP..BBYB/....g...BB./.y.gg...g../yyy.g..gg../.y..gg.g.../.gg..ggg.../..ggggg....")},
    {"acqua", da_testo(".....B...../....BBB..../....BwB..../...BwBBB.../..BBwBBBB../..BBBBBbB../..BBBBbbB../...BBbbB.../....BBB....")},
    {"alza", da_testo(".....W...../....WWW..../...W.W.W.../.....W...../.....W...../....N.N..../...NNNnN.../..NNNnnnn../.NNNNnnnnn.")},
    {"abbassa", da_testo(".....W...../.....W...../...W.W.W.../....WWW..../.....W...../NN.......NN/NNn.....nNN/NNnn...nnNN/NNnnnnnnnNN")},
    {"pioggia", da_testo("...www...../..wwwwwww../.wwwwwwwww./.sssssssss./..B...B..B./.B...B..B../...B...B.../..B...B....")},
    {"fuoco", da_testo(".....R...../....RR.R.../...RoRRR.../..RooooRR../..RoYYooR../.RooYwYoR../.RoYwwYoR../..RoYYoR.../...nnNNn...")},
    {"libera", da_testo("..NN.NN..../..NP.NP..../..NN.NN..../..NNNNN..../..NkNNkN.../..NNPNNN.../...NNNNNN../...NNNNNNw./...NN.NNN..")},
    {"rimuovi", da_testo("r.......r../rr.....rr../.rr...rr.../..rr.rr..../...rrr...../..rr.rr..../.rr...rr.../rr.....rr../r.......r..")},
    {"contagio", da_testo("....G...../.G.GGG.G../..GGgGG.../.GGGGGGG../GGgGGGgGG./.GGGGGGG../..GGgGG.../.G.GGG.G../....G.....")},
    {"concime", da_testo("...nnnn..../....nn...../..NNNNNN.../.NNNGGNNN../.NNGgGGNN../.NNNggNNN../.NNNNNNNN../..NNNNNN...")},
    {"muro", da_testo("ssssWssss./sssSsssSs./SSSSSSSSS./sSsssSsss./sSsssSsss./SSSSSSSSS./sssSsssSs./sssSsssSs.")},
    {"taglia", da_testo("..ssWW...../.sssWWW..../.sss.NN..../..s..NN..../.....NN..../.....NN..../.....NN..../.....NN..../.....nn....")},
    {"mondo", da_testo("...BBgg.../.BBGGggB../.BGGGgBB../BBBGgBBBB./BBBBgGGBB./.BBBGGGB../.BBBBGgB../...BBBB...")},
    {"popolazioni", da_testo("W........./W......R../W.....RR../W..G.R..../W.G.G...BB/WG..RGBB../W.BR..G.../W......GG./WWWWWWWWWW")},
    {"genoma", da_testo("R.....B./.R...B../..RwB.../...B..../..BwR.../.B...R../B.www.R./.B...R../..BwR...")},
    {"societa", da_testo("....R...../...RRR..../..RRRRR.../.RRRRRRR../..WWWWW.../..WnnWW.../..WnnWW...")},
    {"laboratorio", da_testo("..wwwww../...w.w.../...w.w.../..w...w../..w...w../.wcccccw./.wcwcccw./wcccccccw/.wwwwwww.")},
    {"cronaca", da_testo(".wwwwwww./.wsssssw./.wwwwwww./.wssssww./.wwwwwww./.wsssssw./.wwwwwww./.wwwwwwww")},
    {"scoperte", da_testo("....Y..../....Y..../...YYY.../YYYYYYYYY/.YYYYYYY./..YYYYY../..YY.YY../.YY...YY.")},
    {"specie", da_testo("n........W/nN.....WW./.NN...WW../..Nn.WW.../...nWW..../..WWnN..../.WW..Nn.../kk....nN../k......nN.")},
    {"nuovo", da_testo("...YYY.../..Y...Y../.Y..G..Y./.Y..G..Y./.YGGGGGY./.Y..G..Y./.Y..G..Y./..Y...Y../...YYY...")},
    {"leggi", da_testo("....W..../.WWWWWWW./.W..W..W./WWW.W.WWW/WWW.W.WWW/.W..W..W./....W..../...WWW...")},
    {"aiuto", da_testo("..BBBB.../.BB..BB../.....BB../....BB.../...BB..../...BB..../........./...BB....")},
    {"agenda", da_testo("..k...k..../RRRRRRRRR../RrRrRrRrR../WWWWWWWWW../WsWsWYYYW../WWWWYwkwY../WsWsYwkkY../WWWWYwwwY../sssssYYYs..")},
    {"temperatura", da_testo("....ww...../...wkkw..R./...wkkw..../...wRRw.R../...wRRw..../...wRRw..R./..wRRRRw.../..wRoRRw.../...wwww....")},
    {"crescita", da_testo("..GG......./.GgGG..GGG./.GGgG.GGgGG/..GGg.GgGG./....gGg..../.....g...../.....g...../...nngnn.../..nnnnnnn..")},
    {"caccia", da_testo("R...R...R../RR..RR..RR./.RR..RR..RR/.rRR.rRR.rR/..rRR.rRR.r/...rR..rR../....r...r..")},
    {"pascolo", da_testo("....G....../.G..G..G.../.GG.G.GG..G/..G.GgG..GG/G.GgGgG.GG./GG.GgGG.G../.GGgGgGgG../..gggGggg../.nnnnnnnnn.")},
    {"arvicole", da_testo("..NN......./.NPPN.NNN../.NPNNNNNNN./NNNNNNNNNN./NkNNNNNNNNs/PNNNNNNNNns/..n..n.n.ss")},
    {"riserve", da_testo(".RR...RR.../RwRR.RRRR../RwRRRRRRR../RRRRRYRRR../.RRRYYRR.../..RYYYY..../...RYY...../....Y......")},
    {"velo", da_testo("....W..../..WWBWW../WWBBBBBWW/..WWBWW../o...W...o/..oo.oo../....o....")},
    {"carta", da_testo("WW..NN.WW/WGW.NBNWG/WGG.BBN.G/WGGNBN..W/WG.NNN.GW/W..N.NGGW/WW..N..WW")},
    {"campo", da_testo("...GGG.../..GGGGG../..GGgGG../...gNg.../....N..../GgGGNGgGG/gGgGgGgGg")},
    {"calamita", da_testo("....YY.../...YY..../..YY...../.YYYYY.../...YY..../..YY...../.YY....../.Y.......")},
    {"suono", da_testo("...w..W../..ww...W./wwww.W.W./wwww.W.W./wwww.W.W./..ww...W./...w..W..")},
    {"muto", da_testo("...w...../..ww.R.R./wwww..R../wwww.R.R./wwww...../..ww...../...w.....")},
    {"pausa", da_testo("WW..WW/WW..WW/WW..WW/WW..WW/WW..WW/WW..WW/WW..WW")},
    {"passo", da_testo("W..WW/WW.WW/WWWWW/WWWWW/WW.WW/W..WW")},
    {"va", da_testo("W..../WWW../WWWW./WWWWW/WWWW./WWW../W....")},
  };
  static const Figura vuota(3, 3, 1, 1); const auto it = M.find(n); return it == M.end() ? vuota : it->second;
}
}  // namespace gra
