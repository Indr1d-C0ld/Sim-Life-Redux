#include <doctest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

#include "gioco.hpp"
#include "gra/medaglie.hpp"

using namespace eco;
static std::string cartella_prova() { static int n = 0; return (std::filesystem::temp_directory_path() / ("ecotono-registro-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "-" + std::to_string(++n))).string(); }
static std::string leggi_file(const std::string& n) { std::ifstream f(n, std::ios::binary); std::ostringstream s; s << f.rdbuf(); return s.str(); }

TEST_CASE("le medaglie: nomi, testi e icone tutti diversi, soglie in ordine") {
  std::set<std::string> nomi, testi; std::set<std::vector<gra::Px>> icone;
  for (int k = 0; k < NMEDAGLIE; ++k) {
    const std::string n = nome_medaglia(k), q = testo_medaglia(k); CHECK_FALSE(n.empty()); CHECK(q.size() > 8); CHECK(q.find('#') == std::string::npos); nomi.insert(n); testi.insert(q); const int c = categoria_medaglia(k); CHECK((c >= 0 && c < NCATEGORIE));
    const gra::Figura f = gra::medaglia(k); REQUIRE(f.w == gra::LATO_MEDAGLIA); REQUIRE(f.h == gra::LATO_MEDAGLIA); icone.insert(f.d); int pieni = 0; std::set<gra::Px> colori; for (const auto p : f.d) if (p) { ++pieni; colori.insert(p); } CHECK(pieni > 1200); CHECK(colori.size() >= 9);
  }
  CHECK(nomi.size() == size_t(NMEDAGLIE)); CHECK(testi.size() == size_t(NMEDAGLIE)); CHECK(icone.size() == size_t(NMEDAGLIE));
  for (const auto& s : SERIE) for (int q = 1; q < 4; ++q) CHECK(s.soglia[q] > s.soglia[q - 1]);
}
TEST_CASE("il registro guarda e non tocca; quello che conta torna con il mondo") {
  Mondo m = crea({"riserva", 6}), n = m; Registro r; r.comincia(m, true); double nati = 0, morti = 0, gridi = 0; int massimo = 0;
  for (int k = 0; k < 60; ++k) { avanza(m); avanza(n); r.giorno(m); r.premia(m); nati += m.oggi.nati; morti += m.oggi.morti; gridi += m.oggi.gridi; massimo = std::max(massimo, int(m.oggi.animali)); }
  CHECK(impronta(m) == impronta(n)); CHECK(r.conti[size_t(Conto::Giorni)] == 60); CHECK(r.conti[size_t(Conto::Nati)] == nati); CHECK(r.conti[size_t(Conto::Morti)] == morti); CHECK(r.conti[size_t(Conto::Gridi)] == gridi); CHECK(r.primati[size_t(Primato::Animali)].v == massimo);
  CHECK(r.conti[size_t(Conto::Partite)] == 1); CHECK(r.mondi.at(m.titolo).volte == 1); CHECK(r.mondi.at(m.titolo).giorni == 60); CHECK(r.quanti(Insieme::Scenari) == 1); CHECK(r.medaglie[0].ha); CHECK(r.medaglie[0].dove.seme == 6);
  // un mondo caricato non regala il suo passato
  Registro v; v.comincia(m); avanza(m); v.giorno(m); CHECK(v.conti[size_t(Conto::Giorni)] == 1); CHECK(v.conti[size_t(Conto::Partite)] == 0); CHECK(v.conti[size_t(Conto::Villaggi)] <= 3); CHECK(v.conti[size_t(Conto::Rami)] <= 3);
}
TEST_CASE("il registro si scrive e si rilegge uguale; le righe rovinate si saltano") {
  Mondo m = crea({"giardino", 3}); Registro r; r.comincia(m, true); for (int k = 0; k < 25; ++k) { avanza(m); r.giorno(m); } r.somma(Conto::Calamita, 2); r.segna(Insieme::Calamita, 5); r.compi(NomeProprio, m); r.premia(m); REQUIRE(r.prese() >= 1);
  const std::string s = r.testo(); Registro q; REQUIRE(q.leggi(s)); CHECK(q.testo() == s); CHECK(q.prese() == r.prese()); CHECK_FALSE(q.mutato); CHECK(q.premia(m).empty());      // ciò che è già preso non si prende due volte
  Registro z; CHECK_FALSE(z.leggi("")); CHECK_FALSE(z.leggi("altro\nconto giorni 5\n"));
  CHECK(z.leggi("ecotono-registro 1\nconto giorni -5\nconto nati nan\nconto morti 1e99\nconto ignoto 4\nmedaglia s99.9 - 1 1 x\nmedaglia i-3 - 1 1 x\nmedaglia\nprimato animali\nmondo a b c\ninsieme scenari 99999999999\nconto predati 12\n")); CHECK(z.conti[size_t(Conto::Predati)] == 12); CHECK(z.conti[size_t(Conto::Giorni)] == 0); CHECK(z.conti[size_t(Conto::Nati)] == 0); CHECK(z.conti[size_t(Conto::Morti)] == 0); CHECK(z.prese() == 0); CHECK(z.quanti(Insieme::Scenari) == 0);
  Caso c{5}; for (int k = 0; k < 400; ++k) { std::string g = s; for (int j = 0; j < 6; ++j) { const size_t dove = size_t(c.intero(int(g.size()))); if (c.prova(.5f)) g[dove] = char(c.intero(256)); else g.erase(dove, size_t(c.intero(30))); } Registro w; if (w.leggi(g)) { for (const double v : w.conti) CHECK((v >= 0 && v < 1e15)); (void)w.csv(); (void)w.testo(); } }
}
TEST_CASE("le imprese: da zero, smentita dalle ceneri, quattro climi") {
  Mondo m = crea({"vuota", 1}); Registro r; r.comincia(m, true); const auto ha = [&](int k) { return r.medaglie[size_t(NSERIE * 4 + k)].ha; };
  m.giorno = 1; m.oggi.animali = 99; r.giorno(m); CHECK_FALSE(ha(DaZero)); m.giorno = 2; m.oggi.animali = 100; r.giorno(m); CHECK(ha(DaZero));
  REQUIRE_FALSE(m.specie.empty()); auto& s = m.specie[0]; s.massimo = 300; s.viva = 9; m.giorno = 3; r.giorno(m); s.viva = 199; m.giorno = 4; r.giorno(m); CHECK_FALSE(ha(DalleCeneri)); s.viva = 200; m.giorno = 5; r.giorno(m); CHECK(ha(DalleCeneri));
  m.oggi.villaggi = 10; m.oggi.liti = 0; for (int k = 0; k < GIORNI_ANNO - 1; ++k) { ++m.giorno; r.giorno(m); } CHECK_FALSE(ha(AnnoDiPace)); m.oggi.liti = 1; ++m.giorno; r.giorno(m); m.oggi.liti = 0; for (int k = 0; k < GIORNI_ANNO - 1; ++k) { ++m.giorno; r.giorno(m); } CHECK_FALSE(ha(AnnoDiPace)); ++m.giorno; r.giorno(m); CHECK(ha(AnnoDiPace));
  for (int k = 0; k < 11; ++k) r.segna(Insieme::Veli, k + 1); r.premia(m); CHECK(ha(UndiciVeli)); CHECK_FALSE(ha(SeiPiaghe));
}
TEST_CASE("nel gioco: l'avviso, la bacheca, il file nella cartella") {
  const std::string d = cartella_prova(); gra::Tela t; const auto tasto = [](Gioco& g, int k) { Ingresso e; e.tipo = Ingresso::Tasto; e.k = k; g.ingresso(e); }; int prese = 0;
  {
    Gioco g(d); g.nuovo("riserva", 6); g.pausa = true; for (int k = 0; k < 40; ++k) { tasto(g, '.'); g.passo(.01); } g.passo(.3); g.disegna(t); CHECK(g.reg.medaglie[0].ha); bool suono = false; for (const auto s : g.suoni()) suono = suono || s == Suono::Medaglia; CHECK(suono);
    REQUIRE(g.premi("medaglia")); CHECK(g.pagina == Pagina::Scoperte); CHECK(g.st.scoperte == 1); for (int k = 0; k < 46; ++k) g.disegna(t); CHECK(g.pronto()); REQUIRE(g.premi("Flora")); g.disegna(t); REQUIRE(g.premi("Registro")); g.disegna(t); REQUIRE(g.premi("Esporta il registro in CSV")); CHECK(std::filesystem::exists(d + "/registro.csv"));
    g.scattata(); g.passo(.01); CHECK(std::filesystem::exists(d + "/registro.txt")); g.pagina = Pagina::Mondo; for (int k = 0; k < 6; ++k) { tasto(g, 'v'); g.passo(.01); } CHECK(g.reg.quanti(Insieme::Veli) == 6); prese = g.reg.prese();
  }
  { Gioco g(d); CHECK(g.reg.prese() == prese); CHECK(g.reg.medaglie[size_t(NSERIE * 4 + PrimoScatto)].ha); CHECK(g.reg.conti[size_t(Conto::Giorni)] == 40); CHECK(g.reg.quanti(Insieme::Veli) == 6); }      // il registro vive più della partita
  { std::ofstream f(d + "/registro.txt", std::ios::binary | std::ios::trunc); f << "rovinato"; }
  { Gioco g(d); CHECK(g.reg.prese() == 0); CHECK(leggi_file(d + "/registro.txt.illeggibile") == "rovinato"); }
  std::filesystem::remove_all(d);
}
