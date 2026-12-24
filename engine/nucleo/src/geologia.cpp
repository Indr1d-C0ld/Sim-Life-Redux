// La terra sotto i piedi: placche, vulcani, ciclo del clima, livello del mare, strati, resti e fossili.
// Con le leggi «Deriva» e «Ciclo del clima» a zero nulla di ciò che sta qui cambia la vita in superficie: si scrive soltanto un archivio.
#include <map>
#include <set>

#include "interno.hpp"

namespace eco {

const char* const NOME_ROCCIA[int(Roccia::N)] = {"arenaria", "limo", "argilla", "torba", "calcare", "cenere"};
const Epoca EPOCHE[4] = {{"mite", 0, 0, 0}, {"glaciale", -7, -.075f, 1}, {"disgelo", .5f, .008f, .25f}, {"calda", 3.5f, .042f, 0}};

std::string nome_terra(std::uint32_t seme, int t) {
  static const char* const A_[12] = {"Ar", "Bel", "Cor", "Dun", "El", "Far", "Gal", "Ist", "Lor", "Mar", "Nev", "Or"};
  static const char* const B_[8] = {"da", "nia", "via", "ria", "mia", "dola", "sia", "tea"};
  if (t <= 0) return "mare"; const std::uint32_t k = std::uint32_t(t) + seme * 7; return std::string(A_[k % 12]) + B_[(k / 12 + k * 5) % 8];
}

// ---------------------------------------------------------------- terre emerse
void riconosci_terre(Mondo& m) {
  const int MINIMA = m.proporzione(40);          // più piccola è uno scoglio
  auto suolo = [&](int i) { return m.quota[i] < RUPE && (terra(m, i) || guado(m, i)); };
  std::vector<int> zona(size_t(m.N), -1); std::vector<std::vector<int>> zone;
  for (int i = 0; i < m.N; ++i) {
    if (zona[size_t(i)] >= 0 || !suolo(i)) continue;
    std::vector<int> p{i}; zona[size_t(i)] = int(zone.size());
    for (size_t k = 0; k < p.size(); ++k) vicini(m, p[k], [&](int j) { if (zona[size_t(j)] < 0 && suolo(j)) { zona[size_t(j)] = int(zone.size()); p.push_back(j); } });
    zone.push_back(std::move(p));
  }
  std::vector<int> ord; for (size_t k = 0; k < zone.size(); ++k) if (int(zone[k].size()) >= MINIMA) ord.push_back(int(k));
  std::stable_sort(ord.begin(), ord.end(), [&](int a, int b) { return zone[size_t(a)].size() > zone[size_t(b)].size(); });
  const Campo<std::uint8_t> prima = m.massa; bool nuovo = true; for (int i = 0; i < m.N && nuovo; ++i) nuovo = !prima[i];
  std::set<int> presi; int libero = 0; for (int i = 0; i < m.N; ++i) libero = std::max(libero, int(prima[i]));
  std::vector<int> nome(zone.size(), 0); std::map<int, std::vector<int>> eredi;          // vecchia terra → zone che ne portano un pezzo
  for (const int k : ord) {
    std::map<int, int> voti; for (const int i : zone[size_t(k)]) if (prima[i]) ++voti[prima[i]];
    int meglio = 0, q = 0; for (const auto& [t, n] : voti) { if (n >= MINIMA) eredi[t].push_back(k); if (n > q && !presi.count(t)) { q = n; meglio = t; } }
    if (!meglio) { do libero = libero % 250 + 1; while (presi.count(libero)); meglio = libero; }
    presi.insert(meglio); nome[size_t(k)] = meglio;
    if (nuovo) continue;
    std::vector<int> unite; for (const auto& [t, n] : voti) if (n >= MINIMA) unite.push_back(t);
    for (size_t u = 1; u < unite.size(); ++u) {        // dove si toccano: la cella nuova che ha vicino tutt'e due
      int dove = -1; for (const int i : zone[size_t(k)]) { if (prima[i]) continue; bool x = false, y = false; disco(m, i, 2, [&](int j) { x |= prima[j] == unite[0]; y |= prima[j] == unite[u]; }); if (x && y) { dove = i; break; } }
      if (dove < 0) for (const int i : zone[size_t(k)]) { bool y = false; if (prima[i] == unite[0]) vicini(m, i, [&](int j) { y |= prima[j] == unite[u]; }); if (y) { dove = i; break; } }
      m.passaggi.push_back({Passaggio::Ponte, std::uint8_t(unite[0]), std::uint8_t(unite[u]), 0, Cella(dove), -1, m.giorno});
      annota(m, Fatto::Terra, dove, "Un passaggio unisce " + nome_terra(m.seme, unite[0]) + " e " + nome_terra(m.seme, unite[u]) + ".");
    }
  }
  if (!nuovo) for (const auto& [t, z] : eredi) if (z.size() > 1) for (size_t k = 1; k < z.size(); ++k) {
    m.passaggi.push_back({Passaggio::Distacco, std::uint8_t(nome[size_t(z[0])]), std::uint8_t(nome[size_t(z[k])]), 0, Cella(zone[size_t(z[k])][0]), -1, m.giorno});
    annota(m, Fatto::Terra, zone[size_t(z[k])][zone[size_t(z[k])].size() / 2], nome_terra(m.seme, nome[size_t(z[k])]) + " si stacca da " + nome_terra(m.seme, nome[size_t(z[0])]) + ".");
  }
  for (int i = 0; i < m.N; ++i) m.massa[i] = std::uint8_t(zona[size_t(i)] >= 0 ? nome[size_t(zona[size_t(i)])] : 0);
  if (m.passaggi.size() > 400) m.passaggi.erase(m.passaggi.begin(), m.passaggi.begin() + 100);
}

// ---------------------------------------------------------------- placche
namespace {
void assegna_placche(Mondo& m) {
  for (int i = 0; i < m.N; ++i) {
    // il confine ondeggia: due seni lunghi bastano a togliere le rette
    const float x = float(m.x(i)) + 5 * mat::sin(float(m.y(i)) * .17f + float(m.seme % 13)) + 2.5f * mat::sin(float(m.y(i)) * .41f), y = float(m.y(i)) + 4 * mat::sin(float(m.x(i)) * .13f + float(m.seme % 7)) + 2 * mat::sin(float(m.x(i)) * .37f);
    float meglio = 1e9f; int k = 0; for (size_t q = 0; q < m.placche.size(); ++q) { const float d = mat::hypot(x - m.placche[q].x, y - m.placche[q].y); if (d < meglio) { meglio = d; k = int(q); } }
    m.placca[i] = std::uint8_t(k);
  }
}
// Quanto due placche si vengono incontro nella cella: positivo si stringono, negativo si allontanano, zero lontano dal margine.
float stretta(const Mondo& m, int i, float* lontano = nullptr) {
  int j = -1; float d = 99; const int mia = m.placca[i];
  disco(m, i, 5, [&](int q) { if (m.placca[q] != mia) if (const float e = m.distanza(i, q); e < d) { d = e; j = q; } });
  if (lontano) *lontano = d;
  if (j < 0) return 0;
  const Placca &a = m.placche[size_t(mia)], &b = m.placche[m.placca[j]]; const float nx = float(m.x(j) - m.x(i)) / d, ny = float(m.y(j) - m.y(i)) / d;
  return (a.vx - b.vx) * nx + (a.vy - b.vy) * ny;
}
// Il mare è ciò che sta sotto il suo livello ed è collegato al bordo della regione. Restituisce quante celle hanno cambiato stato.
int livella(Mondo& m) {
  std::vector<std::uint8_t> sotto(size_t(m.N), 0); std::vector<int> p;
  for (int i = 0; i < m.N; ++i) if ((m.x(i) == 0 || m.y(i) == 0 || m.x(i) == m.L - 1 || m.y(i) == m.A - 1) && m.quota[i] < m.geo.mare) { sotto[size_t(i)] = 1; p.push_back(i); }
  for (size_t k = 0; k < p.size(); ++k) vicini(m, p[k], [&](int j) { if (!sotto[size_t(j)] && m.quota[j] < m.geo.mare) { sotto[size_t(j)] = 1; p.push_back(j); } });
  const Campo<Acqua> prima = m.acqua;
  for (int i = 0; i < m.N; ++i) m.acqua[i] = sotto[size_t(i)] ? Acqua::Mare : Acqua::Terra;       // laghi e fiumi si ricalcolano dalle quote
  deriva_acque(m);
  int cambi = 0;
  for (int i = 0; i < m.N; ++i) {
    const bool era = prima[i] == Acqua::Terra, ora = m.acqua[i] == Acqua::Terra; if (era == ora) continue;
    ++cambi;
    if (era) { const Acqua nuova = m.acqua[i]; m.acqua[i] = Acqua::Terra; sommerge(m, i, nuova); }
    else { m.umido[i] = m.fresco[i] = .7f; m.minerale[i] += .3f; m.aggiunti += .3; m.usura[i] = 0; }                                        // il fondale emerso porta un poco di sali
  }
  return cambi;
}
void posa(Colonna& c, int giorno, Roccia tipo, int umido, int spesso) {
  if (spesso <= 0) return;
  Strato* s = c.n ? &c.s[c.n - 1] : nullptr;
  if (s && s->tipo == tipo && giorno - s->dal < GIORNI_ANNO / 2 && tipo != Roccia::Cenere) { s->al = giorno; s->spesso = std::uint16_t(std::min(65000, s->spesso + spesso)); s->umido = std::uint8_t((s->umido * 3 + umido) / 4); return; }
  if (c.n == NSTRATI) {                          // colonna piena: i due strati vicini più sottili diventano uno, mai le ceneri
    int k = 0; std::int64_t meno = std::int64_t(1) << 40; for (int q = 0; q + 6 < c.n; ++q) { const std::int64_t t = std::int64_t(c.s[q].spesso) + c.s[q + 1].spesso + (c.s[q].tipo == Roccia::Cenere || c.s[q + 1].tipo == Roccia::Cenere ? std::int64_t(1) << 30 : 0) + q * 4; if (t < meno) { meno = t; k = q; } }
    Strato &a = c.s[k], &b = c.s[k + 1]; if (b.spesso > a.spesso) a.tipo = b.tipo; a.al = b.al; a.spesso = std::uint16_t(std::min(65000, a.spesso + b.spesso)); a.umido = std::uint8_t((a.umido + b.umido) / 2);
    for (int q = k + 1; q + 1 < c.n; ++q) c.s[q] = c.s[q + 1];
    --c.n;
  }
  c.s[c.n++] = {giorno, giorno, tipo, std::uint8_t(umido), std::uint16_t(std::min(65000, spesso))};
}
}  // namespace

void prepara_terra(Mondo& m) {
  m.colonne.assign(size_t(m.NSETTORI), Colonna{}); m.placche.clear();
  Caso c{mescola(m.seme * 6364136223846793005ull + 77)};
  const int quante = 5; const int gx = 3; const float k0 = float(m.L) / 160;
  for (int k = 0; k < quante; ++k) {
    const float a = c.uno() * 6.2831853f, v = .5f + 1.1f * c.uno();
    const float x = k < gx ? (float(k) + .5f) / gx * m.L : (float(k - gx) + .5f) / float(quante - gx) * m.L, y = k < gx ? m.A * .24f : m.A * .76f;
    m.placche.push_back({x + (c.uno() - .5f) * 26 * k0, y + (c.uno() - .5f) * 18 * k0, v * mat::cos(a), v * mat::sin(a)});
  }
  if (m.scenario == "deriva") m.placche = {{45 * k0, 45 * k0, 1.5f, .15f}, {115 * k0, 45 * k0, -1.5f, -.15f}, {80 * k0, 2 * k0, 0, -.6f}, {80 * k0, 88 * k0, 0, .6f}};
  assegna_placche(m);
  for (int s = 0; s < m.NSETTORI; ++s) { const int i = m.centro_settore(s); posa(m.colonne[size_t(s)], 0, m.quota[i] > .6f ? Roccia::Sabbia : !terra(m, i) ? Roccia::Calcare : Roccia::Limo, 128, 400); }      // il basamento
  m.massa.riempi(0); riconosci_terre(m);
}

// ---------------------------------------------------------------- vulcani
void bocca(Mondo& m, int cella, float forza) {
  Caso c = caso(m, Uso::Geologia, 900 + std::uint64_t(cella));
  const float R = 6 + 12 * forza;
  for (int i = 0; i < m.N; ++i) {
    const float d = m.distanza(i, cella); if (d > R) continue;
    m.quota[i] = limita(m.quota[i] + .20f * forza * mat::exp(-d * d / (6 + 16 * forza)) - (d < 1.2f ? .05f : 0), 0, .97f);
    if (!terra(m, i)) continue;
    if (d < 1.5f + 3 * forza * c.uno()) m.fuoco[i] = 3;
    const float q = limita(1 - d / R); m.cenere[i] = std::uint8_t(std::max<int>(m.cenere[i], int(q * 46 * (.6f + .6f * c.uno())))); m.minerale[i] += .22f * q; m.aggiunti += double(.22f * q);
  }
  for (auto& a : m.animali) if (const float d = m.distanza(a.cella, cella); d < 2.5f || (d < R * .5f && c.prova(.22f))) muore(m, a, 4);
  for (auto& e : m.opere) if (m.distanza(e.cella, cella) < 3) e.integro = -.1f;
  m.geo.eruzioni++; m.geo.ultima = m.giorno;
}
// La cenere cade lo stesso giorno su molti settori: è la linea che permette di datarli insieme.
void cade_cenere(Mondo& m, int cella, float raggio) {
  if (m.colonne.empty() || m.in_prova) return;
  for (int s = 0; s < m.NSETTORI; ++s) {
    const int i = m.centro_settore(s); const float d = m.distanza(i, cella); if (d > raggio + 7) continue;
    posa(m.colonne[size_t(s)], m.giorno, Roccia::Cenere, 60, int(20 + 160 * limita(1 - d / (raggio + 7))));
  }
}

void giorno_terra(Mondo& m) {
  Geologia& g = m.geo; const float ciclo = m.regole.ciclo / 100, deriva = m.regole.deriva / 100;
  const Epoca& e = EPOCHE[epoca(m)];
  if (ciclo > 0 || g.calore != 0 || g.gelo != 0) {
    g.calore += (e.calore * ciclo - g.calore) * .022f; g.gelo += (e.gelo * std::min(1.f, ciclo) - g.gelo) * .022f;
    if (ciclo <= 0 && std::fabs(g.calore) < .02f && g.gelo < .01f) g.calore = g.gelo = 0;
    if (ciclo > 0 && m.giorno % GIORNI_EPOCA == 0) annota(m, Fatto::Clima, -1, std::string("Comincia una fase ") + e.nome + " del clima.");
  }
  if (m.giorno % 10) return;
  const float meta = .235f + e.mare * ciclo; bool mosso = false;
  if (std::fabs(meta - g.mare) > .0005f) { g.mare += limita((meta - g.mare) * .22f, -.012f, .012f); if (std::fabs(meta - g.mare) < .001f) g.mare = meta; mosso = true; }
  if (deriva > 0) {
    for (auto& p : m.placche) {
      p.x += p.vx * deriva * 10 / GIORNI_ANNO; p.y += p.vy * deriva * 10 / GIORNI_ANNO;
      if (p.x < 0 || p.x > m.L) { p.vx = -p.vx; p.x = limita(p.x, 0, m.L); }
      if (p.y < 0 || p.y > m.A) { p.vy = -p.vy; p.y = limita(p.y, 0, m.A); }
    }
    if (m.giorno % 60 == 0) assegna_placche(m);
    std::vector<int> margine; float forte = 0;
    for (int i = 0; i < m.N; ++i) {
      float d; const float s = stretta(m, i, &d);
      if (s != 0) {
        const float delta = s * (s > 0 ? .0052f : .0034f) * deriva * mat::exp(-d * d / 9);
        m.quota[i] = limita(m.quota[i] + delta, .02f, .965f);
        if (d < 1.6f && std::fabs(s) > .5f) { margine.push_back(i); forte = std::max(forte, std::fabs(s)); }
      }
      if (m.quota[i] > .5f) m.quota[i] -= .00035f * (m.quota[i] - .5f) * 10 * deriva;                      // ciò che si alza si consuma
    }
    ++g.moti; mosso = true;
    Caso c = caso(m, Uso::Geologia, 1);
    if (!margine.empty() && c.prova(limita(.045f * deriva * forte, 0, .4f))) {
      const int dove = margine[size_t(c.intero(int(margine.size())))]; const float forza = .25f + .5f * c.uno();
      bocca(m, dove, forza); cade_cenere(m, dove, 6 + 12 * forza); sgombera(m);
      annota(m, Fatto::Terra, dove, "Al margine fra due placche si apre un vulcano. La cenere copre la terra intorno.");
    }
  }
  if (mosso) { livella(m); riconosci_terre(m); }
}

// ---------------------------------------------------------------- strati, resti, fossili
void lascia_resti(Mondo& m, const Animale& a, int causa) {
  if (m.in_prova) return;
  if (m.ultimi.size() <= size_t(a.specie)) m.ultimi.resize(size_t(a.specie) + 1);
  m.ultimi[size_t(a.specie)] = {a.id, m.giorno, a.specie, a.cella, a.eta, a.femmina, std::uint8_t(a.villaggio >= 0), a.g};
  Caso c = caso(m, Uso::Fossili, a.id);
  const bool rara = m.specie[size_t(a.specie)].viva < 12;           // degli ultimi di un ramo si cerca di più
  if (!terra(m, a.cella) || !c.prova((rara ? .30f : .07f) * (causa == 2 ? .5f : 1))) return;
  Resto r; r.id = a.id; r.morto = m.giorno; r.cella = a.cella; r.specie = a.specie; r.eta = a.eta; r.causa = std::uint8_t(causa); r.femmina = a.femmina; r.civile = a.villaggio >= 0; r.sviluppo = std::uint8_t(limita(a.sviluppo) * 255);
  r.qualita = std::uint8_t(255 * (causa == 2 ? .55f + .25f * c.uno() : .75f + .25f * c.uno())); r.g = a.g; m.resti.push_back(r);
}

float profondita(const Mondo& m, const Resto& r) {
  if (r.sepolto < 0 || m.colonne.empty()) return 0;
  const Colonna& c = m.colonne[size_t(m.settore(r.cella))]; float q = 0; for (int k = c.n; k-- > 0 && c.s[k].al > r.sepolto;) q += float(c.s[k].spesso) / 100; return q;
}

int strato_di(const Mondo& m, const Resto& r) {
  if (r.sepolto < 0 || m.colonne.empty()) return -1;
  const Colonna& c = m.colonne[size_t(m.settore(r.cella))]; int q = -1; for (int k = 0; k < c.n; ++k) if (c.s[k].dal <= r.sepolto) q = k; return q;
}

void giorno_strati(Mondo& m) {
  if (m.in_prova || m.colonne.empty()) return;
  if (m.giorno % 10) return;
  std::vector<std::uint8_t> posato(size_t(m.NSETTORI), 0), tolto(size_t(m.NSETTORI), 0); std::vector<int> fino(size_t(m.NSETTORI), 0);
  for (int s = 0; s < m.NSETTORI; ++s) {
    Colonna& c = m.colonne[size_t(s)]; Caso k = caso(m, Uso::Strati, std::uint64_t(s));
    float u = 0, q = 0, mn = 1, mx = 0; int mare = 0, dolce = 0, neve = 0; const int x0 = (s % m.SL) * LATO, y0 = (s / m.SL) * LATO, x1 = std::min(m.L, x0 + LATO), y1 = std::min(m.A, y0 + LATO), celle = (x1 - x0) * (y1 - y0);
    for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) { const int i = x + y * m.L; u += m.umido[i]; q += m.quota[i]; mn = std::min(mn, m.quota[i]); mx = std::max(mx, m.quota[i]); mare += m.acqua[i] == Acqua::Mare; dolce += m.acqua[i] == Acqua::Lago || m.acqua[i] == Acqua::Fiume; neve += m.neve[i] > .35f; }
    u /= float(celle); q /= float(celle); const bool sommerso = mare * 2 > celle, bagnato = dolce * 100 > 12 * celle; const float pendio = mx - mn;
    // l'erosione lavora sui rilievi e dove il suolo è nudo e secco
    if (c.n > 1 && !mare && k.prova(limita((.03f + .55f * std::max(0.f, q - .48f) + .22f * pendio) * m.regole.erosione / 100, 0, .8f))) {
      Strato& t = c.s[c.n - 1]; const int via = int(30 + 220 * k.uno() * (.4f + pendio) * m.regole.erosione / 100);
      if (via >= t.spesso) { --c.n; tolto[size_t(s)] = true; fino[size_t(s)] = c.s[c.n - 1].al; } else t.spesso = std::uint16_t(t.spesso - via);
      continue;
    }
    const float viene = (sommerso ? 26.f : bagnato ? 34.f : 9 + 20 * limita(.55f - q) + 16 * u) * (.6f + .8f * k.uno()) * m.regole.deposito / 100 * (1 - .5f * float(neve) / float(celle));
    const Roccia tipo = sommerso ? (m.clima.temperatura > 12 ? Roccia::Calcare : Roccia::Argilla) : u > .66f && q < .5f ? Roccia::Torba : bagnato || u > .5f ? Roccia::Argilla : u > .32f ? Roccia::Limo : Roccia::Sabbia;
    if (viene >= 1) { posa(c, m.giorno, tipo, int(u * 255), int(viene)); posato[size_t(s)] = true; }
  }
  for (auto& r : m.resti) {
    const size_t s = size_t(m.settore(r.cella)); Caso k = caso(m, Uso::Fossili, 1000000ull + r.id); const Colonna& c = m.colonne[s]; const Strato& t = c.s[c.n - 1];
    if (r.stato == 0) {
      const int e = m.giorno - r.morto; const bool cenere = t.tipo == Roccia::Cenere && t.dal >= r.morto;
      float p = (cenere ? .9f : posato[s] ? .30f + (t.tipo == Roccia::Torba || t.tipo == Roccia::Argilla ? .16f : 0) : .03f) * mat::exp(-float(e) / 34) * (r.causa == 2 ? .5f : 1) * (r.civile ? 1.6f : 1);     // i villaggi seppelliscono
      if (k.prova(limita(p))) { r.stato = 1; r.sepolto = cenere ? t.dal : m.giorno; r.qualita = std::uint8_t(limita(float(r.qualita) / 255 - (cenere ? 0 : float(e) * .006f), .08f, 1) * 255); }
      else if (e > 70) r.stato = 9;
    } else {
      if (tolto[s] && r.sepolto > fino[s]) { r.stato = 9; if (r.fossile >= 0) { --m.oggi.fossili; } continue; }
      if (r.stato == 1 && m.giorno - r.sepolto >= 30 && t.dal > r.sepolto) { r.stato = 2; r.fossile = m.giorno; if (std::none_of(m.resti.begin(), m.resti.end(), [&](const Resto& q) { return &q != &r && q.stato == 2 && q.specie == r.specie; })) annota(m, Fatto::Terra, r.cella, "Primo fossile di " + m.specie[size_t(r.specie)].latino + ", sotto " + std::to_string(int(profondita(m, r) + .5f)) + " cm di sedimento."); }
    }
  }
  std::erase_if(m.resti, [](const Resto& r) { return r.stato == 9; });
  // la collezione ha un limite: esce il peggiore della specie più rappresentata, mai il più antico
  while (m.resti.size() > size_t(std::max(420, m.proporzione(420)))) {
    std::map<int, int> n; for (const auto& r : m.resti) if (r.stato) ++n[r.specie];
    int sp = -1, q = 0; for (const auto& [a, b] : n) if (b > q) { q = b; sp = a; }
    size_t via = m.resti.size() - 1; int basso = 999, primo = 1 << 30; for (const auto& r : m.resti) if (r.stato && r.specie == sp) primo = std::min(primo, int(r.sepolto));
    for (size_t k = 0; k < m.resti.size(); ++k) { const auto& r = m.resti[k]; if (r.stato && r.specie == sp && r.sepolto != primo && r.qualita < basso) { basso = r.qualita; via = k; } }
    m.resti.erase(m.resti.begin() + std::ptrdiff_t(via));
  }
}
}  // namespace eco
