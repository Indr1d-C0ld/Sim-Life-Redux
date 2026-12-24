// L'Agenda: interventi programmati. A sinistra l'elenco, al centro che cosa e quando, a destra dove, sotto il calendario, le misure e il diario.
// Chi scrive un programma lavora su una bozza: il mondo cambia solo quando la bozza entra in agenda.
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "gioco.hpp"

using namespace gra;
using namespace eco;

static const Px COLORE_AZIONE[int(Azione::N)] = {UI_ARANCIO, UI_BLU2, UI_VERDE2, UI_ROSSO2, UI_VERDE, PRATO[8], LEGNO[6], UI_ORO2, UI_ROSSO, UI_ORO, UI_VIOLA, BOSCO[7], UI_ROSA, TERRA[6], gra::FUOCO[4], LEGNO[4], ROCCIA[7], UI_ROSSO, UI_CIANO};
static const char* const ICONA_AZIONE[int(Azione::N)] = {"temperatura", "pioggia", "crescita", "caccia", "contagio", "pascolo", "arvicole", "libera", "rimuovi", "riserve", "genoma", "semina", "fiori", "concime", "fuoco", "taglia", "muro", "calamita", "leggi"};
static const char* const STAGIONE_[4] = {"Primavera", "Estate", "Autunno", "Inverno"};

static std::string migliaia(double v) { std::string s = std::to_string(static_cast<long long>(v)); for (int k = int(s.size()) - 3; k > 0; k -= 3) s.insert(size_t(k), "."); return s; }
static std::string giorni(int n) { return std::to_string(n) + (n == 1 ? " giorno" : " giorni"); }
static std::string fra(int n) { return n <= 1 ? "domani" : "fra " + giorni(n); }
std::string descrivi_calendario(const Programma& p) {
  std::string s = data(p.primo) + (p.durata == 1 ? ", un giorno" : ", " + giorni(p.durata)); if (p.volte == 1) return s;
  return s + (p.ogni == p.durata ? ", di seguito" : ", ogni " + std::to_string(p.ogni)) + (p.volte == 0 ? ", senza fine" : ", " + std::to_string(p.volte) + " volte");
}
static std::string stato(const Mondo& m, const Programma& p) {
  if (p.sospeso) return "sospeso";
  if (attivo(p, m.giorno)) { const int restano = p.volte == 0 && p.ogni == p.durata ? -1 : p.durata - 1 - (m.giorno - p.primo) % p.ogni; return restano < 0 ? "attivo, senza fine" : restano ? "attivo, ancora " + giorni(restano) : "attivo, ultimo giorno"; }
  const int g = prossimo(p, m.giorno); return g < 0 ? "finito" : fra(g - m.giorno);
}
static std::string quanto(const Programma& p) {      // il valore, detto come nella pagina delle leggi
  if (p.azione == Azione::Legge) { const Legge& l = LEGGI[size_t(p.quale)]; if (l.min < 0 && l.campo != &Regole::calore && p.valore < 0) return "decide ogni villaggio"; }
  return valore_scritto(p);
}
static std::string colpiti(Azione a, int n) {
  switch (a) { case Azione::Libera: return std::to_string(n) + " liberati"; case Azione::Rimuovi: return std::to_string(n) + " tolti"; case Azione::Riserve: case Azione::Carattere: return std::to_string(n) + (n == 1 ? " animale" : " animali");
    case Azione::Semina: return std::to_string(n) + (n == 1 ? " albero" : " alberi"); case Azione::Fiori: return std::to_string(n) + (n == 1 ? " fiore" : " fiori"); case Azione::Taglia: return std::to_string(n) + " abbattuti"; default: return ""; }
}
static bool diversi(const Programma& a, const Programma& b) { return a.azione != b.azione || a.eta != b.eta || a.quale != b.quale || a.chi != b.chi || a.valore != b.valore || std::memcmp(&a.area, &b.area, sizeof(Area)) || a.primo != b.primo || a.durata != b.durata || a.ogni != b.ogni || a.volte != b.volte || a.nome != b.nome; }

// ---------------------------------------------------------------- la bozza
void Gioco::apri_programma(std::uint32_t id) {
  const Programma* p = programma_di(m, id); st.tendina.clear(); if (penna_.campo == "nome del programma") penna_ = {};
  if (!p) { bozza_nuova(programma(m, Azione::Calore)); return; } st.programma = id; st.bozza = *p; st.bozza.traccia.clear(); st.bozza_c = true;
}
void Gioco::bozza_nuova(const Programma& p) { st.programma = 0; st.bozza = p; st.bozza.id = 0; st.bozza.sospeso = 0; st.bozza.traccia.clear(); rimetti(m, st.bozza); st.bozza_c = true; st.tendina.clear(); }
void Gioco::programma_qui(int c) {               // dalla mappa: una bozza con il centro nel punto che si sta guardando
  if (c < 0) return; Programma p = programma(m, Azione::Pioggia); p.area.forma = Forma::Cerchio; p.area.centro = c; bozza_nuova(p); st.agenda = 0; if (pagina != Pagina::Agenda) apri(Pagina::Agenda);
}
bool Gioco::metti_in_agenda() {
  if (st.programma) { toccato_ = true; if (!cambia_programma(m, st.bozza)) return false; apri_programma(st.programma); suoni_.push_back(Suono::Scoperta); return true; }
  const std::uint32_t id = programma_nuovo(m, st.bozza); if (!id) { avvisa("L'agenda è piena", "Al massimo " + std::to_string(PROGRAMMI_MASSIMO) + " programmi insieme: cancella quelli finiti.", UI_ROSSO2); suoni_.push_back(Suono::Errore); return false; }
  toccato_ = true; apri_programma(id); suoni_.push_back(Suono::Scoperta); return true;
}
void Gioco::togli_programma(std::uint32_t id) {
  auto& v = m.agenda.v; size_t k = 0; while (k < v.size() && v[k].id != id) ++k; if (k == v.size()) return;
  toccato_ = true; st.tolti.push_back(v[k]); cancella_programma(m, id); if (st.zona == id) st.zona = 0;
  if (v.empty()) bozza_nuova(programma(m, Azione::Calore)); else apri_programma(v[std::min(k, v.size() - 1)].id);
}
void Gioco::prova_programma(std::uint32_t id) {
  const int f = fattore("agenda"); if (f < 0) return; pro.fattore = f; pro.programma = id; int fine = 0;
  for (const auto& p : m.agenda.v) if (!id || p.id == id) { const int u = ultimo_giorno(p); fine = std::max(fine, u < 0 ? std::max(0, p.primo - m.giorno) + GIORNI_ANNO * 2 : u - m.giorno + GIORNI_ANNO / 2); }
  pro.giorni = std::clamp((fine + 29) / 30 * 30, 60, 960); if (pagina != Pagina::Laboratorio) apri(Pagina::Laboratorio);
}

