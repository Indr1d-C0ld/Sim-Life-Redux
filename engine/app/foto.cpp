// Schermate senza finestra: foto <file.png> [comandi...]
//   cartella=dir (salvataggi)  nuovo=scenario:seme  giorni=n  tasto=x  digita=testo  premi=nome  muovi=x,y  clic=x,y  carta=0|1  velo=n[:par]  passi=n  velocita=n  medaglie=0|1 (gli avvisi)  registro=file  villaggio  animale=piano  attendi (fine dell'esperimento)  scrivi=file
#include <cstdio>
#include <cstring>
#include <thread>

#include "gioco.hpp"

int main(int n, char** a) {
  if (n < 2) { std::puts("foto <file.png> [comandi]"); return 2; }
  std::string cartella; for (int k = 2; k < n; ++k) if (std::strncmp(a[k], "cartella=", 9) == 0) cartella = a[k] + 9;
  Gioco g(cartella); g.mostra_medaglie = false; gra::Tela t; auto disegna = [&] { for (int k = 0; k < 70; ++k) { g.disegna(t); const bool c = gra::figure_attendi(); g.passo(g.pausa ? .02 : .001); if (!c && g.pronto() && k > 6) break; } };
  for (int k = 2; k < n; ++k) {
    const std::string s = a[k]; const auto e = s.find('='); const std::string c = s.substr(0, e), v = e == std::string::npos ? "" : s.substr(e + 1); int x = 0, y = 0;
    if (c == "cartella") continue;
    if (c == "nuovo") { const auto p = v.find(':'); g.nuovo(v.substr(0, p), std::uint32_t(p == std::string::npos ? 1 : std::atoi(v.c_str() + p + 1))); g.pausa = true; }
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
