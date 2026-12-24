#include "gioco.hpp"

#include <bit>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <utility>

using namespace gra;
using namespace eco;

const char* const NOME_PIANO[6] = {"Lepre", "Capriolo", "Cinghiale", "Volpe", "Lupo", "Castoro"};
const char* const NOME_PIANI[6] = {"Lepri", "Caprioli", "Cinghiali", "Volpi", "Lupi", "Castori"};
static const double GIORNI_AL_SECONDO[6] = {0, .14, .5, 2, 8, 60};

std::string num(double x, int d) {
  char b[48]; std::snprintf(b, sizeof b, "%.*f", d, x); std::string s = b; if (s.find_first_not_of("-0.") == std::string::npos && s[0] == '-') s.erase(0, 1);
  if (const auto p = s.find('.'); p != std::string::npos) s[p] = ','; if (!s.empty() && s[0] == '-') s = "−" + s.substr(1); return s;
}
std::string data(int g, bool lunga) {
  const int a = g / GIORNI_ANNO + 1, st = stagione(g), d = g % GIORNI_STAGIONE + 1; static const char* const C[4] = {"pri", "est", "aut", "inv"};
  return lunga ? "Anno " + std::to_string(a) + " · " + NOME_STAGIONE[st] + ", giorno " + std::to_string(d) : "a" + std::to_string(a) + " " + C[st] + " " + std::to_string(d);
}

Gioco::Gioco(std::string cartella) : cartella_(std::move(cartella)) {
  prepara_colori(); if (!cartella_.empty() && cartella_.back() != '/') cartella_ += '/';
  Caso c{7}; bozza_ = genoma_base(0, c, 0); pro.controllo = 100; pro.trattamento = 0; pro.fattore = 0;
  nuovo("riserva", 1); avvisi_.clear(); pagina = Pagina::Nuovo; leggi_registro();
}
Gioco::~Gioco() { salva_registro(); }
void Gioco::nuovo(const std::string& sc, std::uint32_t seme, int formato) {
  toccato_ = true; m = crea({sc, seme, formato}); reg.comincia(m, true); scena_.invalida(); ora_ = 0; fatti_visti_ = m.cronaca.size(); scoperte_viste_ = 0; anno_salvato_ = 0; avvisi_.clear();
  dimentica(); v = Veduta{m}; cella_scelta_ = -1; segui_ = false; specie_ = 0; mano_ = Mano::Osserva; pagina = Pagina::Mondo; pausa = false; velocita = 1;
  int b = -1; for (size_t k = 0; k < m.villaggi.size(); ++k) if (b < 0 || m.villaggi[k].abitanti > m.villaggi[size_t(b)].abitanti) b = int(k);
  int dove = b >= 0 ? int(m.villaggi[size_t(b)].cella) : m.animali.empty() ? m.N / 2 + m.L / 2 : int(m.animali[0].cella); vai(dove);
  for (const auto& s : SCENARI) if (sc == s.chiave) avvisa(s.nome, s.domanda, UI_ORO2);
}
void Gioco::dimentica() { const Studio pulito; st = pulito; st.sito = m.N / 2 + m.L / 2; penna_ = {}; esposti_.clear(); viste_.clear(); compagno_ = 0; giorni_insieme_ = 0; if (pennelli_) { pennelli_->memo_.clear(); pennelli_->sala_chiave_.clear(); } }
void Gioco::vai(int c) { if (c < 0) return; v.x = m.x(c) * 24 + 12; v.y = m.y(c) * 24 + 12; v.carta = false; pagina = Pagina::Mondo; }
void Gioco::scegli_animale(std::uint32_t id) { v.scelto = id; v.villaggio = -1; cella_scelta_ = -1; scheda_ = 0; }
void Gioco::scegli_villaggio(int k) { v.villaggio = k; v.scelto = 0; cella_scelta_ = -1; }
void Gioco::avvisa(const std::string& t, const std::string& s, Px c, int cella) { avvisi_.push_back({t, s, c, cella, tempo_}); if (avvisi_.size() > 4) avvisi_.erase(avvisi_.begin()); }

bool Gioco::salva_in(const std::string& nome) {
  if (cartella_.empty()) return false; std::error_code ec; std::filesystem::create_directories(cartella_, ec); std::string e; const bool ok = salva(m, cartella_ + nome + ".eco", e); salva_registro(); caselle_lette_ = false;
  if (!ok) avvisa("Non riesco a salvare", e, UI_ROSSO2); return ok;
}
bool Gioco::carica_da(const std::string& nome) {
  if (cartella_.empty()) return false; Mondo n; std::string e; if (!carica(cartella_ + nome + ".eco", n, e)) { avvisa("Non riesco a caricare", e, UI_ROSSO2); suoni_.push_back(Suono::Errore); return false; }
  toccato_ = true; m = std::move(n); reg.comincia(m); scena_.invalida(); ora_ = 0; fatti_visti_ = m.cronaca.size(); scoperte_viste_ = m.scoperte.size(); anno_salvato_ = m.giorno / GIORNI_ANNO; dimentica(); v = Veduta{m}; cella_scelta_ = -1; pagina = Pagina::Mondo; avvisi_.clear(); avvisa(m.titolo, data(m.giorno, true), UI_ORO2);
  if (!m.villaggi.empty()) for (const auto& w : m.villaggi) if (w.finito < 0) { vai(w.cella); break; }
  return true;
}
void Gioco::leggi_caselle() {
  if (caselle_lette_) return; caselle_lette_ = true; caselle_.clear();
  for (const char* n : {"automatico", "partita1", "partita2", "partita3", "partita4"}) { Casella c; c.nome = n; if (!cartella_.empty() && std::filesystem::exists(cartella_ + n + ".eco")) { Testata q; std::string e; if (sbircia(cartella_ + n + ".eco", q, e)) { c.c = true; c.titolo = q.titolo; c.giorno = q.giorno; c.seme = q.seme; c.formato = q.formato; } else c.titolo = "illeggibile: " + e; } caselle_.push_back(c); }
}

void Gioco::prepara_domani() {
  if (lavoro_.valid()) return;
  domani_ = m; toccato_ = false; da_ = {m.giorno, m.aggiunti, m.tolti, m.cronaca.size(), m.animali.size(), m.specie.size(), m.regole};
  lavoro_ = std::async(std::launch::async, [this] { avanza(domani_); });
}
bool Gioco::domani_vale() const {       // se nel frattempo qualcuno ha toccato il mondo, il domani calcolato si butta
  return !toccato_ && da_.giorno == m.giorno && da_.aggiunti == m.aggiunti && da_.tolti == m.tolti && da_.cronaca == m.cronaca.size() && da_.animali == m.animali.size() && da_.specie == m.specie.size() && std::memcmp(&da_.regole, &m.regole, sizeof(Regole)) == 0;
}
void Gioco::tick() { toccato_ = true; avanza(m); dopo_tick(); }
void Gioco::dopo_tick() {
  reg.giorno(m); segui_cronaca(m, fatti_visti_);
  for (; fatti_visti_ < m.cronaca.size(); ++fatti_visti_) switch (m.cronaca[fatti_visti_].tipo) {
    case Fatto::Villaggio: suoni_.push_back(Suono::Villaggio); break; case Fatto::Rovina: case Fatto::Estinzione: suoni_.push_back(Suono::Rovina); break; case Fatto::Tecnica: suoni_.push_back(Suono::Tecnica); break;
    case Fatto::Morbo: case Fatto::Lite: suoni_.push_back(Suono::Allarme); break; case Fatto::Specie: avvisa("Una specie nuova", m.cronaca[fatti_visti_].testo, UI_VERDE2, m.cronaca[fatti_visti_].cella); suoni_.push_back(Suono::Scoperta); break; default: break; }
  for (; scoperte_viste_ < m.scoperte.size(); ++scoperte_viste_) { const auto& s = m.scoperte[scoperte_viste_]; avvisa("Scoperta: " + std::string(SCHEDE[s.id].nome), s.prova, UI_ORO2, s.cella); suoni_.push_back(Suono::Scoperta); }
  if (velocita <= 2 && pagina == Pagina::Mondo && !v.carta) { int n = 0; for (const auto& q : m.gridi) if (std::abs(m.x(q.cella) * 24 - v.x) < 480 && std::abs(m.y(q.cella) * 24 - v.y) < 260 && n < 3) { ++n; suoni_.push_back(Suono(int(Suono::Trillo) + q.timbro % NTIMBRI)); } }
  if (v.scelto != compagno_) { compagno_ = v.scelto; giorni_insieme_ = 0; } else if (v.scelto && trova(m, v.scelto) && ++giorni_insieme_ >= 100) reg.compi(Compagno, m);
  if (v.scelto && !trova(m, v.scelto)) { avvisa("Chi osservavi è morto", "Il suo corpo torna al suolo, i suoi geni restano nei figli.", UI_TENUE); v.scelto = 0; segui_ = false; }
  if (v.villaggio >= 0 && m.villaggi[size_t(v.villaggio)].finito >= 0) v.villaggio = -1;
  if (m.giorno / GIORNI_ANNO > anno_salvato_) { anno_salvato_ = m.giorno / GIORNI_ANNO; if (!cartella_.empty()) salva_in("automatico"); }
}
void Gioco::passo(double dt) {
  tempo_ += dt; v.tempo = tempo_; osserva(dt);
  if (!pausa && pagina != Pagina::Nuovo) {
    ora_ += dt * GIORNI_AL_SECONDO[velocita];
    if (lavoro_.valid() && lavoro_.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
      if (!domani_vale()) lavoro_.get();
      else if (ora_ >= 1) { lavoro_.get(); std::swap(m, domani_); ora_ = std::min(ora_ - 1, .999); dopo_tick(); }
    }
    ora_ = std::min(ora_, 1.0); prepara_domani();      // se il calcolo non è pronto la sera dura un attimo di più
  }
  v.ora = velocita >= 5 ? 1.f : float(ora_);
  // la notte si vede soltanto quando un giorno dura abbastanza da poterla guardare
  const float o = float(ora_); v.notte = notte_ && velocita <= 1 ? limita((o - .72f) / .14f) * (1 - limita((o - .93f) / .07f) * .55f) + (o < .12f ? .45f * (1 - o / .12f) : 0) : 0;
  if (segui_ && v.scelto) if (const Animale* a = trova(m, v.scelto)) { double x, y; Scena::posizione(m, *a, v.ora, x, y); v.x += (x - v.x) * std::min(1.0, dt * 5); v.y += (y - v.y) * std::min(1.0, dt * 5); }
  while (!avvisi_.empty() && tempo_ - avvisi_.front().nato > 9) avvisi_.erase(avvisi_.begin());
  if (pagina == Pagina::Museo) visita(dt);
  if (lab.ritira(verbale)) { ha_verbale = true; verbale_campagna_ = campagna_; reg.somma(Conto::Esperimenti); reg.somma(Conto::Coppie, verbale.righe.empty() ? 0 : double(verbale.righe[0].coppie.size())); for (const auto& r : verbale.righe) if (r.p_holm <= .05f) reg.somma(Conto::Effetti);
    if (campagna_ >= 0) { const int k = std::exchange(campagna_, -1); if (verbale.seme == m.seme && verbale.scenario == m.titolo && verbale.giorno <= m.giorno) { const Scritto s = referto(k, verbale); toccato_ = true; reg.somma(Conto::Campagne); reg.segna(Insieme::Ipotesi, k); { const Giudizio q = giudica(IPOTESI[size_t(k)], verbale); if (q == Giudizio::Regge) reg.compi(Conferma, m); else if (q == Giudizio::Smentita) reg.compi(Smentita_, m); } annota(m, Fatto::Istituto, -1, std::string(ISTITUTO[s.autore].nome) + " " + ISTITUTO[s.autore].cognome + " consegna un referto: «" + IPOTESI[size_t(k)].titolo + "»."); archivia(m, s); avvisa("Campagna conclusa", std::string(IPOTESI[size_t(k)].titolo) + ": il referto è nell'Istituto.", UI_CIANO); suoni_.push_back(Suono::Scoperta); return; } }
    avvisa("Esperimento concluso", fattori()[size_t(verbale.pro.fattore)].nome + std::string(": il verbale è nel laboratorio."), UI_CIANO); suoni_.push_back(Suono::Scoperta); }
}

