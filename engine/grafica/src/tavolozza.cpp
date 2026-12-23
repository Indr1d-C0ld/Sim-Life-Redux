#include <cmath>

#include "gra/tela.hpp"

namespace gra {
std::array<std::array<Px, 256>, BUI> OMBRA;
std::array<Px, 256> SPENTO, VELO;
std::array<std::array<Px, 256>, 12> TINTA;
const std::uint8_t BAYER[8][8] = {{0, 32, 8, 40, 2, 34, 10, 42}, {48, 16, 56, 24, 50, 18, 58, 26}, {12, 44, 4, 36, 14, 46, 6, 38}, {60, 28, 52, 20, 62, 30, 54, 22},
                                  {3, 35, 11, 43, 1, 33, 9, 41}, {51, 19, 59, 27, 49, 17, 57, 25}, {15, 47, 7, 39, 13, 45, 5, 37}, {63, 31, 55, 23, 61, 29, 53, 21}};
namespace {
struct C { float r, g, b; };
C da(std::uint32_t x) { return {float((x >> 16) & 255), float((x >> 8) & 255), float(x & 255)}; }
std::uint32_t a(C c) { auto q = [](float v) { return std::uint32_t(std::clamp(v + .5f, 0.f, 255.f)); }; return q(c.r) << 16 | q(c.g) << 8 | q(c.b); }
C misto(C x, C y, float t) { return {x.r + (y.r - x.r) * t, x.g + (y.g - x.g) * t, x.b + (y.b - x.b) * t}; }
void rampa(Tavolozza& t, Rampa r, std::initializer_list<std::uint32_t> punti) {
  const std::vector<std::uint32_t> p(punti);
  for (int k = 0; k < r.n; ++k) { const float x = float(k) / float(r.n - 1) * float(p.size() - 1); const int i = std::min(int(x), int(p.size()) - 2); t.rgb[size_t(r.inizio + k)] = a(misto(da(p[size_t(i)]), da(p[size_t(i + 1)]), x - float(i))); }
}
float dista(C x, C y) {                          // distanza pesata sulla sensibilità dell'occhio
  const float m = (x.r + y.r) / 2, dr = x.r - y.r, dg = x.g - y.g, db = x.b - y.b;
  return (2 + m / 256) * dr * dr + 4 * dg * dg + (2 + (255 - m) / 256) * db * db;
}
Tavolozza BASE_;
}  // namespace

Tavolozza tavolozza_base() {
  Tavolozza t;
  t.rgb[VUOTO] = 0x000000; t.rgb[NERO] = 0x10131a;
  rampa(t, PRATO, {0x16302c, 0x24503a, 0x3b7440, 0x5f9845, 0x8fb850, 0xc2d76a});
  rampa(t, SECCO, {0x3a3325, 0x655534, 0x8f7c44, 0xb8a55a, 0xdccd84});
  rampa(t, BOSCO, {0x0d2029, 0x14363a, 0x1f5148, 0x337056, 0x56926a});
  rampa(t, FOGLIA, {0x12291f, 0x1f4a2c, 0x356d35, 0x5b9440, 0x93bd56});
  rampa(t, AUTUNNO, {0x351820, 0x6b2b22, 0xa84a26, 0xd87c2e, 0xf0b84a});
  rampa(t, TERRA, {0x1f1a1d, 0x3b2c2a, 0x5d4436, 0x836246, 0xad8a62});
  rampa(t, ROCCIA, {0x1d2029, 0x363b47, 0x585d66, 0x82857f, 0xb4b3a4});
  rampa(t, SABBIA, {0x6b5840, 0x9a8157, 0xc9ad76, 0xecd9a3});
  rampa(t, NEVE, {0x5f7396, 0x8fa6c4, 0xc3d3e2, 0xf6fafa});
  rampa(t, ACQUA, {0x0d1c36, 0x143352, 0x1e4f70, 0x2f7189, 0x56999b, 0x8cc2b0});
  rampa(t, ONDA, {0x1e4f70, 0x215574, 0x2a6681, 0x3a7e90, 0x4b8f97, 0x3a7e90, 0x2a6681, 0x1e4f70});
  rampa(t, RIVO, {0x2f7189, 0x3a7e90, 0x4f949b, 0x79b5ae, 0xb4dccd, 0x79b5ae, 0x4f949b, 0x3a7e90});
  rampa(t, LEGNO, {0x221817, 0x46302a, 0x6e4c37, 0x99704c, 0xc49a6c});
  rampa(t, PAGLIA, {0x4a3626, 0x7d5f35, 0xb48e48, 0xddbd6c, 0xf3e0a0});
  rampa(t, COTTO, {0x3a1c22, 0x6b2f2c, 0xa04a38, 0xc9714e, 0xe6a37a});
  rampa(t, PELO_LEPRE, {0x2d2320, 0x574235, 0x85694e, 0xb0926c, 0xd7bf98});
  rampa(t, PELO_ROSSO, {0x34161a, 0x6e2c1f, 0xa84a22, 0xd8762f, 0xf2ad62});
  rampa(t, PELO_BRUNO, {0x1b1416, 0x33241f, 0x54392b, 0x7a563c, 0xa17c58});
  rampa(t, PELO_GRIGIO, {0x1d1f28, 0x383c47, 0x5e636c, 0x8b8f92, 0xbcbdb8});
  rampa(t, CREMA, {0x7b6b5e, 0xb5a28a, 0xe0d2b6, 0xfbf5e2});
  rampa(t, ROSA, {0x8f4a52, 0xc97a78, 0xefb1a4});
  const std::uint32_t fi[12] = {0xc9d2dc, 0xffffff, 0xd9a520, 0xffe14d, 0xb02035, 0xf0503f, 0x6a3a9c, 0xa974e0, 0xc8528f, 0xf79ac2, 0x3350b8, 0x74a2f5};
  for (int k = 0; k < 12; ++k) t.rgb[size_t(FIORI.inizio + k)] = fi[k];
  rampa(t, FUOCO, {0x9c2413, 0xd9481c, 0xf98a24, 0xffc846, 0xfff0a0});
  rampa(t, LUCE, {0xe89a3a, 0xffc95c, 0xfff2b8});
  const std::uint32_t st[12] = {0xc8413b, 0x3f78c9, 0xe0a42e, 0x4fa35a, 0x9a5bc0, 0xe57a3c, 0x3fa9a8, 0xd86a9d, 0x8a9a3a, 0x6c6fd0, 0xb98a5a, 0xd8d3c4};
  for (int k = 0; k < 12; ++k) t.rgb[size_t(STEMMI.inizio + k)] = st[k];
  const std::uint32_t ui[21] = {0x12161f, 0x1b212d, 0x262e3d, 0x3a4457, 0x566178, 0x7f8aa0, 0xb3bccb, 0xdbe0e6, 0xffffff, 0x6fbf73, 0xa8e08a, 0xd9a441, 0xffd873, 0xc4524d, 0xff8a78, 0x4f86c6, 0x8fc1f0, 0xa783d8, 0x5fc4c0, 0xe58a4b, 0xe79ac0};
  for (int k = 0; k < 21; ++k) t.rgb[size_t(UI0 + k)] = ui[k];
  rampa(t, {UI_SCALA, 8}, {0x1c1f45, 0x3b3377, 0x7a3a86, 0xb84a78, 0xe5705a, 0xf6a34d, 0xfbdc7a});
  rampa(t, {UI_DIV, 9}, {0x3a6fc4, 0x7fa8dc, 0xc9d3dc, 0xe8b078, 0xd0662c});
  const std::uint32_t se[6] = {0xc9922a, 0x2f9e6a, 0x7d5fd0, 0xe0634a, 0x3f86d8, 0xc45c9c};
  for (int k = 0; k < 6; ++k) t.rgb[size_t(UI_SERIE + k)] = se[k];
  return t;
}

Px vicino(std::uint32_t rgb, int da_, int a_) {
  const C c = da(rgb); float meglio = 1e12f; int k = da_;
  for (int i = da_; i < a_; ++i) if (!(i >= ONDA.inizio && i < RIVO.inizio + RIVO.n) && !(i >= FUOCO.inizio && i < FUOCO.inizio + FUOCO.n)) { const float d = dista(c, da(BASE_.rgb[size_t(i)])); if (d < meglio) { meglio = d; k = i; } }
  return Px(k);
}

void prepara_colori() {
  static bool fatto = false; if (fatto) return; fatto = true;
  BASE_ = tavolozza_base();
  for (int l = 0; l < BUI; ++l) for (int i = 0; i < 256; ++i) {
    const bool acceso = (i >= FUOCO.inizio && i < LUCE.inizio + LUCE.n) || i >= UI0 || i == VUOTO;
    if (!l || acceso) { OMBRA[size_t(l)][size_t(i)] = Px(i); continue; }
    // la notte toglie rosso prima del verde e del blu, e appiattisce i contrasti verso un blu profondo
    const float n = float(l) / float(BUI - 1);
    C c = da(BASE_.rgb[size_t(i)]);
    c = {c.r * (1 - .86f * n), c.g * (1 - .76f * n), c.b * (1 - .55f * n)};
    c = misto(c, {14, 22, 44}, .22f * n);
    OMBRA[size_t(l)][size_t(i)] = vicino(a(c));
  }
  for (int i = 0; i < 256; ++i) {
    const C c = da(BASE_.rgb[size_t(i)]); const float g = .3f * c.r + .59f * c.g + .11f * c.b;
    SPENTO[size_t(i)] = i >= UI0 ? Px(i) : vicino(a(misto(misto(c, {g, g, g}, .45f), {24, 30, 42}, .45f)));
    VELO[size_t(i)] = vicino(a(misto(c, {22, 28, 40}, .80f)), 1, UI_BORDO2);
    for (int k = 0; k < 12; ++k) TINTA[size_t(k)][size_t(i)] = vicino(a(misto(c, da(BASE_.rgb[size_t(STEMMI.inizio + k)]), .38f)));
  }
}

Tavolozza tavolozza_viva(double secondi, float stagione, float grigio) {
  prepara_colori();
  Tavolozza t = BASE_;
  auto scorre = [&](Rampa r, double passo) { const int s = int(secondi / passo) % r.n; for (int k = 0; k < r.n; ++k) t.rgb[size_t(r.inizio + k)] = BASE_.rgb[size_t(r.inizio + (k + r.n - s) % r.n)]; };
  scorre(ONDA, .24); scorre(RIVO, .11);
  const int s = int(secondi / .09); for (int k = 0; k < FUOCO.n; ++k) t.rgb[size_t(FUOCO.inizio + k)] = BASE_.rgb[size_t(FUOCO.inizio + std::clamp(k + int(trita(k, s) % 3) - 1, 0, FUOCO.n - 1))];
  // primavera fresca, estate calda, autunno dorato, inverno azzurro: spostamenti piccoli, che si passano il testimone
  static const C G[4] = {{1.00f, 1.03f, .98f}, {1.05f, 1.02f, .92f}, {1.06f, .98f, .90f}, {.94f, .98f, 1.08f}};
  const int q = int(stagione) % 4; const float f = stagione - std::floor(stagione);
  const C g = misto(G[q], G[(q + 1) % 4], std::clamp((f - .5f) * 2, 0.f, 1.f) * .5f + (f > .5f ? 0 : 0));
  for (int i = 1; i < UI0; ++i) {
    C c = da(t.rgb[size_t(i)]); const float l = .3f * c.r + .59f * c.g + .11f * c.b;
    c = {c.r * g.r, c.g * g.g, c.b * g.b};
    if (!(i >= FUOCO.inizio && i < LUCE.inizio + LUCE.n)) { c = misto(c, {l * .92f, l * .97f, l * 1.05f}, .34f * grigio); c = {c.r * (1 - .13f * grigio), c.g * (1 - .11f * grigio), c.b * (1 - .06f * grigio)}; }
    t.rgb[size_t(i)] = a(c);
  }
  return t;
}
}  // namespace gra
