// Creature scolpite: un corpo fatto di ellissoidi le cui misure vengono dal genoma, illuminato e ridotto a pixel.
// La stessa scultura dà la figura da campo e il ritratto grande.
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <cmath>
#include <cstring>

#include "gra/figure.hpp"

namespace gra {
using eco::limita; using eco::Mestiere;
namespace {
struct V3 { float x = 0, y = 0, z = 0; };
V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
V3 unit(V3 a) { const float l = std::sqrt(dot(a, a)); return l > 1e-6f ? a * (1 / l) : V3{0, 0, 1}; }

enum Tessuto : std::uint8_t { Pelo, Ventre, Naso, Occhio, Riflesso, Orecchio, Corno, Dente, Zoccolo, Veste, Cuoio, Legno, Ferro, Vegetale, Pala, Carta_, PuntaCoda, Cresta, Bianco, Canuto, Osso, Cavo, OColonna, OCosta, OBraccio, OGamba, OCranio };
struct Pezzo { V3 c, u, v, w; Tessuto t; float bias; };                          // u, v, w: assi unitari divisi per il raggio

struct Scultura {
  std::vector<Pezzo> p;
  void ell(V3 c, V3 r, Tessuto t, float bias = 0, V3 ax = {1, 0, 0}) {          // ax: direzione dell'asse x dell'ellissoide
    const V3 a = unit(ax), b = unit(cross(std::fabs(a.z) > .95f ? V3{0, 1, 0} : V3{0, 0, 1}, a)), d = cross(a, b);
    p.push_back({c, a * (1 / r.x), b * (1 / r.y), d * (1 / r.z), t, bias});
  }
  void osso(V3 a, V3 b, float r, Tessuto t, float bias = 0) { const V3 d = b - a; const float l = std::sqrt(dot(d, d)); ell((a + b) * .5f, {l * .5f + r * .75f, r, r}, t, bias, d); }
};
struct Occhiata { V3 dx, su, avanti; };          // assi dello schermo nel corpo
Occhiata occhiata(float giro, float alto) {      // giro 0: profilo destro; 90: di fronte
  const float a = giro * .0174533f, b = alto * .0174533f;
  const V3 dx{std::cos(a), std::sin(a), 0}, oriz{std::sin(a), -std::cos(a), 0};  // oriz: verso l'osservatore
  return {dx, V3{-oriz.x * std::sin(b), -oriz.y * std::sin(b), std::cos(b)}, V3{oriz.x * std::cos(b), oriz.y * std::cos(b), std::sin(b)}};
}

struct Tinte { Rampa pelo; int scarto; Rampa veste; int tono; };

// Colore di un punto della superficie: tessuto, disegno del mantello, luce.
Px tinta(const Aspetto& a, const Tinte& q, Tessuto t, V3 loc, V3 pos, float l, float grana_, bool grande, float H) {
  auto r = [&](Rampa k, float x) { return k.f(limita(x, 0, .999f)); };
  l += (grana_ - .5f) * (grande ? .13f : .05f);
  switch (t) {
    case Naso: return r(PELO_GRIGIO, l * .35f);
    case Occhio: return NERO;
    case Riflesso: return NEVE[7];
    case Orecchio: return r(ROSA, l * 1.1f);
    case Corno: return r(LEGNO, l * .55f + .38f);
    case Dente: return r(CREMA, l * .5f + .55f);
    case Zoccolo: return r(PELO_GRIGIO, l * .4f + .05f);
    case Veste: return q.tono >= 0 ? (l > .60f ? Px(STEMMI.inizio + q.tono) : l > .34f ? OMBRA[3][size_t(STEMMI.inizio + q.tono)] : OMBRA[7][size_t(STEMMI.inizio + q.tono)]) : r(PAGLIA, l * .7f + .1f);
    case Cuoio: return r(LEGNO, l * .7f + .22f);
    case Legno: return r(LEGNO, l * .5f + .45f);
    case Ferro: return r(ROCCIA, l * .5f + .5f);
    case Vegetale: return r(FOGLIA, l * .7f + .2f);
    case Pala: return r(PELO_GRIGIO, l * .45f + ((int(loc.x * 7) + int(loc.y * 7)) & 1 ? .02f : .14f));
    case Carta_: return r(CREMA, l * .6f + .4f);
    case Bianco: return r(CREMA, l * .55f + .42f);
    case Canuto: return r(PELO_GRIGIO, l * .45f + .45f);
    case Osso: return r(CREMA, l * .98f + .04f);
    case Cavo: return PELO_BRUNO[1];
    case OColonna: case OCosta: case OBraccio: case OGamba: case OCranio: { static const Px C[5] = {UI_SERIE + 2, UI_SERIE + 1, UI_SERIE + 3, UI_SERIE + 4, UI_SERIE}; const Px c = C[int(t) - int(OColonna)]; return l > .62f ? c : l > .40f ? OMBRA[2][c] : OMBRA[5][c]; }
    case PuntaCoda: return a.piano == 3 || a.piano == 0 ? r(CREMA, l * .6f + .38f) : r(q.pelo, l * .4f);
    case Cresta: return r(a.parata > .75f ? AUTUNNO : q.pelo, a.parata > .75f ? l * .5f + .4f : l * .5f - .02f);
    case Ventre: return r(CREMA, l * .62f + .26f);
    default: break;
  }
  float x = l * .74f + .10f + float(q.scarto) * .085f;
  if (a.disegno > .30f && a.disegno <= .58f && loc.z < -.38f) return r(CREMA, l * .6f + .28f);                                        // ventre chiaro
  if (a.disegno > .58f && a.disegno <= .80f) { const float m = onde(pos.x * (9 / H) + 31, pos.z * (9 / H) + pos.y * (6 / H) + 7, 91); if (m > .64f) x += a.crescita < .6f || a.chiaro > .5f ? .30f : -.28f; }     // macchie
  if (a.disegno > .80f) { if (std::sin(pos.x * (26 / H) + 1.5f * onde(pos.z * (7 / H), pos.y * (5 / H), 92)) > .35f && loc.z > -.5f) x -= .30f; }      // strisce
  if (a.piano == 2 && a.crescita < .55f) { if (std::fabs(std::fmod(std::fabs(pos.z) * (11 / H), 1.f) - .5f) < .17f) x += .26f; }                    // i piccoli di cinghiale sono rigati
  return r(q.pelo, x);
}

// Le proporzioni di ogni piano corporeo: le usano il corpo vivo e lo scheletro.
struct Piano { float lungo, grosso, gamba, testa, collo, muso; };
const Piano PIANI[6] = {{1.00f, .40f, .40f, .32f, .22f, .22f}, {1.10f, .34f, .86f, .26f, .50f, .30f}, {1.24f, .50f, .46f, .40f, .22f, .52f}, {1.12f, .30f, .54f, .27f, .28f, .36f}, {1.26f, .37f, .74f, .32f, .34f, .42f}, {1.06f, .47f, .22f, .33f, .14f, .24f}};

Scultura quadrupede(const Aspetto& a, Posa p, bool grande) {
  Scultura s; const int k = a.piano;
  Piano b = PIANI[k];
  const float cuc = 1 - a.crescita, folto = 1 + .22f * a.pelo, eta = a.vecchiaia;      // da vecchi il corpo si asciuga e la testa si abbassa
  b.lungo *= 1 - .12f * cuc; b.testa *= 1 + .28f * cuc; b.gamba *= (.62f + .76f * a.zampe) * (1 - .1f * cuc); b.muso *= (.60f + .8f * a.muso) * (1 - .35f * cuc); b.grosso *= folto * (1 - .10f * eta);
  const bool giace = p == Posa::Giace, bruca = p == Posa::Bruca; const int f = p <= Posa::Passo3 ? int(p) : -1;
  const float ciclo = f < 0 ? 0 : float(f) * 1.5708f, salto = f >= 0 && (k == 0) ? std::max(0.f, std::sin(ciclo)) * .22f : f >= 0 ? .025f * std::fabs(std::sin(ciclo)) : 0;
  const float h = giace ? b.grosso * .72f : b.gamba + b.grosso * .62f + salto, L2 = b.lungo * .5f;
  const float inclina = k == 0 && f >= 0 ? (std::sin(ciclo) * .10f) : 0;
  const V3 petto{L2 * .55f, 0, h + inclina}, bacino{-L2 * .55f, 0, h - inclina + (k == 0 ? .06f : 0)};
  s.ell({0, 0, h}, {L2 * 1.02f, b.grosso * .92f, b.grosso}, Pelo);
  s.ell(petto, {b.lungo * .30f, b.grosso * (k == 4 ? 1.02f : .92f), b.grosso * (k == 2 ? 1.16f : 1.05f)}, Pelo);
  s.ell(bacino, {b.lungo * .32f, b.grosso * (k == 0 || k == 5 ? 1.12f : .96f), b.grosso * (k == 0 || k == 5 ? 1.16f : 1.02f)}, Pelo);
  // zampe: due segmenti, con il passo in diagonale
  const float rg = (k == 2 ? .10f : k == 1 ? .070f : k == 0 ? .085f : .085f) * (grande ? 1 : 1.18f);
  for (int z = 0; z < 4; ++z) {
    const bool ant = z < 2; const float y = (z & 1 ? 1.f : -1.f) * b.grosso * .55f, fz = ciclo + ((z == 0 || z == 3) ? 0 : 3.14159f);
    const V3 anca = (ant ? petto : bacino) + V3{ant ? .04f : -.02f, y, -b.grosso * .35f};
    if (giace) { s.osso({anca.x, y * 1.25f, .10f}, {anca.x + .34f, y * 1.3f, .07f}, rg * 1.15f, Pelo, -.05f); continue; }
    const float av = f < 0 ? (ant ? .02f : -.03f) : std::sin(fz) * (k == 0 ? .30f : .24f) * (.6f + b.gamba * .5f), al = f < 0 ? 0 : std::max(0.f, std::cos(fz)) * .16f * (.5f + b.gamba);
    const V3 piede{anca.x + av, y * .95f, al + salto + .03f}, gin{anca.x + av * .45f + (ant ? .04f : -.10f) * b.gamba, y, (anca.z + piede.z) * .52f};
    if (!ant) s.ell(anca + V3{-.02f, 0, .02f}, {b.grosso * .58f, b.grosso * .34f, b.grosso * .68f}, Pelo);
    s.osso(anca, gin, rg * (ant ? 1.25f : 1.45f), Pelo, z & 1 ? 0 : -.0f); s.osso(gin, piede, rg, k == 3 ? Zoccolo : Pelo, -.08f);
    if (k == 1 || k == 2) s.ell(piede + V3{.03f, 0, 0}, {rg * 1.3f, rg * 1.1f, rg}, Zoccolo); else s.ell(piede + V3{.05f, 0, .01f}, {rg * 1.7f, rg * 1.2f, rg}, k == 3 ? Zoccolo : Pelo, -.04f);
  }
  // collo e testa
  const float cz = bruca ? -b.collo * .55f - .16f - b.gamba * .42f : giace ? b.collo * .55f : b.collo * (k == 4 ? .45f : .80f), cx = bruca ? b.collo * .9f + .22f : b.collo * .55f + (k == 2 ? .20f : .08f);
  const V3 nuca = petto + V3{b.lungo * .20f, 0, b.grosso * .28f}, testa = nuca + V3{cx, 0, cz + (k == 0 ? .12f : 0) - (bruca || giace ? 0 : .13f * eta)};
  s.osso(nuca, testa, b.testa * (k == 1 ? .48f : .70f) * (.9f + .15f * a.pelo), Pelo);
  // il sesso si vede da adulti: criniera più piena nei maschi, gola chiara nelle femmine
  if (a.crescita > .8f && !a.femmina && k != 5) { const float cr = (k == 4 ? .29f : k == 3 ? .21f : k == 1 ? .17f : k == 2 ? .25f : .15f) * folto; s.ell(nuca + V3{.01f, 0, .02f}, {cr, cr * 1.12f, cr * 1.18f}, Pelo, -.09f); }
  if (a.crescita > .8f && a.femmina) s.ell(nuca + (testa - nuca) * .32f + V3{b.testa * .34f, 0, -b.testa * .30f}, {b.testa * .42f, b.testa * .46f, b.testa * .58f}, Ventre, .02f);
  const V3 gu = bruca ? unit({.55f, 0, -.85f}) : unit({1, 0, k == 2 ? -.42f : -.22f});                                              // dove guarda il muso
  s.ell(testa, {b.testa * 1.05f, b.testa * .82f, b.testa * .86f}, Pelo, .03f, gu);
  const V3 pm = testa + gu * (b.testa * .72f + b.muso * .5f);
  s.ell(pm, {b.muso * .72f, b.testa * (k == 2 ? .52f : .42f), b.testa * (k == 2 ? .50f : .42f)}, eta > .45f ? Canuto : Pelo, k == 3 ? .05f : .02f, gu);
  if (k == 3 || k == 4 || k == 0) s.ell(pm + V3{0, 0, -b.testa * .20f}, {b.muso * .60f, b.testa * .38f, b.testa * .28f}, Ventre, 0, gu);
  const V3 naso = pm + gu * (b.muso * .66f);
  s.ell(naso + V3{0, 0, .02f}, {k == 2 ? .05f : .06f, k == 2 ? .15f : .07f, k == 2 ? .14f : .06f}, k == 2 ? Orecchio : Naso, 0, gu);
  const V3 lat{0, 1, 0};
  for (const float y : {-1.f, 1.f}) {
    const V3 oc = testa + gu * (b.testa * .48f) + lat * (y * b.testa * .70f) + V3{0, 0, b.testa * .24f}; const float ro = b.testa * (grande ? .17f : .22f) * (1 + .3f * cuc);
    s.ell(oc, {ro, ro, ro}, Occhio); if (grande) s.ell(oc + V3{ro * .35f, y * ro * .72f, ro * .5f}, {ro * .32f, ro * .32f, ro * .32f}, Riflesso);
    // orecchie
    const float lo = (k == 0 ? .30f + .62f * a.orecchie : k == 5 ? .10f + .10f * a.orecchie : k == 1 ? .24f + .22f * a.orecchie : .17f + .26f * a.orecchie) * (k == 0 ? 1 - .25f * cuc : 1);
    const V3 at = testa + V3{-b.testa * .28f, y * b.testa * .52f, b.testa * .62f}, pt = at + V3{k == 0 ? -lo * .38f : -lo * .12f, y * lo * (k == 1 ? .75f : .28f), lo * (k == 1 ? .55f : .92f)};
    const float so = k == 0 ? .085f : k == 5 ? .09f : .10f;
    s.ell((at + pt) * .5f, {lo * .58f, so * 1.15f, so * .62f}, k == 3 ? Pelo : Pelo, -.03f, pt - at); s.ell((at + pt) * .5f + V3{.045f, y * .012f, 0}, {lo * .42f, so * .66f, so * .42f}, Orecchio, 0, pt - at);
    // corna o palchi
    if (a.palchi > .28f && a.crescita > .75f && (!a.femmina || a.palchi > .75f)) {
      const float lp = (a.palchi - .15f) * (k == 1 ? 1.05f : .62f); const V3 b0 = testa + V3{-.02f, y * b.testa * .30f, b.testa * .72f}, b1 = b0 + V3{-lp * .25f, y * lp * .32f, lp * .62f}, b2 = b1 + V3{lp * .22f, y * lp * .10f, lp * .46f};
      const float rc = grande ? .032f : .048f; s.osso(b0, b1, rc, Corno); s.osso(b1, b2, rc * .9f, Corno); s.osso(b1, b1 + V3{-lp * .32f, y * lp * .10f, lp * .26f}, rc * .8f, Corno); if (a.palchi > .55f) s.osso(b0 + (b1 - b0) * .5f, b0 + (b1 - b0) * .5f + V3{lp * .30f, y * .02f, lp * .16f}, rc * .8f, Corno);
    }
    if ((grande && a.zanne > .62f) || (k == 2 && a.crescita > .8f)) { const float lz = (k == 2 ? .16f : .08f) + .12f * a.zanne; const V3 z0 = pm + gu * (b.muso * .35f) + V3{0, y * b.testa * .38f, -b.testa * .22f}; s.osso(z0, z0 + V3{.03f, y * .04f, k == 2 ? lz : -lz * .45f}, grande ? .026f : .036f, Dente); }
    if (k == 5) { const V3 z0 = pm + gu * (b.muso * .55f) + V3{0, y * .035f, -b.testa * .30f}; s.osso(z0, z0 + V3{0, 0, -.10f}, .034f, Dente); }
  }
  // coda
  const V3 rc = bacino + V3{-b.lungo * .30f, 0, b.grosso * .30f}; const float lc = .35f + .9f * a.coda, onda = f >= 0 ? std::sin(ciclo) * .06f : 0;
  if (k == 0) s.ell(rc + V3{-.03f, 0, .04f}, {.10f + .10f * a.coda, .11f + .05f * a.coda, .12f + .06f * a.coda}, PuntaCoda);
  else if (k == 1) s.ell(rc + V3{0, 0, -.02f}, {.10f, .10f, .13f}, Bianco);
  else if (k == 2) { s.osso(rc, rc + V3{-.12f, onda, -.10f}, .030f, Pelo); s.ell(rc + V3{-.13f, onda, -.16f}, {.04f, .04f, .06f}, Zoccolo); }
  else if (k == 5) s.ell({rc.x - .26f - .16f * a.coda, onda, giace ? .08f : .12f}, {.30f + .22f * a.coda, .19f + .06f * a.coda, .055f}, Pala, 0, {1, 0, .12f});
  else { const V3 m1 = rc + V3{-lc * .42f, onda, giace ? -.18f : -.10f}, m2 = m1 + V3{-lc * .38f, onda, giace ? -.02f : k == 3 ? -.04f : -.14f}; const float gr = (k == 3 ? .15f : .10f) * (.8f + .5f * a.pelo); s.osso(rc, m1, gr * .72f, Pelo); s.osso(m1, m2, gr, Pelo); s.ell(m2 + V3{-.05f, 0, 0}, {gr * 1.1f, gr * .82f, gr * .82f}, PuntaCoda); }
  if (a.parata > .55f && a.crescita > .7f) for (int z = 0; z < 6; ++z) { const float t = float(z) / 5; const V3 q = testa * (1 - t) + (petto + V3{-.05f, 0, 0}) * t; s.ell(q + V3{-.04f, 0, b.testa * .72f * (1 - t) + b.grosso * .95f * t}, {.08f, .045f, .07f + .13f * (a.parata - .4f)}, Cresta); }        // criniera di parata
  if (k == 2) for (int z = 0; z < 4; ++z) s.ell(V3{L2 * (.62f - .30f * float(z)), 0, h + b.grosso * 1.04f}, {.10f, .04f, .07f + .05f * a.pelo}, Pelo, -.16f);   // setole
  return s;
}

// Chi vive nei villaggi sta in piedi, porta i colori della sua gente e gli arnesi del mestiere.
Scultura bipede(const Aspetto& a, Posa p, bool grande) {
  Scultura s; const int k = a.piano, f = p <= Posa::Passo3 ? int(p) : -1; const float cuc = 1 - a.crescita, ciclo = f < 0 ? 0 : float(f) * 1.5708f;
  const bool lavora = p == Posa::Lavora0 || p == Posa::Lavora1 || p == Posa::Bruca, giu = p == Posa::Lavora1 || p == Posa::Bruca, giace = p == Posa::Giace;
  const float gam = (.24f + .22f * a.zampe) * (1 - .15f * cuc), su = giace ? .02f : gam, sob = f >= 0 ? std::fabs(std::sin(ciclo)) * .04f : 0, curva = lavora && giu ? .16f : f >= 0 ? .05f : .02f, larg = .235f * (1 + .18f * a.pelo) * (k == 5 || k == 2 ? 1.2f : 1);
  const V3 anche{0, 0, su + .20f + sob}, petto{curva, 0, su + .52f + sob}, testa{curva * 1.7f + .04f, 0, su + .92f + sob - (giu ? .05f : 0)};
  s.ell(anche, {larg * .98f, larg * 1.02f, .25f}, Pelo); s.ell((anche + petto) * .5f + V3{.01f, 0, 0}, {larg * 1.02f, larg * 1.06f, .30f}, Veste); s.ell(petto, {larg * .90f, larg * 1.0f, .22f}, Veste, .05f);
  s.ell(anche + V3{.0f, 0, .05f}, {larg * 1.06f, larg * 1.10f, .055f}, Cuoio);                                                                            // cintura
  for (const float y : {-1.f, 1.f}) {
    const float fz = ciclo + (y > 0 ? 0 : 3.14159f), av = f < 0 ? 0 : std::sin(fz) * .20f, al = f < 0 ? 0 : std::max(0.f, std::cos(fz)) * .10f;
    if (giace) s.osso({.04f, y * .14f, .10f}, {.36f, y * .17f, .07f}, .085f, Pelo); else { s.osso(anche + V3{0, y * .12f, -.10f}, {av * .5f + .02f, y * .13f, gam * .5f + al}, .095f, Pelo); s.osso({av * .5f + .02f, y * .13f, gam * .5f + al}, {av, y * .13f, .05f + al}, .072f, Pelo); }
    if (!giace) s.ell({av + (k == 0 ? .10f : .07f), y * .13f, .05f + al}, {k == 0 ? .17f : .12f, .075f, .055f}, k == 1 || k == 2 ? Zoccolo : Pelo, -.04f);
    // braccia: la destra lavora
    const bool destra = y < 0; const V3 sp = petto + V3{.02f, y * larg * .95f, .08f}; V3 mano = lavora && destra ? (giu ? V3{.42f, y * .16f, su + .22f} : V3{.30f, y * .20f, su + .86f}) : V3{.10f - av * .8f, y * (larg + .07f), su + .28f + sob};
    if (lavora && !destra) mano = {.32f, y * .12f, su + (giu ? .30f : .60f)};
    const V3 gomito = (sp + mano) * .5f + V3{-.05f, y * .04f, -.03f}; s.osso(sp, gomito, .075f, Veste, -.04f); s.osso(gomito, mano, .062f, Pelo);
    if (!destra) continue;
    const float st = grande ? .024f : .036f; const V3 asse = lavora ? unit(giu ? V3{.8f, 0, -.35f} : V3{.35f, 0, .9f}) : V3{.10f, 0, .99f};
    switch (Mestiere(a.mestiere)) {
      case Mestiere::Contadino: s.osso(mano - asse * .42f, mano + asse * .50f, st, Legno); s.ell(mano + asse * .50f + V3{.07f, 0, -.02f}, {.11f, .06f, .025f}, Ferro); break;
      case Mestiere::Boscaiolo: s.osso(mano - asse * .22f, mano + asse * .36f, st, Legno); s.ell(mano + asse * .34f + V3{.07f, 0, .02f}, {.08f, .03f, .10f}, Ferro); break;
      case Mestiere::Costruttore: s.osso(mano - asse * .12f, mano + asse * .26f, st, Legno); s.ell(mano + asse * .28f, {.10f, .05f, .055f}, Ferro); break;
      case Mestiere::Guardia: s.osso(mano - V3{0, 0, .42f}, mano + V3{.02f, 0, .72f}, st, Legno); s.ell(mano + V3{.02f, 0, .80f}, {.04f, .03f, .11f}, Ferro); break;
      case Mestiere::Maestro: s.ell(mano + V3{.04f, 0, .05f}, {.10f, .035f, .13f}, Carta_); break;
      case Mestiere::Guaritore: s.ell(mano + V3{.02f, 0, .05f}, {.07f, .07f, .09f}, Vegetale, .1f); s.ell(mano + V3{.03f, 0, .14f}, {.03f, .03f, .03f}, Orecchio); break;
      case Mestiere::Raccoglitore: s.ell(mano + V3{.03f, 0, -.08f}, {.13f, .11f, .09f}, Legno, .1f); s.ell(mano + V3{.03f, 0, -.01f}, {.10f, .085f, .05f}, Vegetale, .1f); break;
      default: break;
    }
  }
  if (Mestiere(a.mestiere) == Mestiere::Mercante) { s.ell(petto + V3{-.28f, 0, .02f}, {.17f, .22f, .26f}, Cuoio); s.ell(petto + V3{-.28f, 0, .30f}, {.10f, .25f, .08f}, Veste); }
  if (Mestiere(a.mestiere) == Mestiere::Guardia) s.ell(petto + V3{.10f, larg + .10f, -.06f}, {.045f, .16f, .18f}, Legno, .06f, {.5f, 1, 0});
  const float rt = .235f * (1 + .22f * cuc); const float ms = (k == 0 ? .11f : k == 3 || k == 4 ? .24f : k == 2 ? .22f : .15f) * (.6f + .8f * a.muso);
  s.ell(petto + V3{.03f, 0, .20f}, {.17f, .19f, .07f}, Veste, .16f);                                                                                       // sciarpa
  s.ell(testa, {rt * 1.02f, rt * .92f, rt * .95f}, Pelo, .04f);
  s.ell(testa + V3{rt * .72f + ms * .4f, 0, -.06f}, {ms * .8f + .05f, rt * .56f, rt * .46f}, k == 0 || k == 3 || k == 5 ? Ventre : Pelo, .05f);
  s.ell(testa + V3{rt * .78f + ms * 1.1f, 0, -.01f}, {.045f, .055f, .045f}, k == 0 || k == 2 ? Orecchio : Naso);
  for (const float y : {-1.f, 1.f}) {
    const float ro = grande ? .048f : .058f; const V3 oc = testa + V3{rt * .74f, y * rt * .58f, .055f}; s.ell(oc, {ro, ro, ro * 1.2f}, Occhio); if (grande) s.ell(oc + V3{ro * .7f, y * ro * .3f, ro * .5f}, {ro * .34f, ro * .34f, ro * .34f}, Riflesso);
    const float lo = k == 0 ? .34f + .55f * a.orecchie : k == 5 ? .10f : .18f + .24f * a.orecchie; const V3 at = testa + V3{-.06f, y * rt * .48f, rt * .70f}, pt = at + V3{-lo * .22f - (f >= 0 ? .05f : 0), y * lo * (k == 1 ? .7f : .20f), lo * (k == 1 ? .5f : .95f)};
    s.ell((at + pt) * .5f, {lo * .56f, k == 0 ? .080f : .10f, .055f}, Pelo, -.02f, pt - at); s.ell((at + pt) * .5f + V3{.035f, 0, 0}, {lo * .42f, .045f, .035f}, Orecchio, 0, pt - at);
    if (a.palchi > .28f && a.crescita > .75f) { const float lp = (a.palchi - .15f) * .75f, rc = grande ? .026f : .04f; const V3 b0 = testa + V3{.02f, y * .09f, rt * .8f}, b1 = b0 + V3{-.05f, y * lp * .35f, lp * .7f}; s.osso(b0, b1, rc, Corno); s.osso(b1, b1 + V3{.08f, y * .03f, lp * .35f}, rc, Corno); s.osso(b1, b1 + V3{-.10f, y * .04f, lp * .22f}, rc, Corno); }
    if (k == 5) s.osso(testa + V3{rt * .85f + ms, y * .025f, -.10f}, testa + V3{rt * .85f + ms, y * .025f, -.17f}, .028f, Dente);
  }
  if (k == 5) s.ell({-.34f, 0, su * .3f + .10f}, {.30f, .18f, .05f}, Pala, 0, {1, 0, .25f}); else if (k == 0) s.ell(anche + V3{-larg - .02f, 0, -.02f}, {.10f, .11f, .11f}, PuntaCoda); else if (k >= 3) { s.osso(anche + V3{-larg, 0, -.05f}, anche + V3{-larg - .30f - .3f * a.coda, 0, -.16f}, .09f, Pelo); s.ell(anche + V3{-larg - .34f - .3f * a.coda, 0, -.17f}, {.10f, .08f, .08f}, PuntaCoda); }
  if (Mestiere(a.mestiere) == Mestiere::Contadino || Mestiere(a.mestiere) == Mestiere::Mercante) { s.ell(testa + V3{0, 0, rt * .72f}, {rt * 1.45f, rt * 1.45f, .045f}, Legno, .22f); s.ell(testa + V3{0, 0, rt * .95f}, {rt * .72f, rt * .72f, .11f}, Legno, .18f); }       // cappello di paglia
  if (Mestiere(a.mestiere) == Mestiere::Guaritore) s.ell(testa + V3{-.02f, 0, rt * .70f}, {rt * .92f, rt * .95f, .07f}, Bianco);
  if (a.parata > .60f) s.ell(testa + V3{-.03f, 0, rt * 1.0f}, {.11f, .04f, .06f + .10f * a.parata}, Cresta);
  return s;
}

// Lo scheletro sta nelle stesse proporzioni del corpo vivo. `intero`: quanta parte delle ossa si è conservata.
Scultura ossatura(const Aspetto& a, float intero, std::uint32_t seme, bool omologhe = false) {
  const Tessuto CO = omologhe ? OColonna : Osso, CS = omologhe ? OCosta : Osso, BR = omologhe ? OBraccio : Osso, GA = omologhe ? OGamba : Osso, CR = omologhe ? OCranio : Osso; Tessuto ora = Osso;      // con i colori delle omologie ogni gruppo di ossa ha il suo
  Scultura s; const int k = a.piano; Piano b = PIANI[k]; const float cuc = 1 - a.crescita; int n = 0;
  b.lungo *= 1 - .12f * cuc; b.testa *= 1 + .28f * cuc; b.gamba *= (.62f + .76f * a.zampe) * (1 - .1f * cuc); b.muso *= (.60f + .8f * a.muso) * (1 - .35f * cuc);
  auto resta = [&] { return grana(++n * 7, int(seme % 9973), 5) < intero; };
  auto osso = [&](V3 p, V3 q, float r, bool teste = true) { if (!resta()) return; s.osso(p, q, r, ora); if (teste) { s.ell(p, {r * 1.75f, r * 1.75f, r * 1.75f}, ora); s.ell(q, {r * 1.75f, r * 1.75f, r * 1.75f}, ora); } };
  const float h = b.gamba + b.grosso * .62f, L2 = b.lungo * .5f, alto = b.grosso * .66f;
  const V3 petto{L2 * .55f, 0, h}, bacino{-L2 * .55f, 0, h + (k == 0 ? .06f : 0)}, nuca = petto + V3{b.lungo * .20f, 0, b.grosso * .42f}, testa = nuca + V3{b.collo * .55f + (k == 2 ? .20f : .08f), 0, b.collo * (k == 4 ? .45f : .80f) + (k == 0 ? .12f : 0)};
  // colonna: collo, dorso, coda. Ogni vertebra ha la sua spina
  std::vector<V3> v; const V3 d0 = petto + V3{.04f, 0, alto}, d1 = bacino + V3{-.02f, 0, alto * .92f};
  const V3 at = testa + V3{-b.testa * .55f, 0, 0}; for (int i = 0; i < 6; ++i) { const float t = float(i) / 6; v.push_back(at * (1 - t) + d0 * t + V3{0, 0, -.05f * std::sin(t * 3.14f)}); }
  for (int i = 0; i <= 13; ++i) { const float t = float(i) / 13; v.push_back(d0 * (1 - t) + d1 * t + V3{0, 0, .05f * std::sin(t * 3.14f)}); }
  const float lc = k == 0 || k == 1 ? .20f : k == 2 ? .30f : k == 5 ? .62f : .38f + .9f * a.coda; const int nc = k == 0 || k == 1 ? 4 : k == 2 ? 6 : 11; for (int i = 1; i <= nc; ++i) { const float t = float(i) / float(nc); v.push_back(d1 + V3{-.16f - lc * t, 0, -alto * .25f - (k == 5 ? .30f : .34f) * lc * t * t}); }
  for (size_t i = 0; i < v.size(); ++i) {
    if (!resta()) continue; const bool collo = i < 6, dorso = i >= 6 && i < 20; const float r = collo ? .046f : dorso ? .044f : .036f * (1.1f - .7f * float(i - 20) / float(nc));
    s.ell(v[i], {r * 1.05f, r * 1.1f, r}, CO); if (dorso) s.osso(v[i] + V3{0, 0, r * .5f}, v[i] + V3{-.035f, 0, (i < 11 ? .15f : .09f) * (k == 2 && i < 12 ? 1.6f : k == 4 ? 1.1f : 1.f)}, .016f, CO, -.05f); else if (collo) s.osso(v[i], v[i] + V3{-.02f, 0, .075f}, .015f, CO, -.05f);
  }
  // gabbia toracica
  for (int i = 0; i < 10; ++i) for (const float y : {-1.f, 1.f}) {
    if (!resta()) continue; const V3 su = v[size_t(7 + i)]; const float t = float(i) / 9, fondo = b.grosso * (1.28f - .55f * t * t), largo = b.grosso * (.62f + .22f * std::sin(t * 3.f)); V3 q = su;
    for (int z = 1; z <= 6; ++z) { const float w = float(z) / 6 * 2.75f; const V3 p{su.x - .10f * std::sin(w * .9f) + .05f * float(z > 4), y * largo * std::sin(w), su.z - fondo * (1 - std::cos(w)) * .52f}; s.osso(q, p, i < 7 ? .0165f : .014f, CS, y > 0 ? .02f : -.10f); q = p; }
  }
  ora = CS; osso({petto.x + .10f, 0, h - b.grosso * .74f}, {petto.x - b.lungo * .30f, 0, h - b.grosso * .80f}, .022f, false);
  // scapole, bacino, arti
  for (const float y : {-1.f, 1.f}) {
    const float bui = y > 0 ? 0 : -.10f, yy = y * b.grosso * .55f; const V3 sp = petto + V3{.10f, yy, -b.grosso * .30f}, an = bacino + V3{-.02f, yy * .8f, b.grosso * .05f};
    if (resta()) { const V3 c1 = petto + V3{-.02f, yy * .8f, alto * .85f}; s.ell((sp + c1) * .5f, {std::sqrt(dot(c1 - sp, c1 - sp)) * .55f, .025f, .085f}, BR, bui, c1 - sp); }
    if (resta()) { s.ell(an + V3{.03f, 0, .05f}, {.17f, .035f, .065f}, GA, bui, {1, 0, .55f}); s.ell(an + V3{-.12f, 0, -.05f}, {.085f, .03f, .045f}, GA, bui, {1, 0, .25f}); }
    const float ra = k == 2 ? .038f : k == 1 ? .030f : .032f;
    const V3 pa{sp.x + .02f, yy * .95f, .05f}, go{sp.x - .13f * b.gamba - .03f, yy, sp.z * .60f}, po{sp.x + .02f, yy, sp.z * .24f + .02f}; ora = BR; osso(sp, go, ra * 1.25f); osso(go, po, ra); if (resta()) s.osso(go + V3{-.04f, 0, .05f}, go, ra * .8f, BR, bui); osso(po, pa, ra * .85f, false);
    const V3 pp{an.x - .05f, yy * .95f, .05f}, gi{an.x + .20f * b.gamba + .05f, yy, an.z * .62f}, ta{an.x - .16f * b.gamba - .05f, yy, an.z * .30f + .02f}; ora = GA; osso(an, gi, ra * 1.35f); if (resta()) s.ell(gi + V3{.03f, 0, 0}, {.035f, .03f, .04f}, GA, bui); osso(gi, ta, ra * 1.05f); if (resta()) s.osso(ta + V3{-.06f, 0, .04f}, ta, ra * .8f, GA, bui); osso(ta, pp, ra * .85f, false);
    for (const bool av : {true, false}) if (const V3 pi = av ? pa : pp; resta()) for (int z = 0; z < 3; ++z) { const V3 e = pi + V3{.10f + .015f * float(z), y * .025f * float(z - 1), -.025f}; s.osso(pi, e, .017f, av ? BR : GA, bui); if (k == 1 || k == 2) s.ell(e + V3{.02f, 0, 0}, {.035f, .02f, .025f}, Zoccolo); }
  }
  // cranio, mandibola, denti
  const V3 gu = unit({1, 0, k == 2 ? -.42f : -.22f}), su_ = unit({-gu.z, 0, gu.x}); const V3 pm = testa + gu * (b.testa * .72f + b.muso * .5f);
  s.ell(testa, {b.testa * .92f, b.testa * .60f, b.testa * .62f}, CR, .02f, gu); s.ell(pm + su_ * (b.testa * .02f), {b.muso * .74f, b.testa * .30f, b.testa * .24f}, CR, .02f, gu);
  s.ell(testa + gu * (b.testa * .30f) + V3{0, 0, -b.testa * .22f}, {b.testa * .52f, b.testa * .62f, b.testa * .13f}, CR, .04f, gu);                                  // arcata zigomatica
  if (resta()) { const V3 m0 = testa + V3{-b.testa * .30f, 0, -b.testa * .42f}, m1 = pm + gu * (b.muso * .40f) + su_ * (-b.testa * .50f); for (const float y : {-1.f, 1.f}) { s.osso(m0 + V3{0, y * b.testa * .34f, 0}, m1 + V3{0, y * b.testa * .10f, 0}, b.testa * .10f, CR, y > 0 ? 0 : -.12f); s.osso(m0 + V3{0, y * b.testa * .34f, 0}, m0 + V3{-.02f, y * b.testa * .36f, b.testa * .36f}, b.testa * .085f, CR, y > 0 ? 0 : -.12f); } }
  for (const float y : {-1.f, 1.f}) {
    s.ell(testa + gu * (b.testa * .46f) + V3{0, y * b.testa * .46f, b.testa * .17f}, {b.testa * .22f, b.testa * .17f, b.testa * .20f}, Cavo, 0, gu); s.ell(pm + gu * (b.muso * .56f) + V3{0, y * b.testa * .10f, b.testa * .06f}, {b.testa * .13f, b.testa * .10f, b.testa * .10f}, Cavo, 0, gu);
    for (int z = 0; z < 6; ++z) if (resta()) { const V3 d = pm + gu * (b.muso * (-.45f + .17f * float(z))) + V3{0, y * b.testa * .22f, 0} + su_ * (-b.testa * .20f); s.osso(d, d + su_ * (-.045f), .016f, Dente); }
    if (k == 3 || k == 4 || a.zanne > .62f) { const V3 z0 = pm + gu * (b.muso * .46f) + V3{0, y * b.testa * .18f, 0} + su_ * (-b.testa * .18f); s.osso(z0, z0 + su_ * (-.09f - .08f * a.zanne), .022f, Dente); }
    if (k == 0 || k == 5) { const V3 z0 = pm + gu * (b.muso * .60f) + V3{0, y * .022f, 0} + su_ * (-b.testa * .12f); s.osso(z0, z0 + su_ * (k == 5 ? -.15f : -.10f), .024f, k == 5 ? Corno : Dente); }
    if (k == 2) { const V3 z0 = pm + gu * (b.muso * .35f) + V3{0, y * b.testa * .34f, 0} + su_ * (-b.testa * .20f); s.osso(z0, z0 + V3{.05f, y * .03f, .14f + .12f * a.zanne}, .026f, Dente); }
    if (a.palchi > .28f && a.crescita > .75f && (!a.femmina || a.palchi > .75f) && resta()) { const float lp = (a.palchi - .15f) * (k == 1 ? 1.05f : .62f); const V3 b0 = testa + V3{-.02f, y * b.testa * .30f, b.testa * .50f}, b1 = b0 + V3{-lp * .25f, y * lp * .32f, lp * .62f}, b2 = b1 + V3{lp * .22f, y * lp * .10f, lp * .46f}; s.osso(b0, b1, .032f, Corno); s.osso(b1, b2, .028f, Corno); s.osso(b1, b1 + V3{-lp * .32f, y * lp * .10f, lp * .26f}, .025f, Corno); }
  }
  return s;
}

// Un raggio per campione, tre per tre per pixel; vince il tessuto più visto, con la sua luce media.
Figura scatta(const Scultura& s, const Aspetto& a, const Occhiata& o, int w, int h, float scala, V3 centro, int piede, bool grande) {
  Figura f(w, h, w / 2, piede); int scarto; const Rampa pel = pelame(a, scarto); const Tinte q{pel, scarto, STEMMI, a.veste};
  const V3 luce = unit(o.dx * -.55f + o.su * .70f + o.avanti * .55f); constexpr int K = 3; const int W = w * K, H = h * K;
  std::vector<float> z(size_t(W * H), -1e9f), lum(size_t(W * H)); std::vector<std::int16_t> chi(size_t(W * H), -1); std::vector<V3> loc(size_t(W * H)), pos(size_t(W * H));
  for (size_t n = 0; n < s.p.size(); ++n) {
    const Pezzo& e = s.p[n]; const V3 c = e.c - centro;
    const V3 Md{dot(e.u, o.avanti), dot(e.v, o.avanti), dot(e.w, o.avanti)}, Mx{dot(e.u, o.dx), dot(e.v, o.dx), dot(e.w, o.dx)}, My{dot(e.u, o.su), dot(e.v, o.su), dot(e.w, o.su)}, Mc{dot(e.u, c), dot(e.v, c), dot(e.w, c)};
    const float R = 1 / std::sqrt(std::min({dot(e.u, e.u), dot(e.v, e.v), dot(e.w, e.w)})), sx = dot(c, o.dx) * scala + float(w) / 2, sy = float(piede) - dot(c, o.su) * scala, rr = R * scala + 1, A = dot(Md, Md);
    for (int y = std::max(0, int((sy - rr) * K)); y < std::min(H, int((sy + rr) * K) + 1); ++y) for (int x = std::max(0, int((sx - rr) * K)); x < std::min(W, int((sx + rr) * K) + 1); ++x) {
      const float ux = ((float(x) + .5f) / K - float(w) / 2) / scala, uy = (float(piede) - (float(y) + .5f) / K) / scala;
      const V3 O = Mx * ux + My * uy - Mc; const float B = dot(O, Md), C = dot(O, O) - 1, D = B * B - A * C; if (D < 0) continue;
      const float t = (-B + std::sqrt(D)) / A; const size_t i = size_t(y * W + x); if (t <= z[i]) continue;
      const V3 l = O + Md * t, nor = unit(e.u * l.x + e.v * l.y + e.w * l.z), P = o.dx * ux + o.su * uy + o.avanti * t + centro;
      z[i] = t; chi[i] = std::int16_t(n); loc[i] = l; pos[i] = P;
      lum[i] = limita(.22f + .72f * std::max(0.f, dot(nor, luce)) + .10f * nor.z + e.bias, 0, 1);
    }
  }
  // i volumi dello stesso pelo si fondono: la luce si sfuma dove la profondità è continua, così il corpo non sembra fatto di anelli
  { const int raggio = std::max(1, int(scala * .17f * K)); std::vector<float> tmp(lum.size());
    for (int giro = 0; giro < 2; ++giro) for (int asse = 0; asse < 2; ++asse) {
      const int dn = asse ? W : 1; const auto& da = lum; const int salto = std::max(1, raggio / 5);
      for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        const size_t i = size_t(y * W + x); tmp[i] = da[i]; if (chi[i] < 0 || s.p[size_t(chi[i])].t != Pelo) continue;
        float som = da[i], peso = 1;
        for (const int verso : {-1, 1}) { float zp = z[i]; for (int k = salto; k <= raggio; k += salto) { const int u = asse ? y + verso * k : x + verso * k; if (u < 0 || u >= (asse ? H : W)) break; const size_t j = size_t(std::ptrdiff_t(i) + std::ptrdiff_t(verso * k) * dn); if (chi[j] < 0 || s.p[size_t(chi[j])].t != Pelo || std::fabs(z[j] - zp) > .035f + .012f * float(salto)) break; zp = z[j]; const float w2 = 1 - float(k) / float(raggio + 1); som += da[j] * w2; peso += w2; } }
        tmp[i] = som / peso;
      }
      lum.swap(tmp);
    } }
  const float alt = grande ? 1.6f : 1.2f;
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    int voti[32] = {}, tot = 0; float l = 0; size_t rap = 0; int meglio = -1, vm = 0;
    for (int j = 0; j < K; ++j) for (int i = 0; i < K; ++i) { const size_t n = size_t((y * K + j) * W + x * K + i); if (chi[n] < 0) continue; ++tot; const int t = s.p[size_t(chi[n])].t; const int peso = t == Occhio || t == Dente || t == Riflesso || t == Naso ? 2 : 1; if ((voti[t] += peso) > vm) { vm = voti[t]; meglio = t; } }
    if (tot < (grande ? 4 : 4)) continue;
    int n1 = 0; for (int j = 0; j < K; ++j) for (int i = 0; i < K; ++i) { const size_t n = size_t((y * K + j) * W + x * K + i); if (chi[n] >= 0 && s.p[size_t(chi[n])].t == meglio) { l += lum[n]; ++n1; rap = n; } }
    f.at(x, y) = tinta(a, q, Tessuto(meglio), loc[rap], pos[rap], l / float(std::max(1, n1)), grana(x, y / (grande ? 2 : 1), 77), grande, alt);
  }
  // contorni interni: dove la profondità salta si stacca una linea scura
  if (grande) { const Figura g = f; for (int y = 1; y < h - 1; ++y) for (int x = 1; x < w - 1; ++x) if (g.at(x, y) && g.at(x, y) != NERO) { const float zz = z[size_t((y * K + 1) * W + x * K + 1)]; auto Z = [&](int u, int v) { return z[size_t((v * K + 1) * W + u * K + 1)]; }; if (Z(x + 1, y) - zz > .13f || Z(x, y + 1) - zz > .13f || Z(x - 1, y) - zz > .13f) f.at(x, y) = OMBRA[5][g.at(x, y)]; } }
  f.contorno(NERO);
  if (a.malato && !grande) for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) if (f.at(x, y) > NERO && ((x + y) & 3) == 0) f.at(x, y) = SECCO[6];
  return f;
}
float misura_di(const Aspetto& a) {              // pixel per unità di corpo
  const float m = .25f * std::exp(2.6f * a.taglia), lin = std::pow(m, .30f);
  return (a.civile ? 14.2f + 3.2f * lin : 10.5f + 4.6f * lin) * (.56f + .44f * a.crescita) * (a.femmina ? .992f : 1.026f);
}
int gradini(float x, int n) { return std::clamp(int(x * float(n)), 0, n - 1); }
}  // namespace

