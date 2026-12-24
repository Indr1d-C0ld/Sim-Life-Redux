#include <chrono>

#include "gra/paesaggio.hpp"
#include "gra/squadra.hpp"

#include <bit>
#include <atomic>
#include <cmath>
#include <thread>

namespace gra {
using namespace eco;
namespace {
constexpr int M = 2;                                                            // celle di margine attorno a quella da dipingere
struct Toppa {                                                                  // i campi della cella e delle vicine, pronti da interpolare
  float v[5][5];
  float at(float gx, float gy) const {                                          // B-spline quadratica: niente spigoli fra una cella e l'altra
    const int i = int(gx), j = int(gy); const float f = gx - float(i), g = gy - float(j);
    const float a[3] = {.5f * (1 - f) * (1 - f), .5f + f * (1 - f), .5f * f * f}, b[3] = {.5f * (1 - g) * (1 - g), .5f + g * (1 - g), .5f * g * g};
    float s = 0; for (int y = 0; y < 3; ++y) s += b[y] * (a[0] * v[j - 1 + y][i - 1] + a[1] * v[j - 1 + y][i] + a[2] * v[j - 1 + y][i + 1]);
    return s;
  }
};
struct Alveo { float x0, y0, x1, y1, r0, r1, da; };
struct Riquadro {                                                               // scrive solo dentro la cella: più fili possono dipingere insieme
  Tela& su; Rett r;
  void pixel(int x, int y, Px c) { if (r.ha(x, y)) su.riga(y)[x] = c; }
  void riempi(Rett q, Px c) { for (int y = std::max(q.y, r.y); y < std::min(q.y + q.h, r.y + r.h); ++y) for (int x = std::max(q.x, r.x); x < std::min(q.x + q.w, r.x + r.w); ++x) su.riga(y)[x] = c; }
};
float semilarghezza(float flusso) { return limita(1.6f + 1.25f * std::log2(std::max(1.f, flusso / 40)), 1.8f, 10.5f); }
void centro(const Griglia& m, int j, float& x, float& y) { x = float(m.x(j)) * 24 + 12 + (grana(m.x(j), m.y(j), 71) - .5f) * 11; y = float(m.y(j)) * 24 + 12 + (grana(m.x(j), m.y(j), 72) - .5f) * 11; }
Px colore_fiore(int c, bool chiaro) { static const int B[3] = {0, 2, 6}; return FIORI[B[c] + (chiaro ? 1 : 0)]; }
// --- i simboli della carta a dodici pixel per cella. Cifre: gradino della rampa; t, T tronco; w, k corteccia di betulla
struct Simbolo { int px, py; const char* r[13]; };                              // punto d'appoggio e righe
const Simbolo QUERCIA_{5, 10, {"...5665....", ".45677654..", ".567766543.", "45677655432", "56766554432", "45665544322", ".4554433221", ".344333222.", "..2.32221..", "....tT.....", "....tT.....", nullptr}};
const Simbolo BETULLA_{4, 10, {"...66...", "..6776..", ".567765.", ".5677654", ".4666543", ".4565543", "..45443.", "..34432.", "...wk...", "...ww...", "...kw...", nullptr}};
const Simbolo PINO_{4, 11, {"....7....", "....65...", "...764...", "...6543..", "..76543..", "..654432.", ".7654332.", ".54433221", "765443321", "..432211.", "....tT...", "....tT...", nullptr}};
const Simbolo SALICE_{5, 9, {"....566....", "..5677654..", ".567776543.", "56767655432", "5.6656543.2", "5.5.6545.32", "4.5.54.4.3.", "4...4t.4.2.", "3....t.3...", ".....t.....", nullptr}};
const Simbolo CHIOMA_{3, 6, {"..566..", ".56765.", "5676543", "4565432", ".344321", "...t...", "...t...", nullptr}};
const Simbolo ABETINO_{2, 6, {"..7..", "..65.", ".754.", ".6432", "76543", ".4322", "..t..", nullptr}};
const Simbolo GERMOGLIO_{1, 3, {".66.", "6554", ".43.", ".t..", nullptr}};
void timbra(Riquadro& cp, const Simbolo& q, int x, int y, const Rampa& r, int tono, bool specchio, float neve) {
  for (int j = 0; q.r[j]; ++j) { const int w = int(std::char_traits<char>::length(q.r[j])); for (int i = 0; i < w; ++i) { const char c = q.r[j][specchio ? w - 1 - i : i]; if (c == '.') continue;
    const bool scoperto = j == 0 || q.r[j - 1][specchio ? w - 1 - i : i] == '.';
    cp.pixel(x - q.px + i, y - q.py + j, c == 't' ? LEGNO[1] : c == 'T' ? LEGNO[4] : c == 'w' ? CREMA[6] : c == 'k' ? ROCCIA[2] : neve > .3f && (scoperto || c >= '7') ? NEVE[scoperto ? 7 : 5] : r[std::max(0, c - '0' + tono)]); } }
}
void da_vicino(Riquadro& cp, const Mondo& m, int j, int ox, int oy, int st, float secco, std::uint32_t k) {
  auto caso = [&](int n) { k = k * 1664525u + 1013904223u; return int((k >> 12) % std::uint32_t(n)); };
  if (!terra(m, j) || m.opera[j] >= 0 || m.cenere[j]) return;
  const bool innevato = m.neve[j] > .35f, sec = secco + (.36f - m.umido[j]) * 1.2f > .42f; const Rampa rp = sec ? SECCO : PRATO; const int al = sec ? 6 : 7;
  if (m.usura[j] < 70) for (int t = 0, n = innevato ? int(m.erba[j] * 1.5f) : int(m.erba[j] * 4); t < n; ++t) { const int px = ox + caso(12), py = oy + caso(12), tono = al + caso(3); cp.pixel(px, py, rp[tono - 4]); cp.pixel(px, py - 1, rp[tono]); if (caso(2)) cp.pixel(px + 1, py - 1, rp[tono - 2]); }
  if (m.dacqua[j] == 1 && m.quota[j] < .5f && !innevato) for (int t = 0, n = 1 + caso(3); t < n; ++t) { const int px = ox + caso(12), py = oy + 4 + caso(8), a = 3 + caso(2); for (int v = 0; v < a; ++v) cp.pixel(px, py - v, (sec ? SECCO : FOGLIA)[3 + v]); if (caso(3) == 0) cp.pixel(px, py - a, LEGNO[4]); }
  if (caso(100) < 2 + int(limita(m.quota[j] - .45f) * 70)) { const int px = ox + caso(10), py = oy + 3 + caso(8); cp.riempi({px, py - 1, 2, 1}, innevato ? NEVE[6] : ROCCIA[8]); cp.riempi({px, py, 3, 1}, ROCCIA[4]); cp.riempi({px, py + 1, 3, 1}, ROCCIA[1]); }
  if (m.frutti[j] > 3 || caso(100) < int(m.umido[j] * 5)) { const int px = ox + 3 + caso(6), py = oy + 5 + caso(6); const Rampa r = st == 2 && m.albero[j] != Pino ? AUTUNNO : st == 3 ? LEGNO : FOGLIA; cp.riempi({px, py - 2, 2, 1}, innevato ? NEVE[6] : r[6]); cp.riempi({px - 1, py - 1, 4, 1}, r[4]); cp.riempi({px - 1, py, 4, 1}, r[2]); if (m.frutti[j] > 3) { cp.pixel(px, py - 1, FIORI[5]); cp.pixel(px + 2, py, FIORI[5]); } }
  if (const Fiore& p = m.fiore[j]; p.vivo && !innevato) {
    const int px = ox + 2 + caso(8), py = oy + 5 + caso(6), col = std::max(p.cromo[0] & 3, p.cromo[1] & 3) % 3; cp.pixel(px, py, FOGLIA[3]); cp.pixel(px, py - 1, FOGLIA[5]);
    if (p.eta >= 14) { if (p.bocciolo || p.nettare > 0) { cp.riempi({px - 1, py - 3, 3, 1}, colore_fiore(col, true)); cp.pixel(px, py - 4, colore_fiore(col, true)); cp.pixel(px, py - 2, colore_fiore(col, false)); cp.pixel(px, py - 3, (p.cromo[0] | p.cromo[1]) & 4 ? NERO : col == 1 ? COTTO[4] : FIORI[3]); } else cp.pixel(px, py - 2, FOGLIA[7]); }
  }
  if (!m.albero[j]) return;
  const int specie = m.albero[j], g = m.vigore[j], tx = ox + 4 + caso(5), ty = oy + 7 + caso(5); const bool pino = specie == Pino, spoglio = st == 3 && !pino, sp = caso(2);
  const Rampa r = pino ? BOSCO : st == 2 && caso(5) ? AUTUNNO : spoglio ? LEGNO : FOGLIA; const int tono = (pino ? 1 : specie == Betulla ? 2 : 1) - (st == 2 ? 1 + caso(2) : 0);
  const Simbolo& q = g < 60 ? GERMOGLIO_ : g < 140 ? (pino ? ABETINO_ : CHIOMA_) : pino ? PINO_ : specie == Betulla ? BETULLA_ : specie == Salice ? SALICE_ : QUERCIA_;
  if (g >= 60) { const int l = g < 140 ? 3 : 5; cp.riempi({tx - l / 2 - 1, ty, l + 3, 1}, PRATO[0]); cp.riempi({tx - 1, ty + 1, l + 1, 1}, PRATO[0]); }      // l'ombra, a sud-est
  // un filo d'ombra attorno alla chioma la stacca dal prato
  if (g >= 60) for (int j2 = 0; q.r[j2]; ++j2) { const int w = int(std::char_traits<char>::length(q.r[j2])); int a = 0, b = w - 1; while (a < w && q.r[j2][a] == '.') ++a; while (b > a && q.r[j2][b] == '.') --b; if (sp && !pino) { const int z = a; a = w - 1 - b; b = w - 1 - z; } if (a <= b && q.r[j2][a] != 't') { cp.pixel(tx - q.px + a - 1, ty - q.py + j2, BOSCO[0]); cp.pixel(tx - q.px + b + 1, ty - q.py + j2, BOSCO[0]); } }
  timbra(cp, q, tx, ty, r, tono, sp && !pino, m.neve[j]);
}
}  // namespace

float Paesaggio::secchezza(int giorno) {
  static const float K[5] = {.42f, .02f, .22f, .52f, .66f};                     // inizio primavera, fine primavera, piena estate, autunno, inverno
  const float x = float(giorno % GIORNI_ANNO) / float(GIORNI_STAGIONE);         // 0..4
  static const float T[6] = {0, .7f, 1.8f, 2.7f, 3.6f, 4}; static const float V[6] = {K[0], K[1], K[2], K[3], K[4], K[0]};
  int k = 0; while (k < 4 && x >= T[k + 1]) ++k;
  return V[k] + (V[k + 1] - V[k]) * (x - T[k]) / (T[k + 1] - T[k]);
}

void Paesaggio::misura(const Griglia& g) {
  g_ = g; campo_ = Tela(g.L * CELLA, g.A * CELLA); carta_ = Tela(g.L * lato_carta(g), g.A * lato_carta(g)); giro_[0] = giro_[1] = 0;
  for (auto* v : {&firma_, &fatta_[0], &fatta_[1]}) v->assign(size_t(g.N), 0);
  invalida();
}

void Paesaggio::aggiorna(const Mondo& m, bool forza) {
  if (!(m.griglia() == g_)) misura(m);
  if (m.giorno == giorno_ && !forza) return;
  giorno_ = m.giorno;
  const float s = secchezza(m.giorno) * 9; const int gelo = m.clima.temperatura < -1.5f;
  for (int i = 0; i < m.N; ++i) {
    const float g = grana(i, 3, 5);                                             // ogni cella cambia gradino in un momento suo
    const Fiore& f = m.fiore[i];
    std::uint32_t h = std::uint32_t(int(m.erba[i] * 9 + g)) | std::uint32_t(int(m.neve[i] * 7 + .7f)) << 4 | std::uint32_t(int(m.umido[i] * 4 + g)) << 8 | std::uint32_t(m.usura[i] / 18) << 12 | std::uint32_t(int(s + g)) << 16 | std::uint32_t(m.acqua[i]) << 20 | std::uint32_t(m.cenere[i] > 0) << 22 | std::uint32_t(m.frutti[i] > 3) << 23 | std::uint32_t(gelo && m.acqua[i] == Acqua::Lago) << 24 | std::uint32_t(m.arvicole[i] > 3) << 25;
    h = trita(int(h), int(m.quota[i] * 260) | (f.vivo ? (1 + (f.eta > 10) + (f.bocciolo > 0)) << 9 | (f.cromo[0] & 7) << 12 | (f.cromo[1] & 7) << 15 : 0), int(m.albero[i]) | int(m.vigore[i] / 48) << 3 | (m.lettiera[i] > .5f ? 64 : 0) | (m.opera[i] >= 0 ? 128 : 0) | int(m.flusso[i] > 30 ? std::log2(m.flusso[i]) * 2 : 0) << 8);
    firma_[size_t(i)] = h;
  }
}

void Paesaggio::dipingi(const Mondo& m, int c, int s, Tela& su) {
  const int X = m.x(c), Y = m.y(c), f = 24 / s;
  Toppa q, w, e, nv, u, us, bo, ce, gh;
  Alveo al[48]; int na = 0;
  for (int j = 0; j < 5; ++j) for (int i = 0; i < 5; ++i) {
    const int x = std::clamp(X + i - M, 0, m.L - 1), y = std::clamp(Y + j - M, 0, m.A - 1), k = x + y * m.L;
    const bool acq = m.acqua[k] == Acqua::Mare || m.acqua[k] == Acqua::Lago;
    q.v[j][i] = m.quota[k]; w.v[j][i] = acq; e.v[j][i] = m.acqua[k] == Acqua::Fiume ? .6f : acq ? .35f : m.opera[k] >= 0 ? .3f : m.erba[k];
    nv.v[j][i] = m.neve[k]; u.v[j][i] = acq ? .8f : m.umido[k]; us.v[j][i] = float(m.usura[k]) / 255;
    ce.v[j][i] = m.cenere[k] > 0; gh.v[j][i] = m.acqua[k] != Acqua::Fiume && m.acqua[k] != Acqua::Mare;      // il ghiaccio arriva alla riva, non sulle correnti
    bo.v[j][i] = m.albero[k] ? .25f + .75f * float(m.vigore[k]) / 255 : 0;
    if (std::abs(i - M) <= 1 && std::abs(j - M) <= 1 && m.acqua[k] == Acqua::Fiume && x == X + i - M && y == Y + j - M) {
      // curva dal punto medio con l'affluente maggiore al punto medio con la cella a valle, passando vicino al centro
      int monte = -1; for (int d = 1; d < 9; ++d) if (m.dentro(x + DX[d], y + DY[d])) { const int z = x + DX[d] + (y + DY[d]) * m.L; if (m.acqua[z] == Acqua::Fiume && m.valle[z] == k && (monte < 0 || m.flusso[z] > m.flusso[monte])) monte = z; }
      float kx, ky, ax, ay, bx, by; centro(m, k, kx, ky); const int v = m.valle[k];
      if (monte >= 0) { centro(m, monte, ax, ay); ax = (ax + kx) / 2; ay = (ay + ky) / 2; } else { ax = kx; ay = ky; }
      if (v >= 0) { centro(m, v, bx, by); if (m.acqua[v] == Acqua::Fiume) { bx = (bx + kx) / 2; by = (by + ky) / 2; } } else { bx = kx; by = ky; }
      const float r1 = semilarghezza(m.flusso[k]), r0 = monte >= 0 ? semilarghezza((m.flusso[monte] + m.flusso[k]) / 2) : .3f;
      constexpr int PZ = 5; float qx = ax, qy = ay;
      for (int z = 1; z <= PZ && na < 47; ++z) { const float t = float(z) / PZ, o = 1 - t, nx = o * o * ax + 2 * o * t * kx + t * t * bx, ny = o * o * ay + 2 * o * t * ky + t * t * by; al[na++] = {qx, qy, nx, ny, r0 + (r1 - r0) * float(z - 1) / PZ, r0 + (r1 - r0) * t, float(z - 1) * 5}; qx = nx; qy = ny; }
    }
  }
  const bool gelo = m.clima.temperatura < -1.5f; bool lago = false, cenere = false; for (int j = 1; j < 4; ++j) for (int i = 1; i < 4; ++i) { const int x = X + i - M, y = Y + j - M; if (m.dentro(x, y)) { lago |= m.acqua[x + y * m.L] == Acqua::Lago; cenere |= m.cenere[x + y * m.L] > 0; } }
  const float secco = secchezza(m.giorno); const int st = stagione(m.giorno);
  // quote con margine: undici righe sopra servono alle scarpate
  constexpr int SU = 12; float h[24 + SU + 2][24 + 2], hs[24 + SU + 2][24 + 2];
  const float px0 = float(X * 24), py0 = float(Y * 24);
  const int passo = f, righe = s; const float fine = 12.f / float(f); const bool vicino = s == CELLA;
  for (int y = -SU / passo - 1; y <= righe; ++y) for (int x = -1; x <= s; ++x) {
    const float wx = float(x * passo) + float(passo) * .5f, wy = float(y * passo) + float(passo) * .5f;
    if (y + SU / passo + 1 >= 24 + SU + 2) continue;
    const float liscia = hs[y + SU / passo + 1][x + 1] = q.at(M + wx / 24, M + wy / 24);
    h[y + SU / passo + 1][x + 1] = liscia + (onde((px0 + wx) / 7, (py0 + wy) / 6, 9) - .5f) * .011f;
  }
  auto H = [&](int x, int y) { return h[std::max(0, y + SU / passo + 1)][x + 1]; };
  auto Hs = [&](int x, int y) { return hs[std::max(0, y + SU / passo + 1)][x + 1]; };
  auto lev = [](float a) { return a < .262f ? 0 : 1 + int((a - .262f) * 19); };
  for (int y = 0; y < s; ++y) {
    Px* riga = su.riga(Y * s + y) + X * s;
    for (int x = 0; x < s; ++x) {
      const float lx = float(x * f) + float(f) * .5f, ly = float(y * f) + float(f) * .5f, gx = M + lx / 24, gy = M + ly / 24;
      const int PX = X * s + x, PY = Y * s + y; const float wx = px0 + lx, wy = py0 + ly;
      const float g = grana(PX, PY), n1 = onde(wx / 41, wy / 37, 1), n2 = onde(wx / 9, wy / 8, 2), n3 = onde(wx / 3.7f, wy / 3.1f, 3), by = (float(BAYER[PY & 7][PX & 7]) + .5f) / 64 - .5f;
      const float ha = H(x, y), dx = (H(x + 1, y) - H(x - 1, y)) * fine, dy = (H(x, y + 1) - H(x, y - 1)) * fine, pend = std::hypot(Hs(x + 1, y) - Hs(x - 1, y), Hs(x, y + 1) - Hs(x, y - 1)) * fine;
      float luce = limita(.52f + 6.5f * (dx + .75f * dy) + (n1 - .5f) * .28f, 0, 1);
      // --- acque ferme
      const float wv = w.at(gx, gy) + (n2 - .5f) * .24f + (n1 - .5f) * .16f + (n3 - .5f) * .07f;
      if (wv > .5f) {
        const float fondo = limita((wv - .5f) * 1.5f + limita((.225f - ha) * 7, 0, .7f));
        if (gelo && lago && gh.at(gx, gy) + (n2 - .5f) * .5f + (n3 - .5f) * .2f > .5f) { riga[x] = n3 > .82f ? NEVE[2] : NEVE[3 + int(n1 * 3 + by)]; continue; }
        if (wv < .56f) { riga[x] = wv < .515f && n3 > .35f ? NEVE[6] : RIVO[int((wv - .5f) * 90 + n1 * 5) & 7]; continue; }
        const int bx = PX / (vicino ? 9 : 3), byy = PY / (vicino ? 3 : 2); const std::uint32_t k = trita(bx, byy, 44);
        const int dentro_ = PX - bx * (vicino ? 9 : 3), lungo = 3 + int(k >> 8 & 3);
        if (int(k & 255) < (vicino ? 58 : s == 12 ? 20 : 12) && (!vicino || (PY % 3 == int(k >> 12) % 3 && dentro_ < lungo))) { riga[x] = ONDA[int(k >> 16 & 7)]; continue; }
        riga[x] = ACQUA.f(limita(.80f - .70f * fondo + (n1 - .5f) * .16f + by * .09f, 0, .999f)); continue;
      }
      // --- fiumi: un letto che serpeggia fra i centri delle celle
      float meglio = 1e9f, lungo = 0, raggio = 0;
      for (int k = 0; k < na; ++k) {
        const Alveo& a = al[k]; const float vx = a.x1 - a.x0, vy = a.y1 - a.y0, l2 = vx * vx + vy * vy, t = l2 > 0 ? limita(((wx - a.x0) * vx + (wy - a.y0) * vy) / l2) : 0, ra = a.r0 + (a.r1 - a.r0) * t;
        const float d = std::hypot(wx - a.x0 - t * vx, wy - a.y0 - t * vy) - ra;
        if (d < meglio) { meglio = d; raggio = ra; lungo = a.da + t * 5; }
      }
      if (na) {
        const float d = meglio + (n2 - .5f) * 2.4f + (n3 - .5f);
        if (d < 0) {
          const float prof = limita(-d / (raggio + .5f));
          if (d > -1.3f) { riga[x] = n3 > .55f ? RIVO[4] : ACQUA[8]; continue; }
          const int corr = int(std::floor(lungo / 2.2f + n1 * 3 + float(trita(int(std::floor(-d / 1.7f)), X, 8) & 7)));
          if (n3 > .60f - .12f * (pend > .03f)) riga[x] = RIVO[(((corr % 8) + 8) & 7)]; else riga[x] = ACQUA.f(limita(.70f - .30f * prof + by * .08f));
          continue;
        }
        if (d < .9f + n2 * 1.8f) { riga[x] = n3 > .72f ? ROCCIA[4 + int(g * 4)] : n3 < .32f ? BOSCO[4] : TERRA.f(limita(.34f + .10f * d + by * .1f)); if (s == 24) continue; }
      }
      // --- rocce, erba, suolo
      const float neve = nv.at(gx, gy), umido = u.at(gx, gy), er = e.at(gx, gy), bosco = bo.at(gx, gy), via = us.at(gx, gy);
      const float roccia = limita((ha - .66f) * 5 + (pend - .055f) * 9 + (n2 - .5f) * .9f + (n1 - .5f) * .5f);
      Px col;
      // scarpata: il gradino di quota a nord mostra la sua faccia
      int faccia = 0; const int alto = std::max(1, (ha > .6f ? 9 : ha > .42f ? 6 : 4) / f);
      const int lv = lev(ha);
      if (pend > .017f + .01f * n1) for (int k = 1; k <= alto; ++k) if (lev(H(x, y - k)) > lv) { faccia = k; break; }
      const bool ciglio = !faccia && pend > .02f && lev(H(x, y + 1)) < lv;
      if (faccia) {
        const float t = float(faccia) / float(alto), crepa = grana(PX / 2, lv * 7 + PY / 5, 21);
        const float a = limita(.62f - .42f * t + (crepa - .5f) * .34f + (dx > 0 ? .10f : -.06f));
        col = ha > .50f || roccia > .4f ? ROCCIA.f(a) : TERRA.f(a);
        if (neve > .35f && faccia == alto) col = NEVE[5];
        riga[x] = col; continue;
      }
      if (roccia > .5f) {
        const float strato = onde(wx / 11 + wy / 23, wy / 4.5f, 17);
        col = ROCCIA.f(limita(luce * .85f + (strato - .5f) * .35f + (n3 - .5f) * .16f + by * .1f + limita((ha - .75f)) * .5f, 0, .999f));
        if (er > .25f && n3 > .66f) col = BOSCO.f(limita(.45f + luce * .4f));
      } else {
        const float cop = er * 1.30f + .06f + (n2 - .5f) * .55f + (n3 - .5f) * .30f;    // erba a chiazze: dove manca si vede la terra
        const float riva = limita((wv - .28f) * 5);
        const float sab = riva + limita((.275f - ha) * 26) * .75f + (n3 - .5f) * .4f;
        if (sab > .62f && m.acqua[c] != Acqua::Fiume && ha < .33f) col = SABBIA.f(limita(.50f + luce * .42f - riva * .22f + by * .12f + (g - .5f) * .10f, 0, .999f));
        else if (cop > .26f) {
          const float sec = secco + (.36f - umido) * 1.25f + limita((ha - .5f) * .8f) - .1f;
          float a = luce * .55f + .12f + (n3 - .5f) * .16f + by * .10f + (1 - cop) * .10f - limita(umido - .7f) * .35f;
          if (bosco > .14f) a -= .20f * limita(bosco * 1.3f);
          if (n2 * .75f + g * .25f < sec) col = SECCO.f(limita(a + .10f, 0, .999f));
          else if (bosco > .42f + (n3 - .5f) * .3f) col = BOSCO.f(limita(a + .22f, 0, .999f));
          else col = PRATO.f(limita(a + .02f, 0, .999f));
        } else if (cop > .08f && n3 + g * .5f > .42f) col = (secco > .4f || umido < .3f ? SECCO : PRATO).f(limita(.20f + luce * .40f + by * .12f));
        else col = TERRA.f(limita(.50f + luce * .40f - umido * .24f + (n3 - .5f) * .20f + by * .1f, 0, .999f));
        if (via + (n3 - .5f) * .16f + (n2 - .5f) * .12f > .40f) col = g < .06f && n2 > .5f ? PRATO[5] : TERRA.f(limita(.50f + luce * .28f + (g - .5f) * .12f + (via > .62f ? .1f : 0), 0, .999f));
        if (bosco > .25f && n3 > .3f) { if (st == 2 && g < .16f) col = AUTUNNO[4 + int(g * 30)]; else if (g < .05f) col = TERRA[3]; }
        if (umido > .90f && s == 24 && n2 > .80f) col = n2 > .84f ? (n3 > .75f ? ACQUA[8] : ACQUA[6]) : BOSCO[3];      // pozzanghere
      }
      if (ciglio && roccia <= .5f && s == 24) col = PRATO[10];
      else if (ciglio && s == 24) col = ROCCIA[9];
      if (cenere && ce.at(gx, gy) + (n2 - .5f) * .7f + (n3 - .5f) * .35f > .5f) { if (n3 + g * .3f > .35f) col = ROCCIA.f(limita(.12f + n2 * .22f + luce * .12f)); else if (g < .05f) col = COTTO[2]; }
      if (neve > .04f) { const float cop = neve * 1.5f + (n2 - .5f) * .5f + (n3 - .5f) * .25f; if (cop > .30f) col = NEVE.f(limita(.62f + (luce - .5f) * 1.15f + by * .08f - (cop < .42f ? .25f : 0), 0, .999f)); }
      riga[x] = col;
    }
  }
  // --- piccole cose che escono dalla propria cella: ciuffi, fiori, sassi, canne, cespugli
  Riquadro cp{su, {X * s, Y * s, s, s}};
  for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
    const int x = X + dx, y = Y + dy; if (!m.dentro(x, y)) continue; const int j = x + y * m.L;
    std::uint32_t k = trita(x, y, 301); auto caso = [&](int n) { k = k * 1664525u + 1013904223u; return int((k >> 12) % std::uint32_t(n)); };
    const int ox = x * s, oy = y * s;
    if (s == 12) { da_vicino(cp, m, j, ox, oy, st, secco, k); continue; }         // la carta di un mondo piccolo ha posto per simboli più ricchi
    if (s < 6) {                                                                // quella di un mondo grande, tre o quattro pixel per cella
      if (m.albero[j]) {
        const int tx = ox + 1 + caso(2), ty = oy + 1 + caso(2), g = m.vigore[j]; const bool pino = m.albero[j] == Pino, spoglio = st == 3 && !pino;
        const Rampa r = pino ? BOSCO : st == 2 && caso(5) ? AUTUNNO : spoglio ? LEGNO : FOGLIA; const int b = (m.albero[j] == Betulla ? 2 : m.albero[j] == Salice ? 1 : 0) - (st == 2 ? 1 + caso(2) : 0); const Px cima = m.neve[j] > .3f ? NEVE[6] : r[pino ? 7 : 6 + b];
        if (g < 70) cp.pixel(tx, ty, r[4 + b]);
        else if (s == 4 && g > 130) { cp.pixel(tx, ty - 2, cima); if (!pino) cp.pixel(tx + 1, ty - 2, r[6 + b]); cp.riempi({tx - 1, ty - 1, 3, 1}, r[pino ? 5 : 5 + b]); cp.riempi({tx - 1, ty, 3, 1}, r[pino ? 2 : 3 + b]); cp.pixel(tx + 1, ty, r[1]); }
        else { cp.pixel(tx, ty - 1, cima); if (!pino) cp.pixel(tx + 1, ty - 1, r[5 + b]); cp.pixel(tx, ty, r[4 + (pino ? 0 : b)]); cp.pixel(tx + 1, ty, r[pino ? 1 : 2 + b]); }
      }
      continue;
    }
    if (s == 6) {                                                               // la carta: alberi e opere come piccoli simboli
      if (m.albero[j]) {
        const int tx = ox + 2 + caso(2), ty = oy + 3 + caso(2), g = m.vigore[j]; const bool pino = m.albero[j] == Pino, spoglio = st == 3 && !pino;
        const Rampa r = pino ? BOSCO : st == 2 && caso(5) ? AUTUNNO : spoglio ? LEGNO : FOGLIA; const int b = (m.albero[j] == Betulla ? 2 : m.albero[j] == Salice ? 1 : 0) - (st == 2 ? 1 + caso(2) : 0);
        if (g < 70) { cp.pixel(tx, ty, r[5 + b]); cp.pixel(tx, ty + 1, r[2 + b]); }
        else if (pino) { cp.pixel(tx, ty - 3, r[7]); cp.riempi({tx - 1, ty - 2, 2, 1}, r[6]); cp.pixel(tx + 1, ty - 2, r[3]); cp.riempi({tx - 1, ty - 1, 3, 1}, r[4]); cp.riempi({tx - 2, ty, 3, 1}, r[4]); cp.riempi({tx + 1, ty, 2, 1}, r[1]); cp.pixel(tx, ty + 1, LEGNO[1]); }
        else { const int q2 = g > 150 ? 1 : 0; cp.riempi({tx - 1 - q2, ty - 2, 3 + q2, 3}, r[4 + b]); cp.riempi({tx - 1, ty - 3, 2 + q2, 1}, r[6 + b]); cp.pixel(tx - 1, ty - 2, r[7 + b]); cp.riempi({tx, ty, 2, 1}, r[2 + b]); cp.pixel(tx + 1, ty - 1, r[2 + b]); cp.pixel(tx, ty + 1, LEGNO[1]); if (m.neve[j] > .3f) cp.riempi({tx - 1, ty - 3, 2, 1}, NEVE[6]); }
      }
      continue;
    }
    const bool land = terra(m, j), innevato = m.neve[j] > .35f, libero = land && m.opera[j] < 0 && !m.cenere[j];
    if (!libero) continue;
    const float er = m.erba[j]; const bool sec = secco + (.36f - m.umido[j]) * 1.2f > .42f; const Rampa rp = sec ? SECCO : PRATO; const int al_ = sec ? 7 : 8;
    const int ciuffi = innevato ? int(er * 2) : m.usura[j] > 70 ? 0 : int(er * 9);
    for (int t = 0; t < ciuffi; ++t) {
      const int px = ox + caso(24), py = oy + caso(24), tipo = caso(5), tono = al_ + caso(3);
      if (tipo < 2) { cp.pixel(px, py, rp[tono - 5]); cp.pixel(px, py - 1, rp[tono - 2]); cp.pixel(px - 1, py - 2, rp[tono]); cp.pixel(px + 1, py - 2, rp[tono - 1]); }
      else if (tipo == 2) { cp.pixel(px, py, rp[tono - 5]); cp.pixel(px + 1, py, rp[tono - 5]); cp.pixel(px, py - 1, rp[tono - 1]); cp.pixel(px + 1, py - 2, rp[tono]); cp.pixel(px - 1, py - 1, rp[tono - 1]); cp.pixel(px + 2, py - 1, rp[tono - 2]); }
      else if (tipo == 3) { cp.pixel(px, py, rp[tono - 4]); cp.pixel(px, py - 1, rp[tono - 1]); cp.pixel(px, py - 2, rp[tono]); }
      else { cp.pixel(px, py, rp[tono]); cp.pixel(px + 2, py, rp[tono - 1]); cp.pixel(px + 1, py + 1, rp[tono - 5]); }
    }
    if (m.dacqua[j] == 1 && m.quota[j] < .5f && !innevato) for (int t = 0, n = 2 + caso(4); t < n; ++t) {                              // canne
      const int px = ox + caso(24), py = oy + 6 + caso(18), a = 5 + caso(5); for (int v = 0; v < a; ++v) cp.pixel(px + (v > a - 3 ? 1 : 0), py - v, (sec ? SECCO : FOGLIA)[3 + v / 2]); if (caso(3) == 0) { cp.pixel(px + 1, py - a, LEGNO[4]); cp.pixel(px + 1, py - a - 1, LEGNO[3]); }
    }
    if (caso(100) < 2 + int(limita(m.quota[j] - .45f) * 80)) for (int t = 0, n = 1 + caso(3); t < n; ++t) {                             // sassi
      const int px = ox + caso(22), py = oy + 4 + caso(18), l = 2 + caso(3); cp.riempi({px, py, l, 2}, ROCCIA[5]); cp.riempi({px, py - 1, l - 1, 1}, innevato ? NEVE[6] : ROCCIA[8]); cp.pixel(px + l - 1, py + 1, ROCCIA[2]); cp.riempi({px, py + 2, l, 1}, ROCCIA[1]);
    }
    if (m.frutti[j] > 3 || caso(100) < int(m.umido[j] * 7)) {                                                                          // cespugli, con le bacche se ci sono
      const int px = ox + 5 + caso(13), py = oy + 10 + caso(11); static const char* B[7] = {"..344..", ".45543.", "3565542", "4654432", "3543321", ".22211.", "..1.1.."};
      const Rampa r = st == 2 && m.albero[j] != Pino ? AUTUNNO : st == 3 ? LEGNO : FOGLIA;
      for (int b = 0; b < 7; ++b) for (int a = 0; a < 7; ++a) if (B[b][a] != '.' && !(st == 3 && ((a + b) & 1))) cp.pixel(px + a - 3, py + b - 6, innevato && b < 2 ? NEVE[5] : r[B[b][a] - '0' + 1]);
      if (m.frutti[j] > 3) for (int t = 0; t < 4; ++t) cp.pixel(px - 2 + caso(5), py - 5 + caso(4), FIORI[5]);
    }
    if (m.lettiera[j] > .9f && m.umido[j] > .5f && st == 2 && caso(3) == 0) { const int px = ox + caso(20), py = oy + 6 + caso(16); cp.riempi({px, py, 4, 1}, COTTO[5]); cp.riempi({px + 1, py - 1, 2, 1}, COTTO[6]); cp.riempi({px + 1, py + 1, 2, 1}, CREMA[4]); }
    if (m.arvicole[j] > 3 && !innevato) { const int px = ox + 4 + caso(16), py = oy + 4 + caso(16); cp.riempi({px, py, 4, 2}, TERRA[1]); cp.riempi({px - 1, py + 2, 6, 1}, TERRA[6]); cp.pixel(px + 1, py, NERO); }
    const Fiore& p = m.fiore[j];
    if (p.vivo && !innevato) {                                                                                                         // un fiore, il suo genotipo nei petali
      const int px = ox + 4 + caso(16), py = oy + 9 + caso(13); const int col = std::max(p.cromo[0] & 3, p.cromo[1] & 3) % 3; const bool macchie = (p.cromo[0] | p.cromo[1]) & 4;
      for (int t = 0; t < 3; ++t) {
        const int ax = px + (t == 1 ? -4 : t == 2 ? 4 : 0), ay = py + (t ? 2 : 0), a = p.eta < 8 ? 2 : 4 + (t == 0); if (t && p.eta < 14) continue;
        for (int v = 0; v < a; ++v) cp.pixel(ax, ay - v, FOGLIA[3 + v / 2]);
        cp.pixel(ax - 1, ay - 1, FOGLIA[6]); cp.pixel(ax + 1, ay - 2, FOGLIA[6]);
        if (p.eta < 14) continue;
        const Px ch = colore_fiore(col, true), sc = colore_fiore(col, false); const int hy = ay - a - 1;
        if (p.bocciolo || p.nettare > 0) { cp.riempi({ax - 1, hy - 1, 3, 3}, ch); cp.pixel(ax - 1, hy + 1, sc); cp.pixel(ax + 1, hy + 1, sc); cp.pixel(ax - 2, hy, ch); cp.pixel(ax + 2, hy, sc); cp.pixel(ax, hy - 2, ch); cp.pixel(ax, hy, macchie ? NERO : col == 1 ? COTTO[4] : FIORI[3]); }
        else { cp.riempi({ax - 1, hy, 2, 2}, FOGLIA[7]); cp.pixel(ax, hy, sc); }
      }
    }
  }
}

