#include <cmath>

#include "gra/museo.hpp"

namespace gra {
using eco::limita; using eco::Manto; using eco::Roccia;
// un gradino più chiaro nella stessa rampa: serve ai riflessi
const std::array<Px, 256>& chiarore() {
  static const std::array<Px, 256> C = [] {
    std::array<Px, 256> c{}; for (int k = 0; k < 256; ++k) c[size_t(k)] = Px(k);
    for (const Rampa r : {PRATO, SECCO, BOSCO, FOGLIA, AUTUNNO, TERRA, ROCCIA, SABBIA, NEVE, ACQUA, ONDA, LEGNO, PAGLIA, COTTO, PELO_LEPRE, PELO_ROSSO, PELO_BRUNO, PELO_GRIGIO, CREMA}) for (int k = 0; k < r.n; ++k) c[size_t(r.inizio + k)] = r[k + 1];
    c[NERO] = ROCCIA[1]; return c;
  }();
  return C;
}
namespace {
struct P2 { float x = 0, y = 0; };
constexpr float PI = 3.14159265f;
// sfumatura fra due tinte con la matrice di Bayer
Px misto(Px a, Px b, float q, int x, int y) { return float(BAYER[y & 7][x & 7]) < q * 64 ? b : a; }
Px rampa_fine(Rampa r, float f, int x, int y) { f = limita(f, 0, .9999f) * float(r.n) - .5f; const int k = int(std::floor(f)); return misto(r[k], r[k + 1], f - float(k), x, y); }
}  // namespace

// ---------------------------------------------------------------- rocce
void strato(Tela& t, Rett r, Roccia q, int seme, bool onda) {
  for (int x = r.x; x < r.x + r.w; ++x) {
    const int giu = onda ? int(onde(float(x) * .07f, float(seme) * 3.1f, 40) * 5) : 0;
    for (int y = r.y; y < r.y + r.h + giu; ++y) {
      const float g = grana(x, y, seme + 11), lam = onde(float(x) * .035f + float(seme), float(y) * .9f, 41), lar = onde(float(x) * .06f, float(y) * .11f + float(seme), 42); Px c = NERO;
      switch (q) {
        case Roccia::Sabbia: { float l = .52f + .22f * std::sin((float(x) + float(y) * 2.4f + 9 * lar) * .22f) + (g - .5f) * .26f; if (g > .965f) l = .95f; if (g < .03f) l = .08f; c = SABBIA.f(limita(l, .02f, .98f)); break; }
        case Roccia::Limo: c = TERRA.f(limita(.55f + (lam - .5f) * .55f + (g - .5f) * .16f, .1f, .98f)); break;
        case Roccia::Argilla: { float l = .34f + (lam - .5f) * .34f + (g - .5f) * .09f; const float cr = onde(float(x) * .12f, float(y) * .10f + float(seme) * 2, 43); if (std::fabs(cr - .5f) < .012f) l -= .22f; c = COTTO.f(limita(l, .02f, .8f)); break; }
        case Roccia::Torba: { float l = .14f + (lar - .5f) * .20f + (g - .5f) * .10f; c = TERRA.f(limita(l, .01f, .5f)); if (grana((x + y / 2) / 5, y, seme + 12) > .88f) c = LEGNO[2 + (g > .5f)]; break; }
        case Roccia::Calcare: { float l = .52f + (lar - .5f) * .35f + (g - .5f) * .16f; const int bx = (x + (y / 13 % 2) * 14 + seme * 5) % 29, by = y % 13; if (bx == 0 || by == 0) l -= .28f; c = CREMA.f(limita(l, .05f, .95f)); const int ux = (x + seme) % 23 - 11, uy = (y * 1 + (x + seme) / 23 * 5) % 17 - 8; if (const int d = ux * ux + uy * uy * 2; grana((x + seme) / 23, (y * 1 + (x + seme) / 23 * 5) / 17, 9) > .72f && uy <= 0 && (d == 9 || d == 10 || d == 11 || d == 3 || d == 4)) c = PAGLIA[4]; break; }
        default: { float l = .40f + (lam - .5f) * .22f + (g - .5f) * .16f; if (grana(x / 2, y / 2, seme + 13) > .955f) l = .78f; c = ROCCIA.f(limita(l, .1f, .95f)); break; }
      }
      if (y >= r.y + r.h + giu - 1 && onda) c = OMBRA[4][c]; else if (y == r.y) c = chiarore()[c];
      t.pixel(x, y, c);
    }
  }
}
Figura lastra(const Aspetto& a, int w, int h, float intero, std::uint32_t seme, Roccia q) {
  Figura f(w, h, w / 2, h - 1); Tela tm(w, h); strato(tm, {0, 0, w, h}, q, int(seme % 997), false);
  auto dentro = [&](int x, int y) { const float m = 3 + 7 * onde(float(x) * .06f, float(y) * .06f, int(seme % 89) + 50) + 2 * grana(x / 3, y / 3, 51); return float(std::min({x, y, w - 1 - x, h - 1 - y})) > m; };
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) if (dentro(x, y)) { Px c = tm.leggi(x, y); if (!dentro(x - 2, y) || !dentro(x, y - 2)) c = chiarore()[chiarore()[c]]; else if (!dentro(x + 3, y) || !dentro(x, y + 3)) c = OMBRA[6][c]; f.at(x, y) = c; }
  // lo spacco: linee sottili che corrono nella matrice
  for (int k = 0; k < 3; ++k) { float x = float(w) * grana(k, 1, int(seme % 83)), y = 0; for (int i = 0; i < h; ++i) { x += (grana(i, k, int(seme % 79)) - .5f) * 2.6f; y = float(i); if (f.leggi(int(x), int(y))) f.metti(int(x), int(y), OMBRA[4][f.leggi(int(x), int(y))]); } }
  const int sw = w - 26, sh = h - 24; const Figura tutto = scheletro(a, sw, sh, 1.01f, seme), ossa_ = scheletro(a, sw, sh, intero, seme);
  const Rampa os = q == Roccia::Sabbia ? TERRA : q == Roccia::Torba ? PELO_LEPRE : q == Roccia::Calcare ? PELO_BRUNO : CREMA; const float base = q == Roccia::Sabbia ? .16f : q == Roccia::Calcare ? .12f : q == Roccia::Torba ? .22f : 0, ampio = q == Roccia::Sabbia ? .72f : q == Roccia::Calcare ? .74f : q == Roccia::Torba ? .70f : 1;
  for (int y = 0; y < sh; ++y) for (int x = 0; x < sw; ++x) { const int X = x + 13, Y = y + 11; if (tutto.at(x, y) && f.leggi(X, Y)) f.at(X, Y) = OMBRA[3][f.at(X, Y)]; }
  for (int y = 0; y < sh; ++y) for (int x = 0; x < sw; ++x) { const int X = x + 13, Y = y + 11; if (!ossa_.at(x, y) && f.leggi(X, Y) && (ossa_.leggi(x - 1, y - 1) || ossa_.leggi(x - 2, y - 2))) f.at(X, Y) = OMBRA[6][f.at(X, Y)]; }
  for (int y = 0; y < sh; ++y) for (int x = 0; x < sw; ++x) { Px c = ossa_.at(x, y); const int X = x + 13, Y = y + 11; if (!c || !f.leggi(X, Y)) continue; if (c >= CREMA.inizio && c < CREMA.inizio + CREMA.n) c = os.f(limita(base + ampio * (float(c - CREMA.inizio) + .5f) / float(CREMA.n), 0, .99f)); else if (c == NERO) c = OMBRA[9][tm.leggi(X, Y)]; f.at(X, Y) = c; }
  return f;
}

