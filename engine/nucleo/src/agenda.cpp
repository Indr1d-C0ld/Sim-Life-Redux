// L'agenda: programmi che agiscono su un'area e per un periodo, e il loro diario.
#include "eco/agenda.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>

#include "interno.hpp"

namespace eco {

const SchedaAzione AZIONI[int(Azione::N)] = {
  {"temperatura", "Temperatura", "°", "Gradi aggiunti nell'area finché il programma è attivo", -25, 25, 1, 6, Quale::Niente, false, 10},
  {"pioggia", "Pioggia", "%", "Moltiplica pioggia e neve. A zero l'area resta all'asciutto", 0, 400, 10, 0, Quale::Niente, false, 20},
  {"crescita", "Crescita", "%", "Moltiplica la crescita di erba, alberi e colture", 0, 400, 10, 200, Quale::Niente, false, 20},
  {"caccia", "Pressione di caccia", "%", "Efficacia dei predatori nell'area. A zero è una riserva", 0, 300, 10, 0, Quale::Niente, false, 60},
  {"contagio", "Contagio", "%", "Trasmissione delle malattie. A zero è una quarantena", 0, 300, 10, 0, Quale::Niente, false, 30},
  {"pascolo", "Pascolo imposto", "%", "Riporta l'erba a questo livello ogni giorno attivo", 0, 100, 5, 30, Quale::Niente, false, 1},
  {"arvicole", "Arvicole imposte", " per cella", "Riporta le arvicole a questo numero ogni giorno attivo", 0, 7, 1, 4, Quale::Niente, false, 1},
  {"libera", "Libera animali", " capi", "Nuovi esemplari, adulti, in celle a caso dell'area", 1, 60, 1, 6, Quale::Bestia, false, 1},
  {"rimuovi", "Rimuovi animali", "%", "Porta via una parte degli animali dell'area", 1, 100, 5, 50, Quale::Niente, true, 1},
  {"riserve", "Riserve d'energia", "%", "Aggiunge o toglie energia, in parti della capienza di ciascuno", -100, 100, 5, 30, Quale::Niente, true, 1},
  {"carattere", "Carattere ereditario", " punti", "Sposta un gene in chi vive nell'area: i figli lo erediteranno", -60, 60, 5, 20, Quale::Gene, true, 1},
  {"semina", "Semina alberi", "%", "Pianta giovani alberi in una parte delle celle libere", 1, 100, 5, 20, Quale::Pianta, false, 1},
  {"fiori", "Pianta fiori", "%", "Pianta fiori in una parte delle celle libere", 1, 100, 5, 20, Quale::Colore, false, 1},
  {"concime", "Concime", "%", "Minerali aggiunti al suolo. Cento è il doppio di un colpo a mano", 5, 100, 5, 30, Quale::Niente, false, 1},
  {"fuoco", "Fuoco", "%", "Accende una parte delle celle che possono bruciare", 1, 100, 5, 10, Quale::Niente, false, 1},
  {"taglia", "Taglio del bosco", "%", "Abbatte una parte degli alberi, che tornano al suolo", 1, 100, 5, 30, Quale::Niente, false, 1},
  {"barriera", "Barriera", "", "Un muro lungo il contorno dell'area, tolto quando il programma finisce", 0, 0, 1, 0, Quale::Niente, false, 60},
  {"calamita", "Calamità", "", "Una calamità, con il centro nell'area se ne ha uno", 0, 0, 1, 0, Quale::Disastro, false, 1},
  {"legge", "Legge naturale", "", "Tiene una legge a questo valore in tutto il mondo, poi la rimette com'era", 0, 0, 1, 0, Quale::Norma, false, 60},
};
const char* const NOME_FORMA[int(Forma::N)] = {"Tutto il mondo", "Cerchio", "Rettangolo"};
const char* const NOME_SOLO[int(Solo::N)] = {"Ovunque", "Prati", "Boschi", "Rive", "Terre dei villaggi", "Terre selvatiche"};
static const char* const CHIAVE_FORMA[int(Forma::N)] = {"mondo", "cerchio", "rettangolo"};
static const char* const CHIAVE_SOLO[int(Solo::N)] = {"tutto", "prati", "boschi", "rive", "villaggi", "selvatico"};
const char* const NOME_ETA[3] = {"Ogni età", "Giovani", "Adulti"};
static const char* const CHIAVE_ETA[3] = {"tutte", "giovani", "adulti"};
const char* const NOME_FORME[6] = {"Lepri", "Caprioli", "Cinghiali", "Volpi", "Lupi", "Castori"};
static const char* const CHIAVE_PIANO[6] = {"lepri", "caprioli", "cinghiali", "volpi", "lupi", "castori"};
const char* const NOME_ALBERO[NALBERI] = {"Nessuno", "Quercia", "Pino", "Betulla", "Salice"};
static const char* const CHIAVE_ALBERO[NALBERI] = {"nessuno", "quercia", "pino", "betulla", "salice"};
const char* const NOME_COLORE[3] = {"Bianchi", "Oro", "Viola"};
static const char* const CHIAVE_COLORE[3] = {"bianchi", "oro", "viola"};
static const char* const CHIAVE_CALAMITA[int(Calamita::N)] = {"siccita", "alluvione", "gelo", "incendio", "eruzione", "pestilenza"};

// ---------------------------------------------------------------- descrizioni
void limiti(const Programma& p, float& min, float& max, float& passo) {
  if (p.azione == Azione::Legge) { const Legge& l = LEGGI[size_t(std::clamp<int>(p.quale, 0, int(LEGGI.size()) - 1))]; min = l.min; max = l.max; passo = l.passo; return; }
  const auto& s = scheda(p); min = s.min; max = s.max; passo = s.passo;
}
int quanti_quali(const Mondo& m, Azione a) {
  switch (scheda(a).quale) {
    case Quale::Bestia: return int(m.specie.size()); case Quale::Pianta: return NALBERI - 1; case Quale::Colore: return 3; case Quale::Gene: return NEUTRO0;
    case Quale::Disastro: return int(Calamita::N); case Quale::Norma: return int(LEGGI.size()); default: return 0;
  }
}
std::string nome_quale(const Mondo& m, Azione a, int q) {
  if (q < 0 || q >= quanti_quali(m, a)) return "";
  switch (scheda(a).quale) {
    case Quale::Bestia: return m.specie[size_t(q)].latino; case Quale::Pianta: return NOME_ALBERO[q + 1]; case Quale::Colore: return NOME_COLORE[q]; case Quale::Gene: return NOME_LOCUS[q];
    case Quale::Disastro: return NOME_CALAMITA[q]; case Quale::Norma: return LEGGI[size_t(q)].nome; default: return "";
  }
}
std::string nome_chi(const Mondo& m, int chi) { return chi == -1 ? "Tutti gli animali" : chi <= -2 && chi >= -7 ? NOME_FORME[-2 - chi] : chi >= 0 && chi < int(m.specie.size()) ? m.specie[size_t(chi)].latino : "?"; }
static std::string intero(float x) { const int v = int(std::lround(x)); return v < 0 ? "−" + std::to_string(-v) : std::to_string(v); }
std::string valore_scritto(const Programma& p) {
  if (p.azione == Azione::Barriera || p.azione == Azione::Calamita) return "";
  const char* unita = p.azione == Azione::Legge ? LEGGI[size_t(std::clamp<int>(p.quale, 0, int(LEGGI.size()) - 1))].unita : scheda(p).unita;
  const bool segno = p.valore > 0 && (p.azione == Azione::Calore || p.azione == Azione::Riserve || p.azione == Azione::Carattere);
  const std::string n = (segno ? "+" : "") + intero(p.valore); return std::string(unita) == "bit" ? n + " bit" : n + unita;
}
std::string nome_programma(const Mondo& m, const Programma& p) {
  if (!p.nome.empty()) return p.nome;
  const std::string q = nome_quale(m, p.azione, p.quale), v = valore_scritto(p);
  switch (p.azione) {
    case Azione::Barriera: return "Barriera"; case Azione::Calamita: return q; case Azione::Legge: return q + " a " + v;
    case Azione::Libera: return "Libera " + v + ", " + q; case Azione::Semina: return "Semina, " + q + " " + v; case Azione::Fiori: return "Fiori, " + q + " " + v; case Azione::Carattere: return q + " " + v;
    case Azione::Rimuovi: return "Rimuovi " + v + ", " + nome_chi(m, p.chi); default: return std::string(scheda(p).nome) + " " + v;
  }
}
std::string descrivi_area(const Mondo& m, const Area& a) {
  std::string s = NOME_FORMA[int(a.forma)];
  if (a.forma == Forma::Cerchio) s += " di raggio " + std::to_string(a.rx); else if (a.forma == Forma::Rettangolo) s += " di " + std::to_string(2 * a.rx + 1) + " × " + std::to_string(2 * a.ry + 1);
  if (a.forma != Forma::Ovunque) s += " a " + std::to_string(m.x(a.centro)) + ", " + std::to_string(m.y(a.centro));
  if (a.solo != Solo::Tutto) { std::string q = NOME_SOLO[int(a.solo)]; q[0] = char(q[0] + 32); s += ", solo " + q; }
  if (a.quota_min > 0 || a.quota_max < 100) s += ", quota " + std::to_string(a.quota_min) + "–" + std::to_string(a.quota_max);
  if (a.copertura < 100) s += ", " + std::to_string(a.copertura) + "% delle celle";
  return s;
}

// ---------------------------------------------------------------- calendario
int prossima_data(int oggi, int s, int d) { const int q = s * GIORNI_STAGIONE + d - 1; int g = oggi + 1; g += ((q - g) % GIORNI_ANNO + GIORNI_ANNO) % GIORNI_ANNO; return g; }
int ultimo_giorno(const Programma& p) { return p.volte == 0 ? -1 : p.primo + (p.volte - 1) * p.ogni + p.durata - 1; }
bool attivo(const Programma& p, int g) {
  if (p.sospeso || g < p.primo) return false;
  const int d = g - p.primo; return (p.volte == 0 || d / p.ogni < p.volte) && d % p.ogni < p.durata;
}
int prossimo(const Programma& p, int dopo) {
  if (p.sospeso) return -1;
  if (dopo < p.primo) return p.primo;
  const int g = dopo + 1; if (attivo(p, g)) return g;
  const int k = (g - p.primo) / p.ogni + 1; return p.volte == 0 || k < p.volte ? p.primo + k * p.ogni : -1;
}
void rimetti(const Mondo& m, Programma& p) {
  if (p.azione >= Azione::N) p.azione = Azione::Calore;
  if (const int n = quanti_quali(m, p.azione); n) p.quale = std::int16_t(std::clamp<int>(p.quale, 0, n - 1)); else p.quale = 0;
  float a, b, s; limiti(p, a, b, s); if (!std::isfinite(p.valore)) p.valore = a; p.valore = limita(p.valore, a, b);
  if (p.eta > 2) p.eta = 0;
  if (p.chi < -7 || p.chi >= int(m.specie.size())) p.chi = -1;
  if (!scheda(p).bestie) { p.chi = -1; p.eta = 0; }
  p.sospeso = p.sospeso != 0;
  Area& r = p.area;
  if (r.forma >= Forma::N) r.forma = Forma::Ovunque;
  if (r.solo >= Solo::N) r.solo = Solo::Tutto;
  r.quota_min = std::min<std::uint8_t>(r.quota_min, 100); r.quota_max = std::clamp<std::uint8_t>(r.quota_max, r.quota_min, 100); r.copertura = std::clamp<std::uint8_t>(r.copertura, 1, 100);
  r.centro = std::clamp<int>(r.centro, 0, m.N - 1); r.rx = std::int16_t(std::clamp<int>(r.rx, 0, m.L)); r.ry = std::int16_t(std::clamp<int>(r.ry, 0, m.L)); if (r.forma == Forma::Cerchio) r.ry = r.rx;
  r.vuoto_ = 0;
  if (p.azione == Azione::Legge) r = Area{};
  p.primo = std::clamp(p.primo, 1, GIORNO_MASSIMO); p.durata = std::clamp(p.durata, 1, 9999); p.ogni = std::clamp(p.ogni, 1, 9999); p.volte = std::clamp(p.volte, 0, 999);
  if (p.volte == 1) p.ogni = std::max(p.ogni, p.durata); else if (p.durata > p.ogni) p.ogni = p.durata;
  if (p.nome.size() > 80) { size_t k = 80; while (k && (static_cast<unsigned char>(p.nome[k]) & 0xc0) == 0x80) --k; p.nome.resize(k); }
}
bool valido(const Mondo& m, const Programma& p) {
  if (p.azione >= Azione::N || p.eta > 2 || p.chi < -7 || p.chi >= int(m.specie.size()) || p.area.forma >= Forma::N || p.area.solo >= Solo::N) return false;
  if (const int n = quanti_quali(m, p.azione); p.quale < 0 || p.quale >= std::max(1, n)) return false;
  return std::isfinite(p.valore) && p.area.centro >= 0 && p.area.centro < m.N && p.area.rx >= 0 && p.area.ry >= 0 && p.durata >= 1 && p.ogni >= p.durata && p.volte >= 0 && p.volte <= 999 && p.primo >= 0 && p.primo <= GIORNO_MASSIMO * 2 && p.ogni <= 9999;
}
std::string descrivi_programma(const Mondo& m, const Programma& p) {
  std::string s = scheda(p).nome; const std::string q = nome_quale(m, p.azione, p.quale), v = valore_scritto(p);
  if (!q.empty()) s += ", " + q; if (!v.empty()) s += " " + v;
  if (scheda(p).bestie) { s += ", " + nome_chi(m, p.chi); if (p.eta) s += std::string(", ") + NOME_ETA[p.eta]; }
  s += ". " + descrivi_area(m, p.area) + ". Dal giorno " + std::to_string(p.primo - m.giorno) + (p.durata == 1 ? ", un giorno" : ", " + std::to_string(p.durata) + " giorni");
  if (p.volte != 1) s += " ogni " + std::to_string(p.ogni) + (p.volte ? ", " + std::to_string(p.volte) + " volte" : ", senza fine");
  return s;
}
Programma programma(const Mondo& m, Azione a) {
  Programma p; const auto& s = scheda(a);
  p.azione = a; p.valore = s.predefinito; p.primo = m.giorno + 1; p.durata = s.durata; p.ogni = std::max(GIORNI_ANNO, s.durata); p.volte = 1;
  if (a == Azione::Legge) p.valore = m.regole.*(LEGGI[0].campo);
  p.area.centro = m.N / 2 + m.L / 2; p.area.rx = p.area.ry = std::int16_t(std::max(4, m.L / 12)); p.area.sorte = 1 + (m.agenda.uid + 1) * 7919u;
  if (a == Azione::Fuoco || a == Azione::Barriera) p.area.forma = Forma::Cerchio;
  rimetti(m, p); return p;
}

// ---------------------------------------------------------------- aree
float altezza(const Mondo& m, int i) { return limita((m.quota[i] - m.geo.mare) / (1 - m.geo.mare)) * 100; }
static bool nella_forma(const Mondo& m, const Area& a, int i) {
  if (a.forma == Forma::Ovunque) return true;
  const int dx = m.x(i) - m.x(a.centro), dy = m.y(i) - m.y(a.centro);
  return a.forma == Forma::Cerchio ? dx * dx + dy * dy <= a.rx * a.rx + a.rx : std::abs(dx) <= a.rx && std::abs(dy) <= a.ry;
}
bool nel_perimetro(const Mondo& m, const Area& a, int i) {
  if (!nella_forma(m, a, i)) return false;
  if (a.quota_min == 0 && a.quota_max == 100) return true;
  const float h = altezza(m, i); return h >= float(a.quota_min) && h <= float(a.quota_max);
}
bool nell_area(const Mondo& m, const Area& a, int i) {
  if (!terra(m, i) || !nel_perimetro(m, a, i)) return false;
  switch (a.solo) {
    case Solo::Prato: if (m.albero[i] || m.opera[i] >= 0) return false; break;
    case Solo::Bosco: if (!m.albero[i]) return false; break;
    case Solo::Rive: if (m.dacqua[i] > 2) return false; break;
    case Solo::Villaggi: if (m.terra_di[i] < 0) return false; break;
    case Solo::Selvatico: if (m.terra_di[i] >= 0) return false; break;
    default: break;
  }
  return a.copertura >= 100 || int(mescola(std::uint64_t(a.sorte) << 32 | std::uint32_t(i)) % 100) < int(a.copertura);
}
template <class F> static void riquadro(const Mondo& m, const Area& a, int orlo, F f) {      // solo le celle che possono starci dentro
  int x0 = 0, y0 = 0, x1 = m.L - 1, y1 = m.A - 1;
  if (a.forma != Forma::Ovunque) { const int cx = m.x(a.centro), cy = m.y(a.centro), rx = a.rx + orlo, ry = (a.forma == Forma::Cerchio ? a.rx : a.ry) + orlo; x0 = std::max(0, cx - rx); x1 = std::min(m.L - 1, cx + rx); y0 = std::max(0, cy - ry); y1 = std::min(m.A - 1, cy + ry); }
  for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) f(x + y * m.L);
}
std::vector<int> celle_di(const Mondo& m, const Area& a) { std::vector<int> v; riquadro(m, a, 0, [&](int i) { if (nell_area(m, a, i)) v.push_back(i); }); return v; }
std::vector<int> contorno(const Mondo& m, const Area& a) {
  std::vector<int> v; if (a.forma == Forma::Ovunque) return v;
  riquadro(m, a, 0, [&](int i) {
    if (!nella_forma(m, a, i) || !(terra(m, i) || guado(m, i))) return;
    bool orlo = false; vicini(m, i, [&](int j) { orlo = orlo || !nella_forma(m, a, j); }); if (orlo) v.push_back(i);
  });
  return v;
}
void maschera_area(const Mondo& m, const Area& a, std::vector<std::uint8_t>& z) {
  z.assign(size_t(m.N), 0); riquadro(m, a, 0, [&](int i) { if (nella_forma(m, a, i)) z[size_t(i)] = !terra(m, i) ? 3 : nell_area(m, a, i) ? 1 : 2; });
}
Traccia misura_area(const Mondo& m, const Area& a) {
  Traccia t; t.giorno = m.giorno; int n = 0;
  riquadro(m, a, 0, [&](int i) { if (!terra(m, i) || !nel_perimetro(m, a, i)) return; ++n; t.erba += m.erba[i]; t.umidita += m.umido[i]; t.temperatura += temperatura(m, i); t.alberi += m.albero[i] && m.vigore[i] > 80; });
  if (n) { t.erba *= 100.f / float(n); t.umidita *= 100.f / float(n); t.temperatura /= float(n); }
  for (const auto& b : m.animali) if (nel_perimetro(m, a, b.cella)) ++(b.villaggio >= 0 ? t.abitanti : t.animali);
  return t;
}

