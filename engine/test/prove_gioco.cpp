#include <doctest.h>

#include <filesystem>

#include "gioco.hpp"

using namespace eco;
TEST_CASE("disegnare non cambia il mondo") {
  Gioco g; g.nuovo("riserva", 5); g.pausa = true; gra::Tela t; const auto prima = impronta(g.m);
  for (int p = 0; p < int(Pagina::N); ++p) { g.pagina = Pagina(p); g.disegna(t); g.passo(.01); }
  g.pagina = Pagina::Mondo; g.v.carta = true; for (int k = 0; k < int(gra::Velo::N); ++k) { g.v.velo = gra::Velo(k); g.disegna(t); }
  CHECK(impronta(g.m) == prima);
}
TEST_CASE("mani a caso su ogni comando: niente si rompe") {
  Gioco g; gra::Tela t; Caso c{77}; const double t0 = double(clock());
  for (int k = 0; k < 2600 && double(clock()) - t0 < 25.0 * CLOCKS_PER_SEC; ++k) {
    Ingresso e; e.x = c.intero(960); e.y = c.intero(540); const int q = c.intero(10);
    if (q < 3) e.tipo = Ingresso::Muovi; else if (q < 6) { e.tipo = Ingresso::Giu; e.b = c.prova(.9f) ? 1 : 3; } else if (q < 8) e.tipo = Ingresso::Su; else if (q == 8) { e.tipo = Ingresso::Rotella; e.b = c.prova(.5f) ? 1 : -1; } else { e.tipo = Ingresso::Tasto; static const int K[] = {27, 32, 9, 13, '1', '2', '3', '4', '.', 'm', 'f', 'v', 'p', 'e', 'o', 'l', 'c', 'k', 'r', 'i', 'h', 'n', 'g', 't', '+', '-', K_SU, K_GIU, K_SX, K_DX}; e.k = K[c.intero(30)]; }
    g.ingresso(e); g.passo(.03); if (g.pro.giorni > 60) g.pro.giorni = 60; if (k % 3 == 0) g.disegna(t);
    if (k % 40 == 0) { const auto z = g.comandi(); if (!z.empty()) g.premi(z[size_t(c.intero(int(z.size())))]); }
  }
  g.lab.interrompi(); CHECK(!g.m.titolo.empty());
}
TEST_CASE("salvare e caricare dal gioco") {
  const std::string d = (std::filesystem::temp_directory_path() / ("ecotono-prova-" + std::to_string(std::uint64_t(clock()) * 7919 + std::uint64_t(time(nullptr))))).string();
  { Gioco g(d); g.nuovo("comuni", 3); for (int k = 0; k < 20; ++k) avanza(g.m); const auto i = impronta(g.m); REQUIRE(g.salva_in("partita1")); g.nuovo("lupo", 1); REQUIRE(g.carica_da("partita1")); CHECK(impronta(g.m) == i); CHECK_FALSE(g.carica_da("partita4")); }
  std::filesystem::remove_all(d);
}
TEST_CASE("l'editor crea specie che vivono e hanno una distanza dalle altre") {
  Mondo m = crea({"riserva", 8}); Caso c{3}; Genoma g = genoma_base(1, c, 0); for (int l = 0; l < 24; ++l) g.a[0][l] = g.a[1][l] = std::uint8_t(255 - g.a[0][l]);
  const int k = crea_specie(m, g, 1, false); REQUIRE(k == int(m.specie.size()) - 1); CHECK(distanza_genetica(g, m.specie[1].prototipo) > 31);
  int dove = 0; for (const auto& a : m.animali) if (a.specie == 1) dove = a.cella; CHECK(interviene(m, Mano::Libera, dove, k, 2)); CHECK(m.specie[size_t(k)].viva > 0); for (int g2 = 0; g2 < 20; ++g2) avanza(m);
}
TEST_CASE("ogni testo dell'interfaccia usa caratteri che esistono") { CHECK(gra::largo("àèéìòù ÀÈÉ «» … · – − ≤ → ♀ ♂ ø") > 40); CHECK(gra::a_capo("una frase abbastanza lunga da andare a capo più volte", 60).size() > 2); }
