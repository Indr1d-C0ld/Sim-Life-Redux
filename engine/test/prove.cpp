#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest.h>

#include <map>

#include "eco/laboratorio.hpp"

using namespace eco;
static Mondo corsa(const char* sc, std::uint32_t seme, int giorni) { Mondo m = crea({sc, seme}); for (int g = 0; g < giorni; ++g) avanza(m); return m; }

TEST_CASE("stesso seme, stesso mondo; seme diverso, mondo diverso") {
  const Mondo a = corsa("riserva", 11, 160), b = corsa("riserva", 11, 160), c = corsa("riserva", 12, 160);
  CHECK(impronta(a) == impronta(b));
  CHECK(impronta(a) != impronta(c));
}
TEST_CASE("i nutrienti si spostano, non nascono e non spariscono") {
  for (const auto& s : SCENARI) {
    Mondo m = crea({s.chiave, 5});
    const double n0 = nutrienti(m);
    for (int g = 0; g < 150; ++g) avanza(m);
    INFO(s.chiave);
    CHECK(std::abs(nutrienti(m) - n0 - m.aggiunti + m.tolti) < 2e-3 * std::max(1.0, n0 / 1000));
    for (int i = 0; i < m.N; ++i) { REQUIRE(m.erba[i] >= -1e-4f); REQUIRE(m.minerale[i] >= -1e-3f); REQUIRE(m.lettiera[i] >= -1e-3f); REQUIRE(m.umido[i] >= 0); REQUIRE(m.umido[i] <= 1); }
  }
}
TEST_CASE("anche gli interventi tengono la contabilità dei nutrienti") {
  Mondo m = corsa("riserva", 7, 60);
  const double n0 = nutrienti(m) - m.aggiunti + m.tolti;
  Caso c{99};
  for (int k = 0; k < 300; ++k) interviene(m, Mano(c.intero(int(Mano::N))), c.intero(m.N), c.intero(6), c.intero(4));
  for (int k = 0; k < int(Calamita::N); ++k) { calamita(m, Calamita(k), -1); for (int g = 0; g < 8; ++g) avanza(m); }
  CHECK(std::abs(nutrienti(m) - n0 - m.aggiunti + m.tolti) < .05);
}
TEST_CASE("salvare e ricaricare non cambia il futuro") {
  Mondo a = corsa("valli", 3, 130), b; std::string e;
  auto d = imballa(a);
  REQUIRE_MESSAGE(sballa(d, b, e), e);
  CHECK(impronta(a) == impronta(b));
  for (int g = 0; g < 70; ++g) { avanza(a); avanza(b); }
  CHECK(impronta(a) == impronta(b));
  CHECK(a.cronaca.size() == b.cronaca.size());
  d[d.size() / 2] ^= 1; CHECK_FALSE(sballa(d, b, e)); CHECK(e == "il file è danneggiato");
  d.resize(10); CHECK_FALSE(sballa(d, b, e));
}
TEST_CASE("un trattamento nullo non ha effetto: le coppie restano identiche") {
  const Mondo m = corsa("comuni", 2, 40);
  Protocollo p; p.fattore = 0; p.controllo = 100; p.trattamento = 100; p.giorni = 30; p.coppie = 3;
  const Verbale v = esegui(m, p);
  for (const auto& r : v.righe) { CHECK(r.pari == 3); CHECK(r.p == 1.f); CHECK(r.differenza == 0.f); }
}
TEST_CASE("il risultato di un esperimento non dipende dal numero di fili") {
  const Mondo m = corsa("comuni", 2, 40);
  Protocollo p; p.controllo = 100; p.trattamento = 20; p.giorni = 25; p.coppie = 4;
  p.fili = 1; const Verbale a = esegui(m, p); p.fili = 7; const Verbale b = esegui(m, p);
  for (size_t k = 0; k < a.righe.size(); ++k) { CHECK(a.righe[k].differenza == b.righe[k].differenza); CHECK(a.righe[k].basso == b.righe[k].basso); }
}
TEST_CASE("permutazioni e intervalli") {
  CHECK(permutazioni({1, 1, 1, 1, 1, 1, 1, 1}) == doctest::Approx(2. / 256));       // otto segni concordi
  CHECK(permutazioni({1, -1, 1, -1}) == 1.f);
  const auto [b, a] = intervallo({5, 5, 5, 5}, 1); CHECK(b == 5.f); CHECK(a == 5.f);
  // sotto l'ipotesi nulla i falsi allarmi al 5% devono essere circa il 5%
  Caso c{2024}; int falsi = 0; for (int k = 0; k < 600; ++k) { std::vector<float> d(10); for (auto& x : d) x = c.normale(); falsi += permutazioni(d) <= .05f; }
  CHECK(falsi > 12); CHECK(falsi < 54);
}
TEST_CASE("eredità mendeliana: 1 · 2 · 1") {
  Mondo m; m.regole.mutazione = 0; Genoma e; for (auto& x : e.a[0]) x = 0; for (auto& x : e.a[1]) x = 200;
  int conta[3] = {}; Caso c{5};
  for (int k = 0; k < 8000; ++k) { const Genoma f = incrocia(m, e, e, c); ++conta[(f.a[0][3] > 0) + (f.a[1][3] > 0)]; }
  CHECK(conta[0] / 8000. == doctest::Approx(.25).epsilon(.08)); CHECK(conta[1] / 8000. == doctest::Approx(.5).epsilon(.05)); CHECK(conta[2] / 8000. == doctest::Approx(.25).epsilon(.08));
}
TEST_CASE("geni dello stesso cromosoma viaggiano insieme, tranne gli scambi") {
  Mondo m; m.regole.mutazione = 0; m.regole.incrocio = 0; Genoma e; for (auto& x : e.a[0]) x = 0; for (auto& x : e.a[1]) x = 200;
  Caso c{6}; int insieme = 0, lontani = 0;
  for (int k = 0; k < 4000; ++k) { const Genoma f = incrocia(m, e, e, c); insieme += (f.a[0][0] > 0) == (f.a[0][7] > 0); lontani += (f.a[0][0] > 0) == (f.a[0][8] > 0); }
  CHECK(insieme == 4000); CHECK(lontani / 4000. == doctest::Approx(.5).epsilon(.08));
}
TEST_CASE("distanza genetica di SimLife: 24 byte, otto gradini l'uno") {
  Genoma a, b; for (auto& f : a.a) for (auto& x : f) x = 0; for (auto& f : b.a) for (auto& x : f) x = 255;
  CHECK(distanza_genetica(a, a) == 0); CHECK(distanza_genetica(a, b) == 192); CHECK(distanza_genetica(b, a) == 192);
  Genoma d = a; d.a[0][IMMUNE_A] = d.a[1][IMMUNE_A] = 255; CHECK(distanza_genetica(a, d) == 0);      // le difese non contano
}
TEST_CASE("il mondo nasce giocabile") {
  for (const auto& s : SCENARI) for (std::uint32_t seme = 1; seme < 4; ++seme) {
    const Mondo m = crea({s.chiave, seme}); int terre = 0, fiumi = 0;
    for (int i = 0; i < m.N; ++i) { terre += terra(m, i); fiumi += m.acqua[i] == Acqua::Fiume; }
    INFO(s.chiave, " seme ", seme); CHECK(terre > m.N / 5); if (std::string(s.chiave) != "arcipelago") CHECK(fiumi > 40);
    for (const auto& a : m.animali) { REQUIRE(a.cella >= 0); REQUIRE(a.cella < m.N); REQUIRE(percorribile(m, a.cella)); }
    if (std::string(s.chiave) != "vuota") CHECK(m.animali.size() > 200);
  }
}
TEST_CASE("i fiumi scendono sempre") {
  const Mondo m = crea({"riserva", 9});
  for (int i = 0; i < m.N; ++i) if (m.valle[i] >= 0) { int j = i, passi = 0; while (m.valle[j] >= 0 && passi < m.N) { j = m.valle[j]; ++passi; } REQUIRE(passi < m.N); }
}
TEST_CASE("nessuno occupa celle impossibili e gli id restano ordinati") {
  Mondo m = crea({"riserva", 21});
  for (int g = 0; g < 200; ++g) { avanza(m); std::uint32_t prima = 0; for (const auto& a : m.animali) { REQUIRE(a.id > prima); prima = a.id; REQUIRE(a.vivo); REQUIRE(a.cella >= 0); REQUIRE(a.cella < m.N); REQUIRE(a.energia > -4); if (a.villaggio >= 0) REQUIRE(m.villaggi[size_t(a.villaggio)].finito < 0); } }
}
TEST_CASE("le leggi agiscono") {
  Mondo a = crea({"riserva", 4}), b = crea({"riserva", 4});
  for (const auto& l : LEGGI) if (std::string(l.chiave) == "predazione") applica_legge(b, l, 0);
  int pa = 0, pb = 0; for (int g = 0; g < 60; ++g) { avanza(a); avanza(b); pa += a.oggi.predati; pb += b.oggi.predati; }
  CHECK(pa > 20); CHECK(pb == 0);
  std::map<std::string, int> chiavi; for (const auto& l : LEGGI) { ++chiavi[l.chiave]; CHECK(l.min < l.max); } CHECK(chiavi.size() == LEGGI.size());
}
TEST_CASE("una tecnica muore con chi la conosce, salvo la scrittura") {
  Mondo m = corsa("comuni", 6, 30);
  Villaggio* v = nullptr; for (auto& w : m.villaggi) if (w.finito < 0 && w.abitanti > 5) { v = &w; break; } REQUIRE(v);
  const int chi = int(v - m.villaggi.data());
  auto dimentica = [&] { for (auto& a : m.animali) a.sapere &= ~(1u << CERAMICA); };
  dimentica(); m.villaggi[size_t(chi)].noto |= 1u << CERAMICA; m.villaggi[size_t(chi)].archivio = 0; m.regole.invenzione = 0; mattino_societa(m);
  CHECK(((m.villaggi[size_t(chi)].noto >> CERAMICA) & 1) == 0); CHECK(((m.villaggi[size_t(chi)].perse >> CERAMICA) & 1) != 0);
  dimentica(); m.villaggi[size_t(chi)].archivio = 1u << CERAMICA; mattino_societa(m); CHECK(((m.villaggi[size_t(chi)].noto >> CERAMICA) & 1) != 0);
}
TEST_CASE("le schede delle scoperte hanno tutte una fonte") { CHECK(SCHEDE.size() == 28); for (const auto& s : SCHEDE) { CHECK(std::string(s.nome).size() > 4); const std::string f = s.fonte; bool anno = false; for (size_t k = 0; k + 3 < f.size(); ++k) anno |= (f[k] == '1' || f[k] == '2') && std::isdigit(f[k + 1]) && std::isdigit(f[k + 2]) && std::isdigit(f[k + 3]); CHECK(anno); } }