void Gioco::scorri(double dx, double dy) {
  if (scrive()) return; if (pagina == Pagina::Museo) { if (dx != 0 && st.oggetto.empty() && !(st.meta >= 0 && (st.meta > st.x) == (dx > 0))) { st.meta = -1; st.apri_arrivando = false; st.destra = dx > 0; st.x += dx * .36; } return; }
  if (pagina != Pagina::Mondo || v.carta) return; v.x += dx; v.y += dy; segui_ = false; Scena::limita_vista(v); }
void Gioco::usa(int c) {
  if (c < 0 || mano_ == Mano::Osserva) return;
  toccato_ = true; const bool ok = interviene(m, mano_, c, variante_, raggio_); scena_.suolo.aggiorna(m, true);
  if (ok) reg.somma(Conto::Interventi);
  if (ok) suoni_.push_back(mano_ == Mano::Acqua || mano_ == Mano::Pioggia ? Suono::Acqua : mano_ == Mano::Fuoco ? Suono::Fuoco : mano_ == Mano::Libera ? Suono::Nascita : Suono::Semina);
}
void Gioco::cerca_mappa(int x, int y) {
  const int c = Scena::cella_a(v, x, y); if (c < 0) return;
  if (const int k = scena_.villaggio_a(x, y); k >= 0 && k < int(m.villaggi.size()) && m.villaggi[size_t(k)].finito < 0) { scegli_villaggio(k); return; }
  if (const std::uint32_t id = scena_.animale_a(x, y)) { scegli_animale(id); return; }
  if (m.opera[c] >= 0) { const auto& e = m.opere[size_t(m.opera[c])]; if (!e.rudere && e.villaggio >= 0) { scegli_villaggio(e.villaggio); return; } }
  v.scelto = 0; v.villaggio = -1; cella_scelta_ = c; segui_ = false;
}