// ---------------------------------------------------------------- l'elenco
Programma* programma_di(Mondo& m, std::uint32_t id) { for (auto& p : m.agenda.v) if (p.id == id) return &p; return nullptr; }
const Programma* programma_di(const Mondo& m, std::uint32_t id) { return programma_di(const_cast<Mondo&>(m), id); }
std::uint32_t programma_nuovo(Mondo& m, Programma p) {
  if (m.agenda.v.size() >= PROGRAMMI_MASSIMO) return 0;
  rimetti(m, p); p.primo = std::max(p.primo, m.giorno + 1);      // oggi è già passato: il primo giorno utile è domani
  p.id = ++m.agenda.uid; p.fatti = p.avvii = p.celle = p.soggetti = 0; p.scritto = m.giorno; p.traccia.assign(1, misura_area(m, p.area));
  m.agenda.v.push_back(std::move(p)); return m.agenda.uid;
}
bool cambia_programma(Mondo& m, const Programma& nuovo) {
  Programma* p = programma_di(m, nuovo.id); if (!p) return false;
  Programma q = nuovo; rimetti(m, q); q.fatti = p->fatti; q.avvii = p->avvii; q.celle = p->celle; q.soggetti = p->soggetti; q.scritto = p->scritto;
  if (q.primo != p->primo && q.primo <= m.giorno) q.primo = m.giorno + 1;
  const bool stessa = std::memcmp(&q.area, &p->area, sizeof(Area)) == 0; q.traccia = stessa ? p->traccia : std::vector<Traccia>{misura_area(m, q.area)};      // un'altra area è un'altra misura
  *p = std::move(q); return true;
}
bool cancella_programma(Mondo& m, std::uint32_t id) { return std::erase_if(m.agenda.v, [&](const Programma& p) { return p.id == id; }) > 0; }
bool sospendi(Mondo& m, std::uint32_t id, bool si) { Programma* p = programma_di(m, id); if (!p || bool(p->sospeso) == si) return false; p->sospeso = si; return true; }

