// L'erbario: ogni pianta erbacea ha una madre e un donatore di polline; i rami nascono quando una forma nuova passa da madre a figlia.
#include <cstring>

#include "interno.hpp"

namespace eco {
namespace {
constexpr size_t RAMI_MAX = 3000, REGISTRO = 5200;
int col(const std::uint8_t c[2]) { return std::max(c[0] & 3, c[1] & 3) % 3; }
int stag(const std::uint8_t c[2]) { const int k = ((c[0] >> 4) & 3) + ((c[1] >> 4) & 3); return k < 2 ? 0 : k < 4 ? 1 : 2; }
int ceppo_di(const Mondo& m, int r) { while (m.rami[size_t(r)].madre) r = m.rami[size_t(r)].madre - 1; return r; }
void battezza(const Mondo& m, Ramo& r) {
  static const char* const GENERE[8] = {"Campanula", "Viola", "Primula", "Anemone", "Gentiana", "Aquilegia", "Silene", "Linaria"}, *const C[3] = {"alba", "aurea", "violacea"}, *const S[3] = {"verna", "aestiva", "serotina"};
  const std::string radice = std::string(GENERE[r.genere % 8]) + " " + C[r.forma % 3], base = radice + (r.forma / 3 % 2 ? " maculata" : ""); std::string n = base;
  auto preso = [&] { for (const auto& x : m.rami) if (n == x.nome) return true; return false; };
  auto con = [&](const std::string& coda) { n = base + coda; if (n.size() >= sizeof r.nome) n = radice + (r.forma / 3 % 2 ? " mac." : "") + coda; if (n.size() >= sizeof r.nome) n.resize(sizeof r.nome - 1); };      // nell'uso botanico si abbrevia l'epiteto, non il numero
  const std::string st = std::string(" ") + S[r.forma / 6]; if (preso()) con(st);
  static const char* const R[9] = {"II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X"};
  for (int q = 1; preso() && q < 9999; ++q) con(st + " " + (q <= 9 ? std::string(R[q - 1]) : std::to_string(q + 1)));
  std::snprintf(r.nome, sizeof r.nome, "%s", n.c_str());
}
int nuovo_ramo(Mondo& m, int madre, const std::uint8_t cromo[2], std::uint32_t tipo, int cella) {
  if (m.rami.size() >= RAMI_MAX) return std::max(0, madre);
  Ramo r; r.madre = std::uint16_t(madre + 1); r.forma = std::uint8_t(forma_di(cromo)); r.cromo[0] = cromo[0]; r.cromo[1] = cromo[1]; r.nato = m.giorno; r.tipo = tipo; r.cella = cella;
  if (madre >= 0) r.genere = m.rami[size_t(ceppo_di(m, madre))].genere; else { int n = 0; for (const auto& q : m.rami) n += !q.madre; r.genere = std::uint8_t((n + int(m.seme)) % 8); }
  battezza(m, r); m.rami.push_back(r); return int(m.rami.size()) - 1;
}
Pianta* cerca(Mondo& m, std::uint32_t id) { const auto k = std::lower_bound(m.piante.begin(), m.piante.end(), id, [](const Pianta& p, std::uint32_t q) { return p.id < q; }); return k != m.piante.end() && k->id == id ? &*k : nullptr; }
void iscrivi(Mondo& m, int i, int ramo) {
  Fiore& p = m.fiore[i]; p.ramo = std::uint16_t(ramo); ++m.rami[size_t(ramo)].nate; ++m.rami[size_t(ramo)].vive; if (m.rami[size_t(ramo)].estinto >= 0) m.rami[size_t(ramo)].estinto = -1;
  m.piante.push_back({p.id, p.madre, p.padre, m.giorno, -1, Cella(i), p.ramo, {p.cromo[0], p.cromo[1]}, p.gen});
}
}  // namespace

int forma_di(const std::uint8_t c[2]) { return col(c) + 3 * (((c[0] | c[1]) >> 2) & 1) + 6 * stag(c); }
std::string descrivi_forma(int f) {
  static const char* const C[3] = {"bianca", "oro", "viola"}, *const S[3] = {"di primavera", "d'inizio estate", "tardiva"};
  return std::string(C[f % 3]) + (f / 3 % 2 ? ", macchiata, " : ", ") + S[f / 6 % 3];
}
const Pianta* pianta(const Mondo& m, std::uint32_t id) { return id ? cerca(const_cast<Mondo&>(m), id) : nullptr; }

// La regola dei rami: la figlia resta nel ramo della madre finché ne ha la forma. Una forma diversa conta solo quando si ripete,
// cioè quando la portano tutt'e due. Se nella stessa famiglia vive già un ramo con quella forma, la pianta va lì.
void germoglia(Mondo& m, int i, const SemeFiore& s) {
  Fiore& p = m.fiore[i]; p.id = ++m.uid_pianta; p.madre = s.madre; p.padre = s.padre; if (m.in_prova) return;
  const int f = forma_di(p.cromo); Pianta* ma = s.madre ? cerca(m, s.madre) : nullptr;
  if (!ma) {                                      // il seme di una pianta non più nel registro, o portato dal vento: ramo fondatore di quella forma
    int r = -1; for (size_t k = 0; k < m.rami.size() && r < 0; ++k) if (!m.rami[k].madre && m.rami[k].forma == f) r = int(k);
    iscrivi(m, i, r >= 0 ? r : nuovo_ramo(m, -1, p.cromo, p.id, i)); return;
  }
  int r = ma->ramo;
  if (f != m.rami[size_t(r)].forma && f == forma_di(ma->cromo)) {
    const int ceppo = ceppo_di(m, r); int meta = -1;
    for (size_t k = 0; k < m.rami.size() && meta < 0; ++k) if (int(k) != r && m.rami[k].forma == f && m.rami[k].vive > 0 && ceppo_di(m, int(k)) == ceppo) meta = int(k);
    const bool nuovo = meta < 0; if (nuovo) meta = nuovo_ramo(m, r, p.cromo, ma->id, ma->cella);
    if (ma->morta < 0 && m.fiore[ma->cella].id == ma->id) { --m.rami[size_t(r)].vive; ++m.rami[size_t(meta)].vive; m.fiore[ma->cella].ramo = std::uint16_t(meta); }
    ma->ramo = std::uint16_t(meta);
    if (nuovo && meta != r) annota(m, Fatto::Ramo, i, "Un ramo nuovo nell'erbario: " + std::string(m.rami[size_t(meta)].nome) + ", da " + m.rami[size_t(r)].nome + ".");
    r = meta;
  }
  iscrivi(m, i, r);
}
void iscrivi_fondatrici(Mondo& m) {
  for (int i = 0; i < m.N; ++i) if (m.fiore[i].vivo && !m.fiore[i].id) {
    Fiore& p = m.fiore[i]; const int f = forma_di(p.cromo); p.id = ++m.uid_pianta;
    int r = -1; for (size_t k = 0; k < m.rami.size() && r < 0; ++k) if (!m.rami[k].madre && m.rami[k].forma == f) r = int(k);
    iscrivi(m, i, r >= 0 ? r : nuovo_ramo(m, -1, p.cromo, p.id, i));
  }
}
int genotipi(const Mondo& m) { std::vector<std::uint8_t> v(65536, 0); int n = 0; for (const auto& p : m.fiore) if (p.vivo) { const int k = std::min(p.cromo[0], p.cromo[1]) << 8 | std::max(p.cromo[0], p.cromo[1]); n += !v[size_t(k)]; v[size_t(k)] = 1; } return n; }

void giorno_erbario(Mondo& m) {
  if (m.in_prova) return;
  iscrivi_fondatrici(m);                          // quelle piantate dal giocatore
  for (auto& r : m.rami) r.vive = 0;
  for (const auto& p : m.fiore) if (p.vivo) ++m.rami[p.ramo].vive;
  for (auto& r : m.rami) { r.massimo = std::max(r.massimo, r.vive); if (!r.vive && r.estinto < 0) { r.estinto = m.giorno; if (r.massimo >= 25) annota(m, Fatto::Ramo, r.cella, std::string(r.nome) + " non fiorisce più: il ramo si spegne."); } else if (r.vive) r.estinto = -1; }
  for (auto& p : m.piante) if (p.morta < 0 && m.fiore[p.cella].id != p.id) p.morta = m.giorno;
  if (const size_t posto = std::max(REGISTRO, size_t(m.proporzione(int(REGISTRO)))); m.piante.size() > posto + 600) {          // il registro dimentica le morte più vecchie, non le vive né le loro madri né i tipi
    std::vector<std::uint32_t> tieni; for (const auto& p : m.fiore) if (p.vivo) { tieni.push_back(p.madre); tieni.push_back(p.padre); } for (const auto& s : m.seme_fiore) if (s.vivo) { tieni.push_back(s.madre); } for (const auto& r : m.rami) tieni.push_back(r.tipo);
    std::sort(tieni.begin(), tieni.end()); size_t troppe = m.piante.size() - posto;
    std::erase_if(m.piante, [&](const Pianta& p) { if (!troppe || p.morta < 0 || std::binary_search(tieni.begin(), tieni.end(), p.id)) return false; --troppe; return true; });
  }
}

std::string newick(const Mondo& m) {
  std::vector<std::vector<int>> figli(m.rami.size()); std::string s;
  for (size_t k = 0; k < m.rami.size(); ++k) if (m.rami[k].madre) figli[size_t(m.rami[k].madre - 1)].push_back(int(k));
  auto scendi = [&](auto&& io, int k) -> void {
    const Ramo& r = m.rami[size_t(k)];
    if (!figli[size_t(k)].empty()) { s += '('; for (size_t q = 0; q < figli[size_t(k)].size(); ++q) { if (q) s += ','; io(io, figli[size_t(k)][q]); } s += ')'; }
    for (const char* c = r.nome; *c; ++c) s += *c == ' ' ? '_' : *c;
    s += ':' + std::to_string(r.madre ? r.nato - m.rami[size_t(r.madre - 1)].nato : 0);
  };
  s = "("; bool primo = true; for (size_t k = 0; k < m.rami.size(); ++k) if (!m.rami[k].madre) { if (!primo) s += ','; primo = false; scendi(scendi, int(k)); }
  return s + ")Erbario;\n";
}
bool battezza_ramo(Mondo& m, int ramo, const std::string& nome) {
  if (ramo < 0 || size_t(ramo) >= m.rami.size()) return false;
  std::string n; for (const char c : nome) if (static_cast<unsigned char>(c) >= 32 && !std::strchr("():,;[]'\"", c)) n += c;      // segni che hanno un significato nel Newick e nel CSV
  while (!n.empty() && n.front() == ' ') n.erase(0, 1); while (!n.empty() && n.back() == ' ') n.pop_back();
  while (n.size() >= sizeof(Ramo::nome)) { do n.pop_back(); while (!n.empty() && (static_cast<unsigned char>(n.back()) & 0xc0) == 0x80); if (!n.empty() && static_cast<unsigned char>(n.back()) >= 0xc0) n.pop_back(); }
  if (n.empty()) return false; for (size_t k = 0; k < m.rami.size(); ++k) if (int(k) != ramo && n == m.rami[k].nome) return false;
  std::snprintf(m.rami[size_t(ramo)].nome, sizeof(Ramo::nome), "%s", n.c_str()); return true;
}
std::string erbario_csv(const Mondo& m) {
  std::string s = "id,madre,polline_da,nata,morta,x,y,ramo,forma,aplotipo_1,aplotipo_2,generazione\n";
  for (const auto& p : m.piante) s += std::to_string(p.id) + "," + (p.madre ? std::to_string(p.madre) : "") + "," + (p.padre ? std::to_string(p.padre) : "") + "," + std::to_string(p.nata) + "," + (p.morta >= 0 ? std::to_string(p.morta) : "") + "," + std::to_string(m.x(p.cella)) + "," + std::to_string(m.y(p.cella)) + ",\"" + m.rami[p.ramo].nome + "\",\"" + descrivi_forma(forma_di(p.cromo)) + "\"," + std::to_string(p.cromo[0]) + "," + std::to_string(p.cromo[1]) + "," + std::to_string(p.gen) + "\n";
  return s;
}
}  // namespace eco
