#include "gra/scena.hpp"

#include <cmath>
#include <map>

namespace gra {
using namespace eco;
const SchedaVelo VELI[int(Velo::N)] = {
  {"Nessun velo", "Il mondo com'è."}, {"Umidità", "Acqua nel suolo."}, {"Nutrienti", "Minerali pronti per le radici."}, {"Temperatura", "Gradi, secondo quota e acque."},
  {"Pascolo", "Quanta erba resta da brucare."}, {"Tracce", "L'odore lasciato da una specie: guida prede e predatori."}, {"Territori", "Le terre rivendicate dai villaggi."},
  {"Costumi", "La variante più comune di un costume in ogni villaggio."}, {"Lingue", "Come si dice una parola, villaggio per villaggio."}, {"Ricchezza", "Beni medi per abitante."},
  {"Contagio", "Chi è malato, chi incuba, chi è guarito."}, {"Parentela", "Distanza genetica dall'individuo scelto."}};

Px colore_piano(int p) { return Px(UI_SERIE + std::clamp(p, 0, 5)); }
Px colore_specie(const Mondo& m, int s) { static const Px C[6] = {UI_ROSA, UI_ROSSO2, UI_VERDE2, UI_ORO, UI_BLU, UI_BIANCO}; return s < 6 ? colore_piano(m.specie[size_t(s)].piano) : C[size_t(s) % 6]; }
static Px scala(float x) { return Px(UI_SCALA + std::clamp(int(x * 8), 0, 7)); }
static Px stemma(int k) { return Px(STEMMI.inizio + (k % 12 + 12) % 12); }

void calcola_velo(Mappa& q, const Mondo& m, Velo v, int par, std::uint32_t rif) {
  if (q.tipo == v && q.giorno == m.giorno && q.par == par && q.rif == rif) return;
  q.tipo = v; q.giorno = m.giorno; q.par = par; q.rif = rif; q.legenda.clear(); q.cella.assign(size_t(m.N), VUOTO);
  auto rampa_ = [&](const char* basso, const char* alto) { for (int k = 0; k < 8; ++k) q.legenda.push_back({Px(UI_SCALA + k), k == 0 ? basso : k == 7 ? alto : ""}); };
  auto per_villaggio = [&](auto colore) { std::vector<Px> c(m.villaggi.size()); for (size_t k = 0; k < c.size(); ++k) c[k] = m.villaggi[k].finito < 0 ? colore(m.villaggi[k], int(k)) : VUOTO; for (int i = 0; i < m.N; ++i) if (m.terra_di[i] >= 0 && terra(m, i)) q.cella[size_t(i)] = c[size_t(m.terra_di[i])]; };
  switch (v) {
    case Velo::Umidita: for (int i = 0; i < m.N; ++i) if (terra(m, i)) q.cella[size_t(i)] = scala(m.umido[i]); rampa_("secco", "saturo"); break;
    case Velo::Nutrienti: for (int i = 0; i < m.N; ++i) if (terra(m, i)) q.cella[size_t(i)] = scala(m.minerale[i] / 1.6f); rampa_("0", "1,6 o più"); break;
    case Velo::Temperatura: for (int i = 0; i < m.N; ++i) q.cella[size_t(i)] = Px(UI_DIV + std::clamp(int((temperatura(m, i) + 12) / 44 * 9), 0, 8)); for (int k = 0; k < 9; ++k) q.legenda.push_back({Px(UI_DIV + k), k == 0 ? "−12°" : k == 4 ? "10°" : k == 8 ? "32°" : ""}); break;
    case Velo::Pascolo: for (int i = 0; i < m.N; ++i) if (terra(m, i)) q.cella[size_t(i)] = scala(m.erba[i]); rampa_("nudo", "folto"); break;
    case Velo::Tracce: if (par >= 0 && par < int(m.odore.size()) && !m.odore[size_t(par)].empty()) { float mx = .5f; for (const float x : m.odore[size_t(par)]) mx = std::max(mx, x); for (int i = 0; i < m.N; ++i) if (const float x = m.odore[size_t(par)][size_t(i)]; x > .02f) q.cella[size_t(i)] = scala(std::sqrt(x / mx)); } rampa_("debole", "forte"); break;
    case Velo::Territori: per_villaggio([&](const Villaggio& w, int) { return stemma(w.tinta); }); for (const auto& w : m.villaggi) if (w.finito < 0 && q.legenda.size() < 14) q.legenda.push_back({stemma(w.tinta), w.nome}); break;
    case Velo::Costumi: case Velo::Lingue: {
      const bool lingua = v == Velo::Lingue; std::vector<std::map<int, int>> voti(m.villaggi.size()); std::map<int, int> tot;
      for (const auto& a : m.animali) if (a.villaggio >= 0) { const int x = lingua ? a.parola[par % NPAROLE] : a.costume[par % NTRATTI]; ++voti[size_t(a.villaggio)][x]; ++tot[x]; }
      std::vector<std::pair<int, int>> ord; for (const auto& [x, n] : tot) ord.push_back({n, x}); std::sort(ord.rbegin(), ord.rend());
      auto tinta_di = [&](int x) { if (!lingua) return stemma(x * 2 + 1); for (size_t k = 0; k < ord.size(); ++k) if (ord[k].second == x) return k < 11 ? stemma(int(k)) : Px(UI_TENUE); return Px(UI_TENUE); };
      per_villaggio([&](const Villaggio&, int k) { int n = 0, x = -1; for (const auto& [y, c] : voti[size_t(k)]) if (c > n) { n = c; x = y; } return x < 0 ? Px(VUOTO) : tinta_di(x); });
      static const char* const GRADO[5] = {"per nulla", "poco", "in parte", "molto", "del tutto"};
      if (lingua) for (size_t k = 0; k < ord.size() && k < 11; ++k) q.legenda.push_back({stemma(int(k)), "«" + parola_detta(std::uint8_t(ord[k].second)) + "» " + std::to_string(ord[k].first)}); else for (int k = 0; k < NVALORI; ++k) q.legenda.push_back({stemma(k * 2 + 1), GRADO[k]});
    } break;
    case Velo::Ricchezza: { std::vector<float> b(m.villaggi.size()); for (const auto& a : m.animali) if (a.villaggio >= 0) b[size_t(a.villaggio)] += a.beni; float mx = 1; for (size_t k = 0; k < b.size(); ++k) { if (m.villaggi[k].abitanti) b[k] /= float(m.villaggi[k].abitanti); mx = std::max(mx, b[k]); } per_villaggio([&](const Villaggio&, int k) { return scala(b[size_t(k)] / mx); }); char s[24]; std::snprintf(s, sizeof s, "%.1f", double(mx)); for (char& c : s) if (c == '.') c = ','; rampa_("0", s); } break;
    case Velo::Contagio: q.legenda = {{UI_ROSSO2, "malato"}, {UI_ORO2, "in incubazione"}, {UI_BLU2, "guarito"}, {UI_BORDO2, "mai esposto"}}; break;
    case Velo::Parentela: for (int k = 0; k < 9; ++k) q.legenda.push_back({Px(UI_DIV + k), k == 0 ? "0 bit" : k == 4 ? "18" : k == 8 ? "36 o più" : ""}); break;
    default: break;
  }
}

void Scena::limita_vista(Veduta& v) {
  if (v.carta) return;
  const int L = v.forma.L, A = v.forma.A; auto lim = [](double c, double meta, double tot) { return meta * 2 >= tot ? tot / 2 : std::clamp(c, meta, tot - meta); };
  v.x = lim(v.x, v.area.w / 2.0, L * 24.0); v.y = lim(v.y, v.area.h / 2.0, A * 24.0);
}
void Scena::a_schermo(const Veduta& v, double wx, double wy, int& sx, int& sy) {
  if (v.carta) { const int c = v.lato(); sx = v.area.x + int(wx * c / 24) + (v.area.w - LARGO) / 2; sy = int(wy * c / 24); return; }
  sx = v.area.x + int(std::floor(wx - (v.x - v.area.w / 2.0))); sy = v.area.y + int(std::floor(wy - (v.y - v.area.h / 2.0)));
}
int Scena::cella_a(const Veduta& v, int sx, int sy) {
  int x, y; if (v.carta) { x = (sx - v.area.x - (v.area.w - LARGO) / 2) / v.lato(); y = sy / v.lato(); } else { x = int(std::floor((sx - v.area.x + std::floor(v.x - v.area.w / 2.0)) / 24)); y = int(std::floor((sy - v.area.y + std::floor(v.y - v.area.h / 2.0)) / 24)); }
  return v.forma.dentro(x, y) ? x + y * v.forma.L : -1;
}
void Scena::posizione(const Griglia& m, const Animale& a, float ora, double& x, double& y, double* dx, double* dy) {
  const float p = std::clamp(ora, 0.f, .9999f) * PASSI; const int k = int(p); float f = p - float(k); f = f * f * (3 - 2 * f);
  const int i = a.orma[k], j = a.orma[k + 1]; const double ox = 12 + (double(trita(int(a.id), 1)) / 4294967296.0 - .5) * 15, oy = 15 + (double(trita(int(a.id), 2)) / 4294967296.0 - .5) * 13;
  x = m.x(i) * 24 + ox + (m.x(j) - m.x(i)) * 24.0 * double(f); y = m.y(i) * 24 + oy + (m.y(j) - m.y(i)) * 24.0 * double(f);
  if (dx) *dx = m.x(j) - m.x(i); if (dy) *dy = m.y(j) - m.y(i);
}
std::uint32_t Scena::animale_a(int sx, int sy) const {
  std::uint32_t id = 0; int meglio = 1 << 30;
  for (const auto& p : presenti_) { const int dx = sx - p.x, dy = sy - (p.y - p.h / 2), d = dx * dx + dy * dy; if (std::abs(dx) <= std::max(4, p.h / 2) && std::abs(dy) <= p.h / 2 + 3 && d < meglio) { meglio = d; id = p.id; } }
  return id;
}

namespace {
struct Cosa { int y; const Figura* f; int x; bool specchio; std::int8_t tipo; std::uint32_t id; };       // tipo 1: animale
const std::array<Px, 256>& misto(Px c) {                                        // tabella che vela con il colore c
  static std::map<Px, std::array<Px, 256>> M; const auto it = M.find(c); if (it != M.end()) return it->second;
  const Tavolozza b = tavolozza_base(); std::array<Px, 256> l{}; const std::uint32_t k = b.rgb[c];
  for (size_t i = 0; i < 256; ++i) { const std::uint32_t o = b.rgb[i]; std::uint32_t r = 0; for (const int s : {16, 8, 0}) r |= (((o >> s) & 255) * 42 / 100 + ((k >> s) & 255) * 58 / 100) << s; l[i] = vicino(r); }
  return M.emplace(c, l).first->second;
}
Px spia(const Mondo& m, const Animale& a, Velo v, const Animale* rif) {
  if (v == Velo::Contagio) return a.morbo == 2 ? UI_ROSSO2 : a.morbo == 1 ? UI_ORO2 : a.morbo == 3 ? UI_BLU2 : UI_BORDO2;
  if (v == Velo::Parentela) { const Genoma& g = rif ? rif->g : m.specie[size_t(a.specie)].prototipo; return Px(UI_DIV + std::clamp(distanza_genetica(a.g, g) / 4, 0, 8)); }
  return VUOTO;
}
// Le opere sulla carta: tre pixel di colore in un mondo vasto, dodici pixel di disegno in uno piccolo.
// Lettere: p P paglia, c C cotto, m M muro chiaro, r R roccia, l L legno, s stemma del villaggio, f fuoco o lume, a acqua, o oro, . niente
void opera_in_carta(Tela& t, const Edificio& e, int x, int y, int c, bool notte, Px st, bool neve) {
  if (e.tipo == Opera::Campo) {
    t.riempi({x, y, c, c}, TERRA[4]); const Px solco = e.rudere ? PRATO[4] : e.crescita > .7f ? PAGLIA[6] : e.crescita > .1f ? FOGLIA[7] : TERRA[6];
    for (int j = 1; j < c; j += 2) { t.riempi({x, y + j, c, 1}, solco); if (c == 12 && !e.rudere && e.crescita > .1f) for (int i = 0; i < c; ++i) if (trita(x + i, y + j, 9) % 3 == 0) t.pixel(x + i, y + j - (e.crescita > .5f), e.crescita > .7f ? PAGLIA[7] : FOGLIA[int(8 + trita(i, j) % 2)]); }
    return;
  }
  if (c == 12) {
    static const char* const D[int(Opera::N)][12] = {
      {"............", "....pPPp....", "...pPPPPp...", "..pPPpPPPp..", ".pPPPPPpPPp.", ".pppppppppp.", "..MMMMMMMm..", "..MsMlLMfm..", "..MMMlLMMm..", "..mmmlLmmm..", "............", nullptr},
      {".....pp.....", "...pPPPPp...", "..pPPPPPPp..", ".pPPpPPPpPp.", "..LlLlLlLl..", "..LlLllLLl..", "..LlLsslLl..", "..LlLllLLl..", "...l....l...", "...l....l...", "............", nullptr},
      {nullptr},
      {"....cCCc....", "...cCCCCc...", "....l..l....", "....l..l....", "...RRRRRr...", "...RaaaRr...", "...rRRRrr...", "...rRrRrr...", "....rrrr....", "............", "............", nullptr},
      {"............", "....pPp.....", "...pPPPp....", "...poPop....", "..pPPPPPp...", "..pooPoop...", "..pPPlPPp...", "...pppppp...", "...l...l....", "............", "............", nullptr},
      {"..r.........", "..R..cCCc...", "..RcCCCCCc..", ".cCCCcCCCCc.", ".cccccccccc.", ".MMMMMMMMMm.", ".MsMffMMMMm.", ".MMMffMlLMm.", ".mmmffmlLmm.", "............", "............", nullptr},
      {"....RR......", "...RRRr.....", "...RRRr.....", "...RRrr.....", "...RsRr.....", "..RRRrr.....", "..RRRRrr....", "..RrRRrr....", "..rrrrrrr...", "............", "............", nullptr},
      {"............", ".sMsMsMsMsM.", ".sMsMsMsMsM.", ".s.s.s.s.s..", ".l........l.", ".l.oo.cc..l.", ".lLLLLLLLLl.", ".lllllllLll.", ".l...l....l.", "............", "............", nullptr},
      {".....cc.....", "...cCCCCc...", ".cCCCCCCCCc.", ".cccccccccc.", "..MmMmMmMm..", "..MmMfMmMm..", "..MmMfMmMm..", "..MmMfMmMm..", ".RRRRRRRRRr.", ".rrrrrrrrrr.", "............", nullptr},
      {"M....MM....M", ".M..cCCc..M.", "..McCCCCcM..", "...MccccM...", "...MMLMMm...", "..MMMMlMm...", ".M.MMsMmm.M.", "M..MMMMmm..M", "...MlLMmm...", "...mlLmmm...", "............", nullptr},
      {"............", "............", "....RRr.....", "...RRRRr....", "...RrrRr....", "...RRRRr....", "...RsRRr....", "...RRRrr....", "..PrrrrrpP..", "............", "............", nullptr}};
    if (e.rudere) { static const char* const Q[12] = {"............", "............", "...R........", "...Rr....R..", "..RRr...RRr.", "..RRr.l.Rrr.", "..RrrlL.rRr.", ".rRRrrLrRRr.", ".rrrrrrrrrrr", "............", "............", nullptr}; for (int j = 0; Q[j]; ++j) for (int i = 0; i < 12; ++i) if (Q[j][i] != '.') t.pixel(x + i, y + j, Q[j][i] == 'R' ? ROCCIA[7] : Q[j][i] == 'r' ? ROCCIA[4] : LEGNO[3]); return; }
    t.ombra(x + 7, y + 10, 6, 2, 3); const auto* d = D[int(e.tipo)];
    for (int j = 0; d[j]; ++j) for (int i = 0; i < 12; ++i) { const char q = d[j][i]; if (q == '.') continue; const bool cima = j == 0 || d[j - 1][i] == '.';
      Px k = NERO; switch (q) { case 'p': k = PAGLIA[3]; break; case 'P': k = PAGLIA[5 + int(trita(i, j, 3) & 1)]; break; case 'c': k = COTTO[2]; break; case 'C': k = COTTO[4 + int(trita(i, j, 3) & 1)]; break; case 'm': k = CREMA[1]; break; case 'M': k = CREMA[4]; break; case 'r': k = ROCCIA[3]; break; case 'R': k = ROCCIA[7]; break; case 'l': k = LEGNO[1]; break; case 'L': k = LEGNO[4]; break; case 's': k = st; break; case 'f': k = notte || e.tipo == Opera::Officina ? LUCE[1] : ACQUA[3]; break; case 'a': k = ACQUA[7]; break; case 'o': k = PAGLIA[7]; break; default: break; }
      if (neve && cima && (q == 'p' || q == 'P' || q == 'c' || q == 'C' || q == 'R')) k = NEVE[7];
      t.pixel(x + i, y + j, k); }
    return;
  }
  const Px te = e.tipo == Opera::Casa ? PAGLIA[6] : e.tipo == Opera::Menhir || e.tipo == Opera::Tomba ? ROCCIA[7] : COTTO[5];
  if (c == 6) {
    if (e.rudere) { t.riempi({x + 1, y + 2, 4, 3}, ROCCIA[4]); t.pixel(x + 2, y + 1, ROCCIA[7]); return; }
    t.riempi({x + 1, y + 3, 4, 3}, CREMA[3]); t.pixel(x + 2, y + 4, LEGNO[1]); t.riempi({x, y + 1, 6, 2}, te); t.riempi({x + 1, y, 4, 1}, te); t.riempi({x, y + 2, 6, 1}, OMBRA[4][te]); if (notte) t.pixel(x + 3, y + 4, LUCE[1]); return;
  }
  if (e.rudere) { t.riempi({x, y + 1, c - 1, c - 1}, ROCCIA[4]); t.pixel(x, y, ROCCIA[7]); return; }
  t.riempi({x, y, c, c / 2}, te); t.riempi({x, y + c / 2, c, 1}, OMBRA[4][te]); if (c == 4) t.riempi({x, y + 3, 4, 1}, CREMA[3]); if (notte) t.pixel(x + 1, y + c - 1, LUCE[1]);
}
// Le bestie sulla carta di un mondo piccolo: una sagoma per piano corporeo, con il contorno scuro. 6: chi vive in un villaggio.
void sagoma(Tela& t, int piano, int x, int y, bool sinistra, Px c) {
  static const char* const F[7][8] = {
    {"...#.", "...#.", ".###.", "#####", "#.##.", nullptr}, {"....#.#", "....##.", "#####..", "#####..", "#..#...", "#..#...", nullptr}, {".#####.", "#######", ".######", ".#..#..", nullptr},
    {"......#.", "##...###", ".######.", "..####..", "..#..#..", nullptr}, {"......#.", "#....###", "#######.", ".######.", ".#...#..", ".#...#..", nullptr}, {"..####..", ".######.", "########", "..#..#..", nullptr}, {".##.", ".##.", "####", "####", ".##.", ".##.", nullptr}};
  const auto* f = F[std::clamp(piano, 0, 6)]; int h = 0; while (f[h]) ++h; const int w = int(std::char_traits<char>::length(f[0]));
  auto pieno = [&](int i, int j) { return i >= 0 && j >= 0 && i < w && j < h && f[j][sinistra ? w - 1 - i : i] == '#'; };
  for (int j = -1; j <= h; ++j) for (int i = -1; i <= w; ++i) if (pieno(i, j)) t.pixel(x - w / 2 + i, y - h + j, j == h - 1 && piano != 6 ? OMBRA[4][c] : c); else if (pieno(i - 1, j) || pieno(i + 1, j) || pieno(i, j - 1) || pieno(i, j + 1)) t.pixel(x - w / 2 + i, y - h + j, NERO);
}
}  // namespace

void Scena::disegna(Tela& t, const Mondo& m, const Veduta& v0) {
  Veduta v = v0; v.forma = m; limita_vista(v); presenti_.clear(); t.taglia(v.area); if (v.carta) t.riempi(v.area, ACQUA[2]);
  const int X0 = int(std::floor(v.x - v.area.w / 2.0)), Y0 = int(std::floor(v.y - v.area.h / 2.0));
  const double tempo = v.tempo; const int ft = int(tempo * 8);
  auto sch = [&](double x, double y, int& a, int& b) { a_schermo(v, x, y, a, b); };
  if (v.carta) suolo.carta(t, m, v.area.x + (v.area.w - LARGO) / 2, 0); else suolo.campo(t, m, X0 - v.area.x, Y0 - v.area.y);
  calcola_velo(mappa_, m, v.velo, v.par, v.velo == Velo::Parentela ? v.scelto : 0);
  const Animale* rif = v.velo == Velo::Parentela && v.scelto ? trova(m, v.scelto) : nullptr;
  const int c = v.lato();
  const int ax = v.carta ? 0 : std::max(0, X0 / 24 - 1), bx = v.carta ? m.L - 1 : std::min(m.L - 1, (X0 + v.area.w) / 24 + 1), ay = v.carta ? 0 : std::max(0, Y0 / 24 - 1), by = v.carta ? m.A - 1 : std::min(m.A - 1, (Y0 + v.area.h) / 24 + 3);
  auto angolo = [&](int x, int y, int& sx, int& sy) { sch(x * 24.0, y * 24.0, sx, sy); };
  if (v.velo != Velo::Nessuno && v.velo != Velo::Contagio && v.velo != Velo::Parentela)
    for (int y = ay; y <= by; ++y) for (int x = ax; x <= bx; ++x) if (const Px q = mappa_.cella[size_t(x + y * m.L)]) {
      int sx, sy; angolo(x, y, sx, sy); const auto& l = misto(q); const Rett r = t.taglio();
      for (int j = std::max(sy, r.y); j < std::min(sy + c, r.y + r.h); ++j) { Px* p = t.riga(j); for (int i = std::max(sx, r.x); i < std::min(sx + c, r.x + r.w); ++i) p[i] = l[p[i]]; }
      const bool zone = v.velo == Velo::Territori || v.velo == Velo::Costumi || v.velo == Velo::Lingue || v.velo == Velo::Ricchezza;
      if (zone) { const int me = m.terra_di[x + y * m.L]; auto diversa = [&](int u, int w) { return !m.dentro(u, w) || m.terra_di[u + w * m.L] != me; }; if (diversa(x - 1, y)) t.riempi({sx, sy, 1, c}, q); if (diversa(x + 1, y)) t.riempi({sx + c - 1, sy, 1, c}, q); if (diversa(x, y - 1)) t.riempi({sx, sy, c, 1}, q); if (diversa(x, y + 1)) t.riempi({sx, sy + c - 1, c, 1}, q); }
    }

  if (v.carta) {                                                                // ---- la carta: tutto il mondo in uno schermo
    for (const auto& e : m.opere) if (e.rudere != 2 && e.cella >= 0) { int sx, sy; angolo(m.x(e.cella), m.y(e.cella), sx, sy); opera_in_carta(t, e, sx, sy, c, v.notte > .4f, e.villaggio >= 0 ? stemma(m.villaggi[size_t(e.villaggio)].tinta) : ROCCIA[5], m.neve[e.cella] > .35f); }
    for (int i = 0; i < m.N; ++i) { if (!m.fuoco[i] && !m.muro[i] && !m.diga[i]) continue; int sx, sy; angolo(m.x(i), m.y(i), sx, sy); if (m.muro[i]) { t.riempi({sx, sy + c / 6, c, std::max(2, c * 2 / 3)}, ROCCIA[6]); t.riempi({sx, sy + c / 6, c, std::max(1, c / 6)}, ROCCIA[9]); if (c == 12) for (int k = 0; k < 3; ++k) { t.riempi({sx + k * 4 + 1, sy + 5, 1, 2}, ROCCIA[3]); t.riempi({sx + k * 4 + 3, sy + 7, 1, 2}, ROCCIA[3]); } } if (m.diga[i]) { t.riempi({sx, sy + c / 3, c, std::max(1, c / 3)}, LEGNO[4]); if (c == 12) for (int k = 0; k < 5; ++k) t.riempi({sx + k * 5 / 2, sy + 4 + k % 2 * 2, 3, 1}, LEGNO[k & 1 ? 2 : 6]); } if (m.fuoco[i]) for (int k = 0; k < c * c / 4; ++k) t.pixel(sx + int(trita(i, k, ft) % unsigned(c)), sy + int(trita(i, k + 20, ft) % unsigned(c)), FUOCO[int(trita(i, k, ft + 1) % 6)]); }
    for (const auto& a : m.animali) {
      double x, y, dx = 0; posizione(m, a, v.ora, x, y, &dx); int sx, sy; sch(x, y, sx, sy); const Px s = spia(m, a, v.velo, rif), q = s ? s : a.villaggio >= 0 ? stemma(m.villaggi[size_t(a.villaggio)].tinta) : colore_specie(m, a.specie); const bool grosso = a.t.massa > 1.2f;
      if (c == 12) sagoma(t, a.villaggio >= 0 ? 6 : m.specie[size_t(a.specie)].piano, sx, sy, dx != 0 ? dx < 0 : a.verso < 0, q);
      else if (c == 6) { const int d = grosso ? 3 : 2; t.riempi({sx, sy, d, d}, NERO); t.riempi({sx, sy - 1, d, d}, q); }
      else { const int d = grosso ? 2 : 1; t.riempi({sx, sy, d, c == 4 ? 2 : 1}, NERO); t.riempi({sx, sy - 1, d, c == 4 && grosso ? 2 : 1}, q); }
      if (a.id == v.scelto) { const Px l = int(tempo * 3) & 1 ? UI_BIANCO : UI_ORO2; t.cornice({sx - 4, sy - 5, 10, 10}, NERO); t.cornice({sx - 5, sy - 6, 12, 12}, l); }
      presenti_.push_back({a.id, sx + 1, sy + 1, std::max(6, c)});
    }
    for (const auto& q : m.carovane) if (q.viva && !q.via.empty()) { const float p = std::clamp(q.prima + (q.punto - q.prima) * v.ora, 0.f, float(q.via.size() - 1)); const int k = q.via[size_t(p)]; int sx, sy; angolo(m.x(k), m.y(k), sx, sy); const int w = c > 6 ? 9 : c < 6 ? 4 : 6, h = c > 6 ? 6 : c < 6 ? 3 : 4; t.riempi({sx - 1, sy + 1, w, h}, NERO); t.riempi({sx, sy + 2, w - 2, h - 2}, UI_BIANCO); if (c > 6) { t.riempi({sx, sy + 5, 7, 1}, LEGNO[4]); t.pixel(sx + 1, sy + 6, LEGNO[7]); t.pixel(sx + 5, sy + 6, LEGNO[7]); } }
  } else {                                                                      // ---- il campo
    static std::vector<Cosa> cose; cose.clear(); static std::vector<Figura> campi; campi.clear(); campi.reserve(size_t((bx - ax + 1) * (by - ay + 1)));
    const float vento = m.clima.vento;
    for (const auto& e : m.opere) if (e.tipo == Opera::Campo && !e.rudere && e.cella >= 0) { const int x = m.x(e.cella), y = m.y(e.cella); if (x < ax || x > bx || y < ay || y > by || campi.size() >= campi.capacity()) continue; int sx, sy; angolo(x, y, sx, sy); campi.push_back(campo_coltivato(e.crescita, e.resa, m.neve[e.cella] > .3f, e.variante, m.giorno)); t.figura(campi.back(), sx, sy); }
    for (int y = ay; y <= by; ++y) for (int x = ax; x <= bx; ++x) {
      const int i = x + y * m.L; int sx, sy; angolo(x, y, sx, sy);
      if (m.carogna[i] > .25f) t.figura(ossa(), sx + 7 + int(trita(i, 5) % 10), sy + 8 + int(trita(i, 6) % 10));
      if (m.albero[i]) {
        const int px = sx + 7 + int(trita(x, y, 11) % 10), py = sy + 14 + int(trita(x, y, 12) % 9); const Figura& f = albero(m.albero[i], m.vigore[i], m.giorno, m.neve[i] > .35f, int(trita(x, y, 13) % 5));
        if (m.vigore[i] > 60) t.ombra(px + 4, py, 5 + m.vigore[i] / 22, 3 + m.vigore[i] / 70, 4);
        cose.push_back({py, &f, px, bool(trita(x, y, 14) & 1), 0, 0});
      }
      if (m.muro[i]) { auto w = [&](int a, int b) { return m.dentro(a, b) && m.muro[a + b * m.L]; }; cose.push_back({sy + 17, &muro((w(x + 1, y) ? 1 : 0) | (w(x - 1, y) ? 2 : 0) | (w(x, y - 1) ? 4 : 0) | (w(x, y + 1) ? 8 : 0), int(trita(x, y, 15) % 3)), sx, false, 2, 0}); }
      if (m.diga[i]) cose.push_back({sy + 14, &diga(), sx + 12, bool(i & 1), 0, 0});
      if (m.fuoco[i]) { cose.push_back({sy + 18, &fiamma(ft + i * 7), sx + 8, bool(i & 1), 0, 0}); cose.push_back({sy + 23, &fiamma(ft + i * 5 + 3), sx + 17, !(i & 1), 0, 0}); }
      if (m.arvicole[i] > 2 && m.neve[i] < .3f) for (int k = 0; k < int(m.arvicole[i]) / 3; ++k) { const std::uint32_t q = trita(i, k, int(tempo * .7 + k * .37)); if (q % 3 == 0) t.figura(arvicola(int(q >> 5 & 1)), sx + int(q >> 8 & 15) + 4, sy + int(q >> 14 & 15) + 4, q >> 20 & 1); }
    }
    for (const auto& e : m.opere) if ((e.tipo != Opera::Campo || e.rudere == 1) && e.rudere != 2 && e.cella >= 0) {
      const int x = m.x(e.cella), y = m.y(e.cella); if (x < ax - 1 || x > bx + 1 || y < ay - 1 || y > by + 2 || e.tipo == Opera::Campo) continue; int sx, sy; angolo(x, y, sx, sy);
      const Figura& f = opera(e.tipo, e.variante, e.villaggio >= 0 ? m.villaggi[size_t(e.villaggio)].tinta : 11, e.rudere, int(tempo * (1.5 + 5 * vento)));
      t.ombra(sx + 14, sy + 20, f.w / 2, 5, 4); cose.push_back({sy + 21, &f, sx + 12, false, 0, 0});
    }
    for (const auto& n : m.nidi) if (n.vivo && n.arnia < 0) { const int x = m.x(n.cella), y = m.y(n.cella); if (x < ax || x > bx || y < ay || y > by) continue; int sx, sy; angolo(x, y, sx, sy); cose.push_back({sy + 18, &nido(), sx + 18, false, 0, 0}); }
    for (const auto& a : m.animali) {
      double x, y, dx, dy; posizione(m, a, v.ora, x, y, &dx, &dy); int sx, sy; sch(x, y, sx, sy); if (sx < v.area.x - 40 || sy < v.area.y - 10 || sx > v.area.x + v.area.w + 40 || sy > v.area.y + v.area.h + 50) continue;
      const Aspetto q = aspetto(m, a); const bool va = dx != 0 || dy != 0; Posa p = Posa::Fermo; Vista w = Profilo; bool sp = a.verso < 0; const double fase = tempo + double(a.id % 97) * .13;
      if (va) { p = Posa(int(fase * (a.t.massa < 1 ? 9 : 6)) & 3); sp = dx < 0; w = dx && dy ? (dy > 0 ? TreQuarti : TreQuartiDietro) : dx ? Profilo : dy > 0 ? Fronte : Dietro; }
      else {
        const int lento = int(fase / 2.3 + double(a.id % 13)); if (trita(int(a.id), lento, 3) % 5 == 0) sp = !sp; w = trita(int(a.id), lento, 4) % 4 == 0 ? TreQuarti : Profilo;
        switch (a.atto) { case Atto::Bruca: case Atto::Beve: p = Posa::Bruca; break; case Atto::Riposa: p = (trita(int(a.id), lento, 5) % 3) ? Posa::Giace : Posa::Fermo; break;
          case Atto::Raccoglie: case Atto::Coltiva: case Atto::Taglia: case Atto::Costruisce: case Atto::Combatte: case Atto::Cura: p = int(fase * 3) & 1 ? Posa::Lavora1 : Posa::Lavora0; break; case Atto::Insegna: case Atto::Rito: p = int(fase * 1.2) & 1 ? Posa::Lavora0 : Posa::Fermo; w = Fronte; break; default: break; }
        if (!q.civile && (p == Posa::Lavora0 || p == Posa::Lavora1)) p = Posa::Bruca;
      }
      const Figura& f = creatura(q, p, w); const int r = int((q.civile ? 6.f : 7.f + 2.4f * a.t.massa) * (.5f + .5f * q.crescita));
      t.ombra(sx + 1, sy, std::min(r, 17), 2 + r / 6, 4);
      if (a.id == v.scelto) { const Px l = int(tempo * 3) & 1 ? UI_BIANCO : UI_ORO2; for (int k = 0; k < 40; ++k) { const float g = float(k) * .15708f; if (k % 5 < 3) t.pixel(sx + int(std::lround(float(r + 5) * std::cos(g))), sy + int(std::lround(float(r / 3 + 4) * std::sin(g))), l); } }
      cose.push_back({sy, &f, sx, sp, 1, a.id}); presenti_.push_back({a.id, sx, sy, q.civile ? 26 : 12 + r});
    }
    static const Figura* spalle = nullptr; (void)spalle;
    for (const auto& q : m.carovane) if (q.viva && !q.via.empty()) {
      const float p = std::clamp(q.prima + (q.punto - q.prima) * v.ora, 0.f, float(q.via.size()) - 1.001f); const int k = std::max(0, int(p)), a = q.via[size_t(k)], b = q.via[std::min(q.via.size() - 1, size_t(k) + 1)]; const float g = p - float(k); int sx, sy; sch((m.x(a) + (m.x(b) - m.x(a)) * g) * 24.0 + 12, (m.y(a) + (m.y(b) - m.y(a)) * g) * 24.0 + 15, sx, sy);
      if (sx > -60 && sx < 1020 && sy > -20 && sy < 600) { const bool sp = m.x(b) < m.x(a); t.ombra(sx, sy + 1, 11, 3, 4); cose.push_back({sy + 1, &carretto(m.villaggi[size_t(q.da)].tinta, q.punto > q.prima ? ft / 2 : 0), sx, sp, 0, 0}); }
    }
    std::stable_sort(cose.begin(), cose.end(), [](const Cosa& a, const Cosa& b) { return a.y < b.y; });
    for (const auto& q : cose) t.figura(*q.f, q.x, q.y, q.specchio);
    // chi è scelto resta visibile anche dietro una chioma
    if (v.scelto) for (const auto& q : cose) if (q.tipo == 1 && q.id == v.scelto) { const Figura& f = *q.f; for (int j = 0; j < f.h; ++j) for (int i = 0; i < f.w; ++i) if (f.at(i, j) == NERO) { const int X = q.specchio ? q.x - (f.w - 1 - f.px) + (f.w - 1 - i) : q.x - f.px + i, Y = q.y - f.py + j; if (t.leggi(X, Y) != NERO) t.pixel(X, Y, UI_ORO2); } }
    if (v.velo == Velo::Contagio || v.velo == Velo::Parentela) for (const auto& q : cose) if (q.tipo == 1) if (const Animale* a = trova(m, q.id)) { const int h = q.y - (a->villaggio >= 0 ? 32 : 24); t.riempi({q.x - 3, h - 1, 7, 5}, NERO); t.riempi({q.x - 2, h, 5, 3}, spia(m, *a, v.velo, rif)); }
    for (const auto& b : m.bombi) { const float p = v.ora * PASSI; const int k = std::min(PASSI - 1, int(p)); const int a = b.orma[k], z = b.orma[k + 1]; const float g = p - float(k), o = float(tempo) * 3 + float(b.id) * 1.7f; int sx, sy; sch((m.x(a) + (m.x(z) - m.x(a)) * g) * 24.0 + 12 + 7 * std::sin(o), (m.y(a) + (m.y(z) - m.y(a)) * g) * 24.0 + 10 + 5 * std::sin(o * 1.31f), sx, sy); t.pixel(sx, sy + 9, TERRA[1]); t.figura(bombo(int(tempo * 18) + int(b.id)), sx, sy); }
    // fumo dai camini e dai fuochi
    for (const auto& e : m.opere) if (!e.rudere && e.cella >= 0 && (e.tipo == Opera::Officina || (e.tipo == Opera::Casa && m.clima.temperatura < 12))) { int sx, sy; angolo(m.x(e.cella), m.y(e.cella), sx, sy); if (sx < -30 || sx > 990 || sy < -40 || sy > 600) continue; for (int k = 0; k < 5; ++k) { const double f = std::fmod(tempo * .45 + k * .2 + double(e.cella % 17) * .07, 1.0); const int x = sx + (e.tipo == Opera::Officina ? 5 : 20) + int(f * f * 16 * (.4 + vento)) + int(2 * std::sin(f * 9 + k)), y = sy - (e.tipo == Opera::Officina ? 12 : 16) - int(f * 24), r = 1 + int(f * 3); if (int(trita(k, e.cella, 3) % 10) < 10 - int(f * 7)) for (int j = -r; j <= r; ++j) for (int i = -r; i <= r; ++i) if (i * i + j * j <= r * r + 1 && ((x + i + y + j) & 1)) t.pixel(x + i, y + j, i + j < 0 ? ROCCIA[9] : ROCCIA[7]); } }
    for (int y = ay; y <= by; ++y) for (int x = ax; x <= bx; ++x) if (m.fuoco[x + y * m.L]) { int sx, sy; angolo(x, y, sx, sy); for (int k = 0; k < 6; ++k) { const double f = std::fmod(tempo * .6 + k * .17 + (x * 5 + y) * .1, 1.0); const int px = sx + 12 + int(f * 18 * vento) + int(3 * std::sin(f * 8 + k + x)), py = sy - int(f * 34), r = 2 + int(f * 3); for (int j = -r; j <= r; ++j) for (int i = -r; i <= r; ++i) if (i * i + j * j <= r * r && ((px + i) ^ (py + j)) & 1) t.pixel(px + i, py + j, ROCCIA[2 + k % 3]); if (k < 3) t.pixel(px + k * 3 - 4, py + 6, FUOCO[4]); } }
  }

  // ---- luce: nuvole che passano, crepuscolo, finestre accese
  const int cielo = m.clima.cielo; const bool ombre = v.meteo && cielo >= 1 && cielo < 4;
  if (v.notte > .02f || ombre) {
    constexpr int Q = 8; const int gw = v.area.w / Q + 2, gh = v.area.h / Q + 2; static std::vector<float> g; g.assign(size_t(gw * gh), v.notte * 9.6f);
    const float sc = 24.f / float(c); const float ox = v.carta ? 0 : float(X0), oy = v.carta ? 0 : float(Y0), corsa = float(tempo) * (14 + 40 * m.clima.vento);
    if (ombre) for (int y = 0; y < gh; ++y) for (int x = 0; x < gw; ++x) { const float wx = ox + float(x * Q) * sc - corsa, wy = oy + float(y * Q) * sc - corsa * .35f, n = onde(wx / 330, wy / 240, 401) * .65f + onde(wx / 130, wy / 100, 402) * .35f; g[size_t(y * gw + x)] += std::clamp((n - (cielo == 1 ? .54f : .40f)) * 14, 0.f, 2.6f) + (cielo >= 2 ? 1.f : 0); }
    if (v.notte > .1f) {
      auto lume = [&](int sx, int sy, float r, float forza) { const int cx0 = (sx - v.area.x) / Q, cy0 = (sy - v.area.y) / Q, k = int(r / Q) + 1; for (int y = std::max(0, cy0 - k); y <= std::min(gh - 1, cy0 + k); ++y) for (int x = std::max(0, cx0 - k); x <= std::min(gw - 1, cx0 + k); ++x) { const float d = std::hypot(float(x * Q + v.area.x - sx), float(y * Q + v.area.y - sy)) / r; if (d < 1) { float& z = g[size_t(y * gw + x)]; z = std::max(0.f, z - forza * (1 - d) * 11.f); } } };
      for (const auto& e : m.opere) if (!e.rudere && e.cella >= 0 && e.tipo != Opera::Campo && e.tipo != Opera::Tomba && e.tipo != Opera::Arnia) { int sx, sy; angolo(m.x(e.cella), m.y(e.cella), sx, sy); lume(sx + c / 2, sy + c / 2, v.carta ? 5.f + 1.5f * float(c) : 62.f, e.tipo == Opera::Officina ? .95f : .7f); }
      for (int y = ay; y <= by; ++y) for (int x = ax; x <= bx; ++x) if (m.fuoco[x + y * m.L]) { int sx, sy; angolo(x, y, sx, sy); lume(sx + c / 2, sy + c / 2, (v.carta ? 4.f * float(c) : 96.f) + 6 * std::sin(float(tempo) * 11 + float(x)), 1); }
    }
    for (int y = 0; y < v.area.h; ++y) { const int gy = y / Q; const float fy = float(y % Q) / Q; Px* p = t.riga(v.area.y + y) + v.area.x; const float *a = &g[size_t(gy * gw)], *b = a + gw;
      for (int x = 0; x < v.area.w; ++x) { const int gx = x / Q; const float fx = float(x % Q) / Q, l = (a[gx] * (1 - fx) + a[gx + 1] * fx) * (1 - fy) + (b[gx] * (1 - fx) + b[gx + 1] * fx) * fy; const int k = int(l + (float(BAYER[y & 7][x & 7]) + .5f) / 64); if (k > 0) p[x] = OMBRA[size_t(std::min(k, BUI - 1))][p[x]]; } }
  }
  if (v.meteo && cielo >= 2 && !v.carta) {                                      // pioggia, neve, lampi
    const int n = cielo == 4 ? 260 : cielo == 3 ? 520 : 320; const float in = (m.clima.vento - .2f) * 5;
    for (int k = 0; k < n; ++k) {
      const std::uint32_t a = trita(k, 7, 1), b = trita(k, 9, 2);
      if (cielo == 4) { const double y = std::fmod(double(a % 600) + tempo * (34 + a % 23), v.area.h), x = std::fmod(double(b % 1000) + tempo * 12 * double(in) + 9 * std::sin(tempo + k), v.area.w); const int X = v.area.x + int(x < 0 ? x + v.area.w : x), Y = v.area.y + int(y); t.pixel(X, Y, NEVE[7]); if (k % 3 == 0) { t.pixel(X + 1, Y, NEVE[6]); t.pixel(X, Y + 1, NEVE[5]); } }
      else { const double y = std::fmod(double(a % 700) + tempo * (560 + a % 170), v.area.h + 40) - 20, x = std::fmod(double(b % 1000) + y * double(in) * .12 + 2000, v.area.w); const int X = v.area.x + int(x), Y = v.area.y + int(y), l = 5 + int(a % 5); for (int j = 0; j < l; ++j) t.pixel(X + int(float(j) * in * .12f), Y + j, j < l - 2 ? ACQUA[9] : ACQUA[11]); if (k % 5 == 0) { const int gx = v.area.x + int(b % unsigned(v.area.w)), gy = v.area.y + int((a >> 10) % unsigned(v.area.h)); if (trita(k, int(tempo * 9), 5) % 3 == 0) { t.pixel(gx - 1, gy, ACQUA[10]); t.pixel(gx + 1, gy, ACQUA[10]); t.pixel(gx, gy - 1, ACQUA[11]); } } }
    }
  }
  // ---- segni, nomi dei villaggi, selezione
  if (v.segni && !v.carta) for (size_t k = 0; k < m.segni.size(); ++k) {
    const auto& s = m.segni[k]; const float in = float(trita(int(k), m.giorno, 6) % 60) / 100, f = (v.ora - in) / .40f; if (f < 0 || f > 1) continue; int sx, sy; sch(m.x(s.cella) * 24.0 + 12, m.y(s.cella) * 24.0 - 8 - 14 * double(f), sx, sy); t.figura(segno(s.tipo), sx + int(trita(int(k), 3) % 9) - 4, sy);
  }
  nomi_.clear();
  if (v.nomi) {
    // sulla carta i nomi non si coprono: prima i villaggi più popolosi, gli altri lasciano una tacca del loro colore
    std::vector<int> ord; for (size_t k = 0; k < m.villaggi.size(); ++k) if (m.villaggi[k].finito < 0) ord.push_back(int(k));
    if (v.carta) std::stable_sort(ord.begin(), ord.end(), [&](int a, int b) { return (a == v.villaggio) != (b == v.villaggio) ? a == v.villaggio : m.villaggi[size_t(a)].abitanti > m.villaggi[size_t(b)].abitanti; });
    const size_t posti = !v.carta ? ord.size() : c == 3 ? 30 : c == 4 ? 36 : ord.size(); size_t scritti = 0;
    for (const int k : ord) {
      const auto& w = m.villaggi[size_t(k)]; int sx, sy; sch(m.x(w.cella) * 24.0 + 12, m.y(w.cella) * 24.0, sx, sy); const int px = sx, py = sy; sy -= v.carta ? 5 : 40; if (sx < v.area.x - 60 || sx > v.area.x + v.area.w + 60 || sy < v.area.y - 10 || sy > v.area.y + v.area.h) continue;
      const std::string s = w.nome; const int l = largo(s); const bool q = k == v.villaggio; const Rett r{sx - l / 2 - 8, sy - 3, l + 13, 13};
      if (v.carta && !q) { bool coperto = scritti >= posti; for (const auto& [z, _] : nomi_) coperto = coperto || (r.x < z.x + z.w && z.x < r.x + r.w && r.y < z.y + z.h && z.y < r.y + r.h); if (coperto) { const int l2 = c < 6 ? 4 : 5; const Rett z{px - 2, py - 3, l2, l2}; t.riempi(z, NERO); t.riempi({z.x + 1, z.y + 1, l2 - 2, l2 - 2}, stemma(w.tinta)); nomi_.push_back({z, k}); continue; } }
      ++scritti; nomi_.push_back({r, k}); for (int j = r.y; j < r.y + r.h; ++j) if (j >= v.area.y && j < v.area.y + v.area.h) for (int i = std::max(r.x, v.area.x); i < std::min(r.x + r.w, v.area.x + v.area.w); ++i) t.riga(j)[i] = VELO[t.riga(j)[i]];
      t.riempi({r.x, r.y, 3, r.h}, stemma(w.tinta)); if (q) t.cornice(r, UI_ORO2); scrivi(t, r.x + 6, sy, s, q ? UI_ORO2 : UI_CHIARO, Lato::Sinistra, NERO);
    }
  }
  if (v.zona && v.zona->size() == size_t(m.N)) {                                 // l'area di un intervento: contorno vivo, velo leggero su ciò che i filtri escludono
    const Px l = int(tempo * 3) & 1 ? UI_CIANO : UI_BIANCO; auto in = [&](int x, int y) { return m.dentro(x, y) && (*v.zona)[size_t(x + y * m.L)]; }; const bool filtri = std::find(v.zona->begin(), v.zona->end(), 2) != v.zona->end();      // senza filtri basta il contorno
    for (int y = ay; y <= by; ++y) for (int x = ax; x <= bx; ++x) if (const int q = (*v.zona)[size_t(x + y * m.L)]) {
      int sx, sy; angolo(x, y, sx, sy); if (q == 1 && filtri) for (int j = 0; j < c; ++j) for (int i = 0; i < c; ++i) if (((sx + i + sy + j) & (c > 6 ? 7 : 3)) == 0) t.pixel(sx + i, sy + j, UI_CIANO);
      if (!in(x - 1, y)) t.riempi({sx, sy, 1, c}, l); if (!in(x + 1, y)) t.riempi({sx + c - 1, sy, 1, c}, l); if (!in(x, y - 1)) t.riempi({sx, sy, c, 1}, l); if (!in(x, y + 1)) t.riempi({sx, sy + c - 1, c, 1}, l);
    }
  }
  if (v.pennello && v.cella >= 0) {
    for (int dy = -v.raggio; dy <= v.raggio; ++dy) for (int dx = -v.raggio; dx <= v.raggio; ++dx) { const auto in = [&](int a, int b) { return a * a + b * b <= v.raggio * v.raggio + v.raggio; }; if (!in(dx, dy)) continue; const int x = m.x(v.cella) + dx, y = m.y(v.cella) + dy; if (!m.dentro(x, y)) continue; int sx, sy; angolo(x, y, sx, sy); const Px l = (int(tempo * 6) & 1) ? UI_BIANCO : UI_ORO2; if (!in(dx - 1, dy)) t.riempi({sx, sy, 1, c}, l); if (!in(dx + 1, dy)) t.riempi({sx + c - 1, sy, 1, c}, l); if (!in(dx, dy - 1)) t.riempi({sx, sy, c, 1}, l); if (!in(dx, dy + 1)) t.riempi({sx, sy + c - 1, c, 1}, l); }
  }
  t.intera();
}
}  // namespace gra
