// Le voci degli animali selvatici. Tre timbri, nessun significato fissato: il senso nasce dall'uso, come nei giochi di segnalazione
// di Lewis (1969) e Skyrms (2010). Chi mente paga in fiducia: gli altri smettono di ascoltarlo.
#include "interno.hpp"

namespace eco {
const char* const NOME_CONTESTO[NCONTESTI] = {"pericolo", "bisogno", "cibo"};
const char* const NOME_TIMBRO[NTIMBRI] = {"trillo", "fischio", "battito"};
namespace {
constexpr int RAGGIO = 7; constexpr float SORDO = .24f, INIZIO = .65f;
thread_local std::vector<Udito> uditi;
struct Quadri {                                 // chi sta in ogni settore: per cercare i vicini senza scorrere tutti
  std::vector<std::vector<int>> s;
  void svuota(const eco::Griglia& m) { s.resize(size_t(m.NSETTORI)); for (auto& v : s) v.clear(); }
  template <class F> void attorno(const eco::Griglia& m, int cella, int r, F f) const {
    for (int y = std::max(0, (m.y(cella) - r) / LATO); y <= std::min(m.SA - 1, (m.y(cella) + r) / LATO); ++y) for (int x = std::max(0, (m.x(cella) - r) / LATO); x <= std::min(m.SL - 1, (m.x(cella) + r) / LATO); ++x) for (const int k : s[size_t(x + y * m.SL)]) f(k);
  }
};
thread_local Quadri bestie, grida;
bool selvatico(const Animale& a) { return a.vivo && a.villaggio < 0; }
void ricorda(Animale& a, std::uint32_t id, float delta) {
  int k = -1; for (int q = 0; q < NCREDITI; ++q) if (a.noto_a[q] == id) k = q;
  if (k < 0) { k = 0; float meno = 9; for (int q = 0; q < NCREDITI; ++q) { const float v = a.noto_a[q] ? std::fabs(float(a.credito[q]) / 100 - INIZIO) : -1; if (v < meno) { meno = v; k = q; } } a.noto_a[k] = id; a.credito[k] = std::uint8_t(INIZIO * 100); }
  a.credito[k] = std::uint8_t(limita(float(a.credito[k]) / 100 + delta) * 100 + .5f);
}
void sposta(std::uint8_t& v, int d) { v = std::uint8_t(std::clamp(int(v) + d, 0, 250)); }
}  // namespace

float fiducia_in(const Animale& a, std::uint32_t id) { for (int q = 0; q < NCREDITI; ++q) if (a.noto_a[q] == id) return float(a.credito[q]) / 100; return INIZIO; }
Contesto senso(const Animale& a, int t) { int c = 0; for (int k = 1; k < NCONTESTI; ++k) if (a.voce[k][t] > a.voce[c][t]) c = k; return Contesto(c); }
float intesa(const Animale& a, const Animale& b) { int n = 0; for (int t = 0; t < NTIMBRI; ++t) n += senso(a, t) == senso(b, t); return float(n) / NTIMBRI; }
const Udito& udito(size_t k) { static const Udito nulla{}; return k < uditi.size() ? uditi[k] : nulla; }

void impara_voce(Mondo& m, Animale& a, const Animale* madre) {
  Caso c = caso(m, Uso::Voci, 9000000ull + a.id);
  if (madre) { std::copy(&madre->voce[0][0], &madre->voce[0][0] + NCONTESTI * NTIMBRI, &a.voce[0][0]); for (auto& r : a.voce) for (auto& v : r) if (c.prova(.08f)) sposta(v, int(c.normale() * 60)); return; }
  // i fondatori di uno stesso luogo partono da abitudini simili: una delle sei corrispondenze possibili
  static const int P[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
  const int zona = int(mescola(std::uint64_t(m.x(a.cella) / 40 + 10 * (m.y(a.cella) / 45)) * 131 + m.seme * 17ull + std::uint64_t(m.specie[size_t(a.specie)].piano)) % 6);
  for (int k = 0; k < NCONTESTI; ++k) for (int t = 0; t < NTIMBRI; ++t) a.voce[k][t] = std::uint8_t(std::clamp(float(P[zona][k] == t ? 130 : 50) + c.normale() * 34, 0.f, 250.f));
}

void mattino_voci(Mondo& m, const std::vector<std::vector<float>>& paura) {
  m.gridi.clear(); uditi.clear();
  const float q = m.regole.voci / 100; if (q <= 0) return;
  bestie.svuota(m); grida.svuota(m); const int n = int(m.animali.size());
  for (int k = 0; k < n; ++k) if (m.animali[size_t(k)].vivo) bestie.s[size_t(m.settore(m.animali[size_t(k)].cella))].push_back(k);
  for (int k = 0; k < n; ++k) {
    Animale& a = m.animali[size_t(k)]; if (!selvatico(a)) continue;
    const float cap = capienza(a.t), loquace = .3f + .7f * a.t.gregario; Caso c = caso(m, Uso::Voci, a.id); int contesto = -1; bool falso = false;
    if (paura[size_t(a.specie)][size_t(a.cella)] > .25f) {
      bool vede = false; bestie.attorno(m, a.cella, int(a.t.vista) + 1, [&](int z) { const Animale& p = m.animali[size_t(z)]; vede = vede || (p.t.dieta > .5f && p.villaggio < 0 && m.distanza(p.cella, a.cella) <= a.t.vista + 1 && preda_di(m, p.t, a.t) > .05f); });
      if (vede) { if (a.spavento < 250) ++a.spavento; if (c.prova(limita(q * .6f * loquace))) contesto = PERICOLO; }
    }
    if (contesto < 0 && a.energia < cap * .30f && c.prova(limita(q * .30f * loquace))) contesto = BISOGNO;
    if (contesto < 0 && a.t.dieta < .62f && m.erba[a.cella] > .42f && c.prova(limita(q * .10f * loquace))) {
      int rivali = 0; bestie.attorno(m, a.cella, 3, [&](int z) { rivali += z != k && m.animali[size_t(z)].specie == a.specie && m.scacchi(m.animali[size_t(z)].cella, a.cella) <= 3; });
      if (rivali) { contesto = CIBO; if (rivali > 1 && a.spavento >= 1 && a.t.cura < .72f && c.prova((.72f - a.t.cura) * 1.5f)) { falso = true; if (a.mentito < 60000) ++a.mentito; } }
    }
    if (contesto < 0) continue;
    int t = 0; const auto& r = a.voce[falso ? PERICOLO : contesto]; for (int z = 1; z < NTIMBRI; ++z) if (r[z] > r[t]) t = z;
    if (c.prova(.03f)) t = c.intero(NTIMBRI);
    a.energia -= .018f; grida.s[size_t(m.settore(a.cella))].push_back(int(m.gridi.size()));
    m.gridi.push_back({a.id, a.cella, a.specie, Contesto(contesto), std::uint8_t(t), std::uint8_t(falso)}); ++m.oggi.gridi; m.oggi.falsi += falso;
    m.segni.push_back({a.cella, falso ? Segno::Inganno : Segno(int(Segno::Trillo) + t)});
  }
  uditi.assign(size_t(n), Udito{}); if (m.gridi.empty()) return;
  for (int k = 0; k < n; ++k) {
    const Animale& a = m.animali[size_t(k)]; if (!selvatico(a)) continue;
    const int piano = m.specie[size_t(a.specie)].piano; Udito& u = uditi[size_t(k)]; float d[3] = {99, 99, 99};
    grida.attorno(m, a.cella, RAGGIO, [&](int z) {
      const Grido& g = m.gridi[size_t(z)]; if (g.chi == a.id || m.specie[size_t(g.specie)].piano != piano) return;
      const float e = m.distanza(g.cella, a.cella); if (e > RAGGIO || (u.n == 3 && e >= d[2])) return;
      int p = u.n < 3 ? u.n++ : 2; while (p > 0 && d[p - 1] > e) { d[p] = d[p - 1]; u.v[p] = u.v[p - 1]; --p; }
      d[p] = e; u.v[p] = {std::int16_t(z), g.cella, senso(a, g.timbro), fiducia_in(a, g.chi)};
    });
  }
}

void sera_voci(Mondo& m) {
  int sentiti = 0, capiti = 0; const size_t n = std::min(uditi.size(), m.animali.size());
  std::vector<std::uint8_t> aiutato(m.gridi.size(), 0);
  for (size_t k = 0; k < n; ++k) {
    const Udito& u = uditi[k]; Animale& a = m.animali[k]; if (!u.n || !a.vivo) continue;
    for (int z = 0; z < u.n; ++z) {
      const Grido& g = m.gridi[size_t(u.v[z].grido)]; const bool ascolta = u.v[z].fede >= SORDO; const int t = g.timbro;
      if (g.falso) {                                // chi è scappato per niente se ne ricorda
        if (ascolta && u.v[z].senso == PERICOLO) { ++m.oggi.sviati; if (a.sviato < 60000) ++a.sviato; ricorda(a, g.chi, -.36f); }
        continue;
      }
      ++sentiti; const bool capito = u.v[z].senso == g.contesto; capiti += capito;
      if (capito) { sposta(a.voce[g.contesto][t], 7); for (int c = 0; c < NCONTESTI; ++c) if (c != g.contesto) sposta(a.voce[c][t], -3); ricorda(a, g.chi, .08f); }
      else { sposta(a.voce[u.v[z].senso][t], -9); sposta(a.voce[g.contesto][t], 8); }
      if (g.contesto == BISOGNO && capito && !aiutato[size_t(u.v[z].grido)] && u.v[z].fede >= .5f && a.t.cura > .38f && a.energia > capienza(a.t) * .6f && a.specie == g.specie) {
        Animale* b = trova(m, g.chi); if (!b || !b->vivo || m.scacchi(b->cella, a.cella) > 5) continue;
        const float dono = std::min(.14f * capienza(a.t), std::max(0.f, capienza(b->t) * .5f - b->energia)); if (dono <= 0) continue;
        a.energia -= dono; b->energia += dono; ricorda(*b, a.id, .12f); if (a.aiuti < 255) ++a.aiuti; aiutato[size_t(u.v[z].grido)] = 1; ++m.oggi.aiuti; m.segni.push_back({b->cella, Segno::Soccorso}); incontra(m, Legami::Soccorso, a.specie, b->specie);
      }
    }
  }
  m.oggi.intesa = sentiti ? float(capiti) / float(sentiti) : m.storia.empty() ? 0 : m.storia.back().intesa;
}
}  // namespace eco