// ---------------------------------------------------------------- leggi tenute
static const Programma* tenutario(const Mondo& m, int legge) { const Programma* q = nullptr; for (const auto& p : m.agenda.v) if (p.azione == Azione::Legge && p.quale == legge && attivo(p, m.giorno)) q = &p; return q; }      // se due programmi si contendono una legge vince l'ultimo
const Presa* presa(const Mondo& m, int legge) { for (const auto& p : m.agenda.prese) if (p.legge == legge) return &p; return nullptr; }
Regole regole_proprie(const Mondo& m) { Regole r = m.regole; for (const auto& p : m.agenda.prese) { float& x = r.*(LEGGI[size_t(p.legge)].campo); if (x == p.imposta) x = p.base; } return r; }
static void leggi_del_giorno(Mondo& m) {
  auto& pr = m.agenda.prese;
  for (size_t k = 0; k < pr.size();) {
    Presa& p = pr[k]; const Legge& l = LEGGI[size_t(p.legge)]; const float ora = m.regole.*(l.campo);
    if (ora != p.imposta) p.base = ora;                    // nel frattempo chi gioca l'ha cambiata: si tornerà al suo valore
    if (const Programma* q = tenutario(m, p.legge)) { applica_legge(m, l, q->valore); p.imposta = m.regole.*(l.campo); ++k; }
    else { applica_legge(m, l, p.base); pr.erase(pr.begin() + long(k)); }
  }
  for (const auto& q : m.agenda.v) if (q.azione == Azione::Legge && attivo(q, m.giorno) && !presa(m, q.quale)) {
    const Legge& l = LEGGI[size_t(q.quale)]; const float base = m.regole.*(l.campo); applica_legge(m, l, tenutario(m, q.quale)->valore); pr.push_back({q.quale, base, m.regole.*(l.campo)});
  }
}