// ---------------------------------------------------------------- attrezzi
void Disegno::scelta(Rett r, const std::string& nome, const std::vector<std::string>& voci, int quale, std::function<void(int)> f, const std::vector<std::string>& aiuti, const char* const* icone) {
  const int n = int(voci.size()); if (!n) return; quale = std::clamp(quale, 0, n - 1);
  bottone({r.x, r.y, 15, r.h}, "←", false, [f, quale, n] { f((quale + n - 1) % n); }); g.zone_.back().nome = nome + " ←"; bottone({r.x + r.w - 15, r.y, 15, r.h}, "→", false, [f, quale, n] { f((quale + 1) % n); }); g.zone_.back().nome = nome + " →";
  const Rett q{r.x + 16, r.y, r.w - 32, r.h}; const bool aperta = g.st.tendina == nome, su = sopra(q); t.riempi(q, su || aperta ? UI_ALTO : UI_FONDO); t.cornice(q, aperta ? UI_ORO : su ? UI_BORDO2 : UI_BORDO);
  int x = q.x + 7; if (icone) { t.figura(icona(icone[quale]), q.x + 11, q.y + q.h / 2); x += 14; } const Rett prima = t.taglio(); t.taglia({q.x, q.y, q.w - 12, q.h}); testo(x, q.y + (q.h - 7) / 2, voci[size_t(quale)], UI_BIANCO); t.taglia(prima); for (int k = 0; k < 3; ++k) t.riempi({q.x + q.w - 11 + k, q.y + q.h / 2 - 1 + k, 5 - 2 * k, 1}, UI_TENUE);
  Gioco::Zona z; z.r = q; z.nome = nome; z.aiuto = aperta ? "" : "Clic per l'elenco, rotella per scorrere"; z.premi = [this, nome, aperta] { g.st.tendina = aperta ? "" : nome; }; z.rotella = [f, quale, n](int v) { f((quale + n - v % n) % n); }; g.zone_.push_back(std::move(z));
  if (aperta) dopo_ = [this, q, nome, voci, quale, f, aiuti, icone, n] {
    const int alto = icone ? 14 : 12, col = n > 60 ? 3 : n > 24 ? 2 : 1, righe = (n + col - 1) / col, w = std::max(q.w, col * 128), h = righe * alto + 4; Rett p{std::min(q.x, LARGO - 14 - w), q.y + q.h + 1, w, h}; if (p.y + p.h > 520) p.y = std::max(50, 520 - p.h);
    zona({0, 0, LARGO, ALTO}, "chiudi l'elenco", [this] { g.st.tendina.clear(); }); pannello(p, UI_FONDO); t.cornice(p, UI_ORO);
    for (int k = 0; k < n; ++k) { const Rett v{p.x + 2 + k / righe * ((w - 4) / col), p.y + 2 + k % righe * alto, (w - 4) / col, alto}; if (sopra(v)) t.riempi(v, UI_ALTO); int xx = v.x + 6; if (icone) { t.figura(icona(icone[k]), v.x + 10, v.y + alto / 2); xx += 14; } t.taglia(v); testo(xx, v.y + (alto - 7) / 2, voci[size_t(k)], k == quale ? UI_ORO2 : UI_TESTO); t.intera(); zona(v, nome + ": " + voci[size_t(k)], [this, f, k] { g.st.tendina.clear(); f(k); }, size_t(k) < aiuti.size() ? aiuti[size_t(k)] : ""); }
  };
}
void Disegno::passi(int x, int y, const std::string& nome, int grande, std::function<void(int)> f) {
  const int d[4] = {-grande, -1, 1, grande}; for (int k = 0; k < 4; ++k) { bottone({x + k * 27, y, 25, 15}, (d[k] < 0 ? "−" : "+") + std::to_string(std::abs(d[k])), false, [f, q = d[k]] { f(q); }); g.zone_.back().nome = nome + " " + (d[k] < 0 ? "−" : "+") + std::to_string(std::abs(d[k])); }
}
// L'area di un programma sulla cartina: fuori in ombra, dentro a colori pieni, tratteggiato ciò che i filtri escludono. Si rifà solo quando cambia qualcosa.
const Disegno::Ritaglio& Disegno::ritaglia(const Programma& p) {
  const Mondo& m = g.m; std::string k(reinterpret_cast<const char*>(&p.area), sizeof(Area)); for (const double v : {double(m.seme), double(m.giorno), double(m.N), double(p.azione), double(p.chi), double(p.eta), m.aggiunti, m.tolti, double(m.animali.size())}) k += "|" + std::to_string(v);
  Ritaglio& r = ritaglio_; if (r.chiave == k) return r; r.chiave = k; r.celle = r.animali = r.villaggi = r.muro = 0; maschera_area(m, p.area, r.z);
  const bool tutto = p.area.forma == Forma::Ovunque, legge = p.azione == Azione::Legge; const int cx = m.x(p.area.centro), cy = m.y(p.area.centro);
  const auto dentro = [&](int x, int y) { const int dx = x - cx, dy = y - cy; return tutto || (p.area.forma == Forma::Cerchio ? dx * dx + dy * dy <= p.area.rx * p.area.rx + p.area.rx : std::abs(dx) <= p.area.rx && std::abs(dy) <= p.area.ry); };
  std::vector<std::uint8_t> q(static_cast<size_t>(m.N)), muro(static_cast<size_t>(m.N)); for (int i = 0; i < m.N; ++i) q[size_t(i)] = std::uint8_t(limita(m.quota[i]) * 255);
  if (p.azione == Azione::Barriera) for (const int i : contorno(m, p.area)) { muro[size_t(i)] = 1; ++r.muro; }
  std::vector<Px> c(static_cast<size_t>(m.N)); for (int i = 0; i < m.N; ++i) { const Px b = in_rilievo(q, i, COLORE_MANTO[int(manto(m, i))]); const int z = r.z[size_t(i)]; r.celle += z == 1; c[size_t(i)] = muro[size_t(i)] ? Px(UI_ROSSO2) : legge || z == 1 || z == 3 ? b : z == 2 ? OMBRA[3][b] : OMBRA[5][b]; }
  r.carta = Figura(320, 180); for (int y = 0; y < 180; ++y) for (int x = 0; x < 320; ++x) {
    const int u = x * m.L / 320, w = y * m.A / 180, i = u + w * m.L; Px v = c[size_t(i)]; if (!legge && r.z[size_t(i)] == 2 && ((x + y) & 3) == 0) v = COLORE_MANTO[int(manto(m, i))];
    if (!tutto && dentro(u, w)) { const auto orlo = [&](int xx, int yy) { return xx < 0 || yy < 0 || xx >= 320 || yy >= 180 || !dentro(xx * m.L / 320, yy * m.A / 180); }; if (orlo(x - 1, y) || orlo(x + 1, y) || orlo(x, y - 1) || orlo(x, y + 1)) v = UI_CIANO; }
    r.carta.at(x, y) = v; }
  for (const auto& w : m.villaggi) if (w.finito < 0) { r.villaggi += r.z[size_t(w.cella)] != 0; const int x = px(0, w.cella, 2), y = py(0, w.cella, 2); for (int j = -2; j <= 2; ++j) for (int i = -2; i <= 2; ++i) r.carta.metti(x + i, y + j, std::abs(i) == 2 || std::abs(j) == 2 ? NERO : Px(STEMMI.inizio + w.tinta % 12)); }
  r.animali = bersagli(m, p); return r;
}
void Disegno::chip_agenda(int x) {               // sul mondo: quanti programmi agiscono oggi, o quando comincia il prossimo
  const Mondo& m = g.m; int ora = 0, poi = -1; const Programma* chi = nullptr; for (const auto& p : m.agenda.v) { if (attivo(p, m.giorno)) { ++ora; chi = &p; } else if (const int q = prossimo(p, m.giorno); q >= 0 && (poi < 0 || q < poi)) { poi = q; if (!ora) chi = &p; } }
  if (ora || poi >= 0) { bottone({x, 22, 132, 16}, ora > 1 ? std::to_string(ora) + " programmi attivi" : ora ? std::string("1 programma attivo") : "agenda: " + fra(poi - m.giorno), false, [this, id = chi->id] { g.apri_programma(id); g.apri(Pagina::Agenda); }, (ora ? "In corso: «" : "Il prossimo: «") + nome_programma(m, *chi) + "». Clic: apri l'agenda (F2)", "agenda"); g.zone_.back().nome = "chip dell'agenda"; }
  if (const Programma* z = g.st.zona ? programma_di(m, g.st.zona) : nullptr) { const Rett r{x, 40, 132, 16}; bottone(r, "", false, [this] { g.st.zona = 0; }, "Area di «" + nome_programma(m, *z) + "»: clic per nasconderla"); g.zone_.back().nome = "nascondi l'area"; t.riempi({r.x + 6, r.y + 5, 6, 6}, UI_CIANO); t.taglia({r.x, r.y, r.w - 14, r.h}); testo(r.x + 17, r.y + 5, nome_programma(m, *z), UI_CHIARO); t.intera(); testo(r.x + r.w - 11, r.y + 5, "×", UI_TENUE); }
}

