// Gli individui: bisogni, percezione, movimento, caccia, malattia, riproduzione e speciazione.
#include "interno.hpp"

namespace eco {

const char* const NOME_ATTO[19] = {"riposa", "cammina", "bruca", "beve", "caccia", "fugge", "corteggia", "raccoglie", "coltiva", "taglia legna", "costruisce", "fa la guardia", "insegna", "commercia", "cura i malati", "prende parte al rito", "accudisce i piccoli", "combatte", "migra"};
constexpr int TETTO = 5200;                       // nel mondo di misura media; negli altri segue la superficie

float capienza(const Tratti& t) { return 1 + 6 * std::pow(t.massa, .8f); }
static float cresciuto(const Animale& a) { return .35f + .65f * a.sviluppo; }
// Crescita dal cibo: con la legge a zero conta soltanto l'età, come nella versione 48.
static void cresce(Animale& a, float legge) {
  const float eta = limita(float(a.eta) / a.t.maturita);
  if (legge <= 0) { a.sviluppo = eta; return; }
  if (a.sviluppo <= 0 && a.eta > 1) { a.sviluppo = eta; return; }
  const float cibo = limita(.35f + 1.1f * a.energia / capienza(a.t), .35f, 1.2f);
  a.sviluppo = std::min(1.f, a.sviluppo + (1 + (cibo - 1) * std::min(1.f, legge)) / a.t.maturita);
}

Animale* trova(Mondo& m, std::uint32_t id) {        // gli animali restano in ordine di id: ricerca binaria
  auto k = std::lower_bound(m.animali.begin(), m.animali.end(), id, [](const Animale& a, std::uint32_t q) { return a.id < q; });
  return k != m.animali.end() && k->id == id ? &*k : nullptr;
}
const Animale* trova(const Mondo& m, std::uint32_t id) { return trova(const_cast<Mondo&>(m), id); }

Animale* nuovo_animale(Mondo& m, int sp, int cella, const Genoma* g, const Animale* madre) {
  if (int(m.animali.size()) >= m.proporzione(TETTO) || !percorribile(m, cella)) return nullptr;
  Animale a;
  a.id = ++m.uid; a.specie = std::int16_t(sp); a.cella = cella;
  for (auto& o : a.orma) o = a.cella;
  a.nato = std::int16_t(m.giorno); a.radice = a.id;
  Caso c = caso(m, Uso::Nascita, a.id);
  a.g = g ? *g : genoma_base(m.specie[size_t(sp)].piano, c);
  a.t = esprimi(a.g, m.specie[size_t(sp)].piano);
  a.femmina = std::uint8_t(c.u32() >> 31);
  a.verso = c.prova(.5f) ? 1 : -1;
  a.energia = capienza(a.t) * .6f;
  a.culla = a.cella; a.natale = m.massa[cella];
  if (madre) { a.madre = madre->id; a.radice = madre->radice; a.gen = std::int16_t(madre->gen + 1); a.villaggio = madre->villaggio; }
  // costumi e parole: chi cresce vicino parte da abitudini simili
  const std::uint64_t zona = std::uint64_t(m.x(cella) / 27 + 10 * (m.y(cella) / 23)) * 97 + m.seme * 131ull;
  for (int k = 0; k < NTRATTI; ++k) a.costume[k] = std::uint8_t(madre ? madre->costume[k] : c.prova(.35f) ? c.intero(NVALORI) : int(mescola(zona + std::uint64_t(k)) % NVALORI));
  for (int k = 0; k < NPAROLE; ++k) a.parola[k] = std::uint8_t(madre ? madre->parola[k] : c.prova(.3f) ? c.intero(256) : int(mescola(zona + 40 + std::uint64_t(k)) % 256));
  impara_voce(m, a, madre);
  m.animali.push_back(a);
  return &m.animali.back();
}

void muore(Mondo& m, Animale& a, int causa) {
  if (!a.vivo) return;
  a.vivo = 0;
  lascia_resti(m, a, causa);
  ++m.oggi.morti; ++m.specie[size_t(a.specie)].morti;
  if (causa == 0) ++m.oggi.fame; else if (causa == 1) ++m.oggi.vecchiaia; else if (causa == 2) ++m.oggi.predati; else if (causa == 3) ++m.oggi.malati;
  m.segni.push_back({a.cella, causa == 0 ? Segno::Fame : causa == 1 ? Segno::Vecchiaia : causa == 3 ? Segno::Malattia : Segno::Predato});
  const float corpo = a.riserva;
  a.riserva = 0;
  if (causa == 2) { m.carogna[a.cella] += corpo * .4f; m.lettiera[a.cella] += corpo * .6f; } else m.carogna[a.cella] += corpo;
  if (a.villaggio >= 0) {
    // i beni passano ai figli presenti, il resto al granaio
    if (a.beni > 0) {
      std::vector<Animale*> eredi;
      for (auto& b : m.animali) if (b.vivo && (b.madre == a.id || b.padre == a.id)) eredi.push_back(&b);
      const float quota = eredi.empty() ? 0 : a.beni * m.regole.eredita / 100;
      for (auto* b : eredi) b->beni += quota / float(eredi.size());
      m.villaggi[size_t(a.villaggio)].cibo += a.beni - quota;
      a.beni = 0;
    }
    Villaggio& v = m.villaggi[size_t(a.villaggio)];
    if (v.capo == a.id) { v.capo = 0; annota(m, Fatto::Capo, v.cella, "Muore la guida di " + v.nome + "."); }
  } else if (a.beni > 0) { m.lettiera[a.cella] += a.beni; a.beni = 0; }
}

float preda_di(const Mondo&, const Tratti& a, const Tratti& b) {
  if (a.dieta < .34f) return 0;
  const float r = b.massa / a.massa;
  return limita((a.dieta - .3f) * 1.6f) * maschera(std::log(r), -.5f, .95f) * limita(1.25f - b.dieta * 1.1f);
}

// Forza di SimLife 1.03 (0x247F6): salute × (64 + arma) × taglia.
// Dalla 49 contano anche il sesso (maschi un poco più pesanti) e la vecchiaia, dopo tre quarti della vita.
static float forza(const Mondo& m, const Animale& a) {
  const float o = std::min(1.f, m.regole.ontogenesi / 100), corpo = 1 + (a.femmina ? -.03f : .09f) * o;
  return a.salute * (64 + 128 * a.t.arma) / 64 * a.t.massa * cresciuto(a) * corpo * (1 - .35f * o * vecchiaia(a));
}

// ---------------------------------------------------------------- malattia
namespace {
struct Ceppo { int antigene; float virulenza, contagio; };
Ceppo ceppo(const Mondo& m, int k) {
  const std::uint64_t h = mescola(m.seme * 7919ull + std::uint64_t(k) * 104729);
  return {int(h & 255), .35f + .65f * float((h >> 8) & 255) / 255, .6f + .8f * float((h >> 16) & 255) / 255};
}
float difesa(const Mondo& m, const Animale& a, int k) {       // il migliore dei quattro alleli: gli eterozigoti sono avvantaggiati
  const int x = ceppo(m, k).antigene;
  float meglio = 0;
  for (const auto& filo : a.g.a) for (const int l : {int(IMMUNE_A), int(IMMUNE_B)}) {
    int d = std::abs(int(filo[l]) - x); d = std::min(d, 256 - d);
    meglio = std::max(meglio, maschera(float(d), 0, 34));
  }
  return meglio;
}
}  // namespace

void contagia(Mondo& m, Animale& a, std::uint8_t k) {
  if (a.morbo == 1 || a.morbo == 2 || (a.morbo == 3 && a.memoria_ceppo == k)) return;
  a.morbo = 1; a.giorni_morbo = 0; a.ceppo = k;
  (void)m;
}

// ---------------------------------------------------------------- speciazione, dal codice di SimLife 1.03
// 1. Accoppiamento ammesso se la distanza è minore della soglia T, o se T vale 255.
// 2. Altrimenti si confrontano entrambi i genitori col prototipo: se il più distante supera T è candidato (a parità, il primo).
// 3. Si cerca fra le specie esistenti la prima a distanza minore di T; altrimenti nasce una specie col genoma del candidato.
// 4. Gli individui della specie di partenza a distanza minore o uguale a T dal candidato lo seguono.
//    Una sola aggiunta nostra: devono anche somigliare più a lui che al vecchio prototipo, altrimenti T alta svuota la specie madre.
void riclassifica(Mondo& m, const Animale& x, const Animale& y) {
  const int sp = x.specie, T = m.specie[size_t(sp)].soglia;
  if (T >= 255) return;
  const Genoma proto = m.specie[size_t(sp)].prototipo;
  const int dx = distanza_genetica(x.g, proto), dy = distanza_genetica(y.g, proto);
  const Animale& cand = dy > dx ? y : x;
  if (std::max(dx, dy) <= T) return;
  const Genoma g = cand.g;
  const std::uint32_t cid = cand.id;
  int meta = -1, vive = 0;
  for (size_t k = 0; k < m.specie.size(); ++k) {
    if (m.specie[k].viva <= 0) continue;
    ++vive;
    if (int(k) != sp && distanza_genetica(g, m.specie[k].prototipo) < T) { meta = int(k); break; }
  }
  bool nuova = false;
  if (meta < 0) {
    int gruppo = 0; for (const auto& a : m.animali) gruppo += a.vivo && a.specie == sp && (a.id == cid || (distanza_genetica(a.g, g) <= T && distanza_genetica(a.g, g) < distanza_genetica(a.g, proto)));
    if (gruppo < 4) return;
    if (vive >= 32) return;                              // trentadue posti, come nell'originale
    Specie s;
    const Specie& madre = m.specie[size_t(sp)];
    s.piano = madre.piano; s.civile = madre.civile; s.soglia = madre.soglia; s.radice = std::uint32_t(sp) + 1; s.nata = m.giorno; s.prototipo = g;
    s.latino = nome_latino(m, g, 6 + std::uint32_t(m.specie.size()));
    const size_t sp0 = s.latino.find(' ');
    s.nome = madre.nome.substr(0, madre.nome.find(' ')) + " " + (sp0 == std::string::npos ? std::to_string(m.specie.size()) : s.latino.substr(sp0 + 1));
    meta = int(m.specie.size());
    m.specie.push_back(s);
    m.odore.emplace_back(size_t(m.N), 0.f);
    nuova = true;
  }
  auto segue = [&](const Animale& a) { return a.vivo && a.specie == sp && (a.id == cid || (distanza_genetica(a.g, g) <= T && distanza_genetica(a.g, g) < distanza_genetica(a.g, proto))); };
  int presi = 0, cella = -1;
  for (auto& a : m.animali) if (segue(a)) {
    a.specie = std::int16_t(meta); ++presi; if (cella < 0) cella = a.cella;
  }
  m.specie[size_t(sp)].viva -= presi; m.specie[size_t(meta)].viva += presi;
  m.specie[size_t(meta)].massimo = std::max(m.specie[size_t(meta)].massimo, m.specie[size_t(meta)].viva);
  if (nuova) annota(m, Fatto::Specie, cella, "Nasce " + m.specie[size_t(meta)].latino + ": " + std::to_string(presi) + " individui si separano da " + m.specie[size_t(sp)].latino + ".");
}

// Ogni quattro anni il prototipo segue la popolazione: moda su 32 classi più tre bit casuali, come a 0x37F5B e 0x33443.
// Popolazioni isolate non tentano mai di incrociarsi: una volta l'anno si confronta il più lontano di ogni specie con il prototipo.
static void rassegna(Mondo& m) {
  for (int s = 0, quante = int(m.specie.size()); s < quante; ++s) {
    if (m.specie[size_t(s)].viva < 12) continue;
    const Animale *vicino = nullptr, *lontano = nullptr; int dv = 999, dl = -1;
    for (const auto& a : m.animali) if (a.vivo && a.specie == s) { const int d = distanza_genetica(a.g, m.specie[size_t(s)].prototipo); if (d < dv) { dv = d; vicino = &a; } if (d > dl) { dl = d; lontano = &a; } }
    if (vicino && lontano && dl > m.specie[size_t(s)].soglia) riclassifica(m, *vicino, *lontano);
  }
}
static void aggiorna_prototipi(Mondo& m) {
  for (size_t k = 0; k < m.specie.size(); ++k) {
    Specie& s = m.specie[k];
    if (s.viva < 8) continue;
    Caso c = caso(m, Uso::Genoma, 90000 + k);
    for (int l = 0; l < NLOCI; ++l) {
      int classe[32] = {};
      for (const auto& a : m.animali) if (a.vivo && a.specie == int(k)) ++classe[(a.g.a[0][l] + a.g.a[1][l]) / 16];
      const int moda = int(std::max_element(classe, classe + 32) - classe);
      const std::uint8_t v = std::uint8_t(moda * 8 + c.intero(8));
      s.prototipo.a[0][l] = s.prototipo.a[1][l] = v;
    }
  }
}

// ---------------------------------------------------------------- la giornata
namespace {
struct Banco {                                            // spazio di lavoro, fuori dallo stato del mondo
  std::vector<std::vector<float>> paura, gusto;
  std::vector<int> testa, segue, meta, preda, passi;
};

void indicizza(const Mondo& m, Banco& b) {
  std::fill(b.testa.begin(), b.testa.end(), -1);
  for (size_t k = 0; k < m.animali.size(); ++k) if (m.animali[k].vivo) { b.segue[k] = b.testa[size_t(m.animali[k].cella)]; b.testa[size_t(m.animali[k].cella)] = int(k); }
}

void tracce(Mondo& m, Banco& b) {
  std::vector<float> tmp(static_cast<size_t>(m.N), 0.f);
  for (size_t s = 0; s < m.specie.size(); ++s) {
    auto& o = m.odore[s];
    if (m.specie[s].viva <= 0) { if (!o.empty()) { o.clear(); o.shrink_to_fit(); } continue; }
    if (o.empty()) o.assign(size_t(m.N), 0.f);
    for (const auto& a : m.animali) if (a.vivo && size_t(a.specie) == s) o[size_t(a.cella)] += .5f + .5f * a.t.massa;
    for (int y = 0; y < m.A; ++y) for (int x = 0; x < m.L; ++x) {
      const int i = x + y * m.L;
      const float sx = o[size_t(x ? i - 1 : i)], dx = o[size_t(x < m.L - 1 ? i + 1 : i)], su = o[size_t(y ? i - m.L : i)], giu = o[size_t(y < m.A - 1 ? i + m.L : i)];
      tmp[size_t(i)] = (o[size_t(i)] * .44f + (sx + dx + su + giu) * .14f) * .80f;
    }
    o.swap(tmp);
  }
  // Paura e appetito per specie: somme pesate delle tracce altrui.
  std::vector<Tratti> tipo;
  for (const auto& s : m.specie) tipo.push_back(esprimi(s.prototipo, s.piano));
  b.paura.resize(m.specie.size()); b.gusto.resize(m.specie.size());
  for (size_t s = 0; s < m.specie.size(); ++s) {
    if (m.specie[s].viva <= 0) continue;
    b.paura[s].assign(size_t(m.N), 0.f); b.gusto[s].assign(size_t(m.N), 0.f);
    for (size_t z = 0; z < m.specie.size(); ++z) {
      if (z == s || m.specie[z].viva <= 0) continue;
      const float teme = preda_di(m, tipo[z], tipo[s]) * m.regole.predazione / 100, vuole = preda_di(m, tipo[s], tipo[z]);
      const auto& o = m.odore[z];
      if (teme > .03f) for (size_t i = 0; i < size_t(m.N); ++i) b.paura[s][i] += teme * o[i];
      if (vuole > .03f) for (size_t i = 0; i < size_t(m.N); ++i) b.gusto[s][i] += vuole * o[i];
    }
  }
}

float pasto_in(const Mondo& m, const Animale& a, float muso, int i) {
  const float erbivoro = std::max(.02f, 1 - a.t.dieta * (.75f + .35f * a.t.dieta));
  float f = m.erba[i] * (m.albero[i] ? .78f + .4f * muso : 1.12f - .4f * muso) * erbivoro;
  if (m.albero[i] && m.vigore[i] < 70 && a.t.massa > .7f) f += .35f * muso * erbivoro;
  f += float(std::min<int>(m.frutti[i], 3)) * .30f * (.5f + a.t.dieta);
  if (a.t.dieta > .3f) f += (float(m.arvicole[i]) * .16f + std::min(1.f, m.carogna[i] * 2) * .6f) * a.t.dieta;
  return f;
}

void decide(Mondo& m, Banco& b, size_t k) {
  Animale& a = m.animali[k];
  const int i = a.cella;
  b.meta[k] = i; b.preda[k] = -1;
  if (a.bersaglio == -2) { b.passi[k] = 0; return; }        // in viaggio: lo muove la carovana
  Caso c = caso(m, Uso::Mente, a.id);
  const float cap = capienza(a.t), fame = limita(1 - a.energia / cap), muso = valore(a.g, MUSO);
  const auto& paura = b.paura[size_t(a.specie)];
  const auto& mia = m.odore[size_t(a.specie)];
  const int raggio = std::max(1, b.passi[k]);
  const float pericolo = paura[size_t(i)];
  // chi ha un compito nel villaggio lo svolge, a meno che non sia in pericolo o affamato
  if (a.villaggio >= 0 && a.bersaglio < 0 && m.scacchi(i, m.villaggi[size_t(a.villaggio)].cella) > 7) { b.meta[k] = m.villaggi[size_t(a.villaggio)].cella; a.atto = Atto::Migra; return; }
  if (a.villaggio >= 0 && a.bersaglio >= 0 && a.energia > cap * .16f) { b.meta[k] = a.bersaglio; return; }
  if (a.t.dieta > .5f && fame > .40f && m.regole.predazione > 0 && qui(m.locale.caccia, i) > 0) {      // cacciatori: la migliore preda in vista
    const int vista = int(a.t.vista * (1 + .3f * a.t.fiuto));
    float meglio = .07f; int chi = -1;
    disco(m, i, vista, [&](int j) {
      for (int q = b.testa[size_t(j)]; q >= 0; q = b.segue[size_t(q)]) {
        const Animale& p = m.animali[size_t(q)];
        if (p.specie == a.specie || p.id == a.id) continue;
        if (!m.locale.caccia.empty() && m.locale.caccia[size_t(j)] <= 0) continue;      // qui la caccia è chiusa
        const float voglia = preda_di(m, a.t, p.t);
        if (voglia <= .04f) continue;
        // risposta funzionale di tipo III (Holling, 1959): una preda isolata lascia poche tracce e spesso passa inosservata
        if (c.uno() > .06f + .94f * std::tanh(.7f * std::max(0.f, m.odore[size_t(p.specie)][size_t(j)] - .7f))) continue;
        const float punti = voglia * (.6f + fame) * (1.4f - .4f * cresciuto(p)) * (p.morbo == 2 ? 1.4f : 1) / (1.f + .45f * float(m.scacchi(i, j))) * (p.villaggio >= 0 && m.terra_di[j] >= 0 ? .45f : 1) * (.75f + .5f * c.uno());
        if (punti > meglio) { meglio = punti; chi = q; }
      }
    });
    if (chi >= 0) { b.preda[k] = chi; b.meta[k] = m.animali[size_t(chi)].cella; a.atto = Atto::Caccia; return; }
  }
  // tutti gli altri valutano due corone di celle, più la propria
  float meglio = -1e9f; int meta = i;
  const auto& gusto = b.gusto[size_t(a.specie)];
  const bool giovane = float(a.eta) > a.t.maturita * .7f && float(a.eta) < a.t.maturita * 2.2f;
  const std::uint64_t rotta = mescola(a.id * 31ull + std::uint64_t(a.eta / 9));
  const int casa = a.villaggio >= 0 ? int(m.villaggi[size_t(a.villaggio)].cella) : -1;
  const Udito& u = udito(k); bool allarme = false;               // i richiami sentiti stamattina
  for (int corona = 0; corona < 3; ++corona) {
    const int r = corona == 0 ? 0 : corona == 1 ? (raggio + 1) / 2 : raggio;
    if (corona == 2 && r == (raggio + 1) / 2) break;
    for (int d = corona ? 1 : 0; d < (corona ? 9 : 1); ++d) {
      const int x = m.x(i) + DX[d] * r, y = m.y(i) + DY[d] * r;
      if (!m.dentro(x, y)) continue;
      const int j = x + y * m.L;
      if (!terra(m, j) || !percorribile(m, j)) continue;
      float p = pasto_in(m, a, muso, j) * (.35f + 2.1f * fame);
      p -= paura[size_t(j)] * (.35f + 1.3f * a.t.prudente) * .8f;
      const float soci = mia[size_t(j)] - (j == i ? .5f + .5f * a.t.massa : 0);
      p += .34f * a.t.gregario * std::tanh(soci) - .16f * std::max(0.f, soci - 3);
      p += a.t.dieta > .5f ? .5f * fame * std::tanh(gusto[size_t(j)]) : 0;
      p += (m.albero[j] ? .16f : -.02f) * (muso - .35f) + (m.albero[j] ? .12f * std::min(1.f, pericolo) : 0);
      p -= .35f * m.neve[j] * (1 - .5f * a.t.pelo) + 1.4f * std::max(0.f, m.quota[j] - .60f);
      if (giovane && d) p += .20f * ((int(rotta & 7) + 1 == d) ? 1.f : 0.f);
      if (casa >= 0) { const float dd = m.distanza(j, casa); p -= .09f * std::max(0.f, dd - 3.5f) * (1.15f - fame); }
      for (int z = 0; z < u.n; ++z) {                             // si dà ascolto secondo la fiducia, e secondo il senso che si attribuisce al timbro
        if (u.v[z].fede < .24f) continue;
        const float q = u.v[z].fede / (1 + .5f * m.distanza(j, u.v[z].cella));
        if (u.v[z].senso == PERICOLO) { p -= 1.1f * q; allarme = true; } else if (u.v[z].senso == CIBO) p += .55f * q * (.3f + fame);
      }
      p += .30f * c.uno();
      if (p > meglio) { meglio = p; meta = j; }
    }
  }
  b.meta[k] = meta;
  a.atto = meta != i && (pericolo > .55f || allarme) ? Atto::Fugge : meta == i && fame < .12f ? Atto::Riposa : Atto::Bruca;
}

int un_passo(const Mondo& m, int i, int meta, Caso& c) {
  if (i == meta) return i;
  const int dx = (m.x(meta) > m.x(i)) - (m.x(meta) < m.x(i)), dy = (m.y(meta) > m.y(i)) - (m.y(meta) < m.y(i));
  const bool x_prima = std::abs(m.x(meta) - m.x(i)) > std::abs(m.y(meta) - m.y(i)) || (std::abs(m.x(meta) - m.x(i)) == std::abs(m.y(meta) - m.y(i)) && c.prova(.5f));
  const int opz[5][2] = {{dx, dy}, {x_prima ? dx : 0, x_prima ? 0 : dy}, {x_prima ? 0 : dx, x_prima ? dy : 0}, {dx ? dx : 1, dy ? -dy : 1}, {dx ? -dx : -1, dy ? dy : -1}};
  const int lontano = m.scacchi(i, meta);
  for (int k = 0; k < 5; ++k) {
    const auto& o = opz[k];
    if (!o[0] && !o[1]) continue;
    const int x = m.x(i) + o[0], y = m.y(i) + o[1];
    if (!m.dentro(x, y)) continue;
    const int j = x + y * m.L;
    if (percorribile(m, j) && (k < 3 || m.scacchi(j, meta) <= lontano)) return j;
  }
  return i;
}

void pascola(Mondo& m, Animale& a, float muso, float quota_giorno) {
  const int i = a.cella;
  const float cap = capienza(a.t);
  float spazio = cap - a.energia;
  if (spazio <= .02f || !terra(m, i)) return;
  const float bocca = quota_giorno / PASSI;                     // nutrienti ingeribili in un passo
  float presi = 0, resa = 0;
  if (a.t.dieta > .3f) {
    if (m.carogna[i] > .01f) { const float q = std::min(m.carogna[i], bocca * 1.5f); m.carogna[i] -= q; m.lettiera[i] += q; incontra(m, Legami::Carogna, a.specie, -1); resa += q * ENERGIA * 3.2f * a.t.dieta; }
    if (m.arvicole[i] && resa < spazio) {
      Caso c = caso(m, Uso::Caccia, a.id * 8ull + std::uint64_t(a.eta));
      if (c.prova(limita(.10f * float(m.arvicole[i]) * a.t.dieta * (.5f + a.t.fiuto) * limita(1.6f / a.t.massa, .3f, 1)))) { --m.arvicole[i]; resa += .82f; a.atto = Atto::Caccia; }
    }
  }
  if (m.frutti[i] && resa < spazio && a.t.massa * bocca > .02f) { --m.frutti[i]; presi += N_FRUTTO; resa += N_FRUTTO * ENERGIA * 1.5f; incontra(m, Legami::Frutti, a.specie, Quercia); }
  const float erbivoro = std::max(.02f, 1 - a.t.dieta * (.75f + .35f * a.t.dieta));
  if (a.t.dieta < .7f && resa < spazio) {
    const float effi = (m.albero[i] ? .78f + .4f * muso : 1.12f - .4f * muso) * erbivoro;
    const float vuole = std::min(bocca, (spazio - resa) / (ENERGIA * effi));
    float f = std::min(vuole, std::max(0.f, m.erba[i] - .03f) * .55f);
    if (f > 0) { if (a.cella == a.orma[0]) incontra(m, Legami::Erba, a.specie, -1); m.erba[i] -= f; presi += f; resa += f * ENERGIA * effi; }
    // germogli: i brucatori di taglia li preferiscono all'erba magra
    if (m.albero[i] && m.vigore[i] < 70 && a.t.massa > .7f && muso > .3f && resa < spazio && (m.erba[i] < .12f || (m.giorno + a.id) % 3 == 0)) {
      const int n = std::min<int>(m.vigore[i], 1 + (m.erba[i] < .12f));
      incontra(m, Legami::Germogli, a.specie, m.albero[i]);
      m.vigore[i] = std::uint8_t(m.vigore[i] - n); presi += N_ALBERO * float(n) / 255; resa += N_ALBERO * float(n) / 255 * ENERGIA * 1.4f;
      if (!m.vigore[i]) { m.albero[i] = 0; m.eta_albero[i] = 0; }
    }
    if (m.fiore[i].vivo && a.t.massa > .7f && m.erba[i] < .15f) { if (!m.in_prova) incontra(m, Legami::Fiori, a.specie, m.fiore[i].ramo); if (m.fiore[i].salute > .34f) { m.fiore[i].salute -= .34f; m.fiore[i].bocciolo = 0; } else { m.lettiera[i] += N_FIORE; m.fiore[i] = Fiore{}; } }      // il morso toglie il fiore, non sempre la radice
  }
  a.energia = std::min(cap, a.energia + resa);
  const float tiene = std::min(presi * TRATTIENE, std::max(0.f, a.t.massa * 1.2f - a.riserva));
  a.riserva += tiene;
  m.minerale[i] += (presi - tiene) * .5f; m.lettiera[i] += (presi - tiene) * .5f;      // urina subito disponibile, sterco da decomporre
}

bool assale(Mondo& m, Banco& b, size_t k, size_t q, int passo) {
  Animale &a = m.animali[k], &p = m.animali[q];
  Caso c = caso(m, Uso::Caccia, a.id * 64ull + std::uint64_t(passo));
  const float locale = qui(m.locale.caccia, p.cella); if (locale < 1 && !c.prova(locale)) return false;
  // il branco: chi insegue la stessa preda a due celle o meno
  float fa = forza(m, a);
  std::vector<size_t> branco{k};
  if (a.t.gregario > .4f) disco(m, p.cella, 2, [&](int j) { for (int z = b.testa[size_t(j)]; z >= 0; z = b.segue[size_t(z)]) { const Animale& w = m.animali[size_t(z)]; if (size_t(z) != k && w.vivo && w.specie == a.specie && branco.size() < 7) { fa += forza(m, w) * (b.preda[size_t(z)] == int(q) ? 1 : .55f); branco.push_back(size_t(z)); } } });
  const int i = p.cella;
  // Prima bisogna raggiungerla: velocità, sorpresa, copertura, mimetismo.
  const float chiaro = valore(p.g, CHIARO), fondo = m.neve[i] > .3f ? .95f : m.albero[i] ? .28f : .52f, visibile = limita(std::abs(chiaro - fondo) * 1.6f);
  float fuga = .34f + .17f * (p.t.passo * p.salute - a.t.passo) + .26f * p.t.prudente - .16f * a.t.fiuto - .15f * visibile + (m.albero[i] ? .07f : 0) - .05f * float(branco.size() - 1);
  if (m.specie[size_t(p.specie)].piano == 5 && m.dacqua[i] <= 1) fuga += .25f;       // il castoro si tuffa
  if (p.villaggio >= 0) {
    const Villaggio& v = m.villaggi[size_t(p.villaggio)];
    if (m.terra_di[i] == p.villaggio) fuga += .24f + ((v.noto >> PALIZZATA) & 1 ? .22f : 0) + .05f * std::min(4.f, float(v.case_));
  }
  if (c.prova(limita(locale > 1 ? fuga / locale : fuga, .05f, .95f))) { p.atto = Atto::Fugge; return false; }
  const float r = fa / std::max(.05f, forza(m, p));                 // soglie di SimLife 1.03: 2 e 8
  if (r < 2) return false;
  if (r < 8 && !c.prova(limita(.26f + .095f * r) * limita(m.regole.predazione / 100, 0, 2) * std::max(1.f, locale))) { a.salute = limita(a.salute - .22f / r, .05f, 1); p.salute = limita(p.salute - .05f * r, .05f, 1); return false; }
  float carne = 8.5f * p.t.massa * cresciuto(p);
  incontra(m, Legami::Preda, a.specie, p.specie);
  muore(m, p, 2);
  const float totale = carne;
  for (const size_t z : branco) { Animale& w = m.animali[z]; const float s = std::min(capienza(w.t) - w.energia, totale / float(branco.size()) * 1.15f); if (s > 0) { w.energia += std::min(s, carne); carne = std::max(0.f, carne - s); } b.preda[z] = -1; w.atto = Atto::Caccia; }
  return true;
}
}  // namespace

// La regione non è un'isola: quando una specie del luogo sta per sparire, un piccolo gruppo può entrare dai margini
// (effetto soccorso, Brown e Kodric-Brown 1977). Si spegne con la legge «Arrivi» e negli esperimenti.
static void arrivi(Mondo& m) {
  static const int POCHI[6] = {24, 14, 10, 4, 4, 5}, GRUPPO[6] = {9, 6, 5, 3, 4, 4};
  for (int s = 0; s < 6 && s < int(m.specie.size()); ++s) {
    int vivi = 0; for (const auto& q : m.specie) if (q.piano == s) vivi += q.viva;
    if (m.specie[size_t(s)].estinta == -2 || vivi >= POCHI[s]) continue;
    Caso c = caso(m, Uso::Evento, 700 + std::uint64_t(s));
    if (!c.prova(.025f * m.regole.migranti / 100)) continue;
    int j = -1;
    for (int q = 0; q < 40 && j < 0; ++q) { const bool lato = c.prova(.36f); const int x = lato ? (c.prova(.5f) ? 1 : m.L - 2) : c.intero(m.L), y = lato ? c.intero(m.A) : (c.prova(.5f) ? 1 : m.A - 2); if (terra(m, x + y * m.L) && percorribile(m, x + y * m.L)) j = x + y * m.L; }
    if (j < 0) continue;
    const float larghi = 1.f; int entrati = 0;
    for (int q = 0; q < GRUPPO[s]; ++q) { const Genoma g = genoma_base(s, c, larghi); if (Animale* a = nuovo_animale(m, s, j, &g, nullptr)) { a->eta = std::int16_t(a->t.maturita * (1 + c.uno())); a->energia = capienza(a->t) * .8f; a->femmina = std::uint8_t(q & 1); ++entrati; } }
    if (entrati) { sgombera(m); annota(m, Fatto::Intervento, j, std::to_string(entrati) + " " + m.specie[size_t(s)].latino + " entrano dai margini della regione."); }
  }
}

void giorno_animali(Mondo& m) {
  thread_local Banco b;
  const size_t n = m.animali.size();
  b.testa.assign(size_t(m.N), -1); b.segue.assign(n, -1); b.meta.assign(n, 0); b.preda.assign(n, -1); b.passi.assign(n, 0);
  tracce(m, b);
  indicizza(m, b);

  // 1. corpo: età, spesa energetica, malattia
  for (size_t k = 0; k < n; ++k) {
    Animale& a = m.animali[k];
    if (!a.vivo) continue;
    ++a.eta;
    cresce(a, m.regole.ontogenesi / 100);
    a.orma[0] = a.cella;
    const float t = temperatura(m, a.cella), mt = std::pow(a.t.massa * cresciuto(a), .75f);
    float spesa = .25f * mt * a.t.metabolismo * (1 - .5f * limita((9 - t) / 9));                                  // legge di Kleiber
    spesa += .0085f * std::max(0.f, 7 - t) * (1.15f - a.t.pelo) * std::pow(a.t.massa, .5f) * (a.villaggio >= 0 && a.energia > .5f ? .55f : 1);
    spesa += .010f * std::max(0.f, t - 21) * a.t.pelo * (1.2f - valore(a.g, ORECCHIE));
    spesa += .012f * mt * (valore(a.g, PALCHI) * 2 + a.t.parata);
    if (a.morbo == 2) spesa *= 1.3f;
    a.energia -= spesa;
    if (a.energia > 0) a.salute = limita(a.salute + .03f);
    Caso c = caso(m, Uso::Morbo, a.id);
    if (a.morbo == 1 && ++a.giorni_morbo > 3) { a.morbo = 2; a.giorni_morbo = 0; }
    else if (a.morbo == 2) {
      const Ceppo q = ceppo(m, a.ceppo);
      float letale = .050f * q.virulenza * (1.15f - difesa(m, a, a.ceppo)) * (1.3f - .5f * limita(a.energia / capienza(a.t))) * (1 + a.t.consanguineo);
      if (a.villaggio >= 0) { const Villaggio& v = m.villaggi[size_t(a.villaggio)]; if ((v.noto >> ERBE) & 1) letale *= .55f; }
      a.salute = limita(a.salute - .05f, .15f, 1);
      if (c.prova(letale)) { muore(m, a, 3); continue; }
      if (++a.giorni_morbo > 9) { a.morbo = 3; a.giorni_morbo = 0; a.memoria_ceppo = a.ceppo; }
    } else if (a.morbo == 3 && (a.giorni_morbo += (m.giorno & 1)) > 110) a.morbo = 0;
    if (a.energia <= 0) { muore(m, a, 0); continue; }
    const float vecchio = float(a.eta) / a.t.vita;
    if (vecchio > .8f && c.prova((vecchio - .8f) * .16f)) { muore(m, a, 1); continue; }
    if (!percorribile(m, a.cella)) {                                          // fuoco, acqua o muro sotto le zampe
      int via = -1; vicini(m, a.cella, [&](int j) { if (via < 0 && percorribile(m, j) && terra(m, j)) via = j; });
      if (via < 0) { muore(m, a, 4); continue; }
      a.cella = via;
    }
    if (m.fuoco[a.cella] && c.prova(.5f)) { muore(m, a, 4); continue; }
    const float p = a.t.passo * (.6f + .4f * cresciuto(a)) * (a.morbo == 2 ? .5f : 1) * (m.neve[a.cella] > .4f ? .7f : 1) + (m.usura[a.cella] > 70 ? .5f : 0);
    b.passi[k] = std::clamp(int(p) + int(c.prova(p - std::floor(p))), 1, PASSI);
  }

  // 2. richiami, poi decisioni sullo stato del mattino
  mattino_voci(m, b.paura);
  for (size_t k = 0; k < n; ++k) if (m.animali[k].vivo) decide(m, b, k);

  // 3. quattro passi; i predatori mirano alla posizione corrente della preda
  for (int passo = 0; passo < PASSI; ++passo) {
    const size_t salto = n ? size_t(mescola(m.seme + std::uint64_t(m.giorno) * 8 + std::uint64_t(passo)) % n) : 0;
    for (size_t kk = 0; kk < n; ++kk) {
      const size_t k = (kk + salto) % n;
      Animale& a = m.animali[k];
      if (!a.vivo) continue;
      Caso c = caso(m, Uso::Passo, a.id * 4ull + std::uint64_t(passo));
      int meta = b.meta[k];
      const bool lavora = a.villaggio >= 0 && a.bersaglio >= 0 && meta == a.bersaglio;
      if (lavora && passo >= 2) meta = m.villaggi[size_t(a.villaggio)].cella;     // andata al mattino, ritorno alla sera
      if (b.preda[k] >= 0) {
        const Animale& p = m.animali[size_t(b.preda[k])];
        if (!p.vivo) { b.preda[k] = -1; meta = a.cella; } else meta = p.cella;
      }
      if (passo < b.passi[k] || (b.preda[k] >= 0 && passo < b.passi[k] + 1) || lavora) {
        if (!(lavora && m.scacchi(a.cella, meta) <= (passo >= 2 ? 1 : 0))) {
          const int j = un_passo(m, a.cella, meta, c);
          if (j != a.cella) {
            if (m.x(j) != m.x(a.cella)) a.verso = m.x(j) > m.x(a.cella) ? 1 : -1;
            a.cella = j;
            a.energia -= .005f * a.t.massa;
            if (terra(m, j) && c.prova(a.villaggio >= 0 ? .7f : .12f) && m.usura[j] < 200) ++m.usura[j];
          }
        }
      }
      if (b.preda[k] >= 0 && m.scacchi(a.cella, m.animali[size_t(b.preda[k])].cella) <= 1) { if (assale(m, b, k, size_t(b.preda[k]), passo)) b.meta[k] = a.cella; }
      a.orma[passo + 1] = a.cella;
      if (a.bersaglio != -2 && (!lavora || passo == 1)) pascola(m, a, valore(a.g, MUSO), .30f * std::pow(a.t.massa, .75f));
    }
  }
  for (size_t k = 0; k < n; ++k) if (!m.animali[k].vivo) { auto& a = m.animali[k]; for (int p = 1; p <= PASSI; ++p) if (a.orma[p] == 0) a.orma[p] = a.orma[p - 1]; }

  sera_voci(m);

  // 4. contatti: contagio fra chi condivide cella, dintorni o villaggio
  indicizza(m, b);
  if (m.regole.morbo > 0) {
    std::vector<std::pair<size_t, std::uint8_t>> nuovi;
    for (size_t k = 0; k < n; ++k) {
      const Animale& a = m.animali[k];
      if (!a.vivo || a.morbo != 2) continue;
      const Ceppo q = ceppo(m, a.ceppo);
      Caso c = caso(m, Uso::Morbo, 1000000ull + a.id);
      disco(m, a.cella, 1, [&](int j) {
        for (int z = b.testa[size_t(j)]; z >= 0; z = b.segue[size_t(z)]) {
          const Animale& w = m.animali[size_t(z)];
          if (size_t(z) == k || (w.morbo && w.morbo != 3)) continue;
          const float stretto = w.specie == a.specie ? 1 : m.specie[size_t(w.specie)].piano == m.specie[size_t(a.specie)].piano ? .7f : .10f;
          if (c.prova(limita(.17f * q.contagio * stretto * (1.2f - .75f * difesa(m, w, a.ceppo)) * m.regole.morbo / 100 * qui(m.locale.contagio, w.cella)))) { nuovi.push_back({size_t(z), a.ceppo}); incontra(m, Legami::Contagio, a.specie, w.specie); }
        }
      });
    }
    for (const auto& [z, q] : nuovi) contagia(m, m.animali[z], q);
    // un ceppo nuovo può comparire dove si vive fitti
    Caso c = caso(m, Uso::Morbo, 7);
    if (m.ceppi < 200 && c.prova(.0011f * m.regole.morbo / 100 * float(n) / 1000) && n) {
      const size_t z = size_t(c.intero(int(n)));
      if (m.animali[z].vivo && m.odore[size_t(m.animali[z].specie)][size_t(m.animali[z].cella)] > 1.6f) {
        contagia(m, m.animali[z], ++m.ceppi);
        annota(m, Fatto::Morbo, m.animali[z].cella, "Un morbo sconosciuto compare fra " + m.specie[size_t(m.animali[z].specie)].latino + ".");
      }
    }
  }

  // 5. corteggiamento, gravidanza e nascite
  const int g = m.giorno % GIORNI_ANNO;
  static const int FINO[6] = {60, 54, 52, 50, 48, 56};
  std::vector<std::pair<std::uint32_t, std::uint32_t>> incompatibili;
  for (size_t k = 0; k < n; ++k) {
    if (!m.animali[k].vivo || !m.animali[k].femmina) continue;
    if (m.animali[k].gravida) {
      if (--m.animali[k].gravida) continue;
      Caso c = caso(m, Uso::Nascita, m.animali[k].id * 3ull);
      const float voglia = m.animali[k].t.prole * (.55f + .6f * limita(m.animali[k].energia / capienza(m.animali[k].t)));
      const int figli = std::max(1, int(voglia) + int(c.prova(voglia - std::floor(voglia))));
      for (int f = 0; f < figli; ++f) {
        const Animale madre = m.animali[k];
        if (madre.energia < capienza(madre.t) * .18f) break;
        const Genoma gg = incrocia(m, madre.g, madre.gp, c);
        Animale* q = nuovo_animale(m, madre.specie, madre.cella, &gg, &madre);
        if (!q) break;
        q->padre = madre.idp; q->mestiere = Mestiere::Nessuno;
        if (const Animale* pa = trova(m, madre.idp); pa && pa->natale != madre.natale && pa->natale && madre.natale) {      // genitori nati su terre diverse
          ++m.oggi.miste; bool c1 = true; for (const auto& s : m.passaggi) c1 = c1 && !(s.tipo == Passaggio::Contatto && s.specie == madre.specie && std::minmax(s.a, s.b) == std::minmax(pa->natale, madre.natale));
          if (c1) { m.passaggi.push_back({Passaggio::Contatto, pa->natale, madre.natale, 0, madre.cella, madre.specie, m.giorno}); annota(m, Fatto::Terra, madre.cella, "Primo nato fra " + nome_terra(m.seme, pa->natale) + " e " + nome_terra(m.seme, madre.natale) + " per " + m.specie[size_t(madre.specie)].latino + "."); }
        }
        if (const Animale* pa = trova(m, madre.idp)) for (int z = 0; z < NTRATTI; ++z) if (c.prova(.35f)) q->costume[z] = pa->costume[z];
        const float dote = capienza(q->t) * (.34f + .22f * madre.t.cura), n_dote = std::min(madre.riserva, .04f * q->t.massa);
        q->energia = dote * 1.4f; q->riserva = n_dote; q->salute = limita(1 - .55f * q->t.consanguineo * q->t.consanguineo, .2f, 1);
        Animale& mm = m.animali[k];
        mm.energia -= dote * .62f; mm.riserva -= n_dote; if (mm.figli < 255) ++mm.figli;
        if (!f) m.segni.push_back({madre.cella, Segno::Nascita});
        ++m.oggi.nati; ++m.specie[size_t(madre.specie)].nati; ++m.specie[size_t(madre.specie)].viva;
      }
      m.animali[k].riposo = std::uint8_t(15 + 16 * m.animali[k].t.cura);                 // allattamento e cure: niente nuova gravidanza
      continue;
    }
    Animale& a = m.animali[k];
    if (a.riposo) { --a.riposo; continue; }
    const int piano = m.specie[size_t(a.specie)].piano;
    if (g > FINO[piano] || !adulto(a) || a.energia < capienza(a.t) * .5f || a.morbo == 2) continue;
    Caso c = caso(m, Uso::Nascita, a.id * 5ull + 1);
    float voglia = .20f * limita((a.energia / capienza(a.t) - .42f) / .34f);
    if (a.villaggio >= 0) { const Villaggio& v = m.villaggi[size_t(a.villaggio)]; voglia *= .42f + .58f * limita(1.8f * v.cibo / float(std::max(1, v.abitanti))); }     // dove il granaio è vuoto si aspetta
    if (a.t.dieta > .5f || piano == 5) {                                      // i predatori tengono un territorio: dove sono già in tanti non si riproducono
      int soci = 0;
      disco(m, a.cella, 9, [&](int j) { for (int z = b.testa[size_t(j)]; z >= 0; z = b.segue[size_t(z)]) soci += m.animali[size_t(z)].vivo && m.animali[size_t(z)].specie == a.specie; });
      const float altri = float(std::max(0, soci - 2));
      voglia *= .7f / (1 + .8f * altri + .15f * altri * altri);
    }
    voglia *= 1 - .6f * std::min(1.f, m.regole.ontogenesi / 100) * vecchiaia(a);
    if (!c.prova(voglia)) continue;
    // la femmina sceglie: parata, salute, costumi affini
    float meglio = .20f + .22f * a.t.prudente; int chi = -1;
    disco(m, a.cella, a.t.dieta > .5f ? 14 : a.t.massa > .7f ? 8 : 5, [&](int j) {
      for (int z = b.testa[size_t(j)]; z >= 0; z = b.segue[size_t(z)]) {
        const Animale& w = m.animali[size_t(z)];
        if (w.femmina || w.specie != a.specie || !w.vivo || !adulto(w) || w.morbo == 2 || w.id == a.padre || w.madre == a.id) continue;
        const float punti = .42f * w.t.parata + .30f * w.salute * limita(w.energia / capienza(w.t)) + (a.villaggio >= 0 ? .22f * somiglianza(a, w) + .002f * w.fama : .12f) - .025f * float(m.scacchi(j, a.cella)) + .22f * c.uno() - (w.madre == a.madre && a.madre ? .5f : 0);
        if (punti > meglio) { meglio = punti; chi = z; }
      }
    });
    if (chi < 0) continue;
    Animale& w = m.animali[size_t(chi)];
    a.atto = w.atto = Atto::Corteggia;
    if (a.t.massa > .4f && c.prova(.5f)) m.segni.push_back({a.cella, Segno::Amore});
    const int T = m.specie[size_t(a.specie)].soglia;
    if (T < 255 && distanza_genetica(a.g, w.g) >= T) { incompatibili.push_back({a.id, w.id}); continue; }
    a.gravida = std::uint8_t(5 + 5 * a.t.massa); a.gp = w.g; a.idp = w.id;
    w.energia -= .12f + .2f * w.t.parata; ++w.figli;
    if (a.villaggio >= 0) for (Animale* z : {&a, &w}) {               // i compagni diventano il legame più forte
      const std::uint32_t altro = z == &a ? w.id : a.id;
      Legame* l = std::min_element(z->legame, z->legame + NLEGAMI, [](const Legame& p, const Legame& q) { return p.forza < q.forza; });
      for (auto& q : z->legame) if (q.id == altro) l = &q;
      l->id = altro; l->forza = std::min(5.f, l->forza + 2);
    }
  }
  for (const auto& [x, y] : incompatibili) { const Animale *p = trova(m, x), *q = trova(m, y); if (p && q && p->specie == q->specie) riclassifica(m, *p, *q); }

  // 6. i castori sbarrano i ruscelli: la diga tiene umida la valle per qualche settimana
  for (const auto& a : m.animali) if (a.vivo && m.specie[size_t(a.specie)].piano == 5 && float(a.eta) > a.t.maturita) {
    Caso c = caso(m, Uso::Lavoro, 40000000ull + a.id);
    if (!c.prova(.12f)) continue;
    int rio = -1, tronco = -1;
    disco(m, a.cella, 2, [&](int j) { if (guado(m, j) && rio < 0) rio = j; if (m.albero[j] && m.vigore[j] > 40 && (tronco < 0 || c.prova(.4f))) tronco = j; });
    if (rio < 0 || tronco < 0 || m.diga[rio] > 200) continue;
    const int taglio = std::min<int>(m.vigore[tronco], 30);
    m.vigore[tronco] = std::uint8_t(m.vigore[tronco] - taglio); m.lettiera[tronco] += N_ALBERO * float(taglio) / 255;
    if (!m.vigore[tronco]) { m.albero[tronco] = 0; m.eta_albero[tronco] = 0; }
    m.diga[rio] = std::uint8_t(m.diga[rio] + 45);
  }

  // 7. i morti lasciano l'elenco, le specie senza individui si estinguono
  sgombera(m);
  arrivi(m);
  if (m.giorno % (4 * GIORNI_ANNO) == 0 && m.giorno) aggiorna_prototipi(m);
  if (m.giorno % GIORNI_ANNO == 60) rassegna(m);
}

void sgombera(Mondo& m) {
  std::erase_if(m.animali, [](const Animale& a) { return !a.vivo; });
  for (auto& a : m.animali) if (a.villaggio >= 0 && m.villaggi[size_t(a.villaggio)].finito >= 0) lascia_villaggio(m, a);      // arrivato o nato lo stesso giorno in cui il villaggio finiva
  std::vector<int> conta(m.specie.size(), 0);
  for (const auto& a : m.animali) ++conta[size_t(a.specie)];
  for (size_t k = 0; k < m.specie.size(); ++k) {
    Specie& s = m.specie[k];
    if (s.viva > 0 && !conta[k] && s.estinta == -1) { s.estinta = m.giorno; annota(m, Fatto::Estinzione, -1, s.latino + " si estingue."); }
    if (conta[k] && s.estinta != -1) s.estinta = -1;
    s.viva = conta[k]; s.massimo = std::max(s.massimo, conta[k]);
  }
}

}  // namespace eco
