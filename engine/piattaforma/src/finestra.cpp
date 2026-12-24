#include "piattaforma/finestra.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

using gra::ALTO;
using gra::LARGO;

namespace {
[[noreturn]] void guaio(const char* cosa) { throw std::runtime_error(std::string(cosa) + ": " + SDL_GetError()); }
}  // namespace

Finestra::Finestra(const std::string& titolo) : argb_(size_t(LARGO) * ALTO) {
  SDL_SetAppMetadata("Ecotono", ECOTONO_VERSIONE, "it.melchior.ecotono");
  if (!SDL_Init(SDL_INIT_VIDEO)) guaio("SDL_Init");
  SDL_Rect area{0, 0, LARGO * 2, ALTO * 2};
  SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area);
  const int scala = std::max(1, std::min(area.w / LARGO, (area.h - 40) / ALTO));
  finestra_ = SDL_CreateWindow(titolo.c_str(), LARGO * scala, ALTO * scala, SDL_WINDOW_RESIZABLE);
  if (!finestra_) guaio("SDL_CreateWindow");
  SDL_SetWindowMinimumSize(finestra_, LARGO, ALTO);
  disegno_ = SDL_CreateRenderer(finestra_, nullptr);
  if (!disegno_) guaio("SDL_CreateRenderer");
  sincrona_ = SDL_SetRenderVSync(disegno_, 1);
  trama_ = SDL_CreateTexture(disegno_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, LARGO, ALTO);
  if (!trama_) guaio("SDL_CreateTexture");
  SDL_SetTextureScaleMode(trama_, SDL_SCALEMODE_NEAREST);
}
Finestra::~Finestra() {
  if (tripla_) SDL_DestroyTexture(tripla_);
  if (trama_) SDL_DestroyTexture(trama_);
  if (disegno_) SDL_DestroyRenderer(disegno_);
  if (finestra_) SDL_DestroyWindow(finestra_);
  SDL_Quit();
}
void Finestra::insegna(const gra::Tela& t, const gra::Tavolozza& p) {
  std::vector<std::uint32_t> q; q.reserve(t.dati().size()); for (const auto c : t.dati()) q.push_back(c == gra::VUOTO ? 0 : 0xff000000u | p.rgb[c]);
  if (SDL_Surface* s = SDL_CreateSurfaceFrom(t.w(), t.h(), SDL_PIXELFORMAT_ARGB8888, q.data(), t.w() * 4)) { SDL_SetWindowIcon(finestra_, s); SDL_DestroySurface(s); }
}
void Finestra::scrittura(bool si) { if (si != SDL_TextInputActive(finestra_)) { if (si) SDL_StartTextInput(finestra_); else SDL_StopTextInput(finestra_); } }
void Finestra::schermo_intero(bool si) { if (SDL_SetWindowFullscreen(finestra_, si)) intero_ = si; }

void Finestra::sulla_tela(float wx, float wy, int& x, int& y) const {
  float rx = wx, ry = wy; SDL_RenderCoordinatesFromWindow(disegno_, wx, wy, &rx, &ry);      // conta anche la densità dello schermo
  x = std::clamp(int(std::floor((rx - ox_) / scala_)), 0, LARGO - 1); y = std::clamp(int(std::floor((ry - oy_) / scala_)), 0, ALTO - 1);
}

void Finestra::presenta(const gra::Tela& t, const gra::Tavolozza& p) {
  std::uint32_t lut[256];
  for (size_t i = 0; i < 256; ++i) lut[i] = 0xff000000u | p.rgb[i];
  const auto& s = t.dati();
  for (size_t i = 0; i < argb_.size(); ++i) argb_[i] = lut[s[i]];
  SDL_UpdateTexture(trama_, nullptr, argb_.data(), LARGO * 4);
  int w = 0, h = 0;
  SDL_GetCurrentRenderOutputSize(disegno_, &w, &h);
  SDL_SetRenderDrawColor(disegno_, 0, 0, 0, 255);
  SDL_RenderClear(disegno_);
  const float esatta = std::max(.1f, std::min(float(w) / LARGO, float(h) / ALTO));
  scala_ = nitida_ && esatta >= 1 ? std::floor(esatta) : esatta;
  ox_ = std::floor((float(w) - LARGO * scala_) / 2); oy_ = std::floor((float(h) - ALTO * scala_) / 2);
  const SDL_FRect dove{ox_, oy_, LARGO * scala_, ALTO * scala_};
  if (scala_ == std::floor(scala_)) SDL_RenderTexture(disegno_, trama_, nullptr, &dove);
  else {                                           // prima al triplo, nitida, poi lineare fino al bordo
    if (!tripla_) { tripla_ = SDL_CreateTexture(disegno_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, LARGO * 3, ALTO * 3); if (tripla_) SDL_SetTextureScaleMode(tripla_, SDL_SCALEMODE_LINEAR); }
    if (tripla_ && SDL_SetRenderTarget(disegno_, tripla_)) { SDL_RenderTexture(disegno_, trama_, nullptr, nullptr); SDL_SetRenderTarget(disegno_, nullptr); SDL_RenderTexture(disegno_, tripla_, nullptr, &dove); }
    else SDL_RenderTexture(disegno_, trama_, nullptr, &dove);
  }
  SDL_RenderPresent(disegno_);
}