TEST_CASE("la pestilenza arriva al trentesimo giorno, si allarga e poi si spegne") {
  int estese = 0;
  for (std::uint32_t seme = 1; seme <= 4; ++seme) {
    Mondo m = crea({"pestilenza", seme}); int punta = 0, toccati = 0;
    for (int g = 0; g < 110; ++g) {
      avanza(m); if (m.giorno == 29) { int n = 0; for (const auto& a : m.animali) n += a.morbo == 1 || a.morbo == 2; CHECK(n < 60); }
      if (m.giorno == 30) { bool detto = false; for (const auto& e : m.cronaca) detto = detto || (e.giorno == 30 && e.tipo == Fatto::Morbo); CHECK(detto); }
      if (m.giorno > 30) { int n = 0; for (const auto& a : m.animali) n += a.morbo == 1 || a.morbo == 2; punta = std::max(punta, n); }
    }
    for (const auto& a : m.animali) toccati += a.morbo != 0; MESSAGE("seme " << seme << ": punta " << punta << " malati insieme, " << toccati << " su " << m.animali.size() << " toccati al giorno 110"); estese += punta > 100;
  }
  CHECK(estese >= 3);
}

// Le regioni che un animale può percorrere a piedi: per ogni cella il numero della sua, −1 se non si passa.
static std::vector<int> regioni(const Mondo& m, std::vector<int>& grandezza) {
  std::vector<int> z(size_t(m.N), -1); grandezza.clear();
  for (int i = 0; i < m.N; ++i) {
    if (z[size_t(i)] >= 0 || !terra(m, i) || !percorribile(m, i)) continue;
    std::vector<int> p{i}; const int n = int(grandezza.size()); z[size_t(i)] = n;
    for (size_t k = 0; k < p.size(); ++k) for (int d = 1; d < 9; ++d) { const int x = m.x(p[k]) + DX[d], y = m.y(p[k]) + DY[d], j = x + y * m.L; if (m.dentro(x, y) && z[size_t(j)] < 0 && (terra(m, j) || m.acqua[j] == Acqua::Fiume) && percorribile(m, j)) { z[size_t(j)] = n; p.push_back(j); } }
    grandezza.push_back(int(p.size()));
  }
  return z;
}
TEST_CASE("la geografia di ogni scenario mantiene ciò che il testo promette") {
  for (std::uint32_t seme = 1; seme <= 5; ++seme) {
    CAPTURE(seme); std::vector<int> g;
    { const Mondo m = crea({"valli", seme}); const auto z = regioni(m, g); std::array<int, 2> n{}, casa{-1, -1}; for (const auto& a : m.animali) if (a.specie == 0) { const int lato = m.x(a.cella) >= m.L / 2; ++n[size_t(lato)]; casa[size_t(lato)] = z[size_t(a.cella)]; } CHECK(n[0] > 200); CHECK(n[1] > 200); CHECK(casa[0] != casa[1]); }
    { const Mondo m = crea({"arcipelago", seme}); regioni(m, g); int isole = 0; for (const int q : g) isole += q > 250; CHECK(isole >= 4); }
    { const Mondo m = crea({"babele", seme}); std::array<int, 3> n{}; for (const auto& a : m.animali) if (a.specie == 0) ++n[size_t(std::min(2, m.x(a.cella) * 3 / m.L))]; for (const int q : n) CHECK(q > 100); }
    { const Mondo m = crea({"comuni", seme}); int prato = 0; for (int i = 0; i < m.N; ++i) prato += terra(m, i) && !m.albero[i] && std::hypot(double(m.x(i) - m.L / 2), double(m.y(i) - m.A / 2)) < 38; CHECK(prato > 2600); }
    { Mondo m = crea({"ponte", seme}); std::array<int, 2> n{}, casa{-1, -1}; auto z = regioni(m, g); for (const auto& a : m.animali) if (a.specie == 0) { const int lato = m.x(a.cella) >= m.L / 2; ++n[size_t(lato)]; casa[size_t(lato)] = z[size_t(a.cella)]; } CHECK(n[0] > 120); CHECK(n[1] > 120); CHECK(casa[0] != casa[1]);
      m.animali.clear(); m.regole.voci = 0; for (int k = 0; k < 420; ++k) avanza(m); int uniti = 0; for (const auto& p : m.passaggi) uniti += p.tipo == Passaggio::Ponte; CHECK(uniti >= 1); for (int k = 0; k < 240; ++k) avanza(m); int divisi = 0; for (const auto& p : m.passaggi) divisi += p.tipo == Passaggio::Distacco; CHECK(divisi >= 1); }
    { Mondo m = crea({"climi", seme}); int prima = 0, dopo = 0; for (int i = 0; i < m.N; ++i) prima += terra(m, i); m.animali.clear(); for (int k = 0; k < 440; ++k) avanza(m); for (int i = 0; i < m.N; ++i) dopo += terra(m, i); CHECK(dopo > prima + 700); }
    for (const auto& s : SCENARI) { const Mondo m = crea({s.chiave, seme}); int t = 0; for (int i = 0; i < m.N; ++i) t += terra(m, i); CAPTURE(s.chiave); CHECK(t > m.N * 45 / 100); }
  }
}