void Gioco::ingresso(const Ingresso& e) {
  switch (e.tipo) {
    case Ingresso::Muovi: {
      const int dx = e.x - mx_, dy = e.y - my_; mx_ = e.x; my_ = e.y;
      if (presa_fn_) { ++strappo_; presa_fn_(mx_, my_); return; }
      if (trascina_mappa_ && !v.carta) { v.x -= dx; v.y -= dy; segui_ = false; Scena::limita_vista(v); return; }
      if (giu_ && mano_ != Mano::Osserva && pagina == Pagina::Mondo) { const int c = Scena::cella_a(v, mx_, my_); if (c >= 0 && c != ultima_cella_ && mano_ != Mano::Libera && mano_ != Mano::Fuoco) { ultima_cella_ = c; usa(c); } }
    } break;
    case Ingresso::Giu: {
      mx_ = e.x; my_ = e.y; if (e.b == 1 && scrive()) { bool qui = false; for (const auto& z : zone_) qui = qui || (z.nome == penna_.campo && z.r.ha(mx_, my_)); if (qui) return; penna_ = {}; }      // un clic altrove posa la penna senza scrivere
      if (e.b != 1) { trascina_mappa_ = true; return; }
      for (size_t k = zone_.size(); k-- > 0;) if (zone_[k].r.ha(mx_, my_)) { if (zone_[k].trascina) { strappo_ = 0; presa_fn_ = zone_[k].trascina; presa_fn_(mx_, my_); } else if (zone_[k].premi) { suoni_.push_back(Suono::Tocco); auto f = zone_[k].premi; f(); } return; }
      menu_veli_ = menu_calamita_ = false;
      if (pagina != Pagina::Mondo) return;
      giu_ = true;
      if (mano_ == Mano::Osserva) { cerca_mappa(mx_, my_); if (!v.carta && !v.scelto) trascina_mappa_ = true; } else { ultima_cella_ = Scena::cella_a(v, mx_, my_); usa(ultima_cella_); }
    } break;
    case Ingresso::Su: giu_ = trascina_mappa_ = false; ultima_cella_ = -1; presa_fn_ = {}; break;
    case Ingresso::Rotella: {
      mx_ = e.x; my_ = e.y;
      for (size_t k = zone_.size(); k-- > 0;) if (zone_[k].rotella && zone_[k].r.ha(mx_, my_)) { zone_[k].rotella(e.b); return; }
      if (pagina != Pagina::Mondo) return;
      if (e.b > 0 && v.carta) { const int c = Scena::cella_a(v, mx_, my_); if (c >= 0) { v.carta = false; v.x = m.x(c) * 24 + 12 - (mx_ - v.area.x - v.area.w / 2); v.y = m.y(c) * 24 + 12 - (my_ - v.area.y - v.area.h / 2); Scena::limita_vista(v); } } else if (e.b < 0 && !v.carta) { v.carta = true; segui_ = false; }
    } break;
    case Ingresso::Tasto: tasto(e); break;
    case Ingresso::Testo: if (scrive()) { std::string n; for (const char c : e.testo) if (static_cast<unsigned char>(c) >= 32 && c != 127) n += c; if (penna_.testo.size() + n.size() <= penna_.max) { penna_.testo += n; if (penna_.mentre) penna_.mentre(penna_.testo); } else suoni_.push_back(Suono::Errore); } break;
  }
}
void Gioco::tasto(const Ingresso& e) {
  const int passo_ = e.maiusc ? 144 : 48;
  if (scrive()) {                                // mentre si scrive i tasti sono lettere
    if (e.k == K_ESC) penna_ = {}; else if (e.k == K_INVIO) { const Penna p = std::exchange(penna_, {}); if (p.fine) p.fine(p.testo); }
    else if (e.k == K_CANC && !penna_.testo.empty()) { do { const char c = penna_.testo.back(); penna_.testo.pop_back(); if ((static_cast<unsigned char>(c) & 0xc0) != 0x80) break; } while (!penna_.testo.empty()); if (penna_.mentre) penna_.mentre(penna_.testo); }
    return;
  }
  if (pagina == Pagina::Museo) switch (e.k) {
    case K_ESC: if (st.oggetto.empty()) apri(Pagina::Mondo); else { st.oggetto.clear(); st.lente = false; } return; case K_INVIO: esamina(); return;
    case K_SX: case K_DX: { if (!st.oggetto.empty()) { premi(e.k == K_DX ? "→" : "←"); return; } double b = e.k == K_DX ? LARGO + 30 : -30; for (int k = 0; k < VETRINE; ++k) { const Rett q = vetro(k); const double x = q.x + q.w / 2.0; if (e.k == K_DX ? x > st.x + 8 && x < b : x < st.x - 8 && x > b) b = x; } st.meta = std::max(0.0, b); st.apri_arrivando = false; } return;
    case K_SU: case K_GIU: return; default: break;
  }
  switch (e.k) {
    case K_ESC: if (!st.tendina.empty()) st.tendina.clear(); else if (menu_veli_ || menu_calamita_) menu_veli_ = menu_calamita_ = false; else if (pagina != Pagina::Mondo) apri(Pagina::Mondo); else if (mano_ != Mano::Osserva) mano_ = Mano::Osserva; else if (v.scelto || v.villaggio >= 0 || cella_scelta_ >= 0) { v.scelto = 0; v.villaggio = cella_scelta_ = -1; } else apri(Pagina::Nuovo); break;
    case K_SPAZIO: pausa = !pausa; break;
    case '1': case '2': case '3': case '4': case '5': velocita = e.k - '0'; pausa = false; break;
    case '.': if (pausa) { tick(); ora_ = 0; } break;
    case K_SU: case 'w': v.y -= passo_; segui_ = false; Scena::limita_vista(v); break; case K_GIU: case 's': v.y += passo_; segui_ = false; Scena::limita_vista(v); break;
    case K_SX: case 'a': v.x -= passo_; segui_ = false; Scena::limita_vista(v); break; case K_DX: case 'd': v.x += passo_; segui_ = false; Scena::limita_vista(v); break;
    case 'm': case K_INVIO: v.carta = !v.carta; pagina = Pagina::Mondo; break;
    case 'f': if (v.scelto) { segui_ = !segui_; v.carta = false; } break;
    case 'v': v.velo = Velo((int(v.velo) + (e.maiusc ? int(Velo::N) - 1 : 1)) % int(Velo::N)); break;
    case 'n': notte_ = !notte_; break; case 'g': v.segni = !v.segni; break; case 't': v.nomi = !v.nomi; break; case 'x': muto = !muto; break;
    case K_TAB: interfaccia_ = !interfaccia_; break;
    case '+': raggio_ = std::min(6, raggio_ + 1); break; case '-': raggio_ = std::max(0, raggio_ - 1); break;
    case 'p': apri(Pagina::Popolazioni); break; case 'e': apri(Pagina::Specie); break; case 'o': apri(Pagina::Societa); break; case 'l': apri(Pagina::Laboratorio); break; case 'c': apri(Pagina::Cronaca); break; case 'k': apri(Pagina::Scoperte); break; case 'r': apri(Pagina::Leggi); break; case 'i': apri(Pagina::Editor); break;
    case 'z': apri(Pagina::Atlante); break; case 'b': apri(Pagina::Erbario); break; case 'j': apri(Pagina::Voci); break; case 'u': apri(Pagina::Museo); break; case 'q': apri(Pagina::Istituto); break; case 'y': apri(Pagina::Enciclopedia); break;
    case K_F1: case 'h': apri(Pagina::Aiuto); break; case K_F2: apri(Pagina::Agenda); break; case K_F5: if (salva_in("partita1")) avvisa("Partita salvata", data(m.giorno, true), UI_VERDE2); break; case K_F9: carica_da("partita1"); break; case K_F12: vuole_foto = true; break;
    default: break;
  }
}
bool Gioco::pronto() const { if (pagina == Pagina::Scoperte && st.scoperte == 1) return pennelli_ && pennelli_->dipinte_ >= NMEDAGLIE; if (pagina == Pagina::Mondo) return scena_.suolo.completo(); if (pagina == Pagina::Museo) return pennelli_ && pennelli_->accese_ >= VETRINE; return pagina != Pagina::Nuovo || (pennelli_ && pennelli_->nata_.seme == seme_nuovo_ && pennelli_->nata_.scenario == SCENARI[size_t(scenario_)].chiave && pennelli_->nata_.formato == formato_); }
void Gioco::apri(Pagina p) { pagina = pagina == p ? Pagina::Mondo : p; scorri_ = 0; penna_ = {}; suoni_.push_back(Suono::Pagina); }
bool Gioco::premi(const std::string& nome) { for (size_t k = zone_.size(); k-- > 0;) if (zone_[k].nome == nome && zone_[k].premi) { auto f = zone_[k].premi; f(); return true; } return false; }
std::vector<std::string> Gioco::comandi() const { std::vector<std::string> s; for (const auto& z : zone_) if (z.premi) s.push_back(z.nome); return s; }
Tavolozza Gioco::tavolozza() const { const int c = m.clima.cielo; return tavolozza_viva(tempo_, float(m.giorno % GIORNI_ANNO) / GIORNI_STAGIONE, pagina == Pagina::Mondo ? (c == 0 ? 0.f : c == 1 ? .2f : c == 3 ? .8f : .55f) : 0); }
Ambiente Gioco::ambiente() const {
  Ambiente a; a.stagione = stagione(m.giorno); a.vento = m.clima.vento; a.pioggia = m.clima.cielo == 2 ? .6f : m.clima.cielo == 3 ? 1.f : 0; a.notte = v.notte; a.pausa = pausa;
  int n = 0, q = 0, al = 0, fu = 0, ge = 0; const int x0 = v.carta ? 0 : int(v.x / 24) - 20, y0 = v.carta ? 0 : int(v.y / 24) - 11, w = v.carta ? m.L : 40, h = v.carta ? m.A : 22;
  for (int y = y0; y < y0 + h; y += 2) for (int x = x0; x < x0 + w; x += 2) if (m.dentro(x, y)) { const int i = x + y * m.L; ++n; q += m.acqua[i] != Acqua::Terra; al += m.albero[i] && m.vigore[i] > 90; fu += m.fuoco[i] > 0; ge += m.opera[i] >= 0; }
  if (n) { const float k = 1.f / float(n); a.acqua = limita(float(q) * k * 2.2f); a.uccelli = limita(float(al) * k * 3) * (a.stagione == 3 ? .15f : a.stagione == 0 ? 1.f : .6f) * (1 - v.notte) * (1 - a.pioggia); a.fuoco = limita(float(fu) * k * 20); a.gente = limita(float(ge) * k * 6); }
  return a;
}

void Gioco::disegna(Tela& t) {
  zone_.clear(); if (!pennelli_ || &pennelli_->t != &t) pennelli_ = std::make_unique<Disegno>(*this, t);
  Disegno& d = *pennelli_; if (d.memo_.size() > 420) d.memo_.clear(); t.intera(); figure_raccogli();
  if (v.scelto == 0) segui_ = false;
  if (pagina == Pagina::Mondo) d.mondo();
  else {
    t.riempi({0, 0, LARGO, ALTO}, UI_FONDO);
    switch (pagina) { case Pagina::Popolazioni: d.popolazioni(); break; case Pagina::Specie: d.specie(); break; case Pagina::Editor: d.editor(); break; case Pagina::Societa: d.societa(); break; case Pagina::Laboratorio: d.laboratorio(); break; case Pagina::Cronaca: d.cronaca(); break; case Pagina::Scoperte: d.scoperte(); break; case Pagina::Leggi: d.leggi(); break; case Pagina::Nuovo: d.nuovo(); break; case Pagina::Aiuto: d.aiuto(); break;
      case Pagina::Atlante: d.atlante(); break; case Pagina::Erbario: d.erbario(); break; case Pagina::Voci: d.voci(); break; case Pagina::Museo: d.museo(); break; case Pagina::Istituto: d.istituto(); break; case Pagina::Enciclopedia: d.enciclopedia(); break; case Pagina::Agenda: d.agenda(); break; default: break; }
  }
  if (interfaccia_ || pagina != Pagina::Mondo) { d.barra_alta(); d.barra_bassa(); }
  d.avvisi(); d.premio(); d.suggerimento();
}

// ---------------------------------------------------------------- pennelli
void Disegno::pannello(Rett r, Px f) { t.riempi(r, f); t.cornice(r, UI_BORDO); t.riempi({r.x + 1, r.y + 1, r.w - 2, 1}, UI_ALTO); }
bool Disegno::bottone(Rett r, const std::string& s, bool attivo, std::function<void()> f, const std::string& a, const char* ic) {
  const bool su = sopra(r); t.riempi(r, attivo ? UI_BORDO : su ? UI_ALTO : UI_PANNELLO); t.cornice(r, attivo ? UI_ORO : su ? UI_BORDO2 : UI_BORDO);
  int x = r.x + r.w / 2; if (ic) { t.figura(icona(ic), s.empty() ? x : r.x + 10, r.y + r.h / 2); x += 7; }
  if (!s.empty()) testo(x, r.y + (r.h - 7) / 2, s, attivo ? UI_ORO2 : su ? UI_BIANCO : UI_TESTO, Lato::Centro);
  zona(r, s.empty() ? a : s, std::move(f), a); return su;
}
void Disegno::cursore(Rett r, const std::string& nome, float x, float a, float b, float passo, std::function<void(float)> f, Px c, float segno) {
  const int w = r.w - 6, y = r.y + r.h / 2; const float p = limita((x - a) / (b - a)); t.riempi({r.x + 3, y - 1, w, 3}, UI_FONDO); t.riempi({r.x + 3, y - 1, int(p * float(w)), 3}, c);
  if (!std::isnan(segno)) t.riempi({r.x + 3 + int(limita((segno - a) / (b - a)) * float(w)), y - 3, 1, 7}, UI_CHIARO);
  const int k = r.x + 3 + int(p * float(w)); t.riempi({k - 2, y - 4, 5, 9}, sopra(r) ? UI_BIANCO : UI_TESTO); t.cornice({k - 3, y - 5, 7, 11}, NERO);
  auto da_x = [=](int mx) { const float q = limita(float(mx - r.x - 3) / float(w)); return std::clamp(std::round((a + q * (b - a)) / passo) * passo, a, b); };
  Gioco::Zona z; z.r = r; z.nome = nome; z.trascina = [=](int mx, int) { f(da_x(mx)); }; z.rotella = [=](int v) { f(std::clamp(x + float(v) * passo, a, b)); }; g.zone_.push_back(std::move(z));
}
void Disegno::barra(int x, int y, int w, float q, Px c, int h) { t.riempi({x, y, w, h}, UI_FONDO); t.riempi({x, y, int(limita(q) * float(w) + .5f), h}, c); }
int Disegno::paragrafo(int x, int y, int w, const std::string& s, Px c, int righe) { for (const auto& r : a_capo(s, w)) { if (righe-- <= 0) break; testo(x, y, r, c); y += 11; } return y; }
void Disegno::titolo(const std::string& s, const std::string& sotto) { t.riempi({0, 18, LARGO, 30}, UI_PANNELLO); t.riempi({0, 48, LARGO, 1}, UI_BORDO); scrivi(t, 14, 26, s, UI_ORO2, Lato::Sinistra, NERO, true); testo(26 + largo(s, true), 31, sotto, UI_TENUE); bottone({LARGO - 70, 24, 60, 18}, "Chiudi", false, [this] { g.pagina = Pagina::Mondo; }); }