// ---------------------------------------------------------------- la pagina
void Disegno::agenda() {
  auto& s = g.st; const Mondo& m = g.m; if (s.programma && !programma_di(m, s.programma)) s.bozza_c = false;
  if (!s.bozza_c) { if (m.agenda.v.empty()) g.bozza_nuova(programma(m, Azione::Calore)); else g.apri_programma(m.agenda.v.front().id); }
  if (!s.programma && s.bozza.primo <= m.giorno) s.bozza.primo = m.giorno + 1;
  int att = 0; for (const auto& p : m.agenda.v) att += attivo(p, m.giorno); const std::string quanti = m.agenda.v.empty() ? "Interventi programmati: che cosa, dove, quando. Ancora nessuno." : std::to_string(m.agenda.v.size()) + (m.agenda.v.size() == 1 ? " programma, " : " programmi, ") + std::to_string(att) + (att == 1 ? " attivo" : " attivi") + " oggi.";
  titolo("Agenda", quanti); schede({"Programmi", "Protocolli"}, s.agenda, 700, 25); dopo_ = {};
  if (s.agenda == 1) agenda_protocolli();
  else {
    agenda_elenco({14, 54, 226, 464}); agenda_modulo({246, 54, 340, 312}); agenda_area({592, 54, 354, 312});
    const Rett r{246, 372, 700, 146}; pannello(r); schede({"Calendario", "Prima e dopo", "Diario"}, s.agenda_sotto, r.x + 6, r.y + 4);
    if (s.agenda_sotto == 0) agenda_calendario(r); else if (s.agenda_sotto == 1) agenda_traccia(r); else agenda_diario(r);
  }
  if (dopo_) std::exchange(dopo_, {})(); else s.tendina.clear();
}

void Disegno::agenda_elenco(Rett r) {
  const Mondo& m = g.m; auto& s = g.st; const auto& v = m.agenda.v; pannello(r); testo(r.x + 10, r.y + 8, "Programmi", UI_ORO2); testo(r.x + r.w - 10, r.y + 8, std::to_string(v.size()) + " su " + std::to_string(PROGRAMMI_MASSIMO), UI_TENUE, Lato::Destra);
  const int righe = 15, alta = 25; g.scorri_ = std::clamp(g.scorri_, 0, std::max(0, int(v.size()) - righe)); rotella({r.x, r.y, r.w, 22 + righe * alta}, "elenco dell'agenda", 1);
  if (v.empty()) paragrafo(r.x + 10, r.y + 28, r.w - 20, "Scegli qui accanto un'azione, il luogo e i giorni, poi «Metti in agenda». In «Protocolli» ci sono otto esempi già pronti.", UI_TENUE);
  for (int k = 0; k < righe && k + g.scorri_ < int(v.size()); ++k) {
    const Programma& p = v[size_t(k + g.scorri_)]; const Rett q{r.x + 2, r.y + 22 + k * alta, r.w - 4, alta - 1}; const bool qui = s.programma == p.id, ora = attivo(p, m.giorno), finito = !p.sospeso && !ora && prossimo(p, m.giorno) < 0; if (qui || sopra(q)) t.riempi(q, UI_ALTO); t.riempi({q.x, q.y, 3, q.h}, p.sospeso || finito ? Px(UI_BORDO) : COLORE_AZIONE[int(p.azione)]);
    zona(q, "programma " + std::to_string(p.id), [this, id = p.id] { g.apri_programma(id); }, nome_programma(m, p) + ": " + scheda(p).nome + (quanto(p).empty() ? "" : " " + quanto(p)) + ". " + descrivi_area(m, p.area) + ". " + descrivi_calendario(p) + ".");
    t.figura(icona(ICONA_AZIONE[int(p.azione)]), q.x + 14, q.y + 12); t.taglia({q.x, q.y, q.w - 22, q.h}); testo(q.x + 25, q.y + 4, nome_programma(m, p), qui ? UI_ORO2 : finito || p.sospeso ? UI_TENUE : UI_CHIARO); testo(q.x + 25, q.y + 14, stato(m, p), ora ? UI_VERDE2 : UI_TENUE); t.intera();
    if (!finito) { bottone({q.x + q.w - 19, q.y + 4, 16, 16}, "", p.sospeso, [this, id = p.id, si = !p.sospeso] { g.toccato_ = true; sospendi(g.m, id, si); g.st.bozza.sospeso = 0; }, p.sospeso ? "Riprendi" : "Sospendi: resta in agenda ma non agisce", p.sospeso ? "va" : "pausa"); g.zone_.back().nome = "sospendi " + std::to_string(p.id); }
  }
  if (int(v.size()) > righe) { const int h = righe * alta, b = std::max(12, h * righe / int(v.size())); t.riempi({r.x + r.w - 3, r.y + 22 + (h - b) * g.scorri_ / std::max(1, int(v.size()) - righe), 2, b}, UI_BORDO2); }
  const int y = r.y + r.h - 60; t.riempi({r.x + 1, y - 5, r.w - 2, 1}, UI_BORDO); bottone({r.x + 8, y, 68, 17}, "Nuovo", !s.programma, [this] { Programma p = programma(g.m, g.st.bozza.azione); g.bozza_nuova(p); }, "Una bozza vuota: entra in agenda quando lo dici tu");
  if (const Programma* p = programma_di(m, s.programma)) { bottone({r.x + 79, y, 68, 17}, "Duplica", false, [this, c = *p] { Programma q = c; if (!q.nome.empty()) q.nome += " bis"; g.bozza_nuova(q); }, "Una bozza uguale, da ritoccare"); bottone({r.x + 150, y, 68, 17}, "Cancella", false, [this, id = p->id] { g.togli_programma(id); }, "Lo toglie dall'agenda. I suoi effetti già avvenuti restano"); }
  if (!s.tolti.empty()) { bottone({r.x + 8, y + 19, 210, 17}, "", false, [this] { auto& q = g.st.tolti; if (q.empty() || g.m.agenda.v.size() >= PROGRAMMI_MASSIMO) return; const std::uint32_t id = q.back().id; g.toccato_ = true; g.m.agenda.v.push_back(std::move(q.back())); q.pop_back(); g.apri_programma(id); }, "Rimette in agenda l'ultimo programma cancellato"); g.zone_.back().nome = "Rimetti"; t.taglia({r.x + 8, y + 19, 206, 17}); testo(r.x + 16, y + 24, "Rimetti «" + nome_programma(m, s.tolti.back()) + "»", UI_TESTO); t.intera(); }
  if (!v.empty()) { const bool sicuro = g.tempo_ - s.sicuro < 4; bottone({r.x + 8, y + 38, 210, 17}, sicuro ? "Sicuro? Clic di nuovo per svuotarla" : "Svuota l'agenda", sicuro, [this, sicuro] { if (!sicuro) { g.st.sicuro = g.tempo_; return; } g.st.sicuro = -9; while (!g.m.agenda.v.empty()) g.togli_programma(g.m.agenda.v.back().id); }); g.zone_.back().nome = "Svuota l'agenda"; }
}