// ---------------------------------------------------------------- il giorno
static bool scelto(const Mondo& m, const Programma& p, const Animale& a) {
  if (p.chi >= 0 ? a.specie != p.chi : p.chi <= -2 && m.specie[size_t(a.specie)].piano != -2 - p.chi) return false;
  return p.eta == 0 || (p.eta == 2) == adulto(a);
}
int bersagli(const Mondo& m, const Programma& p) {
  int n = 0; for (const auto& a : m.animali) n += a.vivo && scelto(m, p, a) && (nell_area(m, p.area, a.cella) || (!terra(m, a.cella) && nel_perimetro(m, p.area, a.cella) && p.area.solo == Solo::Tutto)); return n;
}
static void moltiplica(Mondo& m, std::vector<float>& f, const std::vector<int>& celle, float v) { if (f.empty()) f.assign(size_t(m.N), 1.f); for (const int i : celle) f[size_t(i)] = std::min(10.f, f[size_t(i)] * v / 100); }

static void applica(Mondo& m, Programma& p) {
  if (p.azione == Azione::Legge) { p.celle = m.N; p.soggetti = 0; return; }
  const std::vector<int> celle = p.azione == Azione::Barriera ? contorno(m, p.area) : celle_di(m, p.area);
  Caso c = caso(m, Uso::Agenda, std::uint64_t(p.id) << 32);
  const float v = p.valore, parte = v / 100; int n = 0, quanti = 0;
  auto bestie = [&](auto f) {
    std::vector<std::uint8_t> z(size_t(m.N), 0); for (const int i : celle) z[size_t(i)] = 1;
    for (auto& a : m.animali) if (a.vivo && (z[size_t(a.cella)] || (!terra(m, a.cella) && nel_perimetro(m, p.area, a.cella) && p.area.solo == Solo::Tutto)) && scelto(m, p, a)) quanti += f(a);      // chi sta guadando è nell'area lo stesso
  };
  switch (p.azione) {
    case Azione::Calore: { auto& f = m.locale.calore; if (f.empty()) f.assign(size_t(m.N), 0.f); for (const int i : celle) f[size_t(i)] = limita(f[size_t(i)] + v, -40, 40); n = int(celle.size()); break; }
    case Azione::Pioggia: moltiplica(m, m.locale.pioggia, celle, v); n = int(celle.size()); break;
    case Azione::Crescita: moltiplica(m, m.locale.crescita, celle, v); n = int(celle.size()); break;
    case Azione::Caccia: moltiplica(m, m.locale.caccia, celle, v); n = int(celle.size()); break;
    case Azione::Contagio: moltiplica(m, m.locale.contagio, celle, v); n = int(celle.size()); break;
    case Azione::Pascolo: for (const int i : celle) if (!m.muro[i] && !m.fuoco[i]) { const float d = parte - m.erba[i]; m.erba[i] = parte; if (d > 0) m.aggiunti += d; else m.tolti -= d; ++n; } break;
    case Azione::Arvicole: for (const int i : celle) if (!m.muro[i] && !m.cenere[i]) { m.arvicole[i] = std::uint8_t(v); ++n; } break;
    case Azione::Libera: {
      std::vector<int> libere; for (const int i : celle) if (percorribile(m, i)) libere.push_back(i);
      if (!libere.empty()) for (int k = 0; k < int(v); ++k) {
        const int j = libere[size_t(c.intero(int(libere.size())))]; Genoma g = m.specie[size_t(p.quale)].prototipo;
        for (auto& filo : g.a) for (int l = 0; l < NLOCI; ++l) filo[l] = std::uint8_t(limita(float(filo[l]) + c.normale() * 15, 0, 255));
        if (Animale* a = nuovo_animale(m, p.quale, j, &g, nullptr)) { a->eta = std::int16_t(a->t.maturita * (1 + c.uno())); a->sviluppo = 1; a->energia = capienza(a->t) * .8f; a->femmina = std::uint8_t(k & 1); ++quanti; }
      }
      n = quanti; if (quanti) sgombera(m); break;
    }
    case Azione::Rimuovi: bestie([&](Animale& a) { if (caso(m, Uso::Agenda, std::uint64_t(p.id) << 32 | a.id).uno() >= parte) return 0; m.tolti += double(a.riserva) + a.beni; a.riserva = a.beni = 0; if (a.villaggio >= 0) lascia_villaggio(m, a); a.vivo = 0; return 1; }); n = int(celle.size()); if (quanti) sgombera(m); break;
    case Azione::Riserve: bestie([&](Animale& a) { const float k = capienza(a.t); a.energia = limita(a.energia + parte * k, 0, k); return 1; }); n = int(celle.size()); break;
    case Azione::Carattere: bestie([&](Animale& a) { for (auto& filo : a.g.a) filo[p.quale] = std::uint8_t(limita(float(filo[p.quale]) + v, 0, 255)); a.t = esprimi(a.g, m.specie[size_t(a.specie)].piano); return 1; }); n = int(celle.size()); break;
    case Azione::Semina: for (const int i : celle) if (!m.albero[i] && m.opera[i] < 0 && !m.muro[i] && !m.fuoco[i] && c.prova(parte)) {
      const float serve = N_ALBERO * 60 / 255; m.aggiunti += serve - preleva(m, i, serve);
      if (m.fiore[i].vivo) { m.lettiera[i] += N_FIORE; m.fiore[i] = Fiore{}; }
      m.albero[i] = std::uint8_t(p.quale + 1); m.vigore[i] = 60; m.eta_albero[i] = 0; ++n;
    } quanti = n; break;
    case Azione::Fiori: for (const int i : celle) if (!m.fiore[i].vivo && !m.albero[i] && m.opera[i] < 0 && !m.muro[i] && !m.fuoco[i] && c.prova(parte)) {
      Fiore& f = m.fiore[i]; f = Fiore{}; f.vivo = 1; f.eta = 20; f.salute = .8f; m.aggiunti += N_FIORE; for (auto& k : f.cromo) k = std::uint8_t(p.quale | (c.intero(2) << 3) | (c.intero(4) << 4) | (c.intero(4) << 6)); ++n;
    } quanti = n; break;
    case Azione::Concime: for (const int i : celle) { m.minerale[i] += parte * .8f; m.aggiunti += double(parte * .8f); ++n; } break;
    case Azione::Fuoco: for (const int i : celle) if (!m.fuoco[i] && !m.cenere[i] && !m.muro[i] && (m.albero[i] || m.erba[i] + m.lettiera[i] > .15f) && c.prova(parte)) { m.fuoco[i] = 3; ++n; } break;
    case Azione::Taglia: for (const int i : celle) if (m.albero[i] && c.prova(parte)) { ripulisci_flora(m, i); ++n; } quanti = n; break;
    case Azione::Barriera: for (const int i : celle) if (m.opera[i] < 0 && !m.muro[i]) { ripulisci_flora(m, i); m.lettiera[i] += m.erba[i]; m.erba[i] = 0; m.muro[i] = 2; ++n; } else n += m.muro[i] != 0; break;
    case Azione::Calamita: if (!celle.empty()) { calamita(m, Calamita(p.quale), celle[size_t(c.intero(int(celle.size())))]); n = 1; } break;
    default: break;
  }
  p.celle = n; p.soggetti = quanti;
}