// Dipinge le celle in elenco su più fili: ognuna tocca soltanto i propri pixel.
void Paesaggio::lavora(const Mondo& m, const std::vector<int>& celle, int s, Tela& su) {
  static Squadra squadra(std::clamp(int(std::thread::hardware_concurrency()) / 3, 1, 7));
  squadra.insieme((celle.size() + 1) / 2, [&](size_t k) { for (size_t z = k * 2; z < std::min(k * 2 + 2, celle.size()); ++z) dipingi(m, celle[z], s, su); });
}
std::uint32_t Paesaggio::insieme(int c) const {
  const int i = g_.x(c), j = g_.y(c);
  std::uint32_t f = 1; for (int v = -1; v <= 1; ++v) for (int u = -1; u <= 1; ++u) if (g_.dentro(i + u, j + v)) f = std::rotl(f, 5) ^ (firma_[size_t(i + u + (j + v) * g_.L)] * 2654435761u);
  return f | 1;
}

// Ridipinge le celle mai viste, poi quelle cambiate finché c'è tempo. Il giro riprende da dove si era fermato: nessuna zona resta indietro.
template <class F> void Paesaggio::ripassa(const Mondo& m, int vista, int n, F cella, int s, Tela& su, double ms) {
  const auto t0 = std::chrono::steady_clock::now(); auto& fatta = fatta_[vista]; std::vector<int> nuove, vecchie;
  for (int k = 0; k < n; ++k) { const int c = cella((giro_[vista] % n + k) % n); const std::uint32_t d = fatta[size_t(c)]; if (!d) nuove.push_back(c); else if (d != insieme(c)) vecchie.push_back((giro_[vista] % n + k) % n); }
  for (const int c : nuove) fatta[size_t(c)] = insieme(c);
  lavora(m, nuove, s, su); size_t k = 0; const size_t mazzo = s == CELLA ? 24 : 240;
  while (k < vecchie.size() && std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() < ms) {
    std::vector<int> da; for (const size_t f = std::min(k + mazzo, vecchie.size()); k < f; ++k) { const int c = cella(vecchie[k]); fatta[size_t(c)] = insieme(c); da.push_back(c); }
    lavora(m, da, s, su);
  }
  completo_ = k == vecchie.size(); giro_[vista] = completo_ ? 0 : vecchie[k];
}
void Paesaggio::campo(Tela& t, const Mondo& m, int x, int y, double ms) {
  aggiorna(m);
  const int ax = std::max(0, x / CELLA), bx = std::min(m.L - 1, (x + t.w() - 1) / CELLA), ay = std::max(0, y / CELLA), by = std::min(m.A - 1, (y + t.h() - 1) / CELLA), w = bx - ax + 1;
  if (w > 0 && by >= ay) ripassa(m, 0, w * (by - ay + 1), [&](int q) { return ax + q % w + (ay + q / w) * m.L; }, CELLA, campo_, ms);
  for (int r = 0; r < t.h(); ++r) if (y + r >= 0 && y + r < campo_.h()) { const int a = std::max(0, -x), b = std::min(t.w(), campo_.w() - x); if (b > a) std::copy_n(campo_.riga(y + r) + x + a, b - a, t.riga(r) + a); }
}

void Paesaggio::carta(Tela& t, const Mondo& m, int x, int y, double ms) {
  aggiorna(m); ripassa(m, 1, m.N, [](int q) { return q; }, lato_carta(m), carta_, ms);
  for (int r = 0; r < carta_.h(); ++r) if (y + r >= 0 && y + r < t.h()) { const int a = std::max(0, -x), b = std::min(carta_.w(), t.w() - x); if (b > a) std::copy_n(carta_.riga(r) + a, b - a, t.riga(y + r) + x + a); }
}
}  // namespace gra