void Disegno::agenda_modulo(Rett r) {
  const Mondo& m = g.m; auto& s = g.st; Programma& b = s.bozza; const SchedaAzione& sa = scheda(b); const Programma* vero = programma_di(m, s.programma); const bool cambiata = vero && diversi(*vero, b); pannello(r);
  const int a = r.x + 10, w = r.w - 20, c = a + 62; int y = r.y + 8; auto cambia = [this](auto f) { f(g.st.bozza); rimetti(g.m, g.st.bozza); };
  // che cosa
  std::vector<std::string> nomi, spiega; for (const auto& q : AZIONI) { nomi.push_back(q.nome); spiega.push_back(std::string(q.spiega) + "."); }
  testo(a, y + 6, "Che cosa", UI_ORO2); scelta({c, y, w - 62, 18}, "azione", nomi, int(b.azione), [this](int k) {
    Programma& o = g.st.bozza; if (int(o.azione) == k) return; Programma n = programma(g.m, Azione(k)); n.id = o.id; n.nome = o.nome; n.primo = o.primo; n.area.sorte = o.area.sorte;
    if (o.azione != Azione::Legge && n.azione != Azione::Legge && !(n.azione == Azione::Barriera && o.area.forma == Forma::Ovunque)) n.area = o.area; if (o.volte != 1) { n.ogni = o.ogni; n.volte = o.volte; } rimetti(g.m, n); o = std::move(n); }, spiega, ICONA_AZIONE); y += 22;
  paragrafo(a, y, w, std::string(sa.spiega) + ".", UI_TENUE, 2); y += 25;
  if (const int n = quanti_quali(m, b.azione); n > 0) { static const char* const Q[7] = {"", "Specie", "Pianta", "Colore", "Gene", "Quale", "Legge"}; std::vector<std::string> v; for (int k = 0; k < n; ++k) v.push_back(nome_quale(m, b.azione, k)); std::vector<std::string> sp; if (sa.quale == Quale::Norma) for (const auto& l : LEGGI) sp.push_back(l.spiega);
    testo(a, y + 5, Q[int(sa.quale)], UI_TESTO); scelta({c, y, w - 62, 16}, "quale", v, b.quale, [this](int k) { Programma& o = g.st.bozza; o.quale = std::int16_t(k); if (o.azione == Azione::Legge) o.valore = regole_proprie(g.m).*(LEGGI[size_t(k)].campo); rimetti(g.m, o); }, sp); y += 20; }
  float mn, mx, pa; limiti(b, mn, mx, pa); if (mx > mn) { testo(a, y + 4, "Quanto", UI_TESTO); const std::string q = quanto(b); const int lq = std::max(56, largo(q) + 4); cursore({c, y, w - 62 - lq, 15}, "valore", b.valore, mn, mx, pa, [cambia](float v) { cambia([v](Programma& p) { p.valore = v; }); }, COLORE_AZIONE[int(b.azione)], b.azione == Azione::Legge ? regole_di(m.scenario).*(LEGGI[size_t(b.quale)].campo) : mn < 0 ? 0.f : NAN); testo(a + w, y + 4, q, UI_BIANCO, Lato::Destra); y += 19; }
  if (sa.bestie) {
    std::vector<std::string> v; std::vector<int> id; for (int k = -1; k >= -7; --k) { v.push_back(nome_chi(m, k)); id.push_back(k); } for (size_t k = 0; k < m.specie.size(); ++k) if (m.specie[k].viva > 0 || int(k) == b.chi) { v.push_back(m.specie[k].latino); id.push_back(int(k)); }
    testo(a, y + 5, "Chi", UI_TESTO); scelta({c, y, w - 62, 16}, "chi", v, int(std::find(id.begin(), id.end(), int(b.chi)) - id.begin()), [cambia, id](int k) { cambia([&](Programma& p) { p.chi = std::int16_t(id[size_t(k)]); }); }); y += 19;
    for (int k = 0; k < 3; ++k) bottone({c + k * 86, y, 84, 15}, NOME_ETA[k], b.eta == k, [cambia, k] { cambia([k](Programma& p) { p.eta = std::uint8_t(k); }); }); y += 19;
  }
  // quando
  y = std::max(y + 3, r.y + 137); t.riempi({a, y - 5, w, 1}, UI_BORDO); testo(a, y + 4, "Quando", UI_ORO2); testo(c, y + 4, data(b.primo), UI_BIANCO); testo(c + 62, y + 4, b.primo > m.giorno ? fra(b.primo - m.giorno) : "già cominciato", UI_TENUE); passi(a + w - 106, y, "comincia", 10, [cambia, og = m.giorno](int d) { cambia([&](Programma& p) { p.primo = std::max(og + 1, p.primo + d); }); }); y += 18;
  for (int k = 0; k < 4; ++k) { bottone({c + k * 65, y, 63, 15}, STAGIONE_[k], b.primo > m.giorno && b.primo == prossima_data(m.giorno, k, 1), [cambia, k, og = m.giorno] { cambia([&](Programma& p) { p.primo = prossima_data(og, k, 1); }); }, std::string("Il primo giorno della prossima ") + (k == 2 ? "stagione d'autunno" : k == 3 ? "stagione d'inverno" : k ? "estate" : "primavera")); } y += 19;
  testo(a, y + 4, "Per", UI_TESTO); testo(c, y + 4, giorni(b.durata), UI_BIANCO); passi(a + w - 106, y, "durata", 10, [cambia](int d) { cambia([d](Programma& p) { const bool attaccati = p.volte == 1; p.durata = std::max(1, p.durata + d); if (attaccati) p.ogni = std::max(GIORNI_ANNO, p.durata); else if (p.ogni < p.durata) p.ogni = p.durata; }); }); y += 18;
  static const char* const R[4] = {"Una volta", "Ogni mese", "Ogni anno", "Su misura"}; const int modo = b.volte == 1 ? 0 : b.ogni == GIORNI_STAGIONE ? 1 : b.ogni == GIORNI_ANNO ? 2 : 3; testo(a, y + 4, "Si ripete", UI_TESTO); for (int k = 0; k < 4; ++k) bottone({c + k * 65, y, 63, 15}, R[k], modo == k, [cambia, k] { cambia([k](Programma& p) { if (k == 0) { p.volte = 1; return; } if (p.volte == 1) p.volte = 3; p.ogni = k == 1 ? GIORNI_STAGIONE : k == 2 ? GIORNI_ANNO : p.ogni == GIORNI_STAGIONE || p.ogni == GIORNI_ANNO ? p.ogni + 10 : p.ogni; if (k < 3) p.durata = std::min(p.durata, p.ogni); }); }, k == 1 ? "Ogni trenta giorni, cioè una volta per stagione" : ""); y += 19;
  if (b.volte != 1) {
    testo(c, y + 4, "ogni " + giorni(b.ogni), UI_BIANCO); passi(a + w - 106, y, "intervallo", 10, [cambia](int d) { cambia([d](Programma& p) { p.ogni = std::max(p.durata, p.ogni + d); }); }); y += 18;
    testo(c, y + 4, b.volte ? std::to_string(b.volte) + " volte" : "senza fine", UI_BIANCO); bottone({c + 62, y, 63, 15}, "Senza fine", b.volte == 0, [cambia] { cambia([](Programma& p) { p.volte = p.volte ? 0 : 3; }); }); passi(a + w - 106, y, "volte", 5, [cambia](int d) { cambia([d](Programma& p) { p.volte = p.volte ? std::clamp(p.volte + d, 2, 999) : 10; }); });
  }
  // il nome e che cosa farne
  y = r.y + r.h - 64; testo(a, y + 6, "Nome", UI_TESTO); casella({c, y, w - 62, 17}, "nome del programma", b.nome, nome_programma(m, b), 60, [cambia](const std::string& n) { cambia([&](Programma& p) { p.nome = n; }); }); y += 23;
  const int u = ultimo_giorno(b); const bool tardi = u >= 0 && u <= m.giorno;
  if (!vero) bottone({a, y, w, 22}, "Metti in agenda", true, [this] { g.metti_in_agenda(); });
  else if (cambiata) { bottone({a, y, w * 2 / 3 - 2, 22}, "Applica le modifiche", true, [this] { g.metti_in_agenda(); }); bottone({a + w * 2 / 3 + 2, y, w / 3 - 2, 22}, "Lascia com'era", false, [this] { g.apri_programma(g.st.programma); }); }
  else { const int q = (w - 8) / 3; const bool mostra = s.zona == s.programma; bottone({a, y, q, 22}, mostra ? "Nascondi l'area" : "Mostra sul mondo", mostra, [this, mostra, cen = int(b.area.centro), tutto = b.area.forma == Forma::Ovunque || b.area.rx > 18 || b.area.ry > 9] { g.st.zona = mostra ? 0 : g.st.programma; if (!mostra) { if (tutto) { g.pagina = Pagina::Mondo; g.v.carta = true; } else g.vai(cen); } }, "Il contorno resta sulla mappa finché non lo togli");
    if (!tardi) bottone({a + q + 4, y, q, 22}, "Metti alla prova", false, [this] { g.prova_programma(g.st.programma); }, "Nel laboratorio: coppie di mondi uguali, con e senza questo programma"); bottone({a + 2 * q + 8, y, q, 22}, "Vai sul posto", false, [this, cen = int(b.area.centro)] { g.vai(cen); }); }
  testo(a, r.y + r.h - 13, !vero ? "È una bozza: finché non entra in agenda il mondo non cambia." : cambiata ? "Modifiche non ancora applicate." : tardi ? "Finito. Duplicalo per ripeterlo." : descrivi_calendario(b) + ".", cambiata ? UI_ORO2 : UI_TENUE);
}