// ---------------------------------------------------------------- tavole botaniche
namespace {
// Una lamina che parte da un punto, larga secondo un profilo e piegata: foglie, petali e sepali sono tutti questo.
template <class Prof, class Col> void lama(Figura& f, P2 b, float ang, float len, float wid, float curva, float schiaccia, Prof prof, Col col) {
  const float R = len + wid + std::fabs(curva) * len, ca = std::cos(ang), sa = std::sin(ang);
  for (int y = int(b.y - R); y <= int(b.y + R); ++y) for (int x = int(b.x - R); x <= int(b.x + R); ++x) {
    if (!f.ha(x, y)) continue; const float dx = float(x) + .5f - b.x, dy = (float(y) + .5f - b.y) / schiaccia, p = dx * ca - dy * sa, q = dx * sa + dy * ca, u = p / len; if (u < 0 || u > 1) continue;
    const float w = wid * prof(u); if (w <= 0) continue; const float v = (q - curva * len * u * u) / w; if (v < -1 || v > 1) continue;
    if (const Px c = col(u, v, x, y)) f.at(x, y) = c;
  }
}
Px petalo(int colore, float l, int x, int y) {
  static const std::array<std::array<Px, 7>, 3> C = {{{NEVE[1], NEVE[2], NEVE[3], NEVE[4], NEVE[5], NEVE[6], NEVE[7]}, {PAGLIA[2], PAGLIA[3], PAGLIA[4], FIORI[2], LUCE[1], FIORI[3], LUCE[2]}, {OMBRA[8][FIORI[6]], OMBRA[5][FIORI[6]], OMBRA[2][FIORI[6]], FIORI[6], OMBRA[2][FIORI[7]], FIORI[7], ROSA[2]}}};
  const float q = limita(l, 0, .999f) * 6; const int k = int(q); return misto(C[size_t(colore)][size_t(k)], C[size_t(colore)][size_t(std::min(6, k + 1))], (q - float(k)) * .8f, x, y);
}
struct Abito { int foglia; float lungo, largo; int disposte; int fiore, petali; float tacca; int infiore; };      // disposte: 0 rosetta, 1 alterne, 2 opposte; fiore: 0 aperto, 1 campana, 2 tromba; infiore: 0 solitario, 1 ombrella, 2 spiga, 3 racemo
const Abito ABITI[8] = {{0, .22f, .30f, 1, 1, 5, 0, 3}, {1, .15f, .85f, 0, 0, 5, 0, 0}, {2, .26f, .40f, 0, 0, 5, .16f, 1}, {3, .20f, .95f, 0, 0, 7, 0, 0}, {0, .19f, .28f, 2, 2, 5, 0, 3}, {4, .17f, .90f, 1, 0, 5, 0, 3}, {0, .18f, .34f, 2, 0, 5, .30f, 3}, {5, .20f, .10f, 1, 0, 4, 0, 2}};
float profilo(int tipo, float u) {
  switch (tipo) {
    case 1: return u < .12f ? .75f + 2.f * u : std::sqrt(std::max(0.f, 1 - std::pow((u - .22f) / .80f, 2.f)));          // cuore
    case 2: return std::pow(std::max(0.f, std::sin(PI * std::pow(u, 1.7f))), .7f) + (u < .5f ? .10f : 0);                 // spatola
    case 3: { const float b = std::sin(PI * std::pow(u, 1.2f)); return b * (.62f + .38f * std::fabs(std::sin(u * 11))); }  // incisa
    case 4: return std::sin(PI * std::pow(u, 1.35f)) * (.72f + .28f * std::fabs(std::cos(u * 7.5f)));                    // lobata
    case 5: return std::min(1.f, 4 * u) * std::min(1.f, 5 * (1 - u));                                                   // nastro
    default: return std::pow(std::sin(PI * std::pow(u, .72f)), .9f);                                                     // lanceolata
  }
}
void foglia(Figura& f, P2 b, float ang, float len, int tipo, float rap, float curva, float luce, int seme, bool rossa) {
  const Rampa r = FOGLIA; const float wid = std::max(1.2f, len * rap * .5f), passo = std::max(.055f, 3.4f / len);
  lama(f, b, ang, len, wid, curva, 1, [&](float u) { return profilo(tipo, u); }, [&](float u, float v, int x, int y) -> Px {
    float l = luce + (v < 0 ? .13f : -.07f) - .10f * std::fabs(v) + (grana(x, y, seme) - .5f) * .10f; const float px = wid * profilo(tipo, u);
    if (std::fabs(v) * px < .75f && len > 9) l = v < 0 ? .93f : .22f;                                                 // nervatura centrale
    else if (len > 20) { const float n = std::fmod(u + std::fabs(v) * .16f * (tipo == 1 ? 1.6f : 1.f), passo * 2.2f) / (passo * 2.2f); if (n < .16f) l += .16f; else if (n < .32f) l -= .10f; }
    if (std::fabs(v) > 1 - 1.4f / std::max(1.5f, px)) l -= .17f;
    if (rossa && (u > .8f || std::fabs(v) > .82f) && grana(x / 2, y / 2, seme + 3) > .35f) return AUTUNNO.f(limita(l + .1f, .15f, .95f));
    return rampa_fine(r, limita(l, .04f, .97f), x, y);
  });
}
void corolla(Figura& f, P2 c, float r, float ang, const Abito& a, int colore, bool macchie, float inclina, int seme, bool sepali = true) {
  if (a.fiore == 0) {
    const int n = a.petali; const float larg = r * (n >= 7 ? .30f : n == 4 ? .52f : .44f);
    if (sepali) for (int k = 0; k < n; ++k) { const float z = ang + (float(k) + .5f) * 2 * PI / float(n); lama(f, c, z, r * .62f, r * .13f, 0, inclina, [](float u) { return 1 - u * .8f; }, [&](float u, float v, int x, int y) { return rampa_fine(FOGLIA, .45f - .2f * v - .1f * u, x, y); }); }
    for (int giro = 0; giro < 2; ++giro) for (int k = giro; k < n; k += 2) {
      const float z = ang + float(k) * 2 * PI / float(n) + (grana(k, seme, 3) - .5f) * .10f, ln = r * (.95f + .10f * grana(k, seme, 4));
      lama(f, c, z, ln, larg, (grana(k, seme, 5) - .5f) * .12f, inclina, [&](float u) { return std::pow(std::sin(PI * std::min(.985f, .06f + std::pow(u, 1.45f) * .92f)), .62f); }, [&](float u, float v, int x, int y) -> Px {
        if (a.tacca > 0 && u > 1 - a.tacca * (1 - std::fabs(v) * 2.2f)) return VUOTO;
        float l = .40f + .46f * u - .16f * v * (std::cos(z) > 0 ? 1.f : -1.f) - .15f * std::fabs(v) + .10f * std::sin(z) + (grana(x, y, seme + k) - .5f) * .07f; const float vena = std::fabs(std::sin(v * 7.5f)); if (vena < .20f && u > .15f && u < .9f && r > 14) l -= .13f;
        if (std::fabs(v) > .86f || u > .965f) l -= .16f; if (u < .16f) l -= .20f;
        if (macchie && u > .20f && u < .74f) { const float s = grana(int((float(x) - c.x) / std::max(1.6f, r * .075f)) + k * 13, int((float(y) - c.y) / std::max(1.6f, r * .075f)), seme + 9); if (s > .66f + .3f * std::fabs(u - .42f)) return colore == 2 ? OMBRA[9][FIORI[6]] : colore == 1 ? COTTO[3] : FIORI[6]; }
        return petalo(colore, l, x, y);
      });
    }
    const float rd = std::max(1.4f, r * (n >= 7 ? .20f : .15f)); for (int y = int(-rd - 1); y <= int(rd + 1); ++y) for (int x = int(-rd - 1); x <= int(rd + 1); ++x) { const float d = std::hypot(float(x), float(y) / inclina); if (d <= rd) f.metti(int(c.x) + x, int(c.y) + y, n >= 7 && d < rd * .55f ? FOGLIA.f(.4f - .25f * float(y) / rd) : grana(x, y, seme + 6) > .4f ? PAGLIA[6] : FIORI[2]); }
    if (r > 13) for (int k = 0; k < 14; ++k) { const float z = float(k) * 2.399f, d = rd * (1.35f + .5f * grana(k, seme, 8)); const int x = int(c.x + std::cos(z) * d), y = int(c.y + std::sin(z) * d * inclina); f.metti(x, y, PAGLIA[7]); f.metti(x, y + 1, PAGLIA[4]); }
    return;
  }
  // campane e trombe: si vedono di fianco, dalla base alla bocca
  const float len = r * (a.fiore == 1 ? 1.75f : 2.15f), larg = r * (a.fiore == 1 ? .80f : .72f);
  lama(f, c, ang, len, larg, 0, 1, [&](float u) { const float corpo = a.fiore == 1 ? .30f + .62f * std::pow(std::sin(std::min(1.f, u * 1.25f) * PI * .5f), 1.1f) : .20f + .28f * u; const float bocca = u > .74f ? (u - .74f) * (a.fiore == 1 ? 1.1f : 2.0f) : 0; return std::min(1.f, corpo + bocca); }, [&](float u, float v, int x, int y) -> Px {
    const float lobo = std::fabs(std::fmod((v + 1) * 1.5f, 1.f) - .5f) * 2; if (u > .80f + .20f * std::sqrt(std::max(0.f, 1 - lobo * lobo))) return VUOTO;                       // tre lobi in vista
    float l = .66f - .30f * v - .26f * v * v + .14f * (u - .5f) + (grana(x, y, seme) - .5f) * .07f; if (lobo > .90f && u > .22f) l -= .20f; if (lobo < .09f && u < .9f) l += .10f; if (u < .10f) l -= .15f;
    if (macchie && u > .45f && u < .9f && grana(int(float(x) / std::max(1.6f, r * .09f)), int(float(y) / std::max(1.6f, r * .09f)), seme + 9) > .74f) return colore == 2 ? OMBRA[9][FIORI[6]] : colore == 1 ? COTTO[3] : FIORI[6];
    return petalo(colore, l, x, y);
  });
  for (int k = -1; k <= 1; ++k) lama(f, c, ang + float(k) * .42f, r * .62f, r * .15f, float(k) * .2f, 1, [](float u) { return 1 - u; }, [&](float, float v, int x, int y) { return rampa_fine(FOGLIA, .5f - .3f * v, x, y); });
}
void stelo(Figura& f, std::vector<P2>& via, P2 a, float ang, float len, float piega, float g0, float g1, int seme, bool rosso) {
  float x = a.x, y = a.y; const int n = std::max(2, int(len)); for (int k = 0; k < n; ++k) {
    const float q = float(k) / float(n), g = g0 + (g1 - g0) * q; ang += piega / float(n) + (onde(float(k) * .08f, float(seme), 71) - .5f) * .018f; x += std::cos(ang); y -= std::sin(ang); via.push_back({x, y});
    for (int d = int(-g - 1); d <= int(g + 1); ++d) if (std::fabs(float(d)) <= g) { const float l = .52f - .34f * float(d) / (g + .01f); f.metti(int(x) + d, int(y), rosso && grana(int(x) + d, int(y) / 2, seme) > .55f ? COTTO.f(limita(l, .1f, .9f)) : FOGLIA.f(limita(l, .1f, .9f))); }
  }
}
void radice(Figura& f, float x, float y, float ang, float len, float g, int liv, int seme) {
  const int n = int(len); for (int k = 0; k < n; ++k) {
    const float q = float(k) / float(std::max(1, n)), s = g * (1 - .85f * q); ang += (grana(k / 3, seme, 72) - .5f) * .34f; if (std::sin(ang) < .15f) ang += std::cos(ang) > 0 ? .10f : -.10f; x += std::cos(ang); y += std::sin(ang);
    for (int d = int(-s - 1); d <= int(s + 1); ++d) if (std::fabs(float(d)) <= std::max(.5f, s)) f.metti(int(x) + d, int(y), PELO_LEPRE.f(limita(.62f - .34f * float(d) / (s + .4f) + (grana(int(x) + d, int(y), 73) - .5f) * .2f, .12f, .96f)));
    if (liv > 0 && k > 3 && grana(k, seme, 74) > (liv > 1 ? .84f : .90f)) radice(f, x, y, ang + (grana(k, seme, 75) > .5f ? .85f : -.85f), (len - float(k)) * (.35f + .4f * grana(k, seme, 76)), s * .55f, liv - 1, seme * 31 + k);
  }
}
}  // namespace

