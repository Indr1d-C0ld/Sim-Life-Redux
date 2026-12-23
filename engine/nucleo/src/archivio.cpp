// Salvataggi: una sola descrizione dei campi serve per scrivere e per leggere.
#include <cstdio>
#include <cstring>
#include <fstream>
#include <type_traits>

#include "eco/mondo.hpp"

namespace eco {
namespace {
constexpr std::uint32_t FIRMA = 0x4F434545u /* EECO */, VERSIONE = 49;
constexpr size_t REGOLE_48 = 84, CAMPIONE_48 = 184;      // quanto erano lunghi nella versione 48: i campi nuovi stanno in coda

struct Scrive {
  std::vector<std::uint8_t>& d;
  bool legge = false, buono = true; std::uint32_t versione = VERSIONE;
  void grezzo(void* p, size_t n) { const auto* b = static_cast<const std::uint8_t*>(p); d.insert(d.end(), b, b + n); }
};
struct Legge_ {
  const std::vector<std::uint8_t>& d; size_t o = 0;
  bool legge = true, buono = true; std::uint32_t versione = VERSIONE;
  void grezzo(void* p, size_t n) { if (!n) return; if (o + n > d.size()) { buono = false; return; } std::memcpy(p, d.data() + o, n); o += n; }
};
// Fra un campo e l'altro il compilatore può lasciare byte vuoti dal valore casuale: si azzerano, così due mondi uguali danno due file uguali.
template <class T> constexpr bool PIENO = std::is_arithmetic_v<T> || std::is_enum_v<T> || std::has_unique_object_representations_v<T>;
template <class S, class T> void pulito(S& s, const T& x) {
  T y = x;
#if defined(__has_builtin)
#if __has_builtin(__builtin_clear_padding)
  __builtin_clear_padding(&y);
#endif
#endif
  s.grezzo(&y, sizeof(T));
}
template <class S, class T> void uno(S& s, T& x) { static_assert(std::is_trivially_copyable_v<T>); if constexpr (!PIENO<T>) if (!s.legge) { pulito(s, x); return; } s.grezzo(&x, sizeof(T)); }
template <class S> void uno(S& s, std::string& x) { std::uint32_t n = std::uint32_t(x.size()); uno(s, n); if (s.legge) { if (n > 100000) { s.buono = false; return; } x.resize(n); } s.grezzo(x.data(), n); }
template <class S, class T> void lista(S& s, std::vector<T>& v) {
  std::uint32_t n = std::uint32_t(v.size()), lato = sizeof(T); uno(s, n); uno(s, lato);
  if (s.legge) {
    if (n > 4000000 || lato > sizeof(T) || (lato != sizeof(T) && s.versione == VERSIONE)) { s.buono = false; return; }
    v.assign(n, T{});
    if (lato != sizeof(T)) { for (auto& x : v) s.grezzo(&x, lato); return; }      // più vecchio: riempie il principio, il resto lo mette completa()
  }
  if constexpr (!PIENO<T>) if (!s.legge) { for (const auto& x : v) pulito(s, x); return; }
  s.grezzo(v.data(), n * sizeof(T));
}
template <class S, class T> void allungato(S& s, T& x, size_t prima) { static_assert(std::is_trivially_copyable_v<T>); if (!s.legge) { pulito(s, x); return; } s.grezzo(&x, s.versione < 49 ? prima : sizeof(T)); }
template <class S, class T> void campo(S& s, Campo<T>& c) { lista(s, c.v); if (c.v.size() != size_t(N)) { s.buono = false; c.v.assign(size_t(N), T{}); } }

template <class S> void tutto(S& s, Mondo& m) {
  uno(s, m.seme); uno(s, m.sale); uno(s, m.giorno); uno(s, m.scenario); uno(s, m.titolo); allungato(s, m.regole, REGOLE_48); uno(s, m.clima);
  campo(s, m.quota); campo(s, m.umido); campo(s, m.erba); campo(s, m.minerale); campo(s, m.lettiera); campo(s, m.humus); campo(s, m.neve); campo(s, m.carogna); campo(s, m.fresco);
  campo(s, m.acqua); campo(s, m.valle); campo(s, m.flusso);
  campo(s, m.albero); campo(s, m.vigore); campo(s, m.dacqua); campo(s, m.cenere); campo(s, m.fuoco); campo(s, m.muro); campo(s, m.usura); campo(s, m.arvicole); campo(s, m.frutti); campo(s, m.diga);
  campo(s, m.eta_albero); campo(s, m.terra_di); campo(s, m.opera); campo(s, m.fiore); campo(s, m.seme_fiore);
  lista(s, m.nidi); lista(s, m.bombi); uno(s, m.uid_bombo);
  std::uint32_t n = std::uint32_t(m.specie.size()); uno(s, n);
  if (s.legge) { if (n > 30000) { s.buono = false; return; } m.specie.assign(n, {}); m.odore.assign(n, {}); }
  for (size_t k = 0; k < n && s.buono; ++k) { Specie& q = m.specie[k]; uno(s, q.nome); uno(s, q.latino); uno(s, q.radice); uno(s, q.nata); uno(s, q.estinta); uno(s, q.prototipo); uno(s, q.soglia); uno(s, q.piano); uno(s, q.civile); uno(s, q.viva); uno(s, q.massimo); uno(s, q.nati); uno(s, q.morti); lista(s, m.odore[k]); }
  lista(s, m.animali); uno(s, m.uid); uno(s, m.ceppi);
  n = std::uint32_t(m.villaggi.size()); uno(s, n); if (s.legge) { if (n > 30000) { s.buono = false; return; } m.villaggi.assign(n, {}); }
  for (auto& v : m.villaggi) {
    uno(s, v.nome); uno(s, v.cella); uno(s, v.specie); uno(s, v.nato); uno(s, v.finito); uno(s, v.da); uno(s, v.cibo); uno(s, v.legna); uno(s, v.fibre); uno(s, v.capo); uno(s, v.archivio); uno(s, v.tinta);
    uno(s, v.tributo); uno(s, v.misura); uno(s, v.ospitale); uno(s, v.onore); uno(s, v.abitanti); uno(s, v.massimo); uno(s, v.affamati); uno(s, v.case_); uno(s, v.campi); uno(s, v.malati);
    uno(s, v.gini); uno(s, v.coesione); uno(s, v.benessere); uno(s, v.guardie); uno(s, v.guaritori); uno(s, v.carestia); uno(s, v.ultimo_viaggio); uno(s, v.noto); uno(s, v.perse);
  }
  lista(s, m.opere); lista(s, m.rapporti);
  n = std::uint32_t(m.carovane.size()); uno(s, n); if (s.legge) { if (n > 30000) { s.buono = false; return; } m.carovane.assign(n, {}); }
  for (auto& k : m.carovane) { uno(s, k.da); uno(s, k.a); uno(s, k.partita); uno(s, k.ritorno); uno(s, k.viva); uno(s, k.specie); uno(s, k.cibo); uno(s, k.legna); uno(s, k.fibre); uno(s, k.mercante); lista(s, k.via); uno(s, k.punto); uno(s, k.prima); }
  n = std::uint32_t(m.cronaca.size()); uno(s, n); if (s.legge) { if (n > 100000) { s.buono = false; return; } m.cronaca.assign(n, {}); }
  for (auto& e : m.cronaca) { uno(s, e.giorno); uno(s, e.tipo); uno(s, e.cella); uno(s, e.testo); }
  lista(s, m.storia);
  n = std::uint32_t(m.scoperte.size()); uno(s, n); if (s.legge) { if (n > 1000) { s.buono = false; return; } m.scoperte.assign(n, {}); }
  for (auto& e : m.scoperte) { uno(s, e.id); uno(s, e.giorno); uno(s, e.cella); uno(s, e.prova); }
  allungato(s, m.oggi, CAMPIONE_48); uno(s, m.aggiunti); uno(s, m.tolti);
  if (s.versione < 49) return;
  uno(s, m.geo); lista(s, m.placche); campo(s, m.placca); campo(s, m.massa); lista(s, m.colonne); lista(s, m.resti); lista(s, m.primi); lista(s, m.ultimi); lista(s, m.passaggi);
  lista(s, m.rami); lista(s, m.piante); uno(s, m.uid_pianta); lista(s, m.relazioni);
  n = std::uint32_t(m.rilievi.size()); uno(s, n); if (s.legge) { if (n > 1000) { s.buono = false; return; } m.rilievi.clear(); }
  for (std::uint32_t k = 0; k < n && s.buono; ++k) {
    std::shared_ptr<Rilievo> q; if constexpr (std::is_same_v<S, Legge_>) q = std::make_shared<Rilievo>(); else q = std::const_pointer_cast<Rilievo>(m.rilievi[k]);
    uno(s, q->misure); uno(s, q->geo); uno(s, q->epoca); lista(s, q->quota); lista(s, q->manto); lista(s, q->placca); lista(s, q->massa); lista(s, q->animali); lista(s, q->piante);
    if (s.legge) m.rilievi.push_back(std::move(q));
  }
  n = std::uint32_t(m.biblioteca.size()); uno(s, n); if (s.legge) { if (n > 1000) { s.buono = false; return; } m.biblioteca.assign(n, {}); }
  for (auto& v : m.biblioteca) {
    Scritto q; if (!s.legge) q = *v.scritto;
    uno(s, q.giorno); uno(s, q.autore); uno(s, q.campagna); uno(s, q.titolo); uno(s, q.testo); uno(s, v.preferito); uno(s, v.nota); if (s.legge) v.scritto = std::make_shared<const Scritto>(std::move(q));
  }
}
std::uint64_t somma(const std::uint8_t* p, size_t n) { std::uint64_t h = 1469598103934665603ull; for (size_t k = 0; k < n; ++k) { h ^= p[k]; h *= 1099511628211ull; } return h; }

// Prima di completare un mondo vecchio bisogna sapere che gli indici usati da completa() esistono.
bool abitabile(const Mondo& m) { for (const auto& a : m.animali) if (a.specie < 0 || size_t(a.specie) >= m.specie.size() || a.cella < 0 || a.cella >= N) return false; for (int i = 0; i < N; ++i) if (m.valle[i] >= N || m.opera[i] >= int(m.opere.size())) return false; return true; }

// Un file corrotto ma con somma giusta non esiste per caso; restano da escludere indici fuori posto.
bool coerente(const Mondo& m) {
  const int ns = int(m.specie.size()), nv = int(m.villaggi.size()), no = int(m.opere.size());
  for (const auto& a : m.animali) if (a.specie < 0 || a.specie >= ns || a.cella < 0 || a.cella >= N || a.villaggio >= nv) return false;
  for (const auto& e : m.opere) if (e.cella < 0 || e.cella >= N || e.villaggio >= nv) return false;
  for (int i = 0; i < N; ++i) if (m.opera[i] >= no || m.terra_di[i] >= nv || m.albero[i] >= NALBERI || m.valle[i] >= N) return false;
  for (const auto& b : m.bombi) if (b.nido < 0 || size_t(b.nido) >= m.nidi.size() || b.cella < 0 || b.cella >= N) return false;
  for (const auto& k : m.carovane) if (k.da < 0 || k.a < 0 || k.da >= nv || k.a >= nv || k.via.empty()) return false;
  // dalla 49: strati, resti, rami, rilievi
  const int nr = int(m.rami.size());
  if (m.colonne.size() != size_t(NSETTORI) || m.placche.empty()) return false;
  for (const auto& c : m.colonne) { if (c.n < 1 || c.n > NSTRATI) return false; for (int k = 0; k < c.n; ++k) if (c.s[k].tipo >= Roccia::N) return false; }
  for (const auto& r : m.resti) if (r.cella < 0 || r.cella >= N || r.specie < 0 || r.specie >= ns) return false;
  for (int k = 0; k < nr; ++k) if (m.rami[size_t(k)].madre > k || !std::memchr(m.rami[size_t(k)].nome, 0, sizeof(Ramo::nome))) return false;
  for (int i = 0; i < N; ++i) if (m.placca[i] >= m.placche.size() || (m.fiore[i].vivo && int(m.fiore[i].ramo) >= nr)) return false;
  for (const auto& p : m.piante) if (int(p.ramo) >= nr || p.cella < 0 || p.cella >= N) return false;
  for (const auto& p : m.passaggi) if (p.tipo > Passaggio::Contatto || p.specie >= ns || p.cella >= N) return false;
  for (const auto& r : m.relazioni) if (r.tipo >= Legami::N || r.a >= (r.tipo == Legami::Polline ? nr : ns) || ((r.tipo == Legami::Polline || r.tipo == Legami::Visita || r.tipo == Legami::Fiori) && r.b >= nr)) return false;
  if (!m.relazioni.empty() && m.relazioni.size() != 512) return false;
  for (const auto& v : m.biblioteca) if (v.scritto->autore >= NATURALISTI) return false;
  for (const auto& r : m.rilievi) {
    for (const auto* q : {&r->quota, &r->manto, &r->placca, &r->massa}) if (q->size() != size_t(N)) return false;
    for (const auto x : r->manto) if (x >= std::uint8_t(Manto::N)) return false;
    for (const auto& p : r->animali) if (p.cella < 0 || p.cella >= N || p.chi < 0 || p.chi >= ns) return false;
    for (const auto& p : r->piante) if (p.cella < 0 || p.cella >= N || p.chi < 0 || p.chi >= nr) return false;
  }
  return !m.storia.empty();
}
}  // namespace

// Un mondo della 48 non conosceva placche, strati, rami, voci: li riceve qui, a partire da ciò che si vede.
void completa(Mondo& m) {
  if (m.placche.empty() || m.colonne.size() != size_t(NSETTORI)) prepara_terra(m);
  for (auto& a : m.animali) if (a.sviluppo <= 0 && a.eta > 0) { a.sviluppo = limita(float(a.eta) / a.t.maturita); a.culla = a.cella; a.natale = m.massa[a.cella]; impara_voce(m, a, nullptr); }
  iscrivi_fondatrici(m);
  if (m.rilievi.empty()) rileva(m);
}

std::vector<std::uint8_t> imballa(const Mondo& m) {
  std::vector<std::uint8_t> d;
  d.reserve(4000000);
  Scrive s{d};
  std::uint32_t testa[2] = {FIRMA, VERSIONE}; s.grezzo(testa, 8);
  std::uint64_t h = 0; uno(s, h);
  tutto(s, const_cast<Mondo&>(m));                // in scrittura i campi vengono solo letti
  h = somma(d.data() + 16, d.size() - 16);
  std::memcpy(d.data() + 8, &h, 8);
  return d;
}
bool sballa(const std::vector<std::uint8_t>& d, Mondo& m, std::string& errore) {
  std::uint32_t testa[2] = {}; std::uint64_t h = 0;
  if (d.size() < 16) { errore = "file troppo corto"; return false; }
  std::memcpy(testa, d.data(), 8); std::memcpy(&h, d.data() + 8, 8);
  if (testa[0] != FIRMA) { errore = "non è un mondo di Ecotono"; return false; }
  if (testa[1] != VERSIONE && testa[1] != 48) { errore = "salvato con la versione " + std::to_string(testa[1]); return false; }
  if (h != somma(d.data() + 16, d.size() - 16)) { errore = "il file è danneggiato"; return false; }
  Legge_ s{d, 16}; s.versione = testa[1];
  Mondo nuovo;
  tutto(s, nuovo);
  if (s.buono && s.o == d.size() && testa[1] < 49 && abitabile(nuovo)) completa(nuovo);
  if (!s.buono || s.o != d.size() || !coerente(nuovo)) { errore = "contenuto non valido"; return false; }
  m = std::move(nuovo);
  return true;
}
bool salva(const Mondo& m, const std::string& file, std::string& errore) {
  const auto d = imballa(m);
  const std::string prov = file + ".parziale";
  { std::ofstream f(prov, std::ios::binary); f.write(reinterpret_cast<const char*>(d.data()), std::streamsize(d.size())); if (!f) { errore = "non riesco a scrivere " + prov; return false; } }
  if (std::rename(prov.c_str(), file.c_str())) { errore = "non riesco a scrivere " + file; return false; }
  return true;
}
bool carica(const std::string& file, Mondo& m, std::string& errore) {
  std::ifstream f(file, std::ios::binary);
  if (!f) { errore = "non trovo " + file; return false; }
  std::vector<std::uint8_t> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  return sballa(d, m, errore);
}
}  // namespace eco