void Disegno::agenda_area(Rett r) {
  const Mondo& m = g.m; Programma& b = g.st.bozza; Area& z = b.area; pannello(r); const Rett c{r.x + 17, r.y + 9, 320, 180}; const Ritaglio& q = ritaglia(b); t.figura(q.carta, c.x, c.y);
  auto cambia = [this](auto f) { f(g.st.bozza.area); rimetti(g.m, g.st.bozza); };
  t.taglia(c); for (const auto& p : m.agenda.v) if (p.id != g.st.programma && p.area.forma != Forma::Ovunque && (p.sospeso || attivo(p, m.giorno) || prossimo(p, m.giorno) >= 0)) {      // gli altri programmi, appena accennati
    const float k = 320.f / float(m.L), cx = float(c.x) + (float(m.x(p.area.centro)) + .5f) * k, cy = float(c.y) + (float(m.y(p.area.centro)) + .5f) * k, rx = (float(p.area.rx) + .5f) * k, ry = (float(p.area.ry) + .5f) * k; const Px l = COLORE_AZIONE[int(p.azione)];
    if (p.area.forma == Forma::Rettangolo) { for (int x = int(cx - rx); x <= int(cx + rx); x += 3) { t.pixel(x, int(cy - ry), l); t.pixel(x, int(cy + ry), l); } for (int y = int(cy - ry); y <= int(cy + ry); y += 3) { t.pixel(int(cx - rx), y, l); t.pixel(int(cx + rx), y, l); } } else { const int n = std::max(8, int(rx * 2)); for (int i = 0; i < n; ++i) { const float a = float(i) * 6.2831853f / float(n); t.pixel(int(cx + std::cos(a) * rx), int(cy + std::sin(a) * rx), l); } } }
  t.intera(); t.cornice({c.x - 1, c.y - 1, 322, 182}, UI_BORDO2); int y = c.y + 187; const int a = r.x + 10, w = r.w - 20;
  if (b.azione == Azione::Legge) { testo(a, y + 4, "Dove", UI_ORO2); paragrafo(a + 48, y + 4, w - 48, "In tutto il mondo: una legge non ha confini. Per un effetto locale usa temperatura, pioggia, crescita, caccia o contagio.", UI_TESTO); return; }
  { Gioco::Zona n; n.r = c; n.nome = "mappa dell'agenda"; n.aiuto = "Clic: sposta il centro. Trascina: allarga l'area. Rotella: più grande o più piccola"; n.trascina = [this, c](int mx, int my) {
      Area& k = g.st.bozza.area; const Griglia& o = g.m; const int x = std::clamp(mx - c.x, 0, 319) * o.L / 320, v = std::clamp(my - c.y, 0, 179) * o.A / 180;
      if (g.strappo_ == 0) { if (k.forma == Forma::Ovunque) k.forma = Forma::Cerchio; k.centro = x + v * o.L; g.strappo_x_ = mx; g.strappo_y_ = my; } else if (std::abs(mx - g.strappo_x_) + std::abs(my - g.strappo_y_) >= 4) { const int dx = std::abs(x - o.x(k.centro)), dy = std::abs(v - o.y(k.centro)); if (k.forma == Forma::Cerchio) k.rx = k.ry = std::int16_t(std::lround(std::hypot(dx, dy))); else { k.rx = std::int16_t(dx); k.ry = std::int16_t(dy); } }
      rimetti(g.m, g.st.bozza); }; n.rotella = [this](int v) { Area& k = g.st.bozza.area; if (k.forma == Forma::Ovunque) return; k.rx = std::int16_t(std::max(0, k.rx + v)); k.ry = std::int16_t(std::max(0, k.ry + v)); rimetti(g.m, g.st.bozza); }; g.zone_.push_back(std::move(n)); }
  testo(a, y + 4, "Dove", UI_ORO2); for (int k = 0; k < int(Forma::N); ++k) bottone({a + 48 + k * 96, y, 94, 15}, NOME_FORMA[k], int(z.forma) == k, [cambia, k] { cambia([k](Area& o) { o.forma = Forma(k); }); }); y += 18;
  const int mezzo = (w - 48) / 2, lm = m.L / 2; if (z.forma == Forma::Cerchio) { testo(a, y + 4, "Raggio", UI_TESTO); cursore({a + 48, y, w - 48 - 70, 15}, "raggio", z.rx, 0, float(lm), 1, [cambia](float v) { cambia([v](Area& o) { o.rx = o.ry = std::int16_t(v); }); }, UI_CIANO); testo(a + w, y + 4, std::to_string(z.rx) + " celle", UI_BIANCO, Lato::Destra); }
  else if (z.forma == Forma::Rettangolo) { testo(a, y + 4, "Lati", UI_TESTO); cursore({a + 48, y, mezzo - 34, 15}, "larghezza", z.rx, 0, float(lm), 1, [cambia](float v) { cambia([v](Area& o) { o.rx = std::int16_t(v); }); }, UI_CIANO); testo(a + 48 + mezzo - 30, y + 4, std::to_string(z.rx * 2 + 1), UI_BIANCO); cursore({a + 48 + mezzo + 2, y, mezzo - 34, 15}, "altezza", z.ry, 0, float(m.A / 2), 1, [cambia](float v) { cambia([v](Area& o) { o.ry = std::int16_t(v); }); }, UI_CIANO); testo(a + w, y + 4, std::to_string(z.ry * 2 + 1), UI_BIANCO, Lato::Destra); }
  else testo(a + 48, y + 4, "Clic sulla cartina per scegliere un luogo.", UI_TENUE);
  y += 18; if (b.azione != Azione::Barriera) {
    std::vector<std::string> v(NOME_SOLO, NOME_SOLO + int(Solo::N)); testo(a, y + 5, "Solo", UI_TESTO); scelta({a + 48, y, 150, 16}, "filtro", v, int(z.solo), [cambia](int k) { cambia([k](Area& o) { o.solo = Solo(k); }); }, {"Tutta la terra dell'area", "Dove non ci sono alberi né edifici", "Dove c'è un albero, anche giovane", "Entro due celle dall'acqua dolce", "Dove un villaggio ha il suo territorio", "Fuori dai territori dei villaggi"});
    if (z.copertura < 100) bottone({a + 204, y, w - 204, 16}, "Altre celle", false, [cambia] { cambia([](Area& o) { o.sorte = o.sorte * 2654435761u + 1; }); }, "Un'altra estrazione della stessa quantità di celle"); y += 19;
    testo(a, y + 4, "Quota", UI_TESTO); cursore({a + 48, y, mezzo - 34, 15}, "quota minima", z.quota_min, 0, 100, 5, [cambia](float v) { cambia([v](Area& o) { o.quota_min = std::uint8_t(v); o.quota_max = std::max(o.quota_max, o.quota_min); }); }, UI_BORDO2); testo(a + 48 + mezzo - 30, y + 4, std::to_string(z.quota_min), UI_BIANCO); cursore({a + 48 + mezzo + 2, y, mezzo - 34, 15}, "quota massima", z.quota_max, 0, 100, 5, [cambia](float v) { cambia([v](Area& o) { o.quota_max = std::uint8_t(v); o.quota_min = std::min(o.quota_min, o.quota_max); }); }, UI_CIANO); testo(a + w, y + 4, std::to_string(z.quota_max), UI_BIANCO, Lato::Destra); y += 18;
    testo(a, y + 4, "Celle", UI_TESTO); cursore({a + 48, y, w - 48 - 70, 15}, "copertura", z.copertura, 5, 100, 5, [cambia](float v) { cambia([v](Area& o) { o.copertura = std::uint8_t(v); }); }, UI_CIANO); testo(a + w, y + 4, z.copertura == 100 ? "tutte" : std::to_string(z.copertura) + " su 100", UI_BIANCO, Lato::Destra);
  } else paragrafo(a, y + 4, w, "Il muro segue il contorno, guadi compresi. Il mare e i laghi chiudono già la strada. Quando il programma finisce il muro cade.", UI_TENUE);
  const bool bestie = scheda(b).bestie; std::string e = b.azione == Azione::Barriera ? "il muro occupa " + migliaia(q.muro) + " celle" : migliaia(q.celle) + (q.celle == 1 ? " cella" : " celle"); e += bestie ? ", " + migliaia(q.animali) + (q.animali == 1 ? " animale colpito" : " animali colpiti") : ""; e += ", " + std::to_string(q.villaggi) + (q.villaggi == 1 ? " villaggio" : " villaggi"); testo(a, r.y + r.h - 14, "Oggi: " + e + ".", q.celle || q.muro ? UI_CHIARO : UI_ROSSO2);
}

