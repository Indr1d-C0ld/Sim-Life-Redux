// Il giorno, le statistiche e la cronaca.
#include <cstring>

#include "eco/agenda.hpp"
#include "interno.hpp"

namespace eco {

void annota(Mondo& m, Fatto f, int cella, std::string testo) {
  if (m.cronaca.size() >= CRONACA_MASSIMO) m.cronaca.erase(m.cronaca.begin(), m.cronaca.begin() + long(CRONACA_TAGLIO));
  m.cronaca.push_back({m.giorno, f, Cella(cella), std::move(testo)});
}

// Chi vive su una terra diversa da quella in cui è nato: la prima volta che una specie ci riesce si annota.
static void viaggiatori(Mondo& m) {
  for (const auto& a : m.animali) {
    const int qui = m.massa[a.cella]; if (!qui || !a.natale || qui == a.natale) continue;
    bool gia = false; for (const auto& p : m.passaggi) gia = gia || (p.tipo == Passaggio::Traversata && p.specie == a.specie && p.a == a.natale && p.b == qui);
    if (gia) continue;
    m.passaggi.push_back({Passaggio::Traversata, a.natale, std::uint8_t(qui), 0, a.cella, a.specie, m.giorno});
    annota(m, Fatto::Terra, a.cella, m.specie[size_t(a.specie)].latino + " passa da " + nome_terra(m.seme, a.natale) + " a " + nome_terra(m.seme, qui) + ".");
  }
}

void avanza(Mondo& m) {
  ++m.giorno;
  m.oggi = Campione{};
  m.segni.clear();
  giorno_agenda(m);
  if (m.giorno == 30 && m.scenario == "pestilenza") calamita(m, Calamita::Pestilenza, -1);
  giorno_clima(m);
  giorno_terra(m);
  giorno_suolo(m);
  giorno_fuoco(m);
  giorno_alberi(m);
  giorno_fiori(m);
  giorno_bombi(m);
  giorno_arvicole(m);
  mattino_societa(m);
  giorno_animali(m);
  sera_societa(m);
  sgombera(m);
  giorno_erbario(m);
  giorno_strati(m);
  sera_agenda(m);
  misura(m);
  if (m.giorno % GIORNI_STAGIONE == 0 && !m.in_prova) { riconosci_terre(m); rileva(m); viaggiatori(m); giorno_istituto(m); }
  if (m.giorno % 10 == 0) giorno_scoperte(m);
}

double nutrienti(const Mondo& m) {
  double q = 0;
  for (int i = 0; i < m.N; ++i) q += double(m.erba[i]) + m.minerale[i] + m.lettiera[i] + m.humus[i] + m.carogna[i] + double(N_ALBERO) * m.vigore[i] / 255 * (m.albero[i] != 0) + (m.fiore[i].vivo ? N_FIORE : 0) + double(N_FRUTTO) * m.frutti[i];
  for (const auto& a : m.animali) q += double(a.riserva) + a.beni;
  for (const auto& v : m.villaggi) q += double(v.cibo) + v.legna * N_LEGNA + v.fibre * N_FIBRA;
  for (const auto& k : m.carovane) q += double(k.cibo) + k.legna * N_LEGNA + k.fibre * N_FIBRA;
  for (const auto& e : m.opere) if (e.tipo == Opera::Campo && !e.rudere) q += double(e.crescita) * 3.2f * (.6f + .9f * float(e.resa) / 255);
  return q;
}

static float gini(std::vector<float> x) {
  if (x.size() < 3) return 0;
  std::sort(x.begin(), x.end());
  double s = 0, t = 0;
  for (size_t k = 0; k < x.size(); ++k) { s += x[k]; t += double(x[k]) * double(2 * k + 1); }
  const double n = double(x.size());
  return s > 1e-6 ? float(t / (n * s) - 1) : 0;
}

void misura(Mondo& m) {
  Campione& c = m.oggi;
  c.giorno = m.giorno; c.temperatura = m.clima.temperatura; c.pioggia = m.clima.pioggia;
  int terre = 0, gelate = 0;
  for (int i = 0; i < m.N; ++i) {
    if (!terra(m, i)) continue;
    ++terre; gelate += m.neve[i] > .35f;
    c.erba += m.erba[i]; c.minerale += m.minerale[i]; c.umidita += m.umido[i];
    if (m.albero[i]) { if (m.vigore[i] > 80) ++c.alberi; else ++c.germogli; }
    c.fiori += m.fiore[i].vivo; c.arvicole += m.arvicole[i];
  }
  c.umidita /= float(std::max(1, terre));
  c.mare = m.geo.mare; c.ghiaccio = float(gelate) / float(std::max(1, terre)); for (const auto& r : m.resti) c.fossili += r.stato == 2; for (const auto& r : m.rami) c.rami += r.vive > 0;
  { std::array<std::uint8_t, 256> t{}; for (const auto x : m.massa) t[x] = 1; for (int k = 1; k < 256; ++k) c.terre += t[size_t(k)]; }
  c.bombi = float(m.bombi.size()); c.animali = int(m.animali.size());
  std::vector<std::vector<float>> beni(m.villaggi.size());
  std::vector<const Animale*> civili;
  int esperti = 0, adulti = 0;
  for (const auto& a : m.animali) {
    c.viaggiatori += a.natale && m.massa[a.cella] && m.massa[a.cella] != a.natale;
    if (a.specie < 12) ++c.per_specie[size_t(a.specie)];
    ++c.per_piano[m.specie[size_t(a.specie)].piano];
    if (a.villaggio < 0) continue;
    civili.push_back(&a);
    if (float(a.eta) >= a.t.maturita) {
      beni[size_t(a.villaggio)].push_back(a.beni + .02f);
      float s = 0, x = 0; for (int k = 1; k < int(Mestiere::N); ++k) { s += a.mano[k]; x = std::max(x, a.mano[k]); }
      if (s > 1) { ++adulti; esperti += x / s > .62f; }
    }
  }
  c.civili = int(civili.size());
  double h = 0;
  for (const auto& s : m.specie) if (s.viva > 0 && c.animali) { ++c.specie_vive; const double p = double(s.viva) / c.animali; h -= p * std::log(p); }
  c.diversita = c.animali ? float(std::exp(h)) : 0;
  c.cooperazione = c.specializzazione > 0 ? c.cooperazione / c.specializzazione : 0;
  c.specializzazione = adulti ? float(esperti) / float(adulti) : 0;
  std::uint32_t tec = 0; float gg = 0, gp = 0;
  for (size_t k = 0; k < m.villaggi.size(); ++k) {
    Villaggio& v = m.villaggi[k];
    if (v.finito >= 0) continue;
    ++c.villaggi; c.scorte += v.cibo; tec |= v.noto; c.campi += v.campi;
    v.gini = gini(beni[k]);
    gg += v.gini * float(v.abitanti); gp += float(v.abitanti);
  }
  c.gini = gp > 0 ? gg / gp : 0; c.tecniche = __builtin_popcount(tec);
  for (const auto& e : m.opere) c.opere += !e.rudere && e.villaggio >= 0 && e.tipo != Opera::Campo;
  for (const auto& k : m.carovane) c.carovane += k.viva;
  // le misure costose si rinnovano ogni cinque giorni
  if (m.giorno % 5 && !m.storia.empty()) {
    const Campione& p = m.storia.back();
    c.genotipi = p.genotipi; c.eterozigosi = p.eterozigosi; c.diversita_culturale = p.diversita_culturale; c.omofilia = p.omofilia; c.distanza_lingue = p.distanza_lingue; c.fiducia = p.fiducia; c.patti = p.patti;
  } else {
    c.genotipi = genotipi(m);
    double e = 0; for (const auto& a : m.animali) for (int l = NEUTRO0; l < NLOCI; ++l) e += std::abs(int(a.g.a[0][l]) - int(a.g.a[1][l])) >= 6;
    c.eterozigosi = c.animali ? float(e / (8.0 * c.animali)) : 0;
    Caso q = caso(m, Uso::Nomi, 1);
    float dentro_s = 0, fuori_s = 0, ling = 0, amici = 0, caso_s = 0; int nd = 0, nf = 0, na = 0, nc = 0;
    if (civili.size() > 2) for (int k = 0; k < 500; ++k) {
      const Animale &x = *civili[size_t(q.intero(int(civili.size())))], &y = *civili[size_t(q.intero(int(civili.size())))];
      if (x.id == y.id) continue;
      const float s = somiglianza(x, y);
      if (x.villaggio == y.villaggio) { dentro_s += s; ++nd; } else { fuori_s += s; ling += distanza_lingua(x, y); ++nf; }
      caso_s += s; ++nc;
    }
    std::vector<float> coes(m.villaggi.size(), 0); std::vector<int> cn(m.villaggi.size(), 0);
    for (const auto* a : civili) {
      const Villaggio& v = m.villaggi[size_t(a->villaggio)];
      if (const Animale* capo = v.capo ? trova(m, v.capo) : nullptr) { coes[size_t(a->villaggio)] += somiglianza(*a, *capo); ++cn[size_t(a->villaggio)]; }
      for (const auto& l : a->legame) if (l.forza > .5f) if (const Animale* b = trova(m, l.id)) { amici += somiglianza(*a, *b); ++na; }
    }
    for (size_t k = 0; k < m.villaggi.size(); ++k) m.villaggi[k].coesione = cn[k] ? coes[k] / float(cn[k]) : 0;
    c.diversita_culturale = nf ? 1 - fuori_s / float(nf) : 0;
    c.distanza_lingue = nf ? ling / float(nf) : 0;
    c.omofilia = na && nc ? amici / float(na) - caso_s / float(nc) : 0;
    int nr = 0;
    for (size_t i = 0; i < m.villaggi.size(); ++i) for (size_t j = 0; j < i; ++j) if (m.villaggi[i].finito < 0 && m.villaggi[j].finito < 0) { const Rapporto& r = rapporto(m, int(i), int(j)); if (r.scambi || r.liti || r.patto) { c.fiducia += r.fiducia; ++nr; } c.patti += r.patto; }
    if (nr) c.fiducia /= float(nr);
  }
  if (!m.storia.empty() && m.storia.back().giorno == m.giorno) m.storia.back() = c; else m.storia.push_back(c);
}

std::uint64_t impronta(const Mondo& m) {
  std::uint64_t h = 1469598103934665603ull;
  auto uno = [&](std::uint64_t x) { h = mescola(h ^ x) + 0x9e3779b97f4a7c15ull; };
  auto f = [&](float x) { std::uint32_t b; std::memcpy(&b, &x, 4); uno(b); };
  uno(std::uint64_t(m.giorno)); uno(m.uid);
  for (int i = 0; i < m.N; ++i) { f(m.erba[i]); f(m.minerale[i]); f(m.umido[i]); uno(std::uint64_t(m.albero[i]) | std::uint64_t(m.vigore[i]) << 8 | std::uint64_t(m.fiore[i].vivo) << 16 | std::uint64_t(m.fiore[i].cromo[0]) << 24 | std::uint64_t(m.arvicole[i]) << 32 | std::uint64_t(m.usura[i]) << 40); }
  for (const auto& a : m.animali) { uno(a.id); uno(std::uint64_t(a.cella)); f(a.energia); f(a.beni); uno(a.sapere); for (int k = 0; k < NLOCI; ++k) uno(std::uint64_t(a.g.a[0][k]) << 8 | a.g.a[1][k]); }
  for (const auto& v : m.villaggi) { f(v.cibo); f(v.legna); uno(v.capo); uno(v.noto); }
  for (const auto& b : m.bombi) uno(std::uint64_t(b.cella) << 16 | b.carico);
  for (const auto& p : m.agenda.v) { uno(std::uint64_t(p.id) << 32 | std::uint64_t(p.fatti) << 8 | std::uint64_t(p.sospeso)); f(p.valore); }
  for (const auto& p : m.agenda.prese) { uno(std::uint64_t(p.legge)); f(p.base); f(p.imposta); }
  if (m.in_prova) return h;
  // la memoria della terra e delle piante fa parte dello stato
  f(m.geo.mare); f(m.geo.calore); uno(m.uid_pianta);
  for (const auto& c : m.colonne) for (int k = 0; k < c.n; ++k) uno(std::uint64_t(c.s[k].al) << 32 | std::uint64_t(c.s[k].spesso) << 8 | std::uint64_t(c.s[k].tipo));
  for (const auto& r : m.resti) uno(std::uint64_t(r.id) << 16 | std::uint64_t(r.qualita) << 8 | r.stato);
  for (const auto& r : m.rami) uno(std::uint64_t(r.vive) << 32 | std::uint64_t(r.madre) << 8 | r.forma);
  for (const auto& a : m.animali) { f(a.sviluppo); for (const auto& r : a.voce) for (const auto v : r) uno(v); }
  return h;
}

}  // namespace eco