// Grafico a linee: una scala sola, griglia leggera, inverni in ombra, croce che legge il valore del giorno sotto il puntatore.
void Disegno::grafico(Rett r, const std::string& nome, const std::vector<Serie>& s, int g0, int dec, bool croce) {
  pannello(r); testo(r.x + 8, r.y + 6, nome, UI_CHIARO); size_t n = 0; float mx = 1e-6f; for (const auto& q : s) { n = std::max(n, q.y.size()); for (const float y : q.y) mx = std::max(mx, y); }
  const Rett p{r.x + 8, r.y + 20, r.w - 16, r.h - 34}; if (n < 2) { testo(p.x + p.w / 2, p.y + p.h / 2 - 4, "I dati arrivano con i giorni.", UI_TENUE, Lato::Centro); return; }
  const float base = std::pow(10.f, std::floor(std::log10(mx))), alto = std::ceil(mx / base * 2) / 2 * base; auto X = [&](size_t k) { return p.x + int(float(k) / float(n - 1) * float(p.w - 1)); }; auto Y = [&](float y) { return p.y + p.h - 1 - int(limita(y / alto) * float(p.h - 1)); };
  for (size_t k = 0; k < n; ++k) if (stagione(g0 + int(k)) == 3) { const int a = X(k), b = k + 1 < n ? X(k + 1) : a + 1; t.riempi({a, p.y, std::max(1, b - a), p.h}, UI_ALTO); }
  for (int k = 0; k <= 2; ++k) { const int y = Y(alto * float(k) / 2); for (int x = p.x; x < p.x + p.w; x += k ? 3 : 1) t.pixel(x, y, UI_BORDO); }
  const int ogni = std::max(1, int(std::ceil(46.f / (float(p.w) * GIORNI_ANNO / float(n))))); for (size_t k = 0; k < n; ++k) if ((g0 + int(k)) % (GIORNI_ANNO * ogni) == 0) { t.riempi({X(k), p.y + p.h, 1, 3}, UI_BORDO2); if (const std::string s = "anno " + std::to_string((g0 + int(k)) / GIORNI_ANNO + 1); X(k) + 3 + largo(s) < r.x + r.w - 2) testo(X(k) + 3, p.y + p.h + 3, s, UI_TENUE); }
  for (const auto& q : s) for (size_t k = 1; k < q.y.size(); ++k) { t.linea(X(k - 1), Y(q.y[k - 1]), X(k), Y(q.y[k]), q.c); t.linea(X(k - 1), Y(q.y[k - 1]) + 1, X(k), Y(q.y[k]) + 1, q.c); }
  int qui = int(n) - 1; if (croce && g.mx_ >= p.x && g.mx_ < p.x + p.w && g.my_ > 48 && g.my_ < 524) { qui = std::clamp(int(float(g.mx_ - p.x) / float(p.w - 1) * float(n - 1) + .5f), 0, int(n) - 1); }
  if (qui != int(n) - 1) { const int x = X(size_t(qui)); for (int y = p.y; y < p.y + p.h; y += 2) t.pixel(x, y, UI_TENUE); for (const auto& q : s) if (size_t(qui) < q.y.size()) { t.disco(x, Y(q.y[size_t(qui)]), 2, UI_PANNELLO); t.disco(x, Y(q.y[size_t(qui)]), 1, UI_BIANCO); } }
  int xx = r.x + r.w - 8; for (size_t k = s.size(); k-- > 0;) if (size_t(qui) < s[k].y.size()) { const std::string v = num(s[k].y[size_t(qui)], dec); testo(xx, r.y + 6, v, UI_BIANCO, Lato::Destra); xx -= largo(v) + 4; t.riempi({xx - 5, r.y + 7, 5, 5}, s[k].c); xx -= 12; }
  { const std::string al = num(alto, alto < 10 ? std::max(1, dec) : 0); t.riempi({p.x, p.y, largo(al) + 5, 11}, UI_PANNELLO); testo(p.x + 2, p.y + 2, al, UI_TENUE); }
  if (qui != int(n) - 1 && sopra(r)) testo(p.x + p.w - 2, p.y + 2, data(g0 + qui), UI_TENUE, Lato::Destra);
}

