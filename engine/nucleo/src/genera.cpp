// Nascita di un mondo: rilievi, acque, coperture vegetali, popolazioni iniziali e scenari.
#include <queue>

#include "eco/mondo.hpp"

namespace eco {

const Formato FORMATI[NFORMATI] = {
  {"piccola", "Piccola", "80 × 45 celle, un quarto della media. Popolazioni piccole: il caso pesa di più e le estinzioni sono frequenti.", 80, 45},
  {"media", "Media", "160 × 90 celle. È la misura su cui il modello è stato tarato e provato.", 160, 90},
  {"grande", "Grande", "240 × 135 celle, poco più del doppio della media. C'è posto per popolazioni che non si incontrano.", 240, 135},
  {"vasta", "Vasta", "320 × 180 celle, quattro volte la media. Regioni con una storia propria; i giorni si calcolano più lentamente.", 320, 180},
};
int formato_di(const Griglia& g) { for (int k = 0; k < NFORMATI; ++k) if (FORMATI[k].L == g.L && FORMATI[k].A == g.A) return k; return -1; }
Griglia griglia_di(size_t celle) { for (const auto& f : FORMATI) if (size_t(f.L * f.A) == celle) return Griglia(f.L, f.A); return Griglia(); }
Mondo::Mondo(const Griglia& g) : Griglia(g), quota(N), umido(N), erba(N), minerale(N), lettiera(N), humus(N), neve(N), carogna(N), fresco(N), acqua(N), valle(N), flusso(N), albero(N), vigore(N), dacqua(N), cenere(N), fuoco(N), muro(N), usura(N), arvicole(N), frutti(N), diga(N), eta_albero(N), terra_di(N), opera(N), fiore(N), seme_fiore(N), placca(N), massa(N) {}

const int DX[9] = {0, -1, 0, 1, -1, 1, -1, 0, 1}, DY[9] = {0, -1, -1, -1, 0, 0, 1, 1, 1};
const char* const NOME_STAGIONE[4] = {"Primavera", "Estate", "Autunno", "Inverno"};

const std::vector<Scenario> SCENARI = {
  {"riserva", "La riserva", "Che cosa tiene insieme una comunità?",
   "Monti, foreste, un fiume e il mare. Lepri, caprioli, cinghiali, volpi, lupi e castori. Le lepri possono fondare villaggi: osserva che cosa ne fanno."},
  {"arcipelago", "Arcipelago", "Quanto conta la distanza?",
   "Isole popolate da pochi fondatori. Deriva genetica, effetto del fondatore, lingue che si allontanano e tecniche che si perdono nelle comunità piccole."},
  {"valli", "Due valli", "Una barriera basta a fare due specie?",
   "Una cresta divide due popolazioni nate dallo stesso ceppo. Quando apri un passo con «Abbassa» possono incontrarsi di nuovo."},
  {"comuni", "I beni comuni", "Chi si prende cura del pascolo di tutti?",
   "Sei villaggi intorno a una sola prateria chiusa. Il costume della Misura decide se l'erba dura. Prova a imporlo, a toglierlo, a lasciarlo evolvere."},
  {"babele", "Babele", "Che cosa accade quando le lingue si incontrano?",
   "Tre popoli cresciuti separati, con parole e costumi propri. I muri fra loro si possono abbattere con «Muro»."},
  {"pestilenza", "La pestilenza", "Quando si spegne un'epidemia?",
   "Villaggi fitti e collegati da strade. Al trentesimo giorno arriva un morbo nuovo. Isola, attendi o lascia commerciare."},
  {"lupo", "L'ultimo lupo", "Che cosa fa un predatore a un bosco?",
   "Molti caprioli e due soli lupi. I germogli brucati non diventano alberi: rimetti in moto la cascata trofica."},
  {"cenere", "Dopo la cenere", "Chi arriva per primo?",
   "Un'eruzione ha coperto il centro della regione. Osserva la successione dai bordi verso il cratere."},
  {"vuota", "Terra vuota", "Da dove cominceresti tu?",
   "Suolo nudo, acqua e semi portati dal vento. Nessun animale: il mondo aspetta le tue scelte."},
  {"deriva", "Due zolle", "Che cosa resta di una terra che si muove?",
   "Due placche si stringono al centro della regione. Nascono una catena e i suoi vulcani; la cenere data gli strati e conserva chi ci finisce sotto."},
  {"climi", "Quattro climi", "Dove si aspetta la fine del freddo?",
   "Fasi miti, glaciali e calde si alternano ogni due anni. Il mare scende e torna. Confronta i rilievi e cerca i rifugi, dove una specie non è mai mancata."},
  {"ponte", "Il ponte di terra", "Che cosa accade quando il mare si apre?",
   "Uno stretto basso divide due terre. Quando i ghiacci abbassano il mare il fondale emerge e popolazioni separate si ritrovano, finché l'acqua non torna."},
  {"inganno", "Al lupo!", "Quanto dura la fiducia in chi mente?",
   "Branchi selvatici, molti lupi, nessun villaggio. Chi trova cibo può gridare al pericolo per restare solo. Segui chi viene creduto e chi non più."},
  {"giardino", "Il giardino", "Da dove viene una forma nuova?",
   "Tre razze di fiori a strisce, molti bombi, pochi erbivori. Ogni pianta ha una madre e un donatore di polline: l'erbario tiene il conto."},
};

namespace {
float reticolo(std::uint32_t s, int x, int y) { return float(mescola((std::uint64_t(s) << 32) ^ (std::uint64_t(std::uint32_t(x)) * 0x9E3779B1u) ^ (std::uint64_t(std::uint32_t(y)) * 0x85EBCA6B0ull)) >> 40) / 16777216.0f; }
float rumore(std::uint32_t s, float x, float y) {
  const int X = int(std::floor(x)), Y = int(std::floor(y));
  float u = x - float(X), v = y - float(Y);
  u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
  const float a = reticolo(s, X, Y), b = reticolo(s, X + 1, Y), c = reticolo(s, X, Y + 1), d = reticolo(s, X + 1, Y + 1);
  return (a + (b - a) * u) * (1 - v) + (c + (d - c) * u) * v;
}
float strati(std::uint32_t s, float x, float y, int n) {
  float q = 0, amp = .5f, tot = 0;
  for (int k = 0; k < n; ++k) { q += amp * rumore(s + std::uint32_t(k) * 101, x, y); tot += amp; amp *= .5f; x *= 2.03f; y *= 2.03f; }
  return q / tot;
}

float altezza(const Griglia& m, const std::string& sc, std::uint32_t s, int x, int y) {      // in frazioni della regione: lo stesso seme disegna la stessa terra a ogni misura
  const float u = (float(x) + .5f) / m.L, v = (float(y) + .5f) / m.A, r = float(m.L) / m.A;
  const float n = strati(s, u * 7 * r, v * 7, 5), g = strati(s + 77, u * 2.6f * r, v * 2.6f, 3);
  const float cresta = 1 - std::abs(2 * strati(s + 33, u * 4 * r, v * 4, 4) - 1);     // rilievi a crinale
  const float bordo = std::min({u, 1 - u, v / r * 1.6f, (1 - v) / r * 1.6f});
  if (sc == "arcipelago") {
    float isola = -1;
    Caso c{mescola(s * 977ull + 5)};
    for (int k = 0; k < 8; ++k) {
      const float a = (float(k % 4) + .5f + (c.uno() - .5f) * .28f) / 4, b = (float(k / 4) + .5f + (c.uno() - .5f) * .24f) / 2, raggio = .066f + .026f * c.uno();
      const float d = std::hypot(u - a, (v - b) / r) / raggio;
      isola = std::max(isola, 1.25f - d);
    }
    return .30f + .40f * limita(isola, -.5f, 1) + .28f * (n - .5f) + .22f * limita(isola) * cresta * g;
  }
  float h = .30f + .34f * (g - .25f) + .26f * (n - .5f);
  if (sc == "valli") {
    const float dorso = std::exp(-std::pow((u - .5f - .05f * std::sin(v * 7 + float(s % 7))) * 15, 2.f));
    return .36f + .22f * (n - .5f) + .75f * dorso * (.92f + .3f * n) + .1f * (g - .5f) + .5f * limita(.06f - bordo, 0, .06f) * 6 - .12f * std::exp(-std::pow((v - .5f) * 5, 2.f)) * (1 - dorso);
  }
  if (sc == "babele") {
    const float a = std::abs(u - .335f - .03f * std::sin(v * 9)), b = std::abs(u - .665f - .03f * std::sin(v * 8 + 2));
    return .38f + .24f * (n - .5f) + .1f * (g - .5f) + .5f * std::exp(-std::pow(std::min(a, b) * 32, 2.f)) + 1.6f * limita(.05f - bordo, 0, .05f);
  }
  if (sc == "comuni") {
    const float d = std::hypot((u - .5f) * 1.35f, (v - .5f) * 1.02f);
    return .36f + .16f * (n - .5f) + .75f * limita(d - .33f, 0, 1) * 1.7f * (.7f + .6f * cresta);
  }
  if (sc == "cenere") {
    const float d = std::hypot((u - .5f) * r, v - .5f);
    return .34f + .24f * (n - .5f) + .58f * std::exp(-d * d * 26) - .22f * std::exp(-d * d * 420) - .5f * limita(.05f - bordo, 0, .05f) * 5;
  }
  if (sc == "deriva") return .37f + .20f * (n - .5f) + .16f * (g - .5f) + .16f * std::exp(-std::pow((u - .5f) * 9, 2.f)) * (.5f + n) - 4.f * limita(.055f - bordo, 0, .055f);
  if (sc == "ponte") {                          // due terre e uno stretto profondo una cinquantina di metri
    const float s_ = std::abs(u - .5f - .05f * std::sin(v * 6 + float(s % 9))), stretto = std::exp(-std::pow(s_ * 13, 2.f)), largo_ = .040f * (n - .5f);
    const float t = .40f + .26f * (n - .5f) + .18f * (g - .4f) + .22f * std::exp(-std::pow((std::abs(u - .5f) - .3f) * 9, 2.f)) * cresta;
    return t * (1 - stretto) + (.205f + largo_) * stretto - 4.f * limita(.05f - bordo, 0, .05f);
  }
  if (sc == "climi") {                          // una pianura larga e bassa davanti al mare
    const float monte = std::exp(-std::pow((v - .16f - .05f * std::sin(u * 9)) * 6.5f, 2.f)), costa = limita((v - .42f) / .58f);
    return .44f + .20f * (n - .5f) + .14f * (g - .5f) + .42f * monte * (.35f + .9f * cresta) - .30f * costa - .10f * costa * costa;
  }
  if (sc == "giardino") return .38f + .14f * (n - .5f) + .10f * (g - .5f) - 6.f * limita(.035f - bordo, 0, .035f);
  // riserva e derivate: catena a nord-ovest, mare a sud-est, colline nel mezzo
  const float asse = (u * .8f + (1 - v) * .1f), monte = std::exp(-std::pow((asse - .26f - .07f * std::sin(v * 6 + float(s % 11))) * 6.5f, 2.f));
  h += .52f * monte * (.35f + .9f * cresta) + .10f * std::exp(-std::pow((u - .74f) * 6, 2.f) - std::pow((v - .26f) * 5, 2.f)) * (1 + cresta);
  h -= .75f * limita((u * .75f + v * .62f) - 1.02f, 0, 1);
  h -= .55f * limita(.035f - (1 - u) * .8f, 0, .035f) * 10;
  return h;
}

void popola(Mondo& m, int sp, int quanti, int x0, int y0, int x1, int y1, const Genoma* ceppo = nullptr) {
  Caso c = caso(m, Uso::Nascita, 9000u + std::uint64_t(sp) * 131 + std::uint64_t(x0));
  for (int k = 0, prove = 0; k < quanti && prove < quanti * 60; ++prove) {
    const int i = (x0 + c.intero(x1 - x0)) + m.L * (y0 + c.intero(y1 - y0));
    if (!terra(m, i) || !percorribile(m, i) || m.quota[i] > .76f) continue;
    // i fondatori arrivano in piccoli gruppi
    const int gruppo = 1 + c.intero(m.specie[size_t(sp)].piano == 4 ? 5 : m.specie[size_t(sp)].piano == 3 ? 2 : 4);
    for (int q = 0; q < gruppo && k < quanti; ++q) {
      const int d = c.intero(9), x = m.x(i) + DX[d], y = m.y(i) + DY[d];
      if (!m.dentro(x, y) || !percorribile(m, x + y * m.L)) continue;
      Genoma g;
      if (ceppo) {
        g = *ceppo;
        for (auto& filo : g.a) for (int l = 0; l < NLOCI; ++l) if (c.prova(.30f)) filo[l] = std::uint8_t(limita(float(filo[l]) + c.normale() * 26, 0, 255));
      } else g = genoma_base(m.specie[size_t(sp)].piano, c);
      Animale* a = nuovo_animale(m, sp, x + y * m.L, &g, nullptr);
      if (!a) continue;
      a->eta = std::int16_t(c.intero(int(a->t.vita * .6f)));
      a->energia = capienza(a->t) * (.55f + .4f * c.uno());
      a->femmina = std::uint8_t(k & 1);
      ++k;
    }
  }
}

int aggiungi_specie(Mondo& m, int piano, const char* nome, bool civile) {
  Caso c = caso(m, Uso::Genoma, 700u + std::uint64_t(piano));
  Specie s;
  s.nome = nome; s.piano = std::uint8_t(piano); s.civile = civile;
  s.prototipo = genoma_base(piano, c, 0);
  s.latino = nome_latino(m, s.prototipo, std::uint32_t(piano));
  s.soglia = int(m.regole.soglia);
  m.specie.push_back(s);
  m.odore.emplace_back(size_t(m.N), 0.f);
  return int(m.specie.size()) - 1;
}
}  // namespace

void deriva_acque(Mondo& m) {
  // Espansione a priorità dagli sbocchi: ogni cella scarica in una già raggiunta, le conche diventano laghi.
  // Una conca chiusa troppo grande non si riempie fino all'orlo: evapora, e l'acqua resta nel punto più basso (lago salato).
  const int LAGO_MAX = m.proporzione(420), SALATO_MAX = m.proporzione(130); constexpr float FONDO = .012f;
  std::vector<float> colma; std::vector<int> ordine, sfoghi; bool mare = false;
  for (int giro = 0;; ++giro) {
    colma.assign(size_t(m.N), 1e9f); std::vector<std::uint8_t> vista(size_t(m.N), 0); ordine.clear(); ordine.reserve(size_t(m.N));
    using Voce = std::pair<float, int>;
    std::priority_queue<Voce, std::vector<Voce>, std::greater<>> coda;
    auto sbocco = [&](int i) { coda.push({m.quota[i], i}); vista[size_t(i)] = 1; colma[size_t(i)] = m.quota[i]; m.valle[i] = -1; };
    mare = false; for (int i = 0; i < m.N; ++i) if (m.acqua[i] == Acqua::Mare) { sbocco(i); mare = true; }
    if (!mare) {                                // nessun mare: scarica dal punto più basso del bordo
      int b = 0;
      for (int i = 0; i < m.N; ++i) if ((m.x(i) == 0 || m.y(i) == 0 || m.x(i) == m.L - 1 || m.y(i) == m.A - 1) && m.quota[i] < m.quota[b]) b = i;
      sbocco(b);
    }
    for (const int i : sfoghi) if (!vista[size_t(i)]) sbocco(i);
    while (!coda.empty()) {
      const auto [q, i] = coda.top(); coda.pop();
      ordine.push_back(i);
      for (int d = 1; d < 9; ++d) {
        const int x = m.x(i) + DX[d], y = m.y(i) + DY[d];
        if (!m.dentro(x, y)) continue;
        const int j = x + y * m.L;
        if (vista[size_t(j)]) continue;
        vista[size_t(j)] = 1; m.valle[j] = i;
        colma[size_t(j)] = std::max(q + 1e-5f, m.quota[j]);
        coda.push({colma[size_t(j)], j});
      }
    }
    if (giro == 24) break;
    std::fill(vista.begin(), vista.end(), std::uint8_t(0)); const size_t prima = sfoghi.size(); std::vector<int> pila;
    for (int i = 0; i < m.N; ++i) {
      if (vista[size_t(i)] || m.acqua[i] == Acqua::Mare || colma[size_t(i)] - m.quota[i] <= FONDO) continue;
      pila.assign(1, i); vista[size_t(i)] = 1; int basso = i;
      for (size_t k = 0; k < pila.size(); ++k) for (int d = 1; d < 9; ++d) {
        const int x = m.x(pila[k]) + DX[d], y = m.y(pila[k]) + DY[d]; if (!m.dentro(x, y)) continue; const int j = x + y * m.L;
        if (!vista[size_t(j)] && m.acqua[j] != Acqua::Mare && colma[size_t(j)] - m.quota[j] > FONDO) { vista[size_t(j)] = 1; pila.push_back(j); if (m.quota[j] < m.quota[basso]) basso = j; }
      }
      if (int(pila.size()) > LAGO_MAX) sfoghi.push_back(basso);
    }
    if (sfoghi.size() == prima) break;
  }
  for (int i = 0; i < m.N; ++i) { m.flusso[i] = 1; if (m.acqua[i] != Acqua::Mare && m.acqua[i] != Acqua::Lago) m.acqua[i] = Acqua::Terra; }
  for (int i = 0; i < m.N; ++i) if (m.acqua[i] == Acqua::Mare) m.valle[i] = -1;
  for (size_t k = ordine.size(); k-- > 0;) { const int i = ordine[k], j = m.valle[i]; if (j >= 0) m.flusso[j] += m.flusso[i]; }
  const float bacino = (m.scenario == "arcipelago" ? 26.f : 105.f) * (m.L < 160 ? .4f : 1);      // da quanto terreno nasce un fiume; una regione piccola ha bacini piccoli
  for (int i = 0; i < m.N; ++i) {
    if (m.acqua[i] == Acqua::Mare) continue;
    if (colma[size_t(i)] - m.quota[i] > .012f) m.acqua[i] = Acqua::Lago;
    else if (m.acqua[i] == Acqua::Terra && float(m.flusso[i]) > bacino) m.acqua[i] = Acqua::Fiume;
  }
  for (const int f : sfoghi) {                  // il lago salato: la parte bassa attorno allo sfogo
    std::vector<int> pila{f}; std::vector<std::uint8_t> presa(size_t(m.N), 0); presa[size_t(f)] = 1;
    for (size_t k = 0; k < pila.size() && int(pila.size()) < SALATO_MAX; ++k) for (int d = 1; d < 9; ++d) { const int x = m.x(pila[k]) + DX[d], y = m.y(pila[k]) + DY[d], j = x + y * m.L; if (m.dentro(x, y) && !presa[size_t(j)] && m.acqua[j] != Acqua::Mare && m.quota[j] < m.quota[f] + .024f) { presa[size_t(j)] = 1; pila.push_back(j); } }
    for (const int i : pila) m.acqua[i] = Acqua::Lago;
  }
  // distanza dall'acqua, fino a otto celle
  std::vector<int> fronte;
  for (int i = 0; i < m.N; ++i) { m.dacqua[i] = terra(m, i) ? 9 : 0; if (!m.dacqua[i]) fronte.push_back(i); }
  for (int passo = 1; passo < 9; ++passo) {
    std::vector<int> poi;
    for (const int i : fronte) for (int d = 1; d < 9; ++d) {
      const int x = m.x(i) + DX[d], y = m.y(i) + DY[d];
      if (m.dentro(x, y) && m.dacqua[x + y * m.L] == 9) { m.dacqua[x + y * m.L] = std::uint8_t(passo); poi.push_back(x + y * m.L); }
    }
    fronte.swap(poi);
  }
}

Regole regole_di(const std::string& sc) {
  Regole r; if (sc == "riserva" || sc == "pestilenza" || sc == "cenere" || sc == "deriva" || sc == "climi" || sc == "inganno") r.migranti = 100;
  if (sc == "deriva") r.deriva = 200;
  if (sc == "climi" || sc == "ponte") r.ciclo = 100;
  if (sc == "inganno") r.voci = 200;
  if (sc == "giardino") r.bombi = 150;
  return r;
}
Mondo crea(const Avvio& av) {
  const Formato& f = FORMATI[std::clamp(av.formato, 0, NFORMATI - 1)]; Mondo m(Griglia(f.L, f.A)); const float k0 = float(m.L) / 160;
  m.seme = av.seme; m.scenario = av.scenario;
  for (const auto& s : SCENARI) if (av.scenario == s.chiave) m.titolo = s.nome;
  const std::string& sc = m.scenario;
  const std::uint32_t s = std::uint32_t(mescola(av.seme * 2654435761ull) >> 20);
  m.terra_di.riempi(-1); m.opera.riempi(-1);
  for (int i = 0; i < m.N; ++i) {
    m.quota[i] = limita(altezza(m, sc, s, m.x(i), m.y(i)));
    m.acqua[i] = m.quota[i] < .235f ? Acqua::Mare : Acqua::Terra;
  }
  // le conche marine isolate e piccole sono laghi
  std::vector<int> zona(size_t(m.N), -1);
  for (int i = 0, z = 0; i < m.N; ++i) {
    if (m.acqua[i] != Acqua::Mare || zona[size_t(i)] >= 0) continue;
    std::vector<int> pila{i}; zona[size_t(i)] = z; bool bordo = false;
    for (size_t k = 0; k < pila.size(); ++k) {
      const int p = pila[k];
      if (m.x(p) == 0 || m.y(p) == 0 || m.x(p) == m.L - 1 || m.y(p) == m.A - 1) bordo = true;
      for (int d = 1; d < 9; ++d) { const int x = m.x(p) + DX[d], y = m.y(p) + DY[d], j = x + y * m.L; if (m.dentro(x, y) && m.acqua[j] == Acqua::Mare && zona[size_t(j)] < 0) { zona[size_t(j)] = z; pila.push_back(j); } }
    }
    if (!bordo) for (const int p : pila) m.acqua[p] = int(pila.size()) < m.proporzione(120) ? Acqua::Lago : Acqua::Terra;      // più grandi: decide l'idrologia
    ++z;
  }
  deriva_acque(m);

  const bool nuda = sc == "vuota";
  for (int i = 0; i < m.N; ++i) {
    m.umido[i] = terra(m, i) ? limita(.62f - .035f * float(m.dacqua[i]) + .3f * (strati(s + 9, float(m.x(i)) * .06f, float(m.y(i)) * .06f, 3) - .5f)) : 1;
    m.fresco[i] = m.umido[i];
    if (!terra(m, i)) continue;
    const float f = limita(1.25f - std::max(0.f, m.quota[i] - .45f) * 2.2f, .15f, 1);
    const float cr = sc == "cenere" ? limita((std::hypot(float(m.x(i) - m.L / 2), float(m.y(i) - m.A / 2)) - 24 * k0) / (10 * k0)) : 1;
    m.minerale[i] = (nuda ? .55f : .34f) * f + (1 - cr) * .5f;
    m.humus[i] = (nuda ? .25f : .62f) * f * cr;
    m.lettiera[i] = nuda ? .05f : .2f * cr;
    m.erba[i] = nuda ? .02f : f * cr * (.25f + .5f * rumore(s + 5, float(m.x(i)) * .3f, float(m.y(i)) * .3f));
    m.cenere[i] = std::uint8_t((1 - cr) * 60);
    Caso c = caso(m, Uso::Alberi, std::uint64_t(i));
    const float macchia = strati(s + 21, float(m.x(i)) * .075f, float(m.y(i)) * .075f, 4);
    float densita = limita((macchia - .47f) * 4.2f) * cr;
    if (sc == "giardino") densita *= .35f;
    if (sc == "comuni") densita *= limita((std::hypot(float(m.x(i) - m.L / 2) * .66f, float(m.y(i) - m.A / 2)) - 26 * k0) / (8 * k0));
    if (nuda) densita = macchia > .72f ? .05f : 0;
    if (c.prova(densita * .72f)) {
      float tot = 0, id[NALBERI] = {};
      for (int q = 1; q < NALBERI; ++q) { id[q] = std::pow(idoneita(m, q, i), 3.f); tot += id[q]; }
      float t = c.uno() * (tot + .02f);
      for (int q = 1; q < NALBERI; ++q) if ((t -= id[q]) < 0) {
        m.albero[i] = std::uint8_t(q);
        m.vigore[i] = std::uint8_t(60 + c.intero(190));
        m.eta_albero[i] = std::uint16_t(m.vigore[i] * 5 + c.intero(1200));
        break;
      }
    }
    if (!nuda && !m.albero[i] && c.prova(sc == "giardino" ? .20f : .10f * limita((strati(s + 55, float(m.x(i)) * .12f, float(m.y(i)) * .12f, 3) - .4f) * 5) * cr)) {
      Fiore& p = m.fiore[i];
      // tre razze di partenza, a macchie: viola, oro e bianco
      const float quale = strati(s + 63, float(m.x(i)) * .05f, float(m.y(i)) * .05f, 2);
      const int colore = sc == "giardino" ? m.x(i) * 3 / m.L : quale < .44f ? 2 : quale < .56f ? 1 : 0;
      p.vivo = 1; p.eta = std::uint16_t(20 + c.intero(80)); p.salute = .8f;
      for (auto& k : p.cromo) k = std::uint8_t((c.prova(.82f) ? colore : c.intero(3)) | (c.intero(3) == 0 ? 4 : 0) | (c.intero(3) == 0 ? 8 : 0) | (c.intero(4) << 4) | (c.intero(4) << 6));
    }
    if (!nuda) m.arvicole[i] = std::uint8_t(c.prova(.22f) ? 1 + c.intero(3) : 0);
  }

  if (sc == "babele") for (int i = 0; i < m.N; ++i) {     // muri lungo i crinali
    const float v = (float(m.y(i)) + .5f) / m.A;
    const int a = int((.335f + .03f * std::sin(v * 9)) * m.L), b = int((.665f + .03f * std::sin(v * 8 + 2)) * m.L);
    if ((m.x(i) == a || m.x(i) == b || m.x(i) == a + 1 || m.x(i) == b + 1) && terra(m, i)) { m.muro[i] = 1; m.lettiera[i] += m.erba[i]; m.erba[i] = 0; ripulisci_flora(m, i); }
  }

  // alveari selvatici, uno ogni tanto nei boschi
  if (!nuda) {
    Caso c = caso(m, Uso::Bombi);
    for (int k = 0, prove = 0; k < std::max(3, m.proporzione(sc == "giardino" ? 18 : 11)) && prove < 4000; ++prove) {
      const int i = c.intero(m.N);
      if (!terra(m, i) || m.quota[i] > .66f) continue;
      bool lontano = true;
      for (const auto& q : m.nidi) if (m.scacchi(q.cella, i) < 14) lontano = false;
      if (!lontano) continue;
      Nido q; q.cella = i; q.miele = 20; m.nidi.push_back(q); ++k;
    }
    for (size_t k = 0; k < m.nidi.size(); ++k) for (int j = 0; j < 4; ++j) { Bombo b; b.id = ++m.uid_bombo; b.nido = std::int16_t(k); b.cella = m.nidi[k].cella; for (auto& o : b.orma) o = b.cella; m.bombi.push_back(b); }
  }

  const int lepre = aggiungi_specie(m, 0, "Lepre", sc != "inganno"), capriolo = aggiungi_specie(m, 1, "Capriolo", false), cinghiale = aggiungi_specie(m, 2, "Cinghiale", false);
  const int volpe = aggiungi_specie(m, 3, "Volpe", false), lupo = aggiungi_specie(m, 4, "Lupo", false), castoro = aggiungi_specie(m, 5, "Castoro", false);
  const auto quanti = [&](int n) { return n < 5 ? n : std::max(4, m.proporzione(n)); };      // la densità è la stessa a ogni misura; i «due soli lupi» restano due
  auto gruppo = [&](int sp, int n) { popola(m, sp, quanti(n), 1, 1, m.L - 1, m.A - 1); };
  const int q0 = m.L / 4, q1 = m.A / 2;
  if (sc == "arcipelago") {
    Caso c = caso(m, Uso::Nascita, 4242);
    for (int k = 0; k < 8; ++k) {                      // ogni isola riceve i discendenti di un solo ceppo
      const int x0 = (k % 4) * q0, y0 = (k / 4) * q1;
      const Genoma g = genoma_base(0, c, 1.5f);
      popola(m, lepre, quanti(34), x0 + 1, y0 + 1, x0 + q0 - 1, y0 + q1 - 1, &g);
      if (k % 3 == 0) { const Genoma f = genoma_base(3, c, 1.2f); popola(m, volpe, quanti(5), x0 + 1, y0 + 1, x0 + q0 - 1, y0 + q1 - 1, &f); }
      if (k % 3 == 1) { const Genoma f = genoma_base(1, c, 1.2f); popola(m, capriolo, quanti(14), x0 + 1, y0 + 1, x0 + q0 - 1, y0 + q1 - 1, &f); }
    }
  } else if (sc == "valli") {
    const int meta = m.L / 2, orlo = int(12 * k0);
    popola(m, lepre, quanti(260), 4, 4, meta - orlo, m.A - 4); popola(m, lepre, quanti(260), meta + orlo, 4, m.L - 4, m.A - 4);
    popola(m, capriolo, quanti(60), 4, 4, meta - orlo, m.A - 4); popola(m, capriolo, quanti(60), meta + orlo, 4, m.L - 4, m.A - 4);
    popola(m, volpe, quanti(26), 4, 4, meta - orlo, m.A - 4); popola(m, volpe, quanti(26), meta + orlo, 4, m.L - 4, m.A - 4);
  } else if (sc == "comuni") {
    gruppo(lepre, 360); gruppo(volpe, 12);
  } else if (sc == "babele") {
    Caso c = caso(m, Uso::Nascita, 77);
    for (int k = 0; k < 3; ++k) { const Genoma g = genoma_base(0, c, 1.3f); const int x0 = k * int(53 * k0); popola(m, lepre, quanti(190), x0 + 5, 5, x0 + int(48 * k0), m.A - 5, &g); }
    gruppo(volpe, 24); gruppo(capriolo, 60);
  } else if (sc == "pestilenza") {
    gruppo(lepre, 760); gruppo(volpe, 22); gruppo(capriolo, 60);
  } else if (sc == "lupo") {
    gruppo(lepre, 220); gruppo(capriolo, 420); gruppo(cinghiale, 40); gruppo(volpe, 30); gruppo(lupo, 2); gruppo(castoro, 16);
  } else if (sc == "ponte") {
    Caso c = caso(m, Uso::Nascita, 78);
    for (int k = 0; k < 2; ++k) {                      // due ceppi per piano, uno per sponda
      const int orlo = int(14 * k0), x0 = k ? m.L / 2 + orlo : 4, x1 = k ? m.L - 4 : m.L / 2 - orlo;
      for (const auto& [sp, piano, n] : {std::array<int, 3>{lepre, 0, 210}, {capriolo, 1, 70}, {volpe, 3, 20}, {lupo, 4, k ? 0 : 10}}) if (n) { const Genoma g = genoma_base(piano, c, 1.15f); popola(m, sp, quanti(n), x0, 4, x1, m.A - 4, &g); }
    }
  } else if (sc == "inganno") {
    Caso c = caso(m, Uso::Nascita, 79);
    for (int k = 0; k < 4; ++k) { Genoma g = genoma_base(0, c, 1); for (auto& f : g.a) f[CURA] = std::uint8_t(60 + k * 45); const int x0 = 2 + (k % 2) * (m.L / 2 - 2), y0 = 2 + (k / 2) * (m.A / 2 - 1); popola(m, lepre, quanti(160), x0, y0, x0 + m.L / 2 - 2, k / 2 ? m.A - 2 : m.A / 2, &g); }
    gruppo(capriolo, 170); gruppo(volpe, 34); gruppo(lupo, 26); gruppo(cinghiale, 30);
  } else if (sc == "giardino") {
    gruppo(lepre, 190); gruppo(volpe, 26);
  } else if (!nuda) {
    gruppo(lepre, 420); gruppo(capriolo, 140); gruppo(cinghiale, 50); gruppo(volpe, 40); gruppo(lupo, 20); gruppo(castoro, 24);
  }
  m.regole = regole_di(sc);
  for (size_t k = 0; k < m.specie.size(); ++k) {
    int n = 0;
    for (const auto& a : m.animali) n += size_t(a.specie) == k;
    m.specie[k].viva = m.specie[k].massimo = n;
    if (!n) m.specie[k].estinta = -2;                  // mai arrivata in questo mondo
  }
  // i primi arrivati sanno già qualcosa, ognuno un pezzo: semi, intreccio, fuoco
  for (auto& a : m.animali) if (m.specie[size_t(a.specie)].civile) { Caso c = caso(m, Uso::Cultura, a.id); for (const int t : {SEMI, INTRECCIO, FUOCO}) if (c.prova(sc == "vuota" ? 0 : .25f)) a.sapere |= 1u << t; }
  annota(m, Fatto::Mondo, -1, m.titolo + ": comincia l'osservazione.");
  prepara_terra(m); for (auto& a : m.animali) { a.natale = m.massa[a.cella]; a.sviluppo = limita(float(a.eta) / a.t.maturita); }
  iscrivi_fondatrici(m);
  misura(m); rileva(m);
  return m;
}

}  // namespace eco
