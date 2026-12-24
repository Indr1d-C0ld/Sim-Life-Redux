// Clima, ciclo dei nutrienti, erba, alberi, fuoco, fiori, bombi e arvicole.
#include "interno.hpp"

namespace eco {

float temperatura(const Mondo& m, int i) {
  return m.clima.temperatura - 24 * std::max(0.f, m.quota[i] - .36f) + (m.dacqua[i] < 3 ? (m.clima.temperatura < 8 ? 1.2f : -1.2f) : 0) + (m.locale.calore.empty() ? 0.f : m.locale.calore[size_t(i)]);
}

void giorno_clima(Mondo& m) {
  Caso c = caso(m, Uso::Clima);
  Clima& k = m.clima;
  const float anno = float(m.giorno % GIORNI_ANNO);
  const float base = 11.5f + 11.5f * mat::cos(6.2831853f * (anno - 44) / GIORNI_ANNO) + m.regole.calore + m.geo.calore + k.anomalia;
  k.anomalia *= .955f;
  k.temperatura += .35f * (base + 3.2f * c.normale() - k.temperatura);
  k.direzione += .5f * c.normale() * .6f;
  k.vento = limita(k.vento * .8f + .2f * c.uno() + (k.cielo == 3 ? .15f : 0), .05f, 1);
  if (--k.resta <= 0) {
    const float r = c.uno() * 100, umida = (stagione(m.giorno) == 1 ? 27.f : 40.f) * limita(m.regole.pioggia / 100, 0, 2.2f);
    if (r < umida) k.cielo = k.temperatura < 1.5f ? 4 : (r < umida * (stagione(m.giorno) == 1 ? .42f : .16f) ? 3 : 2);
    else k.cielo = r < umida + (100 - umida) * .42f ? 1 : 0;
    k.resta = k.cielo == 0 ? 2 + c.intero(5) : k.cielo == 3 ? 1 + c.intero(2) : 1 + c.intero(4);
  }
  if (k.cielo == 2 && k.temperatura < 0) k.cielo = 4;
  if (k.cielo == 4 && k.temperatura > 3) k.cielo = 2;
  const float misura_pioggia[5] = {0, .08f, 1.35f, 2.6f, 1.1f};
  k.pioggia = misura_pioggia[k.cielo] * (.7f + .6f * c.uno()) * m.regole.pioggia / 100 * (1 - .22f * m.geo.gelo);      // il freddo globale porta aria secca
}

void giorno_suolo(Mondo& m) {
  for (int i = 0; i < m.N; ++i) {
    const float pioggia = m.clima.pioggia * qui(m.locale.pioggia, i), crescita = m.regole.crescita / 100 * qui(m.locale.crescita, i);
    if (!terra(m, i)) { m.umido[i] = 1; if (m.diga[i]) { --m.diga[i]; disco(m, i, 3, [&](int j) { if (terra(m, j)) m.umido[j] = std::min(1.f, m.umido[j] + .05f); }); } continue; }
    const float t = temperatura(m, i), caldo = limita((t + 2) / 26);
    // acqua: pioggia o neve, disgelo, falda vicino alle rive, drenaggio in pendenza
    float acqua = pioggia;
    if (t < .5f) { m.neve[i] = std::min(1.f, m.neve[i] + pioggia * .16f); acqua *= .1f; }
    if (t > 1 && m.neve[i] > 0) { const float s = std::min(m.neve[i], .035f * (t - 1) + .02f * pioggia); m.neve[i] -= s; acqua += s * 3.2f; }
    float u = m.umido[i];
    const float riva = m.dacqua[i] < 5 ? .011f * float(5 - m.dacqua[i]) : 0;
    u += acqua * .066f * (1 + .5f * m.quota[i]) + riva * (1 - u) * 2.f + .004f * std::min(6.f, mat::log2(m.flusso[i])) * (1 - u);
    u -= u * (.030f + .040f * caldo) + (m.albero[i] ? .0025f * float(m.vigore[i]) / 255 : 0);
    m.umido[i] = limita(u); m.fresco[i] += (m.umido[i] - m.fresco[i]) * .03f;
    if (m.diga[i]) --m.diga[i];
    // decomposizione: lettiera → humus e minerale, humus → minerale
    const float rapido = caldo * (.15f + .85f * m.umido[i]);
    const float marcia = m.lettiera[i] * .075f * rapido, rilascio = m.humus[i] * .034f * rapido;
    m.lettiera[i] -= marcia;
    m.humus[i] += marcia * .45f - rilascio;
    m.minerale[i] += rilascio + marcia * .55f;
    if (m.carogna[i] > 0) { const float s = m.carogna[i] < .02f ? m.carogna[i] : m.carogna[i] * .16f; m.carogna[i] -= s; m.lettiera[i] += s; }
    if (m.usura[i] > 0 && (m.giorno + i) % 5 == 0 && m.usura[i] < 250) --m.usura[i];
    if (m.cenere[i]) { --m.cenere[i]; continue; }
    if (m.fuoco[i]) continue;
    // erba
    const Edificio* e = m.opera[i] >= 0 ? &m.opere[size_t(m.opera[i])] : nullptr;
    const float cop = m.albero[i] ? 1 - .62f * float(m.vigore[i]) / 255 : 1;
    const float tetto = (e && !e->rudere ? .12f : 1.f) * cop * (m.muro[i] ? 0 : 1) * limita(1.5f - m.quota[i] * 1.35f + .35f, .05f, 1) * (1 - .55f * limita((float(m.usura[i]) - 40) / 100));
    const float luce = limita((t + 1.5f) / 14) * limita(1 - m.neve[i] * 4) * limita(1.6f - std::max(0.f, t - 27) * .12f);
    const float f = m.erba[i];
    float d = (.030f + .17f * f) * std::max(0.f, 1 - f / std::max(.05f, tetto)) * luce * limita(m.umido[i] * 1.5f - .12f) * crescita;
    d = std::min(d, m.minerale[i] * .5f);
    d -= f * (.045f * limita(.22f - m.umido[i], 0, .22f) / .22f + (t < 0 ? .006f : .0015f)) + std::max(0.f, f - tetto) * .1f;
    if (d > 0) m.minerale[i] -= d; else { d = std::max(d, -f); m.lettiera[i] -= d; }
    m.erba[i] = f + d;
  }
}

// ---------------------------------------------------------------- alberi
struct Nicchia { float umido, l_umido, temp, l_temp, quota_max, cresce, vita; int seme; float lontano; };
static const Nicchia NICCHIE[NALBERI] = {
  {}, {.52f, .26f, .42f, .20f, .62f, .75f, 6000, 5, 9.f},      // quercia: ghiande, portate lontano da ghiandaie e scoiattoli
  {.38f, .30f, .62f, .24f, .84f, .95f, 5000, 7, 5.f},          // pino: versanti, freddo, suoli magri
  {.50f, .34f, .52f, .26f, .74f, 1.6f, 2600, 14, 7.f},          // betulla: pioniera, vita breve
  {.82f, .20f, .34f, .18f, .50f, 1.25f, 3000, 8, 4.f},         // salice: rive e bassure
};
float idoneita(const Mondo& m, int a, int i) {
  const Nicchia& k = NICCHIE[a];
  if (!terra(m, i) || m.quota[i] > k.quota_max || m.muro[i]) return 0;
  return maschera(m.fresco[i], k.umido, k.l_umido) * maschera(m.quota[i], k.temp, k.l_temp + .1f);
}

static void cade(Mondo& m, int i) {               // l'albero muore: la biomassa torna lettiera
  m.lettiera[i] += N_ALBERO * float(m.vigore[i]) / 255;
  m.albero[i] = m.vigore[i] = 0; m.eta_albero[i] = 0;
}
void ripulisci_flora(Mondo& m, int i) {
  if (m.albero[i]) cade(m, i);
  if (m.fiore[i].vivo) { m.lettiera[i] += N_FIORE; m.fiore[i] = Fiore{}; }
  if (m.seme_fiore[i].vivo) m.seme_fiore[i] = SemeFiore{};
  if (m.frutti[i]) { m.lettiera[i] += N_FRUTTO * float(m.frutti[i]); m.frutti[i] = 0; }
}

void giorno_alberi(Mondo& m) {
  const int g = m.giorno % GIORNI_ANNO;
  for (int i = 0; i < m.N; ++i) {
    // I frutti a terra marciscono, qualcuno germina a primavera.
    if (m.frutti[i] && !m.albero[i] && (m.giorno + i) % 9 == 0) { --m.frutti[i]; m.lettiera[i] += N_FRUTTO; }
    if (!m.albero[i]) continue;
    const float crescita = m.regole.crescita / 100 * qui(m.locale.crescita, i);
    const Nicchia& k = NICCHIE[m.albero[i]];
    Caso c = caso(m, Uso::Alberi, std::uint64_t(i));
    if (m.eta_albero[i] < 65000) ++m.eta_albero[i];
    const float sta = idoneita(m, m.albero[i], i), t = temperatura(m, i);
    if (t > 5 && m.vigore[i] < 255 && !m.cenere[i]) {
      // ombra dei vicini più alti
      int alti = 0;
      if (m.vigore[i] < 90) vicini(m, i, [&](int j) { alti += m.albero[j] && m.vigore[j] > 150; });
      const float passo = 1.9f * k.cresce * (.12f + sta) * crescita * (1 - .085f * float(alti)) * (1.1f - .6f * float(m.vigore[i]) / 255) * (m.vigore[i] < 70 ? 2.2f : 1);
      int n = int(passo); n += c.prova(passo - float(n));
      if (n) { n = std::min(n, 255 - m.vigore[i]); const float serve = N_ALBERO * float(n) / 255; if (m.minerale[i] > serve) { m.minerale[i] -= serve; m.vigore[i] = std::uint8_t(m.vigore[i] + n); } }
    }
    const float rischio = .00004f + (sta < .10f ? .012f : 0) + (float(m.eta_albero[i]) > k.vita ? .010f : 0) + (m.umido[i] < .06f ? .008f : 0);
    if (c.prova(rischio)) { cade(m, i); continue; }
    if (m.vigore[i] > 120 && g >= 62 && g < 88) {              // autunno: semi e frutti
      if (m.albero[i] == Quercia && c.prova(.05f) && m.frutti[i] < 4 && m.minerale[i] > N_FRUTTO) { m.minerale[i] -= N_FRUTTO; ++m.frutti[i]; }
      if (c.prova(.020f * float(k.seme))) {
        const float raggio = k.lontano * (.25f + 1.4f * c.uno() * c.uno()), a = c.uno() * 6.2831853f + (m.albero[i] != Quercia ? m.clima.direzione * .2f : 0);
        const int x = m.x(i) + int(std::lround(raggio * mat::cos(a))), y = m.y(i) + int(std::lround(raggio * mat::sin(a)));
        if (!m.dentro(x, y)) continue;
        const int j = x + y * m.L;
        if (m.albero[j] || m.opera[j] >= 0 || m.muro[j] || !terra(m, j) || m.usura[j] > 60) continue;
        int folti = 0; vicini(m, j, [&](int q) { folti += m.albero[q] != 0; });
        if (!c.prova(idoneita(m, m.albero[i], j) * (1 - .55f * m.erba[j]) * (folti > 5 ? .12f : 1) * .8f)) continue;
        const float serve = N_ALBERO * 6 / 255;
        if (m.minerale[j] < serve) continue;
        m.minerale[j] -= serve;
        if (m.fiore[j].vivo) { m.lettiera[j] += N_FIORE; m.fiore[j] = Fiore{}; }
        m.albero[j] = m.albero[i]; m.vigore[j] = 6; m.eta_albero[j] = 0;
      }
    }
  }
  // Il vento porta semi di betulla e pino anche dove il bosco è scomparso.
  if (g >= 62 && g < 88) {
    Caso c = caso(m, Uso::Semi);
    for (int k = 0; k < 6; ++k) {
      const int j = c.intero(m.N), a = c.prova(.65f) ? Betulla : Pino;
      if (m.albero[j] || m.opera[j] >= 0 || !terra(m, j) || !c.prova(idoneita(m, a, j)) || m.minerale[j] < N_ALBERO * 6 / 255) continue;
      m.minerale[j] -= N_ALBERO * 6 / 255; m.albero[j] = std::uint8_t(a); m.vigore[j] = 6; m.eta_albero[j] = 0;
      if (m.fiore[j].vivo) { m.lettiera[j] += N_FIORE; m.fiore[j] = Fiore{}; }
    }
  }
}

// ---------------------------------------------------------------- fuoco
void giorno_fuoco(Mondo& m) {
  Caso c = caso(m, Uso::Fuoco);
  if (m.clima.cielo == 3 && c.prova(.30f)) {                 // fulmine
    const int i = c.intero(m.N);
    if (terra(m, i) && m.albero[i] && m.umido[i] < .42f && !m.fuoco[i]) { m.fuoco[i] = 3; annota(m, Fatto::Fuoco, i, "Un fulmine incendia il bosco."); }
  }
  std::vector<int> nuovi;
  for (int i = 0; i < m.N; ++i) {
    if (!m.fuoco[i]) continue;
    const bool forte = m.clima.pioggia * qui(m.locale.pioggia, i) > 1;
    vicini(m, i, [&](int j) {
      if (!terra(m, j) || m.fuoco[j] || m.cenere[j] || m.muro[j]) return;
      const float esca = .30f * m.erba[j] + .35f * m.lettiera[j] + (m.albero[j] ? .30f + (m.albero[j] == Pino ? .15f : 0) : 0);
      if (c.prova(limita(esca * (1.05f - m.umido[j] * 1.75f) * (.55f + m.clima.vento)) * (forte ? .25f : 1))) nuovi.push_back(j);
    });
    if (--m.fuoco[i] == 0) {
      ripulisci_flora(m, i);
      m.minerale[i] += m.erba[i] + m.lettiera[i] * .85f; m.lettiera[i] *= .15f; m.erba[i] = 0;
      m.cenere[i] = 14; m.arvicole[i] = 0;
      if (m.opera[i] >= 0) m.opere[size_t(m.opera[i])].integro -= .7f;
    }
  }
  for (const int j : nuovi) if (!m.fuoco[j]) m.fuoco[j] = 2;
}

// ---------------------------------------------------------------- fiori diploidi e bombi
namespace {
int colore(const Fiore& p) { return std::max(p.cromo[0] & 3, p.cromo[1] & 3) % 3; }      // viola domina su oro, oro su bianco
bool tollera(const std::uint8_t c[2]) { return ((c[0] | c[1]) >> 3) & 1; }
int apre(const std::uint8_t c[2]) { return 3 + 6 * (((c[0] >> 4) & 3) + ((c[1] >> 4) & 3)); }
int quanto(const std::uint8_t c[2]) { return 1 + ((c[0] >> 6) & 3) + ((c[1] >> 6) & 3); }
// Due gruppi di associazione da quattro bit. Entro ciascuno la ricombinazione segue la regola «incrocio».
std::uint8_t gamete(const std::uint8_t f[2], float incrocio, float mutazione, Caso& c) {
  std::uint8_t g = 0;
  for (int gruppo = 0; gruppo < 2; ++gruppo) {
    int filo = int(c.u32() >> 31);
    const bool scambia = c.prova(incrocio / 100);
    for (int parte = 0; parte < 2; ++parte) {
      if (parte && scambia) filo ^= 1;
      const int bit = gruppo * 4 + parte * 2, largo = 3;
      int v = (f[filo] >> bit) & largo;
      if (c.prova(mutazione / 100)) v = c.intero(4);
      if (bit == 0) v %= 3;
      g = std::uint8_t(g | (v << bit));
    }
  }
  return g;
}
}  // namespace

void giorno_fiori(Mondo& m) {
  const int g = m.giorno % GIORNI_ANNO;
  for (int i = 0; i < m.N; ++i) {
    Fiore& p = m.fiore[i];
    SemeFiore& b = m.seme_fiore[i];
    if (!p.vivo && !b.vivo) continue;
    Caso c = caso(m, Uso::Fiori, std::uint64_t(i));
    const float t = temperatura(m, i);
    if (p.vivo) {
      ++p.eta;
      const bool tol = tollera(p.cromo);
      const float sete = std::max(0.f, (tol ? .13f : .27f) - m.umido[i]);
      p.salute = limita(p.salute + .03f * limita((t - 2) / 16) * (tol ? .74f : 1) * (m.albero[i] ? .45f : 1) - .9f * sete * sete * 4 - .004f - .0012f * float(quanto(p.cromo)) - (m.neve[i] > .3f ? .004f : 0));
      if (p.salute <= 0 || p.eta > 280 || (m.usura[i] > 120)) { m.lettiera[i] += N_FIORE; p = Fiore{}; continue; }
      const int da = apre(p.cromo);
      p.bocciolo = std::uint8_t(p.eta < 14 || p.salute < .4f || t < 4 ? 0 : g < da - 4 || g >= da + 26 ? 0 : g < da ? 1 : 2);
      if (p.bocciolo == 2) p.nettare = std::uint8_t(std::min(12, p.nettare + quanto(p.cromo))); else p.nettare = p.visite = 0;
      // senza bombi resta una piccola quota di impollinazione locale dal vento
      if (p.bocciolo == 2 && c.prova(.018f)) {
        int q[8], n = 0;
        vicini(m, i, [&](int j) { if (m.fiore[j].vivo && m.fiore[j].bocciolo == 2) q[n++] = j; });
        if (n) {
          const Fiore& z = m.fiore[q[c.intero(n)]];
          const int x = m.x(i) + c.intero(5) - 2, y = m.y(i) + c.intero(5) - 2, j = x + y * m.L;
          if (m.dentro(x, y) && terra(m, j) && !m.seme_fiore[j].vivo) {
            SemeFiore& s = m.seme_fiore[j];
            s.vivo = 1; s.attesa = 0; s.gen = std::uint16_t(std::max(p.gen, z.gen) + 1); s.madre = p.id; s.padre = z.id;
            s.cromo[0] = gamete(p.cromo, m.regole.incrocio, m.regole.mutazione, c); s.cromo[1] = gamete(z.cromo, m.regole.incrocio, m.regole.mutazione, c);
          }
        }
      }
    }
    if (b.vivo) {
      if (++b.attesa > 200) { b = SemeFiore{}; continue; }
      if (!p.vivo && g < 46 && t > 5 && !m.cenere[i] && m.opera[i] < 0 && m.usura[i] < 90 && m.minerale[i] > N_FIORE && m.umido[i] > (tollera(b.cromo) ? .12f : .26f) && c.prova(.10f * (1 - .55f * m.erba[i]) * (m.albero[i] && m.vigore[i] > 120 ? .25f : 1))) {
        m.minerale[i] -= N_FIORE;
        p = Fiore{}; p.vivo = 1; p.salute = .5f; p.gen = b.gen; p.cromo[0] = b.cromo[0]; p.cromo[1] = b.cromo[1];
        germoglia(m, i, b);
        b = SemeFiore{};
      }
    }
  }
}

void giorno_bombi(Mondo& m) {
  const int g = m.giorno % GIORNI_ANNO;
  const bool volo = m.clima.temperatura > 7 && m.clima.cielo < 2;
  std::vector<int> squadra(m.nidi.size(), 0);
  for (auto& b : m.bombi) {
    ++squadra[size_t(b.nido)];
    for (auto& o : b.orma) o = b.cella;
    Nido& nido = m.nidi[size_t(b.nido)];
    if (!volo || g > 78) { for (auto& o : b.orma) o = nido.cella; b.cella = nido.cella; b.ha = 0; continue; }
    Caso c = caso(m, Uso::Bombi, b.id);
    for (int passo = 0; passo < PASSI; ++passo) {
      const int i = b.cella;
      int meta = -1; float meglio = -1e9f;
      if (b.carico >= 16 || m.scacchi(i, nido.cella) > 11) meta = nido.cella;
      else for (int v = std::max(0, m.y(i) - 4); v <= std::min(m.A - 1, m.y(i) + 4); ++v) for (int u = std::max(0, m.x(i) - 4); u <= std::min(m.L - 1, m.x(i) + 4); ++u) {
        const Fiore& p = m.fiore[u + v * m.L];
        if (!p.vivo || p.bocciolo != 2 || !p.nettare) continue;
        const float punti = float(p.nettare) * .24f - .8f * float(m.scacchi(i, u + v * m.L)) + (b.ha && colore(p) == b.col ? 1.5f : 0) + c.uno();   // costanza floreale
        if (punti > meglio) { meglio = punti; meta = u + v * m.L; }
      }
      int dove = i;
      if (meta < 0) { const int d = c.intero(9), x = m.x(i) + 2 * DX[d], y = m.y(i) + 2 * DY[d]; if (m.dentro(x, y)) dove = x + y * m.L; }
      else { const int sx = std::clamp(m.x(meta) - m.x(i), -3, 3), sy = std::clamp(m.y(meta) - m.y(i), -3, 3); dove = i + sx + sy * m.L; }
      b.cella = dove;
      b.orma[passo + 1] = b.cella;
      if (dove == nido.cella && b.carico) { nido.miele += float(b.carico); b.carico = 0; }
      Fiore& p = m.fiore[dove];
      if (dove != meta || !p.vivo || p.bocciolo != 2 || !p.nettare) continue;
      const int presi = std::min<int>(6, p.nettare); p.nettare = std::uint8_t(p.nettare - presi); b.carico = std::uint8_t(b.carico + presi);
      if (p.visite < 255) ++p.visite;
      if (!m.in_prova) incontra(m, Legami::Visita, -1, p.ramo);
      if (b.ha && c.prova(.65f)) {                              // polline depositato: il seme cade poco lontano
        const int x = m.x(dove) + c.intero(7) - 3, y = m.y(dove) + c.intero(7) - 3, j = x + y * m.L;
        if (m.dentro(x, y) && terra(m, j) && !m.seme_fiore[j].vivo) {
          SemeFiore& s = m.seme_fiore[j];
          s.vivo = 1; s.attesa = 0; s.gen = std::uint16_t(p.gen + 1); s.cromo[0] = gamete(p.cromo, m.regole.incrocio, m.regole.mutazione, c); s.cromo[1] = b.polline; s.madre = p.id; s.padre = b.donatore;
          if (!m.in_prova) if (const Pianta* d = pianta(m, b.donatore)) incontra(m, Legami::Polline, d->ramo, p.ramo);
        }
      }
      b.polline = gamete(p.cromo, m.regole.incrocio, 0, c); b.col = std::uint8_t(colore(p)); b.ha = 1; b.donatore = p.id;
    }
  }
  // le colonie crescono in primavera ed estate, d'inverno consumano le scorte
  for (size_t k = 0; k < m.nidi.size(); ++k) {
    Nido& n = m.nidi[k];
    if (!n.vivo) continue;
    n.miele = std::max(0.f, n.miele - .10f * float(squadra[k]) - .05f);
    Caso c = caso(m, Uso::Bombi, 5000 + k);
    const int tetto = int(std::lround(9 * m.regole.bombi / 100)) + (n.arnia >= 0 ? 2 : 0);
    if (g < 74 && n.miele > 14 && squadra[k] < tetto && c.prova(.25f)) {
      n.miele -= 7;
      Bombo b; b.id = ++m.uid_bombo; b.nido = std::int16_t(k); b.cella = n.cella; for (auto& o : b.orma) o = b.cella;
      m.bombi.push_back(b); ++squadra[k];
    }
    if ((g > 78 && squadra[k] > 2 && c.prova(.12f)) || squadra[k] > tetto || (n.miele <= 0 && squadra[k] > 1 && c.prova(.05f)))
      for (size_t j = 0; j < m.bombi.size(); ++j) if (m.bombi[j].nido == std::int16_t(k)) { m.bombi.erase(m.bombi.begin() + std::ptrdiff_t(j)); break; }
    if (g == 6 && squadra[k] == 0 && tetto > 0) { Bombo b; b.id = ++m.uid_bombo; b.nido = std::int16_t(k); b.cella = n.cella; for (auto& o : b.orma) o = b.cella; n.miele = std::max(n.miele, 12.f); m.bombi.push_back(b); }
  }
}

void giorno_arvicole(Mondo& m) {
  for (int i = 0; i < m.N; ++i) {
    const int n = m.arvicole[i];
    if (!n) continue;
    if (!terra(m, i) || m.fuoco[i]) { m.arvicole[i] = 0; continue; }
    Caso c = caso(m, Uso::Arvicole, std::uint64_t(i));
    const float serve = .0012f * float(n), preso = std::min(serve, m.erba[i]);
    m.erba[i] -= preso; m.lettiera[i] += preso;
    if (preso < serve || c.prova(m.neve[i] > .25f ? .030f : .010f)) --m.arvicole[i];
    else if (temperatura(m, i) > 3 && c.prova(.075f * float(n) * (1 - float(n) / 8) * (.4f + m.umido[i]) * limita(m.erba[i] * 2.4f))) {
      int j = i;
      if (n >= 4 || c.prova(.2f)) { const int d = 1 + c.intero(8), x = m.x(i) + DX[d], y = m.y(i) + DY[d]; if (m.dentro(x, y)) j = x + y * m.L; }
      if (terra(m, j) && m.arvicole[j] < 7 && !m.cenere[j] && !m.muro[j]) ++m.arvicole[j];
    }
  }
}

}  // namespace eco
