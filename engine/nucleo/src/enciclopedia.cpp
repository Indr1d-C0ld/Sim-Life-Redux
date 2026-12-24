// Rilievi periodici e ciò che se ne ricava: areali, sovrapposizioni, relazioni osservate, comunità locali scomparse.
#include "interno.hpp"

namespace eco {
const char* const NOME_MANTO[int(Manto::N)] = {"mare", "lago", "fiume", "rupe", "neve", "suolo nudo", "prateria", "querce", "pini", "betulle", "salici", "bosco giovane", "campi", "villaggio", "cenere"};
const char* const NOME_RELAZIONE[int(Legami::N)] = {"uccide", "pascola", "bruca germogli di", "mangia i frutti di", "mangia i fiori di", "visita", "porta polline a", "mangia carogne", "soccorre", "contagia"};

// Tabella a indirizzo con 512 posti: contare un incontro costa sempre lo stesso.
void incontra(Mondo& m, Legami tipo, int a, int b, int quanti) {
  if (m.in_prova) return;
  if (m.relazioni.size() != 512) m.relazioni.assign(512, Relazione{});
  size_t k = size_t(mescola((std::uint64_t(tipo) << 40) ^ (std::uint64_t(std::uint16_t(a)) << 20) ^ std::uint64_t(std::uint16_t(b))) & 511);
  for (int giri = 0; giri < 40; ++giri, k = (k + 1) & 511) {
    Relazione& r = m.relazioni[k];
    if (!r.piena) { r = {std::int16_t(a), std::int16_t(b), tipo, 1, {}, quanti, m.giorno, m.giorno}; return; }
    if (r.a == a && r.b == b && r.tipo == tipo) { r.n += quanti; r.ultima = m.giorno; return; }
  }
}

Manto manto(const Mondo& m, int i) {
  switch (m.acqua[i]) { case Acqua::Mare: return Manto::Mare; case Acqua::Lago: return Manto::Lago; case Acqua::Fiume: return Manto::Fiume; default: break; }
  if (m.opera[i] >= 0) { const auto& e = m.opere[size_t(m.opera[i])]; if (!e.rudere) return e.tipo == Opera::Campo ? Manto::Campo : Manto::Villaggio; }
  if (m.quota[i] >= RUPE) return Manto::Rupe;
  if (m.cenere[i]) return Manto::Cenere;
  if (m.albero[i]) return m.vigore[i] > 80 ? Manto(int(Manto::Quercia) + m.albero[i] - 1) : Manto::Giovane;
  if (m.neve[i] > .6f && m.quota[i] > .6f) return Manto::Neve;
  return m.erba[i] > .16f ? Manto::Prato : Manto::Nudo;
}

void rileva(Mondo& m) {
  auto r = std::make_shared<Rilievo>(); r->misure = m.oggi; r->misure.giorno = m.giorno; r->geo = m.geo; r->epoca = std::uint8_t(epoca(m));
  for (auto* v : {&r->quota, &r->manto, &r->placca, &r->massa}) v->resize(size_t(m.N));
  for (int i = 0; i < m.N; ++i) {
    r->quota[size_t(i)] = std::uint8_t(limita(m.quota[i]) * 255 + .5f); r->manto[size_t(i)] = std::uint8_t(manto(m, i)); r->placca[size_t(i)] = m.placca[i]; r->massa[size_t(i)] = m.massa[i];
    if (m.fiore[i].vivo) r->piante.push_back({Cella(i), std::int16_t(m.fiore[i].ramo)});
  }
  for (const auto& a : m.animali) if (a.vivo) r->animali.push_back({a.cella, a.specie});
  if (!m.rilievi.empty() && m.rilievi.back()->misure.giorno == m.giorno) m.rilievi.pop_back();
  m.rilievi.push_back(std::move(r));
  // sessantaquattro tavole: poi si toglie quella che lascia il vuoto più piccolo, mai la prima né le ultime otto
  if (m.rilievi.size() > 64) {
    size_t via = 1; int meno = 1 << 30; for (size_t k = 1; k + 8 < m.rilievi.size(); ++k) { const int v = m.rilievi[k + 1]->misure.giorno - m.rilievi[k - 1]->misure.giorno; if (v < meno) { meno = v; via = k; } }
    m.rilievi.erase(m.rilievi.begin() + std::ptrdiff_t(via));
  }
}

std::vector<std::uint8_t> presenza(const Rilievo& r, bool piante, int chi, int scala, const std::vector<Specie>& s) {
  const Griglia m = r.griglia(); const int w = (m.L + scala - 1) / scala, h = (m.A + scala - 1) / scala; std::vector<std::uint8_t> v(size_t(w * h), 0);
  for (const auto& p : piante ? r.piante : r.animali) if (p.chi == chi || (chi < 0 && !piante && size_t(p.chi) < s.size() && s[size_t(p.chi)].piano == -1 - chi)) v[size_t(m.x(p.cella) / scala + m.y(p.cella) / scala * w)] = 1;
  return v;
}
Areale areale(const Rilievo& a, const Rilievo& b, bool piante, int chi, int raggio) {
  const Griglia m = a.griglia(); Areale q; q.cella.assign(size_t(m.N), 0);
  auto segna = [&](const Rilievo& r, int bit) { for (const auto& p : piante ? r.piante : r.animali) if (p.chi == chi) disco(m, p.cella, raggio, [&](int j) { q.cella[size_t(j)] |= std::uint8_t(bit); }); };
  segna(a, 1); segna(b, 2); for (const auto c : q.cella) { q.persi += c == 1; q.nuovi += c == 2; q.comuni += c == 3; } return q;
}
float sovrapposti(const Rilievo& r, int a, int b, int scala) {
  static const std::vector<Specie> nessuna; const auto x = presenza(r, false, a, scala, nessuna), y = presenza(r, false, b, scala, nessuna); int e = 0, o = 0;
  for (size_t k = 0; k < x.size(); ++k) { e += x[k] && y[k]; o += x[k] || y[k]; } return o ? float(e) / float(o) : 0;
}

// Una comunità locale è perduta quando un manto occupava almeno otto celle del settore e per un anno intero non ne occupa più nessuna.
std::vector<Perduto> mondi_perduti(const Mondo& m) {
  std::vector<const Rilievo*> v; if (m.rilievi.size() < 2 || m.giorno < GIORNI_ANNO) return {}; for (const auto& r : m.rilievi) if (r != m.rilievi.front() && r->misure.giorno > m.giorno - GIORNI_ANNO - 30) v.push_back(r.get());
  return v.empty() ? std::vector<Perduto>{} : mondi_perduti(*m.rilievi.front(), v);
}
std::vector<Perduto> mondi_perduti(const Rilievo& a, const std::vector<const Rilievo*>& dopo) {
  const Griglia m = a.griglia(); std::vector<Perduto> v; std::vector<std::array<int, int(Manto::N)>> x(size_t(m.NSETTORI)), y(size_t(m.NSETTORI)); std::vector<std::vector<std::pair<int, int>>> chi(size_t(m.NSETTORI));
  for (int i = 0; i < m.N; ++i) { ++x[size_t(m.settore(i))][a.manto[size_t(i)]]; for (const auto* b : dopo) ++y[size_t(m.settore(i))][b->manto[size_t(i)]]; }
  for (const auto& p : a.animali) { auto& c = chi[size_t(m.settore(p.cella))]; auto k = std::find_if(c.begin(), c.end(), [&](const auto& q) { return q.first == p.chi; }); if (k == c.end()) c.push_back({p.chi, 1}); else ++k->second; }
  for (int s = 0; s < m.NSETTORI; ++s) for (int k = int(Manto::Lago); k < int(Manto::Cenere); ++k) {
    if (k == int(Manto::Nudo) || k == int(Manto::Neve) || k == int(Manto::Fiume)) continue;
    if (x[size_t(s)][size_t(k)] < 8 || y[size_t(s)][size_t(k)]) continue;
    int sp = -1, q = 0; for (const auto& [c, n] : chi[size_t(s)]) if (n > q) { q = n; sp = c; }
    v.push_back({std::int16_t(s), Manto(k), std::int16_t(x[size_t(s)][size_t(k)]), std::int16_t(sp)});
  }
  std::stable_sort(v.begin(), v.end(), [](const Perduto& p, const Perduto& q) { return p.celle > q.celle; }); return v;
}
}  // namespace eco