Rampa pelame(const Aspetto& a, int& scarto) {
  scarto = gradini(a.chiaro, 5) - 2;
  const float t = a.tinta; return t < .22f ? PELO_GRIGIO : t < .46f ? PELO_LEPRE : t < .66f ? PELO_BRUNO : PELO_ROSSO;
}
Aspetto aspetto(const eco::Genoma& g, int piano, bool civile) {
  using namespace eco; auto v = [&](int l) { return valore(g, l); };
  Aspetto a; a.taglia = v(TAGLIA); a.zampe = v(ZAMPE); a.orecchie = v(ORECCHIE); a.coda = v(CODA); a.muso = v(MUSO); a.pelo = v(PELO); a.tinta = v(eco::TINTA); a.chiaro = v(CHIARO); a.disegno = v(DISEGNO); a.palchi = v(PALCHI); a.zanne = v(ZANNE); a.parata = v(PARATA); a.piano = piano; a.civile = civile; return a;
}
Aspetto aspetto(const eco::Mondo& m, const eco::Animale& x) {
  Aspetto a = aspetto(x.g, m.specie[size_t(x.specie)].piano, x.villaggio >= 0);
  a.crescita = limita(x.sviluppo); a.vecchiaia = eco::vecchiaia(x); a.femmina = x.femmina; a.malato = x.morbo == 2;
  if (x.villaggio >= 0) { a.mestiere = a.crescita < .8f ? 0 : int(x.mestiere); a.veste = m.villaggi[size_t(x.villaggio)].tinta % 12; }
  return a;
}
// Le figure da campo si scolpiscono in altri fili: chi disegna prende quella pronta più simile e non aspetta mai.
namespace {
Figura scolpisci(const Aspetto& q, Posa p, Vista v) {
  static const float GIRI[5] = {0, 42, 90, -42, -90};
  const Occhiata o = occhiata(GIRI[int(v)], 24); const Scultura s = q.civile ? bipede(q, p, false) : quadrupede(q, p, false);
  const int l = q.civile ? 40 : 58, h = q.civile ? 48 : 52; return scatta(s, q, o, l, h, misura_di(q), {0, 0, 0}, h - 7, false);
}
struct Officina {
  struct Lavoro { std::uint64_t k, corpo, genere; Aspetto a; Posa p; Vista v; };
  struct Fatto { std::uint64_t k, corpo, genere; Figura f; };
  std::mutex m; std::condition_variable c, finito; std::deque<Lavoro> coda; std::vector<Fatto> fatti; int in_corso = 0; bool chiudi = false; std::vector<std::thread> fili;
  // solo per il filo che disegna
  std::unordered_map<std::uint64_t, Figura> memoria; std::unordered_map<std::uint64_t, std::uint64_t> simili, generi; std::unordered_set<std::uint64_t> chieste;
  Officina() { for (unsigned k = 0; k < std::clamp(std::thread::hardware_concurrency() / 4, 1u, 5u); ++k) fili.emplace_back([this] { lavora(); }); }
  ~Officina() { { const std::lock_guard g(m); chiudi = true; coda.clear(); } c.notify_all(); for (auto& f : fili) f.join(); }
  void lavora() {
    for (std::unique_lock g(m);;) {
      c.wait(g, [this] { return chiudi || !coda.empty(); }); if (chiudi) return;
      const Lavoro l = coda.front(); coda.pop_front(); ++in_corso; g.unlock(); Fatto f{l.k, l.corpo, l.genere, scolpisci(l.a, l.p, l.v)}; g.lock();
      fatti.push_back(std::move(f)); --in_corso; if (coda.empty() && !in_corso) finito.notify_all();
    }
  }
  void raccogli() {
    std::vector<Fatto> n; { const std::lock_guard g(m); n.swap(fatti); }
    if (memoria.size() > 24000) { memoria.clear(); simili.clear(); generi.clear(); }
    for (auto& f : n) { memoria.insert_or_assign(f.k, std::move(f.f)); simili[f.corpo] = f.k; generi[f.genere] = f.k; chieste.erase(f.k); }
  }
  void chiedi(const Lavoro& l) { if (chieste.size() > 700 || !chieste.insert(l.k).second) return; { const std::lock_guard g(m); coda.push_back(l); } c.notify_one(); }
};
Officina& officina() { static Officina o; return o; }
}  // namespace
void figure_raccogli() { officina().raccogli(); }
bool figure_attendi() {
  auto& o = officina(); const bool c = !o.chieste.empty(); { std::unique_lock g(o.m); o.finito.wait(g, [&] { return o.coda.empty() && !o.in_corso; }); } o.raccogli(); return c;
}
const Figura& creatura(const Aspetto& a, Posa p, Vista v) {
  auto& O = officina(); static const Figura vuota;
  Aspetto q = a; std::uint64_t k = 0;            // i caratteri si riducono a pochi gradini: figure uguali si disegnano una volta sola
  auto g = [&](float& x, int n) { const int s = gradini(x, n); x = (float(s) + .5f) / float(n); k = k * std::uint64_t(n) + std::uint64_t(s); };
  g(q.taglia, 6); g(q.zampe, 3); g(q.orecchie, 4); g(q.coda, 3); g(q.muso, 2); g(q.pelo, 2);
  k = k * 4 + std::uint64_t(q.tinta < .22f ? 0 : q.tinta < .46f ? 1 : q.tinta < .66f ? 2 : 3); q.tinta = q.tinta < .22f ? .1f : q.tinta < .46f ? .3f : q.tinta < .66f ? .55f : .8f;
  g(q.chiaro, 5); k = k * 4 + std::uint64_t(q.disegno <= .30f ? 0 : q.disegno <= .58f ? 1 : q.disegno <= .80f ? 2 : 3); q.disegno = q.disegno <= .30f ? .1f : q.disegno <= .58f ? .5f : q.disegno <= .80f ? .7f : .9f;
  g(q.palchi, 4); g(q.zanne, 3); g(q.parata, 3); g(q.crescita, 3); if (q.crescita > .8f) q.crescita = 1; k = k * 2 + (q.vecchiaia > .5f); q.vecchiaia = q.vecchiaia > .5f ? .8f : 0;
  k = k * 6 + std::uint64_t(q.piano); k = k * 2 + q.civile; k = k * 9 + std::uint64_t(q.mestiere); k = k * 13 + std::uint64_t(q.veste + 1); k = k * 4 + std::uint64_t(q.malato * 2 + q.femmina); const std::uint64_t corpo = k; k = k * 9 + std::uint64_t(p); k = k * 5 + std::uint64_t(v);
  if (const auto it = O.memoria.find(k); it != O.memoria.end()) return it->second;
  const std::uint64_t genere = ((((std::uint64_t(q.piano) * 2 + q.civile) * 13 + std::uint64_t(q.veste + 1)) * 4 + std::uint64_t(q.tinta * 4)) * 3 + std::uint64_t(q.crescita * 2.99f)) * 5 + std::uint64_t(v);
  O.chiedi({k, corpo, genere, q, p, v});
  for (const auto* t : {&O.simili, &O.generi}) if (const auto z = t->find(t == &O.simili ? corpo : genere); z != t->end()) if (const auto f = O.memoria.find(z->second); f != O.memoria.end()) return f->second;      // per un attimo resta nella posa di prima, o prende il corpo di chi le somiglia
  return vuota;
}
namespace {
struct Quadro { float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; };
Quadro ingombro(const Scultura& s, const Occhiata& o) {                          // il rettangolo che contiene tutto
  Quadro r; for (const auto& e : s.p) { auto est = [&](V3 d) { const float l2[3] = {dot(e.u, e.u), dot(e.v, e.v), dot(e.w, e.w)}; const float q[3] = {dot(e.u, d) / l2[0], dot(e.v, d) / l2[1], dot(e.w, d) / l2[2]}; return std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]); };
    const float X = dot(e.c, o.dx), Y = dot(e.c, o.su), ex = est(o.dx), ey = est(o.su); r.x0 = std::min(r.x0, X - ex); r.x1 = std::max(r.x1, X + ex); r.y0 = std::min(r.y0, Y - ey); r.y1 = std::max(r.y1, Y + ey); }
  return r;
}
}  // namespace
Figura ritratto(const Aspetto& a, int w, int h, float giro, Posa p) {
  const Occhiata o = occhiata(giro, 14); const Scultura s = a.civile ? bipede(a, p, true) : quadrupede(a, p, true); const Quadro q = ingombro(s, o);
  const float sc = std::min(float(w - 8) / (q.x1 - q.x0), float(h - 8) / (q.y1 - q.y0)); const V3 c = o.dx * ((q.x0 + q.x1) / 2) + o.su * q.y0;
  return scatta(s, a, o, w, h, sc, c, h - 4, true);
}
Figura statua(const Aspetto& a, int w, int h, float giro, float scala, Posa p) {
  const Occhiata o = occhiata(giro, 12); const Scultura s = a.civile ? bipede(a, p, true) : quadrupede(a, p, true);
  return scatta(s, a, o, w, h, scala, {0, 0, 0}, h - 5, true);
}
Figura scheletro(const Aspetto& a, int w, int h, float intero, std::uint32_t seme, float giro, bool omologhe) {
  const Occhiata o = occhiata(giro, 6); const Quadro q = ingombro(ossatura(a, 1.01f, seme), o); const Scultura s = ossatura(a, intero, seme, omologhe);
  const float sc = std::min(float(w - 8) / (q.x1 - q.x0), float(h - 8) / (q.y1 - q.y0)); const V3 c = o.dx * ((q.x0 + q.x1) / 2) + o.su * q.y0;
  return scatta(s, a, o, w, h, sc, c, h - 4, true);
}
}  // namespace gra