void Disegno::agenda_calendario(Rett r) {
  const Mondo& m = g.m; auto& s = g.st; static const int SPAN[3] = {150, 390, 1230}; static const char* const N_[3] = {"Un anno", "Tre anni", "Dieci anni"}; for (int k = 0; k < 3; ++k) bottone({r.x + r.w - 210 + k * 68, r.y + 4, 66, 16}, N_[k], s.orizzonte == k, [this, k] { g.st.orizzonte = k; });
  const int span = SPAN[std::clamp(s.orizzonte, 0, 2)], g0 = std::max(0, m.giorno - span / 8); const Rett p{r.x + 156, r.y + 36, r.w - 166, 9 * 12}; const auto X = [&](int d) { return p.x + int(double(d - g0) * p.w / span); };
  for (int x = 0; x < p.w; ++x) if (stagione(g0 + x * span / p.w) == 3) t.riempi({p.x + x, p.y, 1, p.h}, UI_ALTO);      // inverni in ombra, come nei grafici
  for (int d = (g0 + GIORNI_STAGIONE - 1) / GIORNI_STAGIONE * GIORNI_STAGIONE; d < g0 + span; d += GIORNI_STAGIONE) { const bool anno = d % GIORNI_ANNO == 0; const int x = X(d); for (int y = p.y - (anno ? 10 : 3); y < p.y + p.h; y += anno ? 1 : 3) t.pixel(x, y, anno ? UI_BORDO2 : UI_BORDO); const std::string e = anno ? "anno " + std::to_string(d / GIORNI_ANNO + 1) : std::string(NOME_STAGIONE[stagione(d)]); if (X(d + GIORNI_STAGIONE) - x > largo(e) + 5 || (anno && s.orizzonte == 2 && (X(d + GIORNI_ANNO) - x > largo(e) + 5))) if (x + largo(e) + 4 < p.x + p.w) testo(x + 3, p.y - 9, e, UI_TENUE); }
  std::vector<const Programma*> v; if (!s.programma) v.push_back(&s.bozza); for (const auto& q : m.agenda.v) v.push_back(q.id == s.programma ? &s.bozza : &q);
  const int righe = 12, su = std::clamp(g.scorri_, 0, std::max(0, int(v.size()) - righe)), oggi = X(m.giorno);
  for (int k = 0; k < righe && k + su < int(v.size()); ++k) {
    const Programma& q = *v[size_t(k + su)]; const int y = p.y + k * 9; const bool qui = &q == &s.bozza; const Rett z{r.x + 6, y, r.w - 12, 9}; if (qui || sopra(z)) { t.riempi({r.x + 6, y, 146, 9}, UI_ALTO); } t.taglia({r.x, y, 152, 9}); const std::string coda = qui && !s.programma ? " (bozza)" : ""; std::string n = nome_programma(m, q); if (largo(n + coda) > 140) { while (!n.empty() && largo(n + "…" + coda) > 140) { do n.pop_back(); while (!n.empty() && (n.back() & 0xC0) == 0x80); if (!n.empty() && (n.back() & 0xC0) == 0xC0) n.pop_back(); } n += "…"; }
    testo(r.x + 10, y + 1, n + coda, qui ? UI_ORO2 : UI_TESTO); t.intera();
    const Px c = COLORE_AZIONE[int(q.azione)]; int j = g0 > q.primo + q.durata ? (g0 - q.primo - q.durata) / q.ogni : 0; const bool sosp = programma_di(m, q.id) && programma_di(m, q.id)->sospeso;
    for (; q.volte == 0 || j < q.volte; ++j) { const int da = q.primo + j * q.ogni, a = da + q.durata; if (da >= g0 + span) break; if (a <= g0) continue; const int x0 = std::max(p.x, X(da)), x1 = std::min(p.x + p.w, std::max(X(a) - (q.ogni == q.durata && X(a) - X(da) > 3), X(da) + 2)); if (x1 <= x0) continue; const Rett b{x0, y + 2, x1 - x0, 5};
      if (sosp || (qui && !s.programma)) t.cornice(b, c); else { if (x1 > oggi) t.riempi({std::max(x0, oggi), y + 2, x1 - std::max(x0, oggi), 5}, c); if (x0 < oggi) t.riempi({x0, y + 4, std::min(x1, oggi) - x0, 2}, c); } }      // il passato è una riga sottile
    zona(z, qui ? "" : "riga " + std::to_string(q.id), [this, id = q.id] { if (id) g.apri_programma(id); }, nome_programma(m, q) + ": " + descrivi_calendario(q) + ".");
  }
  t.riempi({oggi, p.y - 2, 1, p.h + 2}, UI_BIANCO); if (v.size() > size_t(righe)) testo(r.x + 10, r.y + 26, std::to_string(su + 1) + "–" + std::to_string(std::min<int>(int(v.size()), su + righe)) + " di " + std::to_string(v.size()) + ", rotella", UI_BORDO2); rotella({r.x, p.y, 156, p.h}, "righe del calendario", 1); std::rotate(g.zone_.rbegin(), g.zone_.rbegin() + 1, g.zone_.rbegin() + std::min<long>(long(g.zone_.size()), 1 + std::min(righe, int(v.size()))));
}

