// L'icona del programma: una lepre dei villaggi contro il sole, al margine del bosco. È disegnata a ogni misura, non rimpicciolita:
// a sedici pixel le orecchie si accorciano e il busto sale, perché si riconosca lo stesso.
#include <cmath>
#include <utility>

#include "gra/figure.hpp"

namespace gra {
Tela emblema(int lato) {
  const int N = std::clamp(lato, 16, 256); const float n = float(N); Tela t(N, N);
  for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) {
    const float u = float(x) / n, v = float(y) / n, g = grana(x, y, 3) - .5f, scacco = (x + y) % 2 ? .25f : -.25f;
    const float colle = .50f + .07f * std::sin(u * 5.2f + .6f) - .05f * u, bosco = .60f + .035f * std::sin(u * 9 + 2), prato = .69f + .03f * std::sin(u * 4 + 1);
    Px c = v < .30f ? ONDA[int(std::lround(2 + v * 11 + scacco))] : v < .44f ? CREMA[int(std::lround(2 + (v - .30f) * 20 + scacco))] : LUCE[1];
    if (v < .30f && v > .24f && (x + y) % 2) c = CREMA[1];
    if (v > colle) c = ACQUA[int(std::lround(6 - (v - colle) * 14 + scacco))];
    if (v > bosco) c = BOSCO[int(std::lround(3 + g * 2 + scacco))];
    if (v > prato) c = PRATO[int(std::lround(5.5f + (v - prato) * 9 + g * 3))];
    t.pixel(x, y, c);
  }
  t.disco(N * 47 / 100, N * 36 / 100, N * 32 / 100, LUCE[2]);
  if (N >= 24) for (const auto& [x, k] : {std::pair{.10f, .56f}, {.93f, .52f}}) {              // due abeti, a gradoni
    const int cx = int(x * n), base = N * 72 / 100, alto = int(k * n), larga = std::max(2, N / 9);
    for (int y = 0; y < alto; ++y) { const float q = float(y) / float(alto), gradone = q * 4 - std::floor(q * 4); const int l = int(float(larga) * (.25f + .75f * q) * (.55f + .45f * gradone)); for (int d = -l; d <= l; ++d) t.pixel(cx + d, base - alto + y, BOSCO[d < -l / 3 ? 4 : d > l / 3 ? 1 : 2]); }
    t.riempi({cx - N / 64, base, std::max(1, N / 32), N / 20}, LEGNO[1]);
  }
  Aspetto a; a.taglia = .267f; a.zampe = .62f; a.orecchie = N < 32 ? .30f : .46f; a.coda = .22f; a.muso = .376f; a.pelo = .478f; a.tinta = .34f; a.chiaro = N < 32 ? .8f : .62f; a.disegno = .278f; a.civile = true; a.veste = 0;
  const int cento = N >= 48 ? 172 : N >= 32 ? 164 : N >= 24 ? 158 : 152;      // quanto scende il busto
  Figura f = ritratto(a, N * 3, N * 178 / 100, 48); if (N >= 48) f.contorno(NERO); t.figura(f, N * 47 / 100, N * cento / 100);
  if (N >= 48) for (int x = 0; x < N; ++x) { const int h = int(grana(x, 7, 5) * n * .07f); for (int y = 0; y < h; ++y) t.pixel(x, N - 1 - y, PRATO[y == h - 1 ? 10 : 7]); }
  const float r = n * .19f;                        // angoli tondi
  for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) {
    const float dx = std::max({r - float(x) - .5f, float(x) + .5f - n + r, 0.f}), dy = std::max({r - float(y) - .5f, float(y) + .5f - n + r, 0.f}), d = std::sqrt(dx * dx + dy * dy);
    if (d > r) t.pixel(x, y, VUOTO); else if (N >= 32 && (d > r - 1 || x == 0 || y == 0 || x == N - 1 || y == N - 1)) t.pixel(x, y, BOSCO[0]);
  }
  return t;
}
}  // namespace gra
