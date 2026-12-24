// Alberi: un tronco che si ramifica e una chioma di globi illuminati da nord-ovest, sfrangiata foglia per foglia.
#include <cmath>

#include "gra/figure.hpp"

namespace gra {
namespace {
struct Globo { float x, y, z, r, k; };           // k: schiacciamento verticale
struct Dado { std::uint32_t s; float operator()() { s = s * 1664525u + 1013904223u; return float((s >> 8) & 0xffff) / 65536.f; } };
enum Fase { Gemme, Verde, Colori, Rada, Nuda };

void ramo(Figura& f, float x, float y, float a, float l, float g, int liv, Dado& d, Rampa r, std::vector<Globo>* punte, float stretto = 1) {
  const int n = int(l) + 1; float px = x, py = y;
  for (int k = 0; k < n; ++k) {
    a += (d() - .5f) * .16f; px += std::cos(a); py -= std::sin(a);
    const float sp = std::max(.5f, g * (1 - .45f * float(k) / float(n)));
    for (int u = int(std::floor(px - sp)); u <= int(px + sp); ++u) if (std::fabs(float(u) + .5f - px) <= sp + .2f) { const float t = (float(u) + .5f - px) / (sp + .01f); f.metti(u, int(py), r.f(std::clamp(.52f - .34f * t + (d() - .5f) * .18f, 0.f, .99f))); }
  }
  if (punte && liv <= 1) punte->push_back({px, py, d() * 4 - 2, 0, 1});
  if (liv <= 0) return;
  const int figli = 2 + (d() > .55f);
  for (int k = 0; k < figli; ++k) {
    const float lungo = l * (.62f + .2f * d());      // i dadi si tirano qui e non fra gli argomenti: lì l'ordine lo sceglie il compilatore
    const float verso = a + stretto * (float(k) - float(figli - 1) / 2) * (.75f + .35f * d()) + (d() - .5f) * .3f; ramo(f, px, py, verso, lungo, g * .62f, liv - 1, d, r, punte, stretto);
  }
}

// Chioma: per ogni pixel il globo più vicino all'occhio dà la normale, quindi la luce; ciuffi di due o tre pixel fanno le foglie.
void chioma(Figura& f, const std::vector<Globo>& gl, Rampa r, float base, float buchi, int seme, float mescola_, Rampa altra) {
  std::vector<float> lum(size_t(f.w * f.h), -1);
  for (int y = 0; y < f.h; ++y) for (int x = 0; x < f.w; ++x) {
    const int bx = (x + (y / 2 % 2)) / 2, by = y / 2; const float foglia = grana(bx, by, seme), fine = grana(x, y, seme + 1);
    float zz = -1e9f, l = -1;
    for (const auto& g : gl) {
      const float sfr = 1 + (foglia - .5f) * .34f, dx = (float(x) + .5f - g.x) / (g.r * sfr), dy = (float(y) + .5f - g.y) / (g.r * g.k * sfr), q = dx * dx + dy * dy;
      if (q >= 1) continue;
      const float nz = std::sqrt(1 - q), z = g.z + nz * g.r; if (z < zz) continue;
      zz = z; l = .50f - .34f * dx - .46f * dy + .16f * (nz - .5f) + .04f * g.z / 4;
    }
    if (l < 0 && zz < -1e8f) continue;
    if (foglia * .7f + fine * .3f < buchi) continue;
    lum[size_t(y * f.w + x)] = std::clamp(l + (foglia - .5f) * .30f + (fine - .5f) * .10f + base, .02f, .99f);
  }
  auto L_ = [&](int x, int y) { return f.ha(x, y) ? lum[size_t(y * f.w + x)] : -1.f; };
  for (int y = 0; y < f.h; ++y) for (int x = 0; x < f.w; ++x) {
    float l = L_(x, y); if (l < 0) continue;
    if (L_(x, y + 1) < 0 || L_(x + 1, y) < 0) l *= .45f; else if (L_(x, y - 1) < 0 || L_(x - 1, y) < 0) l = std::min(.99f, l + .08f);
    const Rampa q = grana((x + y / 3) / 3, y / 3, seme + 7) < mescola_ ? altra : r;
    f.metti(x, y, q.f(l));
  }
}
Figura disegna(int sp, int g, int fase, bool neve, int v) {
  using namespace eco;
  static const int W[5] = {0, 46, 32, 34, 46}, H[5] = {0, 50, 54, 50, 44};
  const float c = .30f + .70f * float(g) / 5;    // da alberello a gigante
  Figura f(W[sp] + 14, H[sp] + 16, W[sp] / 2 + 7, H[sp] + 12);
  Dado d{std::uint32_t(sp * 7919 + g * 104729 + v * 1299709 + 17)};
  const float cx = float(f.px) + .5f, suolo = float(f.py);
  const Rampa tr = sp == Betulla ? CREMA : LEGNO;
  if (g == 0) {                                  // germoglio
    for (int k = 0; k < 5; ++k) f.metti(int(cx), int(suolo) - k, LEGNO[3 + k / 2]);
    if (fase != Nuda || sp == Pino) for (int k = 0; k < 9; ++k) { const int x = int(cx) + int(d() * 6) - 3, y = int(suolo) - 3 - int(d() * 6); const Rampa r = sp == Pino ? BOSCO : fase == Colori ? AUTUNNO : FOGLIA; f.metti(x, y, r[6 + int(d() * 3)]); f.metti(x + 1, y + 1, r[3]); }
    return f;
  }
  if (sp == Pino) {
    const float h = float(H[sp]) * c, larg = float(W[sp]) * .5f * (.35f + .65f * c); const int piani = 4 + g;
    for (int y = 0; y < int(h * .28f) + 2; ++y) for (int x = -1; x <= 1; ++x) f.metti(int(cx) + x, int(suolo) - y, LEGNO[x < 0 ? 5 : x ? 1 : 3]);
    for (int p = 0; p < piani; ++p) {            // palchi di rami dal basso in alto: ognuno copre la cima di quello sotto
      const float t = float(p) / float(piani), y0 = suolo - h * (.14f + .72f * t), w = larg * (1 - .86f * t) * (.92f + .16f * d()), al = h * (.28f - .08f * t), sb = (d() - .5f) * 1.6f;
      for (int y = 0; y <= int(al); ++y) {
        const float q = float(y) / al, lw = w * std::pow(q, .8f) + .6f; const int yy = int(y0 - al + float(y));
        for (int x = int(-lw - 1); x <= int(lw + 1); ++x) {
          const float dente = grana(x + 40, p * 5 + v, 33); if (std::fabs(float(x)) > lw - dente * 1.6f + .4f) continue;
          const float fr = float(x) / (lw + .01f); if (q > .72f && dente < (q - .72f) * 2.6f) continue;       // frange che pendono
          float l = .56f - .36f * fr - .34f * q + (grana(x, yy, 34 + v) - .5f) * .28f; if ((x + yy * 2 + p) % 5 == 0) l += .12f; if (q > .82f) l -= .16f;
          Px col = BOSCO.f(std::clamp(l, .02f, .99f)); if (neve && q < .62f && fr < .55f && grana(x, yy, 35) > .25f + q * .7f) col = NEVE.f(std::clamp(.75f - .3f * fr, 0.f, .99f));
          f.metti(int(cx + sb) + x, yy, col);
        }
      }
    }
    f.contorno(BOSCO[0]); return f;
  }
  std::vector<Globo> punte;
  const float h = float(H[sp]) * c, tronco = h * (sp == Betulla ? .46f : sp == Salice ? .34f : .36f), gr = (sp == Quercia ? 3.1f : sp == Salice ? 2.7f : 1.6f) * c + .3f;
  ramo(f, cx, suolo, 1.5708f + (d() - .5f) * .16f, tronco, gr, g >= 3 ? 3 : 2, d, tr, &punte, sp == Betulla ? .62f : 1);
  for (int k = 0; k < 4 && g > 1; ++k) { f.metti(int(cx) - 3 - k % 2 - int(gr), int(suolo), tr[3]); f.metti(int(cx) + 2 + k % 2 + int(gr), int(suolo), tr[1]); f.metti(int(cx) - 2 - int(gr), int(suolo) - 1, tr[4]); }     // radici
  if (sp == Betulla) for (int y = 0; y < int(tronco) + 6; ++y) for (int x = -4; x <= 4; ++x) { const int xx = int(cx) + x, yy = int(suolo) - y; if (f.leggi(xx, yy) && grana(xx / 2, yy, 51 + v) < .20f) f.metti(xx, yy, NERO); }
  if (fase == Nuda) {
    if (neve) for (int y = 1; y < f.h; ++y) for (int x = 0; x < f.w; ++x) if (f.leggi(x, y) && !f.leggi(x, y - 1) && y < int(suolo) - 6 && grana(x, y, 5) > .3f) f.metti(x, y - 1, NEVE[6]);
    return f;
  }
  std::vector<Globo> gl; const float top = suolo - h * .63f;
  if (sp == Quercia) { const float R = float(W[sp]) * .30f * c; gl.push_back({cx, top, 0, R * 1.15f, .85f}); for (int k = 0; k < 9; ++k) { const float a = float(k) * .698f + d(), rr = R * (.72f + .3f * d()); gl.push_back({cx + std::cos(a) * R * .95f, top + std::sin(a) * R * .62f + 1, std::sin(a) * 5 + d() * 3, rr * .72f, .88f}); } }
  else if (sp == Betulla) { const float R = float(W[sp]) * .25f * c; for (int k = 0; k < 9; ++k) { const float t = float(k) / 8; gl.push_back({cx + (d() - .5f) * R * 2.1f * (1.1f - t), suolo - h * (.38f + .52f * t), d() * 4, R * (.95f - .45f * t) * (.8f + .3f * d()), 1.05f}); } }
  else { const float R = float(W[sp]) * .27f * c; for (int k = 0; k < 7; ++k) { const float a = 3.6f + float(k) * .43f; gl.push_back({cx + std::cos(a) * R * 1.05f, suolo - h * .64f + std::sin(a) * R * .42f, d() * 3, R * .72f, .80f}); } gl.push_back({cx, suolo - h * .68f, 2, R, .8f}); }
  if (sp != Salice) for (const auto& q : punte) if (q.y > 4) gl.push_back({q.x, q.y + 1, q.z, (sp == Betulla ? 3.4f : 4.2f) * (.6f + .5f * c), .95f});       // foglie anche in punta ai rami
  Rampa r = FOGLIA, altra = FOGLIA; float base = 0, buchi = 0, mix = 0;
  if (sp == Betulla) base = .12f;
  if (sp == Salice) base = .08f;
  if (fase == Gemme) { base += .16f; buchi = .34f; }
  if (fase == Colori) { r = AUTUNNO; altra = FOGLIA; mix = v % 3 == 0 ? .45f : .12f; base = sp == Betulla ? .30f : sp == Salice ? .16f : -.02f + float(v % 3) * .07f; if (sp == Salice) { r = SECCO; } }
  if (fase == Rada) { r = AUTUNNO; altra = LEGNO; mix = .15f; base = sp == Betulla ? .2f : -.08f; buchi = .58f; }
  if (sp == Salice) {                            // rami piangenti
    const float R = float(W[sp]) * .5f * c * .92f;
    for (int x = int(cx - R); x <= int(cx + R); x += 1) {
      const float u = (float(x) - cx) / R, y0 = suolo - h * (.62f + .26f * std::sqrt(std::max(0.f, 1 - u * u))), l = h * (.34f + .30f * grana(x / 2, v, 61)) * (1 - .25f * u * u);
      if (grana(x, v, 62) < buchi) continue;
      for (int y = 0; y < int(l); ++y) if (y0 + float(y) < suolo - 1) { const float q = float(y) / l; f.metti(x + ((y + x * 3) % 11 == 0), int(y0) + y, r.f(std::clamp(.62f - .25f * u - .36f * q + (grana(x, y / 2, 63) - .5f) * .34f + base * .5f, .03f, .98f))); }
    }
  }
  chioma(f, gl, r, base, buchi, sp * 100 + v * 10, mix, altra);
  if (neve) for (int x = 0; x < f.w; ++x) for (int y = 1, posa = 0; y < f.h && posa < 3; ++y) if (f.leggi(x, y) && y < int(suolo) - 8) { if (grana(x, y, 8) > .2f) f.metti(x, y, NEVE[6 - posa]); ++posa; }
  f.contorno(r.inizio == FOGLIA.inizio ? FOGLIA[0] : LEGNO[0]);
  return f;
}
}  // namespace

const Figura& albero(int specie, int vigore, int giorno, bool neve, int variante) {
  static std::unordered_map<int, Figura> memoria;
  const int an = giorno % eco::GIORNI_ANNO + variante * 2 - 4;   // ogni albero ha il suo calendario
  const int fase = specie == eco::Pino ? Verde : an < 4 ? Nuda : an < 14 ? Gemme : an < 66 ? Verde : an < 82 ? Colori : an < 91 ? Rada : Nuda;
  const int g = std::clamp(vigore < 26 ? 0 : 1 + (vigore - 26) / 46, 0, 5), k = specie | g << 3 | fase << 6 | int(neve) << 9 | variante << 10;
  auto it = memoria.find(k); if (it == memoria.end()) it = memoria.emplace(k, disegna(specie, g, fase, neve, variante)).first;
  return it->second;
}
}  // namespace gra
