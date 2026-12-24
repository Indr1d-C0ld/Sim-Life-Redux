// Medaglie e registro: cosa si conta di chi gioca, l'avviso con l'icona, le due schede accanto alle scoperte.
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "gioco.hpp"
#include "gra/medaglie.hpp"

using namespace eco;
using namespace gra;

// ---------------------------------------------------------------- il registro della partita
void Gioco::leggi_registro() {
  reg = Registro{}; if (!cartella_.empty()) { const std::string nome = cartella_ + "registro.txt"; if (std::ifstream f(nome, std::ios::binary); f) { std::ostringstream s; s << f.rdbuf(); f.close(); if (!reg.leggi(s.str())) { reg = Registro{}; std::error_code ec; std::filesystem::rename(nome, nome + ".illeggibile", ec); avvisa("Registro illeggibile", "Ne comincio uno nuovo. Il vecchio resta accanto, con il nome registro.txt.illeggibile.", UI_ROSSO2); } } }
  reg.comincia(m, true);
}
void Gioco::salva_registro() {                   // prima una copia accanto, poi lo scambio: se manca la corrente il vecchio resta intero
  if (cartella_.empty() || !reg.mutato) return; std::error_code ec; std::filesystem::create_directories(cartella_, ec); const std::string nome = cartella_ + "registro.txt", nuovo_ = nome + ".nuovo";
  { std::ofstream f(nuovo_, std::ios::binary | std::ios::trunc); f << reg.testo(); f.flush(); if (!f) return; }
  std::filesystem::rename(nuovo_, nome, ec); if (!ec) reg.mutato = false;
}
void Gioco::scattata() { reg.somma(Conto::Foto); reg.compi(PrimoScatto, m); }
void Gioco::osserva(double dt) {
  reg.segna(Insieme::Pagine, int(pagina)); if (reg.quanti(Insieme::Pagine) >= int(Pagina::N)) reg.compi(OgniStanza, m);
  if (pagina == Pagina::Mondo) {
    if (v.velo != Velo::Nessuno) reg.segna(Insieme::Veli, int(v.velo));
    if (!pausa && velocita <= 1 && !v.carta && v.notte > .5f) { notte_vista_ += dt; if (notte_vista_ > 15) reg.compi(Nottambulo, m); }
  }
  if (pagina == Pagina::Museo && !st.oggetto.empty()) { const std::string q = std::to_string(st.stanza) + st.oggetto; if (std::find(viste_.begin(), viste_.end(), q) == viste_.end()) { viste_.push_back(q); reg.somma(Conto::Vetrine); } }
  const auto nuove = reg.premia(m); if (!nuove.empty()) { premi_.insert(premi_.end(), nuove.begin(), nuove.end()); salva_registro(); }
  // ogni avviso resta sei secondi; se ce n'è una fila, meno
  if (premi_.empty() || !mostra_medaglie) { premi_.clear(); premio_nato_ = -1; return; }
  if (premio_nato_ < 0) { premio_nato_ = tempo_; suoni_.push_back(Suono::Medaglia); }
  else if (tempo_ - premio_nato_ > (premi_.size() > 4 ? 2.2 : premi_.size() > 1 ? 4 : 6)) { premi_.erase(premi_.begin()); premio_nato_ = -1; }
}