static void barriere(Mondo& m) {                            // chi non è più voluto cade: i muri dell'agenda valgono 2, quelli di chi gioca 1
  std::vector<std::uint8_t> z;
  for (int i = 0; i < m.N; ++i) if (m.muro[i] == 2) {
    if (z.empty()) { z.assign(size_t(m.N), 0); for (const auto& p : m.agenda.v) if (p.azione == Azione::Barriera && attivo(p, m.giorno)) for (const int j : contorno(m, p.area)) z[size_t(j)] = 1; }
    if (!z[size_t(i)]) m.muro[i] = 0;
  }
}

void giorno_agenda(Mondo& m) {
  Locale& l = m.locale; for (auto* f : {&l.calore, &l.pioggia, &l.crescita, &l.caccia, &l.contagio}) if (!f->empty()) f->clear();
  if (m.agenda.v.empty() && m.agenda.prese.empty()) { if (m.agenda.uid) barriere(m); return; }
  leggi_del_giorno(m); barriere(m);
  for (auto& p : m.agenda.v) {
    const bool oggi = attivo(p, m.giorno), ieri = p.fatti > 0 && attivo(p, m.giorno - 1);
    if (oggi && !ieri) { ++p.avvii; ++m.agenda.avvii; annota(m, Fatto::Intervento, p.area.forma == Forma::Ovunque ? -1 : int(p.area.centro), "Agenda: comincia «" + nome_programma(m, p) + "»."); }
    if (!oggi && ieri && p.durata > 1) annota(m, Fatto::Intervento, p.area.forma == Forma::Ovunque ? -1 : int(p.area.centro), "Agenda: finisce «" + nome_programma(m, p) + "».");
    if (!oggi) continue;
    applica(m, p); ++p.fatti;
    if (m.in_prova) continue;
    auto& a = m.agenda.atti; if (a.size() >= ATTI_MASSIMO) a.erase(a.begin(), a.begin() + long(ATTI_MASSIMO / 5));
    a.push_back({m.giorno, p.id, p.celle, p.soggetti, p.valore, p.quale, p.azione, 0});
  }
}
void sera_agenda(Mondo& m) {
  for (auto& p : m.agenda.v) {
    if (m.in_prova) { if (p.traccia.empty()) continue; }                    // nelle prove si misura solo il programma in esame
    else { const int u = ultimo_giorno(p); if (u >= 0 && m.giorno > u + GIORNI_ANNO + p.durata) continue; if (p.traccia.size() >= TRACCIA_MASSIMO) p.traccia.erase(p.traccia.begin(), p.traccia.begin() + long(TRACCIA_MASSIMO / 4)); }
    Traccia t = misura_area(m, p.area); t.attivo = attivo(p, m.giorno); p.traccia.push_back(t);
  }
}

