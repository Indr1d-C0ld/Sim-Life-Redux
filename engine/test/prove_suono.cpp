#include <doctest.h>

#include <cmath>
#include <vector>

#include "piattaforma/sintesi.hpp"

static void misura_suono(const Voci& v, int segnale, double secondi, float& eff, float& picco, bool& sano) {
  Sintesi s(9); std::vector<float> b(size_t(Sintesi::FREQ * secondi) * 2); const int n = int(b.size() / 2), meta = n / 2;
  s.rendi(b.data(), meta, v); if (segnale >= 0) s.segnale(segnale); s.rendi(b.data() + meta * 2, n - meta, v);
  double q = 0; picco = 0; sano = true; for (size_t k = size_t(meta) * 2; k < b.size(); ++k) { sano = sano && std::isfinite(b[k]); picco = std::max(picco, std::fabs(b[k])); q += double(b[k]) * b[k]; } eff = float(std::sqrt(q / double(b.size() / 2)));
}
TEST_CASE("ogni ambiente si sente, nessuno satura") {
  float Voci::*const Q[] = {&Voci::acqua, &Voci::vento, &Voci::pioggia, &Voci::uccelli, &Voci::fuoco, &Voci::notte, &Voci::gente, &Voci::musica};
  for (const auto q : Q) for (int st = 0; st < 4; st += q == &Voci::musica ? 1 : 4) { Voci v; v.musica = 0; v.stagione = st; v.*q = 1; float e, p; bool ok; misura_suono(v, -1, 12, e, p, ok); CAPTURE(int(q == &Voci::musica)); CAPTURE(e); CAPTURE(p); CHECK(ok); CHECK(e > .0006f); CHECK(p < .9f); }
  Voci tutto; tutto.acqua = tutto.vento = tutto.pioggia = tutto.uccelli = tutto.fuoco = tutto.notte = tutto.gente = 1; float e, p; bool ok; misura_suono(tutto, 6, 12, e, p, ok); CHECK(ok); CHECK(p < .98f); CHECK(e < .30f);
}
TEST_CASE("i sedici segnali suonano, muto è muto") {
  for (int k = 0; k < 16; ++k) { Voci v; v.musica = 0; float e, p; bool ok; misura_suono(v, k, 2.4, e, p, ok); CAPTURE(k); CAPTURE(p); CHECK(ok); CHECK(p > .008f); CHECK(p < .8f); }
  Voci z; z.acqua = z.vento = 1; z.tutto = 0; float e, p; bool ok; misura_suono(z, 6, 4, e, p, ok); CHECK(p < 1e-3f);
}