// ---------------------------------------------------------------- l'icona e l'avviso
static const Px COLORE_GRADO[5] = {COTTO[5], NEVE[3], UI_ORO, UI_CIANO, UI_ORO2};
static int grado(int id) { return id < NSERIE * 4 ? id % 4 : 4; }
const Figura& Disegno::icona_di(int id) { icone_.resize(size_t(NMEDAGLIE)); Figura& f = icone_[size_t(id)]; if (!f.w) { f = medaglia(id); ++dipinte_; } return f; }
bool Disegno::icona_medaglia(int x, int y, int id, float quota, int s) {      // quota: quanto manca, 1 = presa
  if (size_t(id) >= icone_.size() || !icone_[size_t(id)].w) return false; const Figura& f = icone_[size_t(id)]; const int riga = quota >= 1 ? 0 : int(std::lround(float(LATO_MEDAGLIA) * (1 - limita(quota))));
  for (int j = 0; j < LATO_MEDAGLIA; ++j) for (int i = 0; i < LATO_MEDAGLIA; ++i) if (const Px c = f.at(i, j)) { const Px q = j < riga ? spento(c) : c; if (s == 1) t.pixel(x + i, y + j, q); else t.riempi({x + i * s, y + j * s, s, s}, q); }
  return true;
}
static std::string migliaia(double v) { std::string s = std::to_string(static_cast<long long>(v)); for (int k = int(s.size()) - 3; k > 0; k -= 3) s.insert(size_t(k), "."); return s; }
static float quota(const Registro& r, int id) {      // solo il grado che viene dopo l'ultimo preso si colora dal basso
  if (r.medaglie[size_t(id)].ha) return 1; if (id >= NSERIE * 4 || (id % 4 && !r.medaglie[size_t(id - 1)].ha)) return 0;
  return std::min(.99f, float(r.valore(id / 4) / SERIE[id / 4].soglia[id % 4]));
}
static std::string presa(const Registro::Presa& p) { std::string s = "Presa"; if (!p.quando.empty()) s += " il " + p.quando; if (!p.dove.mondo.empty()) s += ", in «" + p.dove.mondo + "», seme " + std::to_string(p.dove.seme) + ", " + data(p.dove.giorno, true); return s + "."; }
static std::string racconto(const Registro& r, int id) {
  std::string s = nome_medaglia(id) + (id < NSERIE * 4 ? ", " + std::string(GRADI[id % 4]) + " di «" + SERIE[id / 4].nome + "». " : ". ") + testo_medaglia(id) + " ";
  if (r.medaglie[size_t(id)].ha) return s + presa(r.medaglie[size_t(id)]); if (id < NSERIE * 4) s += "Sei a " + migliaia(r.valore(id / 4)) + "."; return s;
}
void Disegno::premio() {
  if (g.premi_.empty() || g.premio_nato_ < 0) return; const int id = g.premi_.front(); icona_di(id);
  const double e = g.tempo_ - g.premio_nato_; const std::string n = nome_medaglia(id), q = testo_medaglia(id); const auto righe = a_capo(q, 236); const int w = 312, h = 62, sale = e < .22 ? int((.22 - e) * 300) : 0; const Rett r{LARGO / 2 - w / 2, 518 - h + sale, w, h};
  pannello(r); t.riempi({r.x, r.y, 3, r.h}, COLORE_GRADO[grado(id)]); icona_medaglia(r.x + 9, r.y + 7, id, 1);
  testo(r.x + 66, r.y + 8, id < NSERIE * 4 ? "Medaglia di " + std::string(GRADI[id % 4]) : std::string("Impresa compiuta"), UI_TENUE); if (g.premi_.size() > 1) testo(r.x + r.w - 8, r.y + 8, "altre " + std::to_string(g.premi_.size() - 1), UI_BORDO2, Lato::Destra);
  testo(r.x + 66, r.y + 21, n, UI_ORO2); for (size_t k = 0; k < righe.size() && k < 2; ++k) testo(r.x + 66, r.y + 35 + int(k) * 11, righe[k], UI_TESTO);
  if (e > .15 && e < .75) { const int b = int((e - .15) / .6 * 70); for (int j = 0; j < LATO_MEDAGLIA; ++j) for (int i = b - j / 2 - 5; i < b - j / 2; ++i) if (i >= 0 && i < LATO_MEDAGLIA && icone_[size_t(id)].at(i, j)) t.pixel(r.x + 9 + i, r.y + 7 + j, UI_BIANCO); }      // un lampo che la attraversa
  zona(r, "medaglia", [this, c = categoria_medaglia(id)] { g.st.scoperte = 1; g.st.categoria = c; if (g.pagina != Pagina::Scoperte) g.apri(Pagina::Scoperte); g.premi_.clear(); g.premio_nato_ = -1; }, "Clic: apri le medaglie");
}