static int specie_del_piano(const Mondo& m, int piano) { for (size_t k = 0; k < m.specie.size(); ++k) if (m.specie[k].piano == piano) return int(k); return -1; }
void trapianta(Mondo& m, const Mondo& da) {
  m.agenda = Agenda{}; m.agenda.uid = da.agenda.uid; const int sposta = m.giorno - da.giorno;
  for (Programma p : da.agenda.v) {
    if (const int u = ultimo_giorno(p); u >= 0 && u <= da.giorno) continue;
    while (p.primo + sposta < 1) { p.primo += p.ogni; if (p.volte && !--p.volte) break; } if (p.primo + sposta < 1) continue;      // i cicli già compiuti restano nell'altro mondo
    p.primo += sposta; p.traccia.clear(); p.fatti = 0;
    auto stessa = [&](int s) { return s < int(m.specie.size()) && m.specie[size_t(s)].piano == da.specie[size_t(s)].piano && da.specie[size_t(s)].radice == 0 && m.specie[size_t(s)].radice == 0; };
    if (p.chi >= 0 && !stessa(p.chi)) p.chi = std::int16_t(-2 - da.specie[size_t(p.chi)].piano);
    if (p.azione == Azione::Libera && !stessa(p.quale)) { const int s = specie_del_piano(m, da.specie[size_t(p.quale)].piano); if (s < 0) continue; p.quale = std::int16_t(s); }
    if (valido(m, p)) m.agenda.v.push_back(std::move(p));
  }
}

// ---------------------------------------------------------------- protocolli
static std::string una_riga(std::string s) { for (auto& c : s) if (c == '\n' || c == '\r') c = ' '; while (!s.empty() && s.back() == ' ') s.pop_back(); return s; }
std::string protocollo_testo(const Mondo& m, const std::string& titolo, std::uint32_t solo) {
  std::string s = "ecotono-protocollo 1\ntitolo " + una_riga(titolo) + "\nmappa " + std::to_string(m.L) + " " + std::to_string(m.A) + "\n";
  for (const auto& p : m.agenda.v) {
    if (solo ? p.id != solo : ultimo_giorno(p) >= 0 && ultimo_giorno(p) <= m.giorno) continue;      // i programmi già finiti si esportano solo uno per volta
    int primo = p.primo, volte = p.volte; if (!solo) while (primo + p.durata - 1 <= m.giorno) { primo += p.ogni; if (volte > 1) --volte; }
    char v[32]; std::snprintf(v, sizeof v, "%g", double(p.valore)); for (auto& c : v) if (c == ',') c = '.';
    s += "\nintervento " + std::string(scheda(p).chiave) + "\n"; if (!p.nome.empty()) s += "nome " + una_riga(p.nome) + "\n";
    switch (scheda(p).quale) {
      case Quale::Bestia: s += "quale " + std::string(CHIAVE_PIANO[m.specie[size_t(p.quale)].piano]) + " " + m.specie[size_t(p.quale)].latino + "\n"; break;
      case Quale::Pianta: s += "quale " + std::string(CHIAVE_ALBERO[p.quale + 1]) + "\n"; break; case Quale::Colore: s += "quale " + std::string(CHIAVE_COLORE[p.quale]) + "\n"; break;
      case Quale::Gene: s += "quale " + std::string(NOME_LOCUS[p.quale]) + "\n"; break; case Quale::Disastro: s += "quale " + std::string(CHIAVE_CALAMITA[p.quale]) + "\n"; break;
      case Quale::Norma: s += "quale " + std::string(LEGGI[size_t(p.quale)].chiave) + "\n"; break; default: break;
    }
    s += "valore " + std::string(v) + "\n";
    if (scheda(p).bestie) { s += "chi " + (p.chi == -1 ? std::string("tutti") : p.chi < -1 ? std::string(CHIAVE_PIANO[-2 - p.chi]) : std::string(CHIAVE_PIANO[m.specie[size_t(p.chi)].piano]) + " " + m.specie[size_t(p.chi)].latino) + "\neta " + CHIAVE_ETA[p.eta] + "\n"; }
    const Area& a = p.area; s += "area " + std::string(CHIAVE_FORMA[int(a.forma)]); if (a.forma != Forma::Ovunque) s += " " + std::to_string(m.x(a.centro)) + " " + std::to_string(m.y(a.centro)) + " " + std::to_string(a.rx) + " " + std::to_string(a.ry);
    s += "\nsolo " + std::string(CHIAVE_SOLO[int(a.solo)]) + "\nquota " + std::to_string(a.quota_min) + " " + std::to_string(a.quota_max) + "\ncopertura " + std::to_string(a.copertura) + " " + std::to_string(a.sorte) + "\n";
    s += "calendario " + std::to_string(std::max(0, primo - m.giorno - 1)) + " " + std::to_string(p.durata) + " " + std::to_string(p.ogni) + " " + std::to_string(volte) + "\n";
  }
  return s;
}
static int posto(const char* const* v, int n, const std::string& s) { for (int k = 0; k < n; ++k) if (s == v[k]) return k; return -1; }

