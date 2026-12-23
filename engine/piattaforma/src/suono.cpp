#include "piattaforma/suono.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <mutex>
#include <utility>
#include <vector>

struct Uscita::Stato { std::mutex m; Voci voci; std::vector<int> attesa; Sintesi s{std::uint32_t(SDL_GetTicksNS() / 1000 % 100000 + 1)}; float blocco[512 * 2]; };

Uscita::Uscita() : stato_(std::make_unique<Stato>()) {
  if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return;
  const SDL_AudioSpec spec{SDL_AUDIO_F32, 2, Sintesi::FREQ};
  flusso_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, &Uscita::chiede, stato_.get());
  if (flusso_) SDL_ResumeAudioStreamDevice(flusso_);
}
Uscita::~Uscita() { if (flusso_) SDL_DestroyAudioStream(flusso_); SDL_QuitSubSystem(SDL_INIT_AUDIO); }
void Uscita::regola(const Voci& v) { const std::lock_guard g(stato_->m); stato_->voci = v; }
void Uscita::segnale(int q) { if (!flusso_) return; const std::lock_guard g(stato_->m); if (stato_->attesa.size() < 6 && std::find(stato_->attesa.begin(), stato_->attesa.end(), q) == stato_->attesa.end()) stato_->attesa.push_back(q); }
void Uscita::chiede(void* chi, SDL_AudioStream* f, int servono, int) {
  auto& s = *static_cast<Stato*>(chi); Voci v; std::vector<int> a;
  { const std::lock_guard g(s.m); v = s.voci; a = std::exchange(s.attesa, {}); }
  for (const int q : a) s.s.segnale(q);
  for (int n = servono / int(2 * sizeof(float)); n > 0;) { const int k = std::min(n, 512); s.s.rendi(s.blocco, k, v); SDL_PutAudioStreamData(f, s.blocco, k * int(2 * sizeof(float))); n -= k; }
}
