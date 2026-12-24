#include "doctest.h"

#include <filesystem>
#include <set>

#include "eco/laboratorio.hpp"

using namespace eco;
TEST_CASE("misure: la griglia conta giusto in ogni formato") {
  for (int f = 0; f < NFORMATI; ++f) {
    const Griglia g(FORMATI[f].L, FORMATI[f].A); CHECK(formato_di(g) == f); CHECK(g.N == g.L * g.A); CHECK(g.L * 9 == g.A * 16); CHECK(griglia_di(size_t(g.N)) == g); std::set<int> s; bool giusto = true;
    for (int i = 0; i < g.N; ++i) { giusto = giusto && g.x(i) == i % g.L && g.y(i) == i / g.L && g.settore(i) >= 0 && g.settore(i) < g.NSETTORI; s.insert(g.settore(i)); } CHECK(giusto); CHECK(int(s.size()) == g.NSETTORI);
    for (int k = 0; k < g.NSETTORI; ++k) { const int c = g.centro_settore(k); CHECK(c >= 0); CHECK(c < g.N); }
  }
  CHECK(int(Cella(57599)) == 57599); CHECK(int(Cella(-1)) == -1); CHECK(int(Cella(-2)) == -2);
}
TEST_CASE("misure: ogni scenario nasce in ogni formato") {
  for (const auto& s : SCENARI) for (int f = 0; f < NFORMATI; ++f) {
    const Mondo m = crea({s.chiave, 2, f}); const std::string dove = std::string(s.chiave) + " " + FORMATI[f].chiave; INFO(dove); int terre = 0; for (int i = 0; i < m.N; ++i) terre += terra(m, i); CHECK(terre > m.N / 5); CHECK(terre < m.N);
    if (std::string(s.chiave) != "vuota") { CHECK(m.animali.size() > 40); CHECK(m.animali.size() < size_t(m.proporzione(2500))); } for (const auto& a : m.animali) REQUIRE(percorribile(m, a.cella)); for (int i = 0; i < m.N; ++i) if (m.valle[i] >= 0) REQUIRE(m.scacchi(i, m.valle[i]) <= 1);
  }
}
TEST_CASE("misure: nutrienti, salvataggi e futuro nei formati nuovi") {
  for (const int f : {0, 2, 3}) for (const char* sc : {"riserva", "deriva"}) {
    Mondo m = crea({sc, 4, f}); const double n0 = nutrienti(m) - m.aggiunti + m.tolti; const int giorni = f == 3 ? 24 : 45; for (int g = 0; g < giorni; ++g) avanza(m); const std::string dove = std::string(sc) + " " + FORMATI[f].chiave; INFO(dove);
    CHECK(std::abs(nutrienti(m) - m.aggiunti + m.tolti - n0) < 2e-6 * n0 + .02); Mondo z; std::string e; REQUIRE(sballa(imballa(m), z, e)); CHECK(z.L == m.L); CHECK(z.colonne.size() == size_t(m.NSETTORI)); for (int g = 0; g < 8; ++g) { avanza(m); avanza(z); } CHECK(impronta(m) == impronta(z));
  }
}
TEST_CASE("misure: la testata di un salvataggio si legge senza aprirlo tutto") {
  const std::string file = (std::filesystem::temp_directory_path() / "ecotono-prova-testata.eco").string(); std::string e; const Mondo m = crea({"babele", 9, 2}); REQUIRE(salva(m, file, e)); Testata t; REQUIRE(sbircia(file, t, e)); CHECK(t.scenario == "babele"); CHECK(t.titolo == m.titolo); CHECK(t.seme == 9); CHECK(t.formato == 2); std::filesystem::remove(file); CHECK(!sbircia(file, t, e));
}
TEST_CASE("misure: i mondi nuovi del laboratorio hanno la misura di quello di partenza") {
  const Mondo m = crea({"riserva", 3, 0}); Protocollo p; p.fattore = 0; p.giorni = 10; p.coppie = 2; p.mondi_nuovi = true; const Verbale v = esegui(m, p); CHECK(v.righe[0].controllo < 700); CHECK(v.righe[4].controllo < 900);
}