void Disegno::agenda_traccia(Rett r) {
  const Mondo& m = g.m; const Programma* p = programma_di(m, g.st.programma); const int cx = r.x + r.w / 2;
  if (!p) { testo(cx, r.y + 68, "Metti il programma in agenda: da quel momento la sua area si misura ogni sera.", UI_TENUE, Lato::Centro); return; }
  const auto& v = p->traccia; const int n = int(v.size()); if (n < 2) { testo(cx, r.y + 68, "La prima misura è di oggi. Le altre arrivano con i giorni.", UI_TENUE, Lato::Centro); return; }
  struct M { const char* nome; float Traccia::* c; int dec; const char* u; Px col; }; static const M T_[6] = {{"Erba", &Traccia::erba, 0, "%", UI_VERDE2}, {"Alberi adulti", &Traccia::alberi, 0, "", UI_CIANO}, {"Animali selvatici", &Traccia::animali, 0, "", UI_ORO}, {"Abitanti", &Traccia::abitanti, 0, "", UI_ROSA}, {"Temperatura", &Traccia::temperatura, 1, "°", UI_ARANCIO}, {"Umidità", &Traccia::umidita, 0, "%", UI_BLU2}};
  const int w = 226, h = 58; int primo = n; for (int k = 0; k < n; ++k) if (v[size_t(k)].attivo) { primo = k; break; }
  int qui = -1; for (int k = 0; k < 6; ++k) { const Rett q{r.x + 6 + k % 3 * (w + 5), r.y + 24 + k / 3 * (h + 3), w, h}; if (sopra(q)) qui = std::clamp(int(float(g.mx_ - q.x - 4) / float(w - 9) * float(n - 1) + .5f), 0, n - 1); }
  testo(r.x + 230, r.y + 9, qui >= 0 ? data(v[size_t(qui)].giorno, true) + (v[size_t(qui)].attivo ? ", attivo" : "") : "Nell'area, prima → adesso. È una misura, non una prova: quella si fa in laboratorio.", qui >= 0 ? UI_CHIARO : UI_TENUE);
  for (int k = 0; k < 6; ++k) {
    const M& e = T_[k]; const Rett q{r.x + 6 + k % 3 * (w + 5), r.y + 24 + k / 3 * (h + 3), w, h}; t.riempi(q, UI_FONDO); const Rett z{q.x + 4, q.y + 14, w - 8, h - 18}; float lo = 0, hi = 1e-6f; for (const auto& u : v) { lo = std::min(lo, u.*(e.c)); hi = std::max(hi, u.*(e.c)); }
    const auto X = [&](int i) { return z.x + int(float(i) / float(n - 1) * float(z.w - 1)); }; const auto Y = [&](float y) { return z.y + z.h - 1 - int((y - lo) / (hi - lo) * float(z.h - 1)); };
    for (int i = 0; i < n; ++i) if (v[size_t(i)].attivo) t.riempi({X(i), z.y - 1, std::max(1, (i + 1 < n ? X(i + 1) : z.x + z.w) - X(i)), z.h + 2}, UI_ALTO); if (lo < 0) for (int x = z.x; x < z.x + z.w; x += 3) t.pixel(x, Y(0), UI_BORDO2);
    for (int i = 1; i < n; ++i) { t.linea(X(i - 1), Y(v[size_t(i - 1)].*(e.c)), X(i), Y(v[size_t(i)].*(e.c)), e.col); t.linea(X(i - 1), Y(v[size_t(i - 1)].*(e.c)) - 1, X(i), Y(v[size_t(i)].*(e.c)) - 1, e.col); }
    const auto media = [&](int a, int b) { double x = 0; for (int i = a; i < b; ++i) x += double(v[size_t(i)].*(e.c)); return x / std::max(1, b - a); }; testo(q.x + 5, q.y + 3, e.nome, UI_CHIARO); std::string d;
    if (qui >= 0) { d = num(v[size_t(qui)].*(e.c), e.dec) + e.u; for (int y = z.y; y < z.y + z.h; y += 2) t.pixel(X(qui), y, UI_CHIARO); } else if (primo > 0 && primo < n) d = num(media(std::max(0, primo - 30), primo), e.dec) + e.u + " → " + num(media(std::max(primo, n - 10), n), e.dec) + e.u; else d = num(media(std::max(0, n - 10), n), e.dec) + e.u;
    testo(q.x + w - 5, q.y + 3, d, UI_BIANCO, Lato::Destra); }
  bottone({r.x + r.w - 92, r.y + 4, 86, 16}, "Esporta in CSV", false, [this, id = p->id] { if (const Programma* q = programma_di(g.m, id)) scrivi_file("area-" + std::to_string(id) + "-g" + std::to_string(g.m.giorno) + ".csv", traccia_csv(g.m, *q)); }, "Le misure dell'area, un giorno per riga");
}

void Disegno::agenda_diario(Rett r) {
  const Mondo& m = g.m; auto& s = g.st; struct Gruppo { std::uint32_t id; int da, a, celle, soggetti; float valore; std::int16_t quale; Azione azione; }; std::vector<Gruppo> v; std::vector<size_t> aperti;      // giorni di fila dello stesso programma stanno in una riga
  for (size_t k = m.agenda.atti.size(); k-- > 0;) { const auto& x = m.agenda.atti[k]; if (s.solo_questo && x.id != s.programma) continue; bool preso = false; for (size_t& i : aperti) if (v[i].id == x.id) { if (v[i].da == x.giorno + 1 && v[i].valore == x.valore && v[i].azione == x.azione) { v[i].da = x.giorno; v[i].soggetti += x.soggetti; v[i].celle = std::max(v[i].celle, x.celle); } else { i = v.size(); v.push_back({x.id, x.giorno, x.giorno, x.celle, x.soggetti, x.valore, x.quale, x.azione}); } preso = true; break; } if (!preso) { aperti.push_back(v.size()); v.push_back({x.id, x.giorno, x.giorno, x.celle, x.soggetti, x.valore, x.quale, x.azione}); } }
  if (s.programma) bottone({r.x + r.w - 220, r.y + 4, 122, 16}, "Solo questo programma", s.solo_questo, [this] { g.st.solo_questo = !g.st.solo_questo; g.st.scorri_diario = 0; }); if (!m.agenda.atti.empty()) { bottone({r.x + r.w - 92, r.y + 4, 86, 16}, "Esporta in CSV", false, [this] { scrivi_file("agenda-g" + std::to_string(g.m.giorno) + ".csv", agenda_csv(g.m)); }, "Ogni applicazione, un giorno per riga"); g.zone_.back().nome = "Esporta il diario"; }
  if (v.empty()) { testo(r.x + r.w / 2, r.y + 68, "Ancora niente: il diario si scrive quando un programma agisce.", UI_TENUE, Lato::Centro); return; }
  const int righe = 10; s.scorri_diario = std::clamp(s.scorri_diario, 0, std::max(0, int(v.size()) - righe)); { Gioco::Zona z; z.r = {r.x, r.y + 22, r.w, r.h - 22}; z.nome = "diario dell'agenda"; z.rotella = [this](int d) { g.st.scorri_diario -= d * 3; }; g.zone_.push_back(std::move(z)); }
  for (int k = 0; k < righe && k + s.scorri_diario < int(v.size()); ++k) {
    const auto& q = v[size_t(k + s.scorri_diario)]; const Programma* p = programma_di(m, q.id); const int y = r.y + 27 + k * 11 + 2; const Rett z{r.x + 4, y - 3, r.w - 8, 11}; if (sopra(z)) t.riempi(z, UI_ALTO); testo(r.x + 10, y, q.da == q.a ? data(q.a) : data(q.da) + " – " + data(q.a), UI_TENUE); t.riempi({r.x + 132, y + 1, 5, 6}, COLORE_AZIONE[int(q.azione)]); t.taglia({r.x, y - 2, 420, 12});
    const std::string che = nome_quale(m, q.azione, q.quale); testo(r.x + 144, y, p ? nome_programma(m, *p) : std::string(scheda(q.azione).nome) + (che.empty() ? "" : ", " + che) + " (cancellato)", p ? UI_CHIARO : UI_TENUE); t.intera(); if (q.a > q.da) testo(r.x + 500, y, giorni(q.a - q.da + 1), UI_TESTO, Lato::Destra); if (q.azione != Azione::Legge && q.azione != Azione::Calamita) testo(r.x + 580, y, migliaia(q.celle) + (q.celle == 1 ? " cella" : " celle"), UI_TESTO, Lato::Destra); testo(r.x + r.w - 10, y, colpiti(q.azione, q.soggetti), UI_BIANCO, Lato::Destra);
    if (p) zona(z, "", [this, id = q.id] { g.apri_programma(id); }, "Clic: apri il programma"); }
}

