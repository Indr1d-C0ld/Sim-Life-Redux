#include "doctest.h"

#include <cstring>
#include <set>

#include "eco/laboratorio.hpp"

using namespace eco;
namespace {
Mondo corri(const std::string& sc, std::uint32_t seme, int giorni, int formato = MEDIA) { Mondo m = crea({sc, seme, formato}); for (int g = 0; g < giorni; ++g) avanza(m); return m; }
Programma fa(const Mondo& m, Azione a, float v, int primo, int durata = 1, int ogni = 1, int volte = 1) { Programma p = programma(m, a); p.valore = v; p.primo = m.giorno + primo; p.durata = durata; p.ogni = std::max(ogni, durata); p.volte = volte; return p; }
bool stesso_mondo(const Mondo& a, const Mondo& b) {      // tutto tranne l'agenda
  if (a.giorno != b.giorno || a.animali.size() != b.animali.size() || a.erba.v != b.erba.v || a.umido.v != b.umido.v || a.albero.v != b.albero.v || a.vigore.v != b.vigore.v || a.muro.v != b.muro.v) return false;
  for (size_t k = 0; k < a.animali.size(); ++k) if (a.animali[k].id != b.animali[k].id || a.animali[k].cella != b.animali[k].cella || a.animali[k].energia != b.animali[k].energia) return false;
  return true;
}
}  // namespace