bool leggi_protocollo(const Mondo& m, const std::string& testo, Letto& l, std::string& errore) {
  l = Letto{}; std::istringstream f(testo); std::string riga; int n = 0, L0 = 160, A0 = 90; Programma p; bool dentro = false;
  auto sbaglia = [&](const std::string& perche) { errore = "riga " + std::to_string(n) + ": " + perche; return false; };
  auto chiudi = [&] { if (dentro) { rimetti(m, p); l.v.push_back(p); } dentro = false; };
  // un nome latino che qui non esiste diventa la forma del corpo corrispondente
  auto bestia = [&](const std::string& s, bool una, int& esito) {
    const auto k = s.find(' '); const int piano = posto(CHIAVE_PIANO, 6, s.substr(0, k)); if (piano < 0) return false;
    esito = -2 - piano; if (k != std::string::npos) { const std::string q = s.substr(k + 1); for (size_t z = 0; z < m.specie.size(); ++z) if (m.specie[z].latino == q && m.specie[z].piano == piano) esito = int(z); }
    if (una && esito < 0) { const int z = specie_del_piano(m, piano); if (z < 0) { l.note.push_back(std::string("qui non ci sono ") + CHIAVE_PIANO[piano]); esito = 0; return true; } esito = z; if (k != std::string::npos) l.note.push_back("al posto di " + s.substr(k + 1) + ": " + m.specie[size_t(z)].latino); }
    else if (!una && esito < 0 && k != std::string::npos) l.note.push_back("al posto di " + s.substr(k + 1) + ": tutti, " + CHIAVE_PIANO[piano]);
    return true;
  };
  while (std::getline(f, riga)) {
    ++n; while (!riga.empty() && (riga.back() == '\r' || riga.back() == ' ')) riga.pop_back();
    if (n == 1) { if (riga.rfind("\xef\xbb\xbf", 0) == 0) riga.erase(0, 3); if (riga != "ecotono-protocollo 1") return sbaglia("non è un protocollo di Ecotono"); continue; }
    if (riga.empty() || riga[0] == '#') continue;
    if (n > 5000) return sbaglia("troppo lungo");
    const auto k = riga.find(' '); const std::string che = riga.substr(0, k), resto = k == std::string::npos ? "" : riga.substr(k + 1); std::istringstream q(resto);
    auto numeri = [&](auto&... x) { return bool((q >> ... >> x)); };
    if (che == "titolo") l.titolo = resto.substr(0, 80);
    else if (che == "mappa") { if (!numeri(L0, A0) || L0 < 1 || A0 < 1 || L0 > 4096 || A0 > 4096) return sbaglia("misura della mappa"); }
    else if (che == "intervento") {
      chiudi(); if (l.v.size() >= PROGRAMMI_MASSIMO) return sbaglia("troppi interventi");
      int a = -1; for (int z = 0; z < int(Azione::N); ++z) if (resto == AZIONI[z].chiave) a = z; if (a < 0) return sbaglia("azione sconosciuta «" + resto + "»");
      p = programma(m, Azione(a)); p.area = Area{}; p.primo = m.giorno + 1; dentro = true;
    }
    else if (!dentro) return sbaglia("«" + che + "» fuori da un intervento");
    else if (che == "nome") p.nome = resto;
    else if (che == "quale") {
      int z = -1;
      switch (scheda(p).quale) {
        case Quale::Bestia: if (!bestia(resto, true, z)) z = -1; break; case Quale::Pianta: z = posto(CHIAVE_ALBERO, NALBERI, resto) - 1; break; case Quale::Colore: z = posto(CHIAVE_COLORE, 3, resto); break;
        case Quale::Gene: z = posto(NOME_LOCUS, NEUTRO0, resto); break; case Quale::Disastro: z = posto(CHIAVE_CALAMITA, int(Calamita::N), resto); break;
        case Quale::Norma: for (size_t w = 0; w < LEGGI.size(); ++w) if (resto == LEGGI[w].chiave) z = int(w); break; default: break;
      }
      if (z < 0) return sbaglia("non conosco «" + resto + "»"); p.quale = std::int16_t(z);
    }
    else if (che == "valore") { if (!numeri(p.valore)) return sbaglia("valore"); }
    else if (che == "chi") { int z = -1; if (resto != "tutti" && !bestia(resto, false, z)) return sbaglia("non conosco «" + resto + "»"); p.chi = std::int16_t(z); }
    else if (che == "eta") { const int z = posto(CHIAVE_ETA, 3, resto); if (z < 0) return sbaglia("età"); p.eta = std::uint8_t(z); }
    else if (che == "area") {
      std::string z; q >> z; const int fo = posto(CHIAVE_FORMA, int(Forma::N), z); if (fo < 0) return sbaglia("forma sconosciuta"); p.area.forma = Forma(fo);
      if (fo) {      // le posizioni seguono la misura del mondo
        int x, y, rx, ry; if (!numeri(x, y, rx, ry) || x < 0 || y < 0 || x >= L0 || y >= A0 || rx < 0 || ry < 0 || rx > 4096 || ry > 4096) return sbaglia("area");
        const double sc = double(m.L) / L0; p.area.centro = std::clamp(int((x + .5) * m.L / L0), 0, m.L - 1) + std::clamp(int((y + .5) * m.A / A0), 0, m.A - 1) * m.L; p.area.rx = std::int16_t(std::min(double(m.L), std::round(rx * sc))); p.area.ry = std::int16_t(std::min(double(m.L), std::round(ry * sc)));
      }
    }
    else if (che == "solo") { const int z = posto(CHIAVE_SOLO, int(Solo::N), resto); if (z < 0) return sbaglia("filtro sconosciuto"); p.area.solo = Solo(z); }
    else if (che == "quota") { int a, b; if (!numeri(a, b) || a < 0 || b > 100 || a > b) return sbaglia("quota"); p.area.quota_min = std::uint8_t(a); p.area.quota_max = std::uint8_t(b); }
    else if (che == "copertura") { int a; std::uint32_t b = 1; if (!numeri(a) || a < 1 || a > 100) return sbaglia("copertura"); q >> b; p.area.copertura = std::uint8_t(a); p.area.sorte = b; }
    else if (che == "calendario") { int a, b, c, d; if (!numeri(a, b, c, d) || a < 0 || a > GIORNO_MASSIMO || b < 1 || b > 9999 || c < 1 || c > 9999 || d < 0 || d > 999) return sbaglia("calendario"); p.primo = m.giorno + 1 + a; p.durata = b; p.ogni = c; p.volte = d; }
    else if (che == "stagione") {      // al posto di «fra quanti giorni»: la prossima volta che comincia quella stagione, o il suo giorno n
      static const char* const S[4] = {"primavera", "estate", "autunno", "inverno"}; std::string z; int d = 1; q >> z; q >> d; const int s = posto(S, 4, z); if (s < 0 || d < 1 || d > GIORNI_STAGIONE) return sbaglia("stagione"); p.primo = prossima_data(m.giorno, s, d);
    }
    else return sbaglia("non conosco «" + che + "»");
  }
  chiudi(); if (n == 0) { errore = "il file è vuoto"; return false; } if (l.v.empty()) { errore = "nessun intervento"; return false; }
  return true;
}

