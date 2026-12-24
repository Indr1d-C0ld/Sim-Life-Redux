#include <doctest.h>

#include <chrono>
#include <filesystem>
#include <thread>

#include "gioco.hpp"

using namespace eco;
TEST_CASE("disegnare non cambia il mondo") {
  Gioco g; g.nuovo("riserva", 5); g.pausa = true; gra::Tela t; const auto prima = impronta(g.m);
  for (int p = 0; p < int(Pagina::N); ++p) { g.pagina = Pagina(p); g.disegna(t); g.passo(.01); }
  for (int k = 0; k < 4; ++k) { g.st.atlante = std::min(k, 2); g.st.enciclopedia = k; g.st.istituto = std::min(k, 2); g.st.stanza = k; g.st.tavola = k; for (const auto p : {Pagina::Atlante, Pagina::Enciclopedia, Pagina::Istituto, Pagina::Museo}) { g.pagina = p; g.disegna(t); if (p == Pagina::Museo) { g.st.x = 105; g.passo(.01); Ingresso e; e.tipo = Ingresso::Tasto; e.k = K_INVIO; g.ingresso(e); g.disegna(t); g.ingresso(e); } } }
  g.pagina = Pagina::Scoperte; for (int k = 0; k < 3; ++k) for (int c = -1; c < NCATEGORIE; ++c) { g.st.scoperte = k; g.st.categoria = c; g.disegna(t); g.passo(.01); }
  g.pagina = Pagina::Mondo; g.v.carta = true; for (int k = 0; k < int(gra::Velo::N); ++k) { g.v.velo = gra::Velo(k); g.disegna(t); }
  CHECK(impronta(g.m) == prima);
}
TEST_CASE("mani a caso su ogni comando: niente si rompe") {
  Gioco g; gra::Tela t; Caso c{77}; const double t0 = double(clock());
  for (int k = 0; k < 2600 && double(clock()) - t0 < 25.0 * CLOCKS_PER_SEC; ++k) {
    Ingresso e; e.x = c.intero(960); e.y = c.intero(540); const int q = c.intero(10);
    if (q < 3) e.tipo = Ingresso::Muovi; else if (q < 6) { e.tipo = Ingresso::Giu; e.b = c.prova(.9f) ? 1 : 3; } else if (q < 8) e.tipo = Ingresso::Su; else if (q == 8) { e.tipo = Ingresso::Rotella; e.b = c.prova(.5f) ? 1 : -1; } else { e.tipo = Ingresso::Tasto; static const int K[] = {27, 32, 9, 13, '1', '2', '3', '4', '.', 'm', 'f', 'v', 'p', 'e', 'o', 'l', 'c', 'k', 'r', 'i', 'h', 'n', 'g', 't', '+', '-', K_SU, K_GIU, K_SX, K_DX, 'z', 'b', 'j', 'u', 'q', 'y', K_CANC, 'u', K_F2, K_F2, K_F2}; e.k = K[c.intero(41)]; if (c.prova(.2f)) { e.tipo = Ingresso::Testo; e.testo = c.prova(.5f) ? "à" : "x;1"; } }
    g.ingresso(e); g.passo(.03); if (g.pro.giorni > 60) g.pro.giorni = 60; if (k % 3 == 0) g.disegna(t);
    if (k % 40 == 0) { const auto z = g.comandi(); if (!z.empty()) g.premi(z[size_t(c.intero(int(z.size())))]); }
  }
  g.lab.interrompi(); CHECK(!g.m.titolo.empty());
}
static void batti(Gioco& g, int k) { Ingresso e; e.tipo = Ingresso::Tasto; e.k = k; g.ingresso(e); }
static void scrivi_testo(Gioco& g, const char* s) { Ingresso e; e.tipo = Ingresso::Testo; e.testo = s; g.ingresso(e); }
TEST_CASE("due partite uguali disegnano le stesse pagine") {
  Gioco a, b; gra::Tela x, y; for (Gioco* g : {&a, &b}) { g->nuovo("inganno", 4); g->pausa = true; for (int k = 0; k < 61; ++k) avanza(g->m); }
  for (const auto p : {Pagina::Atlante, Pagina::Erbario, Pagina::Voci, Pagina::Museo, Pagina::Istituto, Pagina::Enciclopedia}) for (int s = 0; s < 3; ++s) { for (Gioco* g : {&a, &b}) { g->pagina = p; g->st.atlante = g->st.istituto = g->st.enciclopedia = g->st.stanza = s; } a.disegna(x); b.disegna(y); CAPTURE(int(p)); CAPTURE(s); CHECK(x.dati() == y.dati()); }
}
TEST_CASE("scrivere: un ramo battezzato, una nota, una ricerca, un seme") {
  Gioco g; gra::Tela t; g.nuovo("giardino", 2); g.pausa = true; for (int k = 0; k < 5; ++k) avanza(g.m); const auto premi = [&](const char* n) { g.disegna(t); REQUIRE(g.premi(n)); REQUIRE(g.scrive()); };
  g.pagina = Pagina::Erbario; premi("nome del ramo"); const int r = g.st.ramo; const std::string vecchio = g.m.rami[size_t(r)].nome; for (size_t k = 0; k < 40; ++k) batti(g, K_CANC); batti(g, 'p'); CHECK(g.pagina == Pagina::Erbario); scrivi_testo(g, "Rosa dell'"); scrivi_testo(g, "Età(x)"); g.disegna(t); batti(g, K_INVIO); CHECK_FALSE(g.scrive()); CHECK(std::string(g.m.rami[size_t(r)].nome) == "Rosa dellEtàx");
  premi("nome del ramo"); scrivi_testo(g, "zzz"); batti(g, K_ESC); CHECK(std::string(g.m.rami[size_t(r)].nome) == "Rosa dellEtàx"); CHECK(newick(g.m).find("Rosa") != std::string::npos);
  premi("nome del ramo"); for (int k = 0; k < 40; ++k) batti(g, K_CANC); batti(g, K_INVIO); CHECK(std::string(g.m.rami[size_t(r)].nome) == "Rosa dellEtàx");      // vuoto: rifiutato
  archivia(g.m, {3, 2, 0, "Il primo", "Un testo sulle lepri."}); archivia(g.m, {4, 1, 0, "Il secondo", "Un testo sui fiori."}); g.pagina = Pagina::Istituto; g.st.istituto = 2; premi("cerca"); scrivi_testo(g, "LEPRI"); g.disegna(t); CHECK(g.st.volume == 0); premi("nota"); scrivi_testo(g, "da rileggere"); batti(g, K_INVIO); CHECK(g.m.biblioteca[0].nota == "da rileggere"); REQUIRE(g.premi("Preferisci")); CHECK(g.m.biblioteca[0].preferito == 1);
  g.pagina = Pagina::Nuovo; premi("seme"); batti(g, K_CANC); scrivi_testo(g, "417"); batti(g, K_INVIO); g.disegna(t); REQUIRE(g.premi("Comincia")); CHECK(g.m.seme == 417); CHECK(vecchio.size() > 0);
}
TEST_CASE("al museo si cammina, si esamina, si cambia sala") {
  Gioco g; gra::Tela t; g.nuovo("riserva", 2); g.pausa = true; for (int k = 0; k < 150; ++k) avanza(g.m); g.pagina = Pagina::Museo; g.disegna(t); CHECK(g.st.pezzi >= 6); const double x0 = g.st.x; batti(g, K_DX); for (int k = 0; k < 90; ++k) g.passo(1 / 60.); CHECK(g.st.x > x0 + 100); CHECK(g.st.meta < 0); int passi = 0; for (const auto s : g.suoni()) passi += s == Suono::Passi; CHECK(passi > 2);
  batti(g, K_INVIO); CHECK_FALSE(g.st.oggetto.empty()); g.disegna(t); const auto uno = g.st.oggetto; batti(g, K_DX); CHECK(g.st.oggetto != uno); g.disegna(t); batti(g, K_ESC); CHECK(g.st.oggetto.empty()); CHECK(g.pagina == Pagina::Museo);
  for (int k = 0; k < 4000 && g.st.stanza < 3; ++k) { g.scorri(9, 0); g.passo(1 / 60.); if (k % 40 == 0) g.disegna(t); } CHECK(g.st.stanza == 3); for (int k = 0; k < 9000 && (g.st.stanza > 0 || g.st.campata > 0); ++k) { g.scorri(-9, 0); g.passo(1 / 60.); if (k % 40 == 0) g.disegna(t); } CHECK(g.st.stanza == 0); batti(g, K_ESC); CHECK(g.pagina == Pagina::Mondo);
}
TEST_CASE("una campagna finisce in biblioteca, una prova del giocatore no") {
  Gioco g; gra::Tela t; g.nuovo("vuota", 2); g.pausa = true; g.pro.giorni = 30; g.pro.coppie = 4; g.pagina = Pagina::Istituto; g.st.istituto = 1; g.st.campagna = 3; g.disegna(t); REQUIRE(g.premi("Avvia la campagna")); while (g.lab.lavora() || !g.ha_verbale) { std::this_thread::sleep_for(std::chrono::milliseconds(20)); g.passo(.001); }
  REQUIRE(g.m.biblioteca.size() == 1); CHECK(g.m.biblioteca[0].scritto->campagna == 4); CHECK(g.m.biblioteca[0].scritto->testo.find("4 coppie") != std::string::npos); CHECK(g.m.cronaca.back().tipo == Fatto::Istituto); g.disegna(t);
  g.ha_verbale = false; g.pagina = Pagina::Laboratorio; g.disegna(t); REQUIRE(g.premi("Avvia l'esperimento")); while (g.lab.lavora() || !g.ha_verbale) { std::this_thread::sleep_for(std::chrono::milliseconds(20)); g.passo(.001); } CHECK(g.m.biblioteca.size() == 1);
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