Figura botanica(const std::uint8_t cromo[2], int genere, std::uint32_t seme, int w, int h, Parte parte) {
  Figura f(w, h, w / 2, h - 1); const int forma = eco::forma_di(cromo), colore = forma % 3, tempo = forma / 6 % 3; const bool macchie = forma / 3 % 2; const Abito& a = ABITI[genere & 7]; const int s = int(seme % 9973); const P2 m{float(w) / 2, float(h) / 2};
  if (parte == Parte::Corolla) { const float r = float(std::min(w, h)) * .47f; if (a.fiore) corolla(f, {m.x, float(h) * .10f}, r * .82f, -PI / 2, a, colore, macchie, 1, s); else corolla(f, m, r, PI / 2, a, colore, macchie, 1, s); f.contorno(OMBRA[10][FOGLIA[1]]); return f; }
  if (parte == Parte::Foglia) { const float l = std::min(float(h) * .84f, float(w) * .92f / std::max(.30f, ABITI[genere & 7].largo)); foglia(f, {m.x, float(h) * .5f + l * .5f}, PI / 2, l, a.foglia, std::max(a.largo, .16f), .02f, .56f, s, tempo == 2); for (int k = 0; k < h / 2 - int(l / 2); ++k) for (int d = -1; d <= 1; ++d) f.metti(int(m.x) + d, h - 1 - k, FOGLIA[5 - d * 2]); f.contorno(FOGLIA[0]); return f; }
  if (parte == Parte::Bocciolo) { const float r = float(std::min(w, h)) * .42f; std::vector<P2> v; stelo(f, v, {m.x, float(h) - 1}, PI / 2, float(h) * .42f, 0, 1.6f, 1.4f, s, tempo == 2); lama(f, {m.x, float(h) * .62f}, PI / 2, r * 1.35f, r * .46f, 0, 1, [](float u) { return std::sin(PI * std::pow(u, .8f)); }, [&](float u, float q, int x, int y) { return petalo(colore, .58f - .3f * q - .2f * std::fabs(std::sin(q * 5 + u * 3)), x, y); }); for (int k = -1; k <= 1; ++k) lama(f, {m.x, float(h) * .64f}, PI / 2 + float(k) * .20f, r * .92f, r * .26f, -float(k) * .16f, 1, [](float u) { return 1 - u * u; }, [&](float u, float q, int x, int y) { return rampa_fine(FOGLIA, .5f - .3f * q + .1f * u, x, y); }); f.contorno(FOGLIA[0]); return f; }
  // la pianta intera: radici, fusto, foglie, infiorescenza
  const float terra = float(h) * .80f, alto = float(h) * (tempo == 0 ? .56f : tempo == 1 ? .64f : .70f) * (a.disposte == 0 ? .92f : 1.f), g = std::max(1.1f, float(h) * .0062f); std::vector<P2> via; const bool rosso = tempo == 2;
  radice(f, m.x, terra, PI / 2, float(h) * .19f, g * 1.7f, 2, s); for (int k = 0; k < 7; ++k) radice(f, m.x + float(k - 3) * g * .5f, terra + 1, PI / 2 + float(k - 3) * .30f, float(h) * (.09f + .07f * grana(k, s, 77)), g * .7f, 1, s * 7 + k);
  const float ln = float(h) * a.lungo; auto fo = [&](P2 b, float an, float q, float luce) { foglia(f, b, an, ln * q, a.foglia, a.largo, (std::cos(an) > 0 ? 1.f : -1.f) * (.14f + .12f * grana(int(b.y), s, 78)), luce, s + int(b.y), rosso); };
  // foglie dietro il fusto
  if (a.disposte == 0) for (int k = 0; k < 5; ++k) { const float an = PI * (.16f + .17f * float(k)) + (grana(k, s, 79) - .5f) * .12f; std::vector<P2> z; P2 b{m.x, terra - 1}; if (a.foglia == 1 || a.foglia == 3) { stelo(f, z, b, an, ln * .62f, 0, 1, .8f, s + k, rosso); b = z.back(); } fo(b, an, .92f, .40f); }
  stelo(f, via, {m.x, terra}, PI / 2 + (grana(1, s, 80) - .5f) * .10f, alto * .92f, (grana(2, s, 80) - .5f) * .34f, g * 1.15f, g * .62f, s, rosso);
  const size_t n = via.size(); auto punto = [&](float q) { return via[std::min(n - 1, size_t(q * float(n - 1)))]; };
  if (a.disposte) { const int quante = a.foglia == 5 ? 22 : a.disposte == 2 ? 5 : 8; for (int k = 0; k < quante; ++k) { const float q = .04f + (a.infiore == 2 ? .60f : .66f) * float(k) / float(quante), gr = (a.foglia == 5 ? .8f : 1.08f) * (1 - .58f * q); const float an = .62f + .22f * grana(k, s, 81); if (a.disposte == 2) { fo(punto(q), an, gr, .58f); fo(punto(q), PI - an, gr, .50f); } else fo(punto(q), k & 1 ? an : PI - an, gr, k & 1 ? .58f : .50f); } }
  else { for (int k = 0; k < 6; ++k) { const float an = PI * (k < 3 ? .03f + .10f * float(k) : 1.f - .03f - .10f * float(k - 3)); std::vector<P2> z; P2 b{m.x, terra}; if (a.foglia == 1 || a.foglia == 3) { stelo(f, z, b, an, ln * (.50f + .2f * grana(k, s, 82)), 0, 1.1f, .9f, s + k, rosso); b = z.back(); } fo(b, an, 1, .60f); } }
  // fiori
  const float rf = float(h) * (a.infiore == 0 ? .105f : a.infiore == 1 ? .058f : a.infiore == 2 ? .030f : .062f); const P2 cima = via.back(); const float incl = a.fiore ? 1 : .86f;
  auto pend = [&](P2 b, float an, float len, float r, bool boccio, int k) {
    std::vector<P2> z; stelo(f, z, b, an, len, a.fiore == 1 ? (std::cos(an) > 0 ? -1.3f : 1.3f) : 0, g * .55f, g * .42f, s + k, rosso); const P2 c = z.back();
    if (boccio) { lama(f, {c.x, c.y + r * .4f}, PI / 2, r * 1.25f, r * .42f, 0, 1, [](float u) { return std::sin(PI * std::pow(u, .8f)); }, [&](float u, float v, int x, int y) { return u < .5f ? rampa_fine(FOGLIA, .5f - .3f * v, x, y) : petalo(colore, .55f - .3f * v, x, y); }); return; }
    if (a.fiore == 1) corolla(f, c, r, -PI / 2 + (std::cos(an) > 0 ? .25f : -.25f), a, colore, macchie, 1, s + k); else if (a.fiore == 2) corolla(f, {c.x, c.y + r * .3f}, r, an > PI / 2 ? PI / 2 + .35f : PI / 2 - .35f, a, colore, macchie, 1, s + k); else corolla(f, c, r, PI / 2 + float(k) * .5f, a, colore, macchie, incl, s + k);
  };
  switch (a.infiore) {
    case 0: for (int k = 0; k < (tempo == 2 ? 3 : 2); ++k) { const float an = k ? (k == 1 ? .62f : PI - .72f) : 0; if (k) pend(punto(.50f + .12f * float(k)), an, float(h) * (.17f + .03f * float(k)), rf * (k == 1 ? .82f : .6f), k == 2, k); } corolla(f, cima, rf, PI / 2, a, colore, macchie, incl, s); break;
    case 1: for (int k = 0; k < 9; ++k) { const float an = PI * (.08f + .105f * float(k)); pend(cima, an, float(h) * (.075f + .02f * grana(k, s, 83)), rf * (k % 4 == 3 ? .7f : 1), k % 4 == 3, k); } corolla(f, {cima.x, cima.y - rf * .8f}, rf, PI / 2, a, colore, macchie, incl, s); break;
    case 2: for (int k = 0; k < 26; ++k) { const float q = .62f + .38f * float(k) / 26; const P2 b = punto(q); const float an = float(k) * 2.399f, d = float(h) * .034f * (1.25f - .6f * float(k) / 26); if (k > 21) { lama(f, b, PI / 2 + std::cos(an) * .7f, rf * .9f, rf * .3f, 0, 1, [](float u) { return std::sin(PI * u); }, [&](float, float v, int x, int y) { return rampa_fine(FOGLIA, .6f - .3f * v, x, y); }); continue; } corolla(f, {b.x + std::cos(an) * d, b.y + std::sin(an) * d * .35f}, rf * (1.15f - .4f * float(k) / 26), PI / 4, a, colore, macchie, 1, s + k, false); } break;
    default: { const int q = tempo == 2 ? 7 : 5; for (int k = 0; k < q; ++k) { const float t = .60f + .36f * float(k) / float(q), an = k & 1 ? .55f + .2f * grana(k, s, 84) : PI - .55f - .2f * grana(k, s, 84); pend(punto(t), an, float(h) * (.105f - .055f * float(k) / float(q)), rf * (1.05f - .28f * float(k) / float(q)), k == q - 1, k); } if (a.fiore == 1) corolla(f, {cima.x, cima.y}, rf * .8f, -PI / 2 + .5f, a, colore, macchie, 1, s + 9); else if (a.fiore == 2) corolla(f, {cima.x, cima.y + rf * .3f}, rf, PI / 2, a, colore, macchie, 1, s + 9); else corolla(f, cima, rf, PI / 2, a, colore, macchie, incl, s + 9); break; }
  }
  f.contorno(OMBRA[8][FOGLIA[0]]); return f;
}
void foglio(Tela& t, Rett r, int seme) {
  for (int y = 0; y < r.h; ++y) for (int x = 0; x < r.w; ++x) {
    const float bordo = float(std::min({x, y, r.w - 1 - x, r.h - 1 - y})), mac = .5f * onde(float(x) * .031f + float(y) * .017f, float(y) * .035f - float(x) * .013f, seme + 60) + .3f * onde(float(x) * .083f - float(y) * .031f, float(y) * .077f + float(x) * .029f, seme + 63) + .2f * onde(float(x) * .19f, float(y) * .17f, seme + 64); float l = .80f + (onde(float(x) * .012f, float(y) * .012f, seme + 61) - .5f) * .22f + (grana(x, y, seme) - .5f) * .07f - .24f * std::exp(-bordo * .10f) - (mac > .66f ? (mac - .66f) * 1.1f : 0);
    if (grana(x / 5, y, seme + 62) > .985f) l -= .09f; t.pixel(r.x + x, r.y + y, rampa_fine(CREMA, limita(l, .3f, .93f), x, y));
  }
  t.cornice(r, CREMA[0]);
}

