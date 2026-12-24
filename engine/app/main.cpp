// Ecotono: la finestra attorno al gioco. ecotono [--scenario nome] [--seme n] [--mappa misura] [--cartella dir] [--senza-suono] [--intero] [--velocita 1-5] [--fotogrammi n]
#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <exception>
#include <filesystem>
#include <memory>

#include "console.hpp"
#include "gioco.hpp"
#include "gra/figure.hpp"
#include "piattaforma/finestra.hpp"
#include "piattaforma/suono.hpp"

namespace {
int tasto_di(const SDL_KeyboardEvent& e) {
  switch (e.key) {
    case SDLK_ESCAPE: return K_ESC; case SDLK_RETURN: case SDLK_KP_ENTER: return K_INVIO; case SDLK_TAB: return K_TAB; case SDLK_SPACE: return K_SPAZIO;
    case SDLK_F1: return K_F1; case SDLK_F2: return K_F2; case SDLK_F5: return K_F5; case SDLK_F9: return K_F9; case SDLK_F12: return K_F12;
    case SDLK_KP_PLUS: case SDLK_EQUALS: return '+'; case SDLK_KP_MINUS: return '-'; case SDLK_KP_PERIOD: return '.';
    default: break;
  }
  if (e.scancode >= SDL_SCANCODE_1 && e.scancode <= SDL_SCANCODE_5) return '1' + int(e.scancode - SDL_SCANCODE_1);      // la fila dei numeri, in ogni disposizione
  if (e.scancode >= SDL_SCANCODE_KP_1 && e.scancode <= SDL_SCANCODE_KP_5) return '1' + int(e.scancode - SDL_SCANCODE_KP_1);
  return e.key < 128 ? int(e.key) : 0;
}
std::string cartella_dati() { char* p = SDL_GetPrefPath("", "ecotono"); std::string s = p ? p : ""; SDL_free(p); return s; }
void aiuto() { std::puts("ecotono [--scenario nome] [--seme n] [--mappa misura] [--cartella dir] [--senza-suono] [--intero] [--velocita 1-5] [--fotogrammi n]\nscenari:"); for (const auto& s : eco::SCENARI) std::printf("  %-11s %s\n", s.chiave, s.domanda); std::puts("mappa:"); for (const auto& f : eco::FORMATI) std::printf("  %-11s %d × %d celle\n", f.chiave, f.L, f.A); }
}  // namespace

