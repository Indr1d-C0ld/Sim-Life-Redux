// Terra, erbario, voci, crescita, rilievi e istituto: le regole aggiunte dalla versione 49.
#include <cstring>
#include <map>
#include <set>

#include "doctest.h"
#include "eco/laboratorio.hpp"
#include "eco/mondo.hpp"
using namespace eco;

static Mondo corri(const char* sc, std::uint32_t seme, int giorni) { Mondo m = crea({sc, seme}); for (int g = 0; g < giorni; ++g) avanza(m); return m; }
static double saldo(const Mondo& m) { return nutrienti(m) - m.aggiunti + m.tolti; }

TEST_CASE("la terra che si muove tiene la contabilità dei nutrienti") {
  for (const char* sc : {"deriva", "ponte", "climi"}) {
    Mondo m = crea({sc, 4}); m.regole.deriva = 400; m.regole.ciclo = 100; const double prima = saldo(m); const auto quota0 = m.quota; int mare0 = 0, mare1 = 1 << 30; for (const auto q : m.acqua) mare0 += q == Acqua::Mare;
    for (int g = 0; g < 460; ++g) { avanza(m); int q = 0; for (const auto x : m.acqua) q += x == Acqua::Mare; mare1 = std::min(mare1, q); }
    CAPTURE(sc); CHECK(std::fabs(saldo(m) - prima) < .02); float su = 0, giu = 0; for (int i = 0; i < m.N; ++i) { su = std::max(su, m.quota[i] - quota0[i]); giu = std::min(giu, m.quota[i] - quota0[i]); }
    CHECK(su > .05f); CHECK(giu < -.005f); if (std::string(sc) != "deriva") CHECK(mare1 < mare0 - 300); CHECK(m.geo.eruzioni > 0);
    for (const auto& a : m.animali) CHECK((terra(m, a.cella) || guado(m, a.cella)));
  }
}
TEST_CASE("con le leggi della terra a zero la terra sta ferma") {
  Mondo m = crea({"riserva", 6}); const auto q = m.quota; const auto a = m.acqua; for (int g = 0; g < 130; ++g) avanza(m);
  CHECK(std::memcmp(q.v.data(), m.quota.v.data(), q.v.size() * 4) == 0); CHECK(a.v == m.acqua.v); CHECK(m.geo.eruzioni == 0);
}
TEST_CASE("strati in ordine, fossili sotto uno strato più recente") {
  const Mondo m = corri("riserva", 8, 420); int fossili = 0;
  for (const auto& c : m.colonne) { REQUIRE(c.n >= 1); REQUIRE(c.n <= NSTRATI); for (int k = 0; k < c.n; ++k) { REQUIRE(c.s[k].dal <= c.s[k].al); if (k) REQUIRE(c.s[k].dal >= c.s[k - 1].al); } }
  for (const auto& r : m.resti) if (r.stato == 2) { ++fossili; REQUIRE(r.sepolto >= r.morto); REQUIRE(r.fossile >= r.sepolto + 30); REQUIRE(r.fossile <= m.giorno); CHECK(profondita(m, r) > 0); }
  MESSAGE(fossili << " fossili in 420 giorni"); CHECK(fossili > 25); CHECK(m.oggi.fossili == fossili); CHECK(m.resti.size() <= 420);
}
TEST_CASE("la cenere è dello stesso giorno in ogni settore che raggiunge") {
  Mondo m = corri("riserva", 3, 40); int dove = 0; for (int i = 0; i < m.N; ++i) if (terra(m, i) && m.distanza(i, m.N / 2 + m.L / 2) < m.distanza(dove, m.N / 2 + m.L / 2)) dove = i;
  const int g = m.giorno; calamita(m, Calamita::Eruzione, dove); int q = 0; for (const auto& c : m.colonne) { const Strato& s = c.s[c.n - 1]; q += s.tipo == Roccia::Cenere && s.dal == g; } CHECK(q >= 10); CHECK(q < m.NSETTORI / 2);
}
TEST_CASE("erbario: ogni pianta ha un ramo, le madri vengono prima delle figlie, un ramo nuovo ha la forma ripetuta") {
  const Mondo m = corri("giardino", 5, 260); std::vector<int> vive(m.rami.size(), 0); int conosciute = 0;
  for (int i = 0; i < m.N; ++i) if (const Fiore& p = m.fiore[i]; p.vivo) { REQUIRE(p.id > 0); REQUIRE(size_t(p.ramo) < m.rami.size()); ++vive[p.ramo]; const Pianta* q = pianta(m, p.id); REQUIRE(q); CHECK(q->cella == i); CHECK(q->morta < 0); CHECK(q->ramo == p.ramo); if (q->madre) { CHECK(q->madre < q->id); if (const Pianta* ma = pianta(m, q->madre)) { ++conosciute; CHECK(ma->nata <= q->nata); } } }
  int nuovi = 0; std::set<std::string> nomi; for (size_t k = 0; k < m.rami.size(); ++k) { const Ramo& r = m.rami[k]; CHECK(vive[k] == r.vive); CHECK(int(r.madre) <= int(k)); CHECK(r.forma == forma_di(r.cromo)); CHECK(nomi.insert(r.nome).second); if (r.madre) { ++nuovi; CHECK(r.forma != m.rami[size_t(r.madre - 1)].forma); CHECK(r.nato >= m.rami[size_t(r.madre - 1)].nato); } }
  MESSAGE(m.rami.size() << " rami, " << nuovi << " nati qui, " << conosciute << " piante vive con la madre nel registro"); CHECK(nuovi > 5); CHECK(conosciute > 50);
  const std::string n = newick(m); CHECK(std::count(n.begin(), n.end(), '(') == std::count(n.begin(), n.end(), ')')); CHECK(n.substr(n.size() - 2) == ";\n"); const std::string c = erbario_csv(m); CHECK(size_t(std::count(c.begin(), c.end(), '\n')) == m.piante.size() + 1);
}
TEST_CASE("chi mente perde credito, chi dice il vero lo guadagna") {
  Mondo m = crea({"inganno", 2}); long bugie = 0, sviati = 0, aiuti = 0, gridi = 0; for (int g = 0; g < 240; ++g) { avanza(m); bugie += m.oggi.falsi; sviati += m.oggi.sviati; aiuti += m.oggi.aiuti; gridi += m.oggi.gridi; }
  double bugiardi = 0, sinceri = 0; int nb = 0, ns = 0; for (const auto& a : m.animali) for (int k = 0; k < NCREDITI; ++k) if (a.noto_a[k]) if (const Animale* b = trova(m, a.noto_a[k])) { if (b->mentito) { bugiardi += a.credito[k]; ++nb; } else { sinceri += a.credito[k]; ++ns; } }
  MESSAGE(gridi << " richiami, " << bugie << " falsi, " << sviati << " sviati, " << aiuti << " soccorsi; fiducia nei bugiardi " << bugiardi / std::max(1, nb) << ", nei sinceri " << sinceri / std::max(1, ns));
  CHECK(gridi > 1000); CHECK(bugie > 20); CHECK(sviati > 20); CHECK(nb > 5); CHECK(bugiardi / nb < sinceri / ns - 8);
}
TEST_CASE("senza richiami nessuno chiama; il senso dei timbri si accorda con l'uso") {
  Mondo m = crea({"inganno", 3}); m.regole.voci = 0; for (int g = 0; g < 20; ++g) { avanza(m); CHECK(m.oggi.gridi == 0); } m.regole.voci = 200;
  double prima = 0, dopo = 0; for (int g = 0; g < 200; ++g) { avanza(m); if (g < 20) prima += m.oggi.intesa / 20; if (g >= 180) dopo += m.oggi.intesa / 20; } MESSAGE("intesa " << prima << " → " << dopo); CHECK(dopo > prima); CHECK(dopo > .75);
}
TEST_CASE("chi mangia di più diventa adulto prima; a legge spenta conta l'età") {
  for (const float legge : {0.f, 100.f}) {
    Mondo m = crea({"riserva", 12}); m.regole.ontogenesi = legge; for (int g = 0; g < 80; ++g) avanza(m); int diversi = 0, n = 0;
    for (const auto& a : m.animali) if (a.nato > 0 && a.eta > 2 && float(a.eta) < a.t.maturita) { ++n; diversi += std::fabs(a.sviluppo - float(a.eta) / a.t.maturita) > .01f; CHECK(a.sviluppo >= 0); CHECK(a.sviluppo <= 1); }
    CHECK(n > 30); if (legge > 0) CHECK(diversi > n / 2); else CHECK(diversi == 0);
  }
}
TEST_CASE("rilievi: uno a stagione, la copia li condivide, al massimo sessantaquattro") {
  Mondo m = corri("vuota", 1, 121); CHECK(m.rilievi.size() == 5); const Mondo k = m; CHECK(k.rilievi[2].get() == m.rilievi[2].get());
  for (int q = 0; q < 90; ++q) { m.giorno += 30; rileva(m); } CHECK(m.rilievi.size() <= 64); CHECK(m.rilievi.front()->misure.giorno == 0); for (size_t q = 1; q < m.rilievi.size(); ++q) CHECK(m.rilievi[q]->misure.giorno > m.rilievi[q - 1]->misure.giorno);
}
TEST_CASE("areali, sovrapposizioni e comunità perdute") {
  const Griglia m; Rilievo a, b; for (auto* r : {&a, &b}) for (auto* v : {&r->quota, &r->manto, &r->placca, &r->massa}) v->assign(size_t(m.N), std::uint8_t(Manto::Prato));
  a.animali = {{0, 1}, {5, 1}, {700, 1}, {3, 2}}; b.animali = {{5, 1}, {900, 1}}; const Areale q = areale(a, b, false, 1); CHECK(q.comuni == 1); CHECK(q.persi == 2); CHECK(q.nuovi == 1);
  CHECK(sovrapposti(a, 1, 2, 1) == doctest::Approx(0)); CHECK(sovrapposti(a, 1, 2, 10) == doctest::Approx(.5));
  for (int y = 0; y < 3; ++y) for (int x = 0; x < 4; ++x) a.manto[size_t(x + y * m.L)] = std::uint8_t(Manto::Quercia); const auto p = mondi_perduti(a, {&b}); REQUIRE(p.size() == 1); CHECK(p[0].settore == 0); CHECK(p[0].manto == Manto::Quercia); CHECK(p[0].celle == 12); CHECK(p[0].specie == 1);
}
TEST_CASE("le ipotesi dell'istituto indicano leggi ed esiti che esistono") {
  std::map<int, int> per; for (const auto& h : IPOTESI) { ++per[h.autore]; CHECK((h.segno == 1 || h.segno == -1)); bool f = false, e = false; for (const auto& x : fattori()) f = f || std::string(x.chiave) == h.fattore; for (const auto& x : ESITI) e = e || std::string(x.chiave) == h.esito; CAPTURE(h.titolo); CHECK(f); CHECK(e); }
  CHECK(per.size() == size_t(NATURALISTI));
}
TEST_CASE("i salvataggi portano con sé terra, erbario e biblioteca") {
  Mondo m = corri("deriva", 2, 130); archivia(m, {m.giorno, 2, 0, "Prova", "Testo di prova."}); m.biblioteca.back().nota = "da rileggere"; m.biblioteca.back().preferito = 1;
  Mondo n; std::string e; REQUIRE(sballa(imballa(m), n, e)); CHECK(impronta(n) == impronta(m)); CHECK(n.rilievi.size() == m.rilievi.size()); CHECK(n.biblioteca.back().nota == "da rileggere"); CHECK(n.biblioteca.back().scritto->testo == "Testo di prova."); CHECK(n.resti.size() == m.resti.size());
  for (int g = 0; g < 25; ++g) { avanza(m); avanza(n); } CHECK(impronta(n) == impronta(m)); CHECK(imballa(n) == imballa(m));
}
TEST_CASE("chi incontra chi: conti e date stanno insieme") {
  Mondo m = crea({"riserva", 6}); int pascoli = 0; for (int g = 0; g < 40; ++g) { avanza(m); int e = 0; for (const auto& r : m.relazioni) if (r.piena && r.tipo == Legami::Erba) e += r.n; CHECK(e >= pascoli); CHECK(e - pascoli <= int(m.animali.size()) + 400); pascoli = e; }
  int piene = 0; for (const auto& r : m.relazioni) if (r.piena) { ++piene; CHECK(r.n > 0); CHECK(r.prima <= r.ultima); CHECK(r.ultima <= m.giorno); CHECK(r.prima >= 0); } CHECK(piene > 20); CHECK(pascoli > 1000);
}