// ---------------------------------------------------------------- protocolli: esempi pronti, file scambiabili
void Disegno::scrivi_file(const std::string& nome, const std::string& testo_) {
  if (g.cartella_.empty()) { g.avvisa("Nessuna cartella", "Questa partita non scrive sul disco.", UI_ROSSO2); return; }
  std::error_code ec; const std::filesystem::path f = g.cartella_ + nome; std::filesystem::create_directories(f.parent_path(), ec); std::ofstream o(f, std::ios::binary | std::ios::trunc); o << testo_; o.flush(); if (o) g.avvisa("File scritto", f.string(), UI_VERDE2); else g.avvisa("Non riesco a scrivere", f.string(), UI_ROSSO2);
}
void Disegno::leggi_protocolli() {
  file_.clear(); file_letti_ = true; if (g.cartella_.empty()) return; std::error_code ec; const std::filesystem::path d = g.cartella_ + "protocolli";
  for (std::filesystem::directory_iterator i(d, ec), fine; !ec && i != fine && file_.size() < 200; i.increment(ec)) { std::error_code e2; if (i->path().extension() != ".txt" || !i->is_regular_file(e2) || i->file_size(e2) > 200000) continue; std::ifstream f(i->path(), std::ios::binary); std::ostringstream s; s << f.rdbuf(); file_.push_back({i->path().stem().string(), s.str()}); }
  std::sort(file_.begin(), file_.end());
}
static std::string nome_file(const std::string& titolo) { std::string s; for (const char c : titolo) if (std::isalnum(static_cast<unsigned char>(c)) && static_cast<unsigned char>(c) < 128) s += char(std::tolower(c)); else if (!s.empty() && s.back() != '-') s += '-'; while (!s.empty() && s.back() == '-') s.pop_back(); if (s.size() > 40) s.resize(40); return s.empty() ? "protocollo" : s; }
void Disegno::agenda_protocolli() {
  const Mondo& m = g.m; auto& s = g.st; if (!file_letti_) leggi_protocolli(); const Rett a{14, 54, 300, 464}; pannello(a); testo(a.x + 10, a.y + 8, "Pronti da usare", UI_ORO2); int y = a.y + 22; const int tot = int(ESEMPI.size() + file_.size()); s.esempio = std::clamp(s.esempio, 0, tot - 1);
  const auto voce = [&](int k, const std::string& n) { const Rett r{a.x + 2, y, a.w - 4, 17}; const bool qui = s.esempio == k; if (qui || sopra(r)) t.riempi(r, UI_ALTO); if (qui) t.riempi({r.x, r.y, 3, r.h}, UI_ORO); t.taglia(r); testo(r.x + 12, r.y + 5, n, qui ? UI_ORO2 : UI_CHIARO); t.intera(); zona(r, "protocollo " + n, [this, k] { g.st.esempio = k; }); y += 18; };
  for (size_t k = 0; k < ESEMPI.size(); ++k) voce(int(k), ESEMPI[k].nome); y += 8; testo(a.x + 10, y, "I tuoi file", UI_ORO2); if (!g.cartella_.empty()) { bottone({a.x + a.w - 104, y - 5, 96, 16}, "Rileggi la cartella", false, [this] { file_letti_ = false; }); } y += 15;
  const int posto = (a.y + a.h - 4 - y) / 18; g.scorri_ = std::clamp(g.scorri_, 0, std::max(0, int(file_.size()) - posto)); if (file_.empty()) paragrafo(a.x + 10, y, a.w - 20, g.cartella_.empty() ? "Questa partita non ha una cartella: niente file." : "Nessuno, per ora. Un protocollo è un file di testo nella cartella " + g.cartella_ + "protocolli. Si può scrivere a mano e scambiare: vale per ogni misura del mondo.", UI_TENUE); else for (int k = 0; k < posto && k + g.scorri_ < int(file_.size()); ++k) voce(int(ESEMPI.size()) + k + g.scorri_, file_[size_t(k + g.scorri_)].first);
  rotella({a.x, a.y + 180, a.w, a.h - 180}, "elenco dei protocolli", 1); std::rotate(g.zone_.rbegin(), g.zone_.rbegin() + 1, g.zone_.rbegin() + std::min<long>(long(g.zone_.size()), 1 + std::min(posto, int(file_.size()))));
  const Rett b{320, 54, 626, 316}; pannello(b); const bool pronto = s.esempio < int(ESEMPI.size()); const std::string testo_ = pronto ? ESEMPI[size_t(s.esempio)].testo : file_[size_t(s.esempio) - ESEMPI.size()].second; Letto l; std::string errore; const bool ok = leggi_protocollo(m, testo_, l, errore);
  scrivi(t, b.x + 12, b.y + 10, ok && !l.titolo.empty() ? l.titolo : pronto ? ESEMPI[size_t(s.esempio)].nome : file_[size_t(s.esempio) - ESEMPI.size()].first, UI_ORO2, Lato::Sinistra, NERO, true); int yy = b.y + 34; if (pronto) yy = paragrafo(b.x + 12, yy, b.w - 24, ESEMPI[size_t(s.esempio)].spiega, UI_CHIARO) + 6; if (!ok) { paragrafo(b.x + 12, yy, b.w - 24, "Il file non si legge: " + errore + ".", UI_ROSSO2); }
  for (size_t k = 0; ok && k < l.v.size() && yy < b.y + b.h - 70; ++k) { const Programma& p = l.v[k]; t.riempi({b.x + 12, yy, b.w - 24, 34}, UI_FONDO); t.riempi({b.x + 12, yy, 3, 34}, COLORE_AZIONE[int(p.azione)]); t.figura(icona(ICONA_AZIONE[int(p.azione)]), b.x + 27, yy + 16); testo(b.x + 42, yy + 4, nome_programma(m, p), UI_BIANCO); const std::string q = nome_quale(m, p.azione, p.quale); testo(b.x + b.w - 20, yy + 4, std::string(scheda(p).nome) + (q.empty() ? "" : ", " + q) + (quanto(p).empty() ? "" : " " + quanto(p)), UI_TESTO, Lato::Destra); testo(b.x + 42, yy + 14, descrivi_area(m, p.area) + (scheda(p).bestie ? ". " + nome_chi(m, p.chi) + (p.eta ? std::string(", ") + NOME_ETA[p.eta] : "") : "") + ".", UI_TENUE); testo(b.x + 42, yy + 24, descrivi_calendario(p) + ".", UI_TENUE); yy += 37; }
  if (ok && yy >= b.y + b.h - 70 && l.v.size() > 5) testo(b.x + 12, yy, "In tutto " + std::to_string(l.v.size()) + " programmi.", UI_TENUE); for (size_t k = 0; ok && k < l.note.size() && k < 2; ++k) testo(b.x + 12, b.y + b.h - 58 + int(k) * 11, l.note[k], UI_ORO2);
  if (ok) { const auto mette = [this, v = l.v, tit = l.titolo](bool svuota) { if (svuota) while (!g.m.agenda.v.empty()) g.togli_programma(g.m.agenda.v.back().id); int n = 0; std::uint32_t primo = 0; for (const auto& p : v) if (const std::uint32_t id = programma_nuovo(g.m, p)) { ++n; if (!primo) primo = id; } g.toccato_ = true; if (primo) g.apri_programma(primo); g.st.agenda = 0; g.suoni_.push_back(n == int(v.size()) ? Suono::Scoperta : Suono::Errore); g.avvisa(n == int(v.size()) ? "Protocollo in agenda" : "L'agenda è piena", tit + ": " + std::to_string(n) + (n == 1 ? " programma" : " programmi") + " su " + std::to_string(v.size()) + ".", n == int(v.size()) ? UI_VERDE2 : UI_ROSSO2); };
    bottone({b.x + 12, b.y + b.h - 32, 180, 22}, "Aggiungi all'agenda", true, [mette] { mette(false); }); if (!m.agenda.v.empty()) bottone({b.x + 198, b.y + b.h - 32, 180, 22}, "Metti al posto dell'agenda", false, [mette] { mette(true); }, "I programmi di adesso si tolgono; puoi ancora rimetterli uno per uno"); }
  const Rett c{320, 376, 626, 142}; pannello(c); testo(c.x + 12, c.y + 9, "Scrivi un protocollo con i programmi di adesso", UI_ORO2); int vivi = 0; for (const auto& p : m.agenda.v) { const int u = ultimo_giorno(p); vivi += u < 0 || u > m.giorno; } testo(c.x + 12, c.y + 30, "Titolo", UI_TESTO); casella({c.x + 56, c.y + 25, 300, 17}, "titolo del protocollo", s.titolo_protocollo, "Il mio protocollo", 60, [this](const std::string& n) { g.st.titolo_protocollo = n; });
  if (vivi && !g.cartella_.empty()) bottone({c.x + 364, c.y + 25, 120, 17}, "Scrivi il file", true, [this] { const std::string tit = g.st.titolo_protocollo.empty() ? "Il mio protocollo" : g.st.titolo_protocollo, base = nome_file(tit); std::string n = base; for (int k = 2; std::filesystem::exists(g.cartella_ + "protocolli/" + n + ".txt") && k < 1000; ++k) n = base + "-" + std::to_string(k); scrivi_file("protocolli/" + n + ".txt", protocollo_testo(g.m, tit)); file_letti_ = false; });
  paragrafo(c.x + 12, c.y + 50, c.w - 24, (vivi ? std::to_string(vivi) + (vivi == 1 ? " programma ha" : " programmi hanno") + " ancora giorni davanti e " + (vivi == 1 ? "entrerebbe" : "entrerebbero") + " nel file. " : "Nessun programma ha ancora giorni davanti. ") + "Le date si contano da oggi, le posizioni si adattano alla misura del mondo che legge, le specie si riconoscono dal nome o dal corpo. Lo stesso protocollo, in mondi diversi, è lo stesso esperimento.", UI_TENUE);
}
