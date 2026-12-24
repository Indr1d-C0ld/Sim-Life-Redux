#pragma once
// La finestra SDL3: mostra la tela 960×540 a multipli interi, oppure riempie lo schermo con bordi morbidi solo fra pixel.
#include <cstdint>
#include <string>
#include <vector>

#include "gra/tela.hpp"

struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;

class Finestra {
 public:
  explicit Finestra(const std::string& titolo);    // std::runtime_error se SDL non parte
  ~Finestra();
  Finestra(const Finestra&) = delete;
  Finestra& operator=(const Finestra&) = delete;
  void presenta(const gra::Tela& t, const gra::Tavolozza& p);
  void insegna(const gra::Tela& t, const gra::Tavolozza& p);      // l'icona della finestra; l'indice 0 è trasparente
  void schermo_intero(bool si);
  void scrittura(bool si);                         // le lettere arrivano come testo, con gli accenti
  bool intero() const { return intero_; }
  void cambia_nitidezza() { nitida_ = !nitida_; }
  bool nitida() const { return nitida_; }
  bool sincrona() const { return sincrona_; }      // falso: il ritmo lo tiene chi chiama
  void sulla_tela(float wx, float wy, int& x, int& y) const;      // dai punti della finestra ai pixel della tela
  SDL_Window* sdl() const { return finestra_; }

 private:
  SDL_Window* finestra_ = nullptr;
  SDL_Renderer* disegno_ = nullptr;
  SDL_Texture *trama_ = nullptr, *tripla_ = nullptr;
  bool nitida_ = true, intero_ = false, sincrona_ = false;
  float ox_ = 0, oy_ = 0, scala_ = 1;
  std::vector<std::uint32_t> argb_;
};