const std::vector<Esempio> ESEMPI = {
  {"Lupi e due siccità", "Dodici lupi compaiono sulle alture. Un mese dopo comincia la prima di due stagioni secche.",
   "ecotono-protocollo 1\ntitolo Lupi e due siccità\nmappa 160 90\n\nintervento libera\nnome Arrivano i lupi\nquale lupi\nvalore 12\narea mondo\nquota 30 100\ncalendario 4 1 1 1\n\nintervento pioggia\nnome Due stagioni secche\nvalore 0\narea mondo\ncalendario 34 25 120 2\n"},
  {"Riserva di caccia", "Al centro della mappa per un anno nessuno caccia. Che cosa succede oltre il confine?",
   "ecotono-protocollo 1\ntitolo Riserva di caccia\nmappa 160 90\n\nintervento caccia\nnome Riserva\nvalore 0\narea cerchio 80 45 24 24\ncalendario 0 120 120 1\n"},
  {"Fuochi d'autunno", "Per quattro autunni si accende un prato di pianura ogni cento. Quanto arretra il bosco?",
   "ecotono-protocollo 1\ntitolo Fuochi d'autunno\nmappa 160 90\n\nintervento fuoco\nnome Fuochi d'autunno\nvalore 1\narea mondo\nsolo prati\nquota 0 45\ncalendario 0 1 120 4\nstagione autunno 10\n"},
  {"Estate rovente", "Per tre estati, due settimane con dieci gradi in più e senza una goccia, su metà delle celle.",
   "ecotono-protocollo 1\ntitolo Estate rovente\nmappa 160 90\n\nintervento temperatura\nnome Calura\nvalore 10\narea mondo\ncopertura 50 11\ncalendario 0 14 120 3\nstagione estate 8\n\nintervento pioggia\nnome Aria secca\nvalore 0\narea mondo\ncopertura 50 11\ncalendario 0 14 120 3\nstagione estate 8\n"},
  {"Quarantena", "Arriva una pestilenza. Nelle terre dei villaggi il contagio è fermato per quaranta giorni.",
   "ecotono-protocollo 1\ntitolo Quarantena\nmappa 160 90\n\nintervento calamita\nnome Il morbo\nquale pestilenza\nvalore 0\narea mondo\ncalendario 3 1 1 1\n\nintervento contagio\nnome Quarantena\nvalore 0\narea mondo\nsolo villaggi\ncalendario 5 40 40 1\n"},
  {"Taglio a rotazione", "Ogni stagione si abbatte un quinto del bosco e si riseminano querce. Quanto regge?",
   "ecotono-protocollo 1\ntitolo Taglio a rotazione\nmappa 160 90\n\nintervento taglia\nnome Taglio\nvalore 20\narea mondo\nsolo boschi\ncalendario 10 1 30 12\n\nintervento semina\nnome Querce nuove\nquale quercia\nvalore 4\narea mondo\nsolo prati\ncalendario 12 1 30 12\n"},
  {"Due popolazioni", "Un recinto taglia fuori un pezzo di mondo per tre anni. Dentro, ogni mese, i giovani ricevono geni per un corpo un po' più grande.",
   "ecotono-protocollo 1\ntitolo Due popolazioni\nmappa 160 90\n\nintervento barriera\nnome Il recinto\nvalore 0\narea rettangolo 100 45 22 18\ncalendario 0 360 360 1\n\nintervento carattere\nnome Più grandi\nquale Taglia\nvalore 5\nchi tutti\neta giovani\narea rettangolo 100 45 21 17\ncalendario 5 1 30 11\n"},
  {"La fine del Dono", "Per un anno il tributo è vietato in tutto il mondo. Poi si torna a decidere villaggio per villaggio.",
   "ecotono-protocollo 1\ntitolo La fine del Dono\nmappa 160 90\n\nintervento legge\nnome Tributo vietato\nquale tributo\nvalore 0\narea mondo\ncalendario 10 120 120 1\n"},
};

// ---------------------------------------------------------------- diari
static std::string fra_virgolette(const std::string& s) { std::string r = "\""; for (const char c : s) { if (c == '"') r += '"'; r += c; } return r + "\""; }
std::string agenda_csv(const Mondo& m) {
  std::string s = "giorno,programma,nome,azione,quale,valore,celle,soggetti\n";
  for (const auto& a : m.agenda.atti) { const Programma* p = programma_di(m, a.id); s += std::to_string(a.giorno) + "," + std::to_string(a.id) + "," + (p ? fra_virgolette(nome_programma(m, *p)) : "") + "," + scheda(a.azione).chiave + "," + fra_virgolette(nome_quale(m, a.azione, a.quale)) + ","; char b[64]; std::snprintf(b, sizeof b, "%g,%d,%d\n", double(a.valore), a.celle, a.soggetti); s += b; }
  return s;
}
std::string traccia_csv(const Mondo&, const Programma& p) {
  std::string s = "giorno,attivo,erba,alberi,animali,abitanti,temperatura,umidita\n";
  for (const auto& t : p.traccia) { char b[160]; std::snprintf(b, sizeof b, "%d,%d,%.2f,%g,%g,%g,%.2f,%.2f\n", t.giorno, t.attivo, double(t.erba), double(t.alberi), double(t.animali), double(t.abitanti), double(t.temperatura), double(t.umidita)); s += b; }
  return s;
}
}  // namespace eco
