// Schermate senza finestra: foto <file.png> [comandi...]
//   cartella=dir (salvataggi)  nuovo=scenario:seme[:misura]  giorni=n  tasto=x  digita=testo  premi=nome  muovi=x,y  clic=x,y  carta=0|1  velo=n[:par]  passi=n  velocita=n  medaglie=0|1 (gli avvisi)  registro=file  villaggio  animale=piano  attendi (fine dell'esperimento)  scrivi=file
//   foto <file.png> emblema <lato>         l'icona del programma, con gli angoli vuoti (indice 0): la usa tools/emblema.py
//   foto <file.png> misure <scenario:seme> <scenario:seme>      due mondi nelle quattro misure della mappa, un pixel per cella
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

#include "gioco.hpp"

// Una tavola per la documentazione: quanto mondo c'è in ogni misura, alla stessa scala
static int tavola_misure(const char* file, int n, char** a) {
  using namespace eco; using namespace gra; prepara_colori(); Tela t; t.riempi({0, 0, 960, 540}, UI_FONDO); scrivi(t, 32, 14, "Quattro misure", UI_ORO2, Lato::Sinistra, -1, true); scrivi(t, 186, 22, "Un pixel, una cella. Lo scenario conserva la sua forma e si allarga con la mappa.", UI_TENUE);
  for (int r = 0; r < std::min(2, n); ++r) {
    const std::string s = a[r]; const auto p = s.find(':'); int x = 32; const int fondo = 270 + r * 240;
    for (int f = NFORMATI - 1; f >= 0; --f) {
      const Mondo m = crea({s.substr(0, p), std::uint32_t(p == std::string::npos ? 1 : std::atoi(s.c_str() + p + 1)), f}); std::vector<std::uint8_t> q(size_t(m.N)); for (int i = 0; i < m.N; ++i) q[size_t(i)] = std::uint8_t(limita(m.quota[i]) * 255);
      Figura c(m.L, m.A); for (int i = 0; i < m.N; ++i) c.at(m.x(i), m.y(i)) = in_rilievo(q, i, COLORE_MANTO[int(manto(m, i))]);
      const int y = fondo - m.A - 26; t.figura(c, x, y); t.cornice({x - 1, y - 1, m.L + 2, m.A + 2}, UI_BORDO);
      scrivi(t, x, fondo - 20, std::string(FORMATI[f].nome), UI_TESTO); scrivi(t, x, fondo - 9, std::to_string(m.L) + " × " + std::to_string(m.A), UI_TENUE); if (f == NFORMATI - 1) scrivi(t, x + m.L, fondo - 20, m.titolo, UI_ORO2, Lato::Destra); x += m.L + 32;
    }
  }
  return salva_png(file, t, tavolozza_base()) ? 0 : 1;
}
int main(int n, char** a) {
  if (n == 4 && !std::strcmp(a[2], "emblema")) { gra::prepara_colori(); return gra::salva_png(a[1], gra::emblema(std::atoi(a[3])), gra::tavolozza_base()) ? 0 : 1; }
  if (n > 3 && !std::strcmp(a[2], "misure")) return tavola_misure(a[1], n - 3, a + 3);
  if (n < 2) { std::puts("foto <file.png> [comandi]"); return 2; }
  std::string cartella; for (int k = 2; k < n; ++k) if (std::strncmp(a[k], "cartella=", 9) == 0) cartella = a[k] + 9;
  Gioco g(cartella); g.mostra_medaglie = false; gra::Tela t; auto disegna = [&] { for (int k = 0; k < 70; ++k) { g.disegna(t); const bool c = gra::figure_attendi(); g.passo(g.pausa ? .02 : .001); if (!c && g.pronto() && k > 6) break; } };
  for (int k = 2; k < n; ++k) {
    const std::string s = a[k]; const auto e = s.find('='); const std::string c = s.substr(0, e), v = e == std::string::npos ? "" : s.substr(e + 1); int x = 0, y = 0;
    if (c == "cartella") continue;
    if (c == "nuovo") { const auto p = v.find(':'), q = p == std::string::npos ? p : v.find(':', p + 1); int f = eco::MEDIA; if (q != std::string::npos) for (int i = 0; i < eco::NFORMATI; ++i) if (v.substr(q + 1) == eco::FORMATI[i].chiave) f = i; g.nuovo(v.substr(0, p), std::uint32_t(p == std::string::npos ? 1 : std::atoi(v.c_str() + p + 1)), f); g.pausa = true; }
    else if (c == "giorni") { for (int i = std::atoi(v.c_str()); i > 0; --i) { g.pausa = true; Ingresso q; q.tipo = Ingresso::Tasto; q.k = '.'; g.ingresso(q); } g.passo(12); }
    else if (c == "tasto") { Ingresso q; q.tipo = Ingresso::Tasto; q.k = std::isdigit(static_cast<unsigned char>(v[0])) && v.size() > 1 ? std::atoi(v.c_str()) : v[0]; g.ingresso(q); }
    else if (c == "digita") { g.disegna(t); Ingresso q; q.tipo = Ingresso::Testo; q.testo = v; g.ingresso(q); }
    else if (c == "premi") { g.disegna(t); if (!g.premi(v)) { std::fprintf(stderr, "comando assente: %s\n", v.c_str()); for (const auto& q : g.comandi()) std::fprintf(stderr, "  %s\n", q.c_str()); return 1; } }
    else if (c == "muovi" || c == "clic") { std::sscanf(v.c_str(), "%d,%d", &x, &y); g.disegna(t); Ingresso q; q.x = x; q.y = y; g.ingresso(q); if (c == "clic") { q.tipo = Ingresso::Giu; g.ingresso(q); q.tipo = Ingresso::Su; g.ingresso(q); } }
    else if (c == "medaglie") g.mostra_medaglie = v != "0";
    else if (c == "registro") { FILE* f = std::fopen(v.c_str(), "rb"); std::string q; if (f) { char b[4096]; size_t l; while ((l = std::fread(b, 1, sizeof b, f)) > 0) q.append(b, l); std::fclose(f); } if (!g.reg.leggi(q)) { std::fprintf(stderr, "registro illeggibile: %s\n", v.c_str()); return 1; } g.reg.comincia(g.m, g.m.giorno == 0); }
    else if (c == "carta") g.v.carta = v != "0";
    else if (c == "velo") { int p = 0; std::sscanf(v.c_str(), "%d:%d", &x, &p); g.v.velo = gra::Velo(x); g.v.par = p; }
    else if (c == "velocita") { g.velocita = std::atoi(v.c_str()); g.pausa = false; }
    else if (c == "passi") for (int i = std::atoi(v.c_str()); i > 0; --i) { g.passo(1 / 60.); g.disegna(t); }
    else if (c == "villaggio") { int b = -1; for (size_t i = 0; i < g.m.villaggi.size(); ++i) if (g.m.villaggi[i].finito < 0 && (b < 0 || g.m.villaggi[i].abitanti > g.m.villaggi[size_t(b)].abitanti)) b = int(i); if (b >= 0) { g.vai(g.m.villaggi[size_t(b)].cella); if (v != "0") g.scegli_villaggio(b); } }
    else if (c == "animale") { for (const auto& q : g.m.animali) if (g.m.specie[size_t(q.specie)].piano == std::atoi(v.c_str()) && q.eta > 60) { g.scegli_animale(q.id); g.vai(q.cella); break; } }
    else if (c == "attendi") while (g.lab.lavora() || !g.ha_verbale) { std::this_thread::sleep_for(std::chrono::milliseconds(50)); g.passo(.001); }
    else if (c == "scrivi") { disegna(); gra::salva_png(v, t, g.tavolozza()); }
    else { std::fprintf(stderr, "non capisco %s\n", s.c_str()); return 2; }
  }
  disegna(); if (!gra::salva_png(a[1], t, g.tavolozza())) { std::fprintf(stderr, "non scrivo %s\n", a[1]); return 1; }
}