// ---------------------------------------------------------------- cornice
void Disegno::mondo() {
  g.v.area = g.interfaccia_ ? Rett{0, 18, LARGO, 506} : Rett{0, 0, LARGO, ALTO};
  bool coperto = false; if (g.interfaccia_) { const bool pan = g.v.scelto || g.v.villaggio >= 0 || g.cella_scelta_ >= 0; coperto = g.mx_ < 26 || (pan && g.mx_ > LARGO - 242) || !g.v.area.ha(g.mx_, g.my_); }
  g.v.pennello = g.mano_ != Mano::Osserva && !coperto; g.v.cella = Scena::cella_a(g.v, g.mx_, g.my_); g.v.raggio = g.mano_ == Mano::Fuoco ? 0 : g.raggio_;
  g.v.zona = nullptr; if (g.st.zona) { if (const Programma* p = programma_di(g.m, g.st.zona)) g.v.zona = &ritaglia(*p).z; else g.st.zona = 0; }
  g.scena_.disegna(t, g.m, g.v);
  if (!g.interfaccia_) return;
  if (!g.v.carta && g.minimappa_) minimappa();
  strumenti(); ispettore();
  // veli: scelta e legenda
  const bool pan = g.v.scelto || g.v.villaggio >= 0 || g.cella_scelta_ >= 0; const int xv = pan ? LARGO - 242 - 156 : LARGO - 156;
  bottone({xv, 22, 152, 16}, VELI[int(g.v.velo)].nome, g.v.velo != Velo::Nessuno, [this] { g.menu_veli_ = !g.menu_veli_; }, "Veli tematici sulla mappa (V)", "velo"); chip_agenda(xv - 136);
  int y = 40;
  if (g.menu_veli_) { pannello({xv, y, 152, int(Velo::N) * 14 + 4}); for (int k = 0; k < int(Velo::N); ++k) { const Rett r{xv + 2, y + 2 + k * 14, 148, 14}; if (sopra(r)) t.riempi(r, UI_ALTO); testo(r.x + 8, r.y + 4, VELI[k].nome, k == int(g.v.velo) ? UI_ORO2 : UI_TESTO); zona(r, VELI[k].nome, [this, k] { g.v.velo = Velo(k); g.v.par = 0; g.menu_veli_ = false; }, VELI[k].spiega); } }
  else if (g.v.velo != Velo::Nessuno) {
    const auto& q = g.scena_.mappa(); const bool scala_ = !q.legenda.empty() && q.legenda[0].colore >= UI_SCALA && q.legenda[0].colore < UI_SERIE; const bool par = g.v.velo == Velo::Tracce || g.v.velo == Velo::Costumi || g.v.velo == Velo::Lingue;
    const int h = (par ? 18 : 0) + (scala_ ? 26 : int(q.legenda.size()) * 11 + 8); pannello({xv, y, 152, h}); if (par) {
      std::string n = g.v.velo == Velo::Tracce ? (g.v.par < int(g.m.specie.size()) ? g.m.specie[size_t(g.v.par)].latino : "") : g.v.velo == Velo::Costumi ? NOME_COSTUME[g.v.par % NTRATTI] : std::string("la parola «") + NOME_SIGNIFICATO[g.v.par % NPAROLE] + "»";
      const int tot = g.v.velo == Velo::Tracce ? int(g.m.specie.size()) : g.v.velo == Velo::Costumi ? NTRATTI : NPAROLE; bottone({xv + 2, y + 2, 14, 14}, "←", false, [this, tot] { g.v.par = (g.v.par + tot - 1) % std::max(1, tot); }); bottone({xv + 136, y + 2, 14, 14}, "→", false, [this, tot] { g.v.par = (g.v.par + 1) % std::max(1, tot); }); testo(xv + 76, y + 6, n, UI_CHIARO, Lato::Centro); y += 18; }
    if (scala_) { const int n = int(q.legenda.size()), w = 136 / n; for (int k = 0; k < n; ++k) t.riempi({xv + 8 + k * w, y + 5, w, 6}, q.legenda[size_t(k)].colore); testo(xv + 8, y + 14, q.legenda.front().testo, UI_TESTO); testo(xv + 8 + n * w, y + 14, q.legenda.back().testo, UI_TESTO, Lato::Destra); if (n == 9) testo(xv + 8 + n * w / 2, y + 14, q.legenda[4].testo, UI_TESTO, Lato::Centro); }
    else for (size_t k = 0; k < q.legenda.size(); ++k) { t.riempi({xv + 8, y + 6 + int(k) * 11, 6, 6}, q.legenda[k].colore); testo(xv + 19, y + 5 + int(k) * 11, q.legenda[k].testo); }
  }
}
void Disegno::barra_alta() {
  t.riempi({0, 0, LARGO, 18}, UI_PANNELLO); t.riempi({0, 17, LARGO, 1}, UI_BORDO); int x = testo(8, 6, g.m.titolo, UI_ORO2) + 8; x = testo(x, 6, data(g.m.giorno, true), UI_TESTO) + 10;
  static const char* const CIELO[5] = {"sereno", "nuvoloso", "pioggia", "temporale", "neve"}; testo(x, 6, std::string(CIELO[std::clamp(g.m.clima.cielo, 0, 4)]) + ", " + num(g.m.clima.temperatura) + "°", UI_TENUE);
  x = 348; for (int p = 0; p < 6; ++p) { const int q = g.m.oggi.per_piano[size_t(p)]; const Rett r{x, 1, 70, 15}; t.riempi({x + 2, 6, 5, 6}, q ? colore_piano(p) : UI_BORDO); const int e = testo(x + 10, 6, NOME_PIANI[p], q ? UI_TESTO : UI_BORDO2); testo(e + 3, 6, std::to_string(q), q ? UI_BIANCO : UI_BORDO2); zona(r, std::string("conta ") + NOME_PIANI[p], [this] { g.pagina = Pagina::Popolazioni; }, std::string(NOME_PIANI[p]) + ": " + std::to_string(q) + " viventi. Clic per i grafici."); x += 13 + largo(NOME_PIANI[p]) + 28; }
  x = LARGO - 124; bottone({x, 1, 16, 15}, "", g.pausa, [this] { g.pausa = !g.pausa; }, "Pausa (spazio)", g.pausa ? "va" : "pausa"); static const char* const V[5] = {"Un giorno in sette secondi, con la notte (1)", "Mezzo giorno al secondo (2)", "Due giorni al secondo (3)", "Otto giorni al secondo (4)", "Il più in fretta possibile (5)"};
  for (int k = 1; k <= 5; ++k) { const Rett r{x + 4 + k * 15, 1, 15, 15}; const bool on = !g.pausa && g.velocita >= k; if (sopra(r)) t.riempi(r, UI_ALTO); for (int j = 0; j < 3 + k * 2; ++j) t.riempi({r.x + 4, r.y + 13 - j, 7, 1}, on ? UI_ORO : UI_BORDO2); zona(r, "velocità " + std::to_string(k), [this, k] { g.velocita = k; g.pausa = false; }, V[k - 1]); }
  bottone({LARGO - 19, 1, 16, 15}, "", false, [this] { g.muto = !g.muto; }, g.muto ? "Riaccendi il suono (X)" : "Spegni il suono (X)", g.muto ? "muto" : "suono");
}
void Disegno::strumenti() {
  static const char* const IC[14] = {"osserva", "semina", "fiori", "acqua", "alza", "abbassa", "pioggia", "fuoco", "libera", "rimuovi", "contagio", "concime", "muro", "taglia"};
  static const char* const SP[14] = {"Osserva: clic su un animale, un villaggio o il terreno", "Semina alberi", "Pianta fiori: il colore è scritto nei geni", "Scava uno stagno", "Alza il terreno", "Abbassa il terreno, apre passi e toglie muri", "Fa piovere", "Accende un fuoco", "Libera animali di una specie", "Rimuove animali e piante", "Porta una malattia", "Concima il suolo", "Costruisce o toglie un muro", "Taglia gli alberi"};
  t.riempi({0, 18, 25, 506}, UI_PANNELLO); t.riempi({25, 18, 1, 506}, UI_BORDO);
  for (int k = 0; k < 14; ++k) bottone({3, 21 + k * 21, 20, 20}, "", int(g.mano_) == k, [this, k] { g.mano_ = Mano(k); g.variante_ = 0; }, SP[k], IC[k]);
  bottone({3, 321, 20, 20}, "", g.menu_calamita_, [this] { g.menu_calamita_ = !g.menu_calamita_; }, "Calamità", "calamita");
  if (g.menu_calamita_) { pannello({28, 321, 96, int(Calamita::N) * 14 + 4}); for (int k = 0; k < int(Calamita::N); ++k) { const Rett r{30, 323 + k * 14, 92, 14}; if (sopra(r)) t.riempi(r, UI_ALTO); testo(r.x + 8, r.y + 4, NOME_CALAMITA[k]); zona(r, NOME_CALAMITA[k], [this, k] { g.reg.somma(Conto::Calamita); g.reg.segna(Insieme::Calamita, k); g.toccato_ = true, calamita(g.m, Calamita(k), g.cella_scelta_ >= 0 ? g.cella_scelta_ : std::clamp(int(g.v.x / 24), 0, g.m.L - 1) + std::clamp(int(g.v.y / 24), 0, g.m.A - 1) * g.m.L); g.scena_.suolo.aggiorna(g.m, true); g.menu_calamita_ = false; g.suoni_.push_back(Suono::Allarme); }, "Colpisce subito, attorno al luogo scelto o al centro della vista"); } }
  bottone({3, 345, 20, 20}, "", g.v.carta, [this] { g.v.carta = !g.v.carta; }, "Tutto il mondo in uno schermo (M, o rotella)", g.v.carta ? "campo" : "carta");
  if (g.mano_ == Mano::Osserva) return;
  const bool alb = g.mano_ == Mano::Semina, fio = g.mano_ == Mano::Fiori, lib = g.mano_ == Mano::Libera; int w = 142 + (alb || fio ? 110 : lib ? 214 : 0); pannello({28, 22, w, 20}); testo(36, 28, NOME_MANO[int(g.mano_)], UI_ORO2);
  bottone({94, 24, 14, 16}, "−", false, [this] { g.raggio_ = std::max(0, g.raggio_ - 1); }, "Pennello più piccolo (−)"); testo(120, 28, "ø " + std::to_string(g.raggio_ * 2 + 1), UI_TESTO, Lato::Centro); bottone({132, 24, 14, 16}, "+", false, [this] { g.raggio_ = std::min(6, g.raggio_ + 1); }, "Pennello più grande (+)");
  if (alb || fio) { static const char* const AL[4] = {"Quercia", "Pino", "Betulla", "Salice"}; static const char* const FI[3] = {"bianco", "oro", "viola"}; const int n = alb ? 4 : 3; bottone({154, 24, 14, 16}, "←", false, [this, n] { g.variante_ = (g.variante_ + n - 1) % n; }); testo(214, 28, alb ? AL[g.variante_ % 4] : FI[g.variante_ % 3], UI_CHIARO, Lato::Centro); bottone({260, 24, 14, 16}, "→", false, [this, n] { g.variante_ = (g.variante_ + 1) % n; }); }
  if (lib) { const int n = std::max(1, int(g.m.specie.size())); g.variante_ %= n; bottone({154, 24, 14, 16}, "←", false, [this, n] { g.variante_ = (g.variante_ + n - 1) % n; }); if (!g.m.specie.empty()) testo(262, 28, g.m.specie[size_t(g.variante_)].latino, UI_CHIARO, Lato::Centro); bottone({360, 24, 14, 16}, "→", false, [this, n] { g.variante_ = (g.variante_ + 1) % n; }); }
}
void Disegno::barra_bassa() {
  t.riempi({0, 524, LARGO, 16}, UI_PANNELLO); t.riempi({0, 524, LARGO, 1}, UI_BORDO);
  struct P { Pagina p; const char *ic, *a; }; static const P Q[17] = {{Pagina::Atlante, "atlante", "Atlante: rilievi, strati, placche (Z)"}, {Pagina::Erbario, "erbario", "Erbario e genealogie (B)"}, {Pagina::Voci, "voci", "Voci animali (J)"}, {Pagina::Enciclopedia, "enciclopedia", "Enciclopedia (Y)"}, {Pagina::Museo, "museo", "Museo (U)"}, {Pagina::Istituto, "istituto", "Istituto dei naturalisti (Q)"}, {Pagina::Popolazioni, "popolazioni", "Popolazioni (P)"}, {Pagina::Specie, "specie", "Specie e albero della vita (E)"}, {Pagina::Editor, "genoma", "Editor di specie (I)"}, {Pagina::Societa, "societa", "Società (O)"}, {Pagina::Laboratorio, "laboratorio", "Laboratorio (L)"}, {Pagina::Agenda, "agenda", "Agenda: interventi programmati (F2)"}, {Pagina::Cronaca, "cronaca", "Cronaca (C)"}, {Pagina::Scoperte, "scoperte", "Scoperte (K)"}, {Pagina::Leggi, "leggi", "Leggi del mondo (R)"}, {Pagina::Nuovo, "nuovo", "Mondi e salvataggi (Esc)"}, {Pagina::Aiuto, "aiuto", "Aiuto (H)"}};
  int x = LARGO - 17 * 22 - 2; for (const auto& q : Q) { bottone({x, 525, 21, 15}, "", g.pagina == q.p, [this, p = q.p] { g.apri(p); }, q.a, q.ic); x += 22; }
  if (g.lab.lavora()) { barra(LARGO - 452, 530, 66, g.lab.avanzamento(), UI_CIANO, 5); testo(LARGO - 458, 529, "esperimento", UI_CIANO, Lato::Destra); }
  const int fine = g.lab.lavora() ? 428 : 568;
  // sulle pagine gli avvisi stanno qui, per non coprire tabelle e grafici
  if (g.pagina != Pagina::Mondo && !g.avvisi_.empty() && g.tempo_ - g.avvisi_.back().nato < 9) { const auto& a = g.avvisi_.back(); t.riempi({0, 525, 3, 15}, a.colore); const int fin = testo(8, 529, a.titolo, a.colore) + 8; t.taglia({0, 524, fine, 16}); testo(fin, 529, a.testo, UI_TESTO); t.intera(); if (a.cella >= 0) zona({0, 525, fine, 15}, "avviso", [this, c = a.cella] { g.vai(c); }, "Clic: vai sul posto"); }
  else if (!g.m.cronaca.empty()) { const auto& e = g.m.cronaca.back(); int fin = testo(8, 529, data(e.giorno), UI_TENUE) + 8; t.taglia({0, 524, fine, 16}); fin = testo(fin, 529, e.testo, UI_TESTO); t.intera(); zona({0, 525, std::min(fin, fine), 15}, "ultima notizia", [this, c = int(e.cella)] { if (c >= 0) g.vai(c); else g.pagina = Pagina::Cronaca; }, e.cella >= 0 ? "Clic: vai sul posto" : ""); }
}
void Disegno::minimappa() {                      // sempre 160 × 90 pixel: un mondo piccolo ne ha quattro per cella, uno vasto quattro celle per pixel
  const int X = 30, Y = 524 - 96; const auto& m = g.m; t.riempi({X - 1, Y - 1, 162, 92}, UI_BORDO2); const int f = std::max(1, (m.L + 159) / 160);
  for (int y = 0; y < 90; ++y) for (int x = 0; x < 160; ++x) {
    int i = x * m.L / 160 + y * m.A / 90 * m.L;
    if (f > 1) for (int k = 0; k < f * f; ++k) { const int u = m.x(i) + k % f, w = m.y(i) + k / f; if (m.dentro(u, w) && (m.acqua[u + w * m.L] == Acqua::Fiume || m.fuoco[u + w * m.L] || m.opera[u + w * m.L] >= 0)) { i = u + w * m.L; break; } }      // ciò che è sottile non deve sparire
    Px c; if (!terra(m, i)) c = m.acqua[i] == Acqua::Fiume ? ACQUA[7] : ACQUA[3]; else if (m.fuoco[i]) c = gra::FUOCO[3]; else if (m.neve[i] > .35f) c = NEVE[4 + int(m.quota[i] * 4)]; else if (m.quota[i] > .7f) c = ROCCIA[3 + int(m.quota[i] * 5)]; else if (m.albero[i] && m.vigore[i] > 80) c = BOSCO[4]; else if (m.opera[i] >= 0 && !m.opere[size_t(m.opera[i])].rudere) c = PAGLIA[6]; else c = m.erba[i] > .25f ? PRATO[3 + int(m.quota[i] * 7)] : TERRA[5];
    t.pixel(X + x, Y + y, c);
  }
  const int l = m.L > 160 ? 2 : 3; for (const auto& w : m.villaggi) if (w.finito < 0) t.riempi({px(X, w.cella, 1) - 1, py(Y, w.cella, 1) - 1, l, l}, Px(STEMMI.inizio + w.tinta % 12));
  const double k = 160.0 / m.L / 24; const Rett q{X + int((g.v.x - g.v.area.w / 2.0) * k), Y + int((g.v.y - g.v.area.h / 2.0) * k), int(g.v.area.w * k), int(g.v.area.h * k)}; t.taglia({X, Y, 160, 90}); t.cornice(q, UI_BIANCO); t.intera();
  Gioco::Zona z; z.r = {X, Y, 160, 90}; z.nome = "minimappa"; z.trascina = [this, X, Y, k](int mx, int my) { g.v.x = (mx - X) / k; g.v.y = (my - Y) / k; g.segui_ = false; Scena::limita_vista(g.v); }; g.zone_.push_back(std::move(z));
}
void Disegno::avvisi() {
  if (g.pagina != Pagina::Mondo) return;
  int y = 46; for (const auto& a : g.avvisi_) { const double e = g.tempo_ - a.nato; if (e > 9) continue; const int w = 300, x = LARGO / 2 - w / 2; const auto r = a_capo(a.testo, w - 24); const int h = 20 + int(std::min<size_t>(3, r.size())) * 11 + 4, sp = e < .25 ? int((.25 - e) * 120) : 0;
    const Rett q{x, y - sp, w, h}; pannello(q); t.riempi({q.x, q.y, 3, q.h}, a.colore); testo(q.x + 12, q.y + 6, a.titolo, a.colore); int yy = q.y + 18; for (size_t k = 0; k < r.size() && k < 3; ++k, yy += 11) testo(q.x + 12, yy, r[k]); if (a.cella >= 0) zona(q, "avviso", [this, c = a.cella] { g.vai(c); }, "Clic: vai sul posto"); y += h + 4; if (y > 300) break; }
}
void Disegno::suggerimento() {
  for (size_t k = g.zone_.size(); k-- > 0;) if (g.zone_[k].r.ha(g.mx_, g.my_)) { const std::string& s = g.zone_[k].aiuto; if (s.empty()) return; const auto r = a_capo(s, 240); int w = 0; for (const auto& q : r) w = std::max(w, largo(q)); const int h = int(r.size()) * 11 + 6; int x = g.mx_ + 12, y = g.my_ + 14; if (x + w + 12 > LARGO) x = g.mx_ - w - 16; if (y + h > ALTO - 2) y = g.my_ - h - 6; x = std::max(2, x); t.riempi({x, y, w + 12, h}, UI_FONDO); t.cornice({x, y, w + 12, h}, UI_BORDO2); for (size_t i = 0; i < r.size(); ++i) testo(x + 6, y + 5 + int(i) * 11, r[i], UI_CHIARO); return; }
}