// ---------------------------------------------------------------- la bacheca
void Disegno::medaglie() {
  const Registro& r = g.reg; for (int k = 0, fatte = dipinte_; k < NMEDAGLIE && dipinte_ < fatte + 3; ++k) icona_di(k); int gradi[5] = {}; for (int k = 0; k < NMEDAGLIE; ++k) if (r.medaglie[size_t(k)].ha) ++gradi[grado(k)];
  titolo("Medaglie", std::to_string(r.prese()) + " su " + std::to_string(NMEDAGLIE) + ". Restano da una partita all'altra. La forma dice la categoria, il metallo il grado.");
  std::array<std::vector<int>, NCATEGORIE> di; for (int k = 0; k < NMEDAGLIE; ++k) di[size_t(categoria_medaglia(k))].push_back(k);
  int& scelta = g.st.categoria; if (scelta >= NCATEGORIE) scelta = -1; const int X = 14, W = 170, Y0 = 55, ALTA = 51;
  for (int c = 0; c < NCATEGORIE; ++c) {
    const Rett q{X, Y0 + c * ALTA, W, ALTA - 3}; int n = 0; for (const int k : di[size_t(c)]) n += r.medaglie[size_t(k)].ha; const bool qui = scelta == c; pannello(q, qui || sopra(q) ? UI_ALTO : UI_PANNELLO); if (qui) t.riempi({q.x, q.y, 3, q.h}, UI_ORO);
    testo(q.x + 10, q.y + 9, CATEGORIE[c], qui ? UI_ORO2 : UI_CHIARO); testo(q.x + q.w - 8, q.y + 9, std::to_string(n) + "/" + std::to_string(di[size_t(c)].size()), n ? UI_TESTO : UI_TENUE, Lato::Destra); barra(q.x + 10, q.y + 30, q.w - 18, float(n) / float(di[size_t(c)].size()), UI_ORO, 5);
    zona(q, CATEGORIE[c], [this, c] { g.st.categoria = g.st.categoria == c ? -1 : c; }, qui ? "Clic: torna a tutte" : "Clic: guardale da vicino");
  }
  if (scelta < 0) {
    for (int c = 0; c < NCATEGORIE; ++c) for (size_t k = 0; k < di[size_t(c)].size(); ++k) { const int id = di[size_t(c)][k]; const Rett q{192 + int(k) * 47, Y0 + c * ALTA, 47, ALTA - 2}; if (sopra(q)) t.riempi(q, UI_ALTO); if (icona_medaglia(q.x, q.y, id, quota(r, id))) zona(q, nome_medaglia(id), [this, c] { g.st.categoria = c; }, racconto(r, id)); }
    return;
  }
  const auto& mie = di[size_t(scelta)]; const int x0 = 192, larga = LARGO - 14 - x0;
  if (scelta < NCATEGORIE - 1) for (size_t s = 0; s < mie.size() / 4; ++s) {
    const int id0 = mie[s * 4], serie = id0 / 4; const eco::Serie& q = SERIE[serie]; const Rett p{x0, Y0 + int(s) * 115, larga, 112}; pannello(p); testo(p.x + 14, p.y + 12, q.nome, UI_ORO2); const double v = r.valore(serie); int prossimo = 0; while (prossimo < 4 && r.medaglie[size_t(id0 + prossimo)].ha) ++prossimo;
    testo(p.x + 14, p.y + 30, prossimo < 4 ? "Sei a " + migliaia(v) + " su " + migliaia(q.soglia[prossimo]) : "Sei a " + migliaia(v) + ", serie completa", UI_TESTO); barra(p.x + 14, p.y + 45, 190, prossimo < 4 ? float(v / q.soglia[prossimo]) : 1.f, COLORE_GRADO[std::min(prossimo, 3)], 6);
    int y = p.y + 62; if (prossimo < 4) y = paragrafo(p.x + 14, y, 196, testo_medaglia(id0 + prossimo), UI_TENUE, 2); if (q.fonte == Fonte::Primato && v > 0) { const auto& d = r.primati[size_t(q.quale)].dove; paragrafo(p.x + 14, y + 2, 196, "Primato in «" + d.mondo + "», " + data(d.giorno), UI_BORDO2, 2); }
    for (int k = 0; k < 4; ++k) { const int id = id0 + k, x = p.x + 226 + k * 131; const bool ha = r.medaglie[size_t(id)].ha; const Rett z{x, p.y + 1, 130, 110}; if (sopra(z)) t.riempi(z, UI_ALTO); icona_medaglia(x + 17, p.y + 1, id, quota(r, id), 2); testo(x + 65, p.y + 100, nome_medaglia(id), ha ? COLORE_GRADO[k] : UI_TENUE, Lato::Centro); zona(z, nome_medaglia(id), {}, racconto(r, id)); }
  } else for (size_t k = 0; k < mie.size(); ++k) {
    const int id = mie[k]; const bool ha = r.medaglie[size_t(id)].ha; const Rett p{x0 + int(k % 2) * (larga / 2 + 1), Y0 + int(k / 2) * 57, larga / 2 - 2, 55}; pannello(p, ha ? sopra(p) ? UI_ALTO : UI_PANNELLO : UI_FONDO); icona_medaglia(p.x + 5, p.y + 3, id, quota(r, id));
    testo(p.x + 62, p.y + 8, nome_medaglia(id), ha ? UI_ORO2 : UI_CHIARO); if (ha) testo(p.x + p.w - 8, p.y + 8, r.medaglie[size_t(id)].quando, UI_CIANO, Lato::Destra); paragrafo(p.x + 62, p.y + 22, p.w - 70, testo_medaglia(id), ha ? UI_TESTO : UI_TENUE, 3); zona(p, nome_medaglia(id), {}, racconto(r, id));
  }
}