// ---------------------------------------------------------------- diorami
int diorama(Tela& t, Rett r, Manto m, int giorno, std::uint32_t seme) {
  const Rett prima = t.taglio(); t.taglia(r); const int st = eco::stagione(giorno), s = int(seme % 997); const int oriz = r.y + r.h * 52 / 100, base = r.y + r.h * 88 / 100; const bool bianco = m == Manto::Neve || st == 3;
  const float passo = 150.f / float(r.h);                                                                  // le tavole grandi mostrano le stesse forme, più ampie
  for (int y = r.y; y < oriz + 6; ++y) for (int x = r.x; x < r.x + r.w; ++x) {
    const float q = float(y - r.y) / float(oriz - r.y), nu = onde(float(x - r.x) * .022f * passo + float(s), float(y - r.y) * .055f * passo, 65) * .65f + onde(float(x - r.x) * .06f * passo, float(y - r.y) * .12f * passo + float(s), 66) * .35f; Px c;
    if (st == 2 && q > .55f) c = misto(NEVE[3], CREMA[4], (q - .55f) * 1.8f, x, y); else c = rampa_fine(NEVE, (st == 3 ? .34f : .10f) + .46f * q, x, y);
    if (nu > .60f) c = rampa_fine(NEVE, .62f + (nu - .60f) * 1.7f - (onde(float(x - r.x) * .06f * passo, float(y - r.y - 5) * .12f * passo + float(s), 66) > .55f ? 0 : .14f), x, y);
    t.pixel(x, y, c);
  }
  for (int liv = 0; liv < 3; ++liv) for (int x = r.x; x < r.x + r.w; ++x) {                                // tre quinte di colline, più scure avvicinandosi
    const float a = onde(float(x - r.x) * (.018f + .010f * float(liv)) * passo + float(s + liv * 17), float(liv), 67); const int y0 = oriz + 4 - int(a * float(r.h) * (m == Manto::Rupe || m == Manto::Neve ? .42f : .24f) * (1 - .22f * float(liv))) + liv * r.h / 40;
    for (int y = y0; y < base; ++y) { const float l = .5f + (onde(float(x) * .09f * passo, float(y) * .14f * passo, 68 + liv) - .5f) * .5f; Px c = liv == 0 ? (m == Manto::Rupe ? ROCCIA.f(limita(.42f + l * .24f, 0, .9f)) : NEVE.f(limita(.02f + l * .16f, 0, .9f))) : liv == 1 ? BOSCO.f(limita(.52f + l * .24f, 0, .95f)) : BOSCO.f(limita(.26f + l * .26f, 0, .9f));
      if (bianco && y < y0 + 3 + int(l * 10)) c = NEVE.f(limita(.60f + .1f * float(2 - liv) + l * .12f, 0, .98f)); else if (y == y0) c = chiarore()[c]; t.pixel(x, y, c); }
  }
  const bool acqua = m == Manto::Mare || m == Manto::Lago || m == Manto::Fiume || m == Manto::Salice; const int riva = r.y + r.h * 63 / 100;
  for (int y = riva; y < r.y + r.h; ++y) for (int x = r.x; x < r.x + r.w; ++x) {
    const float q = float(y - riva) / float(r.y + r.h - riva), n = onde(float(x - r.x) * .05f * passo, float(y) * .16f * passo + float(s), 69), g = grana(x, y / 2, s); if (y < riva + int(n * 7)) continue; float l = .28f + .34f * q + (n - .5f) * .34f + (g - .5f) * .20f; Px c;
    if (bianco) c = NEVE.f(limita(.45f + l * .55f, 0, .98f)); else if (m == Manto::Nudo || m == Manto::Campo) c = TERRA.f(limita(.24f + l * .8f + (m == Manto::Campo && (x + y * 2) % 9 < 3 ? -.18f : 0), 0, .98f)); else if (m == Manto::Cenere) c = ROCCIA.f(limita(.10f + l * .6f, 0, .8f)); else if (m == Manto::Rupe) c = ROCCIA.f(limita(.22f + l * .75f, 0, .95f)); else if (st == 1 && m == Manto::Prato) c = (n > .52f ? SECCO : PRATO).f(limita(.34f + l * .6f, 0, .95f)); else c = PRATO.f(limita(.16f + l * .72f, 0, .95f));
    t.pixel(x, y, c);
  }
  if (acqua) for (int y = riva + 3; y < riva + r.h * 15 / 100; ++y) for (int x = r.x; x < r.x + r.w; ++x) { const float sponda = onde(float(x - r.x) * .03f * passo, float(s), 70) * 9; if (float(y - riva) < 3 + sponda * .5f || float(riva + r.h * 15 / 100 - y) < sponda) continue; const float o = onde(float(x - r.x) * .035f * passo, float(y) * .8f, 71); t.pixel(x, y, o > .70f ? NEVE[4] : ACQUA.f(limita(.30f + o * .45f, 0, .9f))); }
  // il bosco dietro, poi ciò che sta in primo piano
  const int sp = m == Manto::Quercia ? eco::Quercia : m == Manto::Pino ? eco::Pino : m == Manto::Betulla ? eco::Betulla : m == Manto::Salice ? eco::Salice : 0; const bool bosco = sp || m == Manto::Giovane; const int na = bosco ? 4 + r.w / 34 : m == Manto::Prato || m == Manto::Villaggio || m == Manto::Campo ? 2 + r.w / 150 : m == Manto::Neve ? 3 : 0;
  std::vector<std::array<int, 3>> al; for (int k = 0; k < na; ++k) { const float u = bosco ? (float(k) + grana(k, s, 72)) / float(na) : grana(k, s, 72) < .5f ? grana(k, s, 73) * .22f : 1 - grana(k, s, 73) * .22f; al.push_back({riva + 4 + int(grana(k, s, 74) * float(r.h) * .13f), r.x + int(u * float(r.w)), k}); } std::sort(al.begin(), al.end());
  for (const auto& [y, x, k] : al) { const int e = sp ? sp : m == Manto::Neve ? eco::Pino : 1 + int(grana(k, s, 75) * 3.99f); const Figura& f = albero(e, m == Manto::Giovane ? 40 + k * 9 % 60 : 140 + int(grana(k, s, 76) * 110), giorno, bianco, k % 5); t.ombra(x, y, f.w / 4, 4, 4); t.figura(f, x, y); }
  if (m == Manto::Villaggio) { const Figura& c = opera(eco::Opera::Casa, s % 4, s % 12, false, 0); t.figura(c, r.x + r.w * 24 / 100, riva + r.h * 9 / 100); }
  if (m == Manto::Campo) for (int k = 0; k < r.w / 5; ++k) { const int x = r.x + k * 5 + int(grana(k, s, 79) * 4), y = riva + 8 + int(grana(k, s, 80) * 14); for (int z = 0; z < 9; ++z) t.pixel(x + (z > 6), y - z, z > 5 ? PAGLIA[6] : PAGLIA[3]); }
  if (m == Manto::Rupe || m == Manto::Nudo || m == Manto::Cenere || m == Manto::Mare) for (int k = 0; k < 3 + r.w / 90; ++k) { const int x = r.x + int(grana(k, s, 77) * float(r.w)), y = riva + 10 + int(grana(k, s, 78) * float(r.h) * .20f), ra = 5 + int(grana(k, s, 81) * 9); t.ombra(x + 2, y, ra + 2, ra / 3, 4); for (int j = -ra; j <= 0; ++j) for (int i = -ra; i <= ra; ++i) { const float d = std::hypot(float(i) / float(ra), float(j) / (float(ra) * .8f)) + (grana((x + i) / 3, (y + j) / 3, 82) - .5f) * .24f; if (d < 1) t.pixel(x + i, y + j, ROCCIA.f(limita(.62f - .28f * float(i) / float(ra) - .34f * float(j + ra / 2) / float(ra) + (grana(x + i, y + j, 83) - .5f) * .14f, .05f, .98f))); } }
  if (m != Manto::Cenere) for (int k = 0; k < r.w / 2; ++k) {                                                   // ciuffi e fiori davanti
    const int x = r.x + int(grana(k, s, 84) * float(r.w)), y = base + int(grana(k, s, 85) * float(r.y + r.h - base)) - 2, l = 3 + int(grana(k, s, 86) * 7); const float pi = (grana(k, s, 87) - .5f) * .9f; const Rampa q = bianco ? SECCO : st == 1 ? SECCO : st == 2 ? SECCO : FOGLIA;
    if (bianco && k % 5) continue; for (int z = 0; z < l; ++z) t.pixel(x + int(pi * float(z) * .8f), y - z, q[3 + z * 4 / l + (k & 1)]); if (st < 2 && k % 11 == 0) { const Px c = FIORI[(k / 11 % 4) * 2 + 1]; t.pixel(x + int(pi * float(l)), y - l, c); t.pixel(x + int(pi * float(l)) + 1, y - l, c); t.pixel(x + int(pi * float(l)), y - l - 1, c); }
  }
  t.taglia(prima); return base;
}