// ---------------------------------------------------------------- ispettore
void Disegno::ispettore() {
  const auto& m = g.m; const int X = LARGO - 242, W = 242; if (!g.v.scelto && g.v.villaggio < 0 && g.cella_scelta_ < 0) return;
  t.riempi({X, 18, W, 506}, UI_PANNELLO); t.riempi({X, 18, 1, 506}, UI_BORDO); const int a = X + 10, z = LARGO - 10; bottone({LARGO - 18, 21, 15, 14}, "×", false, [this] { g.v.scelto = 0; g.v.villaggio = g.cella_scelta_ = -1; }, "Chiudi (Esc)");
  zona({X, 18, W, 506}, "", {}); std::rotate(g.zone_.rbegin(), g.zone_.rbegin() + 1, g.zone_.rbegin() + 2);                       // il pannello ferma i clic, il bottone resta sopra
  const auto programma_ = [this](int x, int y, int c) { bottone({x, y, 15, 14}, "", false, [this, c] { g.programma_qui(c); }, "Programma un intervento qui (F2 per l'agenda)", "agenda"); g.zone_.back().nome = "programma qui"; };
  auto riga = [&](int y, const std::string& n, const std::string& q, Px c = UI_CHIARO) { testo(a, y, n, UI_TENUE); testo(z, y, q, c, Lato::Destra); return y + 12; };
  auto valore_ = [&](int y, const std::string& n, float q, Px c, const std::string& s = "") { testo(a, y, n, UI_TENUE); barra(a + 96, y + 1, 90, q, c, 5); testo(z, y, s.empty() ? num(q * 100) : s, UI_TESTO, Lato::Destra); return y + 12; };
  if (const Animale* p = g.v.scelto ? trova(m, g.v.scelto) : nullptr) {
    const Specie& s = m.specie[size_t(p->specie)]; const Aspetto q = aspetto(m, *p); static std::uint32_t chi = 0; static int quando = -1; static Figura rit;
    if (chi != p->id || quando != m.giorno / 6) { chi = p->id; quando = m.giorno / 6; rit = ritratto(q, 112, 104, 34); }
    t.riempi({a, 24, 114, 106}, UI_ALTO); for (int y = 100; y < 130; ++y) for (int x = 0; x < 114; ++x) t.pixel(a + x, y, PRATO.f(limita(.25f + .012f * float(y - 100) + .12f * grana(x, y / 2, 5)))); t.ombra(a + 57, 121, 34, 5, 5); t.figura(rit, a + 57, 125); t.cornice({a, 24, 114, 106}, UI_BORDO); programma_(a + 98, 25, p->cella);
    int y = 24; const int b = a + 122; testo(b, y, s.latino, UI_ORO2); y += 12; testo(b, y, std::string(p->femmina ? "♀ " : "♂ ") + (q.crescita < 1 ? "giovane" : q.vecchiaia > 0 ? "anziano" : "adulto") + ", " + num(double(p->eta) / GIORNI_ANNO, 1) + " anni", UI_TESTO); y += 12; testo(b, y, NOME_ATTO[int(p->atto)], UI_CHIARO); y += 12;
    if (p->villaggio >= 0) { testo(b, y, NOME_MESTIERE[int(p->mestiere)], UI_TESTO); y += 12; const auto& w = m.villaggi[size_t(p->villaggio)]; const Rett r{b - 2, y - 2, 96, 12}; if (sopra(r)) t.riempi(r, UI_ALTO); t.riempi({b, y, 4, 7}, Px(STEMMI.inizio + w.tinta % 12)); testo(b + 8, y, w.nome, UI_BLU2); zona(r, "villaggio di chi osservi", [this, k = int(p->villaggio)] { g.scegli_villaggio(k); }, "Apri il villaggio"); y += 12; if (w.capo == p->id) { testo(b, y, "guida il villaggio", UI_ORO2); y += 12; } }
    bottone({b, 114, 60, 16}, g.segui_ ? "Lascia" : "Segui", g.segui_, [this] { g.segui_ = !g.segui_; g.v.carta = false; }, "Tiene l'individuo al centro (F)");
    y = 138; for (int k = 0; k < 3; ++k) { static const char* const N_[3] = {"Vita", "Corpo", "Genoma"}; bottone({a + k * 74, y, 72, 15}, N_[k], g.scheda_ == k, [this, k] { g.scheda_ = k; }); } y = 162;
    if (g.scheda_ == 0) {
      y = valore_(y, "Energia", p->energia / capienza(p->t), UI_ORO); y = valore_(y, "Salute", p->salute, UI_VERDE); static const char* const MO[4] = {"sano", "in incubazione", "malato", "guarito, immune"}; y = riga(y, "Malattia", MO[p->morbo & 3], p->morbo == 2 ? UI_ROSSO2 : UI_CHIARO); if (p->sviluppo < 1) y = valore_(y, "Crescita", p->sviluppo, UI_CIANO); else if (q.vecchiaia > 0) y = valore_(y, "Vecchiaia", q.vecchiaia, UI_TENUE); y = riga(y, "Generazione", std::to_string(p->gen)); y = riga(y, "Figli", std::to_string(p->figli)); if (p->gravida) y = riga(y, "Gravidanza", "nati fra " + std::to_string(p->gravida) + " giorni", UI_ROSA);
      auto parente = [&](const char* n, std::uint32_t id) { const Animale* q2 = id ? trova(m, id) : nullptr; testo(a, y, n, UI_TENUE); testo(z, y, q2 ? "vivente →" : id ? "morto" : "fondatore", q2 ? UI_BLU2 : UI_TENUE, Lato::Destra); if (q2) zona({a, y - 2, W - 20, 12}, n, [this, id] { g.scegli_animale(id); if (g.segui_ == false) { const Animale* k = trova(g.m, id); if (k) g.vai(k->cella); } }, "Vai a questo parente"); y += 12; }; parente("Madre", p->madre); parente("Padre", p->padre);
      if (p->villaggio >= 0) {
        y += 4; y = valore_(y, "Fama", p->fama / 100, UI_VIOLA); y = riga(y, "Beni", num(p->beni, 1)); y = riga(y, "Donato al granaio", num(p->donato, 1)); y = riga(y, "Tecniche conosciute", std::to_string(std::popcount(p->sapere)) + " su 16"); y += 4; testo(a, y, "Costumi", UI_ORO2); y += 12;
        for (int k = 0; k < NTRATTI; ++k) { testo(a, y, NOME_COSTUME[k], UI_TENUE); for (int j = 0; j < NVALORI; ++j) t.riempi({a + 96 + j * 10, y + 1, 8, 5}, j <= p->costume[k] ? UI_VIOLA : UI_FONDO); y += 11; }
        y += 4; testo(a, y, "La sua lingua", UI_ORO2); y += 12; for (int k = 0; k < NPAROLE; ++k) { testo(a + (k % 2) * 112, y, NOME_SIGNIFICATO[k], UI_TENUE); testo(a + (k % 2) * 112 + 48, y, parola_detta(p->parola[k]), UI_CHIARO); if (k % 2) y += 11; }
        y += 4; testo(a, y, "Legami più forti", UI_ORO2); y += 12; int n = 0; for (const auto& l : p->legame) if (l.id && l.forza > .05f && n < 4) if (const Animale* q2 = trova(m, l.id)) { ++n; testo(a, y, std::string(q2->femmina ? "♀ " : "♂ ") + NOME_MESTIERE[int(q2->mestiere)], UI_BLU2); barra(a + 126, y + 1, 60, l.forza, UI_ROSA, 5); testo(z, y, num(somiglianza(*p, *q2) * 100) + "%", UI_TENUE, Lato::Destra); zona({a, y - 2, W - 20, 12}, "legame", [this, id = l.id] { g.scegli_animale(id); if (const Animale* k = trova(g.m, id)) g.vai(k->cella); }, "Forza del legame e costumi in comune. Clic per andare da questa persona"); y += 12; }
      } else { y += 4; y = riga(y, "Branco", p->capo && p->capo != p->id ? "segue un capo" : p->capo ? "lo guida" : "solitario");
        y += 4; testo(a, y, "La sua voce", UI_ORO2); y += 12; static const Px TT[3] = {UI_SERIE + 3, UI_SERIE + 4, UI_SERIE + 1}; for (int k = 0; k < NCONTESTI; ++k) { int w = 0, tot = 0; for (int j = 0; j < NTIMBRI; ++j) { tot += p->voce[k][j]; if (p->voce[k][j] > p->voce[k][w]) w = j; } testo(a, y, NOME_CONTESTO[k], UI_TENUE); int xx = a + 96; for (int j = 0; j < NTIMBRI; ++j) { const int l = tot ? p->voce[k][j] * 70 / tot : 0; t.riempi({xx, y + 1, l, 5}, TT[j]); xx += l; } testo(z, y, NOME_TIMBRO[w], UI_CHIARO, Lato::Destra); y += 12; }
        int noti = 0; float fede = 0; for (const auto& q2 : m.animali) for (int k = 0; k < NCREDITI; ++k) if (q2.noto_a[k] == p->id) { ++noti; fede += float(q2.credito[k]) / 100; } y = riga(y, "Richiami falsi", std::to_string(int(p->mentito)), p->mentito ? UI_ROSSO2 : UI_CHIARO); y = riga(y, "Volte che ha aiutato", std::to_string(int(p->aiuti))); y = riga(y, "Chi conosce la sua voce", std::to_string(noti)); if (noti) y = valore_(y, "Quanto gli credono", fede / float(noti), UI_VERDE);
        y += 4; bottone({a, y, 108, 16}, "Tutte le voci", false, [this, sp2 = int(p->specie)] { g.st.voce_specie = sp2; g.apri(Pagina::Voci); }); bottone({a + 114, y, 108, 16}, "La sua specie", false, [this, sp2 = int(p->specie)] { g.st.primo = sp2; g.st.enciclopedia = 3; g.apri(Pagina::Enciclopedia); }, "Crescita e anatomia nell'enciclopedia"); }
    } else if (g.scheda_ == 1) {
      y = riga(y, "Massa", num(p->t.massa, 2)); y = riga(y, "Passi al giorno", num(p->t.passo, 1)); y = riga(y, "Vista", num(p->t.vista, 1) + " celle"); y = riga(y, "Dieta", p->t.dieta < .3f ? "erbivoro" : p->t.dieta < .62f ? "onnivoro" : "carnivoro"); y = riga(y, "Durata della vita", num(p->t.vita / GIORNI_ANNO, 1) + " anni"); y = riga(y, "Piccoli per parto", num(p->t.prole, 1)); y += 4;
      static const int LL[14] = {TAGLIA, ZAMPE, ORECCHIE, CODA, MUSO, PELO, eco::TINTA, CHIARO, DISEGNO, PALCHI, ZANNE, PARATA, GREGARIO, PRUDENTE}; for (const int l : LL) y = valore_(y, NOME_LOCUS[l], valore(p->g, l), UI_BLU); y += 2; y = valore_(y, "Consanguineità", p->t.consanguineo, UI_ROSSO);
    } else {
      y = paragrafo(a, y, W - 20, "Quattro cromosomi, due copie: una dalla madre, una dal padre. Più chiaro è l'allele, più alto il suo valore.", UI_TENUE) + 4; int su = -1;
      for (int c = 0; c < 4; ++c) { testo(a, y + 7, std::to_string(c + 1), UI_TENUE); for (int l = 0; l < 8; ++l) for (int h = 0; h < 2; ++h) { const int k = c * 8 + l; const Rett r{a + 14 + l * 25, y + h * 13, 23, 11}; t.riempi(r, Px(UI_SCALA + p->g.a[h][k] / 32)); if (sopra(r)) { t.cornice(r, UI_BIANCO); su = k; } } y += 34; }
      if (su >= 0) { testo(a, y, NOME_LOCUS[su], UI_ORO2); testo(z, y, std::to_string(p->g.a[0][su]) + " · " + std::to_string(p->g.a[1][su]), UI_CHIARO, Lato::Destra); } else testo(a, y, "Passa sopra un gene per leggerlo", UI_TENUE);
      y += 16; int et = 0; for (int l = 0; l < NLOCI; ++l) et += std::abs(int(p->g.a[0][l]) - int(p->g.a[1][l])) >= 4; y = riga(y, "Geni con due alleli diversi", std::to_string(et) + " su 32"); const int d = distanza_genetica(p->g, s.prototipo); y = riga(y, "Distanza dal prototipo", std::to_string(d) + " bit"); y = riga(y, "Soglia di specie", std::to_string(s.soglia) + " bit"); y += 2; barra(a, y, W - 20, float(d) / float(std::max(1, s.soglia)), d > s.soglia ? UI_ROSSO2 : UI_CIANO, 6); y += 14;
      bottone({a, y, 150, 16}, "Apri nell'editor", false, [this, gg = p->g, pi = int(s.piano), ci = s.civile != 0] { g.bozza_ = gg; g.bozza_piano_ = pi; g.bozza_civile_ = ci; ++g.bozza_n_; g.pagina = Pagina::Editor; });
    }
  } else if (g.v.villaggio >= 0) {
    const Villaggio& w = m.villaggi[size_t(g.v.villaggio)]; int y = 26; programma_(LARGO - 35, 21, w.cella); t.figura(opera(Opera::Casa, w.tinta, w.tinta, false, 0), a + 18, 66); scrivi(t, a + 44, y, w.nome, UI_ORO2, Lato::Sinistra, NERO, true); testo(a + 44, y + 20, m.specie[size_t(w.specie)].latino, UI_TESTO); testo(a + 44, y + 32, "nato " + data(w.nato) + (w.da >= 0 ? ", da " + m.villaggi[size_t(w.da)].nome : ""), UI_TENUE); y = 78;
    y = riga(y, "Abitanti", std::to_string(w.abitanti) + (w.malati ? " (" + std::to_string(w.malati) + " malati)" : "")); y = riga(y, "Cibo in granaio", num(w.cibo), w.affamati > w.abitanti / 4 ? UI_ROSSO2 : UI_CHIARO); y = riga(y, "Legna e fibre", num(w.legna) + " · " + num(w.fibre)); y = riga(y, "Case e campi", std::to_string(w.case_) + " · " + std::to_string(w.campi)); y += 3;
    testo(a, y, "Istituzioni", UI_ORO2); y += 12; auto ist = [&](const char* n, float q, const char* sp) { zona({a, y - 2, W - 20, 12}, n, {}, sp); y = valore_(y, n, q, UI_VIOLA); }; ist("Tributo", w.tributo, "Quota del raccolto che va al granaio comune. Nasce dal costume del Dono."); ist("Misura", w.misura, "Quanto il villaggio si trattiene dal raccogliere tutto. Tiene vivo il pascolo."); ist("Ospitalità", w.ospitale, "Accoglienza di migranti e mercanti: porta idee, scambi e malattie."); ist("Onore", w.onore, "Quanto si risponde ai torti con la forza.");
    y += 3; testo(a, y, "Come va", UI_ORO2); y += 12; y = valore_(y, "Benessere", w.benessere, UI_VERDE); y = valore_(y, "Coesione", w.coesione, UI_BLU); y = valore_(y, "Disuguaglianza", w.gini, UI_ROSSO); y += 3;
    testo(a, y, "Tecniche", UI_ORO2); testo(z, y, std::to_string(std::popcount(w.noto)) + " su 16", UI_TENUE, Lato::Destra); y += 12; for (int k = 0; k < NTECNICHE; ++k) { const Rett r{a + (k % 2) * 112, y, 110, 11}; const bool sa = w.noto >> k & 1, persa = w.perse >> k & 1, scr = w.archivio >> k & 1; t.riempi({r.x, r.y + 1, 5, 5}, sa ? (scr ? UI_CIANO : UI_VERDE) : persa ? UI_ROSSO : UI_BORDO); testo(r.x + 9, r.y, TECNICHE[k].nome, sa ? UI_TESTO : persa ? UI_ROSSO2 : UI_BORDO2); zona(r, TECNICHE[k].nome, {}, std::string(TECNICHE[k].effetto) + (scr ? ". Scritta nell'archivio: non si può perdere." : persa ? ". Dimenticata." : ".")); if (k % 2) y += 11; }
    y += 5; testo(a, y, "Vicini", UI_ORO2); y += 12; std::vector<std::pair<float, int>> rr; for (size_t k = 0; k < m.villaggi.size(); ++k) if (int(k) != g.v.villaggio && m.villaggi[k].finito < 0) { const auto& q = rapporto(m, g.v.villaggio, int(k)); if (std::fabs(q.fiducia) > .03f || q.patto) rr.push_back({-std::fabs(q.fiducia) - (q.patto ? 1.f : 0), int(k)}); } std::sort(rr.begin(), rr.end());
    if (rr.empty()) { testo(a, y, "Nessun rapporto di rilievo.", UI_TENUE); y += 12; }
    for (size_t k = 0; k < rr.size() && k < 6 && y < 510; ++k) { const auto& q = rapporto(m, g.v.villaggio, rr[k].second); const auto& u = m.villaggi[size_t(rr[k].second)]; t.riempi({a, y + 1, 4, 5}, Px(STEMMI.inizio + u.tinta % 12)); testo(a + 8, y, u.nome, UI_BLU2); const int cx0 = a + 136, l = int(limita(q.fiducia, -1, 1) * 34); t.riempi({cx0 - 34, y + 3, 69, 1}, UI_BORDO); t.riempi({l < 0 ? cx0 + l : cx0, y + 1, std::abs(l) + 1, 5}, l < 0 ? UI_ROSSO : UI_VERDE); testo(z, y, q.patto ? "alleati" : q.liti > q.scambi ? "in lite" : "", q.patto ? UI_VERDE2 : UI_ROSSO2, Lato::Destra); zona({a, y - 2, W - 20, 12}, "vicino " + u.nome, [this, j = rr[k].second] { g.scegli_villaggio(j); g.vai(g.m.villaggi[size_t(j)].cella); }, "Fiducia " + num(q.fiducia * 100) + ", scambi " + std::to_string(q.scambi) + ", liti " + std::to_string(q.liti)); y += 12; }
  } else if (g.cella_scelta_ >= 0) {
    const int i = g.cella_scelta_; int y = 26; programma_(LARGO - 35, 21, i); static const char* const AC[4] = {"Terra", "Mare", "Lago", "Fiume"}; static const char* const AL[5] = {"", "Quercia", "Pino", "Betulla", "Salice"}; scrivi(t, a, y, m.quota[i] > RUPE && terra(m, i) ? "Rupe" : AC[int(m.acqua[i])], UI_ORO2, Lato::Sinistra, NERO, true); y += 24; y = riga(y, "Posizione", std::to_string(m.x(i)) + ", " + std::to_string(m.y(i))); y = riga(y, "Quota", num((m.quota[i] - .235f) * 1800) + " m"); y = riga(y, "Temperatura", num(temperatura(m, i), 1) + "°"); if (!terra(m, i)) { y = riga(y, "Portata", num(m.flusso[i])); return; }
    y = valore_(y, "Umidità", m.umido[i], UI_BLU); y = valore_(y, "Erba", m.erba[i], UI_VERDE); y = valore_(y, "Neve", m.neve[i], UI_CHIARO); y = valore_(y, "Minerali", m.minerale[i] / 2, UI_ORO, num(m.minerale[i], 2)); y = valore_(y, "Lettiera", m.lettiera[i] / 3, UI_ARANCIO, num(m.lettiera[i], 2)); y = valore_(y, "Humus", m.humus[i] / 6, UI_ARANCIO, num(m.humus[i], 2)); y = riga(y, "Arvicole", std::to_string(m.arvicole[i])); y += 4;
    if (m.albero[i]) { testo(a, y, AL[m.albero[i] % 5], UI_ORO2); y += 12; const Figura& f = albero(m.albero[i], m.vigore[i], m.giorno, m.neve[i] > .35f, int(trita(m.x(i), m.y(i), 13) % 5)); t.figura(f, a + 30, y + 62); y = valore_(y + 66, "Crescita", float(m.vigore[i]) / 255, UI_VERDE); y = riga(y, "Età", num(double(m.eta_albero[i]) / GIORNI_ANNO, 1) + " anni"); }
    if (m.fiore[i].vivo) { const Fiore& f = m.fiore[i]; static const char* const CO[3] = {"bianco", "oro", "viola"}; testo(a, y, "Fiore selvatico", UI_ORO2); y += 12; y = riga(y, "Alleli del colore", std::string(CO[(f.cromo[0] & 3) % 3]) + " · " + CO[(f.cromo[1] & 3) % 3]); y = riga(y, "Generazione", std::to_string(f.gen)); y = riga(y, "Visite dei bombi", std::to_string(f.visite)); if (f.id && size_t(f.ramo) < m.rami.size()) { y = riga(y, "Ramo", m.rami[f.ramo].nome, UI_ROSA); bottone({a, y, 150, 16}, "Apri nell'erbario", false, [this, ra = int(f.ramo), id = f.id] { g.st.ramo = ra; g.st.pianta = id; g.apri(Pagina::Erbario); }); y += 22; } }
    if (m.opera[i] >= 0) { const Edificio& e = m.opere[size_t(m.opera[i])]; testo(a, y, std::string(NOME_OPERA[int(e.tipo)]) + (e.rudere ? ", in rovina" : ""), UI_ORO2); y += 12; if (e.tipo == Opera::Campo && !e.rudere) { y = valore_(y, "Raccolto", e.crescita, UI_ORO); y = valore_(y, "Resa del seme", float(e.resa) / 255, UI_VERDE); } }
    { const Colonna& co = m.colonne[size_t(m.settore(i))]; int re = 0; for (const auto& r : m.resti) re += m.settore(r.cella) == m.settore(i); y += 4; testo(a, y, "Sotto i piedi", UI_ORO2); y += 12; if (co.n) y = riga(y, "Ultimo strato", std::string(NOME_ROCCIA[int(co.s[co.n - 1].tipo)]) + ", " + num(double(co.s[co.n - 1].spesso) / 100, 1) + " cm"); y = riga(y, "Resti nel settore", std::to_string(re)); y = riga(y, "Placca", std::to_string(int(m.placca[i]) + 1)); if (m.massa[i]) y = riga(y, "Terra emersa", nome_terra(m.seme, m.massa[i])); bottone({a, y, 150, 16}, "Apri fra gli strati", false, [this, se = m.settore(i)] { g.st.settore = se; g.st.resto = 0; g.st.atlante = 1; g.apri(Pagina::Atlante); }); y += 22; }
    if (m.terra_di[i] >= 0) y = riga(y, "Territorio di", m.villaggi[size_t(m.terra_di[i])].nome);
  }
}
