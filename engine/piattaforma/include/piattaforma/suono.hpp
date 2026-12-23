#pragma once
// Porta la sintesi alla scheda audio con SDL3. Se manca una scheda il gioco continua in silenzio.
#include <memory>

#include "piattaforma/sintesi.hpp"

struct SDL_AudioStream;

class Uscita {
 public:
  Uscita();
  ~Uscita();
  Uscita(const Uscita&) = delete;
  Uscita& operator=(const Uscita&) = delete;
  bool attiva() const { return flusso_ != nullptr; }
  void regola(const Voci& v);
  void segnale(int quale);
 private:
  struct Stato;
  static void chiede(void* chi, SDL_AudioStream* f, int servono, int);
  std::unique_ptr<Stato> stato_;
  SDL_AudioStream* flusso_ = nullptr;
};