// ---------------------------------------------------------------- la sala
Rett vetro(int k) { return {27 + k * PASSO_VETRINA, 92, 154, 206}; }
void sala(Tela& t, int stanza, int giorno) {
  constexpr int SU = 18, GIU = 524; static const Rampa MURO[4] = {BOSCO, AUTUNNO, ROCCIA, ACQUA}; static const float M0[4] = {.20f, .02f, .16f, .12f}, M1[4] = {.32f, .20f, .30f, .34f}; const Rampa mu = MURO[stanza & 3];
  for (int y = SU; y < Y_PAVIMENTO; ++y) for (int x = 0; x < LARGO; ++x) {                                       // parati con un ramo stilizzato, illuminati dall'alto sopra ogni vetrina
    const int cx = (x - 104 + PASSO_VETRINA * 4) % PASSO_VETRINA, d = std::min(cx, PASSO_VETRINA - cx); const float faro = std::exp(-std::pow(float(d) / (34.f + float(y - 50) * .30f), 2.f)) * limita(1.15f - float(y - 50) / 300);
    const int px = (x + (y / 36 % 2) * 18) % 36 - 18, py = y % 36 - 18; const float az = std::atan2(float(py), float(px)), ro = std::hypot(float(px), float(py)), orn = ro < 13 && std::fabs(ro - 9.5f - 3.0f * std::cos(4 * az)) < 1.35f ? .075f : ro < 3 ? .06f : 0;
    t.pixel(x, y, rampa_fine(mu, M0[stanza & 3] + (M1[stanza & 3] - M0[stanza & 3]) * (.25f + faro) + orn, x, y));
  }
  auto fascia = [&](int y, int h, Rampa r, float a, float b) { for (int k = 0; k < h; ++k) for (int x = 0; x < LARGO; ++x) t.pixel(x, y + k, rampa_fine(r, a + (b - a) * float(k) / float(std::max(1, h - 1)) + (grana(x / 9, y + k, 90) - .5f) * .05f, x, y + k)); };
  // trabeazione
  fascia(SU, 8, CREMA, .30f, .44f); fascia(SU + 8, 2, CREMA, .82f, .82f); fascia(SU + 10, 12, CREMA, .50f, .60f); for (int x = 0; x < LARGO; x += 12) { t.riempi({x, SU + 12, 7, 7}, CREMA[4]); t.riempi({x, SU + 12, 7, 1}, CREMA[5]); t.riempi({x + 7, SU + 12, 2, 7}, CREMA[1]); t.riempi({x, SU + 19, 9, 1}, CREMA[1]); }
  fascia(SU + 22, 3, CREMA, .90f, .70f); fascia(SU + 25, 5, CREMA, .40f, .26f); fascia(SU + 30, 1, LEGNO, .02f, .02f); for (int k = 0; k < 7; ++k) t.filtra({0, SU + 31 + k, LARGO, 1}, OMBRA[size_t(6 - k)]);
  // zoccolatura di legno a riquadri
  fascia(316, 3, LEGNO, .86f, .70f); fascia(319, Y_PAVIMENTO - 319 - 9, LEGNO, .30f, .22f); for (int x = 0; x < LARGO; x += 47) { const Rett q{x + 5, 327, 38, 47}; t.riempi(q, LEGNO[1]); for (int y = 0; y < q.h; ++y) for (int i = 0; i < q.w; ++i) t.pixel(q.x + i, q.y + y, LEGNO.f(limita(.33f + (onde(float(q.x + i) * .35f, float(q.y + y) * .045f, 91) - .5f) * .30f, .1f, .8f))); t.linea(q.x, q.y, q.x + q.w - 1, q.y, LEGNO[0]); t.linea(q.x, q.y, q.x, q.y + q.h - 1, LEGNO[0]); t.linea(q.x, q.y + q.h - 1, q.x + q.w - 1, q.y + q.h - 1, LEGNO[5]); t.linea(q.x + q.w - 1, q.y, q.x + q.w - 1, q.y + q.h - 1, LEGNO[5]); }
  fascia(Y_PAVIMENTO - 9, 9, LEGNO, .26f, .06f); t.riempi({0, Y_PAVIMENTO - 9, LARGO, 1}, LEGNO[5]);
  // colonne scanalate fra le vetrine
  for (int k = 0; k <= VETRINE; ++k) { const int xc = 10 + k * PASSO_VETRINA, mz = 9; if (xc - 14 > LARGO) break;
    for (int y = SU + 31; y < Y_PAVIMENTO; ++y) for (int i = -mz - 6; i <= mz + 6; ++i) { const bool cap = y < SU + 46, bas = y > Y_PAVIMENTO - 16; int m2 = mz; if (cap) m2 = mz + 5 - (y - SU - 31) / 4; else if (bas) m2 = mz + 1 + (y - Y_PAVIMENTO + 16) / 4; if (std::abs(i) > m2) { if (i > m2 && i <= m2 + 3) t.pixel(xc + i, y, OMBRA[4][t.leggi(xc + i, y)]); continue; }
      const float u = float(i) / float(m2 + 1); float l = .72f - .38f * u - .30f * u * u; if (!cap && !bas && std::sin(std::asin(limita(u, -1, 1)) * 11) < -.35f) l -= .17f; if ((cap && (y - SU - 31) % 5 == 0) || (bas && (y - Y_PAVIMENTO + 16) % 5 == 0)) l -= .22f; l += (onde(float(xc + i) * .12f, float(y) * .03f + float(k), 92) - .5f) * .16f; t.pixel(xc + i, y, rampa_fine(CREMA, limita(l, .02f, .97f), xc + i, y)); } }
  // basi e casse delle vetrine, con la targa d'ottone
  for (int k = 0; k < VETRINE; ++k) { const Rett v = vetro(k), c{v.x - 9, v.y - 14, v.w + 18, v.h + 24}; auto legno = [&](Rett q, float l) { for (int y = q.y; y < q.y + q.h; ++y) for (int x = q.x; x < q.x + q.w; ++x) t.pixel(x, y, LEGNO.f(limita(l + (onde(float(x) * .05f, float(y) * .45f, 93 + k) - .5f) * .30f - .16f * float(x - q.x) / float(q.w), .04f, .96f))); };
    t.ombra(c.x + c.w / 2 + 4, Y_PAVIMENTO + 3, c.w / 2 + 8, 7, 6); legno({c.x + 3, c.y + c.h, c.w - 6, Y_PAVIMENTO + 2 - c.y - c.h}, .42f); legno({c.x - 4, c.y - 6, c.w + 8, 7}, .74f); legno(c, .60f); legno({c.x - 2, c.y + c.h - 8, c.w + 4, 9}, .76f); t.riempi({c.x - 4, c.y + 1, c.w + 8, 1}, LEGNO[0]); t.riempi({c.x - 2, c.y + c.h + 1, c.w + 4, 1}, LEGNO[0]); t.cornice({v.x - 2, v.y - 2, v.w + 4, v.h + 4}, LEGNO[0]); t.cornice({v.x - 1, v.y - 1, v.w + 2, v.h + 2}, PAGLIA[5]);
    for (int x = v.x + 20; x < v.x + v.w - 20; ++x) for (int y = 0; y < 3; ++y) t.pixel(x, c.y - 6 - y - 3, y == 1 ? LUCE[2] : PAGLIA[3]);                                     // la lampada
    const Rett tg{v.x + 4, c.y + c.h + 8, v.w - 8, 38}; for (int y = 0; y < tg.h; ++y) for (int x = 0; x < tg.w; ++x) t.pixel(tg.x + x, tg.y + y, rampa_fine(PAGLIA, .46f + .20f * std::sin(float(x) * .03f + float(y) * .06f) - .10f * float(y) / float(tg.h) + (grana(x / 6, y, 94) - .5f) * .08f, x, y)); t.cornice(tg, PAGLIA[1]); t.linea(tg.x + 1, tg.y + 1, tg.x + tg.w - 2, tg.y + 1, PAGLIA[7]); for (const int x : {tg.x + 3, tg.x + tg.w - 5}) t.riempi({x, tg.y + 3, 2, 2}, PAGLIA[1]); }
  // pavimento: marmi in prospettiva, una guida rossa, il riflesso delle vetrine che svanisce
  for (int y = Y_PAVIMENTO; y < GIU; ++y) for (int x = 0; x < LARGO; ++x) {
    const float z = 88.f / float(y - Y_PAVIMENTO + 34), X = (float(x) - 480) * z * .034f, Z = z * 9.2f; const int q = int(std::floor(X)) + int(std::floor(Z)); const float ven = onde(X * 2.3f + 40, Z * 3.1f + float(q & 1) * 9, 95), fx = X - std::floor(X), fz = Z - std::floor(Z); float l = (q & 1 ? .50f : .24f) + (std::fabs(ven - .5f) < .03f ? .12f : 0) + (ven - .5f) * .16f + .16f * float(y - Y_PAVIMENTO) / 132; if (fx < .025f || fz < .03f) l = .12f; Px c = rampa_fine(q & 1 ? CREMA : ROCCIA, limita(l * (q & 1 ? .92f : 1.05f), .02f, .9f), x, y);
    const float t0 = float(y - Y_PAVIMENTO) / 132; if (t0 > .42f && t0 < .80f) { const bool or_ = t0 < .445f || t0 > .765f, fr = std::fabs(t0 - .475f) < .007f || std::fabs(t0 - .735f) < .009f; c = or_ ? PAGLIA.f(limita(.45f + (grana(x / 2, y, 96) - .5f) * .3f, 0, .9f)) : fr ? PAGLIA[4] : AUTUNNO.f(limita(.17f + (grana(x, y, 97) - .5f) * .10f + ((x / 14 + (y - Y_PAVIMENTO) / 7) % 2 ? .02f : -.02f), 0, .5f)); }
    else { const float ri = .46f * std::exp(-float(y - Y_PAVIMENTO) / 26.f); if (ri > .03f && float(BAYER[y & 7][x & 7]) < ri * 64) c = OMBRA[4][t.leggi(x, Y_PAVIMENTO - 1 - (y - Y_PAVIMENTO) * 2)]; }
    t.pixel(x, y, c);
  }
  t.filtra({0, Y_PAVIMENTO, LARGO, 2}, OMBRA[5]); (void)giorno;
}
void cristallo(Tela& t, Rett r, bool vicino) {
  const auto& C = chiarore(); for (int k = 0; k < 8; ++k) t.filtra({r.x, r.y + k, r.w, 1}, OMBRA[size_t(std::max(0, 5 - k * 3 / 4))]); for (int k = 0; k < 4; ++k) t.filtra({r.x + k, r.y, 1, r.h}, OMBRA[size_t(4 - k)]);
  for (int y = r.y; y < r.y + r.h; ++y) for (int x = r.x; x < r.x + r.w; ++x) { const int d = (x - r.x) + (y - r.y) * 3 / 5; if ((d > 34 && d < 44) || (d > 49 && d < 52) || (d > r.w + 50 && d < r.w + 58)) t.pixel(x, y, C[t.leggi(x, y)]); }
  if (vicino) { t.cornice({r.x - 1, r.y - 1, r.w + 2, r.h + 2}, LUCE[2]); t.cornice({r.x - 2, r.y - 2, r.w + 4, r.h + 4}, LUCE[1]); }
}
void lente(Tela& t, int X, int Y, int R, int k) {
  std::vector<Px> q(size_t((2 * R + 1) * (2 * R + 1))); for (int y = -R; y <= R; ++y) for (int x = -R; x <= R; ++x) q[size_t((y + R) * (2 * R + 1) + x + R)] = t.leggi(X + int(std::floor(float(x) / float(k) + .5f)), Y + int(std::floor(float(y) / float(k) + .5f)));
  for (int y = -R - 5; y <= R + 5; ++y) for (int x = -R - 5; x <= R + 5; ++x) { const float d = std::hypot(float(x), float(y)); if (d <= float(R)) { Px c = q[size_t((y + R) * (2 * R + 1) + x + R)]; if (d > float(R) - 4 && x + y > 0) c = OMBRA[2][c]; if (d > float(R) * .80f && d < float(R) * .87f && x + y < -R) c = chiarore()[c]; t.pixel(X + x, Y + y, c); } else if (d <= float(R) + 4) t.pixel(X + x, Y + y, PAGLIA.f(limita(.55f - .4f * float(x + y) / float(2 * R), .1f, .95f))); else if (d <= float(R) + 5) t.pixel(X + x, Y + y, NERO); }
  for (int z = R + 4; z < R + 40; ++z) for (int w = -3; w <= 3; ++w) { const int x = X + int(float(z) * .7071f) + w, y = Y + int(float(z) * .7071f) - w; t.pixel(x, y, LEGNO.f(.5f - .12f * float(w))); t.pixel(x + 1, y, LEGNO.f(.5f - .12f * float(w))); }
}
}  // namespace gra
