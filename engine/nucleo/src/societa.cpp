// Villaggi: istituzioni dedotte dai costumi, lavoro, bene comune, tecniche, scambi, conflitti e migrazioni.
#include <queue>

#include "interno.hpp"

namespace eco {

const char* const NOME_MESTIERE[int(Mestiere::N)] = {"senza mestiere", "raccoglitore", "contadino", "boscaiolo", "costruttore", "guardia", "maestro", "mercante", "guaritore"};
const char* const NOME_COSTUME[NTRATTI] = {"Dono", "Misura", "Ospitalità", "Onore", "Rito", "Ornamento"};
const char* const NOME_SIGNIFICATO[NPAROLE] = {"pericolo", "cibo", "acqua", "casa", "amico", "cielo"};
const char* const NOME_OPERA[int(Opera::N)] = {"casa", "granaio", "campo", "pozzo", "arnia", "officina", "menhir", "mercato", "archivio", "mulino", "tomba"};

#define T_(x) (1u << (x))
const SchedaTecnica TECNICHE[NTECNICHE] = {
  {"Scelta dei semi", "Il raccolto spontaneo rende di più", 0, 1.0f, Mestiere::Raccoglitore},
  {"Intreccio", "Fibre per tetti, ceste e reti", 0, 1.0f, Mestiere::Raccoglitore},
  {"Fuoco domestico", "Cibo cotto, inverni meno duri", 0, 1.3f, Mestiere::Boscaiolo},
  {"Campi", "Si coltiva invece di raccogliere", T_(SEMI), 1.7f, Mestiere::Raccoglitore},
  {"Ceste", "Ogni viaggio porta di più", T_(INTRECCIO), 1.4f, Mestiere::Raccoglitore},
  {"Ceramica", "Le scorte marciscono più lentamente", T_(FUOCO), 1.7f, Mestiere::Costruttore},
  {"Irrigazione", "I campi bevono anche d'estate", T_(CAMPI) | T_(CERAMICA), 2.6f, Mestiere::Contadino},
  {"Dispensa ventilata", "Scorte che durano un inverno", T_(CESTE) | T_(CERAMICA), 2.2f, Mestiere::Costruttore},
  {"Arnie", "Bombi vicino ai campi, più frutti", T_(SEMI) | T_(INTRECCIO), 2.0f, Mestiere::Contadino},
  {"Erbe curative", "Chi si ammala guarisce più spesso", T_(SEMI), 1.9f, Mestiere::Raccoglitore},
  {"Palizzata", "Volpi e razziatori restano fuori", T_(INTRECCIO), 1.9f, Mestiere::Costruttore},
  {"Rotazione", "Le leguminose restituiscono azoto al suolo", T_(CAMPI) | T_(ERBE), 2.8f, Mestiere::Contadino},
  {"Selciato", "Strade su cui le carovane corrono", T_(CERAMICA), 2.2f, Mestiere::Costruttore},
  {"Assemblea", "Regole condivise, meno furbizie", 0, 2.6f, Mestiere::Maestro},
  {"Mulino", "Più farina dallo stesso campo", T_(CAMPI) | T_(SELCIATO), 3.0f, Mestiere::Costruttore},
  {"Scrittura", "Ciò che è scritto non si dimentica", T_(CERAMICA) | T_(ASSEMBLEA), 3.4f, Mestiere::Maestro},
};

namespace {
struct Costo { float legna, fibre; };
const Costo COSTO[int(Opera::N)] = {{4, 1}, {7, 3}, {0, 0}, {3, 0}, {2, 3}, {9, 3}, {6, 0}, {8, 4}, {12, 6}, {16, 6}, {0, 0}};
bool sa(std::uint32_t noto, int t) { return (noto >> t) & 1; }
float media_costume(const Animale& a, int k) { return float(a.costume[k]) / (NVALORI - 1); }

std::string nome_villaggio(const Mondo& m, int cella, const Animale* chi) {
  // il nome viene dalla lingua dei fondatori: la parola per «casa» più quella per «acqua» o «cielo»
  static const char* const CODA[8] = {"", "ra", "mo", "len", "tis", "bor", "na", "vel"};
  std::string n = chi ? parola_detta(chi->parola[3]) : "Tana";
  if (chi) n += parola_detta(chi->parola[m.dacqua[cella] < 5 ? 2 : 5]).substr(0, 2);
  bool usato = false;
  for (const auto& v : m.villaggi) usato |= v.nome.size() >= n.size() && std::equal(n.begin() + 1, n.end(), v.nome.begin() + 1);
  if (usato) n += CODA[1 + (size_t(cella) + m.villaggi.size()) % 7];
  n[0] = char(std::toupper(n[0]));
  return n;
}

void lega(Animale& a, std::uint32_t altro, float quanto) {
  Legame* debole = &a.legame[0];
  for (auto& l : a.legame) { if (l.id == altro) { l.forza = std::clamp(l.forza + quanto, 0.f, 5.f); return; } if (l.forza < debole->forza) debole = &l; }
  if (quanto > 0 && debole->forza < quanto + .3f) { debole->id = altro; debole->forza = quanto; }
}

struct Censo { std::vector<std::vector<std::uint32_t>> gente; };
Censo censo(const Mondo& m) {
  Censo c; c.gente.resize(m.villaggi.size());
  for (const auto& a : m.animali) if (a.villaggio >= 0) c.gente[size_t(a.villaggio)].push_back(a.id);
  return c;
}
int tetto_scorte(const Mondo&, const Villaggio& v, int granai) { return 6 + v.abitanti * 2 + granai * 28; }
}  // namespace

std::string parola_detta(std::uint8_t k) {
  static const char* const CO[8] = {"t", "k", "m", "s", "l", "r", "b", "v"}, * const VO[4] = {"a", "o", "i", "u"}, * const CO2[8] = {"n", "l", "r", "s", "t", "m", "d", "k"};
  return std::string(CO[k >> 5]) + VO[(k >> 3) & 3] + CO2[k & 7] + VO[((k >> 5) + (k & 7)) & 3];
}
float distanza_lingua(const Animale& a, const Animale& b) {
  int d = 0;
  for (int k = 0; k < NPAROLE; ++k) { const int x = a.parola[k], y = b.parola[k]; d += ((x >> 5) != (y >> 5)) + (((x >> 3) & 3) != ((y >> 3) & 3)) + ((x & 7) != (y & 7)); }
  return float(d) / (NPAROLE * 3);
}
float somiglianza(const Animale& a, const Animale& b) { int s = 0; for (int k = 0; k < NTRATTI; ++k) s += a.costume[k] == b.costume[k]; return float(s) / NTRATTI; }

static size_t indice(int a, int b) { if (a < b) std::swap(a, b); return size_t(a) * size_t(a - 1) / 2 + size_t(b); }
Rapporto& rapporto(Mondo& m, int a, int b) { const size_t k = indice(a, b); if (k >= m.rapporti.size()) m.rapporti.resize(k + 1); return m.rapporti[k]; }
const Rapporto& rapporto(const Mondo& m, int a, int b) { static const Rapporto vuoto; const size_t k = indice(a, b); return a != b && k < m.rapporti.size() ? m.rapporti[k] : vuoto; }

int costruisci(Mondo& m, int v, Opera o, int cella) {
  if (cella < 0 || m.opera[cella] >= 0 || !terra(m, cella)) return -1;
  Edificio e;
  e.tipo = o; e.cella = cella; e.villaggio = std::int16_t(v); e.nato = std::int16_t(m.giorno);
  e.integro = o == Opera::Campo || o == Opera::Tomba ? 1 : .3f;
  e.variante = std::uint8_t(mescola(std::uint64_t(cella) * 77 + std::uint64_t(v)) & 7);
  ripulisci_flora(m, cella);
  m.lettiera[cella] += m.erba[cella]; m.erba[cella] = 0; m.arvicole[cella] = 0;
  // un vecchio rudere cede il posto: si riusa il suo indice
  int k = -1;
  for (size_t j = 0; j < m.opere.size(); ++j) if (m.opere[j].rudere == 2) { k = int(j); break; }
  if (k < 0) { k = int(m.opere.size()); m.opere.push_back(e); } else m.opere[size_t(k)] = e;
  m.opera[cella] = std::int16_t(k);
  return k;
}

int fonda(Mondo& m, int cella, int specie, int da) {
  const Animale* primo = nullptr;
  for (const auto& a : m.animali) if (a.specie == specie && m.scacchi(a.cella, cella) <= 3) { primo = &a; break; }
  Villaggio v;
  v.nome = nome_villaggio(m, cella, primo); v.cella = cella; v.specie = std::int16_t(specie); v.nato = std::int16_t(m.giorno); v.da = std::int16_t(da);
  v.legna = 5; v.cibo = 0;                          // la legna dei fondatori è già tagliata: si conta come entrata
  m.aggiunti += 5 * N_LEGNA;
  int usi[8] = {}; for (const auto& w : m.villaggi) if (w.finito < 0) ++usi[w.tinta & 7];
  v.tinta = std::uint8_t(std::min_element(usi, usi + 8) - usi);
  const int id = int(m.villaggi.size());
  m.villaggi.push_back(v);
  for (int j = 0; j < id; ++j) (void)rapporto(m, id, j);
  costruisci(m, id, Opera::Casa, cella);
  annota(m, Fatto::Villaggio, cella, da >= 0 ? "Coloni di " + m.villaggi[size_t(da)].nome + " fondano " + v.nome + "." : "Nasce il villaggio di " + v.nome + ".");
  return id;
}

void lascia_villaggio(Mondo& m, Animale& a) {
  if (a.villaggio >= 0 && m.villaggi[size_t(a.villaggio)].capo == a.id) m.villaggi[size_t(a.villaggio)].capo = 0;
  a.villaggio = -1; a.mestiere = Mestiere::Nessuno; a.bersaglio = -1;
}

std::vector<Cella> strada(const Mondo& m, int da, int a) {          // A*: le strade già battute costano meno
  std::vector<float> g(size_t(m.N), 1e9f);
  std::vector<Cella> da_dove(size_t(m.N), -1);
  using Voce = std::pair<float, int>;
  std::priority_queue<Voce, std::vector<Voce>, std::greater<>> coda;
  g[size_t(da)] = 0; coda.push({0, da});
  int visite = 0;
  while (!coda.empty() && ++visite < std::max(9000, m.proporzione(9000))) {
    const auto [f, i] = coda.top(); coda.pop();
    if (i == a) break;
    if (f > g[size_t(i)] + .4f * float(m.scacchi(i, a)) + 1e-3f) continue;
    for (int d = 1; d < 9; ++d) {
      const int x = m.x(i) + DX[d], y = m.y(i) + DY[d];
      if (!m.dentro(x, y)) continue;
      const int j = x + y * m.L;
      if (!percorribile(m, j)) continue;
      const float c = (d == 2 || d == 4 || d == 5 || d == 7 ? 1.f : 1.41f) * (m.usura[j] > 70 ? .42f : m.usura[j] > 30 ? .7f : 1 + (m.albero[j] ? .5f : 0)) + 14 * std::abs(m.quota[j] - m.quota[i]) + (guado(m, j) ? 2 : 0) + (m.opera[j] >= 0 && m.opere[size_t(m.opera[j])].tipo == Opera::Campo ? 1.f : 0);
      const float q = g[size_t(i)] + c;
      if (q < g[size_t(j)]) { g[size_t(j)] = q; da_dove[size_t(j)] = i; coda.push({q + .4f * float(m.scacchi(j, a)), j}); }
    }
  }
  std::vector<Cella> via;
  if (da_dove[size_t(a)] < 0) return via;
  for (int i = a; i >= 0; i = da_dove[size_t(i)]) via.push_back(i);
  std::reverse(via.begin(), via.end());
  return via;
}

// ---------------------------------------------------------------- mattino
void mattino_societa(Mondo& m) {
  const Censo c = censo(m);
  for (auto& a : m.animali) if (a.bersaglio != -2) a.bersaglio = -1;
  std::vector<std::array<int, int(Opera::N)>> opere(m.villaggi.size());
  std::vector<std::vector<int>> campi(m.villaggi.size());
  for (auto& o : opere) o.fill(0);
  std::vector<int> rotti(m.villaggi.size(), 0);
  for (size_t k = 0; k < m.opere.size(); ++k) {
    const Edificio& e = m.opere[k];
    if (e.rudere || e.villaggio < 0) continue;
    ++opere[size_t(e.villaggio)][size_t(e.tipo)];
    if (e.tipo == Opera::Campo) campi[size_t(e.villaggio)].push_back(int(k)); else if (e.integro < .85f) ++rotti[size_t(e.villaggio)];
  }
  for (size_t vi = 0; vi < m.villaggi.size(); ++vi) {
    Villaggio& v = m.villaggi[vi];
    if (v.finito >= 0) continue;
    const auto& gente = c.gente[vi];
    v.abitanti = int(gente.size()); v.massimo = std::max(v.massimo, v.abitanti);
    if (gente.empty()) continue;
    std::vector<Animale*> g;
    for (const auto id : gente) g.push_back(trova(m, id));
    // sapere comune
    std::uint32_t noto = v.archivio;
    for (const auto* a : g) noto |= a->sapere;
    for (int t = 0; t < NTECNICHE; ++t) if (sa(v.noto, t) && !sa(noto, t)) {
      v.perse |= T_(t);
      annota(m, Fatto::Perdita, v.cella, "A " + v.nome + " nessuno ricorda più: " + TECNICHE[t].nome + ".");
    }
    v.noto = noto; v.perse &= ~noto;
    // istituzioni: media dei costumi, la guida pesa come un quinto del villaggio
    if (m.giorno % 10 == int(vi) % 10 || v.nato == m.giorno - 1) {
      float s[NTRATTI] = {}, peso = 0;
      for (const auto* a : g) { const float w = a->id == v.capo ? 1 + .25f * float(g.size()) : 1; peso += w; for (int k = 0; k < NTRATTI; ++k) s[k] += w * media_costume(*a, k); }
      v.tributo = m.regole.tributo >= 0 ? m.regole.tributo / 100 : .72f * s[DONO] / peso;
      v.misura = m.regole.misura >= 0 ? m.regole.misura / 100 : s[MISURA] / peso;
      v.ospitale = m.regole.ospitalita >= 0 ? m.regole.ospitalita / 100 : s[OSPITALITA] / peso;
      v.onore = s[ONORE] / peso;
    }
    v.case_ = opere[vi][size_t(Opera::Casa)]; v.campi = int(campi[vi].size());
    // pasti: prima i propri beni, poi il granaio, a chi ha più fame
    std::sort(g.begin(), g.end(), [](const Animale* a, const Animale* b) { const float x = a->energia / capienza(a->t), y = b->energia / capienza(b->t); return x < y || (x == y && a->id < b->id); });
    v.affamati = v.malati = 0; v.benessere = 0;
    const float cotto = ENERGIA * (sa(noto, FUOCO) ? 1.35f : 1.12f);
    for (auto* a : g) {
      const float cap = capienza(a->t);
      v.malati += a->morbo == 2;
      if (a->bersaglio == -2 || m.scacchi(a->cella, v.cella) > 8) { v.benessere += a->energia / cap; continue; }
      if (a->energia < cap * .80f) {
        float vuole = std::min((cap * .88f - a->energia) / cotto, .30f * a->t.massa + .05f);
        float q = std::min(vuole, a->beni); a->beni -= q; vuole -= q;
        if (vuole > 0 && (a->energia < cap * .62f || v.cibo > 1.6f * float(v.abitanti))) { const float z = std::min(vuole, v.cibo); v.cibo -= z; q += z; a->ricevuto += z; }
        a->energia += q * cotto;
        const float tiene = std::min(q * TRATTIENE, std::max(0.f, a->t.massa * 1.2f - a->riserva));
        a->riserva += tiene; m.minerale[a->cella] += (q - tiene) * .5f; m.lettiera[a->cella] += (q - tiene) * .5f;
      }
      if (a->energia < cap * .30f) ++v.affamati;
      v.benessere += a->energia / cap;
    }
    v.benessere /= float(g.size());
    v.carestia = v.affamati * 3 > v.abitanti && v.cibo < .3f * float(v.abitanti) ? v.carestia + 1 : std::max(0, v.carestia - 1);
    // compiti: ogni adulto sceglie fra i bisogni del giorno, pesati dalla propria esperienza
    const float scorta = v.cibo / (float(v.abitanti) * 1.6f), legna_serve = 4 + 2.5f * float(rotti[vi]) + (v.abitanti > v.case_ * 4 ? 6 : 0) + (v.abitanti > 14 ? 6 : 0);
    float bisogno[int(Mestiere::N)] = {};
    const int anno = m.giorno % GIORNI_ANNO; const float vigilia = anno > 45 && anno < 88 ? 1.7f : 1;        // prima dell'inverno si fa provvista
    bisogno[1] = limita(1.6f * vigilia - scorta, .15f, 1.6f * vigilia) * float(v.abitanti) * .5f;
    bisogno[2] = float(v.campi) * .9f;
    bisogno[3] = v.legna < legna_serve ? 1 + float(v.abitanti) * .12f : 0;
    bisogno[4] = (rotti[vi] && v.legna > .5f) ? std::min(4.f, float(rotti[vi]) * 1.3f) : 0;
    bisogno[5] = v.abitanti > 7 ? .5f + v.onore * float(v.abitanti) * .10f : 0;
    bisogno[6] = v.abitanti > 5 && noto ? .7f + float(v.abitanti) * .05f : 0;
    bisogno[8] = v.malati ? .6f + .3f * float(v.malati) : 0;
    v.guardie = v.guaritori = 0;
    std::sort(g.begin(), g.end(), [](const Animale* a, const Animale* b) { return a->id < b->id; });
    size_t campo = 0;
    for (auto* a : g) {
      if (a->bersaglio == -2 || float(a->eta) < a->t.maturita * .6f || a->morbo == 2 || a->energia < capienza(a->t) * .22f || m.scacchi(a->cella, v.cella) > 5) continue;
      Caso q = caso(m, Uso::Lavoro, a->id);
      int scelta = 0; float meglio = .12f;
      for (int j = 1; j < int(Mestiere::N); ++j) {
        if (bisogno[j] <= 0) continue;
        const float p = std::min(1.5f, bisogno[j]) * (1 + .10f * std::min(9.f, a->mano[j])) * (.7f + .6f * q.uno()) * (j == 5 ? .6f + a->t.fiero : j == 6 ? .5f + a->t.plastico : j == 8 ? .5f + a->t.cura : 1);
        if (p > meglio) { meglio = p; scelta = j; }
      }
      if (!scelta) { a->atto = Atto::Riposa; continue; }
      bisogno[scelta] -= 1;
      int dove = v.cella;
      if (scelta == 1) {                                      // raccolta: la cella più ricca fra dodici, rispettando il limite comune
        float ricco = .10f; dove = -1;
        const int r = 3 + std::min(4, v.abitanti / 9);
        for (int z = 0; z < 12; ++z) {
          const int x = m.x(v.cella) + q.intero(2 * r + 1) - r, y = m.y(v.cella) + q.intero(2 * r + 1) - r;
          if (!m.dentro(x, y)) continue;
          const int j = x + y * m.L;
          if (!percorribile(m, j) || !terra(m, j) || m.opera[j] >= 0) continue;
          const float p = std::max(0.f, m.erba[j] - .62f * v.misura * media_costume(*a, MISURA) - .05f) + .5f * float(m.frutti[j]) - .02f * m.distanza(j, v.cella);
          if (p > ricco) { ricco = p; dove = j; }
        }
        if (dove < 0) { a->atto = Atto::Bruca; continue; }
        a->atto = Atto::Raccoglie;
      } else if (scelta == 2) { dove = m.opere[size_t(campi[vi][campo++ % campi[vi].size()])].cella; a->atto = Atto::Coltiva; }
      else if (scelta == 3) {
        float meglio_a = -1; dove = -1;
        disco(m, v.cella, 8, [&](int j) { if (m.albero[j] && m.vigore[j] > 90 && percorribile(m, j)) { const float p = float(m.vigore[j]) / 255 - .11f * m.distanza(j, v.cella); if (p > meglio_a) { meglio_a = p; dove = j; } } });
        if (dove < 0) { a->atto = Atto::Bruca; continue; }
        a->atto = Atto::Taglia;
      } else if (scelta == 4) {
        for (size_t k = 0; k < m.opere.size(); ++k) { const size_t z = (k + a->id) % m.opere.size(); const Edificio& e = m.opere[z]; if (e.villaggio == int(vi) && !e.rudere && e.integro < .85f && e.tipo != Opera::Campo) { dove = e.cella; break; } }
        a->atto = Atto::Costruisce;
      } else if (scelta == 5) {
        const int d = 1 + q.intero(8), x = m.x(v.cella) + 3 * DX[d], y = m.y(v.cella) + 3 * DY[d];
        if (m.dentro(x, y) && percorribile(m, x + y * m.L)) dove = x + y * m.L;
        ++v.guardie; a->atto = Atto::Guardia;
      } else if (scelta == 6) a->atto = Atto::Insegna;
      else { ++v.guaritori; a->atto = Atto::Cura; }
      a->mestiere = Mestiere(scelta);
      a->bersaglio = dove;
    }
  }
}

// ---------------------------------------------------------------- sera
namespace {
void impara(Mondo& m, Animale& a, int t) { a.sapere |= T_(t); if (a.villaggio >= 0) m.villaggi[size_t(a.villaggio)].noto |= T_(t); }

// Una tecnica che chi insegna conosce, chi ascolta no, e di cui ha già le basi.
int lezione(const Animale& maestro, const Animale& allievo, Caso& c) {
  int quali[NTECNICHE], n = 0;
  for (int t = 0; t < NTECNICHE; ++t) if (sa(maestro.sapere, t) && !sa(allievo.sapere, t) && (TECNICHE[t].richiede & ~allievo.sapere) == 0) quali[n++] = t;
  return n ? quali[c.intero(n)] : -1;
}

// Un incontro: affinità, imitazione, parole. Axelrod (1997) più il gioco dei nomi (Steels, 1995).
void incontro(Mondo& m, Animale& a, Animale& b, Caso& c, float forza) {
  const float s = somiglianza(a, b);
  const float prestigio = 1 + m.regole.prestigio / 100 * limita((b.fama - a.fama) / 50, -1, 1);
  if (c.prova(s * forza * prestigio * m.regole.imitazione / 100 * .5f)) {
    int diversi[NTRATTI], n = 0;
    for (int k = 0; k < NTRATTI; ++k) if (a.costume[k] != b.costume[k]) diversi[n++] = k;
    if (n) { const int k = diversi[c.intero(n)]; a.costume[k] = b.costume[k]; }
  }
  const int w = c.intero(NPAROLE);
  if (a.parola[w] == b.parola[w]) lega(a, b.id, .10f + .16f * s);
  else {
    if (c.prova(.34f * forza * m.regole.imitazione / 100)) { a.parola[w] = b.parola[w]; if (c.prova(.04f)) m.segni.push_back({a.cella, Segno::Parola}); }
    lega(a, b.id, .05f * s);
  }
}

void raccogli(Mondo& m, Villaggio& v, Animale& a, float quanto) {        // ripartizione fra granaio e beni propri
  const float giusto = v.tributo * quanto;
  float dato = giusto * (.22f + .195f * float(a.costume[DONO]));
  if (sa(v.noto, ASSEMBLEA)) dato = std::min(giusto, dato * 1.35f);
  v.cibo += dato; a.beni += quanto - dato; a.donato += dato;
  if (giusto > .001f) {
    const float leale = dato / giusto;
    m.oggi.cooperazione += leale; m.oggi.specializzazione += 1;            // somme provvisorie: la misura le converte in media
    a.fama = limita(a.fama + 1.5f * dato * 10 - (leale < .5f ? .9f * v.onore * v.tributo * 2 : 0), 0, 100);
    if (leale < .5f && a.beni > .3f && v.onore > .45f) { a.beni -= .05f; v.cibo += .05f; }      // sanzione
  }
}

int cella_libera(const Mondo& m, const Villaggio& v, Opera o, Caso& c) {
  int meglio = -1; float punti = -1e9f;
  const int r = o == Opera::Campo ? 5 : o == Opera::Tomba ? 6 : 4;
  disco(m, v.cella, r, [&](int j) {
    if (m.opera[j] >= 0 || !percorribile(m, j) || !terra(m, j) || m.quota[j] > .74f || (m.terra_di[j] >= 0 && &m.villaggi[size_t(m.terra_di[j])] != &v)) return;
    int intorno = 0; vicini(m, j, [&](int q) { intorno += m.opera[q] >= 0 && m.opere[size_t(m.opera[q])].tipo != Opera::Campo; });
    const float d = m.distanza(j, v.cella);
    float p = c.uno() * .5f;
    if (o == Opera::Campo) p += m.minerale[j] + .6f * m.humus[j] + .8f * m.umido[j] - .10f * std::abs(d - 2.8f) - (m.albero[j] ? .4f : 0) - .2f * float(intorno);
    else if (o == Opera::Tomba) p += .3f * d;
    else p += -.28f * std::abs(d - (o == Opera::Casa ? 2.f : 2.6f)) - .16f * float(intorno) - (m.albero[j] ? .25f : 0) - (m.x(j) == m.x(v.cella) && m.y(j) == m.y(v.cella) + 1 ? 1 : 0);
    if (p > punti) { punti = p; meglio = j; }
  });
  return meglio;
}

void progetta(Mondo& m, int vi, const std::array<int, int(Opera::N)>& n, int rotti, Caso& c) {
  Villaggio& v = m.villaggi[size_t(vi)];
  if (rotti > 2) return;
  auto prova = [&](Opera o, bool serve) {
    if (!serve || v.legna < COSTO[int(o)].legna || (COSTO[int(o)].fibre > v.fibre && sa(v.noto, INTRECCIO))) return false;
    const int j = cella_libera(m, v, o, c);
    if (j < 0) return false;
    const float f = std::min(v.fibre, COSTO[int(o)].fibre);
    v.legna -= COSTO[int(o)].legna; v.fibre -= f;
    m.lettiera[j] += COSTO[int(o)].legna * N_LEGNA + f * N_FIBRA;
    const int k = costruisci(m, vi, o, j);
    if (k < 0) return true;
    if (o == Opera::Arnia) { Nido q; q.cella = j; q.miele = 14; q.arnia = std::int16_t(k); m.nidi.push_back(q); for (int z = 0; z < 2; ++z) { Bombo b; b.id = ++m.uid_bombo; b.nido = std::int16_t(m.nidi.size() - 1); b.cella = q.cella; for (auto& w : b.orma) w = b.cella; m.bombi.push_back(b); } }
    if (o == Opera::Mercato || o == Opera::Archivio || o == Opera::Mulino || o == Opera::Menhir) annota(m, Fatto::Villaggio, j, v.nome + " costruisce: " + NOME_OPERA[int(o)] + ".");
    return true;
  };
  const int p = v.abitanti;
  if (prova(Opera::Casa, p > n[0] * 4 && n[0] < 12)) return;
  if (prova(Opera::Campo, sa(v.noto, CAMPI) && float(n[2]) < float(p) * .55f && n[2] < 14 && m.giorno % GIORNI_ANNO < 70)) return;
  if (prova(Opera::Granaio, n[1] < 1 + p / 16 && v.cibo > .55f * float(tetto_scorte(m, v, n[1])))) return;
  if (prova(Opera::Pozzo, !n[3] && p > 6 && sa(v.noto, CERAMICA))) return;
  if (prova(Opera::Arnia, n[4] < 2 && sa(v.noto, ARNIE) && p > 7)) return;
  if (prova(Opera::Officina, !n[5] && p > 10 && __builtin_popcount(v.noto) > 4)) return;
  float rito = 0; int nn = 0; for (const auto& a : m.animali) if (a.villaggio == vi) { rito += float(a.costume[RITO]); ++nn; }
  if (prova(Opera::Menhir, !n[6] && p > 8 && nn && rito / float(nn) > 1.7f)) return;
  int scambi = 0; for (size_t j = 0; j < m.villaggi.size(); ++j) if (int(j) != vi) scambi += rapporto(m, vi, int(j)).scambi;
  if (prova(Opera::Mercato, !n[7] && p > 9 && scambi > 3)) return;
  if (prova(Opera::Archivio, !n[8] && sa(v.noto, SCRITTURA))) return;
  if (prova(Opera::Mulino, !n[9] && sa(v.noto, MULINO) && n[2] > 2)) return;
}

void campi(Mondo& m, const std::vector<int>& lavorati) {
  for (size_t k = 0; k < m.opere.size(); ++k) {
    Edificio& e = m.opere[k];
    if (e.tipo != Opera::Campo || e.rudere) continue;
    Villaggio& v = m.villaggi[size_t(e.villaggio)];
    const int i = e.cella;
    Caso c = caso(m, Uso::Raccolto, k);
    const float t = temperatura(m, i), resa = .6f + .9f * float(e.resa) / 255, arido = float(e.arido) / 255;
    float umido = m.umido[i];
    if (sa(v.noto, IRRIGAZIONE)) umido = std::max(umido, .5f);
    int bombi = 0; for (const auto& q : m.nidi) if (q.vivo && m.scacchi(q.cella, i) < 7) ++bombi;
    float d = .040f * limita((t - 3) / 13) * limita(umido * 1.5f + arido * .4f) * (lavorati[k] ? 1.45f : .45f) * (1 + .12f * float(std::min(2, bombi))) * m.regole.crescita / 100 * qui(m.locale.crescita, i);
    // le radici del campo pescano anche nelle celle accanto
    const float serve = d * 3.2f * resa;
    float presi = preleva(m, i, serve * .4f);
    vicini(m, i, [&](int j) { if (terra(m, j)) presi += preleva(m, j, (serve - presi) * .3f); });
    if (serve > 0) d *= limita(presi / serve);
    if (sa(v.noto, ROTAZIONE) && lavorati[k]) { m.minerale[i] += .006f; m.aggiunti += .006; }       // azoto fissato dall'aria
    e.crescita += d;
    e.integro = limita(e.integro + (lavorati[k] ? .05f : -.012f), -1, 1);
    // cinghiali e caprioli nei campi non sorvegliati: il danno torna lettiera
    if (e.crescita > .25f && m.specie.size() > 2) {
      float bocche = 0; for (size_t s = 0; s < m.specie.size(); ++s) if (m.specie[s].viva > 0 && !m.odore[s].empty() && (m.specie[s].piano == 1 || m.specie[s].piano == 2)) bocche += m.odore[s][size_t(i)];
      if (c.prova(.10f * std::min(1.5f, bocche) * (v.guardie ? .3f : 1) * (sa(v.noto, PALIZZATA) ? .35f : 1))) { const float q = std::min(e.crescita, .25f); e.crescita -= q; m.lettiera[i] += q * 3.2f * resa; }
    }
    const bool gelo = t < -1 && e.crescita > 0;
    if (e.crescita >= 1 || (gelo && e.crescita > .55f)) {
      const float quanto = e.crescita * 3.2f * resa;
      const float farina = sa(v.noto, MULINO) ? 1.f : .86f;
      v.cibo += quanto * farina; m.lettiera[i] += quanto * (1 - farina);
      e.crescita = 0;
      m.segni.push_back({Cella(i), Segno::Raccolto});
      // chi sceglie i semi sposta la resa; il clima asciutto premia le varietà resistenti
      e.resa = std::uint8_t(limita(float(e.resa) + c.normale() * 9 + (sa(v.noto, SEMI) ? 5 : 0), 0, 255));
      e.arido = std::uint8_t(limita(float(e.arido) + c.normale() * 9 + (umido < .3f ? 6 : -1), 0, 255));
    } else if (gelo) { m.lettiera[i] += e.crescita * 3.2f * resa; e.crescita = 0; }
    if (e.integro <= 0) { m.lettiera[i] += e.crescita * 3.2f * resa; e.crescita = 0; m.opera[i] = -1; e.rudere = 2; e.villaggio = -1; }
  }
}

void viaggi(Mondo& m) {
  for (auto& k : m.carovane) {
    if (!k.viva) continue;
    Animale* a = trova(m, k.mercante);
    auto perde = [&](const char*) { k.viva = 0; const int i = k.via.empty() ? 0 : int(k.via[size_t(std::clamp(int(k.punto), 0, int(k.via.size()) - 1))]); m.lettiera[i] += k.cibo + k.legna * N_LEGNA + k.fibre * N_FIBRA; k.cibo = k.legna = k.fibre = 0; if (a) a->bersaglio = -1; };
    if (!a || a->villaggio != k.da) { perde("il mercante non c'è più"); continue; }
    Villaggio &da = m.villaggi[size_t(k.da)], &meta = m.villaggi[size_t(k.a)];
    if (da.finito >= 0 || (meta.finito >= 0 && !k.ritorno)) { if (da.finito >= 0) { perde(""); continue; } k.ritorno = 1; }
    const float passo = 3.2f + .6f * a->t.passo * .5f + (sa(da.noto, SELCIATO) ? 2 : 0), prima = k.punto;
    k.punto = limita(k.punto + (k.ritorno ? -passo : passo), 0, float(k.via.size() - 1));
    k.prima = prima;
    for (int p = 0; p <= PASSI; ++p) a->orma[p] = k.via[size_t(std::lround(prima + (k.punto - prima) * float(p) / PASSI))];
    if (m.x(a->orma[PASSI]) != m.x(a->orma[0])) a->verso = m.x(a->orma[PASSI]) > m.x(a->orma[0]) ? 1 : -1;
    a->cella = a->orma[PASSI]; a->atto = Atto::Mercante; a->mestiere = Mestiere::Mercante;
    for (int p = int(std::min(prima, k.punto)); p <= int(std::max(prima, k.punto)); ++p) { const int j = k.via[size_t(p)]; if (terra(m, j)) m.usura[j] = std::uint8_t(std::min(220, m.usura[j] + (sa(da.noto, SELCIATO) ? 12 : 7))); }
    if (!percorribile(m, a->cella)) { perde("la via è interrotta"); continue; }
    if (a->energia < capienza(a->t) * .5f && k.cibo > .05f) { const float q = std::min(k.cibo, .12f); k.cibo -= q; a->energia += q * ENERGIA; m.lettiera[a->cella] += q; }
    if (!k.ritorno && k.punto >= float(k.via.size() - 1)) {               // arrivo: scambio, notizie, parole
      Rapporto& r = rapporto(m, k.da, k.a);
      if (k.legna > 0 || k.cibo > 0) {
        const float valore = k.cibo * 1.0f + k.legna * .22f;
        meta.cibo += k.cibo; meta.legna += k.legna;
        const bool vuole_legna = k.cibo > 0;
        k.cibo = k.legna = 0;
        if (vuole_legna) { const float q = std::min(meta.legna * .5f, valore / .22f); meta.legna -= q; k.legna = q; } else { const float q = std::min(meta.cibo * .5f, valore); meta.cibo -= q; k.cibo = q; }
      }
      ++r.scambi; r.ultimo = std::int16_t(m.giorno); r.fiducia = limita(r.fiducia + .16f, -1, 1);
      m.segni.push_back({meta.cella, Segno::Scambio});
      if (r.scambi == 1) annota(m, Fatto::Scambio, meta.cella, da.nome + " e " + meta.nome + " aprono una via di scambio.");
      Caso c = caso(m, Uso::Scambio, a->id);
      int visti = 0;
      for (auto& b : m.animali) if (b.villaggio == k.a && m.scacchi(b.cella, meta.cella) < 6 && visti < 6) {
        ++visti;
        incontro(m, *a, b, c, .7f); incontro(m, b, *a, c, .7f);
        if (c.prova(.16f * m.regole.insegnamento / 100)) { int t = lezione(*a, b, c); if (t >= 0) { const bool nuova = !sa(meta.noto, t); impara(m, b, t); if (nuova) annota(m, Fatto::Tecnica, meta.cella, meta.nome + " apprende da " + da.nome + ": " + TECNICHE[t].nome + "."); } if ((t = lezione(b, *a, c)) >= 0) a->sapere |= T_(t); }
        if (b.morbo == 2 && c.prova(.35f)) contagia(m, *a, b.ceppo);
        if (a->morbo == 2 && c.prova(.35f)) contagia(m, b, a->ceppo);
      }
      k.ritorno = 1;
    } else if (k.ritorno && k.punto <= 0) {
      da.cibo += k.cibo; da.legna += k.legna; da.fibre += k.fibre;
      k.cibo = k.legna = k.fibre = 0; k.viva = 0;
      a->fama = limita(a->fama + 4, 0, 100); a->mano[int(Mestiere::Mercante)] += 1; a->bersaglio = -1;
    }
  }
  if (m.giorno % 30 == 0) std::erase_if(m.carovane, [](const Carovana& k) { return !k.viva; });
}

void commercio(Mondo& m, Censo& c) {
  if (m.regole.scambi <= 0) return;
  std::vector<int> fuori(m.villaggi.size(), 0);
  for (const auto& k : m.carovane) if (k.viva) ++fuori[size_t(k.da)];
  for (size_t vi = 0; vi < m.villaggi.size(); ++vi) {
    Villaggio& v = m.villaggi[vi];
    if (v.finito >= 0 || v.abitanti < 5 || fuori[vi] || m.giorno - v.ultimo_viaggio < 5) continue;
    Caso q = caso(m, Uso::Scambio, 5000 + vi);
    if (!q.prova(.16f * m.regole.scambi / 100 * (.4f + v.ospitale))) continue;
    const float cibo_testa = v.cibo / float(v.abitanti);
    int meta = -1; float meglio = .1f; bool porta_cibo = true;
    for (size_t j = 0; j < m.villaggi.size(); ++j) {
      const Villaggio& w = m.villaggi[j];
      if (j == vi || w.finito >= 0 || w.abitanti < 3) continue;
      const float d = m.distanza(v.cella, w.cella);
      if (d > 46) continue;
      const Rapporto& r = rapporto(m, int(vi), int(j));
      if (r.fiducia < -.25f) continue;
      const float altro = w.cibo / float(w.abitanti);
      const bool aiuto = r.patto && w.carestia > 2 && cibo_testa > .5f;
      const float squilibrio = std::abs(cibo_testa - altro) + (aiuto ? 2 : 0);
      const float p = (.35f + squilibrio + .8f * r.fiducia) * (.4f + w.ospitale) - .020f * d;
      if (p > meglio) { meglio = p; meta = int(j); porta_cibo = cibo_testa >= altro; }
    }
    if (meta < 0) continue;
    Animale* chi = nullptr; float punti = -1;
    for (const auto id : c.gente[vi]) { Animale* a = trova(m, id); if (!a || a->gravida || a->morbo == 2 || float(a->eta) < a->t.maturita || a->bersaglio == -2 || a->id == v.capo || a->villaggio != int(vi) || a->energia < capienza(a->t) * .5f || m.scacchi(a->cella, v.cella) > 4) continue; const float p = a->mano[int(Mestiere::Mercante)] + a->t.passo * .2f + media_costume(*a, OSPITALITA) + q.uno(); if (p > punti) { punti = p; chi = a; } }
    if (!chi) continue;
    Carovana k;
    k.da = std::int16_t(vi); k.a = std::int16_t(meta); k.partita = std::int16_t(m.giorno); k.mercante = chi->id; k.specie = std::uint8_t(chi->specie);
    k.via = strada(m, v.cella, m.villaggi[size_t(meta)].cella);
    v.ultimo_viaggio = m.giorno;
    if (k.via.size() < 3 || k.via.size() > 90) continue;
    if (porta_cibo) { k.cibo = std::min(v.cibo * .3f, 3.f); v.cibo -= k.cibo; } else { k.legna = std::min(v.legna * .4f, 8.f); v.legna -= k.legna; }
    chi->bersaglio = -2; chi->mestiere = Mestiere::Mercante;
    m.carovane.push_back(std::move(k));
  }
}

void razzie(Mondo& m, Censo& c) {
  if (m.regole.conflitti <= 0) return;
  for (size_t vi = 0; vi < m.villaggi.size(); ++vi) {
    Villaggio& v = m.villaggi[vi];
    if (v.finito >= 0 || v.abitanti < 6) continue;
    Caso q = caso(m, Uso::Societa, 7000 + vi);
    const float spinta = (v.carestia > 3 ? .05f : .004f) * v.onore * v.onore * 2 * m.regole.conflitti / 100;
    if (!q.prova(spinta)) continue;
    int meta = -1; float meglio = 0;
    for (size_t j = 0; j < m.villaggi.size(); ++j) {
      const Villaggio& w = m.villaggi[j];
      if (j == vi || w.finito >= 0 || w.cibo < 2) continue;
      const float d = m.distanza(v.cella, w.cella);
      const Rapporto& r = rapporto(m, int(vi), int(j));
      if (d > 26 || r.patto) continue;
      const float p = w.cibo * .1f - 1.6f * r.fiducia + 1 - .05f * d;
      if (p > meglio) { meglio = p; meta = int(j); }
    }
    if (meta < 0) continue;
    Villaggio& w = m.villaggi[size_t(meta)];
    // la stessa regola di forza della caccia: sotto due volte ci si ferma, oltre otto è rotta
    auto schiera = [&](size_t k, int quanti) { std::vector<Animale*> s; for (const auto id : c.gente[k]) { Animale* a = trova(m, id); if (a && a->vivo && a->villaggio == int(k) && float(a->eta) >= a->t.maturita && a->morbo != 2 && a->bersaglio != -2) s.push_back(a); } std::sort(s.begin(), s.end(), [](auto* x, auto* y) { return x->t.fiero > y->t.fiero || (x->t.fiero == y->t.fiero && x->id < y->id); }); if (int(s.size()) > quanti) s.resize(size_t(quanti)); return s; };
    auto att = schiera(vi, 8), dif = schiera(size_t(meta), 5 + 2 * w.guardie);
    if (att.size() < 3) continue;
    float fa = 0, fd = .2f;
    for (const auto* a : att) fa += a->salute * (1 + a->t.arma + .5f * a->t.fiero) * a->t.massa;
    for (const auto* a : dif) fd += a->salute * (1 + a->t.arma + .5f * a->t.fiero) * a->t.massa * .75f;
    fd *= sa(w.noto, PALIZZATA) ? 1.7f : 1;
    const float rr = fa / fd * (1.1f + .9f * q.uno());
    Rapporto& r = rapporto(m, int(vi), meta);
    r.fiducia = limita(r.fiducia - .45f, -1, 1); ++r.liti; r.ultimo = std::int16_t(m.giorno); ++m.oggi.liti;
    m.segni.push_back({w.cella, Segno::Lite});
    for (auto* a : att) a->atto = Atto::Combatte;
    if (rr >= 2) {
      const float preso = w.cibo * limita(.18f + .05f * rr, 0, .6f); w.cibo -= preso; v.cibo += preso;
      if (!dif.empty() && q.prova(limita(.08f * rr))) muore(m, *dif[size_t(q.intero(int(dif.size())))], 5);
      annota(m, Fatto::Lite, w.cella, v.nome + " razzia le scorte di " + w.nome + ".");
    } else {
      for (auto* a : att) a->salute = limita(a->salute - .10f, .1f, 1);
      if (q.prova(.25f)) muore(m, *att[size_t(q.intero(int(att.size())))], 5);
      annota(m, Fatto::Lite, w.cella, w.nome + " respinge la razzia di " + v.nome + ".");
    }
  }
}
}  // namespace

void sera_societa(Mondo& m) {
  viaggi(m);
  Censo c = censo(m);
  std::vector<int> lavorati(m.opere.size(), 0);
  std::vector<std::array<int, int(Opera::N)>> n(m.villaggi.size());
  for (auto& o : n) o.fill(0);
  std::vector<int> rotti(m.villaggi.size(), 0);
  m.oggi.cooperazione = m.oggi.specializzazione = 0;

  // 1. il lavoro del giorno
  for (auto& a : m.animali) {
    if (a.villaggio < 0 || a.bersaglio < 0) continue;
    Villaggio& v = m.villaggi[size_t(a.villaggio)];
    const int j = a.bersaglio;
    if (std::min(m.scacchi(a.orma[2], j), std::min(m.scacchi(a.orma[1], j), m.scacchi(a.orma[3], j))) > 1) continue;   // non è arrivato
    Caso q = caso(m, Uso::Lavoro, 900000ull + a.id);
    float& mano = a.mano[int(a.mestiere)];
    const float abile = 1 + .09f * std::min(8.f, mano);
    mano = std::min(20.f, mano + .12f);
    for (int k = 1; k < int(Mestiere::N); ++k) if (k != int(a.mestiere)) a.mano[k] *= .995f;
    a.energia -= .03f * a.t.massa;
    switch (a.mestiere) {
      case Mestiere::Raccoglitore: {
        const float limite = .62f * v.misura * media_costume(a, MISURA) + .03f;
        float q1 = std::min(std::max(0.f, m.erba[j] - limite), .13f * abile * (sa(v.noto, SEMI) ? 1.3f : 1) * (sa(v.noto, CESTE) ? 1.35f : 1));
        m.erba[j] -= q1;
        if (m.frutti[j]) { --m.frutti[j]; q1 += N_FRUTTO; }
        if (q1 > 0) raccogli(m, v, a, q1);
        if (sa(v.noto, INTRECCIO) && v.fibre < 20) { const float f = std::min(m.lettiera[j], .5f * N_FIBRA); m.lettiera[j] -= f; v.fibre += f / N_FIBRA; }
        break;
      }
      case Mestiere::Contadino: if (m.opera[j] >= 0) lavorati[size_t(m.opera[j])] = 1; a.fama = limita(a.fama + .15f, 0, 100); break;
      case Mestiere::Boscaiolo: if (m.albero[j]) {
        const int taglio = std::min<int>(m.vigore[j], int(26 * abile)); m.vigore[j] = std::uint8_t(m.vigore[j] - taglio);
        v.legna += N_ALBERO * float(taglio) / 255 / N_LEGNA;
        if (m.vigore[j] < 12) { m.lettiera[j] += N_ALBERO * float(m.vigore[j]) / 255; m.albero[j] = m.vigore[j] = 0; m.eta_albero[j] = 0; }
      } break;
      case Mestiere::Costruttore: if (m.opera[j] >= 0) { Edificio& e = m.opere[size_t(m.opera[j])]; const float leg = std::min(v.legna, .35f); if (leg > .1f && !e.rudere) { v.legna -= leg; m.lettiera[j] += leg * N_LEGNA; e.integro = std::min(1.f, e.integro + .17f * abile); a.fama = limita(a.fama + .3f, 0, 100); } } break;
      case Mestiere::Guaritore: for (auto id : c.gente[size_t(a.villaggio)]) { Animale* b = trova(m, id); if (b && b->morbo == 2 && q.prova(.35f * (sa(a.sapere, ERBE) ? 1.5f : .7f))) { ++b->giorni_morbo; b->salute = limita(b->salute + .06f); lega(*b, a.id, .4f); a.fama = limita(a.fama + 1, 0, 100); break; } } break;
      default: break;
    }
    // invenzione: serve pratica, curiosità e le basi giuste
    for (int t = 0; t < NTECNICHE; ++t) if (TECNICHE[t].mestiere == a.mestiere && !sa(a.sapere, t) && (TECNICHE[t].richiede & ~a.sapere) == 0) {
      if (!q.prova(.0032f * m.regole.invenzione / 100 * (.35f + 1.3f * a.t.plastico) * (1 + .12f * a.mano[int(a.mestiere)]) / TECNICHE[t].difficolta / TECNICHE[t].difficolta)) continue;
      const bool nuova = !sa(v.noto, t);
      impara(m, a, t); a.fama = limita(a.fama + 14, 0, 100);
      m.segni.push_back({a.cella, Segno::Idea});
      if (nuova) annota(m, Fatto::Tecnica, v.cella, "A " + v.nome + " qualcuno scopre: " + TECNICHE[t].nome + ".");
      break;
    }
  }
  campi(m, lavorati);

  // 2. le opere invecchiano; senza abitanti diventano ruderi
  for (size_t k = 0; k < m.opere.size(); ++k) {
    Edificio& e = m.opere[k];
    if (e.rudere == 2 || e.tipo == Opera::Campo) continue;
    if (e.rudere) { if (m.giorno - e.nato > 900 && m.opera[e.cella] == int(k)) { m.opera[e.cella] = -1; e.rudere = 2; } continue; }
    if (e.villaggio < 0) continue;
    const Villaggio& v = m.villaggi[size_t(e.villaggio)];
    if (e.tipo != Opera::Tomba && e.tipo != Opera::Menhir) e.integro -= v.finito >= 0 ? .02f : .0032f;
    if (e.integro <= 0) { e.rudere = 1; e.nato = std::int16_t(m.giorno); for (auto& q : m.nidi) if (q.arnia == int(k)) q.arnia = -1; continue; }
    ++n[size_t(e.villaggio)][size_t(e.tipo)];
    rotti[size_t(e.villaggio)] += e.integro < .85f;
  }

  // 3. vita comune
  for (size_t vi = 0; vi < m.villaggi.size(); ++vi) {
    Villaggio& v = m.villaggi[vi];
    if (v.finito >= 0) continue;
    std::vector<Animale*> g;
    for (const auto id : c.gente[vi]) if (Animale* a = trova(m, id)) if (a->villaggio == int(vi)) g.push_back(a);
    v.abitanti = int(g.size());
    if (g.empty()) {
      v.finito = std::int16_t(m.giorno); v.capo = 0;
      m.lettiera[v.cella] += v.cibo + v.legna * N_LEGNA + v.fibre * N_FIBRA; v.cibo = v.legna = v.fibre = 0;
      for (int i = 0; i < m.N; ++i) if (m.terra_di[i] == int(vi)) m.terra_di[i] = -1;
      annota(m, Fatto::Rovina, v.cella, v.nome + " è abbandonato. Restano le rovine.");
      continue;
    }
    Caso q = caso(m, Uso::Societa, vi);
    const float marcio = v.cibo * (sa(v.noto, DISPENSA) ? .003f : sa(v.noto, CERAMICA) ? .006f : .011f) + std::max(0.f, v.cibo - float(tetto_scorte(m, v, n[vi][1]))) * .08f;
    v.cibo -= marcio; m.lettiera[v.cella] += marcio;
    // guida: fama, legami e discendenza
    if (!v.capo || m.giorno % 20 == int(vi) % 20) {
      const Animale* vecchio = v.capo ? trova(m, v.capo) : nullptr;
      Animale* nuovo = nullptr; float meglio = -1;
      for (auto* a : g) { if (float(a->eta) < a->t.maturita) continue; float p = a->fama + (a->id == v.capo ? 12 : 0) + (vecchio && (a->madre == vecchio->id || a->padre == vecchio->id) ? 10 : 0); for (const auto& l : a->legame) p += l.forza; if (p > meglio) { meglio = p; nuovo = a; } }
      if (nuovo && nuovo->id != v.capo) v.capo = nuovo->id;
    }
    const Animale* capo = v.capo ? trova(m, v.capo) : nullptr;
    // maggioranza, per la spinta conformista
    int voti[NTRATTI][NVALORI] = {}; for (const auto* a : g) for (int k = 0; k < NTRATTI; ++k) ++voti[k][a->costume[k]];
    std::vector<Animale*> maestri; for (auto* a : g) if (a->mestiere == Mestiere::Maestro && a->bersaglio >= 0) maestri.push_back(a);
    for (auto* a : g) {
      a->fama += (50 - a->fama) * .012f;
      if (a->bersaglio == -2) continue;
      Caso z = caso(m, Uso::Cultura, a->id);
      for (auto& l : a->legame) l.forza *= .985f;
      if (g.size() > 1) for (int volta = 0; volta < 2; ++volta) {
        Animale* b = nullptr;
        if (capo && z.prova(m.regole.prestigio / 100 * .22f)) b = const_cast<Animale*>(capo);
        else if (z.prova(.45f)) { const Legame& l = a->legame[z.intero(NLEGAMI)]; b = l.id ? trova(m, l.id) : nullptr; if (b && b->villaggio != int(vi)) b = nullptr; }
        if (!b) b = g[size_t(z.intero(int(g.size())))];
        if (b != a) incontro(m, *a, *b, z, 1);
      }
      if (z.prova(m.regole.conformismo / 100 * .045f)) { const int k = z.intero(NTRATTI); a->costume[k] = std::uint8_t(std::max_element(voti[k], voti[k] + NVALORI) - voti[k]); }
      if (z.prova(.0016f)) { const int k = z.intero(NTRATTI); a->costume[k] = std::uint8_t(z.intero(NVALORI)); }
      if (z.prova(.0022f)) { const int k = z.intero(NPAROLE); static const int DELTA[6] = {1, -1, 8, -8, 32, -32}; a->parola[k] = std::uint8_t(a->parola[k] + DELTA[z.intero(6)]); }
      // imparare: da un maestro in servizio, o guardando un compagno
      const Animale* chi = maestri.empty() ? nullptr : maestri[size_t(z.intero(int(maestri.size())))];
      float p = chi && chi != a ? .055f : 0;
      if (!chi || chi == a) { chi = g[size_t(z.intero(int(g.size())))]; p = .012f; }
      if (chi != a && z.prova(p * (.5f + a->t.plastico) * m.regole.insegnamento / 100)) { const int t = lezione(*chi, *a, z); if (t >= 0 && z.prova(1.6f / TECNICHE[t].difficolta)) { impara(m, *a, t); if (z.prova(.3f)) m.segni.push_back({a->cella, Segno::Lezione}); } }
      if (n[vi][size_t(Opera::Archivio)] && z.prova(.02f * a->t.plastico)) { Animale libro; libro.sapere = v.archivio; const int t = lezione(libro, *a, z); if (t >= 0) impara(m, *a, t); }
      // dono a chi è vicino nel cuore e ha fame
      if (a->beni > .25f && a->costume[DONO] > 0) for (const auto& l : a->legame) if (l.forza > .6f) {
        Animale* b = trova(m, l.id);
        if (!b || b->energia > capienza(b->t) * .45f || m.scacchi(a->cella, b->cella) > 5 || !z.prova(.20f * float(a->costume[DONO]))) continue;
        const float d = std::min(a->beni * .4f, .15f); a->beni -= d; b->beni += d; a->donato += d; b->ricevuto += d;
        a->fama = limita(a->fama + 1.6f, 0, 100); lega(*b, a->id, .5f);
        m.segni.push_back({a->cella, Segno::Dono}); break;
      }
    }
    if (n[vi][size_t(Opera::Archivio)]) v.archivio |= v.noto; else v.archivio = 0;
    // festa ai due equinozi: chi ha un menhir rinsalda i legami e consuma scorte
    if (n[vi][size_t(Opera::Menhir)] && m.giorno % 60 == 0 && v.cibo > float(v.abitanti) * .2f) {
      const float f = v.cibo * .10f; v.cibo -= f; m.lettiera[v.cella] += f;
      for (auto* a : g) { a->atto = Atto::Rito; for (auto& l : a->legame) if (l.id) l.forza = std::min(5.f, l.forza + .4f); }
    }
    progetta(m, int(vi), n[vi], rotti[vi], q);

    // 4. scissione: troppa gente o fame lunga, un gruppo di parenti cerca un'altra terra
    int attivi = 0; for (const auto& w : m.villaggi) attivi += w.finito < 0;
    if (g.size() >= 9 && attivi < m.proporzione(44) && q.prova((v.carestia > 6 ? .05f : 0) + .0011f * std::max(0.f, float(g.size()) - 13))) {
      Animale* guida = nullptr; for (auto* a : g) if (a->id != v.capo && float(a->eta) > a->t.maturita && a->bersaglio != -2 && a->morbo != 2 && (!guida || a->t.fiero + .01f * a->fama > guida->t.fiero + .01f * guida->fama)) guida = a;
      if (guida) {
        int meta = -1; float meglio = .9f;
        for (int k = 0; k < 60; ++k) {
          const float r = 9 + 15 * q.uno(), ang = q.uno() * 6.2831853f;
          const int x = m.x(v.cella) + int(r * mat::cos(ang)), y = m.y(v.cella) + int(r * mat::sin(ang));
          if (!m.dentro(x, y)) continue;
          const int j = x + y * m.L;
          if (!terra(m, j) || !percorribile(m, j) || m.quota[j] > .66f || m.opera[j] >= 0 || m.terra_di[j] >= 0) continue;
          bool vicino = false; for (const auto& w : m.villaggi) if (w.finito < 0 && m.scacchi(w.cella, j) < 9) vicino = true;
          if (vicino) continue;
          float p = 0; int quanti = 0; disco(m, j, 3, [&](int z) { if (terra(m, z)) { p += m.erba[z] + .3f * m.minerale[z] + (m.albero[z] ? .25f : 0); ++quanti; } });
          p = quanti ? p / float(quanti) * 1.6f + (m.dacqua[j] < 5 ? .3f : 0) : 0;
          if (p > meglio && strada(m, v.cella, j).size() > 2) { meglio = p; meta = j; }
        }
        if (meta >= 0) {
          std::vector<Animale*> via;
          for (auto* a : g) if (a != guida && a->id != v.capo && a->bersaglio != -2) via.push_back(a);
          auto affine = [&](const Animale* a) { float p = 2 * somiglianza(*a, *guida); if (a->madre == guida->id || a->padre == guida->id || (a->madre && a->madre == guida->madre)) p += 2; for (const auto& l : a->legame) if (l.id == guida->id) p += l.forza; return p; };
          std::sort(via.begin(), via.end(), [&](const Animale* a, const Animale* b) { const float x = affine(a), y = affine(b); return x > y || (x == y && a->id < b->id); });
          via.resize(std::min(via.size(), size_t(4 + q.intero(4))));
          const float dote = v.cibo * .25f;
          const int nuovo = fonda(m, meta, v.specie, int(vi));
          Villaggio &w = m.villaggi[size_t(nuovo)], &vv = m.villaggi[vi];
          vv.cibo -= dote; w.cibo += dote; w.capo = guida->id;
          guida->villaggio = std::int16_t(nuovo); guida->bersaglio = -1;
          for (auto* a : via) { a->villaggio = std::int16_t(nuovo); a->bersaglio = -1; }
          w.abitanti = int(via.size()) + 1;
          rapporto(m, nuovo, int(vi)).fiducia = vv.carestia > 6 ? .05f : .45f;
          c.gente.resize(m.villaggi.size()); n.resize(m.villaggi.size()); n.back().fill(0); rotti.resize(m.villaggi.size(), 0);
        }
      }
    }
  }

  // 5. arrivi, partenze e nuovi villaggi
  for (auto& a : m.animali) {
    if (!m.specie[size_t(a.specie)].civile || float(a.eta) < a.t.maturita * .8f || a.bersaglio == -2) continue;
    Caso q = caso(m, Uso::Fondazione, a.id);
    if (a.villaggio >= 0) {
      const Villaggio& v = m.villaggi[size_t(a.villaggio)];
      const bool scontento = a.energia < capienza(a.t) * .25f && v.cibo < .2f * float(v.abitanti);
      if (!q.prova(scontento ? .10f : .0016f)) continue;
      // cerca un villaggio che lo accolga: conta l'ospitalità e quanto gli somiglia
      int meta = -1; float meglio = .55f;
      for (size_t j = 0; j < m.villaggi.size(); ++j) {
        const Villaggio& w = m.villaggi[j];
        if (int(j) == a.villaggio || w.finito >= 0 || w.specie != a.specie || m.distanza(w.cella, a.cella) > 24) continue;
        const Animale* capo = w.capo ? trova(m, w.capo) : nullptr;
        const float p = w.ospitale + .7f * (capo ? somiglianza(a, *capo) : .3f) + .5f * w.benessere - .02f * m.distanza(w.cella, a.cella) + .3f * q.uno() - .4f;
        if (p > meglio) { meglio = p; meta = int(j); }
      }
      if (meta >= 0) { lascia_villaggio(m, a); a.villaggio = std::int16_t(meta); for (auto& l : a.legame) l.forza *= .5f; }
      else if (scontento && q.prova(.3f)) lascia_villaggio(m, a);
      continue;
    }
    int presso = -1, d = 99;
    for (size_t j = 0; j < m.villaggi.size(); ++j) if (m.villaggi[j].finito < 0) { const int s = m.scacchi(m.villaggi[j].cella, a.cella); if (s < d) { d = s; presso = int(j); } }
    if (presso >= 0 && d <= 5) {
      const Villaggio& v = m.villaggi[size_t(presso)];
      if (v.specie == a.specie && q.prova((.04f + .16f * v.ospitale) * (.4f + a.t.gregario))) a.villaggio = std::int16_t(presso);
    } else if (d > 9 && m.quota[a.cella] < .66f && terra(m, a.cella) && m.opera[a.cella] < 0 && q.prova(.018f * a.t.gregario * (.4f + a.t.plastico))) {
      int soci = 0, attivi = 0;
      for (const auto& w : m.villaggi) attivi += w.finito < 0;
      for (const auto& b : m.animali) soci += b.specie == a.specie && b.villaggio < 0 && m.scacchi(b.cella, a.cella) <= 3;
      if (soci >= 4 && attivi < m.proporzione(44)) {
        const int cella = a.cella, sp = a.specie;
        const int v = fonda(m, cella, sp, -1);
        for (auto& b : m.animali) if (b.specie == sp && b.villaggio < 0 && m.scacchi(b.cella, cella) <= 3) b.villaggio = std::int16_t(v);
      }
    }
  }
  c = censo(m);
  commercio(m, c);
  razzie(m, c);

  // 6. fiducia fra villaggi e terre rivendicate
  if (m.giorno % 5 == 0) {
    std::vector<const Animale*> voce(m.villaggi.size(), nullptr);
    for (size_t i = 0; i < m.villaggi.size(); ++i) if (m.villaggi[i].finito < 0) { voce[i] = trova(m, m.villaggi[i].capo); if (!voce[i] && !c.gente[i].empty()) voce[i] = trova(m, c.gente[i][0]); }
    for (size_t i = 0; i < m.villaggi.size(); ++i) for (size_t j = 0; j < i; ++j) {
      const Villaggio &a = m.villaggi[i], &b = m.villaggi[j];
      if (a.finito >= 0 || b.finito >= 0) continue;
      Rapporto& r = rapporto(m, int(i), int(j));
      const float d = m.distanza(a.cella, b.cella);
      r.fiducia *= .985f;
      if (d < 26 && voce[i] && voce[j]) r.fiducia = limita(r.fiducia + .018f * (somiglianza(*voce[i], *voce[j]) - .34f) - .012f * (distanza_lingua(*voce[i], *voce[j]) - .4f) - (d < 11 ? .012f * (a.onore + b.onore) * .5f : 0), -1, 1);
      if (!r.patto && r.fiducia > .55f) { r.patto = 1; annota(m, Fatto::Patto, a.cella, a.nome + " e " + b.nome + " stringono un patto."); }
      else if (r.patto && r.fiducia < .15f) { r.patto = 0; annota(m, Fatto::Patto, a.cella, "Si scioglie il patto fra " + a.nome + " e " + b.nome + "."); }
    }
    m.terra_di.riempi(-1);
    std::vector<float> vicina(size_t(m.N), 1e9f);
    for (size_t vi = 0; vi < m.villaggi.size(); ++vi) {
      const Villaggio& v = m.villaggi[vi];
      if (v.finito >= 0) continue;
      const float r = 2.6f + .75f * std::sqrt(float(v.abitanti));
      disco(m, v.cella, int(r) + 1, [&](int j) { const float d = m.distanza(j, v.cella); if (d <= r && terra(m, j) && d / r < vicina[size_t(j)]) { vicina[size_t(j)] = d / r; m.terra_di[j] = std::int16_t(vi); } });
    }
  }
}

}  // namespace eco
