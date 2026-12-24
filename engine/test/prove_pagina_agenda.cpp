// La pagina dell'Agenda, usata come la userebbe chi gioca: clic, trascinamenti, elenchi, file.
#include <doctest.h>

#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <thread>

#include "gioco.hpp"

using namespace eco;
static void batti(Gioco& g, int k) { Ingresso e; e.tipo = Ingresso::Tasto; e.k = k; g.ingresso(e); }
static void punta(Gioco& g, Ingresso::Tipo t, int x, int y) { Ingresso e; e.tipo = t; e.x = x; e.y = y; g.ingresso(e); }
struct Banco_ {                                  // un gioco con la tela: ogni comando si preme dopo aver ridisegnato
  Gioco g; gra::Tela t;
  explicit Banco_(const std::string& sc = "riserva", int formato = MEDIA, const std::string& cartella = "") : g(cartella) { g.nuovo(sc, 7, formato); g.pausa = true; }
  bool c_e(const std::string& n) { g.disegna(t); for (const auto& s : g.comandi()) if (s == n) return true; return false; }
  void premi(const std::string& n) { CAPTURE(n); g.disegna(t); REQUIRE(g.premi(n)); }
};

TEST_CASE("pagina dell'agenda: dalla bozza al programma, e ritorno") {
  Banco_ b; auto& g = b.g; batti(g, K_F2); CHECK(g.pagina == Pagina::Agenda); const auto prima = impronta(g.m); g.disegna(b.t); CHECK(g.st.programma == 0); CHECK(g.st.bozza_c);
  b.premi("azione"); CHECK(g.st.tendina == "azione"); batti(g, K_ESC); CHECK(g.st.tendina.empty()); CHECK(g.pagina == Pagina::Agenda);      // Esc chiude l'elenco, non la pagina
  b.premi("azione"); b.premi("azione: Crescita"); CHECK(g.st.bozza.azione == Azione::Crescita); CHECK(g.st.tendina.empty()); b.premi("comincia +10"); b.premi("durata −1"); b.premi("Ogni anno"); b.premi("volte +1"); CHECK(g.st.bozza.volte == 4); CHECK(g.st.bozza.primo == 11); CHECK(g.st.bozza.durata == 19); CHECK(g.st.bozza.ogni == GIORNI_ANNO);
  b.premi("Senza fine"); CHECK(g.st.bozza.volte == 0); b.premi("Inverno"); CHECK(stagione(g.st.bozza.primo) == 3); CHECK(impronta(g.m) == prima);      // finché è una bozza il mondo non se ne accorge
  b.premi("Metti in agenda"); REQUIRE(g.m.agenda.v.size() == 1); const std::uint32_t id = g.m.agenda.v[0].id; CHECK(g.st.programma == id); CHECK_FALSE(b.c_e("Applica le modifiche"));
  b.premi("durata +1"); REQUIRE(b.c_e("Applica le modifiche")); CHECK(g.m.agenda.v[0].durata == 19); b.premi("Lascia com'era"); CHECK(g.st.bozza.durata == 19); b.premi("durata +1"); b.premi("Applica le modifiche"); CHECK(g.m.agenda.v[0].durata == 20);
  b.premi("sospendi " + std::to_string(id)); CHECK(g.m.agenda.v[0].sospeso == 1); CHECK_FALSE(b.c_e("Applica le modifiche")); b.premi("sospendi " + std::to_string(id)); CHECK(g.m.agenda.v[0].sospeso == 0);
  b.premi("nome del programma"); Ingresso e; e.tipo = Ingresso::Testo; e.testo = "Prato grasso"; g.ingresso(e); batti(g, K_INVIO); b.premi("Applica le modifiche"); CHECK(g.m.agenda.v[0].nome == "Prato grasso");
  b.premi("Duplica"); CHECK(g.st.programma == 0); b.premi("Metti in agenda"); CHECK(g.m.agenda.v.size() == 2); CHECK(g.m.agenda.v[1].nome == "Prato grasso bis");
  b.premi("Cancella"); CHECK(g.m.agenda.v.size() == 1); b.premi("Rimetti"); CHECK(g.m.agenda.v.size() == 2); CHECK(g.m.agenda.v[1].nome == "Prato grasso bis");
  b.premi("Svuota l'agenda"); CHECK(g.m.agenda.v.size() == 2); b.premi("Svuota l'agenda"); CHECK(g.m.agenda.v.empty()); b.premi("Rimetti"); CHECK(g.m.agenda.v.size() == 1);
}
TEST_CASE("pagina dell'agenda: l'area si disegna sulla cartina") {
  for (int f = 0; f < NFORMATI; ++f) {
    CAPTURE(f); Banco_ b("riserva", f); auto& g = b.g; batti(g, K_F2); g.disegna(b.t); REQUIRE(g.st.bozza.area.forma == Forma::Ovunque); const int X = 609, Y = 63;
    punta(g, Ingresso::Giu, X + 160, Y + 90); CHECK(g.st.bozza.area.forma == Forma::Cerchio); CHECK(g.m.x(g.st.bozza.area.centro) == g.m.L / 2); CHECK(g.m.y(g.st.bozza.area.centro) == g.m.A / 2); const int r0 = g.st.bozza.area.rx; punta(g, Ingresso::Muovi, X + 162, Y + 90); CHECK(g.st.bozza.area.rx == r0);      // una mano che trema non cambia il raggio
    punta(g, Ingresso::Muovi, X + 200, Y + 90); punta(g, Ingresso::Su, X + 200, Y + 90); CHECK(g.st.bozza.area.rx == g.m.L / 8); g.disegna(b.t); CHECK(b.t.dati().size() > 0);
    b.premi("Rettangolo"); punta(g, Ingresso::Giu, X + 160, Y + 90); punta(g, Ingresso::Muovi, X + 240, Y + 130); punta(g, Ingresso::Su, X + 240, Y + 130); CHECK(g.st.bozza.area.rx == g.m.L / 4); CHECK(g.st.bozza.area.ry == g.m.L / 8);
    punta(g, Ingresso::Giu, X + 319, Y + 179); punta(g, Ingresso::Muovi, 5000, 5000); punta(g, Ingresso::Su, 0, 0); CHECK(g.st.bozza.area.centro == g.m.N - 1); g.disegna(b.t); b.premi("Metti in agenda"); CHECK(g.m.agenda.v.size() == 1);
  }
}
TEST_CASE("pagina dell'agenda: ogni azione, forma e scheda si disegna, senza toccare il mondo") {
  Banco_ b("babele"); auto& g = b.g; for (int k = 0; k < 3; ++k) avanza(g.m); g.pagina = Pagina::Agenda; Letto l; std::string e; for (size_t k = 0; k < ESEMPI.size(); ++k) { REQUIRE(leggi_protocollo(g.m, ESEMPI[k].testo, l, e)); for (const auto& p : l.v) programma_nuovo(g.m, p); }
  for (int k = 0; k < 40; ++k) avanza(g.m); const auto prima = impronta(g.m); const size_t atti = g.m.agenda.atti.size(); CHECK(atti > 0);
  for (int a = 0; a < int(Azione::N); ++a) for (int f = 0; f < int(Forma::N); ++f) { Programma p = programma(g.m, Azione(a)); p.area.forma = Forma(f); p.area.solo = Solo((a + f) % int(Solo::N)); p.volte = (a + f) % 3; g.bozza_nuova(p); g.st.agenda_sotto = (a + f) % 3; g.st.orizzonte = f; g.disegna(b.t); }
  for (const auto& p : g.m.agenda.v) { g.apri_programma(p.id); for (int s = 0; s < 3; ++s) { g.st.agenda_sotto = s; g.st.solo_questo = s == 2; punta(g, Ingresso::Muovi, 400 + 90 * s, 440); g.disegna(b.t); } for (const char* n : {"azione", "quale", "chi", "filtro"}) { g.st.tendina = n; g.disegna(b.t); } }
  g.st.agenda = 1; for (size_t k = 0; k < ESEMPI.size(); ++k) { g.st.esempio = int(k); g.disegna(b.t); } CHECK(impronta(g.m) == prima);
}
TEST_CASE("pagina dell'agenda: i protocolli vanno e tornano su file") {
  const auto d = std::filesystem::temp_directory_path() / ("ecotono-protocolli-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())); const std::string dove = d.string();
  { Banco_ b("riserva", MEDIA, dove); auto& g = b.g; batti(g, K_F2); b.premi("Protocolli"); b.premi("protocollo Estate rovente"); b.premi("Aggiungi all'agenda"); CHECK(g.m.agenda.v.size() == 2); CHECK(g.st.agenda == 0); b.premi("Protocolli"); b.premi("titolo del protocollo"); Ingresso e; e.tipo = Ingresso::Testo; e.testo = "Caldo & Secco, più volte"; g.ingresso(e); batti(g, K_INVIO); b.premi("Scrivi il file"); b.premi("Scrivi il file");
    CHECK(std::filesystem::exists(d / "protocolli" / "caldo-secco-pi-volte.txt")); CHECK(std::filesystem::exists(d / "protocolli" / "caldo-secco-pi-volte-2.txt")); std::ofstream(d / "protocolli" / "rotto.txt") << "ecotono-protocollo 1\nintervento volare\n"; }
  { Banco_ b("riserva", 0, dove); auto& g = b.g; batti(g, K_F2); b.premi("Protocolli"); b.premi("protocollo rotto"); CHECK_FALSE(b.c_e("Aggiungi all'agenda")); b.premi("protocollo caldo-secco-pi-volte"); b.premi("Aggiungi all'agenda"); REQUIRE(g.m.agenda.v.size() == 2); CHECK(g.m.agenda.v[0].nome == "Calura"); CHECK(g.m.agenda.v[0].volte == 3);
    b.premi("Protocolli"); b.premi("protocollo Quarantena"); b.premi("Metti al posto dell'agenda"); CHECK(g.m.agenda.v.size() == 2); CHECK(g.m.agenda.v[0].nome == "Il morbo"); batti(g, '.'); batti(g, '.'); g.st.agenda_sotto = 1; b.premi("Esporta in CSV"); size_t csv = 0; for (const auto& f : std::filesystem::directory_iterator(d)) csv += f.path().extension() == ".csv"; CHECK(csv == 1); }
  std::filesystem::remove_all(d);
}
TEST_CASE("agenda e resto del gioco: sulla mappa, nel laboratorio, nelle leggi, nelle medaglie") {
  Banco_ b("giardino", 0); auto& g = b.g; g.v.carta = true; g.pagina = Pagina::Mondo; punta(g, Ingresso::Giu, 480, 270); punta(g, Ingresso::Su, 480, 270); if (b.c_e("programma qui")) { b.premi("programma qui"); CHECK(g.pagina == Pagina::Agenda); CHECK(g.st.bozza.area.forma == Forma::Cerchio); } else batti(g, K_F2);
  Programma l = programma(g.m, Azione::Legge); l.quale = 0; float mn, mx, pa; limiti(l, mn, mx, pa); l.valore = mx; l.durata = 4; g.bozza_nuova(l); b.premi("Metti in agenda"); Programma c = programma(g.m, Azione::Pioggia); c.area.forma = Forma::Cerchio; c.durata = 40; g.bozza_nuova(c); b.premi("Metti in agenda"); const std::uint32_t id = g.st.programma;
  batti(g, '.'); g.passo(.01); CHECK(g.reg.conti[size_t(Conto::Programmi)] == 2); CHECK(g.reg.quanti(Insieme::Misure) == 1); CHECK(g.reg.medaglie[size_t(29 * 4)].ha); CHECK(nome_medaglia(29 * 4) == "Promemoria");
  g.pagina = Pagina::Leggi; CHECK(b.c_e("tenuta dall'agenda")); g.pagina = Pagina::Agenda; b.premi("Mostra sul mondo"); CHECK(g.pagina == Pagina::Mondo); CHECK(g.st.zona == id); CHECK(b.c_e("nascondi l'area")); REQUIRE(g.v.zona); CHECK(g.v.zona->size() == size_t(g.m.N)); b.premi("chip dell'agenda"); CHECK(g.pagina == Pagina::Agenda); g.apri_programma(id);
  b.premi("Metti alla prova"); CHECK(g.pagina == Pagina::Laboratorio); CHECK(g.pro.programma == id); CHECK(std::strcmp(fattori()[size_t(g.pro.fattore)].chiave, "agenda") == 0); CHECK(g.pro.giorni >= 60); g.pro.giorni = 30; g.pro.coppie = 4; b.premi("Avvia l'esperimento"); while (g.lab.lavora() || !g.ha_verbale) { std::this_thread::sleep_for(std::chrono::milliseconds(10)); g.passo(.001); }
  CHECK(g.verbale.area.size() == ESITI_AREA.size()); CHECK(g.verbale.serie.size() == ESITI.size() + ESITI_AREA.size()); CHECK(g.verbale.serie.back()[0].size() == 31); b.premi("esito Umidità nell'area, %"); CHECK(g.esito() == int(ESITI.size() + ESITI_AREA.size()) - 1); g.disegna(b.t); const auto csv = in_csv(g.verbale); CHECK(csv.find("area_umidita_trattamento") != std::string::npos); const auto righe = [&](size_t da) { const size_t a = csv.find('\n', da); return std::count(csv.begin() + long(da), csv.begin() + long(a), ','); }; CHECK(righe(0) == righe(csv.find('\n') + 1));
  g.nuovo("vuota", 3); batti(g, K_F2); g.disegna(b.t); CHECK(g.m.agenda.v.empty()); CHECK(g.st.programma == 0); CHECK(g.st.zona == 0); CHECK(g.st.tolti.empty()); batti(g, 'l'); CHECK_FALSE(b.c_e("Avvia l'esperimento")); CHECK(b.c_e("Apri l'agenda"));      // un altro mondo, un'altra agenda
}