TEST_CASE("agenda: il calendario") {
  Programma p; p.primo = 10; p.durata = 3; p.ogni = 7; p.volte = 2; std::set<int> g; for (int k = 0; k < 60; ++k) if (attivo(p, k)) g.insert(k);
  CHECK(g == std::set<int>{10, 11, 12, 17, 18, 19}); CHECK(ultimo_giorno(p) == 19); CHECK(prossimo(p, 0) == 10); CHECK(prossimo(p, 10) == 11); CHECK(prossimo(p, 12) == 17); CHECK(prossimo(p, 19) == -1);
  for (int k = 0; k < 40; ++k) { int q = -1; for (int z = k + 1; z < 80 && q < 0; ++z) if (attivo(p, z)) q = z; CHECK(prossimo(p, k) == q); }
  p.volte = 0; CHECK(ultimo_giorno(p) == -1); CHECK(attivo(p, 10 + 7 * 500)); p.sospeso = 1; CHECK(!attivo(p, 10)); CHECK(prossimo(p, 0) == -1);
  for (int oggi : {0, 29, 30, 59, 60, 200}) for (int s = 0; s < 4; ++s) for (int d : {1, 30}) { const int q = prossima_data(oggi, s, d); CHECK(q > oggi); CHECK(q <= oggi + GIORNI_ANNO); CHECK(stagione(q) == s); CHECK(q % GIORNI_STAGIONE == d - 1); }
}
TEST_CASE("agenda: le aree") {
  const Mondo m = corri("riserva", 4, 90); Area a; const auto tutte = celle_di(m, a); int terre = 0; for (int i = 0; i < m.N; ++i) terre += terra(m, i); CHECK(int(tutte.size()) == terre);
  a.copertura = 30; const auto c1 = celle_di(m, a); CHECK(c1 == celle_di(m, a)); CHECK(double(c1.size()) / terre == doctest::Approx(.3).epsilon(.06)); a.sorte = 99; CHECK(celle_di(m, a) != c1); a.copertura = 100;
  a.solo = Solo::Bosco; const auto b = celle_di(m, a); a.solo = Solo::Prato; const auto p = celle_di(m, a); for (const int i : b) CHECK(m.albero[i] != 0); for (const int i : p) CHECK(m.albero[i] == 0);
  a.solo = Solo::Villaggi; const auto v = celle_di(m, a); a.solo = Solo::Selvatico; CHECK(v.size() + celle_di(m, a).size() == size_t(terre)); CHECK(!v.empty()); a.solo = Solo::Tutto;
  a.quota_min = 40; a.quota_max = 60; for (const int i : celle_di(m, a)) { CHECK(altezza(m, i) >= 40); CHECK(altezza(m, i) <= 60); } a.quota_min = 0; a.quota_max = 100;
  a.forma = Forma::Cerchio; a.centro = 0; a.rx = a.ry = 0; CHECK(celle_di(m, a).size() <= 1); a.rx = a.ry = 9; a.centro = 159;      // il bordo destro non continua a sinistra
  for (const int i : celle_di(m, a)) CHECK(m.x(i) >= 150);
  a.forma = Forma::Rettangolo; a.centro = 80 + 45 * 160; a.rx = 5; a.ry = 2; std::vector<std::uint8_t> z; maschera_area(m, a, z); int n = 0, dentro = 0; for (int i = 0; i < m.N; ++i) { n += z[size_t(i)] == 1 || z[size_t(i)] == 2; CHECK((z[size_t(i)] == 1) == nell_area(m, a, i)); dentro += std::abs(m.x(i) - 80) <= 5 && std::abs(m.y(i) - 45) <= 2 && terra(m, i); } CHECK(n == dentro);
}
TEST_CASE("agenda: gli effetti locali restano nell'area e nel loro tempo") {
  Mondo m = corri("riserva", 2, 60), k = m; Programma p = fa(m, Azione::Calore, 12, 2, 3); p.area.forma = Forma::Cerchio; p.area.rx = p.area.ry = 12; REQUIRE(programma_nuovo(m, p) == 1);
  avanza(m); avanza(k); CHECK(m.locale.calore.empty()); CHECK(stesso_mondo(m, k));      // non è ancora il giorno
  avanza(m); avanza(k); REQUIRE(!m.locale.calore.empty()); for (int i = 0; i < m.N; ++i) CHECK(m.locale.calore[size_t(i)] == (terra(m, i) && nell_area(m, p.area, i) ? 12.f : 0.f));
  avanza(m); avanza(m); CHECK(!m.locale.calore.empty()); avanza(m); CHECK(m.locale.calore.empty()); CHECK(m.agenda.v[0].fatti == 3); CHECK(m.agenda.v[0].avvii == 1); CHECK(m.agenda.atti.size() == 3); CHECK(m.agenda.v[0].traccia.size() == 6);
  int inizio = 0, fine = 0; for (const auto& e : m.cronaca) { inizio += e.testo.find("comincia «Temperatura") != std::string::npos; fine += e.testo.find("finisce «Temperatura") != std::string::npos; } CHECK(inizio == 1); CHECK(fine == 1);
}
TEST_CASE("agenda: due programmi sullo stesso posto si combinano, con un tetto") {
  Mondo m = crea({"riserva", 2}); for (float v : {400.f, 400.f}) programma_nuovo(m, fa(m, Azione::Pioggia, v, 1, 5)); for (int k = 0; k < 2; ++k) programma_nuovo(m, fa(m, Azione::Calore, 25, 1, 5)); programma_nuovo(m, fa(m, Azione::Crescita, 50, 1, 5)); programma_nuovo(m, fa(m, Azione::Crescita, 50, 1, 5)); avanza(m);
  float alto = 0, caldo = 0, lento = 1; for (int i = 0; i < m.N; ++i) { alto = std::max(alto, m.locale.pioggia[size_t(i)]); caldo = std::max(caldo, m.locale.calore[size_t(i)]); lento = std::min(lento, m.locale.crescita[size_t(i)]); } CHECK(alto == 10); CHECK(caldo == 40); CHECK(lento == doctest::Approx(.25));
}
TEST_CASE("agenda: in una riserva nessuno viene cacciato") {
  Mondo m = corri("riserva", 3, 40); Programma p = fa(m, Azione::Caccia, 0, 1, 100); p.area.forma = Forma::Rettangolo; p.area.rx = 35; p.area.ry = 30; programma_nuovo(m, p); int dentro = 0, fuori = 0;
  for (int g = 0; g < 100; ++g) { avanza(m); for (const auto& s : m.segni) if (s.tipo == Segno::Predato) ++(terra(m, s.cella) && nel_perimetro(m, p.area, s.cella) ? dentro : fuori); }
  CHECK(dentro == 0); CHECK(fuori > 20);
}
TEST_CASE("agenda: una legge tenuta torna com'era, e il giocatore può cambiarla nel frattempo") {
  Mondo m = crea({"riserva", 1}); const auto quale = [](const char* k) { for (size_t q = 0; q < LEGGI.size(); ++q) if (!std::strcmp(LEGGI[q].chiave, k)) return int(q); return -1; };
  Programma p = programma(m, Azione::Legge); p.quale = std::int16_t(quale("predazione")); p.valore = 0; p.primo = 2; p.durata = 3; programma_nuovo(m, p);
  avanza(m); CHECK(m.regole.predazione == 100); avanza(m); CHECK(m.regole.predazione == 0); CHECK(regole_proprie(m).predazione == 100); CHECK(presa(m, p.quale)); m.regole.predazione = 70; avanza(m); CHECK(m.regole.predazione == 0); CHECK(regole_proprie(m).predazione == 70); avanza(m); avanza(m); CHECK(m.regole.predazione == 70); CHECK(!presa(m, p.quale));
  // due programmi sulla stessa legge: vince l'ultimo, poi il primo, poi il valore di partenza
  p.primo = m.giorno + 1; p.durata = 4; p.valore = 20; programma_nuovo(m, p); p.primo = m.giorno + 2; p.durata = 2; p.valore = 150; programma_nuovo(m, p); std::vector<float> v; for (int g = 0; g < 6; ++g) { avanza(m); v.push_back(m.regole.predazione); } CHECK(v == std::vector<float>{20, 150, 150, 20, 70, 70});
  // la soglia di specie vale per tutto il catalogo; cancellare un programma libera la legge
  p.quale = std::int16_t(quale("soglia")); p.valore = 200; p.primo = m.giorno + 1; p.durata = 50; const auto id = programma_nuovo(m, p); avanza(m); CHECK(m.specie[0].soglia == 200); cancella_programma(m, id); avanza(m); CHECK(m.specie[0].soglia == 31);
}
TEST_CASE("agenda: tutte le azioni insieme tengono la contabilità dei nutrienti") {
  for (int q = 0; q < 3; ++q) {
    Mondo m = corri(q == 0 ? "riserva" : q == 1 ? "babele" : "deriva", 5, 80); const double n0 = nutrienti(m) - m.aggiunti + m.tolti;
    for (int a = 0; a < int(Azione::N); ++a) { Programma p = programma(m, Azione(a)); p.primo = m.giorno + 1 + a % 5; p.durata = 2; p.ogni = 9; p.volte = 0; p.area.forma = Forma(a % 3); if (p.azione == Azione::Barriera) p.area.forma = Forma::Cerchio; p.area.rx = p.area.ry = 20; if (p.azione == Azione::Carattere) p.valore = 5; if (p.azione == Azione::Riserve) p.valore = -40; if (p.azione == Azione::Calamita) { p.quale = std::int16_t(q * 2 + 1); p.ogni = 40; p.durata = 1; } CHECK(programma_nuovo(m, p) == std::uint32_t(a + 1)); }
    for (int g = 0; g < 100; ++g) { avanza(m); for (size_t k = 1; k < m.animali.size(); ++k) REQUIRE(m.animali[k - 1].id < m.animali[k].id); }
    CHECK(std::abs(nutrienti(m) - m.aggiunti + m.tolti - n0) < .15); for (const auto& p : m.agenda.v) { CHECK(p.fatti > 0); CHECK(p.traccia.size() == 101); }
    for (int i = 0; i < m.N; ++i) { REQUIRE(m.erba[i] >= 0); REQUIRE(m.minerale[i] >= -1e-4f); REQUIRE(std::isfinite(m.umido[i])); }
    std::string e; Mondo z; CHECK(sballa(imballa(m), z, e)); INFO(e); CHECK(impronta(z) == impronta(m));
  }
}
TEST_CASE("agenda: una barriera chiude, e poi sparisce senza toccare i muri di chi gioca") {
  Mondo m = corri("riserva", 6, 10); int a_mano = -1; for (int i = 0; i < m.N && a_mano < 0; ++i) if (terra(m, i) && m.opera[i] < 0 && m.x(i) > 120) a_mano = i; interviene(m, Mano::Muro, a_mano, 0, 0); REQUIRE(m.muro[a_mano] == 1);
  Programma p = fa(m, Azione::Barriera, 0, 1, 20); p.area.forma = Forma::Cerchio; p.area.centro = 60 + 40 * 160; p.area.rx = p.area.ry = 11; programma_nuovo(m, p); avanza(m);
  // dall'interno non si esce: si allaga a partire dal centro muovendosi come gli animali
  std::vector<std::uint8_t> visto(size_t(m.N), 0); std::vector<int> coda; for (int i = 0; i < m.N; ++i) if (m.distanza(i, p.area.centro) < 5 && terra(m, i) && !m.muro[i]) { coda.push_back(i); visto[size_t(i)] = 1; } REQUIRE(!coda.empty());
  for (size_t k = 0; k < coda.size(); ++k) for (int d = 1; d < 9; ++d) { const int x = m.x(coda[k]) + DX[d], y = m.y(coda[k]) + DY[d]; if (!m.dentro(x, y)) continue; const int j = x + y * m.L; if (visto[size_t(j)] || m.quota[j] >= RUPE || !(terra(m, j) || guado(m, j)) || m.muro[j]) continue; visto[size_t(j)] = 1; coda.push_back(j); }
  int fuori = 0, varchi = 0; for (const int i : contorno(m, p.area)) varchi += !m.muro[i]; for (const int i : coda) fuori += !nel_perimetro(m, p.area, i); if (!varchi) CHECK(fuori == 0); CHECK(varchi <= 2);      // un edificio sul confine resta dov'è
  for (int g = 0; g < 20; ++g) avanza(m); int muri = 0; for (int i = 0; i < m.N; ++i) muri += m.muro[i] == 2; CHECK(muri == 0); CHECK(m.muro[a_mano] == 1);
  p.primo = m.giorno + 1; const auto id = programma_nuovo(m, p); avanza(m); avanza(m); cancella_programma(m, id); m.agenda.v.clear(); avanza(m); muri = 0; for (int i = 0; i < m.N; ++i) muri += m.muro[i] == 2; CHECK(muri == 0);
}
TEST_CASE("agenda: un programma sospeso o lontano non cambia niente; salvare a metà non cambia il futuro") {
  Mondo m = corri("riserva", 8, 50), k = m; auto a = programma_nuovo(m, fa(m, Azione::Fuoco, 100, 1, 5)); CHECK(sospendi(m, a, true)); programma_nuovo(m, fa(m, Azione::Rimuovi, 100, 500)); for (int g = 0; g < 15; ++g) { avanza(m); avanza(k); } CHECK(stesso_mondo(m, k));
  Programma p = fa(m, Azione::Pioggia, 0, 1, 20); p.area.solo = Solo::Bosco; programma_nuovo(m, p); Programma q = programma(m, Azione::Legge); q.quale = 6; q.valore = 40; q.durata = 12; programma_nuovo(m, q); Programma r = fa(m, Azione::Barriera, 0, 1, 9); programma_nuovo(m, r);
  for (int g = 0; g < 5; ++g) avanza(m); Mondo z; std::string e; REQUIRE(sballa(imballa(m), z, e)); CHECK(z.agenda.v.size() == 5); CHECK(z.agenda.prese.size() == 1); for (int g = 0; g < 25; ++g) { avanza(m); avanza(z); } CHECK(impronta(m) == impronta(z)); CHECK(imballa(m) == imballa(z)); CHECK(m.regole.predazione == 100);
}
TEST_CASE("agenda: chi interviene, su chi") {
  Mondo m = corri("riserva", 3, 30); const auto conta = [&](int piano) { int n = 0; for (const auto& a : m.animali) n += m.specie[size_t(a.specie)].piano == piano; return n; };
  Programma p = fa(m, Azione::Rimuovi, 100, 1); p.chi = -2 - 3; p.eta = 2; programma_nuovo(m, p); const int lupi = conta(4); REQUIRE(conta(3) > 5); giorno_agenda(m); CHECK(conta(3) > 5);      // non è ancora domani
  ++m.giorno; giorno_agenda(m); for (const auto& a : m.animali) if (m.specie[size_t(a.specie)].piano == 3) CHECK(!adulto(a)); CHECK(conta(4) == lupi);
  Programma q = fa(m, Azione::Libera, 9, 1); q.quale = 4; q.area.forma = Forma::Cerchio; q.area.rx = q.area.ry = 6; programma_nuovo(m, q); ++m.giorno; giorno_agenda(m); CHECK(conta(4) == lupi + 9); CHECK(m.agenda.v[1].soggetti == 9);
  Programma g = fa(m, Azione::Carattere, 40, 1); g.quale = TAGLIA; g.chi = 0; programma_nuovo(m, g); double prima = 0, dopo = 0; int n = 0; for (const auto& a : m.animali) if (a.specie == 0) { prima += a.t.massa; ++n; } ++m.giorno; giorno_agenda(m); for (const auto& a : m.animali) if (a.specie == 0) dopo += a.t.massa; REQUIRE(n > 50); CHECK(dopo > prima * 1.05);
}
TEST_CASE("agenda: i protocolli si scrivono e si rileggono, in ogni misura del mondo") {
  const Mondo m = corri("riserva", 3, 20);
  for (const auto& s : ESEMPI) for (int f = 0; f < NFORMATI; ++f) for (const char* sc : {"riserva", "arcipelago", "vuota", "ultimolupo"}) {
    Mondo w = crea({sc, 1, f}); Letto l; std::string e; INFO(s.nome); REQUIRE(leggi_protocollo(w, s.testo, l, e)); CHECK(l.titolo == s.nome); CHECK(!l.v.empty()); for (const auto& p : l.v) { CHECK(valido(w, p)); CHECK(p.primo > w.giorno); }
    for (const auto& p : l.v) programma_nuovo(w, p); const std::string t = protocollo_testo(w, "prova"); Letto l2; REQUIRE(leggi_protocollo(w, t, l2, e)); REQUIRE(l2.v.size() == l.v.size()); CHECK(l2.note.empty());
    for (size_t k = 0; k < l.v.size(); ++k) { const auto &a = l.v[k], &b = l2.v[k]; CHECK(a.azione == b.azione); CHECK(a.quale == b.quale); CHECK(a.valore == b.valore); CHECK(a.chi == b.chi); CHECK(a.eta == b.eta); CHECK(a.primo == b.primo); CHECK(a.durata == b.durata); CHECK(a.volte == b.volte); CHECK(!std::memcmp(&a.area, &b.area, sizeof(Area))); CHECK(a.nome == b.nome); }
  }
  Letto l; std::string e; CHECK(!leggi_protocollo(m, "", l, e)); CHECK(!leggi_protocollo(m, "ciao", l, e)); CHECK(!leggi_protocollo(m, "ecotono-protocollo 1\n", l, e)); CHECK(e == "nessun intervento");
  CHECK(!leggi_protocollo(m, "ecotono-protocollo 1\nintervento magia\n", l, e)); CHECK(e.find("riga 2") != std::string::npos); CHECK(!leggi_protocollo(m, "ecotono-protocollo 1\nintervento pioggia\ncalendario 1 0 1 1\n", l, e)); CHECK(!leggi_protocollo(m, "ecotono-protocollo 1\nintervento pioggia\narea cerchio 900 1 1 1\n", l, e)); CHECK(!leggi_protocollo(m, "ecotono-protocollo 1\nvalore 3\n", l, e));
  REQUIRE(leggi_protocollo(m, "\xef\xbb\xbf" "ecotono-protocollo 1\r\nmappa 80 45\r\nintervento rimuovi\r\nvalore 9999\r\nchi lepri Lepus inesistens\r\narea cerchio 40 22 5 5\r\n", l, e)); CHECK(l.v[0].valore == 100); CHECK(l.v[0].chi == -2); CHECK(l.note.size() == 1); CHECK(l.v[0].area.rx == 10); CHECK(std::abs(m.x(l.v[0].area.centro) - 81) <= 1);
}
TEST_CASE("agenda: il laboratorio mette alla prova un programma") {
  Mondo m = corri("riserva", 5, 40); Programma p = fa(m, Azione::Pascolo, 0, 5, 60); p.area.forma = Forma::Cerchio; p.area.rx = p.area.ry = 14; const auto a = programma_nuovo(m, p); const auto b = programma_nuovo(m, fa(m, Azione::Rimuovi, 90, 400));
  Protocollo q; q.fattore = fattore("agenda"); REQUIRE(q.fattore >= 0); q.giorni = 40; q.coppie = 4; q.programma = a; const Verbale v = esegui(m, q); REQUIRE(v.area.size() == ESITI_AREA.size()); CHECK(v.righe.size() == ESITI.size()); CHECK(v.area[0].trattamento < .5f); CHECK(v.area[0].meno == 4); CHECK(v.area[0].controllo > 5); CHECK(in_markdown(v).find("Erba nell'area") != std::string::npos);
  q.programma = b; const Verbale z = esegui(m, q); for (const auto& r : z.righe) CHECK(r.pari == 4); for (const auto& r : z.area) CHECK(r.pari == 4);      // il programma comincia dopo la fine: nessuna differenza
  q.programma = 0; const Verbale w = esegui(m, q); CHECK(w.area.empty()); CHECK(w.soggetto == "tutta l'agenda"); CHECK(w.programmi.size() == 2); CHECK(in_markdown(w).find("- " + w.programmi[1]) != std::string::npos); CHECK(m.agenda.v.size() == 2); CHECK(!m.agenda.v[0].sospeso);
  // con un altro fattore l'agenda va avanti nei due bracci, ma non comanda la legge in esame
  Programma r = programma(m, Azione::Legge); r.quale = 0; r.valore = 0; r.durata = 200; programma_nuovo(m, r); Protocollo s; s.fattore = 0; s.controllo = 0; s.trattamento = 250; s.giorni = 40; s.coppie = 4; const Verbale u = esegui(m, s); CHECK(u.righe[3].pari == 0);
}
TEST_CASE("agenda: trapiantata in un mondo nuovo conserva le distanze") {
  Mondo m = corri("riserva", 5, 200); programma_nuovo(m, fa(m, Azione::Pioggia, 0, 10, 5, 30, 3)); Programma f = fa(m, Azione::Calore, 5, 1, 2, 10, 4); programma_nuovo(m, f); for (int g = 0; g < 15; ++g) avanza(m); Mondo n = corri("riserva", 77, 90); trapianta(n, m); REQUIRE(n.agenda.v.size() == 2);
  for (int g = 1; g < 100; ++g) for (size_t k = 0; k < 2; ++k) CHECK(attivo(n.agenda.v[k], n.giorno + g) == attivo(m.agenda.v[k], m.giorno + g)); for (int g = 0; g < 5; ++g) avanza(n);
}