int main(int n, char** a) try {
  prepara_console();
  std::string scenario, cartella; std::uint32_t seme = 1; bool suono = true, intero = false; long fotogrammi = -1; int velocita = 0, formato = eco::MEDIA;
  for (int k = 1; k < n; ++k) {
    const std::string s = a[k]; auto dopo = [&]() -> const char* { if (k + 1 >= n) { std::fprintf(stderr, "manca il valore di %s\n", s.c_str()); std::exit(2); } return a[++k]; };
    if (s == "--scenario") scenario = dopo(); else if (s == "--seme") seme = std::uint32_t(std::strtoul(dopo(), nullptr, 10)); else if (s == "--mappa") { const std::string q = dopo(); formato = -1; for (int i = 0; i < eco::NFORMATI; ++i) if (q == eco::FORMATI[i].chiave) formato = i; if (formato < 0) { std::fprintf(stderr, "misura sconosciuta: %s\n", q.c_str()); aiuto(); return 2; } if (scenario.empty()) scenario = "riserva"; } else if (s == "--cartella") cartella = dopo(); else if (s == "--senza-suono") suono = false; else if (s == "--intero") intero = true; else if (s == "--fotogrammi") fotogrammi = std::atol(dopo()); else if (s == "--velocita") velocita = std::clamp(std::atoi(dopo()), 1, 5);
    else { aiuto(); return s == "--aiuto" || s == "--help" ? 0 : 2; }
  }
  if (!scenario.empty()) { bool c = false; for (const auto& s : eco::SCENARI) c = c || scenario == s.chiave; if (!c) { std::fprintf(stderr, "scenario sconosciuto: %s\n", scenario.c_str()); aiuto(); return 2; } }

  Finestra f("Ecotono");
#ifndef _WIN32                                   // su Windows l'icona è già nell'eseguibile, in tutte le misure
  gra::prepara_colori(); f.insegna(gra::emblema(64), gra::tavolozza_base());
#endif
  if (intero) f.schermo_intero(true);
  std::unique_ptr<Uscita> audio; if (suono) audio = std::make_unique<Uscita>();
  if (cartella.empty()) cartella = cartella_dati();
#ifdef _WIN32
  std::replace(cartella.begin(), cartella.end(), '\\', '/');      // Windows accetta le due barre; il gioco ne usa una sola
#endif
  Gioco g(cartella); gra::Tela tela; if (!scenario.empty()) g.nuovo(scenario, seme, formato); if (velocita) g.velocita = velocita;
  std::uint64_t prima = SDL_GetTicksNS(); double somma = 0, peggiore = 0; long fatti = 0;
  while (!g.finito) {
    const std::uint64_t inizio = SDL_GetTicksNS(); const double dt = std::min(.1, double(inizio - prima) * 1e-9); prima = inizio;
    for (SDL_Event e; SDL_PollEvent(&e);) {
      Ingresso q; const auto punto = [&](float x, float y) { f.sulla_tela(x, y, q.x, q.y); };
      switch (e.type) {
        case SDL_EVENT_QUIT: g.finito = true; break;
        case SDL_EVENT_MOUSE_MOTION: punto(e.motion.x, e.motion.y); g.ingresso(q); break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP:
          punto(e.button.x, e.button.y); q.tipo = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? Ingresso::Giu : Ingresso::Su; q.b = e.button.button; SDL_CaptureMouse(q.tipo == Ingresso::Giu); g.ingresso(q); break;
        case SDL_EVENT_MOUSE_WHEEL: if (e.wheel.y == 0) break; punto(e.wheel.mouse_x, e.wheel.mouse_y); q.tipo = Ingresso::Rotella; q.b = e.wheel.y > 0 ? 1 : -1; g.ingresso(q); break;
        case SDL_EVENT_TEXT_INPUT: if (g.scrive()) { q.tipo = Ingresso::Testo; q.testo = e.text.text; g.ingresso(q); } break;
        case SDL_EVENT_KEY_DOWN: {
          if (e.key.key == SDLK_F11 || (e.key.key == SDLK_RETURN && (e.key.mod & SDL_KMOD_ALT))) { if (!e.key.repeat) f.schermo_intero(!f.intero()); break; }
          if (e.key.key == SDLK_F10) { f.cambia_nitidezza(); g.avvisa(f.nitida() ? "Pixel interi" : "Schermo pieno", f.nitida() ? "La scala è un multiplo esatto." : "L'immagine riempie la finestra.", gra::UI_CHIARO); break; }
          if (g.scrive()) { q.tipo = Ingresso::Tasto; q.k = e.key.key == SDLK_BACKSPACE ? K_CANC : e.key.key == SDLK_ESCAPE ? K_ESC : e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER ? K_INVIO : 0; if (q.k) g.ingresso(q); break; }      // le lettere arrivano come testo
          q.tipo = Ingresso::Tasto; q.k = tasto_di(e.key); q.maiusc = e.key.mod & SDL_KMOD_SHIFT;
          if (std::strchr("wasd", q.k) && q.k) break;      // lo scorrimento è continuo, più sotto
          if (e.key.repeat && q.k != '.' && q.k != '+' && q.k != '-') break;
          if (q.k) g.ingresso(q);
        } break;
        default: break;
      }
    }
    if (const bool* t = SDL_GetKeyboardState(nullptr)) {
      const double v = dt * (t[SDL_SCANCODE_LSHIFT] || t[SDL_SCANCODE_RSHIFT] ? 1500 : 560); double x = 0, y = 0;
      if (t[SDL_SCANCODE_A] || t[SDL_SCANCODE_LEFT]) x -= v; if (t[SDL_SCANCODE_D] || t[SDL_SCANCODE_RIGHT]) x += v; if (t[SDL_SCANCODE_W] || t[SDL_SCANCODE_UP]) y -= v; if (t[SDL_SCANCODE_S] || t[SDL_SCANCODE_DOWN]) y += v;
      if (x != 0 || y != 0) g.scorri(x, y);
    }
    f.scrittura(g.scrive()); g.passo(dt); g.disegna(tela);
    if (audio) {
      const Ambiente s = g.ambiente(); const float k = g.pagina == Pagina::Mondo ? 1.f : .35f; Voci v;
      v.acqua = s.acqua * k; v.vento = s.vento * k; v.pioggia = s.pioggia * k; v.uccelli = s.uccelli * k; v.fuoco = s.fuoco * k; v.notte = s.notte * k; v.gente = s.gente * k * (1 - s.notte); v.stagione = s.stagione; v.musica = s.pausa ? .5f : 1.f; v.tutto = g.muto ? 0.f : 1.f;
      audio->regola(v); for (const Suono q : g.suoni()) if (!g.muto) audio->segnale(int(q));
    } else g.suoni();
    if (g.vuole_foto) {
      g.vuole_foto = false; const std::string dir = cartella + (cartella.empty() || cartella.back() == '/' ? "" : "/") + "foto/"; std::error_code ec; std::filesystem::create_directories(dir, ec);
      char nome[64]; const std::time_t o = std::time(nullptr); std::strftime(nome, sizeof nome, "ecotono-%Y%m%d-%H%M%S.png", std::localtime(&o));
      if (gra::salva_png(dir + nome, tela, g.tavolozza())) { g.scattata(); g.avvisa("Foto scattata", dir + nome, gra::UI_CIANO); } else g.avvisa("Foto non riuscita", dir + nome, gra::UI_ROSSO2);
    }
    const double lavoro = double(SDL_GetTicksNS() - inizio) * 1e-6; f.presenta(tela, g.tavolozza());
    if (fatti > 3) { somma += lavoro; peggiore = std::max(peggiore, lavoro); }
    ++fatti; if (fotogrammi >= 0 && fatti >= fotogrammi) g.finito = true;
    if (!f.sincrona()) { const std::uint64_t speso = SDL_GetTicksNS() - inizio; if (speso < 16'600'000) SDL_DelayNS(16'600'000 - speso); }
  }
  if (fotogrammi >= 0) std::printf("%ld fotogrammi, lavoro medio %.2f ms, massimo %.2f ms, giorno %d, suono %s\n", fatti, somma / double(std::max(1L, fatti - 4)), peggiore, g.m.giorno, audio && audio->attiva() ? "attivo" : "assente");
  return 0;
} catch (const std::exception& e) {
  std::fprintf(stderr, "Ecotono non parte: %s\n", e.what());
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Ecotono", e.what(), nullptr);
  return 1;
}