// ---------------------------------------------------------------- i conti
void Disegno::registro() {
  const Registro& r = g.reg; titolo("Registro", "Ciò che hai visto e fatto in tutti i tuoi mondi, da quando il registro è aperto.");
  const Rett a{14, 55, 262, 462}; pannello(a); testo(a.x + 12, a.y + 8, "Conti", UI_ORO2); for (int k = 0; k < int(Conto::N); ++k) { const int y = a.y + 26 + k * 12; if (k % 2) t.riempi({a.x + 4, y - 3, a.w - 8, 12}, UI_FONDO); const double v = r.conti[size_t(k)]; testo(a.x + 12, y, CONTI[k].nome, UI_TESTO); testo(a.x + a.w - 12, y, migliaia(v), v > 0 ? UI_BIANCO : UI_BORDO2, Lato::Destra); }
  const Rett b{284, 55, 330, 354}; pannello(b); testo(b.x + 12, b.y + 8, "Primati", UI_ORO2); for (int k = 0; k < int(Primato::N); ++k) { const int y = b.y + 24 + k * 25; const auto& p = r.primati[size_t(k)]; if (k % 2) t.riempi({b.x + 4, y - 3, b.w - 8, 25}, UI_FONDO); testo(b.x + 12, y, PRIMATI[k].nome, UI_TESTO); testo(b.x + b.w - 12, y, migliaia(p.v), p.v > 0 ? UI_BIANCO : UI_BORDO2, Lato::Destra); if (p.v > 0) testo(b.x + 12, y + 11, p.dove.mondo + ", seme " + std::to_string(p.dove.seme) + ", " + data(p.dove.giorno), UI_TENUE); }
  const Rett c{284, 413, 330, 104}; pannello(c); testo(c.x + 12, c.y + 8, "Raccolte", UI_ORO2); const int massimo[int(Insieme::N)] = {int(SCENARI.size()), int(IPOTESI.size()), int(SCHEDE.size()), int(Velo::N) - 1, int(Calamita::N), int(Pagina::N), NFORMATI};
  for (int k = 0; k < int(Insieme::N); ++k) { const int y = c.y + 23 + k * 11, n = r.quanti(Insieme(k)); testo(c.x + 12, y, INSIEMI[k].nome, UI_TESTO); barra(c.x + 130, y + 1, 130, float(n) / float(std::max(1, massimo[k])), UI_CIANO, 5); testo(c.x + c.w - 12, y, std::to_string(n) + " su " + std::to_string(massimo[k]), UI_BIANCO, Lato::Destra); }
  const Rett d{622, 55, 324, 432}; pannello(d); testo(d.x + 12, d.y + 8, "Mondi", UI_ORO2); testo(d.x + d.w - 100, d.y + 8, "volte", UI_TENUE, Lato::Destra); testo(d.x + d.w - 54, d.y + 8, "giorni", UI_TENUE, Lato::Destra); testo(d.x + d.w - 12, d.y + 8, "anni", UI_TENUE, Lato::Destra);
  std::vector<std::pair<std::string, Registro::Visita>> v(r.mondi.begin(), r.mondi.end()); std::stable_sort(v.begin(), v.end(), [](const auto& x, const auto& y) { return x.second.giorni > y.second.giorni; }); int massimi = 1; for (const auto& q : v) massimi = std::max(massimi, q.second.giorni);
  if (v.empty()) testo(d.x + 12, d.y + 30, "Il primo giorno passato apre l'elenco.", UI_TENUE); const int stanno = 15; g.scorri_ = std::clamp(g.scorri_, 0, std::max(0, int(v.size()) - stanno)); rotella(d, "mondi del registro", 1);
  for (int k = 0; k < stanno && k + g.scorri_ < int(v.size()); ++k) { const auto& [n, q] = v[size_t(k + g.scorri_)]; const int y = d.y + 25 + k * 27; t.taglia({d.x, y, d.w - 124, 12}); testo(d.x + 12, y, n, UI_CHIARO); t.intera(); testo(d.x + d.w - 100, y, migliaia(q.volte), UI_TESTO, Lato::Destra); testo(d.x + d.w - 54, y, migliaia(q.giorni), UI_BIANCO, Lato::Destra); testo(d.x + d.w - 12, y, num(double(q.massimo) / GIORNI_ANNO, 1), UI_TESTO, Lato::Destra); barra(d.x + 12, y + 13, d.w - 24, float(q.giorni) / float(massimi), UI_VERDE, 4); }
  bottone({622, 493, 324, 24}, "Esporta il registro in CSV", false, [this] { if (g.cartella_.empty()) { g.avvisa("Nessuna cartella", "Questa partita non scrive sul disco.", UI_ROSSO2); return; } std::error_code ec; std::filesystem::create_directories(g.cartella_, ec); const std::string n = g.cartella_ + "registro.csv"; std::ofstream f(n, std::ios::binary | std::ios::trunc); f << g.reg.csv(); f.flush(); if (f) g.avvisa("Registro esportato", n, UI_VERDE2); else g.avvisa("Non riesco a scrivere", n, UI_ROSSO2); }, "Conti, primati, raccolte, mondi e medaglie, separati da punto e virgola");
}
