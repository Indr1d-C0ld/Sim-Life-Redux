// Costanti e aiuti condivisi dai moduli del nucleo.
#pragma once
#include "eco/mondo.hpp"

namespace eco {
// Contenuto di nutrienti delle varie forme. L'unità è una cella di erba piena.
constexpr float N_ALBERO = 1.2f, N_FIORE = .04f, N_FRUTTO = .25f, N_LEGNA = .2f, N_FIBRA = .1f;
constexpr float ENERGIA = 2.6f;                    // energia ricavata da un'unità di nutrienti vegetali
constexpr float TRATTIENE = .12f;                  // quota di ciò che si mangia che resta nel corpo

inline float maschera(float x, float ottimo, float largo) { const float d = (x - ottimo) / largo; return mat::exp(-d * d); }
inline void al_suolo(Mondo& m, int i, float n) { m.lettiera[i] += n; }
// preleva nutrienti minerali dalla cella, al massimo quanti ce ne sono
inline float preleva(Mondo& m, int i, float n) { const float q = std::min(n, m.minerale[i]); m.minerale[i] -= q; return q; }
inline float qui(const std::vector<float>& f, int i) { return f.empty() ? 1.f : f[size_t(i)]; }      // un moltiplicatore locale dell'agenda
void cade_cenere(Mondo& m, int cella, float raggio);        // uno strato di cenere, lo stesso giorno, sui settori attorno
template <class F> void vicini(const Griglia& g, int i, F f) {
  const int x = g.x(i), y = g.y(i);
  for (int d = 1; d < 9; ++d) if (g.dentro(x + DX[d], y + DY[d])) f(x + DX[d] + (y + DY[d]) * g.L);
}
template <class F> void disco(const Griglia& g, int i, int r, F f) {
  const int x = g.x(i), y = g.y(i);
  for (int v = std::max(0, y - r); v <= std::min(g.A - 1, y + r); ++v)
    for (int u = std::max(0, x - r); u <= std::min(g.L - 1, x + r); ++u) if ((u - x) * (u - x) + (v - y) * (v - y) <= r * r + r) f(u + v * g.L);
}
}  // namespace eco
